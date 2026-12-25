// ============================================================================
// Files/Background/Background_Class.cpp
// ============================================================================

#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Platform/IBitmap.h"
#include "Files/Background/Background_Class.h"


#include "Files/Runner/YYFile.h"


#include "Files/Graphics/Graphics_Bitmap32.h"


#include "Files/Graphics/Graphics_Texture.h"


#include "Files/Graphics_API/Graphics.h"


#include "Files/IO/LoadSave.h"


extern unsigned char* ReadPNGFile(void* _pData, int _size, int* _pWidth, int* _pHeight, bool _premultiply);
extern void           FreePNGFile();
extern unsigned char* ReadJPEGFile(void* _pData, int _size, int* _pWidth, int* _pHeight, bool _premultiply);
extern unsigned char* ReadGIFFile(void* _pData, int _size, int* _pWidth, int* _pHeight, bool _premultiply);
extern bool           g_isZeus;

// ============================================================================
// CBackground implementation
// ============================================================================

CBackground::CBackground()
{
    i_tex         = -1;
    i_localTPE    = false;
    i_bitmap      = NULL;
    i_h           = 0;
    i_w           = 0;
    i_preload     = false;
    i_transp      = false;
    i_smooth      = false;
    i_pTPE        = NULL;
    i_tileheight  = 0;
    i_tilewidth   = 0;
    i_tilevsep    = 0;
    i_tilehsep    = 0;
    i_tilecolumns = 0;
}

CBackground::~CBackground()
{
    Clear();
}

void CBackground::Free()
{
    delete this;
}

int CBackground::GetWidth()
{
    return i_w;
}

int CBackground::GetHeight()
{
    return i_h;
}

bool CBackground::GetTransparent()
{
    return i_transp;
}

bool CBackground::Smooth()
{
    return i_smooth;
}

bool CBackground::GetPreload()
{
    return i_preload;
}

void CBackground::Clear()
{
    if (i_bitmap != NULL)
    {
        delete i_bitmap;
    }
    i_bitmap  = NULL;
    i_h       = 0;
    i_w       = 0;
    i_preload = false;
    i_transp  = false;
    i_smooth  = false;

    if (i_pTPE != NULL && i_localTPE)
    {
        MemoryManager::Free(i_pTPE);
        i_localTPE = false;
    }
    i_pTPE = NULL;

    FreeTexture();

    i_tileheight  = 0;
    i_tilewidth   = 0;
    i_tilevsep    = 0;
    i_tilehsep    = 0;
    i_tilecolumns = 0;
}

void CBackground::InitTexture()
{
    FreeTexture();
    i_tex = GR_Texture_Create_Direct(i_bitmap);
    if (i_preload)
    {
        GR_Texture_Preload(i_tex);
    }
}

void CBackground::FreeTexture()
{
    if (i_tex >= 0)
    {
        GR_Texture_Free(i_tex);
    }
    i_tex = -1;
}

intptr_t CBackground::GetTexture()
{
    if (i_pTPE != NULL)
    {
        return (intptr_t)i_pTPE;
    }
    return (intptr_t)i_tex;
}

void CBackground::InitLocalTPE()
{
    if (i_pTPE != NULL)
    {
        if (!i_localTPE)
        {
            return;
        }
        MemoryManager::Free(i_pTPE);
        i_pTPE = NULL;
    }

    i_pTPE = (YYTPageEntry*)MemoryManager::Alloc(sizeof(YYTPageEntry), __FILE__, __LINE__, true);
    i_pTPE->x          = 0;
    i_pTPE->y          = 0;
    i_pTPE->w          = (int16)i_bitmap->GetWidth();
    i_pTPE->h          = (int16)i_bitmap->GetHeight();
    i_pTPE->XOffset    = 0;
    i_pTPE->YOffset    = 0;
    i_pTPE->CropWidth  = i_pTPE->w;
    i_pTPE->CropHeight = i_pTPE->h;
    i_pTPE->ow         = i_pTPE->w;
    i_pTPE->oh         = i_pTPE->h;
    i_pTPE->tp         = (int16)i_tex;
    i_localTPE         = true;
}

bool CBackground::LoadFromFile(String fname, bool transp, bool smooth, bool preload, bool usealpha)
{
    int   size  = 0;
    char* pData = NULL;

    if (LoadSave::SaveFileExists(fname))
    {
        pData = LoadSave::ReadSaveFile(fname, &size);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        pData = LoadSave::ReadBundleFile(fname, &size);
    }

    FreeTexture();
    if (pData != NULL)
    {
        LoadFromFileData(fname, pData, size, transp, smooth, preload, usealpha);
    }
    MemoryManager::Free(pData);
    return true;
}

bool CBackground::LoadFromData(void* pData, int w, int h, bool transp, bool smooth, bool preload, bool usealpha)
{
    IBitmapLoader* pLoader = IBitmapLoader::Create(pData, w, h);
    IBitmap*       pBmp    = pLoader->Create(0);
    CreateFromBitmap(pBmp, transp, smooth, preload, usealpha);
    if (pBmp != NULL)
    {
        delete pBmp;
    }
    if (pLoader != NULL)
    {
        delete pLoader;
    }
    return true;
}

bool CBackground::LoadFromPNGData(void* pData, int size, bool transp, bool smooth, bool preload, bool usealpha)
{
    int w = 0;
    int h = 0;
    unsigned char* pPixels = ReadPNGFile(pData, size, &w, &h, false);
    IBitmapLoader* pLoader = IBitmapLoader::Create(pPixels, w, h);
    IBitmap*       pBmp    = pLoader->Create(0);
    CreateFromBitmap(pBmp, transp, smooth, preload, usealpha);
    if (pBmp != NULL)
    {
        delete pBmp;
    }
    if (pLoader != NULL)
    {
        delete pLoader;
    }
    FreePNGFile();
    return true;
}

bool CBackground::LoadFromJPEGData(void* pData, int size, bool transp, bool smooth, bool preload, bool usealpha)
{
    int w = 0;
    int h = 0;
    unsigned char* pPixels = ReadJPEGFile(pData, size, &w, &h, false);
    if (pPixels == NULL)
    {
        return false;
    }

    IBitmapLoader* pLoader = IBitmapLoader::Create(pPixels, w, h);
    IBitmap*       pBmp    = pLoader->Create(0);
    CreateFromBitmap(pBmp, transp, smooth, preload, usealpha);
    if (pBmp != NULL)
    {
        delete pBmp;
    }
    if (pLoader != NULL)
    {
        delete pLoader;
    }
    MemoryManager::Free(pPixels);
    return true;
}

bool CBackground::LoadFromGIFData(void* pData, int size, bool transp, bool smooth, bool preload, bool usealpha)
{
    int w = 0;
    int h = 0;
    unsigned char* pPixels = ReadGIFFile(pData, size, &w, &h, false);
    if (pPixels == NULL)
    {
        return false;
    }

    IBitmapLoader* pLoader = IBitmapLoader::Create(pPixels, w, h);
    IBitmap*       pBmp    = pLoader->Create(0);
    CreateFromBitmap(pBmp, transp, smooth, preload, usealpha);
    if (pBmp != NULL)
    {
        delete pBmp;
    }
    if (pLoader != NULL)
    {
        delete pLoader;
    }
    MemoryManager::Free(pPixels);
    return true;
}

bool CBackground::LoadFromFileData(const char* _pFilename, void* _pData, int size, bool transp, bool smooth, bool preload, bool usealpha)
{
    const uint8* pBytes = (const uint8*)_pData;

    // JPEG magic: FF D8 FF
    if (pBytes[0] == 0xFF && pBytes[1] == 0xD8 && pBytes[2] == 0xFF)
    {
        if (LoadFromJPEGData(_pData, size, transp, smooth, preload, usealpha))
        {
            return true;
        }
    }

    // GIF magic: "GIF8"
    if (pBytes[0] == 'G' && pBytes[1] == 'I' && pBytes[2] == 'F' && pBytes[3] == '8')
    {
        if (LoadFromGIFData(_pData, size, transp, smooth, preload, usealpha))
        {
            return true;
        }
    }

    // PNG magic: 89 50 4E 47
    if (pBytes[0] == 0x89 && pBytes[1] == 'P' && pBytes[2] == 'N' && pBytes[3] == 'G')
    {
        return LoadFromPNGData(_pData, size, transp, smooth, preload, usealpha);
    }

    dbg_csol.Output("Failed to decode background data in %s\n", _pFilename);
    return false;
}

bool CBackground::LoadFromChunk(YYBackground* _pBack, uint8* _pBase)
{
    (void)_pBase;

    Clear();

    YYTPageEntry* pTPE = (_pBack->pTPE != 0)
        ? (YYTPageEntry*)(g_pWADBaseAddress + _pBack->pTPE)
        : NULL;

    if (pTPE != NULL)
    {
        i_w = pTPE->ow;
        i_h = pTPE->oh;
    }
    else
    {
        i_w = 0;
        i_h = 0;
    }

    i_transp  = (_pBack->transparent != 0);
    i_smooth  = (_pBack->smooth != 0);
    i_preload = (_pBack->preload != 0);
    i_bitmap  = NULL;
    i_pTPE    = pTPE;

    if (g_isZeus)
    {
        YYBackground2* pBack2 = (YYBackground2*)_pBack;
        if (pBack2->version >= 2)
        {
            i_tilewidth          = pBack2->tilewidth;
            i_tileheight         = pBack2->tileheight;
            i_tilehsep           = pBack2->tilehsep;
            i_tilevsep           = pBack2->tilevsep;
            i_tilecolumns        = pBack2->tilecolumns;
            i_frames             = pBack2->frames;
            i_tilecount          = pBack2->tilecount;
            i_framelength_micros = pBack2->framelength_micros;
            i_pFrameData         = (unsigned int*)(pBack2 + 1);
        }
    }

    return true;
}

void CBackground::CreateFromBitmap(IBitmap* bbb, bool transp, bool smooth, bool preload, bool usealpha)
{
    Clear();

    i_transp  = transp;
    i_smooth  = smooth;
    i_preload = preload;
    i_w       = bbb->GetWidth();
    i_h       = bbb->GetHeight();

    int      maxSize   = (int)Graphics::GetMaxTextureSize();
    IBitmap* pFallback = NULL;
    IBitmap* pSrc      = bbb;

    if (i_w > maxSize || i_h > maxSize)
    {
        dbg_csol.Output("Error creating background: image width or height exceeds maximum texture size of %d\n", maxSize);
        if (i_w > maxSize) i_w = maxSize;
        if (i_h > maxSize) i_h = maxSize;

        CBitmap32* pTmp = new CBitmap32(i_w, i_h, 0xFF0000FFu);
        pFallback = pTmp->CreateBitmap32();
        delete pTmp;
        pSrc = pFallback;
    }

    if (i_bitmap != NULL)
    {
        delete i_bitmap;
    }

    if (usealpha)
    {
        i_bitmap = new CBitmap32(pSrc, i_transp, i_smooth, 0);
    }
    else
    {
        i_bitmap = new CBitmap32(pSrc, i_transp, i_smooth);
    }

    if (pFallback != NULL)
    {
        delete pFallback;
    }

    InitTexture();
    InitLocalTPE();
}

void CBackground::CreateColor(int w, int h, TColor col, bool preload)
{
    Clear();

    i_transp  = false;
    i_smooth  = false;
    i_preload = preload;
    i_w       = w;
    i_h       = h;

    if (i_bitmap != NULL)
    {
        delete i_bitmap;
    }
    i_bitmap = new CBitmap32(w, h, col);

    InitTexture();
    InitLocalTPE();
}

void CBackground::CreateGradient(int w, int h, TColor col1, TColor col2, int kind, bool preload)
{
    Clear();

    i_transp  = false;
    i_smooth  = false;
    i_preload = preload;
    i_w       = w;
    i_h       = h;

    if (i_bitmap != NULL)
    {
        delete i_bitmap;
    }
    i_bitmap = new CBitmap32(w, h, col1, col2, kind);

    InitTexture();
    InitLocalTPE();
}

void CBackground::SetAlphaFromBackground(CBackground* back)
{
    if (i_bitmap != NULL && back->i_bitmap != NULL)
    {
        i_bitmap->SetAlphaFromBitmap(back->i_bitmap);
        InitTexture();
        InitLocalTPE();
    }
    else
    {
        dbg_csol.Output("Both bitmaps need to be duplicated first\n");
    }
}

bool CBackground::GenerateBitmapData()
{
    if (i_bitmap != NULL)
    {
        return false;
    }

    unsigned char* pPixels = Graphics::Texture_GrabRect(
        tex_textures.arr[i_pTPE->tp]->tex,
        i_pTPE->x,
        i_pTPE->y,
        i_pTPE->w,
        i_pTPE->h);
    if (pPixels == NULL)
    {
        return false;
    }

    int scale = (int)((float)i_pTPE->CropWidth / (float)i_pTPE->w);

    IBitmap* pBmp = IBitmap::Create();
    pBmp->SetPixelFormat(pf32bit);
    pBmp->SetWidth(i_pTPE->ow / scale);
    pBmp->SetHeight(i_pTPE->oh / scale);

    int   stride   = 0;
    void* pScan    = NULL;
    void* pToken   = pBmp->LockBits(0, &pScan, &stride);
    memset(pScan, 0, stride * pBmp->GetHeight());

    unsigned char* pDst = (unsigned char*)pScan + (i_pTPE->XOffset / scale) * 4 + stride * (i_pTPE->YOffset / scale);
    unsigned char* pSrc = pPixels;
    for (int y = 0; y < i_pTPE->h; ++y)
    {
        memcpy(pDst, pSrc, (size_t)(i_pTPE->w * 4));
        pDst += stride;
        pSrc += i_pTPE->w * 4;
    }

    pBmp->UnlockBits(pToken);
    MemoryManager::Free(pPixels);

    i_bitmap = new CBitmap32(pBmp, false, false, 0);
    if (pBmp != NULL)
    {
        delete pBmp;
    }

    if (i_pTPE != NULL)
    {
        if (!i_localTPE)
        {
            i_pTPE = NULL;
        }
        InitTexture();
        InitLocalTPE();
        if (i_pTPE != NULL)
        {
            i_pTPE->CropWidth  = (int16)(i_pTPE->CropWidth * scale);
            i_pTPE->CropHeight = (int16)(i_pTPE->CropHeight * scale);
            i_pTPE->ow         = i_pTPE->CropWidth;
            i_pTPE->oh         = i_pTPE->CropHeight;
        }
    }
    else
    {
        InitTexture();
        InitLocalTPE();
    }

    return true;
}

void CBackground::DrawSimple(float x, float y)
{
    if (i_pTPE != NULL)
    {
        GR_Texture_Draw_Simple(i_pTPE, x, y);
    }
    else
    {
        GR_Texture_Draw_Simple(i_tex, x, y);
    }
}

void CBackground::Draw(float x, float y, float xscale, float yscale, float angle, uint32 color, float alpha)
{
    float rad = (angle * 3.1415927f) / 180.0f;
    if (i_pTPE != NULL)
    {
        GR_Texture_Draw(i_pTPE, 0.0f, 0.0f, x, y, xscale, yscale, rad, color, alpha);
    }
    else
    {
        GR_Texture_Draw(i_tex, 0.0f, 0.0f, x, y, xscale, yscale, rad, color, alpha);
    }
}

void CBackground::DrawStretched(float x, float y, float w, float h, uint32 color, float alpha)
{
    if (w > 0.0f && h > 0.0f && i_w > 0 && i_h > 0)
    {
        float xscale = w / (float)i_w;
        float yscale = h / (float)i_h;
        if (i_pTPE != NULL)
        {
            GR_Texture_Draw(i_pTPE, 0.0f, 0.0f, x, y, xscale, yscale, 0.0f, color, alpha);
        }
        else
        {
            GR_Texture_Draw(i_tex, 0.0f, 0.0f, x, y, xscale, yscale, 0.0f, color, alpha);
        }
    }
}

void CBackground::DrawPart(float xo, float yo, float w, float h, float x, float y, float xscale, float yscale, uint32 color, float alpha)
{
    if (i_pTPE != NULL)
    {
        GR_Texture_Draw_Part(i_pTPE, xo, yo, w, h, x, y, xscale, yscale, 0.0f, color, alpha);
    }
    else
    {
        GR_Texture_Draw_Part(i_tex, xo, yo, w, h, x, y, xscale, yscale, 0.0f, color, alpha);
    }
}

void CBackground::DrawGeneral(float xo, float yo, float w, float h, float x, float y, float xscale, float yscale, float angle, uint32 c1, uint32 c2, uint32 c3, uint32 c4, float alpha)
{
    float rad = (angle * 3.1415927f) / 180.0f;
    if (i_pTPE != NULL)
    {
        GR_Texture_Draw_Part_Color(i_pTPE, xo, yo, w, h, x, y, xscale, yscale, rad, c1, c2, c3, c4, alpha);
    }
    else
    {
        GR_Texture_Draw_Part_Color(i_tex, xo, yo, w, h, x, y, xscale, yscale, rad, c1, c2, c3, c4, alpha);
    }
}

void CBackground::DrawTiled(float x, float y, float xscale, float yscale, bool htiled, bool vtiled, float xr, float yr, float wr, float hr, uint32 color, float alpha)
{
    if (i_pTPE != NULL)
    {
        GR_Texture_Draw_Tiled(i_pTPE, 0.0f, 0.0f, x, y, xscale, yscale, htiled, vtiled, xr, yr, wr, hr, color, alpha);
    }
    else
    {
        GR_Texture_Draw_Tiled(i_tex, 0.0f, 0.0f, x, y, xscale, yscale, htiled, vtiled, xr, yr, wr, hr, color, alpha);
    }
}

void CBackground::Assign(CBackground* back)
{
    Clear();

    i_w       = back->i_w;
    i_h       = back->i_h;
    i_transp  = back->i_transp;
    i_smooth  = back->i_smooth;
    i_preload = back->i_preload;

    if (!back->i_localTPE)
    {
        i_pTPE     = back->i_pTPE;
        i_localTPE = false;
    }

    if (back->i_bitmap != NULL)
    {
        if (i_bitmap != NULL)
        {
            delete i_bitmap;
        }
        i_bitmap = new CBitmap32(back->i_bitmap);
        if (i_tex >= 0)
        {
            GR_Texture_Free(i_tex);
        }
    }

    i_tex = -1;
    i_tex = GR_Texture_Create_Direct(i_bitmap);
    if (i_preload)
    {
        GR_Texture_Preload(i_tex);
    }

    if (back->i_pTPE == NULL || back->i_localTPE)
    {
        InitLocalTPE();
    }
}

IBitmap* CBackground::GetBitmap24()
{
    if (i_bitmap != NULL)
    {
        return i_bitmap->CreateBitmap24();
    }
    return NULL;
}
