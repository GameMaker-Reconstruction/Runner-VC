#import "NetAvailability.h"
#import <SystemConfiguration/SystemConfiguration.h>
#include <netinet/in.h>
#include <string.h>

@implementation NetAvailability

+ (BOOL)isInternetAvailable
{
    struct sockaddr_in zeroAddress;
    bzero(&zeroAddress, sizeof(zeroAddress));
    zeroAddress.sin_len = sizeof(zeroAddress);
    zeroAddress.sin_family = AF_INET;

    SCNetworkReachabilityRef defaultRouteReachability =
        SCNetworkReachabilityCreateWithAddress(NULL, (const struct sockaddr *)&zeroAddress);
    SCNetworkReachabilityFlags flags = 0;
    BOOL didRetrieveFlags = NO;

    if (defaultRouteReachability != NULL) {
        didRetrieveFlags = SCNetworkReachabilityGetFlags(defaultRouteReachability, &flags);
        CFRelease(defaultRouteReachability);
    }

    return (didRetrieveFlags && ((flags & kSCNetworkReachabilityFlagsReachable) != 0));
}

@end
