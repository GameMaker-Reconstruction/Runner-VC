#import <Foundation/Foundation.h>
#include <zlib.h>

@interface ASIDataCompressor : NSObject {
    BOOL streamReady;
    z_stream zStream;
}

+ (id)compressor;

- (NSError *)setupStream;
- (NSError *)closeStream;

- (NSData *)compressBytes:(Bytef *)bytes length:(NSUInteger)length error:(NSError **)err shouldFinish:(BOOL)shouldFinish;

+ (NSData *)compressData:(NSData *)uncompressedData error:(NSError **)err;
+ (BOOL)compressDataFromFile:(NSString *)sourcePath toFile:(NSString *)destinationPath error:(NSError **)err;

+ (NSError *)deflateErrorWithCode:(int)code;

@property (assign, readonly) BOOL streamReady;

@end
