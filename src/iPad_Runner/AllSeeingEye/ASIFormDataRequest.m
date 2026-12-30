#import "ASIFormDataRequest.h"

@implementation ASIFormDataRequest

@synthesize postData;
@synthesize fileData;
@synthesize postFormat;
@synthesize stringEncoding;

+ (id)requestWithURL:(NSURL *)newURL
{
    return [[[self alloc] initWithURL:newURL] autorelease];
}

- (id)initWithURL:(NSURL *)newURL
{
    self = [super initWithURL:newURL];
    if (self) {
        [self setPostFormat:ASIURLEncodedPostFormat];
        [self setStringEncoding:NSUTF8StringEncoding];
        [self setRequestMethod:@"POST"];
    }
    return self;
}

- (void)dealloc
{
    [postData release];
    [fileData release];
    [super dealloc];
}

- (NSString *)encodeURL:(NSString *)string
{
    if (!string) {
        return @"";
    }
    NSData *data = [string dataUsingEncoding:[self stringEncoding]];
    if (!data) {
        return @"";
    }
    const unsigned char *bytes = (const unsigned char *)[data bytes];
    NSUInteger len = [data length];
    NSMutableString *escaped = [NSMutableString stringWithCapacity:len * 2];
    for (NSUInteger i = 0; i < len; i++) {
        unsigned char c = bytes[i];
        if ((c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '.' || c == '_') {
            [escaped appendFormat:@"%c", c];
        } else {
            [escaped appendFormat:@"%%%02X", c];
        }
    }
    return escaped;
}

- (void)addPostValue:(id <NSObject>)value forKey:(NSString *)key
{
    if (!key) {
        return;
    }
    if (![self postData]) {
        [self setPostData:[NSMutableArray array]];
    }
    NSMutableDictionary *keyValuePair = [NSMutableDictionary dictionaryWithCapacity:2];
    [keyValuePair setValue:key forKey:@"key"];
    [keyValuePair setValue:[value description] forKey:@"value"];
    [[self postData] addObject:keyValuePair];
}

- (void)setPostValue:(id <NSObject>)value forKey:(NSString *)key
{
    NSUInteger i;
    for (i = 0; i < [[self postData] count]; i++) {
        NSDictionary *val = [[self postData] objectAtIndex:i];
        if ([[val objectForKey:@"key"] isEqualToString:key]) {
            [[self postData] removeObjectAtIndex:i];
            i--;
        }
    }
    [self addPostValue:value forKey:key];
}

- (void)addFile:(NSString *)filePath forKey:(NSString *)key
{
    [self addFile:filePath withFileName:nil andContentType:nil forKey:key];
}

- (void)addFile:(NSString *)filePath withFileName:(NSString *)fileName andContentType:(NSString *)contentType forKey:(NSString *)key
{
    BOOL isDirectory = NO;
    NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];
    BOOL fileExists = [fileManager fileExistsAtPath:filePath isDirectory:&isDirectory];
    if (!fileExists || isDirectory) {
        NSString *desc = [NSString stringWithFormat:@"No file exists at %@", filePath];
        [self failWithError:[NSError errorWithDomain:NetworkRequestErrorDomain
                                                code:ASIInternalErrorWhileBuildingRequestType
                                            userInfo:[NSDictionary dictionaryWithObjectsAndKeys:desc, NSLocalizedDescriptionKey, nil]]];
    }

    if (!fileName) {
        fileName = [filePath lastPathComponent];
    }
    if (!contentType) {
        contentType = [ASIHTTPRequest mimeTypeForFileAtPath:filePath];
    }
    [self addData:filePath withFileName:fileName andContentType:contentType forKey:key];
}

- (void)setFile:(NSString *)filePath forKey:(NSString *)key
{
    [self setFile:filePath withFileName:nil andContentType:nil forKey:key];
}

- (void)setFile:(NSString *)filePath withFileName:(NSString *)fileName andContentType:(NSString *)contentType forKey:(NSString *)key
{
    NSUInteger i;
    for (i = 0; i < [[self fileData] count]; i++) {
        NSDictionary *val = [[self fileData] objectAtIndex:i];
        if ([[val objectForKey:@"key"] isEqualToString:key]) {
            [[self fileData] removeObjectAtIndex:i];
            i--;
        }
    }
    [self addFile:filePath withFileName:fileName andContentType:contentType forKey:key];
}

- (void)addData:(id)data forKey:(NSString *)key
{
    [self addData:data withFileName:@"file" andContentType:nil forKey:key];
}

- (void)addData:(id)data withFileName:(NSString *)fileName andContentType:(NSString *)contentType forKey:(NSString *)key
{
    if (![self fileData]) {
        [self setFileData:[NSMutableArray array]];
    }
    if (!contentType) {
        contentType = @"application/octet-stream";
    }

    NSMutableDictionary *fileInfo = [NSMutableDictionary dictionaryWithCapacity:4];
    [fileInfo setValue:key forKey:@"key"];
    [fileInfo setValue:fileName forKey:@"fileName"];
    [fileInfo setValue:contentType forKey:@"contentType"];
    [fileInfo setValue:data forKey:@"data"];
    [[self fileData] addObject:fileInfo];
}

- (void)setData:(id)data forKey:(NSString *)key
{
    [self setData:data withFileName:@"file" andContentType:nil forKey:key];
}

- (void)setData:(id)data withFileName:(NSString *)fileName andContentType:(NSString *)contentType forKey:(NSString *)key
{
    NSUInteger i;
    for (i = 0; i < [[self fileData] count]; i++) {
        NSDictionary *val = [[self fileData] objectAtIndex:i];
        if ([[val objectForKey:@"key"] isEqualToString:key]) {
            [[self fileData] removeObjectAtIndex:i];
            i--;
        }
    }
    [self addData:data withFileName:fileName andContentType:contentType forKey:key];
}

- (void)buildPostBody
{
    if ([self haveBuiltPostBody]) {
        return;
    }

    if (![self postData] && ![self fileData]) {
        [super buildPostBody];
        return;
    }

    if ([[self fileData] count] > 0) {
        [self setShouldStreamPostDataFromDisk:YES];
    }

    if ([self postFormat] == ASIURLEncodedPostFormat) {
        [self buildURLEncodedPostBody];
    } else {
        [self buildMultipartFormDataPostBody];
    }

    [super buildPostBody];
}

- (void)buildMultipartFormDataPostBody
{
    NSString *charset = (NSString *)CFStringConvertEncodingToIANACharSetName(
        CFStringConvertNSStringEncodingToEncoding([self stringEncoding]));

    CFUUIDRef uuid = CFUUIDCreate(nil);
    NSString *uuidString = [(NSString *)CFUUIDCreateString(nil, uuid) autorelease];
    CFRelease(uuid);

    NSString *stringBoundary = [NSString stringWithFormat:@"0xKhTmLbOuNdArY-%@", uuidString];

    [self addRequestHeader:@"Content-Type"
                     value:[NSString stringWithFormat:@"multipart/form-data; charset=%@; boundary=%@", charset, stringBoundary]];

    [self appendPostString:[NSString stringWithFormat:@"--%@\r\n", stringBoundary]];

    NSString *endItemBoundary = [NSString stringWithFormat:@"\r\n--%@\r\n", stringBoundary];

    NSUInteger i = 0;
    for (NSDictionary *val in [self postData]) {
        [self appendPostString:[NSString stringWithFormat:@"Content-Disposition: form-data; name=\"%@\"\r\n\r\n",
                                [val objectForKey:@"key"]]];
        [self appendPostString:[val objectForKey:@"value"]];
        i++;
        if (i != [[self postData] count] || [[self fileData] count] > 0) {
            [self appendPostString:endItemBoundary];
        }
    }

    i = 0;
    for (NSDictionary *val in [self fileData]) {
        [self appendPostString:[NSString stringWithFormat:@"Content-Disposition: form-data; name=\"%@\"; filename=\"%@\"\r\n",
                                [val objectForKey:@"key"], [val objectForKey:@"fileName"]]];
        [self appendPostString:[NSString stringWithFormat:@"Content-Type: %@\r\n\r\n", [val objectForKey:@"contentType"]]];

        id data = [val objectForKey:@"data"];
        if ([data isKindOfClass:[NSString class]]) {
            [self appendPostDataFromFile:data];
        } else {
            [self appendPostData:data];
        }
        i++;
        if (i != [[self fileData] count]) {
            [self appendPostString:endItemBoundary];
        }
    }

    [self appendPostString:[NSString stringWithFormat:@"\r\n--%@--\r\n", stringBoundary]];
}

- (void)buildURLEncodedPostBody
{
    if ([[self fileData] count] > 0) {
        [self setPostFormat:ASIMultipartFormDataPostFormat];
        [self buildMultipartFormDataPostBody];
        return;
    }

    NSString *charset = (NSString *)CFStringConvertEncodingToIANACharSetName(
        CFStringConvertNSStringEncodingToEncoding([self stringEncoding]));

    [self addRequestHeader:@"Content-Type"
                     value:[NSString stringWithFormat:@"application/x-www-form-urlencoded; charset=%@", charset]];

    NSUInteger i = 0;
    NSUInteger total = [[self postData] count];
    for (NSDictionary *val in [self postData]) {
        NSString *data = [NSString stringWithFormat:@"%@=%@%@",
                          [self encodeURL:[val objectForKey:@"key"]],
                          [self encodeURL:[val objectForKey:@"value"]],
                          ((i + 1) < total ? @"&" : @"")];
        [self appendPostString:data];
        i++;
    }
}

- (void)appendPostString:(NSString *)string
{
    [super appendPostData:[string dataUsingEncoding:[self stringEncoding]]];
}

- (id)copyWithZone:(NSZone *)zone
{
    ASIFormDataRequest *newRequest = [super copyWithZone:zone];
    [newRequest setPostData:[[[self postData] mutableCopyWithZone:zone] autorelease]];
    [newRequest setFileData:[[[self fileData] mutableCopyWithZone:zone] autorelease]];
    [newRequest setPostFormat:[self postFormat]];
    [newRequest setStringEncoding:[self stringEncoding]];
    [newRequest setRequestMethod:[self requestMethod]];
    return newRequest;
}

@end
