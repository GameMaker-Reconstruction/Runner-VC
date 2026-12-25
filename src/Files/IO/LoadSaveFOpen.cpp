// ============================================================================
// Files/IO/LoadSaveFOpen.cpp
// Cross-platform HTTP request context base class, async DS map event helpers,
// filesystem whitelist management, and buffered HYYFILE stream I/O wrappers.
// ============================================================================

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"
#include "Files/LLVM/YYGML.h"
#include "Files/IO/LoadSave.h"

#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/Support/Support_Data_Structures.h"


extern int32 YYGetInt32(const RValue* _pV, int _argNum);
extern void  FreeIBuffer(int _index);

extern "C" {
int utf8_strlen(const char* pStr);
int utf8_strncmp(const char* pSource, const char* pDest, int nCount);
int utf8_stricmp(const char* pSource, const char* pDest);
}


// ============================================================================
// Globals (Files/IO/LoadSaveFOpen.cpp:26-31)
// ============================================================================

YYWhitelistFilename* g_pLoadWhitelist = NULL;
YYWhitelistFilename* g_pSaveWhitelist = NULL;

int                  g_HTTP_ID    = 0;
HTTP_REQ_CONTEXT*    g_pHttpHead  = NULL;
Mutex*               g_pHTTPMutex = NULL;

// Payload structure for async DS map / buffer callback events (line 33, sizeof == 12)
struct sPBDMapInfo
{
    /* +0x0000 */ int dsmapindex;
    /* +0x0004 */ int eventtype;
    /* +0x0008 */ int bufferindex;
};

YY_LAYOUT_ASSERT(sizeof(sPBDMapInfo) == 12,               "sPBDMapInfo size mismatch");
YY_LAYOUT_ASSERT(offsetof(sPBDMapInfo, dsmapindex) == 0,  "sPBDMapInfo::dsmapindex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(sPBDMapInfo, eventtype) == 4,   "sPBDMapInfo::eventtype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(sPBDMapInfo, bufferindex) == 8, "sPBDMapInfo::bufferindex offset mismatch");

// ============================================================================
// HTTP_REQ_CONTEXT methods
// ============================================================================

HTTP_REQ_CONTEXT::HTTP_REQ_CONTEXT(
    const char*   _pFilename,
    int           _bufferLen,
    PFUNC_async   _async,
    PFUNC_cleanup _cleanup,
    void*         _pV,
    bool          _addatend)
{
    HTTP_AutoMutex httpLock;
    DS_AutoMutex   dsLock;

    typeContext     = eACT_Http;
    pDownloadBuffer = NULL;
    if (_bufferLen > 0)
    {
        pDownloadBuffer = MemoryManager::Alloc((size_t)_bufferLen, __FILE__, __LINE__, true);
        memset(pDownloadBuffer, 0xFF, (size_t)_bufferLen);
    }

    nDownloadBufferSize = _bufferLen;
    nDownloadOffset     = 0;
    contentLength       = -1;
    State               = HTTP_STATE_IN_PROGRESS;
    fInUse              = true;

    if ((g_pHttpHead != NULL) && _addatend)
    {
        HTTP_REQ_CONTEXT* pTail = g_pHttpHead;
        while (pTail->pNext != NULL)
        {
            pTail = pTail->pNext;
        }
        pTail->pNext = this;
        pNext        = NULL;
    }
    else
    {
        pNext       = g_pHttpHead;
        g_pHttpHead = this;
    }

    pFunc              = _async;
    pCleanup           = _cleanup;
    pProcess           = NULL;
    pPayload           = _pV;
    pFilename          = YYStrDup(_pFilename);
    ResponseHeadersMap = -1;
    ID                 = g_HTTP_ID++;
    httpStatus         = 200;

    CDS_Map* pMap = new CDS_Map();
    ResponseHeadersMap = FindFreeDsMapIndex();
    themaps.arr[ResponseHeadersMap] = pMap;
}

HTTP_REQ_CONTEXT::~HTTP_REQ_CONTEXT()
{
    HTTP_AutoMutex httpLock;

    MemoryManager::Free(pDownloadBuffer);
    pDownloadBuffer = NULL;

    MemoryManager::Free(pFilename);
    if (ResponseHeadersMap != -1)
    {
        DS_AutoMutex dsLock;
        CDS_Map* pMap = themaps.arr[ResponseHeadersMap];
        if (pMap != NULL)
        {
            delete pMap;
        }
        themaps.arr[ResponseHeadersMap] = NULL;
    }
    pFilename = NULL;
}

void HTTP_REQ_CONTEXT::SetResponseHeaders(char* _headers)
{
    if (_headers == NULL)
    {
        return;
    }

    DS_AutoMutex dsLock;
    CDS_Map* pMap = themaps.arr[ResponseHeadersMap];

    for (char* pLine = strtok(_headers, "\r\n"); pLine != NULL; pLine = strtok(NULL, "\r\n"))
    {
        RValue key;
        RValue val;
        memset(&key, 0, 12);
        memset(&val, 0, 12);
        key.kind = VALUE_STRING;
        val.kind = VALUE_STRING;

        char* pSep = strstr(pLine, ": ");
        if (pSep != NULL)
        {
            YYCreateString(&val, pSep + 2);

            size_t keyLen = (size_t)(pSep - pLine);
            char* pKeyStr = (char*)MemoryManager::Alloc(keyLen + 1, __FILE__, __LINE__, true);
            strncpy(pKeyStr, pLine, keyLen);
            pKeyStr[keyLen] = '\0';

            YYCreateString(&key, pKeyStr);
            pMap->Add(&key, &val);

            FREE_RValue(&key);
            FREE_RValue(&val);
            MemoryManager::Free(pKeyStr);
        }
    }
}

// ============================================================================
// Asynchronous event helpers
// ============================================================================

void CreateCompletedHTTPRequest(void* callbackfn, void* data)
{
    HTTP_REQ_CONTEXT* pContext = new HTTP_REQ_CONTEXT(
        NULL,
        0,
        (PFUNC_async)callbackfn,
        NULL,
        data,
        false);
    pContext->State = HTTP_STATE_COMPLETE;
}

int PB_DSMap(HTTP_REQ_CONTEXT* pContext, void* _p, int* pMap)
{
    (void)pContext;
    sPBDMapInfo* pInfo = (sPBDMapInfo*)_p;
    *pMap = pInfo->dsmapindex;
    return pInfo->eventtype;
}

void PB_DSMapCleanup(HTTP_REQ_CONTEXT* pContext)
{
    sPBDMapInfo* pInfo = (sPBDMapInfo*)pContext->pPayload;
    if (pInfo != NULL)
    {
        DestroyDsMap(pInfo->dsmapindex);
        if (pInfo->bufferindex >= 0)
        {
            FreeIBuffer(pInfo->bufferindex);
        }
        delete pInfo;
        pContext->pPayload = NULL;
    }
}

void CreateAsynEventWithDSMap(int dsmapindex, int event_index)
{
    sPBDMapInfo* pInfo = new sPBDMapInfo();
    pInfo->dsmapindex  = dsmapindex;
    pInfo->eventtype   = event_index;
    pInfo->bufferindex = -1;

    HTTP_REQ_CONTEXT* pContext = new HTTP_REQ_CONTEXT(
        NULL,
        0,
        PB_DSMap,
        PB_DSMapCleanup,
        pInfo,
        true);
    pContext->State = HTTP_STATE_COMPLETE;
}

void CreateAsynEventWithDSMapAndBuffer(int dsmapindex, int buffer, int event_index)
{
    sPBDMapInfo* pInfo = new sPBDMapInfo();
    pInfo->dsmapindex  = dsmapindex;
    pInfo->eventtype   = event_index;
    pInfo->bufferindex = buffer;

    HTTP_REQ_CONTEXT* pContext = new HTTP_REQ_CONTEXT(
        NULL,
        0,
        PB_DSMap,
        PB_DSMapCleanup,
        pInfo,
        true);
    pContext->State = HTTP_STATE_COMPLETE;
}

// ============================================================================
// Filesystem whitelist helpers
// ============================================================================

bool IsFilenameInWhiteList(YYWhitelistFilename* _pWhitelist, const char* _pszFilename)
{
    YYWhitelistFilename* pCurr = _pWhitelist;
    while (pCurr != NULL)
    {
        int cmp;
        if (pCurr->isDir)
        {
            int dirLen = utf8_strlen(pCurr->pFilename);
            cmp = utf8_strncmp(pCurr->pFilename, _pszFilename, dirLen);
        }
        else
        {
            cmp = utf8_stricmp(pCurr->pFilename, _pszFilename);
        }
        if (cmp == 0)
        {
            return true;
        }
        pCurr = pCurr->pNext;
    }
    return false;
}

bool IsDirectoryInWhitelist(YYWhitelistFilename* _pWhitelist, const char* _pszDirectory)
{
    YYWhitelistFilename* pCurr = _pWhitelist;
    while (pCurr != NULL)
    {
        if (pCurr->isDir)
        {
            int dirLen = utf8_strlen(pCurr->pFilename);
            if (utf8_strncmp(pCurr->pFilename, _pszDirectory, dirLen) == 0)
            {
                return true;
            }
        }
        pCurr = pCurr->pNext;
    }
    return false;
}

void AddToWhiteList(YYWhitelistFilename** _ppWhitelist, const char* _pszFilename, bool _bIsDir)
{
    YYWhitelistFilename* pEntry = new YYWhitelistFilename();
    pEntry->pFilename = (char*)YYStrDup(_pszFilename);
    pEntry->isDir     = _bIsDir;
    pEntry->pNext     = *_ppWhitelist;
    *_ppWhitelist     = pEntry;
}

// ============================================================================
// LoadSave buffered HYYFILE stream functions & raw _WriteFile
// ============================================================================

HYYFILE LoadSave::fopen(const char* _pName, const char* _pType)
{
    const char* pText   = strchr(_pType, 't');
    const char* pRead   = strchr(_pType, 'r');
    const char* pWrite  = strchr(_pType, 'w');
    const char* pAppend = strchr(_pType, 'a');
    const char* pPlus   = strchr(_pType, '+');

    HYYFILE hFile = NULL;

    if ((pRead != NULL) || (pAppend != NULL))
    {
        int fileSize = 0;
        char* pData = LoadSave::ReadBundleFile(_pName, &fileSize);
        if (pData == NULL)
        {
            pData = LoadSave::ReadSaveFile(_pName, &fileSize);
        }

        if (pData != NULL)
        {
            hFile = new _YYFILE();
            hFile->pBuff     = new Buffer_Standard(fileSize, eBuffer_Format_Grow, 1);
            hFile->pName     = NULL;
            hFile->writeBack = false;

            memcpy(hFile->pBuff->m_pMemory, pData, (size_t)fileSize);

            // Skip UTF-8 BOM (EF BB BF) when opening in text mode
            if ((pText != NULL) && (fileSize >= 3) &&
                ((unsigned char)pData[0] == 0xEF) &&
                ((unsigned char)pData[1] == 0xBB) &&
                ((unsigned char)pData[2] == 0xBF))
            {
                hFile->pBuff->Seek(eBuffer_Start, 3);
            }

            MemoryManager::Free(pData);
        }
    }

    if ((pPlus != NULL) || (pAppend != NULL) || (pWrite != NULL))
    {
        if (hFile != NULL)
        {
            if (pAppend != NULL)
            {
                hFile->pBuff->Seek(eBuffer_End, 0);
            }
        }
        else
        {
            hFile = new _YYFILE();
            hFile->pBuff = new Buffer_Standard(0, eBuffer_Format_Grow, 1);
        }

        size_t nameLen = strlen(_pName);
        hFile->pName = (char*)MemoryManager::Alloc(nameLen + 1, __FILE__, __LINE__, true);
        strcpy(hFile->pName, _pName);
        hFile->writeBack = true;
    }

    if (hFile != NULL)
    {
        hFile->isText = (pText != NULL);
    }

    return hFile;
}

void LoadSave::fclose(HYYFILE _hF)
{
    if (_hF->writeBack && (_hF->pName != NULL))
    {
        _hF->pBuff->Save(_hF->pName, 0, _hF->pBuff->GetUsedSize());
    }
    if (_hF->pName != NULL)
    {
        MemoryManager::Free(_hF->pName);
    }
    if (_hF->pBuff != NULL)
    {
        delete _hF->pBuff;
    }
    if (_hF != NULL)
    {
        delete _hF;
    }
}

int LoadSave::ftell(HYYFILE _hF)
{
    return _hF->pBuff->Tell();
}

int LoadSave::fseek(HYYFILE _hF, long int _offset, int _origin)
{
    if (_origin == SEEK_SET)
    {
        _hF->pBuff->Seek(eBuffer_Start, (int)_offset);
    }
    else if (_origin == SEEK_CUR)
    {
        _hF->pBuff->Seek(eBuffer_Relative, (int)_offset);
    }
    else if (_origin == SEEK_END)
    {
        _hF->pBuff->Seek(eBuffer_End, (int)_offset);
    }
    return _hF->pBuff->Tell();
}

int LoadSave::yyfeof(HYYFILE _hF)
{
    return (_hF->pBuff->m_BufferIndex >= _hF->pBuff->m_Size) ? 1 : 0;
}

int LoadSave::yyfeoln(HYYFILE _hF)
{
    if (yyfeof(_hF))
    {
        return 1;
    }

    if (_hF->pBuff->PeekU8(_hF->pBuff->Tell()) == '\r')
    {
        return 1;
    }

    return (_hF->pBuff->PeekU8(_hF->pBuff->Tell()) == '\n') ? 1 : 0;
}

char LoadSave::fgetc(HYYFILE _hF)
{
    if (yyfeof(_hF))
    {
        _hF->pBuff->Seek(eBuffer_Relative, 1);
        return (char)-1;
    }
    return (char)_hF->pBuff->ReadU8();
}

int LoadSave::freadreal(HYYFILE _hF, double* pVal)
{
    while (!yyfeof(_hF) && isspace(_hF->pBuff->PeekU8(_hF->pBuff->Tell())))
    {
        _hF->pBuff->Seek(eBuffer_Relative, 1);
    }

    char* pEnd = NULL;
    const char* pStart = (const char*)(_hF->pBuff->GetBuffer() + _hF->pBuff->Tell());
    *pVal = strtod(pStart, &pEnd);
    int consumed = (int)(pEnd - pStart);
    _hF->pBuff->Seek(eBuffer_Relative, consumed);
    return consumed;
}

size_t LoadSave::fread(const void* _ptr, size_t _size, size_t _count, HYYFILE _hF)
{
    return _hF->pBuff->Read(_ptr, _size, _count);
}

bool LoadSave::_WriteFile(const char* _pszFileName, const char* _pFileBuffer, int _FileSize)
{
    FILE* pFile = ::fopen(_pszFileName, "wb");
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

    perror("_WriteFile");
    return false;
}

int LoadSave::fputs(HYYFILE _hF, const char* _string)
{
    char localBuf[4096];
    int len = (int)strlen(_string);
    if (len > 0)
    {
        const char* pStr = (_string != NULL) ? _string : localBuf;

        // Count bare LF characters that need CRLF expansion
        int extra = (pStr[0] == '\n') ? 1 : 0;
        for (int i = 1; i < len; ++i)
        {
            if ((pStr[i] == '\n') && (pStr[i - 1] != '\r'))
            {
                ++extra;
            }
        }

        char* pExpanded = NULL;
        if (extra > 0)
        {
            int newLen = len + extra;
            pExpanded = (char*)MemoryManager::Alloc((size_t)(newLen + 1), __FILE__, __LINE__, true);
            char* pDst = pExpanded;
            for (int i = 0; i < len; ++i)
            {
                char c = pStr[i];
                if ((c == '\n') && ((i == 0) || (pStr[i - 1] != '\r')))
                {
                    *pDst++ = '\r';
                    *pDst++ = '\n';
                }
                else
                {
                    *pDst++ = c;
                }
            }
            pStr = pExpanded;
            len  = newLen;
        }

        _hF->pBuff->Write(pStr, 1, (size_t)len);
        if (pExpanded != NULL)
        {
            MemoryManager::Free(pExpanded);
        }
    }
    return len;
}

int LoadSave::fwrite(const void* buffer, size_t size, size_t count, HYYFILE _hF)
{
    return (int)_hF->pBuff->Write(buffer, size, count);
}
