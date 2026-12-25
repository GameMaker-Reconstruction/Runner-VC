// ============================================================================
// Files/Graphics/Graphics_D3D.cpp
// Implements RenderStateManager (lazy GPU state diffing and 32-level stack),
// high-level GR_D3D_* render/sampler/fog/blend/viewport/frame controls,
// transformed room extent culling bounds, blank white texture management,
// and framebuffer screenshot / pixel readback routines.
// ============================================================================

#include <math.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Platform/IBitmap.h"
#include "Files/Graphics/Graphics_3D.h"
#include "Files/Graphics/Graphics_D3D.h"


#include "Files/Graphics_API/Graphics.h"


#include "Files/Graphics/Graphics_Texture.h"


#include "Files/Debug/Profiler.h"


#include "Files/Debug/Debug_Profile.h"


// External cross-module functions and globals
extern "C" int64 Timing_Time();

extern uint32 GR_Color_To_D3DColor(TColor _col, unsigned int _alpha);
extern int    Graphics_DisplayWidth();
extern int    Graphics_DisplayHeight();
extern int    DisplayColorDepth();
extern void   ShowMessage(const char* _msg);
extern void   GR_Surface_FreeAll();
extern void   InvalidateFrozenVBs();
extern void   FreeAllVertexData();

extern bool   g_GraphicsInitialised;
extern bool   g_InterpolatePixels;
extern bool   g_isZeus;
extern int    g_DeviceWidth;
extern int    g_DeviceHeight;
extern YYRECT g_roomExtents;
extern YYRECT g_transRoomExtents;
extern bool   g_transRoomExtentsDirty;

// ============================================================================
// File-Scope Globals (Files/Graphics/Graphics_D3D.cpp:54-1119)
// ============================================================================

bool   set_texlinear[8]  = { true, true, true, true, true, true, true, true };
bool   set_texrepeat[8]  = { false, false, false, false, false, false, false, false };
bool   set_perspective   = true;
bool   set_zbuffer       = true;

bool   set_fog           = false;
uint32 set_fog_color     = 0;
float  set_fog_near      = 0.0f;
float  set_fog_far       = 1.0f;

int    g_RenderTargetActive = 1;

int    g_ViewPortX       = -1;
int    g_ViewPortY       = -1;
int    g_ViewPortW       = -1;
int    g_ViewPortH       = -1;

float  g_ViewAreaX       = -1.0f;
float  g_ViewAreaY       = -1.0f;
float  g_ViewAreaW       = -1.0f;
float  g_ViewAreaH       = -1.0f;
float  g_ViewAreaA       = -1.0f;

int    region_width      = 640;
int    region_height     = 480;

RenderStateManager g_States;

int       g_SolidWhiteTexture    = -1;
RTexture* g_SolidWhiteTexturePtr = NULL;

// ============================================================================
// Helper to reinterpret float bits as uint32 without strict-aliasing UB
// ============================================================================
static inline uint32 _FloatToU32(float f)
{
    uint32 u = 0;
    memcpy(&u, &f, sizeof(u));
    return u;
}

// ============================================================================
// RenderStateManager implementation (0x0075e0e0 .. 0x0075e855)
// ============================================================================

RenderStateManager::RenderStateManager()
{
    Reset();
}

void RenderStateManager::Reset()
{
    set_zbuffer = true;
    for (int s = 0; s < 8; ++s)
    {
        set_texlinear[s] = true;
        set_texrepeat[s] = false;
    }
    set_perspective = true;
    set_fog         = false;
    set_fog_color   = 0;
    set_fog_near    = 0.0f;
    set_fog_far     = 1.0f;

    m_ChangeFlags        = ~0ULL;
    m_ChangeSamplerFlags = ~0ULL;

    m_Current.m_RenderStates[eRenderState_ZEnable]                  = 0;
    m_Current.m_RenderStates[eRenderState_FillMode]                 = eFillMode_Solid;
    m_Current.m_RenderStates[eRenderState_ShadeMode]                = eShadeMode_Gouraud;
    m_Current.m_RenderStates[eRenderState_ZWriteEnable]             = 1;
    m_Current.m_RenderStates[eRenderState_AlphaTestEnable]          = 0;
    m_Current.m_RenderStates[eRenderState_SrcBlend]                 = eBlend_SrcAlpha;
    m_Current.m_RenderStates[eRenderState_DestBlend]                = eBlend_InvSrcAlpha;
    m_Current.m_RenderStates[eRenderState_CullMode]                 = 0;
    m_Current.m_RenderStates[eRenderState_ZFunc]                    = eCmpFunc_CmpLessEqual;
    m_Current.m_RenderStates[eRenderState_AlphaRef]                 = 0;
    m_Current.m_RenderStates[eRenderState_AlphaFunc]                = eCmpFunc_CmpGreater;
    m_Current.m_RenderStates[eRenderState_AlphaBlendEnable]         = 1;
    m_Current.m_RenderStates[eRenderState_FogEnable]                = 0;
    m_Current.m_RenderStates[eRenderState_SpecularEnable]           = 0;
    m_Current.m_RenderStates[eRenderState_FogColour]                = 0;
    m_Current.m_RenderStates[eRenderState_FogTableMode]             = 1;
    m_Current.m_RenderStates[eRenderState_FogStart]                 = _FloatToU32(0.0f);
    m_Current.m_RenderStates[eRenderState_FogEnd]                   = _FloatToU32(1.0f);
    m_Current.m_RenderStates[eRenderState_FogDensity]               = 0;
    m_Current.m_RenderStates[eRenderState_RangeFogEnable]           = 0;
    m_Current.m_RenderStates[eRenderState_Lighting]                 = 0;
    m_Current.m_RenderStates[eRenderState_Ambient]                  = 0;
    m_Current.m_RenderStates[eRenderState_FogVertexMode]            = 3;
    m_Current.m_RenderStates[eRenderState_ColourWriteEnable]        = 15;
    m_Current.m_RenderStates[eRenderState_StencilEnable]            = 0;
    m_Current.m_RenderStates[eRenderState_StencilFail]              = eStencilOp_Keep;
    m_Current.m_RenderStates[eRenderState_StencilZFail]             = eStencilOp_Keep;
    m_Current.m_RenderStates[eRenderState_StencilPass]              = eStencilOp_Keep;
    m_Current.m_RenderStates[eRenderState_StencilFunc]              = eCmpFunc_CmpAlways;
    m_Current.m_RenderStates[eRenderState_StencilRef]               = 0;
    m_Current.m_RenderStates[eRenderState_StencilMask]              = 0xFFFFFFFFu;
    m_Current.m_RenderStates[eRenderState_StencilWriteMask]         = 0xFFFFFFFFu;
    m_Current.m_RenderStates[eRenderState_SeparateAlphaBlendEnable] = 0;
    m_Current.m_RenderStates[eRenderState_SrcBlendAlpha]            = eBlend_SrcAlpha;
    m_Current.m_RenderStates[eRenderState_DestBlendAlpha]           = eBlend_InvSrcAlpha;

    for (int i = 0; i < eRenderState_MAX; ++i)
    {
        m_Next.m_RenderStates[i] = m_Current.m_RenderStates[i];
    }

    for (int stage = 0; stage < 8; ++stage)
    {
        int base = stage * eSamplerState_MAX;
        m_Current.m_SamplerStates[base + eSamplerState_MagFilter] = 1;
        m_Current.m_SamplerStates[base + eSamplerState_MinFilter] = 1;
        m_Current.m_SamplerStates[base + eSamplerState_AddressU]  = 0;
        m_Current.m_SamplerStates[base + eSamplerState_AddressV]  = 0;
        m_Current.m_SamplerStates[base + eSamplerState_MipFilter] = 1;
        m_Current.m_SamplerStates[base + eSamplerState_MinMip]    = 0;
        m_Current.m_SamplerStates[base + eSamplerState_MaxMip]    = _FloatToU32(16.0f);
        m_Current.m_SamplerStates[base + eSamplerState_MipBias]   = 0;
        m_Current.m_SamplerStates[base + eSamplerState_MaxAniso]  = 16;
        m_Current.m_SamplerStates[base + eSamplerState_MipEnable] = (uint32)eMipEnable_OnlyMarked;
    }

    for (int j = 0; j < 8 * eSamplerState_MAX; ++j)
    {
        m_Next.m_SamplerStates[j] = m_Current.m_SamplerStates[j];
    }

    m_AnyChangeFlags = m_ChangeFlags | m_ChangeSamplerFlags;
    m_StackTop       = 0;
}

void RenderStateManager::SetRenderState(eRenderState _state, uint32 _value)
{
    if (m_Next.m_RenderStates[_state] != _value)
    {
        uint64 bit = 1ULL << ((unsigned int)_state & 63u);
        if (m_Current.m_RenderStates[_state] == _value)
        {
            m_ChangeFlags &= ~bit;
        }
        else
        {
            m_ChangeFlags |= bit;
        }
        m_Next.m_RenderStates[_state] = _value;
        m_AnyChangeFlags = m_ChangeFlags | m_ChangeSamplerFlags;
    }
}

void RenderStateManager::SetSamplerState(int _stage, eSamplerState _state, uint32 _value)
{
    int idx = _stage * eSamplerState_MAX + (int)_state;
    if (m_Next.m_SamplerStates[idx] != _value)
    {
        uint64 bit = 1ULL << ((unsigned int)idx & 63u);
        if (m_Current.m_SamplerStates[idx] == _value)
        {
            m_ChangeSamplerFlags &= ~bit;
        }
        else
        {
            m_ChangeSamplerFlags |= bit;
        }
        m_Next.m_SamplerStates[idx] = _value;
        m_AnyChangeFlags = m_ChangeFlags | m_ChangeSamplerFlags;
    }
}

uint32 RenderStateManager::GetRenderState(eRenderState _state)
{
    if ((unsigned int)_state < (unsigned int)eRenderState_MAX)
    {
        return m_Next.m_RenderStates[_state];
    }
    return 0;
}

uint32 RenderStateManager::GetSamplerState(int _stage, eSamplerState _state)
{
    if ((unsigned int)_stage < 8u && (unsigned int)_state < (unsigned int)eSamplerState_MAX)
    {
        return m_Next.m_SamplerStates[_stage * eSamplerState_MAX + (int)_state];
    }
    return 0;
}

void RenderStateManager::SaveStates()
{
    memcpy(&m_Stack[m_StackTop].m_RenderStates,  &m_Next.m_RenderStates,  sizeof(m_Next.m_RenderStates));
    memcpy(&m_Stack[m_StackTop].m_SamplerStates, &m_Next.m_SamplerStates, sizeof(m_Next.m_SamplerStates));

    if (m_StackTop >= 32)
    {
        dbg_csol.Output("GPU state stack has run out of space\n");
    }
    else
    {
        ++m_StackTop;
    }
}

void RenderStateManager::RestoreStates()
{
    if (m_StackTop <= 0)
    {
        dbg_csol.Output("Attempting to drop below bottom of GPU state stack\n");
    }
    else
    {
        --m_StackTop;
    }

    for (int i = 0; i < eRenderState_MAX; ++i)
    {
        SetRenderState((eRenderState)i, m_Stack[m_StackTop].m_RenderStates[i]);
    }

    for (int stage = 0; stage < 8; ++stage)
    {
        for (int state = 0; state < eSamplerState_MAX; ++state)
        {
            SetSamplerState(stage, (eSamplerState)state, m_Stack[m_StackTop].m_SamplerStates[stage * eSamplerState_MAX + state]);
        }
    }
}

void RenderStateManager::Flush()
{
    if (m_ChangeFlags != 0)
    {
        for (int i = 0; i < eRenderState_MAX; ++i)
        {
            uint64 bit = 1ULL << ((unsigned int)i & 63u);
            if ((m_ChangeFlags & bit) != 0)
            {
                Graphics::SetRenderState((eRenderState)i, m_Next.m_RenderStates[i]);
                m_Current.m_RenderStates[i] = m_Next.m_RenderStates[i];
            }
        }
        m_ChangeFlags = 0;
    }

    if (m_ChangeSamplerFlags != 0)
    {
        for (int j = 0; j < 8 * eSamplerState_MAX; ++j)
        {
            uint64 bit = 1ULL << ((unsigned int)j & 63u);
            if ((m_ChangeSamplerFlags & bit) != 0)
            {
                Graphics::SetSamplerState(j / eSamplerState_MAX, (eSamplerState)(j % eSamplerState_MAX), m_Next.m_SamplerStates[j]);
                m_Current.m_SamplerStates[j] = m_Next.m_SamplerStates[j];
            }
        }
        m_ChangeSamplerFlags = 0;
    }

    m_AnyChangeFlags = 0;
}

void RenderStateManager::Force()
{
    m_ChangeFlags        = ~0ULL;
    m_ChangeSamplerFlags |= 0x3FFULL;
    m_AnyChangeFlags     = ~0ULL;
    Flush();
}

int RenderStateManager::WriteStatesToBuffer(Buffer_Standard* _pBuffer)
{
    _pBuffer->Write(&m_Next.m_RenderStates[1], sizeof(uint32), eRenderState_MAX - 1);
    return eRenderState_MAX - 1;
}

// ============================================================================
// High-Level GR_D3D_* State Setters & Getters (0x0075e860 .. 0x007602a8)
// ============================================================================

void GR_D3D_Set_Perspective(bool pers)
{
    set_perspective = pers;
}

void GR_D3D_Set_Blend_Ext(int sblend, int dblend)
{
    g_States.SetRenderState(eRenderState_SrcBlend,       (uint32)sblend);
    g_States.SetRenderState(eRenderState_DestBlend,      (uint32)dblend);
    g_States.SetRenderState(eRenderState_SrcBlendAlpha,  (uint32)sblend);
    g_States.SetRenderState(eRenderState_DestBlendAlpha, (uint32)dblend);
}

void GR_D3D_Set_Blend(int blend)
{
    switch (blend)
    {
    case 1: // bm_add
        GR_D3D_Set_Blend_Ext(eBlend_SrcAlpha, eBlend_One);
        break;
    case 2: // bm_max
        GR_D3D_Set_Blend_Ext(eBlend_SrcAlpha, eBlend_InvSrcColour);
        break;
    case 3: // bm_subtract
        GR_D3D_Set_Blend_Ext(eBlend_Zero, eBlend_InvSrcColour);
        break;
    default: // bm_normal
        GR_D3D_Set_Blend_Ext(eBlend_SrcAlpha, eBlend_InvSrcAlpha);
        break;
    }
}

void GR_D3D_Set_Colour_Write_Enable(bool _red, bool _green, bool _blue, bool _alpha)
{
    uint32 mask = (_red ? 1u : 0u) | (_green ? 2u : 0u) | (_blue ? 4u : 0u) | (_alpha ? 8u : 0u);
    g_States.SetRenderState(eRenderState_ColourWriteEnable, mask);
}

void GR_D3D_Set_Culling(bool cull)
{
    g_States.SetRenderState(eRenderState_CullMode, cull ? 2u : 0u);
}

void SetZBuffer(bool zbuf)
{
    set_zbuffer = zbuf;
    g_States.SetRenderState(eRenderState_ZEnable, (GR_3DMode && zbuf) ? 1u : 0u);
}

void GR_D3D_Set_Lighting(bool _lit)
{
    g_States.SetRenderState(eRenderState_Lighting, _lit ? 1u : 0u);
}

void GR_D3D_Set_Shading(bool smooth)
{
    g_States.SetRenderState(eRenderState_ShadeMode, smooth ? (uint32)eShadeMode_Gouraud : (uint32)eShadeMode_Flat);
}

void _SetFogDistances()
{
    g_States.SetRenderState(eRenderState_FogStart, _FloatToU32(set_fog_near));
    g_States.SetRenderState(eRenderState_FogEnd,   _FloatToU32(set_fog_far));
}

void GR_D3D_Set_Fog(bool _fog, TColor _col, short _fnear, short _ffar)
{
    set_fog       = _fog;
    set_fog_color = GR_Color_To_D3DColor(_col, 255u);
    set_fog_near  = (float)_fnear;
    set_fog_far   = (float)_ffar;

    int fogType = Graphics::FogType();
    if (set_fog)
    {
        g_States.SetRenderState(eRenderState_FogEnable, 1u);
        if (fogType == eFogType_TableFog)
        {
            g_States.SetRenderState(eRenderState_FogTableMode, 3u);
        }
        else if (fogType == eFogType_VertexFog)
        {
            g_States.SetRenderState(eRenderState_FogVertexMode, 3u);
            g_States.SetRenderState(eRenderState_RangeFogEnable, 1u);
        }
        else
        {
            GR_D3D_Set_Fog(false, _col, _fnear, _ffar);
            return;
        }

        g_States.SetRenderState(eRenderState_FogColour, set_fog_color);
        _SetFogDistances();
    }
    else
    {
        g_States.SetRenderState(eRenderState_FogEnable, 0u);
    }
}

void GR_D3D_Set_Z_Write_Enable(bool _on_off)
{
    g_States.SetRenderState(eRenderState_ZWriteEnable, _on_off ? 1u : 0u);
}

void GR_D3D_Set_Alpha_Test_Enable(bool _enable)
{
    if (g_GraphicsInitialised)
    {
        g_States.SetRenderState(eRenderState_AlphaTestEnable, _enable ? 1u : 0u);
    }
}

bool GR_D3D_Get_Alpha_Test_Enable()
{
    return g_States.GetRenderState(eRenderState_AlphaTestEnable) != 0;
}

void GR_D3D_Set_Alpha_Test_Ref(uint32 _ref)
{
    g_States.SetRenderState(eRenderState_AlphaRef, _ref);
}

uint32 GR_D3D_Get_Alpha_Test_Ref()
{
    return g_States.GetRenderState(eRenderState_AlphaRef);
}

void GR_D3D_Set_Alpha_Test_Func(uint32 _func)
{
    g_States.SetRenderState(eRenderState_AlphaFunc, _func);
}

uint32 GR_D3D_Get_Alpha_Test_Func()
{
    return g_States.GetRenderState(eRenderState_AlphaFunc);
}

void GR_D3D_Set_Texture_Interpolation(bool _linear)
{
    uint32 filter = _linear ? 1u : 0u;
    for (int stage = 0; stage < 8; ++stage)
    {
        set_texlinear[stage] = _linear;
        g_States.SetSamplerState(stage, eSamplerState_MagFilter, filter);
        g_States.SetSamplerState(stage, eSamplerState_MinFilter, filter);
    }
}

void GR_D3D_Set_Texture_Interpolation_Ext(int _stage, bool _linear)
{
    if ((unsigned int)_stage < 8u)
    {
        uint32 filter = _linear ? 1u : 0u;
        set_texlinear[_stage] = _linear;
        g_States.SetSamplerState(_stage, eSamplerState_MagFilter, filter);
        g_States.SetSamplerState(_stage, eSamplerState_MinFilter, filter);
    }
}

void GR_D3D_Set_Texture_Repeat(bool rep)
{
    uint32 mode = rep ? 0u : 1u;
    for (int stage = 0; stage < 8; ++stage)
    {
        set_texrepeat[stage] = rep;
        g_States.SetSamplerState(stage, eSamplerState_AddressU, mode);
        g_States.SetSamplerState(stage, eSamplerState_AddressV, mode);
    }
}

void GR_D3D_Set_Texture_Repeat_Ext(int _stage, bool rep)
{
    if ((unsigned int)_stage < 8u)
    {
        uint32 mode = rep ? 0u : 1u;
        set_texrepeat[_stage] = rep;
        g_States.SetSamplerState(_stage, eSamplerState_AddressU, mode);
        g_States.SetSamplerState(_stage, eSamplerState_AddressV, mode);
    }
}

void GR_D3D_Set_Texture_Blending(bool _blend)
{
    Graphics::Flush();
    Graphics::SetTextureBlending(_blend);
}

bool GR_D3D_Get_Texture_Repeat()
{
    return set_texrepeat[0];
}

bool GR_D3D_Get_Texture_Interpolation()
{
    return set_texlinear[0];
}

bool GR_D3D_Get_Texture_Repeat_Ext(int _stage)
{
    if ((unsigned int)_stage < 8u)
    {
        return set_texrepeat[_stage];
    }
    return false;
}

bool GR_D3D_Get_Texture_Interpolation_Ext(int _stage)
{
    if ((unsigned int)_stage < 8u)
    {
        return set_texlinear[_stage];
    }
    return true;
}

// ============================================================================
// Initialization, Blank Texture, Reset, Shutdown (0x007602b0 .. 0x00760f98)
// ============================================================================

void GR_D3D_Settings_Init()
{
    if (!g_GraphicsInitialised)
    {
        return;
    }

    g_DefaultTextureStage = 0;
    Graphics::ResetBlends();
    g_States.SetRenderState(eRenderState_AlphaBlendEnable, 1u);
    g_States.SetRenderState(eRenderState_ZEnable, (GR_3DMode && set_zbuffer) ? 1u : 0u);
    GR_D3D_Set_Fog(set_fog, set_fog_color, (short)set_fog_near, (short)set_fog_far);
    Graphics::SetTexture(g_DefaultTextureStage, NULL);
    GR_D3D_Set_Texture_Interpolation(g_InterpolatePixels);
    GR_D3D_Set_Texture_Blending(true);
    GR_D3D_Set_Texture_Repeat(set_texrepeat[0]);
    g_States.Force();
}

void _CreateBlankTexture()
{
    if (g_SolidWhiteTexture == -1)
    {
        uint32 whitePixel = 0xFFFFFFFFu;
        g_SolidWhiteTexture = GR_Texture_Create_And_Fill(1, 1, (unsigned char*)&whitePixel, sizeof(whitePixel));
        if (GR_Texture_Exists(g_SolidWhiteTexture))
        {
            g_SolidWhiteTexturePtr = tex_textures.arr[g_SolidWhiteTexture];
        }
    }
}

void _DestroyBlankTexture()
{
    if (g_SolidWhiteTexture != -1)
    {
        GR_Texture_Free(g_SolidWhiteTexture);
        g_SolidWhiteTexture    = -1;
        g_SolidWhiteTexturePtr = NULL;
    }
}

bool GR_D3D_Init(void* _winhandle, int _width, int _height, int _screen_flags)
{
    int dispW = Graphics_DisplayWidth();
    region_width = (_width < dispW) ? _width : dispW;

    int dispH = Graphics_DisplayHeight();
    region_height = (_height < dispH) ? _height : dispH;

    int bpp = DisplayColorDepth();
    if (bpp != 16 && bpp != 32)
    {
        ShowMessage("This program requires 16-bit (High Color) or 32-bit (Full Color) mode. Please change this in your display properties and run again.");
        return false;
    }

    bool ok = Graphics::OpenWindow(_winhandle, region_width, region_height, _screen_flags);

    yyMatrix identity;
    identity.Unit();
    Graphics::SetMatrix(eM_World, identity.m);

    GR_Texture_Init();
    g_States.Reset();
    GR_D3D_Settings_Init();
    Graphics::Clear(0, 1.0f, 0, (eClearFlags)(eClearFlags_ClearColour | eClearFlags_ClearZBuffer | eClearFlags_ClearStencil));

    GR_D3D_Set_View_Port(0, 0, g_DeviceWidth, g_DeviceHeight);
    GR_D3D_Set_View_Area(0.0f, 0.0f, (float)g_DeviceWidth, (float)g_DeviceHeight, 0.0f);

    Graphics::Init();
    _CreateBlankTexture();

    return ok;
}

void GR_D3D_PartialReset()
{
    Graphics::UpdateWindowSize();
}

bool GR_D3D_Reset()
{
    GR_Surface_FreeAll();
    if (Graphics::GraphicsReset())
    {
        Graphics::Clear(0, 1.0f, 0, (eClearFlags)(eClearFlags_ClearColour | eClearFlags_ClearZBuffer | eClearFlags_ClearStencil));
        if (g_isZeus)
        {
            g_States.Force();
        }
        else
        {
            GR_D3D_Settings_Init();
        }
        return true;
    }
    return false;
}

void GR_D3D_End()
{
    _DestroyBlankTexture();
    GR_Surface_FreeAll();
    InvalidateFrozenVBs();
    FreeAllVertexData();
    Graphics::Quit();
}

void GR_D3D_Set_Region(int width, int height)
{
    int dispW = Graphics_DisplayWidth();
    int w = (width <= dispW) ? width : dispW;

    int dispH = Graphics_DisplayHeight();
    int h = (height <= dispH) ? height : dispH;

    if (w != region_width || h != region_height)
    {
        region_width  = w;
        region_height = h;
        GR_D3D_Set_View_Port(0, 0, w, h);
        GR_D3D_Set_View_Area(0.0f, 0.0f, (float)region_width, (float)region_height, 0.0f);
    }
}

void GR_D3D_Get_Region(int& width, int& height)
{
    width  = region_width;
    height = region_height;
}

void GR_D3D_Set_View_Port(int _x, int _y, int _w, int _h)
{
    if (g_GraphicsInitialised)
    {
        Graphics::Flush();
        g_ViewPortX = _x;
        g_ViewPortY = _y;
        g_ViewPortW = _w;
        g_ViewPortH = _h;
        Graphics::SetViewPort(_x, _y, _w, _h);
    }
}

// ============================================================================
// Room Extent Culling Bounds & View Area Setup (0x007607f0 .. 0x007612d2)
// ============================================================================

void DirtyRoomExtents()
{
    g_transRoomExtentsDirty = true;
}

void UpdateTransRoomExtents()
{
    if (!g_transRoomExtentsDirty)
    {
        return;
    }

    yyMatrix invWorld;
    Graphics::GetMatrix(eM_World, invWorld.m);
    invWorld.Invert();

    float l = (float)g_roomExtents.left;
    float t = (float)g_roomExtents.top;
    float r = (float)g_roomExtents.right;
    float b = (float)g_roomExtents.bottom;

    int x0 = (int)((l * invWorld.m[0]) + (t * invWorld.m[4]) + invWorld.m[12]);
    int y0 = (int)((l * invWorld.m[1]) + (t * invWorld.m[5]) + invWorld.m[13]);

    int x1 = (int)((r * invWorld.m[0]) + (t * invWorld.m[4]) + invWorld.m[12]);
    int y1 = (int)((r * invWorld.m[1]) + (t * invWorld.m[5]) + invWorld.m[13]);

    int x2 = (int)((r * invWorld.m[0]) + (b * invWorld.m[4]) + invWorld.m[12]);
    int y2 = (int)((r * invWorld.m[1]) + (b * invWorld.m[5]) + invWorld.m[13]);

    int x3 = (int)((l * invWorld.m[0]) + (b * invWorld.m[4]) + invWorld.m[12]);
    int y3 = (int)((l * invWorld.m[1]) + (b * invWorld.m[5]) + invWorld.m[13]);

    int minX = (x0 <= x1) ? x0 : x1;
    int maxX = (x0 >= x1) ? x0 : x1;
    int minY = (y0 <= y1) ? y0 : y1;
    int maxY = (y0 >= y1) ? y0 : y1;

    if (x2 < minX) minX = x2;
    if (x2 > maxX) maxX = x2;
    if (y2 < minY) minY = y2;
    if (y2 > maxY) maxY = y2;

    if (x3 < minX) minX = x3;
    if (x3 > maxX) maxX = x3;
    if (y3 < minY) minY = y3;
    if (y3 > maxY) maxY = y3;

    g_transRoomExtents.left   = minX;
    g_transRoomExtents.top    = minY;
    g_transRoomExtents.right  = maxX;
    g_transRoomExtents.bottom = maxY;
    g_transRoomExtentsDirty   = false;
}

void SetViewExtents(float xview, float yview, float wview, float hview, float angle)
{
    if (fabsf(angle) >= 0.001f)
    {
        float s  = fabsf(sinf(angle * 0.017453292f));
        float c  = fabsf(cosf(angle * 0.017453292f));
        float rw = (s * hview) + (c * wview);
        float rh = (c * hview) + (s * wview);

        g_roomExtents.left   = (int)(((wview - rw) * 0.5f) + xview);
        g_roomExtents.right  = (int)(((wview + rw) * 0.5f) + xview);
        g_roomExtents.top    = (int)(((hview - rh) * 0.5f) + yview);
        g_roomExtents.bottom = (int)(((hview + rh) * 0.5f) + yview);
    }
    else
    {
        g_roomExtents.left   = (int)(xview - 0.999f);
        g_roomExtents.top    = (int)(yview - 0.999f);
        g_roomExtents.right  = (int)((xview + wview) + 0.999f);
        g_roomExtents.bottom = (int)((yview + hview) + 0.999f);
    }
}

void GR_D3D_Set_View_Area(float x, float y, float w, float h, float angle)
{
    yyMatrix view;
    yyMatrix proj;
    view.Unit();
    proj.Unit();

    g_ViewAreaX = x;
    g_ViewAreaY = y;
    g_ViewAreaW = w;
    g_ViewAreaH = h;
    g_ViewAreaA = angle;

    SetViewExtents(x, y, w, h, angle);

    if (GR_3DMode && set_perspective)
    {
        yyVector3 pos(x + w * 0.5f, y + h * 0.5f, -w);
        yyVector3 at(pos.x, pos.y, 0.0f);
        yyVector3 up(sinf(angle * -0.017453292f), cosf(angle * -0.017453292f), 0.0f);

        yyMatrix::LookAtLH(&view, &pos, &at, &up);
        g_ProjIsOrtho = false;
        g_ProjNear    = 1.0f;
        g_ProjFar     = 32000.0f;
        yyMatrix::PerspectiveLH(&proj, w / w, (float)g_RenderTargetActive * (h / w), 1.0f, 32000.0f);
        Graphics::SetMatrix(eM_View, view.m);
        Graphics::SetMatrix(eM_Projection, proj.m);
    }
    else
    {
        yyVector3 pos(x + w * 0.5f, y + h * 0.5f, -16000.0f);
        yyVector3 at(pos.x, pos.y, 0.0f);
        yyVector3 up(sinf(angle * -0.017453292f), cosf(angle * -0.017453292f), 0.0f);

        yyMatrix::LookAtLH(&view, &pos, &at, &up);
        g_ProjIsOrtho = true;
        g_ProjNear    = 1.0f;
        g_ProjFar     = 32000.0f;

        float orthoH = (float)g_RenderTargetActive * h;
        if (!GR_3DMode)
        {
            orthoH = -orthoH;
        }
        yyMatrix::OrthoLH(&proj, w, orthoH, 1.0f, 32000.0f);
        Graphics::SetMatrix(eM_View, view.m);
        Graphics::SetMatrix(eM_Projection, proj.m);
    }
}

// ============================================================================
// Frame Begin / Finish / Refresh (0x007612e0 .. 0x0076143b)
// ============================================================================

bool GR_D3D_Start_Frame()
{
    if (!g_GraphicsInitialised)
    {
        return false;
    }

    if (g_bProfile)
    {
        g_Profiler.Push(6, 25);
    }

    Graphics::SceneBegin();

    if (g_bProfile)
    {
        g_Profiler.Pop();
    }

    return true;
}

bool GR_D3D_Finish_Frame(bool fDoFlip)
{
    if (!g_GraphicsInitialised)
    {
        return false;
    }

    if (g_bProfile)
    {
        g_Profiler.Push(6, 26);
    }

    Graphics::SceneEnd();
    int64 t0 = Timing_Time();
#if defined(_WIN32)
    extern void DoFrameTiming();
    DoFrameTiming();
#endif
    if (fDoFlip)
    {
        Graphics::Flip();
    }
    GraphicsPerf::ms_TimingOverflow = Timing_Time() - t0;

    if (g_bProfile)
    {
        g_Profiler.Pop();
    }

    return true;
}

bool GR_D3D_Refresh()
{
    Graphics::SceneBegin();
    Graphics::SceneEnd();
    Graphics::Flip();
    return true;
}

// ============================================================================
// Screenshot & Pixel Readback (0x00761440 .. 0x00761665)
// ============================================================================

IBitmap* GR_D3D_Screenshot_Part(int x, int y, int w, int h)
{
    int capW = w;
    int capH = h;

    int extW = g_roomExtents.right  - g_roomExtents.left;
    int extH = g_roomExtents.bottom - g_roomExtents.top;

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x + w > extW) capW = extW - x;
    if (y + h > extH) capH = extH - y;

    if (capW <= 0 || capH <= 0)
    {
        return NULL;
    }

    IBitmap* pBmp = IBitmap::Create();
    pBmp->SetWidth(capW);
    pBmp->SetHeight(capH);
    pBmp->SetPixelFormat(pf32bit);

    unsigned char* pRaw = Graphics::GrabScreenRect(extW, extH, x, y, &capW, &capH);
    if (pRaw != NULL)
    {
        void* pScan  = NULL;
        int   stride = 0;
        void* pToken = pBmp->LockBits(0, &pScan, &stride);
        if (pScan != NULL && stride != 0)
        {
            unsigned char* pDst     = (unsigned char*)pScan;
            unsigned char* pSrc     = pRaw;
            size_t rowBytes = (size_t)(4 * capW);
            for (int row = 0; row < capH; ++row)
            {
                memcpy(pDst, pSrc, rowBytes);
                pDst += stride;
                pSrc += rowBytes;
            }
            pBmp->UnlockBits(pToken);
        }
    }

    MemoryManager::Free(pRaw);
    return pBmp;
}

IBitmap* GR_D3D_Screenshot_Full()
{
    return GR_D3D_Screenshot_Part(0, 0, region_width, region_height);
}

TColor GR_D3D_GetPixel(int x, int y)
{
    int w = 1;
    int h = 1;
    unsigned char* pRaw = Graphics::GrabScreenRect(region_width, region_height, x, y, &w, &h);
    TColor col = 0;
    if (pRaw != NULL)
    {
        col = *(TColor*)pRaw;
        YYFree(pRaw);
    }
    return col;
}
