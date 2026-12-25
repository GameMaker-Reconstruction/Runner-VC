#ifndef __VMBUFFER_H__
#define __VMBUFFER_H__

// ============================================================================
// Files/Code/VMBuffer.h
// Defines VMBuffer (read-only bytecode buffer with pre-converted handler
// dispatch table and jump offset table) and VMWriteBuffer (growable bytecode
// emission buffer used during compilation / debug evaluation).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

// Exported by Files/Room/Room_Class.cpp to test whether a pointer resides inside
// the memory-mapped WAD data file.
bool MemoryInWad(void* _pAddress);

// ============================================================================
// VMBuffer (Files/Code/VMBuffer.h:9, sizeof == 28 / 0x1c)
// ============================================================================

class VMBuffer
{
public:
    /* +0x0004 */ int          m_size;
    /* +0x0008 */ int          m_numLocalVarsUsed;
    /* +0x000c */ int          m_numArguments;
    /* +0x0010 */ const uint8* m_pBuffer;
    /* +0x0014 */ void**       m_pConvertedBuffer;
    /* +0x0018 */ int*         m_pJumpBuffer;

    VMBuffer()
        : m_size(0)
        , m_numLocalVarsUsed(0)
        , m_numArguments(0)
        , m_pBuffer(NULL)
        , m_pConvertedBuffer(NULL)
        , m_pJumpBuffer(NULL)
    {
    }

    virtual ~VMBuffer()
    {
        if (m_pConvertedBuffer != NULL)
        {
            MemoryManager::Free(m_pConvertedBuffer);
            m_pConvertedBuffer = NULL;
        }
        if (m_pJumpBuffer != NULL)
        {
            MemoryManager::Free(m_pJumpBuffer);
            m_pJumpBuffer = NULL;
        }
        if (m_pBuffer != NULL && !MemoryInWad((void*)m_pBuffer))
        {
            delete[] m_pBuffer;
            m_pBuffer = NULL;
        }
    }

    int          getTotalSize() const { return m_size; }
    const uint8* getBuffer() const    { return m_pBuffer; }
    void         convertBuffer();
    void**       getConvertedBuffer() { return m_pConvertedBuffer; }
    int*         getJumpBuffer()      { return m_pJumpBuffer; }
};

YY_LAYOUT_ASSERT(sizeof(VMBuffer) == 28, "VMBuffer size mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBuffer, m_size) == 0x04, "VMBuffer::m_size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBuffer, m_numLocalVarsUsed) == 0x08, "VMBuffer::m_numLocalVarsUsed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBuffer, m_numArguments) == 0x0c, "VMBuffer::m_numArguments offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBuffer, m_pBuffer) == 0x10, "VMBuffer::m_pBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBuffer, m_pConvertedBuffer) == 0x14, "VMBuffer::m_pConvertedBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(VMBuffer, m_pJumpBuffer) == 0x18, "VMBuffer::m_pJumpBuffer offset mismatch");

// ============================================================================
// VMWriteBuffer (Files/Code/VMBuffer.h:48, sizeof == 32 / 0x20)
// ============================================================================

class VMWriteBuffer : public VMBuffer
{
protected:
    /* +0x001c */ uint8* m_pCurrent;

    void Reserve(int _size);

public:
    VMWriteBuffer(int _initialSize);

    void   Add(int _num, ...);
    void   AddVal(double _db);
    void   AddVal(float _ft);
    void   AddVal(int32 _i);
    void   AddVal(int64 _l);
    void   AddVal(bool _b);

    void   Finish()           { m_size = (int)(m_pCurrent - m_pBuffer); }

    int    getSize() const     { return (int)(m_pCurrent - m_pBuffer); }
    int    getFreeSize() const { return m_size - (int)(m_pCurrent - m_pBuffer); }
    uint8* getCurrent() const  { return m_pCurrent; }

    virtual ~VMWriteBuffer() {}

private:
    friend struct _VMWriteBufferLayoutCheck;
};

struct _VMWriteBufferLayoutCheck
{
    YY_LAYOUT_ASSERT(sizeof(VMWriteBuffer) == 32, "VMWriteBuffer size mismatch");
    YY_LAYOUT_ASSERT(offsetof(VMWriteBuffer, m_pCurrent) == 0x1c, "VMWriteBuffer::m_pCurrent offset mismatch");
};

#endif // __VMBUFFER_H__
