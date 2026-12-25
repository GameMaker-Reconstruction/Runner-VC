// ============================================================================
// Files/Vertex/Vertex_Class.cpp
// Implements VertexFormat attribute sizing, element addition, and vertex
// buffer endian swapping.
// ============================================================================

#include "Platform/MemoryManager.h"
#include "Files/Vertex/Vertex_Class.h"

// ============================================================================
// VertexFormat::GetTypeSize (0x00598040)
// ============================================================================
int VertexFormat::GetTypeSize(yyVertexType _type)
{
    switch (_type)
    {
    case yyVTFLOAT1: return 4;
    case yyVTFLOAT2: return 8;
    case yyVTFLOAT3: return 12;
    case yyVTFLOAT4: return 16;
    case yyVTCOLOR:  return 4;
    case yyVTUBYTE4: return 4;
    default:         return 0;
    }
}

// ============================================================================
// VertexFormat::GetNumElementsInType (0x00598060)
// ============================================================================
int VertexFormat::GetNumElementsInType(yyVertexType _type)
{
    switch (_type)
    {
    case yyVTFLOAT1: return 1;
    case yyVTFLOAT2: return 2;
    case yyVTFLOAT3: return 3;
    case yyVTFLOAT4: return 4;
    case yyVTCOLOR:  return 1;
    case yyVTUBYTE4: return 1;
    default:         return 0;
    }
}

// ============================================================================
// VertexFormat::GetElementSizeInType (0x00598080)
// ============================================================================
int VertexFormat::GetElementSizeInType(yyVertexType _type)
{
    switch (_type)
    {
    case yyVTFLOAT1:
    case yyVTFLOAT2:
    case yyVTFLOAT3:
    case yyVTFLOAT4:
    case yyVTCOLOR:
    case yyVTUBYTE4:
        return 4;
    default:
        return 0;
    }
}

// ============================================================================
// VertexFormat::Add (0x00598090)
// ============================================================================
void VertexFormat::Add(yyVertexType _type, yyVertexUsage _usage, unsigned int _bitmask)
{
    int idx = m_Count;
    m_Count = idx + 1;

    m_Format = (VertexElement*)MemoryManager::ReAlloc(m_Format, sizeof(VertexElement) * (size_t)m_Count);

    int offset = 0;
    for (int i = 0; i < idx; ++i)
    {
        offset += GetTypeSize(m_Format[i].m_Type);
    }

    m_Format[idx].m_Offset = offset;
    m_Format[idx].m_Type   = _type;
    m_Format[idx].m_Usage  = _usage;
    m_Format[idx].m_Bit    = _bitmask;

    m_BitMask |= _bitmask;
    m_Size     = (unsigned int)(offset + GetTypeSize(_type));
    m_yyFVF   |= (1u << (unsigned int)_usage);
}

// ============================================================================
// VertexFormat::EndianSwapBuffer (0x00598160)
// ============================================================================
void VertexFormat::EndianSwapBuffer(unsigned char* _pBuffer, int _numverts, int _offset, int _buffsize, bool _wrap)
{
    if (_pBuffer == NULL)
    {
        return;
    }
    if (_buffsize < 0 && _wrap)
    {
        return;
    }

    int numVerts = _numverts;
    bool doWrap  = _wrap;

    if (_buffsize >= 0)
    {
        int totalBytes = numVerts * (int)m_Size;
        if (doWrap)
        {
            if (totalBytes > _buffsize)
            {
                numVerts = _buffsize / (int)m_Size;
            }
            if (_offset + numVerts * (int)m_Size <= _buffsize)
            {
                doWrap = false;
            }
        }
        else
        {
            if (_offset + totalBytes > _buffsize)
            {
                numVerts = (_buffsize - _offset) / (int)m_Size;
            }
        }
    }

    if (doWrap)
    {
        if (numVerts > 0)
        {
            unsigned int vertOffset = (unsigned int)(_offset % _buffsize);
            unsigned int bufSize    = (unsigned int)_buffsize;

            for (int v = 0; v < numVerts; ++v)
            {
                for (int e = 0; e < m_Count; ++e)
                {
                    yyVertexType type = m_Format[e].m_Type;
                    int numElems = GetNumElementsInType(type);
                    int elemSize = GetElementSizeInType(type);
                    if (numElems > 0 && elemSize > 0)
                    {
                        unsigned int curOff = vertOffset + (unsigned int)m_Format[e].m_Offset;
                        for (int k = 0; k < numElems; ++k)
                        {
                            unsigned int rightOff = curOff + (unsigned int)(elemSize - 1);
                            for (int b = 0; b < (elemSize / 2); ++b)
                            {
                                unsigned int leftIdx  = (curOff + (unsigned int)b) % bufSize;
                                unsigned int rightIdx = (rightOff - (unsigned int)b) % bufSize;
                                unsigned char tmp     = _pBuffer[leftIdx];
                                _pBuffer[leftIdx]     = _pBuffer[rightIdx];
                                _pBuffer[rightIdx]    = tmp;
                            }
                            curOff += (unsigned int)elemSize;
                        }
                    }
                }
                vertOffset = (vertOffset + m_Size) % bufSize;
            }
        }
    }
    else
    {
        if (numVerts > 0)
        {
            unsigned char* pVert = _pBuffer + _offset;
            for (int v = 0; v < numVerts; ++v)
            {
                for (int e = 0; e < m_Count; ++e)
                {
                    yyVertexType type = m_Format[e].m_Type;
                    int numElems = GetNumElementsInType(type);
                    int elemSize = GetElementSizeInType(type);
                    if (numElems > 0 && elemSize > 0)
                    {
                        unsigned char* pElem = pVert + m_Format[e].m_Offset;
                        for (int k = 0; k < numElems; ++k)
                        {
                            for (int b = 0; b < (elemSize / 2); ++b)
                            {
                                unsigned char tmp       = pElem[b];
                                pElem[b]                = pElem[elemSize - 1 - b];
                                pElem[elemSize - 1 - b] = tmp;
                            }
                            pElem += elemSize;
                        }
                    }
                }
                pVert += m_Size;
            }
        }
    }
}
