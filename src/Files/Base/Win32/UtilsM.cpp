// ============================================================================
// Files/Base/Win32/UtilsM.cpp
// Win32 native message box dialog implementation for ShowMessage.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <malloc.h>

#include "Files/Base/Common.h"
#include "Files/Base/Utils.h"

extern void  ExitFullScreen();
extern char* g_pWindowCaption;

void ShowMessage(String msg)
{
    ExitFullScreen();

    int lenMsg = MultiByteToWideChar(CP_UTF8, 0, msg, -1, NULL, 0);
    wchar_t* pBufferM = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)lenMsg + 2);
    MultiByteToWideChar(CP_UTF8, 0, msg, -1, pBufferM, lenMsg);

    int lenCap = MultiByteToWideChar(CP_UTF8, 0, g_pWindowCaption, -1, NULL, 0);
    wchar_t* pBufferC = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)lenCap + 2);
    MultiByteToWideChar(CP_UTF8, 0, g_pWindowCaption, -1, pBufferC, lenCap);

    MessageBoxW(NULL, pBufferM, pBufferC, MB_TOPMOST);
}
