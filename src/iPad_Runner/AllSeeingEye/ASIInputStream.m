#import "ASIInputStream.h"
#import "ASIHTTPRequest.h"

static NSLock *readLock = nil;

@implementation ASIInputStream

@synthesize stream;
@synthesize request;

+ (void)initialize
{
    if (self == [ASIInputStream class]) {
        readLock = [[NSLock alloc] init];
    }
}

+ (id)inputStreamWithFileAtPath:(NSString *)path request:(ASIHTTPRequest *)theRequest
{
    ASIInputStream *theStream = [[[self alloc] init] autorelease];
    [theStream setRequest:theRequest];
    [theStream setStream:[NSInputStream inputStreamWithFileAtPath:path]];
    return theStream;
}

+ (id)inputStreamWithData:(NSData *)data request:(ASIHTTPRequest *)theRequest
{
    ASIInputStream *theStream = [[[self alloc] init] autorelease];
    [theStream setRequest:theRequest];
    [theStream setStream:[NSInputStream inputStreamWithData:data]];
    return theStream;
}

- (void)dealloc
{
    [stream release];
    [super dealloc];
}

- (NSInteger)read:(uint8_t *)buffer maxLength:(NSUInteger)len
{
    [readLock lock];
    if ([ASIHTTPRequest isBandwidthThrottled]) {
        unsigned long maxLength = [ASIHTTPRequest maxUploadReadLength];
        if (maxLength < len) {
            len = (maxLength > 0) ? (NSUInteger)maxLength : 1;
        }
        [request performThrottling];
    }
    [readLock unlock];

    NSInteger bytesRead = [stream read:buffer maxLength:len];
    if (bytesRead > 0) {
        [ASIHTTPRequest incrementBandwidthUsedInLastSecond:(unsigned long)bytesRead];
    }
    return bytesRead;
}

- (void)open
{
    [stream open];
}

- (void)close
{
    [stream close];
}

- (id)delegate
{
    return [stream delegate];
}

- (void)setDelegate:(id)delegate
{
    [stream setDelegate:delegate];
}

- (void)scheduleInRunLoop:(NSRunLoop *)aRunLoop forMode:(NSString *)mode
{
    [stream scheduleInRunLoop:aRunLoop forMode:mode];
}

- (void)removeFromRunLoop:(NSRunLoop *)aRunLoop forMode:(NSString *)mode
{
    [stream removeFromRunLoop:aRunLoop forMode:mode];
}

- (id)propertyForKey:(NSString *)key
{
    return [stream propertyForKey:key];
}

- (BOOL)setProperty:(id)property forKey:(NSString *)key
{
    return [stream setProperty:property forKey:key];
}

- (NSStreamStatus)streamStatus
{
    return [stream streamStatus];
}

- (NSError *)streamError
{
    return [stream streamError];
}

- (NSMethodSignature *)methodSignatureForSelector:(SEL)aSelector
{
    return [stream methodSignatureForSelector:aSelector];
}

- (void)forwardInvocation:(NSInvocation *)anInvocation
{
    [anInvocation invokeWithTarget:stream];
}

@end
