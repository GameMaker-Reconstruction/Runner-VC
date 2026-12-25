#ifndef __GRAPHICS_3D_H__
#define __GRAPHICS_3D_H__

// ============================================================================
// Files/Graphics/Graphics_3D.h
// 3D mode state, depth/projection globals, world matrix stack, and GR_3D_*
// projection and transformation API declarations.
// ============================================================================

#include "Platform/common.h"
#include "Platform/Matrix.h"

#include "Files/Graphics_API/Graphics.h"


// ============================================================================
// Global 3D graphics state (defined in Files/Graphics/Graphics_3D.cpp)
// ============================================================================

extern const int MAXMSTACK;
extern bool      GR_3DMode;
extern float     GR_Depth;
extern int       mstacktop;
extern yyMatrix  mstack[51];
extern bool      g_ProjIsOrtho;
extern float     g_ProjNear;
extern float     g_ProjFar;

// ============================================================================
// Inline 3D mode accessor (Files/Graphics/Graphics_3D.h:54)
// ============================================================================

inline bool GR_3D_Get_Mode()
{
    return GR_3DMode;
}

// ============================================================================
// 3D mode, projection, transform, and matrix stack functions
// ============================================================================

bool GR_3D_Set_Mode(bool threed);
void GR_3D_Clear_Z();
void GR_3D_Set_Depth(float _newdepth);

void GR_3D_Projection_LookAt(
    float _xf, float _yf, float _zf,
    float _xa, float _ya, float _za,
    float _xu, float _yu, float _zu);

void GR_3D_Projection_LookAt_Ext(
    float xf, float yf, float zf,
    float xa, float ya, float za,
    float xu, float yu, float zu,
    float angle, float aspect, float zmin, float zmax);

void GR_3D_Projection_Ortho(float x, float y, float w, float h, float angle);
void GR_3D_Projection_Perspective(float _x, float _y, float _w, float _h, float _angle);

void GR_3D_Transform_Set_Identity();
void GR_3D_Transform_Set_Translation(float _x, float _y, float _z);
void GR_3D_Transform_Set_Scaling(float _x, float _y, float _z);
void GR_3D_Transform_Set_Rotation_X(float _angle);
void GR_3D_Transform_Set_Rotation_Y(float _angle);
void GR_3D_Transform_Set_Rotation_Z(float _angle);
void GR_3D_Transform_Set_Rotation_Axis(float x, float y, float z, float _angle);

void GR_3D_Transform_Add_Translation(float _x, float _y, float _z);
void GR_3D_Transform_Add_Scaling(float x, float y, float z);
void GR_3D_Transform_Add_Rotation_X(float angle);
void GR_3D_Transform_Add_Rotation_Y(float angle);
void GR_3D_Transform_Add_Rotation_Z(float angle);
void GR_3D_Transform_Add_Rotation_Axis(float x, float y, float z, float _angle);

void GR_3D_Transform_Stack_Clear();
bool GR_3D_Transform_Stack_Empty();
bool GR_3D_Transform_Stack_Push();
bool GR_3D_Transform_Stack_Pop();
bool GR_3D_Transform_Stack_Top();
bool GR_3D_Transform_Stack_Discard();

void GR_3D_TransformVertex(float& x, float& y, float& z);
void GM_GetMatrix(eMatrix _matrixtype);

#endif // __GRAPHICS_3D_H__
