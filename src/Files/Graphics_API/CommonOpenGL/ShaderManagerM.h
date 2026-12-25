#ifndef __SHADER_MANAGER_M_H__
#define __SHADER_MANAGER_M_H__

// ============================================================================
// Files/Graphics_API/CommonOpenGL/ShaderManagerM.h
// Defines GLSL shader metadata classes (GLSLUniformInfo, GLSLSamplerInfo,
// GLSLShader, DynamicArrayOfShaders), shader manager APIs, and built-in
// GLSL shader source globals.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES 1
#endif
#include <GL/gl.h>
#include <GL/glext.h>

#include "Files/Vertex/Vertex_Class.h"

// ============================================================================
// GLSL Uniform Reflection Entry (sizeof == 28)
// ============================================================================

class GLSLUniformInfo
{
public:
    /* +0x0000 */ char*  m_pName;
    /* +0x0004 */ int    m_UniformIndex;
    /* +0x0008 */ GLenum m_Type;
    /* +0x000c */ int    m_Columns;
    /* +0x0010 */ int    m_Rows;
    /* +0x0014 */ int    m_TypeElements;
    /* +0x0018 */ int    m_Elements;

    GLSLUniformInfo()
    {
        m_pName        = NULL;
        m_UniformIndex = -1;
        m_Type         = GL_FLOAT_VEC4;
        m_Columns      = 4;
        m_Rows         = 1;
        m_TypeElements = 4;
        m_Elements     = 1;
    }

    ~GLSLUniformInfo()
    {
        MemoryManager::Free(m_pName);
    }
};

YY_LAYOUT_ASSERT(sizeof(GLSLUniformInfo) == 28, "GLSLUniformInfo size mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLUniformInfo, m_pName)        == 0x00, "GLSLUniformInfo::m_pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLUniformInfo, m_UniformIndex) == 0x04, "GLSLUniformInfo::m_UniformIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLUniformInfo, m_Type)         == 0x08, "GLSLUniformInfo::m_Type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLUniformInfo, m_Columns)      == 0x0c, "GLSLUniformInfo::m_Columns offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLUniformInfo, m_Rows)         == 0x10, "GLSLUniformInfo::m_Rows offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLUniformInfo, m_TypeElements) == 0x14, "GLSLUniformInfo::m_TypeElements offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLUniformInfo, m_Elements)     == 0x18, "GLSLUniformInfo::m_Elements offset mismatch");

// ============================================================================
// GLSL Sampler Binding Entry (sizeof == 12)
// ============================================================================

class GLSLSamplerInfo
{
public:
    /* +0x0000 */ char* m_pName;
    /* +0x0004 */ int   m_UniformIndex;
    /* +0x0008 */ int   m_StageIndex;

    GLSLSamplerInfo()
    {
        m_pName        = NULL;
        m_UniformIndex = -1;
        m_StageIndex   = 0;
    }

    ~GLSLSamplerInfo()
    {
        MemoryManager::Free(m_pName);
    }
};

YY_LAYOUT_ASSERT(sizeof(GLSLSamplerInfo) == 12, "GLSLSamplerInfo size mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLSamplerInfo, m_pName)        == 0x00, "GLSLSamplerInfo::m_pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLSamplerInfo, m_UniformIndex) == 0x04, "GLSLSamplerInfo::m_UniformIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLSamplerInfo, m_StageIndex)   == 0x08, "GLSLSamplerInfo::m_StageIndex offset mismatch");

// ============================================================================
// Compiled GLSL Shader Program Wrapper (sizeof == 128)
// ============================================================================

class GLSLShader
{
public:
    /* +0x0000 */ GLuint           m_vertexShader;
    /* +0x0004 */ GLuint           m_pixelShader;
    /* +0x0008 */ GLuint           m_programObject;
    /* +0x000c */ char*            m_vertexShaderSrc;
    /* +0x0010 */ char*            m_pixelShaderSrc;
    /* +0x0014 */ GLSLSamplerInfo* m_pSamplers;
    /* +0x0018 */ int              m_nNumSamplers;
    /* +0x001c */ GLint            position_attrib;
    /* +0x0020 */ GLint            normal_attrib;
    /* +0x0024 */ GLint            texcoord_attrib;
    /* +0x0028 */ GLint            colour_attrib;
    /* +0x002c */ int*             m_pAttribIndices;
    /* +0x0030 */ int              m_nNumAttribIndices;
    /* +0x0034 */ yyVertexUsage*   m_pAttribSemantics;
    /* +0x0038 */ int*             m_pAttribSemanticIndices;
    /* +0x003c */ GLint            matrices_uniform;
    /* +0x0040 */ GLint            sampler_uniform;
    /* +0x0044 */ GLint            lightenable_uniform;
    /* +0x0048 */ GLint            vsfogenable_uniform;
    /* +0x004c */ GLint            fogstart_uniform;
    /* +0x0050 */ GLint            rcpfogrange_uniform;
    /* +0x0054 */ GLint            psfogenable_uniform;
    /* +0x0058 */ GLint            fogcol_uniform;
    /* +0x005c */ GLint            alphatestenable_uniform;
    /* +0x0060 */ GLint            alpharef_uniform;
    /* +0x0064 */ GLint            ambientcol_uniform;
    /* +0x0068 */ GLint            dirLights_dir_uniform;
    /* +0x006c */ GLint            dirLights_diffusecol_uniform;
    /* +0x0070 */ GLint            pointLights_posrange_uniform;
    /* +0x0074 */ GLint            pointLights_diffusecol_uniform;
    /* +0x0078 */ GLSLUniformInfo* m_pUniforms;
    /* +0x007c */ int              m_nNumUniforms;

    GLSLShader()
    {
        m_vertexShader                 = 0;
        m_pixelShader                  = 0;
        m_programObject                = 0;
        m_vertexShaderSrc              = NULL;
        m_pixelShaderSrc               = NULL;
        m_pSamplers                    = NULL;
        m_nNumSamplers                 = 0;
        position_attrib                = -1;
        normal_attrib                  = -1;
        texcoord_attrib                = -1;
        colour_attrib                  = -1;
        m_pAttribIndices               = NULL;
        m_nNumAttribIndices            = 0;
        m_pAttribSemantics             = NULL;
        m_pAttribSemanticIndices       = NULL;
        matrices_uniform               = -1;
        sampler_uniform                = -1;
        lightenable_uniform            = -1;
        vsfogenable_uniform            = -1;
        fogstart_uniform               = -1;
        rcpfogrange_uniform            = -1;
        psfogenable_uniform            = -1;
        fogcol_uniform                 = -1;
        alphatestenable_uniform        = -1;
        alpharef_uniform               = -1;
        ambientcol_uniform             = -1;
        dirLights_dir_uniform          = -1;
        dirLights_diffusecol_uniform   = -1;
        pointLights_posrange_uniform   = -1;
        pointLights_diffusecol_uniform = -1;
        m_pUniforms                    = NULL;
        m_nNumUniforms                 = 0;
    }

    ~GLSLShader()
    {
        if (m_programObject != (GLuint)-1)
            glDeleteProgram(m_programObject);
        if (m_vertexShader != (GLuint)-1)
            glDeleteShader(m_vertexShader);
        if (m_pixelShader != (GLuint)-1)
            glDeleteShader(m_pixelShader);
        if (m_vertexShaderSrc != NULL)
            MemoryManager::Free(m_vertexShaderSrc);
        if (m_pixelShaderSrc != NULL)
            MemoryManager::Free(m_pixelShaderSrc);
        if (m_pSamplers != NULL)
        {
            delete[] m_pSamplers;
            m_pSamplers = NULL;
        }
        if (m_pAttribIndices != NULL)
        {
            delete[] m_pAttribIndices;
            m_pAttribIndices = NULL;
        }
        if (m_pAttribSemantics != NULL)
        {
            delete[] m_pAttribSemantics;
            m_pAttribSemantics = NULL;
        }
        if (m_pAttribSemanticIndices != NULL)
        {
            delete[] m_pAttribSemanticIndices;
            m_pAttribSemanticIndices = NULL;
        }
        if (m_pUniforms != NULL)
        {
            delete[] m_pUniforms;
            m_pUniforms = NULL;
        }
    }

    void Flush()
    {
        if (m_programObject != (GLuint)-1)
        {
            glDeleteProgram(m_programObject);
            m_programObject = (GLuint)-1;
        }
        if (m_vertexShader != (GLuint)-1)
        {
            glDeleteShader(m_vertexShader);
            m_vertexShader = (GLuint)-1;
        }
        if (m_pixelShader != (GLuint)-1)
        {
            glDeleteShader(m_pixelShader);
            m_pixelShader = (GLuint)-1;
        }
    }

    bool IsValid() const
    {
        return (m_programObject != (GLuint)-1) && (m_programObject != 0);
    }
};

YY_LAYOUT_ASSERT(sizeof(GLSLShader) == 128, "GLSLShader size mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_vertexShader)                 == 0x00, "GLSLShader::m_vertexShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_pixelShader)                  == 0x04, "GLSLShader::m_pixelShader offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_programObject)                == 0x08, "GLSLShader::m_programObject offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_vertexShaderSrc)              == 0x0c, "GLSLShader::m_vertexShaderSrc offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_pixelShaderSrc)               == 0x10, "GLSLShader::m_pixelShaderSrc offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_pSamplers)                    == 0x14, "GLSLShader::m_pSamplers offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_nNumSamplers)                 == 0x18, "GLSLShader::m_nNumSamplers offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, position_attrib)                == 0x1c, "GLSLShader::position_attrib offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_pAttribIndices)               == 0x2c, "GLSLShader::m_pAttribIndices offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_pAttribSemantics)             == 0x34, "GLSLShader::m_pAttribSemantics offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, matrices_uniform)               == 0x3c, "GLSLShader::matrices_uniform offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, ambientcol_uniform)             == 0x64, "GLSLShader::ambientcol_uniform offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_pUniforms)                    == 0x78, "GLSLShader::m_pUniforms offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GLSLShader, m_nNumUniforms)                 == 0x7c, "GLSLShader::m_nNumUniforms offset mismatch");

// ============================================================================
// Dynamic Array of GLSLShader Pointers (sizeof == 8)
// ============================================================================

struct DynamicArrayOfShaders
{
    /* +0x0000 */ int          length;
    /* +0x0004 */ GLSLShader** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfShaders) == 8, "DynamicArrayOfShaders size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfShaders, length) == 0x00, "DynamicArrayOfShaders::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfShaders, arr)    == 0x04, "DynamicArrayOfShaders::arr offset mismatch");

// ============================================================================
// Shader Manager Globals & Function Declarations
// ============================================================================

extern DynamicArrayOfShaders g_Shaders;
extern int                   g_ActiveUserShaderM;
extern int                   g_NextActiveUserShaderM;
extern bool                  g_ShaderDirtyM;

void        InitShaderManagerResources();
void        FreeShaderManagerResources();
void        DeleteShaderManagerResources();
void        SetupErrorString(char** _pOutput, char* _pInput);
GLuint      LoadShader(GLenum _type, const char* _shaderSrc, char** _pErrorOutput);
int         GetColumnsFromType(GLenum _type);
int         GetRowsFromType(GLenum _type);
void        InitialiseUniforms(GLSLShader* _shader);
void        InitialisePreParsedAttribs(GLSLShader* _shader, int _numPreParsedAttribs, char** _pPreParsedAttribList);
bool        Shader_Build(GLSLShader* _shader, char** _pErrorOutput, bool* _pErrorInFragShader, int _numPreParsedAttribs, char** _pPreParsedAttribList);
GLSLShader* Shader_Setup(char* _vertexShaderSrc, char* _pixelShaderSrc, char** _pErrorOutput, bool* _pErrorInFragShader, int _numPreParsedAttribs, char** _pPreParsedAttribList);
int         Shader_Add(char* _vertexShaderSrc, char* _pixelShaderSrc, char** _pErrorOutput, bool* _pErrorInFragShader, int _numPreParsedAttribs, char** _pPreParsedAttribList);
char*       LoadFile(char* _fname, int& _size);
int         Shader_Load(char* _vertexShaderFile, char* _pixelShaderFile);
void        Shader_Reload(int _index);
GLSLShader* Shader_Get(int _index);
void        Shader_Flush_All();
void        Shader_Reload_All();
void        Shader_Commit();
void        Shader_SetM(int _index);
void        Shader_Set_Uniform_F(int _handle, int _dims, int _count, float* _vals);
void        Shader_Set_Uniform_I(int _handle, int _dims, int _count, int* _vals);
void        Shader_Set_Uniform_Matrix(int _handle, int _dims, int _count, float* _vals);
void        Shader_Set_Texture(int _stage, void* _texture);

// ============================================================================
// Built-In GLSL Shader Source Globals
// (Defined verbatim in PixelShaderSource.cpp & VertexShaderSource.cpp)
// ============================================================================

extern char PS_Preamble_GLES[];
extern char PS_Preamble_GL[];
extern char PS_Common[];
extern char SV_PixelShader[];
extern char SVN_PixelShader[];
extern char SVN_Lit_PixelShader[];
extern char SVS_PixelShader[];

extern char VS_Preamble_GLES[];
extern char VS_Preamble_GL[];
extern char VS_Common[];
extern char SV_VertexShader[];
extern char SVN_VertexShader[];
extern char SVN_Lit_VertexShader[];
extern char SVS_VertexShader[];

#endif // __SHADER_MANAGER_M_H__
