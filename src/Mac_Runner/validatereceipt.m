#import "validatereceipt.h"

#import <IOKit/IOKitLib.h>
#import <IOKit/network/IOEthernetInterface.h>
#import <IOKit/network/IONetworkInterface.h>
#import <IOKit/network/IOEthernetController.h>
#import <Security/Security.h>

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#ifdef USE_OPENSSL_RECEIPT
#include <openssl/pkcs7.h>
#include <openssl/objects.h>
#include <openssl/sha.h>
#include <openssl/x509.h>
#include <openssl/err.h>
#else
#import <Security/CMSDecoder.h>
#import <CommonCrypto/CommonDigest.h>
#endif

NSString *kReceiptBundleIdentifier = @"BundleIdentifier";
NSString *kReceiptBundleIdentifierData = @"BundleIdentifierData";
NSString *kReceiptVersion = @"BundleVersion";
NSString *kReceiptOpaqueValue = @"OpaqueValue";
NSString *kReceiptHash = @"Hash";

#ifndef USE_OPENSSL_RECEIPT
static BOOL asn1ReadElement(const uint8_t **pp,
                            const uint8_t *end,
                            size_t *outLength,
                            int *outTag,
                            int *outClass)
{
    const uint8_t *p = *pp;
    if (p == NULL || p >= end) {
        return NO;
    }

    uint8_t first = *p++;
    int pclass = (first >> 6) & 0x03;
    int tag = first & 0x1F;
    if (tag == 0x1F) {
        tag = 0;
        while (p < end) {
            uint8_t b = *p++;
            tag = (tag << 7) | (b & 0x7F);
            if ((b & 0x80) == 0) {
                break;
            }
        }
    }

    if (p >= end) {
        return NO;
    }

    uint8_t lenByte = *p++;
    size_t length = 0;
    if ((lenByte & 0x80) == 0) {
        length = lenByte;
    } else {
        size_t numBytes = lenByte & 0x7F;
        if (numBytes == 0 || numBytes > sizeof(size_t) || (size_t)(end - p) < numBytes) {
            return NO;
        }
        for (size_t i = 0; i < numBytes; i++) {
            length = (length << 8) | *p++;
        }
    }

    if ((size_t)(end - p) < length) {
        return NO;
    }

    *pp = p;
    if (outLength) *outLength = length;
    if (outTag) *outTag = tag;
    if (outClass) *outClass = pclass;
    return YES;
}
#endif

NSData *appleRootCert(void)
{
    NSData *certData = nil;

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    SecKeychainRef keychain = NULL;
    OSStatus status = SecKeychainOpen("/System/Library/Keychains/SystemRootCertificates.keychain", &keychain);
    if (status != errSecSuccess || keychain == NULL) {
        if (keychain != NULL) {
            CFRelease(keychain);
        }
        return nil;
    }

    CFArrayRef searchList = CFArrayCreate(kCFAllocatorDefault, (const void **)&keychain, 1, &kCFTypeArrayCallBacks);
    CFRelease(keychain);
    if (searchList == NULL) {
        return nil;
    }

    NSDictionary *query = [NSDictionary dictionaryWithObjectsAndKeys:
                           (id)kSecClassCertificate, (id)kSecClass,
                           (id)searchList, (id)kSecMatchSearchList,
                           (id)kSecMatchLimitAll, (id)kSecMatchLimit,
                           (id)kCFBooleanTrue, (id)kSecReturnRef,
                           nil];

    CFTypeRef result = NULL;
    status = SecItemCopyMatching((CFDictionaryRef)query, &result);
    CFRelease(searchList);
#pragma clang diagnostic pop

    if (status == errSecSuccess && result != NULL) {
        NSArray *certs = (NSArray *)result;
        for (id item in certs) {
            SecCertificateRef certRef = (SecCertificateRef)item;
            CFStringRef summary = SecCertificateCopySubjectSummary(certRef);
            if (summary != NULL) {
                BOOL match = [(NSString *)summary isEqualToString:@"Apple Root CA"];
                CFRelease(summary);
                if (match) {
                    CFDataRef derData = SecCertificateCopyData(certRef);
                    if (derData != NULL) {
                        certData = [NSData dataWithData:(NSData *)derData];
                        CFRelease(derData);
                    }
                    break;
                }
            }
        }
        CFRelease(result);
    }

    return certData;
}

NSDictionary *dictionaryWithAppStoreReceipt(NSString *path)
{
    NSData *rootCertData = appleRootCert();
    if (rootCertData == nil) {
        return nil;
    }

#ifdef USE_OPENSSL_RECEIPT
    ERR_load_PKCS7_strings();
    ERR_load_X509_strings();
    OpenSSL_add_all_digests();

    FILE *fp = fopen([[path stringByStandardizingPath] fileSystemRepresentation], "rb");
    if (fp == NULL) {
        return nil;
    }

    PKCS7 *p7 = d2i_PKCS7_fp(fp, NULL);
    fclose(fp);
    if (p7 == NULL) {
        return nil;
    }

    if (!PKCS7_type_is_signed(p7) || !PKCS7_type_is_data(p7->d.sign->contents)) {
        PKCS7_free(p7);
        return nil;
    }

    X509_STORE *store = X509_STORE_new();
    if (store == NULL) {
        PKCS7_free(p7);
        return nil;
    }

    const unsigned char *certBytes = (const unsigned char *)[rootCertData bytes];
    X509 *appleCA = d2i_X509(NULL, &certBytes, (long)[rootCertData length]);
    int verifyResult = 0;
    if (appleCA != NULL) {
        BIO *payload = BIO_new(BIO_s_mem());
        X509_STORE_add_cert(store, appleCA);
        if (payload != NULL) {
            verifyResult = PKCS7_verify(p7, NULL, store, NULL, payload, 0);
            BIO_free(payload);
        }
        X509_free(appleCA);
    }
    X509_STORE_free(store);

    if (verifyResult != 1) {
        PKCS7_free(p7);
        return nil;
    }

    ASN1_OCTET_STRING *octets = p7->d.sign->contents->d.data;
    const unsigned char *p = octets->data;
    const unsigned char *end = p + octets->length;

    int type = 0;
    int xclass = 0;
    long length = 0;

    ASN1_get_object(&p, &length, &type, &xclass, end - p);
    if (type != V_ASN1_SET) {
        PKCS7_free(p7);
        return nil;
    }

    NSMutableDictionary *info = [NSMutableDictionary dictionary];

    while (p < end) {
        ASN1_get_object(&p, &length, &type, &xclass, end - p);
        if (type != V_ASN1_SEQUENCE) {
            break;
        }

        const unsigned char *seq_end = p + length;

        int attr_type = 0;
        int attr_version = 0;

        ASN1_get_object(&p, &length, &type, &xclass, seq_end - p);
        if (type == V_ASN1_INTEGER && length == 1) {
            attr_type = p[0];
        }
        p += length;

        ASN1_get_object(&p, &length, &type, &xclass, seq_end - p);
        if (type == V_ASN1_INTEGER && length == 1) {
            attr_version = p[0];
        }
        (void)attr_version;
        p += length;

        if (attr_type >= 2 && attr_type <= 5) {
            ASN1_get_object(&p, &length, &type, &xclass, seq_end - p);
            if (type == V_ASN1_OCTET_STRING) {
                NSData *data = [NSData dataWithBytes:p length:(NSUInteger)length];
                NSString *key = nil;
                switch (attr_type) {
                    case 2: key = kReceiptBundleIdentifierData; break;
                    case 4: key = kReceiptOpaqueValue; break;
                    case 5: key = kReceiptHash; break;
                    default: break;
                }
                if (key != nil) {
                    [info setObject:data forKey:key];
                }

                if (attr_type == 2 || attr_type == 3) {
                    int str_type = 0;
                    long str_length = 0;
                    const unsigned char *str_p = p;
                    ASN1_get_object(&str_p, &str_length, &str_type, &xclass, seq_end - str_p);
                    if (str_type == V_ASN1_UTF8STRING) {
                        NSString *strKey = (attr_type == 2) ? kReceiptBundleIdentifier : kReceiptVersion;
                        if (strKey != nil) {
                            NSString *string = [[NSString alloc] initWithBytes:str_p
                                                                        length:(NSUInteger)str_length
                                                                      encoding:NSUTF8StringEncoding];
                            [info setObject:string forKey:strKey];
                            [string release];
                        }
                    }
                }
            }
            p += length;
        }

        while (p < seq_end) {
            ASN1_get_object(&p, &length, &type, &xclass, seq_end - p);
            p += length;
        }
    }

    PKCS7_free(p7);
    return info;
#else
    NSData *receiptFileData = [NSData dataWithContentsOfFile:[path stringByStandardizingPath]];
    if (receiptFileData == nil || [receiptFileData length] == 0) {
        return nil;
    }

    CMSDecoderRef decoder = NULL;
    if (CMSDecoderCreate(&decoder) != errSecSuccess || decoder == NULL) {
        return nil;
    }

    if (CMSDecoderUpdateMessage(decoder, [receiptFileData bytes], [receiptFileData length]) != errSecSuccess ||
        CMSDecoderFinalizeMessage(decoder) != errSecSuccess) {
        CFRelease(decoder);
        return nil;
    }

    SecPolicyRef policy = SecPolicyCreateBasicX509();
    CMSSignerStatus signerStatus = kCMSSignerUnsigned;
    SecTrustRef trustRef = NULL;
    OSStatus certVerifyResult = errSecSuccess;

    OSStatus status = CMSDecoderCopySignerStatus(decoder, 0, policy, TRUE, &signerStatus, &trustRef, &certVerifyResult);
    if (policy != NULL) {
        CFRelease(policy);
    }

    BOOL verified = (status == errSecSuccess && signerStatus == kCMSSignerValid);
    if (verified && trustRef != NULL) {
        SecCertificateRef appleRootRef = SecCertificateCreateWithData(kCFAllocatorDefault, (CFDataRef)rootCertData);
        if (appleRootRef != NULL) {
            CFArrayRef anchors = CFArrayCreate(kCFAllocatorDefault, (const void **)&appleRootRef, 1, &kCFTypeArrayCallBacks);
            if (anchors != NULL) {
                SecTrustSetAnchorCertificates(trustRef, anchors);
                SecTrustSetAnchorCertificatesOnly(trustRef, true);
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
                SecTrustResultType trustResult = kSecTrustResultInvalid;
                if (SecTrustEvaluate(trustRef, &trustResult) != errSecSuccess ||
                    (trustResult != kSecTrustResultProceed && trustResult != kSecTrustResultUnspecified)) {
                    verified = NO;
                }
#pragma clang diagnostic pop
                CFRelease(anchors);
            }
            CFRelease(appleRootRef);
        }
    }
    if (trustRef != NULL) {
        CFRelease(trustRef);
    }

    if (!verified) {
        CFRelease(decoder);
        return nil;
    }

    CFDataRef contentData = NULL;
    status = CMSDecoderCopyContent(decoder, &contentData);
    CFRelease(decoder);
    if (status != errSecSuccess || contentData == NULL) {
        if (contentData != NULL) {
            CFRelease(contentData);
        }
        return nil;
    }

    const uint8_t *p = (const uint8_t *)CFDataGetBytePtr(contentData);
    const uint8_t *end = p + CFDataGetLength(contentData);

    int tag = 0;
    int pclass = 0;
    size_t length = 0;

    if (!asn1ReadElement(&p, end, &length, &tag, &pclass) || tag != 17) {
        CFRelease(contentData);
        return nil;
    }

    const uint8_t *setEnd = p + length;
    NSMutableDictionary *info = [NSMutableDictionary dictionary];

    while (p < setEnd) {
        if (!asn1ReadElement(&p, setEnd, &length, &tag, &pclass) || tag != 16) {
            break;
        }
        const uint8_t *seqEnd = p + length;

        int attrType = 0;
        if (!asn1ReadElement(&p, seqEnd, &length, &tag, &pclass)) {
            break;
        }
        if (tag == 2 && length == 1) {
            attrType = p[0];
        }
        p += length;

        if (!asn1ReadElement(&p, seqEnd, &length, &tag, &pclass)) {
            break;
        }
        p += length;

        if (attrType >= 2 && attrType <= 5) {
            if (asn1ReadElement(&p, seqEnd, &length, &tag, &pclass) && tag == 4) {
                NSData *data = [NSData dataWithBytes:p length:length];
                NSString *key = nil;
                switch (attrType) {
                    case 2: key = kReceiptBundleIdentifierData; break;
                    case 4: key = kReceiptOpaqueValue; break;
                    case 5: key = kReceiptHash; break;
                    default: break;
                }
                if (key != nil) {
                    [info setObject:data forKey:key];
                }

                if (attrType == 2 || attrType == 3) {
                    const uint8_t *strP = p;
                    size_t strLen = 0;
                    int strTag = 0;
                    int strClass = 0;
                    if (asn1ReadElement(&strP, p + length, &strLen, &strTag, &strClass) && strTag == 12) {
                        NSString *strKey = (attrType == 2) ? kReceiptBundleIdentifier : kReceiptVersion;
                        if (strKey != nil) {
                            NSString *string = [[NSString alloc] initWithBytes:strP
                                                                        length:strLen
                                                                      encoding:NSUTF8StringEncoding];
                            [info setObject:string forKey:strKey];
                            [string release];
                        }
                    }
                }
                p += length;
            }
        }

        p = seqEnd;
    }

    CFRelease(contentData);
    return info;
#endif
}

CFDataRef copy_mac_address(void)
{
    kern_return_t kernResult;
    mach_port_t masterPort;
    CFMutableDictionaryRef matchingDict;
    io_iterator_t iterator;
    io_object_t service;
    CFDataRef macAddress = NULL;

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    kernResult = IOMasterPort(MACH_PORT_NULL, &masterPort);
#pragma clang diagnostic pop
    if (kernResult != KERN_SUCCESS) {
        printf("IOMasterPort returned %d\n", kernResult);
        return NULL;
    }

    matchingDict = IOBSDNameMatching(masterPort, 0, "en0");
    if (matchingDict == NULL) {
        printf("IOBSDNameMatching returned empty dictionary\n");
        return NULL;
    }

    kernResult = IOServiceGetMatchingServices(masterPort, matchingDict, &iterator);
    if (kernResult != KERN_SUCCESS) {
        printf("IOServiceGetMatchingServices returned %d\n", kernResult);
        return NULL;
    }

    while ((service = IOIteratorNext(iterator)) != 0) {
        io_object_t parentService;
        kernResult = IORegistryEntryGetParentEntry(service, kIOServicePlane, &parentService);
        if (kernResult == KERN_SUCCESS) {
            if (macAddress != NULL) {
                CFRelease(macAddress);
            }
            macAddress = (CFDataRef)IORegistryEntryCreateCFProperty(parentService,
                                                                    CFSTR(kIOMACAddress),
                                                                    kCFAllocatorDefault,
                                                                    0);
            IOObjectRelease(parentService);
        } else {
            printf("IORegistryEntryGetParentEntry returned %d\n", kernResult);
        }
        IOObjectRelease(service);
    }
    IOObjectRelease(iterator);

    return macAddress;
}

BOOL validateReceiptAtPath(NSString *path)
{
    NSString *bundleVersion = global_bundleVersion;
    NSString *bundleIdentifier = global_bundleIdentifier;

    NSCAssert([bundleVersion isEqualToString:[[NSBundle mainBundle] objectForInfoDictionaryKey:@"CFBundleShortVersionString"]],
              @"whoops! check the hard-coded CFBundleShortVersionString!");
    NSCAssert([bundleIdentifier isEqualToString:[[NSBundle mainBundle] bundleIdentifier]],
              @"whoops! check the hard-coded bundle identifier!");

    NSDictionary *receipt = dictionaryWithAppStoreReceipt(path);
    if (receipt == nil) {
        return NO;
    }

    NSData *guidData = [(NSData *)copy_mac_address() autorelease];
    if (guidData == nil) {
        return NO;
    }

    NSData *opaqueData = [receipt objectForKey:kReceiptOpaqueValue];
    NSData *bundleIdData = [receipt objectForKey:kReceiptBundleIdentifierData];
    if (opaqueData == nil || bundleIdData == nil) {
        return NO;
    }

    NSMutableData *input = [NSMutableData data];
    [input appendData:guidData];
    [input appendData:opaqueData];
    [input appendData:bundleIdData];

    NSMutableData *hash = [NSMutableData dataWithLength:20];
#ifdef USE_OPENSSL_RECEIPT
    SHA1((const unsigned char *)[input bytes], (size_t)[input length], (unsigned char *)[hash mutableBytes]);
#else
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    CC_SHA1([input bytes], (CC_LONG)[input length], (unsigned char *)[hash mutableBytes]);
#pragma clang diagnostic pop
#endif

    if ([bundleIdentifier isEqualToString:[receipt objectForKey:kReceiptBundleIdentifier]] &&
        [bundleVersion isEqualToString:[receipt objectForKey:kReceiptVersion]] &&
        [hash isEqualToData:[receipt objectForKey:kReceiptHash]]) {
        return YES;
    }

    return NO;
}
