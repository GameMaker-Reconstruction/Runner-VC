// ============================================================================
// Win32/GameMakerM.cpp
// Win32 process entry point (WinMain), executable/save path helpers, splash
// screen rendering, Win32 message pumping, GDI+ initialization, directory
// reconstruction, headless exception handling, and minidump generation.
// ============================================================================

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <objidl.h>
#include <commctrl.h>
#include <shlobj.h>
#include <dbghelp.h>
#include <gdiplus.h>

#include "Win32/yoyo_typesM.h"

#include <direct.h>
#include <io.h>
#include <rtcapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <malloc.h>

#include "GameMaker.h"
#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/VM.h"
#include "Files/Debug/InputQuery.h"
#include "Files/Graphics/Graphics_3D.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/IO/IO_InputEvents.h"
#include "Files/IO/LoadSave.h"
#include "Files/LLVM/YYGML.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Platform/RomDisk.h"
#include "Files/Platform/Win32/TFormM.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Runner/YYFile.h"

// Cross-module externs
extern int  g_DeviceWidth;
extern int  g_DeviceHeight;
extern void F_VMGetCallStack(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// 24-byte D3D9 FVF splash quad vertex layout (D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1)
struct SSplashVertexD3D
{
    /* +0x0000 */ float  x;
    /* +0x0004 */ float  y;
    /* +0x0008 */ float  z;
    /* +0x000c */ uint32 col;
    /* +0x0010 */ float  u;
    /* +0x0014 */ float  v;
};
YY_LAYOUT_ASSERT(sizeof(SSplashVertexD3D) == 24, "SSplashVertexD3D size mismatch");

// ============================================================================
// Platform globals
// ============================================================================

struct MemTraceInitObject
{
};

HINSTANCE                    g_hInstance = NULL;
MemTraceInitObject           g_MemTraceInit;
SInputEventList              g_localInputEvents[MAX_INPUT_EVENTS];
ULONG_PTR                    g_gdiplusToken = 0;
Gdiplus::GdiplusStartupInput g_gdiplusStartupInput;

const char* g_pFilePrePend        = NULL;
const char* g_pSavePrePend        = "";
const char* g_pExeName            = NULL;
DWORD       g_MainThreadId        = 0;
bool        g_InitSplash          = false;
void*       g_pSplashTexture      = NULL;
float       g_splash_unit[16]     = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};
int         g_Splash_SleepCounter = 0;
uint8*      g_pSplashMem          = NULL;
int         g_SplashSize          = 0;

// ============================================================================
// Minidump module filter helper
// ============================================================================
bool IsDataSectionNeeded(const wchar_t* pModuleName)
{
    if (pModuleName == NULL)
    {
        return false;
    }

    wchar_t szFileName[_MAX_FNAME];
    memset(szFileName, 0, sizeof(szFileName));
    _wsplitpath(pModuleName, NULL, NULL, szFileName, NULL);

    return (_wcsicmp(szFileName, L"Runner") == 0) || (_wcsicmp(szFileName, L"ntdll") == 0);
}

// ============================================================================
// GetFilePrePend / GetSavePrePend / GetExeName
// ============================================================================
const char* GetFilePrePend()
{
    if (g_pFilePrePend == NULL)
    {
        if (g_pGameName == NULL)
        {
            return "";
        }

        const char* pSlash = strrchr(g_pGameName, '/');
        if (pSlash == NULL)
        {
            pSlash = strrchr(g_pGameName, '\\');
            if (pSlash == NULL)
            {
                pSlash = g_pGameName;
            }
        }

        size_t len = (size_t)(pSlash - g_pGameName);
        char* pBuf = (char*)MemoryManager::Alloc(len + 2, __FILE__, __LINE__, true);
        strncpy(pBuf, g_pGameName, len);
        pBuf[len]     = '\\';
        pBuf[len + 1] = '\0';
        g_pFilePrePend = pBuf;
    }

    return g_pFilePrePend;
}

const char* GetSavePrePend()
{
    if ((g_pSavePrePend == NULL || *g_pSavePrePend == '\0') &&
        (g_pGameProjectName != NULL && *g_pGameProjectName != '\0'))
    {
        bool gotPath = false;
        const wchar_t* pEnvVar = L"%localappdata%";
        int csidl = CSIDL_LOCAL_APPDATA;

        if (g_pYYHeader != NULL && (g_pYYHeader->screenflags & 0x2000) != 0)
        {
            pEnvVar = L"%appdata%";
            csidl   = CSIDL_APPDATA;
        }

        wchar_t wszDisplayName[MAX_PATH];
        ExpandEnvironmentStringsW(pEnvVar, wszDisplayName, MAX_PATH);
        if (wcsncmp(wszDisplayName, pEnvVar, MAX_PATH) != 0 ||
            SHGetFolderPathW(NULL, csidl, NULL, 0, wszDisplayName) == S_OK)
        {
            gotPath = true;
        }

        int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wszDisplayName, -1, NULL, 0, NULL, NULL);
        char* pBasePath = (char*)_alloca((size_t)utf8Len + 1);
        WideCharToMultiByte(CP_UTF8, 0, wszDisplayName, -1, pBasePath, utf8Len, NULL, NULL);

        if (gotPath)
        {
            size_t totalLen = strlen(pBasePath) + strlen(g_pGameProjectName) + 3;
            char* pBuf = (char*)MemoryManager::Alloc(totalLen, __FILE__, __LINE__, true);
            sprintf(pBuf, "%s\\%s\\", pBasePath, g_pGameProjectName);
            init_csol.Output("SavePrePend = %s\n", pBuf);
            g_pSavePrePend = pBuf;
        }
    }

    return (g_pSavePrePend != NULL) ? g_pSavePrePend : "";
}

extern "C" const char* GetExeName()
{
    if (g_pExeName == NULL)
    {
        wchar_t fn[1024];
        memset(fn, 0, sizeof(fn));
        GetModuleFileNameW(NULL, fn, 1024);

        int len = WideCharToMultiByte(CP_UTF8, 0, fn, -1, NULL, 0, NULL, NULL);
        char* pBuf = (char*)MemoryManager::Alloc((size_t)(len * 2 + 2), __FILE__, __LINE__, true);
        WideCharToMultiByte(CP_UTF8, 0, fn, -1, pBuf, len, NULL, NULL);
        g_pExeName = pBuf;
    }

    return g_pExeName;
}

// ============================================================================
// Splash screen support
// ============================================================================
bool ShouldDisplaySplash()
{
    return (g_IDE_Version == 1)
        || (g_IDE_Version == 4)
        || ((g_InitialScreenFlags & 0x10000) != 0)
        || LoadSave::BundleFileExists("splash.png");
}

void DrawLogo(int _n)
{
    if (_n < 0)
    {
        YYFree(g_pSplashMem);
        g_pSplashMem = NULL;
        if (g_pSplashTexture != NULL)
        {
            ((Texture*)g_pSplashTexture)->m_pFile = NULL;
            if (g_IDE_Version != 1 && g_IDE_Version != 4 && (g_InitialScreenFlags & 0x10000) == 0)
            {
                Graphics::FreeTexture(g_pSplashTexture);
                g_pSplashTexture = NULL;
            }
        }
        return;
    }

    float xs = 0.0f;
    float ys = 0.0f;
    float xe = 1.0f;
    float ye = 1.0f;
    float vv = 1.0f;

    if (g_IDE_Version == 1 || g_IDE_Version == 4)
    {
        if (g_pSplashTexture == NULL)
        {
            g_pSplashTexture = RomDisk::LoadTexture(16);
        }
        vv = 0.75f;
    }
    else if ((g_InitialScreenFlags & 0x10000) != 0)
    {
        if (g_pSplashTexture == NULL)
        {
            g_pSplashTexture = RomDisk::LoadTexture(17);
        }
        vv = 1.0f;
    }
    else
    {
        if (!LoadSave::BundleFileExists("splash.png"))
        {
            return;
        }
        if (g_pSplashMem == NULL)
        {
            g_pSplashMem = (uint8*)LoadSave::ReadBundleFile("splash.png", &g_SplashSize);
            if (g_pSplashMem == NULL)
            {
                return;
            }
        }
        if (g_pSplashTexture == NULL)
        {
            ImageInfo info;
            g_pSplashTexture = Graphics::CreateTextureFromFile(
                g_pSplashMem, (uint32)g_SplashSize, &info, eTextureFormat_UnknownFormat, true);
        }
        vv = 1.0f;
    }

    Texture* pTex = (Texture*)g_pSplashTexture;
    if (pTex != NULL)
    {
        float tw = (float)pTex->GetWidth();
        float th = (float)pTex->GetHeight();
        if (g_IDE_Version == 1 || g_IDE_Version == 4)
        {
            tw = 1024.0f;
            th = 768.0f;
        }

        float devH = (float)g_DeviceHeight;
        if (th != 0.0f && devH != 0.0f)
        {
            float texAspect = tw / th;
            float devAspect = (float)g_DeviceWidth / devH;
            if (devAspect > texAspect)
            {
                xs = (float)((1.0 - (double)texAspect / (double)devAspect) * 0.5);
                xe = 1.0f - xs;
            }
            else if (texAspect > devAspect)
            {
                ys = (float)((1.0 - (double)devAspect / (double)texAspect) * 0.5);
                ye = 1.0f - ys;
            }
        }
    }

    yyMatrix m;
    m.Unit();

    float sw = (float)g_DeviceWidth;
    float sh = (float)g_DeviceHeight;
    g_ProjIsOrtho = true;
    g_ProjNear    = 1.0f;
    g_ProjFar     = 32000.0f;

    yyMatrix::OrthoLH(&m, sw, -sh, 1.0f, 32000.0f);
    Graphics::SetMatrix(eM_Projection, m.m);

    SSplashVertexD3D* pV = (SSplashVertexD3D*)Graphics::AllocVerts(
        ePrimType_TRIFAN, g_pSplashTexture, sizeof(SSplashVertexD3D), 4);

    float x0 = sw * xs;
    float y0 = sh * ys;
    float x1 = sw * xe;
    float y1 = sh * ye;

    pV[0].x = x0; pV[0].y = y0; pV[0].z = 1.0f; pV[0].col = 0xFFFFFFFFu; pV[0].u = 0.0f; pV[0].v = 0.0f;
    pV[1].x = x1; pV[1].y = y0; pV[1].z = 1.0f; pV[1].col = 0xFFFFFFFFu; pV[1].u = 1.0f; pV[1].v = 0.0f;
    pV[2].x = x1; pV[2].y = y1; pV[2].z = 1.0f; pV[2].col = 0xFFFFFFFFu; pV[2].u = 1.0f; pV[2].v = vv;
    pV[3].x = x0; pV[3].y = y1; pV[3].z = 1.0f; pV[3].col = 0xFFFFFFFFu; pV[3].u = 0.0f; pV[3].v = vv;

    if (g_Splash_SleepCounter > 0)
    {
        Sleep(500);
    }
    ++g_Splash_SleepCounter;
}

// ============================================================================
// Platform lifecycle hooks & Win32 message pump
// ============================================================================
void Terminate()
{
    PostMessageW((HWND)g_pMainWindow, WM_QUIT, 0, 0);
}

void ProcessMessages()
{
    if (GetCurrentThreadId() == g_MainThreadId)
    {
        MSG Msg;
        while (PeekMessageW(&Msg, NULL, 0, 0, PM_REMOVE))
        {
            if (InputQuery::ms_Login_Dialog != NULL &&
                IsDialogMessageW((HWND)InputQuery::ms_Login_Dialog, &Msg))
            {
                continue;
            }

            if (Msg.message == WM_QUIT)
            {
                Run_Running = false;
                Run_Exit    = true;
                return;
            }

            TranslateMessage(&Msg);
            DispatchMessageW(&Msg);
        }
    }
}

void FINALIZE_PlatformSpecific()
{
    Gdiplus::GdiplusShutdown(g_gdiplusToken);
}

void INITIALIZE_PlatformSpecific()
{
    INITCOMMONCONTROLSEX InitCtrls;
    InitCtrls.dwSize = sizeof(InitCtrls);
    InitCtrls.dwICC  = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&InitCtrls);

    Gdiplus::GdiplusStartup(&g_gdiplusToken, &g_gdiplusStartupInput, NULL);
    memset(g_localInputEvents, 0, sizeof(g_localInputEvents));
}

// ============================================================================
// Flattened '@' path unpacker for self-extracting runners
// ============================================================================
void CheckAndMove(char* _name)
{
    char dir[2048];
    int idx    = 0;
    int lastAt = -1;
    const char* p = _name;

    while (*p != '\0')
    {
        char ch = *p++;
        dir[idx] = ch;
        if (ch == '@')
        {
            dir[idx] = '\0';
            _mkdir(dir);
            dir[idx] = '\\';
            lastAt = idx;
        }
        ++idx;
    }

    if (lastAt != -1)
    {
        dir[idx] = '\0';
        MoveFileA(_name, dir);
    }
}

void RebuildDirectoryStructure()
{
    struct _finddata_t finddata;
    intptr_t handle = _findfirst("*.*", &finddata);
    if (handle != -1)
    {
        do
        {
            if ((finddata.attrib & (_A_RDONLY | _A_HIDDEN | _A_SYSTEM | _A_SUBDIR)) == 0)
            {
                CheckAndMove(finddata.name);
            }
        }
        while (_findnext(handle, &finddata) != -1);

        _findclose(handle);
    }
}

// ============================================================================
// Headless runtime check, exception handler, and minidump writer
// ============================================================================
int runtime_check_handler(int errorType, const char* filename, int linenumber, const char* moduleName, const char* format, ...)
{
    (void)format;
    printf("Error type %d at %s line %d in %s", errorType, filename, linenumber, moduleName);
    exit(1);
}

BOOL CALLBACK MyMiniDumpCallback(PVOID pParam, const PMINIDUMP_CALLBACK_INPUT pInput, PMINIDUMP_CALLBACK_OUTPUT pOutput)
{
    (void)pParam;

    if (pInput == NULL || pOutput == NULL)
    {
        return FALSE;
    }

    switch (pInput->CallbackType)
    {
        case ModuleCallback:
            if ((pOutput->ModuleWriteFlags & ModuleWriteDataSeg) != 0)
            {
                if (!IsDataSectionNeeded(pInput->Module.FullPath))
                {
                    wprintf(L"Excluding module data sections: %s \n", pInput->Module.FullPath);
                    pOutput->ModuleWriteFlags &= ~ModuleWriteDataSeg;
                }
            }
            return TRUE;

        case IncludeModuleCallback:
        case IncludeThreadCallback:
        case ThreadCallback:
        case ThreadExCallback:
            return TRUE;

        case MemoryCallback:
            return FALSE;

        default:
            return FALSE;
    }
}

int exception_handler(EXCEPTION_POINTERS* p)
{
    printf("\n");
    printf("Exception detected during headless!\n");
    printf("GML stack frame is!\n");

    RValue val;
    CLEAR_RValue(val);
    F_VMGetCallStack(val, NULL, NULL, 0, NULL);

    if (KIND_RValue(&val) == VALUE_ARRAY && val.pRefArray != NULL)
    {
        DynamicArrayOfRValue* pArr = val.pRefArray->pArray;
        if (pArr != NULL && pArr->length > 0)
        {
            for (int i = 0; i < pArr->length; ++i)
            {
                if (KIND_RValue(&pArr->arr[i]) == VALUE_STRING)
                {
                    const char* pLine = GET_STRING_RValue(&pArr->arr[i]);
                    if (pLine != NULL)
                    {
                        printf("%s", pLine);
                    }
                    printf("\n");
                }
            }
        }
    }

    if (g_pCurrentExec != NULL && g_pCurrentExec->pScript != NULL)
    {
        printf("Failing function is\n");
        printf("%s", g_pCurrentExec->pScript);
    }

    YYError(
        "Exception happened code=%08x address=%p",
        p->ExceptionRecord->ExceptionCode,
        p->ExceptionRecord->ExceptionAddress);
    exit(1);
}

void CreateMiniDump(EXCEPTION_POINTERS* pep)
{
    wprintf(L"---------------------------------------------\n");
    wprintf(L"!!!Unhandled Exception!!! - creating minidump\n");
    wprintf(L"---------------------------------------------\n");

    HANDLE hFile = CreateFileW(
        L"MidiDump.dmp",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL);

    if (hFile == NULL || hFile == INVALID_HANDLE_VALUE)
    {
        wprintf(L"CreateFile failed. Error: %u \n", GetLastError());
        return;
    }

    MINIDUMP_EXCEPTION_INFORMATION mdei;
    mdei.ThreadId          = GetCurrentThreadId();
    mdei.ExceptionPointers = pep;
    mdei.ClientPointers    = FALSE;

    MINIDUMP_CALLBACK_INFORMATION mci;
    mci.CallbackRoutine = (MINIDUMP_CALLBACK_ROUTINE)MyMiniDumpCallback;
    mci.CallbackParam   = NULL;

    MINIDUMP_TYPE mdt = (MINIDUMP_TYPE)(MiniDumpWithDataSegs | MiniDumpWithHandleData);
    BOOL ok = MiniDumpWriteDump(
        GetCurrentProcess(),
        GetCurrentProcessId(),
        hFile,
        mdt,
        (pep != NULL) ? &mdei : NULL,
        NULL,
        &mci);

    if (ok)
    {
        wprintf(L"Minidump created.\n");
    }
    else
    {
        wprintf(L"MiniDumpWriteDump failed. Error: %u \n", GetLastError());
    }

    CloseHandle(hFile);
}

// ============================================================================
// WinMain
// ============================================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    (void)hInstance;
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;

    g_MainThreadId = GetCurrentThreadId();
    g_hInstance    = GetModuleHandleW(NULL);

    LPCWSTR pCmdLineW = GetCommandLineW();
    int len = WideCharToMultiByte(CP_UTF8, 0, pCmdLineW, -1, NULL, 0, NULL, NULL);
    char* pCmdUtf8 = (char*)MemoryManager::Alloc((size_t)(len * 2 + 2), __FILE__, __LINE__, true);
    WideCharToMultiByte(CP_UTF8, 0, pCmdLineW, -1, pCmdUtf8, len, NULL, NULL);

    g_pCommandLine = pCmdUtf8;
    g_PackageInfo  = _strdup(pCmdUtf8);

    RebuildDirectoryStructure();

    do
    {
        g_ReStart = false;

        wchar_t fn[1024];
        GetModuleFileNameW(NULL, fn, 1024);
        wchar_t* pLastSlash = wcsrchr(fn, L'\\');
        if (pLastSlash != NULL)
        {
            pLastSlash[1] = L'\0';
        }
        wcscat(fn, L"data.win");

        FILE* pDataFile = _wfopen(fn, L"rb");
        if (pDataFile != NULL)
        {
            fclose(pDataFile);
            int nameLen = WideCharToMultiByte(CP_UTF8, 0, fn, -1, NULL, 0, NULL, NULL);
            g_pGameName = (char*)MemoryManager::Alloc((size_t)(nameLen * 2 + 2), __FILE__, __LINE__, true);
            WideCharToMultiByte(CP_UTF8, 0, fn, -1, g_pGameName, nameLen, NULL, NULL);
        }

        ProcessCommandLine(g_pCommandLine);

        if (g_fHeadless)
        {
            UINT prevMode = SetErrorMode(SEM_NOGPFAULTERRORBOX);
            SetErrorMode(prevMode | SEM_NOGPFAULTERRORBOX);
            SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)exception_handler);
            _RTC_SetErrorFunc(runtime_check_handler);
        }

        if (g_pGameName != NULL)
        {
            int wlen = MultiByteToWideChar(CP_UTF8, 0, g_pGameName, -1, NULL, 0);
            wchar_t* pWideName = (wchar_t*)_alloca((size_t)(wlen * 2 + 2));
            MultiByteToWideChar(CP_UTF8, 0, g_pGameName, -1, pWideName, wlen);

            DWORD fullLen = GetFullPathNameW(pWideName, 0, NULL, NULL);
            wchar_t* pFullPath = (wchar_t*)_alloca((size_t)(fullLen * 2 + 2));
            GetFullPathNameW(pWideName, fullLen, pFullPath, NULL);

            MemoryManager::Free(g_pGameName);

            int utf8Len = WideCharToMultiByte(CP_UTF8, 0, pFullPath, -1, NULL, 0, NULL, NULL);
            g_pGameName = (char*)MemoryManager::Alloc((size_t)(utf8Len * 2 + 2), __FILE__, __LINE__, true);
            WideCharToMultiByte(CP_UTF8, 0, pFullPath, -1, g_pGameName, utf8Len, NULL, NULL);
        }

        if (!Init())
        {
            break;
        }

        BeginToEnd();
        SetFocus((HWND)g_pMainWindow);

        while (Run_Running)
        {
            memcpy(g_InputEvents, g_localInputEvents, sizeof(g_InputEvents));
            MainLoop_Process();
            ProcessMessages();
        }

        if (!Run_Running)
        {
            Run_EndGame();
        }

        EndOfGame();
        PostMessageW((HWND)g_pMainWindow, WM_QUIT, 0, 0);
        Quit();
        RunGame();
        FINALIZE_Run_Global();
        g_FirstRun = false;
    }
    while (g_ReStart);

    return 0;
}
