// ============================================================================
// Files/Code/VMBuffer.cpp
// ============================================================================

#include <stdarg.h>
#include <stdint.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Support/yoyo_unordered_hash.h"
#include "Files/Code/VMBuffer.h"
#include "Files/Code/VM.h"

// ----------------------------------------------------------------------------
// Hash specialization for raw bytecode buffer pointers (VMBuffer.cpp:80)
// ----------------------------------------------------------------------------

template <>
unsigned int CHashMapCalculateHash<uint8*>(uint8* _k)
{
    return (unsigned int)(uintptr_t)(_k + 1);
}

// ----------------------------------------------------------------------------
// Cached converted-buffer lookup table (VMBuffer.cpp:88)
// ----------------------------------------------------------------------------

static CHashMap<uint8*, void**, 3> s_vmBufferMap;

// ----------------------------------------------------------------------------
// VMWriteBuffer constructor & buffer management (VMBuffer.h:53-62)
// ----------------------------------------------------------------------------

VMWriteBuffer::VMWriteBuffer(int _initialSize)
    : VMBuffer()
{
    uint8* pBuf = new uint8[_initialSize];
    m_pBuffer  = pBuf;
    m_pCurrent = pBuf;
    m_size     = _initialSize;
}

void VMWriteBuffer::Reserve(int _size)
{
    while (getFreeSize() < _size)
    {
        size_t used    = (size_t)(m_pCurrent - m_pBuffer);
        int    newSize = m_size * 2;
        uint8* pNew    = new uint8[newSize];
        memcpy(pNew, m_pBuffer, used);
        m_pBuffer  = pNew;
        m_pCurrent = pNew + used;
        m_size     = newSize;
    }
}

void VMWriteBuffer::Add(int _num, ...)
{
    Reserve(_num * 4);

    va_list args;
    va_start(args, _num);
    for (int i = 0; i < _num; ++i)
    {
        *(uint32*)m_pCurrent = va_arg(args, uint32);
        m_pCurrent += 4;
    }
    va_end(args);
}

void VMWriteBuffer::AddVal(double _db)
{
    Add(2, _db);
}

void VMWriteBuffer::AddVal(float _ft)
{
    // Preserves the exact original GMS 1.4.9999 variadic float call (which
    // undergoes default argument promotion to double on i386).
    Add(1, _ft);
}

void VMWriteBuffer::AddVal(int32 _i)
{
    Add(1, _i);
}

void VMWriteBuffer::AddVal(int64 _l)
{
    Add(2, _l);
}

void VMWriteBuffer::AddVal(bool _b)
{
    Add(1, (int)_b);
}

// ----------------------------------------------------------------------------
// VMBuffer::convertBuffer (VMBuffer.h:43)
// Builds the direct-threaded instruction handler array (m_pConvertedBuffer)
// and bytecode-offset-to-instruction-index jump table (m_pJumpBuffer).
// ----------------------------------------------------------------------------

void VMBuffer::convertBuffer()
{
    if (m_pConvertedBuffer != NULL)
    {
        return;
    }

    void*** ppExisting = s_vmBufferMap.Find((uint8*)m_pBuffer);
    if (ppExisting != NULL)
    {
        m_pConvertedBuffer = *ppExisting;
        return;
    }

    int    size      = m_size;
    size_t numEntries = 1;
    int    offs       = 0;
    while (offs < size)
    {
        uint32 d   = *(const uint32*)(m_pBuffer + offs);
        int    len = 4;
        if ((d & ((uint32)kParam << 24)) != 0)
        {
            len += g_paramSize[(d >> 16) & 0xF];
        }
        offs += len;
        ++numEntries;
    }

    m_pConvertedBuffer = (void**)MemoryManager::Alloc(numEntries * sizeof(void*), __FILE__, __LINE__, true);
    m_pJumpBuffer      = (int*)MemoryManager::Alloc(((size / 4) + 1) * sizeof(int), __FILE__, __LINE__, true);

    offs      = 0;
    int index = 0;
    while (offs < size)
    {
        uint32 d   = *(const uint32*)(m_pBuffer + offs);
        int    len = 4;
        if ((d & ((uint32)kParam << 24)) != 0)
        {
            len += g_paramSize[(d >> 16) & 0xF];
        }

        m_pJumpBuffer[offs / 4] = index;

        int baseOp = (d >> 24) & 0x1F;
        switch (baseOp)
        {
        case eVMB_Pop:
            if (((d & 0xFFFFFF) == 0x55FFF9) && ((d & ((uint32)kParam << 24)) != 0))
            {
                m_pConvertedBuffer[index] = (void*)DoPopLocalVariable;
            }
            else
            {
                m_pConvertedBuffer[index] = (void*)g_instructions[eVMB_Pop];
            }
            break;

        case eVMB_Conv:
            if ((d & 0xFF0F00) == 0x520000)
            {
                m_pConvertedBuffer[index] = (void*)DoConvIntToVariable;
            }
            else
            {
                m_pConvertedBuffer[index] = (void*)g_instructions[eVMB_Conv];
            }
            break;

        case eVMB_Call:
            if (((d >> 16) & 0xF) == eVMT_Int)
            {
                int funcId = *(const int*)(m_pBuffer + offs + 4);
                if ((funcId >= 100000) && (funcId <= 500000) && (funcId != 499999))
                {
                    m_pConvertedBuffer[index] = (void*)DoCallGML;
                }
                else if (funcId < 100000)
                {
                    m_pConvertedBuffer[index] = (void*)DoCallLibrary;
                }
                else
                {
                    m_pConvertedBuffer[index] = (void*)g_instructions[eVMB_Call];
                }
            }
            else
            {
                m_pConvertedBuffer[index] = (void*)g_instructions[eVMB_Call];
            }
            break;

        default:
            m_pConvertedBuffer[index] = (void*)g_instructions[baseOp];
            break;
        }

        offs += len;
        ++index;
    }
}
