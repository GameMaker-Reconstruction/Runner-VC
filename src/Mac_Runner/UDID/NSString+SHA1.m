#import "NSString+SHA1.h"
#import <CommonCrypto/CommonDigest.h>
#include <string.h>

@implementation NSString (SHA1)
@end

NSString *sha1(NSString *input)
{
    const char *cstr = [input cStringUsingEncoding:NSASCIIStringEncoding];
    if (cstr == NULL) {
        cstr = "";
    }

    NSData *data = [NSData dataWithBytes:cstr length:strlen(cstr)];
    uint8_t digest[CC_SHA1_DIGEST_LENGTH];
    memset(digest, 0, sizeof(digest));

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    CC_SHA1([data bytes], (CC_LONG)[data length], digest);
#pragma clang diagnostic pop

    NSMutableString *output = [NSMutableString stringWithCapacity:CC_SHA1_DIGEST_LENGTH * 2];
    for (int i = 0; i < CC_SHA1_DIGEST_LENGTH; i++) {
        [output appendFormat:@"%02x", digest[i]];
    }

    return output;
}
