// ============================================================================
// Files/Graphics_API/Win32/MaterialsM.cpp
// Direct3D 9 render state and texture sampler state translation layer.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <d3d9.h>
#include <d3dx9.h>

#include "Platform/common.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"

// ============================================================================
// External Direct3D 9 Device Global
// ============================================================================

extern LPDIRECT3DDEVICE9 GR_D3D_Device;

// ============================================================================
// File-Scope Render State Cache & Invalid State Table
// ============================================================================

int invalid_states[] =
{
    1, 2, 3, 4, 5, 6, 10, 11, 12, 13, 17, 18, 21, 30, 31, 32, 33, 39, 41,
    43, 44, 45, 46, 49, 51, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75,
    76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93,
    94, 95, 114, 153, 164, 196, 197, -1
};

bool  g_FogState       = false;
bool  g_LightingEnable = false;
bool  g_ZEnable        = false;
eCull g_CullMode       = eCull_NoCulling;

// ============================================================================
// Direct3D 9 Enum Conversion Helpers
// ============================================================================

D3DBLEND ConvertBlend(eBlend _value)
{
    switch (_value)
    {
        case eBlend_One:            return D3DBLEND_ONE;
        case eBlend_SrcColour:      return D3DBLEND_SRCCOLOR;
        case eBlend_InvSrcColour:   return D3DBLEND_INVSRCCOLOR;
        case eBlend_SrcAlpha:       return D3DBLEND_SRCALPHA;
        case eBlend_InvSrcAlpha:    return D3DBLEND_INVSRCALPHA;
        case eBlend_DestAlpha:      return D3DBLEND_DESTALPHA;
        case eBlend_InvDestAlpha:   return D3DBLEND_INVDESTALPHA;
        case eBlend_DestColour:     return D3DBLEND_DESTCOLOR;
        case eBlend_InvDestColour:  return D3DBLEND_INVDESTCOLOR;
        case eBlend_SrcAlphaSat:    return D3DBLEND_SRCALPHASAT;
        case eBlend_BothSrcAlpha:   return D3DBLEND_BOTHSRCALPHA;
        case eBlend_BothInvSrcAlpha:return D3DBLEND_BOTHINVSRCALPHA;
        case eBlend_BlendFactor:    return D3DBLEND_BLENDFACTOR;
        case eBlend_InvBlendFactor: return D3DBLEND_INVBLENDFACTOR;
        case eBlend_SrcColour2:     return D3DBLEND_SRCCOLOR2;
        case eBlend_InvSrcColour2:  return D3DBLEND_INVSRCCOLOR2;
        case eBlend_Zero:
        default:                    return D3DBLEND_ZERO;
    }
}

DWORD ConvertCull(eCull _value)
{
    if (_value == eCull_Clockwise)
    {
        return D3DCULL_CW;
    }
    if (_value == eCull_CounterClockwise)
    {
        return D3DCULL_CCW;
    }
    return D3DCULL_NONE;
}

DWORD ConvertFillMode(eFillMode _value)
{
    if (_value == eFillMode_Point)
    {
        return D3DFILL_POINT;
    }
    if (_value == eFillMode_Wireframe)
    {
        return D3DFILL_WIREFRAME;
    }
    return D3DFILL_SOLID;
}

DWORD ConvertShadeMode(eShadeMode _value)
{
    if (_value == eShadeMode_Flat)
    {
        return D3DSHADE_FLAT;
    }
    return D3DSHADE_GOURAUD;
}

DWORD ConvertFogMode(eFog _value)
{
    switch (_value)
    {
        case eFog_NoFog:     return D3DFOG_NONE;
        case eFog_ExpFog:    return D3DFOG_EXP;
        case eFog_Exp2Fog:   return D3DFOG_EXP2;
        case eFog_LinearFog:
        default:             return D3DFOG_LINEAR;
    }
}

DWORD ConvertComparison(eCmpFunc _value)
{
    switch (_value)
    {
        case eCmpFunc_CmpNever:        return D3DCMP_NEVER;
        case eCmpFunc_CmpLess:         return D3DCMP_LESS;
        case eCmpFunc_CmpEqual:        return D3DCMP_EQUAL;
        case eCmpFunc_CmpLessEqual:    return D3DCMP_LESSEQUAL;
        case eCmpFunc_CmpGreater:      return D3DCMP_GREATER;
        case eCmpFunc_CmpNotEqual:     return D3DCMP_NOTEQUAL;
        case eCmpFunc_CmpGreaterEqual: return D3DCMP_GREATEREQUAL;
        case eCmpFunc_CmpAlways:
        default:                       return D3DCMP_ALWAYS;
    }
}

DWORD ConvertColourWriteEnableFlags(uint32 _value)
{
    return (DWORD)(_value & 0x0Fu);
}

DWORD ConvertStencilOp(eStencilOp _value)
{
    switch (_value)
    {
        case eStencilOp_Zero:    return D3DSTENCILOP_ZERO;
        case eStencilOp_Replace: return D3DSTENCILOP_REPLACE;
        case eStencilOp_Incrsat: return D3DSTENCILOP_INCRSAT;
        case eStencilOp_Decrsat: return D3DSTENCILOP_DECRSAT;
        case eStencilOp_Invert:  return D3DSTENCILOP_INVERT;
        case eStencilOp_Incr:    return D3DSTENCILOP_INCR;
        case eStencilOp_Decr:    return D3DSTENCILOP_DECR;
        case eStencilOp_Keep:
        default:                 return D3DSTENCILOP_KEEP;
    }
}

D3DTEXTUREADDRESS ConvertTextureWrap(eTextureWrap _wrapping)
{
    if (_wrapping == eTextureWrap_Wrap)
    {
        return D3DTADDRESS_WRAP;
    }
    return D3DTADDRESS_CLAMP;
}

D3DTEXTUREFILTERTYPE ConvertFilter(eFilter _filter)
{
    if (_filter == eFilter_LinearFiltering)
    {
        return D3DTEXF_LINEAR;
    }
    return D3DTEXF_POINT;
}

// ============================================================================
// Graphics Render & Sampler State Methods
// ============================================================================

void Graphics::PushRenderStates()
{
}

void Graphics::PopRenderStates()
{
}

void Graphics::SetRenderStateEx(int _state, uint32 _value)
{
    if ((unsigned int)_state <= 210u)
    {
        GR_D3D_Device->SetRenderState((D3DRENDERSTATETYPE)_state, (DWORD)_value);
    }
}

void Graphics::SetSamplerStateEx(int _index, int _state, uint32 _value)
{
    if (((unsigned int)_index <= 7u) && ((unsigned int)_state <= 16u))
    {
        GR_D3D_Device->SetSamplerState((DWORD)_index, (D3DSAMPLERSTATETYPE)_state, (DWORD)_value);
    }
}

void Graphics::SetRenderState(eRenderState _state, uint32 _value)
{
    switch (_state)
    {
        case eRenderState_ZEnable:
            g_ZEnable = (_value != 0);
            GR_D3D_Device->SetRenderState(D3DRS_ZENABLE, (DWORD)_value);
            break;

        case eRenderState_FillMode:
            GR_D3D_Device->SetRenderState(D3DRS_FILLMODE, ConvertFillMode((eFillMode)_value));
            break;

        case eRenderState_ShadeMode:
            GR_D3D_Device->SetRenderState(D3DRS_SHADEMODE, ConvertShadeMode((eShadeMode)_value));
            break;

        case eRenderState_ZWriteEnable:
            GR_D3D_Device->SetRenderState(D3DRS_ZWRITEENABLE, (DWORD)_value);
            break;

        case eRenderState_AlphaTestEnable:
            GR_D3D_Device->SetRenderState(D3DRS_ALPHATESTENABLE, (DWORD)_value);
            break;

        case eRenderState_SrcBlend:
            GR_D3D_Device->SetRenderState(D3DRS_SRCBLEND, (DWORD)ConvertBlend((eBlend)_value));
            break;

        case eRenderState_DestBlend:
            GR_D3D_Device->SetRenderState(D3DRS_DESTBLEND, (DWORD)ConvertBlend((eBlend)_value));
            break;

        case eRenderState_CullMode:
            g_CullMode = (eCull)_value;
            GR_D3D_Device->SetRenderState(D3DRS_CULLMODE, ConvertCull((eCull)_value));
            break;

        case eRenderState_ZFunc:
            GR_D3D_Device->SetRenderState(D3DRS_ZFUNC, ConvertComparison((eCmpFunc)_value));
            break;

        case eRenderState_AlphaRef:
            GR_D3D_Device->SetRenderState(D3DRS_ALPHAREF, (DWORD)_value);
            break;

        case eRenderState_AlphaFunc:
            GR_D3D_Device->SetRenderState(D3DRS_ALPHAFUNC, ConvertComparison((eCmpFunc)_value));
            break;

        case eRenderState_AlphaBlendEnable:
            GR_D3D_Device->SetRenderState(D3DRS_ALPHABLENDENABLE, (DWORD)_value);
            break;

        case eRenderState_FogEnable:
            g_FogState = (_value != 0);
            GR_D3D_Device->SetRenderState(D3DRS_FOGENABLE, (DWORD)_value);
            break;

        case eRenderState_FogColour:
            GR_D3D_Device->SetRenderState(D3DRS_FOGCOLOR, (DWORD)_value);
            break;

        case eRenderState_FogTableMode:
            GR_D3D_Device->SetRenderState(D3DRS_FOGTABLEMODE, ConvertFogMode((eFog)_value));
            break;

        case eRenderState_FogStart:
            GR_D3D_Device->SetRenderState(D3DRS_FOGSTART, (DWORD)_value);
            break;

        case eRenderState_FogEnd:
            GR_D3D_Device->SetRenderState(D3DRS_FOGEND, (DWORD)_value);
            break;

        case eRenderState_RangeFogEnable:
            GR_D3D_Device->SetRenderState(D3DRS_RANGEFOGENABLE, (DWORD)_value);
            break;

        case eRenderState_Lighting:
            g_LightingEnable = (_value != 0);
            GR_D3D_Device->SetRenderState(D3DRS_LIGHTING, (DWORD)_value);
            break;

        case eRenderState_FogVertexMode:
            GR_D3D_Device->SetRenderState(D3DRS_FOGVERTEXMODE, ConvertFogMode((eFog)_value));
            break;

        case eRenderState_ColourWriteEnable:
            GR_D3D_Device->SetRenderState(D3DRS_COLORWRITEENABLE, ConvertColourWriteEnableFlags(_value));
            break;

        case eRenderState_StencilEnable:
            GR_D3D_Device->SetRenderState(D3DRS_STENCILENABLE, (DWORD)_value);
            break;

        case eRenderState_StencilFail:
            GR_D3D_Device->SetRenderState(D3DRS_STENCILFAIL, ConvertStencilOp((eStencilOp)_value));
            break;

        case eRenderState_StencilZFail:
            GR_D3D_Device->SetRenderState(D3DRS_STENCILZFAIL, ConvertStencilOp((eStencilOp)_value));
            break;

        case eRenderState_StencilPass:
            GR_D3D_Device->SetRenderState(D3DRS_STENCILPASS, ConvertStencilOp((eStencilOp)_value));
            break;

        case eRenderState_StencilFunc:
            GR_D3D_Device->SetRenderState(D3DRS_STENCILFUNC, ConvertComparison((eCmpFunc)_value));
            break;

        case eRenderState_StencilRef:
            GR_D3D_Device->SetRenderState(D3DRS_STENCILREF, (DWORD)_value);
            break;

        case eRenderState_StencilMask:
            GR_D3D_Device->SetRenderState(D3DRS_STENCILMASK, (DWORD)_value);
            break;

        case eRenderState_StencilWriteMask:
            GR_D3D_Device->SetRenderState(D3DRS_STENCILWRITEMASK, (DWORD)_value);
            break;

        default:
            break;
    }
}

void Graphics::ResetBlends()
{
    GR_D3D_Device->SetRenderState(D3DRS_NORMALIZENORMALS, TRUE);
}

void Graphics::SetSamplerState(int _index, eSamplerState _state, uint32 _value)
{
    switch (_state)
    {
        case eSamplerState_MagFilter:
            Graphics::SetSamplerStateEx(_index, D3DSAMP_MAGFILTER, (uint32)ConvertFilter((eFilter)_value));
            break;

        case eSamplerState_MinFilter:
            Graphics::SetSamplerStateEx(_index, D3DSAMP_MINFILTER, (uint32)ConvertFilter((eFilter)_value));
            break;

        case eSamplerState_AddressU:
            Graphics::SetSamplerStateEx(_index, D3DSAMP_ADDRESSU, (uint32)ConvertTextureWrap((eTextureWrap)_value));
            break;

        case eSamplerState_AddressV:
            Graphics::SetSamplerStateEx(_index, D3DSAMP_ADDRESSV, (uint32)ConvertTextureWrap((eTextureWrap)_value));
            break;

        default:
            break;
    }
}
