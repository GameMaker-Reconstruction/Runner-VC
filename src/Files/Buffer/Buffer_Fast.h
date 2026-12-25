#ifndef __BUFFER_FAST_H__
#define __BUFFER_FAST_H__

#include "Files/Buffer/IBuffer.h"

// ============================================================================
// Fast byte-only buffer implementation (no alignment, U8-only access)
// ============================================================================

class Buffer_Fast : public IBuffer
{
public:
    Buffer_Fast()
        : IBuffer()
    {
    }

    Buffer_Fast(int _size, eBuffer_Format _type, int _alignment)
        : IBuffer(_size, _type, _alignment)
    {
    }

    virtual ~Buffer_Fast()
    {
    }

    virtual int  Write(eBuffer_Type _type, RValue* _pIn);
    virtual int  Read(eBuffer_Type _type, RValue* _pOut);
    virtual void Peek(int _offset, eBuffer_Type _type, RValue* _pOut);
    virtual void Poke(int _offset, eBuffer_Type _type, RValue* _pIn);
};

YY_LAYOUT_ASSERT(sizeof(Buffer_Fast) == 64, "Buffer_Fast size mismatch");

#endif // __BUFFER_FAST_H__
