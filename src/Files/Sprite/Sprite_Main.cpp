// ============================================================================
// Files/Sprite/Sprite_Main.cpp
// Implements the global sprite resource registry, MurmurHash3 string hashing
// for CHashMap<const char*, ...>, WAD/stream sprite loading, asynchronous HTTP
// sprite loading, and Sprite_* runtime management functions.
// ============================================================================

#include <stdio.h>
#include <string.h>
#if !defined(_WIN32)
#include <strings.h>

#endif
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/Runner/YYFile.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"


#include "Files/Support/Support_Stream.h"


// External cross-module helpers owned by later layers
extern String ExtractFileExt(String fname);
extern int    CreateDsMap(int _num, ...);
extern void   MarkInstancesAsDirty(int _spriteIndex);

// ============================================================================
// Global sprite registry state (Files/Sprite/Sprite_Main.cpp:128-132)
// ============================================================================

CHashMap<const char*, int, 7> g_spriteLookup;
String*                       g_SpriteNames     = NULL;
int                           g_NumberOfSprites = 0;
DynamicArrayOfCSprite         g_SpriteItems     = { 0, NULL };

// ============================================================================
// MurmurHash3 (x86 32-bit) and CHashMap<const char*, ...> specializations
// ============================================================================

uint32 murmurhash(const char* key, uint32 len, uint32 seed)
{
    const uint32 c1 = 0xcc9e2d51U;
    const uint32 c2 = 0x1b873593U;
    const uint32 r1 = 15U;
    const uint32 r2 = 13U;
    const uint32 m  = 5U;
    const uint32 n  = 0xe6546b64U;

    uint32 hash = seed;
    const int nblocks = (int)(len >> 2);
    const uint32* blocks = (const uint32*)key;

    for (int i = 0; i < nblocks; ++i)
    {
        uint32 k = blocks[i];
        k *= c1;
        k = (k << r1) | (k >> (32U - r1));
        k *= c2;

        hash ^= k;
        hash = ((hash << r2) | (hash >> (32U - r2))) * m + n;
    }

    const uint8* tail = (const uint8*)(key + (nblocks * 4));
    uint32 k1 = 0;

    switch (len & 3U)
    {
        case 3:
            k1 ^= ((uint32)tail[2]) << 16;
            // fall through
        case 2:
            k1 ^= ((uint32)tail[1]) << 8;
            // fall through
        case 1:
            k1 ^= (uint32)tail[0];
            k1 *= c1;
            k1 = (k1 << r1) | (k1 >> (32U - r1));
            k1 *= c2;
            hash ^= k1;
            break;
        default:
            break;
    }

    hash ^= len;
    hash ^= (hash >> 16);
    hash *= 0x85ebca6bU;
    hash ^= (hash >> 13);
    hash *= 0xc2b2ae35U;
    hash ^= (hash >> 16);

    return hash;
}

template <>
unsigned int CHashMapCalculateHash<const char*>(const char* _k)
{
    return murmurhash(_k, (uint32)strlen(_k), 0);
}

template <>
bool CHashMapCompareKeys<const char*>(const char* _k, const char* _k2)
{
    return strcmp(_k, _k2) == 0;
}

// ============================================================================
// Sprite registry initialization, loading, texture lifecycle, and cleanup
// ============================================================================

void Sprite_Init()
{
    if (g_SpriteItems.arr != NULL)
    {
        for (int i = 0; i < g_NumberOfSprites; ++i)
        {
            if (g_SpriteItems.arr[i] != NULL)
            {
                delete g_SpriteItems.arr[i];
            }
            g_SpriteItems.arr[i] = NULL;
            MemoryManager::Free((void*)g_SpriteNames[i]);
            g_SpriteNames[i] = NULL;
        }
        MemoryManager::Free(g_SpriteItems.arr);
        g_SpriteItems.arr = NULL;
        MemoryManager::Free(g_SpriteNames);
        g_SpriteNames = NULL;
        g_NumberOfSprites = 0;
    }

    g_spriteLookup.Clear();
    g_spriteLookup.Init();
}

bool Sprite_Load(CStream* str)
{
    Sprite_Init();

    int ver = str->ReadInteger();
    if ((ver != 400) && (ver != 800))
    {
        return false;
    }

    g_NumberOfSprites = str->ReadInteger();
    MemoryManager::SetLength((void**)&g_SpriteItems.arr, (int)(sizeof(CSprite*) * g_NumberOfSprites));
    g_SpriteItems.length = g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteNames, (int)(sizeof(String) * g_NumberOfSprites));

    for (int i = 0; i < g_NumberOfSprites; ++i)
    {
        CStream* s = (ver == 800) ? str->ReadCompressedStream() : str;
        bool exists = s->ReadBoolean();
        g_SpriteItems.arr[i] = NULL;
        g_SpriteNames[i] = NULL;

        if (exists)
        {
            s->ReadString(g_SpriteNames[i]);
            g_SpriteItems.arr[i] = new CSprite();
            g_SpriteItems.arr[i]->m_index = i;
            g_SpriteItems.arr[i]->m_name = g_SpriteNames[i];
            g_spriteLookup.Insert(g_SpriteNames[i], i);

            if (!g_SpriteItems.arr[i]->LoadFromStream(s))
            {
                return false;
            }
        }

        if ((ver == 800) && (s != NULL))
        {
            delete s;
        }
    }

    return true;
}

bool Sprite_Load(uint8* _pData, int _size, uint8* _pBase)
{
    (void)_size;

    uint32* pOffsets = (uint32*)_pData;
    g_NumberOfSprites = (int)pOffsets[0];
    int count = g_NumberOfSprites;

    MemoryManager::SetLength((void**)&g_SpriteItems.arr, (int)(sizeof(CSprite*) * g_NumberOfSprites));
    g_SpriteItems.length = g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteNames, (int)(sizeof(String) * g_NumberOfSprites));

    for (int i = 0; i < count; ++i)
    {
        uint32 offset = pOffsets[i + 1];
        char* pNameCopy = NULL;
        CSprite* pSpr = NULL;

        if (offset != 0)
        {
            YYSprite* pYYSpr = (YYSprite*)(g_pWADBaseAddress + offset);
            if (pYYSpr != NULL)
            {
                pSpr = new CSprite();
                pSpr->LoadFromChunk(pYYSpr, _pBase);

                const char* pName = (pYYSpr->pName != 0) ? (const char*)(g_pWADBaseAddress + pYYSpr->pName) : NULL;
                size_t len = strlen(pName);
                pNameCopy = (char*)MemoryManager::Alloc((int)(len + 1), __FILE__, __LINE__, true);
                strcpy(pNameCopy, pName);

                g_spriteLookup.Insert(pNameCopy, i);
            }
        }

        if (g_SpriteNames[i] != NULL)
        {
            MemoryManager::Free((void*)g_SpriteNames[i]);
            g_SpriteNames[i] = NULL;
        }

        g_SpriteItems.arr[i] = pSpr;
        g_SpriteNames[i] = pNameCopy;
        if (g_SpriteItems.arr[i] != NULL)
        {
            g_SpriteItems.arr[i]->m_index = i;
            g_SpriteItems.arr[i]->m_name = g_SpriteNames[i];
        }
    }

    return true;
}

void Sprite_Free()
{
    for (int i = 0; i < g_NumberOfSprites; ++i)
    {
        if (g_SpriteItems.arr[i] != NULL)
        {
            delete g_SpriteItems.arr[i];
        }
    }

    g_NumberOfSprites = 0;
    MemoryManager::Free(g_SpriteItems.arr);
    g_SpriteItems.arr = NULL;
    g_SpriteItems.length = 0;
}

void Sprite_InitTextures()
{
    for (int i = 0; i < g_NumberOfSprites; ++i)
    {
        if (g_SpriteItems.arr[i] != NULL)
        {
            g_SpriteItems.arr[i]->InitTexture();
            g_SpriteItems.arr[i]->InitLocalTPE();
        }
    }
}

void Sprite_FreeTextures()
{
    for (int i = 0; i < g_NumberOfSprites; ++i)
    {
        if (g_SpriteItems.arr[i] != NULL)
        {
            g_SpriteItems.arr[i]->FreeTexture();
        }
    }
}

// ============================================================================
// Sprite registry queries
// ============================================================================

int Sprite_Number()
{
    return g_NumberOfSprites;
}

bool Sprite_Exists(int ind)
{
    if ((ind < 0) || (ind >= g_NumberOfSprites))
    {
        return false;
    }
    return g_SpriteItems.arr[ind] != NULL;
}

String Sprite_Name(int ind)
{
    if ((ind < 0) || (ind >= g_NumberOfSprites))
    {
        return "<undefined>";
    }
    if (g_SpriteItems.arr[ind] == NULL)
    {
        return "<undefined>";
    }
    return g_SpriteNames[ind];
}

int Sprite_Find(String name)
{
    int* pIndex = g_spriteLookup.Find(name);
    if (pIndex != NULL)
    {
        return *pIndex;
    }
    return -1;
}

CSprite* Sprite_Data(int ind)
{
    if ((ind < 0) || (ind >= g_NumberOfSprites))
    {
        return NULL;
    }
    return g_SpriteItems.arr[ind];
}

// ============================================================================
// Asynchronous HTTP sprite download callbacks
// ============================================================================

int ASYNCFunc_SpriteAdd(HTTP_REQ_CONTEXT* _pContext, void* _pData, int* _pMap)
{
    YYSpriteAsync* pAsync = (YYSpriteAsync*)_pData;
    int status = (_pContext->nDownloadOffset > 0) ? 0 : -1;

    *_pMap = CreateDsMap(
        4,
        "filename",    0.0,                           _pContext->pFilename,
        "id",          (double)pAsync->_spriteNumber, (const char*)NULL,
        "http_status", (double)_pContext->httpStatus, (const char*)NULL,
        "status",      (double)status,                (const char*)NULL
    );

    if ((_pContext->httpStatus == 200) && (_pContext->nDownloadOffset > 0))
    {
        CSprite* pSpr = g_SpriteItems.arr[pAsync->_spriteNumber];
        if (pSpr != NULL)
        {
            int flags = pAsync->_flags;
            bool precise     = (flags & 1) != 0;
            bool transparent = (flags & 2) != 0;
            bool smooth      = (flags & 4) != 0;
            bool usealpha    = !transparent;

            uint8* pBuf = (uint8*)_pContext->pDownloadBuffer;
            bool ok = false;

            if ((pBuf[0] == 0xFF) && (pBuf[1] == 0xD8) && (pBuf[2] == 0xFF))
            {
                ok = pSpr->LoadFromJPEGData(
                    _pContext->pDownloadBuffer,
                    _pContext->nDownloadOffset,
                    pAsync->_imgNumber,
                    precise, transparent, smooth,
                    pAsync->_xOff, pAsync->_yOff, usealpha);
            }

            if (!ok && (pBuf[0] == 'G') && (pBuf[1] == 'I') && (pBuf[2] == 'F') && (pBuf[3] == '8'))
            {
                ok = pSpr->LoadFromGIFData(
                    _pContext->pDownloadBuffer,
                    _pContext->nDownloadOffset,
                    pAsync->_imgNumber,
                    precise, transparent, smooth,
                    pAsync->_xOff, pAsync->_yOff, usealpha);
            }

            if (!ok && (pBuf[0] == 0x89) && (pBuf[1] == 'P') && (pBuf[2] == 'N') && (pBuf[3] == 'G'))
            {
                ok = pSpr->LoadFromPNGData(
                    _pContext->pDownloadBuffer,
                    _pContext->nDownloadOffset,
                    pAsync->_imgNumber,
                    precise, transparent, smooth,
                    pAsync->_xOff, pAsync->_yOff, usealpha);
            }

            if (!ok)
            {
                dbg_csol.Output("Failed to decode data in Sprite_Add %s\n", _pContext->pFilename);
            }

            int idx = pAsync->_spriteNumber;
            g_SpriteItems.arr[idx]->m_index = idx;
            g_SpriteItems.arr[idx]->m_name = g_SpriteNames[idx];
            MarkInstancesAsDirty(idx);
        }
    }

    return 60; // EVENT_OTHER_WEB_IMAGE_LOAD
}

void ASYNCFunc_SpriteCleanup(HTTP_REQ_CONTEXT* _pContext)
{
    if (_pContext->pPayload != NULL)
    {
        delete (YYSpriteAsync*)_pContext->pPayload;
    }
}

// ============================================================================
// Runtime sprite creation, replacement, deletion, duplication, and assignment
// ============================================================================

int Sprite_Add(String fname, int imgnumb, bool precise, bool transp, bool smooth, bool preload, int xorig, int yorig)
{
    if (fname == NULL)
    {
        return -1;
    }

    ++g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteItems.arr, (int)(sizeof(CSprite*) * g_NumberOfSprites));
    g_SpriteItems.length = g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteNames, (int)(sizeof(String) * g_NumberOfSprites));

    char nameBuf[256];
    snprintf(nameBuf, sizeof(nameBuf), "__newsprite%d", g_NumberOfSprites - 1);
    g_SpriteNames[g_NumberOfSprites - 1] = YYStrDup(nameBuf);

    g_SpriteItems.arr[g_NumberOfSprites - 1] = new CSprite();

    if ((strncmp("http://", fname, 7) == 0) || (strncmp("https://", fname, 8) == 0))
    {
        YYSpriteAsync* pAsync = new YYSpriteAsync();
        pAsync->_spriteNumber = g_NumberOfSprites - 1;
        pAsync->_imgNumber    = imgnumb;
        pAsync->_xOff         = xorig;
        pAsync->_yOff         = yorig;
        pAsync->_flags        = (precise ? 1 : 0) | (transp ? 2 : 0) | (smooth ? 4 : 0) | (preload ? 8 : 0);

        g_fHttpOutput = true;
        LoadSave::HTTP_Get(fname, 5, ASYNCFunc_SpriteAdd, ASYNCFunc_SpriteCleanup, pAsync);
    }
    else
    {
        char fullPath[1024];
        if (LoadSave::SaveFileExists(fname))
        {
            LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
        }
        else if (LoadSave::BundleFileExists(fname))
        {
            LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), fname);
        }
        else
        {
            --g_NumberOfSprites;
            return -1;
        }

        String ext = ExtractFileExt(fullPath);
        int isYYS = strcasecmp(ext, ".yys");
        MemoryManager::Free((void*)ext);

        if (isYYS != 0)
        {
            if (!g_SpriteItems.arr[g_NumberOfSprites - 1]->LoadFromFile(
                    fullPath, imgnumb, precise, transp, smooth, preload, xorig, yorig, !transp))
            {
                --g_NumberOfSprites;
                return -1;
            }
        }
        else
        {
            if (!g_SpriteItems.arr[g_NumberOfSprites - 1]->LoadFromYYSFile(fullPath, xorig, yorig))
            {
                --g_NumberOfSprites;
                return -1;
            }
        }

        g_SpriteItems.arr[g_NumberOfSprites - 1]->m_index = g_NumberOfSprites - 1;
        g_SpriteItems.arr[g_NumberOfSprites - 1]->m_name  = g_SpriteNames[g_NumberOfSprites - 1];
    }

    g_spriteLookup.Insert(g_SpriteNames[g_NumberOfSprites - 1], g_NumberOfSprites - 1);
    return g_NumberOfSprites - 1;
}

int Sprite_Add_BIN(void* _pBuff, int _w, int _h, int imgnumb, bool transp, bool smooth, int xorig, int yorig)
{
    ++g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteItems.arr, (int)(sizeof(CSprite*) * g_NumberOfSprites));
    g_SpriteItems.length = g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteNames, (int)(sizeof(String) * g_NumberOfSprites));

    char nameBuf[256];
    snprintf(nameBuf, sizeof(nameBuf), "__newsprite%d", g_NumberOfSprites - 1);
    g_SpriteNames[g_NumberOfSprites - 1] = YYStrDup(nameBuf);
    g_spriteLookup.Insert(g_SpriteNames[g_NumberOfSprites - 1], g_NumberOfSprites - 1);

    g_SpriteItems.arr[g_NumberOfSprites - 1] = new CSprite();

    if (g_SpriteItems.arr[g_NumberOfSprites - 1]->LoadFromData(
            _pBuff, _w, _h, imgnumb, transp, false, smooth, xorig, yorig, true))
    {
        g_SpriteItems.arr[g_NumberOfSprites - 1]->m_index = g_NumberOfSprites - 1;
        g_SpriteItems.arr[g_NumberOfSprites - 1]->m_name  = g_SpriteNames[g_NumberOfSprites - 1];
        return g_NumberOfSprites - 1;
    }

    --g_NumberOfSprites;
    return -1;
}

bool Sprite_Replace(int ind, String fname, int imgnumb, bool precise, bool transp, bool smooth, bool preload, int xorig, int yorig)
{
    if ((ind < 0) || (ind >= g_NumberOfSprites))
    {
        return false;
    }

    if ((strncmp("http://", fname, 7) == 0) || (strncmp("https://", fname, 8) == 0))
    {
        if (g_SpriteItems.arr[ind] == NULL)
        {
            g_SpriteItems.arr[ind] = new CSprite();
        }

        YYSpriteAsync* pAsync = new YYSpriteAsync();
        pAsync->_spriteNumber = ind;
        pAsync->_imgNumber    = imgnumb;
        pAsync->_xOff         = xorig;
        pAsync->_yOff         = yorig;
        pAsync->_flags        = (precise ? 1 : 0) | (transp ? 2 : 0) | (smooth ? 4 : 0) | (preload ? 8 : 0);

        g_fHttpOutput = true;
        LoadSave::HTTP_Get(fname, 5, ASYNCFunc_SpriteAdd, ASYNCFunc_SpriteCleanup, pAsync);
        return false;
    }

    char fullPath[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), fname);
    }
    else
    {
        return false;
    }

    if (g_SpriteItems.arr[ind] == NULL)
    {
        g_SpriteItems.arr[ind] = new CSprite();
    }

    bool res = g_SpriteItems.arr[ind]->LoadFromFile(
        fullPath, imgnumb, precise, transp, smooth, preload, xorig, yorig, !transp);

    g_SpriteItems.arr[ind]->m_index = ind;
    g_SpriteItems.arr[ind]->m_name  = g_SpriteNames[ind];
    g_spriteLookup.Insert(g_SpriteNames[ind], ind);
    MarkInstancesAsDirty(ind);

    return res;
}

int Sprite_Add_Alpha(String fname, int imgnumb, bool smooth, bool preload, int xorig, int yorig)
{
    char fullPath[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), fname);
    }
    else
    {
        return -1;
    }

    ++g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteItems.arr, (int)(sizeof(CSprite*) * g_NumberOfSprites));
    g_SpriteItems.length = g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteNames, (int)(sizeof(String) * g_NumberOfSprites));

    char nameBuf[256];
    snprintf(nameBuf, sizeof(nameBuf), "__newsprite%d", g_NumberOfSprites - 1);
    g_SpriteNames[g_NumberOfSprites - 1] = YYStrDup(nameBuf);
    g_spriteLookup.Insert(g_SpriteNames[g_NumberOfSprites - 1], g_NumberOfSprites - 1);

    g_SpriteItems.arr[g_NumberOfSprites - 1] = new CSprite();

    if (g_SpriteItems.arr[g_NumberOfSprites - 1]->LoadFromFile(
            fullPath, imgnumb, smooth, true, false, preload, xorig, yorig, true))
    {
        int newIdx = g_NumberOfSprites - 1;
        g_SpriteItems.arr[newIdx]->m_index = newIdx;
        g_SpriteItems.arr[newIdx]->m_name  = g_SpriteNames[newIdx];
        return newIdx;
    }

    --g_NumberOfSprites;
    return -1;
}

bool Sprite_Replace_Alpha(int ind, String fname, int imgnumb, bool smooth, bool preload, int xorig, int yorig)
{
    if ((ind < 0) || (ind >= g_NumberOfSprites))
    {
        return false;
    }

    char fullPath[1024];
    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), fname);
    }
    else
    {
        return false;
    }

    if (g_SpriteItems.arr[ind] == NULL)
    {
        g_SpriteItems.arr[ind] = new CSprite();
    }

    bool res = g_SpriteItems.arr[ind]->LoadFromFile(
        fullPath, imgnumb, smooth, true, false, preload, xorig, yorig, true);

    g_SpriteItems.arr[ind]->m_index = ind;
    g_SpriteItems.arr[ind]->m_name  = g_SpriteNames[ind];
    return res;
}

bool Sprite_Delete(int ind)
{
    if ((ind < 0) || (ind >= g_NumberOfSprites))
    {
        return false;
    }

    if (g_SpriteItems.arr[ind] == NULL)
    {
        return false;
    }

    g_SpriteItems.arr[ind]->Clear();
    if (g_SpriteItems.arr[ind] != NULL)
    {
        delete g_SpriteItems.arr[ind];
    }
    g_SpriteItems.arr[ind] = NULL;

    g_spriteLookup.Delete(g_SpriteNames[ind]);
    MemoryManager::Free((void*)g_SpriteNames[ind]);
    g_SpriteNames[ind] = NULL;

    return true;
}

int Sprite_Duplicate(int ind)
{
    if ((ind < 0) || (ind >= g_NumberOfSprites) || (g_SpriteItems.arr[ind] == NULL))
    {
        return -1;
    }

    ++g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteItems.arr, (int)(sizeof(CSprite*) * g_NumberOfSprites));
    g_SpriteItems.length = g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteNames, (int)(sizeof(String) * g_NumberOfSprites));

    int newIdx = g_NumberOfSprites - 1;

    char nameBuf[256];
    snprintf(nameBuf, sizeof(nameBuf), "__newsprite%d", newIdx);
    g_SpriteNames[newIdx] = YYStrDup(nameBuf);
    g_spriteLookup.Insert(g_SpriteNames[newIdx], newIdx);

    g_SpriteItems.arr[newIdx] = new CSprite();
    g_SpriteItems.arr[newIdx]->Assign(g_SpriteItems.arr[ind]);

    if ((g_SpriteItems.arr[newIdx]->i_bitmaps.length == 0) && g_SpriteItems.arr[newIdx]->GenerateBitmapData())
    {
        YYTPageEntry* pOrigTPEs = NULL;
        CSprite* pSpr = g_SpriteItems.arr[newIdx];

        if ((pSpr->i_ppTPE != NULL) && (pSpr->i_numb > 0))
        {
            pOrigTPEs = (YYTPageEntry*)MemoryManager::Alloc(
                (int)(sizeof(YYTPageEntry) * pSpr->i_numb), __FILE__, __LINE__, true);

            for (int i = 0; i < g_SpriteItems.arr[newIdx]->i_numb; ++i)
            {
                pOrigTPEs[i] = *g_SpriteItems.arr[newIdx]->i_ppTPE[i];
            }

            if (!g_SpriteItems.arr[newIdx]->i_localTPE)
            {
                g_SpriteItems.arr[newIdx]->i_ppTPE = NULL;
            }
        }

        g_SpriteItems.arr[newIdx]->InitTexture();
        g_SpriteItems.arr[newIdx]->InitLocalTPE();

        if ((pOrigTPEs != NULL) && (g_SpriteItems.arr[newIdx]->i_ppTPE != NULL))
        {
            for (int i = 0; i < g_SpriteItems.arr[newIdx]->i_numb; ++i)
            {
                YYTPageEntry* pTPE = g_SpriteItems.arr[newIdx]->i_ppTPE[i];
                int scale = (int)((float)pOrigTPEs[i].CropWidth / (float)pOrigTPEs[i].w);
                pTPE->CropWidth  = (int16)(scale * pTPE->CropWidth);
                pTPE->CropHeight = (int16)(scale * pTPE->CropHeight);
                pTPE->ow         = pTPE->CropWidth;
                pTPE->oh         = pTPE->CropHeight;
            }
        }

        MemoryManager::Free(pOrigTPEs);
    }

    g_SpriteItems.arr[newIdx]->m_index = newIdx;
    g_SpriteItems.arr[newIdx]->m_name  = g_SpriteNames[newIdx];
    return newIdx;
}

bool Sprite_Assign(int ind, int source)
{
    if ((source < 0) || (source >= g_NumberOfSprites))
    {
        return false;
    }

    if ((g_SpriteItems.arr[source] == NULL) && ((ind < 0) || (ind >= g_NumberOfSprites)))
    {
        return false;
    }

    if (g_SpriteItems.arr[ind] == NULL)
    {
        g_SpriteItems.arr[ind] = new CSprite();
    }

    g_SpriteItems.arr[ind]->Assign(g_SpriteItems.arr[source]);
    g_SpriteItems.arr[ind]->m_index = ind;
    g_SpriteItems.arr[ind]->m_name  = g_SpriteNames[ind];
    return true;
}

int Sprite_AddEmpty()
{
    ++g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteItems.arr, (int)(sizeof(CSprite*) * g_NumberOfSprites));
    g_SpriteItems.length = g_NumberOfSprites;
    MemoryManager::SetLength((void**)&g_SpriteNames, (int)(sizeof(String) * g_NumberOfSprites));

    int newIdx = g_NumberOfSprites - 1;

    char nameBuf[256];
    snprintf(nameBuf, sizeof(nameBuf), "__newsprite%d", newIdx);
    g_SpriteNames[newIdx] = YYStrDup(nameBuf);
    g_spriteLookup.Insert(g_SpriteNames[newIdx], newIdx);

    g_SpriteItems.arr[newIdx] = new CSprite();
    g_SpriteItems.arr[newIdx]->m_index = newIdx;
    g_SpriteItems.arr[newIdx]->m_name  = g_SpriteNames[newIdx];
    return newIdx;
}

void FINALIZE_Sprite_Main()
{
    for (int i = 0; i < g_NumberOfSprites; ++i)
    {
        if (g_SpriteNames[i] != NULL)
        {
            MemoryManager::Free((void*)g_SpriteNames[i]);
            g_SpriteNames[i] = NULL;
        }
    }

    MemoryManager::Free(g_SpriteNames);
    g_SpriteNames = NULL;

    Sprite_FreeTextures();
    Sprite_Free();
}
