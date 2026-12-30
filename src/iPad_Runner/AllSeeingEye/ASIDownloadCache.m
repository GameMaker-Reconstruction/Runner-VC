#import "ASIDownloadCache.h"
#import "ASIHTTPRequest.h"
#import <CommonCrypto/CommonDigest.h>
#include <string.h>

static ASIDownloadCache *sharedCache = nil;
static NSArray *fileExtensionsToHandleAsHTML = nil;

@implementation ASIDownloadCache

@synthesize accessLock;
@synthesize shouldRespectCacheControlHeaders;

+ (void)initialize
{
    if (self == [ASIDownloadCache class]) {
        fileExtensionsToHandleAsHTML = [[NSArray alloc] initWithObjects:
                                        @"asp", @"aspx", @"jsp", @"php", @"rb", @"py", @"pl", @"cgi", nil];
    }
}

- (id)init
{
    self = [super init];
    if (self) {
        [self setShouldRespectCacheControlHeaders:YES];
        [self setDefaultCachePolicy:ASIUseDefaultCachePolicy];
        [self setAccessLock:[[[NSRecursiveLock alloc] init] autorelease]];
    }
    return self;
}

+ (id)sharedCache
{
    if (!sharedCache) {
        @synchronized(self) {
            if (!sharedCache) {
                sharedCache = [[self alloc] init];
                NSArray *paths = NSSearchPathForDirectoriesInDomains(NSCachesDirectory, NSUserDomainMask, YES);
                if ([paths count] > 0) {
                    [sharedCache setStoragePath:[[paths objectAtIndex:0] stringByAppendingPathComponent:@"ASIHTTPRequestCache"]];
                }
            }
        }
    }
    return sharedCache;
}

- (void)dealloc
{
    [storagePath release];
    [accessLock release];
    [super dealloc];
}

- (NSString *)storagePath
{
    [[self accessLock] lock];
    NSString *p = [[storagePath retain] autorelease];
    [[self accessLock] unlock];
    return p;
}

- (void)setStoragePath:(NSString *)path
{
    [[self accessLock] lock];
    [self clearCachedResponsesForStoragePolicy:ASICacheForSessionDurationCacheStoragePolicy];
    [storagePath release];
    storagePath = [path retain];

    NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];
    BOOL isDirectory = NO;
    NSArray *directories = [NSArray arrayWithObjects:
                            path,
                            [path stringByAppendingPathComponent:@"SessionStore"],
                            [path stringByAppendingPathComponent:@"PermanentStore"],
                            nil];

    for (NSString *directory in directories) {
        BOOL exists = [fileManager fileExistsAtPath:directory isDirectory:&isDirectory];
        if (exists && !isDirectory) {
            [[self accessLock] unlock];
            [NSException raise:@"FileExistsAtCachePath"
                        format:@"Cannot create a directory for the cache at '%@', because a file already exists", directory];
        } else if (!exists) {
            [fileManager createDirectoryAtPath:directory withIntermediateDirectories:YES attributes:nil error:nil];
            if (![fileManager fileExistsAtPath:directory]) {
                [[self accessLock] unlock];
                [NSException raise:@"FailedToCreateCacheDirectory"
                            format:@"Failed to create a directory for the cache at '%@'", directory];
            }
        }
    }

    [self clearCachedResponsesForStoragePolicy:ASICacheForSessionDurationCacheStoragePolicy];
    [[self accessLock] unlock];
}

- (void)updateExpiryForRequest:(ASIHTTPRequest *)request maxAge:(NSTimeInterval)maxAge
{
    NSString *headerPath = [self pathToStoreCachedResponseHeadersForRequest:request];
    NSMutableDictionary *cachedHeaders = [NSMutableDictionary dictionaryWithContentsOfFile:headerPath];
    if (!cachedHeaders) {
        return;
    }

    NSDate *expires = [self expiryDateForRequest:request maxAge:maxAge];
    if (!expires) {
        return;
    }

    [cachedHeaders setObject:[NSNumber numberWithDouble:[expires timeIntervalSince1970]]
                      forKey:@"X-ASIHTTPRequest-Expires"];
    [cachedHeaders writeToFile:headerPath atomically:NO];
}

- (NSDate *)expiryDateForRequest:(ASIHTTPRequest *)request maxAge:(NSTimeInterval)maxAge
{
    return [ASIHTTPRequest expiryDateForRequest:request maxAge:maxAge];
}

- (void)storeResponseForRequest:(ASIHTTPRequest *)request maxAge:(NSTimeInterval)maxAge
{
    [[self accessLock] lock];

    if ([request error] || ![request responseHeaders] || ([request cachePolicy] & ASIDoNotWriteToCacheCachePolicy)) {
        [[self accessLock] unlock];
        return;
    }

    int statusCode = [request responseStatusCode];
    if (statusCode != 200 && statusCode != 301 && statusCode != 302 && statusCode != 303 && statusCode != 307) {
        [[self accessLock] unlock];
        return;
    }

    if ([self shouldRespectCacheControlHeaders] && ![[self class] serverAllowsResponseCachingForRequest:request]) {
        [[self accessLock] unlock];
        return;
    }

    NSString *headerPath = [self pathToStoreCachedResponseHeadersForRequest:request];
    NSString *dataPath = [self pathToStoreCachedResponseDataForRequest:request];

    NSMutableDictionary *responseHeaders = [NSMutableDictionary dictionaryWithDictionary:[request responseHeaders]];
    if ([request isResponseCompressed]) {
        [responseHeaders removeObjectForKey:@"Content-Encoding"];
    }

    NSDate *expires = [self expiryDateForRequest:request maxAge:maxAge];
    if (expires) {
        [responseHeaders setObject:[NSNumber numberWithDouble:[expires timeIntervalSince1970]]
                            forKey:@"X-ASIHTTPRequest-Expires"];
    }

    int storedStatusCode = (statusCode == 304) ? 200 : statusCode;
    [responseHeaders setObject:[NSNumber numberWithInt:storedStatusCode]
                        forKey:@"X-ASIHTTPRequest-Response-Status-Code"];

    [responseHeaders writeToFile:headerPath atomically:NO];

    if ([request responseData]) {
        [[request responseData] writeToFile:dataPath atomically:NO];
    } else if ([request downloadDestinationPath] && ![[request downloadDestinationPath] isEqualToString:dataPath]) {
        NSError *error = nil;
        NSFileManager *fileManager = [[NSFileManager alloc] init];
        if ([fileManager fileExistsAtPath:dataPath]) {
            [fileManager removeItemAtPath:dataPath error:&error];
        }
        [fileManager copyItemAtPath:[request downloadDestinationPath] toPath:dataPath error:&error];
        [fileManager release];
    }

    [[self accessLock] unlock];
}

- (NSDictionary *)cachedResponseHeadersForURL:(NSURL *)url
{
    NSString *path = [self pathToCachedResponseHeadersForURL:url];
    if (path) {
        return [NSDictionary dictionaryWithContentsOfFile:path];
    }
    return nil;
}

- (NSData *)cachedResponseDataForURL:(NSURL *)url
{
    NSString *path = [self pathToCachedResponseDataForURL:url];
    if (path) {
        return [NSData dataWithContentsOfFile:path];
    }
    return nil;
}

- (NSString *)pathToCachedResponseDataForURL:(NSURL *)url
{
    NSString *extension = [[url path] pathExtension];
    if (![extension length] || [[[self class] fileExtensionsToHandleAsHTML] containsObject:[extension lowercaseString]]) {
        extension = @"html";
    }
    return [self pathToFile:[[[self class] keyForURL:url] stringByAppendingPathExtension:extension]];
}

+ (NSArray *)fileExtensionsToHandleAsHTML
{
    return fileExtensionsToHandleAsHTML;
}

- (NSString *)pathToCachedResponseHeadersForURL:(NSURL *)url
{
    return [self pathToFile:[[[self class] keyForURL:url] stringByAppendingPathExtension:@"cachedheaders"]];
}

- (NSString *)pathToFile:(NSString *)file
{
    [[self accessLock] lock];
    if (![self storagePath]) {
        [[self accessLock] unlock];
        return nil;
    }

    NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];

    NSString *dataPath = [[[self storagePath] stringByAppendingPathComponent:@"SessionStore"]
                          stringByAppendingPathComponent:file];
    if ([fileManager fileExistsAtPath:dataPath]) {
        [[self accessLock] unlock];
        return dataPath;
    }

    dataPath = [[[self storagePath] stringByAppendingPathComponent:@"PermanentStore"]
                stringByAppendingPathComponent:file];
    if ([fileManager fileExistsAtPath:dataPath]) {
        [[self accessLock] unlock];
        return dataPath;
    }

    [[self accessLock] unlock];
    return nil;
}

- (NSString *)pathToStoreCachedResponseDataForRequest:(ASIHTTPRequest *)request
{
    [[self accessLock] lock];
    if (![self storagePath]) {
        [[self accessLock] unlock];
        return nil;
    }

    NSString *path = [[self storagePath] stringByAppendingPathComponent:
                      ([request cacheStoragePolicy] == ASICacheForSessionDurationCacheStoragePolicy
                       ? @"SessionStore" : @"PermanentStore")];

    NSString *extension = [[[request url] path] pathExtension];
    if (![extension length] || [[[self class] fileExtensionsToHandleAsHTML] containsObject:[extension lowercaseString]]) {
        extension = @"html";
    }

    path = [path stringByAppendingPathComponent:
            [[[self class] keyForURL:[request url]] stringByAppendingPathExtension:extension]];
    [[self accessLock] unlock];
    return path;
}

- (NSString *)pathToStoreCachedResponseHeadersForRequest:(ASIHTTPRequest *)request
{
    [[self accessLock] lock];
    if (![self storagePath]) {
        [[self accessLock] unlock];
        return nil;
    }

    NSString *path = [[self storagePath] stringByAppendingPathComponent:
                      ([request cacheStoragePolicy] == ASICacheForSessionDurationCacheStoragePolicy
                       ? @"SessionStore" : @"PermanentStore")];

    path = [path stringByAppendingPathComponent:
            [[[self class] keyForURL:[request url]] stringByAppendingPathExtension:@"cachedheaders"]];
    [[self accessLock] unlock];
    return path;
}

- (void)removeCachedDataForURL:(NSURL *)url
{
    [[self accessLock] lock];
    if (![self storagePath]) {
        [[self accessLock] unlock];
        return;
    }

    NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];

    NSString *path = [self pathToCachedResponseHeadersForURL:url];
    if (path) {
        [fileManager removeItemAtPath:path error:nil];
    }

    path = [self pathToCachedResponseDataForURL:url];
    if (path) {
        [fileManager removeItemAtPath:path error:nil];
    }

    [[self accessLock] unlock];
}

- (void)removeCachedDataForRequest:(ASIHTTPRequest *)request
{
    [self removeCachedDataForURL:[request url]];
}

- (BOOL)isCachedDataCurrentForRequest:(ASIHTTPRequest *)request
{
    [[self accessLock] lock];
    if (![self storagePath]) {
        [[self accessLock] unlock];
        return NO;
    }

    NSDictionary *cachedHeaders = [self cachedResponseHeadersForURL:[request url]];
    if (!cachedHeaders) {
        [[self accessLock] unlock];
        return NO;
    }

    NSString *dataPath = [self pathToCachedResponseDataForURL:[request url]];
    if (!dataPath) {
        [[self accessLock] unlock];
        return NO;
    }

    if ([request responseStatusCode] == 304) {
        [[self accessLock] unlock];
        return YES;
    }

    if ([request responseHeaders] && [request complete]) {
        for (NSString *header in [NSArray arrayWithObjects:@"Etag", @"Last-Modified", @"ETag", nil]) {
            NSString *responseHeader = [[request responseHeaders] objectForKey:header];
            NSString *cachedHeader = [cachedHeaders objectForKey:header];
            if ((responseHeader || cachedHeader) && ![responseHeader isEqualToString:cachedHeader]) {
                [[self accessLock] unlock];
                return NO;
            }
        }
    }

    if ([self shouldRespectCacheControlHeaders]) {
        NSNumber *expires = [cachedHeaders objectForKey:@"X-ASIHTTPRequest-Expires"];
        if (expires) {
            if ([[NSDate dateWithTimeIntervalSince1970:[expires doubleValue]] timeIntervalSinceNow] >= 0) {
                [[self accessLock] unlock];
                return YES;
            }
        }
        [[self accessLock] unlock];
        return NO;
    }

    [[self accessLock] unlock];
    return YES;
}

- (ASICachePolicy)defaultCachePolicy
{
    [[self accessLock] lock];
    ASICachePolicy cp = defaultCachePolicy;
    [[self accessLock] unlock];
    return cp;
}

- (void)setDefaultCachePolicy:(ASICachePolicy)cachePolicy
{
    [[self accessLock] lock];
    if (!cachePolicy) {
        defaultCachePolicy = ASIAskServerIfModifiedWhenStaleCachePolicy;
    } else {
        defaultCachePolicy = cachePolicy;
    }
    [[self accessLock] unlock];
}

- (void)clearCachedResponsesForStoragePolicy:(ASICacheStoragePolicy)storagePolicy
{
    [[self accessLock] lock];
    if (![self storagePath]) {
        [[self accessLock] unlock];
        return;
    }

    NSString *path = [[self storagePath] stringByAppendingPathComponent:
                      (storagePolicy == ASICacheForSessionDurationCacheStoragePolicy
                       ? @"SessionStore" : @"PermanentStore")];

    NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];

    BOOL isDirectory = NO;
    BOOL exists = [fileManager fileExistsAtPath:path isDirectory:&isDirectory];
    if (!exists || !isDirectory) {
        [[self accessLock] unlock];
        return;
    }

    NSError *error = nil;
    NSArray *cacheFiles = [fileManager contentsOfDirectoryAtPath:path error:&error];
    if (error) {
        [[self accessLock] unlock];
        [NSException raise:@"FailedToTraverseCacheDirectory"
                    format:@"Listing cache directory failed at path '%@'", path];
    }

    for (NSString *file in cacheFiles) {
        [fileManager removeItemAtPath:[path stringByAppendingPathComponent:file] error:&error];
        if (error) {
            [[self accessLock] unlock];
            [NSException raise:@"FailedToRemoveCacheFile"
                        format:@"Failed to remove cached data at path '%@'", path];
        }
    }

    [[self accessLock] unlock];
}

+ (BOOL)serverAllowsResponseCachingForRequest:(ASIHTTPRequest *)request
{
    NSString *cacheControl = [[[request responseHeaders] objectForKey:@"Cache-Control"] lowercaseString];
    if (cacheControl) {
        if ([cacheControl isEqualToString:@"no-cache"] || [cacheControl isEqualToString:@"no-store"]) {
            return NO;
        }
    }
    NSString *pragma = [[[request responseHeaders] objectForKey:@"Pragma"] lowercaseString];
    if (pragma) {
        if ([pragma isEqualToString:@"no-cache"]) {
            return NO;
        }
    }
    return YES;
}

+ (NSString *)keyForURL:(NSURL *)url
{
    NSString *urlString = [url absoluteString];
    if ([urlString length] == 0) {
        return nil;
    }

    if ([[urlString substringFromIndex:[urlString length] - 1] isEqualToString:@"/"]) {
        urlString = [urlString substringToIndex:[urlString length] - 1];
    }

    const char *cStr = [urlString UTF8String];
    unsigned char result[16];
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    CC_MD5(cStr, (CC_LONG)strlen(cStr), result);
#pragma clang diagnostic pop

    return [NSString stringWithFormat:@"%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
            result[0], result[1], result[2], result[3],
            result[4], result[5], result[6], result[7],
            result[8], result[9], result[10], result[11],
            result[12], result[13], result[14], result[15]];
}

- (BOOL)canUseCachedDataForRequest:(ASIHTTPRequest *)request
{
    if ([request cachePolicy] & ASIDoNotReadFromCacheCachePolicy) {
        return NO;
    }

    if ([request cachePolicy] & ASIDontLoadCachePolicy) {
        return YES;
    }

    NSDictionary *headers = [self cachedResponseHeadersForURL:[request url]];
    if (!headers) {
        return NO;
    }

    NSString *dataPath = [self pathToCachedResponseDataForURL:[request url]];
    if (!dataPath) {
        return NO;
    }

    if ([request cachePolicy] & ASIOnlyLoadIfNotCachedCachePolicy) {
        return YES;
    }

    if ([request complete] && ([request cachePolicy] & ASIFallbackToCacheIfLoadFailsCachePolicy)) {
        return YES;
    }

    if ([request cachePolicy] & ASIAskServerIfModifiedWhenStaleCachePolicy) {
        if ([self isCachedDataCurrentForRequest:request]) {
            return YES;
        }
    }

    if ([request cachePolicy] & ASIAskServerIfModifiedCachePolicy) {
        if ([request responseHeaders]) {
            if ([self isCachedDataCurrentForRequest:request]) {
                return YES;
            }
        }
    }

    return NO;
}

@end
