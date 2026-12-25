#ifndef __BUFFER_ASYNC_H__
#define __BUFFER_ASYNC_H__

#include <stddef.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Buffer/IBuffer.h"

#include "Files/IO/LoadSave.h"

// ============================================================================
// Asynchronous buffer save/load linked list item
// ============================================================================

struct SAsyncBuffer
{
    SAsyncBuffer* pNext;
    IBuffer*      pBuffer;
    const char*   pFilename;
    uint8*        pData;
    int           size;
    int           offset;
};

// ============================================================================
// Asynchronous save/load request context derived from HTTP_REQ_CONTEXT
// ============================================================================

struct ASYNC_SAVE_LOAD_REQ_CONTEXT : public HTTP_REQ_CONTEXT
{
    SAsyncBuffer* pSaveLoadInfo;
    const char*   pGroup;
    bool          fSave;
    int           status;
    int           extendedstatus;
    bool          isGroup;

    ASYNC_SAVE_LOAD_REQ_CONTEXT(bool _fSave, SAsyncBuffer* _pInfo, const char* _pGroup, PFUNC_async _pAsync, PFUNC_cleanup _pCleanup, bool _isGroup)
        : HTTP_REQ_CONTEXT(NULL, 0, _pAsync, _pCleanup, NULL, false)
    {
        pSaveLoadInfo  = _pInfo;
        pGroup         = YYStrDup(_pGroup);
        fSave          = _fSave;
        status         = 1;
        extendedstatus = 0;
        isGroup        = _isGroup;
        pProcess       = ASYNC_SAVE_LOAD_REQ_CONTEXT::Process;
    }

    virtual ~ASYNC_SAVE_LOAD_REQ_CONTEXT()
    {
        SAsyncBuffer* pCurr = pSaveLoadInfo;
        while (pCurr != NULL)
        {
            SAsyncBuffer* pNextItem = pCurr->pNext;
            MemoryManager::Free(pCurr->pFilename);
            MemoryManager::Free(pCurr->pData);
            pCurr = pNextItem;
        }
        MemoryManager::Free(pGroup);
        pSaveLoadInfo = NULL;
        pGroup        = NULL;
    }

    static void Process(HTTP_REQ_CONTEXT* pContext)
    {
        ASYNC_SAVE_LOAD_REQ_CONTEXT* pAsync = (ASYNC_SAVE_LOAD_REQ_CONTEXT*)pContext;
        if (pAsync->State == 7)
        {
            return;
        }

        char groupDir[1024];
        char fullPath[2048];

        if (pAsync->fSave)
        {
            LoadSave::_GetSaveFileName(groupDir, sizeof(groupDir), pAsync->pGroup);
            SAsyncBuffer* pCurr = pAsync->pSaveLoadInfo;
            while (pCurr != NULL)
            {
                strcpy(fullPath, groupDir);
                strcat(fullPath, "/");
                strcat(fullPath, pCurr->pFilename);
                if (!LoadSave::WriteFile(fullPath, (const char*)pCurr->pData, pCurr->size))
                {
                    pAsync->status = 0;
                }
                pCurr = pCurr->pNext;
            }
        }
        else
        {
            strcpy(groupDir, pAsync->pGroup);
            SAsyncBuffer* pCurr = pAsync->pSaveLoadInfo;
            while (pCurr != NULL)
            {
                strcpy(fullPath, groupDir);
                strcat(fullPath, "/");
                strcat(fullPath, pCurr->pFilename);

                int   fileSize = 0;
                char* pLoaded  = NULL;

                if (LoadSave::SaveFileExists(fullPath))
                {
                    pLoaded = LoadSave::ReadSaveFile(fullPath, &fileSize);
                }
                else
                {
                    pLoaded = LoadSave::ReadBundleFile(fullPath, &fileSize);
                    if (pLoaded == NULL)
                    {
                        strcpy(fullPath, pCurr->pFilename);
                        if (LoadSave::SaveFileExists(fullPath))
                        {
                            pLoaded = LoadSave::ReadSaveFile(fullPath, &fileSize);
                        }
                        else
                        {
                            pLoaded = LoadSave::ReadBundleFile(fullPath, &fileSize);
                        }
                    }
                }

                if (pLoaded != NULL)
                {
                    IBuffer::CopyMemoryToBuffer(
                        pCurr->pBuffer,
                        (unsigned char*)pLoaded,
                        fileSize,
                        0,
                        pCurr->size,
                        pCurr->offset,
                        true,
                        false,
                        false);
                    MemoryManager::Free(pLoaded);
                }
                else
                {
                    pAsync->status = 0;
                }

                pCurr = pCurr->pNext;
            }
        }

        pAsync->State = 7;
    }
};

#endif // __BUFFER_ASYNC_H__
