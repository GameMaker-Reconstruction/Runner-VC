// ============================================================================
// Files/Graphics/Graphics_Texture.cpp
// Texture registry (tex_textures), texture creation/upload/destruction,
// 2D textured quad and tiled rendering, Graphics::TextureFlush, and WAD
// embedded image table loading/lookup.
// ============================================================================

#include <math.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Hash.h"
#include "Files/Base/Common.h"
#include "Files/Font/Font_Class.h"
#include "Files/Platform/IBitmap.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Run/Run_Global.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Runner/YYFile.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Graphics/Graphics_Surface.h"
#include "Files/Graphics/Graphics_Texture.h"


#include "Files/Graphics_API/Texture.h"

#include "Files/Graphics_API/Graphics.h"

#include "Files/Graphics_API/VertexFormats.h"

#include "Files/Graphics/Graphics_Bitmap32.h"

// ============================================================================
// External helpers & globals
// ============================================================================

extern float GR_Depth;
extern float GR_Draw_Get_Alpha();

// ============================================================================
// File-scope exported globals (Graphics_Texture.cpp:40-46, 1997-1998)
// ============================================================================

DynamicArrayOfRTexture tex_textures                = { 0, NULL };
int                    tex_numb                    = 0;
int                    g_DefaultTextureStage       = 0;
bool                   g_createsurfacedepthbuffers = true;
EmbeddedImage*         g_EmbeddedImages            = NULL;
int                    g_NumEmbeddedImages         = 0;

// ============================================================================
// Internal helper for alpha-to-byte clamping
// ============================================================================

static inline unsigned int PackAlphaByte(float _alpha)
{
    int a = (int)(_alpha * 255.0f);
    if (a > 255)
    {
        return 0xFF000000u;
    }
    if (a < 0)
    {
        return 0u;
    }
    return ((unsigned int)a) << 24;
}

static inline unsigned int PackTexColor(TColor _col, unsigned int _alphaShifted)
{
#if defined(_WIN32)
    return _alphaShifted | ((_col & 0x0000FFu) << 16) | (_col & 0x00FF00u) | ((_col >> 16) & 0x0000FFu);
#else
    return _alphaShifted | (_col & 0x00FFFFFFu);
#endif
}

static inline unsigned int PackAlphaRound(float _alpha)
{
    float v = _alpha * 255.0f;
    double clamped = 0.0;
    if (v >= 0.0f)
    {
        clamped = (v <= 255.0f) ? (double)v : 255.0;
    }
    return (unsigned int)lrint(clamped);
}

// ============================================================================
// Texture allocation & lifecycle (Graphics_Texture.cpp:57-664)
// ============================================================================

int AllocTexture()
{
    int id = 0;
    while (id < tex_numb)
    {
        if (!tex_textures.arr[id]->used)
        {
            return id;
        }
        ++id;
    }

    int newId = tex_numb;
    MemoryManager::SetLength((void**)&tex_textures.arr, (size_t)(tex_numb + 1) * sizeof(RTexture*));
    tex_textures.length = ++tex_numb;
    tex_textures.arr[tex_numb - 1] = (RTexture*)MemoryManager::Alloc(
        sizeof(RTexture), "Files/Graphics/Graphics_Texture.cpp", 77, true);
    return newId;
}

int GR_Texture_Create_Empty(int w, int h, bool rendertarget, bool rendertargetlinear, int channels)
{
    int id = AllocTexture();

    int flags = eTextureFlags_NoFlags;
    if (rendertarget)
    {
        flags |= eTextureFlags_RenderTarget;
        if (g_createsurfacedepthbuffers)
        {
            flags |= eTextureFlags_DepthBuffer;
        }
        if (rendertargetlinear)
        {
            flags |= eTextureFlags_RenderTargetLinear;
        }
    }

    eTextureFormat fmt = eTextureFormat_A8R8G8B8;
    if (channels == 1)
    {
        fmt = eTextureFormat_R8;
    }
    else if (channels == 2)
    {
        fmt = eTextureFormat_R8G8;
    }

    Texture* pTex = (Texture*)Graphics::CreateTexture(w, h, 1, (eTextureFlags)flags, fmt);
    RTexture* pRT = tex_textures.arr[id];
    pRT->used = true;
    pRT->w    = (short)w;
    pRT->h    = (short)h;
    if (pTex != NULL)
    {
        pRT->wt = 1.0f / (float)pTex->width;
        pRT->ht = 1.0f / (float)pTex->height;
    }
    else
    {
        pRT->wt = 1.0f;
        pRT->ht = 1.0f;
    }
    pRT->tex = pTex;
    return id;
}

int GR_Texture_Create_From_File(uint8* _pF, uint32 _sz)
{
    int id = AllocTexture();
    ImageInfo info;
    void* pTex = Graphics::CreateTextureFromFile(_pF, _sz, &info, eTextureFormat_A8R8G8B8, false);

    RTexture* pRT = tex_textures.arr[id];
    pRT->used = true;
    pRT->w    = (short)info.width;
    pRT->h    = (short)info.height;
    pRT->wt   = 1.0f / (float)info.width;
    pRT->ht   = 1.0f / (float)info.height;
    pRT->tex  = pTex;
    return id;
}

int GR_Texture_Add(void* _pTexture, int _w, int _h)
{
    int id = AllocTexture();
    RTexture* pRT = tex_textures.arr[id];
    pRT->used = true;
    pRT->w    = (short)_w;
    pRT->h    = (short)_h;
    pRT->wt   = 1.0f / (float)_w;
    pRT->ht   = 1.0f / (float)_h;
    pRT->tex  = _pTexture;
    return id;
}

int GR_Texture_Create_And_Fill(int w, int h, uint8* _pF, uint32 _sz)
{
    int id = AllocTexture();
    ImageInfo info;
    void* pTex = NULL;
    if ((uint32)(4 * w * h) == _sz)
    {
        pTex = Graphics::CreateTextureFromData(_pF, w, h, &info, eTextureFormat_A8R8G8B8);
    }
    else
    {
        pTex = Graphics::CreateTextureFromFile(_pF, _sz, &info, eTextureFormat_A8R8G8B8, false);
    }

    RTexture* pRT = tex_textures.arr[id];
    pRT->used = true;
    pRT->w    = (short)w;
    pRT->h    = (short)h;
    pRT->wt   = 1.0f / (float)info.width;
    pRT->ht   = 1.0f / (float)info.height;
    pRT->tex  = pTex;
    return id;
}

int GR_Texture_Create(uint8* _pF, uint32 _sz, bool _rendertarget, bool _allowScaling)
{
    (void)_rendertarget;
    int id = AllocTexture();
    ImageInfo info;
    void* pTex = Graphics::CreateTextureFromFile(_pF, _sz, &info, eTextureFormat_A8R8G8B8, _allowScaling);

    RTexture* pRT = tex_textures.arr[id];
    pRT->used = true;
    pRT->w    = (short)info.width;
    pRT->h    = (short)info.height;
    pRT->wt   = 1.0f / (float)info.width;
    pRT->ht   = 1.0f / (float)info.height;
    pRT->tex  = pTex;
    return id;
}

bool GR_Texture_Fill(int id, PDWordArray buf)
{
    RTexture* pRT = tex_textures.arr[id];
    return Graphics::CopySurface(pRT->tex, 0, pRT->w, pRT->h, buf->arr);
}

void GR_Texture_Init()
{
    if (tex_textures.arr != NULL)
    {
        for (int i = 0; i < tex_textures.length; ++i)
        {
            MemoryManager::Free(tex_textures.arr[i]);
            tex_textures.arr[i] = NULL;
        }
        MemoryManager::Free(tex_textures.arr);
        tex_textures.arr = NULL;
    }
    tex_textures.length = 0;
    tex_numb            = 0;
}

void GR_Texture_End()
{
    for (int i = 0; i < tex_numb; ++i)
    {
        GR_Texture_Free(i);
    }
    GR_Texture_Init();
    g_surfaces.Clear();
}

void GR_Texture_Free(int id)
{
    if ((id >= 0) && (id < tex_numb))
    {
        RTexture* pRT = tex_textures.arr[id];
        if (pRT->used)
        {
            if (pRT->tex != NULL)
            {
                Graphics::FreeTexture(pRT->tex);
                tex_textures.arr[id]->tex = NULL;
                pRT = tex_textures.arr[id];
            }
            pRT->used = false;
        }
    }
}

bool GR_Texture_Exists(int id)
{
    if ((id >= 0) && (id < tex_numb))
    {
        return tex_textures.arr[id]->used;
    }
    return false;
}

int GR_Texture_Create_Direct(CBitmap32* bb32)
{
    if (bb32 == NULL)
    {
        return -1;
    }
    int    w     = bb32->GetWidth();
    int    h     = bb32->GetHeight();
    uint8* pData = (uint8*)bb32->GetData()->arr;
    int    w2    = bb32->GetWidth();
    int    h2    = bb32->GetHeight();
    return GR_Texture_Create_And_Fill(w, h, pData, (uint32)(4 * w2 * h2));
}

int GR_Texture_Create_Bytes(int w, int h, DynamicArrayOfByte* buf)
{
    uint32* pPixels = (uint32*)MemoryManager::Alloc(
        (size_t)(4 * w * h), "Files/Graphics/Graphics_Texture.cpp", 477, true);

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            uint32 alpha = (uint32)buf->arr[y * w + x];
            pPixels[y * w + x] = (alpha << 24) | 0x00FFFFFFu;
        }
    }

    int id = GR_Texture_Create_Empty(w, h, false, false, 4);
    int result = id;
    RTexture* pRT = tex_textures.arr[id];
    if (!Graphics::CopySurface(pRT->tex, 0, pRT->w, pRT->h, pPixels))
    {
        GR_Texture_Free(id);
        result = -1;
    }
    MemoryManager::Free(pPixels);
    return result;
}

int GR_Texture_Create_Bitmap(IBitmap* bbb, bool masked, bool smooth)
{
    if (bbb == NULL)
    {
        return -1;
    }

    CBitmap32* pBmp = new CBitmap32(bbb, masked, smooth);
    int    w     = pBmp->GetWidth();
    int    h     = pBmp->GetHeight();
    // Preserves exact GMS 1.4.9999 binary call site (passes PDWordArray cast to uint8*)
    uint8* pData = (uint8*)pBmp->GetData();
    int    w2    = pBmp->GetWidth();
    int    h2    = pBmp->GetHeight();
    int    id    = GR_Texture_Create_And_Fill(w, h, pData, (uint32)(4 * w2 * h2));
    delete pBmp;
    return id;
}

float GR_Texture_Get_Width(int id)
{
    if ((id >= 0) && (id < tex_numb))
    {
        RTexture* pRT = tex_textures.arr[id];
        if (pRT->used)
        {
            return (float)pRT->w * pRT->wt;
        }
    }
    return 1.0f;
}

float GR_Texture_Get_Height(int id)
{
    if ((id >= 0) && (id < tex_numb))
    {
        RTexture* pRT = tex_textures.arr[id];
        if (pRT->used)
        {
            return (float)pRT->h * pRT->ht;
        }
    }
    return 1.0f;
}

void GR_Texture_Preload(int id)
{
    if ((id >= 0) && (id < tex_numb))
    {
        RTexture* pRT = tex_textures.arr[id];
        if (pRT->used)
        {
            Graphics::PreLoadTexture(pRT->tex);
        }
    }
}

void GR_Texture_Set_Priority(int id, int prio)
{
    if ((id >= 0) && (id < tex_numb))
    {
        RTexture* pRT = tex_textures.arr[id];
        if (pRT->used)
        {
            Graphics::SetTexturePriority(pRT->tex, prio);
        }
    }
}

void GR_Texture_Set(int id)
{
    if ((id >= 0) && (id < tex_numb))
    {
        RTexture* pRT = tex_textures.arr[id];
        if (pRT->used)
        {
            Graphics::SetTexture(g_DefaultTextureStage, pRT->tex);
            return;
        }
    }
    Graphics::SetTexture(g_DefaultTextureStage, NULL);
}

void* GR_Texture_Get_Surface(int id)
{
    if ((id >= 0) && (id < tex_numb))
    {
        RTexture* pRT = tex_textures.arr[id];
        if (pRT->used)
        {
            return pRT->tex;
        }
    }
    return NULL;
}

// ============================================================================
// Graphics::TextureFlush (defined in Graphics_Texture.cpp)
// ============================================================================

void Graphics::TextureFlush(bool _flushScreenTexture)
{
    for (Texture* pTex = Texture::ms_pFirst; pTex != NULL; pTex = pTex->m_pNext)
    {
        if (_flushScreenTexture || ((pTex->m_Flags & eTextureFlags_ScreenTex) == 0))
        {
            Graphics::FlushTexture(pTex);
        }
    }
}

// ============================================================================
// 2D textured drawing routines (Graphics_Texture.cpp:697-1970)
// ============================================================================

bool DrawIt_Color(
    void* tex,
    float x1, float y1,
    float x2, float y2,
    float x3, float y3,
    float x4, float y4,
    float u1, float v1,
    float u2, float v2,
    TColor c1, TColor c2, TColor c3, TColor c4)
{
    float z = GR_Depth;
    SVertex* v = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, tex, sizeof(SVertex), 6);

    v[0].x = x1; v[0].y = y1; v[0].z = z; v[0].color = c1; v[0].u = u1; v[0].v = v1;
    v[1].x = x2; v[1].y = y2; v[1].z = z; v[1].color = c2; v[1].u = u2; v[1].v = v1;
    v[2].x = x3; v[2].y = y3; v[2].z = z; v[2].color = c3; v[2].u = u2; v[2].v = v2;
    v[3].x = x3; v[3].y = y3; v[3].z = z; v[3].color = c3; v[3].u = u2; v[3].v = v2;
    v[4].x = x4; v[4].y = y4; v[4].z = z; v[4].color = c4; v[4].u = u1; v[4].v = v2;
    v[5].x = x1; v[5].y = y1; v[5].z = z; v[5].color = c1; v[5].u = u1; v[5].v = v1;
    return true;
}

bool GR_Texture_Draw_Simple(int id, float x, float y)
{
    if (!GR_Texture_Exists(id))
    {
        return false;
    }

    RTexture* pRT = tex_textures.arr[id];
    SVertex*  v   = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), 6);

    float x2 = x + (float)pRT->w;
    float y2 = y + (float)pRT->h;
    float u2 = (float)pRT->w * pRT->wt;
    float v2 = (float)pRT->h * pRT->ht;
    float z  = GR_Depth;

    unsigned int baseCol = PackAlphaByte(GR_Draw_Get_Alpha()) | 0x00FFFFFFu;
    unsigned int c0 = baseCol;
    unsigned int c1 = baseCol;
    unsigned int c2 = baseCol;
    unsigned int c3 = baseCol;
    if (g_MarkVerts)
    {
        c0 = baseCol & 0xFFFEFFFEu;
        c1 = c0 | 0x00000001u;
        c2 = c0 | 0x00010000u;
        c3 = baseCol | 0x00010001u;
    }

    v[0].x = x;  v[0].y = y;  v[0].z = z; v[0].color = c0; v[0].u = 0.0f; v[0].v = 0.0f;
    v[1].x = x2; v[1].y = y;  v[1].z = z; v[1].color = c1; v[1].u = u2;   v[1].v = 0.0f;
    v[2].x = x2; v[2].y = y2; v[2].z = z; v[2].color = c2; v[2].u = u2;   v[2].v = v2;
    v[3].x = x2; v[3].y = y2; v[3].z = z; v[3].color = c2; v[3].u = u2;   v[3].v = v2;
    v[4].x = x;  v[4].y = y2; v[4].z = z; v[4].color = c3; v[4].u = 0.0f; v[4].v = v2;
    v[5].x = x;  v[5].y = y;  v[5].z = z; v[5].color = c0; v[5].u = 0.0f; v[5].v = 0.0f;
    return true;
}

bool GR_Texture_Draw_Pos(
    YYTPageEntry* pTPE,
    float x1, float y1,
    float x2, float y2,
    float x3, float y3,
    float x4, float y4,
    unsigned int _col,
    float _alpha)
{
    if ((pTPE == NULL) || !GR_Texture_Exists(pTPE->tp))
    {
        return false;
    }

    RTexture* pRT = tex_textures.arr[pTPE->tp];
    SVertex*  v   = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), 6);

    unsigned int baseCol = PackTexColor(_col, PackAlphaByte(_alpha));
    unsigned int c0 = baseCol;
    unsigned int c1 = baseCol;
    unsigned int c2 = baseCol;
    unsigned int c3 = baseCol;
    if (g_MarkVerts)
    {
        c0 = baseCol & 0xFFFEFFFEu;
        c1 = c0 | 0x00000001u;
        c2 = c0 | 0x00010000u;
        c3 = baseCol | 0x00010001u;
    }

    float z  = GR_Depth;
    float u1 = (float)pTPE->x * pRT->wt;
    float v1 = (float)pTPE->y * pRT->ht;
    float u2 = (float)(pTPE->x + pTPE->w) * pRT->wt;
    float v2 = (float)(pTPE->y + pTPE->h) * pRT->ht;

    v[0].x = x1; v[0].y = y1; v[0].z = z; v[0].color = c0; v[0].u = u1; v[0].v = v1;
    v[1].x = x2; v[1].y = y2; v[1].z = z; v[1].color = c1; v[1].u = u2; v[1].v = v1;
    v[2].x = x3; v[2].y = y3; v[2].z = z; v[2].color = c2; v[2].u = u2; v[2].v = v2;
    v[3].x = x3; v[3].y = y3; v[3].z = z; v[3].color = c2; v[3].u = u2; v[3].v = v2;
    v[4].x = x4; v[4].y = y4; v[4].z = z; v[4].color = c3; v[4].u = u1; v[4].v = v2;
    v[5].x = x1; v[5].y = y1; v[5].z = z; v[5].color = c0; v[5].u = u1; v[5].v = v1;
    return true;
}

bool GR_Texture_Draw_Simple(YYTPageEntry* pTPE, float x, float y)
{
    if ((pTPE == NULL) || !GR_Texture_Exists(pTPE->tp))
    {
        return false;
    }

    RTexture* pRT = tex_textures.arr[pTPE->tp];
    SVertex*  v   = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), 6);

    unsigned int baseCol = PackAlphaByte(GR_Draw_Get_Alpha()) | 0x00FFFFFFu;
    unsigned int c0 = baseCol;
    unsigned int c1 = baseCol;
    unsigned int c2 = baseCol;
    unsigned int c3 = baseCol;
    if (g_MarkVerts)
    {
        c0 = baseCol & 0xFFFEFFFEu;
        c1 = c0 | 0x00000001u;
        c2 = c0 | 0x00010000u;
        c3 = baseCol | 0x00010001u;
    }

    if (pTPE->CropWidth == 0)
    {
        pTPE->CropWidth = 1;
    }
    if (pTPE->CropHeight == 0)
    {
        pTPE->CropHeight = 1;
    }

    float x1 = x + (float)pTPE->XOffset;
    float y1 = y + (float)pTPE->YOffset;
    float x2 = x1 + (float)pTPE->CropWidth;
    float y2 = y1 + (float)pTPE->CropHeight;
    float z  = GR_Depth;

    float u1 = (float)pTPE->x * pRT->wt;
    float v1 = (float)pTPE->y * pRT->ht;
    float u2 = (float)(pTPE->x + pTPE->w) * pRT->wt;
    float v2 = (float)(pTPE->y + pTPE->h) * pRT->ht;

    v[0].x = x1; v[0].y = y1; v[0].z = z; v[0].color = c0; v[0].u = u1; v[0].v = v1;
    v[1].x = x2; v[1].y = y1; v[1].z = z; v[1].color = c1; v[1].u = u2; v[1].v = v1;
    v[2].x = x2; v[2].y = y2; v[2].z = z; v[2].color = c2; v[2].u = u2; v[2].v = v2;
    v[3].x = x2; v[3].y = y2; v[3].z = z; v[3].color = c2; v[3].u = u2; v[3].v = v2;
    v[4].x = x1; v[4].y = y2; v[4].z = z; v[4].color = c3; v[4].u = u1; v[4].v = v2;
    v[5].x = x1; v[5].y = y1; v[5].z = z; v[5].color = c0; v[5].u = u1; v[5].v = v1;
    return true;
}

bool GR_Texture_Draw_Stretched(int id, float x, float y, float width, float height, TColor col, float _alpha)
{
    if (!GR_Texture_Exists(id))
    {
        return false;
    }

    RTexture*    pRT  = tex_textures.arr[id];
    unsigned int dcol = PackTexColor(col, PackAlphaByte(_alpha));
    SVertex*     v    = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), 6);

    float x2 = x + width;
    float y2 = y + height;
    float z  = GR_Depth;
    float u2 = (float)pRT->w * pRT->wt;
    float v2 = (float)pRT->h * pRT->ht;

    v[0].x = x;  v[0].y = y;  v[0].z = z; v[0].color = dcol; v[0].u = 0.0f; v[0].v = 0.0f;
    v[1].x = x2; v[1].y = y;  v[1].z = z; v[1].color = dcol; v[1].u = u2;   v[1].v = 0.0f;
    v[2].x = x2; v[2].y = y2; v[2].z = z; v[2].color = dcol; v[2].u = u2;   v[2].v = v2;
    v[3].x = x2; v[3].y = y2; v[3].z = z; v[3].color = dcol; v[3].u = u2;   v[3].v = v2;
    // Preserves exact GMS 1.4.9999 binary behavior (v[4].color and v[5].color omitted)
    v[4].x = x;  v[4].y = y2; v[4].z = z;                    v[4].u = 0.0f; v[4].v = v2;
    v[5].x = x;  v[5].y = y;  v[5].z = z;                    v[5].u = 0.0f; v[5].v = 0.0f;
    return true;
}

bool GR_Texture_Draw(int id, float xorig, float yorig, float x, float y, float xsc, float ysc, float rot, TColor col, float _alpha)
{
    if (!GR_Texture_Exists(id))
    {
        return false;
    }

    RTexture*    pRT  = tex_textures.arr[id];
    unsigned int dcol = PackTexColor(col, PackAlphaByte(_alpha));

    if ((pRT->h == 0) || (pRT->w == 0))
    {
        pRT->w  = 8;
        pRT->h  = 8;
        pRT->wt = 0.125f;
        pRT->ht = 0.125f;
    }

    float x1 = -xorig * xsc;
    float y1 = -yorig * ysc;
    float x2 = ((float)pRT->w * xsc) + x1;
    float y2 = ((float)pRT->h * ysc) + y1;

    SVertex* v = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), 6);

    if (fabs(rot) >= 0.001f)
    {
        float ss = sinf(rot);
        float cc = cosf(rot);

        float rx0 = x + (x1 * cc) + (y1 * ss);
        float ry0 = y - (x1 * ss) + (y1 * cc);
        float rx1 = x + (x2 * cc) + (y1 * ss);
        float ry1 = y - (x2 * ss) + (y1 * cc);
        float rx2 = x + (x2 * cc) + (y2 * ss);
        float ry2 = y - (x2 * ss) + (y2 * cc);
        float rx3 = x + (x1 * cc) + (y2 * ss);
        float ry3 = y - (x1 * ss) + (y2 * cc);

        v[0].x = rx0; v[0].y = ry0;
        v[1].x = rx1; v[1].y = ry1;
        v[2].x = rx2; v[2].y = ry2;
        v[3].x = rx2; v[3].y = ry2;
        v[4].x = rx3; v[4].y = ry3;
        v[5].x = rx0; v[5].y = ry0;
    }
    else
    {
        float rx0 = x + x1;
        float ry0 = y + y1;
        float rx2 = x + x2;
        float ry2 = y + y2;

        v[0].x = rx0; v[0].y = ry0;
        v[1].x = rx2; v[1].y = ry0;
        v[2].x = rx2; v[2].y = ry2;
        v[3].x = rx2; v[3].y = ry2;
        v[4].x = rx0; v[4].y = ry2;
        v[5].x = rx0; v[5].y = ry0;
    }

    float z  = GR_Depth;
    float u2 = (float)pRT->w * pRT->wt;
    float v2 = (float)pRT->h * pRT->ht;

    v[0].z = z; v[0].color = dcol; v[0].u = 0.0f; v[0].v = 0.0f;
    v[1].z = z; v[1].color = dcol; v[1].u = u2;   v[1].v = 0.0f;
    v[2].z = z; v[2].color = dcol; v[2].u = u2;   v[2].v = v2;
    v[3].z = z; v[3].color = dcol; v[3].u = u2;   v[3].v = v2;
    v[4].z = z; v[4].color = dcol; v[4].u = 0.0f; v[4].v = v2;
    v[5].z = z; v[5].color = dcol; v[5].u = 0.0f; v[5].v = 0.0f;
    return true;
}

bool GR_Texture_Draw(YYTPageEntry* pTPE, float xorig, float yorig, float x, float y, float xsc, float ysc, float rot, TColor col, float _alpha)
{
    if ((pTPE == NULL) || !GR_Texture_Exists(pTPE->tp))
    {
        return false;
    }

    RTexture*    pRT     = tex_textures.arr[pTPE->tp];
    unsigned int baseCol = PackTexColor(col, PackAlphaByte(_alpha));
    unsigned int c0 = baseCol;
    unsigned int c1 = baseCol;
    unsigned int c2 = baseCol;
    unsigned int c3 = baseCol;
    if (g_MarkVerts)
    {
        c0 = baseCol & 0xFFFEFFFEu;
        c1 = c0 | 0x00000001u;
        c2 = c0 | 0x00010000u;
        c3 = baseCol | 0x00010001u;
    }

    if (pTPE->CropWidth == 0)
    {
        pTPE->CropWidth = 1;
    }
    if (pTPE->CropHeight == 0)
    {
        pTPE->CropHeight = 1;
    }

    float ox = (xorig - (float)pTPE->XOffset) * xsc;
    float oy = (yorig - (float)pTPE->YOffset) * ysc;
    float x1 = -ox;
    float y1 = -oy;
    float x2 = ((float)pTPE->CropWidth * xsc) - ox;
    float y2 = ((float)pTPE->CropHeight * ysc) - oy;

    SVertex* v = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), 6);

    if (fabs(rot) >= 0.001f)
    {
        float ss = sinf(rot);
        float cc = cosf(rot);

        float rx0 = x + (x1 * cc) + (y1 * ss);
        float ry0 = y - (x1 * ss) + (y1 * cc);
        float rx1 = x + (x2 * cc) + (y1 * ss);
        float ry1 = y - (x2 * ss) + (y1 * cc);
        float rx2 = x + (x2 * cc) + (y2 * ss);
        float ry2 = y - (x2 * ss) + (y2 * cc);
        float rx3 = x + (x1 * cc) + (y2 * ss);
        float ry3 = y - (x1 * ss) + (y2 * cc);

        v[0].x = rx0; v[0].y = ry0;
        v[1].x = rx1; v[1].y = ry1;
        v[2].x = rx2; v[2].y = ry2;
        v[3].x = rx2; v[3].y = ry2;
        v[4].x = rx3; v[4].y = ry3;
        v[5].x = rx0; v[5].y = ry0;
    }
    else
    {
        float rx0 = x + x1;
        float ry0 = y + y1;
        float rx2 = x + x2;
        float ry2 = y + y2;

        v[0].x = rx0; v[0].y = ry0;
        v[1].x = rx2; v[1].y = ry0;
        v[2].x = rx2; v[2].y = ry2;
        v[3].x = rx2; v[3].y = ry2;
        v[4].x = rx0; v[4].y = ry2;
        v[5].x = rx0; v[5].y = ry0;
    }

    float z  = GR_Depth;
    float u1 = (float)pTPE->x * pRT->wt;
    float v1 = (float)pTPE->y * pRT->ht;
    float u2 = (float)(pTPE->x + pTPE->w) * pRT->wt;
    float v2 = (float)(pTPE->y + pTPE->h) * pRT->ht;

    v[0].z = z; v[0].color = c0; v[0].u = u1; v[0].v = v1;
    v[1].z = z; v[1].color = c1; v[1].u = u2; v[1].v = v1;
    v[2].z = z; v[2].color = c2; v[2].u = u2; v[2].v = v2;
    v[3].z = z; v[3].color = c2; v[3].u = u2; v[3].v = v2;
    v[4].z = z; v[4].color = c3; v[4].u = u1; v[4].v = v2;
    v[5].z = z; v[5].color = c0; v[5].u = u1; v[5].v = v1;
    return true;
}

bool GR_Texture_Draw_Part(int id, float xs, float ys, float ws, float hs, float x, float y, float xsc, float ysc, float rot, TColor col, float _alpha)
{
    if (!GR_Texture_Exists(id))
    {
        return false;
    }

    RTexture*    pRT  = tex_textures.arr[id];
    unsigned int dcol = PackTexColor(col, PackAlphaByte(_alpha));

    float w  = ws * xsc;
    float h  = hs * ysc;
    SVertex* v = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), 6);

    if (fabs(rot) >= 0.001f)
    {
        float ss = sinf(rot);
        float cc = cosf(rot);

        float rx0 = x;
        float ry0 = y;
        float rx1 = x + (w * cc);
        float ry1 = y - (w * ss);
        float rx2 = x + (w * cc) + (h * ss);
        float ry2 = y - (w * ss) + (h * cc);
        float rx3 = x + (h * ss);
        float ry3 = y + (h * cc);

        v[0].x = rx0; v[0].y = ry0;
        v[1].x = rx1; v[1].y = ry1;
        v[2].x = rx2; v[2].y = ry2;
        v[3].x = rx2; v[3].y = ry2;
        v[4].x = rx3; v[4].y = ry3;
        v[5].x = rx0; v[5].y = ry0;
    }
    else
    {
        v[0].x = x;     v[0].y = y;
        v[1].x = x + w; v[1].y = y;
        v[2].x = x + w; v[2].y = y + h;
        v[3].x = x + w; v[3].y = y + h;
        v[4].x = x;     v[4].y = y + h;
        v[5].x = x;     v[5].y = y;
    }

    float z  = GR_Depth;
    float u1 = xs * pRT->wt;
    float v1 = ys * pRT->ht;
    float u2 = (xs + ws) * pRT->wt;
    float v2 = (ys + hs) * pRT->ht;

    v[0].z = z; v[0].color = dcol; v[0].u = u1; v[0].v = v1;
    v[1].z = z; v[1].color = dcol; v[1].u = u2; v[1].v = v1;
    v[2].z = z; v[2].color = dcol; v[2].u = u2; v[2].v = v2;
    v[3].z = z; v[3].color = dcol; v[3].u = u2; v[3].v = v2;
    v[4].z = z; v[4].color = dcol; v[4].u = u1; v[4].v = v2;
    v[5].z = z; v[5].color = dcol; v[5].u = u1; v[5].v = v1;
    return true;
}

bool GR_Texture_Draw_Part(YYTPageEntry* pTPE, float xs, float ys, float ws, float hs, float x, float y, float xsc, float ysc, float rot, TColor col, float _alpha)
{
    if ((pTPE == NULL) || !GR_Texture_Exists(pTPE->tp))
    {
        return false;
    }

    RTexture*    pRT     = tex_textures.arr[pTPE->tp];
    unsigned int baseCol = PackTexColor(col, PackAlphaByte(_alpha));
    unsigned int c0 = baseCol;
    unsigned int c1 = baseCol;
    unsigned int c2 = baseCol;
    unsigned int c3 = baseCol;
    if (g_MarkVerts)
    {
        c0 = baseCol & 0xFFFEFFFEu;
        c1 = c0 | 0x00000001u;
        c2 = c0 | 0x00010000u;
        c3 = baseCol | 0x00010001u;
    }

    float ss = sinf(rot);
    float cc = cosf(rot);

    float dx = x;
    float dy = y;
    float lx = xs;
    float lw = ws;
    if ((float)pTPE->XOffset > xs)
    {
        float diff = (float)pTPE->XOffset - xs;
        dx += (float)(int)((cc * diff) * xsc);
        dy -= (float)(int)((ss * diff) * ysc);
        lx  = 0.0f;
        lw  = ws - diff;
    }
    else
    {
        lx = xs - (float)pTPE->XOffset;
    }

    float ly = ys;
    float lh = hs;
    if ((float)pTPE->YOffset > ys)
    {
        float diff = (float)pTPE->YOffset - ys;
        dx += (float)(int)((ss * diff) * xsc);
        dy += (float)(int)((cc * diff) * ysc);
        ly  = 0.0f;
        lh  = hs - diff;
    }
    else
    {
        ly = ys - (float)pTPE->YOffset;
    }

    if ((lx + lw) > (float)pTPE->CropWidth)
    {
        lw = (float)pTPE->CropWidth - lx;
    }
    if ((ly + lh) > (float)pTPE->CropHeight)
    {
        lh = (float)pTPE->CropHeight - ly;
    }

    if ((lw <= 0.0f) || (lh <= 0.0f))
    {
        return true;
    }

    float sw = lw * xsc;
    float sh = lh * ysc;
    SVertex* v = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), 6);

    if (fabs(rot) >= 0.001f)
    {
        float rx0 = dx;
        float ry0 = dy;
        float rx1 = dx + (sw * cc);
        float ry1 = dy - (sw * ss);
        float rx2 = dx + (sw * cc) + (sh * ss);
        float ry2 = dy - (sw * ss) + (sh * cc);
        float rx3 = dx + (sh * ss);
        float ry3 = dy + (sh * cc);

        // Triangles (0, 1, 3) and (1, 2, 3) matching exact DWARF/binary order
        v[0].x = rx0; v[0].y = ry0;
        v[1].x = rx1; v[1].y = ry1;
        v[2].x = rx3; v[2].y = ry3;
        v[3].x = rx1; v[3].y = ry1;
        v[4].x = rx2; v[4].y = ry2;
        v[5].x = rx3; v[5].y = ry3;
    }
    else
    {
        v[0].x = dx;      v[0].y = dy;
        v[1].x = dx + sw; v[1].y = dy;
        v[2].x = dx;      v[2].y = dy + sh;
        v[3].x = dx + sw; v[3].y = dy;
        v[4].x = dx + sw; v[4].y = dy + sh;
        v[5].x = dx;      v[5].y = dy + sh;
    }

    float z = GR_Depth;
    v[0].z = z; v[0].color = c0;
    v[1].z = z; v[1].color = c1;
    v[2].z = z; v[2].color = c2;
    v[3].z = z; v[3].color = c2;
    v[4].z = z; v[4].color = c3;
    v[5].z = z; v[5].color = c0;

    float scaleU = (float)pTPE->w / (float)pTPE->CropWidth;
    float scaleV = (float)pTPE->h / (float)pTPE->CropHeight;
    float u1 = ((float)pTPE->x + (lx * scaleU)) * pRT->wt;
    float v1 = ((float)pTPE->y + (ly * scaleV)) * pRT->ht;
    float u2 = ((float)pTPE->x + (lx * scaleU) + (lw * scaleU)) * pRT->wt;
    float v2 = ((float)pTPE->y + (ly * scaleV) + (lh * scaleV)) * pRT->ht;

    v[0].u = u1; v[0].v = v1;
    v[1].u = u2; v[1].v = v1;
    v[2].u = u1; v[2].v = v2;
    v[3].u = u2; v[3].v = v1;
    v[4].u = u2; v[4].v = v2;
    v[5].u = u1; v[5].v = v2;
    return true;
}

bool GR_Texture_Draw_Part_Color(
    int id,
    float xs, float ys, float ws, float hs,
    float x, float y, float xsc, float ysc, float rot,
    TColor c1, TColor c2, TColor c3, TColor c4,
    float _alpha)
{
    if (!GR_Texture_Exists(id))
    {
        return false;
    }

    RTexture*    pRT = tex_textures.arr[id];
    unsigned int a   = PackAlphaByte(_alpha);
    float        w   = ws * xsc;
    float        h   = hs * ysc;

    SVertex* v = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), 6);

    if (fabs(rot) >= 0.0001f)
    {
        float ss = sinf(rot);
        float cc = cosf(rot);

        float rx0 = x;
        float ry0 = y;
        float rx1 = x + (w * cc);
        float ry1 = y - (w * ss);
        float rx2 = x + (w * cc) + (h * ss);
        float ry2 = y - (w * ss) + (h * cc);
        float rx3 = x + (h * ss);
        float ry3 = y + (h * cc);

        v[0].x = rx0; v[0].y = ry0;
        v[1].x = rx1; v[1].y = ry1;
        v[2].x = rx2; v[2].y = ry2;
        v[3].x = rx2; v[3].y = ry2;
        v[4].x = rx3; v[4].y = ry3;
        v[5].x = rx0; v[5].y = ry0;
    }
    else
    {
        v[0].x = x;     v[0].y = y;
        v[1].x = x + w; v[1].y = y;
        v[2].x = x + w; v[2].y = y + h;
        v[3].x = x + w; v[3].y = y + h;
        v[4].x = x;     v[4].y = y + h;
        v[5].x = x;     v[5].y = y;
    }

    float  z   = GR_Depth;
    TColor dc1 = PackTexColor(c1, a);
    TColor dc2 = PackTexColor(c2, a);
    TColor dc3 = PackTexColor(c3, a);
    TColor dc4 = PackTexColor(c4, a);
    float  u1  = xs * pRT->wt;
    float  v1  = ys * pRT->ht;
    float  u2  = (xs + ws) * pRT->wt;
    float  v2  = (ys + hs) * pRT->ht;

    v[0].z = z; v[0].color = dc1; v[0].u = u1; v[0].v = v1;
    v[1].z = z; v[1].color = dc2; v[1].u = u2; v[1].v = v1;
    v[2].z = z; v[2].color = dc3; v[2].u = u2; v[2].v = v2;
    v[3].z = z; v[3].color = dc3; v[3].u = u2; v[3].v = v2;
    v[4].z = z; v[4].color = dc4; v[4].u = u1; v[4].v = v2;
    v[5].z = z; v[5].color = dc1; v[5].u = u1; v[5].v = v1;
    return true;
}

bool GR_Texture_Draw_Part_Color(
    YYTPageEntry* pTPE,
    float xs, float ys, float ws, float hs,
    float x, float y, float xsc, float ysc, float rot,
    TColor c1, TColor c2, TColor c3, TColor c4,
    float alpha)
{
    if ((pTPE == NULL) || !GR_Texture_Exists(pTPE->tp))
    {
        return false;
    }

    unsigned int a = PackAlphaRound(alpha) << 24;
    TColor dc1 = PackTexColor(c1, a);
    TColor dc2 = PackTexColor(c2, a);
    TColor dc3 = PackTexColor(c3, a);
    TColor dc4 = PackTexColor(c4, a);
    if (g_MarkVerts)
    {
        dc1 = dc1 & 0xFFFEFFFEu;
        dc2 = (dc2 & 0xFFFEFFFEu) | 0x00000001u;
        dc3 = (dc3 & 0xFFFEFFFEu) | 0x00010000u;
        dc4 = dc4 | 0x00010001u;
    }

    float ss = sinf(rot);
    float cc = cosf(rot);

    float dx = x;
    float dy = y;
    float lx = xs;
    float lw = ws;
    if ((float)pTPE->XOffset > xs)
    {
        float diff = (float)pTPE->XOffset - xs;
        dx += (float)(int)((cc * diff) * xsc);
        dy -= (float)(int)((ss * diff) * ysc);
        lx  = 0.0f;
        lw  = ws - diff;
    }
    else
    {
        lx = xs - (float)pTPE->XOffset;
    }

    float ly = ys;
    float lh = hs;
    if ((float)pTPE->YOffset > ys)
    {
        float diff = (float)pTPE->YOffset - ys;
        dx += (float)(int)((ss * diff) * xsc);
        dy += (float)(int)((cc * diff) * ysc);
        ly  = 0.0f;
        lh  = hs - diff;
    }
    else
    {
        ly = ys - (float)pTPE->YOffset;
    }

    lw = fminf((float)pTPE->CropWidth, lw);
    lh = fminf((float)pTPE->CropHeight, lh);

    float sw = lw * xsc;
    float sh = lh * ysc;

    RTexture* pRT = tex_textures.arr[pTPE->tp];
    float u1 = (lx + (float)pTPE->x) * pRT->wt;
    float v1 = (ly + (float)pTPE->y) * pRT->ht;
    float u2 = (lx + (float)pTPE->x + lw) * pRT->wt;
    float v2 = (ly + (float)pTPE->y + lh) * pRT->ht;

    if (fabs(rot) >= 0.0001f)
    {
        float rx0 = dx;
        float ry0 = dy;
        float rx1 = dx + (sw * cc);
        float ry1 = dy - (sw * ss);
        float rx2 = dx + (sw * cc) + (sh * ss);
        float ry2 = dy - (sw * ss) + (sh * cc);
        float rx3 = dx + (sh * ss);
        float ry3 = dy + (sh * cc);
        return DrawIt_Color(pRT->tex, rx0, ry0, rx1, ry1, rx2, ry2, rx3, ry3, u1, v1, u2, v2, dc1, dc2, dc3, dc4);
    }
    else
    {
        return DrawIt_Color(pRT->tex, dx, dy, dx + sw, dy, dx + sw, dy + sh, dx, dy + sh, u1, v1, u2, v2, dc1, dc2, dc3, dc4);
    }
}

bool GR_Texture_Draw_Tiled(
    int id,
    float xorig, float yorig,
    float x, float y,
    float xsc, float ysc,
    bool htiled, bool vtiled,
    float xr, float yr, float wr, float hr,
    TColor col, float alpha)
{
    if (!GR_Texture_Exists(id))
    {
        return false;
    }

    RTexture* pRT = tex_textures.arr[id];
    int tileW = (int)((float)pRT->w * xsc);
    if (tileW <= 0)
    {
        return false;
    }
    int tileH = (int)((float)pRT->h * ysc);
    if (tileH <= 0)
    {
        return false;
    }

    unsigned int alphaByte = PackAlphaRound(alpha);
    int w = pRT->w;
    int h = pRT->h;

    int startX = (int)lrint((double)x);
    if (htiled)
    {
        int rem = startX % tileW;
        if (rem > 0)
        {
            rem -= tileW;
        }
        while ((float)rem < xr)
        {
            rem += tileW;
        }
        startX = rem - tileW;
    }

    float maxX = xr + wr;
    if ((float)startX < maxX)
    {
        // Preserves exact RGB->BGR channel ordering observed at 0x00764a50
        TColor dcol = (alphaByte << 24) | ((col & 0x0000FFu) << 16) | (col & 0x00FF00u) | ((col >> 16) & 0x0000FFu);
        float ox  = xorig * xsc;
        float oy  = yorig * ysc;
        float dx2 = ((float)w * xsc) - ox;
        float dy2 = ((float)h * ysc) - oy;

        int curX = startX;
        do
        {
            int startY = (int)lrint((double)y);
            if (vtiled)
            {
                int rem = startY % tileH;
                if (rem > 0)
                {
                    rem -= tileH;
                }
                while ((float)rem < yr)
                {
                    rem += tileH;
                }
                startY = rem - tileH;
            }

            float maxY = yr + hr;
            if ((float)startY < maxY)
            {
                float fx1 = (float)curX - ox;
                float fx2 = (float)curX + dx2;
                int curY = startY;
                do
                {
                    float fy1 = (float)curY - oy;
                    float fy2 = (float)curY + dy2;
                    SVertex* v = (SVertex*)Graphics::AllocVerts(ePrimType_TRIFAN, pRT->tex, sizeof(SVertex), 4);
                    float u2 = (float)pRT->w * pRT->wt;
                    float v2 = (float)pRT->h * pRT->ht;

                    v[0].x = fx1; v[0].y = fy1; v[0].z = GR_Depth; v[0].color = dcol; v[0].u = 0.0f; v[0].v = 0.0f;
                    v[1].x = fx2; v[1].y = fy1; v[1].z = GR_Depth; v[1].color = dcol; v[1].u = u2;   v[1].v = 0.0f;
                    v[2].x = fx2; v[2].y = fy2; v[2].z = GR_Depth; v[2].color = dcol; v[2].u = u2;   v[2].v = v2;
                    v[3].x = fx1; v[3].y = fy2; v[3].z = GR_Depth; v[3].color = dcol; v[3].u = 0.0f; v[3].v = v2;

                    if (!vtiled)
                    {
                        break;
                    }
                    curY += tileH;
                }
                while ((float)curY < maxY);
            }

            if (!htiled)
            {
                break;
            }
            curX += tileW;
        }
        while ((float)curX < maxX);
    }

    return true;
}

bool GR_Texture_Draw_Tiled(
    YYTPageEntry* pTPE,
    float xorig, float yorig,
    float x, float y,
    float xsc, float ysc,
    bool htiled, bool vtiled,
    float xr, float yr, float wr, float hr,
    TColor col, float alpha)
{
    (void)xr; (void)yr; (void)wr; (void)hr;
    if ((pTPE == NULL) || (xsc < 0.0001f) || (ysc < 0.0001f))
    {
        return false;
    }
    if (!GR_Texture_Exists(pTPE->tp))
    {
        return false;
    }

    bool doH = htiled;
    bool doV = vtiled;
    if (g_isZeus && (g_CM.GetActiveCamera() != NULL))
    {
        bool is2D = g_CM.GetActiveCamera()->Is2D();
        doH = is2D && htiled;
        doV = is2D && vtiled;
    }

    if (!doH && !doV)
    {
        GR_Texture_Draw(pTPE, xorig, yorig, x, y, xsc, ysc, 0.0f, col, alpha);
        return true;
    }

    float tileW = (float)pTPE->ow * xsc;
    float tileH = (float)pTPE->oh * ysc;

    float drawX = x;
    float totalW = tileW;
    if (doH)
    {
        float extLeft  = (float)g_roomExtents.left;
        float extWidth = (float)(g_roomExtents.right - g_roomExtents.left);
        totalW = (((extWidth + tileW - 1.0f) / tileW) + 2.0f) * tileW;
        drawX  = (extLeft + fmodf(x - extLeft, tileW)) - tileW;
    }

    float drawY = y;
    float totalH = tileH;
    if (doV)
    {
        float extTop    = (float)g_roomExtents.top;
        float extHeight = (float)(g_roomExtents.bottom - g_roomExtents.top);
        totalH = (((extHeight + tileH - 1.0f) / tileH) + 2.0f) * tileH;
        drawY  = (extTop + fmodf(y - extTop, tileH)) - tileH;
    }

    unsigned int baseCol = PackTexColor(col, PackAlphaByte(alpha));
    unsigned int c0 = baseCol;
    unsigned int c1 = baseCol;
    unsigned int c2 = baseCol;
    unsigned int c3 = baseCol;
    if (g_MarkVerts)
    {
        c0 = baseCol & 0xFFFEFFFEu;
        c1 = c0 | 0x00000001u;
        c2 = c0 | 0x00010000u;
        c3 = baseCol | 0x00010001u;
    }

    RTexture* pRT = tex_textures.arr[pTPE->tp];
    int countX = (int)(totalW / tileW);
    int countY = (int)(totalH / tileH);
    int maxVerts = Graphics::GetMaxDynamicVertexCount();

    if (countY > 0)
    {
        float u1 = (float)pTPE->x * pRT->wt;
        float u2 = (float)(pTPE->x + pTPE->w) * pRT->wt;
        float v1 = (float)pTPE->y * pRT->ht;
        float v2 = (float)(pTPE->y + pTPE->h) * pRT->ht;

        float quadW = (float)pTPE->CropWidth * xsc;
        float quadH = (float)pTPE->CropHeight * ysc;
        float curY  = drawY + ((float)pTPE->YOffset * ysc);

        int remainingVerts = 6 * countY * countX;
        SVertex* pVert     = NULL;
        int      batchLeft = 0;

        for (int iy = 0; iy < countY; ++iy)
        {
            if (countX > 0)
            {
                float curX = drawX + ((float)pTPE->XOffset * xsc);
                float nextY = curY + quadH;
                for (int ix = 0; ix < countX; ++ix)
                {
                    if (batchLeft == 0)
                    {
                        batchLeft = (remainingVerts <= maxVerts) ? remainingVerts : maxVerts;
                        if (batchLeft >= 7)
                        {
                            batchLeft = 6 * (batchLeft / 6);
                        }
                        remainingVerts -= batchLeft;
                        pVert = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pRT->tex, sizeof(SVertex), batchLeft);
                    }

                    float z = GR_Depth;
                    float nextX = curX + quadW;

                    pVert[0].x = curX;  pVert[0].y = nextY; pVert[0].z = z; pVert[0].color = c0; pVert[0].u = u1; pVert[0].v = v2;
                    pVert[1].x = curX;  pVert[1].y = curY;  pVert[1].z = z; pVert[1].color = c1; pVert[1].u = u1; pVert[1].v = v1;
                    pVert[2].x = nextX; pVert[2].y = curY;  pVert[2].z = z; pVert[2].color = c2; pVert[2].u = u2; pVert[2].v = v1;
                    pVert[3].x = nextX; pVert[3].y = curY;  pVert[3].z = z; pVert[3].color = c2; pVert[3].u = u2; pVert[3].v = v1;
                    pVert[4].x = nextX; pVert[4].y = nextY; pVert[4].z = z; pVert[4].color = c3; pVert[4].u = u2; pVert[4].v = v2;
                    pVert[5].x = curX;  pVert[5].y = nextY; pVert[5].z = z; pVert[5].color = c0; pVert[5].u = u1; pVert[5].v = v2;

                    curX      += tileW;
                    pVert     += 6;
                    batchLeft -= 6;
                }
            }
            curY += tileH;
        }
    }

    return true;
}

void FINALIZE_Graphics_Texture()
{
    GR_Texture_End();
}

// ============================================================================
// Embedded WAD image table (Graphics_Texture.cpp:2001-2050)
// ============================================================================

bool EmbeddedImages_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    uint32* pData = (uint32*)_pChunk;
    if (pData[0] != 1)
    {
        return false;
    }

    int count = (int)pData[1];
    EmbeddedImage* pImages = (EmbeddedImage*)MemoryManager::Alloc(
        (size_t)count * sizeof(EmbeddedImage), "Files/Graphics/Graphics_Texture.cpp", 2005, true);
    g_EmbeddedImages    = pImages;
    g_NumEmbeddedImages = count;

    for (int i = 0; i < count; ++i)
    {
        uint32 nameOff = pData[2 + 2 * i];
        uint32 tpeOff  = pData[3 + 2 * i];
        g_EmbeddedImages[i].pName = (nameOff != 0) ? (const char*)(g_pWADBaseAddress + nameOff) : NULL;
        g_EmbeddedImages[i].pTPE  = (tpeOff != 0)  ? (YYTPageEntry*)(g_pWADBaseAddress + tpeOff) : NULL;
    }

    return true;
}

EmbeddedImage* EmbeddedImage_Find(char* _pName, bool _substring)
{
    if (_pName == NULL)
    {
        return NULL;
    }

    if (_substring)
    {
        for (int i = 0; i < g_NumEmbeddedImages; ++i)
        {
            if (strstr(g_EmbeddedImages[i].pName, _pName) != NULL)
            {
                return &g_EmbeddedImages[i];
            }
        }
    }
    else
    {
        for (int i = 0; i < g_NumEmbeddedImages; ++i)
        {
            if (strcmp(g_EmbeddedImages[i].pName, _pName) == 0)
            {
                return &g_EmbeddedImages[i];
            }
        }
    }

    return NULL;
}
