// ============================================================================
// Files/Graphics/Mac/Graphics_WindowM.cpp
// macOS window management bridge: fullscreen state, caption propagation,
// window positioning/sizing/centering, cursor visibility, and screen rect
// queries delegating to Objective-C InterfaceFuncs helpers.
// ============================================================================

#include "Platform/common.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Mac_Runner/InterfaceFuncs.h"

// ============================================================================
// External Cocoa / Engine Bridge Declarations
// ============================================================================

extern int    g_DoReset;
extern double GetBrowserWidthM();
extern double GetBrowserHeightM();

// ============================================================================
// File-Scope Globals
// ============================================================================

bool wind_fullscreen = false;
bool wind_sizeable   = true;

// ============================================================================
// Window Sizing, Fullscreen, Caption, Position & Cursor Implementation
// ============================================================================

void GR_Window_Set_FullScreen(bool full)
{
    wind_fullscreen = full;
    g_DoReset       = 1;
}

bool GR_Window_Get_FullScreen()
{
    return wind_fullscreen;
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

void GR_Window_Set_CaptionM(String cap, bool _force)
{
    if (((g_IDE_Version & 0xFFFFFFFE) == 2) || _force)
    {
        PropagateGameName(cap);
    }
}

void GR_Window_Mouse_Set(int _x, int _y)
{
    SetMousePosition(_x, _y);
}

void GR_Window_Center()
{
    Window_Center();
}

void GR_Window_Set_Position(int x, int y)
{
    SetWindowPosition(x, y);
}

void GR_Window_Set_Size(int w, int h)
{
    if ((w > 0) && (h > 0))
    {
        SetWindowSize(w, h);
    }
}

int GR_Window_Get_X()
{
    return GetWindowX();
}

int GR_Window_Get_Y()
{
    return GetWindowY();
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
    return Display_Get_Visible_Rects(x1, y1, x2, y2, res);
}

int GR_Window_Get_Cursor()
{
    return gMainWindowCursor;
}

void GR_Window_Set_Cursor(int curs)
{
    gMainWindowCursor = curs;
    if ((curs == crNone) || (curs == -5))
    {
        HideMouseCursor();
    }
    else
    {
        ShowMouseCursor();
    }
}
