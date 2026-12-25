// ============================================================================
// Files/Shader/Shader_Main.cpp
// Implements shader loading from the WAD SHDR chunk, active shader switching
// and built-in uniform synchronization (matrices and lighting), and all GML
// shader_* / texture_* built-in routines.
// ============================================================================

#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <alloca.h>

#endif
#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Main.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Runner/YYFile.h"
#include "Files/Shader/Shader_Class.h"
#include "Files/Shader/Shader_Main.h"


#include "Files/Graphics_API/Graphics.h"


extern float m_CurrentMatrix[80];

#include "Files/Graphics_API/Texture.h"


#include "Files/Graphics/Graphics_Texture.h"


// External Graphics_API shader backend functions and lighting globals
extern uint8*       g_pWADBaseAddress;
extern float        g_Light_Direction[32];
extern float        g_Light_Point[32];
extern float        g_Light_Colours[32];
extern float        g_Light_Enable[8];
extern bool         g_LightingEnabled;
extern unsigned int g_AmbientColour;

bool Shader_Load(Shader* _pShader);
void SetShader(Shader* _pShader);
int  Shader_Get_Uniform_Handle(Shader* _pShader, const char* _pName);
int  Shader_Get_Sampler_Index(Shader* _pShader, const char* _pName);
bool Shader_Set_Uniform_I(int _handle, int _count, double _v1, double _v2, double _v3, double _v4);
bool Shader_Set_Uniform_IA(int _handle, int _count, int* _pVals);
bool Shader_Set_Uniform_F(int _handle, int _count, double _v1, double _v2, double _v3, double _v4);
bool Shader_Set_Uniform_FA(int _handle, int _count, float* _pVals);
bool Shader_Set_Uniform_B(int _handle, int _count, double _v1, double _v2, double _v3, double _v4);
bool Shader_Set_Uniform_Matrix_N(int _handle, int _numMatrices, float* _pMatrix);

// ============================================================================
// File-Scope Globals (Files/Shader/Shader_Main.cpp:55-59)
// ============================================================================

int      g_ShaderTotal          = 0;
Shader** g_ShaderArray          = NULL;
Shader*  g_ActiveUserShader     = NULL;
Shader*  g_NextActiveUserShader = NULL;
bool     g_ShaderDirty          = false;

// ============================================================================
// GetShader (0x0073e620)
// ============================================================================
Shader* GetShader(int _index)
{
    if (_index >= 0 && _index < g_ShaderTotal)
    {
        return g_ShaderArray[_index];
    }
    return NULL;
}

// ============================================================================
// ShaderExists (0x0073e640)
// ============================================================================
bool ShaderExists(int _index)
{
    if (_index >= 0 && _index < g_ShaderTotal)
    {
        return g_ShaderArray[_index] != NULL;
    }
    return false;
}

// ============================================================================
// Shader_Find (0x0073e670)
// ============================================================================
int Shader_Find(String _name)
{
    for (int i = 0; i < g_ShaderTotal; ++i)
    {
        if (g_ShaderArray[i] != NULL && strcmp(g_ShaderArray[i]->m_pName, _name) == 0)
        {
            return i;
        }
    }
    return -1;
}

// ============================================================================
// AddShader (0x0073e6d0)
// ============================================================================
Shader* AddShader(
    char*   _pName,
    int     _ShaderType,
    char*   _pGLSLES_VShader,
    char*   _pGLSLES_FShader,
    char*   _pGLSL_VShader,
    char*   _pGLSL_FShader,
    char*   _pHLSL9_VShader,
    char*   _pHLSL9_PShader,
    char*   _pHLSL11_VShader,
    char*   _pHLSL11_PShader,
    char*   _pPSSL_VShader,
    int     _PSSL_VShader_length,
    char*   _pPSSL_PShader,
    int     _PSSL_PShader_length,
    char*   _pCG_VShader,
    int     _CG_VShader_length,
    char*   _pCG_PShader,
    int     _CG_PShader_length,
    char*   _pCG_PS3_VShader,
    char*   _pCG_PS3_PShader,
    int     _AttributeCount,
    uint32* _pAttributeNames)
{
    int idx = g_ShaderTotal++;
    g_ShaderArray = (Shader**)MemoryManager::ReAlloc(g_ShaderArray, sizeof(Shader*) * (size_t)(idx + 1));

    g_ShaderArray[idx] = new Shader(
        _pGLSLES_VShader,
        _pGLSLES_FShader,
        _pGLSL_VShader,
        _pGLSL_FShader,
        _pHLSL9_VShader,
        _pHLSL9_PShader,
        _pHLSL11_VShader,
        _pHLSL11_PShader,
        _pPSSL_VShader,
        _PSSL_VShader_length,
        _pPSSL_PShader,
        _PSSL_PShader_length,
        _pCG_VShader,
        _CG_VShader_length,
        _pCG_PShader,
        _CG_PShader_length,
        _pCG_PS3_VShader,
        _pCG_PS3_PShader);

    g_ShaderArray[idx]->m_AttributeVariableCount = _AttributeCount;
    g_ShaderArray[idx]->m_pAttributeNames        = new char*[_AttributeCount];

    for (int i = 0; i < _AttributeCount; ++i)
    {
        char* pAttrName = NULL;
        if (_pAttributeNames[i] != 0)
        {
            pAttrName = (char*)(g_pWADBaseAddress + _pAttributeNames[i]);
        }
        g_ShaderArray[idx]->m_pAttributeNames[i] = pAttrName;
    }

    g_ShaderArray[idx]->m_ID         = idx;
    g_ShaderArray[idx]->m_pName      = _pName;
    g_ShaderArray[idx]->m_ShaderType = (eShaderType)_ShaderType;
    return g_ShaderArray[idx];
}

// ============================================================================
// FlushShader (0x0073e880)
// ============================================================================
void FlushShader()
{
    Graphics::Flush();
    g_ShaderDirty      = false;
    g_ActiveUserShader = g_NextActiveUserShader;
    SetShader(g_NextActiveUserShader);

    if (g_ActiveUserShader != NULL)
    {
        Shader_Set_Uniform_Matrix_N(g_ActiveUserShader->m_Matrices, 5, m_CurrentMatrix);
        g_DefaultTextureStage = g_ActiveUserShader->m_DefaultTextureStage;

        float lightColours[32];
        for (int i = 0; i < 8; ++i)
        {
            float en = g_Light_Enable[i];
            lightColours[i * 4 + 0] = en * g_Light_Colours[i * 4 + 0];
            lightColours[i * 4 + 1] = en * g_Light_Colours[i * 4 + 1];
            lightColours[i * 4 + 2] = en * g_Light_Colours[i * 4 + 2];
            lightColours[i * 4 + 3] = en * g_Light_Colours[i * 4 + 3];
        }

        float ambient[4];
        ambient[0] = (float)(g_AmbientColour & 0xFFu) / 255.0f;
        ambient[1] = (float)((g_AmbientColour >> 8) & 0xFFu) / 255.0f;
        ambient[2] = (float)((g_AmbientColour >> 16) & 0xFFu) / 255.0f;
        ambient[3] = (float)((g_AmbientColour >> 24) & 0xFFu) / 255.0f;

        Shader_Set_Uniform_FA(g_ActiveUserShader->m_LightAmbient, 4, ambient);
        Shader_Set_Uniform_FA(g_ActiveUserShader->m_LightDir, 32, g_Light_Direction);
        Shader_Set_Uniform_FA(g_ActiveUserShader->m_LightColour, 32, lightColours);
        Shader_Set_Uniform_FA(g_ActiveUserShader->m_LightPosR, 32, g_Light_Point);
        Shader_Set_Uniform_B(g_ActiveUserShader->m_LightEnabled, 1, (double)(g_LightingEnabled ? 1 : 0), 0.0, 0.0, 0.0);
    }
    else
    {
        g_DefaultTextureStage = 0;
    }
}

// ============================================================================
// Shader_Load (0x0073ea60)
// ============================================================================
bool Shader_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    uint32* pTable = (uint32*)_pChunk;
    int count = (int)pTable[0];

    for (int i = 0; i < g_ShaderTotal; ++i)
    {
        if (g_ShaderArray[i] != NULL)
        {
            if (g_ShaderArray[i]->m_pAttributeNames != NULL)
            {
                delete[] g_ShaderArray[i]->m_pAttributeNames;
                g_ShaderArray[i]->m_pAttributeNames = NULL;
            }
            delete g_ShaderArray[i];
            g_ShaderArray[i] = NULL;
        }
    }
    g_ShaderTotal = 0;

    for (int i = 0; i < count; ++i)
    {
        uint32 offset = pTable[1 + i];
        if (offset == 0)
        {
            continue;
        }

        YYShader* pYYShader = (YYShader*)(g_pWADBaseAddress + offset);
        if (pYYShader == NULL)
        {
            continue;
        }

        int     shaderType      = pYYShader->ShaderType;
        int     attrCount       = pYYShader->AttributeCount;
        uint32* pAttrNames      = (uint32*)(pYYShader + 1);

        char* pPSSL_V           = NULL;
        int   PSSL_V_Len        = 0;
        char* pPSSL_P           = NULL;
        int   PSSL_P_Len        = 0;
        char* pCG_V             = NULL;
        int   CG_V_Len          = 0;
        char* pCG_P             = NULL;
        int   CG_P_Len          = 0;
        char* pCG_PS3_V         = NULL;
        char* pCG_PS3_P         = NULL;

        if (shaderType < 0)
        {
            shaderType &= 0x7FFFFFFF;
            int version = (int)pAttrNames[attrCount];
            if (version > 0)
            {
                uint32* pExt = pAttrNames + attrCount + 1;
                if (pExt[0] != 0) pPSSL_V = (char*)(g_pWADBaseAddress + pExt[0]);
                PSSL_V_Len = (int)pExt[1];
                if (pExt[2] != 0) pPSSL_P = (char*)(g_pWADBaseAddress + pExt[2]);
                PSSL_P_Len = (int)pExt[3];
                if (pExt[4] != 0) pCG_V   = (char*)(g_pWADBaseAddress + pExt[4]);
                CG_V_Len   = (int)pExt[5];
                if (pExt[6] != 0) pCG_P   = (char*)(g_pWADBaseAddress + pExt[6]);
                CG_P_Len   = (int)pExt[7];

                if (version >= 2)
                {
                    if (pExt[8]  != 0) pCG_PS3_V = (char*)(g_pWADBaseAddress + pExt[8]);
                    if (pExt[10] != 0) pCG_PS3_P = (char*)(g_pWADBaseAddress + pExt[10]);
                }
            }
        }

        char* pName     = (pYYShader->pName          != 0) ? (char*)(g_pWADBaseAddress + pYYShader->pName)          : NULL;
        char* pGLSLES_V = (pYYShader->GLSLES_VShader != 0) ? (char*)(g_pWADBaseAddress + pYYShader->GLSLES_VShader) : NULL;
        char* pGLSLES_F = (pYYShader->GLSLES_FShader != 0) ? (char*)(g_pWADBaseAddress + pYYShader->GLSLES_FShader) : NULL;
        char* pGLSL_V   = (pYYShader->GLSL_VShader   != 0) ? (char*)(g_pWADBaseAddress + pYYShader->GLSL_VShader)   : NULL;
        char* pGLSL_F   = (pYYShader->GLSL_FShader   != 0) ? (char*)(g_pWADBaseAddress + pYYShader->GLSL_FShader)   : NULL;
        char* pHLSL9_V  = (pYYShader->HLSL9_VShader  != 0) ? (char*)(g_pWADBaseAddress + pYYShader->HLSL9_VShader)  : NULL;
        char* pHLSL9_P  = (pYYShader->HLSL9_PShader  != 0) ? (char*)(g_pWADBaseAddress + pYYShader->HLSL9_PShader)  : NULL;
        char* pHLSL11_V = (pYYShader->HLSL11_VShader != 0) ? (char*)(g_pWADBaseAddress + pYYShader->HLSL11_VShader) : NULL;
        char* pHLSL11_P = (pYYShader->HLSL11_PShader != 0) ? (char*)(g_pWADBaseAddress + pYYShader->HLSL11_PShader) : NULL;

        Shader* pShader = AddShader(
            pName,
            shaderType,
            pGLSLES_V,
            pGLSLES_F,
            pGLSL_V,
            pGLSL_F,
            pHLSL9_V,
            pHLSL9_P,
            pHLSL11_V,
            pHLSL11_P,
            pPSSL_V,
            PSSL_V_Len,
            pPSSL_P,
            PSSL_P_Len,
            pCG_V,
            CG_V_Len,
            pCG_P,
            CG_P_Len,
            pCG_PS3_V,
            pCG_PS3_P,
            attrCount,
            pAttrNames);

        if (!Shader_Load(pShader) && pShader->m_pErrors == NULL)
        {
            dbg_csol.Output("Invalid shader (is it marked as incompatible type for this target?) \"%s\":\n", pShader->m_pName);
            pShader->m_pErrors = (char*)"Invalid shader";
        }
    }

    return true;
}

// ============================================================================
// Shader_Set (0x0073eeb0)
// ============================================================================
void Shader_Set(Shader* _pShader)
{
    if (g_NextActiveUserShader != _pShader)
    {
        g_ShaderDirty          = (g_ActiveUserShader != _pShader);
        g_NextActiveUserShader = _pShader;
    }
}

// ============================================================================
// YYGML_shader_set (0x0073eed0)
// ============================================================================
void YYGML_shader_set(int _shaderIndex)
{
    if (_shaderIndex == -1)
    {
        Shader_Set(NULL);
    }
    else
    {
        if (_shaderIndex < 0 || _shaderIndex >= g_ShaderTotal)
        {
            Error_Show_Action("Illegal shader handle", false);
            return;
        }
        Shader_Set(g_ShaderArray[_shaderIndex]);
    }

    if (g_ShaderDirty)
    {
        FlushShader();
    }
}

// ============================================================================
// F_Shader_Set (0x0073ef70)
// ============================================================================
void F_Shader_Set(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int idx = YYGetInt32(arg, 0);
    if (idx == -1)
    {
        Shader_Set(NULL);
    }
    else
    {
        if (idx < 0 || idx >= g_ShaderTotal)
        {
            Error_Show_Action("Illegal shader handle", false);
            return;
        }
        Shader_Set(g_ShaderArray[idx]);
    }

    if (g_ShaderDirty)
    {
        FlushShader();
    }
}

// ============================================================================
// F_Shader_Get_Name (0x0073f020)
// ============================================================================
void F_Shader_Get_Name(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_UNDEFINED;
    int idx = YYGetInt32(arg, 0);
    if (idx < 0 || idx >= g_ShaderTotal)
    {
        YYError("Illegal shader index %d", idx);
    }
    else
    {
        YYCreateString(&Result, g_ShaderArray[idx]->m_pName);
    }
}

// ============================================================================
// F_Shader_Is_Compiled (0x0073f080)
// ============================================================================
void F_Shader_Is_Compiled(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int idx = YYGetInt32(arg, 0);
    if (idx < 0 || idx >= g_ShaderTotal)
    {
        Error_Show_Action("Illegal shader handle", false);
    }
    else if (g_ShaderArray[idx]->m_pErrors == NULL)
    {
        Result.val = 1.0;
    }
}

// ============================================================================
// YYGML_shader_reset (0x0073f100)
// ============================================================================
void YYGML_shader_reset()
{
    Graphics::Flush();
    Shader_Set(NULL);
    if (g_ShaderDirty)
    {
        FlushShader();
    }
}

// ============================================================================
// F_Shader_Reset (0x0073f150)
// ============================================================================
void F_Shader_Reset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Graphics::Flush();
    Shader_Set(NULL);
    if (g_ShaderDirty)
    {
        FlushShader();
    }
}

// ============================================================================
// F_Shader_Current (0x0073f1a0)
// ============================================================================
void F_Shader_Current(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (g_NextActiveUserShader != NULL)
    {
        for (int i = 0; i < g_ShaderTotal; ++i)
        {
            if (g_ShaderArray[i] == g_NextActiveUserShader)
            {
                Result.val = (double)i;
                return;
            }
        }
    }
}

// ============================================================================
// F_Shader_Get_Uniform (0x0073f200)
// ============================================================================
void F_Shader_Get_Uniform(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int idx = YYGetInt32(arg, 0);
    if (idx < 0 || idx >= g_ShaderTotal)
    {
        Error_Show_Action("Illegal shader handle", false);
    }
    else
    {
        Shader* pShader = g_ShaderArray[idx];
        const char* pName = YYGetString(arg, 1);
        Result.val = (double)Shader_Get_Uniform_Handle(pShader, pName);
    }
}

// ============================================================================
// F_Shader_Get_Sampler_Index (0x0073f290)
// ============================================================================
void F_Shader_Get_Sampler_Index(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int idx = YYGetInt32(arg, 0);
    if (idx < 0 || idx >= g_ShaderTotal)
    {
        Error_Show_Action("Illegal shader handle", false);
    }
    else
    {
        Shader* pShader = g_ShaderArray[idx];
        const char* pName = YYGetString(arg, 1);
        Result.val = (double)Shader_Get_Sampler_Index(pShader, pName);
    }
}

// ============================================================================
// F_Texture_Get_Texel_Width (0x0073f320)
// ============================================================================
void F_Texture_Get_Texel_Width(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 1.0;

    intptr_t tex = YYGetPtrOrInt(arg, 0);
    if (tex == -1)
    {
        return;
    }

    if (!GR_Texture_Exists((int)tex))
    {
        if ((uintptr_t)tex < (uintptr_t)tex_textures.length)
        {
            return;
        }
        tex = ((YYTPageEntry*)tex)->tp;
        if (!GR_Texture_Exists((int)tex))
        {
            return;
        }
    }

    Texture* pTex = (Texture*)tex_textures.arr[tex]->tex;
    Result.val = 1.0 / (double)pTex->width;
}

// ============================================================================
// F_Texture_Get_Texel_Height (0x0073f3b0)
// ============================================================================
void F_Texture_Get_Texel_Height(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 1.0;

    intptr_t tex = YYGetPtrOrInt(arg, 0);
    if (tex == -1)
    {
        return;
    }

    if (!GR_Texture_Exists((int)tex))
    {
        if ((uintptr_t)tex < (uintptr_t)tex_textures.length)
        {
            return;
        }
        tex = ((YYTPageEntry*)tex)->tp;
        if (!GR_Texture_Exists((int)tex))
        {
            return;
        }
    }

    Texture* pTex = (Texture*)tex_textures.arr[tex]->tex;
    Result.val = 1.0 / (double)pTex->height;
}

// ============================================================================
// YYGML_shader_set_uniform_i (0x0073f440)
// ============================================================================
void YYGML_shader_set_uniform_i(int argc, YYRValue** arg)
{
    Graphics::Flush();
    if (g_ShaderDirty)
    {
        FlushShader();
    }

    double v1 = 0.0;
    double v2 = 0.0;
    double v3 = 0.0;
    double v4 = 0.0;

    if (argc >= 2) v1 = (double)INT32_RValue(arg[1]);
    if (argc >= 3) v2 = (double)INT32_RValue(arg[2]);
    if (argc >= 4) v3 = (double)INT32_RValue(arg[3]);
    if (argc >= 5) v4 = (double)INT32_RValue(arg[4]);

    int handle = INT32_RValue(arg[0]);
    Shader_Set_Uniform_I(handle, argc - 1, v1, v2, v3, v4);
}

// ============================================================================
// F_Shader_Set_Uniform_I (0x0073f570)
// ============================================================================
void F_Shader_Set_Uniform_I(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;

    Graphics::Flush();
    if (g_ShaderDirty)
    {
        FlushShader();
    }

    double v1 = 0.0;
    double v2 = 0.0;
    double v3 = 0.0;
    double v4 = 0.0;

    if (argc >= 2) v1 = YYGetReal(arg, 1);
    if (argc >= 3) v2 = YYGetReal(arg, 2);
    if (argc >= 4) v3 = YYGetReal(arg, 3);
    if (argc >= 5) v4 = YYGetReal(arg, 4);

    int handle = YYGetInt32(arg, 0);
    Shader_Set_Uniform_I(handle, argc - 1, v1, v2, v3, v4);
}

// ============================================================================
// F_Shader_Set_Uniform_I_Array (0x0073f6d0)
// ============================================================================
void F_Shader_Set_Uniform_I_Array(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    if (arg[1].kind != VALUE_ARRAY)
    {
        Error_Show_Action("Illegal argument type", false);
        return;
    }

    Graphics::Flush();
    if (g_ShaderDirty)
    {
        FlushShader();
    }

    DynamicArrayOfRValue* pArr = arg[1].pRefArray->pArray;
    int count = pArr->length;
    if (count == 0)
    {
        Error_Show_Action("Illegal array count", false);
        return;
    }

    int* pVals = (int*)alloca(sizeof(int) * (size_t)count);
    for (int i = 0; i < count; ++i)
    {
        pVals[i] = YYGetInt32(&pArr->arr[i], 0);
    }

    int handle = YYGetInt32(arg, 0);
    Shader_Set_Uniform_IA(handle, count, pVals);
}

// ============================================================================
// YYGML_shader_set_uniform_f (0x0073f7c0)
// ============================================================================
void YYGML_shader_set_uniform_f(int argc, YYRValue** arg)
{
    Graphics::Flush();
    if (g_ShaderDirty)
    {
        FlushShader();
    }

    double v1 = 0.0;
    double v2 = 0.0;
    double v3 = 0.0;
    double v4 = 0.0;

    if (argc >= 2) v1 = REAL_RValue(arg[1]);
    if (argc >= 3) v2 = REAL_RValue(arg[2]);
    if (argc >= 4) v3 = REAL_RValue(arg[3]);
    if (argc >= 5) v4 = REAL_RValue(arg[4]);

    int handle = INT32_RValue(arg[0]);
    Shader_Set_Uniform_F(handle, argc - 1, v1, v2, v3, v4);
}

// ============================================================================
// F_Shader_Set_Uniform_F (0x0073f940)
// ============================================================================
void F_Shader_Set_Uniform_F(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;

    Graphics::Flush();
    if (g_ShaderDirty)
    {
        FlushShader();
    }

    double v1 = 0.0;
    double v2 = 0.0;
    double v3 = 0.0;
    double v4 = 0.0;

    if (argc >= 2) v1 = YYGetReal(arg, 1);
    if (argc >= 3) v2 = YYGetReal(arg, 2);
    if (argc >= 4) v3 = YYGetReal(arg, 3);
    if (argc >= 5) v4 = YYGetReal(arg, 4);

    int handle = YYGetInt32(arg, 0);
    Shader_Set_Uniform_F(handle, argc - 1, v1, v2, v3, v4);
}

// ============================================================================
// F_Shader_Set_Uniform_F_Array (0x0073faa0)
// ============================================================================
void F_Shader_Set_Uniform_F_Array(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    if (arg[1].kind != VALUE_ARRAY)
    {
        Error_Show_Action("Illegal argument type", false);
        return;
    }

    Graphics::Flush();
    if (g_ShaderDirty)
    {
        FlushShader();
    }

    DynamicArrayOfRValue* pArr = arg[1].pRefArray->pArray;
    int count = pArr->length;
    if (count == 0)
    {
        Error_Show_Action("Illegal array count", false);
        return;
    }

    float* pVals = (float*)alloca(sizeof(float) * (size_t)count);
    for (int i = 0; i < count; ++i)
    {
        pVals[i] = YYGetFloat(&pArr->arr[i], 0);
    }

    int handle = YYGetInt32(arg, 0);
    Shader_Set_Uniform_FA(handle, count, pVals);
}

// ============================================================================
// F_Shader_Set_Uniform_Matrix (0x0073fb90)
// ============================================================================
void F_Shader_Set_Uniform_Matrix(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Graphics::Flush();
    if (g_ShaderDirty)
    {
        FlushShader();
    }

    float mat[16];
    Graphics::GetMatrix(eM_World, mat);
    int handle = YYGetInt32(arg, 0);
    Shader_Set_Uniform_Matrix_N(handle, 1, mat);
}

// ============================================================================
// F_Shader_Set_Uniform_Matrix_Array (0x0073fbf0)
// ============================================================================
void F_Shader_Set_Uniform_Matrix_Array(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    if (arg[1].kind != VALUE_ARRAY)
    {
        Error_Show_Action("Illegal argument type", false);
        return;
    }

    Graphics::Flush();
    if (g_ShaderDirty)
    {
        FlushShader();
    }

    DynamicArrayOfRValue* pArr = arg[1].pRefArray->pArray;
    int rawLen    = pArr->length;
    int numFloats = rawLen & ~15;
    if (numFloats == 0)
    {
        Error_Show_Action("Illegal array count", false);
        return;
    }

    float* pVals = (float*)alloca(sizeof(float) * (size_t)numFloats);
    for (int i = 0; i < numFloats; ++i)
    {
        pVals[i] = YYGetFloat(&pArr->arr[i], 0);
    }

    int handle = YYGetInt32(arg, 0);
    Shader_Set_Uniform_Matrix_N(handle, rawLen >> 4, pVals);
}

// ============================================================================
// F_Shader_Set_Texture (0x0073fcf0)
// ============================================================================
void F_Shader_Set_Texture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    intptr_t tex = YYGetPtrOrInt(arg, 1);
    Graphics::Flush();

    if (!GR_Texture_Exists((int)tex))
    {
        if (tex == -1 || (uintptr_t)tex < (uintptr_t)tex_textures.length)
        {
            Graphics::SetTexture(YYGetInt32(arg, 0), NULL);
            return;
        }

        tex = ((YYTPageEntry*)tex)->tp;
        if (!GR_Texture_Exists((int)tex))
        {
            return;
        }
    }

    void* pTex = tex_textures.arr[tex]->tex;
    Graphics::SetTexture(YYGetInt32(arg, 0), pTex);
}

// ============================================================================
// F_Shaders_Are_Supported (0x0073fd90)
// ============================================================================
void F_Shaders_Are_Supported(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = Graphics::ShadersSupported() ? 1.0 : 0.0;
}

// ============================================================================
// F_Function_Not_Supported (0x0073fdd0)
// ============================================================================
void F_Function_Not_Supported(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
    Error_Show_Action("Function not supported on this platform", false);
}

// ============================================================================
// InitShaderFunctions (0x0073fe10)
// ============================================================================
void InitShaderFunctions()
{
    Function_Add("shader_set",                      F_Shader_Set,                      1, false);
    Function_Add("shader_get_name",                 F_Shader_Get_Name,                 1, false);
    Function_Add("shader_reset",                    F_Shader_Reset,                    1, false);
    Function_Add("shader_current",                  F_Shader_Current,                  0, false);
    Function_Add("shader_get_uniform",              F_Shader_Get_Uniform,              2, false);
    Function_Add("shader_get_sampler_index",        F_Shader_Get_Sampler_Index,        2, false);
    Function_Add("shader_set_uniform_i",            F_Shader_Set_Uniform_I,           -1, false);
    Function_Add("shader_set_uniform_i_array",      F_Shader_Set_Uniform_I_Array,      2, false);
    Function_Add("shader_set_uniform_f",            F_Shader_Set_Uniform_F,           -1, false);
    Function_Add("shader_set_uniform_f_array",      F_Shader_Set_Uniform_F_Array,      2, false);
    Function_Add("shader_set_uniform_matrix",       F_Shader_Set_Uniform_Matrix,       1, false);
    Function_Add("shader_set_uniform_matrix_array", F_Shader_Set_Uniform_Matrix_Array, 2, false);
    Function_Add("shader_is_compiled",              F_Shader_Is_Compiled,              1, false);
    Function_Add("shaders_are_supported",           F_Shaders_Are_Supported,           0, false);
    Function_Add("texture_set_stage",               F_Shader_Set_Texture,              2, false);
    Function_Add("texture_get_texel_width",         F_Texture_Get_Texel_Width,         1, false);
    Function_Add("texture_get_texel_height",        F_Texture_Get_Texel_Height,        1, false);
}
