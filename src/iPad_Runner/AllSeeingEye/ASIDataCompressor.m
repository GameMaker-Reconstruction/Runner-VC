#import "ASIDataCompressor.h"
#import "ASIHTTPRequest.h"
#include <stdlib.h>

#define DATA_CHUNK_SIZE 262144
#define COMPRESSION_AMOUNT Z_DEFAULT_COMPRESSION

@implementation ASIDataCompressor

@synthesize streamReady;

+ (id)compressor
{
    ASIDataCompressor *compressor = [[[self alloc] init] autorelease];
    [compressor setupStream];
    return compressor;
}

- (void)dealloc
{
    if (streamReady) {
        [self closeStream];
    }
    [super dealloc];
}

- (NSError *)setupStream
{
    if (streamReady) {
        return nil;
    }

    zStream.zalloc = Z_NULL;
    zStream.zfree = Z_NULL;
    zStream.opaque = Z_NULL;
    zStream.avail_in = 0;
    zStream.next_in = Z_NULL;

    int status = deflateInit2(&zStream, COMPRESSION_AMOUNT, Z_DEFLATED, (15 + 16), 8, Z_DEFAULT_STRATEGY);
    if (status != Z_OK) {
        return [[self class] deflateErrorWithCode:status];
    }

    streamReady = YES;
    return nil;
}

- (NSError *)closeStream
{
    if (!streamReady) {
        return nil;
    }

    streamReady = NO;
    int status = deflateEnd(&zStream);
    if (status != Z_OK) {
        return [[self class] deflateErrorWithCode:status];
    }
    return nil;
}

- (NSData *)compressBytes:(Bytef *)bytes length:(NSUInteger)length error:(NSError **)err shouldFinish:(BOOL)shouldFinish
{
    if (length == 0) {
        return nil;
    }

    NSUInteger halfLength = length / 2;
    if (halfLength == 0) {
        halfLength = 1024;
    }

    NSMutableData *outputData = [NSMutableData dataWithLength:halfLength];

    int status;
    zStream.next_in = bytes;
    zStream.avail_in = (uInt)length;
    zStream.avail_out = 0;

    uLong totalOutBefore = zStream.total_out;

    do {
        if ((zStream.total_out - totalOutBefore) >= [outputData length]) {
            [outputData increaseLengthBy:halfLength];
        }

        zStream.next_out = (Bytef *)[outputData mutableBytes] + (zStream.total_out - totalOutBefore);
        zStream.avail_out = (uInt)([outputData length] - (zStream.total_out - totalOutBefore));

        status = deflate(&zStream, shouldFinish ? Z_FINISH : Z_NO_FLUSH);
        if (status == Z_STREAM_END) {
            break;
        } else if (status != Z_OK) {
            if (err) {
                *err = [[self class] deflateErrorWithCode:status];
            }
            return nil;
        }
    } while (zStream.avail_out == 0);

    [outputData setLength:(NSUInteger)(zStream.total_out - totalOutBefore)];
    return outputData;
}

+ (NSData *)compressData:(NSData *)uncompressedData error:(NSError **)err
{
    NSError *theError = nil;
    ASIDataCompressor *compressor = [ASIDataCompressor compressor];
    NSData *outputData = [compressor compressBytes:(Bytef *)[uncompressedData bytes]
                                            length:[uncompressedData length]
                                             error:&theError
                                      shouldFinish:YES];
    if (theError) {
        if (err) {
            *err = theError;
        }
        return nil;
    }
    return outputData;
}

+ (BOOL)compressDataFromFile:(NSString *)sourcePath toFile:(NSString *)destinationPath error:(NSError **)err
{
    NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];

    if (![fileManager createFileAtPath:destinationPath contents:[NSData data] attributes:nil]) {
        if (err) {
            NSString *desc = [NSString stringWithFormat:@"Compression of %@ failed because we were to create a file at %@",
                              sourcePath, destinationPath];
            *err = [NSError errorWithDomain:NetworkRequestErrorDomain
                                       code:ASICompressionError
                                   userInfo:[NSDictionary dictionaryWithObjectsAndKeys:desc, NSLocalizedDescriptionKey, nil]];
        }
        return NO;
    }

    if (![fileManager fileExistsAtPath:sourcePath]) {
        if (err) {
            NSString *desc = [NSString stringWithFormat:@"Compression of %@ failed the file does not exist", sourcePath];
            *err = [NSError errorWithDomain:NetworkRequestErrorDomain
                                       code:ASICompressionError
                                   userInfo:[NSDictionary dictionaryWithObjectsAndKeys:desc, NSLocalizedDescriptionKey, nil]];
        }
        return NO;
    }

    UInt8 *inputData = (UInt8 *)malloc(DATA_CHUNK_SIZE);
    if (inputData == NULL) {
        if (err) {
            *err = [[self class] deflateErrorWithCode:Z_MEM_ERROR];
        }
        return NO;
    }

    NSError *theError = nil;
    ASIDataCompressor *compressor = [ASIDataCompressor compressor];

    NSInputStream *inputStream = [NSInputStream inputStreamWithFileAtPath:sourcePath];
    [inputStream open];
    NSOutputStream *outputStream = [NSOutputStream outputStreamToFileAtPath:destinationPath append:NO];
    [outputStream open];

    while ([compressor streamReady]) {
        NSInteger bytesRead = [inputStream read:inputData maxLength:DATA_CHUNK_SIZE];
        if ([inputStream streamStatus] == NSStreamStatusError || bytesRead < 0) {
            if (err) {
                NSString *desc = [NSString stringWithFormat:@"Compression of %@ failed because we were unable to read from the source data file",
                                  sourcePath];
                *err = [NSError errorWithDomain:NetworkRequestErrorDomain
                                           code:ASICompressionError
                                       userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                 desc, NSLocalizedDescriptionKey,
                                                 [inputStream streamError], NSUnderlyingErrorKey,
                                                 nil]];
            }
            [inputStream close];
            [outputStream close];
            [compressor closeStream];
            free(inputData);
            return NO;
        }
        if (bytesRead == 0) {
            break;
        }

        NSData *outputData = [compressor compressBytes:(Bytef *)inputData
                                                length:(NSUInteger)bytesRead
                                                 error:&theError
                                          shouldFinish:(bytesRead < DATA_CHUNK_SIZE)];
        if (theError) {
            if (err) {
                *err = theError;
            }
            [inputStream close];
            [outputStream close];
            [compressor closeStream];
            free(inputData);
            return NO;
        }

        if ([outputData length] > 0) {
            [outputStream write:(const uint8_t *)[outputData bytes] maxLength:[outputData length]];
            if ([outputStream streamStatus] == NSStreamStatusError) {
                if (err) {
                    NSString *desc = [NSString stringWithFormat:@"Compression of %@ failed because we were unable to write to the destination data file at %@",
                                      sourcePath, destinationPath];
                    *err = [NSError errorWithDomain:NetworkRequestErrorDomain
                                               code:ASICompressionError
                                           userInfo:[NSDictionary dictionaryWithObjectsAndKeys:
                                                     desc, NSLocalizedDescriptionKey,
                                                     [outputStream streamError], NSUnderlyingErrorKey,
                                                     nil]];
                }
                [inputStream close];
                [outputStream close];
                [compressor closeStream];
                free(inputData);
                return NO;
            }
        }
    }

    [inputStream close];
    [outputStream close];
    free(inputData);

    NSError *error = [compressor closeStream];
    if (error) {
        if (err) {
            *err = error;
        }
        return NO;
    }

    return YES;
}

+ (NSError *)deflateErrorWithCode:(int)code
{
    NSString *desc = [NSString stringWithFormat:@"Compression of data failed with code %d", code];
    return [NSError errorWithDomain:NetworkRequestErrorDomain
                               code:ASICompressionError
                           userInfo:[NSDictionary dictionaryWithObjectsAndKeys:desc, NSLocalizedDescriptionKey, nil]];
}

@end
