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

YY_LAYOUT_ASSERT(sizeof(eModelPrimitiveType) == 4, "eModelPrimitiveType size mismatch");

// ============================================================================
// Single recorded 3D model command entry (Files/Graphics/Graphics_3D_Model.h:53)
// ============================================================================

struct REntry
{
    /* +0x0000 */ int kind;
    /* +0x0004 */ union { float arg0; int iarg0; bool barg0; };
    /* +0x0008 */ union { float arg1; int iarg1; bool barg1; };
    /* +0x000c */ union { float arg2; int iarg2; bool barg2; };
    /* +0x0010 */ union { float arg3; int iarg3; bool barg3; };
    /* +0x0014 */ union { float arg4; int iarg4; bool barg4; };
    /* +0x0018 */ union { float arg5; int iarg5; bool barg5; };
    /* +0x001c */ union { float arg6; int iarg6; bool barg6; };
    /* +0x0020 */ union { float arg7; int iarg7; bool barg7; };
    /* +0x0024 */ union { float arg8; int iarg8; bool barg8; };
    /* +0x0028 */ union { float arg9; int iarg9; bool barg9; };
};

YY_LAYOUT_ASSERT(sizeof(REntry) == 44, "REntry size mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, kind) == 0x00, "REntry::kind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg0) == 0x04, "REntry::arg0 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg1) == 0x08, "REntry::arg1 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg2) == 0x0c, "REntry::arg2 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg3) == 0x10, "REntry::arg3 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg4) == 0x14, "REntry::arg4 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg5) == 0x18, "REntry::arg5 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg6) == 0x1c, "REntry::arg6 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg7) == 0x20, "REntry::arg7 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg8) == 0x24, "REntry::arg8 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(REntry, arg9) == 0x28, "REntry::arg9 offset mismatch");

// ============================================================================
// Dynamic arrays (Files/Graphics/Graphics_3D_Model.h:108-118)
// ============================================================================

struct DynamicArrayOfREntry
{
    /* +0x0000 */ int      length;
    /* +0x0004 */ REntry** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfREntry) == 8, "DynamicArrayOfREntry size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfREntry, length) == 0x00, "DynamicArrayOfREntry::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfREntry, arr)    == 0x04, "DynamicArrayOfREntry::arr offset mismatch");

struct DynamicArrayOfC3D_Model
{
    /* +0x0000 */ int         length;
    /* +0x0004 */ C3D_Model** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfC3D_Model) == 8, "DynamicArrayOfC3D_Model size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfC3D_Model, length) == 0x00, "DynamicArrayOfC3D_Model::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfC3D_Model, arr)    == 0x04, "DynamicArrayOfC3D_Model::arr offset mismatch");

// ============================================================================
// 3D Model class (Files/Graphics/Graphics_3D_Model.h:124, sizeof == 28)
// ============================================================================

class C3D_Model
{
public:
    /* +0x0000 */ int                          i_numb;
    /* +0x0004 */ DynamicArrayOfREntry         i_val;
    /* +0x000c */ LinkedList<GraphicsRecorder> m_pRecorder;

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

YY_LAYOUT_ASSERT(sizeof(C3D_Model) == 28, "C3D_Model size mismatch");
YY_LAYOUT_ASSERT(offsetof(C3D_Model, i_numb)      == 0x00, "C3D_Model::i_numb offset mismatch");
YY_LAYOUT_ASSERT(offsetof(C3D_Model, i_val)       == 0x04, "C3D_Model::i_val offset mismatch");
YY_LAYOUT_ASSERT(offsetof(C3D_Model, m_pRecorder) == 0x0c, "C3D_Model::m_pRecorder offset mismatch");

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
