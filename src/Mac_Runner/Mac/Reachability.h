#import <Foundation/Foundation.h>
#import <SystemConfiguration/SystemConfiguration.h>
#include <netinet/in.h>

typedef enum {
    NotReachable = 0,
    ReachableViaWiFi,
    ReachableViaWWAN
} NetworkStatus;

#define kReachabilityChangedNotification @"kNetworkReachabilityChangedNotification"

@interface Reachability : NSObject {
    BOOL localWiFiRef;
    SCNetworkReachabilityRef reachabilityRef;
}

+ (Reachability *)reachabilityWithHostName:(NSString *)hostName;
+ (Reachability *)reachabilityWithAddress:(const struct sockaddr_in *)hostAddress;
+ (Reachability *)reachabilityForInternetConnection;
+ (Reachability *)reachabilityForLocalWiFi;

- (BOOL)startNotifier;
- (void)stopNotifier;

- (NetworkStatus)currentReachabilityStatus;
- (BOOL)connectionRequired;

- (NetworkStatus)localWiFiStatusForFlags:(SCNetworkReachabilityFlags)flags;
- (NetworkStatus)networkStatusForFlags:(SCNetworkReachabilityFlags)flags;

@end
