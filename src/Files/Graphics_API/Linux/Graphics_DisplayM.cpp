// ============================================================================
// Files/Graphics_API/Linux/Graphics_DisplayM.cpp
// Implements Linux X11 / XRandR display querying, mouse pointer get/warp,
// screen render-target texture creation, and frame-end flip control.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>

#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>


#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"

// ============================================================================
// External Platform & Window Globals / Helpers
// ============================================================================

extern Display* g_Display;
extern Window   g_Window;
extern bool     g_bFocus;
extern bool     g_bDoFlip;

extern int      g_NewWindowWidth;
extern int      g_NewWindowHeight;
extern int      g_WindowWidth;
extern int      g_WindowHeight;
extern int      g_ClientWidth;
extern int      g_ClientHeight;
extern int      wind_regionwidth;
extern int      wind_regionheight;
extern bool     wind_fullscreen;
extern int      New_Room;

extern void     SetVSync(bool _bVSync);
extern void     GR_Window_Reset();
extern void     createBlankPointer();
extern void     freeBlankPointer();

// ============================================================================
// File-Scope Globals
// ============================================================================

Texture* g_pScreenTexture   = NULL;
int      g_RealDeviceWidth  = 640;
int      g_RealDeviceHeight = 480;
int      g_DisplayWidth     = 1024;
int      g_DisplayHeight    = 768;

// ============================================================================
// Forward Declarations
// ============================================================================

bool CreateScreenTexture(int _width, int _height, int _screen_flags);

// ============================================================================
// Display & Mouse Functions
// ============================================================================

void QueryDisplaySize()
{
    XRRScreenResources* pRes = XRRGetScreenResources(g_Display, g_Window);
    XRRCrtcInfo* pCrtc = XRRGetCrtcInfo(g_Display, pRes, pRes->crtcs[0]);
    int sw = (int)pCrtc->width;
    int sh = (int)pCrtc->height;
    dbg_csol.Output("sw=%d wh=%d\n", sw, sh);
    g_DisplayWidth  = sw;
    g_DisplayHeight = sh;
}

int Graphics_DisplayWidth()
{
    return g_DisplayWidth;
}

int Graphics_DisplayHeight()
{
    return g_DisplayHeight;
}

void Graphics_SetVSyncM(bool bVSync)
{
    SetVSync(bVSync);
}

void GraphicsResetM()
{
    dbg_csol.Output(
        "GraphicsResetM called with g_NewWindowWidth=%d g_NewWindowHeight=%d g_WindowWidth=%d g_WindowHeight=%d g_ClientWidth=%d g_ClientHeight=%d\n",
        g_NewWindowWidth,
        g_NewWindowHeight,
        g_WindowWidth,
        g_WindowHeight,
        g_ClientWidth,
        g_ClientHeight);

    if ((g_NewWindowWidth != -1) && (g_NewWindowHeight != -1))
    {
        int w = g_NewWindowWidth;
        int h = g_NewWindowHeight;
        wind_regionwidth  = w;
        g_ClientWidth     = w;
        g_WindowWidth     = w;
        wind_regionheight = h;
        g_ClientHeight    = h;
        g_WindowHeight    = h;
        g_NewWindowHeight = -1;
        g_NewWindowWidth  = -1;
        CreateScreenTexture(w, h, 0);
    }
    GR_Window_Reset();
}

void DisplayGetMouseXY(int& _mx, int& _my)
{
    _mx = 0;
    _my = 0;
    if ((g_Display != NULL) && (g_Window != 0))
    {
        Window root = 0;
        Window child = 0;
        int rootX = 0;
        int rootY = 0;
        int winX = 0;
        int winY = 0;
        unsigned int mask = 0;
        XQueryPointer(g_Display, g_Window, &root, &child, &rootX, &rootY, &winX, &winY, &mask);
        _mx = rootX;
        _my = rootY;
    }
}

int DisplayGetMouseX()
{
    if ((g_Display != NULL) && (g_Window != 0))
    {
        Window root = 0;
        Window child = 0;
        int rootX = 0;
        int rootY = 0;
        int winX = 0;
        int winY = 0;
        unsigned int mask = 0;
        XQueryPointer(g_Display, g_Window, &root, &child, &rootX, &rootY, &winX, &winY, &mask);
        return rootX;
    }
    return 0;
}

int DisplayGetMouseY()
{
    if ((g_Display != NULL) && (g_Window != 0))
    {
        Window root = 0;
        Window child = 0;
        int rootX = 0;
        int rootY = 0;
        int winX = 0;
        int winY = 0;
        unsigned int mask = 0;
        XQueryPointer(g_Display, g_Window, &root, &child, &rootX, &rootY, &winX, &winY, &mask);
        return rootY;
    }
    return 0;
}

void DisplaySetMouse(int _x, int _y)
{
    if ((g_Window != 0) && (g_Display != NULL) && g_bFocus)
    {
        XWarpPointer(g_Display, None, DefaultRootWindow(g_Display), 0, 0, 0, 0, _x, _y);
    }
}

bool CreateScreenTexture(int _width, int _height, int _screen_flags)
{
    (void)_screen_flags;
    char msg[1024];

    createBlankPointer();
    if (wind_fullscreen)
    {
        g_DeviceWidth  = g_DisplayWidth;
        g_DeviceHeight = g_DisplayHeight;
    }
    else
    {
        g_DeviceWidth  = _width;
        g_DeviceHeight = _height;
    }

    dbg_csol.Output(
        "This is where it would have set them fullscreen= %d, they are %d,%d    displaywidth/h %d,%d\n",
        (int)wind_fullscreen,
        g_DeviceWidth,
        g_DeviceHeight,
        g_DisplayWidth,
        g_DisplayHeight);

    g_ClientWidth  = g_DeviceWidth;
    g_ClientHeight = g_DeviceHeight;

    if (g_pScreenTexture != NULL)
    {
        Graphics::FreeTexture(g_pScreenTexture);
        g_pScreenTexture = NULL;
    }

    g_pScreenTexture = (Texture*)Graphics::CreateTexture(
        _width,
        _height,
        1,
        eTextureFlags_RenderTarget,
        eTextureFormat_A8R8G8B8);

    if (g_pScreenTexture == NULL)
    {
        snprintf(
            msg,
            sizeof(msg),
            "Unable to create a screen that is %d x %d - please ensure settings are correct",
            _width,
            _height);
        exit(-1);
    }
    return true;
}

void FINALIZE_Graphics_DisplayM()
{
    if (g_pScreenTexture != NULL)
    {
        Graphics::FreeTexture(g_pScreenTexture);
        g_pScreenTexture = NULL;
    }
    freeBlankPointer();
}

void SceneEndM()
{
    g_bDoFlip = (New_Room < 0);
}
