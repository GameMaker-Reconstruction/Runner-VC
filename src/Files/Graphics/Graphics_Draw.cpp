// ============================================================================
// Files/Graphics/Graphics_Draw.cpp
// 2D color/alpha state, screen/surface clearing, geometric shapes (points,
// lines, triangles, rectangles, circles, ellipses, rounded rectangles,
// arrows, buttons, healthbars), and immediate-mode 2D primitives.
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Code/Code_Error.h"
#include "Files/Runner/YYFile.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics/Graphics_Surface.h"
#include "Files/Graphics/Graphics_Draw.h"


#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics/Graphics_D3D.h"


// Shared primitive texture-page globals owned by PrimBuilder.cpp
extern YYTPageEntry* g_pPrimTPE;
extern float         g_PrimTexturewidth;
extern float         g_PrimTextureheight;

// ============================================================================
// File-scope globals (Files/Graphics/Graphics_Draw.cpp:42-70)
// ============================================================================

float        g_CoordFixScaleX = 1.0f;
float        g_CoordFixScaleY = 1.0f;

SVertex      prim_v[1001];

TColor       Draw_Color       = 0xFF000000u;
unsigned int Draw_Alpha       = 0xFFu;

int          g_NumPrims       = 0;
int          g_PrimType       = 0;
int          g_PrimTexture    = -1;

int          g_circle_steps   = 0;
float        g_circle_cos[65];
float        g_circle_sin[65];

// ============================================================================
// Color & alpha state
// ============================================================================

TColor GR_Draw_Create_Color(int r, int g, int b)
{
    return (TColor)(((unsigned int)(b & 0xFF) << 16) |
                    ((unsigned int)(g & 0xFF) << 8)  |
                    ((unsigned int)(r & 0xFF)));
}

void YYGML_draw_set_colour(TColor _colour)
{
    Draw_Color = (Draw_Alpha << 24) | (_colour & 0x00FFFFFFu);
}

void YYGML_draw_set_alpha(float _alpha)
{
    float a = fminf(1.0f, _alpha);
    unsigned int ia = 0;
    if (a >= 0.0f)
    {
        ia = (unsigned int)(a * 255.0f);
    }
    Draw_Alpha = ia;
    Draw_Color = GR_D3DColor_Change_Alpha(Draw_Color, ia);
}

void GR_Draw_Set_Color3(int red, int green, int blue)
{
    Draw_Color = GR_RGBA_To_D3DColor(red, green, blue, Draw_Alpha);
}

void GR_Draw_Set_Color4(int red, int green, int blue, float _alpha)
{
    float a = fminf(1.0f, _alpha);
    unsigned int ia = 0;
    if (a >= 0.0f)
    {
        ia = (unsigned int)(a * 255.0f);
    }
    Draw_Alpha = ia;
    Draw_Color = GR_RGBA_To_D3DColor(red, green, blue, ia);
}

TColor GR_Draw_Get_Color()
{
    return Draw_Color;
}

int GR_Draw_Get_Color_Red()
{
    return (int)((Draw_Color >> 16) & 0xFFu);
}

int GR_Draw_Get_Color_Green()
{
    return (int)((Draw_Color >> 8) & 0xFFu);
}

int GR_Draw_Get_Color_Blue()
{
    return (int)(Draw_Color & 0xFFu);
}

float GR_Draw_Get_Alpha()
{
    return (float)Draw_Alpha / 255.0f;
}

TColor GR_Draw_Get_D3DColor()
{
    return Draw_Color;
}

// ============================================================================
// Clearing
// ============================================================================

void GR_Draw_Clear(TColor col)
{
    Graphics::Flush();

    const eClearFlags allFlags = (eClearFlags)(eClearFlags_ClearColour | eClearFlags_ClearZBuffer | eClearFlags_ClearStencil);

    if (currenttargets[0] != -1)
    {
        RSurface* pSurf = GR_Surface_Get(currenttargets[0]);
        if (pSurf != NULL &&
            g_ViewPortX == 0 && g_ViewPortY == 0 &&
            g_ViewPortW == pSurf->w && g_ViewPortH == pSurf->h)
        {
            Texture* pTex = (Texture*)GR_Texture_Get_Surface(pSurf->tex);
            if (pTex != NULL && (pTex->width != pSurf->w || pTex->height != pSurf->h))
            {
                int oldX = g_ViewPortX;
                int oldY = g_ViewPortY;
                int oldW = g_ViewPortW;
                int oldH = g_ViewPortH;

                int clearW = (pSurf->w + 1 > pTex->width)  ? pTex->width  : (pSurf->w + 1);
                int clearH = (pSurf->h + 1 > pTex->height) ? pTex->height : (pSurf->h + 1);

                GR_D3D_Set_View_Port(0, 0, clearW, clearH);
                Graphics::Clear(col, 1.0f, 0, allFlags);
                GR_D3D_Set_View_Port(oldX, oldY, oldW, oldH);
                return;
            }
        }
    }

    Graphics::Clear(col, 1.0f, 0, allFlags);
}

void GR_Draw_Clear_Alpha(TColor _col, float _alpha)
{
    unsigned int a = ConvertAlpha(_alpha);
    GR_Draw_Clear(_col | (a << 24));
}

// ============================================================================
// Points & Lines
// ============================================================================

void YYGML_draw_point(float _x1, float _y1)
{
    SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
        ePrimType_POINTLIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertexSimple_Float), 1);

    pV[0].x     = _x1 + (g_CoordFixScaleX * 0.01f);
    pV[0].y     = _y1 + (g_CoordFixScaleY * 0.01f);
    pV[0].z     = GR_Depth;
    pV[0].color = Draw_Color;
}

void YYGML_draw_point_ext(float _x1, float _y1, TColor _c1)
{
    SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
        ePrimType_POINTLIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertexSimple_Float), 1);

    pV[0].x     = _x1 + (g_CoordFixScaleX * 0.01f);
    pV[0].y     = _y1 + (g_CoordFixScaleY * 0.01f);
    pV[0].z     = GR_Depth;
    pV[0].color = (Draw_Alpha << 24) | (_c1 & 0x00FFFFFFu);
}

void GR_Draw_Line(float x1, float y1, float x2, float y2)
{
    SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
        ePrimType_LINELIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertexSimple_Float), 2);

    float fx = g_CoordFixScaleX * 0.01f;
    float fy = g_CoordFixScaleY * 0.01f;

    pV[0].x     = x1 + fx;
    pV[0].y     = y1 + fy;
    pV[0].z     = GR_Depth;
    pV[0].color = Draw_Color;

    pV[1].x     = x2 + fx;
    pV[1].y     = y2 + fy;
    pV[1].z     = GR_Depth;
    pV[1].color = Draw_Color;
}

void GR_Draw_Line_Width(float x1, float y1, float x2, float y2, float w)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    if (len == 0.0f)
    {
        return;
    }

    SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
        ePrimType_TRIFAN, g_SolidWhiteTexturePtr->tex, sizeof(SVertexSimple_Float), 4);

    float ax = x1 + (g_CoordFixScaleX * 0.01f);
    float bx = x2 + (g_CoordFixScaleX * 0.01f);
    float ay = y1 + (g_CoordFixScaleY * 0.01f);
    float by = y2 + (g_CoordFixScaleY * 0.01f);

    float nx = ((bx - ax) * (w * 0.5f)) / len;
    float ny = ((by - ay) * (w * 0.5f)) / len;

    pV[0].x     = ax - ny;
    pV[0].y     = ay + nx;
    pV[0].z     = GR_Depth;
    pV[0].color = Draw_Color;

    pV[1].x     = bx - ny;
    pV[1].y     = by + nx;
    pV[1].z     = GR_Depth;
    pV[1].color = Draw_Color;

    pV[2].x     = bx + ny;
    pV[2].y     = by - nx;
    pV[2].z     = GR_Depth;
    pV[2].color = Draw_Color;

    pV[3].x     = ax + ny;
    pV[3].y     = ay - nx;
    pV[3].z     = GR_Depth;
    pV[3].color = Draw_Color;
}

void GR_Draw_Line_Ext(float x1, float y1, float x2, float y2, TColor c1, TColor c2)
{
    SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
        ePrimType_LINELIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertexSimple_Float), 2);

    float fx = g_CoordFixScaleX * 0.01f;
    float fy = g_CoordFixScaleY * 0.01f;

    pV[0].x     = x1 + fx;
    pV[0].y     = y1 + fy;
    pV[0].z     = GR_Depth;
    pV[0].color = GR_Color_To_D3DColor(c1, Draw_Alpha);

    pV[1].x     = x2 + fx;
    pV[1].y     = y2 + fy;
    pV[1].z     = GR_Depth;
    pV[1].color = GR_Color_To_D3DColor(c2, Draw_Alpha);
}

void GR_Draw_Line_Width_Ext(float x1, float y1, float x2, float y2, float w, TColor c1, TColor c2)
{
    SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
        ePrimType_TRIFAN, g_SolidWhiteTexturePtr->tex, sizeof(SVertexSimple_Float), 4);

    float ax = x1 + (g_CoordFixScaleX * 0.01f);
    float bx = x2 + (g_CoordFixScaleX * 0.01f);
    float ay = y1 + (g_CoordFixScaleY * 0.01f);
    float by = y2 + (g_CoordFixScaleY * 0.01f);

    float len = sqrtf((by - ay) * (by - ay) + (bx - ax) * (bx - ax));
    float nx  = ((bx - ax) * (w * 0.5f)) / len;
    float ny  = ((by - ay) * (w * 0.5f)) / len;

    TColor col1 = GR_Color_To_D3DColor(c1, Draw_Alpha);
    TColor col2 = GR_Color_To_D3DColor(c2, Draw_Alpha);

    pV[0].x     = ax - ny;
    pV[0].y     = ay + nx;
    pV[0].z     = GR_Depth;
    pV[0].color = col1;

    pV[1].x     = bx - ny;
    pV[1].y     = by + nx;
    pV[1].z     = GR_Depth;
    pV[1].color = col2;

    pV[2].x     = bx + ny;
    pV[2].y     = by - nx;
    pV[2].z     = GR_Depth;
    pV[2].color = col2;

    pV[3].x     = ax + ny;
    pV[3].y     = ay - nx;
    pV[3].z     = GR_Depth;
    pV[3].color = col1;
}

// ============================================================================
// Triangles & Rectangles
// ============================================================================

void GR_Draw_Triangle(float x1, float y1, float x2, float y2, float x3, float y3, bool outline)
{
    float fx = g_CoordFixScaleX * 0.01f;
    float fy = g_CoordFixScaleY * 0.01f;
    float px1 = x1 + fx;
    float px2 = x2 + fx;
    float px3 = x3 + fx;
    float py1 = y1 + fy;
    float py2 = y2 + fy;
    float py3 = y3 + fy;
    TColor col = Draw_Color;

    SVertex* pV;
    if (outline)
    {
        pV = (SVertex*)Graphics::AllocVerts(ePrimType_LINESTRIP, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 4);
        pV[0].x = px1; pV[0].y = py1; pV[0].z = GR_Depth; pV[0].color = col;
        pV[1].x = px2; pV[1].y = py2; pV[1].z = GR_Depth; pV[1].color = col;
        pV[2].x = px3; pV[2].y = py3; pV[2].z = GR_Depth; pV[2].color = col;
        pV[3].x = px1; pV[3].y = py1; pV[3].z = GR_Depth; pV[3].color = col;
    }
    else
    {
        pV = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 3);
        pV[0].x = px1; pV[0].y = py1; pV[0].z = GR_Depth; pV[0].color = col;
        pV[1].x = px2; pV[1].y = py2; pV[1].z = GR_Depth; pV[1].color = col;
        pV[2].x = px3; pV[2].y = py3; pV[2].z = GR_Depth; pV[2].color = col;
    }
}

void GR_Draw_Triangle_Ext(
    float x1, float y1, float x2, float y2, float x3, float y3,
    TColor c1, TColor c2, TColor c3, bool outline)
{
    float fx = g_CoordFixScaleX * 0.01f;
    float fy = g_CoordFixScaleY * 0.01f;
    float px1 = x1 + fx;
    float px2 = x2 + fx;
    float px3 = x3 + fx;
    float py1 = y1 + fy;
    float py2 = y2 + fy;
    float py3 = y3 + fy;

    SVertex* pV;
    if (outline)
    {
        pV = (SVertex*)Graphics::AllocVerts(ePrimType_LINESTRIP, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 4);
        TColor col1 = GR_Color_To_D3DColor(c1, Draw_Alpha);
        pV[0].x = px1; pV[0].y = py1; pV[0].z = GR_Depth; pV[0].color = col1;
        pV[1].x = px2; pV[1].y = py2; pV[1].z = GR_Depth; pV[1].color = GR_Color_To_D3DColor(c2, Draw_Alpha);
        pV[2].x = px3; pV[2].y = py3; pV[2].z = GR_Depth; pV[2].color = GR_Color_To_D3DColor(c3, Draw_Alpha);
        pV[3].x = px1; pV[3].y = py1; pV[3].z = GR_Depth; pV[3].color = col1;
    }
    else
    {
        pV = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 3);
        pV[0].x = px1; pV[0].y = py1; pV[0].z = GR_Depth; pV[0].color = GR_Color_To_D3DColor(c1, Draw_Alpha);
        pV[1].x = px2; pV[1].y = py2; pV[1].z = GR_Depth; pV[1].color = GR_Color_To_D3DColor(c2, Draw_Alpha);
        pV[2].x = px3; pV[2].y = py3; pV[2].z = GR_Depth; pV[2].color = GR_Color_To_D3DColor(c3, Draw_Alpha);
    }
}

void YYGML_draw_rectangle(float _x1, float _y1, float _x2, float _y2, bool _outline)
{
    float xMax = fmaxf(_x1, _x2);
    float xMin = fminf(_x2, _x1);
    float yMax = fmaxf(_y1, _y2);
    float yMin = fminf(_y2, _y1);
    TColor col = Draw_Color;

    if (_outline)
    {
        SVertex* pV = (SVertex*)Graphics::AllocVerts(ePrimType_LINESTRIP, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 5);
        float fx = g_CoordFixScaleX * 0.01f;
        float fy = g_CoordFixScaleY * 0.01f;
        float lx = xMin + fx;
        float rx = xMax + fx;
        float ty = yMin + fy;
        float by = yMax + fy;
        float z  = GR_Depth;

        pV[0].x = lx; pV[0].y = ty; pV[0].z = z; pV[0].color = col;
        pV[1].x = rx; pV[1].y = ty; pV[1].z = z; pV[1].color = col;
        pV[2].x = rx; pV[2].y = by; pV[2].z = z; pV[2].color = col;
        pV[3].x = lx; pV[3].y = by; pV[3].z = z; pV[3].color = col;
        pV[4].x = lx; pV[4].y = ty; pV[4].z = z; pV[4].color = col;

        // Corner pixels so endpoints of outline segments never drop on GL/D3D
        SVertex* pP = (SVertex*)Graphics::AllocVerts(ePrimType_POINTLIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 4);
        z = GR_Depth;
        pP[0].x = lx; pP[0].y = ty; pP[0].z = z; pP[0].color = col;
        pP[1].x = rx; pP[1].y = ty; pP[1].z = z; pP[1].color = col;
        pP[2].x = rx; pP[2].y = by; pP[2].z = z; pP[2].color = col;
        pP[3].x = lx; pP[3].y = by; pP[3].z = z; pP[3].color = col;
    }
    else
    {
        SVertex* pV = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 6);
        float rx = xMax + g_CoordFixScaleX;
        float by = yMax + g_CoordFixScaleY;
        float z  = GR_Depth;

        pV[0].x = xMin; pV[0].y = yMin; pV[0].z = z; pV[0].color = col;
        pV[1].x = rx;   pV[1].y = yMin; pV[1].z = z; pV[1].color = col;
        pV[2].x = rx;   pV[2].y = by;   pV[2].z = z; pV[2].color = col;
        pV[3].x = rx;   pV[3].y = by;   pV[3].z = z; pV[3].color = col;
        pV[4].x = xMin; pV[4].y = by;   pV[4].z = z; pV[4].color = col;
        pV[5].x = xMin; pV[5].y = yMin; pV[5].z = z; pV[5].color = col;
    }
}

void GR_Draw_Rectangle_Ext(
    float x1, float y1, float x2, float y2,
    TColor c1, TColor c2, TColor c3, TColor c4, bool outline)
{
    SVertex* pV;
    float ax, ay, bx, by;
    if (outline)
    {
        float fx = g_CoordFixScaleX * 0.01f;
        float fy = g_CoordFixScaleY * 0.01f;
        ax = x1 + fx;
        ay = y1 + fy;
        bx = x2 + fx;
        by = y2 + fy;
        pV = (SVertex*)Graphics::AllocVerts(ePrimType_LINESTRIP, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 5);
    }
    else
    {
        ax = x1;
        ay = y1;
        bx = x2 + g_CoordFixScaleX;
        by = y2 + g_CoordFixScaleY;
        pV = (SVertex*)Graphics::AllocVerts(ePrimType_TRIFAN, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 5);
    }

    float xMax = fmaxf(ax, bx);
    float yMax = fmaxf(ay, by);
    float xMin = fminf(bx, ax);
    float yMin = fminf(by, ay);

    if (xMax == (float)(int)floorf(xMax))
    {
        xMax += 0.01f;
    }
    if (yMax == (float)(int)floorf(yMax))
    {
        yMax += 0.01f;
    }

    uint32 col1 = (Draw_Alpha << 24) | (c1 & 0x00FFFFFFu);
    uint32 col2 = (Draw_Alpha << 24) | (c2 & 0x00FFFFFFu);
    uint32 col3 = (Draw_Alpha << 24) | (c3 & 0x00FFFFFFu);
    uint32 col4 = (Draw_Alpha << 24) | (c4 & 0x00FFFFFFu);

    pV[0].x = xMin; pV[0].y = yMin; pV[0].z = GR_Depth; pV[0].color = col1;
    pV[1].x = xMax; pV[1].y = yMin; pV[1].z = GR_Depth; pV[1].color = col2;
    pV[2].x = xMax; pV[2].y = yMax; pV[2].z = GR_Depth; pV[2].color = col3;
    pV[3].x = xMin; pV[3].y = yMax; pV[3].z = GR_Depth; pV[3].color = col4;
    pV[4].x = xMin; pV[4].y = yMin; pV[4].z = GR_Depth; pV[4].color = col1;
}

// ============================================================================
// Circles, Ellipses, and Rounded Rectangles
// ============================================================================

void GR_Draw_Circle_Precision(int numb)
{
    int steps = numb;
    if (steps < 4)
    {
        steps = 4;
    }
    if (steps > 64)
    {
        steps = 64;
    }
    g_circle_steps = (steps / 4) * 4;

    for (int i = 0; i <= g_circle_steps; ++i)
    {
        float ang = (float)(i * 2) * 3.1415927f / (float)g_circle_steps;
        g_circle_cos[i] = cosf(ang);
        g_circle_sin[i] = sinf(ang);
    }
}

void _Draw_Ellipse(float x1, float y1, float x2, float y2, TColor c1, TColor c2, bool outline)
{
    float xm = (x1 + x2) * 0.5f;
    float ym = (y1 + y2) * 0.5f;
    float rx = fabsf((x1 - x2) * 0.5f);
    float ry = fabsf((y1 - y2) * 0.5f);

    if (outline)
    {
        SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
            ePrimType_LINESTRIP, g_SolidWhiteTexturePtr->tex, sizeof(SVertexSimple_Float), g_circle_steps + 1);
        for (int i = 0; i <= g_circle_steps; ++i)
        {
            pV[i].x     = xm + g_circle_cos[i] * rx;
            pV[i].y     = ym + g_circle_sin[i] * ry;
            pV[i].z     = GR_Depth;
            pV[i].color = c2;
        }
    }
    else
    {
        SVertexSimple_Float* pV = (SVertexSimple_Float*)Graphics::AllocVerts(
            ePrimType_TRILIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertexSimple_Float), g_circle_steps * 3);
        for (int i = 0; i < g_circle_steps; ++i)
        {
            SVertexSimple_Float* pTri = &pV[i * 3];
            pTri[0].x     = xm;
            pTri[0].y     = ym;
            pTri[0].z     = GR_Depth;
            pTri[0].color = c1;

            pTri[1].x     = xm + g_circle_cos[i] * rx;
            pTri[1].y     = ym + g_circle_sin[i] * ry;
            pTri[1].z     = GR_Depth;
            pTri[1].color = c2;

            pTri[2].x     = xm + g_circle_cos[i + 1] * rx;
            pTri[2].y     = ym + g_circle_sin[i + 1] * ry;
            pTri[2].z     = GR_Depth;
            pTri[2].color = c2;
        }
    }
}

void GR_Draw_Circle(float xm, float ym, float r, bool outline)
{
    _Draw_Ellipse(xm - r, ym - r, xm + r, ym + r, Draw_Color, Draw_Color, outline);
}

void GR_Draw_Circle_Ext(float xm, float ym, float r, TColor c1, TColor c2, bool outline)
{
    TColor col1 = GR_Color_To_D3DColor(c1, Draw_Alpha);
    TColor col2 = GR_Color_To_D3DColor(c2, Draw_Alpha);
    _Draw_Ellipse(xm - r, ym - r, xm + r, ym + r, col1, col2, outline);
}

void GR_Draw_Ellipse(float x1, float y1, float x2, float y2, bool outline)
{
    _Draw_Ellipse(x1, y1, x2, y2, Draw_Color, Draw_Color, outline);
}

void GR_Draw_Ellipse_Ext(float x1, float y1, float x2, float y2, TColor c1, TColor c2, bool outline)
{
    TColor col1 = GR_Color_To_D3DColor(c1, Draw_Alpha);
    TColor col2 = GR_Color_To_D3DColor(c2, Draw_Alpha);
    _Draw_Ellipse(x1, y1, x2, y2, col1, col2, outline);
}

void _Draw_RoundRect(
    float x1, float y1, float x2, float y2,
    float w, float h,
    TColor c1, TColor c2, bool outline)
{
    float width  = fabsf(x2 - x1);
    float cw     = fminf(width, w);
    float height = fabsf(y2 - y1);
    float ch     = fminf(height, h);

    float xm = (x1 + x2) * 0.5f;
    float ym = (y1 + y2) * 0.5f;
    float dx = (width * 0.5f) - (cw * 0.5f);
    float dy = (height * 0.5f) - (ch * 0.5f);

    ePrimType prim = outline ? ePrimType_LINESTRIP : ePrimType_TRIFAN;
    SVertex* pV = (SVertex*)Graphics::AllocVerts(prim, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), g_circle_steps + 6);

    pV[0].u     = 0.0f;
    pV[0].v     = 0.0f;
    pV[0].color = c1;
    pV[0].x     = xm;
    pV[0].y     = ym;
    pV[0].z     = GR_Depth;

    int idx = 1;
    int q1 = g_circle_steps / 4;
    for (int i = 0; i <= q1; ++i)
    {
        pV[idx].u     = 0.0f;
        pV[idx].v     = 0.0f;
        pV[idx].color = c2;
        pV[idx].x     = (xm + dx) + (g_circle_cos[i] * cw * 0.5f);
        pV[idx].y     = (ym + dy) + (g_circle_sin[i] * ch * 0.5f);
        pV[idx].z     = GR_Depth;
        idx++;
    }

    int q2 = g_circle_steps / 2;
    for (int i = q1; i <= q2; ++i)
    {
        pV[idx].u     = 0.0f;
        pV[idx].v     = 0.0f;
        pV[idx].color = c2;
        pV[idx].x     = (xm - dx) + (g_circle_cos[i] * cw * 0.5f);
        pV[idx].y     = (ym + dy) + (g_circle_sin[i] * ch * 0.5f);
        pV[idx].z     = GR_Depth;
        idx++;
    }

    int q3 = 3 * (g_circle_steps / 4);
    for (int i = q2; i <= q3; ++i)
    {
        pV[idx].u     = 0.0f;
        pV[idx].v     = 0.0f;
        pV[idx].color = c2;
        pV[idx].x     = (xm - dx) + (g_circle_cos[i] * cw * 0.5f);
        pV[idx].y     = (ym - dy) + (g_circle_sin[i] * ch * 0.5f);
        pV[idx].z     = GR_Depth;
        idx++;
    }

    for (int i = q3; i <= g_circle_steps; ++i)
    {
        pV[idx].u     = 0.0f;
        pV[idx].v     = 0.0f;
        pV[idx].color = c2;
        pV[idx].x     = (xm + dx) + (g_circle_cos[i] * cw * 0.5f);
        pV[idx].y     = (ym - dy) + (g_circle_sin[i] * ch * 0.5f);
        pV[idx].z     = GR_Depth;
        idx++;
    }

    pV[idx] = pV[1];
    if (outline)
    {
        pV[0] = pV[1];
    }
}

void GR_Draw_RoundRect(float x1, float y1, float x2, float y2, float w, float h, bool outline)
{
    float xMax = fmaxf(x1, x2);
    float yMax = fmaxf(y1, y2);
    float xMin = fminf(x2, x1);
    float yMin = fminf(y2, y1);

    if (xMax == (float)(int)floorf(xMax))
    {
        xMax += 0.01f;
    }
    if (yMax == (float)(int)floorf(yMax))
    {
        yMax += 0.01f;
    }

    _Draw_RoundRect(xMin, yMin, xMax, yMax, w, h, Draw_Color, Draw_Color, outline);
}

void GR_Draw_RoundRect_Ext(
    float x1, float y1, float x2, float y2,
    float w, float h,
    TColor c1, TColor c2, bool outline)
{
    float xMax = fmaxf(x1, x2);
    float yMax = fmaxf(y1, y2);
    float xMin = fminf(x2, x1);
    float yMin = fminf(y2, y1);

    if (xMax == (float)(int)floorf(xMax))
    {
        xMax += 0.01f;
    }
    if (yMax == (float)(int)floorf(yMax))
    {
        yMax += 0.01f;
    }

    TColor col1 = GR_Color_To_D3DColor(c1, Draw_Alpha);
    TColor col2 = GR_Color_To_D3DColor(c2, Draw_Alpha);
    _Draw_RoundRect(xMin, yMin, xMax, yMax, w, h, col1, col2, outline);
}

// ============================================================================
// 2D Immediate-mode primitives
// ============================================================================

void GR_Draw_Primitive_Begin(int kind, intptr_t tex)
{
    g_NumPrims    = 0;
    g_PrimType    = kind;
    g_PrimTexture = (int)tex;
    g_pPrimTPE    = NULL;

    if (GR_Texture_Exists((int)tex))
    {
        g_PrimTexture = (int)tex;
    }
    else if (tex == -1 || (uintptr_t)tex < 0x4001u)
    {
        if (tex != -1)
        {
            Error_Show_Action("Illegal texture supplied.", true);
        }
    }
    else
    {
        g_pPrimTPE    = (YYTPageEntry*)tex;
        g_PrimTexture = g_pPrimTPE->tp;
        Texture* pTex = (Texture*)tex_textures.arr[g_PrimTexture]->tex;
        g_PrimTexturewidth  = (float)pTex->width;
        g_PrimTextureheight = (float)pTex->height;
    }
}

void GR_Draw_Vertex(float _x, float _y)
{
    if (g_NumPrims <= 1000)
    {
        SVertex& v = prim_v[g_NumPrims];
        v.x     = _x;
        v.y     = _y;
        v.z     = GR_Depth;
        v.color = Draw_Color;
        v.u     = 0.0f;
        v.v     = 0.0f;
        g_NumPrims++;
    }
}

void GR_Draw_Vertex_Color(float _x, float _y, TColor _col, float _alpha)
{
    if (g_NumPrims <= 1000)
    {
        unsigned int a = ConvertAlpha(_alpha);
        SVertex& v = prim_v[g_NumPrims];
        v.x     = _x;
        v.y     = _y;
        v.z     = GR_Depth;
        v.color = GR_Color_To_D3DColor(_col, a);
        v.u     = 0.0f;
        v.v     = 0.0f;
        g_NumPrims++;
    }
}

void GR_Draw_Vertex_Texture(float _x, float _y, float _u, float _v)
{
    if (g_NumPrims <= 1000)
    {
        SVertex& v = prim_v[g_NumPrims];
        v.x     = _x;
        v.y     = _y;
        v.z     = GR_Depth;
        v.color = Draw_Color;
        if (g_pPrimTPE != NULL)
        {
            v.u = ((float)g_pPrimTPE->CropWidth  * _u + (float)g_pPrimTPE->x) / g_PrimTexturewidth;
            v.v = ((float)g_pPrimTPE->CropHeight * _v + (float)g_pPrimTPE->y) / g_PrimTextureheight;
        }
        else
        {
            v.u = _u;
            v.v = _v;
        }
        g_NumPrims++;
    }
}

void GR_Draw_Vertex_Texture_Color(float _x, float _y, float _u, float _v, TColor _col, float _alpha)
{
    if (g_NumPrims <= 1000)
    {
        unsigned int a = ConvertAlpha(_alpha);
        SVertex& v = prim_v[g_NumPrims];
        v.x     = _x;
        v.y     = _y;
        v.z     = GR_Depth;
        v.color = GR_Color_To_D3DColor(_col, a);
        if (g_pPrimTPE != NULL)
        {
            v.u = ((float)g_pPrimTPE->CropWidth  * _u + (float)g_pPrimTPE->x) / g_PrimTexturewidth;
            v.v = ((float)g_pPrimTPE->CropHeight * _v + (float)g_pPrimTPE->y) / g_PrimTextureheight;
        }
        else
        {
            v.u = _u;
            v.v = _v;
        }
        g_NumPrims++;
    }
}

void GR_Draw_Primitive_End()
{
    int primCount = 0;
    switch (g_PrimType)
    {
        case ePrimType_POINTLIST:
            primCount = g_NumPrims;
            break;
        case ePrimType_LINELIST:
            primCount = g_NumPrims / 2;
            break;
        case ePrimType_LINESTRIP:
            primCount = g_NumPrims - 1;
            break;
        case ePrimType_TRILIST:
            primCount = g_NumPrims / 3;
            break;
        case ePrimType_TRISTRIP:
        case ePrimType_TRIFAN:
            primCount = g_NumPrims - 2;
            break;
        default:
            return;
    }

    void* pTex = NULL;
    if (GR_Texture_Exists(g_PrimTexture))
    {
        pTex = tex_textures.arr[g_PrimTexture]->tex;
    }

    if (primCount > 0)
    {
        void* pDest = Graphics::AllocVerts((ePrimType)g_PrimType, pTex, sizeof(SVertex), g_NumPrims);
        memcpy(pDest, prim_v, (size_t)g_NumPrims * sizeof(SVertex));
    }
}

// ============================================================================
// Arrow, Button, Healthbar, and Module Initialization
// ============================================================================

void GR_Draw_Arrow(float x1, float y1, float x2, float y2, float size)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    if (len == 0.0f)
    {
        return;
    }

    float headLen = fminf(len, size);
    float hx = (dx * headLen) / len;
    float hy = (dy * headLen) / len;

    // Shaft
    SVertexSimple_Float* pLine = (SVertexSimple_Float*)Graphics::AllocVerts(
        ePrimType_LINELIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertexSimple_Float), 2);
    float fx = g_CoordFixScaleX * 0.01f;
    float fy = g_CoordFixScaleY * 0.01f;

    pLine[0].x     = x1 + fx;
    pLine[0].y     = y1 + fy;
    pLine[0].z     = GR_Depth;
    pLine[0].color = Draw_Color;

    pLine[1].x     = x2 + fx;
    pLine[1].y     = y2 + fy;
    pLine[1].z     = GR_Depth;
    pLine[1].color = Draw_Color;

    // Arrowhead triangle
    float bx = x2 - hx;
    float by = y2 - hy;
    float px1 = (bx - hy / 3.0f) + fx;
    float py1 = (by + hx / 3.0f) + fy;
    float px2 = x2 + fx;
    float py2 = y2 + fy;
    float px3 = (bx + hy / 3.0f) + fx;
    float py3 = (by - hx / 3.0f) + fy;

    SVertex* pTri = (SVertex*)Graphics::AllocVerts(
        ePrimType_TRILIST, g_SolidWhiteTexturePtr->tex, sizeof(SVertex), 3);
    TColor col = Draw_Color;
    float  z   = GR_Depth;

    pTri[0].x = px1; pTri[0].y = py1; pTri[0].z = z; pTri[0].color = col;
    pTri[1].x = px2; pTri[1].y = py2; pTri[1].z = z; pTri[1].color = col;
    pTri[2].x = px3; pTri[2].y = py3; pTri[2].z = z; pTri[2].color = col;
}

void GR_Draw_Button(float x1, float y1, float x2, float y2, bool down)
{
    TColor topLeftCol     = down ? 0x00FFFFFFu : 0x00808080u;
    TColor bottomRightCol = down ? 0x00808080u : 0x00FFFFFFu;

    GR_Draw_Triangle_Ext(x1, y1, x2, y1, x1, y2, topLeftCol, topLeftCol, topLeftCol, false);
    GR_Draw_Triangle_Ext(x1, y2, x2, y1, x2, y2, bottomRightCol, bottomRightCol, bottomRightCol, false);
    YYGML_draw_rectangle(x1 + 2.0f, y1 + 2.0f, x2 - 2.0f, y2 - 2.0f, false);
}

void GR_Draw_Healthbar(
    float x1, float y1, float x2, float y2,
    float amount,
    TColor backcol, TColor mincol, TColor midcol, TColor maxcol,
    int direction, bool showborder, bool showback)
{
    if (showborder)
    {
        GR_Draw_Rectangle_Ext(x1, y1, x2, y2, backcol, backcol, backcol, backcol, false);
        if (showback)
        {
            GR_Draw_Rectangle_Ext(x1, y1, x2, y2, 0, 0, 0, 0, true);
        }
    }

    float amt = fminf(100.0f, fmaxf(0.0f, amount));
    if (amt == 0.0f)
    {
        return;
    }

    float frac = amt / 100.0f;
    float bx1 = x1;
    float by1 = y1;
    float bx2 = x2;
    float by2 = y2;

    switch (direction)
    {
        case 0:
            bx2 = bx1 + (bx2 - bx1) * frac;
            break;
        case 1:
            bx1 = bx2 - (bx2 - bx1) * frac;
            break;
        case 2:
            by2 = by1 + (by2 - by1) * frac;
            break;
        case 3:
            by1 = by2 - (by2 - by1) * frac;
            break;
        default:
            bx2 = bx1 + (bx2 - bx1) * frac;
            break;
    }

    TColor barCol;
    if (amt <= 50.0f)
    {
        barCol = GR_Color_Merge(mincol, midcol, amt / 50.0f);
    }
    else
    {
        barCol = GR_Color_Merge(midcol, maxcol, (amt - 50.0f) / 50.0f);
    }

    GR_Draw_Rectangle_Ext(bx1, by1, bx2, by2, barCol, barCol, barCol, barCol, false);
    if (showback)
    {
        GR_Draw_Rectangle_Ext(bx1, by1, bx2, by2, 0, 0, 0, 0, true);
    }
}

void INITIALIZE_Graphics_Draw()
{
    GR_Draw_Circle_Precision(24);
}
