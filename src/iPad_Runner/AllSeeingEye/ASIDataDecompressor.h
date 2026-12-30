#import <Foundation/Foundation.h>
#include <zlib.h>

@interface ASIDataDecompressor : NSObject {
    BOOL streamReady;
    z_stream zStream;
}

+ (id)decompressor;

- (NSError *)setupStream;
- (NSError *)closeStream;

- (NSData *)uncompressBytes:(Bytef *)bytes length:(NSUInteger)length error:(NSError **)err;

+ (NSData *)uncompressData:(NSData *)compressedData error:(NSError **)err;
+ (BOOL)uncompressDataFromFile:(NSString *)sourcePath toFile:(NSString *)destinationPath error:(NSError **)err;

+ (NSError *)inflateErrorWithCode:(int)code;

@property (assign, readonly) BOOL streamReady;

@end
