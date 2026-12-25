#ifndef __SHADER_MAIN_H__
#define __SHADER_MAIN_H__

// ============================================================================
// Files/Shader/Shader_Main.h
// Global shader resource table, active user shader state, WAD SHDR chunk
// loader, and GML shader_* / texture_* built-in function declarations.
// ============================================================================

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Shader/Shader_Class.h"

class CInstance;

// Global shader state (defined in Files/Shader/Shader_Main.cpp)
extern int      g_ShaderTotal;
extern Shader** g_ShaderArray;
extern Shader*  g_ActiveUserShader;
extern Shader*  g_NextActiveUserShader;
extern bool     g_ShaderDirty;

// Shader resource management & state synchronization
Shader* GetShader(int _index);
bool    ShaderExists(int _index);
int     Shader_Find(String _name);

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
    uint32* _pAttributeNames);

void FlushShader();
bool Shader_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
void Shader_Set(Shader* _pShader);

void InitShaderFunctions();

// GML built-in shader_* and texture_* routines
void F_Shader_Set(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Get_Name(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Is_Compiled(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Reset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Current(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Get_Uniform(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Get_Sampler_Index(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Texture_Get_Texel_Width(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Texture_Get_Texel_Height(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Set_Uniform_I(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Set_Uniform_I_Array(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Set_Uniform_F(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Set_Uniform_F_Array(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Set_Uniform_Matrix(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Set_Uniform_Matrix_Array(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shader_Set_Texture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Shaders_Are_Supported(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_Function_Not_Supported(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

#endif // __SHADER_MAIN_H__
