// ============================================================================
// Files/Background/Background_Main.cpp
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Object/Object_Class.h"
#include "Files/Background/Background_Class.h"
#include "Files/Background/Background_Main.h"


#include "Files/Runner/YYFile.h"


#include "Files/IO/LoadSave.h"


extern int  CreateDsMap(int _num, ...);
extern bool g_fHttpOutput;

// Async download payload struct (Files/Background/Background_Main.cpp, sizeof == 8)
struct YYBackgroundAsync
{
    /* +0x0000 */ int _backgroundNumber;
    /* +0x0004 */ int _flags;
};
YY_LAYOUT_ASSERT(sizeof(YYBackgroundAsync) == 8, "YYBackgroundAsync size mismatch");

// ============================================================================
// Background registry state (Files/Background/Background_Main.cpp:36-39)
// ============================================================================

namespace Background_Main
{
    String* names  = NULL;
    int     number = 0;
}

static DynamicArrayOfCBackground items = { 0, NULL };

// ============================================================================
// Background registry lifecycle, loading, lookup, and editing API
// ============================================================================

void Background_Init()
{
    if (items.arr != NULL)
    {
        for (int i = 0; i < Background_Main::number; ++i)
        {
            if (items.arr[i] != NULL)
            {
                items.arr[i]->Free();
                items.arr[i] = NULL;
            }
        }
        MemoryManager::Free(items.arr);
        items.arr    = NULL;
        items.length = 0;
        MemoryManager::Free(Background_Main::names);
        Background_Main::names  = NULL;
        Background_Main::number = 0;
    }
}

bool Background_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;

    uint32 count = *(uint32*)_pChunk;
    Background_Main::number = (int)count;
    MemoryManager::SetLength((void**)&items.arr, sizeof(CBackground*) * count, __FILE__, __LINE__);
    items.length = (int)count;
    MemoryManager::SetLength((void**)&Background_Main::names, sizeof(String) * count, __FILE__, __LINE__);

    for (uint32 i = 0; i < count; ++i)
    {
        uint32 offset = *(uint32*)(_pChunk + 4 + i * 4);
        char*        pNameCopy = NULL;
        CBackground* pBack     = NULL;

        if (offset != 0)
        {
            YYBackground* pEntry = (YYBackground*)(g_pWADBaseAddress + offset);
            if (pEntry != NULL)
            {
                pBack = new CBackground();
                pBack->LoadFromChunk(pEntry, _pBase);

                const char* pName = (pEntry->pName != 0)
                    ? (const char*)(g_pWADBaseAddress + pEntry->pName)
                    : NULL;
                size_t len = strlen(pName);
                pNameCopy = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
                strcpy(pNameCopy, pName);
            }
        }

        if (Background_Main::names[i] != NULL)
        {
            MemoryManager::Free(Background_Main::names[i]);
            Background_Main::names[i] = NULL;
        }

        items.arr[i]              = pBack;
        Background_Main::names[i] = pNameCopy;
    }

    return true;
}

void Background_Free()
{
    for (int i = 0; i < Background_Main::number; ++i)
    {
        if (items.arr[i] != NULL)
        {
            items.arr[i]->Free();
            items.arr[i] = NULL;
        }
    }

    MemoryManager::Free(items.arr);
    items.arr               = NULL;
    items.length            = 0;
    Background_Main::number = 0;
}

void Background_InitTextures()
{
    for (int i = 0; i < Background_Main::number; ++i)
    {
        if (items.arr[i] != NULL)
        {
            items.arr[i]->InitTexture();
            items.arr[i]->InitLocalTPE();
        }
    }
}

void Background_FreeTextures()
{
    for (int i = 0; i < Background_Main::number; ++i)
    {
        if (items.arr[i] != NULL)
        {
            items.arr[i]->FreeTexture();
        }
    }
}

int Background_Number()
{
    return Background_Main::number;
}

bool Background_Exists(int index)
{
    return (index >= 0) && (index < Background_Main::number) && (items.arr[index] != NULL);
}

String Background_Name(int index)
{
    if (index >= 0 && index < Background_Main::number && items.arr[index] != NULL)
    {
        return Background_Main::names[index];
    }
    return "<undefined>";
}

int Background_Find(String name)
{
    for (int i = 0; i < Background_Main::number; ++i)
    {
        if (items.arr[i] != NULL && strcmp(Background_Main::names[i], name) == 0)
        {
            return i;
        }
    }
    return -1;
}

CBackground* Background_Data(int index)
{
    if (index >= 0 && index < Background_Main::number)
    {
        return items.arr[index];
    }
    return NULL;
}

int ASYNCFunc_BackgroundAdd(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    YYBackgroundAsync* pAsync = (YYBackgroundAsync*)_p;
    int bgIdx = pAsync->_backgroundNumber;

    *_pMap = CreateDsMap(
        4,
        "filename",    0.0, _pContext->pFilename,
        "id",          (double)bgIdx, NULL,
        "http_status", (double)_pContext->httpStatus, NULL,
        "status",      (_pContext->nDownloadOffset > 0) ? 0.0 : -1.0, NULL);

    if (_pContext->httpStatus != 200 || _pContext->nDownloadOffset <= 0)
    {
        return EVENT_OTHER_WEB_IMAGE_LOAD;
    }

    CBackground* pBack = items.arr[bgIdx];
    if (pBack == NULL)
    {
        return EVENT_OTHER_WEB_IMAGE_LOAD;
    }

    int   flags    = pAsync->_flags;
    bool  transp   = (flags & 1) != 0;
    bool  smooth   = (flags & 2) != 0;
    bool  preload  = (flags & 4) != 0;
    bool  usealpha = !transp;
    uint8* pBuf    = (uint8*)_pContext->pDownloadBuffer;

    bool decoded = false;
    if (pBuf[0] == 0xFF && pBuf[1] == 0xD8 && pBuf[2] == 0xFF)
    {
        decoded = pBack->LoadFromJPEGData(pBuf, _pContext->nDownloadOffset, transp, smooth, preload, usealpha);
    }
    if (!decoded && pBuf[0] == 'G' && pBuf[1] == 'I' && pBuf[2] == 'F' && pBuf[3] == '8')
    {
        decoded = pBack->LoadFromGIFData(pBuf, _pContext->nDownloadOffset, transp, smooth, preload, usealpha);
    }
    if (!decoded && pBuf[0] == 0x89 && pBuf[1] == 'P' && pBuf[2] == 'N' && pBuf[3] == 'G')
    {
        decoded = pBack->LoadFromPNGData(pBuf, _pContext->nDownloadOffset, transp, smooth, preload, usealpha);
    }

    if (!decoded)
    {
        dbg_csol.Output("Failed to decode data in Sprite_Add %s\n", _pContext->pFilename);
    }

    return EVENT_OTHER_WEB_IMAGE_LOAD;
}

void ASYNCFunc_BackgroundCleanup(HTTP_REQ_CONTEXT* _pContext)
{
    if (_pContext->pPayload != NULL)
    {
        delete (YYBackgroundAsync*)_pContext->pPayload;
    }
}

void Background_CreateNew()
{
    int idx = Background_Main::number++;
    MemoryManager::SetLength((void**)&items.arr, sizeof(CBackground*) * Background_Main::number, __FILE__, __LINE__);
    items.length = Background_Main::number;
    MemoryManager::SetLength((void**)&Background_Main::names, sizeof(String) * Background_Main::number, __FILE__, __LINE__);

    char buf[256];
    snprintf(buf, sizeof(buf), "__newbackground%d", idx);
    Background_Main::names[idx] = YYStrDup(buf);
    items.arr[idx]              = new CBackground();
}

int Background_Add(String fname, bool transparent, bool smooth, bool preload)
{
    if (fname == NULL)
    {
        return -1;
    }

    if (strncmp("http://", fname, 7) == 0 || strncmp("https://", fname, 8) == 0)
    {
        Background_CreateNew();
        YYBackgroundAsync* pAsync = new YYBackgroundAsync();
        pAsync->_backgroundNumber = Background_Main::number - 1;
        pAsync->_flags            = (transparent ? 1 : 0) | (smooth ? 2 : 0) | (preload ? 4 : 0);
        g_fHttpOutput = true;
        LoadSave::HTTP_Get(fname, 7, ASYNCFunc_BackgroundAdd, ASYNCFunc_BackgroundCleanup, pAsync);
        return Background_Main::number - 1;
    }

    char pathBuf[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(pathBuf, sizeof(pathBuf), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(pathBuf, sizeof(pathBuf), fname);
    }
    else
    {
        return -1;
    }

    Background_CreateNew();
    if (!items.arr[Background_Main::number - 1]->LoadFromFile(pathBuf, transparent, smooth, preload, !transparent))
    {
        --Background_Main::number;
        return -1;
    }

    return Background_Main::number - 1;
}

bool Background_Replace(int index, String fname, bool transparent, bool smooth, bool preload)
{
    if (index < 0 || index >= Background_Main::number || fname == NULL)
    {
        return false;
    }

    if (strncmp("http://", fname, 7) == 0 || strncmp("https://", fname, 8) == 0)
    {
        if (items.arr[index] == NULL)
        {
            items.arr[index] = new CBackground();
        }
        YYBackgroundAsync* pAsync = new YYBackgroundAsync();
        pAsync->_backgroundNumber = index;
        pAsync->_flags            = (transparent ? 1 : 0) | (smooth ? 2 : 0) | (preload ? 4 : 0);
        g_fHttpOutput = true;
        LoadSave::HTTP_Get(fname, 7, ASYNCFunc_BackgroundAdd, ASYNCFunc_BackgroundCleanup, pAsync);
        return false;
    }

    char pathBuf[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(pathBuf, sizeof(pathBuf), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(pathBuf, sizeof(pathBuf), fname);
    }
    else
    {
        return false;
    }

    if (items.arr[index] == NULL)
    {
        items.arr[index] = new CBackground();
    }
    return items.arr[index]->LoadFromFile(pathBuf, transparent, smooth, preload, !transparent);
}

int Background_Add_Alpha(String fname, bool preload)
{
    char pathBuf[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(pathBuf, sizeof(pathBuf), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(pathBuf, sizeof(pathBuf), fname);
    }
    else
    {
        return -1;
    }

    int idx = Background_Main::number++;
    MemoryManager::SetLength((void**)&items.arr, sizeof(CBackground*) * Background_Main::number, __FILE__, __LINE__);
    items.length = Background_Main::number;
    MemoryManager::SetLength((void**)&Background_Main::names, sizeof(String) * Background_Main::number, __FILE__, __LINE__);

    char buf[256];
    snprintf(buf, sizeof(buf), "__newbackground%d", idx);
    Background_Main::names[idx] = YYStrDup(buf);
    items.arr[idx]              = new CBackground();

    if (!items.arr[idx]->LoadFromFile(pathBuf, true, false, preload, true))
    {
        --Background_Main::number;
        return -1;
    }

    return Background_Main::number - 1;
}

bool Background_Replace_Alpha(int index, String fname, bool preload)
{
    if (index < 0 || index >= Background_Main::number)
    {
        return false;
    }

    char pathBuf[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(pathBuf, sizeof(pathBuf), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(pathBuf, sizeof(pathBuf), fname);
    }
    else
    {
        return false;
    }

    if (items.arr[index] == NULL)
    {
        items.arr[index] = new CBackground();
    }
    return items.arr[index]->LoadFromFile(pathBuf, true, false, preload, true);
}

bool Background_Delete(int index)
{
    if (index < 0 || index >= Background_Main::number || items.arr[index] == NULL)
    {
        return false;
    }

    items.arr[index]->Free();
    items.arr[index] = NULL;
    MemoryManager::Free(Background_Main::names[index]);
    Background_Main::names[index] = NULL;
    return true;
}

int Background_Duplicate(int index)
{
    if (index < 0 || index >= Background_Main::number || items.arr[index] == NULL)
    {
        return -1;
    }

    int newIdx = Background_Main::number++;
    MemoryManager::SetLength((void**)&items.arr, sizeof(CBackground*) * Background_Main::number, __FILE__, __LINE__);
    items.length = Background_Main::number;
    MemoryManager::SetLength((void**)&Background_Main::names, sizeof(String) * Background_Main::number, __FILE__, __LINE__);

    char buf[256];
    snprintf(buf, sizeof(buf), "__newbackground%d", newIdx);
    Background_Main::names[newIdx] = YYStrDup(buf);
    items.arr[newIdx]              = new CBackground();
    items.arr[newIdx]->Assign(items.arr[index]);
    items.arr[newIdx]->GenerateBitmapData();

    return Background_Main::number - 1;
}

bool Background_Assign(int index, int source)
{
    if (source < 0 || source >= Background_Main::number)
    {
        return false;
    }
    if (items.arr[source] == NULL && (index < 0 || index >= Background_Main::number))
    {
        return false;
    }

    if (items.arr[index] == NULL)
    {
        items.arr[index] = new CBackground();
    }
    items.arr[index]->Assign(items.arr[source]);
    return true;
}

int Background_AddEmpty()
{
    int idx = Background_Main::number++;
    MemoryManager::SetLength((void**)&items.arr, sizeof(CBackground*) * Background_Main::number, __FILE__, __LINE__);
    items.length = Background_Main::number;
    MemoryManager::SetLength((void**)&Background_Main::names, sizeof(String) * Background_Main::number, __FILE__, __LINE__);

    char buf[256];
    snprintf(buf, sizeof(buf), "__newbackground%d", idx);
    Background_Main::names[idx] = YYStrDup(buf);
    items.arr[idx]              = new CBackground();

    return Background_Main::number - 1;
}

void FINALIZE_Background()
{
    if (Background_Main::names != NULL)
    {
        for (int i = 0; i < Background_Main::number; ++i)
        {
            MemoryManager::Free(Background_Main::names[i]);
            Background_Main::names[i] = NULL;
        }
        MemoryManager::Free(Background_Main::names);
        Background_Main::names  = NULL;
        Background_Main::number = 0;
    }
    else
    {
        Background_FreeTextures();
        Background_Free();
        return;
    }

    MemoryManager::Free(items.arr);
    items.arr               = NULL;
    items.length            = 0;
    Background_Main::number = 0;
}
