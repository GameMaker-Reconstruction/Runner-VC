#import <Foundation/Foundation.h>

extern NSString *kReceiptBundleIdentifier;
extern NSString *kReceiptBundleIdentifierData;
extern NSString *kReceiptVersion;
extern NSString *kReceiptOpaqueValue;
extern NSString *kReceiptHash;

extern NSString *global_bundleVersion;
extern NSString *global_bundleIdentifier;

#ifdef __cplusplus
extern "C" {
#endif

NSData *appleRootCert(void);
NSDictionary *dictionaryWithAppStoreReceipt(NSString *path);
CFDataRef copy_mac_address(void);
BOOL validateReceiptAtPath(NSString *path);

#ifdef __cplusplus
}
#endif
