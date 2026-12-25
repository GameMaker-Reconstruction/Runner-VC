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

// ============================================================================
// Shader asset class (Files/Shader/Shader_Class.h:40, sizeof == 132)
// ============================================================================

class Shader
{
public:
    int         m_ID;
    char*       m_pName;
    eShaderType m_ShaderType;
    char*       m_pGLSLES_VertexShader;
    char*       m_pGLSLES_FragmentShader;
    char*       m_pGLSL_VertexShader;
    char*       m_pGLSL_FragmentShader;
    char*       m_pHLSL9_VertexShader;
    char*       m_pHLSL9_PixelShader;
    char*       m_pHLSL11_VertexShader;
    char*       m_pHLSL11_PixelShader;
    char*       m_pPSSL_VertexShader;
    char*       m_pPSSL_PixelShader;
    char*       m_pCG_VertexShader;
    char*       m_pCG_PixelShader;
    char*       m_pCG_PS3_VertexShader;
    char*       m_pCG_PS3_PixelShader;
    int         m_PSSL_VertexShader_Length;
    int         m_PSSL_PixelShader_Length;
    int         m_CG_VertexShader_Length;
    int         m_CG_PixelShader_Length;
    char*       m_pErrors;
    bool        m_pVoPError;
    int         m_AttributeVariableCount;
    char**      m_pAttributeNames;
    union
    {
        int   m_ShaderHandle;
        void* m_pNativeShader;
    };
    int         m_DefaultTextureStage;
    int         m_Matrices;
    int         m_LightDir;
    int         m_LightPosR;
    int         m_LightColour;
    int         m_LightAmbient;
    int         m_LightEnabled;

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

// Active user shader global (declared here as well for callers including only Shader_Class.h)
extern Shader* g_ActiveUserShader;

#endif // __SHADER_CLASS_H__
