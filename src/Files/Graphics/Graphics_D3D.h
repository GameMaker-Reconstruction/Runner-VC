#ifndef __GRAPHICS_D3D_H__
#define __GRAPHICS_D3D_H__

// ============================================================================
// Files/Graphics/Graphics_D3D.h
// Declares the high-level D3D/OpenGL graphics state facade (GR_D3D_*),
// viewport/view-area globals, room extent tracking, blank white texture
// handles, and the global RenderStateManager instance (g_States).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

struct IBitmap;
struct RTexture;
class  Buffer_Standard;
class  RenderStateManager;

#ifndef __defined_TColor__
#define __defined_TColor__
typedef unsigned int TColor;
#endif

// ============================================================================
// Global D3D state variables (defined in Files/Graphics/Graphics_D3D.cpp)
// ============================================================================

extern bool   set_texlinear[8];
extern bool   set_texrepeat[8];
extern bool   set_perspective;
extern bool   set_zbuffer;
extern bool   set_fog;
extern uint32 set_fog_color;
extern float  set_fog_near;
extern float  set_fog_far;

extern int    g_RenderTargetActive;

extern int    g_ViewPortX;
extern int    g_ViewPortY;
extern int    g_ViewPortW;
extern int    g_ViewPortH;

extern float  g_ViewAreaX;
extern float  g_ViewAreaY;
extern float  g_ViewAreaW;
extern float  g_ViewAreaH;
extern float  g_ViewAreaA;

extern int    region_width;
extern int    region_height;

extern RenderStateManager g_States;

extern int       g_SolidWhiteTexture;
extern RTexture* g_SolidWhiteTexturePtr;

// ============================================================================
// GR_D3D_* Render State, Lifecycle, Viewport, Frame, and Capture API
// ============================================================================

void GR_D3D_Set_Perspective(bool pers);
void GR_D3D_Set_Blend_Ext(int sblend, int dblend);
void GR_D3D_Set_Blend(int blend);
void GR_D3D_Set_Colour_Write_Enable(bool _red, bool _green, bool _blue, bool _alpha);
void GR_D3D_Set_Culling(bool cull);
void SetZBuffer(bool zbuf);
void GR_D3D_Set_Lighting(bool _lit);
void GR_D3D_Set_Shading(bool smooth);
void _SetFogDistances();
void GR_D3D_Set_Fog(bool _fog, TColor _col, short _fnear, short _ffar);
void GR_D3D_Set_Z_Write_Enable(bool _on_off);

void   GR_D3D_Set_Alpha_Test_Enable(bool _enable);
bool   GR_D3D_Get_Alpha_Test_Enable();
void   GR_D3D_Set_Alpha_Test_Ref(uint32 _ref);
uint32 GR_D3D_Get_Alpha_Test_Ref();
void   GR_D3D_Set_Alpha_Test_Func(uint32 _func);
uint32 GR_D3D_Get_Alpha_Test_Func();

void GR_D3D_Set_Texture_Interpolation(bool _linear);
void GR_D3D_Set_Texture_Interpolation_Ext(int _stage, bool _linear);
void GR_D3D_Set_Texture_Repeat(bool rep);
void GR_D3D_Set_Texture_Repeat_Ext(int _stage, bool rep);
void GR_D3D_Set_Texture_Blending(bool _blend);
bool GR_D3D_Get_Texture_Repeat();
bool GR_D3D_Get_Texture_Interpolation();
bool GR_D3D_Get_Texture_Repeat_Ext(int _stage);
bool GR_D3D_Get_Texture_Interpolation_Ext(int _stage);

void GR_D3D_Settings_Init();
void _CreateBlankTexture();
void _DestroyBlankTexture();

bool GR_D3D_Init(void* _winhandle, int _width, int _height, int _screen_flags);
void GR_D3D_PartialReset();
bool GR_D3D_Reset();
void GR_D3D_End();

void GR_D3D_Set_Region(int width, int height);
void GR_D3D_Get_Region(int& width, int& height);
void GR_D3D_Set_View_Port(int _x, int _y, int _w, int _h);

void DirtyRoomExtents();
void UpdateTransRoomExtents();
void SetViewExtents(float xview, float yview, float wview, float hview, float angle);
void GR_D3D_Set_View_Area(float x, float y, float w, float h, float angle);

bool GR_D3D_Start_Frame();
bool GR_D3D_Finish_Frame(bool fDoFlip);
bool GR_D3D_Refresh();

IBitmap* GR_D3D_Screenshot_Part(int x, int y, int w, int h);
IBitmap* GR_D3D_Screenshot_Full();
TColor   GR_D3D_GetPixel(int x, int y);

#endif // __GRAPHICS_D3D_H__
