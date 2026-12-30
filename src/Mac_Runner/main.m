// ============================================================================
// Mac_Runner/main.m
// Cocoa application entry point, bundle metadata capture, and optional
// Mac App Store receipt validation.
// ============================================================================

#import <Cocoa/Cocoa.h>
#include <stdlib.h>

#import "Mac_Runner/validatereceipt.h"

const char* g_passphrase            = "MDcom.yoyogames.macyoyorunnerRK";
NSString*   global_bundleVersion    = nil;
NSString*   global_bundleIdentifier = nil;
const char* g_pBundleVersion        = NULL;
const char* g_pBundleID             = NULL;
int         g_argc                  = 0;
char**      g_argv                  = NULL;

int main(int argc, char* argv[])
{
    NSAutoreleasePool* pool = [[NSAutoreleasePool alloc] init];

    g_argc = argc;
    g_argv = argv;

    NSBundle* mainBundle = [NSBundle mainBundle];
    global_bundleVersion = [[mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"] retain];
    global_bundleIdentifier = [mainBundle bundleIdentifier];
    g_pBundleVersion = [global_bundleVersion UTF8String];
    g_pBundleID = [global_bundleIdentifier UTF8String];

    NSString* macStoreReceipt = [mainBundle objectForInfoDictionaryKey:@"YYMacStoreReceipt"];
    if (macStoreReceipt != nil && [macStoreReceipt isEqualToString:@"1"])
    {
        NSString* bundlePath = [mainBundle bundlePath];
        NSString* pathToReceipt = [bundlePath stringByAppendingPathComponent:@"Contents/_MASReceipt/receipt"];
        if (!validateReceiptAtPath(pathToReceipt))
        {
            exit(173);
        }
    }

    int res = NSApplicationMain(argc, (const char**)argv);
    [pool release];
    return res;
}
