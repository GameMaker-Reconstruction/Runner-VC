// ============================================================================
// Files/Graphics_API/CommonOpenGL/VertexBuilderM.cpp
// Dynamic vertex batching engine, built-in fixed-function shader variation
// generator, custom vertex format native descriptor builder, hardware
// VertexBuffer VBO management, and OpenGL draw submission.
// ============================================================================

#include <stddef.h>
#include <stdio.h>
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
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Graphics_API/CommonOpenGL/GraphicsTypesM.h"
#include "Files/Graphics_API/CommonOpenGL/ShaderManagerM.h"

#include "Files/Vertex/Vertex_Class.h"

// ============================================================================
// External OpenGL / Lighting / Material Globals
// ============================================================================

extern int          g_UsingGL2;
extern bool         g_SupportVBOs;
extern int          g_DefaultTextureStage;
extern yyMatrix     m_CurrentMatrix[5];

extern bool         g_FogState;
extern float        g_FogStart;
extern float        g_FogEnd;
extern float        g_FogCol[4];
extern bool         g_AlphaTestEnable;
extern int          g_AlphaRef;
extern bool         g_LightingEnable;

extern GLfloat      g_LightAmbient[4];
extern GLfloat      g_LightColour[32];
extern GLfloat      g_LightPos[32];
extern GLfloat      g_LightRange[8];
extern int          g_LightTypes[8];
extern unsigned int g_LightFlags;
extern unsigned int g_MaxUsedLights;

// ============================================================================
// Hardware VBO Handle Container (sizeof == 8)
// ============================================================================

struct GLVertexBufferHandle
{
    GLuint m_VBO;
    int    m_CreationIndex;
};

// ============================================================================
// Class Static & File-Scope Globals
// ============================================================================

uint64        VertexBuffer::ms_FrameLock = 1;

SVertexNormal SrcVerts[16384];
int           g_TrianglesDrawn           = 0;
ePrimType     g_LastPrimType             = (ePrimType)-1;
void*         g_pLastTexture             = NULL;
int           g_LastVertexSize           = 0;
int           g_LastVertexFormat         = 0;
int           g_CurrentVertexCount       = 0;
int           g_LastBatchStart           = 0;
int           g_MaxVertCount             = 0;

static int          SV_Shader[4]         = { -1, -1, -1, -1 };
static int          SVN_Shader[4]        = { -1, -1, -1, -1 };
static int          SVN_Lit_Shader[16]   = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
static int          SVS_Shader[4]        = { -1, -1, -1, -1 };

static GLint        g_activeAttribs[16];
static unsigned int g_numActiveAttribs   = 0;

static const int    g_NumLightsToSet[9]       = { 1, 1, 2, 4, 4, 8, 8, 8, 8 };
static const int    g_LightShaderVariation[9] = { 0, 0, 1, 2, 2, 3, 3, 3, 3 };

// ============================================================================
// Built-In Fixed-Function Shader Variation Builders
// ============================================================================

char* GenerateShaderVariation(int _variation, char* _preamble, char* _common, char* _shaderSrc, bool _supportLights)
{
    size_t len = strlen(_preamble);
    if ((_variation & 1) != 0)
        len += 16; // "#define USE_FOG\n"
    if ((_variation & 2) != 0)
        len += 22; // "#define USE_ALPHATEST\n"
    if (_supportLights)
        len += 24;
    len += strlen(_common) + strlen(_shaderSrc) + 1;

    char* pOut = (char*)MemoryManager::Alloc(
        len,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);
    pOut[0] = '\0';
    strcat(pOut, _preamble);

    if ((_variation & 1) != 0)
    {
        strcat(pOut, "#define USE_FOG\n");
    }
    if ((_variation & 2) != 0)
    {
        strcat(pOut, "#define USE_ALPHATEST\n");
    }
    if (_supportLights)
    {
        char buf[80];
        sprintf(buf, "%s%d\n", "#define MAX_VS_LIGHTS ", 1 << ((_variation >> 2) & 3));
        strcat(pOut, buf);
    }

    strcat(pOut, _common);
    strcat(pOut, _shaderSrc);
    return pOut;
}

void InitShaderVariations(int* _shaderHandles, char* _vertexShaderSrc, char* _pixelShaderSrc, bool _supportLights)
{
    if (_shaderHandles[0] != -1)
    {
        return;
    }

    int count = _supportLights ? 16 : 4;
    for (int i = 0; i < count; ++i)
    {
        char* pVS = GenerateShaderVariation(i, VS_Preamble_GL, VS_Common, _vertexShaderSrc, _supportLights);
        char* pPS = GenerateShaderVariation(i, PS_Preamble_GL, PS_Common, _pixelShaderSrc, _supportLights);
        _shaderHandles[i] = Shader_Add(pVS, pPS, NULL, NULL, 0, NULL);
        MemoryManager::Free(pVS);
        MemoryManager::Free(pPS);
    }
}

void InitVertexBuilderResources()
{
    InitShaderVariations(SV_Shader, SV_VertexShader, SV_PixelShader, false);
    InitShaderVariations(SVN_Shader, SVN_VertexShader, SVN_PixelShader, false);
    InitShaderVariations(SVN_Lit_Shader, SVN_Lit_VertexShader, SVN_Lit_PixelShader, true);
    InitShaderVariations(SVS_Shader, SVS_VertexShader, SVS_PixelShader, false);
}

void FreeVertexBuilderResources()
{
}

void DeleteVertexBuilderResources()
{
    for (int i = 0; i < 4; ++i)
    {
        SV_Shader[i]  = -1;
        SVN_Shader[i] = -1;
        SVS_Shader[i] = -1;
    }
    for (int i = 0; i < 16; ++i)
    {
        SVN_Lit_Shader[i] = -1;
    }
}

// ============================================================================
// Fixed-Function Uniform Uploaders
// ============================================================================

void SetLightingUniforms(GLSLShader* _shader, int _numLightsToSet)
{
    float dirLightDir[8 * 4];
    float dirLightCol[8 * 4];
    float pointLightPosRange[8 * 4];
    float pointLightCol[8 * 4];

    int numDir   = 0;
    int numPoint = 0;

    for (int i = 0; i < 8; ++i)
    {
        if ((g_LightFlags & (1u << i)) != 0)
        {
            float* pPosDst = NULL;
            float* pColDst = NULL;
            if (g_LightTypes[i] == 1)
            {
                pPosDst = &pointLightPosRange[4 * numPoint];
                pColDst = &pointLightCol[4 * numPoint];
                ++numPoint;
            }
            else if (g_LightTypes[i] == 0)
            {
                pPosDst = &dirLightDir[4 * numDir];
                pColDst = &dirLightCol[4 * numDir];
                ++numDir;
            }
            else
            {
                continue;
            }

            pPosDst[0] = g_LightPos[4 * i + 0];
            pPosDst[1] = g_LightPos[4 * i + 1];
            pPosDst[2] = g_LightPos[4 * i + 2];
            pPosDst[3] = g_LightRange[i];

            pColDst[0] = g_LightColour[4 * i + 0];
            pColDst[1] = g_LightColour[4 * i + 1];
            pColDst[2] = g_LightColour[4 * i + 2];
            pColDst[3] = g_LightColour[4 * i + 3];
        }
    }

    for (int i = numDir; i < _numLightsToSet; ++i)
    {
        dirLightDir[4 * i + 0] = 0.0f;
        dirLightDir[4 * i + 1] = 1.0f;
        dirLightDir[4 * i + 2] = 0.0f;
        dirLightDir[4 * i + 3] = 1.0f;
        dirLightCol[4 * i + 0] = 0.0f;
        dirLightCol[4 * i + 1] = 0.0f;
        dirLightCol[4 * i + 2] = 0.0f;
        dirLightCol[4 * i + 3] = 0.0f;
    }

    for (int i = numPoint; i < _numLightsToSet; ++i)
    {
        pointLightPosRange[4 * i + 0] = 0.0f;
        pointLightPosRange[4 * i + 1] = 1.0f;
        pointLightPosRange[4 * i + 2] = 0.0f;
        pointLightPosRange[4 * i + 3] = 1.0f;
        pointLightCol[4 * i + 0]      = 0.0f;
        pointLightCol[4 * i + 1]      = 0.0f;
        pointLightCol[4 * i + 2]      = 0.0f;
        pointLightCol[4 * i + 3]      = 0.0f;
    }

    if (_shader->ambientcol_uniform != -1)
        glUniform4fv(_shader->ambientcol_uniform, 1, g_LightAmbient);
    if (_shader->dirLights_dir_uniform != -1)
        glUniform4fv(_shader->dirLights_dir_uniform, _numLightsToSet, dirLightDir);
    if (_shader->dirLights_diffusecol_uniform != -1)
        glUniform4fv(_shader->dirLights_diffusecol_uniform, _numLightsToSet, dirLightCol);
    if (_shader->pointLights_posrange_uniform != -1)
        glUniform4fv(_shader->pointLights_posrange_uniform, _numLightsToSet, pointLightPosRange);
    if (_shader->pointLights_diffusecol_uniform != -1)
        glUniform4fv(_shader->pointLights_diffusecol_uniform, _numLightsToSet, pointLightCol);
}

void SetFogUniforms(GLSLShader* _shader)
{
    if (_shader->vsfogenable_uniform != -1)
        glUniform1i(_shader->vsfogenable_uniform, g_FogState ? 1 : 0);
    if (_shader->psfogenable_uniform != -1)
        glUniform1i(_shader->psfogenable_uniform, g_FogState ? 1 : 0);
    if (_shader->fogstart_uniform != -1)
        glUniform1f(_shader->fogstart_uniform, g_FogStart);

    float range = g_FogEnd - g_FogStart;
    float rcpRange = (range > 0.0f) ? (1.0f / range) : 1.0f;
    if (_shader->rcpfogrange_uniform != -1)
        glUniform1f(_shader->rcpfogrange_uniform, rcpRange);
    if (_shader->fogcol_uniform != -1)
        glUniform4fv(_shader->fogcol_uniform, 1, g_FogCol);
}

void SetAlphaTestUniforms(GLSLShader* _shader)
{
    if (_shader->alphatestenable_uniform != -1)
        glUniform1i(_shader->alphatestenable_uniform, g_AlphaTestEnable ? 1 : 0);
    if (_shader->alpharef_uniform != -1)
        glUniform1f(_shader->alpharef_uniform, (float)((double)g_AlphaRef * (1.0 / 255.0)));
}

void SetTransformUniforms(GLSLShader* _shader)
{
    if (_shader->matrices_uniform != -1)
        glUniformMatrix4fv(_shader->matrices_uniform, 5, GL_FALSE, m_CurrentMatrix[0].m);
}

// ============================================================================
// Shader Block Activation & Attribute Enable/Disable
// ============================================================================

GLSLShader* StartShaderBlock(int _SizeOfVertex)
{
    g_numActiveAttribs = 0;

    bool isCustomVF = ((_SizeOfVertex & 0x1000000) != 0);
    VertexFormat* pVF = NULL;
    int usageMask = 0;

    if (isCustomVF)
    {
        pVF = GetVertexFormat(_SizeOfVertex);
        for (int i = 0; i < pVF->m_Count; ++i)
        {
            switch (pVF->m_Format[i].m_Usage)
            {
                case yyVUPOSITION: usageMask |= 1; break;
                case yyVUCOLOR:    usageMask |= 2; break;
                case yyVUTEXCOORD: usageMask |= 4; break;
                case yyVUNORMAL:   usageMask |= 8; break;
                default: break;
            }
        }
    }
    else
    {
        if (_SizeOfVertex == (int)sizeof(SVertexSimple))
            usageMask = 3;
        else if (_SizeOfVertex == (int)sizeof(SVertex))
            usageMask = 7;
        else
            usageMask = 15;
    }

    GLSLShader* pShader = NULL;
    bool bSetLights = false;
    int numLightsToSet = 0;

    if (g_ActiveUserShaderM != -1)
    {
        pShader = Shader_Get(g_ActiveUserShaderM);
    }

    if (pShader == NULL)
    {
        int variation = (g_FogState ? 1 : 0) | (g_AlphaTestEnable ? 2 : 0);
        if (usageMask == 15)
        {
            if (g_LightingEnable)
            {
                numLightsToSet = g_NumLightsToSet[g_MaxUsedLights];
                int varIdx = variation | (g_LightShaderVariation[g_MaxUsedLights] << 2);
                pShader = Shader_Get(SVN_Lit_Shader[varIdx]);
                bSetLights = true;
            }
            else
            {
                pShader = Shader_Get(SVN_Shader[variation]);
            }
        }
        else if (usageMask == 7)
        {
            pShader = Shader_Get(SV_Shader[variation]);
        }
        else if (usageMask == 3)
        {
            pShader = Shader_Get(SVS_Shader[variation]);
        }
        else
        {
            return NULL;
        }

        if (pShader == NULL)
        {
            return NULL;
        }

        glUseProgram(pShader->m_programObject);
        SetTransformUniforms(pShader);
    }

    if (g_FogState)
    {
        SetFogUniforms(pShader);
    }
    if (g_AlphaTestEnable)
    {
        SetAlphaTestUniforms(pShader);
    }
    if (bSetLights)
    {
        SetLightingUniforms(pShader, numLightsToSet);
    }

    if (isCustomVF && (pShader->m_nNumAttribIndices > 0))
    {
        if (pShader->m_pAttribSemantics != NULL)
        {
            VertexElementGL* pNative = (VertexElementGL*)pVF->m_pNative;
            for (int j = 0; j < pShader->m_nNumAttribIndices; ++j)
            {
                int attribLoc = pShader->m_pAttribIndices[j];
                if (attribLoc != -1)
                {
                    for (int k = 0; k < pVF->m_Count; ++k)
                    {
                        if ((pShader->m_pAttribSemantics[j] == pVF->m_Format[k].m_Usage)
                            && (pShader->m_pAttribSemanticIndices[j] == pNative[k].m_nUsageIndex))
                        {
                            glEnableVertexAttribArray((GLuint)attribLoc);
                            g_activeAttribs[g_numActiveAttribs++] = attribLoc;
                            break;
                        }
                    }
                }
            }
            return pShader;
        }
        else
        {
            int count = (pVF->m_Count <= pShader->m_nNumAttribIndices) ? pVF->m_Count : pShader->m_nNumAttribIndices;
            for (int j = 0; j < count; ++j)
            {
                int attribLoc = pShader->m_pAttribIndices[j];
                if (attribLoc != -1)
                {
                    glEnableVertexAttribArray((GLuint)attribLoc);
                    g_activeAttribs[g_numActiveAttribs++] = attribLoc;
                }
            }
            return pShader;
        }
    }

    if ((pShader->position_attrib != -1) && ((usageMask & 1) != 0))
    {
        glEnableVertexAttribArray((GLuint)pShader->position_attrib);
        g_activeAttribs[g_numActiveAttribs++] = pShader->position_attrib;
    }
    if ((pShader->normal_attrib != -1) && ((usageMask & 8) != 0))
    {
        glEnableVertexAttribArray((GLuint)pShader->normal_attrib);
        g_activeAttribs[g_numActiveAttribs++] = pShader->normal_attrib;
    }
    if ((pShader->colour_attrib != -1) && ((usageMask & 2) != 0))
    {
        glEnableVertexAttribArray((GLuint)pShader->colour_attrib);
        g_activeAttribs[g_numActiveAttribs++] = pShader->colour_attrib;
    }
    if ((pShader->texcoord_attrib != -1) && ((usageMask & 4) != 0))
    {
        glEnableVertexAttribArray((GLuint)pShader->texcoord_attrib);
        g_activeAttribs[g_numActiveAttribs++] = pShader->texcoord_attrib;
    }

    return pShader;
}

void EndShaderBlock()
{
    for (unsigned int i = 0; i < g_numActiveAttribs; ++i)
    {
        glDisableVertexAttribArray((GLuint)g_activeAttribs[i]);
    }
}

// ============================================================================
// Hardware VertexBuffer Methods
// ============================================================================

VertexBuffer::~VertexBuffer()
{
    GLVertexBufferHandle* pBuf = (GLVertexBufferHandle*)m_pVertexBuffer;
    if (pBuf != NULL)
    {
        glDeleteBuffers(1, &pBuf->m_VBO);
        delete pBuf;
        m_pVertexBuffer = NULL;
    }
}

void VertexBuffer::Lock()
{
}

void VertexBuffer::Unlock()
{
}

bool VertexBuffer::Init(int _FVF, int _numVerts, int _flags)
{
    int vertSize = _FVF;
    m_FVF = _FVF;
    if ((_FVF & 0x1000000) != 0)
    {
        VertexFormat* pVF = GetVertexFormat(_FVF);
        if (pVF != NULL)
        {
            vertSize = (int)pVF->m_Size;
        }
        else
        {
            dbg_csol.Output("Invalid vertex format: 0x%x\n", _FVF);
            vertSize = 1;
        }
    }

    m_FVFSize   = vertSize;
    m_Total     = _numVerts;
    m_FrameLock = 0;
    m_Flags     = (unsigned int)_flags;

    if (!g_SupportVBOs)
    {
        return false;
    }

    GLVertexBufferHandle* pOld = (GLVertexBufferHandle*)m_pVertexBuffer;
    if (pOld != NULL)
    {
        glDeleteBuffers(1, &pOld->m_VBO);
        delete pOld;
        m_pVertexBuffer = NULL;
    }

    GLVertexBufferHandle* pBuf = new GLVertexBufferHandle();
    pBuf->m_VBO           = 0;
    pBuf->m_CreationIndex = -1;
    glGenBuffers(1, &pBuf->m_VBO);
    m_pVertexBuffer = pBuf;
    return true;
}

void VertexBuffer::UpdateFromBuffer(void* _pBuffer, int _size)
{
    if (g_SupportVBOs && (m_pVertexBuffer != NULL))
    {
        GLVertexBufferHandle* pBuf = (GLVertexBufferHandle*)m_pVertexBuffer;
        glBindBuffer(GL_ARRAY_BUFFER, pBuf->m_VBO);
        GLenum usage = ((m_Flags & 2u) != 0) ? GL_STREAM_DRAW : GL_STATIC_DRAW;
        glBufferData(GL_ARRAY_BUFFER, _size, _pBuffer, usage);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
}

bool VertexBuffer::IsValid()
{
    return g_SupportVBOs && (m_pVertexBuffer != NULL);
}

// ============================================================================
// Array Draw Submission & Batching Helpers
// ============================================================================

void _DrawArray(ePrimType _PrimType, int _VertCount, void* _Array, int _SizeOfVertex, void* _pTexture)
{
    (void)_pTexture;

    GLenum mode = GL_LINES;
    switch (_PrimType)
    {
        case ePrimType_POINTLIST:
            g_TrianglesDrawn += _VertCount;
            mode = GL_POINTS;
            break;
        case ePrimType_LINELIST:
            mode = GL_LINES;
            break;
        case ePrimType_LINESTRIP:
            mode = GL_LINE_STRIP;
            break;
        case ePrimType_TRILIST:
            g_TrianglesDrawn += _VertCount;
            mode = GL_TRIANGLES;
            break;
        case ePrimType_TRISTRIP:
            g_TrianglesDrawn += _VertCount;
            mode = GL_TRIANGLE_STRIP;
            break;
        case ePrimType_TRIFAN:
            g_TrianglesDrawn += _VertCount;
            mode = GL_TRIANGLE_FAN;
            break;
        default:
            mode = GL_TRIANGLES;
            break;
    }

    if (g_UsingGL2 != 1)
    {
        return;
    }

    GLSLShader* pShader = StartShaderBlock(_SizeOfVertex);
    if (pShader == NULL)
    {
        return;
    }

    char* pBase = (char*)_Array;
    if ((_SizeOfVertex & 0x1000000) != 0)
    {
        VertexFormat* pVF = GetVertexFormat(_SizeOfVertex);
        VertexElementGL* pNative = (VertexElementGL*)pVF->m_pNative;

        if (pShader->m_nNumAttribIndices <= 0)
        {
            for (int i = 0; i < pVF->m_Count; ++i)
            {
                GLint loc = -1;
                switch (pVF->m_Format[i].m_Usage)
                {
                    case yyVUPOSITION: loc = pShader->position_attrib; break;
                    case yyVUCOLOR:    loc = pShader->colour_attrib;   break;
                    case yyVUNORMAL:   loc = pShader->normal_attrib;   break;
                    case yyVUTEXCOORD: loc = pShader->texcoord_attrib; break;
                    default: break;
                }
                if (loc != -1)
                {
                    glVertexAttribPointer(
                        (GLuint)loc,
                        pNative[i].m_NumElements,
                        (GLenum)pNative[i].m_DataType,
                        pNative[i].m_bNormalise ? GL_TRUE : GL_FALSE,
                        (GLsizei)pVF->m_Size,
                        pBase + pVF->m_Format[i].m_Offset);
                }
            }
        }
        else if (pShader->m_pAttribSemantics != NULL)
        {
            for (int i = 0; i < pShader->m_nNumAttribIndices; ++i)
            {
                int attribLoc = pShader->m_pAttribIndices[i];
                if (attribLoc != -1)
                {
                    for (int k = 0; k < pVF->m_Count; ++k)
                    {
                        if ((pShader->m_pAttribSemantics[i] == pVF->m_Format[k].m_Usage)
                            && (pShader->m_pAttribSemanticIndices[i] == pNative[k].m_nUsageIndex))
                        {
                            glVertexAttribPointer(
                                (GLuint)attribLoc,
                                pNative[k].m_NumElements,
                                (GLenum)pNative[k].m_DataType,
                                pNative[k].m_bNormalise ? GL_TRUE : GL_FALSE,
                                (GLsizei)pVF->m_Size,
                                pBase + pVF->m_Format[k].m_Offset);
                            break;
                        }
                    }
                }
            }
        }
        else
        {
            int count = (pVF->m_Count <= pShader->m_nNumAttribIndices) ? pVF->m_Count : pShader->m_nNumAttribIndices;
            for (int i = 0; i < count; ++i)
            {
                int attribLoc = pShader->m_pAttribIndices[i];
                if (attribLoc != -1)
                {
                    glVertexAttribPointer(
                        (GLuint)attribLoc,
                        pNative[i].m_NumElements,
                        (GLenum)pNative[i].m_DataType,
                        pNative[i].m_bNormalise ? GL_TRUE : GL_FALSE,
                        (GLsizei)pVF->m_Size,
                        pBase + pVF->m_Format[i].m_Offset);
                }
            }
        }
    }
    else if (_SizeOfVertex == (int)sizeof(SVertex))
    {
#if defined(__APPLE__)
        if (pShader->position_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->position_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(SVertex), pBase + offsetof(SVertex, x));
        if (pShader->colour_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->colour_attrib, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(SVertex), pBase + offsetof(SVertex, color));
        if (pShader->texcoord_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->texcoord_attrib, 2, GL_FLOAT, GL_FALSE, sizeof(SVertex), pBase + offsetof(SVertex, u));
#else
        if (pShader->position_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->position_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(SVertex), pBase + 12);
        if (pShader->colour_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->colour_attrib, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(SVertex), pBase + 8);
        if (pShader->texcoord_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->texcoord_attrib, 2, GL_FLOAT, GL_FALSE, sizeof(SVertex), pBase);
#endif
    }
    else if (_SizeOfVertex == (int)sizeof(SVertexSimple))
    {
        if (pShader->position_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->position_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(SVertexSimple), pBase);
        if (pShader->colour_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->colour_attrib, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(SVertexSimple), pBase + 12);
    }
    else
    {
        if (pShader->position_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->position_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(SVertexNormal), pBase);
        if (pShader->normal_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->normal_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(SVertexNormal), pBase + 12);
        if (pShader->colour_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->colour_attrib, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(SVertexNormal), pBase + 24);
        if (pShader->texcoord_attrib != -1)
            glVertexAttribPointer((GLuint)pShader->texcoord_attrib, 2, GL_FLOAT, GL_FALSE, sizeof(SVertexNormal), pBase + 28);
    }

    glDrawArrays(mode, 0, _VertCount);
    EndShaderBlock();
}

void JoinToPreviousStrip()
{
    if ((g_LastPrimType == ePrimType_TRISTRIP) && (g_LastBatchStart > 0))
    {
        char* pBase = (char*)SrcVerts;
        size_t stride = (size_t)g_LastVertexSize;
        int idx = g_LastBatchStart;

        memcpy(pBase + idx * stride, pBase + (idx - 1) * stride, stride);
        if ((idx & 1) != 0)
        {
            memcpy(pBase + (idx + 1) * stride, pBase + (idx + 3) * stride, stride);
            memcpy(pBase + (idx + 2) * stride, pBase + (idx + 3) * stride, stride);
        }
        else
        {
            memcpy(pBase + (idx + 1) * stride, pBase + (idx + 2) * stride, stride);
        }
    }
}

// ============================================================================
// Graphics Dynamic Vertex Batching Interface
// ============================================================================

VertexBuffer* Graphics::FindVBSpace(int _count, int _FVF)
{
    (void)_count;
    (void)_FVF;
    return NULL;
}

void Graphics::Flush()
{
    if ((int)g_LastPrimType >= 0)
    {
        if (g_MaxVertCount < g_CurrentVertexCount)
        {
            g_MaxVertCount = g_CurrentVertexCount;
        }

        JoinToPreviousStrip();

        Graphics::SetTexture(g_DefaultTextureStage, g_pLastTexture);
        if (g_CurrentVertexCount != 0)
        {
            _DrawArray(g_LastPrimType, g_CurrentVertexCount, SrcVerts, g_LastVertexFormat, g_pLastTexture);
        }

        g_LastPrimType       = (ePrimType)-1;
        g_CurrentVertexCount = 0;
        g_LastBatchStart     = 0;
        ++g_numVertexBatches;
    }

    g_States.Flush();
    if (g_UsingGL2 == 1)
    {
        Shader_Commit();
    }
}

void* Graphics::AllocVerts(ePrimType _prim, void* _pTexture, int _SizeOfVertex, int _space)
{
    if ((g_pLastTexture != _pTexture)
        || (g_LastPrimType != _prim)
        || (g_LastVertexFormat != _SizeOfVertex)
        || (_prim == ePrimType_LINESTRIP)
        || (_prim == ePrimType_TRIFAN)
        || ((_space + g_CurrentVertexCount) > 16381)
        || (g_States.m_ChangeFlags != 0)
        || (g_States.m_ChangeSamplerFlags != 0)
        || g_ShaderDirtyM)
    {
        Graphics::Flush();
        g_LastPrimType     = _prim;
        g_pLastTexture     = _pTexture;
        g_LastVertexFormat = _SizeOfVertex;

        int vertSize = _SizeOfVertex;
        if ((_SizeOfVertex & 0x1000000) != 0)
        {
            VertexFormat* pVF = GetVertexFormat(_SizeOfVertex);
            if (pVF != NULL)
            {
                vertSize = (int)pVF->m_Size;
            }
            else
            {
                dbg_csol.Output("Invalid vertex format: 0x%x\n", _SizeOfVertex);
                vertSize = 1;
            }
        }
        g_LastVertexSize = vertSize;
    }

    JoinToPreviousStrip();

    int start = g_CurrentVertexCount;
    if ((g_LastPrimType == ePrimType_TRISTRIP) && (g_CurrentVertexCount > 0))
    {
        g_LastBatchStart = g_CurrentVertexCount;
        start = ((g_CurrentVertexCount & 1) != 0) ? (g_CurrentVertexCount + 3) : (g_CurrentVertexCount + 2);
        g_CurrentVertexCount = start;
    }

    g_CurrentVertexCount = start + _space;
    return (char*)SrcVerts + start * g_LastVertexSize;
}

void Graphics::FreeVerts(int _FreeCount)
{
    g_CurrentVertexCount -= _FreeCount;
}

int Graphics::GetMaxDynamicVertexCount()
{
    return 16384;
}

int Graphics::GetMaxDynamicVertexSpace()
{
    return (int)sizeof(SrcVerts);
}

bool Graphics::IsSupportedNativePrimtype(ePrimType _prim)
{
    (void)_prim;
    return true;
}

VertexBuffer* Graphics::AddVertexBuffer(int _FVF, int _minspace, bool _link)
{
    (void)_FVF;
    (void)_minspace;
    (void)_link;
    return NULL;
}

void Graphics::VBLinkLast(VertexBuffer* _pVB)
{
    (void)_pVB;
}

void Graphics::VBUnLast(VertexBuffer* _pVB)
{
    (void)_pVB;
}

int Graphics::FVFSize(int _FVF)
{
    (void)_FVF;
    return 0;
}

void Graphics::ResetVBuffers()
{
    g_LastPrimType       = (ePrimType)-1;
    g_CurrentVertexCount = 0;
    g_LastBatchStart     = 0;
    g_TrianglesDrawn     = 0;
}

int Graphics::GetFVF(int _SizeOfVertex)
{
    (void)_SizeOfVertex;
    return 0;
}

void Graphics::DrawArrayEx(ePrimType _PrimType, int _PrimCount, void* _Array, int _SizeOfVertex)
{
    if (_PrimCount != 0)
    {
        _DrawArray(_PrimType, _PrimCount, _Array, _SizeOfVertex, NULL);
    }
}

void Graphics::DrawArrayFromVB(ePrimType _PrimType, int _VertCount, int _offset, int _SizeOfVertex, void* _pTexture, VertexBuffer* _pVB)
{
    (void)_offset;
    if ((_pVB != NULL) && (_VertCount > 0) && (_pVB->m_pVertexBuffer != NULL))
    {
        Graphics::Flush();
        Graphics::SetTexture(g_DefaultTextureStage, _pTexture);
        GLVertexBufferHandle* pBuf = (GLVertexBufferHandle*)_pVB->m_pVertexBuffer;
        glBindBuffer(GL_ARRAY_BUFFER, pBuf->m_VBO);
        _DrawArray(_PrimType, _VertCount, NULL, _SizeOfVertex, _pTexture);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
}

// ============================================================================
// Custom Vertex Format Native Descriptor Lifecycle
// ============================================================================

void FreeVertexFormat(VertexFormat* _pFormat)
{
    MemoryManager::Free(_pFormat->m_pNative);
    _pFormat->m_pNative = NULL;
}

void CreateNativeVertexFormat(VertexFormat* _pFormat)
{
    if (_pFormat == NULL)
    {
        return;
    }

    int usageCounts[yyVUMaxVertexUsage + 1];
    memset(usageCounts, 0, sizeof(usageCounts));

    VertexElementGL* pNative = (VertexElementGL*)MemoryManager::Alloc(
        sizeof(VertexElementGL) * _pFormat->m_Count,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);

    for (int i = 0; i < _pFormat->m_Count; ++i)
    {
        int  dataType   = GL_FLOAT;
        int  numElems   = 4;
        bool bNormalise = false;

        switch (_pFormat->m_Format[i].m_Type)
        {
            case yyVTFLOAT1:
                dataType   = GL_FLOAT;
                numElems   = 1;
                bNormalise = false;
                break;
            case yyVTFLOAT2:
                dataType   = GL_FLOAT;
                numElems   = 2;
                bNormalise = false;
                break;
            case yyVTFLOAT3:
                dataType   = GL_FLOAT;
                numElems   = 3;
                bNormalise = false;
                break;
            case yyVTFLOAT4:
                dataType   = GL_FLOAT;
                numElems   = 4;
                bNormalise = false;
                break;
            case yyVTCOLOR:
                dataType   = GL_UNSIGNED_BYTE;
                numElems   = 4;
                bNormalise = true;
                break;
            case yyVTUBYTE4:
                dataType   = GL_UNSIGNED_BYTE;
                numElems   = 4;
                bNormalise = false;
                break;
            default:
                break;
        }

        pNative[i].m_DataType    = dataType;
        pNative[i].m_NumElements = numElems;
        pNative[i].m_bNormalise  = bNormalise;
        pNative[i].m_nUsageIndex = usageCounts[_pFormat->m_Format[i].m_Usage]++;
    }

    _pFormat->m_pNative = pNative;
}

void FreeAllVertexData()
{
}
