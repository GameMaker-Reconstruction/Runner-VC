#ifndef _MAC_RUNNER_UDID_H_
#define _MAC_RUNNER_UDID_H_

#ifdef __OBJC__
#import <Foundation/Foundation.h>

@interface UDID : NSObject

+ (NSString *)macAddressForInterface:(NSString *)interface;
+ (NSString *)UDID;
+ (NSString *)UDIDWithSalt:(NSString *)salt;

@end
#endif

#ifdef __cplusplus
extern "C" {
#endif

char *GetUDID(void);
char *GetMonitorInfo(void);

#ifdef __cplusplus
}
#endif

#endif
