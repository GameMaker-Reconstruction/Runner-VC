#ifndef __CARRAY_CLASS_H__
#define __CARRAY_CLASS_H__

// ============================================================================
// Files/Platform/cARRAY_CLASS.h
// Dynamic array of heap-allocated object pointers (owning via delete) and
// cARRAY_OF_POINTERS sparse-slot pointer table.
// ============================================================================

#include <stddef.h>
#include <new>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

// ============================================================================
// cARRAY_CLASS<T>  (sizeof == 8 on i386; T is a pointer type, e.g. CRoom*)
// ============================================================================
template <class T>
class cARRAY_CLASS
{
public:
    int Length;
    T*  Array;

    cARRAY_CLASS()
    {
        Init();
    }

    ~cARRAY_CLASS()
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

    void setLength(int NewLength)
    {
        if (Length != NewLength)
        {
            if (NewLength == 0)
            {
                if (Array != NULL)
                {
                    for (int i = 0; i < Length; ++i)
                    {
                        if (*(unsigned int*)Array != 0xfeeefeeeu)
                        {
                            if (Array[i] != NULL)
                            {
                                if (*(unsigned int*)Array[i] != 0xfeeefeeeu)
                                {
                                    delete Array[i];
                                }
                                Array[i] = NULL;
                            }
                        }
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

    void InsertAtEnd(T Value, int _pos)
    {
        if (_pos >= Length)
        {
            setLength(_pos + 1);
        }
        Array[_pos] = Value;
    }

    void Remove(int _Index)
    {
        if ((_Index < Length) && (_Index >= 0))
        {
            if (Array != NULL)
            {
                if (Array[_Index] != NULL)
                {
                    operator delete((void*)Array[_Index]);
                    Array[_Index] = NULL;
                }
                int i;
                for (i = _Index; i < Length - 2; ++i)
                {
                    Array[i] = Array[i + 1];
                }
                Array[i] = NULL;
            }
        }
    }
};

// ============================================================================
// cARRAY_OF_POINTERS  (sizeof == 16 on i386)
// Dynamic pointer slot array with free-slot reuse and reserve-size growth.
// ============================================================================
class cARRAY_OF_POINTERS
{
public:
    int    Length;
    int    m_slotsUsed;
    int    m_reserveSize;
    void** Array;

    cARRAY_OF_POINTERS(int reserve_size = 0)
    {
        m_slotsUsed   = 0;
        m_reserveSize = reserve_size;
        Length        = 0;
        Array         = NULL;
        if (reserve_size > 0)
        {
            setLength(reserve_size);
        }
    }

    ~cARRAY_OF_POINTERS()
    {
        if (Length != 0)
        {
            setLength(0);
        }
    }

    int Count()
    {
        return m_slotsUsed;
    }

    void Set(int i, void* Value)
    {
        Array[i] = Value;
        if (i >= m_slotsUsed)
        {
            m_slotsUsed = i + 1;
        }
    }

    void* Get(int i)
    {
        if (i < Length)
        {
            return Array[i];
        }
        return NULL;
    }

    void setLength(int NewLength)
    {
        if (Length != NewLength)
        {
            if (NewLength == 0)
            {
                if (Array != NULL)
                {
                    MemoryManager::Free(Array);
                    Array       = NULL;
                    m_slotsUsed = 0;
                    Length      = 0;
                    return;
                }
            }

            if ((NewLength * sizeof(void*)) == 0)
            {
                MemoryManager::Free(Array);
                Array       = NULL;
                m_slotsUsed = 0;
            }
            else
            {
                Array = (void**)MemoryManager::ReAlloc(Array, NewLength * sizeof(void*), __FILE__, __LINE__, false);
            }

            Length = NewLength;
        }
    }

    int GetLength()
    {
        return Length;
    }

    int AddPointer(void* ptr)
    {
        for (int i = 0; i < m_slotsUsed; ++i)
        {
            if (Get(i) == NULL)
            {
                Set(i, ptr);
                return i;
            }
        }

        if (m_slotsUsed == Length)
        {
            if (m_reserveSize != 0)
            {
                setLength(m_slotsUsed + m_reserveSize);
            }
        }

        int slot = m_slotsUsed;
        Set(slot, ptr);
        return slot;
    }
};

YY_LAYOUT_ASSERT(sizeof(cARRAY_CLASS<void*>) == 8,  "cARRAY_CLASS<void*> size mismatch");
YY_LAYOUT_ASSERT(sizeof(cARRAY_OF_POINTERS)  == 16, "cARRAY_OF_POINTERS size mismatch");

#endif // __CARRAY_CLASS_H__
