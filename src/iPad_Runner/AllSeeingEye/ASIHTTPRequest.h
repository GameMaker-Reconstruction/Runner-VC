#import <Foundation/Foundation.h>
#import <CFNetwork/CFNetwork.h>
#import <Security/Security.h>

#import "ASIHTTPRequestConfig.h"
#import "ASIHTTPRequestDelegate.h"
#import "ASIProgressDelegate.h"
#import "ASICacheDelegate.h"

typedef enum _ASINetworkErrorType {
    ASIConnectionFailureErrorType = 1,
    ASIRequestTimedOutErrorType = 2,
    ASIAuthenticationErrorType = 3,
    ASIRequestCancelledErrorType = 4,
    ASIUnableToCreateRequestErrorType = 5,
    ASIInternalErrorWhileBuildingRequestType = 6,
    ASIInternalErrorWhileApplyingCredentialsType = 7,
    ASIFileManagementError = 8,
    ASITooMuchRedirectionErrorType = 9,
    ASIUnhandledExceptionError = 10,
    ASICompressionError = 11
} ASINetworkErrorType;

typedef enum _ASIAuthenticationState {
    ASINoAuthenticationNeeded = 0,
    ASIHTTPAuthenticationNeeded = 1,
    ASIProxyAuthenticationNeeded = 2
} ASIAuthenticationState;

#if NS_BLOCKS_AVAILABLE
typedef void (^ASIBasicBlock)(void);
typedef void (^ASIHeadersBlock)(NSDictionary *responseHeaders);
typedef void (^ASISizeBlock)(long long size);
typedef void (^ASIProgressBlock)(unsigned long long size, unsigned long long total);
typedef void (^ASIDataBlock)(NSData *data);
#endif

extern NSString *const NetworkRequestErrorDomain;
extern NSString *const ASIHTTPRequestVersion;
extern const NSUInteger RedirectionLimit;
extern unsigned long const ASIWWANBandwidthThrottleAmount;

@class ASIDataDecompressor;

@interface ASIHTTPRequest : NSOperation <NSCopying> {
    NSURL *url;
    NSURL *originalURL;
    NSURL *redirectURL;

    id <ASIHTTPRequestDelegate> delegate;
    id <ASIHTTPRequestDelegate, ASIProgressDelegate> queue;

    NSString *requestMethod;
    NSMutableData *postBody;
    NSData *compressedPostBody;
    BOOL shouldStreamPostDataFromDisk;
    NSString *postBodyFilePath;
    NSString *compressedPostBodyFilePath;
    BOOL didCreateTemporaryPostDataFile;
    NSOutputStream *postBodyWriteStream;
    NSInputStream *postBodyReadStream;

    NSMutableDictionary *requestHeaders;
    BOOL haveBuiltRequestHeaders;
    NSDictionary *responseHeaders;
    NSMutableArray *requestCookies;
    NSArray *responseCookies;

    BOOL useCookiePersistence;
    BOOL useKeychainPersistence;
    BOOL useSessionPersistence;
    BOOL allowCompressedResponse;
    BOOL shouldCompressRequestBody;

    NSString *downloadDestinationPath;
    NSString *temporaryFileDownloadPath;
    NSString *temporaryUncompressedDataDownloadPath;
    NSOutputStream *fileDownloadOutputStream;
    NSOutputStream *inflatedFileDownloadOutputStream;

    BOOL complete;
    BOOL finished;
    BOOL cancelled;
    NSError *error;

    NSString *username;
    NSString *password;
    NSString *userAgentString;
    NSString *domain;

    NSString *proxyUsername;
    NSString *proxyPassword;
    NSString *proxyDomain;

    id <ASIProgressDelegate> uploadProgressDelegate;
    id <ASIProgressDelegate> downloadProgressDelegate;

    BOOL haveExaminedHeaders;
    NSMutableData *rawResponseData;

    CFHTTPMessageRef request;
    NSInputStream *readStream;

    CFHTTPAuthenticationRef requestAuthentication;
    NSDictionary *requestCredentials;
    int authenticationRetryCount;
    NSString *authenticationScheme;
    NSString *authenticationRealm;
    BOOL shouldPresentAuthenticationDialog;
    BOOL shouldPresentProxyAuthenticationDialog;

    CFHTTPAuthenticationRef proxyAuthentication;
    NSDictionary *proxyCredentials;
    int proxyAuthenticationRetryCount;
    NSString *proxyAuthenticationScheme;
    NSString *proxyAuthenticationRealm;

    int responseStatusCode;
    NSString *responseStatusMessage;

    unsigned long long contentLength;
    unsigned long long partialDownloadSize;
    unsigned long long postLength;
    unsigned long long totalBytesRead;
    unsigned long long totalBytesSent;
    unsigned long long lastBytesRead;
    unsigned long long lastBytesSent;

    NSRecursiveLock *cancelledLock;

    SEL didStartSelector;
    SEL didReceiveResponseHeadersSelector;
    SEL willRedirectSelector;
    SEL didFinishSelector;
    SEL didFailSelector;
    SEL didReceiveDataSelector;

    NSDate *lastActivityTime;
    NSTimeInterval timeOutSeconds;

    BOOL shouldResetUploadProgress;
    BOOL shouldResetDownloadProgress;
    ASIHTTPRequest *mainRequest;
    BOOL showAccurateProgress;
    BOOL updatedProgress;
    BOOL haveBuiltPostBody;

    unsigned long long uploadBufferSize;
    NSStringEncoding defaultResponseEncoding;
    NSStringEncoding responseEncoding;
    BOOL allowResumeForFileDownloads;
    NSDictionary *userInfo;
    NSInteger tag;

    BOOL useHTTPVersionOne;
    BOOL shouldRedirect;
    BOOL needsRedirect;
    int redirectCount;

    BOOL validatesSecureCertificate;
    SecIdentityRef clientCertificateIdentity;
    NSArray *clientCertificates;

    NSString *proxyHost;
    int proxyPort;
    NSString *proxyType;
    NSURL *PACurl;

    int authenticationNeeded;
    BOOL shouldPresentCredentialsBeforeChallenge;
    BOOL inProgress;
    BOOL readStreamIsScheduled;

    int numberOfTimesToRetryOnTimeout;
    int retryCount;
    BOOL willRetryRequest;

    BOOL shouldAttemptPersistentConnection;
    NSTimeInterval persistentConnectionTimeoutSeconds;
    BOOL connectionCanBeReused;
    NSMutableDictionary *connectionInfo;

    BOOL shouldUseRFC2616RedirectBehaviour;
    BOOL downloadComplete;
    NSNumber *requestID;
    NSString *runLoopMode;
    NSTimer *statusTimer;

    id <ASICacheDelegate> downloadCache;
    ASICachePolicy cachePolicy;
    ASICacheStoragePolicy cacheStoragePolicy;
    BOOL didUseCachedResponse;
    NSTimeInterval secondsToCache;

    ASIDataDecompressor *dataDecompressor;
    BOOL shouldWaitToInflateCompressedResponses;

    BOOL isPACFileRequest;
    ASIHTTPRequest *PACFileRequest;
    NSInputStream *PACFileReadStream;
    NSMutableData *PACFileData;

    BOOL isSynchronous;

#if NS_BLOCKS_AVAILABLE
    ASIBasicBlock startedBlock;
    ASIHeadersBlock headersReceivedBlock;
    ASIBasicBlock completionBlock;
    ASIBasicBlock failureBlock;
    ASIProgressBlock bytesReceivedBlock;
    ASIProgressBlock bytesSentBlock;
    ASISizeBlock downloadSizeIncrementedBlock;
    ASISizeBlock uploadSizeIncrementedBlock;
    ASIDataBlock dataReceivedBlock;
    ASIBasicBlock authenticationNeededBlock;
    ASIBasicBlock proxyAuthenticationNeededBlock;
    ASIBasicBlock requestRedirectedBlock;
#endif
}

+ (id)requestWithURL:(NSURL *)newURL;
+ (id)requestWithURL:(NSURL *)newURL usingCache:(id <ASICacheDelegate>)cache;
+ (id)requestWithURL:(NSURL *)newURL usingCache:(id <ASICacheDelegate>)cache andCachePolicy:(ASICachePolicy)policy;

- (id)initWithURL:(NSURL *)newURL;

- (void)addRequestHeader:(NSString *)header value:(NSString *)value;
- (void)buildPostBody;
- (void)setupPostBody;
- (void)appendPostData:(NSData *)data;
- (void)appendPostDataFromFile:(NSString *)file;

- (void)startSynchronous;
- (void)startAsynchronous;

- (void)cancel;
- (void)clearDelegatesAndCancel;

- (NSString *)responseString;
- (BOOL)isResponseCompressed;
- (NSData *)responseData;

- (ASIHTTPRequest *)HEADRequest;
- (void)redirectToURL:(NSURL *)newURL;
- (void)retryUsingSuppliedCredentials;
- (void)cancelAuthentication;
- (void)failAuthentication;
- (void)failWithError:(NSError *)theError;
- (void)addBasicAuthenticationHeaderWithUsername:(NSString *)theUsername andPassword:(NSString *)thePassword;
- (void)setClientCertificateIdentity:(SecIdentityRef)identity;
- (void)performThrottling;
- (NSNumber *)connectionID;

+ (void)clearSession;
+ (NSMutableArray *)sessionCookies;
+ (void)setSessionCookies:(NSMutableArray *)newCookies;
+ (void)addSessionCookie:(NSHTTPCookie *)newCookie;

+ (NSTimeInterval)defaultTimeOutSeconds;
+ (void)setDefaultTimeOutSeconds:(NSTimeInterval)newTimeOutSeconds;

+ (NSString *)defaultUserAgentString;
+ (void)setDefaultUserAgentString:(NSString *)newDefaultUserAgent;
+ (NSString *)mimeTypeForFileAtPath:(NSString *)path;

+ (BOOL)isBandwidthThrottled;
+ (unsigned long)maxBandwidthPerSecond;
+ (void)setMaxBandwidthPerSecond:(unsigned long)bytes;
+ (void)incrementBandwidthUsedInLastSecond:(unsigned long)bytes;
+ (void)recordBandwidthUsage;
+ (unsigned long)averageBandwidthUsedPerSecond;
+ (void)measureBandwidthUsage;
+ (unsigned long)maxUploadReadLength;

+ (NSOperationQueue *)sharedQueue;
+ (void)setDefaultCache:(id <ASICacheDelegate>)cache;
+ (id <ASICacheDelegate>)defaultCache;

+ (BOOL)isNetworkInUse;
+ (void)setShouldUpdateNetworkActivityIndicator:(BOOL)newShouldUpdate;
+ (void)showNetworkActivityIndicator;
+ (void)hideNetworkActivityIndicator;
+ (void)hideNetworkActivityIndicatorAfterDelay;
+ (void)hideNetworkActivityIndicatorIfNeeeded;

+ (NSThread *)threadForRequest:(ASIHTTPRequest *)request;
+ (void)runRequests;
+ (void)expirePersistentConnections;

+ (void)performSelector:(SEL)selector onTarget:(id *)target withObject:(id)object amount:(void *)amount callerToRetain:(id)caller;
+ (void)performInvocation:(NSInvocation *)invocation onTarget:(id *)target releasingObject:(id)object;
+ (void)updateProgressIndicator:(id *)indicator withProgress:(unsigned long long)progress ofTotal:(unsigned long long)total;
+ (BOOL)removeFileAtPath:(NSString *)path error:(NSError **)err;

+ (NSMutableArray *)sessionProxyCredentialsStore;
+ (NSMutableArray *)sessionCredentialsStore;
+ (void)storeProxyAuthenticationCredentialsInSessionStore:(NSDictionary *)newCredentials;
+ (void)storeAuthenticationCredentialsInSessionStore:(NSDictionary *)newCredentials;
+ (void)removeProxyAuthenticationCredentialsFromSessionStore:(NSDictionary *)credentials;
+ (void)removeAuthenticationCredentialsFromSessionStore:(NSDictionary *)credentials;

+ (void)saveCredentials:(NSURLCredential *)credentials forHost:(NSString *)host port:(int)port protocol:(NSString *)protocol realm:(NSString *)realm;
+ (void)saveCredentials:(NSURLCredential *)credentials forProxy:(NSString *)proxy port:(int)port realm:(NSString *)realm;
+ (NSURLCredential *)savedCredentialsForHost:(NSString *)host port:(int)port protocol:(NSString *)protocol realm:(NSString *)realm;
+ (NSURLCredential *)savedCredentialsForProxy:(NSString *)proxy port:(int)port protocol:(NSString *)protocol realm:(NSString *)realm;
+ (void)removeCredentialsForHost:(NSString *)host port:(int)port protocol:(NSString *)protocol realm:(NSString *)realm;
+ (void)removeCredentialsForProxy:(NSString *)proxy port:(int)port realm:(NSString *)realm;

+ (NSString *)base64forData:(NSData *)theData;
+ (NSDate *)expiryDateForRequest:(ASIHTTPRequest *)request maxAge:(NSTimeInterval)maxAge;
+ (NSDate *)dateFromRFC1123String:(NSString *)value;
+ (void)parseMimeType:(NSString **)mimeType andResponseEncoding:(NSStringEncoding *)stringEncoding fromContentType:(NSString *)contentType;

#if NS_BLOCKS_AVAILABLE
- (void)setStartedBlock:(ASIBasicBlock)aStartedBlock;
- (void)setHeadersReceivedBlock:(ASIHeadersBlock)aReceivedBlock;
- (void)setCompletionBlock:(ASIBasicBlock)aCompletionBlock;
- (void)setFailedBlock:(ASIBasicBlock)aFailedBlock;
- (void)setBytesReceivedBlock:(ASIProgressBlock)aBytesReceivedBlock;
- (void)setBytesSentBlock:(ASIProgressBlock)aBytesSentBlock;
- (void)setDownloadSizeIncrementedBlock:(ASISizeBlock)aDownloadSizeIncrementedBlock;
- (void)setUploadSizeIncrementedBlock:(ASISizeBlock)anUploadSizeIncrementedBlock;
- (void)setDataReceivedBlock:(ASIDataBlock)aDataReceivedBlock;
- (void)setAuthenticationNeededBlock:(ASIBasicBlock)anAuthenticationNeededBlock;
- (void)setProxyAuthenticationNeededBlock:(ASIBasicBlock)aProxyAuthenticationNeededBlock;
- (void)setRequestRedirectedBlock:(ASIBasicBlock)aRequestRedirectedBlock;
#endif

@property (retain) NSString *username;
@property (retain) NSString *password;
@property (retain) NSString *userAgentString;
@property (retain) NSString *domain;
@property (retain) NSString *proxyUsername;
@property (retain) NSString *proxyPassword;
@property (retain) NSString *proxyDomain;
@property (retain) NSString *proxyHost;
@property (assign) int proxyPort;
@property (retain) NSString *proxyType;
@property (retain, nonatomic, setter=setURL:) NSURL *url;
@property (retain) NSURL *originalURL;
@property (assign, nonatomic) id delegate;
@property (retain, nonatomic) id queue;
@property (assign, nonatomic) id uploadProgressDelegate;
@property (assign, nonatomic) id downloadProgressDelegate;
@property (assign) BOOL useKeychainPersistence;
@property (assign) BOOL useSessionPersistence;
@property (retain) NSString *downloadDestinationPath;
@property (retain) NSString *temporaryFileDownloadPath;
@property (retain) NSString *temporaryUncompressedDataDownloadPath;
@property (assign) SEL didStartSelector;
@property (assign) SEL didReceiveResponseHeadersSelector;
@property (assign) SEL willRedirectSelector;
@property (assign) SEL didFinishSelector;
@property (assign) SEL didFailSelector;
@property (assign) SEL didReceiveDataSelector;
@property (retain) NSError *error;
@property (retain) NSDictionary *responseHeaders;
@property (retain) NSMutableDictionary *requestHeaders;
@property (retain) NSMutableArray *requestCookies;
@property (assign) BOOL useCookiePersistence;
@property (retain) NSDictionary *requestCredentials;
@property (retain) NSDictionary *proxyCredentials;
@property (retain) NSMutableData *rawResponseData;
@property (assign) NSTimeInterval timeOutSeconds;
@property (retain, nonatomic) NSString *requestMethod;
@property (retain) NSMutableData *postBody;
@property (assign) unsigned long long contentLength;
@property (assign) unsigned long long postLength;
@property (assign) BOOL shouldResetDownloadProgress;
@property (assign) BOOL shouldResetUploadProgress;
@property (assign) ASIHTTPRequest *mainRequest;
@property (assign) BOOL showAccurateProgress;
@property (assign) unsigned long long totalBytesRead;
@property (assign) unsigned long long totalBytesSent;
@property (assign) NSStringEncoding defaultResponseEncoding;
@property (assign) NSStringEncoding responseEncoding;
@property (assign) BOOL allowCompressedResponse;
@property (assign) BOOL allowResumeForFileDownloads;
@property (retain) NSDictionary *userInfo;
@property (assign) NSInteger tag;
@property (retain) NSString *postBodyFilePath;
@property (assign) BOOL shouldStreamPostDataFromDisk;
@property (assign) BOOL didCreateTemporaryPostDataFile;
@property (assign) BOOL useHTTPVersionOne;
@property (assign) BOOL shouldRedirect;
@property (assign) BOOL validatesSecureCertificate;
@property (assign) BOOL shouldCompressRequestBody;
@property (retain) NSURL *PACurl;
@property (retain) NSString *authenticationScheme;
@property (retain) NSString *proxyAuthenticationScheme;
@property (assign) BOOL shouldPresentAuthenticationDialog;
@property (assign) BOOL shouldPresentProxyAuthenticationDialog;
@property (assign) BOOL shouldPresentCredentialsBeforeChallenge;
@property (assign) BOOL haveBuiltRequestHeaders;
@property (assign, nonatomic) BOOL haveBuiltPostBody;
@property (assign) int numberOfTimesToRetryOnTimeout;
@property (assign) BOOL shouldAttemptPersistentConnection;
@property (assign) NSTimeInterval persistentConnectionTimeoutSeconds;
@property (assign) BOOL shouldUseRFC2616RedirectBehaviour;
@property (assign) id <ASICacheDelegate> downloadCache;
@property (assign) ASICachePolicy cachePolicy;
@property (assign) ASICacheStoragePolicy cacheStoragePolicy;
@property (assign) NSTimeInterval secondsToCache;
@property (retain) NSArray *clientCertificates;
@property (retain) ASIDataDecompressor *dataDecompressor;
@property (assign) BOOL shouldWaitToInflateCompressedResponses;

@property (assign) BOOL complete;
@property (retain) NSArray *responseCookies;
@property (assign) int responseStatusCode;
@property (retain, nonatomic) NSDate *lastActivityTime;
@property (assign) unsigned long long partialDownloadSize;
@property (assign, nonatomic) unsigned long long uploadBufferSize;
@property (retain, nonatomic) NSOutputStream *postBodyWriteStream;
@property (retain, nonatomic) NSInputStream *postBodyReadStream;
@property (assign, nonatomic) unsigned long long lastBytesRead;
@property (assign, nonatomic) unsigned long long lastBytesSent;
@property (retain) NSRecursiveLock *cancelledLock;
@property (retain, nonatomic) NSOutputStream *fileDownloadOutputStream;
@property (retain, nonatomic) NSOutputStream *inflatedFileDownloadOutputStream;
@property (assign) int authenticationRetryCount;
@property (assign) int proxyAuthenticationRetryCount;
@property (assign, nonatomic) BOOL updatedProgress;
@property (assign, nonatomic) BOOL needsRedirect;
@property (assign, nonatomic) int redirectCount;
@property (retain, nonatomic) NSData *compressedPostBody;
@property (retain, nonatomic) NSString *compressedPostBodyFilePath;
@property (retain) NSString *authenticationRealm;
@property (retain) NSString *proxyAuthenticationRealm;
@property (retain) NSString *responseStatusMessage;
@property (assign) BOOL inProgress;
@property (assign) int retryCount;
@property (assign) BOOL willRetryRequest;
@property (assign) BOOL connectionCanBeReused;
@property (retain, nonatomic) NSMutableDictionary *connectionInfo;
@property (retain, nonatomic) NSInputStream *readStream;
@property (assign) int authenticationNeeded;
@property (assign, nonatomic) BOOL readStreamIsScheduled;
@property (assign, nonatomic) BOOL downloadComplete;
@property (retain) NSNumber *requestID;
@property (assign, nonatomic) NSString *runLoopMode;
@property (retain, nonatomic) NSTimer *statusTimer;
@property (assign) BOOL didUseCachedResponse;
@property (retain, nonatomic) NSURL *redirectURL;
@property (assign, nonatomic) BOOL isPACFileRequest;
@property (retain, nonatomic) ASIHTTPRequest *PACFileRequest;
@property (retain, nonatomic) NSInputStream *PACFileReadStream;
@property (retain, nonatomic) NSMutableData *PACFileData;
@property (assign, nonatomic, setter=setSynchronous:) BOOL isSynchronous;

@end
