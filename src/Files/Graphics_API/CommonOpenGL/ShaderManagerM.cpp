// ============================================================================
// Files/Graphics_API/CommonOpenGL/ShaderManagerM.cpp
// Low-level OpenGL GLSL shader compiler, program linker, active uniform and
// sampler reflection, pre-parsed vertex attribute semantic mapping, shader
// registry management, and uniform upload helpers.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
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
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/IO/LoadSave.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/CommonOpenGL/ShaderManagerM.h"

class CInstance;

// ============================================================================
// External Texture Binding Cache
// ============================================================================

extern Texture* _pLastTexture[8];

// ============================================================================
// File-Scope Globals
// ============================================================================

DynamicArrayOfShaders g_Shaders               = { 0, NULL };
int                   g_ActiveUserShaderM     = -1;
int                   g_NextActiveUserShaderM = -1;
bool                  g_ShaderDirtyM          = false;

// ============================================================================
// Shader Manager Resource Lifecycle
// ============================================================================

void InitShaderManagerResources()
{
    for (int i = 0; i < g_Shaders.length; ++i)
    {
        GLSLShader* pShader = g_Shaders.arr[i];
        if ((pShader != NULL) && (pShader->m_programObject == (GLuint)-1))
        {
            Shader_Build(pShader, NULL, NULL, 0, NULL);
        }
    }

    int active = -1;
    if (g_ActiveUserShaderM != -1)
    {
        if ((g_ActiveUserShaderM >= 0) && (g_ActiveUserShaderM < g_Shaders.length)
            && (g_Shaders.arr[g_ActiveUserShaderM] != NULL))
        {
            glUseProgram(g_Shaders.arr[g_ActiveUserShaderM]->m_programObject);
            active = g_ActiveUserShaderM;
        }
        else
        {
            g_ActiveUserShaderM = -1;
        }
    }

    if (g_NextActiveUserShaderM != active)
    {
        g_ShaderDirtyM          = false;
        g_NextActiveUserShaderM = active;
    }
}

void FreeShaderManagerResources()
{
    glUseProgram(0);
    for (int i = 0; i < g_Shaders.length; ++i)
    {
        GLSLShader* pShader = g_Shaders.arr[i];
        if (pShader != NULL)
        {
            pShader->Flush();
        }
    }
}

void DeleteShaderManagerResources()
{
    for (int i = 0; i < g_Shaders.length; ++i)
    {
        GLSLShader* pShader = g_Shaders.arr[i];
        if (pShader != NULL)
        {
            delete pShader;
        }
    }
    MemoryManager::Free(g_Shaders.arr);
    g_Shaders.arr    = NULL;
    g_Shaders.length = 0;
}

// ============================================================================
// Compilation & Reflection Helpers
// ============================================================================

void SetupErrorString(char** _pOutput, char* _pInput)
{
    if ((_pOutput != NULL) && (_pInput != NULL))
    {
        dbg_csol.Output("Copying error %s\n", _pInput);
        size_t len = strlen(_pInput);
        char* pBuf = (char*)MemoryManager::Alloc(
            len + 1,
            "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
            70,
            true);
        *_pOutput = pBuf;
        strcpy(pBuf, _pInput);
    }
}

GLuint LoadShader(GLenum _type, const char* _shaderSrc, char** _pErrorOutput)
{
    GLuint shader = glCreateShader(_type);
    if (shader == 0)
    {
        SetupErrorString(_pErrorOutput, (char*)"Could not create GL shader object\n");
        return 0;
    }

    const char* pSrc = _shaderSrc;
    glShaderSource(shader, 1, &pSrc, NULL);
    glCompileShader(shader);

    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == 0)
    {
        GLint infoLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen <= 1)
        {
            infoLen = 1024;
        }
        char* infoLog = (char*)malloc((size_t)infoLen);
        glGetShaderInfoLog(shader, infoLen, NULL, infoLog);
        dbg_csol.Output("Error compiling shader:\n%s\n", infoLog);
        dbg_csol.Output("\n%s\n", pSrc);
        SetupErrorString(_pErrorOutput, infoLog);
        free(infoLog);
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

int GetColumnsFromType(GLenum _type)
{
    switch (_type)
    {
        case GL_INT:
        case GL_FLOAT:
        case GL_BOOL:
            return 1;
        case GL_FLOAT_VEC2:
        case GL_INT_VEC2:
        case GL_BOOL_VEC2:
        case GL_FLOAT_MAT2:
            return 2;
        case GL_FLOAT_VEC3:
        case GL_INT_VEC3:
        case GL_BOOL_VEC3:
        case GL_FLOAT_MAT3:
            return 3;
        default:
            return 4;
    }
}

int GetRowsFromType(GLenum _type)
{
    switch (_type)
    {
        case GL_FLOAT_MAT2:
            return 2;
        case GL_FLOAT_MAT3:
            return 3;
        case GL_FLOAT_MAT4:
            return 4;
        default:
            return 1;
    }
}

void InitialiseUniforms(GLSLShader* _shader)
{
    if (_shader == NULL)
    {
        return;
    }

    glUseProgram(_shader->m_programObject);

    GLint totalUniforms = 0;
    glGetProgramiv(_shader->m_programObject, GL_ACTIVE_UNIFORMS, &totalUniforms);

    int numSamplers  = 0;
    int numUniforms  = 0;
    int baseTexIdx   = -1;
    int nextStage    = 0;

    char nameBuf[128];
    for (int i = 0; i < totalUniforms; ++i)
    {
        GLint  size = -1;
        GLenum type = (GLenum)-1;
        glGetActiveUniform(_shader->m_programObject, (GLuint)i, sizeof(nameBuf), NULL, &size, &type, nameBuf);
        if (type != GL_SAMPLER_CUBE)
        {
            if (type == GL_SAMPLER_2D)
                ++numSamplers;
            else
                ++numUniforms;
        }
        if (strcmp(nameBuf, "gm_BaseTexture") == 0)
        {
            nextStage  = 1;
            baseTexIdx = i;
        }
    }

    if (_shader->m_pSamplers != NULL)
    {
        delete[] _shader->m_pSamplers;
        _shader->m_pSamplers = NULL;
    }
    _shader->m_pSamplers = new GLSLSamplerInfo[numSamplers];

    for (int i = 0; i < totalUniforms; ++i)
    {
        GLint   size = -1;
        GLenum  type = (GLenum)-1;
        GLsizei len  = 0;
        glGetActiveUniform(_shader->m_programObject, (GLuint)i, sizeof(nameBuf), &len, &size, &type, nameBuf);
        if (type == GL_SAMPLER_2D)
        {
            int stage = (i == baseTexIdx) ? 0 : nextStage++;
            char* pName = (char*)MemoryManager::Alloc(
                (size_t)(len + 1),
                "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
                70,
                true);
            strcpy(pName, nameBuf);
            _shader->m_pSamplers[stage].m_pName      = pName;
            _shader->m_pSamplers[stage].m_StageIndex = stage;
            GLint loc = glGetUniformLocation(_shader->m_programObject, nameBuf);
            _shader->m_pSamplers[stage].m_UniformIndex = loc;
            glUniform1i(loc, stage);
        }
    }
    _shader->m_nNumSamplers = numSamplers;

    if (_shader->m_pUniforms != NULL)
    {
        delete[] _shader->m_pUniforms;
        _shader->m_pUniforms = NULL;
    }
    _shader->m_pUniforms = new GLSLUniformInfo[numUniforms];

    int uIdx = 0;
    for (int i = 0; i < totalUniforms; ++i)
    {
        GLint   size = -1;
        GLenum  type = GL_FLOAT_VEC4;
        GLsizei len  = 0;
        glGetActiveUniform(_shader->m_programObject, (GLuint)i, sizeof(nameBuf), &len, &size, &type, nameBuf);
        if ((type != GL_SAMPLER_2D) && (type != GL_SAMPLER_CUBE))
        {
            char* pName = (char*)MemoryManager::Alloc(
                (size_t)(len + 1),
                "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
                70,
                true);
            strcpy(pName, nameBuf);

            GLSLUniformInfo& info = _shader->m_pUniforms[uIdx];
            info.m_pName        = pName;
            info.m_UniformIndex = glGetUniformLocation(_shader->m_programObject, nameBuf);
            info.m_Type         = type;
            info.m_Columns      = GetColumnsFromType(type);
            info.m_Rows         = GetRowsFromType(type);
            info.m_TypeElements = info.m_Rows * info.m_Columns;
            info.m_Elements     = size;
            ++uIdx;
        }
    }
    _shader->m_nNumUniforms = numUniforms;

    glUseProgram(0);
}

void InitialisePreParsedAttribs(GLSLShader* _shader, int _numPreParsedAttribs, char** _pPreParsedAttribList)
{
    if ((_shader == NULL) || (_numPreParsedAttribs == 0) || (_pPreParsedAttribList == NULL))
    {
        return;
    }

    if (_shader->m_pAttribIndices != NULL)
    {
        delete[] _shader->m_pAttribIndices;
    }

    _shader->m_pAttribIndices         = new int[_numPreParsedAttribs];
    _shader->m_nNumAttribIndices      = _numPreParsedAttribs;
    _shader->m_pAttribSemantics       = new yyVertexUsage[_numPreParsedAttribs];
    _shader->m_pAttribSemanticIndices = new int[_numPreParsedAttribs];

    int usageCounters[yyVUMaxVertexUsage + 1];
    memset(usageCounters, 0, sizeof(usageCounters));

    for (int i = 0; i < _numPreParsedAttribs; ++i)
    {
        const char* pName = _pPreParsedAttribList[i];
        _shader->m_pAttribIndices[i] = glGetAttribLocation(_shader->m_programObject, pName);

        yyVertexUsage usage = yyVUPOSITION;
        if (strcmp(pName, "in_Position") == 0)
        {
            usage = yyVUPOSITION;
        }
        else if (
            strcmp(pName, "in_Colour") == 0
            || strcmp(pName, "in_Colour0") == 0
            || strcmp(pName, "in_Colour1") == 0
            || strcmp(pName, "in_Colour2") == 0
            || strcmp(pName, "in_Colour3") == 0
            || strcmp(pName, "in_Colour4") == 0
            || strcmp(pName, "in_Colour5") == 0
            || strcmp(pName, "in_Colour6") == 0
            || strcmp(pName, "in_Colour7") == 0
            || strcmp(pName, "in_Colour8") == 0
            || strcmp(pName, "in_Colour9") == 0
            || strcmp(pName, "in_Colour10") == 0
            || strcmp(pName, "in_Colour11") == 0
            || strcmp(pName, "in_Colour12") == 0
            || strcmp(pName, "in_Colour13") == 0
            || strcmp(pName, "in_Colour14") == 0
            || strcmp(pName, "in_Colour15") == 0
            || strcmp(pName, "in_Colour16") == 0
            || strcmp(pName, "in_Color") == 0
            || strcmp(pName, "in_Color0") == 0
            || strcmp(pName, "in_Color1") == 0
            || strcmp(pName, "in_Color2") == 0
            || strcmp(pName, "in_Color3") == 0
            || strcmp(pName, "in_Color4") == 0
            || strcmp(pName, "in_Color5") == 0
            || strcmp(pName, "in_Color6") == 0
            || strcmp(pName, "in_Color7") == 0
            || strcmp(pName, "in_Color8") == 0
            || strcmp(pName, "in_Color9") == 0
            || strcmp(pName, "in_Color10") == 0
            || strcmp(pName, "in_Color11") == 0
            || strcmp(pName, "in_Color12") == 0
            || strcmp(pName, "in_Color13") == 0
            || strcmp(pName, "in_Color14") == 0
            || strcmp(pName, "in_Color15") == 0
            || strcmp(pName, "in_Color16") == 0)
        {
            usage = yyVUCOLOR;
        }
        else if (strcmp(pName, "in_TextureCoord") == 0)
        {
            usage = yyVUTEXCOORD;
        }
        else if (strcmp(pName, "in_Normal") == 0)
        {
            usage = yyVUNORMAL;
        }
        else
        {
            usage = yyVUTEXCOORD;
        }

        _shader->m_pAttribSemantics[i]       = usage;
        _shader->m_pAttribSemanticIndices[i] = usageCounters[usage]++;
    }
}

bool Shader_Build(GLSLShader* _shader, char** _pErrorOutput, bool* _pErrorInFragShader, int _numPreParsedAttribs, char** _pPreParsedAttribList)
{
    if (_shader == NULL)
    {
        return false;
    }

    _shader->m_vertexShader = LoadShader(GL_VERTEX_SHADER, _shader->m_vertexShaderSrc, _pErrorOutput);
    if (_shader->m_vertexShader == 0)
    {
        if (_pErrorInFragShader != NULL)
        {
            *_pErrorInFragShader = false;
        }
        return false;
    }

    _shader->m_pixelShader = LoadShader(GL_FRAGMENT_SHADER, _shader->m_pixelShaderSrc, _pErrorOutput);
    if (_shader->m_pixelShader == 0)
    {
        if (_pErrorInFragShader != NULL)
        {
            *_pErrorInFragShader = true;
        }
        return false;
    }

    _shader->m_programObject = glCreateProgram();
    if (_shader->m_programObject == 0)
    {
        SetupErrorString(_pErrorOutput, (char*)"Could not create GL program object\n");
        if (_pErrorInFragShader != NULL)
        {
            *_pErrorInFragShader = false;
        }
        return false;
    }

    glAttachShader(_shader->m_programObject, _shader->m_vertexShader);
    glAttachShader(_shader->m_programObject, _shader->m_pixelShader);
    glLinkProgram(_shader->m_programObject);

    GLint linked = 0;
    glGetProgramiv(_shader->m_programObject, GL_LINK_STATUS, &linked);
    if (linked == 0)
    {
        GLint infoLen = 0;
        glGetProgramiv(_shader->m_programObject, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen <= 1)
        {
            infoLen = 1024;
        }
        char* infoLog = (char*)malloc((size_t)infoLen);
        glGetProgramInfoLog(_shader->m_programObject, infoLen, NULL, infoLog);
        dbg_csol.Output("Error linking program:\n%s\n", infoLog);
        SetupErrorString(_pErrorOutput, infoLog);
        free(infoLog);
        if (_pErrorInFragShader != NULL)
        {
            *_pErrorInFragShader = false;
        }
        return false;
    }

    _shader->position_attrib                = glGetAttribLocation(_shader->m_programObject, "in_Position");
    _shader->normal_attrib                  = glGetAttribLocation(_shader->m_programObject, "in_Normal");
    _shader->texcoord_attrib                = glGetAttribLocation(_shader->m_programObject, "in_TextureCoord");
    _shader->colour_attrib                  = glGetAttribLocation(_shader->m_programObject, "in_Colour");

    _shader->matrices_uniform               = glGetUniformLocation(_shader->m_programObject, "gm_Matrices");
    _shader->sampler_uniform                = glGetUniformLocation(_shader->m_programObject, "gm_BaseTexture");
    _shader->lightenable_uniform            = glGetUniformLocation(_shader->m_programObject, "gm_LightingEnabled");
    _shader->vsfogenable_uniform            = glGetUniformLocation(_shader->m_programObject, "gm_VS_FogEnabled");
    _shader->fogstart_uniform               = glGetUniformLocation(_shader->m_programObject, "gm_FogStart");
    _shader->rcpfogrange_uniform            = glGetUniformLocation(_shader->m_programObject, "gm_RcpFogRange");
    _shader->psfogenable_uniform            = glGetUniformLocation(_shader->m_programObject, "gm_PS_FogEnabled");
    _shader->fogcol_uniform                 = glGetUniformLocation(_shader->m_programObject, "gm_FogColour");
    _shader->alphatestenable_uniform        = glGetUniformLocation(_shader->m_programObject, "gm_AlphaTestEnabled");
    _shader->alpharef_uniform               = glGetUniformLocation(_shader->m_programObject, "gm_AlphaRefValue");

    _shader->ambientcol_uniform             = glGetUniformLocation(_shader->m_programObject, "u_LightEnv.ambientcol");
    _shader->dirLights_dir_uniform          = glGetUniformLocation(_shader->m_programObject, "u_LightEnv.m_dirLights_dir");
    _shader->dirLights_diffusecol_uniform   = glGetUniformLocation(_shader->m_programObject, "u_LightEnv.m_dirLights_diffusecol");
    _shader->pointLights_posrange_uniform   = glGetUniformLocation(_shader->m_programObject, "u_LightEnv.m_pointLights_posrange");
    _shader->pointLights_diffusecol_uniform = glGetUniformLocation(_shader->m_programObject, "u_LightEnv.m_pointLights_diffusecol");

    InitialiseUniforms(_shader);
    if ((_numPreParsedAttribs > 0) && (_pPreParsedAttribList != NULL))
    {
        InitialisePreParsedAttribs(_shader, _numPreParsedAttribs, _pPreParsedAttribList);
    }

    return true;
}

GLSLShader* Shader_Setup(char* _vertexShaderSrc, char* _pixelShaderSrc, char** _pErrorOutput, bool* _pErrorInFragShader, int _numPreParsedAttribs, char** _pPreParsedAttribList)
{
    if ((_vertexShaderSrc == NULL) || (_pixelShaderSrc == NULL))
    {
        return NULL;
    }

    GLSLShader* pShader = new GLSLShader();

    size_t vsLen = strlen(_vertexShaderSrc);
    pShader->m_vertexShaderSrc = (char*)MemoryManager::Alloc(
        vsLen + 1,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);
    memcpy(pShader->m_vertexShaderSrc, _vertexShaderSrc, vsLen + 1);

    size_t psLen = strlen(_pixelShaderSrc);
    pShader->m_pixelShaderSrc = (char*)MemoryManager::Alloc(
        psLen + 1,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);
    memcpy(pShader->m_pixelShaderSrc, _pixelShaderSrc, psLen + 1);

    if (!Shader_Build(pShader, _pErrorOutput, _pErrorInFragShader, _numPreParsedAttribs, _pPreParsedAttribList))
    {
        delete pShader;
        return NULL;
    }

    return pShader;
}

int Shader_Add(char* _vertexShaderSrc, char* _pixelShaderSrc, char** _pErrorOutput, bool* _pErrorInFragShader, int _numPreParsedAttribs, char** _pPreParsedAttribList)
{
    GLSLShader* pShader = Shader_Setup(
        _vertexShaderSrc,
        _pixelShaderSrc,
        _pErrorOutput,
        _pErrorInFragShader,
        _numPreParsedAttribs,
        _pPreParsedAttribList);
    if (pShader == NULL)
    {
        return -1;
    }

    int idx = g_Shaders.length++;
    MemoryManager::SetLength((void**)&g_Shaders.arr, sizeof(GLSLShader*) * (idx + 1));
    g_Shaders.arr[idx] = pShader;
    return idx;
}

char* LoadFile(char* _fname, int& _size)
{
    _size = 0;
    if (LoadSave::SaveFileExists(_fname))
    {
        return LoadSave::ReadSaveFile(_fname, &_size);
    }
    if (LoadSave::BundleFileExists(_fname))
    {
        return LoadSave::ReadBundleFile(_fname, &_size);
    }
    return NULL;
}

int Shader_Load(char* _vertexShaderFile, char* _pixelShaderFile)
{
    if ((_vertexShaderFile == NULL) || (_pixelShaderFile == NULL))
    {
        return -1;
    }

    int vsSize = 0;
    char* pVSFile = LoadFile(_vertexShaderFile, vsSize);
    if (pVSFile == NULL)
    {
        return -1;
    }

    size_t vsPreLen = strlen(VS_Preamble_GL) + strlen(VS_Common);
    char* pVSSrc = (char*)MemoryManager::Alloc(
        (size_t)vsSize + vsPreLen + 1,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);
    sprintf(pVSSrc, "%s%s", VS_Preamble_GL, VS_Common);
    memcpy(pVSSrc + vsPreLen, pVSFile, (size_t)vsSize);
    pVSSrc[vsPreLen + vsSize] = '\0';
    MemoryManager::Free(pVSFile);

    int psSize = 0;
    char* pPSFile = LoadFile(_pixelShaderFile, psSize);
    if (pPSFile == NULL)
    {
        MemoryManager::Free(pVSSrc);
        return -1;
    }

    size_t psPreLen = strlen(PS_Preamble_GL) + strlen(PS_Common);
    char* pPSSrc = (char*)MemoryManager::Alloc(
        (size_t)psSize + psPreLen + 1,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);
    sprintf(pPSSrc, "%s%s", PS_Preamble_GL, PS_Common);
    memcpy(pPSSrc + psPreLen, pPSFile, (size_t)psSize);
    pPSSrc[psPreLen + psSize] = '\0';
    MemoryManager::Free(pPSFile);

    int ret = -1;
    GLSLShader* pShader = Shader_Setup(pVSSrc, pPSSrc, NULL, NULL, 0, NULL);
    if (pShader != NULL)
    {
        int idx = g_Shaders.length++;
        MemoryManager::SetLength((void**)&g_Shaders.arr, sizeof(GLSLShader*) * (idx + 1));
        g_Shaders.arr[idx] = pShader;
        ret = idx;
    }

    MemoryManager::Free(pVSSrc);
    MemoryManager::Free(pPSSrc);
    return ret;
}

void Shader_Reload(int _index)
{
    if ((_index >= 0) && (_index < g_Shaders.length))
    {
        GLSLShader* pShader = g_Shaders.arr[_index];
        if (pShader != NULL)
        {
            Shader_Build(pShader, NULL, NULL, 0, NULL);
        }
    }
}

GLSLShader* Shader_Get(int _index)
{
    if ((_index >= 0) && (_index < g_Shaders.length))
    {
        return g_Shaders.arr[_index];
    }
    return NULL;
}

void Shader_Flush_All()
{
    glUseProgram(0);
    for (int i = 0; i < g_Shaders.length; ++i)
    {
        GLSLShader* pShader = g_Shaders.arr[i];
        if (pShader != NULL)
        {
            pShader->Flush();
        }
    }
}

void Shader_Reload_All()
{
    for (int i = 0; i < g_Shaders.length; ++i)
    {
        GLSLShader* pShader = g_Shaders.arr[i];
        if ((pShader != NULL) && (pShader->m_programObject == (GLuint)-1))
        {
            Shader_Build(pShader, NULL, NULL, 0, NULL);
        }
    }

    if (g_ActiveUserShaderM != -1)
    {
        if ((g_ActiveUserShaderM >= 0) && (g_ActiveUserShaderM < g_Shaders.length)
            && (g_Shaders.arr[g_ActiveUserShaderM] != NULL))
        {
            glUseProgram(g_Shaders.arr[g_ActiveUserShaderM]->m_programObject);
        }
        else
        {
            g_ActiveUserShaderM = -1;
        }
    }
}

void Shader_Commit()
{
    if (g_ShaderDirtyM)
    {
        if ((g_NextActiveUserShaderM >= 0) && (g_NextActiveUserShaderM < g_Shaders.length)
            && (g_Shaders.arr[g_NextActiveUserShaderM] != NULL))
        {
            g_ActiveUserShaderM = g_NextActiveUserShaderM;
            glUseProgram(g_Shaders.arr[g_NextActiveUserShaderM]->m_programObject);
        }
        else
        {
            g_ActiveUserShaderM = -1;
        }
        g_ShaderDirtyM = false;
    }
}

void Shader_SetM(int _index)
{
    if (g_NextActiveUserShaderM != _index)
    {
        g_ShaderDirtyM          = (g_ActiveUserShaderM != _index);
        g_NextActiveUserShaderM = _index;
    }
}

void Shader_Set_Uniform_F(int _handle, int _dims, int _count, float* _vals)
{
    if ((_handle == -1) || (_vals == NULL))
    {
        return;
    }

    switch (_dims)
    {
        case 1:
            glUniform1fv(_handle, _count, _vals);
            break;
        case 2:
            glUniform2fv(_handle, _count, _vals);
            break;
        case 3:
            glUniform3fv(_handle, _count, _vals);
            break;
        case 4:
            glUniform4fv(_handle, _count, _vals);
            break;
        default:
            break;
    }
}

void Shader_Set_Uniform_I(int _handle, int _dims, int _count, int* _vals)
{
    if ((_handle == -1) || (_vals == NULL))
    {
        return;
    }

    Graphics::Flush();
    switch (_dims)
    {
        case 1:
            glUniform1iv(_handle, _count, _vals);
            break;
        case 2:
            glUniform2iv(_handle, _count, _vals);
            break;
        case 3:
            glUniform3iv(_handle, _count, _vals);
            break;
        case 4:
            glUniform4iv(_handle, _count, _vals);
            break;
        default:
            break;
    }
}

void Shader_Set_Uniform_Matrix(int _handle, int _dims, int _count, float* _vals)
{
    if ((_handle == -1) || (_vals == NULL))
    {
        return;
    }

    Graphics::Flush();
    switch (_dims)
    {
        case 4:
            glUniformMatrix4fv(_handle, _count, GL_FALSE, _vals);
            break;
        case 3:
            glUniformMatrix3fv(_handle, _count, GL_FALSE, _vals);
            break;
        case 2:
            glUniformMatrix2fv(_handle, _count, GL_FALSE, _vals);
            break;
        default:
            break;
    }
}

void Shader_Set_Texture(int _stage, void* _texture)
{
    if (((unsigned int)_stage <= 7u) && (_texture != NULL) && (_pLastTexture[_stage] != (Texture*)_texture))
    {
        Graphics::Flush();
        Graphics::SetTexture(_stage, _texture);
    }
}

void F_Dummy_Shader_Func(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}
