// ============================================================================
// Files/Graphics/PrimBuilder.cpp
// 3D immediate-mode primitive batching (SVertexNormal), strip/fan overflow
// continuation, GraphicsRecorder integration, and 3D shape generation
// (block, cylinder, cone, ellipsoid, wall, floor).
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Vector3.h"
#include "Files/Runner/YYFile.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Graphics/PrimBuilder.h"


#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/GraphicsRecorder.h"
#include "Files/Graphics/Graphics_D3D.h"


// ============================================================================
// File-scope tables & globals (Files/Graphics/PrimBuilder.cpp:40-79)
// ============================================================================

static const int sg_nMaxVertsOfKind[7] = {
    0, 1000, 1000, 1000, 999, 1000, 1000
};

static const ePrimType sg_PrimTypeMap[6] = {
    ePrimType_POINTLIST,
    ePrimType_LINELIST,
    ePrimType_LINESTRIP,
    ePrimType_TRILIST,
    ePrimType_TRISTRIP,
    ePrimType_TRIFAN
};

SVertexNormal*    g_pCurrVertex       = NULL;
SVertexNormal     g_prim_v[1001];
int               prim_numb           = 0;
int               prim_kind           = 0;
int               prim_tex            = -1;
YYTPageEntry*     g_pPrimTPE          = NULL;
float             g_PrimTexturewidth  = 0.0f;
float             g_PrimTextureheight = 0.0f;
int               g_CurrMaxPBVerts    = 1000;
GraphicsRecorder* g_pRecorder         = NULL;

// ============================================================================
// Primitive batch flushing & overflow handling
// ============================================================================

bool HandleOverflow()
{
    SVertexNormal v0;
    SVertexNormal v1;
    int oldCount = prim_numb;

    if (prim_kind == ePrimType_TRIFAN)
    {
        v0 = g_prim_v[0];
        v1 = g_prim_v[oldCount - 1];
    }
    else if (prim_kind == ePrimType_TRISTRIP)
    {
        v0 = g_prim_v[oldCount - 2];
        v1 = g_prim_v[oldCount - 1];
    }
    else if (prim_kind == ePrimType_LINESTRIP)
    {
        v0 = g_prim_v[oldCount - 1];
    }

    GR_3D_Primitive_End();

    prim_numb = 0;
    switch (prim_kind)
    {
        case ePrimType_LINESTRIP:
            g_prim_v[0] = v0;
            prim_numb = 1;
            return true;

        case ePrimType_TRISTRIP:
            g_prim_v[0] = v0;
            if ((oldCount & 1) != 0)
            {
                // Insert degenerate repeat vertex to preserve triangle winding
                g_prim_v[1] = v0;
                g_prim_v[2] = v1;
                prim_numb = 3;
            }
            else
            {
                g_prim_v[1] = v1;
                prim_numb = 2;
            }
            return true;

        case ePrimType_TRIFAN:
            g_prim_v[0] = v0;
            g_prim_v[1] = v1;
            prim_numb = 2;
            return true;

        default:
            return true;
    }
}

void GR_3D_Primitive_Begin(int kind, intptr_t tex)
{
    prim_numb  = 0;
    prim_kind  = kind;
    prim_tex   = -1;
    g_pPrimTPE = NULL;

    if (GR_Texture_Exists((int)tex))
    {
        prim_tex = (int)tex;
    }
    else if (tex != -1)
    {
        g_pPrimTPE = (YYTPageEntry*)tex;
        prim_tex   = g_pPrimTPE->tp;
        Texture* pTex = (Texture*)tex_textures.arr[prim_tex]->tex;
        g_PrimTexturewidth  = (float)pTex->width;
        g_PrimTextureheight = (float)pTex->height;
    }

    g_CurrMaxPBVerts = sg_nMaxVertsOfKind[kind];
}

void GR_3D_Primitive_End()
{
    if ((unsigned int)(prim_kind - 1) <= 5u)
    {
        ePrimType primType = sg_PrimTypeMap[prim_kind - 1];
        if (g_pRecorder != NULL)
        {
            g_pRecorder->AddPrims(primType, prim_numb, g_prim_v);
        }
        else
        {
            void* pSurf = GR_Texture_Get_Surface(prim_tex);
            void* pDest = Graphics::AllocVerts(primType, pSurf, sizeof(SVertexNormal), prim_numb);
            memcpy(pDest, g_prim_v, (size_t)prim_numb * sizeof(SVertexNormal));
        }
    }
}

// ============================================================================
// Immediate-mode 3D vertex submission
// ============================================================================

void GR_3D_Vertex(float _x, float _y, float _z)
{
    if (prim_numb >= g_CurrMaxPBVerts)
    {
        HandleOverflow();
    }

    SVertexNormal& v = g_prim_v[prim_numb];
    v.p.X   = _x;
    v.p.Y   = _y;
    v.p.Z   = _z;
    v.n.X   = 0.0f;
    v.n.Y   = 0.0f;
    v.n.Z   = 0.0f;
    v.color = Draw_Color & 0xFFFFFFFEu;
    v.u     = 0.0f;
    v.v     = 0.0f;
    prim_numb++;
}

void GR_3D_Vertex_Color(float _x, float _y, float _z, TColor _col, float _alpha)
{
    if (prim_numb >= g_CurrMaxPBVerts)
    {
        HandleOverflow();
    }

    unsigned int a = ConvertAlpha(_alpha);
    SVertexNormal& v = g_prim_v[prim_numb];
    v.p.X   = _x;
    v.p.Y   = _y;
    v.p.Z   = _z;
    v.n.X   = 0.0f;
    v.n.Y   = 0.0f;
    v.n.Z   = 0.0f;
    v.color = GR_Color_To_D3DColor(_col | 1u, a);
    v.u     = 0.0f;
    v.v     = 0.0f;
    prim_numb++;
}

void GR_3D_Vertex_Texture(float _x, float _y, float _z, float _u, float _v)
{
    if (prim_numb >= g_CurrMaxPBVerts)
    {
        HandleOverflow();
    }

    SVertexNormal& v = g_prim_v[prim_numb];
    v.p.X   = _x;
    v.p.Y   = _y;
    v.p.Z   = _z;
    v.n.X   = 0.0f;
    v.n.Y   = 0.0f;
    v.n.Z   = 0.0f;
    v.color = Draw_Color & 0xFFFFFFFEu;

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

    prim_numb++;
}

void GR_3D_Vertex_Texture_Color(float _x, float _y, float _z, float _u, float _v, TColor _col, float _alpha)
{
    if (prim_numb >= g_CurrMaxPBVerts)
    {
        HandleOverflow();
    }

    unsigned int a = ConvertAlpha(_alpha);
    SVertexNormal& v = g_prim_v[prim_numb];
    v.p.X   = _x;
    v.p.Y   = _y;
    v.p.Z   = _z;
    v.n.X   = 0.0f;
    v.n.Y   = 0.0f;
    v.n.Z   = 0.0f;
    v.color = GR_Color_To_D3DColor(_col | 1u, a);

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

    prim_numb++;
}

void GR_3D_Vertex_N(float _x, float _y, float _z, float _nx, float _ny, float _nz)
{
    if (prim_numb >= g_CurrMaxPBVerts)
    {
        HandleOverflow();
    }

    SVertexNormal& v = g_prim_v[prim_numb];
    v.p.X   = _x;
    v.p.Y   = _y;
    v.p.Z   = _z;
    v.n.X   = _nx;
    v.n.Y   = _ny;
    v.n.Z   = _nz;
    v.color = Draw_Color & 0xFFFFFFFEu;
    v.u     = 0.0f;
    v.v     = 0.0f;
    prim_numb++;
}

void GR_3D_Vertex_N_Color(
    float _x, float _y, float _z,
    float _nx, float _ny, float _nz,
    TColor _col, float _alpha)
{
    if (prim_numb >= g_CurrMaxPBVerts)
    {
        HandleOverflow();
    }

    unsigned int a = ConvertAlpha(_alpha);
    SVertexNormal& v = g_prim_v[prim_numb];
    v.p.X   = _x;
    v.p.Y   = _y;
    v.p.Z   = _z;
    v.n.X   = _nx;
    v.n.Y   = _ny;
    v.n.Z   = _nz;
    v.color = GR_Color_To_D3DColor(_col | 1u, a);
    v.u     = 0.0f;
    v.v     = 0.0f;
    prim_numb++;
}

void GR_3D_Vertex_N_Texture(
    float _x, float _y, float _z,
    float _nx, float _ny, float _nz,
    float _u, float _v)
{
    if (prim_numb >= g_CurrMaxPBVerts)
    {
        HandleOverflow();
    }

    SVertexNormal& v = g_prim_v[prim_numb];
    v.p.X   = _x;
    v.p.Y   = _y;
    v.p.Z   = _z;
    v.n.X   = _nx;
    v.n.Y   = _ny;
    v.n.Z   = _nz;
    v.color = Draw_Color & 0xFFFFFFFEu;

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

    prim_numb++;
}

void GR_3D_Vertex_N_Texture_Color(
    float _x, float _y, float _z,
    float _nx, float _ny, float _nz,
    float _u, float _v,
    TColor _col, float _alpha)
{
    if (prim_numb >= g_CurrMaxPBVerts)
    {
        HandleOverflow();
    }

    unsigned int a = ConvertAlpha(_alpha);
    SVertexNormal& v = g_prim_v[prim_numb];
    v.p.X   = _x;
    v.p.Y   = _y;
    v.p.Z   = _z;
    v.n.X   = _nx;
    v.n.Y   = _ny;
    v.n.Z   = _nz;
    v.color = GR_Color_To_D3DColor(_col | 1u, a);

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

    prim_numb++;
}

// ============================================================================
// Internal helper for direct block vertex emission (sets g_pCurrVertex)
// ============================================================================

static inline void EmitBlockVert(
    float _x, float _y, float _z,
    float _nx, float _ny, float _nz,
    float _u, float _v)
{
    g_pCurrVertex = &g_prim_v[prim_numb];
    g_pCurrVertex->p.X   = _x;
    g_pCurrVertex->p.Y   = _y;
    g_pCurrVertex->p.Z   = _z;
    g_pCurrVertex->n.X   = _nx;
    g_pCurrVertex->n.Y   = _ny;
    g_pCurrVertex->n.Z   = _nz;
    g_pCurrVertex->color = Draw_Color & 0xFFFFFFFEu;

    if (g_pPrimTPE != NULL)
    {
        g_pCurrVertex->u = ((float)g_pPrimTPE->CropWidth  * _u + (float)g_pPrimTPE->x) / g_PrimTexturewidth;
        g_pCurrVertex->v = ((float)g_pPrimTPE->CropHeight * _v + (float)g_pPrimTPE->y) / g_PrimTextureheight;
    }
    else
    {
        g_pCurrVertex->u = _u;
        g_pCurrVertex->v = _v;
    }

    prim_numb++;
    g_pCurrVertex = &g_prim_v[prim_numb];
}

// ============================================================================
// Standard 3D shape builders
// ============================================================================

void GR_3D_Draw_Block(
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    intptr_t tex, float hrep, float vrep)
{
    Graphics::Flush();
    bool prevRepeat = GR_D3D_Get_Texture_Repeat();
    GR_D3D_Set_Texture_Repeat(true);

    GR_3D_Primitive_Begin(ePrimType_TRILIST, tex);

    // Bottom face (z = z1, normal = (0, 0, -1))
    EmitBlockVert(x1, y1, z1,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f);
    EmitBlockVert(x1, y2, z1,  0.0f,  0.0f, -1.0f, 0.0f, vrep);
    EmitBlockVert(x2, y2, z1,  0.0f,  0.0f, -1.0f, hrep, vrep);
    EmitBlockVert(x2, y2, z1,  0.0f,  0.0f, -1.0f, hrep, vrep);
    EmitBlockVert(x2, y1, z1,  0.0f,  0.0f, -1.0f, hrep, 0.0f);
    EmitBlockVert(x1, y1, z1,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f);

    // Top face (z = z2, normal = (0, 0, +1))
    EmitBlockVert(x1, y1, z2,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f);
    EmitBlockVert(x2, y1, z2,  0.0f,  0.0f,  1.0f, hrep, 0.0f);
    EmitBlockVert(x2, y2, z2,  0.0f,  0.0f,  1.0f, hrep, vrep);
    EmitBlockVert(x2, y2, z2,  0.0f,  0.0f,  1.0f, hrep, vrep);
    EmitBlockVert(x1, y2, z2,  0.0f,  0.0f,  1.0f, 0.0f, vrep);
    EmitBlockVert(x1, y1, z2,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f);

    // +Y face (y = y2, normal = (0, +1, 0))
    EmitBlockVert(x1, y2, z1,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f);
    EmitBlockVert(x1, y2, z2,  0.0f,  1.0f,  0.0f, 0.0f, vrep);
    EmitBlockVert(x2, y2, z2,  0.0f,  1.0f,  0.0f, hrep, vrep);
    EmitBlockVert(x2, y2, z2,  0.0f,  1.0f,  0.0f, hrep, vrep);
    EmitBlockVert(x2, y2, z1,  0.0f,  1.0f,  0.0f, hrep, 0.0f);
    EmitBlockVert(x1, y2, z1,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f);

    // +X face (x = x2, normal = (+1, 0, 0))
    EmitBlockVert(x2, y2, z1,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f);
    EmitBlockVert(x2, y2, z2,  1.0f,  0.0f,  0.0f, 0.0f, vrep);
    EmitBlockVert(x2, y1, z2,  1.0f,  0.0f,  0.0f, hrep, vrep);
    EmitBlockVert(x2, y1, z2,  1.0f,  0.0f,  0.0f, hrep, vrep);
    EmitBlockVert(x2, y1, z1,  1.0f,  0.0f,  0.0f, hrep, 0.0f);
    EmitBlockVert(x2, y2, z1,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f);

    // -Y face (y = y1, normal = (0, -1, 0))
    EmitBlockVert(x2, y1, z1,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f);
    EmitBlockVert(x2, y1, z2,  0.0f, -1.0f,  0.0f, 0.0f, vrep);
    EmitBlockVert(x1, y1, z2,  0.0f, -1.0f,  0.0f, hrep, vrep);
    EmitBlockVert(x1, y1, z2,  0.0f, -1.0f,  0.0f, hrep, vrep);
    EmitBlockVert(x1, y1, z1,  0.0f, -1.0f,  0.0f, hrep, 0.0f);
    EmitBlockVert(x2, y1, z1,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f);

    // -X face (x = x1, normal = (-1, 0, 0))
    EmitBlockVert(x1, y1, z1, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f);
    EmitBlockVert(x1, y1, z2, -1.0f,  0.0f,  0.0f, 0.0f, vrep);
    EmitBlockVert(x1, y2, z2, -1.0f,  0.0f,  0.0f, hrep, vrep);
    EmitBlockVert(x1, y2, z2, -1.0f,  0.0f,  0.0f, hrep, vrep);
    EmitBlockVert(x1, y2, z1, -1.0f,  0.0f,  0.0f, hrep, 0.0f);
    EmitBlockVert(x1, y1, z1, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f);

    GR_3D_Primitive_End();

    Graphics::Flush();
    GR_D3D_Set_Texture_Repeat(prevRepeat);
}

void GR_3D_Draw_Cylinder(
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    intptr_t tex, float hrep, float vrep,
    bool close, int steps)
{
    Graphics::Flush();
    bool prevRepeat = GR_D3D_Get_Texture_Repeat();
    GR_D3D_Set_Texture_Repeat(true);

    int n = steps;
    if (n < 3)
    {
        n = 3;
    }
    if (n > 128)
    {
        n = 128;
    }

    float cc[129];
    float ss[129];
    for (int i = 0; i <= n; ++i)
    {
        float ang = ((float)(i * 2) * 3.1415927f) / (float)n;
        cc[i] = cosf(ang);
        ss[i] = sinf(ang);
    }

    float mx = (x1 + x2) * 0.5f;
    float my = (y1 + y2) * 0.5f;
    float rx = (x2 - x1) * 0.5f;
    float ry = (y2 - y1) * 0.5f;

    if (close)
    {
        GR_3D_Primitive_Begin(ePrimType_TRIFAN, tex);
        GR_3D_Vertex_N_Texture(mx, my, z2, 0.0f, 0.0f, 1.0f, 0.0f, vrep);
        for (int i = 0; i <= n; ++i)
        {
            GR_3D_Vertex_N_Texture(mx + cc[i] * rx, my + ss[i] * ry, z2, 0.0f, 0.0f, 1.0f, 0.0f, vrep);
        }
        GR_3D_Primitive_End();
    }

    GR_3D_Primitive_Begin(ePrimType_TRISTRIP, tex);
    for (int i = 0; i <= n; ++i)
    {
        float u = ((float)i * hrep) / (float)n;
        GR_3D_Vertex_N_Texture(mx + cc[i] * rx, my + ss[i] * ry, z2, cc[i], ss[i], 0.0f, u, vrep);
        GR_3D_Vertex_N_Texture(mx + cc[i] * rx, my + ss[i] * ry, z1, cc[i], ss[i], 0.0f, u, 0.0f);
    }
    GR_3D_Primitive_End();

    if (close)
    {
        GR_3D_Primitive_Begin(ePrimType_TRIFAN, tex);
        GR_3D_Vertex_N_Texture(mx, my, z1, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f);
        for (int i = n; i >= 0; --i)
        {
            GR_3D_Vertex_N_Texture(mx + cc[i] * rx, my + ss[i] * ry, z1, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f);
        }
        GR_3D_Primitive_End();
    }

    Graphics::Flush();
    GR_D3D_Set_Texture_Repeat(prevRepeat);
}

void GR_3D_Draw_Cone(
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    intptr_t tex, float hrep, float vrep,
    bool close, int steps)
{
    Graphics::Flush();
    bool prevRepeat = GR_D3D_Get_Texture_Repeat();
    GR_D3D_Set_Texture_Repeat(true);

    int n = steps;
    if (n < 3)
    {
        n = 3;
    }
    if (n > 128)
    {
        n = 128;
    }

    float cc[129];
    float ss[129];
    for (int i = 0; i <= n; ++i)
    {
        float ang = ((float)(i * 2) * 3.1415927f) / (float)n;
        cc[i] = cosf(ang);
        ss[i] = sinf(ang);
    }

    float mx = (x1 + x2) * 0.5f;
    float my = (y1 + y2) * 0.5f;
    float rx = (x2 - x1) * 0.5f;
    float ry = (y2 - y1) * 0.5f;

    GR_3D_Primitive_Begin(ePrimType_TRISTRIP, tex);
    for (int i = 0; i <= n; ++i)
    {
        float u = ((float)i * hrep) / (float)n;
        GR_3D_Vertex_N_Texture(mx, my, z2, 0.0f, 0.0f, 1.0f, u, vrep);
        GR_3D_Vertex_N_Texture(mx + cc[i] * rx, my + ss[i] * ry, z1, cc[i], ss[i], 0.0f, u, 0.0f);
    }
    GR_3D_Primitive_End();

    if (close)
    {
        GR_3D_Primitive_Begin(ePrimType_TRIFAN, tex);
        GR_3D_Vertex_N_Texture(mx, my, z1, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f);
        for (int i = n; i >= 0; --i)
        {
            GR_3D_Vertex_N_Texture(mx + cc[i] * rx, my + ss[i] * ry, z1, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f);
        }
        GR_3D_Primitive_End();
    }

    Graphics::Flush();
    GR_D3D_Set_Texture_Repeat(prevRepeat);
}

void GR_3D_Draw_Ellipsoid(
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    intptr_t tex, float hrep, float vrep,
    int steps)
{
    Graphics::Flush();
    bool prevRepeat = GR_D3D_Get_Texture_Repeat();
    GR_D3D_Set_Texture_Repeat(true);

    int n = steps;
    if (n < 3)
    {
        n = 3;
    }
    if (n > 128)
    {
        n = 128;
    }

    float cc[129];
    float ss[129];
    for (int i = 0; i <= n; ++i)
    {
        float ang = ((float)(i * 2) * 3.1415927f) / (float)n;
        cc[i] = cosf(ang);
        ss[i] = sinf(ang);
    }

    float mx = (x1 + x2) * 0.5f;
    float my = (y1 + y2) * 0.5f;
    float mz = (z1 + z2) * 0.5f;
    float rx = (x2 - x1) * 0.5f;
    float ry = (y2 - y1) * 0.5f;
    float rz = (z2 - z1) * 0.5f;

    int rows = (n + 1) / 2;
    for (int j = 0; j < rows; ++j)
    {
        float rh1 = ((float)j * 3.1415927f) / (float)rows;
        float cc1 = cosf(rh1);
        float ss1 = sinf(rh1);

        float rh2 = ((float)(j + 1) * 3.1415927f) / (float)rows;
        float cc2 = cosf(rh2);
        float ss2 = sinf(rh2);

        float v1 = ((float)j * vrep) / (float)rows;
        float v2 = ((float)(j + 1) * vrep) / (float)rows;

        GR_3D_Primitive_Begin(ePrimType_TRISTRIP, tex);
        for (int i = 0; i <= n; ++i)
        {
            float u = ((float)i * hrep) / (float)n;
            GR_3D_Vertex_N_Texture(
                mx + rx * ss1 * cc[i],
                my + ry * ss1 * ss[i],
                mz + rz * cc1,
                ss1 * cc[i], ss1 * ss[i], cc1,
                u, v1);
            GR_3D_Vertex_N_Texture(
                mx + rx * ss2 * cc[i],
                my + ry * ss2 * ss[i],
                mz + rz * cc2,
                ss2 * cc[i], ss2 * ss[i], cc2,
                u, v2);
        }
        GR_3D_Primitive_End();
    }

    Graphics::Flush();
    GR_D3D_Set_Texture_Repeat(prevRepeat);
}

void GR_3D_Draw_Wall(
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    intptr_t tex, float hrep, float vrep)
{
    Graphics::Flush();
    bool prevRepeat = GR_D3D_Get_Texture_Repeat();
    GR_D3D_Set_Texture_Repeat(true);

    float xd = x2 - x1;
    float yd = y2 - y1;
    float len = sqrtf(xd * xd + yd * yd);
    if (len == 0.0f)
    {
        return;
    }

    float nx = yd / len;
    float ny = -xd / len;

    GR_3D_Primitive_Begin(ePrimType_TRIFAN, tex);
    GR_3D_Vertex_N_Texture(x1, y1, z1, nx, ny, 0.0f, 0.0f, 0.0f);
    GR_3D_Vertex_N_Texture(x2, y2, z1, nx, ny, 0.0f, hrep, 0.0f);
    GR_3D_Vertex_N_Texture(x2, y2, z2, nx, ny, 0.0f, hrep, vrep);
    GR_3D_Vertex_N_Texture(x1, y1, z2, nx, ny, 0.0f, 0.0f, vrep);
    GR_3D_Primitive_End();

    Graphics::Flush();
    GR_D3D_Set_Texture_Repeat(prevRepeat);
}

void GR_3D_Draw_Floor(
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    intptr_t tex, float hrep, float vrep)
{
    Graphics::Flush();
    bool prevRepeat = GR_D3D_Get_Texture_Repeat();
    GR_D3D_Set_Texture_Repeat(true);

    float xd = x2 - x1;
    float zd = z2 - z1;
    float len = sqrtf(xd * xd + zd * zd);
    if (len == 0.0f)
    {
        return;
    }

    float nx = -zd / len;
    float nz = xd / len;

    GR_3D_Primitive_Begin(ePrimType_TRIFAN, tex);
    GR_3D_Vertex_N_Texture(x1, y1, z1, nx, 0.0f, nz, 0.0f, 0.0f);
    GR_3D_Vertex_N_Texture(x1, y2, z1, nx, 0.0f, nz, 0.0f, vrep);
    GR_3D_Vertex_N_Texture(x2, y2, z2, nx, 0.0f, nz, hrep, vrep);
    GR_3D_Vertex_N_Texture(x2, y1, z2, nx, 0.0f, nz, hrep, 0.0f);
    GR_3D_Primitive_End();

    Graphics::Flush();
    GR_D3D_Set_Texture_Repeat(prevRepeat);
}
