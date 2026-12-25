// ============================================================================
// Platform/SMemoryArray.cpp
// ============================================================================

#include <stdlib.h>
#include "Platform/SMemoryArray.h"
#include "Platform/MemoryManager.h"

// ----------------------------------------------------------------------------
// SMemoryArray::Init
// Allocates a contiguous slab of _BlockCount blocks of _BlockSize bytes
// followed by a _BlockCount-entry short index free stack.
// ----------------------------------------------------------------------------
bool SMemoryArray::Init(int _BlockSize, int _BlockCount, int _size)
{
    (void)_size;

    m_pNext = NULL;
    m_BlockSize = _BlockSize;
    m_BlockCount = _BlockCount;

    int dataBytes = _BlockCount * _BlockSize;
    int stackBytes = _BlockCount * (int)sizeof(short);
    m_pBase = (char*)malloc(dataBytes + stackBytes);
    if (m_pBase == NULL)
    {
        return false;
    }

    m_pTop = m_pBase + dataBytes;
    m_pStack = (short*)m_pTop;

    MemoryManager::m_Total += dataBytes + stackBytes;
    MemoryManager::m_InUse += stackBytes;

    m_SP = _BlockCount - 1;
    for (int i = 0; i < _BlockCount; ++i)
    {
        m_pStack[i] = (short)i;
    }

    return true;
}

// ----------------------------------------------------------------------------
// SMemoryArray::Quit
// Releases the slab backing buffer and updates MemoryManager accounting.
// ----------------------------------------------------------------------------
void SMemoryArray::Quit()
{
    free(m_pBase);
    MemoryManager::m_Total -= m_BlockSize * m_BlockCount;
    MemoryManager::m_Total -= (size_t)m_BlockCount * sizeof(short);
    MemoryManager::m_InUse -= (size_t)m_BlockCount * sizeof(short);
}

// ----------------------------------------------------------------------------
// SMemoryArray::Alloc
// Pops one fixed-size block from the free-index stack, or returns NULL if empty.
// ----------------------------------------------------------------------------
void* SMemoryArray::Alloc(int _size)
{
    (void)_size;

    if (m_SP >= 0)
    {
        int index = m_pStack[m_SP--];
        return m_pBase + (m_BlockSize * index);
    }
    return NULL;
}

// ----------------------------------------------------------------------------
// SMemoryArray::Free
// Returns _pAddr to this slab's free-index stack if it lies within [m_pBase, m_pTop].
// ----------------------------------------------------------------------------
bool SMemoryArray::Free(void* _pAddr)
{
    char* pAddr = (char*)_pAddr;
    if (pAddr >= m_pBase && pAddr <= m_pTop)
    {
        int index = (int)((pAddr - m_pBase) / m_BlockSize);
        m_pStack[++m_SP] = (short)index;
        return true;
    }
    return false;
}
