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
    /* +0x0000 */ union
    {
        unsigned int*   m_pBuffer32;
        unsigned short* m_pBuffer16;
        unsigned char*  m_pBuffer8;
        float*          m_pBufferF32;
    };
    /* +0x0004 */ unsigned int  m_BufferSize;
    /* +0x0008 */ unsigned int  m_StreamStart;
    /* +0x000c */ unsigned int  m_StreamCurrent;
    /* +0x0010 */ unsigned int  m_ElementIndex;
    /* +0x0014 */ unsigned int  m_ElementCount;
    /* +0x0018 */ unsigned int  m_CurrentMask;
    /* +0x001c */ int           m_VertexCount;
    /* +0x0020 */ bool          m_Frozen;
    /* +0x0024 */ int           m_CurrentFormat;
    /* +0x0028 */ int           m_StoredFormat;
    /* +0x002c */ VertexFormat* m_pCurrentFormatVFRelease;
    /* +0x0030 */ VertexBuffer* m_pFrozenVB;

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

YY_LAYOUT_ASSERT(sizeof(Buffer_Vertex) == 52, "Buffer_Vertex size mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_pBuffer32)               == 0x00, "Buffer_Vertex::m_pBuffer32 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_BufferSize)              == 0x04, "Buffer_Vertex::m_BufferSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_StreamStart)             == 0x08, "Buffer_Vertex::m_StreamStart offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_StreamCurrent)           == 0x0c, "Buffer_Vertex::m_StreamCurrent offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_ElementIndex)            == 0x10, "Buffer_Vertex::m_ElementIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_ElementCount)            == 0x14, "Buffer_Vertex::m_ElementCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_CurrentMask)             == 0x18, "Buffer_Vertex::m_CurrentMask offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_VertexCount)             == 0x1c, "Buffer_Vertex::m_VertexCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_Frozen)                  == 0x20, "Buffer_Vertex::m_Frozen offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_CurrentFormat)           == 0x24, "Buffer_Vertex::m_CurrentFormat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_StoredFormat)            == 0x28, "Buffer_Vertex::m_StoredFormat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_pCurrentFormatVFRelease) == 0x2c, "Buffer_Vertex::m_pCurrentFormatVFRelease offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Buffer_Vertex, m_pFrozenVB)               == 0x30, "Buffer_Vertex::m_pFrozenVB offset mismatch");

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
