#ifndef __GRAPHICS_RECORDER_H__
#define __GRAPHICS_RECORDER_H__

// ============================================================================
// Files/Graphics_API/GraphicsRecorder.h
// Records triangle, line, and point primitive lists into CPU vertex arrays
// and lazily caches OpenGL VBO handles for fast 3D model playback.
// ============================================================================

#include <stddef.h>
#include <stdint.h>
#include "Platform/common.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"

// ============================================================================
// GraphicsRecorder Class (sizeof == 68)
// ============================================================================

class GraphicsRecorder
{
public:
    /* +0x0000 */ GraphicsRecorder* m_pNext;
    /* +0x0004 */ GraphicsRecorder* m_pPrev;
    /* +0x0008 */ unsigned int      m_GlobalColour;
    /* +0x000c */ intptr_t          m_TextureID;
    /* +0x0010 */ void*             m_pTexture;
    /* +0x0014 */ SVertexNormal*    m_pTriangleVB;
    /* +0x0018 */ union
    {
        void*        m_pTriangleHWBuffer;
        unsigned int m_TriangleVB_ID;
    };
    /* +0x001c */ int               m_NumTriVerts;
    /* +0x0020 */ int               m_ActTriSpace;
    /* +0x0024 */ SVertexNormal*    m_pLineVB;
    /* +0x0028 */ void*             m_pLineHWBuffer;
    /* +0x002c */ int               m_NumLineVerts;
    /* +0x0030 */ int               m_ActLineSpace;
    /* +0x0034 */ SVertexNormal*    m_pPointVB;
    /* +0x0038 */ void*             m_pPointHWBuffer;
    /* +0x003c */ int               m_NumPointVerts;
    /* +0x0040 */ int               m_ActPointSpace;

    static GraphicsRecorder* ms_pRecorder;

    GraphicsRecorder()
    {
        m_pNext             = NULL;
        m_pPrev             = NULL;
        m_GlobalColour      = 0xFFFFFFFFu;
        m_TextureID         = 0;
        m_pTexture          = NULL;
        m_pTriangleVB       = NULL;
        m_pTriangleHWBuffer = NULL;
        m_NumTriVerts       = 0;
        m_ActTriSpace       = 0;
        m_pLineVB           = NULL;
        m_pLineHWBuffer     = NULL;
        m_NumLineVerts      = 0;
        m_ActLineSpace      = 0;
        m_pPointVB          = NULL;
        m_pPointHWBuffer    = NULL;
        m_NumPointVerts     = 0;
        m_ActPointSpace     = 0;
    }

    ~GraphicsRecorder();

    void              SetNext(GraphicsRecorder* _pNext) { m_pNext = _pNext; }
    void              SetPrev(GraphicsRecorder* _pPrev) { m_pPrev = _pPrev; }
    GraphicsRecorder* GetNext() const                   { return m_pNext; }
    GraphicsRecorder* GetPrev() const                   { return m_pPrev; }

    void              SetColour(unsigned int _col)      { m_GlobalColour = _col; }
    unsigned int      GetColour() const                 { return m_GlobalColour; }
    void              ChangeColour(unsigned int _col);

    void              DeleteHWBuffers();
    void              Reset();
    void              Draw(float _x, float _y, float _z);
    void              AddPrims(ePrimType _prim, int _VertexCount, void* _pVerts);
    SVertexNormal*    ReAllocVerts(SVertexNormal* _pVerts, int& _count, int& _space, int _needed);
};

YY_LAYOUT_ASSERT(sizeof(GraphicsRecorder) == 68, "GraphicsRecorder size mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_pNext)             == 0x00, "GraphicsRecorder::m_pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_pPrev)             == 0x04, "GraphicsRecorder::m_pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_GlobalColour)      == 0x08, "GraphicsRecorder::m_GlobalColour offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_TextureID)         == 0x0c, "GraphicsRecorder::m_TextureID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_pTexture)          == 0x10, "GraphicsRecorder::m_pTexture offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_pTriangleVB)       == 0x14, "GraphicsRecorder::m_pTriangleVB offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_pTriangleHWBuffer) == 0x18, "GraphicsRecorder::m_pTriangleHWBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_TriangleVB_ID)     == 0x18, "GraphicsRecorder::m_TriangleVB_ID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_NumTriVerts)       == 0x1c, "GraphicsRecorder::m_NumTriVerts offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_ActTriSpace)       == 0x20, "GraphicsRecorder::m_ActTriSpace offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_pLineVB)           == 0x24, "GraphicsRecorder::m_pLineVB offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_pLineHWBuffer)     == 0x28, "GraphicsRecorder::m_pLineHWBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_NumLineVerts)      == 0x2c, "GraphicsRecorder::m_NumLineVerts offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_ActLineSpace)      == 0x30, "GraphicsRecorder::m_ActLineSpace offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_pPointVB)          == 0x34, "GraphicsRecorder::m_pPointVB offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_pPointHWBuffer)    == 0x38, "GraphicsRecorder::m_pPointHWBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_NumPointVerts)     == 0x3c, "GraphicsRecorder::m_NumPointVerts offset mismatch");
YY_LAYOUT_ASSERT(offsetof(GraphicsRecorder, m_ActPointSpace)     == 0x40, "GraphicsRecorder::m_ActPointSpace offset mismatch");

#endif // __GRAPHICS_RECORDER_H__
