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
    float x;
    float y;
    float z;
    unsigned int color;
    union
    {
        float u;
        float tu;
    };
    union
    {
        float v;
        float tv;
    };
#else
    union
    {
        float u;
        float tu;
    };
    union
    {
        float v;
        float tv;
    };
    unsigned int color;
    float x;
    float y;
    float z;
#endif
} SVertex_Float;

typedef SVertex_Float SVertex;

static_assert(sizeof(SVertex_Float) == 24, "SVertex_Float size mismatch");

// ============================================================================
// Simple Untextured Coloured Vertex (sizeof == 16)
// ============================================================================

typedef struct SVertexSimple_Float
{
    float  x;
    float  y;
    float  z;
    uint32 color;
} SVertexSimple_Float;

typedef SVertexSimple_Float SVertexSimple;

// ============================================================================
// Lit 3D Vertex with Position, Normal, Colour, and UV (sizeof == 36)
// ============================================================================

typedef struct SVertexNormal_Float
{
    struct
    {
        float X;
        float Y;
        float Z;
    } p;
    struct
    {
        float X;
        float Y;
        float Z;
    } n;
    uint32 color;
    union
    {
        float u;
        float tu;
    };
    union
    {
        float v;
        float tv;
    };
} SVertexNormal_Float;

typedef SVertexNormal_Float SVertexNormal;

#endif // __VERTEX_FORMATS_H__
