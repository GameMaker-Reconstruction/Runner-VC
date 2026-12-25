// ============================================================================
// Platform/RingBuffer.cpp
// ============================================================================

#include <string.h>
#include "Platform/RingBuffer.h"
#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"

// ----------------------------------------------------------------------------
// YYRingBuffer::YYRingBuffer
// ----------------------------------------------------------------------------
YYRingBuffer::YYRingBuffer(size_t length)
{
    m_pData = (uint8*)MemoryManager::Alloc(length, __FILE__, __LINE__, true);
    m_bufferSize = length;
    m_writeOffset = 0;
    m_readOffset = 0;
    m_pMutex = new Mutex("YYRingBufferMutex");
}

// ----------------------------------------------------------------------------
// YYRingBuffer::~YYRingBuffer
// ----------------------------------------------------------------------------
YYRingBuffer::~YYRingBuffer()
{
    if (m_pData != NULL)
    {
        MemoryManager::Free(m_pData);
        m_pData = NULL;
    }
    if (m_pMutex != NULL)
    {
        delete m_pMutex;
        m_pMutex = NULL;
    }
}

// ----------------------------------------------------------------------------
// YYRingBuffer::LengthUsed
// ----------------------------------------------------------------------------
size_t YYRingBuffer::LengthUsed()
{
    m_pMutex->Lock();
    size_t len = (m_bufferSize + m_writeOffset - m_readOffset) % m_bufferSize;
    m_pMutex->Unlock();
    return len;
}

// ----------------------------------------------------------------------------
// YYRingBuffer::LengthFree
// ----------------------------------------------------------------------------
size_t YYRingBuffer::LengthFree()
{
    m_pMutex->Lock();
    size_t len = (m_bufferSize + m_readOffset - 1 - m_writeOffset) % m_bufferSize;
    m_pMutex->Unlock();
    return len;
}

// ----------------------------------------------------------------------------
// YYRingBuffer::Write
// ----------------------------------------------------------------------------
int YYRingBuffer::Write(void* data, size_t len)
{
    size_t freeSpace = LengthFree();

    m_pMutex->Lock();
    size_t toWrite = (freeSpace < len) ? freeSpace : len;
    if (toWrite != 0)
    {
        size_t tailSpace = m_bufferSize - m_writeOffset;
        uint8* dest = &m_pData[m_writeOffset];
        const uint8* src = (const uint8*)data;
        if (toWrite <= tailSpace)
        {
            memcpy(dest, src, toWrite);
        }
        else
        {
            memcpy(dest, src, tailSpace);
            memcpy(m_pData, src + tailSpace, toWrite - tailSpace);
        }
        m_writeOffset = (int32)((m_writeOffset + toWrite) % m_bufferSize);
    }
    m_pMutex->Unlock();

    return (int)toWrite;
}

// ----------------------------------------------------------------------------
// YYRingBuffer::Read
// ----------------------------------------------------------------------------
int YYRingBuffer::Read(void* data, size_t len)
{
    size_t usedSpace = LengthUsed();

    m_pMutex->Lock();
    size_t toRead = (usedSpace < len) ? usedSpace : len;
    size_t tailData = m_bufferSize - m_readOffset;
    const uint8* src = &m_pData[m_readOffset];
    uint8* dest = (uint8*)data;
    if (toRead <= tailData)
    {
        memcpy(dest, src, toRead);
    }
    else
    {
        memcpy(dest, src, tailData);
        memcpy(dest + tailData, m_pData, toRead - tailData);
    }
    m_readOffset = (int32)((m_readOffset + toRead) % m_bufferSize);
    m_pMutex->Unlock();

    return (int)toRead;
}
