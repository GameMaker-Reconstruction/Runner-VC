#ifndef __BUFFER_NETWORK_H__
#define __BUFFER_NETWORK_H__

#include "Files/Buffer/IBuffer.h"

// ============================================================================
// Network byte-order (big-endian) buffer implementation
// ============================================================================

class Buffer_Network : public IBuffer
{
public:
    Buffer_Network()
        : IBuffer()
    {
    }

    Buffer_Network(int _size, eBuffer_Format _type, int _alignment)
        : IBuffer(_size, _type, _alignment)
    {
    }

    virtual ~Buffer_Network()
    {
    }

    virtual int  Write(eBuffer_Type _type, RValue* _pIn);
    virtual int  Read(eBuffer_Type _type, RValue* _pOut);
    virtual void Peek(int _offset, eBuffer_Type _type, RValue* _pOut);
    virtual void Poke(int _offset, eBuffer_Type _type, RValue* _pIn);
};

YY_LAYOUT_ASSERT(sizeof(Buffer_Network) == 64, "Buffer_Network size mismatch");

#endif // __BUFFER_NETWORK_H__
