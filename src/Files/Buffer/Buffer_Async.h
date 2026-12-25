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
    /* +0x0000 */ SAsyncBuffer* pNext;
    /* +0x0004 */ IBuffer*      pBuffer;
    /* +0x0008 */ const char*   pFilename;
    /* +0x000c */ uint8*        pData;
    /* +0x0010 */ int           size;
    /* +0x0014 */ int           offset;
};

YY_LAYOUT_ASSERT(sizeof(SAsyncBuffer) == 24, "SAsyncBuffer size mismatch");
YY_LAYOUT_ASSERT(offsetof(SAsyncBuffer, pNext)     == 0x00, "SAsyncBuffer::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAsyncBuffer, pBuffer)   == 0x04, "SAsyncBuffer::pBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAsyncBuffer, pFilename) == 0x08, "SAsyncBuffer::pFilename offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAsyncBuffer, pData)     == 0x0c, "SAsyncBuffer::pData offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAsyncBuffer, size)      == 0x10, "SAsyncBuffer::size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAsyncBuffer, offset)    == 0x14, "SAsyncBuffer::offset offset mismatch");

// ============================================================================
// Asynchronous save/load request context derived from HTTP_REQ_CONTEXT
// ============================================================================

struct ASYNC_SAVE_LOAD_REQ_CONTEXT : public HTTP_REQ_CONTEXT
{
    /* +0x0044 */ SAsyncBuffer* pSaveLoadInfo;
    /* +0x0048 */ const char*   pGroup;
    /* +0x004c */ bool          fSave;
    /* +0x0050 */ int           status;
    /* +0x0054 */ int           extendedstatus;
    /* +0x0058 */ bool          isGroup;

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

YY_LAYOUT_ASSERT(sizeof(ASYNC_SAVE_LOAD_REQ_CONTEXT) == 92, "ASYNC_SAVE_LOAD_REQ_CONTEXT size mismatch");
YY_LAYOUT_ASSERT(offsetof(ASYNC_SAVE_LOAD_REQ_CONTEXT, pSaveLoadInfo)  == 0x44, "ASYNC_SAVE_LOAD_REQ_CONTEXT::pSaveLoadInfo offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ASYNC_SAVE_LOAD_REQ_CONTEXT, pGroup)         == 0x48, "ASYNC_SAVE_LOAD_REQ_CONTEXT::pGroup offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ASYNC_SAVE_LOAD_REQ_CONTEXT, fSave)          == 0x4c, "ASYNC_SAVE_LOAD_REQ_CONTEXT::fSave offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ASYNC_SAVE_LOAD_REQ_CONTEXT, status)         == 0x50, "ASYNC_SAVE_LOAD_REQ_CONTEXT::status offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ASYNC_SAVE_LOAD_REQ_CONTEXT, extendedstatus) == 0x54, "ASYNC_SAVE_LOAD_REQ_CONTEXT::extendedstatus offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ASYNC_SAVE_LOAD_REQ_CONTEXT, isGroup)        == 0x58, "ASYNC_SAVE_LOAD_REQ_CONTEXT::isGroup offset mismatch");

#endif // __BUFFER_ASYNC_H__
