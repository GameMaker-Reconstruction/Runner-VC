// ============================================================================
// Files/Graphics_API/Win32/ShaderM.cpp
// Direct3D 9 HLSL shader compilation, constant-table reflection, active shader
// selection, and uniform upload routines (scalars, arrays, and matrices).
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <malloc.h>
#include <stddef.h>
#include <string.h>
#include <d3d9.h>
#include <d3dx9.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Error.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Shader/Shader_Class.h"

// ============================================================================
// External Direct3D 9 & Runtime Error Globals
// ============================================================================

extern LPDIRECT3DDEVICE9 GR_D3D_Device;
extern char*             g_ShaderErrorName;
extern bool              g_ShaderVorP;
extern int               Current_Event_Type;

// ============================================================================
// Reflected Constant Descriptor (sizeof == 48)
// ============================================================================

struct ShaderVariable
{
    /* +0x0000 */ char*               m_pName;
    /* +0x0004 */ D3DXHANDLE          m_Handle;
    /* +0x0008 */ bool                m_bVertexShader;
    /* +0x000c */ UINT                m_RegisterIndex;
    /* +0x0010 */ UINT                m_RegisterCount;
    /* +0x0014 */ D3DXPARAMETER_CLASS m_Class;
    /* +0x0018 */ D3DXPARAMETER_TYPE  m_Type;
    /* +0x001c */ UINT                m_Bytes;
    /* +0x0020 */ UINT                m_Columns;
    /* +0x0024 */ UINT                m_Rows;
    /* +0x0028 */ UINT                m_TypeElements;
    /* +0x002c */ UINT                m_Elements;
};

YY_LAYOUT_ASSERT(sizeof(ShaderVariable) == 48, "ShaderVariable size mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_pName)         == 0x00, "ShaderVariable::m_pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_Handle)        == 0x04, "ShaderVariable::m_Handle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_bVertexShader) == 0x08, "ShaderVariable::m_bVertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_RegisterIndex) == 0x0c, "ShaderVariable::m_RegisterIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_RegisterCount) == 0x10, "ShaderVariable::m_RegisterCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_Class)         == 0x14, "ShaderVariable::m_Class offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_Type)          == 0x18, "ShaderVariable::m_Type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_Bytes)         == 0x1c, "ShaderVariable::m_Bytes offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_Columns)       == 0x20, "ShaderVariable::m_Columns offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_Rows)          == 0x24, "ShaderVariable::m_Rows offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_TypeElements)  == 0x28, "ShaderVariable::m_TypeElements offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ShaderVariable, m_Elements)      == 0x2c, "ShaderVariable::m_Elements offset mismatch");

// ============================================================================
// Native Direct3D 9 Shader Pair & Constant Table Wrapper (sizeof == 24)
// ============================================================================

class NativeShaderClass
{
public:
    /* +0x0000 */ IDirect3DVertexShader9* m_pVertexShader;
    /* +0x0004 */ LPD3DXCONSTANTTABLE     m_pVertexConstants;
    /* +0x0008 */ IDirect3DPixelShader9*  m_pPixelShader;
    /* +0x000c */ LPD3DXCONSTANTTABLE     m_pPixelConstants;
    /* +0x0010 */ ShaderVariable*         m_pVariables;
    /* +0x0014 */ int                     m_NumVariables;

    NativeShaderClass();
    ~NativeShaderClass();
};

YY_LAYOUT_ASSERT(sizeof(NativeShaderClass) == 24, "NativeShaderClass size mismatch");
YY_LAYOUT_ASSERT(offsetof(NativeShaderClass, m_pVertexShader)    == 0x00, "NativeShaderClass::m_pVertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(NativeShaderClass, m_pVertexConstants) == 0x04, "NativeShaderClass::m_pVertexConstants offset mismatch");
YY_LAYOUT_ASSERT(offsetof(NativeShaderClass, m_pPixelShader)     == 0x08, "NativeShaderClass::m_pPixelShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(NativeShaderClass, m_pPixelConstants)  == 0x0c, "NativeShaderClass::m_pPixelConstants offset mismatch");
YY_LAYOUT_ASSERT(offsetof(NativeShaderClass, m_pVariables)       == 0x10, "NativeShaderClass::m_pVariables offset mismatch");
YY_LAYOUT_ASSERT(offsetof(NativeShaderClass, m_NumVariables)     == 0x14, "NativeShaderClass::m_NumVariables offset mismatch");

// ============================================================================
// File-Scope Globals
// ============================================================================

char    TempStringBuffer[1024];
Shader* g_pCurrentShaderM = NULL;

// ============================================================================
// NativeShaderClass Constructor & Destructor
// ============================================================================

NativeShaderClass::NativeShaderClass()
{
    m_pVertexShader    = NULL;
    m_pVertexConstants = NULL;
    m_pPixelShader     = NULL;
    m_pPixelConstants  = NULL;
    m_pVariables       = NULL;
    m_NumVariables     = 0;
}

NativeShaderClass::~NativeShaderClass()
{
    if (m_pVertexShader != NULL)
    {
        m_pVertexShader->Release();
    }
    if (m_pVertexConstants != NULL)
    {
        m_pVertexConstants->Release();
    }
    if (m_pPixelShader != NULL)
    {
        m_pPixelShader->Release();
    }
    if (m_pPixelConstants != NULL)
    {
        m_pPixelConstants->Release();
    }
    if (m_pVariables != NULL)
    {
        for (int i = 0; i < m_NumVariables; ++i)
        {
            MemoryManager::Free(m_pVariables[i].m_pName);
        }
        MemoryManager::Free(m_pVariables);
    }
}

// ============================================================================
// Uniform & Sampler Handle Reflection
// ============================================================================

int Shader_Get_Uniform_Handle(Shader* _pShader, const char* _pName)
{
    TempStringBuffer[0] = '_';
    strcpy(&TempStringBuffer[1], _pName);

    NativeShaderClass* pNative = (NativeShaderClass*)_pShader->m_pNativeShader;
    if (pNative == NULL)
    {
        return -1;
    }

    int count = pNative->m_NumVariables;
    for (int i = 0; i < count; ++i)
    {
        if (strcmp(TempStringBuffer, pNative->m_pVariables[i].m_pName) == 0)
        {
            return i;
        }
    }

    for (int i = 0; i < count; ++i)
    {
        if (strcmp(_pName, pNative->m_pVariables[i].m_pName) == 0)
        {
            return i;
        }
    }

    return -1;
}

int Shader_Get_Sampler_Index(Shader* _pShader, const char* _pName)
{
    TempStringBuffer[0] = '_';
    strcpy(&TempStringBuffer[1], _pName);

    NativeShaderClass* pNative = (NativeShaderClass*)_pShader->m_pNativeShader;
    if (pNative == NULL)
    {
        return -1;
    }

    int count = pNative->m_NumVariables;
    for (int i = 0; i < count; ++i)
    {
        if (strcmp(TempStringBuffer, pNative->m_pVariables[i].m_pName) == 0)
        {
            return (int)pNative->m_pVariables[i].m_RegisterIndex;
        }
    }

    for (int i = 0; i < count; ++i)
    {
        if (strcmp(_pName, pNative->m_pVariables[i].m_pName) == 0)
        {
            return (int)pNative->m_pVariables[i].m_RegisterIndex;
        }
    }

    return -1;
}

void CompileVariableList(Shader* _pShader)
{
    NativeShaderClass* pNative = (NativeShaderClass*)_pShader->m_pNativeShader;
    int total = 0;

    LPD3DXCONSTANTTABLE pVConst = pNative->m_pVertexConstants;
    for (UINT i = 0; pVConst->GetConstant(NULL, i) != NULL; ++i)
    {
        ++total;
    }

    LPD3DXCONSTANTTABLE pPConst = pNative->m_pPixelConstants;
    for (UINT i = 0; pPConst->GetConstant(NULL, i) != NULL; ++i)
    {
        ++total;
    }

    pNative->m_pVariables   = (ShaderVariable*)MemoryManager::Alloc(sizeof(ShaderVariable) * (size_t)total, __FILE__, __LINE__, true);
    pNative->m_NumVariables = total;

    D3DXCONSTANT_DESC pStorage[16];
    int varIndex = 0;

    UINT idx = 0;
    D3DXHANDLE hConst = pVConst->GetConstant(NULL, 0);
    while (hConst != NULL)
    {
        UINT CC = 16;
        pVConst->GetConstantDesc(hConst, pStorage, &CC);

        ShaderVariable* pVar = &pNative->m_pVariables[varIndex];
        pVar->m_bVertexShader = true;
        pVar->m_Handle        = hConst;
        pVar->m_pName         = (char*)MemoryManager::Alloc(strlen(pStorage[0].Name) + 1, __FILE__, __LINE__, true);
        strcpy(pVar->m_pName, pStorage[0].Name);
        pVar->m_RegisterIndex = pStorage[0].RegisterIndex;
        pVar->m_RegisterCount = pStorage[0].RegisterCount;
        pVar->m_Class         = pStorage[0].Class;
        pVar->m_Type          = pStorage[0].Type;
        pVar->m_Bytes         = pStorage[0].Bytes;
        pVar->m_Columns       = pStorage[0].Columns;
        pVar->m_Rows          = pStorage[0].Rows;
        pVar->m_TypeElements  = pStorage[0].Rows * pStorage[0].Columns;
        pVar->m_Elements      = pStorage[0].Elements;

        ++varIndex;
        ++idx;
        hConst = pVConst->GetConstant(NULL, idx);
    }

    idx = 0;
    hConst = pPConst->GetConstant(NULL, 0);
    while (hConst != NULL)
    {
        UINT CC = 16;
        pPConst->GetConstantDesc(hConst, pStorage, &CC);

        ShaderVariable* pVar = &pNative->m_pVariables[varIndex];
        pVar->m_bVertexShader = false;
        pVar->m_Handle        = hConst;
        pVar->m_pName         = (char*)MemoryManager::Alloc(strlen(pStorage[0].Name) + 1, __FILE__, __LINE__, true);
        strcpy(pVar->m_pName, pStorage[0].Name);
        pVar->m_RegisterIndex = pStorage[0].RegisterIndex;
        pVar->m_RegisterCount = pStorage[0].RegisterCount;
        pVar->m_Class         = pStorage[0].Class;
        pVar->m_Type          = pStorage[0].Type;
        pVar->m_Bytes         = pStorage[0].Bytes;
        pVar->m_Columns       = pStorage[0].Columns;
        pVar->m_Rows          = pStorage[0].Rows;
        pVar->m_TypeElements  = pStorage[0].Rows * pStorage[0].Columns;
        pVar->m_Elements      = pStorage[0].Elements;

        ++varIndex;
        ++idx;
        hConst = pPConst->GetConstant(NULL, idx);
    }

    _pShader->m_DefaultTextureStage = Shader_Get_Sampler_Index(_pShader, "gm_BaseTexture");
    _pShader->m_Matrices            = Shader_Get_Uniform_Handle(_pShader, "gm_Matrices");
    _pShader->m_LightDir            = Shader_Get_Uniform_Handle(_pShader, "gm_Lights_Direction");
    _pShader->m_LightPosR           = Shader_Get_Uniform_Handle(_pShader, "gm_Lights_PosRange");
    _pShader->m_LightColour         = Shader_Get_Uniform_Handle(_pShader, "gm_Lights_Colour");
    _pShader->m_LightAmbient        = Shader_Get_Uniform_Handle(_pShader, "gm_AmbientColour");
    _pShader->m_LightEnabled        = Shader_Get_Uniform_Handle(_pShader, "gm_LightingEnabled");
}

// ============================================================================
// Active Shader Binding
// ============================================================================

void SetShader(Shader* _pShader)
{
    g_pCurrentShaderM = _pShader;
    if (_pShader != NULL)
    {
        if (_pShader->m_pErrors != NULL)
        {
            g_ShaderErrorName  = _pShader->m_pName;
            g_ShaderVorP       = _pShader->m_pVoPError;
            Current_Event_Type = -1;
            Error_Show_Action(_pShader->m_pErrors, true);
        }
        else
        {
            NativeShaderClass* pNative = (NativeShaderClass*)_pShader->m_pNativeShader;
            GR_D3D_Device->SetVertexShader(pNative->m_pVertexShader);
            GR_D3D_Device->SetPixelShader(pNative->m_pPixelShader);
        }
    }
    else
    {
        GR_D3D_Device->SetVertexShader(NULL);
        GR_D3D_Device->SetPixelShader(NULL);
    }
}

// ============================================================================
// Uniform Upload Routines
// ============================================================================

bool Shader_Set_Uniform_B(int _handle, int _count, double _arg1, double _arg2, double _arg3, double _arg4)
{
    if ((_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    NativeShaderClass* pNative = (NativeShaderClass*)g_ActiveUserShader->m_pNativeShader;
    if ((pNative == NULL) || (_handle >= pNative->m_NumVariables))
    {
        return false;
    }

    ShaderVariable* pVar = &pNative->m_pVariables[_handle];
    BOOL vec[4];
    vec[0] = (BOOL)(int)_arg1;
    vec[1] = 0;
    vec[2] = 0;
    vec[3] = 0;
    if (_count >= 2) vec[1] = (BOOL)(int)_arg2;
    if (_count >= 3) vec[2] = (BOOL)(int)_arg3;
    if (_count >= 4) vec[3] = (BOOL)(int)_arg4;

    if (pVar->m_bVertexShader)
    {
        GR_D3D_Device->SetVertexShaderConstantB(pVar->m_RegisterIndex, vec, pVar->m_RegisterCount);
    }
    else
    {
        GR_D3D_Device->SetPixelShaderConstantB(pVar->m_RegisterIndex, vec, pVar->m_RegisterCount);
    }
    return true;
}

bool Shader_Set_Uniform_I(int _handle, int _count, double _arg1, double _arg2, double _arg3, double _arg4)
{
    if ((_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    NativeShaderClass* pNative = (NativeShaderClass*)g_ActiveUserShader->m_pNativeShader;
    if ((pNative == NULL) || (_handle >= pNative->m_NumVariables))
    {
        return false;
    }

    ShaderVariable* pVar = &pNative->m_pVariables[_handle];
    int vec[4];
    vec[0] = (int)_arg1;
    vec[1] = 0;
    vec[2] = 0;
    vec[3] = 0;
    if (_count >= 2) vec[1] = (int)_arg2;
    if (_count >= 3) vec[2] = (int)_arg3;
    if (_count >= 4) vec[3] = (int)_arg4;

    if (pVar->m_bVertexShader)
    {
        GR_D3D_Device->SetVertexShaderConstantI(pVar->m_RegisterIndex, vec, pVar->m_RegisterCount);
    }
    else
    {
        GR_D3D_Device->SetPixelShaderConstantI(pVar->m_RegisterIndex, vec, pVar->m_RegisterCount);
    }
    return true;
}

bool Shader_Set_Uniform_IA(int _handle, int _count, int* _array)
{
    if ((_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    NativeShaderClass* pNative = (NativeShaderClass*)g_ActiveUserShader->m_pNativeShader;
    if ((pNative == NULL) || (_handle >= pNative->m_NumVariables))
    {
        return false;
    }

    ShaderVariable* pVar = &pNative->m_pVariables[_handle];
    const int* pData = _array;
    UINT regCount    = 0;

    if ((pVar->m_Columns == 4) && (pVar->m_Rows == 1) && ((_count & 3) == 0))
    {
        regCount = (UINT)(_count >> 2);
        if (regCount > pVar->m_RegisterCount)
        {
            regCount = pVar->m_RegisterCount;
        }
    }
    else
    {
        int cols      = (int)pVar->m_Columns;
        int rows      = (int)pVar->m_Rows;
        int typeElems = (int)pVar->m_TypeElements;
        if ((cols <= 0) || (typeElems <= 0))
        {
            return false;
        }

        int numentries   = (_count + typeElems - 1) / typeElems;
        int numregisters = numentries * rows;
        int* temparray   = (int*)_alloca((size_t)numregisters * 4 * sizeof(int));
        memset(temparray, 0, (size_t)numregisters * 4 * sizeof(int));

        int* pSrc = _array;
        int* pDst = temparray;
        int totalRows = (_count + cols - 1) / cols;
        int remaining = _count;
        for (int y = 0; y < totalRows; ++y)
        {
            for (int x = 0; x < cols; ++x)
            {
                if (remaining > 0)
                {
                    *pDst++ = *pSrc++;
                    --remaining;
                }
                else
                {
                    ++pDst;
                }
            }
            pDst += (4 - cols);
        }

        if ((rows > 1) && (rows == cols) && (g_ActiveUserShader->m_ShaderType == eShaderType_GLSLES))
        {
            int* pMat = temparray;
            for (int m = 0; m < numentries; ++m)
            {
                for (int r = 0; r < rows; ++r)
                {
                    for (int c = 0; c <= r; ++c)
                    {
                        int tmp         = pMat[r * 4 + c];
                        pMat[r * 4 + c] = pMat[c * 4 + r];
                        pMat[c * 4 + r] = tmp;
                    }
                }
                pMat += 4 * rows;
            }
        }

        regCount = (UINT)numregisters;
        if (regCount > pVar->m_RegisterCount)
        {
            regCount = pVar->m_RegisterCount;
        }
        pData = temparray;
    }

    if (pVar->m_bVertexShader)
    {
        GR_D3D_Device->SetVertexShaderConstantI(pVar->m_RegisterIndex, pData, regCount);
    }
    else
    {
        GR_D3D_Device->SetPixelShaderConstantI(pVar->m_RegisterIndex, pData, regCount);
    }
    return true;
}

bool Shader_Set_Uniform_FA(int _handle, int _count, float* _array)
{
    if ((_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    NativeShaderClass* pNative = (NativeShaderClass*)g_ActiveUserShader->m_pNativeShader;
    if ((pNative == NULL) || (_handle >= pNative->m_NumVariables))
    {
        return false;
    }

    ShaderVariable* pVar = &pNative->m_pVariables[_handle];
    const float* pData = _array;
    UINT regCount      = 0;

    if ((pVar->m_Columns == 4) && (pVar->m_Rows == 1) && ((_count & 3) == 0))
    {
        regCount = (UINT)(_count >> 2);
        if (regCount > pVar->m_RegisterCount)
        {
            regCount = pVar->m_RegisterCount;
        }
    }
    else
    {
        int cols      = (int)pVar->m_Columns;
        int rows      = (int)pVar->m_Rows;
        int typeElems = (int)pVar->m_TypeElements;
        if ((cols <= 0) || (typeElems <= 0))
        {
            return false;
        }

        int numentries   = (_count + typeElems - 1) / typeElems;
        int numregisters = numentries * rows;
        float* temparray = (float*)_alloca((size_t)numregisters * 4 * sizeof(float));
        memset(temparray, 0, (size_t)numregisters * 4 * sizeof(float));

        float* pSrc = _array;
        float* pDst = temparray;
        int totalRows = (_count + cols - 1) / cols;
        int remaining = _count;
        for (int y = 0; y < totalRows; ++y)
        {
            for (int x = 0; x < cols; ++x)
            {
                if (remaining > 0)
                {
                    *pDst++ = *pSrc++;
                    --remaining;
                }
                else
                {
                    ++pDst;
                }
            }
            pDst += (4 - cols);
        }

        if ((rows > 1) && (rows == cols) && (g_ActiveUserShader->m_ShaderType == eShaderType_GLSLES))
        {
            float* pMat = temparray;
            for (int m = 0; m < numentries; ++m)
            {
                for (int r = 0; r < rows; ++r)
                {
                    for (int c = 0; c <= r; ++c)
                    {
                        float tmp       = pMat[r * 4 + c];
                        pMat[r * 4 + c] = pMat[c * 4 + r];
                        pMat[c * 4 + r] = tmp;
                    }
                }
                pMat += 4 * rows;
            }
        }

        regCount = (UINT)numregisters;
        if (regCount > pVar->m_RegisterCount)
        {
            regCount = pVar->m_RegisterCount;
        }
        pData = temparray;
    }

    if (pVar->m_bVertexShader)
    {
        GR_D3D_Device->SetVertexShaderConstantF(pVar->m_RegisterIndex, pData, regCount);
    }
    else
    {
        GR_D3D_Device->SetPixelShaderConstantF(pVar->m_RegisterIndex, pData, regCount);
    }
    return true;
}

bool Shader_Set_Uniform_F(int _handle, int _count, double _arg1, double _arg2, double _arg3, double _arg4)
{
    if ((_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    NativeShaderClass* pNative = (NativeShaderClass*)g_ActiveUserShader->m_pNativeShader;
    if ((pNative == NULL) || (_handle >= pNative->m_NumVariables))
    {
        return false;
    }

    ShaderVariable* pVar = &pNative->m_pVariables[_handle];
    float vec[4];
    vec[0] = (float)_arg1;
    vec[1] = 0.0f;
    vec[2] = 0.0f;
    vec[3] = 0.0f;
    if (_count >= 2) vec[1] = (float)_arg2;
    if (_count >= 3) vec[2] = (float)_arg3;
    if (_count >= 4) vec[3] = (float)_arg4;

    if (pVar->m_bVertexShader)
    {
        GR_D3D_Device->SetVertexShaderConstantF(pVar->m_RegisterIndex, vec, pVar->m_RegisterCount);
    }
    else
    {
        GR_D3D_Device->SetPixelShaderConstantF(pVar->m_RegisterIndex, vec, pVar->m_RegisterCount);
    }
    return true;
}

bool Shader_Set_Uniform_Matrix(int _handle, float* _pMatrix)
{
    if ((_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    NativeShaderClass* pNative = (NativeShaderClass*)g_ActiveUserShader->m_pNativeShader;
    if ((pNative == NULL) || (_handle >= pNative->m_NumVariables))
    {
        return false;
    }

    ShaderVariable* pVar = &pNative->m_pVariables[_handle];
    const float* pData   = _pMatrix;

    if ((pVar->m_Rows == 4) && (pVar->m_Columns == 4) && (g_ActiveUserShader->m_ShaderType == eShaderType_GLSLES))
    {
        float* temparray = (float*)_alloca(16 * sizeof(float));
        for (int r = 0; r < 4; ++r)
        {
            for (int c = 0; c < 4; ++c)
            {
                temparray[r * 4 + c] = _pMatrix[c * 4 + r];
            }
        }
        pData = temparray;
    }

    if (pVar->m_bVertexShader)
    {
        GR_D3D_Device->SetVertexShaderConstantF(pVar->m_RegisterIndex, pData, pVar->m_RegisterCount);
    }
    else
    {
        GR_D3D_Device->SetPixelShaderConstantF(pVar->m_RegisterIndex, pData, pVar->m_RegisterCount);
    }
    return true;
}

bool Shader_Set_Uniform_Matrix_N(int _handle, int _num, float* _pMatrix)
{
    if ((_handle < 0) || (g_ActiveUserShader == NULL))
    {
        return false;
    }

    NativeShaderClass* pNative = (NativeShaderClass*)g_ActiveUserShader->m_pNativeShader;
    if ((pNative == NULL) || (_handle >= pNative->m_NumVariables))
    {
        return false;
    }

    ShaderVariable* pVar = &pNative->m_pVariables[_handle];
    const float* pData   = _pMatrix;

    if ((pVar->m_Rows == 4) && (pVar->m_Columns == 4) && (g_ActiveUserShader->m_ShaderType == eShaderType_GLSLES))
    {
        float* temparray = (float*)_alloca((size_t)_num * 16 * sizeof(float));
        const float* pSrc = _pMatrix;
        float*       pDst = temparray;
        for (int i = 0; i < _num; ++i)
        {
            for (int r = 0; r < 4; ++r)
            {
                for (int c = 0; c < 4; ++c)
                {
                    pDst[r * 4 + c] = pSrc[c * 4 + r];
                }
            }
            pSrc += 16;
            pDst += 16;
        }
        pData = temparray;
    }

    UINT regCount = (UINT)(4 * _num);
    if (pVar->m_bVertexShader)
    {
        GR_D3D_Device->SetVertexShaderConstantF(pVar->m_RegisterIndex, pData, regCount);
    }
    else
    {
        GR_D3D_Device->SetPixelShaderConstantF(pVar->m_RegisterIndex, pData, regCount);
    }
    return true;
}

// ============================================================================
// HLSL9 Shader Compilation & Loading
// ============================================================================

bool Shader_Load(Shader* _pShader)
{
    if ((_pShader->m_pHLSL9_VertexShader == NULL) || (_pShader->m_pHLSL9_VertexShader[0] == '\0'))
    {
        return false;
    }
    if ((_pShader->m_pHLSL9_PixelShader == NULL) || (_pShader->m_pHLSL9_PixelShader[0] == '\0'))
    {
        return false;
    }

    LPD3DXBUFFER pCode  = NULL;
    LPD3DXBUFFER pError = NULL;
    NativeShaderClass* pNative = new NativeShaderClass();

    const char* vsProfile = D3DXGetVertexShaderProfile(GR_D3D_Device);
    HRESULT hr = D3DXCompileShader(
        _pShader->m_pHLSL9_VertexShader,
        (UINT)strlen(_pShader->m_pHLSL9_VertexShader),
        NULL,
        NULL,
        "main",
        vsProfile,
        0,
        &pCode,
        &pError,
        &pNative->m_pVertexConstants);

    if (FAILED(hr) || (pError != NULL))
    {
        char* pErrStr = NULL;
        if (pError != NULL)
        {
            const char* pMsg = (const char*)pError->GetBufferPointer();
            pErrStr = (char*)MemoryManager::Alloc(strlen(pMsg) + 1, __FILE__, __LINE__, true);
            strcpy(pErrStr, pMsg);
            dbg_csol.Output("Error in vertex shader \"%s\":\n\n %s\n", _pShader->m_pName, pMsg);
            pError->Release();
            if (pCode != NULL)
            {
                pCode->Release();
            }
            delete pNative;
        }
        else
        {
            pErrStr = (char*)YYStrDup("D3DXCompile failed - result\n");
            delete pNative;
        }
        _pShader->m_pErrors   = pErrStr;
        _pShader->m_pVoPError = false;
        return false;
    }

    GR_D3D_Device->CreateVertexShader((const DWORD*)pCode->GetBufferPointer(), &pNative->m_pVertexShader);
    pCode->Release();
    pCode  = NULL;
    pError = NULL;

    const char* psProfile = D3DXGetPixelShaderProfile(GR_D3D_Device);
    hr = D3DXCompileShader(
        _pShader->m_pHLSL9_PixelShader,
        (UINT)strlen(_pShader->m_pHLSL9_PixelShader),
        NULL,
        NULL,
        "main",
        psProfile,
        0,
        &pCode,
        &pError,
        &pNative->m_pPixelConstants);

    if (FAILED(hr) || (pError != NULL))
    {
        char* pErrStr = NULL;
        if (pError != NULL)
        {
            const char* pMsg = (const char*)pError->GetBufferPointer();
            pErrStr = (char*)MemoryManager::Alloc(strlen(pMsg) + 1, __FILE__, __LINE__, true);
            strcpy(pErrStr, pMsg);
            dbg_csol.Output("Error in fragment shader \"%s\"\n\n %s\n", _pShader->m_pName, pMsg);
            pError->Release();
            if (pCode != NULL)
            {
                pCode->Release();
            }
            delete pNative;
        }
        else
        {
            pErrStr = (char*)YYStrDup("D3DXCompile failed - result\n");
            delete pNative;
        }
        _pShader->m_pErrors   = pErrStr;
        _pShader->m_pVoPError = true;
        return false;
    }

    GR_D3D_Device->CreatePixelShader((const DWORD*)pCode->GetBufferPointer(), &pNative->m_pPixelShader);
    pCode->Release();

    _pShader->m_pNativeShader = pNative;
    CompileVariableList(_pShader);
    return true;
}
