// ============================================================================
// Files/Graphics/Graphics_3D.cpp
// Implements 3D mode toggling, depth clamping, look-at/ortho/perspective
// projections, world transformation setters/accumulators, matrix stack
// operations, and software vertex transformation.
// ============================================================================

#include <math.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Platform/Vector3.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Graphics/Graphics_3D.h"
#include "Files/Graphics/Graphics_D3D.h"


#include "Files/Graphics_API/Graphics.h"


extern bool g_isZeus;

// ============================================================================
// File-Scope Globals (Files/Graphics/Graphics_3D.cpp:37-46)
// ============================================================================

extern const int MAXMSTACK = 50;

bool     GR_3DMode     = false;
float    GR_Depth      = 0.0f;
int      mstacktop     = -1;
yyMatrix mstack[51];

bool     g_ProjIsOrtho = true;
float    g_ProjNear    = 1.0f;
float    g_ProjFar     = 32000.0f;

// ============================================================================
// GR_3D_Set_Mode (0x00768780)
// ============================================================================
bool GR_3D_Set_Mode(bool threed)
{
    if (threed != GR_3DMode)
    {
        Graphics::Flush();
        GR_3DMode = threed;
        GR_D3D_Set_Perspective(threed);
        SetZBuffer(GR_3DMode);
    }
    return true;
}

// ============================================================================
// GR_3D_Clear_Z (0x007687d0)
// ============================================================================
void GR_3D_Clear_Z()
{
    if (GR_3DMode)
    {
        Graphics::Clear(0, 1.0f, 0, (eClearFlags)(eClearFlags_ClearZBuffer | eClearFlags_ClearStencil));
    }
}

// ============================================================================
// GR_3D_Set_Depth (0x00768810)
// ============================================================================
void GR_3D_Set_Depth(float _newdepth)
{
    float d = 0.0f;
    if (g_isZeus || GR_3DMode)
    {
        d = fminf(16000.0f, fmaxf(-16000.0f, _newdepth));
    }
    GR_Depth = d;
}

// ============================================================================
// GR_3D_Projection_LookAt (0x00768850)
// ============================================================================
void GR_3D_Projection_LookAt(
    float _xf, float _yf, float _zf,
    float _xa, float _ya, float _za,
    float _xu, float _yu, float _zu)
{
    yyVector3 pos(_xf, _yf, _zf);
    yyVector3 at(_xa, _ya, _za);
    yyVector3 up(_xu, _yu, _zu);
    yyMatrix  view;

    yyMatrix::LookAtLH(&view, &pos, &at, &up);
    Graphics::SetMatrix(eM_View, view.m);
    DirtyRoomExtents();
}

// ============================================================================
// GR_3D_Projection_LookAt_Ext (0x00768930)
// ============================================================================
void GR_3D_Projection_LookAt_Ext(
    float xf, float yf, float zf,
    float xa, float ya, float za,
    float xu, float yu, float zu,
    float angle, float aspect, float zmin, float zmax)
{
    yyVector3 pos(xf, yf, zf);
    yyVector3 at(xa, ya, za);
    yyVector3 up(xu, yu, zu);
    yyMatrix  mat;

    yyMatrix::LookAtLH(&mat, &pos, &at, &up);
    Graphics::SetMatrix(eM_View, mat.m);
    DirtyRoomExtents();

    g_ProjIsOrtho = false;
    g_ProjNear    = zmin;
    g_ProjFar     = zmax;

    yyMatrix::PerspectiveFovLH(
        &mat,
        (angle * 0.017453292f) * (float)g_RenderTargetActive,
        (float)g_RenderTargetActive * aspect,
        zmin,
        zmax);
    Graphics::SetMatrix(eM_Projection, mat.m);
    DirtyRoomExtents();

    CSprite::SetIgnoreCull(false);
}

// ============================================================================
// GR_3D_Projection_Ortho (0x00768a90)
// ============================================================================
void GR_3D_Projection_Ortho(float x, float y, float w, float h, float angle)
{
    yyVector3 pos(x + w * 0.5f, y + h * 0.5f, -16000.0f);
    yyVector3 at(pos.x, pos.y, 0.0f);
    yyVector3 up(sinf((angle * -3.1415927f) / 180.0f), cosf((angle * -3.1415927f) / 180.0f), 0.0f);
    yyMatrix  view;
    yyMatrix  proj;

    yyMatrix::LookAtLH(&view, &pos, &at, &up);
    Graphics::SetMatrix(eM_View, view.m);
    DirtyRoomExtents();

    g_ProjIsOrtho = true;
    g_ProjNear    = 1.0f;
    g_ProjFar     = 32000.0f;

    yyMatrix::OrthoLH(&proj, w, -((float)g_RenderTargetActive * h), 1.0f, 32000.0f);
    Graphics::SetMatrix(eM_Projection, proj.m);
    DirtyRoomExtents();

    CSprite::SetIgnoreCull(true);
}

// ============================================================================
// GR_3D_Projection_Perspective (0x00768c20)
// ============================================================================
void GR_3D_Projection_Perspective(float _x, float _y, float _w, float _h, float _angle)
{
    yyVector3 pos(_x + _w * 0.5f, _y + _h * 0.5f, -_w);
    yyVector3 at(pos.x, pos.y, 0.0f);
    yyVector3 up(sinf(_angle * -0.017453292f), cosf(_angle * -0.017453292f), 0.0f);
    yyMatrix  view;
    yyMatrix  proj;

    yyMatrix::LookAtLH(&view, &pos, &at, &up);
    Graphics::SetMatrix(eM_View, view.m);
    DirtyRoomExtents();

    g_ProjIsOrtho = false;
    g_ProjNear    = 1.0f;
    g_ProjFar     = 32000.0f;

    yyMatrix::PerspectiveLH(&proj, _w / _w, (float)g_RenderTargetActive * (_h / _w), 1.0f, 32000.0f);
    Graphics::SetMatrix(eM_Projection, proj.m);
    DirtyRoomExtents();

    CSprite::SetIgnoreCull(false);
}

// ============================================================================
// GR_3D_Transform_Set_* (0x00768dc0 .. 0x00769080)
// ============================================================================
void GR_3D_Transform_Set_Identity()
{
    yyMatrix mat;
    mat.Unit();
    Graphics::SetMatrix(eM_World, mat.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Set_Translation(float _x, float _y, float _z)
{
    yyMatrix mat;
    mat.SetTranslation(_x, _y, _z);
    Graphics::SetMatrix(eM_World, mat.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Set_Scaling(float _x, float _y, float _z)
{
    yyMatrix mat;
    mat.SetScale(_x, _y, _z);
    Graphics::SetMatrix(eM_World, mat.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Set_Rotation_X(float _angle)
{
    yyMatrix mat;
    yyMatrix::SetXRotation(&mat, _angle);
    Graphics::SetMatrix(eM_World, mat.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Set_Rotation_Y(float _angle)
{
    yyMatrix mat;
    yyMatrix::SetYRotation(&mat, _angle);
    Graphics::SetMatrix(eM_World, mat.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Set_Rotation_Z(float _angle)
{
    yyMatrix mat;
    yyMatrix::SetZRotation(&mat, _angle);
    Graphics::SetMatrix(eM_World, mat.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Set_Rotation_Axis(float x, float y, float z, float _angle)
{
    yyVector3 axis(x, y, z);
    yyMatrix  mat;
    yyMatrix::CreateRotationAxis(&mat, &axis, -_angle);
    Graphics::SetMatrix(eM_World, mat.m);
    DirtyRoomExtents();
}

// ============================================================================
// GR_3D_Transform_Add_* (0x007690f0 .. 0x00769460)
// ============================================================================
void GR_3D_Transform_Add_Translation(float _x, float _y, float _z)
{
    yyMatrix trans;
    yyMatrix cur;
    yyMatrix dest;

    trans.SetTranslation(_x, _y, _z);
    Graphics::GetMatrix(eM_World, cur.m);
    yyMatrix::Multiply(&dest, &cur, &trans);
    Graphics::SetMatrix(eM_World, dest.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Add_Scaling(float x, float y, float z)
{
    yyMatrix scl;
    yyMatrix cur;
    yyMatrix dest;

    scl.SetScale(x, y, z);
    Graphics::GetMatrix(eM_World, cur.m);
    yyMatrix::Multiply(&dest, &cur, &scl);
    Graphics::SetMatrix(eM_World, dest.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Add_Rotation_X(float angle)
{
    yyMatrix rot;
    yyMatrix cur;
    yyMatrix dest;

    yyMatrix::SetXRotation(&rot, angle);
    Graphics::GetMatrix(eM_World, cur.m);
    yyMatrix::Multiply(&dest, &cur, &rot);
    Graphics::SetMatrix(eM_World, dest.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Add_Rotation_Y(float angle)
{
    yyMatrix rot;
    yyMatrix cur;
    yyMatrix dest;

    yyMatrix::SetYRotation(&rot, angle);
    Graphics::GetMatrix(eM_World, cur.m);
    yyMatrix::Multiply(&dest, &cur, &rot);
    Graphics::SetMatrix(eM_World, dest.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Add_Rotation_Z(float angle)
{
    yyMatrix rot;
    yyMatrix cur;
    yyMatrix dest;

    yyMatrix::SetZRotation(&rot, angle);
    Graphics::GetMatrix(eM_World, cur.m);
    yyMatrix::Multiply(&dest, &cur, &rot);
    Graphics::SetMatrix(eM_World, dest.m);
    DirtyRoomExtents();
}

void GR_3D_Transform_Add_Rotation_Axis(float x, float y, float z, float _angle)
{
    yyVector3 axis(x, y, z);
    yyMatrix  rot;
    yyMatrix  cur;
    yyMatrix  dest;

    yyMatrix::CreateRotationAxis(&rot, &axis, -_angle);
    Graphics::GetMatrix(eM_World, cur.m);
    yyMatrix::Multiply(&dest, &cur, &rot);
    Graphics::SetMatrix(eM_World, dest.m);
    DirtyRoomExtents();
}

// ============================================================================
// GR_3D_Transform_Stack_* (0x00769510 .. 0x007695f0)
// ============================================================================
void GR_3D_Transform_Stack_Clear()
{
    mstacktop = -1;
}

bool GR_3D_Transform_Stack_Empty()
{
    return mstacktop < 0;
}

bool GR_3D_Transform_Stack_Push()
{
    if (mstacktop < MAXMSTACK)
    {
        ++mstacktop;
        Graphics::GetMatrix(eM_World, mstack[mstacktop].m);
        return true;
    }
    return false;
}

bool GR_3D_Transform_Stack_Pop()
{
    if (mstacktop < 0)
    {
        return false;
    }

    Graphics::SetMatrix(eM_World, mstack[mstacktop].m);
    DirtyRoomExtents();
    --mstacktop;
    return true;
}

bool GR_3D_Transform_Stack_Top()
{
    if (mstacktop < 0)
    {
        return false;
    }

    Graphics::SetMatrix(eM_World, mstack[mstacktop].m);
    return true;
}

bool GR_3D_Transform_Stack_Discard()
{
    if (mstacktop < 0)
    {
        return false;
    }

    --mstacktop;
    return true;
}

// ============================================================================
// GR_3D_TransformVertex (0x00769610)
// ============================================================================
void GR_3D_TransformVertex(float& x, float& y, float& z)
{
    yyMatrix mat;
    Graphics::GetMatrix(eM_World, mat.m);

    float nx = (mat.m[0] * x) + (mat.m[4] * y) + (mat.m[8]  * z) + mat.m[12];
    float ny = (mat.m[1] * x) + (mat.m[5] * y) + (mat.m[9]  * z) + mat.m[13];
    float nz = (mat.m[2] * x) + (mat.m[6] * y) + (mat.m[10] * z) + mat.m[14];

    x = nx;
    y = ny;
    z = nz;
}

// ============================================================================
// GM_GetMatrix (0x007696d0)
// ============================================================================
void GM_GetMatrix(eMatrix _matrixtype)
{
    (void)_matrixtype;
}
