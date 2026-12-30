// ============================================================================
// Mac/misc.mm
// macOS bundle executable path, Application Support data path, and
// asset/save path prepend resolution.
// ============================================================================

#import <Foundation/Foundation.h>
#include <CoreFoundation/CoreFoundation.h>
#include <string.h>

#include "Mac/misc.h"
#include "Files/Run/Run_Global.h"

char g_FilePathBuffer[2048];
char g_SaveGamePathBuffer[2048];
bool g_InitFilePathBuffer = false;
char g_pBundlePath[2048];

extern "C" NSString* pathForDataFile(void)
{
    NSBundle* mainBundle = [NSBundle mainBundle];
    NSDictionary* infoDict = [mainBundle infoDictionary];
    NSString* bundleIdentfier = [infoDict valueForKey:(NSString*)kCFBundleIdentifierKey];
    NSFileManager* fileManager = [NSFileManager defaultManager];

    NSDictionary* environ = [[NSProcessInfo processInfo] environment];
    BOOL inSandbox = ([environ objectForKey:@"APP_SANDBOX_CONTAINER_ID"] != nil);

    NSString* folder = nil;
    if (inSandbox)
    {
        folder = [[NSString stringWithFormat:@"~/Library/Containers/%@/Data/Library/Application Support/%@",
                                             bundleIdentfier,
                                             bundleIdentfier] stringByExpandingTildeInPath];
    }
    else
    {
        NSString* baseFolder = [@"~/Library/Application Support" stringByExpandingTildeInPath];
        folder = [NSString stringWithFormat:@"%@/%@", baseFolder, bundleIdentfier];
    }

    if (![fileManager fileExistsAtPath:folder])
    {
        NSError* err = nil;
        [fileManager createDirectoryAtPath:folder
               withIntermediateDirectories:YES
                                attributes:nil
                                     error:&err];
    }

    return folder;
}

extern "C" const char* GetExeName(void)
{
    if (g_pBundlePath[0] == '\0')
    {
        NSString* bundlename = [[NSBundle mainBundle] executablePath];
        [bundlename getCString:g_pBundlePath maxLength:2048 encoding:NSUTF8StringEncoding];
    }
    return g_pBundlePath;
}

const char* sysGetFilePrePend()
{
    if (!g_InitFilePathBuffer)
    {
        if (g_pGameName != NULL)
        {
            const char* pEnd = strrchr(g_pGameName, '/');
            if (pEnd == NULL)
            {
                pEnd = strrchr(g_pGameName, '\\');
                if (pEnd == NULL)
                {
                    pEnd = g_pGameName;
                }
            }

            int length = (int)(pEnd - g_pGameName);
            strncpy(g_FilePathBuffer, g_pGameName, (size_t)length);
            g_FilePathBuffer[length] = '/';
            g_FilePathBuffer[length + 1] = '\0';
        }
        else
        {
            strcpy(g_FilePathBuffer, "/");
        }

        NSString* dataFilename = pathForDataFile();
        [dataFilename getCString:g_SaveGamePathBuffer maxLength:2048 encoding:NSUTF8StringEncoding];
        int i = (int)strlen(g_SaveGamePathBuffer);
        g_SaveGamePathBuffer[i] = '/';
        g_SaveGamePathBuffer[i + 1] = '\0';

        g_InitFilePathBuffer = true;
    }

    return g_FilePathBuffer;
}

const char* sysGetSavePrePend()
{
    sysGetFilePrePend();
    return g_SaveGamePathBuffer;
}
