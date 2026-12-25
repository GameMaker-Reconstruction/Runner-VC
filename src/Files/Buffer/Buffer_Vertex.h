#ifndef __BUFFER_VERTEX_H__
#define __BUFFER_VERTEX_H__

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYGML.h"

#include "Files/Vertex/Vertex_Class.h"

#include "Files/Graphics_API/Graphics.h"

// ============================================================================
// Dynamic / frozen vertex builder buffer
// ============================================================================

class Buffer_Vertex
{
public:
    union
    {
        unsigned int*   m_pBuffer32;
        unsigned short* m_pBuffer16;
        unsigned char*  m_pBuffer8;
        float*          m_pBufferF32;
    };
    unsigned int  m_BufferSize;
    unsigned int  m_StreamStart;
    unsigned int  m_StreamCurrent;
    unsigned int  m_ElementIndex;
    unsigned int  m_ElementCount;
    unsigned int  m_CurrentMask;
    int           m_VertexCount;
    bool          m_Frozen;
    int           m_CurrentFormat;
    int           m_StoredFormat;
    VertexFormat* m_pCurrentFormatVFRelease;
    VertexBuffer* m_pFrozenVB;

    Buffer_Vertex(unsigned int _size)
    {
        m_pBuffer32               = (unsigned int*)MemoryManager::Alloc(_size, __FILE__, __LINE__, true);
        m_BufferSize              = _size;
        m_Frozen                  = false;
        m_StreamCurrent           = 0;
        m_StreamStart             = 0;
        m_ElementCount            = 0;
        m_ElementIndex            = 0;
        m_CurrentMask             = 0;
        m_CurrentFormat           = -1;
        m_StoredFormat            = -1;
        m_pFrozenVB               = NULL;
        m_pCurrentFormatVFRelease = NULL;
    }

    ~Buffer_Vertex()
    {
        if (m_pBuffer32 != NULL)
        {
            MemoryManager::Free(m_pBuffer32);
            m_pBuffer32 = NULL;
        }
        if (m_pFrozenVB != NULL)
        {
            delete m_pFrozenVB;
            m_pFrozenVB = NULL;
        }
    }

    void Alloc()
    {
        if (m_BufferSize < (m_pCurrentFormatVFRelease->m_Size + m_StreamCurrent))
        {
            Resize();
        }
    }

    void Resize()
    {
        m_BufferSize = m_BufferSize + (m_BufferSize >> 1) + m_pCurrentFormatVFRelease->m_Size;
        m_pBuffer32  = (unsigned int*)MemoryManager::ReAlloc(m_pBuffer32, m_BufferSize, __FILE__, __LINE__, false);
    }

    void NextElement(int _size)
    {
        m_StreamCurrent += (unsigned int)_size;
        m_ElementIndex++;
        if (m_ElementIndex >= m_ElementCount)
        {
            m_ElementIndex = 0;
            m_VertexCount++;
        }
    }

    void* FindNextUsage(yyVertexUsage _usage, yyVertexType _type);
    void* FindNextType(yyVertexType _type);

    void InvalidateFrozenVB()
    {
        if (m_pFrozenVB != NULL)
        {
            delete m_pFrozenVB;
            m_pFrozenVB = NULL;
        }
    }
};

// ============================================================================
// Vertex buffer manager functions (Files/Buffer/Buffer_Vertex.cpp)
// ============================================================================

Buffer_Vertex* GetBufferVertex(int _bufferIndex);
int            AllocBufferVertex(int _size);
bool           FreeBufferVertex(int _bufferIndex);
void           InvalidateFrozenVBs();
void           Setup_VertexBufferFunctions(bool _debug);
void           InitBufferVertexFunctions();

#endif // __BUFFER_VERTEX_H__
