#ifndef __GRAPHICS_TYPES_M_H__
#define __GRAPHICS_TYPES_M_H__

// ============================================================================
// Files/Graphics_API/CommonOpenGL/GraphicsTypesM.h
// Defines OpenGL-specific vertex element descriptors (VertexElementGL) and
// debug call-site tracking context (DBG_context).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Native OpenGL Vertex Attribute Element Descriptor (sizeof == 16)
// ============================================================================

struct VertexElementGL
{
    int  m_DataType;
    int  m_NumElements;
    bool m_bNormalise;
    int  m_nUsageIndex;
};

// ============================================================================
// OpenGL Debug Source-Location Context (sizeof == 8)
// ============================================================================

struct DBG_context
{
    char* file;
    int   line;

    DBG_context()
    {
        file = NULL;
        line = 0;
    }
};

#endif // __GRAPHICS_TYPES_M_H__
