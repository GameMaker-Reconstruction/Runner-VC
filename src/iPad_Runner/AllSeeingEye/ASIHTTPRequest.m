#import "ASIHTTPRequest.h"
#import "ASIDataCompressor.h"
#import "ASIDataDecompressor.h"
#import "ASIInputStream.h"
#import <CoreServices/CoreServices.h>
#include <stdlib.h>
#include <string.h>

NSString *const NetworkRequestErrorDomain = @"ASIHTTPRequestErrorDomain";
NSString *const ASIHTTPRequestVersion = @"1.8";
const NSUInteger RedirectionLimit = 5;
unsigned long const ASIWWANBandwidthThrottleAmount = 14942;

static NSMutableArray *persistentConnectionsPool = nil;
static NSRecursiveLock *connectionsLock = nil;
static NSRecursiveLock *progressLock = nil;
static NSLock *bandwidthThrottlingLock = nil;
static NSRecursiveLock *sessionCookiesLock = nil;
static NSRecursiveLock *sessionCredentialsLock = nil;
static NSRecursiveLock *delegateAuthenticationLock = nil;
static NSMutableArray *bandwidthUsageTracker = nil;

static NSError *ASIRequestTimedOutError = nil;
static NSError *ASIAuthenticationError = nil;
static NSError *ASIRequestCancelledError = nil;
static NSError *ASIUnableToCreateRequestError = nil;
static NSError *ASITooMuchRedirectionError = nil;

static NSOperationQueue *sharedQueue = nil;
static NSUInteger nextRequestID = 0;
static NSDate *throttleWakeUpTime = nil;
static unsigned long maxBandwidthPerSecond = 0;
static unsigned long bandwidthUsedInLastSecond = 0;
static NSUInteger runningRequestCount = 0;
static BOOL shouldUpdateNetworkActivityIndicator = YES;
static NSTimeInterval defaultTimeOutSeconds = 10.0;

static NSMutableArray *sessionProxyCredentialsStore = nil;
static NSMutableArray *sessionCredentialsStore = nil;
static NSMutableArray *sessionCookies = nil;
static NSString *defaultUserAgent = nil;
static NSDate *bandwidthMeasurementDate = nil;
static unsigned long averageBandwidthUsedPerSecond = 0;
static id <ASICacheDelegate> defaultCache = nil;
static NSThread *networkThread = nil;

static NSDictionary *normalizeResponseHeaders(NSDictionary *rawHeaders)
{
    if (!rawHeaders) {
        return nil;
    }

    NSMutableDictionary *normalized = [NSMutableDictionary dictionaryWithDictionary:rawHeaders];
    static NSArray *canonicalKeys = nil;
    if (!canonicalKeys) {
        canonicalKeys = [[NSArray alloc] initWithObjects:
                         @"Content-Length",
                         @"Content-Type",
                         @"Content-Encoding",
                         @"Content-Range",
                         @"Location",
                         @"Cache-Control",
                         @"ETag",
                         @"Etag",
                         @"Last-Modified",
                         @"Expires",
                         @"Pragma",
                         @"Connection",
                         @"Keep-Alive",
                         @"Set-Cookie",
                         nil];
    }

    for (NSString *key in rawHeaders) {
        for (NSString *canonical in canonicalKeys) {
            if ([key caseInsensitiveCompare:canonical] == NSOrderedSame && ![key isEqualToString:canonical]) {
                if (![normalized objectForKey:canonical]) {
                    [normalized setObject:[rawHeaders objectForKey:key] forKey:canonical];
                }
            }
        }
    }
    return [NSDictionary dictionaryWithDictionary:normalized];
}

@interface ASIHTTPRequest () <NSURLSessionDelegate, NSURLSessionTaskDelegate, NSURLSessionDataDelegate> {
    NSURLSession *_urlSession;
    NSURLSessionDataTask *_urlSessionTask;
    BOOL _responseInflatedBySession;
    BOOL _countedInRunningRequests;
}

- (void)releaseBlocksOnMainThread;
+ (void)releaseBlocks:(NSArray *)blocks;
- (void)cancelOnRequestThread;
- (void)applyAuthorizationHeader;
- (void)applyCookieHeader;
- (void)buildRequestHeaders;
- (void)updatePartialDownloadSize;
- (void)startRequest;
- (void)updateStatus:(NSTimer *)timer;
- (void)performRedirect;
- (BOOL)shouldTimeOut;
- (void)checkRequestStatus;
- (void)cancelLoad;
- (void)updateProgressIndicators;
- (void)updateDownloadProgress;
- (void)updateUploadProgress;
- (void)incrementDownloadSizeBy:(long long)newLength;
- (void)incrementUploadSizeBy:(long long)newLength;
- (void)removeUploadProgressSoFar;
- (void)performBlockOnMainThread:(void (^)(void))block;
- (void)callBlock:(void (^)(void))block;
- (void)requestStarted;
- (void)requestRedirected;
- (void)requestReceivedResponseHeaders:(NSDictionary *)newResponseHeaders;
- (void)requestWillRedirectToURL:(NSURL *)newURL;
- (void)requestFinished;
- (void)reportFinished;
- (void)reportFailure;
- (void)passOnReceivedData:(NSData *)data;
- (void)readResponseHeaders;
- (BOOL)willRedirect;
- (void)parseStringEncodingFromHeaders;
- (void)saveProxyCredentialsToKeychain:(NSDictionary *)credentials;
- (void)saveCredentialsToKeychain:(NSDictionary *)credentials;
- (BOOL)applyProxyCredentials:(NSDictionary *)credentials;
- (BOOL)applyCredentials:(NSDictionary *)credentials;
- (NSDictionary *)findProxyCredentials;
- (NSDictionary *)findCredentials;
- (BOOL)showProxyAuthenticationDialog;
- (BOOL)willAskDelegateForProxyCredentials;
- (void)askDelegateForProxyCredentials;
- (BOOL)willAskDelegateForCredentials;
- (void)askDelegateForCredentials;
- (void)attemptToApplyProxyCredentialsAndResume;
- (BOOL)showAuthenticationDialog;
- (void)attemptToApplyCredentialsAndResume;
- (void)handleNetworkEvent:(CFStreamEventType)type;
- (BOOL)willAskDelegateToConfirmRedirect;
- (void)handleBytesAvailable;
- (void)handleStreamComplete;
- (void)markAsFinished;
- (void)useDataFromCache;
- (BOOL)retryUsingNewConnection;
- (void)handleStreamError;
- (void)destroyReadStream;
- (void)scheduleReadStream;
- (void)unscheduleReadStream;
- (BOOL)removeTemporaryDownloadFile;
- (BOOL)removeTemporaryUncompressedDownloadFile;
- (BOOL)removeTemporaryUploadFile;
- (BOOL)removeTemporaryCompressedUploadFile;
- (BOOL)configureProxies;
- (void)fetchPACFile;
- (void)stream:(NSStream *)aStream handleEvent:(NSStreamEvent)eventCode;
- (void)timeOutPACRead;
- (void)runPACScript:(NSString *)script;
- (void)finishedDownloadingPACFile:(ASIHTTPRequest *)theRequest;
- (NSDictionary *)findSessionProxyAuthenticationCredentials;
- (NSDictionary *)findSessionAuthenticationCredentials;
- (void)decrementRunningRequestCountIfNeeded;
- (void)cleanupSessionCancelling:(BOOL)shouldCancel;
+ (void)updateProgressIndicator:(id *)indicator withProgress:(unsigned long long)progress ofTotal:(unsigned long long)total callerToRetain:(id)caller;

@end

@implementation ASIHTTPRequest

@synthesize complete;
@synthesize responseCookies;
@synthesize responseStatusCode;
@synthesize lastActivityTime;
@synthesize partialDownloadSize;
@synthesize uploadBufferSize;
@synthesize postBodyWriteStream;
@synthesize postBodyReadStream;
@synthesize lastBytesRead;
@synthesize lastBytesSent;
@synthesize cancelledLock;
@synthesize fileDownloadOutputStream;
@synthesize inflatedFileDownloadOutputStream;
@synthesize authenticationRetryCount;
@synthesize proxyAuthenticationRetryCount;
@synthesize updatedProgress;
@synthesize needsRedirect;
@synthesize redirectCount;
@synthesize compressedPostBody;
@synthesize compressedPostBodyFilePath;
@synthesize authenticationRealm;
@synthesize proxyAuthenticationRealm;
@synthesize responseStatusMessage;
@synthesize inProgress;
@synthesize retryCount;
@synthesize willRetryRequest;
@synthesize connectionCanBeReused;
@synthesize connectionInfo;
@synthesize readStream;
@synthesize authenticationNeeded;
@synthesize readStreamIsScheduled;
@synthesize downloadComplete;
@synthesize requestID;
@synthesize runLoopMode;
@synthesize statusTimer;
@synthesize didUseCachedResponse;
@synthesize redirectURL;
@synthesize isPACFileRequest;
@synthesize PACFileRequest;
@synthesize PACFileReadStream;
@synthesize PACFileData;
@synthesize isSynchronous;

@synthesize username;
@synthesize password;
@synthesize userAgentString;
@synthesize domain;
@synthesize proxyUsername;
@synthesize proxyPassword;
@synthesize proxyDomain;
@synthesize proxyHost;
@synthesize proxyPort;
@synthesize proxyType;
@synthesize originalURL;
@synthesize useKeychainPersistence;
@synthesize useSessionPersistence;
@synthesize downloadDestinationPath;
@synthesize temporaryFileDownloadPath;
@synthesize temporaryUncompressedDataDownloadPath;
@synthesize didStartSelector;
@synthesize didReceiveResponseHeadersSelector;
@synthesize willRedirectSelector;
@synthesize didFinishSelector;
@synthesize didFailSelector;
@synthesize didReceiveDataSelector;
@synthesize error;
@synthesize responseHeaders;
@synthesize requestHeaders;
@synthesize requestCookies;
@synthesize useCookiePersistence;
@synthesize requestCredentials;
@synthesize proxyCredentials;
@synthesize rawResponseData;
@synthesize timeOutSeconds;
@synthesize postBody;
@synthesize contentLength;
@synthesize postLength;
@synthesize shouldResetDownloadProgress;
@synthesize shouldResetUploadProgress;
@synthesize mainRequest;
@synthesize showAccurateProgress;
@synthesize totalBytesRead;
@synthesize totalBytesSent;
@synthesize defaultResponseEncoding;
@synthesize responseEncoding;
@synthesize allowCompressedResponse;
@synthesize allowResumeForFileDownloads;
@synthesize userInfo;
@synthesize tag;
@synthesize postBodyFilePath;
@synthesize shouldStreamPostDataFromDisk;
@synthesize didCreateTemporaryPostDataFile;
@synthesize useHTTPVersionOne;
@synthesize shouldRedirect;
@synthesize validatesSecureCertificate;
@synthesize shouldCompressRequestBody;
@synthesize PACurl;
@synthesize authenticationScheme;
@synthesize proxyAuthenticationScheme;
@synthesize shouldPresentAuthenticationDialog;
@synthesize shouldPresentProxyAuthenticationDialog;
@synthesize shouldPresentCredentialsBeforeChallenge;
@synthesize haveBuiltRequestHeaders;
@synthesize haveBuiltPostBody;
@synthesize numberOfTimesToRetryOnTimeout;
@synthesize shouldAttemptPersistentConnection;
@synthesize persistentConnectionTimeoutSeconds;
@synthesize shouldUseRFC2616RedirectBehaviour;
@synthesize downloadCache;
@synthesize cachePolicy;
@synthesize cacheStoragePolicy;
@synthesize secondsToCache;
@synthesize clientCertificates;
@synthesize dataDecompressor;
@synthesize shouldWaitToInflateCompressedResponses;

+ (void)initialize
{
    if (self == [ASIHTTPRequest class]) {
        persistentConnectionsPool = [[NSMutableArray alloc] init];
        connectionsLock = [[NSRecursiveLock alloc] init];
        progressLock = [[NSRecursiveLock alloc] init];
        bandwidthThrottlingLock = [[NSLock alloc] init];
        sessionCookiesLock = [[NSRecursiveLock alloc] init];
        sessionCredentialsLock = [[NSRecursiveLock alloc] init];
        delegateAuthenticationLock = [[NSRecursiveLock alloc] init];
        bandwidthUsageTracker = [[NSMutableArray alloc] initWithCapacity:5];

        ASIRequestTimedOutError = [[NSError alloc] initWithDomain:NetworkRequestErrorDomain
                                                             code:ASIRequestTimedOutErrorType
                                                         userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                                   @"The request timed out", NSLocalizedDescriptionKey, nil]];
        ASIAuthenticationError = [[NSError alloc] initWithDomain:NetworkRequestErrorDomain
                                                            code:ASIAuthenticationErrorType
                                                        userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                                  @"Authentication needed", NSLocalizedDescriptionKey, nil]];
        ASIRequestCancelledError = [[NSError alloc] initWithDomain:NetworkRequestErrorDomain
                                                              code:ASIRequestCancelledErrorType
                                                          userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                                    @"The request was cancelled", NSLocalizedDescriptionKey, nil]];
        ASIUnableToCreateRequestError = [[NSError alloc] initWithDomain:NetworkRequestErrorDomain
                                                                   code:ASIUnableToCreateRequestErrorType
                                                               userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                                         @"Unable to create request (bad url?)", NSLocalizedDescriptionKey, nil]];
        ASITooMuchRedirectionError = [[NSError alloc] initWithDomain:NetworkRequestErrorDomain
                                                                code:ASITooMuchRedirectionErrorType
                                                            userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                                      @"The request failed because it redirected too many times", NSLocalizedDescriptionKey, nil]];

        sharedQueue = [[NSOperationQueue alloc] init];
        [sharedQueue setMaxConcurrentOperationCount:4];
    }
}

- (id)initWithURL:(NSURL *)newURL
{
    self = [self init];
    if (self) {
        [self setCancelledLock:[[[NSRecursiveLock alloc] init] autorelease]];
        [self setRequestMethod:@"GET"];
        [self setRunLoopMode:NSDefaultRunLoopMode];
        [self setShouldAttemptPersistentConnection:YES];
        [self setPersistentConnectionTimeoutSeconds:60.0];
        [self setShouldPresentCredentialsBeforeChallenge:YES];
        [self setShouldRedirect:YES];
        [self setShowAccurateProgress:YES];
        [self setShouldResetDownloadProgress:YES];
        [self setShouldResetUploadProgress:YES];
        [self setAllowCompressedResponse:YES];
        [self setShouldWaitToInflateCompressedResponses:YES];
        [self setDefaultResponseEncoding:NSISOLatin1StringEncoding];
        [self setShouldPresentProxyAuthenticationDialog:YES];
        [self setTimeOutSeconds:[ASIHTTPRequest defaultTimeOutSeconds]];
        [self setUseSessionPersistence:YES];
        [self setUseCookiePersistence:YES];
        [self setValidatesSecureCertificate:YES];
        [self setRequestCookies:[[[NSMutableArray alloc] init] autorelease]];

        [self setDidStartSelector:@selector(requestStarted:)];
        [self setDidReceiveResponseHeadersSelector:@selector(request:didReceiveResponseHeaders:)];
        [self setWillRedirectSelector:@selector(request:willRedirectToURL:)];
        [self setDidFinishSelector:@selector(requestFinished:)];
        [self setDidFailSelector:@selector(requestFailed:)];
        [self setDidReceiveDataSelector:@selector(request:didReceiveData:)];

        [self setURL:newURL];
        [self setDownloadCache:[[self class] defaultCache]];
    }
    return self;
}

+ (id)requestWithURL:(NSURL *)newURL
{
    return [[[self alloc] initWithURL:newURL] autorelease];
}

+ (id)requestWithURL:(NSURL *)newURL usingCache:(id <ASICacheDelegate>)cache
{
    return [self requestWithURL:newURL usingCache:cache andCachePolicy:ASIUseDefaultCachePolicy];
}

+ (id)requestWithURL:(NSURL *)newURL usingCache:(id <ASICacheDelegate>)cache andCachePolicy:(ASICachePolicy)policy
{
    ASIHTTPRequest *req = [[[self alloc] initWithURL:newURL] autorelease];
    [req setDownloadCache:cache];
    [req setCachePolicy:policy];
    return req;
}

- (void)dealloc
{
    [self setAuthenticationNeeded:ASINoAuthenticationNeeded];
    if (requestAuthentication) {
        CFRelease(requestAuthentication);
        requestAuthentication = NULL;
    }
    if (proxyAuthentication) {
        CFRelease(proxyAuthentication);
        proxyAuthentication = NULL;
    }
    if (request) {
        CFRelease(request);
        request = NULL;
    }
    if (clientCertificateIdentity) {
        CFRelease(clientCertificateIdentity);
        clientCertificateIdentity = NULL;
    }

    [self cancelLoad];

    [redirectURL release];
    [statusTimer invalidate];
    [statusTimer release];
    [queue release];
    [userInfo release];
    [postBody release];
    [compressedPostBody release];
    [error release];
    [requestHeaders release];
    [requestCookies release];
    [downloadDestinationPath release];
    [temporaryFileDownloadPath release];
    [temporaryUncompressedDataDownloadPath release];
    [fileDownloadOutputStream release];
    [inflatedFileDownloadOutputStream release];
    [username release];
    [password release];
    [domain release];
    [authenticationRealm release];
    [authenticationScheme release];
    [requestCredentials release];
    [proxyHost release];
    [proxyType release];
    [proxyUsername release];
    [proxyPassword release];
    [proxyDomain release];
    [proxyAuthenticationRealm release];
    [proxyAuthenticationScheme release];
    [proxyCredentials release];
    [url release];
    [originalURL release];
    [lastActivityTime release];
    [responseCookies release];
    [rawResponseData release];
    [responseHeaders release];
    [requestMethod release];
    [cancelledLock release];
    [postBodyFilePath release];
    [compressedPostBodyFilePath release];
    [postBodyWriteStream release];
    [postBodyReadStream release];
    [PACurl release];
    [clientCertificates release];
    [responseStatusMessage release];
    [connectionInfo release];
    [requestID release];
    [dataDecompressor release];
    [userAgentString release];
    [PACFileRequest release];
    [PACFileReadStream release];
    [PACFileData release];
    [readStream release];

    [self releaseBlocksOnMainThread];

    [super dealloc];
}

- (void)releaseBlocksOnMainThread
{
#if NS_BLOCKS_AVAILABLE
    NSMutableArray *blocks = [NSMutableArray array];
    if (completionBlock) {
        [blocks addObject:completionBlock];
        [completionBlock release];
        completionBlock = nil;
    }
    if (failureBlock) {
        [blocks addObject:failureBlock];
        [failureBlock release];
        failureBlock = nil;
    }
    if (startedBlock) {
        [blocks addObject:startedBlock];
        [startedBlock release];
        startedBlock = nil;
    }
    if (headersReceivedBlock) {
        [blocks addObject:headersReceivedBlock];
        [headersReceivedBlock release];
        headersReceivedBlock = nil;
    }
    if (bytesReceivedBlock) {
        [blocks addObject:bytesReceivedBlock];
        [bytesReceivedBlock release];
        bytesReceivedBlock = nil;
    }
    if (bytesSentBlock) {
        [blocks addObject:bytesSentBlock];
        [bytesSentBlock release];
        bytesSentBlock = nil;
    }
    if (downloadSizeIncrementedBlock) {
        [blocks addObject:downloadSizeIncrementedBlock];
        [downloadSizeIncrementedBlock release];
        downloadSizeIncrementedBlock = nil;
    }
    if (uploadSizeIncrementedBlock) {
        [blocks addObject:uploadSizeIncrementedBlock];
        [uploadSizeIncrementedBlock release];
        uploadSizeIncrementedBlock = nil;
    }
    if (dataReceivedBlock) {
        [blocks addObject:dataReceivedBlock];
        [dataReceivedBlock release];
        dataReceivedBlock = nil;
    }
    if (proxyAuthenticationNeededBlock) {
        [blocks addObject:proxyAuthenticationNeededBlock];
        [proxyAuthenticationNeededBlock release];
        proxyAuthenticationNeededBlock = nil;
    }
    if (authenticationNeededBlock) {
        [blocks addObject:authenticationNeededBlock];
        [authenticationNeededBlock release];
        authenticationNeededBlock = nil;
    }
    if (requestRedirectedBlock) {
        [blocks addObject:requestRedirectedBlock];
        [requestRedirectedBlock release];
        requestRedirectedBlock = nil;
    }

    if ([blocks count] > 0) {
        [[self class] performSelectorOnMainThread:@selector(releaseBlocks:)
                                       withObject:blocks
                                    waitUntilDone:[NSThread isMainThread]];
    }
#endif
}

+ (void)releaseBlocks:(NSArray *)blocks
{
    (void)blocks;
}

#pragma mark Request Headers and Post Body

- (void)addRequestHeader:(NSString *)header value:(NSString *)value
{
    if (!header || !value) {
        return;
    }
    if (!requestHeaders) {
        [self setRequestHeaders:[NSMutableDictionary dictionaryWithCapacity:1]];
    }
    [requestHeaders setObject:value forKey:header];
}

- (void)buildPostBody
{
    if ([self haveBuiltPostBody]) {
        return;
    }

    if ([self postBodyFilePath]) {
        if ([self postBodyWriteStream]) {
            [[self postBodyWriteStream] close];
            [self setPostBodyWriteStream:nil];
        }

        NSString *sourcePath = [self postBodyFilePath];
        if ([self shouldCompressRequestBody]) {
            if (![self compressedPostBodyFilePath]) {
                NSString *tempPath = [NSTemporaryDirectory() stringByAppendingPathComponent:
                                      [[NSProcessInfo processInfo] globallyUniqueString]];
                [self setCompressedPostBodyFilePath:tempPath];
                NSError *compressError = nil;
                if (![ASIDataCompressor compressDataFromFile:[self postBodyFilePath]
                                                      toFile:[self compressedPostBodyFilePath]
                                                       error:&compressError]) {
                    [self failWithError:compressError];
                    return;
                }
            }
            sourcePath = [self compressedPostBodyFilePath];
        }

        NSError *fileErr = nil;
        NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];
        NSDictionary *attrs = [fileManager attributesOfItemAtPath:sourcePath error:&fileErr];
        [self setPostLength:[attrs fileSize]];
        if (fileErr) {
            NSString *desc = [NSString stringWithFormat:@"Failed to get attributes for file at path '%@'", sourcePath];
            NSError *err = [NSError errorWithDomain:NetworkRequestErrorDomain
                                               code:ASIFileManagementError
                                           userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                     desc, NSLocalizedDescriptionKey,
                                                     fileErr, NSUnderlyingErrorKey,
                                                     nil]];
            [self failWithError:err];
            return;
        }
    } else {
        if ([self shouldCompressRequestBody] && [self postBody]) {
            NSError *compressError = nil;
            NSData *compressed = [ASIDataCompressor compressData:[self postBody] error:&compressError];
            if (compressError) {
                [self failWithError:compressError];
                return;
            }
            [self setCompressedPostBody:compressed];
            [self setPostLength:[[self compressedPostBody] length]];
        } else {
            [self setPostLength:[[self postBody] length]];
        }
    }

    if ([self postLength] > 0) {
        if ([[self requestMethod] isEqualToString:@"GET"] ||
            [[self requestMethod] isEqualToString:@"DELETE"] ||
            [[self requestMethod] isEqualToString:@"HEAD"]) {
            [self setRequestMethod:@"POST"];
        }
        [self addRequestHeader:@"Content-Length" value:[NSString stringWithFormat:@"%llu", [self postLength]]];
    }

    [self setHaveBuiltPostBody:YES];
}

- (void)setupPostBody
{
    if ([self shouldStreamPostDataFromDisk]) {
        if (![self postBodyFilePath]) {
            NSString *tempPath = [NSTemporaryDirectory() stringByAppendingPathComponent:
                                  [[NSProcessInfo processInfo] globallyUniqueString]];
            [self setPostBodyFilePath:tempPath];
            [self setDidCreateTemporaryPostDataFile:YES];
        }
        if (![self postBodyWriteStream]) {
            NSOutputStream *stream = [[[NSOutputStream alloc] initToFileAtPath:[self postBodyFilePath] append:NO] autorelease];
            [self setPostBodyWriteStream:stream];
            [[self postBodyWriteStream] open];
        }
    } else if (![self postBody]) {
        [self setPostBody:[[[NSMutableData alloc] init] autorelease]];
    }
}

- (void)appendPostData:(NSData *)data
{
    [self setupPostBody];
    if ([data length] == 0) {
        return;
    }

    if ([self shouldStreamPostDataFromDisk]) {
        const uint8_t *bytes = (const uint8_t *)[data bytes];
        NSUInteger total = [data length];
        NSUInteger written = 0;
        while (written < total) {
            NSInteger n = [[self postBodyWriteStream] write:(bytes + written) maxLength:(total - written)];
            if (n <= 0) {
                break;
            }
            written += (NSUInteger)n;
        }
    } else {
        [[self postBody] appendData:data];
    }
}

- (void)appendPostDataFromFile:(NSString *)file
{
    [self setupPostBody];
    NSInputStream *inputStream = [[[NSInputStream alloc] initWithFileAtPath:file] autorelease];
    [inputStream open];

    const NSUInteger bufSize = 262144;
    uint8_t *buffer = (uint8_t *)malloc(bufSize);
    if (buffer) {
        while ([inputStream hasBytesAvailable]) {
            NSInteger bytesRead = [inputStream read:buffer maxLength:bufSize];
            if (bytesRead <= 0) {
                break;
            }
            if ([self shouldStreamPostDataFromDisk]) {
                NSInteger written = 0;
                while (written < bytesRead) {
                    NSInteger n = [[self postBodyWriteStream] write:(buffer + written) maxLength:(NSUInteger)(bytesRead - written)];
                    if (n <= 0) {
                        break;
                    }
                    written += n;
                }
            } else {
                [[self postBody] appendBytes:buffer length:(NSUInteger)bytesRead];
            }
        }
        free(buffer);
    }

    [inputStream close];
}

#pragma mark Thread-Safe Accessors

- (NSString *)requestMethod
{
    [[self cancelledLock] lock];
    NSString *m = requestMethod;
    [[self cancelledLock] unlock];
    return m;
}

- (void)setRequestMethod:(NSString *)newMethod
{
    [[self cancelledLock] lock];
    if (requestMethod != newMethod) {
        [requestMethod release];
        requestMethod = [newMethod retain];
        if ([requestMethod isEqualToString:@"POST"] ||
            [requestMethod isEqualToString:@"PUT"] ||
            [postBody length] > 0 ||
            postBodyFilePath != nil) {
            [self setShouldAttemptPersistentConnection:NO];
        }
    }
    [[self cancelledLock] unlock];
}

- (NSURL *)url
{
    [[self cancelledLock] lock];
    NSURL *u = url;
    [[self cancelledLock] unlock];
    return u;
}

- (void)setURL:(NSURL *)newURL
{
    [[self cancelledLock] lock];
    if (![newURL isEqual:[self url]]) {
        [url release];
        url = [newURL retain];
        if (requestAuthentication) {
            CFRelease(requestAuthentication);
            requestAuthentication = NULL;
        }
        if (proxyAuthentication) {
            CFRelease(proxyAuthentication);
            proxyAuthentication = NULL;
        }
        if (request) {
            CFRelease(request);
            request = NULL;
        }
        [self setRedirectURL:nil];
    }
    [[self cancelledLock] unlock];
}

- (id)delegate
{
    [[self cancelledLock] lock];
    id d = delegate;
    [[self cancelledLock] unlock];
    return d;
}

- (void)setDelegate:(id)newDelegate
{
    [[self cancelledLock] lock];
    delegate = newDelegate;
    [[self cancelledLock] unlock];
}

- (id)queue
{
    [[self cancelledLock] lock];
    id q = queue;
    [[self cancelledLock] unlock];
    return q;
}

- (void)setQueue:(id)newQueue
{
    [[self cancelledLock] lock];
    if (queue != newQueue) {
        [queue release];
        queue = [newQueue retain];
    }
    [[self cancelledLock] unlock];
}

#pragma mark Cancellation

- (void)cancelOnRequestThread
{
    [[self cancelledLock] lock];
    if ([self isCancelled] || [self complete]) {
        [[self cancelledLock] unlock];
        return;
    }

    CFRetain(self);
    [self failWithError:ASIRequestCancelledError];
    [self setComplete:YES];
    [self cancelLoad];
    [self willChangeValueForKey:@"isCancelled"];
    cancelled = YES;
    [self didChangeValueForKey:@"isCancelled"];
    [[self cancelledLock] unlock];
    CFRelease(self);
}

- (void)cancel
{
    [self cancelOnRequestThread];
}

- (void)clearDelegatesAndCancel
{
    [[self cancelledLock] lock];
    [self setDelegate:nil];
    [self setQueue:nil];
    [self setDownloadProgressDelegate:nil];
    [self setUploadProgressDelegate:nil];
    [self releaseBlocksOnMainThread];
    [[self cancelledLock] unlock];
    [self cancel];
}

- (BOOL)isCancelled
{
    [[self cancelledLock] lock];
    BOOL c = cancelled;
    [[self cancelledLock] unlock];
    return c;
}

#pragma mark Response Data

- (NSString *)responseString
{
    NSData *data = [self responseData];
    if (!data) {
        return nil;
    }
    NSStringEncoding encoding = [self responseEncoding];
    if (encoding == 0) {
        encoding = [self defaultResponseEncoding];
    }
    NSString *result = [[[NSString alloc] initWithBytes:[data bytes] length:[data length] encoding:encoding] autorelease];
    if (!result && encoding != NSUTF8StringEncoding) {
        result = [[[NSString alloc] initWithBytes:[data bytes] length:[data length] encoding:NSUTF8StringEncoding] autorelease];
    }
    return result;
}

- (BOOL)isResponseCompressed
{
    NSString *encoding = [[self responseHeaders] objectForKey:@"Content-Encoding"];
    if (!encoding) {
        return NO;
    }
    return ([encoding rangeOfString:@"gzip" options:NSCaseInsensitiveSearch].location != NSNotFound);
}

- (NSData *)responseData
{
    if ([self isResponseCompressed] &&
        [self shouldWaitToInflateCompressedResponses] &&
        !_responseInflatedBySession &&
        [self rawResponseData]) {
        return [ASIDataDecompressor uncompressData:[self rawResponseData] error:nil];
    }
    return [self rawResponseData];
}

#pragma mark Execution Lifecycle

- (void)startSynchronous
{
    [self setSynchronous:YES];
    [self setRunLoopMode:NSDefaultRunLoopMode];
    [self setInProgress:YES];

    if (![self isCancelled] && ![self complete]) {
        [self main];
        while (!complete) {
            [[NSRunLoop currentRunLoop] runMode:[self runLoopMode]
                                     beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.02]];
        }
    }

    [self setInProgress:NO];
}

- (void)start
{
    if ([self isCancelled]) {
        [self markAsFinished];
        return;
    }
    [self willChangeValueForKey:@"isExecuting"];
    [self setInProgress:YES];
    [self didChangeValueForKey:@"isExecuting"];
    [self main];
}

- (void)startAsynchronous
{
    [sharedQueue addOperation:self];
}

- (BOOL)isConcurrent
{
    return YES;
}

- (BOOL)isAsynchronous
{
    return YES;
}

- (BOOL)isFinished
{
    return finished;
}

- (BOOL)isExecuting
{
    return [self inProgress];
}

- (void)main
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    [[self cancelledLock] lock];

    if ([self error] != nil) {
        [self setComplete:YES];
        [self markAsFinished];
        [[self cancelledLock] unlock];
        [pool drain];
        return;
    }

    [self setComplete:NO];
    [self setDidUseCachedResponse:NO];

    if (![self url]) {
        [self failWithError:ASIUnableToCreateRequestError];
        [[self cancelledLock] unlock];
        [pool drain];
        return;
    }

    if (![self mainRequest]) {
        [self buildPostBody];
        if ([self error] != nil) {
            [[self cancelledLock] unlock];
            [pool drain];
            return;
        }
    }

    if (![[self requestMethod] isEqualToString:@"GET"]) {
        [self setDownloadCache:nil];
    }

    if ([self mainRequest]) {
        [[self mainRequest] buildRequestHeaders];
    }
    [self buildRequestHeaders];

    if ([self downloadCache]) {
        if ([self cachePolicy] == ASIUseDefaultCachePolicy) {
            [self setCachePolicy:[[self downloadCache] defaultCachePolicy]];
        }
        if ([[self downloadCache] canUseCachedDataForRequest:self]) {
            [self useDataFromCache];
            [[self cancelledLock] unlock];
            [pool drain];
            return;
        }
        if ([self cachePolicy] & (ASIAskServerIfModifiedWhenStaleCachePolicy | ASIAskServerIfModifiedCachePolicy)) {
            NSDictionary *cachedHeaders = [[self downloadCache] cachedResponseHeadersForURL:[self url]];
            if (cachedHeaders) {
                NSString *etag = [cachedHeaders objectForKey:@"Etag"];
                if (etag) {
                    [self addRequestHeader:@"If-None-Match" value:etag];
                }
                etag = [cachedHeaders objectForKey:@"ETag"];
                if (etag) {
                    [self addRequestHeader:@"If-None-Match" value:etag];
                }
                NSString *lastMod = [cachedHeaders objectForKey:@"Last-Modified"];
                if (lastMod) {
                    [self addRequestHeader:@"If-Modified-Since" value:lastMod];
                }
            }
        }
    }

    [self applyAuthorizationHeader];

    if ([self configureProxies]) {
        [self startRequest];
    }

    [[self cancelledLock] unlock];
    [pool drain];
}

- (void)applyAuthorizationHeader
{
    if (![self shouldPresentCredentialsBeforeChallenge]) {
        return;
    }

    if ([[self requestHeaders] objectForKey:@"Authorization"] != nil) {
        return;
    }

    if ([self username] && [self password] &&
        ([self authenticationScheme] == nil ||
         [[self authenticationScheme] isEqualToString:(NSString *)kCFHTTPAuthenticationSchemeBasic])) {
        [self addBasicAuthenticationHeaderWithUsername:[self username] andPassword:[self password]];
    } else if ([self useSessionPersistence]) {
        NSDictionary *creds = [self findSessionAuthenticationCredentials];
        if (creds) {
            NSDictionary *credDict = [creds objectForKey:@"Credentials"];
            NSString *u = [credDict objectForKey:(NSString *)kCFHTTPAuthenticationUsername];
            NSString *p = [credDict objectForKey:(NSString *)kCFHTTPAuthenticationPassword];
            if (u && p) {
                [self addBasicAuthenticationHeaderWithUsername:u andPassword:p];
            }
        }
    }
}

- (void)applyCookieHeader
{
    if ([self useCookiePersistence]) {
        NSArray *cookies = [[NSHTTPCookieStorage sharedHTTPCookieStorage] cookiesForURL:[[self url] absoluteURL]];
        if (cookies) {
            [[self requestCookies] addObjectsFromArray:cookies];
        }
    }

    NSArray *cookiesToSend = [self mainRequest] ? [[self mainRequest] requestCookies] : [self requestCookies];
    if ([cookiesToSend count] > 0) {
        NSDictionary *cookieHeaders = [NSHTTPCookie requestHeaderFieldsWithCookies:cookiesToSend];
        NSString *cookieValue = [cookieHeaders objectForKey:@"Cookie"];
        if (cookieValue) {
            [self addRequestHeader:@"Cookie" value:cookieValue];
        }
    }
}

- (void)buildRequestHeaders
{
    if ([self haveBuiltRequestHeaders]) {
        return;
    }

    NSString *ua = [self userAgentString];
    if (!ua) {
        ua = [[self class] defaultUserAgentString];
    }
    if (ua && ![[self requestHeaders] objectForKey:@"User-Agent"]) {
        [self addRequestHeader:@"User-Agent" value:ua];
    }

    if ([self allowCompressedResponse]) {
        if (![[self requestHeaders] objectForKey:@"Accept-Encoding"]) {
            [self addRequestHeader:@"Accept-Encoding" value:@"gzip"];
        }
    }

    if ([self shouldCompressRequestBody] && [self postLength] > 0) {
        [self addRequestHeader:@"Content-Encoding" value:@"gzip"];
    }

    [self updatePartialDownloadSize];
    if ([self partialDownloadSize] > 0) {
        [self addRequestHeader:@"Range" value:[NSString stringWithFormat:@"bytes=%llu-", [self partialDownloadSize]]];
    }

    [self applyCookieHeader];
    [self setHaveBuiltRequestHeaders:YES];
}

- (void)updatePartialDownloadSize
{
    if ([self allowResumeForFileDownloads] && [self temporaryFileDownloadPath]) {
        NSFileManager *fm = [[[NSFileManager alloc] init] autorelease];
        if ([fm fileExistsAtPath:[self temporaryFileDownloadPath]]) {
            NSDictionary *attrs = [fm attributesOfItemAtPath:[self temporaryFileDownloadPath] error:nil];
            [self setPartialDownloadSize:[attrs fileSize]];
            return;
        }
    }
    [self setPartialDownloadSize:0];
}

- (void)decrementRunningRequestCountIfNeeded
{
    [connectionsLock lock];
    if (_countedInRunningRequests) {
        _countedInRunningRequests = NO;
        if (runningRequestCount > 0) {
            runningRequestCount--;
        }
        if (runningRequestCount == 0 && shouldUpdateNetworkActivityIndicator) {
            [[self class] performSelectorOnMainThread:@selector(hideNetworkActivityIndicatorAfterDelay)
                                           withObject:nil
                                        waitUntilDone:NO];
        }
    }
    [connectionsLock unlock];
}

- (void)cleanupSessionCancelling:(BOOL)shouldCancel
{
    if (_urlSessionTask) {
        if (shouldCancel) {
            [_urlSessionTask cancel];
        }
        [_urlSessionTask release];
        _urlSessionTask = nil;
    }
    if (_urlSession) {
        if (shouldCancel) {
            [_urlSession invalidateAndCancel];
        } else {
            [_urlSession finishTasksAndInvalidate];
        }
        [_urlSession release];
        _urlSession = nil;
    }
    [self decrementRunningRequestCountIfNeeded];
}

- (void)startRequest
{
    [[self cancelledLock] lock];

    if ([self isCancelled] || [self complete]) {
        [[self cancelledLock] unlock];
        return;
    }

    [self cleanupSessionCancelling:YES];

    [self setDownloadComplete:NO];
    [self setNeedsRedirect:NO];
    [self setUpdatedProgress:NO];
    [self setTotalBytesRead:0];
    [self setTotalBytesSent:0];
    [self setLastBytesRead:0];
    [self setLastBytesSent:0];
    [self setResponseHeaders:nil];
    [self setResponseStatusCode:0];
    [self setResponseStatusMessage:nil];
    _responseInflatedBySession = NO;

    NSURL *targetURL = [self url];
    if (!targetURL) {
        [self failWithError:ASIUnableToCreateRequestError];
        [[self cancelledLock] unlock];
        return;
    }

    if (![self originalURL]) {
        [self setOriginalURL:targetURL];
    }

    [connectionsLock lock];
    nextRequestID++;
    [self setRequestID:[NSNumber numberWithUnsignedInteger:nextRequestID]];
    [connectionsLock unlock];

    NSMutableURLRequest *urlRequest = [NSMutableURLRequest requestWithURL:targetURL
                                                              cachePolicy:NSURLRequestReloadIgnoringLocalCacheData
                                                          timeoutInterval:([self timeOutSeconds] > 0.0 ? [self timeOutSeconds] : 60.0)];
    [urlRequest setHTTPMethod:[self requestMethod] ? [self requestMethod] : @"GET"];

    for (NSString *headerKey in [self requestHeaders]) {
        NSString *headerVal = [[self requestHeaders] objectForKey:headerKey];
        if (headerKey && headerVal) {
            [urlRequest setValue:headerVal forHTTPHeaderField:headerKey];
        }
    }

    if (![self allowCompressedResponse]) {
        [urlRequest setValue:@"identity" forHTTPHeaderField:@"Accept-Encoding"];
    }

    if ([self postLength] > 0) {
        if ([self postBodyFilePath]) {
            NSString *bodyPath = ([self shouldCompressRequestBody] && [self compressedPostBodyFilePath])
                                 ? [self compressedPostBodyFilePath]
                                 : [self postBodyFilePath];
            NSInputStream *bodyStream = [NSInputStream inputStreamWithFileAtPath:bodyPath];
            if (bodyStream) {
                [urlRequest setHTTPBodyStream:bodyStream];
            }
        } else if ([self shouldCompressRequestBody] && [self compressedPostBody]) {
            [urlRequest setHTTPBody:[self compressedPostBody]];
        } else if ([self postBody]) {
            [urlRequest setHTTPBody:[self postBody]];
        }
    }

    NSURLSessionConfiguration *config = [NSURLSessionConfiguration ephemeralSessionConfiguration];
    config.timeoutIntervalForRequest = ([self timeOutSeconds] > 0.0 ? [self timeOutSeconds] : 60.0);
    config.timeoutIntervalForResource = 0.0;
    config.URLCache = nil;
    config.requestCachePolicy = NSURLRequestReloadIgnoringLocalCacheData;
    config.HTTPShouldSetCookies = [self useCookiePersistence];
    config.HTTPCookieStorage = [self useCookiePersistence] ? [NSHTTPCookieStorage sharedHTTPCookieStorage] : nil;

    if ([self proxyHost] && [self proxyPort] > 0) {
        NSMutableDictionary *proxyDict = [NSMutableDictionary dictionary];
        [proxyDict setObject:[NSNumber numberWithInt:1] forKey:(id)kCFNetworkProxiesHTTPEnable];
        [proxyDict setObject:[self proxyHost] forKey:(id)kCFNetworkProxiesHTTPProxy];
        [proxyDict setObject:[NSNumber numberWithInt:[self proxyPort]] forKey:(id)kCFNetworkProxiesHTTPPort];
        [proxyDict setObject:[NSNumber numberWithInt:1] forKey:(id)kCFNetworkProxiesHTTPSEnable];
        [proxyDict setObject:[self proxyHost] forKey:(id)kCFNetworkProxiesHTTPSProxy];
        [proxyDict setObject:[NSNumber numberWithInt:[self proxyPort]] forKey:(id)kCFNetworkProxiesHTTPSPort];
        config.connectionProxyDictionary = proxyDict;
    }

    NSOperationQueue *delegateQueue = [[[NSOperationQueue alloc] init] autorelease];
    [delegateQueue setMaxConcurrentOperationCount:1];

    _urlSession = [[NSURLSession sessionWithConfiguration:config delegate:self delegateQueue:delegateQueue] retain];
    _urlSessionTask = [[_urlSession dataTaskWithRequest:urlRequest] retain];

    [connectionsLock lock];
    if (!_countedInRunningRequests) {
        _countedInRunningRequests = YES;
        runningRequestCount++;
        if (shouldUpdateNetworkActivityIndicator) {
            [[self class] showNetworkActivityIndicator];
        }
    }
    [connectionsLock unlock];

    [self setLastActivityTime:[NSDate date]];

    [self performSelectorOnMainThread:@selector(requestStarted)
                           withObject:nil
                        waitUntilDone:[NSThread isMainThread]];

    [_urlSessionTask resume];

    [[self cancelledLock] unlock];
}

#pragma mark NSURLSessionDelegate / NSURLSessionDataDelegate

- (void)URLSession:(NSURLSession *)session
          dataTask:(NSURLSessionDataTask *)dataTask
didReceiveResponse:(NSURLResponse *)response
 completionHandler:(void (^)(NSURLSessionResponseDisposition disposition))completionHandler
{
    (void)session;
    (void)dataTask;

    CFRetain(self);
    [[self cancelledLock] lock];

    if ([self isCancelled] || [self complete]) {
        [[self cancelledLock] unlock];
        completionHandler(NSURLSessionResponseCancel);
        CFRelease(self);
        return;
    }

    [self setLastActivityTime:[NSDate date]];
    [self setAuthenticationNeeded:ASINoAuthenticationNeeded];

    if ([response isKindOfClass:[NSHTTPURLResponse class]]) {
        NSHTTPURLResponse *httpResponse = (NSHTTPURLResponse *)response;
        NSDictionary *headers = normalizeResponseHeaders([httpResponse allHeaderFields]);
        [self setResponseHeaders:headers];
        [self setResponseStatusCode:(int)[httpResponse statusCode]];
        [self setResponseStatusMessage:[NSHTTPURLResponse localizedStringForStatusCode:[httpResponse statusCode]]];
        _responseInflatedBySession = [self allowCompressedResponse];
    } else {
        [self setResponseHeaders:[NSDictionary dictionary]];
        [self setResponseStatusCode:200];
        [self setResponseStatusMessage:@"OK"];
        _responseInflatedBySession = NO;
    }

    if ([self downloadCache] && [[self downloadCache] canUseCachedDataForRequest:self]) {
        [[self downloadCache] updateExpiryForRequest:self maxAge:[self secondsToCache]];
        [self setDidUseCachedResponse:YES];
        [[self cancelledLock] unlock];
        completionHandler(NSURLSessionResponseCancel);
        [self cleanupSessionCancelling:NO];
        [[self cancelledLock] lock];
        [self useDataFromCache];
        [[self cancelledLock] unlock];
        CFRelease(self);
        return;
    }

    if ([self responseStatusCode] == 401) {
        [self setAuthenticationNeeded:ASIHTTPAuthenticationNeeded];
    } else if ([self responseStatusCode] == 407) {
        [self setAuthenticationNeeded:ASIProxyAuthenticationNeeded];
    }

    if ([self authenticationNeeded] == ASINoAuthenticationNeeded &&
        [[self authenticationScheme] isEqualToString:(NSString *)kCFHTTPAuthenticationSchemeBasic] &&
        [self username] && [self password] && [self useSessionPersistence]) {
        NSMutableDictionary *credDict = [NSMutableDictionary dictionaryWithCapacity:2];
        [credDict setObject:[self username] forKey:(NSString *)kCFHTTPAuthenticationUsername];
        [credDict setObject:[self password] forKey:(NSString *)kCFHTTPAuthenticationPassword];
        NSMutableDictionary *entry = [NSMutableDictionary dictionary];
        [entry setObject:credDict forKey:@"Credentials"];
        if ([self url]) {
            [entry setObject:[self url] forKey:@"URL"];
        }
        [entry setObject:(NSString *)kCFHTTPAuthenticationSchemeBasic forKey:@"AuthenticationScheme"];
        [[self class] storeAuthenticationCredentialsInSessionStore:entry];
    }

    [self parseStringEncodingFromHeaders];

    if ([self responseHeaders] && [self url]) {
        NSArray *cookies = [NSHTTPCookie cookiesWithResponseHeaderFields:[self responseHeaders] forURL:[self url]];
        [self setResponseCookies:cookies];
        if ([self useCookiePersistence] && cookies) {
            [[NSHTTPCookieStorage sharedHTTPCookieStorage] setCookies:cookies forURL:[self url] mainDocumentURL:nil];
            for (NSHTTPCookie *cookie in cookies) {
                [ASIHTTPRequest addSessionCookie:cookie];
            }
        }
    }

    ASIHTTPRequest *targetReq = [self mainRequest] ? [self mainRequest] : self;
    NSString *contentLengthHeader = [[self responseHeaders] objectForKey:@"Content-Length"];
    unsigned long long parsedLength = 0;
    if (contentLengthHeader) {
        parsedLength = strtoull([contentLengthHeader UTF8String], NULL, 10);
    } else if ([response expectedContentLength] > 0) {
        parsedLength = (unsigned long long)[response expectedContentLength];
    }

    if (parsedLength > 0) {
        if ([self mainRequest] && parsedLength == 20 && [self allowCompressedResponse] &&
            [self showAccurateProgress] && [self shouldResetDownloadProgress]) {
            [[self mainRequest] setShowAccurateProgress:NO];
            [[self mainRequest] incrementDownloadSizeBy:1];
        } else {
            [targetReq setContentLength:parsedLength];
            if ([self showAccurateProgress] && [self shouldResetDownloadProgress]) {
                [targetReq incrementDownloadSizeBy:(long long)([targetReq contentLength] + [targetReq partialDownloadSize])];
            }
        }
    } else if ([self showAccurateProgress] && [self shouldResetDownloadProgress]) {
        [targetReq setShowAccurateProgress:NO];
        [targetReq incrementDownloadSizeBy:1];
    }

    if (![self downloadDestinationPath]) {
        [self setRawResponseData:[NSMutableData data]];
    }

    NSDictionary *headersCopy = [[[self responseHeaders] copy] autorelease];
    [self performSelectorOnMainThread:@selector(requestReceivedResponseHeaders:)
                           withObject:headersCopy
                        waitUntilDone:[NSThread isMainThread]];

    [[self cancelledLock] unlock];
    completionHandler(NSURLSessionResponseAllow);
    CFRelease(self);
}

- (void)URLSession:(NSURLSession *)session
          dataTask:(NSURLSessionDataTask *)dataTask
    didReceiveData:(NSData *)data
{
    (void)session;
    (void)dataTask;

    [[self cancelledLock] lock];

    if ([self isCancelled] || [self complete] || [data length] == 0) {
        [[self cancelledLock] unlock];
        return;
    }

    [self setTotalBytesRead:[self totalBytesRead] + [data length]];
    [self setLastActivityTime:[NSDate date]];
    [ASIHTTPRequest incrementBandwidthUsedInLastSecond:(unsigned long)[data length]];

    BOOL delegateHandlesData = ([[self delegate] respondsToSelector:[self didReceiveDataSelector]]);
#if NS_BLOCKS_AVAILABLE
    if (dataReceivedBlock != nil) {
        delegateHandlesData = YES;
    }
#endif

    if (delegateHandlesData) {
        NSData *chunk = [[data copy] autorelease];
        [self performSelectorOnMainThread:@selector(passOnReceivedData:)
                               withObject:chunk
                            waitUntilDone:[NSThread isMainThread]];
    } else if ([self downloadDestinationPath]) {
        if (![self fileDownloadOutputStream]) {
            BOOL shouldAppend = NO;
            if ([self temporaryFileDownloadPath]) {
                if ([self allowResumeForFileDownloads] && [[self requestHeaders] objectForKey:@"Range"]) {
                    if ([[self responseHeaders] objectForKey:@"Content-Range"]) {
                        shouldAppend = YES;
                    } else {
                        [self incrementDownloadSizeBy:-(long long)[self partialDownloadSize]];
                        [self setPartialDownloadSize:0];
                    }
                }
            } else {
                NSString *tempPath = [NSTemporaryDirectory() stringByAppendingPathComponent:
                                      [[NSProcessInfo processInfo] globallyUniqueString]];
                [self setTemporaryFileDownloadPath:tempPath];
            }

            NSOutputStream *stream = [[[NSOutputStream alloc] initToFileAtPath:[self temporaryFileDownloadPath]
                                                                        append:shouldAppend] autorelease];
            [self setFileDownloadOutputStream:stream];
            [[self fileDownloadOutputStream] open];
        }

        const uint8_t *bytes = (const uint8_t *)[data bytes];
        NSUInteger total = [data length];
        NSUInteger written = 0;
        while (written < total) {
            NSInteger n = [[self fileDownloadOutputStream] write:(bytes + written) maxLength:(total - written)];
            if (n <= 0) {
                break;
            }
            written += (NSUInteger)n;
        }
    } else {
        if (![self rawResponseData]) {
            [self setRawResponseData:[NSMutableData data]];
        }
        [[self rawResponseData] appendData:data];
    }

    [self updateDownloadProgress];
    [[self cancelledLock] unlock];
}

- (void)URLSession:(NSURLSession *)session
              task:(NSURLSessionTask *)task
   didSendBodyData:(int64_t)bytesSent
    totalBytesSent:(int64_t)totalBytesSentParam
totalBytesExpectedToSend:(int64_t)totalBytesExpectedToSend
{
    (void)session;
    (void)task;
    (void)totalBytesExpectedToSend;

    [[self cancelledLock] lock];
    if (![self isCancelled] && ![self complete]) {
        [self setLastBytesSent:[self totalBytesSent]];
        [self setTotalBytesSent:(unsigned long long)totalBytesSentParam];
        [self setLastActivityTime:[NSDate date]];
        if (bytesSent > 0) {
            [ASIHTTPRequest incrementBandwidthUsedInLastSecond:(unsigned long)bytesSent];
        }
        [self updateUploadProgress];
    }
    [[self cancelledLock] unlock];
}

- (void)URLSession:(NSURLSession *)session
              task:(NSURLSessionTask *)task
willPerformHTTPRedirection:(NSHTTPURLResponse *)response
        newRequest:(NSURLRequest *)newRequest
 completionHandler:(void (^)(NSURLRequest *))completionHandler
{
    (void)session;
    (void)task;

    [[self cancelledLock] lock];

    if ([self isCancelled] || [self complete]) {
        [[self cancelledLock] unlock];
        completionHandler(nil);
        return;
    }

    NSDictionary *headers = normalizeResponseHeaders([response allHeaderFields]);
    [self setResponseHeaders:headers];
    [self setResponseStatusCode:(int)[response statusCode]];
    [self setResponseStatusMessage:[NSHTTPURLResponse localizedStringForStatusCode:[response statusCode]]];

    if (![self shouldRedirect]) {
        [[self cancelledLock] unlock];
        completionHandler(nil);
        return;
    }

    int nextRedirectCount = [self redirectCount] + 1;
    [self setRedirectCount:nextRedirectCount];
    if (nextRedirectCount > (int)RedirectionLimit) {
        [self failWithError:ASITooMuchRedirectionError];
        [[self cancelledLock] unlock];
        completionHandler(nil);
        return;
    }

    if (![self originalURL]) {
        [self setOriginalURL:[self url]];
    }

    [self performSelectorOnMainThread:@selector(requestRedirected)
                           withObject:nil
                        waitUntilDone:[NSThread isMainThread]];

    NSURL *targetRedirectURL = [newRequest URL];
    [self setRedirectURL:targetRedirectURL];

    if ([self willAskDelegateToConfirmRedirect]) {
        [self setNeedsRedirect:YES];
        [[self cancelledLock] unlock];
        completionHandler(nil);
        return;
    }

    NSMutableURLRequest *redirectRequest = [[newRequest mutableCopy] autorelease];
    int statusCode = (int)[response statusCode];
    if (statusCode != 307 && (statusCode == 303 || ![self shouldUseRFC2616RedirectBehaviour])) {
        [self setRequestMethod:@"GET"];
        [self setPostBody:nil];
        [self setPostLength:0];
        [redirectRequest setHTTPMethod:@"GET"];
        [redirectRequest setHTTPBody:nil];
        [redirectRequest setHTTPBodyStream:nil];
    }

    [self setURL:targetRedirectURL];
    [self setRedirectURL:nil];

    [[self cancelledLock] unlock];
    completionHandler(redirectRequest);
}

- (void)URLSession:(NSURLSession *)session
              task:(NSURLSessionTask *)task
didReceiveChallenge:(NSURLAuthenticationChallenge *)challenge
 completionHandler:(void (^)(NSURLSessionAuthChallengeDisposition disposition, NSURLCredential *credential))completionHandler
{
    (void)session;
    (void)task;

    NSString *authMethod = [[challenge protectionSpace] authenticationMethod];

    if ([authMethod isEqualToString:NSURLAuthenticationMethodServerTrust]) {
        if (![self validatesSecureCertificate] && [[challenge protectionSpace] serverTrust]) {
            NSURLCredential *cred = [NSURLCredential credentialForTrust:[[challenge protectionSpace] serverTrust]];
            completionHandler(NSURLSessionAuthChallengeUseCredential, cred);
            return;
        }
        completionHandler(NSURLSessionAuthChallengePerformDefaultHandling, nil);
        return;
    }

    if ([authMethod isEqualToString:NSURLAuthenticationMethodClientCertificate]) {
        if (clientCertificateIdentity != NULL) {
            NSURLCredential *cred = [NSURLCredential credentialWithIdentity:clientCertificateIdentity
                                                               certificates:[self clientCertificates]
                                                                persistence:NSURLCredentialPersistenceForSession];
            completionHandler(NSURLSessionAuthChallengeUseCredential, cred);
            return;
        }
        completionHandler(NSURLSessionAuthChallengePerformDefaultHandling, nil);
        return;
    }

    if ([challenge previousFailureCount] == 0) {
        if ([[challenge protectionSpace] isProxy]) {
            if ([self proxyUsername] && [self proxyPassword]) {
                NSURLCredential *cred = [NSURLCredential credentialWithUser:[self proxyUsername]
                                                                   password:[self proxyPassword]
                                                                persistence:NSURLCredentialPersistenceForSession];
                completionHandler(NSURLSessionAuthChallengeUseCredential, cred);
                return;
            }
        } else {
            if ([self username] && [self password]) {
                NSURLCredential *cred = [NSURLCredential credentialWithUser:[self username]
                                                                   password:[self password]
                                                                persistence:NSURLCredentialPersistenceForSession];
                completionHandler(NSURLSessionAuthChallengeUseCredential, cred);
                return;
            }
            if ([self useKeychainPersistence]) {
                NSURLProtectionSpace *space = [challenge protectionSpace];
                NSURLCredential *saved = [[self class] savedCredentialsForHost:[space host]
                                                                          port:(int)[space port]
                                                                      protocol:[space protocol]
                                                                         realm:[space realm]];
                if (saved) {
                    completionHandler(NSURLSessionAuthChallengeUseCredential, saved);
                    return;
                }
            }
        }
    }

    completionHandler(NSURLSessionAuthChallengePerformDefaultHandling, nil);
}

- (void)URLSession:(NSURLSession *)session
              task:(NSURLSessionTask *)task
didCompleteWithError:(NSError *)sessionError
{
    (void)session;
    (void)task;

    CFRetain(self);
    [[self cancelledLock] lock];

    [self cleanupSessionCancelling:NO];

    if ([self didUseCachedResponse] || [self needsRedirect] || [self isCancelled] || [self complete]) {
        [[self cancelledLock] unlock];
        CFRelease(self);
        return;
    }

    if (sessionError != nil) {
        if ([[sessionError domain] isEqualToString:NSURLErrorDomain] && [sessionError code] == NSURLErrorCancelled) {
            [[self cancelledLock] unlock];
            CFRelease(self);
            return;
        }

        if ([[sessionError domain] isEqualToString:NSURLErrorDomain] && [sessionError code] == NSURLErrorTimedOut) {
            if ([self retryCount] < [self numberOfTimesToRetryOnTimeout]) {
                [self setRetryCount:[self retryCount] + 1];
                [self updatePartialDownloadSize];
                if ([self partialDownloadSize] > 0) {
                    [self addRequestHeader:@"Range" value:[NSString stringWithFormat:@"bytes=%llu-", [self partialDownloadSize]]];
                }
                [[self cancelledLock] unlock];
                [self startRequest];
                CFRelease(self);
                return;
            }
            [self cancelLoad];
            [self failWithError:ASIRequestTimedOutError];
            [[self cancelledLock] unlock];
            CFRelease(self);
            return;
        }

        NSString *desc = @"A connection failure occurred";
        if ([[sessionError domain] isEqualToString:NSURLErrorDomain] &&
            ([sessionError code] == NSURLErrorSecureConnectionFailed ||
             [sessionError code] == NSURLErrorServerCertificateHasBadDate ||
             [sessionError code] == NSURLErrorServerCertificateUntrusted ||
             [sessionError code] == NSURLErrorServerCertificateHasUnknownRoot ||
             [sessionError code] == NSURLErrorServerCertificateNotYetValid)) {
            desc = [NSString stringWithFormat:@"%@: SSL problem (Possible causes may include a bad/expired/self-signed certificate, clock set to wrong date)", desc];
        }

        NSError *asiError = [NSError errorWithDomain:NetworkRequestErrorDomain
                                                code:ASIConnectionFailureErrorType
                                            userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                      desc, NSLocalizedDescriptionKey,
                                                      sessionError, NSUnderlyingErrorKey,
                                                      nil]];
        [self cancelLoad];
        [self failWithError:asiError];
        [[self cancelledLock] unlock];
        CFRelease(self);
        return;
    }

    [self setDownloadComplete:YES];
    [self setComplete:YES];

    if ([self contentLength] == 0) {
        [self setContentLength:[self totalBytesRead]];
    }

    [progressLock lock];
    [self updateProgressIndicators];

    [self setDataDecompressor:nil];

    if ([self didCreateTemporaryPostDataFile] && [self authenticationNeeded] == ASINoAuthenticationNeeded) {
        [self removeTemporaryUploadFile];
        [self removeTemporaryCompressedUploadFile];
        [self setDidCreateTemporaryPostDataFile:NO];
    }

    NSError *fileError = nil;
    if ([self downloadDestinationPath]) {
        if ([self fileDownloadOutputStream]) {
            [[self fileDownloadOutputStream] close];
            [self setFileDownloadOutputStream:nil];
        }
        if ([self inflatedFileDownloadOutputStream]) {
            [[self inflatedFileDownloadOutputStream] close];
            [self setInflatedFileDownloadOutputStream:nil];
        }

        NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];
        NSString *parentDir = [[self downloadDestinationPath] stringByDeletingLastPathComponent];
        if ([parentDir length] > 0 && ![fileManager fileExistsAtPath:parentDir]) {
            [fileManager createDirectoryAtPath:parentDir withIntermediateDirectories:YES attributes:nil error:nil];
        }

        if ([self temporaryFileDownloadPath]) {
            NSError *err = nil;
            if (![[self class] removeFileAtPath:[self downloadDestinationPath] error:&err]) {
                fileError = err;
            }
            if (!fileError) {
                if (![fileManager moveItemAtPath:[self temporaryFileDownloadPath]
                                          toPath:[self downloadDestinationPath]
                                           error:&err]) {
                    NSString *desc = [NSString stringWithFormat:@"Failed to move file from '%@' to '%@'",
                                      [self temporaryFileDownloadPath], [self downloadDestinationPath]];
                    fileError = [NSError errorWithDomain:NetworkRequestErrorDomain
                                                    code:ASIFileManagementError
                                                userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                          desc, NSLocalizedDescriptionKey,
                                                          err, NSUnderlyingErrorKey,
                                                          nil]];
                }
                [self setTemporaryFileDownloadPath:nil];
            }
        } else {
            [fileManager createFileAtPath:[self downloadDestinationPath] contents:[NSData data] attributes:nil];
        }
    }

    if (!fileError && [self downloadCache] && ![self didUseCachedResponse]) {
        [[self downloadCache] storeResponseForRequest:self maxAge:[self secondsToCache]];
    }

    [progressLock unlock];

    if (fileError) {
        [self failWithError:fileError];
    } else {
        [self requestFinished];
        [self markAsFinished];
    }

    [[self cancelledLock] unlock];
    CFRelease(self);
}

#pragma mark Status, Redirects, Timeouts, Cancellation Cleanup

- (void)setStatusTimer:(NSTimer *)newTimer
{
    if (statusTimer != newTimer) {
        [statusTimer invalidate];
        [statusTimer release];
        statusTimer = [newTimer retain];
    }
}

- (void)updateStatus:(NSTimer *)timer
{
    (void)timer;
    [self checkRequestStatus];
    if (![self inProgress]) {
        [self setStatusTimer:nil];
    }
}

- (void)performRedirect
{
    NSURL *newURL = [self redirectURL];
    [self setURL:newURL];
    [self setComplete:YES];
    [self setNeedsRedirect:NO];
    [self setRedirectCount:[self redirectCount] + 1];
    if ([self redirectCount] <= (int)RedirectionLimit) {
        [self main];
    } else {
        [self failWithError:ASITooMuchRedirectionError];
        [self setComplete:YES];
    }
}

- (void)redirectToURL:(NSURL *)newURL
{
    [self setRedirectURL:newURL];
    [self performSelector:@selector(performRedirect)
                 onThread:[[self class] threadForRequest:self]
               withObject:nil
            waitUntilDone:NO];
}

- (BOOL)shouldTimeOut
{
    if (![self lastActivityTime] || [self timeOutSeconds] <= 0.0) {
        return NO;
    }
    NSTimeInterval elapsed = [[NSDate date] timeIntervalSinceDate:[self lastActivityTime]];
    if (elapsed <= [self timeOutSeconds]) {
        return NO;
    }
    if ([self postLength] > 0 &&
        ([self uploadBufferSize] == 0 || [self totalBytesSent] <= [self uploadBufferSize])) {
        if (elapsed <= [self timeOutSeconds] * 1.5) {
            return NO;
        }
    }
    return YES;
}

- (void)checkRequestStatus
{
    [[self cancelledLock] lock];
    if ([self isCancelled] || [self complete]) {
        [[self cancelledLock] unlock];
        return;
    }
    [self performThrottling];
    [self updateProgressIndicators];
    [[self cancelledLock] unlock];
}

- (void)cancelLoad
{
    if (PACFileReadStream) {
        [PACFileReadStream setDelegate:nil];
        [PACFileReadStream close];
        [self setPACFileReadStream:nil];
        [self setPACFileData:nil];
    } else if (PACFileRequest) {
        [PACFileRequest setDelegate:nil];
        [PACFileRequest cancel];
        [self setPACFileRequest:nil];
    }

    [self cleanupSessionCancelling:YES];
    [self destroyReadStream];

    [[self postBodyReadStream] close];
    [self setPostBodyReadStream:nil];

    if ([self rawResponseData]) {
        if (![self complete]) {
            [self setRawResponseData:nil];
        }
    } else if ([self temporaryFileDownloadPath]) {
        [[self fileDownloadOutputStream] close];
        [self setFileDownloadOutputStream:nil];
        [[self inflatedFileDownloadOutputStream] close];
        [self setInflatedFileDownloadOutputStream:nil];

        if (![self complete]) {
            if (![self allowResumeForFileDownloads]) {
                [self removeTemporaryDownloadFile];
            }
            [self removeTemporaryUncompressedDownloadFile];
        }
    }

    if ([self authenticationNeeded] == ASINoAuthenticationNeeded &&
        ![self willRetryRequest] &&
        [self didCreateTemporaryPostDataFile]) {
        [self removeTemporaryUploadFile];
        [self removeTemporaryCompressedUploadFile];
        [self setDidCreateTemporaryPostDataFile:NO];
    }
}

- (ASIHTTPRequest *)HEADRequest
{
    ASIHTTPRequest *req = [[self class] requestWithURL:[self url]];
    [req setRequestHeaders:[[[self requestHeaders] mutableCopy] autorelease]];
    [req setRequestCookies:[[[self requestCookies] mutableCopy] autorelease]];
    [req setUseCookiePersistence:[self useCookiePersistence]];
    [req setUseKeychainPersistence:[self useKeychainPersistence]];
    [req setUseSessionPersistence:[self useSessionPersistence]];
    [req setAllowCompressedResponse:[self allowCompressedResponse]];
    [req setUsername:[self username]];
    [req setPassword:[self password]];
    [req setDomain:[self domain]];
    [req setProxyUsername:[self proxyUsername]];
    [req setProxyPassword:[self proxyPassword]];
    [req setProxyDomain:[self proxyDomain]];
    [req setProxyHost:[self proxyHost]];
    [req setProxyPort:[self proxyPort]];
    [req setProxyType:[self proxyType]];
    [req setShouldPresentAuthenticationDialog:[self shouldPresentAuthenticationDialog]];
    [req setShouldPresentProxyAuthenticationDialog:[self shouldPresentProxyAuthenticationDialog]];
    [req setTimeOutSeconds:[self timeOutSeconds]];
    [req setUseHTTPVersionOne:[self useHTTPVersionOne]];
    [req setValidatesSecureCertificate:[self validatesSecureCertificate]];
    [req setClientCertificateIdentity:clientCertificateIdentity];
    [req setClientCertificates:[[clientCertificates copy] autorelease]];
    [req setPACurl:[self PACurl]];
    [req setShouldPresentCredentialsBeforeChallenge:[self shouldPresentCredentialsBeforeChallenge]];
    [req setNumberOfTimesToRetryOnTimeout:[self numberOfTimesToRetryOnTimeout]];
    [req setShouldUseRFC2616RedirectBehaviour:[self shouldUseRFC2616RedirectBehaviour]];
    [req setShouldAttemptPersistentConnection:[self shouldAttemptPersistentConnection]];
    [req setPersistentConnectionTimeoutSeconds:[self persistentConnectionTimeoutSeconds]];
    [req setMainRequest:self];
    [req setRequestMethod:@"HEAD"];
    return req;
}

#pragma mark Progress Tracking

- (void)updateProgressIndicators
{
    if ([self mainRequest]) {
        return;
    }
    if ([self showAccurateProgress] || ([self complete] && ![self updatedProgress])) {
        [self updateUploadProgress];
        [self updateDownloadProgress];
    }
}

- (id)uploadProgressDelegate
{
    [[self cancelledLock] lock];
    id d = [[uploadProgressDelegate retain] autorelease];
    [[self cancelledLock] unlock];
    return d;
}

- (void)setUploadProgressDelegate:(id)newDelegate
{
    [[self cancelledLock] lock];
    uploadProgressDelegate = newDelegate;
    double maxVal = 1.0;
    [ASIHTTPRequest performSelector:@selector(setMaxValue:)
                           onTarget:&uploadProgressDelegate
                         withObject:nil
                             amount:&maxVal
                     callerToRetain:self];
    [[self cancelledLock] unlock];
}

- (id)downloadProgressDelegate
{
    [[self cancelledLock] lock];
    id d = [[downloadProgressDelegate retain] autorelease];
    [[self cancelledLock] unlock];
    return d;
}

- (void)setDownloadProgressDelegate:(id)newDelegate
{
    [[self cancelledLock] lock];
    downloadProgressDelegate = newDelegate;
    double maxVal = 1.0;
    [ASIHTTPRequest performSelector:@selector(setMaxValue:)
                           onTarget:&downloadProgressDelegate
                         withObject:nil
                             amount:&maxVal
                     callerToRetain:self];
    [[self cancelledLock] unlock];
}

- (void)updateDownloadProgress
{
    if (![self responseHeaders] || [self needsRedirect]) {
        return;
    }
    if ([self contentLength] == 0 && ![self complete]) {
        return;
    }

    unsigned long long newTotal = [self totalBytesRead] + [self partialDownloadSize];
    long long increment = 0;

    if ([self showAccurateProgress] && [self contentLength] > 0) {
        increment = (long long)(newTotal - [self lastBytesRead]);
        if (increment == 0) {
            return;
        }
    } else {
        increment = 1;
        [self setUpdatedProgress:YES];
    }

    [ASIHTTPRequest performSelector:@selector(request:didReceiveBytes:)
                           onTarget:&queue
                         withObject:self
                             amount:&increment
                     callerToRetain:self];

    [ASIHTTPRequest performSelector:@selector(request:didReceiveBytes:)
                           onTarget:&downloadProgressDelegate
                         withObject:self
                             amount:&increment
                     callerToRetain:self];

    unsigned long long totalExpected = [self contentLength] + [self partialDownloadSize];
    if (totalExpected > 0) {
        [ASIHTTPRequest updateProgressIndicator:&downloadProgressDelegate
                                   withProgress:newTotal
                                        ofTotal:totalExpected
                                 callerToRetain:self];
    }

#if NS_BLOCKS_AVAILABLE
    if (bytesReceivedBlock) {
        unsigned long long blockTotal = totalExpected;
        unsigned long long blockIncrement = (unsigned long long)increment;
        [self performBlockOnMainThread:^{
            if (self->bytesReceivedBlock) {
                self->bytesReceivedBlock(blockIncrement, blockTotal);
            }
        }];
    }
#endif

    [self setLastBytesRead:newTotal];
}

- (void)updateUploadProgress
{
    if ([self isCancelled] || [self totalBytesSent] == 0) {
        return;
    }

    if ([self uploadBufferSize] == 0 && [self totalBytesSent] != [self postLength]) {
        [self setUploadBufferSize:[self totalBytesSent]];
        [self incrementUploadSizeBy:-(long long)[self uploadBufferSize]];
    }

    long long increment = 0;
    if ([self showAccurateProgress]) {
        if ([self totalBytesSent] == [self postLength] || [self lastBytesSent] != 0) {
            increment = (long long)([self totalBytesSent] - [self lastBytesSent]);
        }
        if (increment == 0) {
            return;
        }
    } else {
        increment = 1;
        [self setUpdatedProgress:YES];
    }

    [ASIHTTPRequest performSelector:@selector(request:didSendBytes:)
                           onTarget:&queue
                         withObject:self
                             amount:&increment
                     callerToRetain:self];

    [ASIHTTPRequest performSelector:@selector(request:didSendBytes:)
                           onTarget:&uploadProgressDelegate
                         withObject:self
                             amount:&increment
                     callerToRetain:self];

    unsigned long long sent = ([self totalBytesSent] >= [self uploadBufferSize])
                              ? ([self totalBytesSent] - [self uploadBufferSize]) : 0;
    unsigned long long total = ([self postLength] >= [self uploadBufferSize])
                               ? ([self postLength] - [self uploadBufferSize]) : [self postLength];
    if (total > 0) {
        [ASIHTTPRequest updateProgressIndicator:&uploadProgressDelegate
                                   withProgress:sent
                                        ofTotal:total
                                 callerToRetain:self];
    }

#if NS_BLOCKS_AVAILABLE
    if (bytesSentBlock) {
        unsigned long long blockTotal = [self postLength];
        unsigned long long blockIncrement = (unsigned long long)increment;
        [self performBlockOnMainThread:^{
            if (self->bytesSentBlock) {
                self->bytesSentBlock(blockIncrement, blockTotal);
            }
        }];
    }
#endif
}

- (void)incrementDownloadSizeBy:(long long)newLength
{
    long long len = newLength;
    [ASIHTTPRequest performSelector:@selector(request:incrementDownloadSizeBy:)
                           onTarget:&queue
                         withObject:self
                             amount:&len
                     callerToRetain:self];
    [ASIHTTPRequest performSelector:@selector(request:incrementDownloadSizeBy:)
                           onTarget:&downloadProgressDelegate
                         withObject:self
                             amount:&len
                     callerToRetain:self];
#if NS_BLOCKS_AVAILABLE
    if (downloadSizeIncrementedBlock) {
        [self performBlockOnMainThread:^{
            if (self->downloadSizeIncrementedBlock) {
                self->downloadSizeIncrementedBlock(len);
            }
        }];
    }
#endif
}

- (void)incrementUploadSizeBy:(long long)newLength
{
    long long len = newLength;
    [ASIHTTPRequest performSelector:@selector(request:incrementUploadSizeBy:)
                           onTarget:&queue
                         withObject:self
                             amount:&len
                     callerToRetain:self];
    [ASIHTTPRequest performSelector:@selector(request:incrementUploadSizeBy:)
                           onTarget:&uploadProgressDelegate
                         withObject:self
                             amount:&len
                     callerToRetain:self];
#if NS_BLOCKS_AVAILABLE
    if (uploadSizeIncrementedBlock) {
        [self performBlockOnMainThread:^{
            if (self->uploadSizeIncrementedBlock) {
                self->uploadSizeIncrementedBlock(len);
            }
        }];
    }
#endif
}

- (void)removeUploadProgressSoFar
{
    long long negativeBytes = -(long long)[self totalBytesSent];
    [ASIHTTPRequest performSelector:@selector(request:didSendBytes:)
                           onTarget:&queue
                         withObject:self
                             amount:&negativeBytes
                     callerToRetain:self];
    [ASIHTTPRequest performSelector:@selector(request:didSendBytes:)
                           onTarget:&uploadProgressDelegate
                         withObject:self
                             amount:&negativeBytes
                     callerToRetain:self];
    if ([self postLength] > 0) {
        [ASIHTTPRequest updateProgressIndicator:&uploadProgressDelegate
                                   withProgress:0
                                        ofTotal:[self postLength]
                                 callerToRetain:self];
    }
#if NS_BLOCKS_AVAILABLE
    if (bytesSentBlock) {
        unsigned long long blockTotal = [self postLength];
        [self performBlockOnMainThread:^{
            if (self->bytesSentBlock) {
                self->bytesSentBlock((unsigned long long)negativeBytes, blockTotal);
            }
        }];
    }
#endif
}

- (void)performBlockOnMainThread:(void (^)(void))block
{
#if NS_BLOCKS_AVAILABLE
    void (^blockCopy)(void) = [[block copy] autorelease];
    [self performSelectorOnMainThread:@selector(callBlock:)
                           withObject:blockCopy
                        waitUntilDone:[NSThread isMainThread]];
#else
    (void)block;
#endif
}

- (void)callBlock:(void (^)(void))block
{
#if NS_BLOCKS_AVAILABLE
    if (block) {
        block();
    }
#else
    (void)block;
#endif
}

+ (void)performSelector:(SEL)selector onTarget:(id *)target withObject:(id)object amount:(void *)amount callerToRetain:(id)caller
{
    if (!target || !*target || !selector) {
        return;
    }

    if ([*target respondsToSelector:selector]) {
        NSMethodSignature *signature = [*target methodSignatureForSelector:selector];
        if (!signature) {
            return;
        }
        NSInvocation *invocation = [NSInvocation invocationWithMethodSignature:signature];
        [invocation setSelector:selector];
        NSInteger argIndex = 2;
        if (object != nil) {
            [invocation setArgument:&object atIndex:argIndex];
            argIndex++;
        }
        if (amount != NULL) {
            [invocation setArgument:amount atIndex:argIndex];
        }
        [invocation retainArguments];

        NSMethodSignature *wrapperSig = [ASIHTTPRequest methodSignatureForSelector:@selector(performInvocation:onTarget:releasingObject:)];
        NSInvocation *wrapper = [NSInvocation invocationWithMethodSignature:wrapperSig];
        [wrapper setSelector:@selector(performInvocation:onTarget:releasingObject:)];
        [wrapper setTarget:self];
        [wrapper setArgument:&invocation atIndex:2];
        [wrapper setArgument:&target atIndex:3];
        if (caller != nil) {
            [wrapper setArgument:&caller atIndex:4];
        }
        CFRetain(invocation);
        if (caller != nil) {
            CFRetain(caller);
        }
        [wrapper performSelectorOnMainThread:@selector(invoke)
                                  withObject:nil
                               waitUntilDone:[NSThread isMainThread]];
    }
}

+ (void)performInvocation:(NSInvocation *)invocation onTarget:(id *)target releasingObject:(id)object
{
    if (target && *target && [*target respondsToSelector:[invocation selector]]) {
        [invocation invokeWithTarget:*target];
    }
    CFRelease(invocation);
    if (object != nil) {
        CFRelease(object);
    }
}

+ (void)updateProgressIndicator:(id *)indicator withProgress:(unsigned long long)progress ofTotal:(unsigned long long)total
{
    [self updateProgressIndicator:indicator withProgress:progress ofTotal:total callerToRetain:nil];
}

+ (void)updateProgressIndicator:(id *)indicator withProgress:(unsigned long long)progress ofTotal:(unsigned long long)total callerToRetain:(id)caller
{
    if (!indicator || !*indicator || total == 0) {
        return;
    }

    double doubleVal = (double)progress / (double)total;
    if ([*indicator respondsToSelector:@selector(setDoubleValue:)]) {
        [progressLock lock];
        [ASIHTTPRequest performSelector:@selector(setDoubleValue:)
                               onTarget:indicator
                             withObject:nil
                                 amount:&doubleVal
                         callerToRetain:caller];
        [progressLock unlock];
    } else if ([*indicator respondsToSelector:@selector(setProgress:)]) {
        float floatVal = (float)doubleVal;
        [progressLock lock];
        [ASIHTTPRequest performSelector:@selector(setProgress:)
                               onTarget:indicator
                             withObject:nil
                                 amount:&floatVal
                         callerToRetain:caller];
        [progressLock unlock];
    }
}

#pragma mark Delegate / Block Notifications

- (void)requestStarted
{
    if ([self error] || [self mainRequest]) {
        return;
    }
    if (delegate && [delegate respondsToSelector:didStartSelector]) {
        [delegate performSelector:didStartSelector withObject:self];
    }
#if NS_BLOCKS_AVAILABLE
    if (startedBlock) {
        startedBlock();
    }
#endif
    if (queue && [queue respondsToSelector:@selector(requestStarted:)]) {
        [queue performSelector:@selector(requestStarted:) withObject:self];
    }
}

- (void)requestRedirected
{
    if ([self error] || [self mainRequest]) {
        return;
    }
    if ([self delegate] && [[self delegate] respondsToSelector:@selector(requestRedirected:)]) {
        [[self delegate] performSelector:@selector(requestRedirected:) withObject:self];
    }
#if NS_BLOCKS_AVAILABLE
    if (requestRedirectedBlock) {
        requestRedirectedBlock();
    }
#endif
}

- (void)requestReceivedResponseHeaders:(NSDictionary *)newResponseHeaders
{
    if ([self error] || [self mainRequest]) {
        return;
    }
    if (delegate && [delegate respondsToSelector:didReceiveResponseHeadersSelector]) {
        [delegate performSelector:didReceiveResponseHeadersSelector withObject:self withObject:newResponseHeaders];
    }
#if NS_BLOCKS_AVAILABLE
    if (headersReceivedBlock) {
        headersReceivedBlock(newResponseHeaders);
    }
#endif
    if (queue && [queue respondsToSelector:@selector(request:didReceiveResponseHeaders:)]) {
        [queue performSelector:@selector(request:didReceiveResponseHeaders:) withObject:self withObject:newResponseHeaders];
    }
}

- (void)requestWillRedirectToURL:(NSURL *)newURL
{
    if ([self error] || [self mainRequest]) {
        return;
    }
    if (delegate && [delegate respondsToSelector:willRedirectSelector]) {
        [delegate performSelector:willRedirectSelector withObject:self withObject:newURL];
    }
    if (queue && [queue respondsToSelector:@selector(request:willRedirectToURL:)]) {
        [queue performSelector:@selector(request:willRedirectToURL:) withObject:self withObject:newURL];
    }
}

- (void)requestFinished
{
    if ([self error] || [self mainRequest]) {
        return;
    }
    if ([self isPACFileRequest]) {
        [self reportFinished];
    } else {
        [self performSelectorOnMainThread:@selector(reportFinished)
                               withObject:nil
                            waitUntilDone:[NSThread isMainThread]];
    }
}

- (void)reportFinished
{
    if (delegate && [delegate respondsToSelector:didFinishSelector]) {
        [delegate performSelector:didFinishSelector withObject:self];
    }
#if NS_BLOCKS_AVAILABLE
    if (completionBlock) {
        completionBlock();
    }
#endif
    if (queue && [queue respondsToSelector:@selector(requestFinished:)]) {
        [queue performSelector:@selector(requestFinished:) withObject:self];
    }
}

- (void)reportFailure
{
    if (delegate && [delegate respondsToSelector:didFailSelector]) {
        [delegate performSelector:didFailSelector withObject:self];
    }
#if NS_BLOCKS_AVAILABLE
    if (failureBlock) {
        failureBlock();
    }
#endif
    if (queue && [queue respondsToSelector:@selector(requestFailed:)]) {
        [queue performSelector:@selector(requestFailed:) withObject:self];
    }
}

- (void)passOnReceivedData:(NSData *)data
{
    if (delegate && [delegate respondsToSelector:didReceiveDataSelector]) {
        [delegate performSelector:didReceiveDataSelector withObject:self withObject:data];
    }
#if NS_BLOCKS_AVAILABLE
    if (dataReceivedBlock) {
        dataReceivedBlock(data);
    }
#endif
}

- (void)failWithError:(NSError *)theError
{
    [self setComplete:YES];

    if (theError && [theError code] != ASIAuthenticationErrorType && [theError code] != ASITooMuchRedirectionErrorType) {
        [connectionsLock lock];
        [[self connectionInfo] removeObjectForKey:@"request"];
        if ([self connectionInfo]) {
            [persistentConnectionsPool removeObject:[self connectionInfo]];
        }
        [connectionsLock unlock];
        [self destroyReadStream];
    }

    if ([self connectionCanBeReused] && [self connectionInfo]) {
        [[self connectionInfo] setObject:[NSDate dateWithTimeIntervalSinceNow:[self persistentConnectionTimeoutSeconds]]
                                  forKey:@"expires"];
    }

    if ([self isCancelled] || [self error] != nil) {
        return;
    }

    if ([self downloadCache] &&
        ([self cachePolicy] & ASIFallbackToCacheIfLoadFailsCachePolicy) &&
        [[self downloadCache] canUseCachedDataForRequest:self]) {
        [self useDataFromCache];
        return;
    }

    [self setError:theError];
    ASIHTTPRequest *targetReq = self;
    if ([self mainRequest]) {
        targetReq = [self mainRequest];
        [targetReq setError:theError];
    }

    if ([self isPACFileRequest]) {
        [targetReq reportFailure];
    } else {
        [targetReq performSelectorOnMainThread:@selector(reportFailure)
                                    withObject:nil
                                 waitUntilDone:[NSThread isMainThread]];
    }

    if (inProgress) {
        [self markAsFinished];
    }
}

#pragma mark Headers, Redirects, Encoding, Cache

- (void)readResponseHeaders
{
}

- (BOOL)willRedirect
{
    if (![self shouldRedirect] || ![[self responseHeaders] objectForKey:@"Location"]) {
        return NO;
    }
    int statusCode = [self responseStatusCode];
    if (statusCode != 301 && statusCode != 302 && statusCode != 303 && statusCode != 307) {
        return NO;
    }

    [self performSelectorOnMainThread:@selector(requestRedirected)
                           withObject:nil
                        waitUntilDone:[NSThread isMainThread]];

    if (statusCode == 307 || (statusCode != 303 && [self shouldUseRFC2616RedirectBehaviour])) {
        [self applyCookieHeader];
    } else {
        [self setRequestMethod:@"GET"];
        [self setPostBody:nil];
        [self setPostLength:0];
        NSString *ua = [[self requestHeaders] objectForKey:@"User-Agent"];
        NSString *accept = [[self requestHeaders] objectForKey:@"Accept"];
        [self setRequestHeaders:nil];
        if (ua) {
            [self addRequestHeader:@"User-Agent" value:ua];
        }
        if (accept) {
            [self addRequestHeader:@"Accept" value:accept];
        }
        [self setHaveBuiltRequestHeaders:NO];
    }

    NSString *location = [[self responseHeaders] objectForKey:@"Location"];
    NSURL *newURL = [[NSURL URLWithString:location relativeToURL:[self url]] absoluteURL];
    [self setRedirectURL:newURL];
    [self setNeedsRedirect:YES];
    [self setRequestCookies:[NSMutableArray array]];
    return YES;
}

- (void)parseStringEncodingFromHeaders
{
    NSString *mimeType = nil;
    NSStringEncoding encoding = 0;
    [[self class] parseMimeType:&mimeType
            andResponseEncoding:&encoding
                fromContentType:[[self responseHeaders] objectForKey:@"Content-Type"]];
    if (encoding != 0) {
        [self setResponseEncoding:encoding];
    } else {
        [self setResponseEncoding:[self defaultResponseEncoding]];
    }
}

- (BOOL)willAskDelegateToConfirmRedirect
{
    [[self cancelledLock] lock];
    BOOL delegateWants = ([self delegate] && [[self delegate] respondsToSelector:[self willRedirectSelector]]);
    BOOL queueWants = (!delegateWants && [self queue] && [[self queue] respondsToSelector:@selector(request:willRedirectToURL:)]);
    [[self cancelledLock] unlock];

    if (delegateWants || queueWants) {
        NSURL *urlCopy = [[[self redirectURL] copy] autorelease];
        [self setRedirectURL:nil];
        [self performSelectorOnMainThread:@selector(requestWillRedirectToURL:)
                               withObject:urlCopy
                            waitUntilDone:[NSThread isMainThread]];
        return YES;
    }
    return NO;
}

- (void)markAsFinished
{
    CFRetain(self);
    if (request) {
        CFRelease(request);
        request = NULL;
    }
    if (requestAuthentication) {
        CFRelease(requestAuthentication);
        requestAuthentication = NULL;
    }
    if (proxyAuthentication) {
        CFRelease(proxyAuthentication);
        proxyAuthentication = NULL;
    }

    BOOL wasInProgress = inProgress;
    BOOL wasFinished = finished;

    if (!wasFinished) {
        [self willChangeValueForKey:@"isFinished"];
    }
    if (wasInProgress) {
        [self willChangeValueForKey:@"isExecuting"];
        [self setInProgress:NO];
        finished = YES;
        [self didChangeValueForKey:@"isExecuting"];
    } else {
        [self setInProgress:NO];
        finished = YES;
    }
    if (!wasFinished) {
        [self didChangeValueForKey:@"isFinished"];
    }

    CFRelease(self);
}

- (void)useDataFromCache
{
    NSDictionary *cachedHeaders = [[self downloadCache] cachedResponseHeadersForURL:[self url]];
    NSString *dataPath = [[self downloadCache] pathToCachedResponseDataForURL:[self url]];
    ASIHTTPRequest *targetReq = [self mainRequest] ? [self mainRequest] : self;

    if (cachedHeaders && dataPath) {
        [self setResponseStatusCode:[[cachedHeaders objectForKey:@"X-ASIHTTPRequest-Response-Status-Code"] intValue]];
        [self setDidUseCachedResponse:YES];
        [targetReq setResponseHeaders:cachedHeaders];

        if ([targetReq downloadDestinationPath]) {
            [targetReq setDownloadDestinationPath:dataPath];
        } else {
            NSData *cachedData = [[self downloadCache] cachedResponseDataForURL:[self url]];
            [targetReq setRawResponseData:[NSMutableData dataWithData:cachedData]];
        }

        [targetReq setContentLength:(unsigned long long)[[[self responseHeaders] objectForKey:@"Content-Length"] longLongValue]];
        [targetReq setTotalBytesRead:[self contentLength]];
        [targetReq parseStringEncodingFromHeaders];
        [targetReq setResponseCookies:[NSHTTPCookie cookiesWithResponseHeaderFields:cachedHeaders forURL:[self url]]];

        if ([self willRedirect]) {
            if (![self willAskDelegateToConfirmRedirect]) {
                [self performRedirect];
            }
            return;
        }
    }

    [targetReq setComplete:YES];
    [targetReq setDownloadComplete:YES];
    if ([self redirectCount] == 0) {
        [targetReq setOriginalURL:[targetReq url]];
    }
    [targetReq updateProgressIndicators];
    [targetReq requestFinished];
    [targetReq markAsFinished];
    if ([self mainRequest]) {
        [self markAsFinished];
    }
}

#pragma mark Authentication Helpers

- (void)saveProxyCredentialsToKeychain:(NSDictionary *)credentials
{
    NSURLCredential *cred = [NSURLCredential credentialWithUser:[credentials objectForKey:(NSString *)kCFHTTPAuthenticationUsername]
                                                       password:[credentials objectForKey:(NSString *)kCFHTTPAuthenticationPassword]
                                                    persistence:NSURLCredentialPersistencePermanent];
    if (cred) {
        [ASIHTTPRequest saveCredentials:cred
                               forProxy:[self proxyHost]
                                   port:[self proxyPort]
                                  realm:[self proxyAuthenticationRealm]];
    }
}

- (void)saveCredentialsToKeychain:(NSDictionary *)credentials
{
    NSURLCredential *cred = [NSURLCredential credentialWithUser:[credentials objectForKey:(NSString *)kCFHTTPAuthenticationUsername]
                                                       password:[credentials objectForKey:(NSString *)kCFHTTPAuthenticationPassword]
                                                    persistence:NSURLCredentialPersistencePermanent];
    if (cred) {
        [ASIHTTPRequest saveCredentials:cred
                                forHost:[[self url] host]
                                   port:[[[self url] port] intValue]
                               protocol:[[self url] scheme]
                                  realm:[self authenticationRealm]];
    }
}

- (BOOL)applyProxyCredentials:(NSDictionary *)credentials
{
    [self setProxyAuthenticationRetryCount:[self proxyAuthenticationRetryCount] + 1];
    if (!credentials) {
        return NO;
    }
    [self setProxyCredentials:credentials];
    return YES;
}

- (BOOL)applyCredentials:(NSDictionary *)credentials
{
    [self setAuthenticationRetryCount:[self authenticationRetryCount] + 1];
    if (!credentials) {
        return NO;
    }
    [self setRequestCredentials:credentials];
    NSString *u = [credentials objectForKey:(NSString *)kCFHTTPAuthenticationUsername];
    NSString *p = [credentials objectForKey:(NSString *)kCFHTTPAuthenticationPassword];
    if (u && p) {
        [self addBasicAuthenticationHeaderWithUsername:u andPassword:p];
    }
    return YES;
}

- (NSDictionary *)findProxyCredentials
{
    if ([self proxyUsername] && [self proxyPassword]) {
        NSMutableDictionary *d = [NSMutableDictionary dictionaryWithCapacity:2];
        [d setObject:[self proxyUsername] forKey:(NSString *)kCFHTTPAuthenticationUsername];
        [d setObject:[self proxyPassword] forKey:(NSString *)kCFHTTPAuthenticationPassword];
        return d;
    }
    if ([self useKeychainPersistence]) {
        NSURLCredential *cred = [[self class] savedCredentialsForProxy:[self proxyHost]
                                                                  port:[self proxyPort]
                                                              protocol:nil
                                                                 realm:[self proxyAuthenticationRealm]];
        if (cred && [cred user] && [cred password]) {
            return [NSDictionary dictionaryWithObjectsAndKeys:
                    [cred user], (NSString *)kCFHTTPAuthenticationUsername,
                    [cred password], (NSString *)kCFHTTPAuthenticationPassword,
                    nil];
        }
    }
    return nil;
}

- (NSDictionary *)findCredentials
{
    if ([self username] && [self password]) {
        NSMutableDictionary *d = [NSMutableDictionary dictionaryWithCapacity:2];
        [d setObject:[self username] forKey:(NSString *)kCFHTTPAuthenticationUsername];
        [d setObject:[self password] forKey:(NSString *)kCFHTTPAuthenticationPassword];
        return d;
    }
    if ([self useKeychainPersistence]) {
        NSURLCredential *cred = [[self class] savedCredentialsForHost:[[self url] host]
                                                                 port:[[[self url] port] intValue]
                                                             protocol:[[self url] scheme]
                                                                realm:[self authenticationRealm]];
        if (cred && [cred user] && [cred password]) {
            return [NSDictionary dictionaryWithObjectsAndKeys:
                    [cred user], (NSString *)kCFHTTPAuthenticationUsername,
                    [cred password], (NSString *)kCFHTTPAuthenticationPassword,
                    nil];
        }
    }
    return nil;
}

- (void)retryUsingSuppliedCredentials
{
    [self performSelector:@selector(attemptToApplyCredentialsAndResume)
                 onThread:[[self class] threadForRequest:self]
               withObject:nil
            waitUntilDone:NO];
}

- (void)cancelAuthentication
{
    [self setAuthenticationNeeded:ASINoAuthenticationNeeded];
    [self failWithError:ASIAuthenticationError];
}

- (void)failAuthentication
{
    [self failWithError:ASIAuthenticationError];
}

- (BOOL)showProxyAuthenticationDialog
{
    return NO;
}

- (BOOL)willAskDelegateForProxyCredentials
{
    BOOL delegateWants = ([self delegate] && [[self delegate] respondsToSelector:@selector(proxyAuthenticationNeededForRequest:)]);
    BOOL queueWants = ([self queue] && [[self queue] respondsToSelector:@selector(proxyAuthenticationNeededForRequest:)]);
#if NS_BLOCKS_AVAILABLE
    BOOL blockWants = (proxyAuthenticationNeededBlock != nil);
#else
    BOOL blockWants = NO;
#endif
    if (delegateWants || queueWants || blockWants) {
        [self performSelectorOnMainThread:@selector(askDelegateForProxyCredentials)
                               withObject:nil
                            waitUntilDone:[NSThread isMainThread]];
        return YES;
    }
    return NO;
}

- (void)askDelegateForProxyCredentials
{
    if ([self delegate] && [[self delegate] respondsToSelector:@selector(proxyAuthenticationNeededForRequest:)]) {
        [[self delegate] performSelector:@selector(proxyAuthenticationNeededForRequest:) withObject:self];
    }
#if NS_BLOCKS_AVAILABLE
    if (proxyAuthenticationNeededBlock) {
        proxyAuthenticationNeededBlock();
    }
#endif
    if ([self queue] && [[self queue] respondsToSelector:@selector(proxyAuthenticationNeededForRequest:)]) {
        [[self queue] performSelector:@selector(proxyAuthenticationNeededForRequest:) withObject:self];
    }
}

- (BOOL)willAskDelegateForCredentials
{
    BOOL delegateWants = ([self delegate] && [[self delegate] respondsToSelector:@selector(authenticationNeededForRequest:)]);
    BOOL queueWants = ([self queue] && [[self queue] respondsToSelector:@selector(authenticationNeededForRequest:)]);
#if NS_BLOCKS_AVAILABLE
    BOOL blockWants = (authenticationNeededBlock != nil);
#else
    BOOL blockWants = NO;
#endif
    if (delegateWants || queueWants || blockWants) {
        [self performSelectorOnMainThread:@selector(askDelegateForCredentials)
                               withObject:nil
                            waitUntilDone:[NSThread isMainThread]];
        return YES;
    }
    return NO;
}

- (void)askDelegateForCredentials
{
    if ([self delegate] && [[self delegate] respondsToSelector:@selector(authenticationNeededForRequest:)]) {
        [[self delegate] performSelector:@selector(authenticationNeededForRequest:) withObject:self];
    }
#if NS_BLOCKS_AVAILABLE
    if (authenticationNeededBlock) {
        authenticationNeededBlock();
    }
#endif
    if ([self queue] && [[self queue] respondsToSelector:@selector(authenticationNeededForRequest:)]) {
        [[self queue] performSelector:@selector(authenticationNeededForRequest:) withObject:self];
    }
}

- (void)attemptToApplyProxyCredentialsAndResume
{
    NSDictionary *creds = [self findProxyCredentials];
    if (creds && [self applyProxyCredentials:creds]) {
        [self startRequest];
    } else if (![self willAskDelegateForProxyCredentials]) {
        [self failWithError:ASIAuthenticationError];
    }
}

- (BOOL)showAuthenticationDialog
{
    return NO;
}

- (void)attemptToApplyCredentialsAndResume
{
    if ([self error] || [self isCancelled]) {
        return;
    }
    if ([self authenticationNeeded] == ASIProxyAuthenticationNeeded) {
        [self attemptToApplyProxyCredentialsAndResume];
        return;
    }
    NSDictionary *creds = [self findCredentials];
    if (creds && [self applyCredentials:creds]) {
        [self startRequest];
    } else if (![self willAskDelegateForCredentials]) {
        [self failWithError:ASIAuthenticationError];
    }
}

- (void)addBasicAuthenticationHeaderWithUsername:(NSString *)theUsername andPassword:(NSString *)thePassword
{
    NSString *authString = [NSString stringWithFormat:@"%@:%@", theUsername, thePassword];
    NSData *authData = [authString dataUsingEncoding:NSUTF8StringEncoding];
    NSString *encoded = [ASIHTTPRequest base64forData:authData];
    [self addRequestHeader:@"Authorization" value:[NSString stringWithFormat:@"Basic %@", encoded]];
    [self setAuthenticationScheme:(NSString *)kCFHTTPAuthenticationSchemeBasic];
}

#pragma mark Legacy Stream / PAC / Temp File Methods

- (void)handleNetworkEvent:(CFStreamEventType)type
{
    (void)type;
}

- (void)handleBytesAvailable
{
}

- (void)handleStreamComplete
{
}

- (BOOL)retryUsingNewConnection
{
    if ([self retryCount] != 0) {
        return NO;
    }
    [self setWillRetryRequest:YES];
    [self cancelLoad];
    [self setWillRetryRequest:NO];
    [self setRetryCount:[self retryCount] + 1];
    [self startRequest];
    return YES;
}

- (void)handleStreamError
{
}

- (void)destroyReadStream
{
    if ([self readStream]) {
        [self unscheduleReadStream];
        if (![self connectionCanBeReused]) {
            [[self readStream] removeFromRunLoop:[NSRunLoop currentRunLoop] forMode:[self runLoopMode]];
            [[self readStream] close];
        }
        [self setReadStream:nil];
    }
}

- (void)scheduleReadStream
{
    if ([self readStream] && ![self readStreamIsScheduled]) {
        [self setReadStreamIsScheduled:YES];
    }
}

- (void)unscheduleReadStream
{
    if ([self readStream] && [self readStreamIsScheduled]) {
        [self setReadStreamIsScheduled:NO];
    }
}

- (BOOL)removeTemporaryDownloadFile
{
    if (![self temporaryFileDownloadPath]) {
        return YES;
    }
    return [[self class] removeFileAtPath:[self temporaryFileDownloadPath] error:nil];
}

- (BOOL)removeTemporaryUncompressedDownloadFile
{
    if (![self temporaryUncompressedDataDownloadPath]) {
        return YES;
    }
    return [[self class] removeFileAtPath:[self temporaryUncompressedDataDownloadPath] error:nil];
}

- (BOOL)removeTemporaryUploadFile
{
    if (![self postBodyFilePath]) {
        return YES;
    }
    return [[self class] removeFileAtPath:[self postBodyFilePath] error:nil];
}

- (BOOL)removeTemporaryCompressedUploadFile
{
    if (![self compressedPostBodyFilePath]) {
        return YES;
    }
    return [[self class] removeFileAtPath:[self compressedPostBodyFilePath] error:nil];
}

+ (BOOL)removeFileAtPath:(NSString *)path error:(NSError **)err
{
    NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];
    if ([fileManager fileExistsAtPath:path]) {
        NSError *removeError = nil;
        [fileManager removeItemAtPath:path error:&removeError];
        if (removeError) {
            if (err) {
                NSString *desc = [NSString stringWithFormat:@"Failed to remove file at path '%@'", path];
                *err = [NSError errorWithDomain:NetworkRequestErrorDomain
                                           code:ASIFileManagementError
                                       userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                 desc, NSLocalizedDescriptionKey,
                                                 removeError, NSUnderlyingErrorKey,
                                                 nil]];
            }
            return NO;
        }
    }
    return YES;
}

- (BOOL)configureProxies
{
    return YES;
}

- (void)fetchPACFile
{
}

- (void)stream:(NSStream *)aStream handleEvent:(NSStreamEvent)eventCode
{
    (void)aStream;
    (void)eventCode;
}

- (void)timeOutPACRead
{
}

- (void)runPACScript:(NSString *)script
{
    (void)script;
}

- (void)finishedDownloadingPACFile:(ASIHTTPRequest *)theRequest
{
    (void)theRequest;
}

- (NSNumber *)connectionID
{
    return [[self connectionInfo] objectForKey:@"id"];
}

+ (void)expirePersistentConnections
{
    [connectionsLock lock];
    for (NSInteger i = (NSInteger)[persistentConnectionsPool count] - 1; i >= 0; i--) {
        NSDictionary *info = [persistentConnectionsPool objectAtIndex:(NSUInteger)i];
        if (![info objectForKey:@"request"]) {
            NSDate *expires = [info objectForKey:@"expires"];
            if ([expires timeIntervalSinceNow] <= 0.0) {
                NSInputStream *s = [info objectForKey:@"stream"];
                [s close];
                [persistentConnectionsPool removeObjectAtIndex:(NSUInteger)i];
            }
        }
    }
    [connectionsLock unlock];
}

#pragma mark NSCopying

- (id)copyWithZone:(NSZone *)zone
{
    ASIHTTPRequest *newRequest = [[[self class] allocWithZone:zone] initWithURL:[self url]];
    [newRequest setDelegate:[self delegate]];
    [newRequest setRequestMethod:[self requestMethod]];
    [newRequest setPostBody:[self postBody]];
    [newRequest setShouldStreamPostDataFromDisk:[self shouldStreamPostDataFromDisk]];
    [newRequest setPostBodyFilePath:[self postBodyFilePath]];
    [newRequest setRequestHeaders:[[[self requestHeaders] mutableCopyWithZone:zone] autorelease]];
    [newRequest setRequestCookies:[[[self requestCookies] mutableCopyWithZone:zone] autorelease]];
    [newRequest setUseCookiePersistence:[self useCookiePersistence]];
    [newRequest setUseKeychainPersistence:[self useKeychainPersistence]];
    [newRequest setUseSessionPersistence:[self useSessionPersistence]];
    [newRequest setAllowCompressedResponse:[self allowCompressedResponse]];
    [newRequest setDownloadDestinationPath:[self downloadDestinationPath]];
    [newRequest setTemporaryFileDownloadPath:[self temporaryFileDownloadPath]];
    [newRequest setUsername:[self username]];
    [newRequest setPassword:[self password]];
    [newRequest setDomain:[self domain]];
    [newRequest setProxyUsername:[self proxyUsername]];
    [newRequest setProxyPassword:[self proxyPassword]];
    [newRequest setProxyDomain:[self proxyDomain]];
    [newRequest setProxyHost:[self proxyHost]];
    [newRequest setProxyPort:[self proxyPort]];
    [newRequest setProxyType:[self proxyType]];
    [newRequest setUploadProgressDelegate:[self uploadProgressDelegate]];
    [newRequest setDownloadProgressDelegate:[self downloadProgressDelegate]];
    [newRequest setShouldPresentAuthenticationDialog:[self shouldPresentAuthenticationDialog]];
    [newRequest setShouldPresentProxyAuthenticationDialog:[self shouldPresentProxyAuthenticationDialog]];
    [newRequest setPostLength:[self postLength]];
    [newRequest setHaveBuiltPostBody:[self haveBuiltPostBody]];
    [newRequest setDidStartSelector:[self didStartSelector]];
    [newRequest setDidFinishSelector:[self didFinishSelector]];
    [newRequest setDidFailSelector:[self didFailSelector]];
    [newRequest setTimeOutSeconds:[self timeOutSeconds]];
    [newRequest setShouldResetDownloadProgress:[self shouldResetDownloadProgress]];
    [newRequest setShouldResetUploadProgress:[self shouldResetUploadProgress]];
    [newRequest setShowAccurateProgress:[self showAccurateProgress]];
    [newRequest setDefaultResponseEncoding:[self defaultResponseEncoding]];
    [newRequest setAllowResumeForFileDownloads:[self allowResumeForFileDownloads]];
    [newRequest setUserInfo:[[[self userInfo] copyWithZone:zone] autorelease]];
    [newRequest setTag:[self tag]];
    [newRequest setUseHTTPVersionOne:[self useHTTPVersionOne]];
    [newRequest setShouldRedirect:[self shouldRedirect]];
    [newRequest setValidatesSecureCertificate:[self validatesSecureCertificate]];
    [newRequest setClientCertificateIdentity:clientCertificateIdentity];
    [newRequest setClientCertificates:[[clientCertificates copy] autorelease]];
    [newRequest setPACurl:[self PACurl]];
    [newRequest setShouldPresentCredentialsBeforeChallenge:[self shouldPresentCredentialsBeforeChallenge]];
    [newRequest setNumberOfTimesToRetryOnTimeout:[self numberOfTimesToRetryOnTimeout]];
    [newRequest setShouldUseRFC2616RedirectBehaviour:[self shouldUseRFC2616RedirectBehaviour]];
    [newRequest setShouldAttemptPersistentConnection:[self shouldAttemptPersistentConnection]];
    [newRequest setPersistentConnectionTimeoutSeconds:[self persistentConnectionTimeoutSeconds]];
    [newRequest setAuthenticationScheme:[self authenticationScheme]];
    return newRequest;
}

#pragma mark Class Configuration & Credentials / Cookies

+ (NSTimeInterval)defaultTimeOutSeconds
{
    return defaultTimeOutSeconds;
}

+ (void)setDefaultTimeOutSeconds:(NSTimeInterval)newTimeOutSeconds
{
    defaultTimeOutSeconds = newTimeOutSeconds;
}

- (void)setClientCertificateIdentity:(SecIdentityRef)identity
{
    if (clientCertificateIdentity != NULL) {
        CFRelease(clientCertificateIdentity);
    }
    clientCertificateIdentity = identity;
    if (identity != NULL) {
        CFRetain(identity);
    }
}

+ (NSMutableArray *)sessionProxyCredentialsStore
{
    [sessionCredentialsLock lock];
    if (!sessionProxyCredentialsStore) {
        sessionProxyCredentialsStore = [[NSMutableArray alloc] init];
    }
    [sessionCredentialsLock unlock];
    return sessionProxyCredentialsStore;
}

+ (NSMutableArray *)sessionCredentialsStore
{
    [sessionCredentialsLock lock];
    if (!sessionCredentialsStore) {
        sessionCredentialsStore = [[NSMutableArray alloc] init];
    }
    [sessionCredentialsLock unlock];
    return sessionCredentialsStore;
}

+ (void)storeProxyAuthenticationCredentialsInSessionStore:(NSDictionary *)newCredentials
{
    [sessionCredentialsLock lock];
    [self removeProxyAuthenticationCredentialsFromSessionStore:[newCredentials objectForKey:@"Credentials"]];
    [[[self class] sessionProxyCredentialsStore] addObject:newCredentials];
    [sessionCredentialsLock unlock];
}

+ (void)storeAuthenticationCredentialsInSessionStore:(NSDictionary *)newCredentials
{
    [sessionCredentialsLock lock];
    [self removeAuthenticationCredentialsFromSessionStore:[newCredentials objectForKey:@"Credentials"]];
    [[[self class] sessionCredentialsStore] addObject:newCredentials];
    [sessionCredentialsLock unlock];
}

+ (void)removeProxyAuthenticationCredentialsFromSessionStore:(NSDictionary *)credentials
{
    [sessionCredentialsLock lock];
    NSMutableArray *store = [[self class] sessionProxyCredentialsStore];
    for (NSUInteger i = 0; i < [store count]; i++) {
        if ([[store objectAtIndex:i] objectForKey:@"Credentials"] == credentials) {
            [store removeObjectAtIndex:i];
            break;
        }
    }
    [sessionCredentialsLock unlock];
}

+ (void)removeAuthenticationCredentialsFromSessionStore:(NSDictionary *)credentials
{
    [sessionCredentialsLock lock];
    NSMutableArray *store = [[self class] sessionCredentialsStore];
    for (NSUInteger i = 0; i < [store count]; i++) {
        if ([[store objectAtIndex:i] objectForKey:@"Credentials"] == credentials) {
            [store removeObjectAtIndex:i];
            break;
        }
    }
    [sessionCredentialsLock unlock];
}

- (NSDictionary *)findSessionProxyAuthenticationCredentials
{
    [sessionCredentialsLock lock];
    for (NSDictionary *creds in [[self class] sessionProxyCredentialsStore]) {
        if ([[creds objectForKey:@"Host"] isEqualToString:[self proxyHost]] &&
            [[creds objectForKey:@"Port"] intValue] == [self proxyPort]) {
            [sessionCredentialsLock unlock];
            return creds;
        }
    }
    [sessionCredentialsLock unlock];
    return nil;
}

- (NSDictionary *)findSessionAuthenticationCredentials
{
    [sessionCredentialsLock lock];
    NSDictionary *bestMatch = nil;
    NSURL *myURL = [self url];
    for (NSDictionary *creds in [[self class] sessionCredentialsStore]) {
        NSURL *credURL = [creds objectForKey:@"URL"];
        BOOL exact = [credURL isEqual:myURL];
        if (!exact) {
            if (bestMatch != nil) {
                continue;
            }
            if (![[credURL host] isEqualToString:[myURL host]]) {
                continue;
            }
            if ([credURL port] != [myURL port] &&
                (![myURL port] || ![[credURL port] isEqualToNumber:[myURL port]])) {
                continue;
            }
            if (![[credURL scheme] isEqualToString:[myURL scheme]]) {
                continue;
            }
        }
        if ([self authenticationRealm] && [creds objectForKey:@"AuthenticationRealm"] &&
            ![[creds objectForKey:@"AuthenticationRealm"] isEqualToString:[self authenticationRealm]]) {
            continue;
        }
        if ([self username] && [self password]) {
            NSDictionary *c = [creds objectForKey:@"Credentials"];
            if (![[c objectForKey:(NSString *)kCFHTTPAuthenticationUsername] isEqualToString:[self username]] ||
                ![[c objectForKey:(NSString *)kCFHTTPAuthenticationPassword] isEqualToString:[self password]]) {
                continue;
            }
        }
        bestMatch = creds;
        if (exact) {
            break;
        }
    }
    [sessionCredentialsLock unlock];
    return bestMatch;
}

+ (void)saveCredentials:(NSURLCredential *)credentials forHost:(NSString *)host port:(int)port protocol:(NSString *)protocol realm:(NSString *)realm
{
    NSURLProtectionSpace *space = [[[NSURLProtectionSpace alloc] initWithHost:host
                                                                         port:port
                                                                     protocol:protocol
                                                                        realm:realm
                                                         authenticationMethod:NSURLAuthenticationMethodDefault] autorelease];
    [[NSURLCredentialStorage sharedCredentialStorage] setDefaultCredential:credentials forProtectionSpace:space];
}

+ (void)saveCredentials:(NSURLCredential *)credentials forProxy:(NSString *)proxy port:(int)port realm:(NSString *)realm
{
    NSURLProtectionSpace *space = [[[NSURLProtectionSpace alloc] initWithProxyHost:proxy
                                                                              port:port
                                                                              type:NSURLProtectionSpaceHTTPProxy
                                                                             realm:realm
                                                              authenticationMethod:NSURLAuthenticationMethodDefault] autorelease];
    [[NSURLCredentialStorage sharedCredentialStorage] setDefaultCredential:credentials forProtectionSpace:space];
}

+ (NSURLCredential *)savedCredentialsForHost:(NSString *)host port:(int)port protocol:(NSString *)protocol realm:(NSString *)realm
{
    NSURLProtectionSpace *space = [[[NSURLProtectionSpace alloc] initWithHost:host
                                                                         port:port
                                                                     protocol:protocol
                                                                        realm:realm
                                                         authenticationMethod:NSURLAuthenticationMethodDefault] autorelease];
    return [[NSURLCredentialStorage sharedCredentialStorage] defaultCredentialForProtectionSpace:space];
}

+ (NSURLCredential *)savedCredentialsForProxy:(NSString *)proxy port:(int)port protocol:(NSString *)protocol realm:(NSString *)realm
{
    (void)protocol;
    NSURLProtectionSpace *space = [[[NSURLProtectionSpace alloc] initWithProxyHost:proxy
                                                                              port:port
                                                                              type:NSURLProtectionSpaceHTTPProxy
                                                                             realm:realm
                                                              authenticationMethod:NSURLAuthenticationMethodDefault] autorelease];
    return [[NSURLCredentialStorage sharedCredentialStorage] defaultCredentialForProtectionSpace:space];
}

+ (void)removeCredentialsForHost:(NSString *)host port:(int)port protocol:(NSString *)protocol realm:(NSString *)realm
{
    NSURLProtectionSpace *space = [[[NSURLProtectionSpace alloc] initWithHost:host
                                                                         port:port
                                                                     protocol:protocol
                                                                        realm:realm
                                                         authenticationMethod:NSURLAuthenticationMethodDefault] autorelease];
    NSURLCredential *cred = [[NSURLCredentialStorage sharedCredentialStorage] defaultCredentialForProtectionSpace:space];
    if (cred) {
        [[NSURLCredentialStorage sharedCredentialStorage] removeCredential:cred forProtectionSpace:space];
    }
}

+ (void)removeCredentialsForProxy:(NSString *)proxy port:(int)port realm:(NSString *)realm
{
    NSURLProtectionSpace *space = [[[NSURLProtectionSpace alloc] initWithProxyHost:proxy
                                                                              port:port
                                                                              type:NSURLProtectionSpaceHTTPProxy
                                                                             realm:realm
                                                              authenticationMethod:NSURLAuthenticationMethodDefault] autorelease];
    NSURLCredential *cred = [[NSURLCredentialStorage sharedCredentialStorage] defaultCredentialForProtectionSpace:space];
    if (cred) {
        [[NSURLCredentialStorage sharedCredentialStorage] removeCredential:cred forProtectionSpace:space];
    }
}

+ (NSMutableArray *)sessionCookies
{
    [sessionCookiesLock lock];
    if (!sessionCookies) {
        [ASIHTTPRequest setSessionCookies:[NSMutableArray array]];
    }
    NSMutableArray *cookies = [[sessionCookies retain] autorelease];
    [sessionCookiesLock unlock];
    return cookies;
}

+ (void)setSessionCookies:(NSMutableArray *)newCookies
{
    [sessionCookiesLock lock];
    for (NSHTTPCookie *cookie in sessionCookies) {
        [[NSHTTPCookieStorage sharedHTTPCookieStorage] deleteCookie:cookie];
    }
    [sessionCookies release];
    sessionCookies = [newCookies retain];
    [sessionCookiesLock unlock];
}

+ (void)addSessionCookie:(NSHTTPCookie *)newCookie
{
    if (!newCookie) {
        return;
    }
    [sessionCookiesLock lock];
    NSMutableArray *cookies = [ASIHTTPRequest sessionCookies];
    for (NSUInteger i = 0; i < [cookies count]; i++) {
        NSHTTPCookie *existing = [cookies objectAtIndex:i];
        if ([[existing domain] isEqualToString:[newCookie domain]] &&
            [[existing path] isEqualToString:[newCookie path]] &&
            [[existing name] isEqualToString:[newCookie name]]) {
            [cookies removeObjectAtIndex:i];
            break;
        }
    }
    [cookies addObject:newCookie];
    [sessionCookiesLock unlock];
}

+ (void)clearSession
{
    [sessionCredentialsLock lock];
    [[[self class] sessionCredentialsStore] removeAllObjects];
    [sessionCredentialsLock unlock];
    [[self class] setSessionCookies:nil];
    [[[self class] defaultCache] clearCachedResponsesForStoragePolicy:ASICacheForSessionDurationCacheStoragePolicy];
}

+ (NSString *)defaultUserAgentString
{
    @synchronized(self) {
        if (!defaultUserAgent) {
            NSBundle *bundle = [NSBundle bundleForClass:[self class]];
            NSString *appName = [bundle objectForInfoDictionaryKey:@"CFBundleDisplayName"];
            if (!appName) {
                appName = [bundle objectForInfoDictionaryKey:@"CFBundleName"];
            }
            if (!appName) {
                appName = @"Mac_Runner";
            }

            NSData *latin1Data = [appName dataUsingEncoding:NSUTF8StringEncoding];
            NSString *latin1AppName = [[[NSString alloc] initWithData:latin1Data encoding:NSISOLatin1StringEncoding] autorelease];
            if (!latin1AppName) {
                return nil;
            }

            NSString *appVersion = [bundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
            NSString *bundleVersion = [bundle objectForInfoDictionaryKey:@"CFBundleVersion"];
            if (appVersion && bundleVersion) {
                if (![appVersion isEqualToString:bundleVersion]) {
                    appVersion = [NSString stringWithFormat:@"%@ rv:%@", appVersion, bundleVersion];
                }
            } else if (!appVersion) {
                appVersion = bundleVersion ? bundleVersion : @"1.0";
            }

            NSString *locale = [[NSLocale currentLocale] localeIdentifier];
            NSString *osVersionString = @"10.9.0";
            if ([[NSProcessInfo processInfo] respondsToSelector:@selector(operatingSystemVersion)]) {
                NSOperatingSystemVersion ver = [[NSProcessInfo processInfo] operatingSystemVersion];
                osVersionString = [NSString stringWithFormat:@"%ld.%ld.%ld",
                                   (long)ver.majorVersion, (long)ver.minorVersion, (long)ver.patchVersion];
            }

            NSString *ua = [NSString stringWithFormat:@"%@ %@ (Macintosh; Mac OS X %@; %@)",
                            latin1AppName, appVersion, osVersionString, locale];
            [self setDefaultUserAgentString:ua];
        }
        return [[defaultUserAgent retain] autorelease];
    }
}

+ (void)setDefaultUserAgentString:(NSString *)newDefaultUserAgent
{
    @synchronized(self) {
        if (defaultUserAgent != newDefaultUserAgent) {
            [defaultUserAgent release];
            defaultUserAgent = [newDefaultUserAgent copy];
        }
    }
}

+ (NSString *)mimeTypeForFileAtPath:(NSString *)path
{
    NSFileManager *fm = [[[NSFileManager alloc] init] autorelease];
    if (![fm fileExistsAtPath:path]) {
        return nil;
    }

    CFStringRef extension = (CFStringRef)[path pathExtension];
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    CFStringRef uti = UTTypeCreatePreferredIdentifierForTag(kUTTagClassFilenameExtension, extension, NULL);
    CFStringRef mimeType = (uti != NULL) ? UTTypeCopyPreferredTagWithClass(uti, kUTTagClassMIMEType) : NULL;
#pragma clang diagnostic pop
    if (uti != NULL) {
        CFRelease(uti);
    }
    if (mimeType != NULL) {
        return [(NSString *)mimeType autorelease];
    }
    return @"application/octet-stream";
}

#pragma mark Bandwidth Throttling

- (void)performThrottling
{
    [ASIHTTPRequest measureBandwidthUsage];
    if (![ASIHTTPRequest isBandwidthThrottled]) {
        return;
    }

    [bandwidthThrottlingLock lock];
    NSDate *wakeUp = [[throttleWakeUpTime retain] autorelease];
    [bandwidthThrottlingLock unlock];

    if (wakeUp) {
        NSTimeInterval delay = [wakeUp timeIntervalSinceNow];
        if (delay > 0.0) {
            [NSThread sleepForTimeInterval:delay];
        }
    }
}

+ (BOOL)isBandwidthThrottled
{
    [bandwidthThrottlingLock lock];
    BOOL throttled = (maxBandwidthPerSecond > 0);
    [bandwidthThrottlingLock unlock];
    return throttled;
}

+ (unsigned long)maxBandwidthPerSecond
{
    [bandwidthThrottlingLock lock];
    unsigned long max = maxBandwidthPerSecond;
    [bandwidthThrottlingLock unlock];
    return max;
}

+ (void)setMaxBandwidthPerSecond:(unsigned long)bytes
{
    [bandwidthThrottlingLock lock];
    maxBandwidthPerSecond = bytes;
    [bandwidthThrottlingLock unlock];
}

+ (void)incrementBandwidthUsedInLastSecond:(unsigned long)bytes
{
    [bandwidthThrottlingLock lock];
    bandwidthUsedInLastSecond += bytes;
    [bandwidthThrottlingLock unlock];
}

+ (void)recordBandwidthUsage
{
    if (bandwidthUsedInLastSecond == 0) {
        [bandwidthUsageTracker removeAllObjects];
    } else {
        NSTimeInterval interval = bandwidthMeasurementDate ? [bandwidthMeasurementDate timeIntervalSinceNow] : 0.0;
        while ((interval < 0.0 || [bandwidthUsageTracker count] >= 6) && [bandwidthUsageTracker count] > 0) {
            [bandwidthUsageTracker removeObjectAtIndex:0];
            interval += 1.0;
        }
    }

    [bandwidthUsageTracker addObject:[NSNumber numberWithUnsignedLong:bandwidthUsedInLastSecond]];
    [bandwidthMeasurementDate release];
    bandwidthMeasurementDate = [[NSDate dateWithTimeIntervalSinceNow:1.0] retain];
    bandwidthUsedInLastSecond = 0;

    unsigned long total = 0;
    for (NSNumber *num in bandwidthUsageTracker) {
        total += [num unsignedLongValue];
    }
    NSUInteger count = [bandwidthUsageTracker count];
    averageBandwidthUsedPerSecond = (count > 0) ? (total / count) : 0;
}

+ (unsigned long)averageBandwidthUsedPerSecond
{
    [bandwidthThrottlingLock lock];
    unsigned long avg = averageBandwidthUsedPerSecond;
    [bandwidthThrottlingLock unlock];
    return avg;
}

+ (void)measureBandwidthUsage
{
    [bandwidthThrottlingLock lock];
    if (!bandwidthMeasurementDate || [bandwidthMeasurementDate timeIntervalSinceNow] < 0.0) {
        [ASIHTTPRequest recordBandwidthUsage];
    }
    if (maxBandwidthPerSecond > 0 && bandwidthUsedInLastSecond > maxBandwidthPerSecond) {
        NSTimeInterval overage = (double)(bandwidthUsedInLastSecond - maxBandwidthPerSecond) / (double)maxBandwidthPerSecond;
        [throttleWakeUpTime release];
        throttleWakeUpTime = [[NSDate alloc] initWithTimeInterval:overage sinceDate:bandwidthMeasurementDate];
    }
    [bandwidthThrottlingLock unlock];
}

+ (unsigned long)maxUploadReadLength
{
    [bandwidthThrottlingLock lock];
    unsigned long len = maxBandwidthPerSecond / 4;
    if (maxBandwidthPerSecond > 0 && (bandwidthUsedInLastSecond + len) > maxBandwidthPerSecond) {
        len = (maxBandwidthPerSecond > bandwidthUsedInLastSecond) ? (maxBandwidthPerSecond - bandwidthUsedInLastSecond) : 0;
    }
    if (len == 0 || !bandwidthMeasurementDate || [bandwidthMeasurementDate timeIntervalSinceNow] < 0.0) {
        [throttleWakeUpTime release];
        throttleWakeUpTime = [bandwidthMeasurementDate retain];
    }
    [bandwidthThrottlingLock unlock];
    return len;
}

#pragma mark Shared Queue, Cache, Network Activity, Worker Thread

+ (NSOperationQueue *)sharedQueue
{
    return [[sharedQueue retain] autorelease];
}

+ (void)setDefaultCache:(id <ASICacheDelegate>)cache
{
    @synchronized(self) {
        [cache retain];
        [defaultCache release];
        defaultCache = cache;
    }
}

+ (id <ASICacheDelegate>)defaultCache
{
    @synchronized(self) {
        return [[defaultCache retain] autorelease];
    }
}

+ (BOOL)isNetworkInUse
{
    [connectionsLock lock];
    BOOL inUse = (runningRequestCount > 0);
    [connectionsLock unlock];
    return inUse;
}

+ (void)setShouldUpdateNetworkActivityIndicator:(BOOL)newShouldUpdate
{
    [connectionsLock lock];
    shouldUpdateNetworkActivityIndicator = newShouldUpdate;
    [connectionsLock unlock];
}

+ (void)showNetworkActivityIndicator
{
}

+ (void)hideNetworkActivityIndicator
{
}

+ (void)hideNetworkActivityIndicatorAfterDelay
{
    [self performSelector:@selector(hideNetworkActivityIndicatorIfNeeeded) withObject:nil afterDelay:0.5];
}

+ (void)hideNetworkActivityIndicatorIfNeeeded
{
    [connectionsLock lock];
    if (runningRequestCount == 0) {
        [self hideNetworkActivityIndicator];
    }
    [connectionsLock unlock];
}

+ (NSThread *)threadForRequest:(ASIHTTPRequest *)theRequest
{
    (void)theRequest;
    if (!networkThread) {
        @synchronized(self) {
            if (!networkThread) {
                networkThread = [[NSThread alloc] initWithTarget:self selector:@selector(runRequests) object:nil];
                [networkThread start];
            }
        }
    }
    return networkThread;
}

+ (void)runRequests
{
    CFRunLoopSourceContext context;
    memset(&context, 0, sizeof(context));
    CFRunLoopSourceRef runLoopSource = CFRunLoopSourceCreate(kCFAllocatorDefault, 0, &context);
    CFRunLoopAddSource(CFRunLoopGetCurrent(), runLoopSource, kCFRunLoopDefaultMode);
    CFRelease(runLoopSource);

    for (;;) {
        NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 10000000000.0, true);
        [pool drain];
    }
}

#pragma mark Utility Helpers

+ (NSString *)base64forData:(NSData *)theData
{
    static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=";

    const uint8_t *input = (const uint8_t *)[theData bytes];
    NSInteger length = (NSInteger)[theData length];

    NSMutableData *data = [NSMutableData dataWithLength:(NSUInteger)(((length + 2) / 3) * 4)];
    uint8_t *output = (uint8_t *)[data mutableBytes];

    for (NSInteger i = 0; i < length; i += 3) {
        NSInteger value = 0;
        for (NSInteger j = i; j < (i + 3); j++) {
            value <<= 8;
            if (j < length) {
                value |= (0xFF & input[j]);
            }
        }

        NSInteger theIndex = (i / 3) * 4;
        output[theIndex + 0] = (uint8_t)table[(value >> 18) & 0x3F];
        output[theIndex + 1] = (uint8_t)table[(value >> 12) & 0x3F];
        output[theIndex + 2] = (uint8_t)((i + 1) < length ? table[(value >> 6) & 0x3F] : '=');
        output[theIndex + 3] = (uint8_t)((i + 2) < length ? table[(value >> 0) & 0x3F] : '=');
    }

    return [[[NSString alloc] initWithData:data encoding:NSASCIIStringEncoding] autorelease];
}

+ (NSDate *)expiryDateForRequest:(ASIHTTPRequest *)theRequest maxAge:(NSTimeInterval)maxAge
{
    NSDictionary *headers = [theRequest responseHeaders];
    double age = maxAge;

    if (age == 0.0) {
        NSString *cacheControl = [[headers objectForKey:@"Cache-Control"] lowercaseString];
        if (cacheControl) {
            NSScanner *scanner = [NSScanner scannerWithString:cacheControl];
            [scanner scanUpToString:@"max-age" intoString:nil];
            if ([scanner scanString:@"max-age" intoString:nil]) {
                [scanner scanString:@"=" intoString:nil];
                [scanner scanDouble:&age];
            }
        }
    }

    if (age != 0.0) {
        return [[NSDate date] dateByAddingTimeInterval:age];
    }

    NSString *expires = [headers objectForKey:@"Expires"];
    if (expires) {
        return [ASIHTTPRequest dateFromRFC1123String:expires];
    }

    return nil;
}

+ (NSDate *)dateFromRFC1123String:(NSString *)value
{
    if (!value) {
        return nil;
    }

    NSDateFormatter *formatter = [[[NSDateFormatter alloc] init] autorelease];
    NSLocale *locale = [[[NSLocale alloc] initWithLocaleIdentifier:@"en_US_POSIX"] autorelease];
    [formatter setLocale:locale];

    NSString *dayFormat = ([value rangeOfString:@","].location != NSNotFound) ? @"EEE, " : @"";
    NSString *secFormat = ([[value componentsSeparatedByString:@":"] count] == 3) ? @":ss" : @"";
    [formatter setDateFormat:[NSString stringWithFormat:@"%@dd MMM yyyy HH:mm%@ z", dayFormat, secFormat]];
    return [formatter dateFromString:value];
}

+ (void)parseMimeType:(NSString **)mimeType andResponseEncoding:(NSStringEncoding *)stringEncoding fromContentType:(NSString *)contentType
{
    if (!contentType) {
        return;
    }

    NSScanner *scanner = [NSScanner scannerWithString:contentType];
    NSString *scannedMime = nil;
    if ([scanner scanUpToString:@";" intoString:&scannedMime] && [scanner scanLocation] != [contentType length]) {
        if (mimeType) {
            *mimeType = [scannedMime stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceCharacterSet]];
        }
        NSString *charset = nil;
        if ([scanner scanUpToString:@"charset=" intoString:nil] && [scanner scanLocation] < [contentType length]) {
            [scanner setScanLocation:[scanner scanLocation] + [@"charset=" length]];
            [scanner scanUpToString:@";" intoString:&charset];
            if (charset) {
                charset = [charset stringByTrimmingCharactersInSet:[NSCharacterSet characterSetWithCharactersInString:@"\"' "]];
                CFStringEncoding cfEnc = CFStringConvertIANACharSetNameToEncoding((CFStringRef)charset);
                if (cfEnc != kCFStringEncodingInvalidId && stringEncoding) {
                    *stringEncoding = CFStringConvertEncodingToNSStringEncoding(cfEnc);
                }
            }
        }
    } else if (mimeType) {
        *mimeType = [contentType stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceCharacterSet]];
    }
}

#pragma mark Block Setters

#if NS_BLOCKS_AVAILABLE
- (void)setStartedBlock:(ASIBasicBlock)aStartedBlock
{
    [startedBlock release];
    startedBlock = [aStartedBlock copy];
}

- (void)setHeadersReceivedBlock:(ASIHeadersBlock)aReceivedBlock
{
    [headersReceivedBlock release];
    headersReceivedBlock = [aReceivedBlock copy];
}

- (void)setCompletionBlock:(ASIBasicBlock)aCompletionBlock
{
    [completionBlock release];
    completionBlock = [aCompletionBlock copy];
}

- (void)setFailedBlock:(ASIBasicBlock)aFailedBlock
{
    [failureBlock release];
    failureBlock = [aFailedBlock copy];
}

- (void)setBytesReceivedBlock:(ASIProgressBlock)aBytesReceivedBlock
{
    [bytesReceivedBlock release];
    bytesReceivedBlock = [aBytesReceivedBlock copy];
}

- (void)setBytesSentBlock:(ASIProgressBlock)aBytesSentBlock
{
    [bytesSentBlock release];
    bytesSentBlock = [aBytesSentBlock copy];
}

- (void)setDownloadSizeIncrementedBlock:(ASISizeBlock)aDownloadSizeIncrementedBlock
{
    [downloadSizeIncrementedBlock release];
    downloadSizeIncrementedBlock = [aDownloadSizeIncrementedBlock copy];
}

- (void)setUploadSizeIncrementedBlock:(ASISizeBlock)anUploadSizeIncrementedBlock
{
    [uploadSizeIncrementedBlock release];
    uploadSizeIncrementedBlock = [anUploadSizeIncrementedBlock copy];
}

- (void)setDataReceivedBlock:(ASIDataBlock)aDataReceivedBlock
{
    [dataReceivedBlock release];
    dataReceivedBlock = [aDataReceivedBlock copy];
}

- (void)setAuthenticationNeededBlock:(ASIBasicBlock)anAuthenticationNeededBlock
{
    [authenticationNeededBlock release];
    authenticationNeededBlock = [anAuthenticationNeededBlock copy];
}

- (void)setProxyAuthenticationNeededBlock:(ASIBasicBlock)aProxyAuthenticationNeededBlock
{
    [proxyAuthenticationNeededBlock release];
    proxyAuthenticationNeededBlock = [aProxyAuthenticationNeededBlock copy];
}

- (void)setRequestRedirectedBlock:(ASIBasicBlock)aRequestRedirectedBlock
{
    [requestRedirectedBlock release];
    requestRedirectedBlock = [aRequestRedirectedBlock copy];
}
#endif

@end
