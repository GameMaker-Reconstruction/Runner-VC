#import "ASIDataDecompressor.h"
#import "ASIHTTPRequest.h"
#include <stdlib.h>

#define DATA_CHUNK_SIZE 262144

@implementation ASIDataDecompressor

@synthesize streamReady;

+ (id)decompressor
{
    ASIDataDecompressor *decompressor = [[[self alloc] init] autorelease];
    [decompressor setupStream];
    return decompressor;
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

    int status = inflateInit2(&zStream, (15 + 32));
    if (status != Z_OK) {
        return [[self class] inflateErrorWithCode:status];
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
    int status = inflateEnd(&zStream);
    if (status != Z_OK) {
        return [[self class] inflateErrorWithCode:status];
    }
    return nil;
}

- (NSData *)uncompressBytes:(Bytef *)bytes length:(NSUInteger)length error:(NSError **)err
{
    if (length == 0) {
        return nil;
    }

    NSUInteger halfLength = length / 2;
    if (halfLength == 0) {
        halfLength = 1024;
    }

    NSMutableData *outputData = [NSMutableData dataWithLength:(length + halfLength)];

    int status = Z_OK;
    zStream.next_in = bytes;
    zStream.avail_in = (uInt)length;
    zStream.avail_out = 0;

    uLong totalOutBefore = zStream.total_out;

    while (zStream.avail_in != 0 || zStream.avail_out == 0) {
        if ((zStream.total_out - totalOutBefore) >= [outputData length]) {
            [outputData increaseLengthBy:halfLength];
        }

        zStream.next_out = (Bytef *)[outputData mutableBytes] + (zStream.total_out - totalOutBefore);
        zStream.avail_out = (uInt)([outputData length] - (zStream.total_out - totalOutBefore));

        status = inflate(&zStream, Z_NO_FLUSH);
        if (status == Z_STREAM_END) {
            break;
        } else if (status == Z_BUF_ERROR && zStream.avail_in == 0) {
            break;
        } else if (status != Z_OK) {
            if (err) {
                *err = [[self class] inflateErrorWithCode:status];
            }
            return nil;
        }

        if (zStream.avail_in == 0 && zStream.avail_out > 0) {
            break;
        }
    }

    [outputData setLength:(NSUInteger)(zStream.total_out - totalOutBefore)];
    return outputData;
}

+ (NSData *)uncompressData:(NSData *)compressedData error:(NSError **)err
{
    NSError *theError = nil;
    ASIDataDecompressor *decompressor = [ASIDataDecompressor decompressor];
    NSData *outputData = [decompressor uncompressBytes:(Bytef *)[compressedData bytes]
                                                length:[compressedData length]
                                                 error:&theError];
    if (theError) {
        if (err) {
            *err = theError;
        }
        return nil;
    }
    return outputData;
}

+ (BOOL)uncompressDataFromFile:(NSString *)sourcePath toFile:(NSString *)destinationPath error:(NSError **)err
{
    NSFileManager *fileManager = [[[NSFileManager alloc] init] autorelease];

    if (![fileManager createFileAtPath:destinationPath contents:[NSData data] attributes:nil]) {
        if (err) {
            NSString *desc = [NSString stringWithFormat:@"Decompression of %@ failed because we were to create a file at %@",
                              sourcePath, destinationPath];
            *err = [NSError errorWithDomain:NetworkRequestErrorDomain
                                       code:ASICompressionError
                                   userInfo:[NSDictionary dictionaryWithObjectsAndKeys:desc, NSLocalizedDescriptionKey, nil]];
        }
        return NO;
    }

    if (![fileManager fileExistsAtPath:sourcePath]) {
        if (err) {
            NSString *desc = [NSString stringWithFormat:@"Decompression of %@ failed the file does not exist", sourcePath];
            *err = [NSError errorWithDomain:NetworkRequestErrorDomain
                                       code:ASICompressionError
                                   userInfo:[NSDictionary dictionaryWithObjectsAndKeys:desc, NSLocalizedDescriptionKey, nil]];
        }
        return NO;
    }

    UInt8 *inputData = (UInt8 *)malloc(DATA_CHUNK_SIZE);
    if (inputData == NULL) {
        if (err) {
            *err = [[self class] inflateErrorWithCode:Z_MEM_ERROR];
        }
        return NO;
    }

    NSError *theError = nil;
    ASIDataDecompressor *decompressor = [ASIDataDecompressor decompressor];

    NSInputStream *inputStream = [NSInputStream inputStreamWithFileAtPath:sourcePath];
    [inputStream open];
    NSOutputStream *outputStream = [NSOutputStream outputStreamToFileAtPath:destinationPath append:NO];
    [outputStream open];

    while ([decompressor streamReady]) {
        NSInteger bytesRead = [inputStream read:inputData maxLength:DATA_CHUNK_SIZE];
        if ([inputStream streamStatus] == NSStreamStatusError || bytesRead < 0) {
            if (err) {
                NSString *desc = [NSString stringWithFormat:@"Decompression of %@ failed because we were unable to read from the source data file",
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
            [decompressor closeStream];
            free(inputData);
            return NO;
        }
        if (bytesRead == 0) {
            break;
        }

        NSData *outputData = [decompressor uncompressBytes:(Bytef *)inputData
                                                    length:(NSUInteger)bytesRead
                                                     error:&theError];
        if (theError) {
            if (err) {
                *err = theError;
            }
            [inputStream close];
            [outputStream close];
            [decompressor closeStream];
            free(inputData);
            return NO;
        }

        if ([outputData length] > 0) {
            [outputStream write:(const uint8_t *)[outputData bytes] maxLength:[outputData length]];
            if ([outputStream streamStatus] == NSStreamStatusError) {
                if (err) {
                    NSString *desc = [NSString stringWithFormat:@"Decompression of %@ failed because we were unable to write to the destination data file at %@",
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
                [decompressor closeStream];
                free(inputData);
                return NO;
            }
        }
    }

    [inputStream close];
    [outputStream close];
    free(inputData);

    NSError *error = [decompressor closeStream];
    if (error) {
        if (err) {
            *err = error;
        }
        return NO;
    }

    return YES;
}

+ (NSError *)inflateErrorWithCode:(int)code
{
    NSString *desc = [NSString stringWithFormat:@"Decompression of data failed with code %d", code];
    return [NSError errorWithDomain:NetworkRequestErrorDomain
                               code:ASICompressionError
                           userInfo:[NSDictionary dictionaryWithObjectsAndKeys:desc, NSLocalizedDescriptionKey, nil]];
}

@end
