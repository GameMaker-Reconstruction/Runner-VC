// ============================================================================
// Files/Function/Function_3D.cpp
// Built-in GML function bindings for legacy D3D 3D rendering, primitives,
// projections, transforms, lighting, 3D models, matrices, matrix stack,
// frustum culling, and GMS2/Zeus GPU render & sampler state management,
// plus Init3DFunctions().
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Vector3.h"
#include "Platform/Matrix.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Error.h"
#include "Files/Debug/Debug_NetworkInterface.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics/Graphics_3D.h"
#include "Files/Graphics/Graphics_3D_Model.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Graphics/PrimBuilder.h"
#include "Files/IO/LoadSave.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_File.h"

// External globals and cross-module functions
extern bool g_isZeus;

void CreateArray(RValue* _pResult, int _count, ...);

void GR_3D_Set_Ambient(TColor _col);
void GR_3D_Light_Define_Direction(int ind, float x, float y, float z, TColor col);
void GR_3D_Light_Define_Point(int ind, float x, float y, float z, float range, TColor col);
void GR_3D_Light_Enable(int ind, bool enable);

// ============================================================================
// GPU state save/restore table descriptors (Files/Function/Function_3D.cpp)
// ============================================================================

struct SaveRenderStateEntry
{
    /* +0x0000 */ char* pName;
    /* +0x0004 */ int   nEnum;
    /* +0x0008 */ bool  bIsFloat;
};

YY_LAYOUT_ASSERT(sizeof(SaveRenderStateEntry) == 12, "SaveRenderStateEntry size mismatch");
YY_LAYOUT_ASSERT(offsetof(SaveRenderStateEntry, pName)    == 0x00, "SaveRenderStateEntry::pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SaveRenderStateEntry, nEnum)    == 0x04, "SaveRenderStateEntry::nEnum offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SaveRenderStateEntry, bIsFloat) == 0x08, "SaveRenderStateEntry::bIsFloat offset mismatch");

struct SaveSamplerStateEntry
{
    /* +0x0000 */ char* pName;
    /* +0x0004 */ int   nEnum;
    /* +0x0008 */ bool  bIsFloat;
};

YY_LAYOUT_ASSERT(sizeof(SaveSamplerStateEntry) == 12, "SaveSamplerStateEntry size mismatch");
YY_LAYOUT_ASSERT(offsetof(SaveSamplerStateEntry, pName)    == 0x00, "SaveSamplerStateEntry::pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SaveSamplerStateEntry, nEnum)    == 0x04, "SaveSamplerStateEntry::nEnum offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SaveSamplerStateEntry, bIsFloat) == 0x08, "SaveSamplerStateEntry::bIsFloat offset mismatch");

// ============================================================================
// File-scope globals (Files/Function/Function_3D.cpp:63-129, 1283)
// ============================================================================

SaveRenderStateEntry g_SaveRenderStates[18] =
{
    { "blendenable",      eRenderState_AlphaBlendEnable,         false },
    { "ztestenable",      eRenderState_ZEnable,                  false },
    { "zfunc",            eRenderState_ZFunc,                    false },
    { "zwriteenable",     eRenderState_ZWriteEnable,             false },
    { "fogenable",        eRenderState_FogEnable,                false },
    { "fogcolor",         eRenderState_FogColour,                false },
    { "fogstart",         eRenderState_FogStart,                 true  },
    { "fogend",           eRenderState_FogEnd,                   true  },
    { "cullmode",         eRenderState_CullMode,                 false },
    { "srcblend",         eRenderState_SrcBlend,                 false },
    { "destblend",        eRenderState_DestBlend,                false },
    { "srcblendalpha",    eRenderState_SrcBlendAlpha,            false },
    { "destblendalpha",   eRenderState_DestBlendAlpha,           false },
    { "sepalphaenable",   eRenderState_SeparateAlphaBlendEnable, false },
    { "colorwriteenable", eRenderState_ColourWriteEnable,        false },
    { "alphatestenable",  eRenderState_AlphaTestEnable,          false },
    { "alphatestref",     eRenderState_AlphaRef,                 false },
    { "alphatestfunc",    eRenderState_AlphaFunc,                false },
};

SaveSamplerStateEntry g_SaveSamplerStates[10] =
{
    { "magfilter", eSamplerState_MagFilter, false },
    { "minfilter", eSamplerState_MinFilter, false },
    { "mipfilter", eSamplerState_MipFilter, false },
    { "addressu",  eSamplerState_AddressU,  false },
    { "addressv",  eSamplerState_AddressV,  false },
    { "mipmip",    eSamplerState_MinMip,    true  },
    { "maxmip",    eSamplerState_MaxMip,    true  },
    { "mipbias",   eSamplerState_MipBias,   true  },
    { "maxaniso",  eSamplerState_MaxAniso,  false },
    { "mipenable", eSamplerState_MipEnable, false },
};

float    g_Light_Direction[32];
float    g_Light_Point[32];
float    g_Light_Colours[32];
float    g_Light_Enable[8];
int      g_Light_Type[8];
bool     g_LightingEnabled;
Plane    g_Frustrum[6];

int      g_matstacktop;
yyMatrix g_matstack[51];

unsigned int g_AmbientColour = 0xFFFFFFFFu;

// ============================================================================
// Internal bit-cast helpers (strict-aliasing safe)
// ============================================================================

static inline uint32 FloatBitsToUInt32(float _f)
{
    uint32 u;
    memcpy(&u, &_f, sizeof(uint32));
    return u;
}

static inline float UInt32BitsToFloat(uint32 _u)
{
    float f;
    memcpy(&f, &_u, sizeof(float));
    return f;
}

static inline void CreateMatrixArray(RValue& Result, const yyMatrix& mat)
{
    CreateArray(
        &Result, 16,
        (double)mat.m[0],  (double)mat.m[1],  (double)mat.m[2],  (double)mat.m[3],
        (double)mat.m[4],  (double)mat.m[5],  (double)mat.m[6],  (double)mat.m[7],
        (double)mat.m[8],  (double)mat.m[9],  (double)mat.m[10], (double)mat.m[11],
        (double)mat.m[12], (double)mat.m[13], (double)mat.m[14], (double)mat.m[15]);
}

// ============================================================================
// Alpha blend & draw flush GML functions
// ============================================================================

void F_YoYo_EnableAlphaBlend(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int enable = YYGetInt32(arg, 0);
    g_States.SetRenderState(eRenderState_AlphaBlendEnable, (uint32)enable);
}

void F_YoYo_DrawTextureFlush(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    Graphics::Flush();
    Graphics::TextureFlush(false);
    if (g_isZeus && g_DebugBuild == 0)
    {
        Debug_AddTag(eTagGraphicsEvent, "Flushed all textures");
    }
}

void F_YoYo_DrawFlush(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    Graphics::Flush();
}

// ============================================================================
// Legacy D3D mode & render state GML functions
// ============================================================================

void F_D3DStart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_3D_Set_Mode(true);
}

void F_D3DEnd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_3D_Set_Mode(false);
}

void F_D3DSetPerspective(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    bool pers = YYGetBool(arg, 0);
    GR_D3D_Set_Perspective(pers);
}

void F_D3DSetHidden(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    bool zbuf = YYGetBool(arg, 0);
    SetZBuffer(zbuf);
}

void F_D3DSetDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float depth = YYGetFloat(arg, 0);
    GR_3D_Set_Depth(depth);
}

void F_D3DSetLighting(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    g_LightingEnabled = YYGetBool(arg, 0);
    GR_D3D_Set_Lighting(g_LightingEnabled);
}

void F_D3DSetShading(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    bool smooth = YYGetBool(arg, 0);
    GR_D3D_Set_Shading(smooth);
}

void F_D3DSetFog(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    bool   fog   = YYGetBool(arg, 0);
    TColor col   = (TColor)lrint(YYGetReal(arg, 1));
    short  fnear = (short)YYGetInt32(arg, 2);
    short  ffar  = (short)YYGetInt32(arg, 3);
    GR_D3D_Set_Fog(fog, col, fnear, ffar);
}

void F_D3DSetCulling(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    bool cull = YYGetBool(arg, 0);
    GR_D3D_Set_Culling(cull);
}

void F_D3DSetZWriteEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    bool enable = YYGetBool(arg, 0);
    GR_D3D_Set_Z_Write_Enable(enable);
}

// ============================================================================
// Legacy D3D immediate-mode primitive & 3D shape drawing GML functions
// ============================================================================

void F_D3DPrimitiveBegin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int kind = YYGetInt32(arg, 0);
    GR_3D_Primitive_Begin(kind, -1);
}

void F_D3DPrimitiveBeginTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int      kind = YYGetInt32(arg, 0);
    intptr_t tex  = YYGetPtrOrInt(arg, 1);
    GR_3D_Primitive_Begin(kind, tex);
}

void F_D3DPrimitiveEnd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    GR_3D_Primitive_End();
}

void F_D3DVertex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float z = YYGetFloat(arg, 2);
    GR_3D_Vertex(x, y, z);
}

void F_D3DVertexColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float  x     = YYGetFloat(arg, 0);
    float  y     = YYGetFloat(arg, 1);
    float  z     = YYGetFloat(arg, 2);
    TColor col   = (TColor)YYGetInt32(arg, 3);
    float  alpha = YYGetFloat(arg, 4);
    GR_3D_Vertex_Color(x, y, z, col, alpha);
}

void F_D3DVertexTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float z = YYGetFloat(arg, 2);
    float u = YYGetFloat(arg, 3);
    float v = YYGetFloat(arg, 4);
    GR_3D_Vertex_Texture(x, y, z, u, v);
}

void F_D3DVertexTextureColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float  x     = YYGetFloat(arg, 0);
    float  y     = YYGetFloat(arg, 1);
    float  z     = YYGetFloat(arg, 2);
    float  u     = YYGetFloat(arg, 3);
    float  v     = YYGetFloat(arg, 4);
    TColor col   = (TColor)YYGetInt32(arg, 5);
    float  alpha = YYGetFloat(arg, 6);
    GR_3D_Vertex_Texture_Color(x, y, z, u, v, col, alpha);
}

void F_D3DVertexNormal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x  = YYGetFloat(arg, 0);
    float y  = YYGetFloat(arg, 1);
    float z  = YYGetFloat(arg, 2);
    float nx = YYGetFloat(arg, 3);
    float ny = YYGetFloat(arg, 4);
    float nz = YYGetFloat(arg, 5);
    GR_3D_Vertex_N(x, y, z, nx, ny, nz);
}

void F_D3DVertexNormalColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float  x     = YYGetFloat(arg, 0);
    float  y     = YYGetFloat(arg, 1);
    float  z     = YYGetFloat(arg, 2);
    float  nx    = YYGetFloat(arg, 3);
    float  ny    = YYGetFloat(arg, 4);
    float  nz    = YYGetFloat(arg, 5);
    TColor col   = (TColor)YYGetInt32(arg, 6);
    float  alpha = YYGetFloat(arg, 7);
    GR_3D_Vertex_N_Color(x, y, z, nx, ny, nz, col, alpha);
}

void F_D3DVertexNormalTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x  = YYGetFloat(arg, 0);
    float y  = YYGetFloat(arg, 1);
    float z  = YYGetFloat(arg, 2);
    float nx = YYGetFloat(arg, 3);
    float ny = YYGetFloat(arg, 4);
    float nz = YYGetFloat(arg, 5);
    float u  = YYGetFloat(arg, 6);
    float v  = YYGetFloat(arg, 7);
    GR_3D_Vertex_N_Texture(x, y, z, nx, ny, nz, u, v);
}

void F_D3DVertexNormalTextureColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float  x     = YYGetFloat(arg, 0);
    float  y     = YYGetFloat(arg, 1);
    float  z     = YYGetFloat(arg, 2);
    float  nx    = YYGetFloat(arg, 3);
    float  ny    = YYGetFloat(arg, 4);
    float  nz    = YYGetFloat(arg, 5);
    float  u     = YYGetFloat(arg, 6);
    float  v     = YYGetFloat(arg, 7);
    TColor col   = (TColor)YYGetInt32(arg, 8);
    float  alpha = YYGetFloat(arg, 9);
    GR_3D_Vertex_N_Texture_Color(x, y, z, nx, ny, nz, u, v, col, alpha);
}

void F_D3DDrawBlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float    x1   = YYGetFloat(arg, 0);
    float    y1   = YYGetFloat(arg, 1);
    float    z1   = YYGetFloat(arg, 2);
    float    x2   = YYGetFloat(arg, 3);
    float    y2   = YYGetFloat(arg, 4);
    float    z2   = YYGetFloat(arg, 5);
    intptr_t tex  = YYGetPtrOrInt(arg, 6);
    float    hrep = YYGetFloat(arg, 7);
    float    vrep = YYGetFloat(arg, 8);
    GR_3D_Draw_Block(x1, y1, z1, x2, y2, z2, tex, hrep, vrep);
}

void F_D3DDrawCylinder(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float    x1    = YYGetFloat(arg, 0);
    float    y1    = YYGetFloat(arg, 1);
    float    z1    = YYGetFloat(arg, 2);
    float    x2    = YYGetFloat(arg, 3);
    float    y2    = YYGetFloat(arg, 4);
    float    z2    = YYGetFloat(arg, 5);
    intptr_t tex   = YYGetPtrOrInt(arg, 6);
    float    hrep  = YYGetFloat(arg, 7);
    float    vrep  = YYGetFloat(arg, 8);
    bool     close = YYGetBool(arg, 9);
    int      steps = YYGetInt32(arg, 10);
    GR_3D_Draw_Cylinder(x1, y1, z1, x2, y2, z2, tex, hrep, vrep, close, steps);
}

void F_D3DDrawCone(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float    x1    = YYGetFloat(arg, 0);
    float    y1    = YYGetFloat(arg, 1);
    float    z1    = YYGetFloat(arg, 2);
    float    x2    = YYGetFloat(arg, 3);
    float    y2    = YYGetFloat(arg, 4);
    float    z2    = YYGetFloat(arg, 5);
    intptr_t tex   = YYGetPtrOrInt(arg, 6);
    float    hrep  = YYGetFloat(arg, 7);
    float    vrep  = YYGetFloat(arg, 8);
    bool     close = YYGetBool(arg, 9);
    int      steps = YYGetInt32(arg, 10);
    GR_3D_Draw_Cone(x1, y1, z1, x2, y2, z2, tex, hrep, vrep, close, steps);
}

void F_D3DDrawEllipsoid(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float    x1    = YYGetFloat(arg, 0);
    float    y1    = YYGetFloat(arg, 1);
    float    z1    = YYGetFloat(arg, 2);
    float    x2    = YYGetFloat(arg, 3);
    float    y2    = YYGetFloat(arg, 4);
    float    z2    = YYGetFloat(arg, 5);
    intptr_t tex   = YYGetPtrOrInt(arg, 6);
    float    hrep  = YYGetFloat(arg, 7);
    float    vrep  = YYGetFloat(arg, 8);
    int      steps = YYGetInt32(arg, 9);
    GR_3D_Draw_Ellipsoid(x1, y1, z1, x2, y2, z2, tex, hrep, vrep, steps);
}

void F_D3DDrawWall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float    x1   = YYGetFloat(arg, 0);
    float    y1   = YYGetFloat(arg, 1);
    float    z1   = YYGetFloat(arg, 2);
    float    x2   = YYGetFloat(arg, 3);
    float    y2   = YYGetFloat(arg, 4);
    float    z2   = YYGetFloat(arg, 5);
    intptr_t tex  = YYGetPtrOrInt(arg, 6);
    float    hrep = YYGetFloat(arg, 7);
    float    vrep = YYGetFloat(arg, 8);
    GR_3D_Draw_Wall(x1, y1, z1, x2, y2, z2, tex, hrep, vrep);
}

void F_D3DDrawFloor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float    x1   = YYGetFloat(arg, 0);
    float    y1   = YYGetFloat(arg, 1);
    float    z1   = YYGetFloat(arg, 2);
    float    x2   = YYGetFloat(arg, 3);
    float    y2   = YYGetFloat(arg, 4);
    float    z2   = YYGetFloat(arg, 5);
    intptr_t tex  = YYGetPtrOrInt(arg, 6);
    float    hrep = YYGetFloat(arg, 7);
    float    vrep = YYGetFloat(arg, 8);
    GR_3D_Draw_Floor(x1, y1, z1, x2, y2, z2, tex, hrep, vrep);
}

// ============================================================================
// Projection & Matrix GML functions
// ============================================================================

void F_D3DSetProjection(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float xf = YYGetFloat(arg, 0);
    float yf = YYGetFloat(arg, 1);
    float zf = YYGetFloat(arg, 2);
    float xa = YYGetFloat(arg, 3);
    float ya = YYGetFloat(arg, 4);
    float za = YYGetFloat(arg, 5);
    float xu = YYGetFloat(arg, 6);
    float yu = YYGetFloat(arg, 7);
    float zu = YYGetFloat(arg, 8);
    GR_3D_Projection_LookAt(xf, yf, zf, xa, ya, za, xu, yu, zu);
}

void F_D3DSetProjectionExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float xf     = YYGetFloat(arg, 0);
    float yf     = YYGetFloat(arg, 1);
    float zf     = YYGetFloat(arg, 2);
    float xa     = YYGetFloat(arg, 3);
    float ya     = YYGetFloat(arg, 4);
    float za     = YYGetFloat(arg, 5);
    float xu     = YYGetFloat(arg, 6);
    float yu     = YYGetFloat(arg, 7);
    float zu     = YYGetFloat(arg, 8);
    float angle  = YYGetFloat(arg, 9);
    float aspect = YYGetFloat(arg, 10);
    float zmin   = YYGetFloat(arg, 11);
    float zmax   = YYGetFloat(arg, 12);
    GR_3D_Projection_LookAt_Ext(xf, yf, zf, xa, ya, za, xu, yu, zu, angle, aspect, zmin, zmax);
}

void F_D3DSetProjectionOrtho(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x     = YYGetFloat(arg, 0);
    float y     = YYGetFloat(arg, 1);
    float w     = YYGetFloat(arg, 2);
    float h     = YYGetFloat(arg, 3);
    float angle = YYGetFloat(arg, 4);
    GR_3D_Projection_Ortho(x, y, w, h, angle);
}

void F_D3DSetProjectionPerspective(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x     = YYGetFloat(arg, 0);
    float y     = YYGetFloat(arg, 1);
    float w     = YYGetFloat(arg, 2);
    float h     = YYGetFloat(arg, 3);
    float angle = YYGetFloat(arg, 4);
    GR_3D_Projection_Perspective(x, y, w, h, angle);
}

void F_D3DGetMatrix(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int type = YYGetInt32(arg, 0);
    if ((unsigned int)type < 3u)
    {
        yyMatrix mat;
        Graphics::GetMatrix((eMatrix)type, mat.m);
        CreateMatrixArray(Result, mat);
    }
    else
    {
        Error_Show_Action("Illegal matrix type", true);
    }
}

void F_D3DSetMatrix(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;

    int type = YYGetInt32(arg, 0);
    if ((unsigned int)type < 3u)
    {
        if (argc == 2 && KIND_RValue(&arg[1]) == VALUE_ARRAY && arg[1].pRefArray->pArray[0].length != 16)
        {
            Error_Show_Action("Illegal matrix", true);
        }
        else
        {
            float   mat[16];
            RValue* pVals = arg[1].pRefArray->pArray[0].arr;
            for (int i = 0; i < 16; ++i)
            {
                mat[i] = (float)REAL_RValue(&pVals[i]);
            }
            if (type == (int)eM_World)
            {
                g_transRoomExtentsDirty = true;
            }
            Graphics::SetMatrix((eMatrix)type, mat);
        }
    }
    else
    {
        Error_Show_Action("Illegal matrix type", true);
    }
}

void F_D3DBuildMatrixIdentity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    yyMatrix mat;
    mat.Unit();
    CreateMatrixArray(Result, mat);
}

void F_D3DBuildMatrix(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 9)
    {
        float x      = YYGetFloat(arg, 0);
        float y      = YYGetFloat(arg, 1);
        float z      = YYGetFloat(arg, 2);
        float xrot   = YYGetFloat(arg, 3);
        float yrot   = YYGetFloat(arg, 4);
        float zrot   = YYGetFloat(arg, 5);
        float xscale = YYGetFloat(arg, 6);
        float yscale = YYGetFloat(arg, 7);
        float zscale = YYGetFloat(arg, 8);

        yyMatrix mat;
        mat.BuildMatrix(x, y, z, xrot, yrot, zrot, xscale, yscale, zscale);
        CreateMatrixArray(Result, mat);
    }
    else
    {
        Error_Show_Action("Illegal argument count or type", true);
    }
}

void F_D3DBuildMatrixLookat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    yyVector3 pos;
    yyVector3 at;
    yyVector3 up;
    pos.x = YYGetFloat(arg, 0);
    pos.y = YYGetFloat(arg, 1);
    pos.z = YYGetFloat(arg, 2);
    at.x  = YYGetFloat(arg, 3);
    at.y  = YYGetFloat(arg, 4);
    at.z  = YYGetFloat(arg, 5);
    up.x  = YYGetFloat(arg, 6);
    up.y  = YYGetFloat(arg, 7);
    up.z  = YYGetFloat(arg, 8);

    yyMatrix mat;
    yyMatrix::LookAtLH(&mat, &pos, &at, &up);
    CreateMatrixArray(Result, mat);
}

void F_D3DBuildMatrixProjOrtho(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float w  = YYGetFloat(arg, 0);
    float h  = YYGetFloat(arg, 1);
    float zn = YYGetFloat(arg, 2);
    float zf = YYGetFloat(arg, 3);

    yyMatrix mat;
    yyMatrix::OrthoLH(&mat, w, h, zn, zf);
    CreateMatrixArray(Result, mat);
}

void F_D3DBuildMatrixProjPersp(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float w  = YYGetFloat(arg, 0);
    float h  = YYGetFloat(arg, 1);
    float zn = YYGetFloat(arg, 2);
    float zf = YYGetFloat(arg, 3);

    if (w == 0.0f || h == 0.0f)
    {
        Error_Show_Action("matrix_build_projection_perspective() - can't have width or height of zero", true);
    }
    else
    {
        yyMatrix mat;
        yyMatrix::PerspectiveLH(&mat, w, h, zn, zf);
        CreateMatrixArray(Result, mat);
    }
}

void F_D3DBuildMatrixProjPerspFov(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float fov    = YYGetFloat(arg, 0);
    float aspect = YYGetFloat(arg, 1);
    float zn     = YYGetFloat(arg, 2);
    float zf     = YYGetFloat(arg, 3);

    if (fov == 0.0f || aspect == 0.0f)
    {
        Error_Show_Action("matrix_build_projection_perspective_fov() - can't have fov or aspect of zero", true);
    }
    else
    {
        yyMatrix mat;
        yyMatrix::PerspectiveFovLH(&mat, fov * 0.017453292519943295f, aspect, zn, zf);
        CreateMatrixArray(Result, mat);
    }
}

// ============================================================================
// Frustum culling routines & GML bindings
// ============================================================================

void BuildFrustum(yyMatrix* pViewProj)
{
    // Left plane
    g_Frustrum[0].x        = pViewProj->m[3]  + pViewProj->m[0];
    g_Frustrum[0].y        = pViewProj->m[7]  + pViewProj->m[4];
    g_Frustrum[0].z        = pViewProj->m[11] + pViewProj->m[8];
    g_Frustrum[0].distance = pViewProj->m[15] + pViewProj->m[12];

    // Right plane
    g_Frustrum[1].x        = pViewProj->m[3]  - pViewProj->m[0];
    g_Frustrum[1].y        = pViewProj->m[7]  - pViewProj->m[4];
    g_Frustrum[1].z        = pViewProj->m[11] - pViewProj->m[8];
    g_Frustrum[1].distance = pViewProj->m[15] - pViewProj->m[12];

    // Top plane
    g_Frustrum[2].x        = pViewProj->m[3]  - pViewProj->m[1];
    g_Frustrum[2].y        = pViewProj->m[7]  - pViewProj->m[5];
    g_Frustrum[2].z        = pViewProj->m[11] - pViewProj->m[9];
    g_Frustrum[2].distance = pViewProj->m[15] - pViewProj->m[13];

    // Bottom plane
    g_Frustrum[3].x        = pViewProj->m[1]  + pViewProj->m[3];
    g_Frustrum[3].y        = pViewProj->m[5]  + pViewProj->m[7];
    g_Frustrum[3].z        = pViewProj->m[9]  + pViewProj->m[11];
    g_Frustrum[3].distance = pViewProj->m[13] + pViewProj->m[15];

    // Near plane
    g_Frustrum[4].x        = pViewProj->m[2];
    g_Frustrum[4].y        = pViewProj->m[6];
    g_Frustrum[4].z        = pViewProj->m[10];
    g_Frustrum[4].distance = pViewProj->m[14];

    // Far plane
    g_Frustrum[5].x        = pViewProj->m[3]  - pViewProj->m[2];
    g_Frustrum[5].y        = pViewProj->m[7]  - pViewProj->m[6];
    g_Frustrum[5].z        = pViewProj->m[11] - pViewProj->m[10];
    g_Frustrum[5].distance = pViewProj->m[15] - pViewProj->m[14];

    for (int i = 0; i < 6; ++i)
    {
        g_Frustrum[i].Normalise();
    }
}

float Frustum_TestSphere(float _x, float _y, float _z, float _r)
{
    for (int i = 0; i < 6; ++i)
    {
        if (g_Frustrum[i].DistanceFromPlane(_x, _y, _z) + _r < 0.0f)
        {
            return 0.0f;
        }
    }
    return 1.0f;
}

void F_D3DBuildFrustum(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    yyMatrix mView;
    yyMatrix mProj;
    yyMatrix mViewProj;
    Graphics::GetMatrix(eM_View, mView.m);
    Graphics::GetMatrix(eM_Projection, mProj.m);
    yyMatrix::Multiply(&mViewProj, &mView, &mProj);
    BuildFrustum(&mViewProj);

    Result.val  = 0.0;
    Result.kind = VALUE_REAL;
}

void F_D3DFrustumTestSphere(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float z = YYGetFloat(arg, 2);
    float r = YYGetFloat(arg, 3);

    Result.kind = VALUE_REAL;
    Result.val  = (double)Frustum_TestSphere(x, y, z, r);
}

// ============================================================================
// Matrix operations & GMS2 matrix stack GML functions
// ============================================================================

void F_D3DMatrixMultiply(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 2)
    {
        if (arg[0].kind == VALUE_ARRAY && arg[1].kind == VALUE_ARRAY)
        {
            DynamicArrayOfRValue* pArr1 = arg[0].pRefArray->pArray;
            DynamicArrayOfRValue* pArr2 = arg[1].pRefArray->pArray;
            if (pArr1->length == 16 && pArr2->length == 16)
            {
                yyMatrix m1;
                yyMatrix m2;
                yyMatrix mDest;
                for (int i = 0; i < 16; ++i)
                {
                    m1.m[i] = (float)REAL_RValue(&pArr1->arr[i]);
                    m2.m[i] = (float)REAL_RValue(&pArr2->arr[i]);
                }
                yyMatrix::Multiply(&mDest, &m1, &m2);
                CreateMatrixArray(Result, mDest);
            }
            else
            {
                YYError("Illegal matrix expected array with 16 elements", 1);
            }
        }
        else
        {
            YYError("Illegal argument type expected array");
        }
    }
    else
    {
        YYError("Illegal argument count expected 2 got %d", argc);
    }
}

void F_D3DMatrixTransformVertex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    if (arg[0].kind == VALUE_ARRAY)
    {
        yyVector3 vIn;
        vIn.x = YYGetFloat(arg, 1);
        vIn.y = YYGetFloat(arg, 2);
        vIn.z = YYGetFloat(arg, 3);

        yyMatrix mat;
        RValue*  pVals = arg[0].pRefArray->pArray[0].arr;
        for (int i = 0; i < 16; ++i)
        {
            mat.m[i] = (float)REAL_RValue(&pVals[i]);
        }

        yyVector3 vOut = mat.TransformVec3(&vIn);
        CreateArray(&Result, 3, (double)vOut.x, (double)vOut.y, (double)vOut.z);
    }
    else
    {
        Error_Show_Action("Illegal argument type", true);
    }
}

void F_D3DMatrixStackPush(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;

    if (g_matstacktop >= 50)
    {
        Error_Show_Action("matrix_stack_push() - stack is full", true);
        return;
    }

    int prevTop = g_matstacktop;
    ++g_matstacktop;

    if (argc == 1)
    {
        if (KIND_RValue(&arg[0]) != VALUE_ARRAY)
        {
            Error_Show_Action("matrix_stack_push() - argument must be matrix", false);
            return;
        }
    }
    else if (argc == 0)
    {
        g_matstack[g_matstacktop] = g_matstack[prevTop];
        return;
    }

    if (arg[0].pRefArray != NULL && arg[0].pRefArray->pArray != NULL && arg[0].pRefArray->pArray[0].length == 16)
    {
        yyMatrix mat;
        RValue*  pVals = arg[0].pRefArray->pArray[0].arr;
        for (int i = 0; i < 16; ++i)
        {
            mat.m[i] = (float)REAL_RValue(&pVals[i]);
        }

        yyMatrix dest;
        yyMatrix::Multiply(&dest, &mat, &g_matstack[g_matstacktop - 1]);
        g_matstack[g_matstacktop] = dest;
    }
    else
    {
        Error_Show_Action("matrix_stack_multiply() - matrix not valid", true);
    }
}

void F_D3DMatrixStackClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    g_matstacktop = 0;
    g_matstack[0].Unit();
}

void F_D3DMatrixStackPop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (g_matstacktop-- <= 0)
    {
        g_matstacktop = 0;
        g_matstack[0].Unit();
    }
}

void F_D3DMatrixStackSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;

    if (argc == 1 && KIND_RValue(&arg[0]) == VALUE_ARRAY)
    {
        if (arg[0].pRefArray != NULL && arg[0].pRefArray->pArray != NULL && arg[0].pRefArray->pArray[0].length == 16)
        {
            yyMatrix mat;
            RValue*  pVals = arg[0].pRefArray->pArray[0].arr;
            for (int i = 0; i < 16; ++i)
            {
                mat.m[i] = (float)REAL_RValue(&pVals[i]);
            }
            g_matstack[g_matstacktop] = mat;
        }
        else
        {
            Error_Show_Action("matrix_stack_set() - Illegal matrix", true);
        }
    }
    else
    {
        Error_Show_Action("matrix_stack_set() - expects matrix", false);
    }
}

void F_D3DMatrixStackTop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    CreateMatrixArray(Result, g_matstack[g_matstacktop]);
}

void F_D3DMatrixStackIsEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    if (g_matstacktop == 0)
    {
        Result.val = 1.0;
    }
}

// ============================================================================
// Legacy D3D transform & transform stack GML functions
// ============================================================================

void F_D3DTransformVertex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float z = YYGetFloat(arg, 2);
    GR_3D_TransformVertex(x, y, z);
    CreateArray(&Result, 3, (double)x, (double)y, (double)z);
}

void F_D3DTransformSetIdentity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    GR_3D_Transform_Set_Identity();
}

void F_D3DTransformSetTranslation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float z = YYGetFloat(arg, 2);
    GR_3D_Transform_Set_Translation(x, y, z);
}

void F_D3DTransformSetScaling(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float z = YYGetFloat(arg, 2);
    GR_3D_Transform_Set_Scaling(x, y, z);
}

void F_D3DTransformSetRotationX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float angle = YYGetFloat(arg, 0);
    GR_3D_Transform_Set_Rotation_X(angle);
}

void F_D3DTransformSetRotationY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float angle = YYGetFloat(arg, 0);
    GR_3D_Transform_Set_Rotation_Y(angle);
}

void F_D3DTransformSetRotationZ(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float angle = YYGetFloat(arg, 0);
    GR_3D_Transform_Set_Rotation_Z(angle);
}

void F_D3DTransformSetRotationAxis(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x     = YYGetFloat(arg, 0);
    float y     = YYGetFloat(arg, 1);
    float z     = YYGetFloat(arg, 2);
    float angle = YYGetFloat(arg, 3);
    GR_3D_Transform_Set_Rotation_Axis(x, y, z, angle);
}

void F_D3DTransformAddTranslation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float z = YYGetFloat(arg, 2);
    GR_3D_Transform_Add_Translation(x, y, z);
}

void F_D3DTransformAddScaling(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float z = YYGetFloat(arg, 2);
    GR_3D_Transform_Add_Scaling(x, y, z);
}

void F_D3DTransformAddRotationX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float angle = YYGetFloat(arg, 0);
    GR_3D_Transform_Add_Rotation_X(angle);
}

void F_D3DTransformAddRotationY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float angle = YYGetFloat(arg, 0);
    GR_3D_Transform_Add_Rotation_Y(angle);
}

void F_D3DTransformAddRotationZ(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float angle = YYGetFloat(arg, 0);
    GR_3D_Transform_Add_Rotation_Z(angle);
}

void F_D3DTransformAddRotationAxis(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x     = YYGetFloat(arg, 0);
    float y     = YYGetFloat(arg, 1);
    float z     = YYGetFloat(arg, 2);
    float angle = YYGetFloat(arg, 3);
    GR_3D_Transform_Add_Rotation_Axis(x, y, z, angle);
}

void F_D3DTransformStackClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    GR_3D_Transform_Stack_Clear();
}

void F_D3DTransformStackEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_3D_Transform_Stack_Empty();
}

void F_D3DTransformStackPush(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_3D_Transform_Stack_Push();
}

void F_D3DTransformStackPop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_3D_Transform_Stack_Pop();
}

void F_D3DTransformStackTop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_3D_Transform_Stack_Top();
}

void F_D3DTransformStackDiscard(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_3D_Transform_Stack_Discard();
}

// ============================================================================
// Lighting GML functions
// ============================================================================

void F_D3DLightSetAmbient(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    g_AmbientColour = (unsigned int)YYGetInt32(arg, 0);
    GR_3D_Set_Ambient(g_AmbientColour);
}

void F_D3DLightDefineDirection(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    unsigned int ind = (unsigned int)YYGetInt32(arg, 0);
    if (ind < 8u)
    {
        float x   = YYGetFloat(arg, 1);
        float y   = YYGetFloat(arg, 2);
        float z   = YYGetFloat(arg, 3);
        float len = sqrtf((x * x) + (y * y) + (z * z));
        float inv = 1.0f / len;
        float nx  = x * inv;
        float ny  = y * inv;
        float nz  = z * inv;

        unsigned int col  = (unsigned int)YYGetInt32(arg, 4);
        unsigned int base = ind * 4u;

        g_Light_Direction[base + 0] = -nx;
        g_Light_Direction[base + 1] = -ny;
        g_Light_Direction[base + 2] = -nz;
        g_Light_Direction[base + 3] = 1.0f;

        g_Light_Point[base + 0] = 0.0f;
        g_Light_Point[base + 1] = 0.0f;
        g_Light_Point[base + 2] = 0.0f;
        g_Light_Point[base + 3] = 0.0f;

        g_Light_Colours[base + 0] = (float)(col & 0xFFu) / 255.0f;
        g_Light_Colours[base + 1] = (float)((col >> 8) & 0xFFu) / 255.0f;
        g_Light_Colours[base + 2] = (float)((col >> 16) & 0xFFu) / 255.0f;
        g_Light_Colours[base + 3] = 1.0f;

        g_Light_Type[ind] = 0;

        GR_3D_Light_Define_Direction((int)ind, nx, ny, nz, col | 0xFF000000u);
    }
    else
    {
        Error_Show_Action("Light index out of range - must be between 0 and 7 (inclusive)", false);
    }
}

void F_D3DLightDefinePoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    unsigned int ind = (unsigned int)YYGetInt32(arg, 0);
    if (ind < 8u)
    {
        float        x     = YYGetFloat(arg, 1);
        float        y     = YYGetFloat(arg, 2);
        float        z     = YYGetFloat(arg, 3);
        float        range = YYGetFloat(arg, 4);
        unsigned int col   = (unsigned int)YYGetInt32(arg, 5);
        unsigned int base  = ind * 4u;

        g_Light_Direction[base + 0] = 0.0f;
        g_Light_Direction[base + 1] = 0.0f;
        g_Light_Direction[base + 2] = 0.0f;
        g_Light_Direction[base + 3] = 0.0f;

        g_Light_Point[base + 0] = x;
        g_Light_Point[base + 1] = y;
        g_Light_Point[base + 2] = z;
        g_Light_Point[base + 3] = range;

        g_Light_Colours[base + 0] = (float)(col & 0xFFu) / 255.0f;
        g_Light_Colours[base + 1] = (float)((col >> 8) & 0xFFu) / 255.0f;
        g_Light_Colours[base + 2] = (float)((col >> 16) & 0xFFu) / 255.0f;
        g_Light_Colours[base + 3] = 1.0f;

        g_Light_Type[ind] = 1;

        GR_3D_Light_Define_Point((int)ind, x, y, z, range, col | 0xFF000000u);
    }
    else
    {
        Error_Show_Action("Light index out of range - must be between 0 and 7 (inclusive)", false);
    }
}

void F_D3DLightEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    unsigned int ind = (unsigned int)YYGetInt32(arg, 0);
    if (ind < 8u)
    {
        bool enable         = YYGetBool(arg, 1);
        g_Light_Enable[ind] = enable ? 1.0f : 0.0f;
        GR_3D_Light_Enable((int)ind, enable);
    }
    else
    {
        Error_Show_Action("Light index out of range - must be between 0 and 7 (inclusive)", false);
    }
}

// ============================================================================
// Legacy D3D model GML functions
// ============================================================================

void F_D3DModelCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)GR_3DM_Create();
}

void F_D3DModelDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    GR_3DM_Destroy(ind);
}

void F_D3DModelClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    GR_3DM_Clear(ind);
}

void F_D3DModelLoad(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* pName = YYGetString(arg, 1);
    char        fullName[1024];

    if (LoadSave::SaveFileExists(pName))
    {
        LoadSave::_GetSaveFileName(fullName, 1024, pName);
        Result.val = 1.0;
        int ind    = YYGetInt32(arg, 0);
        GR_3DM_LoadFromFile(ind, fullName);
    }
    else if (LoadSave::BundleFileExists(pName))
    {
        LoadSave::_GetBundleFileName(fullName, 1024, pName);
        Result.val = 1.0;
        int ind    = YYGetInt32(arg, 0);
        GR_3DM_LoadFromFile(ind, fullName);
    }
    else
    {
        Result.val = 0.0;
        dbg_csol.Output("d3d_model_load - unable to find file %s\n", pName);
    }
}

void F_D3DModelLoadBuffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    dbg_csol.Output("Calling d3d_model_load_buffer");
    int buf = YYGetInt32(arg, 1);
    int ind = YYGetInt32(arg, 0);
    GR_3DM_LoadFromBuffer(ind, buf);
}

void F_D3DModelSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* pName = YYGetString(arg, 1);
    char        fullName[1024];
    LoadSave::_GetSaveFileName(fullName, 1024, pName);
    EnsureDirectoryIsCreated(fullName);
    int ind = YYGetInt32(arg, 0);
    GR_3DM_SaveToFile(ind, fullName);
}

void F_D3DModelSaveBuffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    int buf = YYGetInt32(arg, 1);
    GR_3DM_SaveToBuffer(ind, buf);
}

void F_D3DModelDraw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    intptr_t tex = YYGetPtrOrInt(arg, 4);
    int      ind = YYGetInt32(arg, 0);
    float    x   = YYGetFloat(arg, 1);
    float    y   = YYGetFloat(arg, 2);
    float    z   = YYGetFloat(arg, 3);
    GR_3DM_Draw(ind, x, y, z, tex);
}

void F_D3DModelPrimitiveBegin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind  = YYGetInt32(arg, 0);
    int kind = YYGetInt32(arg, 1);
    GR_3DM_Primitive_Begin(ind, kind);
}

void F_D3DModelPrimitiveEnd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    GR_3DM_Primitive_End(ind);
}

void F_D3DModelVertex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind = YYGetInt32(arg, 0);
    float x   = YYGetFloat(arg, 1);
    float y   = YYGetFloat(arg, 2);
    float z   = YYGetFloat(arg, 3);
    GR_3DM_Vertex(ind, x, y, z);
}

void F_D3DModelVertexColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    ind   = YYGetInt32(arg, 0);
    float  x     = YYGetFloat(arg, 1);
    float  y     = YYGetFloat(arg, 2);
    float  z     = YYGetFloat(arg, 3);
    TColor col   = (TColor)YYGetInt32(arg, 4);
    float  alpha = YYGetFloat(arg, 5);
    GR_3DM_Vertex_Color(ind, x, y, z, col, alpha);
}

void F_D3DModelVertexTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind = YYGetInt32(arg, 0);
    float x   = YYGetFloat(arg, 1);
    float y   = YYGetFloat(arg, 2);
    float z   = YYGetFloat(arg, 3);
    float u   = YYGetFloat(arg, 4);
    float v   = YYGetFloat(arg, 5);
    GR_3DM_Vertex_Texture(ind, x, y, z, u, v);
}

void F_D3DModelVertexTextureColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    ind   = YYGetInt32(arg, 0);
    float  x     = YYGetFloat(arg, 1);
    float  y     = YYGetFloat(arg, 2);
    float  z     = YYGetFloat(arg, 3);
    float  u     = YYGetFloat(arg, 4);
    float  v     = YYGetFloat(arg, 5);
    TColor col   = (TColor)YYGetInt32(arg, 6);
    float  alpha = YYGetFloat(arg, 7);
    GR_3DM_Vertex_Texture_Color(ind, x, y, z, u, v, col, alpha);
}

void F_D3DModelVertexNormal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind = YYGetInt32(arg, 0);
    float x   = YYGetFloat(arg, 1);
    float y   = YYGetFloat(arg, 2);
    float z   = YYGetFloat(arg, 3);
    float xn  = YYGetFloat(arg, 4);
    float yn  = YYGetFloat(arg, 5);
    float zn  = YYGetFloat(arg, 6);
    GR_3DM_Vertex_N(ind, x, y, z, xn, yn, zn);
}

void F_D3DModelVertexNormalColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    ind   = YYGetInt32(arg, 0);
    float  x     = YYGetFloat(arg, 1);
    float  y     = YYGetFloat(arg, 2);
    float  z     = YYGetFloat(arg, 3);
    float  xn    = YYGetFloat(arg, 4);
    float  yn    = YYGetFloat(arg, 5);
    float  zn    = YYGetFloat(arg, 6);
    TColor col   = (TColor)YYGetInt32(arg, 7);
    float  alpha = YYGetFloat(arg, 8);
    GR_3DM_Vertex_N_Color(ind, x, y, z, xn, yn, zn, col, alpha);
}

void F_D3DModelVertexNormalTexture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind = YYGetInt32(arg, 0);
    float x   = YYGetFloat(arg, 1);
    float y   = YYGetFloat(arg, 2);
    float z   = YYGetFloat(arg, 3);
    float xn  = YYGetFloat(arg, 4);
    float yn  = YYGetFloat(arg, 5);
    float zn  = YYGetFloat(arg, 6);
    float u   = YYGetFloat(arg, 7);
    float v   = YYGetFloat(arg, 8);
    GR_3DM_Vertex_N_Texture(ind, x, y, z, xn, yn, zn, u, v);
}

void F_D3DModelVertexNormalTextureColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    ind   = YYGetInt32(arg, 0);
    float  x     = YYGetFloat(arg, 1);
    float  y     = YYGetFloat(arg, 2);
    float  z     = YYGetFloat(arg, 3);
    float  xn    = YYGetFloat(arg, 4);
    float  yn    = YYGetFloat(arg, 5);
    float  zn    = YYGetFloat(arg, 6);
    float  u     = YYGetFloat(arg, 7);
    float  v     = YYGetFloat(arg, 8);
    TColor col   = (TColor)YYGetInt32(arg, 9);
    float  alpha = YYGetFloat(arg, 10);
    GR_3DM_Vertex_N_Texture_Color(ind, x, y, z, xn, yn, zn, u, v, col, alpha);
}

void F_D3DModelBlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind  = YYGetInt32(arg, 0);
    float x1   = YYGetFloat(arg, 1);
    float y1   = YYGetFloat(arg, 2);
    float z1   = YYGetFloat(arg, 3);
    float x2   = YYGetFloat(arg, 4);
    float y2   = YYGetFloat(arg, 5);
    float z2   = YYGetFloat(arg, 6);
    float hrep = YYGetFloat(arg, 7);
    float vrep = YYGetFloat(arg, 8);
    GR_3DM_Block(ind, x1, y1, z1, x2, y2, z2, hrep, vrep);
}

void F_D3DModelCylinder(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind   = YYGetInt32(arg, 0);
    float x1    = YYGetFloat(arg, 1);
    float y1    = YYGetFloat(arg, 2);
    float z1    = YYGetFloat(arg, 3);
    float x2    = YYGetFloat(arg, 4);
    float y2    = YYGetFloat(arg, 5);
    float z2    = YYGetFloat(arg, 6);
    float hrep  = YYGetFloat(arg, 7);
    float vrep  = YYGetFloat(arg, 8);
    bool  close = YYGetBool(arg, 9);
    int   steps = YYGetInt32(arg, 10);
    GR_3DM_Cylinder(ind, x1, y1, z1, x2, y2, z2, hrep, vrep, close, steps);
}

void F_D3DModelCone(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind   = YYGetInt32(arg, 0);
    float x1    = YYGetFloat(arg, 1);
    float y1    = YYGetFloat(arg, 2);
    float z1    = YYGetFloat(arg, 3);
    float x2    = YYGetFloat(arg, 4);
    float y2    = YYGetFloat(arg, 5);
    float z2    = YYGetFloat(arg, 6);
    float hrep  = YYGetFloat(arg, 7);
    float vrep  = YYGetFloat(arg, 8);
    bool  close = YYGetBool(arg, 9);
    int   steps = YYGetInt32(arg, 10);
    GR_3DM_Cone(ind, x1, y1, z1, x2, y2, z2, hrep, vrep, close, steps);
}

void F_D3DModelEllipsoid(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind   = YYGetInt32(arg, 0);
    float x1    = YYGetFloat(arg, 1);
    float y1    = YYGetFloat(arg, 2);
    float z1    = YYGetFloat(arg, 3);
    float x2    = YYGetFloat(arg, 4);
    float y2    = YYGetFloat(arg, 5);
    float z2    = YYGetFloat(arg, 6);
    float hrep  = YYGetFloat(arg, 7);
    float vrep  = YYGetFloat(arg, 8);
    int   steps = YYGetInt32(arg, 9);
    GR_3DM_Ellipsoid(ind, x1, y1, z1, x2, y2, z2, hrep, vrep, steps);
}

void F_D3DModelWall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind  = YYGetInt32(arg, 0);
    float x1   = YYGetFloat(arg, 1);
    float y1   = YYGetFloat(arg, 2);
    float z1   = YYGetFloat(arg, 3);
    float x2   = YYGetFloat(arg, 4);
    float y2   = YYGetFloat(arg, 5);
    float z2   = YYGetFloat(arg, 6);
    float hrep = YYGetFloat(arg, 7);
    float vrep = YYGetFloat(arg, 8);
    GR_3DM_Wall(ind, x1, y1, z1, x2, y2, z2, hrep, vrep);
}

void F_D3DModelFloor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind  = YYGetInt32(arg, 0);
    float x1   = YYGetFloat(arg, 1);
    float y1   = YYGetFloat(arg, 2);
    float z1   = YYGetFloat(arg, 3);
    float x2   = YYGetFloat(arg, 4);
    float y2   = YYGetFloat(arg, 5);
    float z2   = YYGetFloat(arg, 6);
    float hrep = YYGetFloat(arg, 7);
    float vrep = YYGetFloat(arg, 8);
    GR_3DM_Floor(ind, x1, y1, z1, x2, y2, z2, hrep, vrep);
}

// ============================================================================
// GPU state setters (Zeus / GMS2 compatibility layer)
// ============================================================================

void F_GPUSetBlendEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = (uint32)YYGetInt32(arg, 0);
        g_States.SetRenderState(eRenderState_AlphaBlendEnable, val);
    }
    else
    {
        Error_Show_Action("gpu_set_blendenable() - wrong number of parameters (takes a single true\false parameter)", false);
    }
}

void F_GPUSetZTestEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = (uint32)YYGetInt32(arg, 0);
        g_States.SetRenderState(eRenderState_ZEnable, val);
    }
    else
    {
        Error_Show_Action("gpu_set_ztestenable() - wrong number of parameters (takes a single true\false parameter)", false);
    }
}

void F_GPUSetZFunc(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = (uint32)YYGetInt32(arg, 0);
        g_States.SetRenderState(eRenderState_ZFunc, val);
    }
    else
    {
        Error_Show_Action("gpu_set_zfunc() - should be passed a single parameter", false);
    }
}

void F_GPUSetZWriteEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        bool val = YYGetBool(arg, 0);
        g_States.SetRenderState(eRenderState_ZWriteEnable, val ? 1u : 0u);
    }
    else
    {
        Error_Show_Action("gpu_set_zwriteenable() - wrong number of parameters (takes a single true\false parameter)", false);
    }
}

void F_GPUSetLightingEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        bool val = YYGetBool(arg, 0);
        g_States.SetRenderState(eRenderState_Lighting, val ? 1u : 0u);
    }
    else
    {
        Error_Show_Action("gpu_set_lightingenable() - wrong number of parameters (takes a single true\false parameter)", false);
    }
}

void F_GPUSetFog(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int    enable = 0;
    TColor col    = 0;
    float  fstart = 0.0f;
    float  fend   = 0.0f;

    if (argc == 1)
    {
        if (KIND_RValue(&arg[0]) != VALUE_ARRAY || arg[0].pRefArray->pArray[0].length != 4)
        {
            Error_Show_Action("gpu_set_fog() - invalid array (must be 4 values)", false);
            return;
        }
        RValue* pArr = arg[0].pRefArray->pArray[0].arr;
        enable       = YYGetInt32(pArr, 0);
        col          = (TColor)YYGetInt32(pArr, 1);
        fstart       = YYGetFloat(pArr, 2);
        fend         = YYGetFloat(pArr, 3);
    }
    else if (argc == 4)
    {
        enable = YYGetInt32(arg, 0);
        col    = (TColor)YYGetInt32(arg, 1);
        fstart = YYGetFloat(arg, 2);
        fend   = YYGetFloat(arg, 3);
    }
    else
    {
        Error_Show_Action("gpu_set_fog() - wrong number of parameters (parameters are (enable, color, start, end))", false);
        return;
    }

    g_States.SetRenderState(eRenderState_FogEnable, (uint32)enable);
    if (enable != 0)
    {
        uint32 d3dcol = GR_Color_To_D3DColor(col, 0xFFu);
        g_States.SetRenderState(eRenderState_FogColour, d3dcol);
        g_States.SetRenderState(eRenderState_FogStart, FloatBitsToUInt32(fstart));
        g_States.SetRenderState(eRenderState_FogEnd, FloatBitsToUInt32(fend));
    }
}

void F_GPUSetCullmode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = (uint32)YYGetInt32(arg, 0);
        g_States.SetRenderState(eRenderState_CullMode, val);
    }
    else
    {
        Error_Show_Action("gpu_set_cullmode() - should be passed a single parameter", false);
    }
}

void F_GPUSetBlendMode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show_Action("gpu_set_blendmode() - should be passed a single parameter", false);
        return;
    }

    int mode = YYGetInt32(arg, 0);
    switch (mode)
    {
    case 1: // bm_add
        g_States.SetRenderState(eRenderState_SrcBlend, eBlend_SrcAlpha);
        g_States.SetRenderState(eRenderState_DestBlend, eBlend_One);
        g_States.SetRenderState(eRenderState_SrcBlendAlpha, eBlend_SrcAlpha);
        g_States.SetRenderState(eRenderState_DestBlendAlpha, eBlend_One);
        break;
    case 2: // bm_max
        g_States.SetRenderState(eRenderState_SrcBlend, eBlend_SrcAlpha);
        g_States.SetRenderState(eRenderState_DestBlend, eBlend_InvSrcColour);
        g_States.SetRenderState(eRenderState_SrcBlendAlpha, eBlend_SrcAlpha);
        g_States.SetRenderState(eRenderState_DestBlendAlpha, eBlend_InvSrcColour);
        break;
    case 3: // bm_subtract
        g_States.SetRenderState(eRenderState_SrcBlend, eBlend_Zero);
        g_States.SetRenderState(eRenderState_DestBlend, eBlend_InvSrcColour);
        g_States.SetRenderState(eRenderState_SrcBlendAlpha, eBlend_Zero);
        g_States.SetRenderState(eRenderState_DestBlendAlpha, eBlend_InvSrcColour);
        break;
    default: // bm_normal
        g_States.SetRenderState(eRenderState_SrcBlend, eBlend_SrcAlpha);
        g_States.SetRenderState(eRenderState_DestBlend, eBlend_InvSrcAlpha);
        g_States.SetRenderState(eRenderState_SrcBlendAlpha, eBlend_SrcAlpha);
        g_States.SetRenderState(eRenderState_DestBlendAlpha, eBlend_InvSrcAlpha);
        break;
    }
    g_States.SetRenderState(eRenderState_SeparateAlphaBlendEnable, 0u);
}

void F_GPUSetBlendModeExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1 && argc != 2)
    {
        Error_Show_Action("gpu_set_blendmode_ext() - should be passed two parameters", false);
        return;
    }

    uint32 src = 0;
    uint32 dst = 0;
    if (argc == 2)
    {
        src = (uint32)YYGetInt32(arg, 0);
        dst = (uint32)YYGetInt32(arg, 1);
    }
    else
    {
        if (KIND_RValue(&arg[0]) != VALUE_ARRAY || arg[0].pRefArray->pArray[0].length <= 1)
        {
            Error_Show_Action("gpu_set_blendmode_ext() - invalid array (must be 2 values)", false);
            return;
        }
        RValue* pArr = arg[0].pRefArray->pArray[0].arr;
        src          = (uint32)YYGetInt32(pArr, 0);
        dst          = (uint32)YYGetInt32(pArr, 1);
    }

    g_States.SetRenderState(eRenderState_SrcBlend, src);
    g_States.SetRenderState(eRenderState_DestBlend, dst);
    g_States.SetRenderState(eRenderState_SrcBlendAlpha, src);
    g_States.SetRenderState(eRenderState_DestBlendAlpha, dst);
    g_States.SetRenderState(eRenderState_SeparateAlphaBlendEnable, 0u);
}

void F_GPUSetBlendModeExtSepAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    uint32 src  = 0;
    uint32 dst  = 0;
    uint32 srcA = 0;
    uint32 dstA = 0;

    if (argc == 1)
    {
        if (KIND_RValue(&arg[0]) != VALUE_ARRAY || arg[0].pRefArray->pArray[0].length != 4)
        {
            Error_Show_Action("gpu_set_blendmode_ext_sepalpha() - invalid array (must be 4 values)", false);
            return;
        }
        RValue* pArr = arg[0].pRefArray->pArray[0].arr;
        src          = (uint32)YYGetInt32(pArr, 0);
        dst          = (uint32)YYGetInt32(pArr, 1);
        srcA         = (uint32)YYGetInt32(pArr, 2);
        dstA         = (uint32)YYGetInt32(pArr, 3);
    }
    else if (argc == 4)
    {
        src  = (uint32)YYGetInt32(arg, 0);
        dst  = (uint32)YYGetInt32(arg, 1);
        srcA = (uint32)YYGetInt32(arg, 2);
        dstA = (uint32)YYGetInt32(arg, 3);
    }
    else
    {
        Error_Show_Action("gpu_set_blendmode_ext_sepalpha() - should be passed four parameters", false);
        return;
    }

    g_States.SetRenderState(eRenderState_SrcBlend, src);
    g_States.SetRenderState(eRenderState_DestBlend, dst);
    g_States.SetRenderState(eRenderState_SrcBlendAlpha, srcA);
    g_States.SetRenderState(eRenderState_DestBlendAlpha, dstA);
    g_States.SetRenderState(eRenderState_SeparateAlphaBlendEnable, 1u);
}

void F_GPUSetColourWriteEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int r = 0;
    int g = 0;
    int b = 0;
    int a = 0;

    if (argc == 1)
    {
        if (KIND_RValue(&arg[0]) != VALUE_ARRAY || arg[0].pRefArray->pArray[0].length != 4)
        {
            Error_Show_Action("gpu_set_colourwriteenable() - invalid array (must be 4 values)", false);
            return;
        }
        RValue* pArr = arg[0].pRefArray->pArray[0].arr;
        r            = YYGetInt32(pArr, 0);
        g            = YYGetInt32(pArr, 1);
        b            = YYGetInt32(pArr, 2);
        a            = YYGetInt32(pArr, 3);
    }
    else if (argc == 4)
    {
        r = YYGetInt32(arg, 0);
        g = YYGetInt32(arg, 1);
        b = YYGetInt32(arg, 2);
        a = YYGetInt32(arg, 3);
    }
    else
    {
        Error_Show_Action("gpu_set_colourwriteenable() - should be passed four parameters", false);
        return;
    }

    uint32 mask = (r != 0 ? (uint32)eColourWriteEnableFlags_Red   : 0u)
                | (g != 0 ? (uint32)eColourWriteEnableFlags_Green : 0u)
                | (b != 0 ? (uint32)eColourWriteEnableFlags_Blue  : 0u)
                | (a != 0 ? (uint32)eColourWriteEnableFlags_Alpha : 0u);
    g_States.SetRenderState(eRenderState_ColourWriteEnable, mask);
}

void F_GPUSetAlphaTestEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        bool val = YYGetBool(arg, 0);
        g_States.SetRenderState(eRenderState_AlphaTestEnable, val ? 1u : 0u);
    }
    else
    {
        Error_Show_Action("gpu_set_alphatestenable() - wrong number of parameters (takes a single true\false parameter)", false);
    }
}

void F_GPUSetAlphaTestRef(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = (uint32)YYGetInt32(arg, 0);
        g_States.SetRenderState(eRenderState_AlphaRef, val);
    }
    else
    {
        Error_Show_Action("gpu_set_alphatestenable() - wrong number of parameters (takes a single true\false parameter)", false);
    }
}

void F_GPUSetAlphaTestFunc(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = (uint32)YYGetInt32(arg, 0);
        g_States.SetRenderState(eRenderState_AlphaFunc, val);
    }
    else
    {
        Error_Show_Action("gpu_set_alphatestfunc() - should be passed a single parameter", false);
    }
}

void F_GPUSetTexFilter(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 filter = YYGetBool(arg, 0) ? (uint32)eFilter_LinearFiltering : (uint32)eFilter_PointFiltering;
        for (int i = 0; i < 8; ++i)
        {
            g_States.SetSamplerState(i, eSamplerState_MagFilter, filter);
            g_States.SetSamplerState(i, eSamplerState_MinFilter, filter);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texfilter() - should be passed a single parameter", false);
    }
}

void F_GPUSetTexFilterExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        unsigned int stage  = (unsigned int)YYGetInt32(arg, 0);
        bool         linear = YYGetBool(arg, 1);
        if (stage <= 7u)
        {
            uint32 filter = linear ? (uint32)eFilter_LinearFiltering : (uint32)eFilter_PointFiltering;
            g_States.SetSamplerState((int)stage, eSamplerState_MagFilter, filter);
            g_States.SetSamplerState((int)stage, eSamplerState_MinFilter, filter);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texfilter_ext() - incorrect number of parameters, should be (stage,linear)", false);
    }
}

void F_GPUSetTexRepeat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 wrap = YYGetBool(arg, 0) ? (uint32)eTextureWrap_Wrap : (uint32)eTextureWrap_Clamp;
        for (int i = 0; i < 8; ++i)
        {
            g_States.SetSamplerState(i, eSamplerState_AddressU, wrap);
            g_States.SetSamplerState(i, eSamplerState_AddressV, wrap);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texrepeat() - should be passed a single parameter", false);
    }
}

void F_GPUSetTexRepeatExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        unsigned int stage  = (unsigned int)YYGetInt32(arg, 0);
        bool         repeat = YYGetBool(arg, 1);
        if (stage <= 7u)
        {
            uint32 wrap = repeat ? (uint32)eTextureWrap_Wrap : (uint32)eTextureWrap_Clamp;
            g_States.SetSamplerState((int)stage, eSamplerState_AddressU, wrap);
            g_States.SetSamplerState((int)stage, eSamplerState_AddressV, wrap);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texrepeat_ext() - incorrect number of parameters, should be (stage,repeat)", false);
    }
}

void F_GPUSetTexMipFilter(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = (uint32)YYGetInt32(arg, 0);
        for (int i = 0; i < 8; ++i)
        {
            g_States.SetSamplerState(i, eSamplerState_MipFilter, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmipfilter() - should be passed a single parameter", false);
    }
}

void F_GPUSetTexMipFilterExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        uint32       val   = (uint32)YYGetInt32(arg, 1);
        if (stage <= 7u)
        {
            g_States.SetSamplerState((int)stage, eSamplerState_MipFilter, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmipfilter_ext() - incorrect number of parameters, should be (stage,filter)", false);
    }
}

void F_GPUSetTexMipBias(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = FloatBitsToUInt32(YYGetFloat(arg, 0));
        for (int i = 0; i < 8; ++i)
        {
            g_States.SetSamplerState(i, eSamplerState_MipBias, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmipbias() - should be passed a single parameter", false);
    }
}

void F_GPUSetTexMipBiasExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        uint32       val   = FloatBitsToUInt32(YYGetFloat(arg, 1));
        if (stage <= 7u)
        {
            g_States.SetSamplerState((int)stage, eSamplerState_MipBias, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmipbias_ext() - incorrect number of parameters, should be (stage,bias)", false);
    }
}

void F_GPUSetTexMinMip(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = FloatBitsToUInt32(YYGetFloat(arg, 0));
        for (int i = 0; i < 8; ++i)
        {
            g_States.SetSamplerState(i, eSamplerState_MinMip, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texminmip() - should be passed a single parameter", false);
    }
}

void F_GPUSetTexMinMipExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        uint32       val   = FloatBitsToUInt32(YYGetFloat(arg, 1));
        if (stage <= 7u)
        {
            g_States.SetSamplerState((int)stage, eSamplerState_MinMip, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texminmip_ext() - incorrect number of parameters, should be (stage,minmip)", false);
    }
}

void F_GPUSetTexMaxMip(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = FloatBitsToUInt32(YYGetFloat(arg, 0));
        for (int i = 0; i < 8; ++i)
        {
            g_States.SetSamplerState(i, eSamplerState_MaxMip, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmaxmip() - should be passed a single parameter", false);
    }
}

void F_GPUSetTexMaxMipExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        uint32       val   = FloatBitsToUInt32(YYGetFloat(arg, 1));
        if (stage <= 7u)
        {
            g_States.SetSamplerState((int)stage, eSamplerState_MaxMip, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmaxmip_ext() - incorrect number of parameters, should be (stage,maxmip)", false);
    }
}

void F_GPUSetTexMaxAniso(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = (uint32)YYGetInt32(arg, 0);
        if (val >= 1u && val <= 16u)
        {
            for (int i = 0; i < 8; ++i)
            {
                g_States.SetSamplerState(i, eSamplerState_MaxAniso, val);
            }
        }
        else
        {
            dbg_csol.Output("gpu_set_tex_max_aniso() - value must be between 1 and 16");
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmaxaniso() - should be passed a single parameter", false);
    }
}

void F_GPUSetTexMaxAnisoExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        uint32       val   = (uint32)YYGetInt32(arg, 1);
        if (val >= 1u && val <= 16u)
        {
            if (stage <= 7u)
            {
                g_States.SetSamplerState((int)stage, eSamplerState_MaxAniso, val);
            }
        }
        else
        {
            dbg_csol.Output("gpu_set_tex_max_aniso() - value must be between 1 and 16");
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmaxaniso_ext() - incorrect number of parameters, should be (stage,maxaniso)", false);
    }
}

void F_GPUSetTexMipEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        uint32 val = (uint32)YYGetInt32(arg, 0);
        for (int i = 0; i < 8; ++i)
        {
            g_States.SetSamplerState(i, eSamplerState_MipEnable, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmipenable() - should be passed a single parameter", false);
    }
}

void F_GPUSetTexMipEnableExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        uint32       val   = (uint32)YYGetInt32(arg, 1);
        if (stage <= 7u)
        {
            g_States.SetSamplerState((int)stage, eSamplerState_MipEnable, val);
        }
    }
    else
    {
        Error_Show_Action("gpu_set_texmipenable_ext() - incorrect number of parameters, should be (stage,mipenable)", false);
    }
}

// ============================================================================
// GPU state getters & state stack/map GML functions
// ============================================================================

void F_GPUGetBlendEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_blendenable() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)(g_States.GetRenderState(eRenderState_AlphaBlendEnable) != 0);
    }
}

void F_GPUGetZTestEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_ztestenable() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)(g_States.GetRenderState(eRenderState_ZEnable) != 0);
    }
}

void F_GPUGetZFunc(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_zfunc() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)g_States.GetRenderState(eRenderState_ZFunc);
    }
}

void F_GPUGetZWriteEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_zwriteenable() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)(g_States.GetRenderState(eRenderState_ZWriteEnable) != 0);
    }
}

void F_GPUGetLightingEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_lightingenable() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)(g_States.GetRenderState(eRenderState_Lighting) != 0);
    }
}

void F_GPUGetFog(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    float  fstart = UInt32BitsToFloat(g_States.GetRenderState(eRenderState_FogStart));
    float  fend   = UInt32BitsToFloat(g_States.GetRenderState(eRenderState_FogEnd));
    double enable = (g_States.GetRenderState(eRenderState_FogEnable) != 0) ? 1.0 : 0.0;
    uint32 col    = g_States.GetRenderState(eRenderState_FogColour);
    CreateArray(&Result, 4, enable, (double)col, (double)fstart, (double)fend);
}

void F_GPUGetCullmode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_cullmode() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)g_States.GetRenderState(eRenderState_CullMode);
    }
}

void F_GPUGetBlendMode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_blendmode() - shouldn't take any arguments", false);
        return;
    }

    uint32 src  = g_States.GetRenderState(eRenderState_SrcBlend);
    uint32 dst  = g_States.GetRenderState(eRenderState_DestBlend);
    uint32 srcA = g_States.GetRenderState(eRenderState_SrcBlendAlpha);
    uint32 dstA = g_States.GetRenderState(eRenderState_DestBlendAlpha);

    if (src != srcA || dst != dstA)
    {
        Result.val = -1.0;
        return;
    }

    if (src == (uint32)eBlend_Zero)
    {
        if (dst == (uint32)eBlend_InvSrcColour)
        {
            Result.val = 3.0;
        }
        else
        {
            Result.val = -1.0;
        }
    }
    else if (src == (uint32)eBlend_SrcAlpha)
    {
        if (dst == (uint32)eBlend_One)
        {
            Result.val = 1.0;
        }
        else if (dst == (uint32)eBlend_InvSrcColour)
        {
            Result.val = 2.0;
        }
        else if (dst == (uint32)eBlend_InvSrcAlpha)
        {
            Result.val = 0.0;
        }
        else
        {
            Result.val = -1.0;
        }
    }
}

void F_GPUGetBlendModeExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_blendmode_ext() - shouldn't take any arguments", false);
    }
    else
    {
        uint32 src = g_States.GetRenderState(eRenderState_SrcBlend);
        uint32 dst = g_States.GetRenderState(eRenderState_DestBlend);
        CreateArray(&Result, 2, (double)src, (double)dst);
    }
}

void F_GPUGetBlendModeExtSepAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_blendmode_ext_sepalpha() - shouldn't take any arguments", false);
    }
    else
    {
        uint32 src  = g_States.GetRenderState(eRenderState_SrcBlend);
        uint32 dst  = g_States.GetRenderState(eRenderState_DestBlend);
        uint32 srcA = g_States.GetRenderState(eRenderState_SrcBlendAlpha);
        uint32 dstA = g_States.GetRenderState(eRenderState_DestBlendAlpha);
        CreateArray(&Result, 4, (double)src, (double)dst, (double)srcA, (double)dstA);
    }
}

void F_GPUGetBlendModeSrc(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_blendmode_src() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)g_States.GetRenderState(eRenderState_SrcBlend);
    }
}

void F_GPUGetBlendModeDest(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_blendmode_dest() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)g_States.GetRenderState(eRenderState_DestBlend);
    }
}

void F_GPUGetBlendModeSrcAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_blendmode_srcalpha() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)g_States.GetRenderState(eRenderState_SrcBlendAlpha);
    }
}

void F_GPUGetBlendModeDestAlpha(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_blendmode_destalpha() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)g_States.GetRenderState(eRenderState_DestBlendAlpha);
    }
}

void F_GPUGetColourWriteEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_colorwriteenable_r() - shouldn't take any arguments", false);
    }
    else
    {
        uint32 mask = g_States.GetRenderState(eRenderState_ColourWriteEnable);
        CreateArray(
            &Result, 4,
            (mask & eColourWriteEnableFlags_Red)   ? 1.0 : 0.0,
            (mask & eColourWriteEnableFlags_Green) ? 1.0 : 0.0,
            (mask & eColourWriteEnableFlags_Blue)  ? 1.0 : 0.0,
            (mask & eColourWriteEnableFlags_Alpha) ? 1.0 : 0.0);
    }
}

void F_GPUGetAlphaTestEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_alphatestenable() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)(g_States.GetRenderState(eRenderState_AlphaTestEnable) != 0);
    }
}

void F_GPUGetAlphaTestRef(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_alphatestref() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)g_States.GetRenderState(eRenderState_AlphaRef);
    }
}

void F_GPUGetAlphaTestFunc(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_alphatestfunc() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)g_States.GetRenderState(eRenderState_AlphaFunc);
    }
}

void F_GPUGetTexFilter(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_texfilter() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)(g_States.GetSamplerState(0, eSamplerState_MagFilter) == (uint32)eFilter_LinearFiltering);
    }
}

void F_GPUGetTexFilterExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc == 1)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        if (stage <= 7u)
        {
            Result.val = (double)(g_States.GetSamplerState((int)stage, eSamplerState_MagFilter) == (uint32)eFilter_LinearFiltering);
        }
    }
    else
    {
        Error_Show_Action("gpu_get_texfilter_ext() - wrong number of arguments - should take stage index", false);
    }
}

void F_GPUGetTexRepeat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_texrepeat() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)(g_States.GetSamplerState(0, eSamplerState_AddressU) == (uint32)eTextureWrap_Wrap);
    }
}

void F_GPUGetTexRepeatExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc == 1)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        if (stage <= 7u)
        {
            Result.val = (double)(g_States.GetSamplerState((int)stage, eSamplerState_AddressU) == (uint32)eTextureWrap_Wrap);
        }
    }
    else
    {
        Error_Show_Action("gpu_get_texrepeat_ext() - wrong number of arguments - should take stage index", false);
    }
}

void F_GPUGetTexMipFilter(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_texmipfilter() - shouldn't take any arguments", false);
    }
    else
    {
        Result.val = (double)g_States.GetSamplerState(0, eSamplerState_MipFilter);
    }
}

void F_GPUGetTexMipFilterExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        if (stage <= 7u)
        {
            Result.val = (double)g_States.GetSamplerState((int)stage, eSamplerState_MipFilter);
        }
    }
    else
    {
        Error_Show_Action("gpu_get_texmipfilter_ext() - incorrect number of parameters, should take stage index", false);
    }
}

void F_GPUGetTexMipBias(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_texmipbias() - shouldn't take any parameters", false);
    }
    else
    {
        Result.val = (double)UInt32BitsToFloat(g_States.GetSamplerState(0, eSamplerState_MipBias));
    }
}

void F_GPUGetTexMipBiasExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        if (stage <= 7u)
        {
            Result.val = (double)UInt32BitsToFloat(g_States.GetSamplerState((int)stage, eSamplerState_MipBias));
        }
    }
    else
    {
        Error_Show_Action("gpu_get_texmipbias_ext() - incorrect number of parameters, should take stage index", false);
    }
}

void F_GPUGetTexMinMip(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_texminmip() - shouldn't take any parameters", false);
    }
    else
    {
        Result.val = (double)UInt32BitsToFloat(g_States.GetSamplerState(0, eSamplerState_MinMip));
    }
}

void F_GPUGetTexMinMipExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        if (stage <= 7u)
        {
            Result.val = (double)UInt32BitsToFloat(g_States.GetSamplerState((int)stage, eSamplerState_MinMip));
        }
    }
    else
    {
        Error_Show_Action("gpu_get_texminmip_ext() - incorrect number of parameters, should take stage index", false);
    }
}

void F_GPUGetTexMaxMip(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_texmaxmip() - shouldn't take any parameters", false);
    }
    else
    {
        Result.val = (double)UInt32BitsToFloat(g_States.GetSamplerState(0, eSamplerState_MaxMip));
    }
}

void F_GPUGetTexMaxMipExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        if (stage <= 7u)
        {
            Result.val = (double)UInt32BitsToFloat(g_States.GetSamplerState((int)stage, eSamplerState_MaxMip));
        }
    }
    else
    {
        Error_Show_Action("gpu_get_texmaxmip_ext() - should take stage index", false);
    }
}

void F_GPUGetTexMaxAniso(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_texmaxaniso() - shouldn't take any parameters", false);
    }
    else
    {
        Result.val = (double)g_States.GetSamplerState(0, eSamplerState_MaxAniso);
    }
}

void F_GPUGetTexMaxAnisoExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        if (stage <= 7u)
        {
            Result.val = (double)g_States.GetSamplerState((int)stage, eSamplerState_MaxAniso);
        }
    }
    else
    {
        Error_Show_Action("gpu_get_texmaxaniso_ext() - should take stage index", false);
    }
}

void F_GPUGetTexMipEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show_Action("gpu_get_texmipenable() - shouldn't take any parameters", false);
    }
    else
    {
        Result.val = (double)g_States.GetSamplerState(0, eSamplerState_MipEnable);
    }
}

void F_GPUGetTexMipEnableExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        unsigned int stage = (unsigned int)YYGetInt32(arg, 0);
        if (stage <= 7u)
        {
            Result.val = (double)g_States.GetSamplerState((int)stage, eSamplerState_MipEnable);
        }
    }
    else
    {
        Error_Show_Action("gpu_get_texmipenable_ext() - should take stage index", false);
    }
}

void F_GPUPushState(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    g_States.SaveStates();
}

void F_GPUPopState(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    g_States.RestoreStates();
}

void F_GPUGetState(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    DS_AutoMutex lock;
    int          mapIdx = CreateDsMap(0);
    CDS_Map*     pMap   = GetDsMap(mapIdx);

    for (unsigned int i = 0; i < 18u; ++i)
    {
        uint32 val = g_States.GetRenderState((eRenderState)g_SaveRenderStates[i].nEnum);
        if (g_SaveRenderStates[i].bIsFloat)
        {
            pMap->Add(YYStrDup(g_SaveRenderStates[i].pName), (double)UInt32BitsToFloat(val), NULL);
        }
        else
        {
            pMap->Add(YYStrDup(g_SaveRenderStates[i].pName), (double)val, NULL);
        }
    }

    char nameBuf[256];
    for (unsigned int i = 0; i < 10u; ++i)
    {
        for (int stage = 0; stage < 8; ++stage)
        {
            snprintf(nameBuf, 255, "%s%d", g_SaveSamplerStates[i].pName, stage);
            uint32 val = g_States.GetSamplerState(stage, (eSamplerState)g_SaveSamplerStates[i].nEnum);
            // Preserve exact original GMS 1.4.9999 behavior: adds g_SaveSamplerStates[i].pName
            if (g_SaveSamplerStates[i].bIsFloat)
            {
                pMap->Add(YYStrDup(g_SaveSamplerStates[i].pName), (double)UInt32BitsToFloat(val), NULL);
            }
            else
            {
                pMap->Add(YYStrDup(g_SaveSamplerStates[i].pName), (double)val, NULL);
            }
        }
    }

    Result.val = (double)mapIdx;
}

void F_GPUSetState(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show_Action("gpu_set_state() - wrong number of arguments - should take ds_map", false);
        return;
    }

    DS_AutoMutex lock;
    int          mapIdx = YYGetInt32(arg, 0);
    CDS_Map*     pMap   = GetDsMap(mapIdx);
    if (pMap == NULL)
    {
        Error_Show_Action("gpu_set_state() - ds_map index is invalid", false);
        return;
    }

    for (MapStore* pStore = pMap->FindFirst(); pStore != NULL; )
    {
        RValue key = pStore->key;
        key.kind  &= MASK_KIND_RVALUE;
        RValue val = pStore->value;
        val.kind  &= MASK_KIND_RVALUE;

        const char* pKeyStr = NULL;
        if (KIND_RValue(&key) == VALUE_STRING && key.pRefString != NULL)
        {
            pKeyStr = key.pRefString->get();
        }

        bool matched = false;
        for (unsigned int i = 0; i < 18u; ++i)
        {
            if (strcmp(pKeyStr, g_SaveRenderStates[i].pName) == 0)
            {
                uint32 stateVal = g_SaveRenderStates[i].bIsFloat
                    ? FloatBitsToUInt32(YYGetFloat(&val, 0))
                    : (uint32)YYGetInt32(&val, 0);
                g_States.SetRenderState((eRenderState)g_SaveRenderStates[i].nEnum, stateVal);
                matched = true;
                break;
            }
        }

        if (!matched)
        {
            for (unsigned int j = 0; j < 10u; ++j)
            {
                const char* pName = g_SaveSamplerStates[j].pName;
                size_t      len   = strlen(pName);
                if (strncmp(pKeyStr, pName, len) == 0)
                {
                    int    stage    = (int)strtol(&pKeyStr[len], NULL, 10);
                    uint32 stateVal = g_SaveSamplerStates[j].bIsFloat
                        ? FloatBitsToUInt32(YYGetFloat(&val, 0))
                        : (uint32)YYGetInt32(&val, 0);
                    g_States.SetSamplerState(stage, (eSamplerState)g_SaveSamplerStates[j].nEnum, stateVal);
                    break;
                }
            }
        }

        pStore = pMap->FindNext(&key);
    }
}

// ============================================================================
// Zeus / GMS2 lighting query GML functions
// ============================================================================

void F_D3DLightGetAmbient(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)g_AmbientColour;
}

void F_D3DLightGet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc != 1)
    {
        Error_Show_Action("draw_light_get() - wrong number of arguments - should take light index", false);
        return;
    }

    unsigned int ind = (unsigned int)YYGetInt32(arg, 0);
    if (ind >= 8u)
    {
        Error_Show_Action("draw_light_get() - light index out of range", false);
        return;
    }

    int          lightType = g_Light_Type[ind];
    const float* pParams   = (lightType == 0) ? g_Light_Direction : g_Light_Point;
    unsigned int base      = ind * 4u;

    unsigned int r = (unsigned int)(g_Light_Colours[base + 0] * 255.0f) & 0xFFu;
    unsigned int g = (unsigned int)(g_Light_Colours[base + 1] * 255.0f) & 0xFFu;
    unsigned int b = (unsigned int)(g_Light_Colours[base + 2] * 255.0f) & 0xFFu;
    unsigned int a = (unsigned int)(g_Light_Colours[base + 3] * 255.0f) & 0xFFu;
    unsigned int col = r | (g << 8) | (b << 16) | (a << 24);

    CreateArray(
        &Result, 7,
        (double)g_Light_Enable[ind],
        (double)lightType,
        (double)pParams[base + 0],
        (double)pParams[base + 1],
        (double)pParams[base + 2],
        (double)pParams[base + 3],
        (double)col);
}

void F_D3DGetLighting(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = g_LightingEnabled ? 1.0 : 0.0;
}

// ============================================================================
// GML 3D / GPU function registration
// ============================================================================

void Init3DFunctions()
{
    if (!g_isZeus)
    {
        Function_Add("d3d_start", F_D3DStart, 0, true);
        Function_Add("d3d_end", F_D3DEnd, 0, true);
        Function_Add("d3d_set_perspective", F_D3DSetPerspective, 1, true);
        Function_Add("d3d_set_hidden", F_D3DSetHidden, 1, true);
        Function_Add("d3d_set_depth", F_D3DSetDepth, 1, true);
        Function_Add("d3d_set_shading", F_D3DSetShading, 1, true);
        Function_Add("d3d_set_fog", F_D3DSetFog, 4, true);
        Function_Add("d3d_set_culling", F_D3DSetCulling, 1, true);
        Function_Add("d3d_set_zwriteenable", F_D3DSetZWriteEnable, 1, true);
        Function_Add("d3d_primitive_begin", F_D3DPrimitiveBegin, 1, true);
        Function_Add("d3d_primitive_begin_texture", F_D3DPrimitiveBeginTexture, 2, true);
        Function_Add("d3d_primitive_end", F_D3DPrimitiveEnd, 0, true);
        Function_Add("d3d_vertex", F_D3DVertex, 3, true);
        Function_Add("d3d_vertex_color", F_D3DVertexColor, 5, true);
        Function_Add("d3d_vertex_colour", F_D3DVertexColor, 5, true);
        Function_Add("d3d_vertex_texture", F_D3DVertexTexture, 5, true);
        Function_Add("d3d_vertex_texture_color", F_D3DVertexTextureColor, 7, true);
        Function_Add("d3d_vertex_texture_colour", F_D3DVertexTextureColor, 7, true);
        Function_Add("d3d_vertex_normal", F_D3DVertexNormal, 6, true);
        Function_Add("d3d_vertex_normal_color", F_D3DVertexNormalColor, 8, true);
        Function_Add("d3d_vertex_normal_colour", F_D3DVertexNormalColor, 8, true);
        Function_Add("d3d_vertex_normal_texture", F_D3DVertexNormalTexture, 8, true);
        Function_Add("d3d_vertex_normal_texture_color", F_D3DVertexNormalTextureColor, 10, true);
        Function_Add("d3d_vertex_normal_texture_colour", F_D3DVertexNormalTextureColor, 10, true);
        Function_Add("d3d_draw_block", F_D3DDrawBlock, 9, true);
        Function_Add("d3d_draw_cylinder", F_D3DDrawCylinder, 11, true);
        Function_Add("d3d_draw_cone", F_D3DDrawCone, 11, true);
        Function_Add("d3d_draw_ellipsoid", F_D3DDrawEllipsoid, 10, true);
        Function_Add("d3d_draw_wall", F_D3DDrawWall, 9, true);
        Function_Add("d3d_draw_floor", F_D3DDrawFloor, 9, true);
        Function_Add("d3d_set_projection", F_D3DSetProjection, 9, true);
        Function_Add("d3d_set_projection_ext", F_D3DSetProjectionExt, 13, true);
        Function_Add("d3d_set_projection_ortho", F_D3DSetProjectionOrtho, 5, true);
        Function_Add("d3d_set_projection_perspective", F_D3DSetProjectionPerspective, 5, true);
        Function_Add("d3d_transform_set_identity", F_D3DTransformSetIdentity, 0, true);
        Function_Add("d3d_transform_set_translation", F_D3DTransformSetTranslation, 3, true);
        Function_Add("d3d_transform_set_scaling", F_D3DTransformSetScaling, 3, true);
        Function_Add("d3d_transform_set_rotation_x", F_D3DTransformSetRotationX, 1, true);
        Function_Add("d3d_transform_set_rotation_y", F_D3DTransformSetRotationY, 1, true);
        Function_Add("d3d_transform_set_rotation_z", F_D3DTransformSetRotationZ, 1, true);
        Function_Add("d3d_transform_set_rotation_axis", F_D3DTransformSetRotationAxis, 4, true);
        Function_Add("d3d_transform_add_translation", F_D3DTransformAddTranslation, 3, true);
        Function_Add("d3d_transform_add_scaling", F_D3DTransformAddScaling, 3, true);
        Function_Add("d3d_transform_add_rotation_x", F_D3DTransformAddRotationX, 1, true);
        Function_Add("d3d_transform_add_rotation_y", F_D3DTransformAddRotationY, 1, true);
        Function_Add("d3d_transform_add_rotation_z", F_D3DTransformAddRotationZ, 1, true);
        Function_Add("d3d_transform_add_rotation_axis", F_D3DTransformAddRotationAxis, 4, true);
        Function_Add("d3d_transform_stack_clear", F_D3DTransformStackClear, 0, true);
        Function_Add("d3d_transform_stack_empty", F_D3DTransformStackEmpty, 0, true);
        Function_Add("d3d_transform_stack_push", F_D3DTransformStackPush, 0, true);
        Function_Add("d3d_transform_stack_pop", F_D3DTransformStackPop, 0, true);
        Function_Add("d3d_transform_stack_top", F_D3DTransformStackTop, 0, true);
        Function_Add("d3d_transform_stack_discard", F_D3DTransformStackDiscard, 0, true);
        Function_Add("d3d_transform_vertex", F_D3DTransformVertex, 3, true);
        Function_Add("d3d_model_create", F_D3DModelCreate, 0, true);
        Function_Add("d3d_model_destroy", F_D3DModelDestroy, 1, true);
        Function_Add("d3d_model_clear", F_D3DModelClear, 1, true);
        Function_Add("d3d_model_load", F_D3DModelLoad, 2, true);
        Function_Add("d3d_model_save", F_D3DModelSave, 2, true);
        Function_Add("d3d_model_load_buffer", F_D3DModelLoadBuffer, 2, true);
        Function_Add("d3d_model_save_buffer", F_D3DModelSaveBuffer, 2, true);
        Function_Add("d3d_model_draw", F_D3DModelDraw, 5, true);
        Function_Add("d3d_model_primitive_begin", F_D3DModelPrimitiveBegin, 2, true);
        Function_Add("d3d_model_primitive_end", F_D3DModelPrimitiveEnd, 1, true);
        Function_Add("d3d_model_vertex", F_D3DModelVertex, 4, true);
        Function_Add("d3d_model_vertex_color", F_D3DModelVertexColor, 6, true);
        Function_Add("d3d_model_vertex_colour", F_D3DModelVertexColor, 6, true);
        Function_Add("d3d_model_vertex_texture", F_D3DModelVertexTexture, 6, true);
        Function_Add("d3d_model_vertex_texture_color", F_D3DModelVertexTextureColor, 8, true);
        Function_Add("d3d_model_vertex_texture_colour", F_D3DModelVertexTextureColor, 8, true);
        Function_Add("d3d_model_vertex_normal", F_D3DModelVertexNormal, 7, true);
        Function_Add("d3d_model_vertex_normal_color", F_D3DModelVertexNormalColor, 9, true);
        Function_Add("d3d_model_vertex_normal_colour", F_D3DModelVertexNormalColor, 9, true);
        Function_Add("d3d_model_vertex_normal_texture", F_D3DModelVertexNormalTexture, 9, true);
        Function_Add("d3d_model_vertex_normal_texture_color", F_D3DModelVertexNormalTextureColor, 11, true);
        Function_Add("d3d_model_vertex_normal_texture_colour", F_D3DModelVertexNormalTextureColor, 11, true);
        Function_Add("d3d_model_block", F_D3DModelBlock, 9, true);
        Function_Add("d3d_model_cylinder", F_D3DModelCylinder, 11, true);
        Function_Add("d3d_model_cone", F_D3DModelCone, 11, true);
        Function_Add("d3d_model_ellipsoid", F_D3DModelEllipsoid, 10, true);
        Function_Add("d3d_model_wall", F_D3DModelWall, 9, true);
        Function_Add("d3d_model_floor", F_D3DModelFloor, 9, true);
        Function_Add("d3d_light_define_ambient", F_D3DLightSetAmbient, 1, true);
        Function_Add("d3d_light_define_direction", F_D3DLightDefineDirection, 5, true);
        Function_Add("d3d_light_define_point", F_D3DLightDefinePoint, 6, true);
        Function_Add("d3d_light_enable", F_D3DLightEnable, 2, true);
        Function_Add("d3d_set_lighting", F_D3DSetLighting, 1, true);
        Function_Add("YoYo_EnableAlphaBlend", F_YoYo_EnableAlphaBlend, 1, false);
        Function_Add("draw_enable_alphablend", F_YoYo_EnableAlphaBlend, 1, false);
    }

    Function_Add("matrix_get", F_D3DGetMatrix, 1, true);
    Function_Add("matrix_set", F_D3DSetMatrix, 2, true);
    Function_Add("matrix_build_identity", F_D3DBuildMatrixIdentity, 0, true);
    Function_Add("matrix_build", F_D3DBuildMatrix, 9, true);
    Function_Add("matrix_build_lookat", F_D3DBuildMatrixLookat, 9, true);
    Function_Add("matrix_build_projection_ortho", F_D3DBuildMatrixProjOrtho, 4, true);
    Function_Add("matrix_build_projection_perspective", F_D3DBuildMatrixProjPersp, 4, true);
    Function_Add("matrix_build_projection_perspective_fov", F_D3DBuildMatrixProjPerspFov, 4, true);
    Function_Add("matrix_multiply", F_D3DMatrixMultiply, 2, true);
    Function_Add("matrix_transform_vertex", F_D3DMatrixTransformVertex, 4, true);
    Function_Add("frustum_build", F_D3DBuildFrustum, 0, true);
    Function_Add("frustum_test_sphere", F_D3DFrustumTestSphere, 4, true);
    Function_Add("draw_texture_flush", F_YoYo_DrawTextureFlush, 0, false);
    Function_Add("draw_flush", F_YoYo_DrawFlush, 0, false);

    if (g_isZeus)
    {
        Draw_Color = 0xFFFFFFFFu;
        Function_Add("matrix_stack_push", F_D3DMatrixStackPush, 0, true);
        Function_Add("matrix_stack_pop", F_D3DMatrixStackPop, 0, true);
        Function_Add("matrix_stack_set", F_D3DMatrixStackSet, 1, true);
        Function_Add("matrix_stack_clear", F_D3DMatrixStackClear, 0, true);
        Function_Add("matrix_stack_top", F_D3DMatrixStackTop, 0, true);
        Function_Add("matrix_stack_is_empty", F_D3DMatrixStackIsEmpty, 0, true);

        Function_Add("gpu_set_blendenable", F_GPUSetBlendEnable, 1, true);
        Function_Add("gpu_set_ztestenable", F_GPUSetZTestEnable, 1, true);
        Function_Add("gpu_set_zfunc", F_GPUSetZFunc, 1, true);
        Function_Add("gpu_set_zwriteenable", F_GPUSetZWriteEnable, 1, true);
        Function_Add("gpu_set_fog", F_GPUSetFog, -1, true);
        Function_Add("gpu_set_cullmode", F_GPUSetCullmode, 1, true);
        Function_Add("gpu_set_blendmode", F_GPUSetBlendMode, 1, true);
        Function_Add("gpu_set_blendmode_ext", F_GPUSetBlendModeExt, -1, true);
        Function_Add("gpu_set_blendmode_ext_sepalpha", F_GPUSetBlendModeExtSepAlpha, -1, true);
        Function_Add("gpu_set_colorwriteenable", F_GPUSetColourWriteEnable, -1, true);
        Function_Add("gpu_set_colourwriteenable", F_GPUSetColourWriteEnable, -1, true);
        Function_Add("gpu_set_alphatestenable", F_GPUSetAlphaTestEnable, 1, true);
        Function_Add("gpu_set_alphatestref", F_GPUSetAlphaTestRef, 1, true);
        Function_Add("gpu_set_alphatestfunc", F_GPUSetAlphaTestFunc, 1, true);
        Function_Add("gpu_set_texfilter", F_GPUSetTexFilter, 1, true);
        Function_Add("gpu_set_texfilter_ext", F_GPUSetTexFilterExt, 2, true);
        Function_Add("gpu_set_texrepeat", F_GPUSetTexRepeat, 1, true);
        Function_Add("gpu_set_texrepeat_ext", F_GPUSetTexRepeatExt, 2, true);
        Function_Add("gpu_set_tex_filter", F_GPUSetTexFilter, 1, true);
        Function_Add("gpu_set_tex_filter_ext", F_GPUSetTexFilterExt, 2, true);
        Function_Add("gpu_set_tex_repeat", F_GPUSetTexRepeat, 1, true);
        Function_Add("gpu_set_tex_repeat_ext", F_GPUSetTexRepeatExt, 2, true);
        Function_Add("gpu_set_tex_mip_filter", F_GPUSetTexMipFilter, 1, true);
        Function_Add("gpu_set_tex_mip_filter_ext", F_GPUSetTexMipFilterExt, 2, true);
        Function_Add("gpu_set_tex_mip_bias", F_GPUSetTexMipBias, 1, true);
        Function_Add("gpu_set_tex_mip_bias_ext", F_GPUSetTexMipBiasExt, 2, true);
        Function_Add("gpu_set_tex_min_mip", F_GPUSetTexMinMip, 1, true);
        Function_Add("gpu_set_tex_min_mip_ext", F_GPUSetTexMinMipExt, 2, true);
        Function_Add("gpu_set_tex_max_mip", F_GPUSetTexMaxMip, 1, true);
        Function_Add("gpu_set_tex_max_mip_ext", F_GPUSetTexMaxMipExt, 2, true);
        Function_Add("gpu_set_tex_max_aniso", F_GPUSetTexMaxAniso, 1, true);
        Function_Add("gpu_set_tex_max_aniso_ext", F_GPUSetTexMaxAnisoExt, 2, true);
        Function_Add("gpu_set_tex_mip_enable", F_GPUSetTexMipEnable, 1, true);
        Function_Add("gpu_set_tex_mip_enable_ext", F_GPUSetTexMipEnableExt, 2, true);

        Function_Add("gpu_get_blendenable", F_GPUGetBlendEnable, 0, true);
        Function_Add("gpu_get_ztestenable", F_GPUGetZTestEnable, 0, true);
        Function_Add("gpu_get_zfunc", F_GPUGetZFunc, 0, true);
        Function_Add("gpu_get_zwriteenable", F_GPUGetZWriteEnable, 0, true);
        Function_Add("gpu_get_fog", F_GPUGetFog, 0, true);
        Function_Add("gpu_get_cullmode", F_GPUGetCullmode, 0, true);
        Function_Add("gpu_get_blendmode", F_GPUGetBlendMode, 0, true);
        Function_Add("gpu_get_blendmode_ext", F_GPUGetBlendModeExt, 0, true);
        Function_Add("gpu_get_blendmode_ext_sepalpha", F_GPUGetBlendModeExtSepAlpha, 0, true);
        Function_Add("gpu_get_blendmode_src", F_GPUGetBlendModeSrc, 0, true);
        Function_Add("gpu_get_blendmode_dest", F_GPUGetBlendModeDest, 0, true);
        Function_Add("gpu_get_blendmode_srcalpha", F_GPUGetBlendModeSrcAlpha, 0, true);
        Function_Add("gpu_get_blendmode_destalpha", F_GPUGetBlendModeDestAlpha, 0, true);
        Function_Add("gpu_get_colorwriteenable", F_GPUGetColourWriteEnable, 0, true);
        Function_Add("gpu_get_colourwriteenable", F_GPUGetColourWriteEnable, 0, true);
        Function_Add("gpu_get_alphatestenable", F_GPUGetAlphaTestEnable, 0, true);
        Function_Add("gpu_get_alphatestref", F_GPUGetAlphaTestRef, 0, true);
        Function_Add("gpu_get_alphatestfunc", F_GPUGetAlphaTestFunc, 0, true);
        Function_Add("gpu_get_texfilter", F_GPUGetTexFilter, 0, true);
        Function_Add("gpu_get_texfilter_ext", F_GPUGetTexFilterExt, 1, true);
        Function_Add("gpu_get_texrepeat", F_GPUGetTexRepeat, 0, true);
        Function_Add("gpu_get_texrepeat_ext", F_GPUGetTexRepeatExt, 1, true);
        Function_Add("gpu_get_tex_filter", F_GPUGetTexFilter, 0, true);
        Function_Add("gpu_get_tex_filter_ext", F_GPUGetTexFilterExt, 1, true);
        Function_Add("gpu_get_tex_repeat", F_GPUGetTexRepeat, 0, true);
        Function_Add("gpu_get_tex_repeat_ext", F_GPUGetTexRepeatExt, 1, true);
        Function_Add("gpu_get_tex_mip_filter", F_GPUGetTexMipFilter, 0, true);
        Function_Add("gpu_get_tex_mip_filter_ext", F_GPUGetTexMipFilterExt, 1, true);
        Function_Add("gpu_get_tex_mip_bias", F_GPUGetTexMipBias, 0, true);
        Function_Add("gpu_get_tex_mip_bias_ext", F_GPUGetTexMipBiasExt, 1, true);
        Function_Add("gpu_get_tex_min_mip", F_GPUGetTexMinMip, 0, true);
        Function_Add("gpu_get_tex_min_mip_ext", F_GPUGetTexMinMipExt, 1, true);
        Function_Add("gpu_get_tex_max_mip", F_GPUGetTexMaxMip, 0, true);
        Function_Add("gpu_get_tex_max_mip_ext", F_GPUGetTexMaxMipExt, 1, true);
        Function_Add("gpu_get_tex_max_aniso", F_GPUGetTexMaxAniso, 1, true);
        Function_Add("gpu_get_tex_max_aniso_ext", F_GPUGetTexMaxAnisoExt, 2, true);
        Function_Add("gpu_get_tex_mip_enable", F_GPUGetTexMipEnable, 0, true);
        Function_Add("gpu_get_tex_mip_enable_ext", F_GPUGetTexMipEnableExt, 1, true);

        Function_Add("gpu_push_state", F_GPUPushState, 0, true);
        Function_Add("gpu_pop_state", F_GPUPopState, 0, true);
        Function_Add("gpu_get_state", F_GPUGetState, 0, true);
        Function_Add("gpu_set_state", F_GPUSetState, 1, true);

        Function_Add("draw_light_define_ambient", F_D3DLightSetAmbient, 1, true);
        Function_Add("draw_light_define_direction", F_D3DLightDefineDirection, 5, true);
        Function_Add("draw_light_define_point", F_D3DLightDefinePoint, 6, true);
        Function_Add("draw_light_enable", F_D3DLightEnable, 2, true);
        Function_Add("draw_set_lighting", F_D3DSetLighting, 1, true);
        Function_Add("draw_light_get_ambient", F_D3DLightGetAmbient, 0, true);
        Function_Add("draw_light_get", F_D3DLightGet, 1, true);
        Function_Add("draw_get_lighting", F_D3DGetLighting, 0, true);

        g_matstack[0].Unit();
    }
}
