#ifndef __GRAPHICS_SURFACE_H__
#define __GRAPHICS_SURFACE_H__

// ============================================================================
// Files/Graphics/Graphics_Surface.h
// Render-target surface records (RSurface, DynamicArrayOfRSurface), hash
// table storage (g_surfaces), render-target stack, and surface drawing /
// capture APIs.
// ============================================================================

#include <stddef.h>
#include <stdint.h>
#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Files/Graphics/Graphics_Texture.h"

typedef unsigned int TColor;

// Forward declarations
class IBitmap;

// ============================================================================
// RSurface (Files/Graphics/Graphics_Surface.h:138, sizeof == 0x10 / 16 bytes)
// ============================================================================
struct RSurface
{
    int surf_id;
    int tex;
    int w;
    int h;
};

// ============================================================================
// DynamicArrayOfRSurface (Files/Graphics/Graphics_Surface.h:147, sizeof == 8B)
// ============================================================================
struct DynamicArrayOfRSurface
{
    int       length;
    RSurface* arr;
};

// ============================================================================
// Globals owned by Graphics_Surface.cpp
// ============================================================================

extern const String           error_g0017;
extern DynamicArrayOfRSurface surf_surfaces;
extern int                    surf_numb;
extern Hash<RSurface>         g_surfaces;
extern int                    currenttargets[4];
extern int                    StackSP;
extern int                    SurfaceStack[512];

// ============================================================================
// Surface lifecycle, render-target stack, and drawing API
// ============================================================================

RSurface* GR_Surface_Get(int id);
int       GR_Surface_Create(int w, int h, int _forceid = -1);
int       GR_Surface_Create_Special(int w, int h, int _forceid = -1, int channels = 4);
bool      GR_Surface_Exists(int id);
RSurface* _FreeSurfaceData(int id);
bool      GR_Texture_Free_Only(int id);
void      GR_Surface_Free(int id, bool _force = false);
bool      GR_Surface_Resize(int _id, int _w, int _h);
void      GR_Surface_FreeAll();

int       GR_Surface_Get_Width(int id);
int       GR_Surface_Get_Height(int id);
intptr_t  GR_Surface_Get_Texture(int id);

bool      YYGML_surface_set_target_ext(int _stage, int _id);
bool      YYGML_surface_reset_target(void);

void      GR_Surface_DrawSimple(int id, float x, float y);
void      GR_Surface_Draw(int id, float x, float y, float xscale, float yscale, float angle, TColor color, float alpha);
void      GR_Surface_DrawStretched(int id, float x, float y, float w, float h, TColor color, float alpha);
bool      YYGML_draw_surface_part_ext(int _id, float _xo, float _yo, float _w, float _h, float _x, float _y, float _xscale, float _yscale, int _color, float _alpha);
void      GR_Surface_DrawGeneral(int id, float xo, float yo, float w, float h, float x, float y, float xscale, float yscale, float angle, TColor c1, TColor c2, TColor c3, TColor c4, float alpha);
void      GR_Surface_DrawTiled(int id, float x, float y, float xscale, float yscale, bool htiled, bool vtiled, float xr, float yr, float wr, float hr, TColor color, float alpha);

IBitmap*  GR_Surface_Screenshot_Part(int id, int x, int y, int w, int h);

#endif // __GRAPHICS_SURFACE_H__
