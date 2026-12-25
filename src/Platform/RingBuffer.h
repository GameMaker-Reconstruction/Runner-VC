#ifndef __RINGBUFFER_H__
#define __RINGBUFFER_H__

#include <stddef.h>
#include "Platform/common.h"

class Mutex;

// ============================================================================
// Thread-safe circular byte buffer (Platform/RingBuffer.h:9, sizeof == 20)
// ============================================================================
class YYRingBuffer
{
public:
    Mutex* m_pMutex;
    uint8* m_pData;

    size_t m_bufferSize;
    int32  m_readOffset;
    int32  m_writeOffset;

    YYRingBuffer(size_t length);
    ~YYRingBuffer();

    size_t LengthUsed();
    size_t LengthFree();

    int Write(void* data, size_t len);
    int Read(void* data, size_t len);
};

YY_LAYOUT_ASSERT(sizeof(YYRingBuffer) == 20, "YYRingBuffer size mismatch");

#endif // __RINGBUFFER_H__
