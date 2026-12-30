#import <Foundation/Foundation.h>
#import "ASIHTTPRequestDelegate.h"
#import "ASIProgressDelegate.h"

@interface ASINetworkQueue : NSOperationQueue <ASIProgressDelegate, ASIHTTPRequestDelegate, NSCopying> {
    id delegate;

    SEL requestDidStartSelector;
    SEL requestDidReceiveResponseHeadersSelector;
    SEL requestWillRedirectSelector;
    SEL requestDidFinishSelector;
    SEL requestDidFailSelector;
    SEL queueDidFinishSelector;

    id uploadProgressDelegate;
    unsigned long long bytesUploadedSoFar;
    unsigned long long totalBytesToUpload;

    id downloadProgressDelegate;
    unsigned long long bytesDownloadedSoFar;
    unsigned long long totalBytesToDownload;

    BOOL shouldCancelAllRequestsOnFailure;
    int requestsCount;
    BOOL showAccurateProgress;
    NSDictionary *userInfo;
}

+ (id)queue;

- (void)reset;
- (void)go;
- (void)cancelAllOperations;

@property (assign) int requestsCount;
@property (assign, nonatomic, setter=setUploadProgressDelegate:) id uploadProgressDelegate;
@property (assign, nonatomic, setter=setDownloadProgressDelegate:) id downloadProgressDelegate;
@property (assign) SEL requestDidStartSelector;
@property (assign) SEL requestDidReceiveResponseHeadersSelector;
@property (assign) SEL requestWillRedirectSelector;
@property (assign) SEL requestDidFinishSelector;
@property (assign) SEL requestDidFailSelector;
@property (assign) SEL queueDidFinishSelector;
@property (assign) BOOL shouldCancelAllRequestsOnFailure;
@property (assign) id delegate;
@property (assign) BOOL showAccurateProgress;
@property (retain) NSDictionary *userInfo;
@property (assign) unsigned long long bytesUploadedSoFar;
@property (assign) unsigned long long totalBytesToUpload;
@property (assign) unsigned long long bytesDownloadedSoFar;
@property (assign) unsigned long long totalBytesToDownload;

@end
