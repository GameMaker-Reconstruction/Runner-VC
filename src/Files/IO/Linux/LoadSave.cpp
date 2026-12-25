// ============================================================================
// Files/IO/Linux/LoadSave.cpp
// Linux POSIX filesystem implementation of LoadSave and libcurl-based
// asynchronous HTTP request queue.
// ============================================================================

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <curl/curl.h>
#include <curl/multi.h>


#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/LoadSave.h"
#include "Files/IO/IO_Main.h"

// External dependencies owned by later layers
extern char*       g_pWorkingDirectory;
extern const char* GetFilePrePend();
extern const char* GetSavePrePend();
extern void        EnsureDirectoryIsCreated(const char* _filename);

extern "C" {
yywchar utf8_extract_char(const char** _ppStr);
void    utf8_add_char(char** str, yywchar i);
}

// ============================================================================
// Linux libcurl HTTP context (Files/IO/Linux/LoadSave.cpp:41, sizeof == 88)
// ============================================================================

static const int HTTP_DEFAULT_BUFFER_SIZE = 0x20000; // 128 KiB

struct HTTP_REQ_CONTEXT_LINUX : public HTTP_REQ_CONTEXT
{
    /* +0x0044 */ String      Method;
    /* +0x0048 */ String      ResponseHeaders;
    /* +0x004c */ curl_slist* header_slist;
    /* +0x0050 */ int         PostLength;
    /* +0x0054 */ void*       pCurlEasy;

    HTTP_REQ_CONTEXT_LINUX(
        const char*   pFilename,
        const char*   pMethod,
        const char*   pHeaders,
        int           _bufferLen,
        PFUNC_async   _async,
        PFUNC_cleanup _cleanup,
        void*         _pV,
        const char*   _pPost = NULL)
        : HTTP_REQ_CONTEXT(pFilename, _bufferLen, _async, _cleanup, _pV, false)
    {
        Method          = NULL;
        ResponseHeaders = NULL;
        Method          = YYStrDup(pMethod);
        pCurlEasy       = NULL;
        header_slist    = NULL;

        BuildHttpHeadersList(pHeaders);

        PostLength = 0;
        if (_pPost != NULL)
        {
            PostLength = (int)strlen(_pPost);
            strncpy((char*)pDownloadBuffer, _pPost, (size_t)HTTP_DEFAULT_BUFFER_SIZE);
        }
    }

    virtual ~HTTP_REQ_CONTEXT_LINUX()
    {
        if (Method != NULL)
        {
            MemoryManager::Free(Method);
            Method = NULL;
        }
        if (ResponseHeaders != NULL)
        {
            MemoryManager::Free(ResponseHeaders);
            ResponseHeaders = NULL;
        }
        if (header_slist != NULL)
        {
            curl_slist_free_all(header_slist);
        }
    }

    void BuildHttpHeadersList(const char* _pHeaders)
    {
        if (_pHeaders != NULL)
        {
            for (char* pTok = strtok((char*)_pHeaders, "\r\n"); pTok != NULL; pTok = strtok(NULL, "\r\n"))
            {
                header_slist = curl_slist_append(header_slist, pTok);
            }
        }
    }
};

YY_LAYOUT_ASSERT(sizeof(HTTP_REQ_CONTEXT_LINUX) == 88,                       "HTTP_REQ_CONTEXT_LINUX size mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_LINUX, Method) == 68,             "HTTP_REQ_CONTEXT_LINUX::Method offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_LINUX, ResponseHeaders) == 72,    "HTTP_REQ_CONTEXT_LINUX::ResponseHeaders offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_LINUX, header_slist) == 76,       "HTTP_REQ_CONTEXT_LINUX::header_slist offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_LINUX, PostLength) == 80,         "HTTP_REQ_CONTEXT_LINUX::PostLength offset mismatch");
YY_LAYOUT_ASSERT(offsetof(HTTP_REQ_CONTEXT_LINUX, pCurlEasy) == 84,          "HTTP_REQ_CONTEXT_LINUX::pCurlEasy offset mismatch");

// ============================================================================
// Globals (Files/IO/Linux/LoadSave.cpp:30-31, 100)
// ============================================================================

bool                    g_bCurlInit        = false;
void*                   gpCurlMulti        = NULL;
HTTP_REQ_CONTEXT_LINUX* g_pCurrHttpContext = NULL;

// ============================================================================
// libcurl callbacks & session lifecycle helpers
// ============================================================================

static size_t WriteMemoryCallback(void* contents, size_t size, size_t nmemb, void* userp)
{
    size_t realsize = size * nmemb;
    HTTP_REQ_CONTEXT* pContext = (HTTP_REQ_CONTEXT*)userp;

    int required = pContext->nDownloadOffset + (int)realsize;
    if (required >= pContext->nDownloadBufferSize)
    {
        int oldOffset = pContext->nDownloadOffset;
        int newSize   = required + HTTP_DEFAULT_BUFFER_SIZE;
        if (g_fHttpOutput)
        {
            dbg_csol.Output("Growing http buffer to %d bytes\n", newSize);
        }

        char* pNewBuf = (char*)MemoryManager::Alloc((size_t)newSize, __FILE__, __LINE__, true);
        memcpy(pNewBuf, pContext->pDownloadBuffer, (size_t)oldOffset);
        MemoryManager::Free(pContext->pDownloadBuffer);
        pContext->pDownloadBuffer     = pNewBuf;
        pContext->nDownloadBufferSize = newSize;
    }

    memcpy((char*)pContext->pDownloadBuffer + pContext->nDownloadOffset, contents, realsize);
    pContext->nDownloadOffset += (int)realsize;
    return realsize;
}

static size_t WriteHeaderCallback(void* ptr, size_t size, size_t nmemb, void* userp)
{
    HTTP_REQ_CONTEXT_LINUX* pContext = (HTTP_REQ_CONTEXT_LINUX*)userp;
    size_t realsize = size * nmemb;
    size_t currLen  = 0;
    if (pContext->ResponseHeaders != NULL)
    {
        currLen = strlen(pContext->ResponseHeaders);
    }

    char* pBuf = (char*)MemoryManager::ReAlloc((void*)pContext->ResponseHeaders, currLen + realsize + 1);
    pContext->ResponseHeaders = pBuf;
    memcpy(pBuf + currLen, ptr, realsize);
    pBuf[currLen + realsize] = '\0';
    return realsize;
}

static void CloseCurlSession()
{
    dbg_csol.Output("done 1\n");
    if (gpCurlMulti != NULL)
    {
        if (g_pCurrHttpContext != NULL)
        {
            curl_multi_remove_handle(gpCurlMulti, g_pCurrHttpContext->pCurlEasy);
            curl_easy_cleanup(g_pCurrHttpContext->pCurlEasy);
            g_pCurrHttpContext->pCurlEasy = NULL;
            g_pCurrHttpContext            = NULL;
        }
        curl_multi_cleanup(gpCurlMulti);
        gpCurlMulti = NULL;
    }
}

void FinalizeCurl()
{
    if (g_bCurlInit)
    {
        CloseCurlSession();
        curl_global_cleanup();
        g_bCurlInit = false;
    }
}

static void StartHttpRequest(HTTP_REQ_CONTEXT_LINUX* _pContext)
{
    if (!g_bCurlInit)
    {
        curl_global_init(CURL_GLOBAL_ALL);
        g_bCurlInit = true;
    }

    if (gpCurlMulti == NULL)
    {
        gpCurlMulti = curl_multi_init();
    }

    if (gpCurlMulti != NULL)
    {
        CURL* pEasy = curl_easy_init();
        _pContext->pCurlEasy = pEasy;

        curl_easy_setopt(pEasy, CURLOPT_URL, _pContext->pFilename);
        curl_easy_setopt(pEasy, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
        curl_easy_setopt(pEasy, CURLOPT_WRITEDATA, _pContext);
        curl_easy_setopt(pEasy, CURLOPT_HEADERFUNCTION, WriteHeaderCallback);
        curl_easy_setopt(pEasy, CURLOPT_WRITEHEADER, _pContext);
        curl_easy_setopt(pEasy, CURLOPT_USERAGENT, "libcurl-agent/1.0");

        if (_pContext->PostLength > 0)
        {
            void* pPostBuf = _pContext->pDownloadBuffer;
            curl_easy_setopt(pEasy, CURLOPT_POSTFIELDSIZE, _pContext->PostLength);
            curl_easy_setopt(pEasy, CURLOPT_COPYPOSTFIELDS, pPostBuf);
        }

        if (_pContext->Method != NULL)
        {
            curl_easy_setopt(pEasy, CURLOPT_CUSTOMREQUEST, _pContext->Method);
        }
        else
        {
            curl_easy_setopt(pEasy, CURLOPT_CUSTOMREQUEST, "GET");
        }

        if (_pContext->header_slist != NULL)
        {
            curl_easy_setopt(pEasy, CURLOPT_HTTPHEADER, _pContext->header_slist);
        }

        curl_multi_add_handle(gpCurlMulti, pEasy);
        _pContext->State   = HTTP_STATE_IN_PROGRESS;
        g_pCurrHttpContext = _pContext;
    }
    else
    {
        if (g_fHttpOutput)
        {
            dbg_csol.Output("Error starting http request\n");
        }
        _pContext->State      = HTTP_STATE_COMPLETE;
        _pContext->httpStatus = 0;
        CloseCurlSession();
    }
}

static void QueueHttpRequest(HTTP_REQ_CONTEXT_LINUX* _pContext)
{
    if (g_pCurrHttpContext != NULL)
    {
        if (_pContext->PostLength <= 0)
        {
            _pContext->State = HTTP_STATE_QUEUED_GET;
        }
        else
        {
            _pContext->State = HTTP_STATE_QUEUED_POST;
        }
    }
    else
    {
        StartHttpRequest(_pContext);
    }
}

void ProcessHttpRequests()
{
    if (g_pCurrHttpContext == NULL)
    {
        return;
    }

    int stillRunning = 0;
    curl_multi_perform(gpCurlMulti, &stillRunning);
    if (stillRunning <= 0)
    {
        int httpCode = 0;
        curl_easy_getinfo(g_pCurrHttpContext->pCurlEasy, CURLINFO_RESPONSE_CODE, &httpCode);
        g_pCurrHttpContext->State      = HTTP_STATE_COMPLETE;
        g_pCurrHttpContext->httpStatus = httpCode;
        g_pCurrHttpContext->SetResponseHeaders((char*)g_pCurrHttpContext->ResponseHeaders);

        curl_multi_remove_handle(gpCurlMulti, g_pCurrHttpContext->pCurlEasy);
        curl_easy_cleanup(g_pCurrHttpContext->pCurlEasy);
        g_pCurrHttpContext->pCurlEasy = NULL;

        // Scan to the oldest queued request in the singly-linked list (FIFO)
        HTTP_REQ_CONTEXT_LINUX* pNextReq = NULL;
        for (HTTP_REQ_CONTEXT* pCurr = g_pHttpHead; pCurr != NULL; pCurr = pCurr->pNext)
        {
            if (pCurr->fInUse &&
                ((pCurr->State == HTTP_STATE_QUEUED_POST) || (pCurr->State == HTTP_STATE_QUEUED_GET)))
            {
                pNextReq = (HTTP_REQ_CONTEXT_LINUX*)pCurr;
            }
        }

        if (pNextReq != NULL)
        {
            StartHttpRequest(pNextReq);
        }
        else
        {
            CloseCurlSession();
        }
    }
}

// ============================================================================
// LoadSave Linux filesystem & HTTP methods
// ============================================================================

bool LoadSave::WriteFile(const char* _pszFileName, const char* _pFileBuffer, int _FileSize)
{
    char filename[2048];
    _GetSaveFileName(filename, (int)sizeof(filename), _pszFileName);
    EnsureDirectoryIsCreated(filename);

    FILE* pFile = ::fopen(filename, "wb");
    if (pFile != NULL)
    {
        size_t remaining = (size_t)_FileSize;
        while (remaining != 0)
        {
            size_t written = ::fwrite(_pFileBuffer, 1, remaining, pFile);
            if (written == 0)
            {
                break;
            }
            _pFileBuffer += written;
            remaining    -= written;
        }
        ::fclose(pFile);
        return true;
    }
    return false;
}

char* LoadSave::ReadSaveFile(const char* _pszFileName, int* _fileSize)
{
    char filename[2048];
    _GetSaveFileName(filename, (int)sizeof(filename), _pszFileName);
    return _ReadFile(filename, _fileSize);
}

char* LoadSave::_ReadFile(const char* _pszFileName, int* _fileSize)
{
    FILE* pFile = ::fopen(_pszFileName, "rb");
    if (pFile == NULL)
    {
        return NULL;
    }

    setvbuf(pFile, NULL, _IOFBF, 0x8000);
    ::fseek(pFile, 0, SEEK_END);
    int fileSize = (int)::ftell(pFile);
    if (_fileSize != NULL)
    {
        *_fileSize = fileSize;
    }
    ::fseek(pFile, 0, SEEK_SET);

    size_t allocSize = (fileSize != 0) ? (size_t)fileSize : 1;
    char* pBuffer = (char*)MemoryManager::Alloc(allocSize, __FILE__, __LINE__, true);

    size_t remaining = (size_t)fileSize;
    char*  pDst      = pBuffer;
    while (remaining != 0)
    {
        size_t nRead = ::fread(pDst, 1, remaining, pFile);
        if (nRead != remaining)
        {
            printf("read underflow detected");
        }
        if (nRead == 0)
        {
            break;
        }
        pDst      += nRead;
        remaining -= nRead;
    }

    ::fclose(pFile);
    return pBuffer;
}

char* LoadSave::ReadBundleFile(const char* _pszFileName, int* _fileSize)
{
    char filename[2048];
    _GetBundleFileName(filename, (int)sizeof(filename), _pszFileName);
    return _ReadFile(filename, _fileSize);
}

void LoadSave::SaveData(const char* _pData, int _size)
{
    (void)_pData;
    (void)_size;
}

char* LoadSave::LoadData(int* _pSize)
{
    (void)_pSize;
    return NULL;
}

void LoadSave::SetUp(IniFile* _pIni)
{
    (void)_pIni;
}

bool LoadSave::_FileExists(char* _pFilename)
{
    struct stat64 stat_buf;
    return stat64(_pFilename, &stat_buf) == 0;
}

bool LoadSave::BundleFileExists(const char* _pszFileName)
{
    char filename[2048];
    _GetBundleFileName(filename, (int)sizeof(filename), _pszFileName);
    return _FileExists(filename);
}

bool LoadSave::SaveFileExists(const char* _pszFileName)
{
    char filename[2048];
    _GetSaveFileName(filename, (int)sizeof(filename), _pszFileName);
    return _FileExists(filename);
}

int LoadSave::_GetSize(const char* _pFilename)
{
    FILE* pFile = ::fopen(_pFilename, "rb");
    if (pFile == NULL)
    {
        return -1;
    }
    ::fseek(pFile, 0, SEEK_END);
    int fileSize = (int)::ftell(pFile);
    ::fclose(pFile);
    return fileSize;
}

int LoadSave::GetBundleFileSize(const char* _pszFileName)
{
    // Note: Faithful to original Linux binary (0x006879b0), which calls
    // _FileExists (stat == 0) rather than _GetSize.
    char filename[2048];
    _GetBundleFileName(filename, (int)sizeof(filename), _pszFileName);
    return _FileExists(filename) ? 1 : 0;
}

int LoadSave::GetSaveFileSize(const char* _pszFileName)
{
    // Note: Faithful to original Linux binary (0x00687a00), which calls
    // _FileExists (stat == 0) rather than _GetSize.
    char filename[2048];
    _GetSaveFileName(filename, (int)sizeof(filename), _pszFileName);
    return _FileExists(filename) ? 1 : 0;
}

void appendLowerCase(char* pDest, const char* pSrc)
{
    char* pOut = pDest + strlen(pDest);
    while (*pSrc != '\0')
    {
        yywchar ch = utf8_extract_char(&pSrc);
        ch = (yywchar)tolower((int)ch);
        utf8_add_char(&pOut, ch);
    }
    *pOut = '\0';
}

void LoadSave::_GetBundleFileName(char* _name, int _size, const char* _pszFileName)
{
    (void)_size;
    if (_pszFileName == NULL)
    {
        _name[0] = '\0';
        return;
    }

    size_t workLen = strlen(g_pWorkingDirectory);
    int    cmp     = strncmp(_pszFileName, g_pWorkingDirectory, workLen);
    strcpy(_name, GetFilePrePend());

    if (cmp == 0)
    {
        appendLowerCase(_name, _pszFileName + strlen(g_pWorkingDirectory));
    }
    else
    {
        appendLowerCase(_name, _pszFileName);
    }

    const char* pIter = _name;
    while (*pIter != '\0')
    {
        char* pCurr = (char*)pIter;
        if (utf8_extract_char(&pIter) == '\\')
        {
            *pCurr = '/';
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

    const char* pSavePrePend = GetSavePrePend();
    size_t      workLen      = strlen(g_pWorkingDirectory);

    if (strncmp(_pszFileName, g_pWorkingDirectory, workLen) == 0)
    {
        strcpy(_name, GetSavePrePend());
        appendLowerCase(_name, _pszFileName + strlen(g_pWorkingDirectory));
    }
    else if (strncmp(_pszFileName, pSavePrePend, strlen(pSavePrePend)) == 0)
    {
        strcpy(_name, GetSavePrePend());
        appendLowerCase(_name, _pszFileName + strlen(pSavePrePend));
    }
    else if (IsFilenameInWhiteList(g_pSaveWhitelist, _pszFileName))
    {
        strcpy(_name, _pszFileName);
    }
    else
    {
        strcpy(_name, GetSavePrePend());
        appendLowerCase(_name, _pszFileName);
    }

    const char* pIter = _name;
    while (*pIter != '\0')
    {
        char* pCurr = (char*)pIter;
        if (utf8_extract_char(&pIter) == '\\')
        {
            *pCurr = '/';
        }
    }
}

void LoadSave::HTTP_Get(
    const char*   _pFilename,
    int           _type,
    PFUNC_async   _async,
    PFUNC_cleanup _cleanup,
    void*         _pV)
{
    (void)_type;
    HTTP_REQ_CONTEXT_LINUX* pContext = new HTTP_REQ_CONTEXT_LINUX(
        _pFilename,
        "GET",
        NULL,
        HTTP_DEFAULT_BUFFER_SIZE,
        _async,
        _cleanup,
        _pV,
        NULL);
    QueueHttpRequest(pContext);
}

void LoadSave::HTTP_Post(
    const char*   _pFilename,
    const char*   _pPost,
    PFUNC_async   _async,
    PFUNC_cleanup _cleanup,
    void*         _pV)
{
    HTTP_REQ_CONTEXT_LINUX* pContext = new HTTP_REQ_CONTEXT_LINUX(
        _pFilename,
        "POST",
        NULL,
        HTTP_DEFAULT_BUFFER_SIZE,
        _async,
        _cleanup,
        _pV,
        _pPost);
    QueueHttpRequest(pContext);
}

void LoadSave::HTTP_Request(
    const char*   _url,
    const char*   _method,
    const char*   _headers,
    const char*   _pBody,
    PFUNC_async   _async,
    PFUNC_cleanup _cleanup,
    void*         _pV,
    int           _contentLen)
{
    (void)_contentLen;
    HTTP_REQ_CONTEXT_LINUX* pContext = new HTTP_REQ_CONTEXT_LINUX(
        _url,
        _method,
        _headers,
        HTTP_DEFAULT_BUFFER_SIZE,
        _async,
        _cleanup,
        _pV,
        _pBody);
    QueueHttpRequest(pContext);
}

void httpResult(const char* _pResult, int _httpStatus, int _id)
{
    HTTP_REQ_CONTEXT* pCurr = g_pHttpHead;
    if (pCurr == NULL)
    {
        return;
    }

    if (_pResult != NULL)
    {
        while (pCurr != NULL)
        {
            if (pCurr->ID == _id)
            {
                pCurr->State           = HTTP_STATE_COMPLETE;
                pCurr->httpStatus      = _httpStatus;
                strcpy((char*)pCurr->pDownloadBuffer, _pResult);
                pCurr->nDownloadOffset = (int)strlen(_pResult) + 1;
            }
            pCurr = pCurr->pNext;
        }
    }
    else
    {
        while (pCurr != NULL)
        {
            if (pCurr->ID == _id)
            {
                pCurr->State      = HTTP_STATE_COMPLETE;
                pCurr->httpStatus = _httpStatus;
            }
            pCurr = pCurr->pNext;
        }
    }
}

int LoadSave::RemoveSaveFile(const char* _pszFileName)
{
    char filename[2048];
    _GetSaveFileName(filename, (int)sizeof(filename), _pszFileName);
    return (remove(filename) == 0) ? 1 : 0;
}
