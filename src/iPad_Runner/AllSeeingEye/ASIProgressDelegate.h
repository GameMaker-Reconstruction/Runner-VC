#import <Foundation/Foundation.h>

@class ASIHTTPRequest;

@protocol ASIProgressDelegate <NSObject>

@optional

- (void)setProgress:(float)newProgress;
- (void)request:(ASIHTTPRequest *)request didReceiveBytes:(long long)bytes;
- (void)request:(ASIHTTPRequest *)request didSendBytes:(long long)bytes;
- (void)request:(ASIHTTPRequest *)request incrementDownloadSizeBy:(long long)newLength;
- (void)request:(ASIHTTPRequest *)request incrementUploadSizeBy:(long long)newLength;

@end
