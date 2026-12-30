#import <Cocoa/Cocoa.h>
#import "UDID.h"
#import "NSString+SHA1.h"

#include <sys/socket.h>
#include <sys/sysctl.h>
#include <net/if.h>
#include <net/if_dl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

@implementation UDID

+ (NSString *)macAddressForInterface:(NSString *)interface
{
    int mgmtInfoBase[6];
    char *msgBuffer = NULL;
    size_t length = 0;
    NSString *iface = (interface != nil) ? interface : @"en0";

    mgmtInfoBase[0] = CTL_NET;
    mgmtInfoBase[1] = AF_ROUTE;
    mgmtInfoBase[2] = 0;
    mgmtInfoBase[3] = AF_LINK;
    mgmtInfoBase[4] = NET_RT_IFLIST;

    if ((mgmtInfoBase[5] = (int)if_nametoindex([iface UTF8String])) == 0) {
        printf("Error: if_nametoindex failure\n");
        return nil;
    }

    if (sysctl(mgmtInfoBase, 6, NULL, &length, NULL, 0) < 0) {
        printf("Error: sysctl, take 1\n");
        return nil;
    }

    msgBuffer = (char *)malloc(length);
    if (msgBuffer == NULL) {
        printf("Could not allocate memory. error!\n");
        return nil;
    }

    NSString *macAddressString = nil;
    if (sysctl(mgmtInfoBase, 6, msgBuffer, &length, NULL, 0) < 0) {
        printf("Error: sysctl, take 2");
    } else {
        struct if_msghdr *interfaceMsgStruct = (struct if_msghdr *)msgBuffer;
        struct sockaddr_dl *socketStruct = (struct sockaddr_dl *)(interfaceMsgStruct + 1);
        unsigned char *mac = (unsigned char *)(socketStruct->sdl_data + socketStruct->sdl_nlen);
        macAddressString = [NSString stringWithFormat:@"%02X:%02X:%02X:%02X:%02X:%02X",
                            mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]];
    }

    free(msgBuffer);
    return macAddressString;
}

+ (NSString *)UDID
{
    return sha1([UDID macAddressForInterface:nil]);
}

+ (NSString *)UDIDWithSalt:(NSString *)salt
{
    NSString *mac = [UDID macAddressForInterface:nil];
    return sha1([NSString stringWithFormat:@"%@%@", mac, salt]);
}

@end

char *GetUDID(void)
{
    NSString *udid = [UDID UDID];
    const char *cstr = [udid cStringUsingEncoding:[NSString defaultCStringEncoding]];
    if (cstr == NULL) {
        cstr = "";
    }
    char *result = (char *)malloc(strlen(cstr) + 1);
    if (result != NULL) {
        sprintf(result, "%s", cstr);
    }
    return result;
}

char *GetMonitorInfo(void)
{
    NSMutableString *info = [[NSMutableString alloc] init];
    NSArray *screens = [NSScreen screens];
    [info appendFormat:@"%lu", (unsigned long)[screens count]];

    for (NSScreen *screen in screens) {
        NSDictionary *desc = [screen deviceDescription];
        if ([[desc objectForKey:NSDeviceIsScreen] isEqual:@"YES"]) {
            [info appendFormat:@","];
            NSSize size;
            NSSize resolution;
            [[desc objectForKey:NSDeviceSize] getValue:&size];
            [[desc objectForKey:NSDeviceResolution] getValue:&resolution];
            int bps = [[desc objectForKey:NSDeviceBitsPerSample] intValue];
            [info appendFormat:@"(%d, %d, %d, %d, %d)",
             bps,
             (int)resolution.width,
             (int)resolution.height,
             (int)size.width,
             (int)size.height];
        }
    }

    char *result = strdup([info UTF8String]);
    [info release];
    return result;
}
