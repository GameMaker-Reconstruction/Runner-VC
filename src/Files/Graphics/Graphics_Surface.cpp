// ============================================================================
// Files/Graphics/Graphics_Surface.cpp
// Render-target surface registry (g_surfaces), render-target stack
// (YYGML_surface_set_target_ext / YYGML_surface_reset_target), surface
// drawing wrappers, and surface pixel readback (GR_Surface_Screenshot_Part).
// ============================================================================

#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Hash.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Error.h"
#include "Files/Platform/IBitmap.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Run/Run_Global.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics/Graphics_Surface.h"


#include "Files/Graphics_API/Texture.h"

#include "Files/Graphics_API/Graphics.h"

// ============================================================================
// External Runner globals and helpers
// ============================================================================

extern bool  g_GraphicsInitialised;
extern int   g_ApplicationWidth;
extern int   g_ApplicationHeight;
extern int   g_ViewPortX;
extern int   g_ViewPortY;
extern int   g_ViewPortW;
extern int   g_ViewPortH;
extern float g_ViewAreaX;
extern float g_ViewAreaY;
extern float g_ViewAreaW;
extern float g_ViewAreaH;
extern float g_ViewAreaA;

extern void GR_D3D_Set_View_Port(int _x, int _y, int _w, int _h);
extern void GR_D3D_Set_View_Area(float _x, float _y, float _w, float _h, float _angle);
extern void GR_D3D_Get_Region(int& _w, int& _h);
extern void DirtyRoomExtents();

// ============================================================================
// File-scope exported globals (Graphics_Surface.cpp:48-68)
// ============================================================================

const String           error_g0017       = "Trying to use non-existing surface.";
DynamicArrayOfRSurface surf_surfaces     = { 0, NULL };
int                    surf_numb         = 0;
Hash<RSurface>         g_surfaces;
int                    currenttargets[4] = { -1, -1, -1, -1 };
int                    StackSP           = 0;
int                    SurfaceStack[512];
static int             g_currSurfID      = 0;

// ============================================================================
// Surface registry & lifecycle (Graphics_Surface.cpp:81-395)
// ============================================================================

RSurface* GR_Surface_Get(int id)
{
    return g_surfaces.Find((unsigned int)id);
}

int GR_Surface_Create(int w, int h, int _forceid)
{
    RSurface* pSurf = NULL;
    if (_forceid < 0)
    {
        while (g_surfaces.Find((unsigned int)g_currSurfID) != NULL)
        {
            ++g_currSurfID;
        }

        pSurf = new RSurface();
        pSurf->tex     = 0;
        pSurf->surf_id = g_currSurfID++;
        pSurf->w       = 0;
        pSurf->h       = 0;
        g_surfaces.Add((unsigned int)pSurf->surf_id, pSurf);
    }
    else
    {
        pSurf = g_surfaces.Find((unsigned int)_forceid);
        if (pSurf == NULL)
        {
            return -1;
        }
    }

    int texId = GR_Texture_Create_Empty(w, h, true, false, 4);
    if (texId < 0)
    {
        int surfId = pSurf->surf_id;
        if (g_ApplicationSurface == surfId)
        {
            g_ApplicationWidth  = 1;
            g_ApplicationHeight = 1;
        }
        g_surfaces.Delete((unsigned int)surfId);
        return -1;
    }

    pSurf->tex = texId;
    pSurf->w   = w;
    pSurf->h   = h;
    if (g_ApplicationSurface == pSurf->surf_id)
    {
        g_ApplicationWidth  = w;
        g_ApplicationHeight = h;
    }
    return pSurf->surf_id;
}

int GR_Surface_Create_Special(int w, int h, int _forceid, int channels)
{
    RSurface* pSurf = NULL;
    if (_forceid < 0)
    {
        while (g_surfaces.Find((unsigned int)g_currSurfID) != NULL)
        {
            ++g_currSurfID;
        }

        pSurf = new RSurface();
        pSurf->tex     = 0;
        pSurf->surf_id = g_currSurfID++;
        pSurf->w       = 0;
        pSurf->h       = 0;
        g_surfaces.Add((unsigned int)pSurf->surf_id, pSurf);
    }
    else
    {
        pSurf = g_surfaces.Find((unsigned int)_forceid);
        if (pSurf == NULL)
        {
            return -1;
        }
    }

    int texId = GR_Texture_Create_Empty(w, h, true, true, channels);
    if (texId < 0)
    {
        int surfId = pSurf->surf_id;
        if (g_ApplicationSurface == surfId)
        {
            g_ApplicationWidth  = 1;
            g_ApplicationHeight = 1;
        }
        g_surfaces.Delete((unsigned int)surfId);
        return -1;
    }

    pSurf->tex = texId;
    pSurf->w   = w;
    pSurf->h   = h;
    if (g_ApplicationSurface == pSurf->surf_id)
    {
        g_ApplicationWidth  = w;
        g_ApplicationHeight = h;
    }
    return pSurf->surf_id;
}

bool GR_Surface_Exists(int id)
{
    return g_surfaces.Find((unsigned int)id) != NULL;
}

RSurface* _FreeSurfaceData(int id)
{
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if (pSurf != NULL)
    {
        for (int i = 0; i < 4; ++i)
        {
            if (currenttargets[i] == id)
            {
                YYGML_surface_reset_target();
                break;
            }
        }
        GR_Texture_Free(pSurf->tex);
        return pSurf;
    }
    return NULL;
}

bool GR_Texture_Free_Only(int id)
{
    Graphics::Flush();
    RSurface* pSurf = _FreeSurfaceData(id);
    if (pSurf != NULL)
    {
        pSurf->tex = -1;
        pSurf->w   = 0;
        pSurf->h   = 0;
        if (g_ApplicationSurface == id)
        {
            g_ApplicationWidth  = 1;
            g_ApplicationHeight = 1;
        }
        return true;
    }
    return false;
}

void GR_Surface_Free(int id, bool _force)
{
    if ((g_ApplicationSurface != id) || _force)
    {
        Graphics::Flush();
        _FreeSurfaceData(id);
        g_surfaces.Delete((unsigned int)id);
    }
}

bool GR_Surface_Resize(int _id, int _w, int _h)
{
    if (GR_Texture_Free_Only(_id))
    {
        return GR_Surface_Create(_w, _h, _id) >= 0;
    }
    return false;
}

void GR_Surface_FreeAll()
{
    Hash<RSurface>::iterator it(&g_surfaces);
    for (RSurface* pSurf = *it; pSurf != NULL; pSurf = it.Next())
    {
        _FreeSurfaceData(pSurf->surf_id);
    }
    g_surfaces.Clear();
    g_ApplicationSurface = (int)0xFEEEDEAD;
}

int GR_Surface_Get_Width(int id)
{
    if (g_ApplicationSurface == id)
    {
        return g_ApplicationWidth;
    }
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if (pSurf != NULL)
    {
        return pSurf->w;
    }
    return -1;
}

int GR_Surface_Get_Height(int id)
{
    if (g_ApplicationSurface == id)
    {
        return g_ApplicationHeight;
    }
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if (pSurf != NULL)
    {
        return pSurf->h;
    }
    return -1;
}

intptr_t GR_Surface_Get_Texture(int id)
{
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if (pSurf != NULL)
    {
        return (intptr_t)pSurf->tex;
    }
    return -1;
}

// ============================================================================
// Render-target stack (Graphics_Surface.cpp:409-645)
// ============================================================================

static inline int FloatBitsToInt(float f)
{
    union { float fv; int iv; } u;
    u.fv = f;
    return u.iv;
}

static inline float IntBitsToFloat(int i)
{
    union { int iv; float fv; } u;
    u.iv = i;
    return u.fv;
}

bool YYGML_surface_set_target_ext(int _stage, int _id)
{
    if ((unsigned int)_stage > 3u)
    {
        return false;
    }

    int prevTarget = currenttargets[_stage];
    if (prevTarget != _id)
    {
        if (!g_GraphicsInitialised)
        {
            return false;
        }
        Graphics::Flush();
    }

    RSurface* pSurf = g_surfaces.Find((unsigned int)_id);
    if (pSurf == NULL)
    {
        return false;
    }

    void* pTex = GR_Texture_Get_Surface(pSurf->tex);
    if (pTex == NULL)
    {
        return false;
    }

    if (StackSP > 496)
    {
        return false;
    }

    if (_stage != 0)
    {
        if (prevTarget != _id)
        {
            currenttargets[_stage] = _id;
            return Graphics::SetRenderTarget(_stage, pTex);
        }
        return true;
    }

    int sp = StackSP;
    SurfaceStack[sp + 0]  = g_ViewPortX;
    SurfaceStack[sp + 1]  = g_ViewPortY;
    SurfaceStack[sp + 2]  = g_ViewPortW;
    SurfaceStack[sp + 3]  = g_ViewPortH;
    SurfaceStack[sp + 4]  = FloatBitsToInt(g_ViewAreaX);
    SurfaceStack[sp + 5]  = FloatBitsToInt(g_ViewAreaY);
    SurfaceStack[sp + 6]  = FloatBitsToInt(g_ViewAreaW);
    SurfaceStack[sp + 7]  = FloatBitsToInt(g_ViewAreaH);
    SurfaceStack[sp + 8]  = FloatBitsToInt(g_ViewAreaA);
    SurfaceStack[sp + 9]  = CSprite::GetCull() ? 1 : 0;
    SurfaceStack[sp + 10] = currenttargets[0];
    SurfaceStack[sp + 11] = currenttargets[1];
    SurfaceStack[sp + 12] = currenttargets[2];
    SurfaceStack[sp + 13] = currenttargets[3];
    StackSP = sp + 14;

    if (prevTarget != _id)
    {
        if (!Graphics::SaveRenderTarget())
        {
            Error_Show("surface stack is full - ensure surface_reset_target() is called for each surface_set_target().", false);
            return false;
        }
        if (!Graphics::SetRenderTarget(0, pTex))
        {
            return false;
        }

        GR_D3D_Set_View_Port(0, 0, pSurf->w, pSurf->h);
        if (g_isZeus)
        {
            UpdateDefaultCamera(0.0f, 0.0f, (float)pSurf->w, (float)pSurf->h, 0.0f);
        }
        else
        {
            GR_D3D_Set_View_Area(0.0f, 0.0f, (float)pSurf->w, (float)pSurf->h, 0.0f);
        }

        currenttargets[0] = _id;
        DirtyRoomExtents();
    }

    return true;
}

bool YYGML_surface_reset_target(void)
{
    int width  = 0;
    int height = 0;

    bool changed = false;
    if (StackSP > 0)
    {
        for (int i = 3; i >= 0; --i)
        {
            if (currenttargets[i] != SurfaceStack[StackSP - 4 + i])
            {
                changed = true;
                break;
            }
        }

        if (changed)
        {
            if (!g_GraphicsInitialised)
            {
                return false;
            }
            Graphics::Flush();
            if (!Graphics::RestoreRenderTarget())
            {
                return false;
            }
        }
    }

    if (StackSP == 0)
    {
        currenttargets[0] = -1;
        return false;
    }

    int sp = StackSP;
    currenttargets[0]      = SurfaceStack[sp - 4];
    currenttargets[1]      = SurfaceStack[sp - 3];
    currenttargets[2]      = SurfaceStack[sp - 2];
    currenttargets[3]      = SurfaceStack[sp - 1];
    CSprite::SetIgnoreCull(SurfaceStack[sp - 5] != 0);

    float areaA = IntBitsToFloat(SurfaceStack[sp - 6]);
    float areaH = IntBitsToFloat(SurfaceStack[sp - 7]);
    float areaW = IntBitsToFloat(SurfaceStack[sp - 8]);
    float areaY = IntBitsToFloat(SurfaceStack[sp - 9]);
    float areaX = IntBitsToFloat(SurfaceStack[sp - 10]);

    int vpH = SurfaceStack[sp - 11];
    int vpW = SurfaceStack[sp - 12];
    int vpY = SurfaceStack[sp - 13];
    int vpX = SurfaceStack[sp - 14];

    StackSP = sp - 14;

    if (g_InGUI_Zone && (sp == 14))
    {
        SetGuiView();
        if (changed)
        {
            DirtyRoomExtents();
        }
    }
    else if (changed)
    {
        GR_D3D_Get_Region(width, height);
        GR_D3D_Set_View_Port(vpX, vpY, vpW, vpH);
        if (g_isZeus)
        {
            UpdateDefaultCamera(areaX, areaY, areaW, areaH, areaA);
        }
        else
        {
            GR_D3D_Set_View_Area(areaX, areaY, areaW, areaH, areaA);
        }
        DirtyRoomExtents();
    }

    return true;
}

// ============================================================================
// Surface drawing wrappers (Graphics_Surface.cpp:651-814)
// ============================================================================

void GR_Surface_DrawSimple(int id, float x, float y)
{
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if (pSurf != NULL)
    {
        GR_Texture_Draw_Simple(pSurf->tex, x, y);
    }
}

void GR_Surface_Draw(int id, float x, float y, float xscale, float yscale, float angle, TColor color, float alpha)
{
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if (pSurf != NULL)
    {
        GR_Texture_Draw(pSurf->tex, 0.0f, 0.0f, x, y, xscale, yscale, angle * 0.017453292f, color, alpha);
    }
}

void GR_Surface_DrawStretched(int id, float x, float y, float w, float h, TColor color, float alpha)
{
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if ((pSurf != NULL) && (w > 0.0f) && (h > 0.0f) && (pSurf->w > 0) && (pSurf->h > 0))
    {
        GR_Texture_Draw(pSurf->tex, 0.0f, 0.0f, x, y, w / (float)pSurf->w, h / (float)pSurf->h, 0.0f, color, alpha);
    }
}

bool YYGML_draw_surface_part_ext(int _id, float _xo, float _yo, float _w, float _h, float _x, float _y, float _xscale, float _yscale, int _color, float _alpha)
{
    RSurface* pSurf = g_surfaces.Find((unsigned int)_id);
    if (pSurf != NULL)
    {
        GR_Texture_Draw_Part(pSurf->tex, _xo, _yo, _w, _h, _x, _y, _xscale, _yscale, 0.0f, (TColor)_color, _alpha);
        return true;
    }

    Error_Show_Action(error_g0017, false);
    return false;
}

void GR_Surface_DrawGeneral(
    int id,
    float xo, float yo, float w, float h,
    float x, float y, float xscale, float yscale, float angle,
    TColor c1, TColor c2, TColor c3, TColor c4,
    float alpha)
{
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if (pSurf != NULL)
    {
        GR_Texture_Draw_Part_Color(pSurf->tex, xo, yo, w, h, x, y, xscale, yscale, angle * 0.017453292f, c1, c2, c3, c4, alpha);
    }
}

void GR_Surface_DrawTiled(
    int id,
    float x, float y, float xscale, float yscale,
    bool htiled, bool vtiled,
    float xr, float yr, float wr, float hr,
    TColor color, float alpha)
{
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if (pSurf != NULL)
    {
        GR_Texture_Draw_Tiled(pSurf->tex, 0.0f, 0.0f, x, y, xscale, yscale, htiled, vtiled, xr, yr, wr, hr, color, alpha);
    }
}

// ============================================================================
// Surface pixel capture (Graphics_Surface.cpp:815-920)
// ============================================================================

IBitmap* GR_Surface_Screenshot_Part(int id, int x, int y, int w, int h)
{
    if (!g_GraphicsInitialised)
    {
        return NULL;
    }

    Graphics::Flush();
    RSurface* pSurf = g_surfaces.Find((unsigned int)id);
    if (pSurf == NULL)
    {
        return NULL;
    }

    Texture* pTex = (Texture*)GR_Texture_Get_Surface(pSurf->tex);
    if (pTex == NULL)
    {
        return NULL;
    }

    unsigned char* pPixels = NULL;
    if ((x >= 0) && (y >= 0) && ((x + w) <= pTex->width) && ((y + h) <= pTex->height))
    {
        pPixels = Graphics::Surface_GrabRect(pTex, x, y, w, h);
    }
    else
    {
        dbg_csol.Output("Trying to grab data from outside surface bounds: x = %d, y = %d, w = %d, h = %d\n", x, y, w, h);
        pPixels = (unsigned char*)MemoryManager::Alloc((size_t)(4 * w * h), "Files/Graphics/Graphics_Surface.cpp", 844, true);
        memset(pPixels, 0, (size_t)(4 * w * h));

        int srcX = x;
        int srcY = y;
        int dstX = 0;
        int dstY = 0;
        int cw   = w;
        int ch   = h;

        if (x < 0)
        {
            cw   = w + x;
            dstX = -x;
            srcX = 0;
        }
        if (y < 0)
        {
            ch   = h + y;
            dstY = -y;
            srcY = 0;
        }

        int texW = pTex->width;
        int texH = pTex->height;
        int grabW = ((srcX + cw) <= texW) ? cw : (texW - srcX);
        int grabH = ((srcY + ch) <= texH) ? ch : (texH - srcY);

        if ((grabW > 0) && (grabH > 0))
        {
            unsigned char* pSrc = Graphics::Surface_GrabRect(pTex, srcX, srcY, grabW, grabH);
            if (pSrc != NULL)
            {
                unsigned char* pDstRow = pPixels + (4 * (dstY * w + dstX));
                unsigned char* pSrcRow = pSrc;
                size_t rowBytes = (size_t)(4 * grabW);
                for (int row = 0; row < grabH; ++row)
                {
                    memcpy(pDstRow, pSrcRow, rowBytes);
                    pDstRow += 4 * w;
                    pSrcRow += 4 * grabW;
                }
                MemoryManager::Free(pSrc);
            }
        }
    }

    if (pPixels == NULL)
    {
        return NULL;
    }

    IBitmap* pBmp = IBitmap::Create();
    pBmp->SetPixelFormat(pf32bit);
    pBmp->SetWidth(w);
    pBmp->SetHeight(h);

    int   stride = 0;
    void* pScan  = NULL;
    void* pToken = pBmp->LockBits(0, &pScan, &stride);
    if (h > 0)
    {
        unsigned char* pSrcRow = pPixels;
        char*          pDstRow = (char*)pScan;
        size_t         rowBytes = (size_t)(4 * w);
        for (int row = 0; row < h; ++row)
        {
            memcpy(pDstRow, pSrcRow, rowBytes);
            pDstRow += stride;
            pSrcRow += rowBytes;
        }
    }
    pBmp->UnlockBits(pToken);
    MemoryManager::Free(pPixels);
    return pBmp;
}
