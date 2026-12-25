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
    /* +0x0000 */ Buffer_Standard* pBuff;
    /* +0x0004 */ bool             isText;
    /* +0x0008 */ char*            pName;
    /* +0x000c */ bool             writeBack;
};

YY_LAYOUT_ASSERT(sizeof(_YYFILE) == 16,               "_YYFILE size mismatch");
YY_LAYOUT_ASSERT(offsetof(_YYFILE, pBuff) == 0,       "_YYFILE::pBuff offset mismatch");
YY_LAYOUT_ASSERT(offsetof(_YYFILE, isText) == 4,      "_YYFILE::isText offset mismatch");
YY_LAYOUT_ASSERT(offsetof(_YYFILE, pName) == 8,       "_YYFILE::pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(_YYFILE, writeBack) == 12,  "_YYFILE::writeBack offset mismatch");

typedef _YYFILE* HYYFILE;

// ============================================================================
// Sandboxed filesystem whitelist entry (Files/IO/LoadSave.h:54, sizeof == 12)
// ============================================================================
struct YYWhitelistFilename
{
    /* +0x0000 */ YYWhitelistFilename* pNext;
    /* +0x0004 */ char*                pFilename;
    /* +0x0008 */ bool                 isDir;
};

YY_LAYOUT_ASSERT(sizeof(YYWhitelistFilename) == 12,              "YYWhitelistFilename size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYWhitelistFilename, pNext) == 0,      "YYWhitelistFilename::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYWhitelistFilename, pFilename) == 4,  "YYWhitelistFilename::pFilename offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYWhitelistFilename, isDir) == 8,      "YYWhitelistFilename::isDir offset mismatch");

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

YY_LAYOUT_ASSERT(sizeof(eAsyncContextType) == 4, "eAsyncContextType size mismatch");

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
    /* +0x0000 */ // vptr$HTTP_REQ_CONTEXT
    /* +0x0004 */ HTTP_REQ_CONTEXT* pNext;
    /* +0x0008 */ bool              fInUse;
    /* +0x000c */ int               State;
    /* +0x0010 */ PFUNC_async       pFunc;
    /* +0x0014 */ PFUNC_cleanup     pCleanup;
    /* +0x0018 */ PFUNC_process     pProcess;
    /* +0x001c */ void*             pPayload;
    /* +0x0020 */ const char*       pFilename;
    /* +0x0024 */ int               ID;
    /* +0x0028 */ int               httpStatus;
    /* +0x002c */ int               ResponseHeadersMap;
    /* +0x0030 */ eAsyncContextType typeContext;
    /* +0x0034 */ void*             pDownloadBuffer;
    /* +0x0038 */ int               nDownloadBufferSize;
    /* +0x003c */ int               nDownloadOffset;
    /* +0x0040 */ int               contentLength;

    HTTP_REQ_CONTEXT(const char* _pFilename, int _bufferLen, PFUNC_async _async, PFUNC_cleanup _cleanup, void* _pV, bool _addatend = false);
    virtual ~HTTP_REQ_CONTEXT();

    void SetResponseHeaders(char* _headers);
};

YY_LAYOUT_ASSERT(sizeof(HTTP_REQ_CONTEXT) == 68,                           "HTTP_REQ_CONTEXT size mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, pNext) == 4,                   "HTTP_REQ_CONTEXT::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, fInUse) == 8,                  "HTTP_REQ_CONTEXT::fInUse offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, State) == 12,                  "HTTP_REQ_CONTEXT::State offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, pFunc) == 16,                  "HTTP_REQ_CONTEXT::pFunc offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, pCleanup) == 20,               "HTTP_REQ_CONTEXT::pCleanup offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, pProcess) == 24,               "HTTP_REQ_CONTEXT::pProcess offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, pPayload) == 28,               "HTTP_REQ_CONTEXT::pPayload offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, pFilename) == 32,              "HTTP_REQ_CONTEXT::pFilename offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, ID) == 36,                     "HTTP_REQ_CONTEXT::ID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, httpStatus) == 40,             "HTTP_REQ_CONTEXT::httpStatus offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, ResponseHeadersMap) == 44,     "HTTP_REQ_CONTEXT::ResponseHeadersMap offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, typeContext) == 48,            "HTTP_REQ_CONTEXT::typeContext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, pDownloadBuffer) == 52,        "HTTP_REQ_CONTEXT::pDownloadBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, nDownloadBufferSize) == 56,    "HTTP_REQ_CONTEXT::nDownloadBufferSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, nDownloadOffset) == 60,        "HTTP_REQ_CONTEXT::nDownloadOffset offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT, contentLength) == 64,          "HTTP_REQ_CONTEXT::contentLength offset mismatch");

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

YY_LAYOUT_ASSERT(sizeof(LoadSave) == 1, "LoadSave size mismatch");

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

YY_LAYOUT_ASSERT(sizeof(HTTP_AutoMutex) == 1, "HTTP_AutoMutex size mismatch");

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
