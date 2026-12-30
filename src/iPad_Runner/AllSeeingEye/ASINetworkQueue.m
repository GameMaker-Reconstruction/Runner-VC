#import "ASINetworkQueue.h"
#import "ASIHTTPRequest.h"

@interface ASINetworkQueue ()

- (void)resetProgressDelegate:(id *)progressDelegate;
- (void)addHEADOperation:(NSOperation *)operation;

@end

@implementation ASINetworkQueue

@synthesize requestsCount;
@synthesize bytesUploadedSoFar;
@synthesize totalBytesToUpload;
@synthesize bytesDownloadedSoFar;
@synthesize totalBytesToDownload;
@synthesize shouldCancelAllRequestsOnFailure;
@synthesize uploadProgressDelegate;
@synthesize downloadProgressDelegate;
@synthesize requestDidStartSelector;
@synthesize requestDidReceiveResponseHeadersSelector;
@synthesize requestWillRedirectSelector;
@synthesize requestDidFinishSelector;
@synthesize requestDidFailSelector;
@synthesize queueDidFinishSelector;
@synthesize delegate;
@synthesize showAccurateProgress;
@synthesize userInfo;

- (id)init
{
    self = [super init];
    if (self) {
        [self setShouldCancelAllRequestsOnFailure:YES];
        [self setMaxConcurrentOperationCount:4];
        [self setSuspended:YES];
    }
    return self;
}

+ (id)queue
{
    return [[[self alloc] init] autorelease];
}

- (void)dealloc
{
    for (ASIHTTPRequest *request in [self operations]) {
        [request setQueue:nil];
    }
    [userInfo release];
    [super dealloc];
}

- (void)setSuspended:(BOOL)suspend
{
    [super setSuspended:suspend];
}

- (void)reset
{
    [self cancelAllOperations];
    [self setDelegate:nil];
    [self setDownloadProgressDelegate:nil];
    [self setUploadProgressDelegate:nil];
    [self setRequestDidStartSelector:NULL];
    [self setRequestDidReceiveResponseHeadersSelector:NULL];
    [self setRequestDidFailSelector:NULL];
    [self setRequestDidFinishSelector:NULL];
    [self setQueueDidFinishSelector:NULL];
    [self setSuspended:YES];
}

- (void)go
{
    [self setSuspended:NO];
}

- (void)cancelAllOperations
{
    [self setBytesUploadedSoFar:0];
    [self setTotalBytesToUpload:0];
    [self setBytesDownloadedSoFar:0];
    [self setTotalBytesToDownload:0];
    [super cancelAllOperations];
}

- (void)setUploadProgressDelegate:(id)newDelegate
{
    uploadProgressDelegate = newDelegate;
    [self resetProgressDelegate:&uploadProgressDelegate];
}

- (void)setDownloadProgressDelegate:(id)newDelegate
{
    downloadProgressDelegate = newDelegate;
    [self resetProgressDelegate:&downloadProgressDelegate];
}

- (void)resetProgressDelegate:(id *)progressDelegate
{
    if (!progressDelegate || !*progressDelegate) {
        return;
    }

    if ([*progressDelegate respondsToSelector:@selector(setMaxValue:)]) {
        double maxVal = 1.0;
        [ASIHTTPRequest performSelector:@selector(setMaxValue:)
                               onTarget:progressDelegate
                             withObject:nil
                                 amount:&maxVal
                         callerToRetain:self];
    }
    if ([*progressDelegate respondsToSelector:@selector(setDoubleValue:)]) {
        double minVal = 0.0;
        [ASIHTTPRequest performSelector:@selector(setDoubleValue:)
                               onTarget:progressDelegate
                             withObject:nil
                                 amount:&minVal
                         callerToRetain:self];
    } else if ([*progressDelegate respondsToSelector:@selector(setProgress:)]) {
        float minVal = 0.0f;
        [ASIHTTPRequest performSelector:@selector(setProgress:)
                               onTarget:progressDelegate
                             withObject:nil
                                 amount:&minVal
                         callerToRetain:self];
    }
}

- (void)addHEADOperation:(NSOperation *)operation
{
    if ([operation isKindOfClass:[ASIHTTPRequest class]]) {
        ASIHTTPRequest *request = (ASIHTTPRequest *)operation;
        [request setRequestMethod:@"HEAD"];
        [request setQueuePriority:NSOperationQueuePriorityVeryHigh];
        [request setShowAccurateProgress:YES];
        [request setQueue:self];
        [super addOperation:request];
    }
}

- (void)addOperation:(NSOperation *)operation
{
    if (![operation isKindOfClass:[ASIHTTPRequest class]]) {
        [NSException raise:@"AttemptToAddInvalidRequest"
                    format:@"Attempted to add an object that was not an ASIHTTPRequest to an ASINetworkQueue"];
    }

    [self setRequestsCount:[self requestsCount] + 1];

    ASIHTTPRequest *request = (ASIHTTPRequest *)operation;

    if ([self showAccurateProgress]) {
        [request buildPostBody];
        if ([[request requestMethod] isEqualToString:@"GET"] && [self isSuspended]) {
            ASIHTTPRequest *headRequest = [request HEADRequest];
            [self addHEADOperation:headRequest];
            [request addDependency:headRequest];

            if ([request shouldResetDownloadProgress]) {
                [self resetProgressDelegate:&downloadProgressDelegate];
                [request setShouldResetDownloadProgress:NO];
            }
        }
        [request buildPostBody];
        [self request:nil incrementUploadSizeBy:(long long)[request postLength]];
    } else {
        [self request:nil incrementDownloadSizeBy:1];
        [self request:nil incrementUploadSizeBy:1];
    }

    if ([request shouldResetUploadProgress]) {
        [self resetProgressDelegate:&uploadProgressDelegate];
        [request setShouldResetUploadProgress:NO];
    }

    [request setShowAccurateProgress:[self showAccurateProgress]];
    [request setQueue:self];
    [super addOperation:request];
}

- (void)requestStarted:(ASIHTTPRequest *)request
{
    if ([self requestDidStartSelector]) {
        [[self delegate] performSelector:[self requestDidStartSelector] withObject:request];
    }
}

- (void)request:(ASIHTTPRequest *)request didReceiveResponseHeaders:(NSDictionary *)responseHeaders
{
    if ([self requestDidReceiveResponseHeadersSelector]) {
        [[self delegate] performSelector:[self requestDidReceiveResponseHeadersSelector]
                              withObject:request
                              withObject:responseHeaders];
    }
}

- (void)request:(ASIHTTPRequest *)request willRedirectToURL:(NSURL *)newURL
{
    if ([self requestWillRedirectSelector]) {
        [[self delegate] performSelector:[self requestWillRedirectSelector]
                              withObject:request
                              withObject:newURL];
    }
}

- (void)requestFinished:(ASIHTTPRequest *)request
{
    [self setRequestsCount:[self requestsCount] - 1];
    if ([self requestDidFinishSelector]) {
        [[self delegate] performSelector:[self requestDidFinishSelector] withObject:request];
    }
    if ([self requestsCount] == 0 && [self queueDidFinishSelector]) {
        [[self delegate] performSelector:[self queueDidFinishSelector] withObject:self];
    }
}

- (void)requestFailed:(ASIHTTPRequest *)request
{
    [self setRequestsCount:[self requestsCount] - 1];
    if ([self requestDidFailSelector]) {
        [[self delegate] performSelector:[self requestDidFailSelector] withObject:request];
    }
    if ([self requestsCount] == 0 && [self queueDidFinishSelector]) {
        [[self delegate] performSelector:[self queueDidFinishSelector] withObject:self];
    }
    if ([self shouldCancelAllRequestsOnFailure] && [self requestsCount] > 0) {
        [self cancelAllOperations];
    }
}

- (void)request:(ASIHTTPRequest *)request didReceiveBytes:(long long)bytes
{
    (void)request;
    [self setBytesDownloadedSoFar:(unsigned long long)((long long)[self bytesDownloadedSoFar] + bytes)];
    if ([self downloadProgressDelegate]) {
        [ASIHTTPRequest updateProgressIndicator:&downloadProgressDelegate
                                   withProgress:[self bytesDownloadedSoFar]
                                        ofTotal:[self totalBytesToDownload]];
    }
}

- (void)request:(ASIHTTPRequest *)request didSendBytes:(long long)bytes
{
    (void)request;
    [self setBytesUploadedSoFar:(unsigned long long)((long long)[self bytesUploadedSoFar] + bytes)];
    if ([self uploadProgressDelegate]) {
        [ASIHTTPRequest updateProgressIndicator:&uploadProgressDelegate
                                   withProgress:[self bytesUploadedSoFar]
                                        ofTotal:[self totalBytesToUpload]];
    }
}

- (void)request:(ASIHTTPRequest *)request incrementDownloadSizeBy:(long long)newLength
{
    (void)request;
    [self setTotalBytesToDownload:(unsigned long long)((long long)[self totalBytesToDownload] + newLength)];
}

- (void)request:(ASIHTTPRequest *)request incrementUploadSizeBy:(long long)newLength
{
    (void)request;
    [self setTotalBytesToUpload:(unsigned long long)((long long)[self totalBytesToUpload] + newLength)];
}

- (void)authenticationNeededForRequest:(ASIHTTPRequest *)request
{
    if ([[self delegate] respondsToSelector:@selector(authenticationNeededForRequest:)]) {
        [[self delegate] performSelector:@selector(authenticationNeededForRequest:) withObject:request];
    }
}

- (void)proxyAuthenticationNeededForRequest:(ASIHTTPRequest *)request
{
    if ([[self delegate] respondsToSelector:@selector(proxyAuthenticationNeededForRequest:)]) {
        [[self delegate] performSelector:@selector(proxyAuthenticationNeededForRequest:) withObject:request];
    }
}

- (BOOL)respondsToSelector:(SEL)selector
{
    if (selector == @selector(authenticationNeededForRequest:) ||
        selector == @selector(proxyAuthenticationNeededForRequest:)) {
        return [[self delegate] respondsToSelector:selector];
    } else if (selector == @selector(request:willRedirectToURL:)) {
        if (![self requestWillRedirectSelector]) {
            return NO;
        }
        return [[self delegate] respondsToSelector:[self requestWillRedirectSelector]];
    }
    return [super respondsToSelector:selector];
}

- (id)copyWithZone:(NSZone *)zone
{
    ASINetworkQueue *newQueue = [[[self class] allocWithZone:zone] init];
    [newQueue setDelegate:[self delegate]];
    [newQueue setRequestDidStartSelector:[self requestDidStartSelector]];
    [newQueue setRequestWillRedirectSelector:[self requestWillRedirectSelector]];
    [newQueue setRequestDidReceiveResponseHeadersSelector:[self requestDidReceiveResponseHeadersSelector]];
    [newQueue setRequestDidFinishSelector:[self requestDidFinishSelector]];
    [newQueue setRequestDidFailSelector:[self requestDidFailSelector]];
    [newQueue setQueueDidFinishSelector:[self queueDidFinishSelector]];
    [newQueue setUploadProgressDelegate:[self uploadProgressDelegate]];
    [newQueue setDownloadProgressDelegate:[self downloadProgressDelegate]];
    [newQueue setShouldCancelAllRequestsOnFailure:[self shouldCancelAllRequestsOnFailure]];
    [newQueue setShowAccurateProgress:[self showAccurateProgress]];
    [newQueue setUserInfo:[[[self userInfo] copyWithZone:zone] autorelease]];
    return newQueue;
}

@end
