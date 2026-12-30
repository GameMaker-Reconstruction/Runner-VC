// ============================================================================
// Files/Graphics_API/CommonOpenGL/Graphics_DisplayM.cpp
// Implements OpenGL capability probing, resource initialization/invalidation/
// teardown, scene begin/end framing, display queries, and window setup.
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

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT     0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif
#ifndef GL_MAX_TEXTURE_LOD_BIAS
#define GL_MAX_TEXTURE_LOD_BIAS           0x84FD
#endif

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Graphics_API/CommonOpenGL/ShaderManagerM.h"

#include "Files/Support/Support_Data_Structures.h"

// ============================================================================
// External OpenGL / Platform Dependencies
// ============================================================================

extern int  g_UsingGL2;
extern bool g_GraphicsInitialised;
extern int  MAX_TEXTURE_SIZE;
extern int  g_CurrActiveTexture;
extern bool g_InterpolatePixels;
extern bool g_KeepAspectRatio;
extern bool g_Sync;

extern void InitTextureResources();
extern void FreeTextureResources();
extern void InitVertexBuilderResources();
extern void FreeVertexBuilderResources();
extern void DeleteVertexBuilderResources();
extern void _InvalidateTextureState();

#if defined(__APPLE__)
extern "C" void CreateOpenGLContext(void);
extern "C" void GraphicsResetM(void);
#else
extern bool CreateScreenTexture(int _width, int _height, int _screen_flags);
extern void GraphicsResetM();
extern void Graphics_SetVSyncM(bool _bVSync);
extern void FINALIZE_Graphics_DisplayM();
extern void SceneEndM();
#endif

// ============================================================================
// File-Scope & Class Static Globals
// ============================================================================

int   Graphics::m_MultisampleAvail   = 0;

int   FrameToggle                    = 0;
int   begin_end                      = 0;
int   g_SceneBegin                   = 0;
int   g_LastVerts                    = 0;

bool  g_IsGLES                       = false;
bool  g_SupportDepthStencilAttachment = true;
int   g_GLVersionMajor               = 1;
int   g_GLVersionMinor               = 0;
char* g_GLSLVersionString            = NULL;

bool  g_SupportVBOs                  = true;
bool  g_SupportNPOT                  = true;
bool  g_Support24bitDepth            = true;
bool  g_SupportPackedDepthStencil    = true;
bool  g_SupportSeparate8bitStencil   = false;
bool  g_SupportMinMaxLOD             = true;
bool  g_SupportLODBias               = true;
bool  g_SupportLODBiasExt            = false;
float g_MaxLODBias                   = 4.0f;
bool  g_SupportAniso                 = false;
int   g_MaxAniso                     = 1;
bool  g_fFlip                        = true;
bool  g_bForceSurfaceFlush           = false;

#if defined(__APPLE__)
int   g_DisplayWidth                 = 1024;
int   g_DisplayHeight                = 768;
#endif

// ============================================================================
// OpenGL Version & Capability Detection
// ============================================================================

bool CheckGLVersion(int maj, int min)
{
    return (g_GLVersionMajor > maj) || ((g_GLVersionMajor == maj) && (g_GLVersionMinor >= min));
}

void AddGraphicsInfo(CDS_Map* _pMap)
{
    if (_pMap == NULL)
    {
        return;
    }

    _pMap->Add("GL_VERSION", 0.0, (const char*)glGetString(GL_VERSION));
    _pMap->Add("GL_VENDOR", 0.0, (const char*)glGetString(GL_VENDOR));
    _pMap->Add("GL_RENDERER", 0.0, (const char*)glGetString(GL_RENDERER));
    _pMap->Add("GL_EXTENSIONS", 0.0, (const char*)glGetString(GL_EXTENSIONS));

    if (g_UsingGL2 == 1)
    {
        _pMap->Add("GL_SHADING_LANGUAGE_VERSION", 0.0, (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION));
    }
    if (g_UsingGL2 == 0)
    {
        _pMap->Add("GL_SHADING_LANGUAGE_VERSION", 0.0, "0");
    }

    GLint maxTexSize = 1024;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexSize);
    _pMap->Add("GL_MAX_TEXTURE_SIZE", (double)maxTexSize, NULL);
}

bool HasExtension(char* _extString, char* _searchString)
{
    if ((_extString != NULL) && (_searchString != NULL))
    {
        return (strstr(_extString, _searchString) != NULL);
    }
    return false;
}

void GetOpenGLInfo()
{
    const char* pVersion = (const char*)glGetString(GL_VERSION);
    dbg_csol.Output("OpenGL: version string %s\n", pVersion);

    if (g_GLSLVersionString != NULL)
    {
        MemoryManager::Free(g_GLSLVersionString);
    }

    dbg_csol.Output("OpenGL: vendor string %s\n", (const char*)glGetString(GL_VENDOR));
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &MAX_TEXTURE_SIZE);

    if (g_UsingGL2 == 1)
    {
        const char* pGLSL = (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION);
        if (pGLSL != NULL)
        {
            size_t len = strlen(pGLSL);
            g_GLSLVersionString = (char*)MemoryManager::Alloc(
                len + 1,
                "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
                70,
                true);
            strcpy(g_GLSLVersionString, (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION));
            dbg_csol.Output("OpenGL GLSL: version string %s\n", g_GLSLVersionString);
        }
        else
        {
            dbg_csol.Output("Error finding GLSL version, using 0\n");
            g_GLSLVersionString = (char*)MemoryManager::Alloc(
                2,
                "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
                70,
                true);
            g_GLSLVersionString[0] = '0';
            g_GLSLVersionString[1] = '\0';
        }
    }

    if (g_UsingGL2 == 0)
    {
        g_GLSLVersionString = (char*)MemoryManager::Alloc(
            2,
            "/home/autobuild/hudson/GMBase/GMGreen/GameMaker/Runner/VC_Runner/Platform/MemoryManager.h",
            70,
            true);
        g_GLSLVersionString[0] = '0';
        g_GLSLVersionString[1] = '\0';
    }

    if (strstr(pVersion, "OpenGL ES-CM 1.1") != NULL)
    {
        g_GLVersionMajor = 1;
        g_GLVersionMinor = 1;
    }

    if (strstr(pVersion, "OpenGL ES 2.0") != NULL)
    {
        g_GLVersionMajor = 2;
        g_GLVersionMinor = 0;
    }

    if (CheckGLVersion(1, 1))
    {
        g_SupportVBOs = true;
        dbg_csol.Output("OpenGL: VBOs supported\n");
        if (CheckGLVersion(2, 0))
        {
            g_SupportNPOT = true;
            dbg_csol.Output("OpenGL: Non-power-of-two textures supported\n");
        }
    }

    const char* pExt = (const char*)glGetString(GL_EXTENSIONS);
    dbg_csol.Output("Extensions:\n%s\n", pExt);

    if (pExt != NULL)
    {
        if (strstr(pExt, "GL_OES_depth24") != NULL)
        {
            g_Support24bitDepth = true;
            dbg_csol.Output("OpenGL: 24bit depth supported\n");
        }
        if (strstr(pExt, "GL_OES_packed_depth_stencil") != NULL)
        {
            g_SupportPackedDepthStencil = true;
            dbg_csol.Output("OpenGL: packed 24bit depth/8bit stencil supported\n");
        }
        if (strstr(pExt, "GL_OES_stencil8") != NULL)
        {
            g_SupportSeparate8bitStencil = true;
            dbg_csol.Output("OpenGL: seperate 8bit stencil supported\n");
        }
    }

    if (g_IsGLES)
    {
        if (CheckGLVersion(1, 1) && !CheckGLVersion(2, 0))
        {
            if ((pExt != NULL) && (strstr(pExt, "GL_EXT_texture_lod_bias") != NULL))
            {
                g_SupportLODBiasExt = true;
                glGetFloatv(GL_MAX_TEXTURE_LOD_BIAS, &g_MaxLODBias);
                dbg_csol.Output("Max mip bias = %f\n", g_MaxLODBias);
            }
        }
    }
    else if (CheckGLVersion(1, 4))
    {
        g_MaxLODBias = 16.0f;
    }

    if (pExt != NULL)
    {
        if (strstr(pExt, "GL_EXT_texture_filter_anisotropic") != NULL)
        {
            glGetError();
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 1.0f);
            if (glGetError() == GL_NO_ERROR)
            {
                g_SupportAniso = true;
                glGetIntegerv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &g_MaxAniso);
                dbg_csol.Output("Anisotropic filtering supported, max aniso %d\n", g_MaxAniso);
            }
        }
        if (strstr(pExt, "GL_OES_texture_npot") != NULL)
        {
            g_SupportNPOT = true;
            dbg_csol.Output("OpenGL: Non-power-of-two textures supported (through extension)\n");
        }
    }
}

// ============================================================================
// OpenGL Resource Lifecycle
// ============================================================================

void InitOGLResources()
{
    InitTextureResources();
    InitShaderManagerResources();
    InitVertexBuilderResources();
}

void InvalidateOGLResources()
{
    FreeVertexBuilderResources();
    FreeShaderManagerResources();
    FreeTextureResources();
    g_bForceSurfaceFlush = true;
    Graphics::TextureFlush(true);
    g_bForceSurfaceFlush = false;
}

void DeleteOGLResources()
{
    DeleteVertexBuilderResources();
    DeleteShaderManagerResources();
}

// ============================================================================
// Display Mode Queries & Stubs
// ============================================================================

#if defined(__APPLE__)
int Graphics_DisplayWidth()
{
    return g_DisplayWidth;
}

int Graphics_DisplayHeight()
{
    return g_DisplayHeight;
}

int DisplayGetMouseX()
{
    return 0;
}

int DisplayGetMouseY()
{
    return 0;
}

void DisplaySetMouse(int _x, int _y)
{
    (void)_x;
    (void)_y;
}
#endif

int DisplayFrequency()
{
    return 60;
}

int DisplayColorDepth()
{
    return 32;
}

bool DisplayTest(int w, int h, int freq, int coldepth)
{
    (void)w;
    (void)h;
    (void)freq;
    (void)coldepth;
    return true;
}

bool DisplaySet(int w, int h, int freq, int coldepth)
{
    (void)w;
    (void)h;
    (void)freq;
    (void)coldepth;
    return true;
}

bool DisplaySetSize(int _w, int _h)
{
    (void)_w;
    (void)_h;
    return true;
}

bool DisplaySetFrequency(int _freq)
{
    (void)_freq;
    return true;
}

bool DisplaySetColorDepth(int coldepth)
{
    (void)coldepth;
    return true;
}

void DisplayReset()
{
}

void FINALIZE_Graphics_Display()
{
#if !defined(__APPLE__)
    FINALIZE_Graphics_DisplayM();
#endif
    FreeVertexBuilderResources();
    FreeShaderManagerResources();
    FreeTextureResources();
    g_bForceSurfaceFlush = true;
    Graphics::TextureFlush(true);
    g_bForceSurfaceFlush = false;
    DeleteVertexBuilderResources();
    DeleteShaderManagerResources();
}

void ExitFullScreen()
{
}

// ============================================================================
// Graphics Window & Scene Lifecycle Methods
// ============================================================================

void Graphics::Quit()
{
}

void Graphics::EndInit()
{
}

void Graphics::SceneBegin()
{
    if ((begin_end == 0) && g_GraphicsInitialised)
    {
        ++g_SceneBegin;
        FrameToggle ^= 1;
        g_LastVerts = 0;
        begin_end   = 1;
        GraphicsPerf::BeginFrame();
        g_fFlip = false;
        _InvalidateTextureState();
    }
}

void Graphics::SceneEnd()
{
    if (begin_end != 0)
    {
        GraphicsPerf::EndFrame();
        if (g_GraphicsInitialised)
        {
            Graphics::Flush();
            Graphics::ResetVBuffers();
            if (g_UsingGL2 == 1)
            {
                g_CurrActiveTexture = 0;
                glActiveTexture(GL_TEXTURE0);
            }
#if !defined(__APPLE__)
            SceneEndM();
#endif
            begin_end = 0;
        }
    }
}

bool Graphics::OpenWindow(void* _window, int _width, int _height, int _screen_flags)
{
#if defined(__APPLE__)
    (void)_window;
    (void)_width;
    (void)_height;

    g_GraphicsInitialised = true;
    CreateOpenGLContext();
    glDepthRange(0.0, 1.0);
    glEnable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_DITHER);
    glDepthFunc(GL_LEQUAL);

    GetOpenGLInfo();

    g_InterpolatePixels = ((_screen_flags & 8) != 0);
    g_KeepAspectRatio   = ((_screen_flags & 0x10) != 0);

    if (g_UsingGL2 == 1)
    {
        InitTextureResources();
        InitShaderManagerResources();
        InitVertexBuilderResources();
    }
    return true;
#else
    (void)_window;

    g_GraphicsInitialised = true;
    glDepthRange(0.0, 1.0);
    glEnable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_DITHER);
    glDepthFunc(GL_LEQUAL);

    GetOpenGLInfo();

    if (!CreateScreenTexture(_width, _height, _screen_flags))
    {
        return false;
    }

    g_InterpolatePixels = ((_screen_flags & 8) != 0);
    g_KeepAspectRatio   = ((_screen_flags & 0x10) != 0);

    if (g_UsingGL2 == 1)
    {
        InitTextureResources();
        InitShaderManagerResources();
        InitVertexBuilderResources();
    }
    return true;
#endif
}

bool Graphics::GraphicsReset()
{
    GraphicsResetM();
    return true;
}

void Graphics::UpdateWindowSize()
{
}

bool Graphics::CheckDoFrameFirst()
{
    return false;
}

bool Graphics::Flip()
{
    g_fFlip = true;
    return true;
}

void* Graphics::PickResolution(int _width, int _height)
{
    (void)_width;
    (void)_height;
    return NULL;
}

void Graphics::SetMultiSample(int _samples)
{
    (void)_samples;
}

void Graphics::SetVSync(bool _on_off)
{
    g_Sync = _on_off;
#if !defined(__APPLE__)
    Graphics_SetVSyncM(_on_off);
#endif
}

bool Graphics::ShadersSupported()
{
    return (g_UsingGL2 == 1);
}
