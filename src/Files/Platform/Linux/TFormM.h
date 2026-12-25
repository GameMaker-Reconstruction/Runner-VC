#ifndef __TFORMM_H__
#define __TFORMM_H__

// ============================================================================
// Files/Platform/Linux/TFormM.h
// Linux X11 / GLX / XF86VidMode window state and attribute tables.
// ============================================================================

#ifndef GLX_GLXEXT_PROTOTYPES
#define GLX_GLXEXT_PROTOTYPES
#endif

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include "Platform/common.h"

#include <X11/extensions/xf86vmode.h>


// ============================================================================
// GLWindow (sizeof == 140 bytes on i386)
// ============================================================================
typedef struct
{
    Display*             dpy;
    int                  screen;
    Window               win;
    GLXContext           ctx;
    XSetWindowAttributes attr;
    int                  fs;
    int                  doubleBuffered;
    XF86VidModeModeInfo  deskMode;
    int                  x, y;
    unsigned int         width, height;
    unsigned int         depth;
} GLWindow;

YY_LAYOUT_ASSERT(sizeof(XF86VidModeModeInfo) == 36,  "XF86VidModeModeInfo size mismatch");
YY_LAYOUT_ASSERT(sizeof(GLWindow)            == 140, "GLWindow size mismatch");

// Single-buffered and double-buffered GLX visual attribute lists
static int attrListSgl[] = {
    GLX_RGBA,
    GLX_RED_SIZE,   4,
    GLX_GREEN_SIZE, 4,
    GLX_BLUE_SIZE,  4,
    GLX_DEPTH_SIZE, 16,
    None
};

static int attrListDbl[] = {
    GLX_RGBA,
    GLX_DOUBLEBUFFER,
    GLX_RED_SIZE,   4,
    GLX_GREEN_SIZE, 4,
    GLX_BLUE_SIZE,  4,
    GLX_DEPTH_SIZE, 24,
    None
};

// Forward declaration for Linux DialogBox
class DialogBox;

// Globals defined in Files/Platform/Linux/TFormM.cpp
extern void*      g_pMainWindow;
extern bool       g_bFocus;
extern int        g_ClientWidth;
extern int        g_ClientHeight;
extern int        g_WindowWidth;
extern int        g_WindowHeight;
extern int        g_WindowClientX;
extern int        g_WindowClientY;
extern uint32     g_Style;
extern bool       g_Visible;
extern float      g_DPIX;
extern float      g_DPIY;
extern int        attrib[11];
extern Display*   g_Display;
extern Window     g_Window;
extern XEvent     g_XEvent;
extern Atom       g_wmDelete;
extern Window     g_DialogWin;
extern DialogBox* g_pDialogBox;
extern GLWindow   GLWin;
extern char*      g_pIniDisplayName;

// Functions defined in Files/Platform/Linux/TFormM.cpp
void resizeGLScene(unsigned int width, unsigned int height);
int  initGL();
void killGLWindow();
void SetVSync(bool bVSyncOn);
int  createGLWindow(char* title, int width, int height, int bits, int fullscreenflag);
void CreateDesktopWindow(int _width, int _height);
void yyDestroyWindow(void* _handle);

#endif // __TFORMM_H__
