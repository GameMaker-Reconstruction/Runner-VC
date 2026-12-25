#ifndef __LOADSAVE_H__
#define __LOADSAVE_H__

// ============================================================================
// Files/IO/LoadSave.h
// File I/O abstraction (bundle/save file access, buffered YYFILE streams,
// filename whitelists) and asynchronous HTTP / event request contexts.
// ============================================================================

#include <stddef.h>
#include <stdio.h>
#include "Platform/common.h"
#include "Platform/mutex.h"

// Forward declarations
class Buffer_Standard;
class IniFile;

// ============================================================================
// Buffered file handle (_YYFILE, Files/IO/LoadSave.h:41, sizeof == 16)
// ============================================================================
struct _YYFILE
{
    Buffer_Standard* pBuff;
    bool             isText;
    char*            pName;
    bool             writeBack;
};

typedef _YYFILE* HYYFILE;

// ============================================================================
// Sandboxed filesystem whitelist entry (Files/IO/LoadSave.h:54, sizeof == 12)
// ============================================================================
struct YYWhitelistFilename
{
    YYWhitelistFilename* pNext;
    char*                pFilename;
    bool                 isDir;
};

// ============================================================================
// Asynchronous request context types & callbacks (Files/IO/LoadSave.h:67-80)
// ============================================================================
enum eAsyncContextType
{
    eACT_Http      = 0,
    eACT_Dialog    = 1,
    eACT_AsyncLoad = 2,
    eACT_AsyncSave = 3,
};

// HTTP_REQ_CONTEXT::State constants observed in Linux/LoadSave.cpp and Run_Handle_Others.cpp
static const int HTTP_STATE_IN_PROGRESS = 1;
static const int HTTP_STATE_DOWNLOADING = 3;
static const int HTTP_STATE_COMPLETE    = 7;
static const int HTTP_STATE_QUEUED_POST = 8;
static const int HTTP_STATE_QUEUED_GET  = 9;

struct HTTP_REQ_CONTEXT;

typedef int  (*PFUNC_async)(HTTP_REQ_CONTEXT* _pContext, void* _pPayload, int* _pMap);
typedef void (*PFUNC_cleanup)(HTTP_REQ_CONTEXT* _pContext);
typedef void (*PFUNC_process)(HTTP_REQ_CONTEXT* _pContext);

// ============================================================================
// Base asynchronous HTTP / event context (Files/IO/LoadSave.h:83, sizeof == 68)
// ============================================================================
struct HTTP_REQ_CONTEXT
{
    // vptr$HTTP_REQ_CONTEXT
    HTTP_REQ_CONTEXT* pNext;
    bool              fInUse;
    int               State;
    PFUNC_async       pFunc;
    PFUNC_cleanup     pCleanup;
    PFUNC_process     pProcess;
    void*             pPayload;
    const char*       pFilename;
    int               ID;
    int               httpStatus;
    int               ResponseHeadersMap;
    eAsyncContextType typeContext;
    void*             pDownloadBuffer;
    int               nDownloadBufferSize;
    int               nDownloadOffset;
    int               contentLength;

    HTTP_REQ_CONTEXT(const char* _pFilename, int _bufferLen, PFUNC_async _async, PFUNC_cleanup _cleanup, void* _pV, bool _addatend = false);
    virtual ~HTTP_REQ_CONTEXT();

    void SetResponseHeaders(char* _headers);
};

// ============================================================================
// Platform LoadSave facade (Files/IO/LoadSave.h:128, sizeof == 1)
// ============================================================================
class LoadSave
{
public:
    static char*   _ReadFile(const char* _pszFileName, int* _fileSize);
    static bool    _WriteFile(const char* _pszFileName, const char* _pFileBuffer, int _FileSize);
    static bool    _FileExists(char* _pFilename);
    static int     _GetSize(const char* _pFilename);
    static void    _GetBundleFileName(char* _name, int _size, const char* _pszFileName);
    static void    _GetSaveFileName(char* _name, int _size, const char* _pszFileName);

    static int     _ExpandCompressedFile(const char* _pFilename, const char* _pDest, char* _pMem, int _memSize, int _flags);

    static bool    WriteFile(const char* _pszFileName, const char* _pFileBuffer, int _FileSize);
    static char*   ReadSaveFile(const char* _pszFileName, int* _fileSize);
    static char*   ReadBundleFile(const char* _pszFileName, int* _fileSize);
    static void    SaveData(const char* _pData, int _size);
    static char*   LoadData(int* _pSize);
    static void    SetUp(IniFile* _pIni);
    static bool    BundleFileExists(const char* _pszFileName);
    static int     GetBundleFileSize(const char* _pszFileName);
    static bool    SaveFileExists(const char* _pszFileName);
    static int     GetSaveFileSize(const char* _pszFileName);
    static int     RemoveSaveFile(const char* _pszFileName);
    static bool    SaveDirectoryExists(char* _pszDirName);
    static bool    IsSaveDirectory(char* _pszDirName);

    static void    HTTP_Get(const char* _pFilename, int _type, PFUNC_async _async, PFUNC_cleanup _cleanup, void* _pV);
    static void    HTTP_Post(const char* _pFilename, const char* _pPost, PFUNC_async _async, PFUNC_cleanup _cleanup, void* _pV);
    static void    HTTP_Request(const char* _url, const char* _method, const char* _headers, const char* _pBody, PFUNC_async _async, PFUNC_cleanup _cleanup, void* _pV, int _contentLen = -1);

    static HYYFILE fopen(const char* _pName, const char* _pType);
    static void    fclose(HYYFILE _hF);
    static int     ftell(HYYFILE _hF);
    static int     fseek(HYYFILE _hF, long int _offset, int _origin);
    static int     yyfeof(HYYFILE _hF);
    static int     yyfeoln(HYYFILE _hF);
    static char    fgetc(HYYFILE _hF);
    static int     freadreal(HYYFILE _hF, double* pVal);
    static size_t  fread(const void* _ptr, size_t _size, size_t _count, HYYFILE _hF);

    static int     fputs(HYYFILE _hF, const char* _string);
    static int     fwrite(const void* buffer, size_t size, size_t count, HYYFILE _hF);
};

// ============================================================================
// Globals owned by Files/IO/LoadSaveFOpen.cpp
// ============================================================================
extern YYWhitelistFilename* g_pLoadWhitelist;
extern YYWhitelistFilename* g_pSaveWhitelist;
extern int                  g_HTTP_ID;
extern HTTP_REQ_CONTEXT*    g_pHttpHead;
extern Mutex*               g_pHTTPMutex;

// ============================================================================
// RAII lock guard for the global HTTP mutex (Files/IO/LoadSave.h:184, sizeof == 1)
// ============================================================================
struct HTTP_AutoMutex
{
    HTTP_AutoMutex()
    {
        if (g_pHTTPMutex == NULL)
        {
            g_pHTTPMutex = new Mutex("HttpMutex");
        }
        g_pHTTPMutex->Lock();
    }

    ~HTTP_AutoMutex()
    {
        g_pHTTPMutex->Unlock();
    }
};

// ============================================================================
// Free functions owned by LoadSaveFOpen.cpp and Linux/LoadSave.cpp
// ============================================================================
void CreateCompletedHTTPRequest(void* callbackfn, void* data);
int  PB_DSMap(HTTP_REQ_CONTEXT* pContext, void* _p, int* pMap);
void PB_DSMapCleanup(HTTP_REQ_CONTEXT* pContext);
void CreateAsynEventWithDSMap(int dsmapindex, int event_index);
void CreateAsynEventWithDSMapAndBuffer(int dsmapindex, int buffer, int event_index);

bool IsFilenameInWhiteList(YYWhitelistFilename* _pWhitelist, const char* _pszFilename);
bool IsDirectoryInWhitelist(YYWhitelistFilename* _pWhitelist, const char* _pszDirectory);
void AddToWhiteList(YYWhitelistFilename** _ppWhitelist, const char* _pszFilename, bool _bIsDir);

void FinalizeCurl();
void ProcessHttpRequests();
void appendLowerCase(char* pDest, const char* pSrc);
void httpResult(const char* _pResult, int _httpStatus, int _id);
#if defined(_WIN32)
FILE* YYFOPEN(const char* _pFilename, const char* _mode);
#endif

#endif // __LOADSAVE_H__
