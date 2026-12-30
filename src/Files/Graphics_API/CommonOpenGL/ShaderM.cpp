// ============================================================================
// Files/Graphics_API/CommonOpenGL/ShaderM.cpp
// Bridges high-level Shader resources to the CommonOpenGL GLSL shader
// manager: shader compilation/loading, sampler/uniform handle queries,
// active shader selection, and typed uniform setters.
// ============================================================================

#include <alloca.h>
#include <string.h>

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#else
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES 1
#endif
#include <GL/gl.h>
#include <GL/glext.h>
#endif

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Graphics_API/CommonOpenGL/ShaderManagerM.h"

#include "Files/Shader/Shader_Class.h"

extern int g_UsingGL2;

// ============================================================================
// High-Level Shader Reflection & Loading
// ============================================================================

int Shader_Get_Uniform_Handle(Shader* _pShader, const char* _pName)
{
    if (g_UsingGL2 != 1)
    {
        return -1;
    }

    GLSLShader* pGLSL = Shader_Get(_pShader->m_ShaderHandle);
    if ((pGLSL == NULL) || (pGLSL->m_pUniforms == NULL))
    {
        return -1;
    }

    GLint loc = glGetUniformLocation(pGLSL->m_programObject, _pName);
    for (int i = 0; i < pGLSL->m_nNumUniforms; ++i)
    {
        if (pGLSL->m_pUniforms[i].m_UniformIndex == loc)
        {
            return i;
        }
    }
    return -1;
}

int Shader_Get_Sampler_Index(Shader* _pShader, const char* _pName)
{
    if ((g_UsingGL2 != 1) || (_pShader == NULL))
    {
        return -1;
    }

    GLSLShader* pGLSL = Shader_Get(_pShader->m_ShaderHandle);
    if ((pGLSL == NULL) || (pGLSL->m_pSamplers == NULL))
    {
        return -1;
    }

    for (int i = 0; i < pGLSL->m_nNumSamplers; ++i)
    {
        if (strcmp(pGLSL->m_pSamplers[i].m_pName, _pName) == 0)
        {
            return pGLSL->m_pSamplers[i].m_StageIndex;
        }
    }
    return -1;
}

bool Shader_Load(Shader* _pShader)
{
    if (g_UsingGL2 == 0)
    {
        dbg_csol.Output("NOGL2!!! Shader_Load\n");
        return false;
    }

    if ((g_UsingGL2 != 1) || (_pShader == NULL))
    {
        return false;
    }

    int handle = Shader_Add(
        _pShader->m_pGLSL_VertexShader,
        _pShader->m_pGLSL_FragmentShader,
        &_pShader->m_pErrors,
        &_pShader->m_pVoPError,
        _pShader->m_AttributeVariableCount,
        _pShader->m_pAttributeNames);

    if (handle == -1)
    {
        _pShader->m_ShaderHandle = -1;
        return false;
    }

    _pShader->m_ShaderHandle        = handle;
    _pShader->m_DefaultTextureStage = Shader_Get_Sampler_Index(_pShader, "gm_BaseTexture");
    _pShader->m_Matrices            = Shader_Get_Uniform_Handle(_pShader, "gm_Matrices");
    _pShader->m_LightDir            = Shader_Get_Uniform_Handle(_pShader, "gm_Lights_Direction");
    _pShader->m_LightPosR           = Shader_Get_Uniform_Handle(_pShader, "gm_Lights_PosRange");
    _pShader->m_LightColour         = Shader_Get_Uniform_Handle(_pShader, "gm_Lights_Colour");
    _pShader->m_LightAmbient        = Shader_Get_Uniform_Handle(_pShader, "gm_AmbientColour");
    _pShader->m_LightEnabled        = Shader_Get_Uniform_Handle(_pShader, "gm_LightingEnabled");

    return true;
}

void SetShader(Shader* _pShader)
{
    if (g_UsingGL2 == 1)
    {
#if defined(__APPLE__)
        int handle = (_pShader != NULL) ? _pShader->m_ShaderHandle : -1;
#else
        int handle = (_pShader != NULL) ? _pShader->m_ShaderHandle : 0;
#endif
        Shader_SetM(handle);
    }
}

// ============================================================================
// High-Level Shader Uniform Setters
// ============================================================================

bool Shader_Set_Uniform_I(int _handle, int _count, double _arg1, double _arg2, double _arg3, double _arg4)
{
    if ((g_UsingGL2 != 1) || (_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    GLSLShader* pGLSL = Shader_Get(g_ActiveUserShader->m_ShaderHandle);
    if ((pGLSL == NULL) || (_handle >= pGLSL->m_nNumUniforms))
    {
        return false;
    }

    GLSLUniformInfo* pInfo = &pGLSL->m_pUniforms[_handle];
    if (pInfo == NULL)
    {
        return false;
    }

    int dims = pInfo->m_Columns;
    if (dims > _count)
    {
        dims = _count;
    }

    int vals[4] = { 0, 0, 0, 0 };
    vals[0] = (int)_arg1;
    if (dims > 1)
    {
        vals[1] = (int)_arg2;
        if (dims >= 3)
        {
            vals[2] = (int)_arg3;
            if (dims >= 4)
            {
                vals[3] = (int)_arg4;
            }
        }
    }

    Shader_Set_Uniform_I(pInfo->m_UniformIndex, dims, 1, vals);
    return true;
}

bool Shader_Set_Uniform_IA(int _handle, int _count, int* _array)
{
    if ((g_UsingGL2 != 1) || (_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    GLSLShader* pGLSL = Shader_Get(g_ActiveUserShader->m_ShaderHandle);
    if ((pGLSL == NULL) || (_handle >= pGLSL->m_nNumUniforms))
    {
        return false;
    }

    GLSLUniformInfo* pInfo = &pGLSL->m_pUniforms[_handle];
    if (pInfo == NULL)
    {
        return false;
    }

    if (pInfo->m_Rows < 2)
    {
        int numElems = _count / pInfo->m_Columns;
        Shader_Set_Uniform_I(pInfo->m_UniformIndex, pInfo->m_Columns, numElems, _array);
        return true;
    }

    if (pInfo->m_TypeElements != 0)
    {
        int numMats = _count / pInfo->m_TypeElements;
        if (numMats != 0)
        {
            float* pTemp = (float*)alloca(sizeof(float) * numMats);
            for (int i = 0; i < numMats; ++i)
            {
                pTemp[i] = (float)_array[i];
            }
            Shader_Set_Uniform_Matrix(pInfo->m_UniformIndex, pInfo->m_Rows, numMats, pTemp);
        }
    }
    return true;
}

bool Shader_Set_Uniform_F(int _handle, int _count, double _arg1, double _arg2, double _arg3, double _arg4)
{
    if ((g_UsingGL2 != 1) || (_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    GLSLShader* pGLSL = Shader_Get(g_ActiveUserShader->m_ShaderHandle);
    if ((pGLSL == NULL) || (_handle >= pGLSL->m_nNumUniforms))
    {
        return false;
    }

    GLSLUniformInfo* pInfo = &pGLSL->m_pUniforms[_handle];
    if (pInfo == NULL)
    {
        return false;
    }

    int dims = pInfo->m_Columns;
    if (dims > _count)
    {
        dims = _count;
    }

    float vals[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    vals[0] = (float)_arg1;
    if (dims > 1)
    {
        vals[1] = (float)_arg2;
        if (dims >= 3)
        {
            vals[2] = (float)_arg3;
            if (dims >= 4)
            {
                vals[3] = (float)_arg4;
            }
        }
    }

    Shader_Set_Uniform_F(pInfo->m_UniformIndex, dims, 1, vals);
    return true;
}

bool Shader_Set_Uniform_Matrix_N(int _handle, int _num, float* _pMatrix)
{
    if ((g_UsingGL2 != 1) || (_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    GLSLShader* pGLSL = Shader_Get(g_ActiveUserShader->m_ShaderHandle);
    if ((pGLSL == NULL) || (_handle >= pGLSL->m_nNumUniforms))
    {
        return false;
    }

    GLSLUniformInfo* pInfo = &pGLSL->m_pUniforms[_handle];
    if ((pInfo == NULL) || (pInfo->m_Columns != 4))
    {
        return false;
    }

    Shader_Set_Uniform_Matrix(pInfo->m_UniformIndex, 4, _num, _pMatrix);
    return true;
}

bool Shader_Set_Uniform_FA(int _handle, int _count, float* _array)
{
    if ((g_UsingGL2 != 1) || (_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    GLSLShader* pGLSL = Shader_Get(g_ActiveUserShader->m_ShaderHandle);
    if ((pGLSL == NULL) || (_handle >= pGLSL->m_nNumUniforms))
    {
        return false;
    }

    GLSLUniformInfo* pInfo = &pGLSL->m_pUniforms[_handle];
    if (pInfo == NULL)
    {
        return false;
    }

    if (pInfo->m_Rows < 2)
    {
        int numElems = _count / pInfo->m_Columns;
        Shader_Set_Uniform_F(pInfo->m_UniformIndex, pInfo->m_Columns, numElems, _array);
        return true;
    }

    if (pInfo->m_TypeElements != 0)
    {
        int numMats = _count / pInfo->m_TypeElements;
        if (numMats != 0)
        {
            Shader_Set_Uniform_Matrix(pInfo->m_UniformIndex, pInfo->m_Rows, numMats, _array);
        }
    }
    return true;
}

bool Shader_Set_Uniform_B(int _handle, int _count, double _arg1, double _arg2, double _arg3, double _arg4)
{
    if ((g_UsingGL2 != 1) || (_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    GLSLShader* pGLSL = Shader_Get(g_ActiveUserShader->m_ShaderHandle);
    if ((pGLSL == NULL) || (_handle >= pGLSL->m_nNumUniforms))
    {
        return false;
    }

    GLSLUniformInfo* pInfo = &pGLSL->m_pUniforms[_handle];
    if (pInfo == NULL)
    {
        return false;
    }

    int dims = pInfo->m_Columns;
    if (dims > _count)
    {
        dims = _count;
    }

    int vals[4] = { 0, 0, 0, 0 };
    vals[0] = (int)_arg1;
    if (dims > 1)
    {
        vals[1] = (int)_arg2;
        if (dims >= 3)
        {
            vals[2] = (int)_arg3;
            if (dims >= 4)
            {
                vals[3] = (int)_arg4;
            }
        }
    }

    Shader_Set_Uniform_I(pInfo->m_UniformIndex, dims, 1, vals);
    return true;
}
