// ============================================================================
// Files/Buffer/Buffer_Fast.cpp
// Byte-only (eBuffer_U8) fast buffer overrides without alignment overhead.
// ============================================================================

#include "Files/Buffer/Buffer_Fast.h"

int Buffer_Fast::Write(eBuffer_Type _type, RValue* _pIn)
{
    if (_type != eBuffer_U8)
    {
        return eBuffer_InvalidType;
    }

    if (m_BufferIndex >= m_Size)
    {
        return eBuffer_OutOfSpace;
    }

    unsigned char val = (unsigned char)YYGetInt32(_pIn, 0);
    m_pMemory[m_BufferIndex++] = val;
    return 0;
}

int Buffer_Fast::Read(eBuffer_Type _type, RValue* _pOut)
{
    _pOut->kind = VALUE_REAL;
    _pOut->v64  = 0;

    if (_type != eBuffer_U8)
    {
        return eBuffer_InvalidType;
    }

    if (m_BufferIndex >= m_Size)
    {
        return eBuffer_OutOfSpace;
    }

    _pOut->val = (double)m_pMemory[m_BufferIndex++];
    return 0;
}

void Buffer_Fast::Peek(int _offset, eBuffer_Type _type, RValue* _pOut)
{
    _pOut->kind = VALUE_REAL;
    _pOut->v64  = 0;

    if ((_type == eBuffer_U8) && (_offset >= 0) && (_offset < m_Size))
    {
        _pOut->val = (double)m_pMemory[_offset];
    }
}

void Buffer_Fast::Poke(int _offset, eBuffer_Type _type, RValue* _pIn)
{
    if ((_type == eBuffer_U8) && (_offset >= 0) && (_offset < m_Size))
    {
        m_pMemory[_offset] = (unsigned char)YYGetInt32(_pIn, 0);
    }
}
