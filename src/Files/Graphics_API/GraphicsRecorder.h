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
    GraphicsRecorder* m_pNext;
    GraphicsRecorder* m_pPrev;
    unsigned int      m_GlobalColour;
    intptr_t          m_TextureID;
    void*             m_pTexture;
    SVertexNormal*    m_pTriangleVB;
    union
    {
        void*        m_pTriangleHWBuffer;
        unsigned int m_TriangleVB_ID;
    };
    int               m_NumTriVerts;
    int               m_ActTriSpace;
    SVertexNormal*    m_pLineVB;
    void*             m_pLineHWBuffer;
    int               m_NumLineVerts;
    int               m_ActLineSpace;
    SVertexNormal*    m_pPointVB;
    void*             m_pPointHWBuffer;
    int               m_NumPointVerts;
    int               m_ActPointSpace;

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

#endif // __GRAPHICS_RECORDER_H__
