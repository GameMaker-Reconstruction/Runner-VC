#ifndef __GRAPHICS_WINDOW_H__
#define __GRAPHICS_WINDOW_H__

// ============================================================================
// Files/Graphics/Graphics_Window.h
// View viewport/world coordinate descriptors (RView), cursor constants,
// cross-platform window/view/mouse conversion API, and Linux X11 window
// backend declarations.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

typedef unsigned int TColor;

// ============================================================================
// Constants (Files/Graphics/Graphics_Window.h:39, 108-109)
// ============================================================================

static const int MAXVIEW   = 32;

static const int crNone    = -1;
static const int crDefault = 0;

// ============================================================================
// RView (Files/Graphics/Graphics_Window.h:41, sizeof == 0x30 / 48 bytes)
// ============================================================================
struct RView
{
    /* +0x0000 */ bool  def;
    /* +0x0004 */ float worldx;
    /* +0x0008 */ float worldy;
    /* +0x000c */ float worldw;
    /* +0x0010 */ float worldh;
    /* +0x0014 */ float portx;
    /* +0x0018 */ float porty;
    /* +0x001c */ float portw;
    /* +0x0020 */ float porth;
    /* +0x0024 */ float worldangle;
    /* +0x0028 */ int   SurfaceID;
    /* +0x002c */ int   cameraID;
};

YY_LAYOUT_ASSERT(sizeof(RView) == 48,                     "RView size mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, def)        == 0x0000,   "RView::def offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, worldx)     == 0x0004,   "RView::worldx offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, worldy)     == 0x0008,   "RView::worldy offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, worldw)     == 0x000c,   "RView::worldw offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, worldh)     == 0x0010,   "RView::worldh offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, portx)      == 0x0014,   "RView::portx offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, porty)      == 0x0018,   "RView::porty offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, portw)      == 0x001c,   "RView::portw offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, porth)      == 0x0020,   "RView::porth offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, worldangle) == 0x0024,   "RView::worldangle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, SurfaceID)  == 0x0028,   "RView::SurfaceID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RView, cameraID)   == 0x002c,   "RView::cameraID offset mismatch");

// ============================================================================
// Globals owned by Files/Graphics/Graphics_Window.cpp
// ============================================================================

extern int          g_Display_x1;
extern int          g_Display_x2;
extern int          g_Display_y1;
extern int          g_Display_y2;

extern bool         g_InterpolatePixels;
extern bool         g_KeepAspectRatio;
extern bool         g_DontMoveWindow;
extern unsigned int g_OutsideViewColour;

extern int          g_WindowMinWidth;
extern int          g_WindowMaxWidth;
extern int          g_WindowMinHeight;
extern int          g_WindowMaxHeight;

extern RView        _views[MAXVIEW + 1];
extern int          _views_count;

extern int          wind_regionwidth;
extern int          wind_regionheight;

// ============================================================================
// Globals owned by Files/Graphics/Linux/Graphics_WindowM.cpp
// ============================================================================

extern bool         wind_fullscreen;
extern bool         wind_sizeable;
extern int          g_NewWindowWidth;
extern int          g_NewWindowHeight;
extern bool         wind_busychanging;

// ============================================================================
// Cross-platform window & view functions (Files/Graphics/Graphics_Window.cpp)
// ============================================================================

void   INITIALIZE_Graphics_Window();

int    GR_Window_Get_Region_Width();
int    GR_Window_Get_Region_Height();

void   GR_Window_Set_Min_Width(int width);
void   GR_Window_Set_Max_Width(int width);
void   GR_Window_Set_Min_Height(int height);
void   GR_Window_Set_Max_Height(int height);

void   Get_FullScreenOffset(int& _left, int& _top, int& _right, int& _bottom);
void   GR_Window_GUI_Convert(int x, int y, int& xx, int& yy);

void   GR_Window_View_Define(
           int id,
           float portx, float porty, float portw, float porth,
           float worldx, float worldy, float worldw, float worldh,
           float angle,
           int _surfaceid = -1,
           int _cameraID = -1);
void   GR_Window_View_UnDefine(int id);
void   GR_View_Undefine_All();

void   GR_Window_View_Convert(int id, int x, int y, int& xx, int& yy);
void   GR_Window_View_Convert_World(int id, float x, float y, int& xx, int& yy);
int    GR_Window_Views_Get_ID(int x, int y);
void   GR_Window_Views_Convert(int x, int y, int& xx, int& yy);

int    GR_Window_View_Mouse_Get_X(int id);
int    GR_Window_View_Mouse_Get_Y(int id);
int    GR_Window_Mouse_Get_X();
int    GR_Window_Mouse_Get_Y();
void   GR_Window_View_Mouse_Set(int id, int x, int y);
void   GR_Window_Views_Mouse_Set(int x, int y);
void   GR_Window_Views_Mouse_Get_XY(int& _x, int& _y, int mouseDevice = 0);
int    GR_Window_Views_Mouse_Get_X(int mouseDevice = 0);
int    GR_Window_Views_Mouse_Get_Y(int mouseDevice = 0);

void   GR_Window_Set_Rectangle(int x, int y, int w, int h);
void   GR_Window_Set_Color(TColor col);
TColor GR_Window_Get_Color();
void   GR_Window_Set_Caption(String cap, bool _force = false);
String GR_Window_Get_Caption();

// ============================================================================
// Platform window functions (Files/Graphics/Linux/Graphics_WindowM.cpp)
// ============================================================================

void   Wind_FixSize(int width, int height);
void   GR_Window_Set_Min_WidthM(int width);
void   GR_Window_Set_Max_WidthM(int width);
void   GR_Window_Set_Min_HeightM(int ht);
void   GR_Window_Set_Max_HeightM(int ht);

void   GR_Window_Set_FullScreen(bool full);
bool   GR_Window_Get_FullScreen();
void   GR_Window_Set_CaptionM(String cap, bool _force = false);
void   GR_Window_Center();
void   GR_Window_Default();
void   GR_Window_Reset();
void   GR_Window_Set_Position(int x, int y);
void   GR_Window_Set_Size(int w, int h);
void   windowGetXY(int* pOutX, int* pOutY);
int    GR_Window_Get_X();
int    GR_Window_Get_Y();
void   GR_Window_Mouse_Set(int _x, int _y);
int    GR_Window_Get_Width();
int    GR_Window_Get_Height();
int    GR_Display_Get_Visible_Rects(double x1, double y1, double x2, double y2, double** res);
void   GameMaker_PaintEvent(void* _hwnd);
void   createBlankPointer();
void   freeBlankPointer();
int    GR_Window_Get_Cursor();
void   GR_Window_Set_Cursor(int curs);

// ============================================================================
// Display / raw mouse / DPI helpers owned by Graphics_Display & TFormM
// ============================================================================

extern void  ConvertRawToGUI(float _x, float _y, float& _guix, float& _guiy);
extern int   GetRawMouseX(int _device);
extern int   GetRawMouseY(int _device);
extern float GetDPIX();
extern float GetDPIY();

#endif // __GRAPHICS_WINDOW_H__
