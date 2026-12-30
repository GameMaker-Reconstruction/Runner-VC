#import <Foundation/Foundation.h>

@interface NSString (SHA1)
@end

#ifdef __cplusplus
extern "C" {
#endif

NSString *sha1(NSString *input);

#ifdef __cplusplus
}
#endif
