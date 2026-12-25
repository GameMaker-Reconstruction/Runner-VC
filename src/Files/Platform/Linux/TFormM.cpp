// ============================================================================
// Files/Platform/Linux/TFormM.cpp
// Linux X11 / GLX window creation, destruction, VSync configuration, and
// desktop display initialization.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Platform/Linux/TFormM.h"

#include "Files/Base/Common.h"
#include "Files/Debug/Linux/DialogBoxM.h"
#include "Files/IO/LoadSave.h"
#include "Files/Graphics_API/Graphics.h"


// External graphics / windowing / PNG functions from Layer 2+
extern void           GR_Window_Set_Caption(String cap, bool _force);
extern void           GR_Window_Set_FullScreen(bool full);
extern void           GR_Window_Center();
extern void           QueryDisplaySize();
extern unsigned char* ReadPNGFile(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling);
extern void           FreePNGFile();

// External graphics / runtime state globals from Layer 2+
extern bool   wind_fullscreen;
extern int    wind_regionwidth;
extern int    wind_regionheight;
extern uint32 g_InitialScreenFlags;
extern int    g_InitialScreenSizeX;
extern int    g_InitialScreenSizeY;
extern bool   g_bLaunchedFromPlayer;
extern int    g_DisplayWidth;
extern int    g_DisplayHeight;
extern int    g_DeviceWidth;
extern int    g_DeviceHeight;
extern int    g_RealDeviceWidth;
extern int    g_RealDeviceHeight;
extern int    g_Display_x1;
extern int    g_Display_x2;
extern int    g_Display_y1;
extern int    g_Display_y2;
extern char*  g_pGameDisplayName;

// ============================================================================
// Globals
// ============================================================================

void*  g_pMainWindow   = NULL;
bool   g_bFocus        = true;
int    g_ClientWidth   = 640;
int    g_ClientHeight  = 480;
int    g_WindowWidth   = 640;
int    g_WindowHeight  = 480;
int    g_WindowClientX = 0;
int    g_WindowClientY = 0;
uint32 g_Style         = 0;
bool   g_Visible       = true;

float  g_DPIX = 96.0f;
float  g_DPIY = 96.0f;

int attrib[11] = {
    GLX_RGBA,       True,
    GLX_RED_SIZE,   1,
    GLX_GREEN_SIZE, 1,
    GLX_BLUE_SIZE,  1,
    GLX_DEPTH_SIZE, 1,
    None
};

Display*   g_Display         = NULL;
Window     g_Window          = 0;
XEvent     g_XEvent;
Atom       g_wmDelete        = 0;
Window     g_DialogWin       = 0;
DialogBox* g_pDialogBox      = NULL;
GLWindow   GLWin;
char*      g_pIniDisplayName = NULL;

// ============================================================================
// Functions
// ============================================================================

void resizeGLScene(unsigned int width, unsigned int height)
{
    (void)width;
    (void)height;
}

int initGL()
{
    glShadeModel(GL_SMOOTH);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClearDepth(1.0);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    dbg_csol.Output("Resizing gl scene to %d by %d\n", GLWin.width, GLWin.height);
    glFlush();
    return 1;
}

void killGLWindow()
{
    if (GLWin.ctx != NULL)
    {
        if (!glXMakeCurrent(GLWin.dpy, None, NULL))
        {
            dbg_csol.Output("Could not release drawing context.\n");
        }
        glXDestroyContext(GLWin.dpy, GLWin.ctx);
        GLWin.ctx = NULL;
    }

    XSync(GLWin.dpy, True);
    XDestroyWindow(GLWin.dpy, g_DialogWin);
    XDestroyWindow(GLWin.dpy, GLWin.win);
    XCloseDisplay(GLWin.dpy);

    memset(&GLWin, 0, sizeof(GLWin));
    g_Window        = 0;
    g_Display       = NULL;
    memset(&g_XEvent, 0, sizeof(g_XEvent));
    g_wmDelete      = 0;
    g_DialogWin     = 0;
    g_pDialogBox    = NULL;
    wind_fullscreen = false;
}

void SetVSync(bool bVSyncOn)
{
    typedef void (*PFNGLXSWAPINTERVALEXT_YY)(Display*, GLXDrawable, int);
    typedef int  (*PFNGLXSWAPINTERVALSGI_YY)(int);
    typedef int  (*PFNGLXSWAPINTERVALMESA_YY)(unsigned int);

    if ((GLWin.dpy != NULL) && (GLWin.win != 0))
    {
        dbg_csol.Output("sync = %d\n", bVSyncOn ? 1 : 0);

        const char* pExts = glXQueryExtensionsString(GLWin.dpy, 0);
        dbg_csol.Output("**** GLX Extensions ***\n%s\n", pExts);

        dbg_csol.Output("Checking for GLX_EXT_swap_control\n");
        if (strstr(pExts, "GLX_EXT_swap_control") != NULL)
        {
            PFNGLXSWAPINTERVALEXT_YY pfnSwapExt =
                (PFNGLXSWAPINTERVALEXT_YY)glXGetProcAddressARB((const GLubyte*)"glXSwapIntervalEXT");
            if (pfnSwapExt != NULL)
            {
                dbg_csol.Output("Vsync: GLX_EXT\n");
                pfnSwapExt(GLWin.dpy, GLWin.win, bVSyncOn ? 1 : 0);
                return;
            }
        }

        dbg_csol.Output("Checking for GLX_SGI_swap_control\n");
        if (strstr(pExts, "GLX_SGI_swap_control") != NULL)
        {
            PFNGLXSWAPINTERVALSGI_YY pfnSwapSgi =
                (PFNGLXSWAPINTERVALSGI_YY)glXGetProcAddressARB((const GLubyte*)"glXSwapIntervalSGI");
            if (pfnSwapSgi != NULL)
            {
                dbg_csol.Output("Vsync: GLX_SGI\n");
                if (bVSyncOn)
                {
                    pfnSwapSgi(1);
                }
                return;
            }
        }

        dbg_csol.Output("Checking for GLX_MESA_swap_control\n");
        if (strstr(pExts, "GLX_MESA_swap_control") != NULL)
        {
            PFNGLXSWAPINTERVALMESA_YY pfnSwapMesa =
                (PFNGLXSWAPINTERVALMESA_YY)glXGetProcAddressARB((const GLubyte*)"glXSwapIntervalMESA");
            if (pfnSwapMesa != NULL)
            {
                dbg_csol.Output("Vsync: GLX_MESA\n");
                pfnSwapMesa(bVSyncOn ? 1u : 0u);
                return;
            }
        }

        dbg_csol.Output("Sync to vblank: Unable to switch on\n");
    }
}

int createGLWindow(char* title, int width, int height, int bits, int fullscreenflag)
{
    (void)bits;

    int vidModeMajorVersion = 0;
    int vidModeMinorVersion = 0;
    int glxMajorVersion     = 0;
    int glxMinorVersion     = 0;
    int modeNum             = 0;
    int bestMode            = 0;
    XF86VidModeModeInfo** modes = NULL;

    puts("Win #1");
    GR_Window_Set_Caption(title, true);

    GLWin.fs     = fullscreenflag;
    GLWin.screen = DefaultScreen(GLWin.dpy);

    Bool hasVidMode = XF86VidModeQueryVersion(GLWin.dpy, &vidModeMajorVersion, &vidModeMinorVersion);
    if (hasVidMode)
    {
        dbg_csol.Output("XF86VidModeExtension-Version %d.%d\n", vidModeMajorVersion, vidModeMinorVersion);
        XF86VidModeGetAllModeLines(GLWin.dpy, GLWin.screen, &modeNum, &modes);
        GLWin.deskMode = *modes[0];

        for (int i = 0; i < modeNum; ++i)
        {
            if ((modes[i]->hdisplay == width) && (modes[i]->vdisplay == height))
            {
                bestMode = i;
            }
        }
    }

    XVisualInfo* vi = glXChooseVisual(GLWin.dpy, GLWin.screen, attrListDbl);
    if (vi != NULL)
    {
        GLWin.doubleBuffered = True;
        dbg_csol.Output("Got Doublebuffered Visual!\n");
    }
    else
    {
        vi = glXChooseVisual(GLWin.dpy, GLWin.screen, attrListSgl);
        GLWin.doubleBuffered = False;
        dbg_csol.Output("Only Singlebuffered Visual!\n");
    }

    glXQueryVersion(GLWin.dpy, &glxMajorVersion, &glxMinorVersion);
    dbg_csol.Output("glX-Version %d.%d\n", glxMajorVersion, glxMinorVersion);

    GLWin.ctx = glXCreateContext(GLWin.dpy, vi, 0, GL_TRUE);

    GLWin.attr.colormap         = XCreateColormap(GLWin.dpy, RootWindow(GLWin.dpy, vi->screen), vi->visual, AllocNone);
    GLWin.attr.border_pixel     = 0;
    GLWin.attr.background_pixel = BlackPixel(g_Display, 0);

    // Load optional application window icon ("icon.png") from bundle
    int            iconFileSize = 0;
    char*          pBundleFile  = LoadSave::ReadBundleFile("icon.png", &iconFileSize);
    int            iconDataLen  = 0;
    unsigned long* pIconData    = NULL;

    if (pBundleFile != NULL)
    {
        int iconW = 0;
        int iconH = 0;
        unsigned char* pPngPixels = ReadPNGFile(pBundleFile, iconFileSize, &iconW, &iconH, false);
        dbg_csol.Output("Icon: w=%d h=%d\n", iconW, iconH);

        int numPixels = iconW * iconH;
        iconDataLen   = numPixels + 2;
        pIconData     = new unsigned long[iconDataLen];
        pIconData[0]  = (unsigned long)iconW;
        pIconData[1]  = (unsigned long)iconH;

        unsigned int* pSrc = (unsigned int*)pPngPixels;
        for (int i = 0; i < numPixels; ++i)
        {
            unsigned int px = pSrc[i];
            pIconData[i + 2] = ((px & 0x000000FFu) << 16)
                             | (px & 0xFF00FF00u)
                             | ((px >> 16) & 0x000000FFu);
        }
    }

    if (GLWin.fs)
    {
        int dpyWidth  = width;
        int dpyHeight = height;

        if (hasVidMode)
        {
            XF86VidModeSwitchToMode(GLWin.dpy, GLWin.screen, modes[bestMode]);
            XF86VidModeSetViewPort(GLWin.dpy, GLWin.screen, 0, 0);
            dpyWidth  = modes[bestMode]->hdisplay;
            dpyHeight = modes[bestMode]->vdisplay;
            dbg_csol.Output("Resolution %dx%d\n", dpyWidth, dpyHeight);
            XFree(modes);
        }

        GLWin.attr.override_redirect = True;
        GLWin.attr.event_mask        = ExposureMask | KeyPressMask | ButtonPressMask | StructureNotifyMask;
        GLWin.win = XCreateWindow(
            GLWin.dpy,
            RootWindow(GLWin.dpy, vi->screen),
            0, 0,
            (unsigned int)dpyWidth, (unsigned int)dpyHeight,
            0,
            vi->depth,
            InputOutput,
            vi->visual,
            CWBorderPixel | CWColormap | CWEventMask | CWOverrideRedirect,
            &GLWin.attr);

        XWarpPointer(GLWin.dpy, None, GLWin.win, 0, 0, 0, 0, 0, 0);
        XMapRaised(GLWin.dpy, GLWin.win);
        XGrabKeyboard(GLWin.dpy, GLWin.win, True, GrabModeAsync, GrabModeAsync, CurrentTime);
        XGrabPointer(GLWin.dpy, GLWin.win, True, ButtonPressMask, GrabModeAsync, GrabModeAsync, GLWin.win, None, CurrentTime);
    }
    else
    {
        GLWin.attr.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask
                              | ButtonPressMask | ButtonReleaseMask | PointerMotionMask
                              | StructureNotifyMask | FocusChangeMask;
        XSync(GLWin.dpy, False);
        GLWin.win = XCreateWindow(
            GLWin.dpy,
            RootWindow(GLWin.dpy, vi->screen),
            0, 0,
            (unsigned int)width, (unsigned int)height,
            0,
            vi->depth,
            InputOutput,
            vi->visual,
            CWBorderPixel | CWColormap | CWEventMask,
            &GLWin.attr);
        XSync(GLWin.dpy, False);

        g_wmDelete = XInternAtom(GLWin.dpy, "WM_DELETE_WINDOW", False);
        XSetWMProtocols(GLWin.dpy, GLWin.win, &g_wmDelete, 1);
        XSync(GLWin.dpy, False);

        dbg_csol.Output("Creating window of width %d, height %d\n", width, height);
        XSetStandardProperties(GLWin.dpy, GLWin.win, title, title, None, NULL, 0, NULL);
        XSync(GLWin.dpy, False);

        if (pIconData != NULL)
        {
            Atom netWmIcon = XInternAtom(GLWin.dpy, "_NET_WM_ICON", False);
            Atom cardinal  = XInternAtom(GLWin.dpy, "CARDINAL", False);
            XChangeProperty(
                GLWin.dpy,
                GLWin.win,
                netWmIcon,
                cardinal,
                32,
                PropModeReplace,
                (unsigned char*)pIconData,
                iconDataLen);
        }

        XMapRaised(GLWin.dpy, GLWin.win);
    }

    g_Display = GLWin.dpy;
    g_Window  = GLWin.win;

    QueryDisplaySize();
    GR_Window_Center();

    if (pBundleFile != NULL)
    {
        FreePNGFile();
        MemoryManager::Free(pBundleFile);
        if (pIconData != NULL)
        {
            delete[] pIconData;
        }
    }

    glXMakeCurrent(GLWin.dpy, GLWin.win, GLWin.ctx);

    Window       winDummy    = 0;
    unsigned int borderDummy = 0;
    XGetGeometry(
        GLWin.dpy,
        GLWin.win,
        &winDummy,
        &GLWin.x,
        &GLWin.y,
        &GLWin.width,
        &GLWin.height,
        &borderDummy,
        &GLWin.depth);
    printf("Depth %d\n", GLWin.depth);

    if (glXIsDirect(GLWin.dpy, GLWin.ctx))
    {
        dbg_csol.Output("Congrats, you have Direct Rendering!\n");
    }
    else
    {
        dbg_csol.Output("Sorry, no Direct Rendering possible!\n");
    }

    if (g_bLaunchedFromPlayer)
    {
        g_InitialScreenFlags |= 1u;
    }

    if ((g_InitialScreenFlags & 1u) != 0)
    {
        dbg_csol.Output("Setting dimensions to %d by %d\n", g_DisplayWidth, g_DisplayHeight);
        g_DeviceWidth  = g_DisplayWidth;
        g_DeviceHeight = g_DisplayHeight;
    }
    else if ((g_InitialScreenFlags & 0x40u) == 0)
    {
        XSizeHints sizeHints;
        sizeHints.flags      = PMinSize | PMaxSize;
        sizeHints.min_width  = width;
        sizeHints.max_width  = width;
        sizeHints.min_height = height;
        sizeHints.max_height = height;
        XSetWMNormalHints(g_Display, g_Window, &sizeHints);
    }

    SetVSync((g_InitialScreenFlags & 2u) != 0);

    if (GLWin.doubleBuffered)
    {
        dbg_csol.Output("DOUBLE BUFFERED\n");
    }

    // Create auxiliary modal dialog window (480x240)
    g_DialogWin = XCreateWindow(
        GLWin.dpy,
        RootWindow(GLWin.dpy, vi->screen),
        (width - 480) / 2,
        (height - 240) / 2,
        480,
        240,
        0,
        vi->depth,
        InputOutput,
        vi->visual,
        CWBorderPixel | CWColormap | CWEventMask,
        &GLWin.attr);
    XSetStandardProperties(GLWin.dpy, g_DialogWin, title, title, None, NULL, 0, NULL);
    XSetWMProtocols(GLWin.dpy, g_DialogWin, &g_wmDelete, 1);
    XSetTransientForHint(g_Display, g_DialogWin, g_Window);

    g_pDialogBox = new DialogBox();
    memset(g_pDialogBox, 0, sizeof(DialogBox));
    g_pDialogBox->InitWindow(g_Display, g_DialogWin, 480, 240);

    if ((g_InitialScreenFlags & 1u) != 0)
    {
        GR_Window_Set_FullScreen(true);
        dbg_csol.Output("DeviceWidth/h %d by %d\n", g_DeviceWidth, g_DeviceHeight);
        dbg_csol.Output("ClientWidth/h %d by %d\n", g_ClientWidth, g_ClientHeight);
        dbg_csol.Output("RealDeviceWidth/h %d by %d\n", g_RealDeviceWidth, g_RealDeviceHeight);
        dbg_csol.Output("WindowWidth/h %d by %d\n", g_WindowWidth, g_WindowHeight);
    }

    return 1;
}

void CreateDesktopWindow(int _width, int _height)
{
    GLWin.dpy = XOpenDisplay(NULL);
    if (GLWin.dpy == NULL)
    {
        fprintf(stderr, "Cannot open X Display\n");
        exit(1);
    }

    printf("display=%p\n", (void*)GLWin.dpy);
    g_Display = GLWin.dpy;

    int dispW   = XDisplayWidth(GLWin.dpy, 0);
    int dispH   = XDisplayHeight(g_Display, 0);
    int dispWMM = XDisplayWidthMM(g_Display, 0);
    int dispHMM = XDisplayHeightMM(g_Display, 0);

    dbg_csol.Output("Display Size(Pixels): %d,%d\n", dispW, dispH);

    int w = (_width < dispW) ? _width : dispW;
    int h = (_height < dispH) ? _height : dispH;

    g_DPIX = (float)dispW / ((float)dispWMM * 0.03937008f);
    g_DPIY = (float)dispH / ((float)dispHMM * 0.03937008f);

    g_WindowClientX = 0;
    g_WindowClientY = 0;

    g_RealDeviceWidth  = w;
    g_ClientWidth      = w;
    g_WindowWidth      = w;
    g_RealDeviceHeight = h;
    g_ClientHeight     = h;
    g_WindowHeight     = h;

    wind_regionwidth  = g_InitialScreenSizeX;
    wind_regionheight = g_InitialScreenSizeY;

    g_Display_x1 = 0;
    g_Display_x2 = w;
    g_Display_y1 = 0;
    g_Display_y2 = h;

    dbg_csol.Output("CreateDesktopWindow %d,%d\n", w, h);

    char* pTitle = (g_pIniDisplayName != NULL) ? g_pIniDisplayName : g_pGameDisplayName;
    createGLWindow(pTitle, w, h, 24, 0);

    g_pMainWindow = (void*)g_Window;
}

void yyDestroyWindow(void* _handle)
{
    (void)_handle;
}
