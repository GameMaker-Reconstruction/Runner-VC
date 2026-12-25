#ifndef __CARRAY_MEMORY_H__
#define __CARRAY_MEMORY_H__

// ============================================================================
// Files/Platform/cARRAY_MEMORY.h
// Dynamic array of MemoryManager-allocated buffers/strings (checks
// MemoryManager::IsAllocated before calling MemoryManager::Free on each item).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

template <class T>
class cARRAY_MEMORY
{
public:
    int Length;
    T*  Array;

    cARRAY_MEMORY()
    {
        Init();
    }

    ~cARRAY_MEMORY()
    {
        setLength(0);
    }

    void Init()
    {
        Length = 0;
        Array  = NULL;
    }

    void Reset()
    {
        setLength(0);
    }

    int GetLength()
    {
        return Length;
    }

    void FreeItem(int Index)
    {
        if (MemoryManager::IsAllocated((const void*)Array[Index]))
        {
            MemoryManager::Free((const void*)Array[Index]);
        }
        Array[Index] = (T)0;
    }

    void setLength(int NewLength)
    {
        if (NewLength == 0)
        {
            if (Array != NULL)
            {
                for (int i = 0; i < Length; ++i)
                {
                    FreeItem(i);
                }
            }
        }

        if ((NewLength * sizeof(T)) == 0)
        {
            MemoryManager::Free(Array);
            Array = NULL;
        }
        else
        {
            Array = (T*)MemoryManager::ReAlloc(Array, NewLength * sizeof(T), __FILE__, __LINE__, false);
        }

        Length = NewLength;
    }

    T Get(int i)
    {
        return Array[i];
    }

    void Set(int i, T Value)
    {
        Array[i] = Value;
    }

    void Insert(int Index, T Value)
    {
        setLength(Length + 1);
        for (int i = Length - 1; i > Index; --i)
        {
            Array[i] = Array[i - 1];
        }
        Array[Index] = Value;
    }

    void Remove(int Index)
    {
        FreeItem(Index);
        for (int i = Index; i < Length - 2; ++i)
        {
            Array[i] = Array[i + 1];
        }
        setLength(Length--);
    }
};

YY_LAYOUT_ASSERT(sizeof(cARRAY_MEMORY<int>)         == 8, "cARRAY_MEMORY<int> size mismatch");
YY_LAYOUT_ASSERT(sizeof(cARRAY_MEMORY<const char*>) == 8, "cARRAY_MEMORY<const char*> size mismatch");

#endif // __CARRAY_MEMORY_H__
