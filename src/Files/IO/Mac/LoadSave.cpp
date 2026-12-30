// ============================================================================
// Files/IO/Mac/LoadSave.cpp
// macOS POSIX filesystem implementation of LoadSave and Cocoa delegate
// asynchronous HTTP bridge.
// ============================================================================

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/LoadSave.h"
#include "Files/Support/Support_File.h"
#include "Files/Run/Run_Command.h"

extern char*       g_pWorkingDirectory;
extern const char* GetFilePrePend();
extern const char* GetSavePrePend();
extern char*       GetFullPathName(const char* _pFileName, char* _pBuffer, int _size);
extern void        httpGet(const char* _pUrl, int _id);
extern void        httpPost(const char* _pUrl, const char* _pPost, int _id);
extern void        httpRequest(const char* _pUrl, const char* _pMethod, const char* _pHeaders, const char* _pBody, int _id);

static const int HTTP_DEFAULT_BUFFER_SIZE = 0x20000;

// ============================================================================
// LoadSave macOS filesystem methods
// ============================================================================

bool LoadSave::WriteFile(const char* _pszFileName, const char* _pFileBuffer, int _FileSize)
{
    char name[2048];
    _GetSaveFileName(name, (int)sizeof(name), _pszFileName);
    EnsureDirectoryIsCreated(name);
    return _WriteFile(name, _pFileBuffer, _FileSize);
}

void LoadSave::_GetSaveFileName(char* _name, int _size, const char* _pszFileName)
{
    (void)_size;
    if (_pszFileName != NULL)
    {
        String pCurrDir = GetCurrentDir();
        char   pszFullName[2048];
        GetFullPathName(_pszFileName, pszFullName, (int)sizeof(pszFullName));
        const char* pszSavePrePend = GetSavePrePend();

        if (g_pWorkingDirectory != NULL &&
            strncmp(pszFullName, g_pWorkingDirectory, strlen(g_pWorkingDirectory)) == 0)
        {
            strcpy(_name, pszSavePrePend);
            strcat(_name, pszFullName + strlen(g_pWorkingDirectory));
        }
        else if (strncmp(pszFullName, pszSavePrePend, strlen(pszSavePrePend)) == 0)
        {
            strcpy(_name, pszSavePrePend);
            strcat(_name, pszFullName + strlen(pszSavePrePend));
        }
        else
        {
            if (IsFilenameInWhiteList(g_pSaveWhitelist, pszFullName))
            {
                strcpy(_name, pszFullName);
            }
            else
            {
                strcpy(_name, "");
            }
        }

        MemoryManager::Free(pCurrDir);
    }
    else
    {
        strcpy(_name, "");
    }

    char* pD = _name;
    while (*pD != '\0')
    {
        if (*pD == '\\')
        {
            *pD = '/';
        }
        ++pD;
    }
}

char* LoadSave::ReadSaveFile(const char* _pszFileName, int* _fileSize)
{
    char name[2048];
    _GetSaveFileName(name, (int)sizeof(name), _pszFileName);
    return _ReadFile(name, _fileSize);
}

char* LoadSave::_ReadFile(const char* _pszFileName, int* _fileSize)
{
    FILE* pFile = ::fopen(_pszFileName, "rb");
    if (pFile == NULL)
    {
        char msg[1024];
        snprintf(msg, sizeof(msg), "_ReadFile : %s ", _pszFileName);
        perror(msg);
        dbg_csol.Output("filename is %s\n", _pszFileName);
        return NULL;
    }

    setvbuf(pFile, NULL, _IOFBF, 0x8000);
    ::fseek(pFile, 0, SEEK_END);

    fpos_t pos = 0;
    fgetpos(pFile, &pos);
    size_t fileSize = (size_t)pos;
    if (_fileSize != NULL)
    {
        *_fileSize = (int)pos;
    }

    ::fseek(pFile, 0, SEEK_SET);

    size_t allocSize = (fileSize != 0) ? fileSize : 1;
    char*  pBuffer   = (char*)MemoryManager::Alloc(allocSize, __FILE__, __LINE__, true);

    size_t remaining = fileSize;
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
    char name[2048];
    if (_FileExists((char*)_pszFileName))
    {
        strcpy(name, _pszFileName);
    }
    else
    {
        _GetBundleFileName(name, (int)sizeof(name), _pszFileName);
    }
    return _ReadFile(name, _fileSize);
}

bool LoadSave::_FileExists(char* _pFilename)
{
    struct stat stat_buf;
    return stat(_pFilename, &stat_buf) == 0;
}

void LoadSave::_GetBundleFileName(char* _name, int _size, const char* _pszFileName)
{
    (void)_size;
    if (_pszFileName != NULL)
    {
        String pCurrDir = GetCurrentDir();
        char   pszFullName[2048];
        GetFullPathName(_pszFileName, pszFullName, (int)sizeof(pszFullName));
        const char* pszFilePrePend = GetFilePrePend();

        if (strcmp(pCurrDir, "/") != 0 &&
            strncmp(pszFullName, pCurrDir, strlen(pCurrDir)) == 0)
        {
            size_t currLen = strlen(pCurrDir);
            size_t startOffset;
            if (strncmp(pszFilePrePend, pCurrDir, currLen) == 0)
            {
                strcpy(_name, pszFullName);
                startOffset = currLen + 1;
            }
            else
            {
                strcpy(_name, pszFilePrePend);
                strcat(_name, pszFullName + currLen + 1);
                startOffset = strlen(pszFilePrePend);
            }

            for (char* pC = &_name[startOffset]; *pC != '\0'; ++pC)
            {
                char ch = (char)tolower((unsigned char)*pC);
                if (ch == ' ')
                {
                    ch = '_';
                }
                *pC = ch;
            }
        }
        else if (g_pWorkingDirectory != NULL &&
                 strncmp(pszFullName, g_pWorkingDirectory, strlen(g_pWorkingDirectory)) == 0)
        {
            strcpy(_name, pszFilePrePend);
            strcat(_name, pszFullName + strlen(g_pWorkingDirectory));

            for (char* pC = &_name[strlen(pszFilePrePend)]; *pC != '\0'; ++pC)
            {
                char ch = (char)tolower((unsigned char)*pC);
                if (ch == ' ')
                {
                    ch = '_';
                }
                *pC = ch;
            }
        }
        else
        {
            strcpy(_name, "");
            if (IsFilenameInWhiteList(g_pLoadWhitelist, pszFullName))
            {
                strcpy(_name, pszFullName);
            }
        }

        MemoryManager::Free(pCurrDir);
    }
    else
    {
        strcpy(_name, "");
    }

    char* pD = _name;
    while (*pD != '\0')
    {
        if (*pD == '\\')
        {
            *pD = '/';
        }
        ++pD;
    }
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

bool LoadSave::BundleFileExists(const char* _pszFileName)
{
    char name[2048];
    _GetBundleFileName(name, (int)sizeof(name), _pszFileName);
    return _FileExists(name);
}

bool LoadSave::SaveFileExists(const char* _pszFileName)
{
    char name[2048];
    _GetSaveFileName(name, (int)sizeof(name), _pszFileName);
    return _FileExists(name);
}

int LoadSave::_GetSize(const char* _pFilename)
{
    FILE* pFile = ::fopen(_pFilename, "rb");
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

int LoadSave::GetBundleFileSize(const char* _pszFileName)
{
    char name[2048];
    _GetBundleFileName(name, (int)sizeof(name), _pszFileName);
    return _FileExists(name) ? 1 : 0;
}

int LoadSave::GetSaveFileSize(const char* _pszFileName)
{
    char name[2048];
    _GetSaveFileName(name, (int)sizeof(name), _pszFileName);
    return _FileExists(name) ? 1 : 0;
}

// ============================================================================
// Asynchronous HTTP bridge methods
// ============================================================================

void LoadSave::HTTP_Get(
    const char*   _pFilename,
    int           _type,
    PFUNC_async   _async,
    PFUNC_cleanup _cleanup,
    void*         _pV)
{
    (void)_type;
    HTTP_REQ_CONTEXT* pContext = new HTTP_REQ_CONTEXT(
        _pFilename,
        HTTP_DEFAULT_BUFFER_SIZE,
        _async,
        _cleanup,
        _pV,
        false);
    httpGet(_pFilename, pContext->ID);
}

void LoadSave::HTTP_Post(
    const char*   _pFilename,
    const char*   _pPost,
    PFUNC_async   _async,
    PFUNC_cleanup _cleanup,
    void*         _pV)
{
    HTTP_REQ_CONTEXT* pContext = new HTTP_REQ_CONTEXT(
        _pFilename,
        HTTP_DEFAULT_BUFFER_SIZE,
        _async,
        _cleanup,
        _pV,
        false);
    httpPost(_pFilename, _pPost, pContext->ID);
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
    HTTP_REQ_CONTEXT* pContext = new HTTP_REQ_CONTEXT(
        _url,
        HTTP_DEFAULT_BUFFER_SIZE,
        _async,
        _cleanup,
        _pV,
        false);
    httpRequest(_url, _method, _headers, _pBody, pContext->ID);
}

void httpResult(
    const char* _pResult,
    int         _httpStatus,
    const char* _pHeaders,
    int         _id,
    int         _size,
    const char* _pUrl)
{
    HTTP_REQ_CONTEXT* pCurr = g_pHttpHead;
    while (pCurr != NULL)
    {
        if (pCurr->ID == _id)
        {
            pCurr->State      = HTTP_STATE_COMPLETE;
            pCurr->httpStatus = _httpStatus;
            pCurr->SetResponseHeaders((char*)_pHeaders);

            if (_pUrl != NULL)
            {
                pCurr->pFilename = YYStrDup(_pUrl);
            }

            if (_pResult != NULL)
            {
                if (pCurr->nDownloadBufferSize < _size)
                {
                    MemoryManager::Free(pCurr->pDownloadBuffer);
                    pCurr->pDownloadBuffer = MemoryManager::Alloc((size_t)_size, __FILE__, __LINE__, true);
                }
                memcpy(pCurr->pDownloadBuffer, _pResult, (size_t)_size);
                pCurr->nDownloadBufferSize = _size;
                pCurr->nDownloadOffset     = _size;
            }
        }
        pCurr = pCurr->pNext;
    }
}

int LoadSave::_ExpandCompressedFile(
    const char* _pszDestinationLocalPath,
    const char* _compressedFileName,
    char*       _fileNamesExtracted,
    int         _fileNameStrLen,
    int         _maxFileNamesExtracted)
{
    return Command_Unzip(
        _compressedFileName,
        _pszDestinationLocalPath,
        _maxFileNamesExtracted,
        _fileNameStrLen,
        _fileNamesExtracted);
}

int LoadSave::RemoveSaveFile(const char* _pszFileName)
{
    char name[2048];
    _GetSaveFileName(name, (int)sizeof(name), _pszFileName);
    return (remove(name) == 0) ? 1 : 0;
}
