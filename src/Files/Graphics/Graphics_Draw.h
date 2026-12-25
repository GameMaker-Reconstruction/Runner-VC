#ifndef __GRAPHICS_DRAW_H__
#define __GRAPHICS_DRAW_H__

// ============================================================================
// Files/Graphics/Graphics_Draw.h
// 2D drawing state (Draw_Color, Draw_Alpha, coordinate fix scales, circle
// lookup tables), primitive drawing state, and all 2D shape / primitive /
// clear drawing APIs.
// ============================================================================

#include <stddef.h>
#include <stdint.h>
#include "Platform/common.h"

typedef unsigned int TColor;

#include "Files/Graphics_API/VertexFormats.h"
extern SVertex prim_v[1001];

// ============================================================================
// Globals owned by Files/Graphics/Graphics_Draw.cpp
// ============================================================================

extern float        g_CoordFixScaleX;
extern float        g_CoordFixScaleY;
extern TColor       Draw_Color;
extern unsigned int Draw_Alpha;
extern int          g_NumPrims;
extern int          g_PrimType;
extern int          g_PrimTexture;
extern int          g_circle_steps;
extern float        g_circle_cos[65];
extern float        g_circle_sin[65];

// ============================================================================
// Color & alpha state
// ============================================================================

TColor GR_Draw_Create_Color(int r, int g, int b);
void   YYGML_draw_set_colour(TColor _colour);
void   YYGML_draw_set_alpha(float _alpha);
void   GR_Draw_Set_Color3(int red, int green, int blue);
void   GR_Draw_Set_Color4(int red, int green, int blue, float _alpha);
TColor GR_Draw_Get_Color();
int    GR_Draw_Get_Color_Red();
int    GR_Draw_Get_Color_Green();
int    GR_Draw_Get_Color_Blue();
float  GR_Draw_Get_Alpha();
TColor GR_Draw_Get_D3DColor();

// ============================================================================
// Screen clearing & 2D geometric shapes
// ============================================================================

void   GR_Draw_Clear(TColor col);
void   GR_Draw_Clear_Alpha(TColor _col, float _alpha);

void   YYGML_draw_point(float _x1, float _y1);
void   YYGML_draw_point_ext(float _x1, float _y1, TColor _c1);

void   GR_Draw_Line(float x1, float y1, float x2, float y2);
void   GR_Draw_Line_Width(float x1, float y1, float x2, float y2, float w);
void   GR_Draw_Line_Ext(float x1, float y1, float x2, float y2, TColor c1, TColor c2);
void   GR_Draw_Line_Width_Ext(float x1, float y1, float x2, float y2, float w, TColor c1, TColor c2);

void   GR_Draw_Triangle(float x1, float y1, float x2, float y2, float x3, float y3, bool outline);
void   GR_Draw_Triangle_Ext(float x1, float y1, float x2, float y2, float x3, float y3, TColor c1, TColor c2, TColor c3, bool outline);

void   YYGML_draw_rectangle(float _x1, float _y1, float _x2, float _y2, bool _outline);
void   GR_Draw_Rectangle_Ext(float x1, float y1, float x2, float y2, TColor c1, TColor c2, TColor c3, TColor c4, bool outline);

void   GR_Draw_Circle_Precision(int numb);
void   _Draw_Ellipse(float x1, float y1, float x2, float y2, TColor c1, TColor c2, bool outline);
void   GR_Draw_Circle(float xm, float ym, float r, bool outline);
void   GR_Draw_Circle_Ext(float xm, float ym, float r, TColor c1, TColor c2, bool outline);
void   GR_Draw_Ellipse(float x1, float y1, float x2, float y2, bool outline);
void   GR_Draw_Ellipse_Ext(float x1, float y1, float x2, float y2, TColor c1, TColor c2, bool outline);

void   _Draw_RoundRect(float x1, float y1, float x2, float y2, float w, float h, TColor c1, TColor c2, bool outline);
void   GR_Draw_RoundRect(float x1, float y1, float x2, float y2, float w, float h, bool outline);
void   GR_Draw_RoundRect_Ext(float x1, float y1, float x2, float y2, float w, float h, TColor c1, TColor c2, bool outline);

// ============================================================================
// 2D immediate-mode primitives
// ============================================================================

void   GR_Draw_Primitive_Begin(int kind, intptr_t tex);
void   GR_Draw_Vertex(float _x, float _y);
void   GR_Draw_Vertex_Color(float _x, float _y, TColor _col, float _alpha);
void   GR_Draw_Vertex_Texture(float _x, float _y, float _u, float _v);
void   GR_Draw_Vertex_Texture_Color(float _x, float _y, float _u, float _v, TColor _col, float _alpha);
void   GR_Draw_Primitive_End();

// ============================================================================
// Composite UI helpers & module initialization
// ============================================================================

void   GR_Draw_Arrow(float x1, float y1, float x2, float y2, float size);
void   GR_Draw_Button(float x1, float y1, float x2, float y2, bool down);
void   GR_Draw_Healthbar(float x1, float y1, float x2, float y2, float amount, TColor backcol, TColor mincol, TColor midcol, TColor maxcol, int direction, bool showborder, bool showback);

void   INITIALIZE_Graphics_Draw();

#endif // __GRAPHICS_DRAW_H__
