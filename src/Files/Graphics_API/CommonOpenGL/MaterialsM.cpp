// ============================================================================
// Files/Graphics_API/CommonOpenGL/MaterialsM.cpp
// Translates engine render/sampler state enums to OpenGL state calls and
// caches blend, depth, cull, stencil, alpha-test, fog, and per-stage texture
// sampler parameters.
// ============================================================================

#include <string.h>

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES 1
#endif
#include <GL/gl.h>
#endif

#include "Platform/common.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"

// ============================================================================
// External Dependencies
// ============================================================================

extern int  g_RenderTargetActive;
extern void UpdateCurrentTextureSettings(int _stage);

// ============================================================================
// File-Scope Render & Sampler State Globals
// ============================================================================

int          g_SrcBlend          = 0;
int          g_DestBlend         = 0;
int          g_SrcFIX            = 0xFF;
int          g_DestFIX           = 0;
bool         g_ZEnable           = false;
bool         g_LightingEnable    = false;
bool         g_FogState          = false;
eCull        g_CullMode          = eCull_NoCulling;
unsigned int g_ColourWriteEnable = 0x0Fu;

eFilter      g_TextureFilterMag[8] = {
    eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering,
    eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering
};
eFilter      g_TextureFilterMin[8] = {
    eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering,
    eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering
};
eFilter      g_TextureFilterMip[8] = {
    eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering,
    eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering, eFilter_LinearFiltering
};
eTextureWrap g_TextureWrapModeU[8] = {
    eTextureWrap_Clamp, eTextureWrap_Clamp, eTextureWrap_Clamp, eTextureWrap_Clamp,
    eTextureWrap_Clamp, eTextureWrap_Clamp, eTextureWrap_Clamp, eTextureWrap_Clamp
};
eTextureWrap g_TextureWrapModeV[8] = {
    eTextureWrap_Clamp, eTextureWrap_Clamp, eTextureWrap_Clamp, eTextureWrap_Clamp,
    eTextureWrap_Clamp, eTextureWrap_Clamp, eTextureWrap_Clamp, eTextureWrap_Clamp
};
float        g_TextureMinMip[8]  = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
float        g_TextureMaxMip[8]  = { 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f };
float        g_TextureMipBias[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
int          g_TextureMaxAniso[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };

int          g_AlphaRef          = 0x80;
eCmpFunc     g_StencilFunc       = eCmpFunc_CmpAlways;
uint32       g_StencilRef        = 0;
uint32       g_StencilMask       = 0xFFFFFFFFu;
eStencilOp   g_StencilFail       = eStencilOp_Keep;
eStencilOp   g_StencilZFail      = eStencilOp_Keep;
eStencilOp   g_StencilPass       = eStencilOp_Keep;

bool         g_AlphaTestEnable   = false;
float        g_FogCol[4]         = { 0.0f, 0.0f, 0.0f, 0.0f };
float        g_FogStart          = 0.0f;
float        g_FogEnd            = 0.1f;

// ============================================================================
// State Enum Conversion Helpers
// ============================================================================

int ConvertBlend(eBlend _value, int* _pFixVal)
{
    *_pFixVal = -1;
    switch (_value)
    {
        case eBlend_Zero:         return GL_ZERO;
        case eBlend_One:          return GL_ONE;
        case eBlend_SrcColour:    return GL_SRC_COLOR;
        case eBlend_InvSrcColour: return GL_ONE_MINUS_SRC_COLOR;
        case eBlend_SrcAlpha:     return GL_SRC_ALPHA;
        case eBlend_InvSrcAlpha:  return GL_ONE_MINUS_SRC_ALPHA;
        case eBlend_DestAlpha:    return GL_DST_ALPHA;
        case eBlend_InvDestAlpha: return GL_ONE_MINUS_DST_ALPHA;
        case eBlend_DestColour:   return GL_DST_COLOR;
        case eBlend_InvDestColour: return GL_ONE_MINUS_DST_COLOR;
        case eBlend_SrcAlphaSat:  return GL_SRC_ALPHA_SATURATE;
        default:                  return GL_ZERO;
    }
}

int ConvertComparison(eCmpFunc _value)
{
    switch (_value)
    {
        case eCmpFunc_CmpNever:        return GL_NEVER;
        case eCmpFunc_CmpLess:         return GL_LESS;
        case eCmpFunc_CmpEqual:        return GL_EQUAL;
        case eCmpFunc_CmpLessEqual:    return GL_LEQUAL;
        case eCmpFunc_CmpGreater:      return GL_GREATER;
        case eCmpFunc_CmpNotEqual:     return GL_NOTEQUAL;
        case eCmpFunc_CmpGreaterEqual: return GL_GEQUAL;
        case eCmpFunc_CmpAlways:
        default:                       return GL_ALWAYS;
    }
}

int ConvertCull(eCull _value)
{
    if (_value == eCull_CounterClockwise)
    {
        return (g_RenderTargetActive == 1) ? GL_CW : GL_CCW;
    }
    if (_value == eCull_Clockwise)
    {
        return (g_RenderTargetActive == 1) ? GL_CCW : GL_CW;
    }
    return -1;
}

GLfloat ConvertFogMode(eFog _value)
{
    return (_value == eFog_NoFog) ? 0.0f : (GLfloat)GL_LINEAR;
}

GLenum ConvertStencilOp(eStencilOp _value)
{
    switch (_value)
    {
        case eStencilOp_Keep:    return GL_KEEP;
        case eStencilOp_Zero:    return GL_ZERO;
        case eStencilOp_Replace: return GL_REPLACE;
        case eStencilOp_Incrsat: return GL_INCR;
        case eStencilOp_Decrsat: return GL_DECR;
        case eStencilOp_Invert:  return GL_INVERT;
        case eStencilOp_Incr:    return GL_INCR;
        case eStencilOp_Decr:    return GL_DECR;
        default:                 return GL_KEEP;
    }
}

// ============================================================================
// Graphics Render & Sampler State Methods
// ============================================================================

void Graphics::SetRenderStateEx(int _state, uint32 _value)
{
    Graphics::SetRenderState((eRenderState)_state, _value);
}

void Graphics::SetSamplerStateEx(int _index, int _state, uint32 _value)
{
    (void)_index;
    (void)_state;
    (void)_value;
}

void Graphics::SetRenderState(eRenderState _state, uint32 _value)
{
    switch (_state)
    {
        case eRenderState_ZEnable:
            g_ZEnable = (_value != 0);
            if (_value != 0)
                glEnable(GL_DEPTH_TEST);
            else
                glDisable(GL_DEPTH_TEST);
            break;

        case eRenderState_ZWriteEnable:
            glDepthMask((_value != 0) ? GL_TRUE : GL_FALSE);
            break;

        case eRenderState_AlphaTestEnable:
            g_AlphaTestEnable = (_value != 0);
            break;

        case eRenderState_SrcBlend:
            g_SrcBlend = ConvertBlend((eBlend)_value, &g_SrcFIX);
            glBlendFunc((GLenum)g_SrcBlend, (GLenum)g_DestBlend);
            break;

        case eRenderState_DestBlend:
            g_DestBlend = ConvertBlend((eBlend)_value, &g_DestFIX);
            glBlendFunc((GLenum)g_SrcBlend, (GLenum)g_DestBlend);
            break;

        case eRenderState_CullMode:
        {
            g_CullMode = (eCull)_value;
            int face = ConvertCull(g_CullMode);
            if (face != -1)
            {
                glEnable(GL_CULL_FACE);
                glFrontFace((GLenum)face);
            }
            else
            {
                glDisable(GL_CULL_FACE);
            }
            break;
        }

        case eRenderState_ZFunc:
            glDepthFunc((GLenum)ConvertComparison((eCmpFunc)_value));
            break;

        case eRenderState_AlphaRef:
            g_AlphaRef = (int)_value;
            break;

        case eRenderState_AlphaBlendEnable:
            if (_value != 0)
                glEnable(GL_BLEND);
            else
                glDisable(GL_BLEND);
            break;

        case eRenderState_FogEnable:
            g_FogState = (_value != 0);
            break;

        case eRenderState_FogColour:
            g_FogCol[0] = (float)(_value & 0xFFu) * (1.0f / 255.0f);
            g_FogCol[1] = (float)((_value >> 8) & 0xFFu) * (1.0f / 255.0f);
            g_FogCol[2] = (float)((_value >> 16) & 0xFFu) * (1.0f / 255.0f);
            g_FogCol[3] = 1.0f;
            break;

        case eRenderState_FogStart:
            memcpy(&g_FogStart, &_value, sizeof(float));
            break;

        case eRenderState_FogEnd:
            memcpy(&g_FogEnd, &_value, sizeof(float));
            break;

        case eRenderState_Lighting:
            g_LightingEnable = (_value != 0);
            break;

        case eRenderState_ColourWriteEnable:
            g_ColourWriteEnable = _value;
            glColorMask(
                (_value & eColourWriteEnableFlags_Red)   != 0 ? GL_TRUE : GL_FALSE,
                (_value & eColourWriteEnableFlags_Green) != 0 ? GL_TRUE : GL_FALSE,
                (_value & eColourWriteEnableFlags_Blue)  != 0 ? GL_TRUE : GL_FALSE,
                (_value & eColourWriteEnableFlags_Alpha) != 0 ? GL_TRUE : GL_FALSE);
            break;

        case eRenderState_StencilEnable:
            if (_value != 0)
                glEnable(GL_STENCIL_TEST);
            else
                glDisable(GL_STENCIL_TEST);
            break;

        case eRenderState_StencilFail:
            g_StencilFail = (eStencilOp)_value;
            glStencilOp(ConvertStencilOp(g_StencilFail), ConvertStencilOp(g_StencilZFail), ConvertStencilOp(g_StencilPass));
            break;

        case eRenderState_StencilZFail:
            g_StencilZFail = (eStencilOp)_value;
            glStencilOp(ConvertStencilOp(g_StencilFail), ConvertStencilOp(g_StencilZFail), ConvertStencilOp(g_StencilPass));
            break;

        case eRenderState_StencilPass:
            g_StencilPass = (eStencilOp)_value;
            glStencilOp(ConvertStencilOp(g_StencilFail), ConvertStencilOp(g_StencilZFail), ConvertStencilOp(g_StencilPass));
            break;

        case eRenderState_StencilFunc:
            g_StencilFunc = (eCmpFunc)_value;
            glStencilFunc((GLenum)ConvertComparison(g_StencilFunc), (GLint)g_StencilRef, g_StencilMask);
            break;

        case eRenderState_StencilRef:
            g_StencilRef = _value;
            glStencilFunc((GLenum)ConvertComparison(g_StencilFunc), (GLint)g_StencilRef, g_StencilMask);
            break;

        case eRenderState_StencilMask:
            g_StencilMask = _value;
            glStencilFunc((GLenum)ConvertComparison(g_StencilFunc), (GLint)g_StencilRef, g_StencilMask);
            break;

        case eRenderState_StencilWriteMask:
            glStencilMask(_value);
            break;

        default:
            break;
    }
}

void Graphics::PushRenderStates()
{
}

void Graphics::PopRenderStates()
{
}

void Graphics::ResetBlends()
{
}

void Graphics::SetSamplerState(int _index, eSamplerState _state, uint32 _value)
{
    if ((unsigned int)_index <= 8u)
    {
        switch (_state)
        {
            case eSamplerState_MagFilter:
                g_TextureFilterMag[_index] = (eFilter)_value;
                break;
            case eSamplerState_MinFilter:
                g_TextureFilterMin[_index] = (eFilter)_value;
                break;
            case eSamplerState_AddressU:
                g_TextureWrapModeU[_index] = (eTextureWrap)_value;
                break;
            case eSamplerState_AddressV:
                g_TextureWrapModeV[_index] = (eTextureWrap)_value;
                break;
            case eSamplerState_MipFilter:
                g_TextureFilterMip[_index] = (eFilter)_value;
                break;
            case eSamplerState_MinMip:
                memcpy(&g_TextureMinMip[_index], &_value, sizeof(float));
                break;
            case eSamplerState_MaxMip:
                memcpy(&g_TextureMaxMip[_index], &_value, sizeof(float));
                break;
            case eSamplerState_MipBias:
                memcpy(&g_TextureMipBias[_index], &_value, sizeof(float));
                break;
            case eSamplerState_MaxAniso:
                g_TextureMaxAniso[_index] = (int)_value;
                break;
            default:
                break;
        }
        UpdateCurrentTextureSettings(_index);
    }
}
