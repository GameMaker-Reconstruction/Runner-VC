// ============================================================================
// Files/Graphics_API/CommonOpenGL/Graphics_FunctionsM.cpp
// Implements OpenGL viewport/scissor updates, screen and surface readback
// (GrabScreenRect, Surface_GrabRect, Texture_GrabRect), surface pixel uploads
// (Surface_SetRect), and surface-to-surface blitting (SurfaceCopy).
// ============================================================================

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
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/PNG_main.h"
#include "Files/Graphics_API/CommonOpenGL/GraphicsTypesM.h"

// ============================================================================
// External Dependencies
// ============================================================================

extern DBG_context g_DBG_context;
extern GLuint      g_CurrentFrameBuffer;
extern int         g_RenderTargetActive;
extern yyMatrix    m_CurrentMatrix[5];

extern int            GR_Window_Get_Height();
extern void           DBG_BIND_FRAMEBUFFER(int _fbo);
extern unsigned char* _GetCPUSideTextureData(Texture* _pTex, bool& _bUsedPNG);
extern void           GR_3D_Projection_Ortho(float _x, float _y, float _w, float _h, float _angle);
extern void           DrawIt_Color(
                          void* _pTex,
                          float _x1, float _y1,
                          float _x2, float _y2,
                          float _x3, float _y3,
                          float _x4, float _y4,
                          float _u1, float _v1,
                          float _u2, float _v2,
                          unsigned int _c1, unsigned int _c2, unsigned int _c3, unsigned int _c4);

// ============================================================================
// File-Scope Globals
// ============================================================================

int old_view_port_x = 0;
int old_view_port_y = 0;
int old_view_port_w = 0;
int old_view_port_h = 0;

// ============================================================================
// OpenGL Helper & Surface Transfer Functions
// ============================================================================

void GLError(char* _pStr)
{
    GLenum err = glGetError();
    if (err != GL_NO_ERROR)
    {
        dbg_csol.Output("OpenGL Error: %s  -  0x%04X\n", _pStr, err);
    }
}

void Graphics::SetViewPort(int _x, int _y, int _w, int _h)
{
    old_view_port_x = _x;
    old_view_port_y = _y;
    old_view_port_w = _w;
    old_view_port_h = _h;

    if (g_RenderTargetActive == 1)
    {
        int flippedY = GR_Window_Get_Height() - (_h + _y);
        glEnable(GL_SCISSOR_TEST);
        glViewport(_x, flippedY, _w, _h);
        glScissor(_x, flippedY, _w, _h);
    }
    else
    {
        glEnable(GL_SCISSOR_TEST);
        glViewport(_x, _y, _w, _h);
        glScissor(_x, _y, _w, _h);
    }
}

unsigned char* Graphics::GrabScreenRect(int _RegionWidth, int _RegionHeight, int x, int y, int* _w, int* _h)
{
    (void)_RegionWidth;
    (void)_RegionHeight;

    int width  = *_w;
    int height = *_h;

    Graphics::Flush();

    size_t rowBytes = (size_t)(4 * width);
    unsigned char* pDest = (unsigned char*)MemoryManager::Alloc(
        height * rowBytes,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);
    unsigned char* pPixels = (unsigned char*)MemoryManager::Alloc(
        height * rowBytes,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);

    int winH = GR_Window_Get_Height();
    glReadPixels(x, winH - (height + y), width, height, GL_RGBA, GL_UNSIGNED_BYTE, pPixels);

    for (int row = 0; row < height; ++row)
    {
        memcpy(pDest + row * rowBytes, pPixels + (height - 1 - row) * rowBytes, rowBytes);
    }

    MemoryManager::Free(pPixels);
    return pDest;
}

unsigned char* Graphics::Texture_GrabRect(void* _pTexture, int _x, int _y, int _w, int _h)
{
    Texture* pTex = (Texture*)_pTexture;

    if ((pTex->m_pSurfaceID == (unsigned int)-1)
        && ((g_TextureScale != 1) || (pTex->m_pTextureID == (unsigned int)-1)))
    {
        bool bUsedPNG = false;
        unsigned char* pCPUData = _GetCPUSideTextureData(pTex, bUsedPNG);
        if (pCPUData != NULL)
        {
            unsigned char* pOut = (unsigned char*)MemoryManager::Alloc(
                4 * _h * _w,
                "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
                70,
                true);
            size_t rowBytes = (size_t)(4 * _w);
            size_t srcPitch = (size_t)(4 * pTex->width);
            unsigned char* pSrc = pCPUData + 4 * _x + srcPitch * _y;
            unsigned char* pDst = pOut;
            for (int row = 0; row < _h; ++row)
            {
                memcpy(pDst, pSrc, rowBytes);
                pSrc += srcPitch;
                pDst += rowBytes;
            }
            if (bUsedPNG)
            {
                FreePNGFile();
            }
            return pOut;
        }
    }

    if (pTex->m_pTextureID != (unsigned int)-1)
    {
        Graphics::Flush();
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
        glFlush();

        GLuint tempFBO = 0;
        glGenFramebuffers(1, &tempFBO);
        g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/Graphics_FunctionsM.cpp";
        g_DBG_context.line = 207;
        DBG_BIND_FRAMEBUFFER((int)tempFBO);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pTex->m_pTextureID, 0);

        unsigned char* pPixels = (unsigned char*)MemoryManager::Alloc(
            4 * _h * _w,
            "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
            70,
            true);
        glFlush();
        glReadPixels(_x, _y, _w, _h, GL_RGBA, GL_UNSIGNED_BYTE, pPixels);

        glDeleteFramebuffers(1, &tempFBO);
        g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/Graphics_FunctionsM.cpp";
        g_DBG_context.line = 230;
        DBG_BIND_FRAMEBUFFER((int)g_CurrentFrameBuffer);
        return pPixels;
    }

    return NULL;
}

unsigned char* Graphics::Surface_GrabRect(void* _pTexture, int x, int y, int w, int h)
{
    Texture* pTex = (Texture*)_pTexture;

    Graphics::Flush();
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glFlush();

    unsigned char* pPixels = (unsigned char*)MemoryManager::Alloc(
        4 * h * w,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);

    g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/Graphics_FunctionsM.cpp";
    g_DBG_context.line = 267;
    DBG_BIND_FRAMEBUFFER((int)pTex->m_pSurfaceID);
    glFlush();
    glReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pPixels);

    g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/Graphics_FunctionsM.cpp";
    g_DBG_context.line = 276;
    DBG_BIND_FRAMEBUFFER((int)g_CurrentFrameBuffer);
    return pPixels;
}

void Graphics::Surface_SetRect(void* _pBuffer, void* _pTexture, int x, int y, int w, int h)
{
    Texture* pTex = (Texture*)_pTexture;
    unsigned char* pBuf = (unsigned char*)_pBuffer;

    Graphics::Flush();

    int texW = pTex->width;
    int texH = pTex->height;
    int srcX = 0;
    int srcY = 0;
    int dstX = x;
    int dstY = y;
    int copyW = w;
    int copyH = h;

    if (x < 0)
    {
        copyW = w + x;
        srcX  = -x;
        dstX  = 0;
    }
    if (y < 0)
    {
        copyH = h + y;
        srcY  = -y;
        dstY  = 0;
    }

    if (dstX + copyW > texW)
    {
        copyW = texW - dstX;
    }
    if (dstY + copyH > texH)
    {
        copyH = texH - dstY;
    }

    if ((copyW > 0) && (copyH > 0))
    {
        GLint prevTex = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
        glBindTexture(GL_TEXTURE_2D, pTex->m_pTextureID);

        if ((srcX == 0) && (srcY == 0) && (copyW == w) && (copyH == h))
        {
            glTexSubImage2D(GL_TEXTURE_2D, 0, dstX, dstY, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pBuf);
        }
        else
        {
            int endY = dstY + copyH;
            if (endY > texH)
            {
                endY = texH;
            }
            unsigned char* pRow = pBuf + 4 * (w * srcY + srcX);
            for (int curY = dstY; curY < endY; ++curY)
            {
                glTexSubImage2D(GL_TEXTURE_2D, 0, dstX, curY, copyW, 1, GL_RGBA, GL_UNSIGNED_BYTE, pRow);
                pRow += 4 * w;
            }
        }
    }
}

void Graphics::SurfaceCopy(void* _pDest, int _dx, int _dy, void* _pSrc, int _x, int _y, int _w, int _h)
{
    Texture* pDest = (Texture*)_pDest;
    Texture* pSrc  = (Texture*)_pSrc;

    Graphics::Flush();

    yyMatrix savedMats[3];
    memcpy(savedMats, m_CurrentMatrix, sizeof(savedMats));

    g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/Graphics_FunctionsM.cpp";
    g_DBG_context.line = 401;
    DBG_BIND_FRAMEBUFFER((int)pDest->m_pSurfaceID);

    int savedRT = g_RenderTargetActive;
    g_RenderTargetActive = -1;
    GR_3D_Projection_Ortho(0.0f, 0.0f, (float)pDest->width, (float)pDest->height, 0.0f);
    glViewport(0, 0, pDest->width, pDest->height);
    glScissor(0, 0, pDest->width, pDest->height);
    g_RenderTargetActive = savedRT;

    float invW = 1.0f / (float)pSrc->width;
    float invH = 1.0f / (float)pSrc->height;

    DrawIt_Color(
        _pSrc,
        (float)_dx,
        (float)_dy,
        (float)(_dx + _w),
        (float)_dy,
        (float)(_dx + _w),
        (float)(_dy + _h),
        (float)_dx,
        (float)(_dy + _h),
        (float)_x * invW,
        (float)_y * invH,
        (float)(_x + _w) * invW,
        (float)(_y + _h) * invH,
        0xFFFFFFFFu,
        0xFFFFFFFFu,
        0xFFFFFFFFu,
        0xFFFFFFFFu);

    Graphics::Flush();

    memcpy(m_CurrentMatrix, savedMats, sizeof(savedMats));
    Graphics::SetMatrix(eM_World, savedMats[eM_World].m);
    Graphics::SetMatrix(eM_View, savedMats[eM_View].m);
    Graphics::SetMatrix(eM_Projection, savedMats[eM_Projection].m);
    Graphics::SetViewPort(old_view_port_x, old_view_port_y, old_view_port_w, old_view_port_h);

    g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/Graphics_FunctionsM.cpp";
    g_DBG_context.line = 443;
    DBG_BIND_FRAMEBUFFER((int)g_CurrentFrameBuffer);
}
