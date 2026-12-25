#ifndef __VERTEX_FORMATS_H__
#define __VERTEX_FORMATS_H__

// ============================================================================
// Files/Graphics_API/VertexFormats.h
// Defines the three built-in fixed vertex layouts used by the dynamic vertex
// batcher and 3D model recorder:
//   - SVertex_Float / SVertex             (24 bytes: UV, Color, XYZ)
//   - SVertexSimple_Float / SVertexSimple (16 bytes: XYZ, Color)
//   - SVertexNormal_Float / SVertexNormal (36 bytes: Pos, Normal, Color, UV)
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Standard Textured 2D/3D Vertex (sizeof == 24)
// On Win32 D3D9, fixed-function FVF (D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1)
// mandates XYZ -> color -> UV order; OpenGL uses UV -> color -> XYZ.
// ============================================================================

typedef struct SVertex_Float
{
#if defined(_WIN32)
    /* +0x0000 */ float x;
    /* +0x0004 */ float y;
    /* +0x0008 */ float z;
    /* +0x000c */ unsigned int color;
    /* +0x0010 */ union
    {
        float u;
        float tu;
    };
    /* +0x0014 */ union
    {
        float v;
        float tv;
    };
#else
    /* +0x0000 */ union
    {
        float u;
        float tu;
    };
    /* +0x0004 */ union
    {
        float v;
        float tv;
    };
    /* +0x0008 */ unsigned int color;
    /* +0x000c */ float x;
    /* +0x0010 */ float y;
    /* +0x0014 */ float z;
#endif
} SVertex_Float;

typedef SVertex_Float SVertex;

static_assert(sizeof(SVertex_Float) == 24, "SVertex_Float size mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertex_Float, u)     == 0x00, "SVertex_Float::u offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertex_Float, v)     == 0x04, "SVertex_Float::v offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertex_Float, color) == 0x08, "SVertex_Float::color offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertex_Float, x)     == 0x0c, "SVertex_Float::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertex_Float, y)     == 0x10, "SVertex_Float::y offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertex_Float, z)     == 0x14, "SVertex_Float::z offset mismatch");

// ============================================================================
// Simple Untextured Coloured Vertex (sizeof == 16)
// ============================================================================

typedef struct SVertexSimple_Float
{
    /* +0x0000 */ float  x;
    /* +0x0004 */ float  y;
    /* +0x0008 */ float  z;
    /* +0x000c */ uint32 color;
} SVertexSimple_Float;

typedef SVertexSimple_Float SVertexSimple;

YY_LAYOUT_ASSERT(sizeof(SVertexSimple_Float) == 16, "SVertexSimple_Float size mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertexSimple_Float, x)     == 0x00, "SVertexSimple_Float::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertexSimple_Float, y)     == 0x04, "SVertexSimple_Float::y offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertexSimple_Float, z)     == 0x08, "SVertexSimple_Float::z offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertexSimple_Float, color) == 0x0c, "SVertexSimple_Float::color offset mismatch");

// ============================================================================
// Lit 3D Vertex with Position, Normal, Colour, and UV (sizeof == 36)
// ============================================================================

typedef struct SVertexNormal_Float
{
    /* +0x0000 */ struct
    {
        float X;
        float Y;
        float Z;
    } p;
    /* +0x000c */ struct
    {
        float X;
        float Y;
        float Z;
    } n;
    /* +0x0018 */ uint32 color;
    /* +0x001c */ union
    {
        float u;
        float tu;
    };
    /* +0x0020 */ union
    {
        float v;
        float tv;
    };
} SVertexNormal_Float;

typedef SVertexNormal_Float SVertexNormal;

YY_LAYOUT_ASSERT(sizeof(SVertexNormal_Float) == 36, "SVertexNormal_Float size mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertexNormal_Float, p)     == 0x00, "SVertexNormal_Float::p offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertexNormal_Float, n)     == 0x0c, "SVertexNormal_Float::n offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertexNormal_Float, color) == 0x18, "SVertexNormal_Float::color offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertexNormal_Float, u)     == 0x1c, "SVertexNormal_Float::u offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVertexNormal_Float, v)     == 0x20, "SVertexNormal_Float::v offset mismatch");

#endif // __VERTEX_FORMATS_H__
