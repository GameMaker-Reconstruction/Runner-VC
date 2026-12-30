// ============================================================================
// Files/Graphics_API/CommonOpenGL/TexturesM.cpp
// Implements OpenGL texture creation, PNG/RAW/PVR loading, software mipmap
// generation, texture sampler state application, and the FBO render-target
// stack (including MRT color attachments and depth/stencil renderbuffers).
// ============================================================================

#include <alloca.h>
#include <stddef.h>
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

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_DEPTH24_STENCIL8
#define GL_DEPTH24_STENCIL8           0x88F0
#endif
#ifndef GL_DEPTH_STENCIL_ATTACHMENT
#define GL_DEPTH_STENCIL_ATTACHMENT   0x821A
#endif
#ifndef GL_STENCIL_INDEX8
#define GL_STENCIL_INDEX8             0x8D48
#endif

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Graphics_API/PNG_main.h"
#include "Files/Graphics_API/CommonOpenGL/GraphicsTypesM.h"

// ============================================================================
// External OpenGL / Materials / Display Dependencies
// ============================================================================

extern int          g_UsingGL2;
extern bool         g_GraphicsInitialised;
extern int          g_RenderTargetActive;
extern GLuint       g_defaultFramebuffer;
extern Texture*     g_pLastTexture;

extern bool         g_SupportNPOT;
extern bool         g_Support24bitDepth;
extern bool         g_SupportPackedDepthStencil;
extern bool         g_SupportSeparate8bitStencil;
extern bool         g_SupportDepthStencilAttachment;
extern bool         g_SupportMinMaxLOD;
extern bool         g_SupportLODBias;
extern bool         g_SupportAniso;
extern int          g_MaxAniso;

extern eFilter      g_TextureFilterMag[8];
extern eFilter      g_TextureFilterMin[8];
extern eFilter      g_TextureFilterMip[8];
extern eTextureWrap g_TextureWrapModeU[8];
extern eTextureWrap g_TextureWrapModeV[8];
extern float        g_TextureMinMip[8];
extern float        g_TextureMaxMip[8];
extern float        g_TextureMipBias[8];
extern int          g_TextureMaxAniso[8];

extern int          old_view_port_x;
extern int          old_view_port_y;
extern int          old_view_port_w;
extern int          old_view_port_h;

#if defined(__APPLE__)
extern bool         g_bForceSurfaceFlush;
extern void         GLUploadPVRTTexture(int _width, int _height, const void* _pData);
#endif

// ============================================================================
// Render Buffer Stack Entry (sizeof == 28)
// ============================================================================

struct RBStackEntry
{
    GLuint m_FBO;
    GLuint m_ColAttachments[4];
    int    m_width;
    int    m_height;

    RBStackEntry()
    {
        m_FBO               = 0;
        m_ColAttachments[0] = 0;
        m_ColAttachments[1] = 0;
        m_ColAttachments[2] = 0;
        m_ColAttachments[3] = 0;
        m_width             = -1;
        m_height            = -1;
    }
};

// ============================================================================
// File-Scope Globals
// ============================================================================

Texture*     g_pBlankTexture                 = NULL;
DBG_context  g_DBG_context;
int          MAX_TEXTURE_SIZE                = 2048;
GLuint       g_CurrentFrameBuffer            = 0;
void*        _pLastTexture[8]                = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
void*        _pLastActualTexture             = NULL;
int          g_CurrActiveTexture             = 0;
int          g_maxColAttachments             = 1;
GLenum       g_defaultDrawBuffer             = GL_FRONT;
bool         g_RenderBufferStackInitialised  = false;
int          g_DrawBuffersActive[4]          = { 0, 0, 0, 0 };
int          g_CurrFBOWidth                  = -1;
int          g_CurrFBOHeight                 = -1;
bool         g_ForceTextureSet               = false;

static RBStackEntry renderBufferStack[100];
static int          renderBufferStackTop     = 0;
static GLint        savedViewport[4]         = { 0, 0, 0, 0 };

// ============================================================================
// Forward Declarations
// ============================================================================

void _CreateTexture(Texture* pTexture, bool _invalidateState, eMipEnable _mipoptions);
void _CreateTextureIfInvalid(Texture* pTexture, bool _invalidateState, eMipEnable _mipoptions);
void _SetCurrentTextureSettings();
void _SetupRenderTargetFBO(Texture* _pTexture, int _width, int _height);

// ============================================================================
// Framebuffer Stack & Debug Helpers
// ============================================================================

void DBG_BIND_FRAMEBUFFER(int fbo)
{
    if (fbo == -1)
    {
        dbg_csol.Output("File: %s\n, Line: %d\n\n", g_DBG_context.file, g_DBG_context.line);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fbo);
}

void initRenderBufferStack()
{
    renderBufferStackTop = 0;
    renderBufferStack[0].m_FBO               = 0;
    renderBufferStack[0].m_ColAttachments[0] = 0;
    renderBufferStack[0].m_ColAttachments[1] = 0;
    renderBufferStack[0].m_ColAttachments[2] = 0;
    renderBufferStack[0].m_ColAttachments[3] = 0;
    renderBufferStack[0].m_width             = g_DeviceWidth;
    renderBufferStack[0].m_height            = g_DeviceHeight;

    g_CurrFBOWidth      = g_DeviceWidth;
    g_CurrFBOHeight     = g_DeviceHeight;
    g_maxColAttachments = 1;
    glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &g_maxColAttachments);
    if (g_maxColAttachments > 4)
    {
        g_maxColAttachments = 4;
    }
    glGetIntegerv(GL_DRAW_BUFFER, (GLint*)&g_defaultDrawBuffer);
    g_RenderBufferStackInitialised = true;
}

int countRenderBufferStack()
{
    if (!g_RenderBufferStackInitialised)
    {
        initRenderBufferStack();
    }
    return renderBufferStackTop;
}

bool pushRenderBufferStack()
{
    if (!g_RenderBufferStackInitialised)
    {
        initRenderBufferStack();
    }
    if (renderBufferStackTop <= 99)
    {
        int prev = renderBufferStackTop++;
        renderBufferStack[renderBufferStackTop] = renderBufferStack[prev];
        return true;
    }
    return false;
}

void popRenderBufferStack()
{
    if (!g_RenderBufferStackInitialised)
    {
        initRenderBufferStack();
    }
    if (renderBufferStackTop > 0)
    {
        --renderBufferStackTop;
    }
    else
    {
        renderBufferStackTop = 0;
    }
}

RBStackEntry topRenderBufferStack()
{
    if (!g_RenderBufferStackInitialised)
    {
        initRenderBufferStack();
    }
    if (renderBufferStackTop <= 0)
    {
        return RBStackEntry();
    }
    return renderBufferStack[renderBufferStackTop - 1];
}

bool isTextureBoundAsRenderTarget(Texture* _pTex)
{
#if defined(__APPLE__)
    if ((_pTex == NULL) || (_pTex->m_pSurfaceID == 0))
#else
    if ((_pTex == NULL) || (_pTex->m_pSurface == NULL))
#endif
    {
        return false;
    }
    if (!g_RenderBufferStackInitialised || (renderBufferStackTop < 0))
    {
        return false;
    }
    for (int i = 0; i < 4; ++i)
    {
        if (renderBufferStack[renderBufferStackTop].m_ColAttachments[i] == _pTex->m_pSurfaceID)
        {
            return true;
        }
    }
    return false;
}

void _UpdateActiveDrawBuffers()
{
    RBStackEntry& cur = renderBufferStack[renderBufferStackTop];
    if (cur.m_FBO != 0)
    {
        GLenum* bufs = (GLenum*)alloca(sizeof(GLenum) * g_maxColAttachments);
        bufs[0] = GL_COLOR_ATTACHMENT0;
        int count = 1;
        for (int i = 1; i < g_maxColAttachments; ++i)
        {
            if (cur.m_ColAttachments[i] != 0)
            {
                bufs[count++] = (GLenum)(GL_COLOR_ATTACHMENT0 + i);
            }
        }
        glDrawBuffers(count, bufs);
    }
    else
    {
        glDrawBuffer(g_defaultDrawBuffer);
    }
}

void bindFBO(int _fbo, int _width, int _height)
{
    RBStackEntry& cur = renderBufferStack[renderBufferStackTop];
    if (cur.m_FBO != 0)
    {
        for (int i = 1; i < g_maxColAttachments; ++i)
        {
            if (cur.m_ColAttachments[i] != 0)
            {
                glFramebufferTexture2D(GL_FRAMEBUFFER, (GLenum)(GL_COLOR_ATTACHMENT0 + i), GL_TEXTURE_2D, 0, 0);
                cur.m_ColAttachments[i] = 0;
            }
        }
    }

    g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/TexturesM.cpp";
    g_DBG_context.line = 370;
    DBG_BIND_FRAMEBUFFER(_fbo);

    cur.m_FBO            = (GLuint)_fbo;
    cur.m_width          = _width;
    cur.m_height         = _height;
    g_CurrentFrameBuffer = (GLuint)_fbo;
    g_CurrFBOWidth       = _width;
    g_CurrFBOHeight      = _height;
    _UpdateActiveDrawBuffers();
}

bool isSurfaceBoundAsTexture(int _surfaceID)
{
    for (int i = 0; i < 8; ++i)
    {
        Texture* pTex = (Texture*)_pLastTexture[i];
        if ((pTex != NULL) && (pTex->m_pSurfaceID != 0) && ((int)pTex->m_pSurfaceID == _surfaceID))
        {
            return true;
        }
    }
    return false;
}

// ============================================================================
// Blank Texture & Resource Init/Teardown
// ============================================================================

void FreeTextureResources()
{
    if (g_pBlankTexture != NULL)
    {
        Graphics::FreeTexture(g_pBlankTexture);
        g_pBlankTexture = NULL;
    }
}

void SetupBlankTexture()
{
    Texture* pTex = (Texture*)Graphics::CreateTexture(16, 16, 1, eTextureFlags_NoFlags, eTextureFormat_A8R8G8B8);
    g_pBlankTexture = pTex;
    unsigned char buf[16 * 16 * 4];
    memset(buf, 0xFF, sizeof(buf));
    Graphics::CopySurface(pTex, 0, 16, 16, buf);
}

void InitTextureResources()
{
    FreeTextureResources();
    SetupBlankTexture();
}

// ============================================================================
// Power-Of-Two & Sampler State Helpers
// ============================================================================

bool _IsPowerOfTwo(int _val)
{
    return (_val != 0) && (((_val - 1) & _val) == 0);
}

void _SetTextureNPOTFlags(Texture* _pTexture)
{
    if (!_IsPowerOfTwo(_pTexture->width) || !_IsPowerOfTwo(_pTexture->height))
    {
        _pTexture->m_Flags |= eInternalTextureFlags_NPOT;
    }
}

inline GLenum GetMinFilteringMode(eFilter _minFilter, eFilter _mipFilter)
{
    static const GLenum filtermodes[eFilter_MAX][eFilter_MAX] =
    {
        { GL_NEAREST_MIPMAP_NEAREST, GL_LINEAR_MIPMAP_NEAREST, GL_LINEAR_MIPMAP_NEAREST },
        { GL_NEAREST_MIPMAP_LINEAR,  GL_LINEAR_MIPMAP_LINEAR,  GL_LINEAR_MIPMAP_LINEAR  },
        { GL_NEAREST_MIPMAP_LINEAR,  GL_LINEAR_MIPMAP_LINEAR,  GL_LINEAR_MIPMAP_LINEAR  },
    };
    return filtermodes[_mipFilter][_minFilter];
}

void _SetCurrentTextureSettings()
{
    int stage = g_CurrActiveTexture;
    eTextureWrap wrapU = g_TextureWrapModeU[stage];
    eTextureWrap wrapV = g_TextureWrapModeV[stage];
    Texture* pTex = (Texture*)_pLastTexture[stage];
    bool hasMips = (pTex != NULL) && ((pTex->m_Flags & eInternalTextureFlags_HasMips) != 0);

    GLfloat magFilter = (g_TextureFilterMag[stage] == eFilter_LinearFiltering) ? (GLfloat)GL_LINEAR : (GLfloat)GL_NEAREST;
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);

    eFilter minFilter = g_TextureFilterMin[stage];
    if (hasMips)
    {
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (GLfloat)GetMinFilteringMode(minFilter, g_TextureFilterMip[stage]));
        if (g_SupportLODBias)
        {
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, g_TextureMipBias[stage]);
        }
        if (g_SupportAniso)
        {
            if (g_TextureFilterMip[stage] == eFilter_AnisotropicFiltering)
            {
                int aniso = g_TextureMaxAniso[stage];
                if (aniso > g_MaxAniso)
                {
                    aniso = g_MaxAniso;
                }
                glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, (GLfloat)aniso);
            }
            else
            {
                glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 1.0f);
            }
        }
        if (g_SupportMinMaxLOD)
        {
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_LOD, g_TextureMinMip[stage]);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_LOD, g_TextureMaxMip[stage]);
        }
    }
    else
    {
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                        (minFilter == eFilter_LinearFiltering) ? (GLfloat)GL_LINEAR : (GLfloat)GL_NEAREST);
    }

    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (wrapU == eTextureWrap_Clamp) ? (GLfloat)GL_CLAMP_TO_EDGE : (GLfloat)GL_REPEAT);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (wrapV == eTextureWrap_Clamp) ? (GLfloat)GL_CLAMP_TO_EDGE : (GLfloat)GL_REPEAT);
}

void _InvalidateTextureState()
{
    if (g_UsingGL2 == 1)
    {
        if (_pLastTexture[g_CurrActiveTexture] != g_pBlankTexture)
        {
            ++g_numTextureSwaps;
        }
        _pLastTexture[g_CurrActiveTexture] = NULL;
        if (g_pBlankTexture != NULL)
        {
            _CreateTextureIfInvalid(g_pBlankTexture, false, eMipEnable_DontCare);
            glBindTexture(GL_TEXTURE_2D, g_pBlankTexture->m_pTextureID);
            _SetCurrentTextureSettings();
        }
    }
}

void UpdateCurrentTextureSettings(int _stage)
{
    if (g_UsingGL2 == 1)
    {
        if (g_CurrActiveTexture != _stage)
        {
            g_CurrActiveTexture = _stage;
            glActiveTexture((GLenum)(GL_TEXTURE0 + _stage));
        }
        if (_pLastTexture[g_CurrActiveTexture] != NULL)
        {
            _SetCurrentTextureSettings();
        }
    }
}

void ResetCurrentTextures()
{
    g_ForceTextureSet = true;
    for (int i = 0; i < 8; ++i)
    {
        Graphics::SetTexture(i, _pLastTexture[i]);
    }
    g_ForceTextureSet = false;
}

int GetPOW2Size(int _size)
{
    if (MAX_TEXTURE_SIZE <= 0)
    {
        return MAX_TEXTURE_SIZE;
    }
    int pow2 = 1;
    while (pow2 < _size)
    {
        pow2 *= 2;
        if (pow2 > MAX_TEXTURE_SIZE)
        {
            return MAX_TEXTURE_SIZE;
        }
    }
    return pow2;
}

void ScaleTexture(int _destw, int _desth, uint32* _pDest, int _srcw, int _srch, uint32* _pTexture)
{
    dbg_csol.Output("ScaleTexture( %d, %d, 0x%X, %d,%d, 0x%X\n", _destw, _desth, _pDest, _srcw, _srch, _pTexture);
    if (_desth <= 0)
    {
        return;
    }

    int stepX = (_destw > 0) ? ((_srcw << 16) / _destw) : 0;
    int stepY = (_srch << 16) / _desth;
    int srcYFP = 0;
    int dstOff = 0;
    int totalDst = _destw * _desth;

    for (int y = 0; y < _desth; ++y)
    {
        int rowBase = _srcw * (srcYFP >> 16);
        int srcXFP = 0;
        for (int x = 0; x < _destw; ++x)
        {
            _pDest[dstOff + x] = _pTexture[rowBase + (srcXFP >> 16)];
            srcXFP += stepX;
        }
        dstOff += _destw;
        srcYFP += stepY;
        if (dstOff > totalDst)
        {
            break;
        }
    }
}

// ============================================================================
// Render Target FBO Setup & Mipmap Generation
// ============================================================================

void _SetupRenderTargetFBO(Texture* _pTexture, int _width, int _height)
{
    if ((_pTexture == NULL) || (_pTexture->m_pTextureID == (unsigned int)-1))
    {
        return;
    }

    glBindTexture(GL_TEXTURE_2D, _pTexture->m_pTextureID);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (GLfloat)GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (GLfloat)GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (GLfloat)GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (GLfloat)GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &_pTexture->m_pSurfaceID);
    g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/TexturesM.cpp";
    g_DBG_context.line = 1091;
    DBG_BIND_FRAMEBUFFER((int)_pTexture->m_pSurfaceID);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _pTexture->m_pTextureID, 0);

    glGenRenderbuffers(1, &_pTexture->m_pDepthID);
    glBindRenderbuffer(GL_RENDERBUFFER, _pTexture->m_pDepthID);

    if (g_SupportPackedDepthStencil)
    {
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, _width, _height);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        if (g_SupportDepthStencilAttachment)
        {
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, _pTexture->m_pDepthID);
        }
        else
        {
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, _pTexture->m_pDepthID);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, _pTexture->m_pDepthID);
        }
    }
    else
    {
        GLenum depthFmt = g_Support24bitDepth ? GL_DEPTH_COMPONENT24 : GL_DEPTH_COMPONENT16;
        glRenderbufferStorage(GL_RENDERBUFFER, depthFmt, _width, _height);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, _pTexture->m_pDepthID);

        if (g_SupportSeparate8bitStencil)
        {
            glGenRenderbuffers(1, &_pTexture->m_pStencilID);
            dbg_csol.Output("StencilID: %d\n", _pTexture->m_pStencilID);
            glBindRenderbuffer(GL_RENDERBUFFER, _pTexture->m_pStencilID);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX8, _width, _height);
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, _pTexture->m_pStencilID);
        }
    }

    glViewport(0, 0, _width, _height);
    glScissor(0, 0, _width, _height);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClearDepth(1.0);
    glDisable(GL_SCISSOR_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);
    glViewport(old_view_port_x, old_view_port_y, old_view_port_w, old_view_port_h);
    glScissor(old_view_port_x, old_view_port_y, old_view_port_w, old_view_port_h);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        dbg_csol.Output("CreateTexture(): Ooops frame buffer Kaput(1) 0x%04x (%d)\n", status, status);
    }

    g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/TexturesM.cpp";
    g_DBG_context.line = 1163;
    DBG_BIND_FRAMEBUFFER((int)g_CurrentFrameBuffer);
}

void gluBuild2DMipmaps(GLenum _target, GLint _internalFormat, GLsizei _width, GLsizei _height, GLenum _format, GLenum _type, const void* _pData)
{
    glTexImage2D(_target, 0, _internalFormat, _width, _height, 0, _format, _type, _pData);

    int curW = _width;
    int curH = _height;
    int level = 1;
    uint8* pBuf = (uint8*)_pData;

    while ((curW >= 4) && (curH >= 4))
    {
        int nextW = curW / 2;
        int nextH = curH / 2;
        if (_format == GL_RGBA)
        {
            HalfTextureRGBA(nextW, nextH, (uint32*)pBuf, curW, curH, (uint32*)pBuf);
        }
        else
        {
            HalfTextureRGB(nextW, nextH, pBuf, curW, curH, pBuf);
        }
        glTexImage2D(_target, level, _internalFormat, nextW, nextH, 0, _format, _type, pBuf);
        curW = nextW;
        curH = nextH;
        ++level;
    }
}

void _PNG_setTexture(Texture* pTexture, int color_type, int twidth, int theight, int rowbytes, int bit_depth, png_byte* image_data)
{
    GLuint texID = 0;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    dbg_csol.Output("width=%d, height=%d, stride=%d bit_depth=%d, color_type=%d", twidth, theight, rowbytes, bit_depth, color_type);
    GLenum fmt = (color_type == 2) ? GL_RGB : GL_RGBA;
    gluBuild2DMipmaps(GL_TEXTURE_2D, (GLint)fmt, twidth, theight, fmt, GL_UNSIGNED_BYTE, image_data);
    pTexture->m_pTextureID = texID;
}

void GenerateMips(Texture* _pTexture, int _basewidth, int _baseheight, int _stride, char* _pData)
{
    int nextW = (_basewidth > 1) ? (_basewidth / 2) : 1;
    int nextH = (_baseheight > 1) ? (_baseheight / 2) : 1;

    char* pBuf0 = (char*)MemoryManager::Alloc(
        (size_t)(nextW * nextH * _stride),
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);
    char* pBuf1 = (char*)MemoryManager::Alloc(
        (size_t)(nextW * nextH * _stride),
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);
    char* bufs[2] = { pBuf0, pBuf1 };

    int curW  = _basewidth;
    int curH  = _baseheight;
    int level = 1;
    int toggle = 0;
    uint32* pSrc = (uint32*)_pData;

    while ((curW != 1) || (curH != 1))
    {
        uint32* pDst = (uint32*)bufs[toggle];
        if ((curW == 1) || (curH == 1))
        {
            for (int i = 0; i < nextH; ++i)
            {
                uint32 p0 = pSrc[2 * i];
                uint32 p1 = pSrc[2 * i + 1];
                uint32 r = (((p0 & 0x000000FFu) + (p1 & 0x000000FFu)) >> 1) & 0x000000FFu;
                uint32 g = (((p0 & 0x0000FF00u) + (p1 & 0x0000FF00u)) >> 1) & 0x0000FF00u;
                uint32 b = (((p0 & 0x00FF0000u) + (p1 & 0x00FF0000u)) >> 1) & 0x00FF0000u;
                uint32 a = ((((p0 >> 8) & 0x00FF0000u) + ((p1 >> 8) & 0x00FF0000u)) << 7) & 0xFF000000u;
                pDst[i] = r | g | b | a;
            }
        }
        else
        {
            int count = nextW * nextH;
            for (int i = 0; i < count; ++i)
            {
                int row = i / nextW;
                int col = i % nextW;
                int idx0 = 2 * (col + row * curW);
                int idx1 = idx0 + curW;
                uint32 p00 = pSrc[idx0];
                uint32 p01 = pSrc[idx0 + 1];
                uint32 p10 = pSrc[idx1];
                uint32 p11 = pSrc[idx1 + 1];

                uint32 r = (((p00 & 0x000000FFu) + (p01 & 0x000000FFu) + (p10 & 0x000000FFu) + (p11 & 0x000000FFu)) >> 2) & 0x000000FFu;
                uint32 g = (((p00 & 0x0000FF00u) + (p01 & 0x0000FF00u) + (p10 & 0x0000FF00u) + (p11 & 0x0000FF00u)) >> 2) & 0x0000FF00u;
                uint32 b = (((p00 & 0x00FF0000u) + (p01 & 0x00FF0000u) + (p10 & 0x00FF0000u) + (p11 & 0x00FF0000u)) >> 2) & 0x00FF0000u;
                uint32 a = ((((p00 >> 8) & 0x00FF0000u) + ((p01 >> 8) & 0x00FF0000u) + ((p10 >> 8) & 0x00FF0000u) + ((p11 >> 8) & 0x00FF0000u)) << 6) & 0xFF000000u;
                pDst[i] = r | g | b | a;
            }
        }

        glTexImage2D(GL_TEXTURE_2D, level, GL_RGBA, nextW, nextH, 0, GL_RGBA, GL_UNSIGNED_BYTE, pDst);

        curW = nextW;
        curH = nextH;
        nextW = (curW > 1) ? (curW / 2) : 1;
        nextH = (curH > 1) ? (curH / 2) : 1;
        pSrc = pDst;
        toggle ^= 1;
        ++level;
    }

    _pTexture->m_Flags |= eInternalTextureFlags_HasMips;
    MemoryManager::Free(pBuf0);
    MemoryManager::Free(pBuf1);
}

int LoadTextureFromPNG(Texture* pTexture, eMipEnable _mipoptions)
{
    int w = 0;
    int h = 0;
    bool allowScale = ((pTexture->m_Flags & eInternalTextureFlags_NoScaling) == 0);
    unsigned char* pPixels = ReadPNGFile(pTexture->m_pFile, pTexture->m_size, &w, &h, allowScale);
    if (pPixels == NULL)
    {
        dbg_csol.Output("LoadTextureFromPNG :: a PNG error occured");
        return 0;
    }

    _InvalidateTextureState();

    pTexture->width  = w;
    pTexture->height = h;

    GLuint texID = 0;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pPixels);

    pTexture->m_Flags |= eInternalTextureFlags_SupportsMips;
    if ((_mipoptions == eMipEnable_On)
        || ((_mipoptions == eMipEnable_OnlyMarked) && ((pTexture->m_Flags & eInternalTextureFlags_GenerateMips) != 0)))
    {
        GenerateMips(pTexture, w, h, 4, (char*)pPixels);
    }

    FreePNGFile();
    pTexture->m_pTextureID = texID;
    pTexture->TextureType  = eTextureFormat_A8R8G8B8;
    return (int)texID;
}

void _CreateTextureIfInvalid(Texture* pTexture, bool _invalidateState, eMipEnable _mipoptions)
{
    if (pTexture == NULL)
    {
        return;
    }

    bool needRecreate = (pTexture->m_pTextureID == (unsigned int)-1);
    if (_mipoptions == eMipEnable_Off)
    {
        if ((pTexture->m_Flags & eInternalTextureFlags_HasMips) != 0)
        {
            needRecreate = true;
        }
    }
    else if (_mipoptions == eMipEnable_OnlyMarked)
    {
        if ((pTexture->m_Flags & (eInternalTextureFlags_GenerateMips | eInternalTextureFlags_HasMips)) == eInternalTextureFlags_GenerateMips)
        {
            needRecreate = true;
        }
    }
    else if (_mipoptions == eMipEnable_On)
    {
        if ((pTexture->m_Flags & (eInternalTextureFlags_SupportsMips | eInternalTextureFlags_HasMips)) == eInternalTextureFlags_SupportsMips)
        {
            needRecreate = true;
        }
    }

    if (!needRecreate)
    {
        return;
    }

    Graphics::FlushTexture(pTexture);
    _CreateTexture(pTexture, _invalidateState, _mipoptions);
}

void _CreateTexture(Texture* pTexture, bool _invalidateState, eMipEnable _mipoptions)
{
    if ((g_UsingGL2 == 1) && _invalidateState)
    {
        _InvalidateTextureState();
    }

    if (pTexture->m_pFile == NULL)
    {
        dbg_csol.Output("Texture #1 %d,%d\n", pTexture->width, pTexture->height);
        if (pTexture->m_pAlignedBuffer == NULL)
        {
            glGenTextures(1, &pTexture->m_pTextureID);
            glBindTexture(GL_TEXTURE_2D, pTexture->m_pTextureID);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, pTexture->width, pTexture->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
            _SetupRenderTargetFBO(pTexture, pTexture->width, pTexture->height);
        }
        else
        {
            dbg_csol.Output("Texture #2 %d,%d\n", pTexture->width, pTexture->height);
            glGenTextures(1, &pTexture->m_pTextureID);
            glBindTexture(GL_TEXTURE_2D, pTexture->m_pTextureID);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, pTexture->width, pTexture->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pTexture->m_pAlignedBuffer);
            pTexture->m_Flags |= eInternalTextureFlags_SupportsMips;
            if ((_mipoptions == eMipEnable_On)
                || ((_mipoptions == eMipEnable_OnlyMarked) && ((pTexture->m_Flags & eInternalTextureFlags_GenerateMips) != 0)))
            {
                GenerateMips(pTexture, pTexture->width, pTexture->height, 4, (char*)pTexture->m_pAlignedBuffer);
            }
        }
    }
    else
    {
        uint32* pHdr = (uint32*)pTexture->m_pFile;
        if (pHdr[0] == 0x474E5089u) // PNG
        {
            dbg_csol.Output("Texture #3 %d,%d\n", pTexture->width, pTexture->height);
            LoadTextureFromPNG(pTexture, _mipoptions);
        }
        else if (pHdr[0] == 0x20574152u) // "RAW "
        {
            int w   = (int)pHdr[1];
            int h   = (int)pHdr[2];
            int fmt = (int)pHdr[3];
            pTexture->width  = w;
            pTexture->height = h;
            glGenTextures(1, &pTexture->m_pTextureID);
            glBindTexture(GL_TEXTURE_2D, pTexture->m_pTextureID);
            if (fmt == 1)
            {
                pTexture->TextureType = eTextureFormat_A4R4G4B4;
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, pHdr + 4);
            }
            else
            {
                pTexture->TextureType = eTextureFormat_A8R8G8B8;
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pHdr + 4);
                pTexture->m_Flags |= eInternalTextureFlags_SupportsMips;
                if ((_mipoptions == eMipEnable_On)
                    || ((_mipoptions == eMipEnable_OnlyMarked) && ((pTexture->m_Flags & eInternalTextureFlags_GenerateMips) != 0)))
                {
                    GenerateMips(pTexture, w, h, 4, (char*)(pHdr + 4));
                }
            }
        }
        else if (pHdr[11] == 0x21525650u) // "PVR!"
        {
            pTexture->height      = (int)pHdr[1];
            pTexture->width       = (int)pHdr[2];
            pTexture->TextureType = eTextureFormat_A8R8G8B8;
            glGenTextures(1, &pTexture->m_pTextureID);
            glBindTexture(GL_TEXTURE_2D, pTexture->m_pTextureID);
#if defined(__APPLE__)
            GLUploadPVRTTexture(pTexture->width, pTexture->height, pTexture->m_pFile);
#endif
        }
        else
        {
            dbg_csol.Output("FAILED\n");
        }
    }

    _SetTextureNPOTFlags(pTexture);
}

unsigned char* _GetCPUSideTextureData(Texture* pTexture, bool& _isPNG)
{
    _isPNG = false;
    if (pTexture->m_pFile == NULL)
    {
        return (unsigned char*)pTexture->m_pAlignedBuffer;
    }

    uint32* pHdr = (uint32*)pTexture->m_pFile;
    if (pHdr[0] == 0x474E5089u)
    {
        int w = 0;
        int h = 0;
        unsigned char* pData = ReadPNGFile(pHdr, pTexture->m_size, &w, &h, false);
        if (pData != NULL)
        {
            _isPNG = true;
            return pData;
        }
        return NULL;
    }
    if (pHdr[0] == 0x20574152u)
    {
        if (pHdr[3] != 1)
        {
            return (unsigned char*)(pHdr + 4);
        }
        return NULL;
    }
    if (pHdr[11] != 0x21525650u)
    {
        dbg_csol.Output("FAILED\n");
    }
    return NULL;
}

void _SetTextureInfo(Texture* pTexture)
{
    uint32* pHdr = (uint32*)pTexture->m_pFile;
    if (pHdr[0] == 0x474E5089u)
    {
        getTextureInfo(pTexture);
        return;
    }
    if (pHdr[0] == 0x20574152u)
    {
        pTexture->width  = (int)pHdr[1];
        pTexture->height = (int)pHdr[2];
        if (pHdr[3] == 1)
        {
            pTexture->TextureType = eTextureFormat_A4R4G4B4;
            return;
        }
        pTexture->TextureType = eTextureFormat_A8R8G8B8;
        return;
    }
    if (pHdr[11] == 0x21525650u)
    {
        pTexture->height      = (int)pHdr[1];
        pTexture->width       = (int)pHdr[2];
        pTexture->TextureType = eTextureFormat_A8R8G8B8;
    }
}

// ============================================================================
// Graphics Texture & Render Target Interface Methods
// ============================================================================

void Graphics::SetTexture(int _stage, void* _pTexture)
{
    Texture* pTex = (Texture*)_pTexture;
    if ((g_UsingGL2 != 1) || ((unsigned int)_stage > 7u))
    {
        return;
    }

    if (!g_ForceTextureSet && (_pLastTexture[_stage] == pTex))
    {
        if (pTex == NULL)
        {
            if ((g_pBlankTexture != NULL) && (g_pBlankTexture->m_pTextureID != (unsigned int)-1))
            {
                return;
            }
        }
        else if (pTex->m_pTextureID != (unsigned int)-1)
        {
            return;
        }
    }

    if (!g_GraphicsInitialised)
    {
        return;
    }

    if (g_CurrActiveTexture != _stage)
    {
        g_CurrActiveTexture = _stage;
        glActiveTexture((GLenum)(GL_TEXTURE0 + _stage));
    }

    if (pTex == NULL)
    {
        if (g_pBlankTexture == NULL)
        {
            return;
        }
        _CreateTextureIfInvalid(g_pBlankTexture, false, eMipEnable_DontCare);
        ++g_numTextureSwaps;
        glBindTexture(GL_TEXTURE_2D, g_pBlankTexture->m_pTextureID);
        _pLastTexture[g_CurrActiveTexture] = NULL;
        _SetCurrentTextureSettings();
        return;
    }

    if (isTextureBoundAsRenderTarget(pTex))
    {
        dbg_csol.Output("Trying to set texture that is also bound as surface - bailing...\n");
        return;
    }

    eMipEnable mip = (eMipEnable)g_States.GetSamplerState(_stage, eSamplerState_MipEnable);
    _CreateTextureIfInvalid(pTex, true, mip);
    ++g_numTextureSwaps;
    glBindTexture(GL_TEXTURE_2D, pTex->m_pTextureID);
    _pLastTexture[g_CurrActiveTexture] = pTex;
    _SetCurrentTextureSettings();
}

void Graphics::FlushTexture(void* _pTexture)
{
    Texture* pTex = (Texture*)_pTexture;
#if defined(__APPLE__)
    if (g_bForceSurfaceFlush || (pTex->m_pSurfaceID == (unsigned int)-1))
#endif
    {
        if (pTex->m_pTextureID != (unsigned int)-1)
        {
            glDeleteTextures(1, &pTex->m_pTextureID);
            pTex->m_pTextureID = (unsigned int)-1;
        }
        if (pTex->m_pSurfaceID != (unsigned int)-1)
        {
            glDeleteFramebuffers(1, &pTex->m_pSurfaceID);
            pTex->m_pSurfaceID = (unsigned int)-1;
        }
        if (pTex->m_pDepthID != (unsigned int)-1)
        {
            glDeleteRenderbuffers(1, &pTex->m_pDepthID);
            pTex->m_pDepthID = (unsigned int)-1;
        }
        if (pTex->m_pStencilID != (unsigned int)-1)
        {
            glDeleteRenderbuffers(1, &pTex->m_pStencilID);
            pTex->m_pStencilID = (unsigned int)-1;
        }
    }
}

void Graphics::FreeTexture(void* _pTexture)
{
    Texture* pTex = (Texture*)_pTexture;
    if (g_pLastTexture == pTex)
    {
        g_pLastTexture = NULL;
    }

#if defined(__APPLE__)
    if (pTex->m_pTextureID != (unsigned int)-1)
    {
        glDeleteTextures(1, &pTex->m_pTextureID);
        pTex->m_pTextureID = (unsigned int)-1;
    }
    if (pTex->m_pSurfaceID != (unsigned int)-1)
    {
        glDeleteFramebuffers(1, &pTex->m_pSurfaceID);
        pTex->m_pSurfaceID = (unsigned int)-1;
    }
    if (pTex->m_pDepthID != (unsigned int)-1)
    {
        glDeleteRenderbuffers(1, &pTex->m_pDepthID);
        pTex->m_pDepthID = (unsigned int)-1;
    }
    if (pTex->m_pStencilID != (unsigned int)-1)
    {
        glDeleteRenderbuffers(1, &pTex->m_pStencilID);
        pTex->m_pStencilID = (unsigned int)-1;
    }
#else
    Graphics::FlushTexture(pTex);
#endif

    MemoryManager::Free(pTex->m_pBasePointer);
    pTex->m_pFile        = NULL;
    pTex->m_pBasePointer = NULL;

    delete pTex;
}

void* Graphics::CreateTexture(int _width, int _height, int _numMips, eTextureFlags _flags, eTextureFormat _format)
{
    if ((_width == 0) || (_height == 0))
    {
        Texture* pEmpty = new Texture();
        pEmpty->width            = 0;
        pEmpty->height           = 0;
        pEmpty->numMips          = 0;
        pEmpty->TextureType      = _format;
        pEmpty->m_pBasePointer   = NULL;
        pEmpty->m_pAlignedBuffer = NULL;
        return pEmpty;
    }

    int w = _width;
    int h = _height;
    if (!g_SupportNPOT)
    {
        w = GetPOW2Size(_width);
        h = GetPOW2Size(_height);
    }

    Texture* pTex = new Texture();
    pTex->width        = w;
    pTex->height       = h;
    pTex->numMips      = _numMips;
    pTex->TextureType  = _format;
    pTex->m_pStencilID = (unsigned int)-1;
    pTex->m_pDepthID   = (unsigned int)-1;
    pTex->m_pSurfaceID = (unsigned int)-1;
    pTex->m_pTextureID = (unsigned int)-1;

    _InvalidateTextureState();

    if ((_flags & eTextureFlags_RenderTarget) != 0)
    {
        pTex->m_pBasePointer   = NULL;
        pTex->m_pAlignedBuffer = NULL;
        glGenTextures(1, &pTex->m_pTextureID);
        glBindTexture(GL_TEXTURE_2D, pTex->m_pTextureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        _SetTextureNPOTFlags(pTex);
        _SetupRenderTargetFBO(pTex, w, h);
    }
    else
    {
        void* pMem = MemoryManager::Alloc((size_t)(4 * w * h + 16), "Files/Graphics_API/CommonOpenGL/TexturesM.cpp", 1286, false);
        pTex->m_pBasePointer   = pMem;
        pTex->m_pAlignedBuffer = pMem;
    }

    return pTex;
}

void* Graphics::CreateTextureFromFile(uint8* _pFile, uint32 _size, ImageInfo* _pInfo, eTextureFormat _format, bool _allowScaling)
{
    Texture* pTex = new Texture();
    pTex->m_pFile      = _pFile;
    pTex->m_size       = (int)_size;
    pTex->TextureType  = _format;
    pTex->m_pStencilID = (unsigned int)-1;
    pTex->m_pDepthID   = (unsigned int)-1;
    pTex->m_pSurfaceID = (unsigned int)-1;
    pTex->m_pTextureID = (unsigned int)-1;

    if (!_allowScaling)
    {
        pTex->m_Flags = eInternalTextureFlags_NoScaling;
    }

    _SetTextureInfo(pTex);

    _pInfo->width      = (uint32)pTex->width;
    _pInfo->height     = (uint32)pTex->height;
    _pInfo->mipLevels  = 0;
    _pInfo->fileFormat = (uint32)pTex->TextureType;
    _pInfo->depth      = (pTex->TextureType == eTextureFormat_A8R8G8B8) ? 32u : 16u;
    return pTex;
}

void* Graphics::CreateTextureFromData(uint8* _pFile, int _w, int _h, ImageInfo* _pInfo, eTextureFormat _format)
{
    (void)_format;

    int w = g_SupportNPOT ? _w : GetPOW2Size(_w);
    int h = g_SupportNPOT ? _h : GetPOW2Size(_h);

    _pInfo->width        = (uint32)w;
    _pInfo->height       = (uint32)h;
    _pInfo->mipLevels    = 0;
    _pInfo->resourceType = 0xFFFFFFFFu;
    _pInfo->depth        = 32;
    _pInfo->fileFormat   = eTextureFormat_A8R8G8B8;
    _pInfo->format       = eTextureFormat_A8R8G8B8;

    void* pTex = Graphics::CreateTexture(_w, _h, 0, eTextureFlags_NoFlags, eTextureFormat_A8R8G8B8);
    if (pTex != NULL)
    {
        Graphics::CopySurface(pTex, 0, _w, _h, _pFile);
    }
    return pTex;
}

bool Graphics::CopySurface(void* _pTexture, int _level, int _width, int _height, void* _pData)
{
    (void)_level;
    Texture* pTex = (Texture*)_pTexture;

    if ((pTex->height != 0) && (pTex->width != 0) && (_width != 0) && (_height != 0))
    {
        char* pDst = (char*)pTex->m_pAlignedBuffer;
        char* pSrc = (char*)_pData;
        if ((pTex->width > _width) || (pTex->height > _height))
        {
            memset(pDst, 0, (size_t)(4 * pTex->width * pTex->height));
        }
        size_t srcPitch = (size_t)(4 * _width);
        size_t dstPitch = (size_t)(4 * pTex->width);
        for (int row = 0; row < _height; ++row)
        {
            memcpy(pDst, pSrc, srcPitch);
            pSrc += srcPitch;
            pDst += dstPitch;
        }
        _CreateTextureIfInvalid(pTex, true, eMipEnable_DontCare);
        dbg_csol.Output("finished(2)!!\n");
    }
    return true;
}

bool Graphics::UpdateRegion(void* _pTexture, int _x, int _y, int _width, int _height)
{
    Texture* pTex = (Texture*)_pTexture;
    if ((pTex == NULL) || (pTex->m_pAlignedBuffer == NULL))
    {
        return false;
    }
    if (pTex->m_pTextureID == (unsigned int)-1)
    {
        return true;
    }

    int x0 = (_x < 0) ? 0 : _x;
    int y0 = (_y < 0) ? 0 : _y;
    if ((x0 >= pTex->width) || (y0 >= pTex->height))
    {
        return true;
    }

    int x1 = _x + _width;
    int y1 = _y + _height;
    if ((x1 < 0) || (y1 < 0))
    {
        return true;
    }
    if (x1 > pTex->width)
        x1 = pTex->width;
    if (y1 > pTex->height)
        y1 = pTex->height;

    int copyW = x1 - x0;
    int copyH = y1 - y0;
    if ((copyW <= 0) || (copyH <= 0))
    {
        return true;
    }

    size_t rowBytes = (size_t)(4 * copyW);
    unsigned char* pPixels = (unsigned char*)MemoryManager::Alloc(
        rowBytes * (size_t)copyH,
        "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
        70,
        true);

    size_t srcPitch = (size_t)(4 * pTex->width);
    unsigned char* pSrc = (unsigned char*)pTex->m_pAlignedBuffer + 4 * (x0 + y0 * pTex->width);
    unsigned char* pDst = pPixels;
    for (int row = 0; row < copyH; ++row)
    {
        memcpy(pDst, pSrc, rowBytes);
        pSrc += srcPitch;
        pDst += rowBytes;
    }

    _InvalidateTextureState();

    glBindTexture(GL_TEXTURE_2D, pTex->m_pTextureID);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, copyW, copyH, GL_RGBA, GL_UNSIGNED_BYTE, pPixels);
    MemoryManager::Free(pPixels);
    return true;
}

void Graphics::PreLoadTexture(void* _pTexture)
{
    (void)_pTexture;
}

void Graphics::SetTexturePriority(void* _pTexture, int _priority)
{
    (void)_pTexture;
    (void)_priority;
}

bool Graphics::SaveRenderTarget()
{
    glGetIntegerv(GL_VIEWPORT, savedViewport);
    return pushRenderBufferStack();
}

bool Graphics::RestoreRenderTarget()
{
    Graphics::Flush();
    if (!g_RenderBufferStackInitialised)
    {
        initRenderBufferStack();
    }
    if (renderBufferStackTop == 0)
    {
        return false;
    }

    RBStackEntry& cur = renderBufferStack[renderBufferStackTop];
    for (int i = 1; i < g_maxColAttachments; ++i)
    {
        if (cur.m_ColAttachments[i] != 0)
        {
            glFramebufferTexture2D(GL_FRAMEBUFFER, (GLenum)(GL_COLOR_ATTACHMENT0 + i), GL_TEXTURE_2D, 0, 0);
        }
    }

    RBStackEntry prev = topRenderBufferStack();
    g_DBG_context.file = "Files/Graphics_API/CommonOpenGL/TexturesM.cpp";
    g_DBG_context.line = 2175;
    DBG_BIND_FRAMEBUFFER((int)prev.m_FBO);
    g_CurrentFrameBuffer = prev.m_FBO;
    g_CurrFBOWidth       = prev.m_width;
    g_CurrFBOHeight      = prev.m_height;

    popRenderBufferStack();
#if defined(__APPLE__)
    if (renderBufferStackTop < 2)
    {
        g_RenderTargetActive = 1;
    }
#else
    if (renderBufferStackTop <= 0)
    {
        g_RenderTargetActive = 1;
    }
#endif
    return true;
}

bool Graphics::SetRenderTarget(int _target, void* _pTexture)
{
    Texture* pTex = (Texture*)_pTexture;
    Graphics::Flush();

    if ((_target < 0) || (_target >= g_maxColAttachments))
    {
        return false;
    }

    _CreateTextureIfInvalid(pTex, true, eMipEnable_DontCare);

    if (_target != 0)
    {
        RBStackEntry& cur = renderBufferStack[renderBufferStackTop];
        if ((cur.m_FBO != g_defaultFramebuffer) && (cur.m_FBO != 0))
        {
            glFramebufferTexture2D(GL_FRAMEBUFFER, (GLenum)(GL_COLOR_ATTACHMENT0 + _target), GL_TEXTURE_2D, pTex->m_pTextureID, 0);
            cur.m_ColAttachments[_target] = pTex->m_pTextureID;
            _UpdateActiveDrawBuffers();
        }
        return true;
    }

    if (pTex->m_pSurfaceID != 0)
    {
        bindFBO((int)pTex->m_pSurfaceID, pTex->width, pTex->height);
        g_RenderTargetActive = -1;
    }
    return true;
}

void Graphics::SetTextureBlending(bool _blend)
{
    (void)_blend;
}

void Graphics::UpdateTexture(Texture* _pTexture)
{
    _pTexture->m_Flags &= ~eInternalTextureFlags_Dirty;
}

uint32 Graphics::GetMaxTextureSize()
{
    return (uint32)MAX_TEXTURE_SIZE;
}

void Graphics::PrefetchTexture(void* _pTexture)
{
    if (_pTexture != NULL)
    {
        eMipEnable mip = (eMipEnable)g_States.GetSamplerState(0, eSamplerState_MipEnable);
        _CreateTextureIfInvalid((Texture*)_pTexture, true, mip);
    }
}
