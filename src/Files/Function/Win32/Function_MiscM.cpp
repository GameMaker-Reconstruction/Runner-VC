// ============================================================================
// Files/Function/Win32/Function_MiscM.cpp
// Win32 process/thread priority, window title, clipboard, window handle,
// focus query, and Direct3D 9 device handle GML platform implementations.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <malloc.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"

struct IDirect3DDevice9;

extern void*             g_pMainWindow;
extern IDirect3DDevice9* GR_D3D_Device;

// ============================================================================
// F_SetProgramPriority
// ============================================================================

void F_SetProgramPriority(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    prio    = YYGetInt32(arg, 0);
    HANDLE hThread = GetCurrentThread();
    HANDLE hProc   = GetCurrentProcess();

    switch (prio)
    {
        case -3:
            SetPriorityClass(hProc, IDLE_PRIORITY_CLASS);
            SetThreadPriority(hThread, THREAD_PRIORITY_IDLE);
            break;

        case -2:
            SetPriorityClass(hProc, NORMAL_PRIORITY_CLASS);
            SetThreadPriority(hThread, THREAD_PRIORITY_LOWEST);
            break;

        case -1:
            SetPriorityClass(hProc, NORMAL_PRIORITY_CLASS);
            SetThreadPriority(hThread, THREAD_PRIORITY_BELOW_NORMAL);
            break;

        case 1:
            SetPriorityClass(hProc, NORMAL_PRIORITY_CLASS);
            SetThreadPriority(hThread, THREAD_PRIORITY_ABOVE_NORMAL);
            break;

        case 2:
            SetPriorityClass(hProc, HIGH_PRIORITY_CLASS);
            SetThreadPriority(hThread, THREAD_PRIORITY_HIGHEST);
            break;

        case 3:
            SetPriorityClass(hProc, REALTIME_PRIORITY_CLASS);
            SetThreadPriority(hThread, THREAD_PRIORITY_TIME_CRITICAL);
            break;

        default:
            SetPriorityClass(hProc, NORMAL_PRIORITY_CLASS);
            SetThreadPriority(hThread, THREAD_PRIORITY_NORMAL);
            break;
    }
}

// ============================================================================
// F_SetApplicationTitle
// ============================================================================

void F_SetApplicationTitle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* pTitle = YYGetString(arg, 0);
    SetWindowTextA((HWND)g_pMainWindow, pTitle);
}

// ============================================================================
// Clipboard functions
// ============================================================================

void F_ClipboardHasText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)IsClipboardFormatAvailable(CF_TEXT);
}

void F_ClipboardGetText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    HGLOBAL     data    = NULL;
    const char* pString = NULL;

    if (IsClipboardFormatAvailable(CF_UNICODETEXT))
    {
        __try
        {
            if (OpenClipboard((HWND)g_pMainWindow))
            {
                data = GetClipboardData(CF_UNICODETEXT);
                const wchar_t* pWText = (const wchar_t*)GlobalLock(data);
                if (pWText != NULL)
                {
                    int len = WideCharToMultiByte(CP_UTF8, 0, pWText, -1, NULL, 0, NULL, NULL);
                    char* pBuf = (char*)_alloca((size_t)len + 1);
                    WideCharToMultiByte(CP_UTF8, 0, pWText, -1, pBuf, len, NULL, NULL);
                    pString = YYStrDup(pBuf);
                }
            }
        }
        __finally
        {
            GlobalUnlock(data);
            CloseClipboard();
        }
    }

    YYCreateString(&Result, pString);
    if (pString != NULL)
    {
        YYFree(pString);
    }
}

void F_ClipboardSetText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* pStr = YYGetString(arg, 0);
    if (pStr != NULL)
    {
        OpenClipboard((HWND)g_pMainWindow);
        EmptyClipboard();
        if (strlen(pStr) != 0)
        {
            int len = MultiByteToWideChar(CP_UTF8, 0, pStr, -1, NULL, 0);
            HGLOBAL hMem = GlobalAlloc(GMEM_DDESHARE, sizeof(wchar_t) * (size_t)len + 2);
            if (hMem != NULL)
            {
                wchar_t* pWText = (wchar_t*)GlobalLock(hMem);
                if (pWText != NULL)
                {
                    MultiByteToWideChar(CP_UTF8, 0, pStr, -1, pWText, len);
                    GlobalUnlock(hMem);
                }
                SetClipboardData(CF_UNICODETEXT, hMem);
            }
        }
        CloseClipboard();
    }
    else
    {
        Result.kind = VALUE_REAL;
        Result.val  = 0.0;
    }
}

// ============================================================================
// Window & D3D device handle queries
// ============================================================================

void F_WindowHandle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_PTR;
    Result.ptr  = g_pMainWindow;
}

bool F_WindowHasFocus()
{
    return GetFocus() == (HWND)g_pMainWindow;
}

void F_WindowD3DDevice(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_PTR;
    Result.ptr  = GR_D3D_Device;
}
