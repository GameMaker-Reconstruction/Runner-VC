#ifndef __SHADER_CLASS_H__
#define __SHADER_CLASS_H__

// ============================================================================
// Files/Shader/Shader_Class.h
// Defines shader language enumeration (eShaderType) and the Shader resource
// class holding multi-platform shader sources, compilation diagnostics,
// attribute bindings, and cached built-in uniform handles.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Shader source language / target backend type (Files/Shader/Shader_Class.h:29)
// ============================================================================

enum eShaderType
{
    eShaderType_GLSLES    = 1,
    eShaderType_GLSL      = 2,
    eShaderType_HLSL9     = 3,
    eShaderType_HLSL11    = 4,
    eShaderType_CG_PS4    = 5,
    eShaderType_CG_PSVITA = 6,
    eShaderType_CG_PS3    = 7,
};

YY_LAYOUT_ASSERT(sizeof(eShaderType) == 4, "eShaderType size mismatch");

// ============================================================================
// Shader asset class (Files/Shader/Shader_Class.h:40, sizeof == 132)
// ============================================================================

class Shader
{
public:
    /* +0x0000 */ int         m_ID;
    /* +0x0004 */ char*       m_pName;
    /* +0x0008 */ eShaderType m_ShaderType;
    /* +0x000c */ char*       m_pGLSLES_VertexShader;
    /* +0x0010 */ char*       m_pGLSLES_FragmentShader;
    /* +0x0014 */ char*       m_pGLSL_VertexShader;
    /* +0x0018 */ char*       m_pGLSL_FragmentShader;
    /* +0x001c */ char*       m_pHLSL9_VertexShader;
    /* +0x0020 */ char*       m_pHLSL9_PixelShader;
    /* +0x0024 */ char*       m_pHLSL11_VertexShader;
    /* +0x0028 */ char*       m_pHLSL11_PixelShader;
    /* +0x002c */ char*       m_pPSSL_VertexShader;
    /* +0x0030 */ char*       m_pPSSL_PixelShader;
    /* +0x0034 */ char*       m_pCG_VertexShader;
    /* +0x0038 */ char*       m_pCG_PixelShader;
    /* +0x003c */ char*       m_pCG_PS3_VertexShader;
    /* +0x0040 */ char*       m_pCG_PS3_PixelShader;
    /* +0x0044 */ int         m_PSSL_VertexShader_Length;
    /* +0x0048 */ int         m_PSSL_PixelShader_Length;
    /* +0x004c */ int         m_CG_VertexShader_Length;
    /* +0x0050 */ int         m_CG_PixelShader_Length;
    /* +0x0054 */ char*       m_pErrors;
    /* +0x0058 */ bool        m_pVoPError;
    /* +0x005c */ int         m_AttributeVariableCount;
    /* +0x0060 */ char**      m_pAttributeNames;
    /* +0x0064 */ union
    {
        int   m_ShaderHandle;
        void* m_pNativeShader;
    };
    /* +0x0068 */ int         m_DefaultTextureStage;
    /* +0x006c */ int         m_Matrices;
    /* +0x0070 */ int         m_LightDir;
    /* +0x0074 */ int         m_LightPosR;
    /* +0x0078 */ int         m_LightColour;
    /* +0x007c */ int         m_LightAmbient;
    /* +0x0080 */ int         m_LightEnabled;

    Shader(
        char* _pGLSLES_VShader,
        char* _pGLSLES_FShader,
        char* _pGLSL_VShader,
        char* _pGLSL_FShader,
        char* _pHLSL9_VShader,
        char* _pHLSL9_PShader,
        char* _pHLSL11_VShader,
        char* _pHLSL11_PShader,
        char* _pPSSL_VShader,
        int   _PSSL_VShader_length,
        char* _pPSSL_PShader,
        int   _PSSL_PShader_length,
        char* _pCG_VShader,
        int   _CG_VShader_length,
        char* _pCG_PShader,
        int   _CG_PShader_length,
        char* _pCG_PS3_VShader,
        char* _pCG_PS3_PShader)
    {
        m_ID                       = -1;
        m_pName                    = NULL;
        m_ShaderType               = eShaderType_GLSLES;
        m_pGLSLES_VertexShader     = _pGLSLES_VShader;
        m_pGLSLES_FragmentShader   = _pGLSLES_FShader;
        m_pGLSL_VertexShader       = _pGLSL_VShader;
        m_pGLSL_FragmentShader     = _pGLSL_FShader;
        m_pHLSL9_VertexShader      = _pHLSL9_VShader;
        m_pHLSL9_PixelShader       = _pHLSL9_PShader;
        m_pHLSL11_VertexShader     = _pHLSL11_VShader;
        m_pHLSL11_PixelShader      = _pHLSL11_PShader;
        m_pPSSL_VertexShader       = _pPSSL_VShader;
        m_pPSSL_PixelShader        = _pPSSL_PShader;
        m_pCG_VertexShader         = _pCG_VShader;
        m_pCG_PixelShader          = _pCG_PShader;
        m_pCG_PS3_VertexShader     = _pCG_PS3_VShader;
        m_pCG_PS3_PixelShader      = _pCG_PS3_PShader;
        m_PSSL_VertexShader_Length = _PSSL_VShader_length;
        m_PSSL_PixelShader_Length  = _PSSL_PShader_length;
        m_CG_VertexShader_Length   = _CG_VShader_length;
        m_CG_PixelShader_Length    = _CG_PShader_length;
        m_pErrors                  = NULL;
        m_pVoPError                = false;
        m_AttributeVariableCount   = 0;
        m_pAttributeNames          = NULL;
        m_ShaderHandle             = -1;
        m_DefaultTextureStage      = 0;
        m_Matrices                 = -1;
        m_LightDir                 = -1;
        m_LightPosR                = -1;
        m_LightColour              = -1;
        m_LightAmbient             = -1;
        m_LightEnabled             = -1;
    }
};

YY_LAYOUT_ASSERT(sizeof(Shader) == 132, "Shader size mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_ID)                       == 0x00, "Shader::m_ID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pName)                    == 0x04, "Shader::m_pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_ShaderType)               == 0x08, "Shader::m_ShaderType offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pGLSLES_VertexShader)     == 0x0c, "Shader::m_pGLSLES_VertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pGLSLES_FragmentShader)   == 0x10, "Shader::m_pGLSLES_FragmentShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pGLSL_VertexShader)       == 0x14, "Shader::m_pGLSL_VertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pGLSL_FragmentShader)     == 0x18, "Shader::m_pGLSL_FragmentShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pHLSL9_VertexShader)      == 0x1c, "Shader::m_pHLSL9_VertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pHLSL9_PixelShader)       == 0x20, "Shader::m_pHLSL9_PixelShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pHLSL11_VertexShader)     == 0x24, "Shader::m_pHLSL11_VertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pHLSL11_PixelShader)      == 0x28, "Shader::m_pHLSL11_PixelShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pPSSL_VertexShader)       == 0x2c, "Shader::m_pPSSL_VertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pPSSL_PixelShader)        == 0x30, "Shader::m_pPSSL_PixelShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pCG_VertexShader)         == 0x34, "Shader::m_pCG_VertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pCG_PixelShader)          == 0x38, "Shader::m_pCG_PixelShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pCG_PS3_VertexShader)     == 0x3c, "Shader::m_pCG_PS3_VertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pCG_PS3_PixelShader)      == 0x40, "Shader::m_pCG_PS3_PixelShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_PSSL_VertexShader_Length) == 0x44, "Shader::m_PSSL_VertexShader_Length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_PSSL_PixelShader_Length)  == 0x48, "Shader::m_PSSL_PixelShader_Length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_CG_VertexShader_Length)   == 0x4c, "Shader::m_CG_VertexShader_Length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_CG_PixelShader_Length)    == 0x50, "Shader::m_CG_PixelShader_Length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pErrors)                  == 0x54, "Shader::m_pErrors offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pVoPError)                == 0x58, "Shader::m_pVoPError offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_AttributeVariableCount)   == 0x5c, "Shader::m_AttributeVariableCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pAttributeNames)          == 0x60, "Shader::m_pAttributeNames offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_ShaderHandle)             == 0x64, "Shader::m_ShaderHandle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_pNativeShader)            == 0x64, "Shader::m_pNativeShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_DefaultTextureStage)      == 0x68, "Shader::m_DefaultTextureStage offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_Matrices)                 == 0x6c, "Shader::m_Matrices offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_LightDir)                 == 0x70, "Shader::m_LightDir offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_LightPosR)                == 0x74, "Shader::m_LightPosR offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_LightColour)              == 0x78, "Shader::m_LightColour offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_LightAmbient)             == 0x7c, "Shader::m_LightAmbient offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Shader, m_LightEnabled)             == 0x80, "Shader::m_LightEnabled offset mismatch");

// Active user shader global (declared here as well for callers including only Shader_Class.h)
extern Shader* g_ActiveUserShader;

#endif // __SHADER_CLASS_H__
