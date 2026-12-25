// ============================================================================
// Files/IO/Win32/LoadSave.cpp
// Win32 UTF-8/Unicode file I/O implementation of LoadSave, sandboxed bundle
// and save path resolution, and WinInet worker-thread asynchronous HTTP.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <wininet.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/LoadSave.h"
#include "Files/IO/IO_Main.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Graphics/Graphics_D3D.h"

// External dependencies owned by GameMaker / Run / Support layers
extern char*       g_pWorkingDirectory;
extern char*       g_pPrevSaveDirectory;
extern const char* GetFilePrePend();
extern const char* GetSavePrePend();
extern void        EnsureDirectoryIsCreated(const char* _filename);
extern void        ProcessMessages();

// ============================================================================
// Constants & internal Win32 HTTP context structures
// ============================================================================

static const int HTTP_DEFAULT_BUFFER_SIZE   = 0x20000; // 128 KiB
static const int HTTP_STATE_QUEUED_REQUEST  = 10;
static const int MAX_HTTP_THREADS           = 8;

struct HTTP_URL_DETAILS
{
    /* +0x0000 */ char*           lpszHostName;
    /* +0x0004 */ char*           lpszScheme;
    /* +0x0008 */ char*           lpszUrlPath;
    /* +0x000c */ char*           lpszUserName;
    /* +0x0010 */ char*           lpszPassword;
    /* +0x0014 */ INTERNET_PORT   nPort;
    /* +0x0018 */ INTERNET_SCHEME nScheme;

    HTTP_URL_DETAILS()
    {
        lpszHostName = NULL;
        lpszScheme   = NULL;
        lpszUrlPath  = NULL;
        lpszUserName = NULL;
        lpszPassword = NULL;
        nPort        = 0;
        nScheme      = INTERNET_SCHEME_HTTP;
    }

    ~HTTP_URL_DETAILS()
    {
        free(lpszHostName);
        free(lpszScheme);
        free(lpszUrlPath);
        free(lpszUserName);
        free(lpszPassword);
    }
};

YY_LAYOUT_ASSERT(sizeof(HTTP_URL_DETAILS) == 28, "HTTP_URL_DETAILS size mismatch");

struct HTTP_REQ_CONTEXT_WIN32 : public HTTP_REQ_CONTEXT
{
    /* +0x0044 */ DWORD     dwBytesRead;
    /* +0x0048 */ HINTERNET hRequest;
    /* +0x004c */ HINTERNET hConnect;
    /* +0x0050 */ DWORD     dwResponseBytes;
    /* +0x0054 */ int       PostLength;
    /* +0x0058 */ char*     pErrorMessage;

    HTTP_REQ_CONTEXT_WIN32(
        const char*   pFilename,
        int           _bufferLen,
        PFUNC_async   _async,
        PFUNC_cleanup _cleanup,
        void*         _pV,
        const char*   _pPost   = NULL,
        int           _postLen = -1)
        : HTTP_REQ_CONTEXT(pFilename, _bufferLen, _async, _cleanup, _pV, false)
    {
        hRequest        = NULL;
        hConnect        = NULL;
        dwBytesRead     = 0;
        PostLength      = 0;
        pErrorMessage   = NULL;
        dwResponseBytes = 0;

        if (_pPost != NULL)
        {
            if (_postLen >= 0)
            {
                if (_postLen > _bufferLen)
                {
                    MemoryManager::Free(pDownloadBuffer);
                    pDownloadBuffer = MemoryManager::Alloc((size_t)_postLen, __FILE__, __LINE__, true);
                }
                PostLength = _postLen;
                memcpy(pDownloadBuffer, _pPost, (size_t)_postLen);
            }
            else
            {
                PostLength = (int)strlen(_pPost);
                if (PostLength > _bufferLen)
                {
                    MemoryManager::Free(pDownloadBuffer);
                    pDownloadBuffer = MemoryManager::Alloc((size_t)PostLength, __FILE__, __LINE__, true);
                }
                strncpy((char*)pDownloadBuffer, _pPost, (size_t)PostLength);
            }
        }
    }

    virtual ~HTTP_REQ_CONTEXT_WIN32()
    {
        InternetCloseHandle(hRequest);
        hRequest = NULL;
        InternetCloseHandle(hConnect);
        hConnect = NULL;
        free(pErrorMessage);
    }
};

YY_LAYOUT_ASSERT(sizeof(HTTP_REQ_CONTEXT_WIN32) == 0x5c,                             "HTTP_REQ_CONTEXT_WIN32 size mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_WIN32, dwBytesRead)     == 0x44,          "HTTP_REQ_CONTEXT_WIN32::dwBytesRead offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_WIN32, hRequest)        == 0x48,          "HTTP_REQ_CONTEXT_WIN32::hRequest offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_WIN32, hConnect)        == 0x4c,          "HTTP_REQ_CONTEXT_WIN32::hConnect offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_WIN32, dwResponseBytes) == 0x50,          "HTTP_REQ_CONTEXT_WIN32::dwResponseBytes offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_WIN32, PostLength)      == 0x54,          "HTTP_REQ_CONTEXT_WIN32::PostLength offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_WIN32, pErrorMessage)   == 0x58,          "HTTP_REQ_CONTEXT_WIN32::pErrorMessage offset mismatch");

struct HTTP_REQ_CONTEXT_FULL : public HTTP_REQ_CONTEXT_WIN32
{
    /* +0x005c */ const char* Method;
    /* +0x0060 */ const char* Headers;

    HTTP_REQ_CONTEXT_FULL(
        const char*   pFilename,
        const char*   pMethod,
        const char*   pHeaders,
        int           _bufferLen,
        PFUNC_async   _async,
        PFUNC_cleanup _cleanup,
        void*         _pV,
        const char*   _pPost   = NULL,
        int           _postLen = -1)
        : HTTP_REQ_CONTEXT_WIN32(pFilename, _bufferLen, _async, _cleanup, _pV, _pPost, _postLen)
    {
        Method  = NULL;
        Headers = NULL;
        Method  = YYStrDup(pMethod);
        Headers = YYStrDup(pHeaders);
    }

    virtual ~HTTP_REQ_CONTEXT_FULL()
    {
        YYFree(Method);
        YYFree(Headers);
    }
};

YY_LAYOUT_ASSERT(sizeof(HTTP_REQ_CONTEXT_FULL) == 0x64,                      "HTTP_REQ_CONTEXT_FULL size mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_FULL, Method)  == 0x5c,           "HTTP_REQ_CONTEXT_FULL::Method offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_FULL, Headers) == 0x60,           "HTTP_REQ_CONTEXT_FULL::Headers offset mismatch");

struct SHttpThreadContext
{
    HANDLE                  hHttpThread;
    HTTP_REQ_CONTEXT_WIN32* pHttpContext;
};

YY_LAYOUT_ASSERT(sizeof(SHttpThreadContext) == 8, "SHttpThreadContext size mismatch");

// ============================================================================
// Globals
// ============================================================================

const wchar_t*           g_pErrorString     = NULL;
bool                     g_fHttpDebug       = false;
HINTERNET                g_hSession         = NULL;
INTERNET_STATUS_CALLBACK g_CallbackPointer  = INTERNET_INVALID_STATUS_CALLBACK;
HANDLE                   g_hHttpThread      = NULL;
HTTP_REQ_CONTEXT*        g_pCurrHttpContext = NULL;
DWORD                    g_httpErr          = 0;
int                      g_CallbackCount    = 0;
LONG                     nReadFileCount     = 0;

static SHttpThreadContext g_aHttpThreadContexts[MAX_HTTP_THREADS];
static int                g_numActiveHttpThreads = 0;

// ============================================================================
// Win32 UTF-8 / UTF-16 file I/O helpers & LoadSave filesystem methods
// ============================================================================

FILE* YYFOPEN(const char* _pFilename, const char* _mode)
{
    int      nameLen = MultiByteToWideChar(CP_UTF8, 0, _pFilename, -1, NULL, 0);
    wchar_t* lpName  = (wchar_t*)alloca((size_t)(2 * nameLen + 2));
    MultiByteToWideChar(CP_UTF8, 0, _pFilename, -1, lpName, nameLen);

    int      modeLen = MultiByteToWideChar(CP_UTF8, 0, _mode, -1, NULL, 0);
    wchar_t* lpMode  = (wchar_t*)alloca((size_t)(2 * modeLen + 2));
    MultiByteToWideChar(CP_UTF8, 0, _mode, -1, lpMode, modeLen);

    return _wfopen(lpName, lpMode);
}

char* LoadSave::_ReadFile(const char* _pszFileName, int* _fileSize)
{
    int      wLen   = MultiByteToWideChar(CP_UTF8, 0, _pszFileName, -1, NULL, 0);
    wchar_t* wName  = (wchar_t*)alloca((size_t)(2 * wLen + 2));
    MultiByteToWideChar(CP_UTF8, 0, _pszFileName, -1, wName, wLen);

    FILE* pFile = _wfopen(wName, L"rb");
    if (pFile == NULL)
    {
        return NULL;
    }

    setvbuf(pFile, NULL, _IOFBF, 0x8000);
    ::fseek(pFile, 0, SEEK_END);

    fpos_t pos = 0;
    fgetpos(pFile, &pos);
    if (_fileSize != NULL)
    {
        *_fileSize = (int)pos;
    }

    ::fseek(pFile, 0, SEEK_SET);
    size_t fileBytes = (size_t)pos;
    size_t allocSize = (fileBytes != 0) ? fileBytes : 1;

    char* pBuffer = (char*)MemoryManager::Alloc(allocSize, __FILE__, __LINE__, true);
    ::fread(pBuffer, 1, fileBytes, pFile);
    ::fclose(pFile);
    return pBuffer;
}

void LoadSave::SaveData(const char* _pData, int _size)
{
    (void)_pData;
    (void)_size;

    Graphics::SceneEnd();
    while (true)
    {
        ProcessMessages();
        GR_D3D_Start_Frame();
        GraphicsPerf::BeginDebugDraw();
        Graphics::Clear(0x003E8827u, 1.0f, 0, (eClearFlags)(eClearFlags_ClearColour | eClearFlags_ClearZBuffer | eClearFlags_ClearStencil));
        GraphicsPerf::coprintf(110.0f, 0xFF000000u, 0xFFFFFFFFu, "Saving to memory card, do not remove.");
        GraphicsPerf::EndDebugDraw();
        GR_D3D_Finish_Frame(true);
    }
}

char* LoadSave::LoadData(int* _pSize)
{
    (void)_pSize;

    Graphics::SceneEnd();
    while (true)
    {
        ProcessMessages();
        GR_D3D_Start_Frame();
        GraphicsPerf::BeginDebugDraw();
        Graphics::Clear(0x003E8827u, 1.0f, 0, (eClearFlags)(eClearFlags_ClearColour | eClearFlags_ClearZBuffer | eClearFlags_ClearStencil));
        GraphicsPerf::coprintf(110.0f, 0xFF000000u, 0xFFFFFFFFu, "Saving to memory card, do not remove.");
        GraphicsPerf::EndDebugDraw();
        GR_D3D_Finish_Frame(true);
    }
}

void LoadSave::SetUp(IniFile* _pIni)
{
    (void)_pIni;
}

bool LoadSave::_FileExists(char* _pFilename)
{
    int      wLen  = MultiByteToWideChar(CP_UTF8, 0, _pFilename, -1, NULL, 0);
    wchar_t* wName = (wchar_t*)alloca((size_t)(2 * wLen + 2));
    MultiByteToWideChar(CP_UTF8, 0, _pFilename, -1, wName, wLen);

    FILE* pFile = _wfopen(wName, L"rb");
    bool  exists = (pFile != NULL);
    if (pFile != NULL)
    {
        ::fclose(pFile);
    }
    return exists;
}

int LoadSave::_GetSize(const char* _pFilename)
{
    int      wLen  = MultiByteToWideChar(CP_UTF8, 0, _pFilename, -1, NULL, 0);
    wchar_t* wName = (wchar_t*)alloca((size_t)(2 * wLen + 2));
    MultiByteToWideChar(CP_UTF8, 0, _pFilename, -1, wName, wLen);

    FILE* pFile = _wfopen(wName, L"rb");
    if (pFile == NULL)
    {
        return -1;
    }

    ::fseek(pFile, 0, SEEK_END);
    fpos_t pos = 0;
    fgetpos(pFile, &pos);
    ::fclose(pFile);
    return (int)pos;
}

void LoadSave::_GetBundleFileName(char* _name, int _size, const char* _pszFileName)
{
    (void)_size;
    if (_pszFileName == NULL)
    {
        _name[0] = '\0';
        return;
    }

    DWORD    currDirWLen = GetCurrentDirectoryW(0, NULL);
    wchar_t* wCurrDir    = (wchar_t*)alloca((size_t)(2 * currDirWLen + 2));
    GetCurrentDirectoryW(currDirWLen, wCurrDir);

    int   currDirLen = WideCharToMultiByte(CP_UTF8, 0, wCurrDir, -1, NULL, 0, NULL, NULL);
    char* currDir    = (char*)alloca((size_t)(currDirLen + 1));
    WideCharToMultiByte(CP_UTF8, 0, wCurrDir, -1, currDir, currDirLen, NULL, NULL);

    int      inWLen = MultiByteToWideChar(CP_UTF8, 0, _pszFileName, -1, NULL, 0);
    wchar_t* wIn    = (wchar_t*)alloca((size_t)(2 * inWLen + 2));
    MultiByteToWideChar(CP_UTF8, 0, _pszFileName, -1, wIn, inWLen);

    DWORD    dwSizeFullPath = GetFullPathNameW(wIn, 0, NULL, NULL);
    wchar_t* wFullPath      = (wchar_t*)alloca((size_t)(2 * dwSizeFullPath + 2));
    GetFullPathNameW(wIn, dwSizeFullPath, wFullPath, NULL);

    int   fullLen     = WideCharToMultiByte(CP_UTF8, 0, wFullPath, -1, NULL, 0, NULL, NULL);
    char* pszFullName = (char*)alloca((size_t)(fullLen + 1));
    WideCharToMultiByte(CP_UTF8, 0, wFullPath, -1, pszFullName, fullLen, NULL, NULL);

    const char* pFilePrePend = GetFilePrePend();
    size_t      currLen      = strlen(currDir);

    if (strncmp(pszFullName, currDir, currLen) == 0)
    {
        if (strncmp(pszFullName, pFilePrePend, strlen(pFilePrePend)) != 0)
        {
            strcpy(_name, pFilePrePend);
            strcat(_name, pszFullName + currLen);
        }
        else
        {
            strcpy(_name, pszFullName);
        }
    }
    else if (g_pWorkingDirectory != NULL &&
             strncmp(pszFullName, g_pWorkingDirectory, strlen(g_pWorkingDirectory)) == 0)
    {
        strcpy(_name, pFilePrePend);
        strcat(_name, pszFullName + strlen(g_pWorkingDirectory));
    }
    else
    {
        _name[0] = '\0';
        if (IsFilenameInWhiteList(g_pLoadWhitelist, pszFullName))
        {
            strcpy(_name, pszFullName);
        }
    }
}

void LoadSave::_GetSaveFileName(char* _name, int _size, const char* _pszFileName)
{
    (void)_size;
    if (_pszFileName == NULL)
    {
        _name[0] = '\0';
        return;
    }

    DWORD    currDirWLen = GetCurrentDirectoryW(0, NULL);
    wchar_t* wCurrDir    = (wchar_t*)alloca((size_t)(2 * currDirWLen + 2));
    GetCurrentDirectoryW(currDirWLen, wCurrDir);

    int   currDirLen = WideCharToMultiByte(CP_UTF8, 0, wCurrDir, -1, NULL, 0, NULL, NULL);
    char* currDir    = (char*)alloca((size_t)(currDirLen + 1));
    WideCharToMultiByte(CP_UTF8, 0, wCurrDir, -1, currDir, currDirLen, NULL, NULL);

    int      inWLen = MultiByteToWideChar(CP_UTF8, 0, _pszFileName, -1, NULL, 0);
    wchar_t* wIn    = (wchar_t*)alloca((size_t)(2 * inWLen + 2));
    MultiByteToWideChar(CP_UTF8, 0, _pszFileName, -1, wIn, inWLen);

    DWORD    dwSizeFullPath = GetFullPathNameW(wIn, 0, NULL, NULL);
    wchar_t* wFullPath      = (wchar_t*)alloca((size_t)(2 * dwSizeFullPath + 2));
    GetFullPathNameW(wIn, dwSizeFullPath, wFullPath, NULL);

    int   fullLen     = WideCharToMultiByte(CP_UTF8, 0, wFullPath, -1, NULL, 0, NULL, NULL);
    char* pszFullName = (char*)alloca((size_t)(fullLen + 1));
    WideCharToMultiByte(CP_UTF8, 0, wFullPath, -1, pszFullName, fullLen, NULL, NULL);

    const char* pSavePrePend = GetSavePrePend();
    bool        fInWhiteList = IsFilenameInWhiteList(g_pSaveWhitelist, pszFullName);
    size_t      currLen      = strlen(currDir);

    if (strncmp(pszFullName, currDir, currLen) == 0)
    {
        strcpy(_name, pSavePrePend);
        const char* pSuffix = (pszFullName[currLen] != '\0') ? (pszFullName + currLen + 1) : (pszFullName + currLen);
        strcat(_name, pSuffix);
        if (fInWhiteList)
        {
            dbg_csol.Output("Warning! Save location - redirected to: '%s'\n", _name);
        }
    }
    else if (g_pWorkingDirectory != NULL &&
             strncmp(pszFullName, g_pWorkingDirectory, strlen(g_pWorkingDirectory)) == 0)
    {
        strcpy(_name, pSavePrePend);
        strcat(_name, pszFullName + strlen(g_pWorkingDirectory));
        if (fInWhiteList)
        {
            dbg_csol.Output("Warning! Save location - redirected to: '%s'\n", _name);
        }
    }
    else if (strncmp(pszFullName, pSavePrePend, strlen(pSavePrePend)) == 0)
    {
        strcpy(_name, pSavePrePend);
        strcat(_name, pszFullName + strlen(pSavePrePend));
        if (fInWhiteList)
        {
            dbg_csol.Output("Warning! Save location - redirected to: '%s'\n", _name);
        }
    }
    else if (g_pPrevSaveDirectory != NULL &&
             strncmp(pszFullName, g_pPrevSaveDirectory, strlen(g_pPrevSaveDirectory)) == 0)
    {
        strcpy(_name, g_pPrevSaveDirectory);
        strcat(_name, pszFullName + strlen(g_pPrevSaveDirectory));
        if (fInWhiteList)
        {
            dbg_csol.Output("Warning! Save location - redirected to  parent app working dir: '%s'\n", pSavePrePend);
        }
    }
    else
    {
        _name[0] = '\0';
        if (fInWhiteList)
        {
            strcpy(_name, pszFullName);
        }
        else
        {
            dbg_csol.Output("Error! not allowing save with filename '%s'.", pszFullName);
        }
    }
}

int LoadSave::RemoveSaveFile(const char* _pszFileName)
{
    char name[2048];
    _GetSaveFileName(name, sizeof(name), _pszFileName);

    int      wLen  = MultiByteToWideChar(CP_UTF8, 0, name, -1, NULL, 0);
    wchar_t* wName = (wchar_t*)alloca((size_t)(2 * wLen + 2));
    MultiByteToWideChar(CP_UTF8, 0, name, -1, wName, wLen);

    return DeleteFileW(wName) ? 1 : 0;
}

bool LoadSave::WriteFile(const char* _pszFileName, const char* _pFileBuffer, int _FileSize)
{
    char name[2048];
    _GetSaveFileName(name, sizeof(name), _pszFileName);
    EnsureDirectoryIsCreated(name);

    int      wLen  = MultiByteToWideChar(CP_UTF8, 0, name, -1, NULL, 0);
    wchar_t* wName = (wchar_t*)alloca((size_t)(2 * wLen + 2));
    MultiByteToWideChar(CP_UTF8, 0, name, -1, wName, wLen);

    FILE* pFile = _wfopen(wName, L"wb");
    if (pFile == NULL)
    {
        return false;
    }

    ::fwrite(_pFileBuffer, 1, (size_t)_FileSize, pFile);
    ::fclose(pFile);
    return true;
}

char* LoadSave::ReadSaveFile(const char* _pszFileName, int* _fileSize)
{
    char name[2048];
    _GetSaveFileName(name, sizeof(name), _pszFileName);
    return _ReadFile(name, _fileSize);
}

char* LoadSave::ReadBundleFile(const char* _pszFileName, int* _fileSize)
{
    char name[2048];
    _GetBundleFileName(name, sizeof(name), _pszFileName);
    return _ReadFile(name, _fileSize);
}

bool LoadSave::BundleFileExists(const char* _pszFileName)
{
    char name[2048];
    _GetBundleFileName(name, sizeof(name), _pszFileName);
    return _FileExists(name);
}

bool LoadSave::SaveFileExists(const char* _pszFileName)
{
    char name[2048];
    _GetSaveFileName(name, sizeof(name), _pszFileName);
    return _FileExists(name);
}

int LoadSave::GetBundleFileSize(const char* _pszFileName)
{
    char name[2048];
    _GetBundleFileName(name, sizeof(name), _pszFileName);
    return _GetSize(name);
}

int LoadSave::GetSaveFileSize(const char* _pszFileName)
{
    char name[2048];
    _GetSaveFileName(name, sizeof(name), _pszFileName);
    return _GetSize(name);
}

// ============================================================================
// WinInet error logging, URL parsing, and request processing
// ============================================================================

void LogInetError(DWORD Err, const wchar_t* Str)
{
    wchar_t* MsgBuffer = NULL;
    HMODULE  hWinInet  = GetModuleHandleW(L"wininet.dll");

    if (FormatMessageW(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_HMODULE,
            hWinInet,
            Err,
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (LPWSTR)&MsgBuffer,
            512,
            NULL) != 0)
    {
        dbg_csol.Output("%ws: %ws\n", Str, MsgBuffer);
        LocalFree(MsgBuffer);
    }
    else
    {
        dbg_csol.Output("Error %d while formatting message for %d in %ws\n", GetLastError(), Err, Str);
    }
}

void _LogInetError(DWORD Err, const wchar_t* Str, HTTP_REQ_CONTEXT_WIN32* pContext)
{
    wchar_t* MsgBuffer = NULL;
    HMODULE  hWinInet  = GetModuleHandleW(L"wininet.dll");

    DWORD res = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_HMODULE,
        hWinInet,
        Err,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPWSTR)&MsgBuffer,
        512,
        NULL);

    if (pContext->pErrorMessage == NULL)
    {
        pContext->pErrorMessage = (char*)malloc(512);
    }

    if (res != 0)
    {
        _snprintf(pContext->pErrorMessage, 512, "%ws: %ws\n", Str, MsgBuffer);
        LocalFree(MsgBuffer);
    }
    else
    {
        _snprintf(
            pContext->pErrorMessage,
            512,
            "Error %d while formatting message for %d in %ws\n",
            GetLastError(),
            Err,
            Str);
    }
}

void ProcessRequest(HTTP_REQ_CONTEXT_WIN32* ReqContext, DWORD _dwError)
{
    DWORD dwSize = 32;
    DWORD dwStatus = 200;
    char  szSizeBuffer[32];

    while (_dwError == ERROR_SUCCESS || _dwError == ERROR_IO_PENDING)
    {
        if (ReqContext->State == HTTP_STATE_COMPLETE)
        {
            break;
        }

        switch (ReqContext->State)
        {
            case 2:
                ReqContext->State = HTTP_STATE_DOWNLOADING;
                continue;

            case 4:
                if (!HttpEndRequestW(ReqContext->hRequest, NULL, 0, 0))
                {
                    _dwError = GetLastError();
                    if (_dwError != ERROR_IO_PENDING)
                    {
                        LogInetError(_dwError, L"HttpEndRequest");
                    }
                }
                ReqContext->State = HTTP_STATE_COMPLETE;
                continue;

            case 5:
            {
                ReqContext->contentLength = -1;
                if (HttpQueryInfoA(ReqContext->hRequest, HTTP_QUERY_CONTENT_LENGTH, szSizeBuffer, &dwSize, NULL))
                {
                    int contentLen = atol(szSizeBuffer);
                    ReqContext->contentLength = contentLen;
                    if (ReqContext->nDownloadBufferSize < contentLen)
                    {
                        if (ReqContext->pDownloadBuffer != NULL)
                        {
                            MemoryManager::Free(ReqContext->pDownloadBuffer);
                        }
                        ReqContext->pDownloadBuffer     = MemoryManager::Alloc((size_t)contentLen, __FILE__, __LINE__, true);
                        ReqContext->nDownloadBufferSize = contentLen;
                    }
                }
                ReqContext->State                  = HTTP_STATE_DOWNLOADING;
                ReqContext->dwBytesRead            = 0;
                ((char*)ReqContext->pDownloadBuffer)[0] = '\0';
            }
            // Fall through into HTTP_STATE_DOWNLOADING (case 3)

            case 3:
            {
                if (nReadFileCount != 0)
                {
                    dbg_csol.Output("reenter\n");
                }
                else
                {
                    InterlockedIncrement(&nReadFileCount);
                    BOOL ok = InternetReadFile(
                        ReqContext->hRequest,
                        (char*)ReqContext->pDownloadBuffer + ReqContext->nDownloadOffset,
                        (DWORD)(ReqContext->nDownloadBufferSize - ReqContext->nDownloadOffset),
                        &ReqContext->dwBytesRead);
                    InterlockedDecrement(&nReadFileCount);

                    if (ok)
                    {
                        ReqContext->nDownloadOffset += (int)ReqContext->dwBytesRead;
                        if (ReqContext->dwBytesRead == 0)
                        {
                            ReqContext->State = HTTP_STATE_COMPLETE;
                            ((char*)ReqContext->pDownloadBuffer)[ReqContext->nDownloadOffset] = '\0';
                            dbg_csol.Output(
                                "size=%d, incoming = %.20s\n",
                                ReqContext->nDownloadOffset,
                                (const char*)ReqContext->pDownloadBuffer);

                            if (HttpQueryInfoA(ReqContext->hRequest, HTTP_QUERY_STATUS_CODE, szSizeBuffer, &dwSize, NULL))
                            {
                                dwStatus = (DWORD)atol(szSizeBuffer);
                            }
                            ReqContext->httpStatus = (int)dwStatus;
                        }
                    }
                    else
                    {
                        _dwError = GetLastError();
                        if (_dwError != ERROR_IO_PENDING)
                        {
                            LogInetError(_dwError, L"InternetReadFile");
                            ReqContext->State = HTTP_STATE_COMPLETE;
                        }
                        else
                        {
                            ReqContext->nDownloadOffset += (int)ReqContext->dwBytesRead;
                        }
                    }
                }
                continue;
            }

            case 6:
            {
                if (!InternetWriteFile(
                        ReqContext->hRequest,
                        ReqContext->pDownloadBuffer,
                        (DWORD)ReqContext->nDownloadOffset,
                        &ReqContext->dwBytesRead))
                {
                    _dwError = GetLastError();
                    if (_dwError == ERROR_IO_PENDING)
                    {
                        continue;
                    }
                    LogInetError(_dwError, L"InternetWriteFile");
                    ReqContext->State = HTTP_STATE_COMPLETE;
                    continue;
                }

                if (HttpEndRequestW(ReqContext->hRequest, NULL, 0, 0))
                {
                    ReqContext->State = HTTP_STATE_COMPLETE;
                    continue;
                }

                _dwError = GetLastError();
                if (_dwError != ERROR_IO_PENDING)
                {
                    LogInetError(_dwError, L"HttpEndRequest");
                }
                break;
            }

            default:
                continue;
        }
    }
}

void HTTP_InitInternetSession()
{
    g_hSession = InternetOpenA("GameMaker HTTP", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (g_hSession == NULL)
    {
        LogInetError(GetLastError(), L"InternetOpen");
    }
}

void HTTP_CrackUrl(const char* _pFilename, HTTP_URL_DETAILS* pUrlDetails)
{
    char  szCanonical[2048];
    DWORD dwSize = sizeof(szCanonical);

    if (InternetCanonicalizeUrlA(_pFilename, szCanonical, &dwSize, ICU_BROWSER_MODE))
    {
        URL_COMPONENTSA componentsUrl;
        memset(&componentsUrl, 0, sizeof(componentsUrl));
        componentsUrl.dwStructSize      = sizeof(URL_COMPONENTSA);
        componentsUrl.dwSchemeLength    = 1;
        componentsUrl.dwHostNameLength  = 1;
        componentsUrl.dwUserNameLength  = 1;
        componentsUrl.dwUrlPathLength   = 1;
        componentsUrl.dwExtraInfoLength = 1;

        if (InternetCrackUrlA(szCanonical, 0, 0, &componentsUrl))
        {
            if (componentsUrl.dwHostNameLength != 0)
            {
                pUrlDetails->lpszHostName = (char*)malloc(componentsUrl.dwHostNameLength + 1);
                strncpy(pUrlDetails->lpszHostName, componentsUrl.lpszHostName, componentsUrl.dwHostNameLength);
                pUrlDetails->lpszHostName[componentsUrl.dwHostNameLength] = '\0';
            }

            if (componentsUrl.dwUserNameLength != 0)
            {
                pUrlDetails->lpszUserName = (char*)malloc(componentsUrl.dwUserNameLength + 1);
                strncpy(pUrlDetails->lpszUserName, componentsUrl.lpszUserName, componentsUrl.dwUserNameLength);
                pUrlDetails->lpszUserName[componentsUrl.dwUserNameLength] = '\0';
            }

            DWORD pathTotal = componentsUrl.dwUrlPathLength + componentsUrl.dwExtraInfoLength;
            if (pathTotal != 0)
            {
                pUrlDetails->lpszUrlPath = (char*)malloc(pathTotal + 1);
                strncpy(pUrlDetails->lpszUrlPath, componentsUrl.lpszUrlPath, componentsUrl.dwUrlPathLength);
                strncpy(
                    pUrlDetails->lpszUrlPath + componentsUrl.dwUrlPathLength,
                    componentsUrl.lpszExtraInfo,
                    componentsUrl.dwExtraInfoLength);
                pUrlDetails->lpszUrlPath[pathTotal] = '\0';
            }

            pUrlDetails->nScheme = componentsUrl.nScheme;
            pUrlDetails->nPort   = componentsUrl.nPort;

            if (componentsUrl.dwPasswordLength != 0)
            {
                pUrlDetails->lpszPassword = (char*)malloc(componentsUrl.dwPasswordLength + 1);
                strncpy(pUrlDetails->lpszPassword, componentsUrl.lpszPassword, componentsUrl.dwPasswordLength);
                pUrlDetails->lpszPassword[componentsUrl.dwPasswordLength] = '\0';
            }

            if (pUrlDetails->lpszHostName != NULL)
            {
                char* pColon = strchr(pUrlDetails->lpszHostName, ':');
                if (pColon != NULL)
                {
                    *pColon = '\0';
                    pUrlDetails->nPort = (INTERNET_PORT)atol(pColon + 1);
                }
            }
            return;
        }
    }

    LogInetError(GetLastError(), L"InternetCanonicalizeUrl");
}

void HTTP_CompleteReadFile(HTTP_REQ_CONTEXT_WIN32* pContext)
{
    int   httpStatus = 0;
    DWORD dwSize     = 32;
    char  szSizeBuffer[32];

    if (HttpQueryInfoA(pContext->hRequest, HTTP_QUERY_STATUS_CODE, szSizeBuffer, &dwSize, NULL))
    {
        httpStatus = atol(szSizeBuffer);
    }
    else
    {
        GetLastError();
    }
    pContext->httpStatus = httpStatus;

    HttpQueryInfoA(pContext->hRequest, HTTP_QUERY_RAW_HEADERS_CRLF, NULL, &dwSize, NULL);
    if (GetLastError() == ERROR_INSUFFICIENT_BUFFER)
    {
        char* pHeadersBuf = (char*)MemoryManager::Alloc(dwSize, __FILE__, __LINE__, true);
        if (HttpQueryInfoA(pContext->hRequest, HTTP_QUERY_RAW_HEADERS_CRLF, pHeadersBuf, &dwSize, NULL) &&
            GetLastError() == ERROR_SUCCESS)
        {
            pContext->SetResponseHeaders(pHeadersBuf);
        }
        MemoryManager::Free(pHeadersBuf);
    }

    pContext->State = HTTP_STATE_DOWNLOADING;

    DWORD dwSize2 = 32;
    char  szSizeBuffer2[32];
    if (HttpQueryInfoA(pContext->hRequest, HTTP_QUERY_CONTENT_LENGTH, szSizeBuffer2, &dwSize2, NULL))
    {
        int contentLen = atol(szSizeBuffer2);
        pContext->contentLength = contentLen;
        if (pContext->nDownloadBufferSize < contentLen)
        {
            int newSize = contentLen + 1;
            pContext->pDownloadBuffer     = MemoryManager::ReAlloc(pContext->pDownloadBuffer, (size_t)newSize, __FILE__, __LINE__, false);
            pContext->nDownloadBufferSize = newSize;
        }
    }
    else
    {
        GetLastError();
    }

    bool  bDone     = false;
    DWORD dwChunkSz = 0x8000;
    void* pChunkBuf = MemoryManager::Alloc(dwChunkSz, __FILE__, __LINE__, true);

    while (!bDone)
    {
        DWORD dwReadSize = 0;
        if (InternetReadFile(pContext->hRequest, pChunkBuf, dwChunkSz, &dwReadSize))
        {
            if (dwReadSize == 0)
            {
                bDone = true;
            }

            while ((DWORD)(pContext->nDownloadBufferSize - pContext->nDownloadOffset) < dwReadSize)
            {
                int newSize = (3 * pContext->nDownloadBufferSize) / 2;
                if (newSize <= pContext->nDownloadBufferSize)
                {
                    newSize = pContext->nDownloadBufferSize + (int)dwChunkSz;
                }
                pContext->pDownloadBuffer     = MemoryManager::ReAlloc(pContext->pDownloadBuffer, (size_t)newSize, __FILE__, __LINE__, false);
                pContext->nDownloadBufferSize = newSize;
            }

            if (dwReadSize != 0)
            {
                memcpy((char*)pContext->pDownloadBuffer + pContext->nDownloadOffset, pChunkBuf, dwReadSize);
                pContext->nDownloadOffset += (int)dwReadSize;
            }
        }
        else
        {
            DWORD err = GetLastError();
            if (err != ERROR_IO_PENDING)
            {
                _LogInetError(err, L"InternetReadFile", pContext);
                break;
            }
        }
    }

    MemoryManager::Free(pChunkBuf);
}

// ============================================================================
// Worker thread procedures
// ============================================================================

DWORD WINAPI HTTP_Get_Proc(LPVOID lpParam)
{
    HTTP_REQ_CONTEXT_WIN32* pContext = (HTTP_REQ_CONTEXT_WIN32*)lpParam;
    HTTP_URL_DETAILS        urlDetails;

    HTTP_CrackUrl(pContext->pFilename, &urlDetails);

    pContext->hConnect = InternetConnectA(
        g_hSession,
        urlDetails.lpszHostName,
        urlDetails.nPort,
        urlDetails.lpszUserName,
        urlDetails.lpszPassword,
        INTERNET_SERVICE_HTTP,
        0,
        (DWORD_PTR)pContext);

    if (pContext->hConnect == NULL)
    {
        _LogInetError(GetLastError(), L"InternetConnect", pContext);
        return (DWORD)-1;
    }

    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE;
    if (urlDetails.nPort == 443 || urlDetails.nScheme == INTERNET_SCHEME_HTTPS)
    {
        flags |= INTERNET_FLAG_SECURE;
    }

    pContext->hRequest = HttpOpenRequestA(
        pContext->hConnect,
        "GET",
        urlDetails.lpszUrlPath,
        NULL,
        NULL,
        NULL,
        flags,
        (DWORD_PTR)pContext);

    if (pContext->hRequest == NULL)
    {
        _LogInetError(GetLastError(), L"HttpOpenRequest", pContext);
        return (DWORD)-1;
    }

    pContext->State = 5;
    if (HttpSendRequestA(pContext->hRequest, NULL, 0, NULL, 0) ||
        GetLastError() == ERROR_IO_PENDING)
    {
        HTTP_CompleteReadFile(pContext);
        return 0;
    }

    _LogInetError(GetLastError(), L"HttpSendRequest", pContext);
    return (DWORD)-1;
}

DWORD WINAPI HTTP_Post_Proc(LPVOID lpParam)
{
    HTTP_REQ_CONTEXT_WIN32* pContext = (HTTP_REQ_CONTEXT_WIN32*)lpParam;
    HTTP_URL_DETAILS        urlDetails;

    HTTP_CrackUrl(pContext->pFilename, &urlDetails);

    pContext->hConnect = InternetConnectA(
        g_hSession,
        urlDetails.lpszHostName,
        urlDetails.nPort,
        urlDetails.lpszUserName,
        urlDetails.lpszPassword,
        INTERNET_SERVICE_HTTP,
        0,
        (DWORD_PTR)pContext);

    if (pContext->hConnect == NULL)
    {
        _LogInetError(GetLastError(), L"InternetConnect", pContext);
        return (DWORD)-1;
    }

    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE;
    if (urlDetails.nPort == 443 || urlDetails.nScheme == INTERNET_SCHEME_HTTPS)
    {
        flags |= INTERNET_FLAG_SECURE;
    }

    LPCSTR accept[2] = { "*/*", NULL };
    pContext->hRequest = HttpOpenRequestA(
        pContext->hConnect,
        "POST",
        urlDetails.lpszUrlPath,
        NULL,
        NULL,
        accept,
        flags,
        (DWORD_PTR)pContext);

    if (pContext->hRequest == NULL)
    {
        _LogInetError(GetLastError(), L"HttpOpenRequest", pContext);
        return (DWORD)-1;
    }

    pContext->State = 5;

    char szHeader[1024];
    sprintf(szHeader, "Content-Type: application/x-www-form-urlencoded");

    if (HttpSendRequestA(
            pContext->hRequest,
            szHeader,
            (DWORD)strlen(szHeader),
            pContext->pDownloadBuffer,
            (DWORD)pContext->PostLength) ||
        GetLastError() == ERROR_IO_PENDING)
    {
        HTTP_CompleteReadFile(pContext);
        return 0;
    }

    _LogInetError(GetLastError(), L"HttpSendRequest", pContext);
    return (DWORD)-1;
}

DWORD WINAPI HTTP_Request_Proc(LPVOID lpParam)
{
    HTTP_REQ_CONTEXT_FULL* pContext = (HTTP_REQ_CONTEXT_FULL*)lpParam;
    HTTP_URL_DETAILS       urlDetails;

    HTTP_CrackUrl(pContext->pFilename, &urlDetails);

    pContext->hConnect = InternetConnectA(
        g_hSession,
        urlDetails.lpszHostName,
        urlDetails.nPort,
        urlDetails.lpszUserName,
        urlDetails.lpszPassword,
        INTERNET_SERVICE_HTTP,
        0,
        (DWORD_PTR)pContext);

    if (pContext->hConnect == NULL)
    {
        _LogInetError(GetLastError(), L"InternetConnect", pContext);
        return (DWORD)-1;
    }

    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE;
    if (urlDetails.nPort == 443 || urlDetails.nScheme == INTERNET_SCHEME_HTTPS)
    {
        flags |= INTERNET_FLAG_SECURE;
    }

    if (strcmp(pContext->Method, "POST") == 0)
    {
        pContext->State = 6;
    }
    else if (strcmp(pContext->Method, "GET") == 0)
    {
        pContext->State = 5;
    }

    LPCSTR  accept[2] = { "*/*", NULL };
    LPCSTR* pAccept   = (pContext->State != 5) ? accept : NULL;

    pContext->hRequest = HttpOpenRequestA(
        pContext->hConnect,
        pContext->Method,
        urlDetails.lpszUrlPath,
        NULL,
        NULL,
        pAccept,
        flags,
        (DWORD_PTR)pContext);

    if (pContext->hRequest == NULL)
    {
        _LogInetError(GetLastError(), L"HttpOpenRequest", pContext);
        return (DWORD)-1;
    }

    DWORD headersLen = (pContext->Headers != NULL) ? (DWORD)strlen(pContext->Headers) : 0;
    if (HttpSendRequestA(
            pContext->hRequest,
            pContext->Headers,
            headersLen,
            pContext->pDownloadBuffer,
            (DWORD)pContext->PostLength) ||
        GetLastError() == ERROR_IO_PENDING)
    {
        HTTP_CompleteReadFile(pContext);
        return 0;
    }

    _LogInetError(GetLastError(), L"HttpSendRequest", pContext);
    return (DWORD)-1;
}

// ============================================================================
// HTTP request list & thread pool management
// ============================================================================

void RemoveHttpRequest(HTTP_REQ_CONTEXT* pContext)
{
    HTTP_REQ_CONTEXT* pCurr = g_pHttpHead;
    HTTP_REQ_CONTEXT* pPrev = NULL;

    while (pCurr != NULL)
    {
        if (pCurr == pContext)
        {
            if (pPrev != NULL)
            {
                pPrev->pNext = pCurr->pNext;
            }
            else
            {
                g_pHttpHead = pCurr->pNext;
            }
            delete pCurr;
            return;
        }
        pPrev = pCurr;
        pCurr = pCurr->pNext;
    }
}

bool AddHttpThread(HTTP_REQ_CONTEXT_WIN32* pContext, LPTHREAD_START_ROUTINE pThreadProc)
{
    if (g_numActiveHttpThreads >= MAX_HTTP_THREADS)
    {
        return false;
    }

    HANDLE hThread = CreateThread(NULL, 0, pThreadProc, pContext, 0, NULL);
    if (hThread != NULL)
    {
        g_aHttpThreadContexts[g_numActiveHttpThreads].hHttpThread  = hThread;
        g_aHttpThreadContexts[g_numActiveHttpThreads].pHttpContext = pContext;
        ++g_numActiveHttpThreads;
    }
    else
    {
        LogInetError(GetLastError(), L"Create Http Thread");
        RemoveHttpRequest(pContext);
    }
    return true;
}

void RemoveHttpThread(int slotIndex)
{
    --g_numActiveHttpThreads;
    g_aHttpThreadContexts[slotIndex] = g_aHttpThreadContexts[g_numActiveHttpThreads];
}

void LoadSave::HTTP_Get(
    const char*   _pFilename,
    int           _type,
    PFUNC_async   _async,
    PFUNC_cleanup _cleanup,
    void*         _pV)
{
    (void)_type;
    if (g_hSession == NULL)
    {
        HTTP_InitInternetSession();
        if (g_hSession == NULL)
        {
            return;
        }
    }

    HTTP_REQ_CONTEXT_WIN32* pContext = new HTTP_REQ_CONTEXT_WIN32(
        _pFilename,
        HTTP_DEFAULT_BUFFER_SIZE,
        _async,
        _cleanup,
        _pV);

    if (!AddHttpThread(pContext, HTTP_Get_Proc))
    {
        pContext->State = HTTP_STATE_QUEUED_GET;
    }
}

void LoadSave::HTTP_Post(
    const char*   _pFilename,
    const char*   _pPost,
    PFUNC_async   _async,
    PFUNC_cleanup _cleanup,
    void*         _pV)
{
    if (g_hSession == NULL)
    {
        HTTP_InitInternetSession();
        if (g_hSession == NULL)
        {
            return;
        }
    }

    HTTP_REQ_CONTEXT_WIN32* pContext = new HTTP_REQ_CONTEXT_WIN32(
        _pFilename,
        HTTP_DEFAULT_BUFFER_SIZE,
        _async,
        _cleanup,
        _pV,
        _pPost,
        -1);

    if (!AddHttpThread(pContext, HTTP_Post_Proc))
    {
        pContext->State = HTTP_STATE_QUEUED_POST;
    }
}

void LoadSave::HTTP_Request(
    const char*   _url,
    const char*   _method,
    const char*   _headers,
    const char*   _pBody,
    PFUNC_async   _async,
    PFUNC_cleanup _cleanup,
    void*         _pV,
    int           _contentLength)
{
    if (g_hSession == NULL)
    {
        HTTP_InitInternetSession();
        if (g_hSession == NULL)
        {
            return;
        }
    }

    HTTP_REQ_CONTEXT_FULL* pContext = new HTTP_REQ_CONTEXT_FULL(
        _url,
        _method,
        _headers,
        HTTP_DEFAULT_BUFFER_SIZE,
        _async,
        _cleanup,
        _pV,
        _pBody,
        _contentLength);

    if (!AddHttpThread(pContext, HTTP_Request_Proc))
    {
        pContext->State = HTTP_STATE_QUEUED_REQUEST;
    }
}

void KickQueuedRequests()
{
    HTTP_REQ_CONTEXT* pQueued = NULL;
    for (HTTP_REQ_CONTEXT* pCurr = g_pHttpHead; pCurr != NULL; pCurr = pCurr->pNext)
    {
        if (pCurr->fInUse &&
            (pCurr->State == HTTP_STATE_QUEUED_POST ||
             pCurr->State == HTTP_STATE_QUEUED_GET ||
             pCurr->State == HTTP_STATE_QUEUED_REQUEST))
        {
            pQueued = pCurr;
        }
    }

    if (pQueued != NULL)
    {
        LPTHREAD_START_ROUTINE pProc = HTTP_Get_Proc;
        if (pQueued->State == HTTP_STATE_QUEUED_POST)
        {
            pProc = HTTP_Post_Proc;
        }
        else if (pQueued->State == HTTP_STATE_QUEUED_REQUEST)
        {
            pProc = HTTP_Request_Proc;
        }

        pQueued->State = HTTP_STATE_IN_PROGRESS;
        if (!AddHttpThread((HTTP_REQ_CONTEXT_WIN32*)pQueued, pProc))
        {
            LogInetError(GetLastError(), L"Create Http Thread");
            RemoveHttpRequest(g_pCurrHttpContext);
        }
    }
}

void ProcessHttpRequests()
{
    for (int i = 0; i < g_numActiveHttpThreads; ++i)
    {
        DWORD dwRes = 0;
        if (GetExitCodeThread(g_aHttpThreadContexts[i].hHttpThread, &dwRes) && dwRes != STILL_ACTIVE)
        {
            HTTP_REQ_CONTEXT_WIN32* pCtx = g_aHttpThreadContexts[i].pHttpContext;
            if (pCtx->pErrorMessage != NULL && g_fHttpOutput)
            {
                dbg_csol.Output("HttpError:%s\n", pCtx->pErrorMessage);
            }

            pCtx->State = HTTP_STATE_COMPLETE;
            CloseHandle(g_aHttpThreadContexts[i].hHttpThread);
            RemoveHttpThread(i);

            if (g_numActiveHttpThreads >= MAX_HTTP_THREADS - 1)
            {
                KickQueuedRequests();
            }
        }
    }
}

void CALLBACK CallBack(
    HINTERNET hInternet,
    DWORD_PTR dwContext,
    DWORD     dwInternetStatus,
    LPVOID    lpvStatusInformation,
    DWORD     dwStatusInformationLength)
{
    (void)hInternet;
    (void)dwStatusInformationLength;

    ++g_CallbackCount;
    HTTP_REQ_CONTEXT_WIN32* pContext = (HTTP_REQ_CONTEXT_WIN32*)dwContext;

    switch (dwInternetStatus)
    {
        case INTERNET_STATUS_REQUEST_COMPLETE:
            ProcessRequest(pContext, ((LPINTERNET_ASYNC_RESULT)lpvStatusInformation)->dwError);
            break;

        case INTERNET_STATUS_RESPONSE_RECEIVED:
            pContext->dwResponseBytes = *(DWORD*)lpvStatusInformation;
            break;

        case INTERNET_STATUS_CONNECTION_CLOSED:
            pContext->State = HTTP_STATE_COMPLETE;
            break;

        default:
            break;
    }

    --g_CallbackCount;
}
