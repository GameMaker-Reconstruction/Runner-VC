// ============================================================================
// Files/Buffer/Buffer_Manager.cpp
// Global buffer handle table, thread-safe slot allocation, asynchronous
// save/load groups, and all GML buffer_* built-in routines.
// ============================================================================

#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/Buffer/Buffer_Fast.h"
#include "Files/Buffer/Buffer_Vertex.h"
#include "Files/Buffer/Buffer_Async.h"
#include "Files/Buffer/Buffer_Manager.h"


#include "Files/Graphics/Graphics_Surface.h"


int  CreateDsMap(int _num, ...);
bool IsBigEndian();

// ============================================================================
// File-scope buffer pool state and exported async save/load globals
// ============================================================================

static IBuffer** g_Buffers     = NULL;
static int       g_BufferCount = 0;
static Mutex*    pAllocMutex   = NULL;

SAsyncBuffer* g_pAsyncSaveBuffers    = NULL;
SAsyncBuffer* g_pAsyncLoadBuffers    = NULL;
const char*   g_pAsyncGroup          = NULL;
bool          g_ShowSaveDialogs      = true;
const char*   g_SaveSubTitle         = NULL;
const char*   g_SaveSlotTitle        = NULL;
int           g_PSNOutofspaceMessage = 0;
int           g_AccountId            = -1;
int           g_PadSaveIndex         = -1;
int           g_SaveSlotSize         = -1;

// Helper for checking numeric/string/bool RValue kinds accepted by
// buffer_exists / buffer_get_type / buffer_get_alignment (bitmask 0x2483)
static inline bool IsValidBufferIndexKind(int _kind)
{
    return (_kind == VALUE_REAL)   ||
           (_kind == VALUE_STRING) ||
           (_kind == VALUE_INT32)  ||
           (_kind == VALUE_INT64)  ||
           (_kind == VALUE_BOOL);
}

// ============================================================================
// Buffer Table & Lifecycle Helpers
// ============================================================================

IBuffer* GetIBuffer(int _bufferIndex)
{
    if ((_bufferIndex >= 0) && (_bufferIndex < g_BufferCount))
    {
        return g_Buffers[_bufferIndex];
    }
    return NULL;
}

IBuffer* GetIBuffer(void* bufferaddr)
{
    for (int i = 0; i < g_BufferCount; ++i)
    {
        IBuffer* pBuf = g_Buffers[i];
        if ((pBuf != NULL) && ((void*)pBuf->m_pMemory == bufferaddr))
        {
            return pBuf;
        }
    }
    return NULL;
}

int AllocBuffer()
{
    pAllocMutex->Lock();

    for (int i = 0; i < g_BufferCount; ++i)
    {
        if (g_Buffers[i] == NULL)
        {
            g_Buffers[i] = (IBuffer*)1;
            pAllocMutex->Unlock();
            return i;
        }
    }

    int index    = g_BufferCount;
    int newCount = (g_BufferCount == 0) ? 32 : (g_BufferCount * 2);
    g_BufferCount = newCount;
    g_Buffers     = (IBuffer**)MemoryManager::ReAlloc(
        g_Buffers, (size_t)newCount * sizeof(IBuffer*), __FILE__, __LINE__, false);
    g_Buffers[index] = (IBuffer*)1;

    pAllocMutex->Unlock();
    return index;
}

int AllocateIBuffer(void* _pData, int _size, bool _free)
{
    int index = AllocBuffer();
    g_Buffers[index] = new Buffer_Standard(_pData, _size, eBuffer_Format_Fixed, 1, _free);
    return index;
}

void FreeIBuffer(int _index)
{
    if (g_Buffers[_index] != NULL)
    {
        delete g_Buffers[_index];
    }
    g_Buffers[_index] = NULL;
}

int CreateBuffer(int _size, eBuffer_Format _bf, int _alignment)
{
    int index = AllocBuffer();

    if ((_bf == eBuffer_Format_Fixed) ||
        (_bf == eBuffer_Format_Grow)  ||
        (_bf == eBuffer_Format_Wrap)  ||
        (_bf == eBuffer_Format_VBuffer))
    {
        g_Buffers[index] = new Buffer_Standard(_size, _bf, _alignment);
    }
    else if (_bf == eBuffer_Format_Fast)
    {
        g_Buffers[index] = new Buffer_Fast(_size, eBuffer_Format_Fast, _alignment);
    }
    else
    {
        YYError("Unknown buffer type, should be one of buffer_fixed, buffer_grow, buffer_wrap, buffer_fast, buffer_vbuffer");
    }

    return index;
}

// ============================================================================
// GML Buffer Create / Delete / Read / Write / Peek / Poke / Seek
// ============================================================================

void F_BUFFER_Create(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int size  = YYGetInt32(arg, 0);
    int type  = YYGetInt32(arg, 1);
    int align = YYGetInt32(arg, 2);

    if (size <= 0)
    {
        YYError("buffer_create: Illegal size %d", size);
        return;
    }

    if ((align < 1) || (align > 1024))
    {
        YYError("buffer_create: Illegal alignment size %d", align);
        return;
    }

    Result.val = (double)CreateBuffer(size, (eBuffer_Format)type, align);
}

void F_BUFFER_Delete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount))
    {
        IBuffer* pBuf = g_Buffers[idx];
        if (pBuf != NULL)
        {
            if (pBuf->m_RefCount > 0)
            {
                YYError("Cannot delete buffer, it's in use by %d others", pBuf->m_RefCount);
            }
            else
            {
                delete pBuf;
                g_Buffers[idx] = NULL;
            }
        }
    }
}

int YYGML_BUFFER_Write(int buffer_index, int value_type, const YYRValue& val)
{
    if ((buffer_index >= 0) && (buffer_index < g_BufferCount))
    {
        IBuffer* pBuf = g_Buffers[buffer_index];
        if (pBuf != NULL)
        {
            return pBuf->Write((eBuffer_Type)value_type, (RValue*)&val);
        }
    }
    YYError("Illegal Buffer Index %d", buffer_index);
    return -1;
}

void F_BUFFER_Write(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        int type = YYGetInt32(arg, 1);
        Result.val = (double)g_Buffers[idx]->Write((eBuffer_Type)type, &arg[2]);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Read(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.v64  = 0;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        IBuffer* pBuf = g_Buffers[idx];
        int      type = YYGetInt32(arg, 1);
        if ((pBuf->Read((eBuffer_Type)type, &Result) < 0) && (Result.val == (double)eBuffer_OutOfBounds))
        {
            YYError("Attempting to read from outside the buffer, returning 0");
            Result.v64 = 0;
        }
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Peek(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        Result.kind = VALUE_UNDEFINED;
        int offset  = YYGetInt32(arg, 1);
        int type    = YYGetInt32(arg, 2);
        g_Buffers[idx]->Peek(offset, (eBuffer_Type)type, &Result);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Poke(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        int offset = YYGetInt32(arg, 1);
        int type   = YYGetInt32(arg, 2);
        g_Buffers[idx]->Poke(offset, (eBuffer_Type)type, &arg[3]);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Seek(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        int base   = YYGetInt32(arg, 1);
        int offset = YYGetInt32(arg, 2);
        Result.val = (double)g_Buffers[idx]->Seek((eBuffer_Seek)base, offset);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

// ============================================================================
// Sync & Async Save / Load
// ============================================================================

void F_BUFFER_Save(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.v64  = 0;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        const char* pURI = YYGetString(arg, 1);
        g_Buffers[idx]->Save(pURI, 0, -1);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Save_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        const char* pURI   = YYGetString(arg, 1);
        int         offset = YYGetInt32(arg, 2);
        int         size   = YYGetInt32(arg, 3);
        g_Buffers[idx]->Save(pURI, offset, size);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

int AsyncSaveLoadCreateUpdateMap(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;
    ASYNC_SAVE_LOAD_REQ_CONTEXT* pCtx = (ASYNC_SAVE_LOAD_REQ_CONTEXT*)_pContext;
    *_pMap = CreateDsMap(
        3,
        "id",     (double)pCtx->ID,             (const char*)NULL,
        "status", (double)pCtx->status,         (const char*)NULL,
        "error",  (double)pCtx->extendedstatus, (const char*)NULL);
    return 72; // EVENT_OTHER_ASYNC_SAVE_LOAD
}

int KickAsyncBuffer(bool _fSave, SAsyncBuffer* _pInfo, const char* _pName, bool _isGroup)
{
    if (g_pAsyncSaveBuffers != NULL)
    {
        g_pAsyncSaveBuffers = NULL;
    }
    if (g_pAsyncLoadBuffers != NULL)
    {
        g_pAsyncLoadBuffers = NULL;
    }

    if (!_fSave)
    {
        int           numFiles       = 0;
        int           numBundleFiles = 0;
        SAsyncBuffer* pCurr          = _pInfo;
        while (pCurr != NULL)
        {
            ++numFiles;
            dbg_csol.Output("LOAD: checking file %s\n", pCurr->pFilename);
            if (LoadSave::BundleFileExists(pCurr->pFilename))
            {
                numBundleFiles = 1;
                break;
            }
            pCurr = pCurr->pNext;
        }

        dbg_csol.Output("LOAD: numFiles %d, numBundleFiles %d\n", numFiles, numBundleFiles);
        if ((numBundleFiles != 0) && (numBundleFiles != numFiles))
        {
            YYError("Do not mix buffer loads from bundle and savedata in one group.");
            return -1;
        }
    }

    ASYNC_SAVE_LOAD_REQ_CONTEXT* pReq = new ASYNC_SAVE_LOAD_REQ_CONTEXT(
        _fSave,
        _pInfo,
        _pName,
        AsyncSaveLoadCreateUpdateMap,
        NULL,
        _isGroup);
    return pReq->ID;
}

void F_BUFFER_Save_Async(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.val  = -1.0;
    Result.kind = VALUE_REAL;

    const char* pFilename = YYGetString(arg, 1);
    int         bufIdx    = YYGetInt32(arg, 0);
    int         offset    = YYGetInt32(arg, 2);
    int         size      = YYGetInt32(arg, 3);

    if (g_pAsyncLoadBuffers != NULL)
    {
        YYError("mixing async save and loads in the same group");
    }

    SAsyncBuffer* pEntry = new SAsyncBuffer();
    pEntry->pNext     = g_pAsyncSaveBuffers;
    pEntry->pFilename = YYStrDup(pFilename);
    pEntry->pData     = (uint8*)MemoryManager::Alloc((size_t)size, __FILE__, __LINE__, true);
    pEntry->size      = size;
    pEntry->offset    = offset;
    memcpy(pEntry->pData, &g_Buffers[bufIdx]->m_pMemory[offset], (size_t)size);

    g_pAsyncSaveBuffers = pEntry;
    if (g_pAsyncGroup == NULL)
    {
        Result.kind = VALUE_REAL;
        Result.val  = (double)KickAsyncBuffer(true, pEntry, "default", false);
        g_pAsyncSaveBuffers = NULL;
    }
}

void F_BUFFER_Load_Async(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.val  = -1.0;
    Result.kind = VALUE_REAL;

    const char* pFilename = YYGetString(arg, 1);
    int         bufIdx    = YYGetInt32(arg, 0);
    int         offset    = YYGetInt32(arg, 2);
    int         size      = YYGetInt32(arg, 3);

    if (g_pAsyncSaveBuffers != NULL)
    {
        YYError("mixing async save and loads in the same group");
        return;
    }

    SAsyncBuffer* pEntry = new SAsyncBuffer();
    pEntry->pNext     = g_pAsyncLoadBuffers;
    pEntry->pFilename = YYStrDup(pFilename);
    pEntry->pBuffer   = g_Buffers[bufIdx];
    pEntry->pData     = NULL;
    pEntry->size      = size;
    pEntry->offset    = offset;

    g_pAsyncLoadBuffers = pEntry;
    if (g_pAsyncGroup == NULL)
    {
        Result.val = (double)KickAsyncBuffer(false, pEntry, "default", false);
        g_pAsyncLoadBuffers = NULL;
    }
}

void F_BUFFER_Async_Group_Begin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    if (g_pAsyncGroup != NULL)
    {
        YYError("only one buffer group at a time");
        return;
    }

    const char* pName = YYGetString(arg, 0);
    if ((strchr(pName, ' ')  != NULL) ||
        (strchr(pName, '\t') != NULL) ||
        (strchr(pName, '\r') != NULL) ||
        (strchr(pName, '\n') != NULL) ||
        (strchr(pName, '\\') != NULL) ||
        (strchr(pName, '/')  != NULL))
    {
        YYError("Group name should not contain whitespace or slash characters.");
        return;
    }

    g_pAsyncGroup = YYStrDup(pName);
}

void F_BUFFER_Async_Group_Option(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.v64  = 0;
    Result.kind = VALUE_REAL;

    const char* pOption = YYGetString(arg, 0);
    if (pOption == NULL)
    {
        return;
    }

    if (strcmp(pOption, "subtitle") == 0)
    {
        Result.val = 1.0;
        if (g_SaveSubTitle != NULL)
        {
            YYFree(g_SaveSubTitle);
        }
        g_SaveSubTitle = YYStrDup(YYGetString(arg, 1));
    }
    else if (strcmp(pOption, "slottitle") == 0)
    {
        Result.val = 1.0;
        if (g_SaveSlotTitle != NULL)
        {
            YYFree(g_SaveSlotTitle);
        }
        g_SaveSlotTitle = YYStrDup(YYGetString(arg, 1));
    }
    else if (strcmp(pOption, "showdialog") == 0)
    {
        g_ShowSaveDialogs = YYGetBool(&arg[1], 0);
        Result.val        = 1.0;
    }
    else if (strcmp(pOption, "temprloc") == 0)
    {
        YYWhitelistFilename* pEntry = new YYWhitelistFilename();
        pEntry->pFilename = strdup(YYGetString(arg, 1));
        pEntry->isDir     = true;
        pEntry->pNext     = g_pSaveWhitelist;
        g_pSaveWhitelist  = pEntry;
    }
    else if (strcmp(pOption, "savepadindex") == 0)
    {
        g_PadSaveIndex = YYGetInt32(arg, 1);
    }
    else if (strcmp(pOption, "saveslotsize") == 0)
    {
        g_SaveSlotSize = YYGetInt32(arg, 1);
    }
    else if (strcmp(pOption, "vita_outofspace_msg") == 0)
    {
        g_PSNOutofspaceMessage = YYGetInt32(arg, 1);
    }
    else if (strcmp(pOption, "accountindex") == 0)
    {
        g_AccountId = YYGetInt32(arg, 1);
    }
    else
    {
        dbg_csol.Output("unknown option %s passed to F_BUFFER_Async_Group_Option\n", pOption);
    }
}

void F_BUFFER_Async_Group_End(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.val  = -1.0;
    Result.kind = VALUE_REAL;

    if (g_pAsyncGroup == NULL)
    {
        YYError("no matching buffer_group_begin");
        return;
    }

    if (g_pAsyncLoadBuffers != NULL)
    {
        Result.val = (double)KickAsyncBuffer(false, g_pAsyncLoadBuffers, g_pAsyncGroup, true);
    }
    else if (g_pAsyncSaveBuffers != NULL)
    {
        Result.val = (double)KickAsyncBuffer(true, g_pAsyncSaveBuffers, g_pAsyncGroup, true);
    }
    else
    {
        YYError("no content in group to save");
    }

    g_AccountId = -1;
    MemoryManager::Free(g_pAsyncGroup);
    g_pAsyncGroup = NULL;
}

void F_BUFFER_Load(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    Buffer_Standard* pBuf = new Buffer_Standard();
    const char*      pURI = YYGetString(arg, 0);
    if (pBuf->Load(pURI, 0, -1, 0) != 0)
    {
        int idx        = AllocBuffer();
        g_Buffers[idx] = pBuf;
        Result.val     = (double)idx;
    }
    else
    {
        delete pBuf;
        YYError("Cannot load buffer file %s", YYGetString(arg, 0));
    }
}

void F_BUFFER_Load_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        const char* pURI   = YYGetString(arg, 1);
        int         offset = YYGetInt32(arg, 2);
        g_Buffers[idx]->Load(pURI, 0, -1, offset);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Load_Partial(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        const char* pURI       = YYGetString(arg, 1);
        int         srcOffset  = YYGetInt32(arg, 2);
        int         srcSize    = YYGetInt32(arg, 3);
        int         destOffset = YYGetInt32(arg, 4);
        g_Buffers[idx]->Load(pURI, srcOffset, srcSize, destOffset);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

// ============================================================================
// Query / Copy / Fill / Resize / Hash / Base64 / Surface / Compression
// ============================================================================

void F_BUFFER_Get_Type(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (IsValidBufferIndexKind(arg->kind))
    {
        int idx = YYGetInt32(arg, 0);
        if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
        {
            Result.val = (double)(unsigned int)g_Buffers[idx]->m_Type;
        }
    }
}

void F_BUFFER_Get_Alignment(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (IsValidBufferIndexKind(arg->kind))
    {
        int idx = YYGetInt32(arg, 0);
        if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
        {
            Result.val = (double)g_Buffers[idx]->m_Alignment;
        }
    }
}

void F_BUFFER_Exists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_BOOL;
    Result.v64  = 0;

    if (IsValidBufferIndexKind(arg->kind))
    {
        int idx = YYGetInt32(arg, 0);
        if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
        {
            Result.val = 1.0;
        }
    }
}

void F_BUFFER_Copy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.v64  = 0;

    int srcIdx = YYGetInt32(arg, 0);
    if ((srcIdx < 0) || (srcIdx >= g_BufferCount) || (g_Buffers[srcIdx] == NULL))
    {
        YYError("Illegal Source Buffer Index %d", srcIdx);
        return;
    }

    int dstIdx = YYGetInt32(arg, 3);
    if ((dstIdx < 0) || (dstIdx >= g_BufferCount) || (g_Buffers[dstIdx] == NULL))
    {
        YYError("Illegal Destination Buffer Index %d", dstIdx);
        return;
    }

    if (srcIdx == dstIdx)
    {
        YYError("Source and Destination buffers can't be the same");
        return;
    }

    int srcOffset = YYGetInt32(arg, 1);
    int srcSize   = YYGetInt32(arg, 2);
    int dstOffset = YYGetInt32(arg, 4);
    g_Buffers[srcIdx]->Copy(srcOffset, srcSize, g_Buffers[dstIdx], dstOffset);
}

void F_BUFFER_Fill(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        int offset = YYGetInt32(arg, 1);
        int size   = YYGetInt32(arg, 4);
        int type   = YYGetInt32(arg, 2);
        g_Buffers[idx]->Fill(offset, size, (eBuffer_Type)type, &arg[3], -1, true);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Get_Size(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        Result.val = (double)g_Buffers[idx]->m_Size;
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Tell(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        Result.val = (double)g_Buffers[idx]->m_BufferIndex;
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Resize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        int newSize = YYGetInt32(arg, 1);
        g_Buffers[idx]->Resize(newSize);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_MD5(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        int offset = YYGetInt32(arg, 1);
        int size   = YYGetInt32(arg, 2);
        g_Buffers[idx]->MD5(&Result, offset, size);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_SHA1(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        int offset = YYGetInt32(arg, 1);
        int size   = YYGetInt32(arg, 2);
        g_Buffers[idx]->SHA1(&Result, offset, size);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Base64_Encode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        int offset = YYGetInt32(arg, 1);
        int size   = YYGetInt32(arg, 2);
        g_Buffers[idx]->Base64encode(&Result, offset, size);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_Base64_Decode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    Buffer_Standard* pBuf    = new Buffer_Standard();
    const char*      pBase64 = YYGetString(arg, 0);
    if (pBuf->Base64decode(pBase64, 0, -1) != 0)
    {
        int idx        = AllocBuffer();
        g_Buffers[idx] = pBuf;
        Result.val     = (double)idx;
    }
    else
    {
        delete pBuf;
        YYError("Cannot load buffer file %s", YYGetString(arg, 0));
    }
}

void F_BUFFER_Base64_Decode_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        const char* pBase64 = YYGetString(arg, 1);
        int         offset  = YYGetInt32(arg, 2);
        g_Buffers[idx]->Base64decode(pBase64, offset, -1);
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_SizeOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = (double)IBuffer::SizeOf((eBuffer_Type)YYGetInt32(arg, 0));
}

void F_BUFFER_GetAddress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_PTR;
    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        Result.ptr = (void*)g_Buffers[idx]->m_pMemory;
    }
    else
    {
        YYError("Illegal Buffer Index %d", idx);
    }
}

void F_BUFFER_GetSurface(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx < 0) || (idx >= g_BufferCount) || (g_Buffers[idx] == NULL))
    {
        YYError("Illegal Buffer Index %d", idx);
        return;
    }

    int surfIdx = YYGetInt32(arg, 1);
    if (!GR_Surface_Exists(surfIdx))
    {
        YYError("surface does not exist %d", surfIdx);
        return;
    }

    int mode   = YYGetInt32(arg, 2);
    int offset = YYGetInt32(arg, 3);
    int modulo = YYGetInt32(arg, 4);
    g_Buffers[idx]->GetSurface(surfIdx, mode, offset, modulo);
}

void F_BUFFER_SetSurface(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if ((idx < 0) || (idx >= g_BufferCount) || (g_Buffers[idx] == NULL))
    {
        YYError("Illegal Buffer Index %d", idx);
        return;
    }

    int surfIdx = YYGetInt32(arg, 1);
    if (!GR_Surface_Exists(surfIdx))
    {
        YYError("surface does not exist %d", surfIdx);
        return;
    }

    int offset = YYGetInt32(arg, 3);
    int modulo = YYGetInt32(arg, 4);
    g_Buffers[idx]->SetSurface(surfIdx, offset, modulo);
}

void F_BUFFER_Create_From_Vertex_Buffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    Buffer_Vertex* pVB = GetBufferVertex(YYGetInt32(arg, 0));
    if (pVB == NULL)
    {
        Error_Show_Action("buffer_create_from_vertex_buffer: Specified vertex buffer doesn't exist.", false);
        return;
    }

    if (pVB->m_Frozen)
    {
        Error_Show_Action("buffer_create_from_vertex_buffer: Can't create buffer from frozen vertex buffer.", false);
        return;
    }

    if ((pVB->m_VertexCount == 0) || (pVB->m_StoredFormat == -1))
    {
        Error_Show_Action("buffer_create_from_vertex_buffer: Can't create buffer from empty vertex buffer.", false);
        return;
    }

    int align = YYGetInt32(arg, 2);
    if ((align < 1) || (align > 1024))
    {
        Error_Show_Action("buffer_create_from_vertex_buffer: Illegal alignment size", false);
        return;
    }

    VertexFormat* pVF      = GetVertexFormat(pVB->m_StoredFormat);
    int           byteSize = pVB->m_VertexCount * (int)pVF->m_Size;
    int           bufType  = YYGetInt32(arg, 1);
    int           bufIdx   = CreateBuffer(byteSize, (eBuffer_Format)bufType, align);
    Result.val = (double)bufIdx;

    if ((bufIdx >= 0) && (bufIdx < g_BufferCount) && (g_Buffers[bufIdx] != NULL))
    {
        IBuffer* pBuf = g_Buffers[bufIdx];
        IBuffer::CopyMemoryToBuffer(
            pBuf,
            pVB->m_pBuffer8,
            byteSize,
            0,
            -1,
            0,
            false,
            false,
            false);
        if (IsBigEndian())
        {
            pVF->EndianSwapBuffer(pBuf->m_pMemory, pVB->m_VertexCount, 0, -1, false);
        }
    }
    else
    {
        Error_Show_Action("buffer_create_from_vertex_buffer: Error occurred created buffer", false);
    }
}

void F_BUFFER_Create_From_Vertex_Buffer_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    Buffer_Vertex* pVB = GetBufferVertex(YYGetInt32(arg, 0));
    if (pVB == NULL)
    {
        Error_Show_Action("buffer_create_from_vertex_buffer_ext: Specified vertex buffer doesn't exist.", false);
        return;
    }

    if (pVB->m_Frozen)
    {
        Error_Show_Action("buffer_create_from_vertex_buffer_ext: Can't create buffer from frozen vertex buffer.", false);
        return;
    }

    if ((pVB->m_VertexCount == 0) || (pVB->m_StoredFormat == -1))
    {
        Error_Show_Action("buffer_create_from_vertex_buffer_ext: Can't create buffer from empty vertex buffer.", false);
        return;
    }

    int align = YYGetInt32(arg, 2);
    if (((float)align < 1.0f) || (align >= 1025))
    {
        Error_Show_Action("buffer_create_from_vertex_buffer_ext: Illegal alignment size", false);
        return;
    }

    int startVert = YYGetInt32(arg, 3);
    int numVerts  = YYGetInt32(arg, 4);
    if (numVerts <= 0)
    {
        Error_Show_Action("buffer_create_from_vertex_buffer_ext: Specified number of verts invalid.", false);
        return;
    }

    if ((startVert < 0) || (startVert >= pVB->m_VertexCount))
    {
        Error_Show_Action("buffer_create_from_vertex_buffer_ext: Specified start vertex out of range.", false);
        return;
    }

    int maxVerts = pVB->m_VertexCount - startVert;
    if (numVerts > maxVerts)
    {
        numVerts = maxVerts;
    }

    VertexFormat* pVF = GetVertexFormat(pVB->m_StoredFormat);
    if (pVF == NULL)
    {
        Error_Show_Action("buffer_create_from_vertex_buffer_ext: vertex format is invalid.", false);
        return;
    }

    int byteSize = numVerts * (int)pVF->m_Size;
    int bufType  = YYGetInt32(arg, 1);
    int bufIdx   = CreateBuffer(byteSize, (eBuffer_Format)bufType, align);
    Result.val = (double)bufIdx;

    if ((bufIdx >= 0) && (bufIdx < g_BufferCount) && (g_Buffers[bufIdx] != NULL))
    {
        IBuffer* pBuf = g_Buffers[bufIdx];
        IBuffer::CopyMemoryToBuffer(
            pBuf,
            pVB->m_pBuffer8 + ((size_t)startVert * pVF->m_Size),
            byteSize,
            0,
            -1,
            0,
            false,
            false,
            false);
        if (IsBigEndian())
        {
            pVF->EndianSwapBuffer(pBuf->m_pMemory, numVerts, 0, -1, false);
        }
    }
    else
    {
        Error_Show_Action("buffer_create_from_vertex_buffer: Error occurred created buffer", false);
    }
}

void F_BUFFER_Copy_From_Vertex_Buffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int vbIdx      = YYGetInt32(arg, 0);
    int startVert  = YYGetInt32(arg, 1);
    int numVerts   = YYGetInt32(arg, 2);
    int dstBufIdx  = YYGetInt32(arg, 3);
    int dstOffset  = YYGetInt32(arg, 4);

    Buffer_Vertex* pVB = GetBufferVertex(vbIdx);
    if (pVB == NULL)
    {
        Error_Show_Action("buffer_copy_from_vertex_buffer: Illegal Vertex Buffer Index", false);
        return;
    }

    if (pVB->m_Frozen)
    {
        Error_Show_Action("buffer_copy_from_vertex_buffer: Can't copy from frozen vertex buffer.", false);
        return;
    }

    if ((pVB->m_VertexCount == 0) || (pVB->m_StoredFormat == -1))
    {
        Error_Show_Action("buffer_copy_from_vertex_buffer: Can't copy from empty vertex buffer.", false);
        return;
    }

    if (numVerts <= 0)
    {
        Error_Show_Action("buffer_copy_from_vertex_buffer: Specified number of verts invalid.", false);
        return;
    }

    if ((startVert < 0) || (startVert >= pVB->m_VertexCount))
    {
        Error_Show_Action("buffer_copy_from_vertex_buffer: Specified start vertex out of range.", false);
        return;
    }

    int maxVerts = pVB->m_VertexCount - startVert;
    if (numVerts > maxVerts)
    {
        numVerts = maxVerts;
    }

    VertexFormat* pVF = GetVertexFormat(pVB->m_StoredFormat);
    if (pVF == NULL)
    {
        Error_Show_Action("buffer_copy_from_vertex_buffer: vertex format is invalid.", false);
        return;
    }

    if ((dstBufIdx < 0) || (dstBufIdx >= g_BufferCount) || (g_Buffers[dstBufIdx] == NULL))
    {
        Error_Show_Action("buffer_copy_from_vertex_buffer: Illegal Destination Buffer Index", false);
        return;
    }

    IBuffer*       pDest       = g_Buffers[dstBufIdx];
    int            srcMemSize  = (int)(pVF->m_Size * (unsigned int)pVB->m_VertexCount);
    int            srcOffset   = (int)(pVF->m_Size * (unsigned int)startVert);
    int            srcSize     = (int)(pVF->m_Size * (unsigned int)numVerts);
    eBuffer_Format destType    = pDest->m_Type;
    bool           grow        = (destType == eBuffer_Format_Grow) || (pDest->m_Size == 0);
    bool           wrap        = (destType == eBuffer_Format_Wrap);

    IBuffer::CopyMemoryToBuffer(
        pDest,
        pVB->m_pBuffer8,
        srcMemSize,
        srcOffset,
        srcSize,
        dstOffset,
        grow,
        wrap,
        false);

    if (IsBigEndian())
    {
        IBuffer* pOutBuf = g_Buffers[dstBufIdx];
        pVF->EndianSwapBuffer(pOutBuf->m_pMemory, numVerts, dstOffset, pOutBuf->m_Size, wrap);
    }
}

void F_BUFFER_Compress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        int            offset  = YYGetInt32(arg, 1);
        int            size    = YYGetInt32(arg, 2);
        uint32         outSize = 0;
        unsigned char* pData   = g_Buffers[idx]->Compress(offset, size, outSize);
        if ((pData != NULL) && (outSize != 0))
        {
            int newIdx        = AllocBuffer();
            g_Buffers[newIdx] = new Buffer_Standard(pData, (int)outSize, eBuffer_Format_Fixed, 1, true);
            Result.val        = (double)newIdx;
        }
    }
    else
    {
        Error_Show_Action("Error in buffer_compress(): Illegal Buffer Index", false);
    }
}

void F_BUFFER_Decompress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int idx = YYGetInt32(arg, 0);
    if ((idx >= 0) && (idx < g_BufferCount) && (g_Buffers[idx] != NULL))
    {
        uint32         outSize = 0;
        unsigned char* pData   = g_Buffers[idx]->Decompress(outSize);
        if ((pData != NULL) && (outSize != 0))
        {
            int newIdx        = AllocBuffer();
            g_Buffers[newIdx] = new Buffer_Standard(pData, (int)outSize, eBuffer_Format_Fixed, 1, true);
            Result.val        = (double)newIdx;
        }
    }
    else
    {
        // Preserves original GMS 1.4.9999 Runner error string ("buffer_compress()")
        Error_Show_Action("Error in buffer_compress(): Illegal Buffer Index", false);
    }
}

// ============================================================================
// Subsystem Init / Teardown / Test
// ============================================================================

void InitBufferFunctions()
{
    pAllocMutex = new Mutex();

    Function_Add("buffer_create",                        F_BUFFER_Create,                        3, false);
    Function_Add("buffer_delete",                        F_BUFFER_Delete,                        1, false);
    Function_Add("buffer_write",                         F_BUFFER_Write,                         3, false);
    Function_Add("buffer_read",                          F_BUFFER_Read,                          2, false);
    Function_Add("buffer_poke",                          F_BUFFER_Poke,                          4, false);
    Function_Add("buffer_peek",                          F_BUFFER_Peek,                          3, false);
    Function_Add("buffer_seek",                          F_BUFFER_Seek,                          3, false);
    Function_Add("buffer_save",                          F_BUFFER_Save,                          2, false);
    Function_Add("buffer_save_ext",                      F_BUFFER_Save_Ext,                      4, false);
    Function_Add("buffer_load",                          F_BUFFER_Load,                          1, false);
    Function_Add("buffer_load_ext",                      F_BUFFER_Load_Ext,                      3, false);
    Function_Add("buffer_load_partial",                  F_BUFFER_Load_Partial,                  5, false);
    Function_Add("buffer_save_async",                    F_BUFFER_Save_Async,                    4, false);
    Function_Add("buffer_load_async",                    F_BUFFER_Load_Async,                    4, false);
    Function_Add("buffer_async_group_begin",             F_BUFFER_Async_Group_Begin,             1, false);
    Function_Add("buffer_async_group_end",               F_BUFFER_Async_Group_End,               0, false);
    Function_Add("buffer_async_group_option",            F_BUFFER_Async_Group_Option,            2, false);
    Function_Add("buffer_copy",                          F_BUFFER_Copy,                          5, false);
    Function_Add("buffer_exists",                        F_BUFFER_Exists,                        1, false);
    Function_Add("buffer_get_type",                      F_BUFFER_Get_Type,                      1, false);
    Function_Add("buffer_get_alignment",                 F_BUFFER_Get_Alignment,                 1, false);
    Function_Add("buffer_fill",                          F_BUFFER_Fill,                          5, false);
    Function_Add("buffer_get_size",                      F_BUFFER_Get_Size,                      1, false);
    Function_Add("buffer_tell",                          F_BUFFER_Tell,                          1, false);
    Function_Add("buffer_resize",                        F_BUFFER_Resize,                        2, false);
    Function_Add("buffer_md5",                           F_BUFFER_MD5,                           3, false);
    Function_Add("buffer_sha1",                          F_BUFFER_SHA1,                          3, false);
    Function_Add("buffer_base64_encode",                 F_BUFFER_Base64_Encode,                 3, false);
    Function_Add("buffer_base64_decode",                 F_BUFFER_Base64_Decode,                 1, false);
    Function_Add("buffer_base64_decode_ext",             F_BUFFER_Base64_Decode_Ext,             3, false);
    Function_Add("buffer_sizeof",                        F_BUFFER_SizeOf,                        1, false);
    Function_Add("buffer_get_address",                   F_BUFFER_GetAddress,                    1, false);
    Function_Add("buffer_get_surface",                   F_BUFFER_GetSurface,                    5, false);
    Function_Add("buffer_set_surface",                   F_BUFFER_SetSurface,                    5, false);
    Function_Add("buffer_create_from_vertex_buffer",     F_BUFFER_Create_From_Vertex_Buffer,     3, false);
    Function_Add("buffer_create_from_vertex_buffer_ext", F_BUFFER_Create_From_Vertex_Buffer_Ext, 5, false);
    Function_Add("buffer_copy_from_vertex_buffer",       F_BUFFER_Copy_From_Vertex_Buffer,       5, false);
    Function_Add("buffer_compress",                      F_BUFFER_Compress,                      3, false);
    Function_Add("buffer_decompress",                    F_BUFFER_Decompress,                    1, false);
}

void FreeAllBuffers()
{
    for (int i = 0; i < g_BufferCount; ++i)
    {
        if (g_Buffers[i] != NULL)
        {
            delete g_Buffers[i];
            g_Buffers[i] = NULL;
        }
    }
}

void TestBuffers()
{
}
