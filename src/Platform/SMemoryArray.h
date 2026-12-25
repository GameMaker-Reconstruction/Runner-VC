#ifndef __SMEMORYARRAY_H__
#define __SMEMORYARRAY_H__

#include "Platform/common.h"

// ============================================================================
// Fixed-size slab block allocator node (Platform/SMemoryArray.h:26, sizeof == 32)
// Intrusive doubly-linked via GetNext/GetPrev/SetNext/SetPrev for LinkedList.
// ============================================================================
struct SMemoryArray
{
    SMemoryArray* m_pNext;
    SMemoryArray* m_pPrev;
    char*         m_pBase;
    char*         m_pTop;
    short*        m_pStack;
    int           m_SP;
    int           m_BlockSize;
    int           m_BlockCount;

    SMemoryArray* GetNext() { return m_pNext; }
    SMemoryArray* GetPrev() { return m_pPrev; }
    void SetNext(SMemoryArray* _pNext) { m_pNext = _pNext; }
    void SetPrev(SMemoryArray* _pPrev) { m_pPrev = _pPrev; }

    bool  Init(int _BlockSize, int _BlockCount, int _size = 0);
    void  Quit();

    void* Alloc(int _size = 0);
    bool  Free(void* _pAddr);
};

YY_LAYOUT_ASSERT(sizeof(SMemoryArray) == 32, "SMemoryArray size mismatch");

#endif // __SMEMORYARRAY_H__
