// ============================================================================
// Files/Graphics/Linux/Graphics_WindowM.cpp
// Linux X11 window management: fullscreen toggling (_NET_WM_STATE_FULLSCREEN),
// normal size hints, centering, caption updates, coordinate queries, pointer
// warping, and X11 font/blank cursor management.
// ============================================================================

#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>

#include "Platform/common.h"
#include "Files/Base/Linux/ConsoleM.h"
#include "Files/Option/Option_Main.h"
#include "Files/Platform/Linux/TFormM.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Graphics/Graphics_Window.h"

// ============================================================================
// External peer-module declarations
// ============================================================================

extern char*  g_pWindowCaption;
extern int    g_DoReset;
extern double GetBrowserWidthM();
extern double GetBrowserHeightM();
extern void   GR_D3D_Refresh();

// ============================================================================
// File-scope globals (Files/Graphics/Linux/Graphics_WindowM.cpp:40-47, 364-366)
// ============================================================================

bool          wind_fullscreen   = false;
bool          wind_sizeable     = true;
int           g_NewWindowWidth  = -1;
int           g_NewWindowHeight = -1;
bool          wind_busychanging = false;

static Cursor s_blankCursor     = 0;
static Pixmap s_blankPixmap     = 0;
static Cursor s_cursorID        = 0;

// ============================================================================
// Window sizing, fullscreen, caption, and positioning
// ============================================================================

void Wind_FixSize(int width, int height)
{
    XSizeHints hints;
    hints.flags      = PMinSize | PMaxSize;
    hints.min_width  = width;
    hints.max_width  = width;
    hints.min_height = height;
    hints.max_height = height;
    XSetWMNormalHints(g_Display, g_Window, &hints);
}

void GR_Window_Set_Min_WidthM(int width)
{
    (void)width;
}

void GR_Window_Set_Max_WidthM(int width)
{
    (void)width;
}

void GR_Window_Set_Min_HeightM(int ht)
{
    (void)ht;
}

void GR_Window_Set_Max_HeightM(int ht)
{
    (void)ht;
}

void GR_Window_Set_FullScreen(bool full)
{
    if (full == wind_fullscreen)
    {
        return;
    }

    dbg_csol.Output("Set Fullscreen %d\n", full);
    wind_busychanging = true;
    wind_fullscreen   = full;

    if ((g_InitialScreenFlags & 0x40) == 0 && full)
    {
        XWindowAttributes rootAttr;
        XGetWindowAttributes(g_Display, DefaultRootWindow(g_Display), &rootAttr);

        XSizeHints hints;
        hints.flags      = PMaxSize;
        hints.max_width  = rootAttr.width;
        hints.max_height = rootAttr.height;
        XSetWMNormalHints(g_Display, g_Window, &hints);
    }

    Atom wm_state   = XInternAtom(g_Display, "_NET_WM_STATE", False);
    Atom fullscreen = XInternAtom(g_Display, "_NET_WM_STATE_FULLSCREEN", False);

    XEvent xev;
    memset(&xev, 0, sizeof(xev));
    xev.type                 = ClientMessage;
    xev.xclient.serial       = 0;
    xev.xclient.send_event   = True;
    xev.xclient.display      = NULL;
    xev.xclient.window       = g_Window;
    xev.xclient.message_type = wm_state;
    xev.xclient.format       = 32;
    xev.xclient.data.l[0]    = full ? 1 : 0;
    xev.xclient.data.l[1]    = (long)fullscreen;
    xev.xclient.data.l[2]    = 0;

    XSendEvent(
        g_Display,
        DefaultRootWindow(g_Display),
        False,
        SubstructureRedirectMask | SubstructureNotifyMask,
        &xev);
    XSync(GLWin.dpy, False);

    if ((g_InitialScreenFlags & 0x40) == 0 && !wind_fullscreen)
    {
        Wind_FixSize(g_WindowWidth, g_WindowHeight);
    }
}

bool GR_Window_Get_FullScreen()
{
    return wind_fullscreen;
}

void GR_Window_Set_CaptionM(String cap, bool _force)
{
    (void)cap;
    if ((((g_IDE_Version & 0xFFFFFFFE) == 2) || _force) && g_Window != 0 && g_Display != NULL)
    {
        XTextProperty textProp;
        XStringListToTextProperty(&g_pWindowCaption, 1, &textProp);
        XSetWMName(g_Display, g_Window, &textProp);
    }
}

void GR_Window_Center()
{
    if (g_Window != 0 && g_Display != NULL)
    {
        int dispW = XDisplayWidth(g_Display, 0);
        int dispH = XDisplayHeight(g_Display, 0);

        XWindowAttributes attr;
        XGetWindowAttributes(g_Display, g_Window, &attr);

        int x = (dispW - attr.width) / 2;
        int y = (dispH - attr.height) / 2;
        dbg_csol.Output("WindowCentre: %d,%d\n", x, y);
        XMoveWindow(g_Display, g_Window, x, y);
    }
}

void GR_Window_Default()
{
    if (g_Window != 0 && g_Display != NULL && !wind_fullscreen)
    {
        int dispW = XDisplayWidth(g_Display, 0);
        int dispH = XDisplayHeight(g_Display, 0);
        GR_Window_Set_Rectangle(
            (dispW - g_WindowWidth) / 2,
            (dispH - g_WindowHeight) / 2,
            g_WindowWidth,
            g_WindowHeight);
    }
}

void GR_Window_Reset()
{
    if (g_Window != 0 && g_Display != NULL)
    {
        GR_Window_Set_FullScreen(wind_fullscreen);
        GR_Window_Default();
    }
}

void GR_Window_Set_Position(int x, int y)
{
    if (g_Window != 0 && g_Display != NULL && !wind_fullscreen)
    {
        XMoveWindow(g_Display, g_Window, x, y);
    }
}

void GR_Window_Set_Size(int w, int h)
{
    if (wind_fullscreen)
    {
        return;
    }

    if (g_WindowWidth != w || g_WindowHeight != h)
    {
        g_NewWindowWidth  = w;
        g_NewWindowHeight = h;
        g_DoReset         = 1;
    }

    if (g_Window != 0 && g_Display != NULL)
    {
        if ((g_InitialScreenFlags & 0x40) == 0)
        {
            Wind_FixSize(w, h);
        }

        XWindowChanges changes;
        changes.width  = w;
        changes.height = h;
        XConfigureWindow(g_Display, g_Window, CWWidth | CWHeight, &changes);
    }
}

void windowGetXY(int* pOutX, int* pOutY)
{
    Window child = 0;
    XTranslateCoordinates(
        g_Display,
        g_Window,
        DefaultRootWindow(g_Display),
        0,
        0,
        pOutX,
        pOutY,
        &child);
}

int GR_Window_Get_X()
{
    int x = 0;
    int y = 0;
    if (g_Window != 0 && g_Display != NULL)
    {
        windowGetXY(&x, &y);
        return x;
    }
    return 0;
}

int GR_Window_Get_Y()
{
    int x = 0;
    int y = 0;
    if (g_Window != 0 && g_Display != NULL)
    {
        windowGetXY(&x, &y);
        return y;
    }
    return 0;
}

void GR_Window_Mouse_Set(int _x, int _y)
{
    if (g_Window != 0 && g_Display != NULL && g_bFocus)
    {
        XWarpPointer(g_Display, None, g_Window, 0, 0, 0, 0, _x, _y);
    }
}

int GR_Window_Get_Width()
{
    return (int)GetBrowserWidthM();
}

int GR_Window_Get_Height()
{
    return (int)GetBrowserHeightM();
}

int GR_Display_Get_Visible_Rects(double x1, double y1, double x2, double y2, double** res)
{
    (void)x1;
    (void)y1;
    (void)x2;
    (void)y2;
    (void)res;
    return 0;
}

void GameMaker_PaintEvent(void* _hwnd)
{
    (void)_hwnd;
    GR_D3D_Refresh();
}

// ============================================================================
// X11 Cursor management
// ============================================================================

void createBlankPointer()
{
    static char noData[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
    XColor black;
    memset(&black, 0, sizeof(black));

    s_blankPixmap = XCreateBitmapFromData(g_Display, g_Window, noData, 8, 8);
    s_blankCursor = XCreatePixmapCursor(g_Display, s_blankPixmap, s_blankPixmap, &black, &black, 0, 0);
}

void freeBlankPointer()
{
    if (s_blankPixmap != 0)
    {
        XFreePixmap(g_Display, s_blankPixmap);
        s_blankPixmap = 0;
    }
    if (s_blankCursor != 0)
    {
        XFreeCursor(g_Display, s_blankCursor);
        s_blankCursor = 0;
    }
    if (s_cursorID != 0)
    {
        XFreeCursor(g_Display, s_cursorID);
        s_cursorID = 0;
    }
    XUndefineCursor(g_Display, g_Window);
}

int GR_Window_Get_Cursor()
{
    return gMainWindowCursor;
}

void GR_Window_Set_Cursor(int curs)
{
    static const int s_cursorShapes[23] = {
        XC_left_ptr,          //   0: crDefault
        0,                    //  -1: crNone
        XC_left_ptr,          //  -2: crArrow
        XC_cross,             //  -3: crCross
        XC_xterm,             //  -4: crBeam
        XC_left_ptr,          //  -5: crSize
        XC_sizing,            //  -6: crSizeNESW
        XC_sb_v_double_arrow, //  -7: crSizeNS
        XC_sizing,            //  -8: crSizeNWSE
        XC_sb_h_double_arrow, //  -9: crSizeWE
        XC_sb_up_arrow,       // -10: crUpArrow
        XC_watch,             // -11: crHourGlass
        XC_hand1,             // -12: crDrag
        0,                    // -13: crNoDrop
        0,                    // -14: crHSplit
        0,                    // -15: crVSplit
        0,                    // -16: crMultiDrag
        0,                    // -17: crSQLWait
        0,                    // -18: crNo
        XC_watch,             // -19: crAppStart
        XC_question_arrow,    // -20: crHelp
        XC_hand1,             // -21: crHandPoint
        XC_sizing             // -22: crSizeAll
    };

    if (!option_showcursor)
    {
        curs = crNone;
    }

    if (g_Display != NULL && g_Window != 0 && curs <= 0 && -curs <= 22)
    {
        if (curs != gMainWindowCursor)
        {
            if (s_cursorID != 0)
            {
                XFreeCursor(g_Display, s_cursorID);
                s_cursorID = 0;
            }

            if (curs == crNone)
            {
                XDefineCursor(g_Display, g_Window, s_blankCursor);
            }
            else
            {
                s_cursorID = XCreateFontCursor(g_Display, (unsigned int)s_cursorShapes[-curs]);
                XDefineCursor(g_Display, g_Window, s_cursorID);
            }
        }
        gMainWindowCursor = curs;
    }
}
