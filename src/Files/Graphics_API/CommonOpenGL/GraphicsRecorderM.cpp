// ============================================================================
// Files/Graphics_API/CommonOpenGL/GraphicsRecorderM.cpp
// OpenGL hardware VBO caching and draw playback for GraphicsRecorder 3D
// models.
// ============================================================================

#include <stddef.h>
#include <stdint.h>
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
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics_API/GraphicsRecorder.h"
#include "Files/Graphics_API/CommonOpenGL/ShaderManagerM.h"

// ============================================================================
// Local VBO List Structures (DWARF sizes: sVBO == 8, sVBOList == 12)
// ============================================================================

struct sVBO
{
    GLuint m_VBO;
    int    m_NumVerts;
};

struct sVBOList
{
    sVBO* m_pVBOs;
    int   m_NumVBOs;
    int   m_CreationIndex;
};

// ============================================================================
// External OpenGL / Graphics Subsystem Dependencies
// ============================================================================

extern bool g_SupportVBOs;
extern int  g_UsingGL2;
extern int  g_DefaultTextureStage;

extern GLSLShader* StartShaderBlock(int _SizeOfVertex);
extern void        EndShaderBlock();
extern void        DirtyRoomExtents();
extern bool        GR_D3D_Get_Texture_Repeat();
extern void        GR_D3D_Set_Texture_Repeat(bool _repeat);

// ============================================================================
// VBO Construction & Playback
// ============================================================================

sVBOList* CreateVertexBuffer(void* pSrc, int count)
{
    sVBOList* pList = (sVBOList*)MemoryManager::Alloc(
        sizeof(sVBOList),
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);

    int numVBOs = (count / 999999) + ((count % 999999) > 0 ? 1 : 0);
    pList->m_NumVBOs = numVBOs;
    pList->m_pVBOs   = (sVBO*)MemoryManager::Alloc(
        sizeof(sVBO) * numVBOs,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);

    if (numVBOs > 0)
    {
        char* pBytes = (char*)pSrc;
        int remaining = count;
        for (int i = 0; i < numVBOs; ++i)
        {
            GLuint vbo = 0;
            glGenBuffers(1, &vbo);
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            int batch = (remaining < 1000000) ? remaining : 999999;
            glBufferData(GL_ARRAY_BUFFER, sizeof(SVertexNormal) * batch, &pBytes[sizeof(SVertexNormal) * (count - remaining)], GL_STATIC_DRAW);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            pList->m_pVBOs[i].m_VBO      = vbo;
            pList->m_pVBOs[i].m_NumVerts = batch;
            remaining -= batch;
        }
    }

    return pList;
}

void GraphicsRecorder::DeleteHWBuffers()
{
    if (g_SupportVBOs)
    {
        sVBOList* pList = (sVBOList*)m_pTriangleHWBuffer;
        if (pList != NULL)
        {
            for (int i = 0; i < pList->m_NumVBOs; ++i)
            {
                glDeleteBuffers(1, &pList->m_pVBOs[i].m_VBO);
            }
            MemoryManager::Free(pList->m_pVBOs);
            MemoryManager::Free(pList);
#if defined(__APPLE__)
            m_pTriangleHWBuffer = NULL;
#else
            m_TriangleVB_ID = 0;
#endif
        }
    }
}

void GraphicsRecorder::Draw(float _x, float _y, float _z)
{
    yyMatrix savedWorld;
    yyMatrix transMat;
    yyMatrix newWorld;

    Graphics::GetMatrix(eM_World, savedWorld.m);

    transMat.Unit();
    transMat._41 = _x;
    transMat._42 = _y;
    transMat._43 = _z;
    yyMatrix::Multiply(&newWorld, &transMat, &savedWorld);
    Graphics::SetMatrix(eM_World, newWorld.m);
    DirtyRoomExtents();

    bool oldRepeat = GR_D3D_Get_Texture_Repeat();
    GR_D3D_Set_Texture_Repeat(true);
    Graphics::Flush();

    if (m_pTriangleVB != NULL)
    {
        if (g_SupportVBOs)
        {
#if defined(__APPLE__)
            if (m_pTriangleHWBuffer == NULL)
#else
            if (m_TriangleVB_ID == 0)
#endif
            {
                m_pTriangleVB       = ReAllocVerts(m_pTriangleVB, m_ActTriSpace, m_NumTriVerts, -1);
                m_pTriangleHWBuffer = CreateVertexBuffer(m_pTriangleVB, m_NumTriVerts);
            }

            if (g_UsingGL2 == 1)
            {
                GLSLShader* pShader = StartShaderBlock(sizeof(SVertexNormal));
                Graphics::SetTexture(g_DefaultTextureStage, m_pTexture);

                sVBOList* pList = (sVBOList*)m_pTriangleHWBuffer;
                if (pList != NULL)
                {
                    for (int i = 0; i < pList->m_NumVBOs; ++i)
                    {
                        glBindBuffer(GL_ARRAY_BUFFER, pList->m_pVBOs[i].m_VBO);
                        if (pShader->position_attrib != -1)
                            glVertexAttribPointer(pShader->position_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(SVertexNormal), (const GLvoid*)0);
                        if (pShader->normal_attrib != -1)
                            glVertexAttribPointer(pShader->normal_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(SVertexNormal), (const GLvoid*)12);
                        if (pShader->colour_attrib != -1)
                            glVertexAttribPointer(pShader->colour_attrib, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(SVertexNormal), (const GLvoid*)24);
                        if (pShader->texcoord_attrib != -1)
                            glVertexAttribPointer(pShader->texcoord_attrib, 2, GL_FLOAT, GL_FALSE, sizeof(SVertexNormal), (const GLvoid*)28);
                        glDrawArrays(GL_TRIANGLES, 0, pList->m_pVBOs[i].m_NumVerts);
                    }
                }
                EndShaderBlock();
                glBindBuffer(GL_ARRAY_BUFFER, 0);
            }
        }
        else if (g_UsingGL2 == 1)
        {
            GLSLShader* pShader = StartShaderBlock(sizeof(SVertexNormal));
            if (pShader == NULL)
            {
                GR_D3D_Set_Texture_Repeat(oldRepeat);
                Graphics::SetMatrix(eM_World, savedWorld.m);
                DirtyRoomExtents();
                return;
            }

            Graphics::SetTexture(g_DefaultTextureStage, m_pTexture);
            int remaining = m_NumTriVerts;
            while (remaining > 0)
            {
                int batch = (remaining < 1000001) ? remaining : 1000000;
                int triCount = batch / 3;
                int offset = m_NumTriVerts - remaining;
                if (pShader->position_attrib != -1)
                    glVertexAttribPointer(pShader->position_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(SVertexNormal), &m_pTriangleVB[offset]);
                if (pShader->normal_attrib != -1)
                    glVertexAttribPointer(pShader->normal_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(SVertexNormal), &m_pTriangleVB[offset].n);
                if (pShader->colour_attrib != -1)
                    glVertexAttribPointer(pShader->colour_attrib, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(SVertexNormal), &m_pTriangleVB[offset].color);
                if (pShader->texcoord_attrib != -1)
                    glVertexAttribPointer(pShader->texcoord_attrib, 2, GL_FLOAT, GL_FALSE, sizeof(SVertexNormal), &m_pTriangleVB[offset].u);
                glDrawArrays(GL_TRIANGLES, 0, 3 * triCount);
                remaining -= 3 * triCount;
            }
            EndShaderBlock();
        }
    }

    int maxVerts = Graphics::GetMaxDynamicVertexCount();
    if (m_pLineVB != NULL)
    {
        for (int remaining = m_NumLineVerts; remaining > 0; )
        {
            int chunk = (remaining <= maxVerts) ? remaining : maxVerts;
            int linePairs = chunk / 2;
            int vertCount = linePairs * 2;
            void* pDst = Graphics::AllocVerts(ePrimType_LINELIST, m_pTexture, sizeof(SVertexNormal), vertCount);
            memcpy(pDst, &m_pLineVB[m_NumLineVerts - remaining], sizeof(SVertexNormal) * vertCount);
            remaining -= vertCount;
        }
    }

    if (m_pPointVB != NULL)
    {
        for (int remaining = m_NumPointVerts; remaining > 0; )
        {
            int chunk = (remaining <= maxVerts) ? remaining : maxVerts;
            void* pDst = Graphics::AllocVerts(ePrimType_POINTLIST, m_pTexture, sizeof(SVertexNormal), chunk);
            memcpy(pDst, &m_pPointVB[m_NumPointVerts - remaining], sizeof(SVertexNormal) * chunk);
            remaining -= chunk;
        }
    }

    Graphics::Flush();

    GR_D3D_Set_Texture_Repeat(oldRepeat);
    Graphics::SetMatrix(eM_World, savedWorld.m);
    DirtyRoomExtents();
}
