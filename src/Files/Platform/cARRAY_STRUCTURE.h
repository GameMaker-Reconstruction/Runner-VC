#ifndef __CARRAY_STRUCTURE_H__
#define __CARRAY_STRUCTURE_H__

// ============================================================================
// Files/Platform/cARRAY_STRUCTURE.h
// Dynamic array of value-type structs/primitives backed by MemoryManager.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

template <class T>
class cARRAY_STRUCTURE
{
public:
    int Length;
    T*  Array;

    cARRAY_STRUCTURE()
    {
        Init();
    }

    ~cARRAY_STRUCTURE()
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
        (void)Index;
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

    T* Get(int i)
    {
        return &Array[i];
    }

    void Set(int i, T* Value)
    {
        Array[i] = *Value;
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
        for (int i = Index; i < Length - 2; ++i)
        {
            Array[i] = Array[i + 1];
        }
        setLength(Length--);
    }

    void InsertAtEnd(T Value, int _pos)
    {
        if (_pos >= Length)
        {
            setLength(_pos + 1);
        }
        Array[_pos] = Value;
    }
};

YY_LAYOUT_ASSERT(sizeof(cARRAY_STRUCTURE<int>) == 8, "cARRAY_STRUCTURE<int> size mismatch");

#endif // __CARRAY_STRUCTURE_H__
