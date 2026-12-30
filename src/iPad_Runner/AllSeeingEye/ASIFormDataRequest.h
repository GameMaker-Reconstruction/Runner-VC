#import <Foundation/Foundation.h>
#import "ASIHTTPRequest.h"

typedef enum _ASIPostFormat {
    ASIMultipartFormDataPostFormat = 0,
    ASIURLEncodedPostFormat = 1
} ASIPostFormat;

@interface ASIFormDataRequest : ASIHTTPRequest <NSCopying> {
    NSMutableArray *postData;
    NSMutableArray *fileData;
    ASIPostFormat postFormat;
    NSStringEncoding stringEncoding;
}

+ (id)requestWithURL:(NSURL *)newURL;

- (void)addPostValue:(id <NSObject>)value forKey:(NSString *)key;
- (void)setPostValue:(id <NSObject>)value forKey:(NSString *)key;

- (void)addFile:(NSString *)filePath forKey:(NSString *)key;
- (void)addFile:(NSString *)filePath withFileName:(NSString *)fileName andContentType:(NSString *)contentType forKey:(NSString *)key;
- (void)setFile:(NSString *)filePath forKey:(NSString *)key;
- (void)setFile:(NSString *)filePath withFileName:(NSString *)fileName andContentType:(NSString *)contentType forKey:(NSString *)key;

- (void)addData:(id)data forKey:(NSString *)key;
- (void)addData:(id)data withFileName:(NSString *)fileName andContentType:(NSString *)contentType forKey:(NSString *)key;
- (void)setData:(id)data forKey:(NSString *)key;
- (void)setData:(id)data withFileName:(NSString *)fileName andContentType:(NSString *)contentType forKey:(NSString *)key;

- (void)buildPostBody;
- (void)buildMultipartFormDataPostBody;
- (void)buildURLEncodedPostBody;
- (void)appendPostString:(NSString *)string;
- (NSString *)encodeURL:(NSString *)string;

@property (retain) NSMutableArray *postData;
@property (retain) NSMutableArray *fileData;
@property (assign) ASIPostFormat postFormat;
@property (assign) NSStringEncoding stringEncoding;

@end
