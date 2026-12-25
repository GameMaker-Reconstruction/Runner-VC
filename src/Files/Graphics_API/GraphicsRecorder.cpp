// ============================================================================
// Files/Graphics_API/GraphicsRecorder.cpp
// Platform-independent primitive accumulation and vertex colour tinting for
// 3D model recording (GraphicsRecorder).
// ============================================================================

#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics_API/GraphicsRecorder.h"

// ============================================================================
// Static Active Recorder Pointer
// ============================================================================

GraphicsRecorder* GraphicsRecorder::ms_pRecorder = NULL;

// ============================================================================
// GraphicsRecorder Implementation
// ============================================================================

GraphicsRecorder::~GraphicsRecorder()
{
    DeleteHWBuffers();
    if (m_pTriangleVB != NULL)
    {
        MemoryManager::Free(m_pTriangleVB);
    }
    if (m_pLineVB != NULL)
    {
        MemoryManager::Free(m_pLineVB);
    }
    if (m_pPointVB != NULL)
    {
        MemoryManager::Free(m_pPointVB);
    }
}

void GraphicsRecorder::Reset()
{
}

SVertexNormal* GraphicsRecorder::ReAllocVerts(SVertexNormal* _pPtr, int& _actual, int& _Size, int _space)
{
    if (_space == 0)
    {
        return _pPtr;
    }

    if (_space == -1)
    {
        if (_actual != _Size)
        {
            SVertexNormal* pNew = (SVertexNormal*)MemoryManager::Alloc(
                sizeof(SVertexNormal) * _Size,
                "Files/Graphics_API/GraphicsRecorder.cpp",
                71,
                false);
            if (_Size > 0)
            {
                memcpy(pNew, _pPtr, sizeof(SVertexNormal) * _Size);
                MemoryManager::Free(_pPtr);
            }
            _actual = _Size;
            return pNew;
        }
        return _pPtr;
    }

    if (_actual >= _Size + _space)
    {
        _Size += _space;
        return _pPtr;
    }

    if (_actual == 0)
    {
        _actual = _space;
    }
    while (_actual < _Size + _space)
    {
        _actual *= 2;
    }

    SVertexNormal* pDest = (SVertexNormal*)MemoryManager::Alloc(
        sizeof(SVertexNormal) * _actual,
        "Files/Graphics_API/GraphicsRecorder.cpp",
        91,
        false);
    if (_pPtr != NULL)
    {
        memcpy(pDest, _pPtr, sizeof(SVertexNormal) * _Size);
        MemoryManager::Free(_pPtr);
    }
    _Size += _space;
    return pDest;
}

void GraphicsRecorder::AddPrims(ePrimType _prim, int _VertexCount, void* _pVerts)
{
    SVertexNormal* pSrc = (SVertexNormal*)_pVerts;

    switch (_prim)
    {
        case ePrimType_LINELIST:
        {
            int start = m_NumLineVerts;
            m_pLineVB = ReAllocVerts(m_pLineVB, m_ActLineSpace, m_NumLineVerts, _VertexCount);
            memcpy(&m_pLineVB[start], pSrc, sizeof(SVertexNormal) * _VertexCount);
            break;
        }

        case ePrimType_LINESTRIP:
        {
            int start = m_NumLineVerts;
            int segs = _VertexCount - 1;
            m_pLineVB = ReAllocVerts(m_pLineVB, m_ActLineSpace, m_NumLineVerts, 2 * segs);
            if (segs > 0)
            {
                SVertexNormal* pDst = &m_pLineVB[start];
                for (int i = 0; i < segs; ++i)
                {
                    pDst[0] = pSrc[i];
                    pDst[1] = pSrc[i + 1];
                    pDst += 2;
                }
            }
            break;
        }

        case ePrimType_TRILIST:
        {
            int start = m_NumTriVerts;
            m_pTriangleVB = ReAllocVerts(m_pTriangleVB, m_ActTriSpace, m_NumTriVerts, _VertexCount);
            memcpy(&m_pTriangleVB[start], pSrc, sizeof(SVertexNormal) * _VertexCount);
            break;
        }

        case ePrimType_TRISTRIP:
        {
            int start = m_NumTriVerts;
            int tris = _VertexCount - 2;
            m_pTriangleVB = ReAllocVerts(m_pTriangleVB, m_ActTriSpace, m_NumTriVerts, 3 * tris);
            if (tris > 0)
            {
                SVertexNormal* pDst = &m_pTriangleVB[start];
                int flip = 0;
                for (int i = 0; i < tris; ++i)
                {
                    if (flip != 0)
                    {
                        pDst[0] = pSrc[i + 2];
                        pDst[1] = pSrc[i + 1];
                        pDst[2] = pSrc[i];
                    }
                    else
                    {
                        pDst[0] = pSrc[i];
                        pDst[1] = pSrc[i + 1];
                        pDst[2] = pSrc[i + 2];
                    }
                    flip ^= 1;
                    pDst += 3;
                }
            }
            break;
        }

        case ePrimType_TRIFAN:
        {
            int start = m_NumTriVerts;
            int tris = _VertexCount - 2;
            m_pTriangleVB = ReAllocVerts(m_pTriangleVB, m_ActTriSpace, m_NumTriVerts, 3 * tris);
            if (tris > 0)
            {
                SVertexNormal* pDst = &m_pTriangleVB[start];
                for (int i = 0; i < tris; ++i)
                {
                    pDst[0] = pSrc[0];
                    pDst[1] = pSrc[i + 1];
                    pDst[2] = pSrc[i + 2];
                    pDst += 3;
                }
            }
            break;
        }

        default:
        {
            int start = m_NumPointVerts;
            m_pPointVB = ReAllocVerts(m_pPointVB, m_ActPointSpace, m_NumPointVerts, _VertexCount);
            memcpy(&m_pPointVB[start], pSrc, sizeof(SVertexNormal) * _VertexCount);
            break;
        }
    }
}

void GraphicsRecorder::ChangeColour(unsigned int _col)
{
    unsigned int oldCol = m_GlobalColour;
    if ((oldCol & 1u) != 0)
    {
        return;
    }

    unsigned int newCol = _col & 0xFFFFFFFEu;

    for (int i = 0; i < m_NumTriVerts; ++i)
    {
        if (m_pTriangleVB[i].color == oldCol)
        {
            m_pTriangleVB[i].color = newCol;
        }
    }

    for (int i = 0; i < m_NumLineVerts; ++i)
    {
        if (m_pLineVB[i].color == oldCol)
        {
            m_pLineVB[i].color = newCol;
        }
    }

    for (int i = 0; i < m_NumPointVerts; ++i)
    {
        if (m_pPointVB[i].color == oldCol)
        {
            m_pPointVB[i].color = newCol;
        }
    }

    DeleteHWBuffers();
    m_GlobalColour = newCol;
}
