#ifndef __MAC_MISC_H__
#define __MAC_MISC_H__

// ============================================================================
// Mac/misc.h
// macOS bundle path, data directory, and file/save path prefix helpers.
// ============================================================================

#include <stdbool.h>

#ifdef __OBJC__
#import <Foundation/Foundation.h>
#endif

extern char g_FilePathBuffer[2048];
extern char g_SaveGamePathBuffer[2048];
extern bool g_InitFilePathBuffer;
extern char g_pBundlePath[2048];

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __OBJC__
NSString* pathForDataFile(void);
#endif
const char* GetExeName(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
const char* sysGetFilePrePend();
const char* sysGetSavePrePend();
#endif

#endif // __MAC_MISC_H__
