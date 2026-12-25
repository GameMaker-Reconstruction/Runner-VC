#ifndef __GRAPHICS_3D_MODEL_H__
#define __GRAPHICS_3D_MODEL_H__

// ============================================================================
// Files/Graphics/Graphics_3D_Model.h
// Defines 3D model command record types (eModelPrimitiveType, REntry),
// dynamic arrays, the C3D_Model asset class, and GR_3DM_* public API.
// ============================================================================

#include <stddef.h>
#include <stdint.h>
#include "Platform/common.h"
#include "Platform/LinkedList.h"

class GraphicsRecorder;
class C3D_Model;

#ifndef __defined_TColor__
#define __defined_TColor__
typedef unsigned int TColor;
#endif

// ============================================================================
// 3D model command opcodes (Files/Graphics/Graphics_3D_Model.h:33)
// ============================================================================

enum eModelPrimitiveType
{
    M_PRIMITIVE_BEGIN    = 0,
    M_PRIMITIVE_END      = 1,
    M_VERTEX             = 2,
    M_VERTEX_COLOR       = 3,
    M_VERTEX_TEX         = 4,
    M_VERTEX_TEX_COLOR   = 5,
    M_VERTEX_N           = 6,
    M_VERTEX_N_COLOR     = 7,
    M_VERTEX_N_TEX       = 8,
    M_VERTEX_N_TEX_COLOR = 9,
    M_SHAPE_BLOCK        = 10,
    M_SHAPE_CYLINDER     = 11,
    M_SHAPE_CONE         = 12,
    M_SHAPE_ELLIPSOID    = 13,
    M_SHAPE_WALL         = 14,
    M_SHAPE_FLOOR        = 15,
};

// ============================================================================
// Single recorded 3D model command entry (Files/Graphics/Graphics_3D_Model.h:53)
// ============================================================================

struct REntry
{
    int kind;
    union { float arg0; int iarg0; bool barg0; };
    union { float arg1; int iarg1; bool barg1; };
    union { float arg2; int iarg2; bool barg2; };
    union { float arg3; int iarg3; bool barg3; };
    union { float arg4; int iarg4; bool barg4; };
    union { float arg5; int iarg5; bool barg5; };
    union { float arg6; int iarg6; bool barg6; };
    union { float arg7; int iarg7; bool barg7; };
    union { float arg8; int iarg8; bool barg8; };
    union { float arg9; int iarg9; bool barg9; };
};

// ============================================================================
// Dynamic arrays (Files/Graphics/Graphics_3D_Model.h:108-118)
// ============================================================================

struct DynamicArrayOfREntry
{
    int      length;
    REntry** arr;
};

struct DynamicArrayOfC3D_Model
{
    int         length;
    C3D_Model** arr;
};

// ============================================================================
// 3D Model class (Files/Graphics/Graphics_3D_Model.h:124, sizeof == 28)
// ============================================================================

class C3D_Model
{
public:
    int                          i_numb;
    DynamicArrayOfREntry         i_val;
    LinkedList<GraphicsRecorder> m_pRecorder;

    C3D_Model();
    ~C3D_Model();

    void Clear();
    int  Size() { return i_numb; }

    bool LoadFromFile(String fname);
    bool SaveToFile(String fname);
    bool LoadFromBuffer(int buffer_index);
    bool SaveToBuffer(int buffer_index);

    void AddEntry(
        int kind,
        float arg0, float arg1, float arg2, float arg3, float arg4,
        float arg5, float arg6, float arg7, float arg8, float arg9);

    void Draw(float x, float y, float z, intptr_t tex);
};

// ============================================================================
// Global 3D model registry & GR_3DM_* API
// ============================================================================

extern DynamicArrayOfC3D_Model g_TheModels;
extern int                     g_ModelNumb;

int  GR_3DM_Create();
void GR_3DM_Destroy(int ind);
void GR_3DM_Clear(int ind);
bool GR_3DM_LoadFromFile(int ind, String fname);
bool GR_3DM_LoadFromBuffer(int ind, int buffer_index);
bool GR_3DM_SaveToFile(int ind, String fname);
bool GR_3DM_SaveToBuffer(int ind, int buffer_index);
void GR_3DM_Draw(int ind, float x, float y, float z, intptr_t tex);

void GR_3DM_Primitive_Begin(int ind, int kind);
void GR_3DM_Vertex(int ind, float xx, float yy, float zz);
void GR_3DM_Vertex_Color(int ind, float xx, float yy, float zz, TColor col, float alpha);
void GR_3DM_Vertex_Texture(int ind, float xx, float yy, float zz, float u, float v);
void GR_3DM_Vertex_Texture_Color(int ind, float xx, float yy, float zz, float u, float v, TColor col, float alpha);
void GR_3DM_Vertex_N(int ind, float xx, float yy, float zz, float xn, float yn, float zn);
void GR_3DM_Vertex_N_Color(int ind, float xx, float yy, float zz, float xn, float yn, float zn, TColor col, float alpha);
void GR_3DM_Vertex_N_Texture(int ind, float xx, float yy, float zz, float xn, float yn, float zn, float u, float v);
void GR_3DM_Vertex_N_Texture_Color(int ind, float xx, float yy, float zz, float xn, float yn, float zn, float u, float v, TColor col, float alpha);
void GR_3DM_Primitive_End(int ind);

void GR_3DM_Block(int ind, float x1, float y1, float z1, float x2, float y2, float z2, float hrep, float vrep);
void GR_3DM_Cylinder(int ind, float x1, float y1, float z1, float x2, float y2, float z2, float hrep, float vrep, bool close, int steps);
void GR_3DM_Cone(int ind, float x1, float y1, float z1, float x2, float y2, float z2, float hrep, float vrep, bool close, int steps);
void GR_3DM_Ellipsoid(int ind, float x1, float y1, float z1, float x2, float y2, float z2, float hrep, float vrep, int steps);
void GR_3DM_Wall(int ind, float x1, float y1, float z1, float x2, float y2, float z2, float hrep, float vrep);
void GR_3DM_Floor(int ind, float x1, float y1, float z1, float x2, float y2, float z2, float hrep, float vrep);

#endif // __GRAPHICS_3D_MODEL_H__
