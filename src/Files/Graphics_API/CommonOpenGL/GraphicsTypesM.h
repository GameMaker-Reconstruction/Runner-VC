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
    /* +0x0000 */ int  m_DataType;
    /* +0x0004 */ int  m_NumElements;
    /* +0x0008 */ bool m_bNormalise;
    /* +0x000c */ int  m_nUsageIndex;
};

YY_LAYOUT_ASSERT(sizeof(VertexElementGL) == 16, "VertexElementGL size mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexElementGL, m_DataType)    == 0x00, "VertexElementGL::m_DataType offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexElementGL, m_NumElements) == 0x04, "VertexElementGL::m_NumElements offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexElementGL, m_bNormalise)  == 0x08, "VertexElementGL::m_bNormalise offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VertexElementGL, m_nUsageIndex) == 0x0c, "VertexElementGL::m_nUsageIndex offset mismatch");

// ============================================================================
// OpenGL Debug Source-Location Context (sizeof == 8)
// ============================================================================

struct DBG_context
{
    /* +0x0000 */ char* file;
    /* +0x0004 */ int   line;

    DBG_context()
    {
        file = NULL;
        line = 0;
    }
};

YY_LAYOUT_ASSERT(sizeof(DBG_context) == 8, "DBG_context size mismatch");
YY_LAYOUT_ASSERT(offsetof(DBG_context, file) == 0x00, "DBG_context::file offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DBG_context, line) == 0x04, "DBG_context::line offset mismatch");

#endif // __GRAPHICS_TYPES_M_H__
