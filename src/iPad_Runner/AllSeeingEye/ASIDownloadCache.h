#import <Foundation/Foundation.h>
#import "ASICacheDelegate.h"

@interface ASIDownloadCache : NSObject <ASICacheDelegate> {
    ASICachePolicy defaultCachePolicy;
    NSString *storagePath;
    NSRecursiveLock *accessLock;
    BOOL shouldRespectCacheControlHeaders;
}

+ (id)sharedCache;
+ (BOOL)serverAllowsResponseCachingForRequest:(ASIHTTPRequest *)request;
+ (NSArray *)fileExtensionsToHandleAsHTML;
+ (NSString *)keyForURL:(NSURL *)url;

- (NSString *)pathToFile:(NSString *)file;

@property (assign, nonatomic) ASICachePolicy defaultCachePolicy;
@property (retain, nonatomic) NSString *storagePath;
@property (retain) NSRecursiveLock *accessLock;
@property (assign) BOOL shouldRespectCacheControlHeaders;

@end
