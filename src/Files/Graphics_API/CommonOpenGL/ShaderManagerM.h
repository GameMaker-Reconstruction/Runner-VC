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

#include "Files/Vertex/Vertex_Class.h"

// ============================================================================
// GLSL Uniform Reflection Entry (sizeof == 28)
// ============================================================================

class GLSLUniformInfo
{
public:
    char*  m_pName;
    int    m_UniformIndex;
    GLenum m_Type;
    int    m_Columns;
    int    m_Rows;
    int    m_TypeElements;
    int    m_Elements;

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

// ============================================================================
// GLSL Sampler Binding Entry (sizeof == 12)
// ============================================================================

class GLSLSamplerInfo
{
public:
    char* m_pName;
    int   m_UniformIndex;
    int   m_StageIndex;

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

// ============================================================================
// Compiled GLSL Shader Program Wrapper (sizeof == 128)
// ============================================================================

class GLSLShader
{
public:
    GLuint           m_vertexShader;
    GLuint           m_pixelShader;
    GLuint           m_programObject;
    char*            m_vertexShaderSrc;
    char*            m_pixelShaderSrc;
    GLSLSamplerInfo* m_pSamplers;
    int              m_nNumSamplers;
    GLint            position_attrib;
    GLint            normal_attrib;
    GLint            texcoord_attrib;
    GLint            colour_attrib;
    int*             m_pAttribIndices;
    int              m_nNumAttribIndices;
    yyVertexUsage*   m_pAttribSemantics;
    int*             m_pAttribSemanticIndices;
    GLint            matrices_uniform;
    GLint            sampler_uniform;
    GLint            lightenable_uniform;
    GLint            vsfogenable_uniform;
    GLint            fogstart_uniform;
    GLint            rcpfogrange_uniform;
    GLint            psfogenable_uniform;
    GLint            fogcol_uniform;
    GLint            alphatestenable_uniform;
    GLint            alpharef_uniform;
    GLint            ambientcol_uniform;
    GLint            dirLights_dir_uniform;
    GLint            dirLights_diffusecol_uniform;
    GLint            pointLights_posrange_uniform;
    GLint            pointLights_diffusecol_uniform;
    GLSLUniformInfo* m_pUniforms;
    int              m_nNumUniforms;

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

// ============================================================================
// Dynamic Array of GLSLShader Pointers (sizeof == 8)
// ============================================================================

struct DynamicArrayOfShaders
{
    int          length;
    GLSLShader** arr;
};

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
