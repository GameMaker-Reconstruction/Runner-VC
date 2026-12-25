#ifndef __PRIMBUILDER_H__
#define __PRIMBUILDER_H__

// ============================================================================
// Files/Graphics/PrimBuilder.h
// 3D immediate-mode primitive builder (SVertexNormal batch buffer, overflow
// continuation, GraphicsRecorder redirection) and standard 3D shape builders
// (block, cylinder, cone, ellipsoid, wall, floor).
// ============================================================================

#include <stddef.h>
#include <stdint.h>
#include "Platform/common.h"
#include "Platform/Vector3.h"

typedef unsigned int TColor;

struct YYTPageEntry;
class  GraphicsRecorder;

// ============================================================================
// SVertexNormal_Float / SVertexNormal (sizeof == 0x24 / 36 bytes)
// ============================================================================
#include "Files/Graphics_API/VertexFormats.h"

// ============================================================================
// Globals owned by Files/Graphics/PrimBuilder.cpp
// ============================================================================

extern SVertexNormal*    g_pCurrVertex;
extern SVertexNormal     g_prim_v[1001];
extern int               prim_numb;
extern int               prim_kind;
extern int               prim_tex;
extern YYTPageEntry*     g_pPrimTPE;
extern float             g_PrimTexturewidth;
extern float             g_PrimTextureheight;
extern int               g_CurrMaxPBVerts;
extern GraphicsRecorder* g_pRecorder;

// ============================================================================
// 3D immediate-mode primitive builder API
// ============================================================================

bool HandleOverflow();

void GR_3D_Primitive_Begin(int kind, intptr_t tex);
void GR_3D_Primitive_End();

void GR_3D_Vertex(float _x, float _y, float _z);
void GR_3D_Vertex_Color(float _x, float _y, float _z, TColor _col, float _alpha);
void GR_3D_Vertex_Texture(float _x, float _y, float _z, float _u, float _v);
void GR_3D_Vertex_Texture_Color(float _x, float _y, float _z, float _u, float _v, TColor _col, float _alpha);

void GR_3D_Vertex_N(float _x, float _y, float _z, float _nx, float _ny, float _nz);
void GR_3D_Vertex_N_Color(float _x, float _y, float _z, float _nx, float _ny, float _nz, TColor _col, float _alpha);
void GR_3D_Vertex_N_Texture(float _x, float _y, float _z, float _nx, float _ny, float _nz, float _u, float _v);
void GR_3D_Vertex_N_Texture_Color(float _x, float _y, float _z, float _nx, float _ny, float _nz, float _u, float _v, TColor _col, float _alpha);

// ============================================================================
// Standard 3D geometric shape builders
// ============================================================================

void GR_3D_Draw_Block(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep);
void GR_3D_Draw_Cylinder(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep, bool close, int steps);
void GR_3D_Draw_Cone(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep, bool close, int steps);
void GR_3D_Draw_Ellipsoid(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep, int steps);
void GR_3D_Draw_Wall(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep);
void GR_3D_Draw_Floor(float x1, float y1, float z1, float x2, float y2, float z2, intptr_t tex, float hrep, float vrep);

#endif // __PRIMBUILDER_H__
