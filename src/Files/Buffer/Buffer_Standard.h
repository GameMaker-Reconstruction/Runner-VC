#ifndef __BUFFER_STANDARD_H__
#define __BUFFER_STANDARD_H__

#include "Files/Buffer/IBuffer.h"

// ============================================================================
// Standard buffer implementation inheriting all IBuffer operations
// ============================================================================

class Buffer_Standard : public IBuffer
{
public:
    Buffer_Standard()
        : IBuffer()
    {
    }

    Buffer_Standard(int _size, eBuffer_Format _type, int _alignment)
        : IBuffer(_size, _type, _alignment)
    {
    }

    Buffer_Standard(void* _pData, int _size, eBuffer_Format _type, int _alignment, bool _freemem = true)
        : IBuffer(_pData, _size, _type, _alignment, _freemem)
    {
    }

    virtual ~Buffer_Standard()
    {
    }
};

YY_LAYOUT_ASSERT(sizeof(Buffer_Standard) == 64, "Buffer_Standard size mismatch");

#endif // __BUFFER_STANDARD_H__
