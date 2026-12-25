#ifndef __CARRAY_CLASS_NO_DELETE_H__
#define __CARRAY_CLASS_NO_DELETE_H__

// ============================================================================
// Files/Platform/cARRAY_CLASS_NO_DELETE.h
// Dynamic array of non-owning object pointers (clears entries to NULL on
// FreeItem/Reset without deleting pointees).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

template <class T>
class cARRAY_CLASS_NO_DELETE
{
public:
    int Length;
    T*  Array;

    cARRAY_CLASS_NO_DELETE()
    {
        Init();
    }

    ~cARRAY_CLASS_NO_DELETE()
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
        Array[Index] = NULL;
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
        if (i < Length)
        {
            return Array[i];
        }
        return NULL;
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

YY_LAYOUT_ASSERT(sizeof(cARRAY_CLASS_NO_DELETE<void*>) == 8, "cARRAY_CLASS_NO_DELETE<void*> size mismatch");

#endif // __CARRAY_CLASS_NO_DELETE_H__
