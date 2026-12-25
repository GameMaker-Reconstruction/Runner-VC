#ifndef __LIST_H__
#define __LIST_H__

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

// ============================================================================
// Growable contiguous array list template (Platform/List.h:30, sizeof == 12)
// ============================================================================
template <class T>
class List
{
public:
    T*  m_pArray;
    int m_Total;
    int Count;

    void Init(int _size)
    {
        m_pArray = (T*)MemoryManager::Alloc(sizeof(T) * _size, __FILE__, __LINE__, true);
        m_Total = _size;
        Count = 0;
    }

    List()
    {
        Init(32);
    }

    List(int _size)
    {
        Init(_size);
    }

    ~List()
    {
        MemoryManager::Free(m_pArray);
        m_pArray = NULL;
        m_Total = 0;
        Count = 0;
    }

    T operator[](int _index)
    {
        return m_pArray[_index];
    }

    int AddDupCheck(T _pValue)
    {
        if (Count == m_Total)
        {
            m_Total *= 2;
            m_pArray = (T*)MemoryManager::ReAlloc(m_pArray, sizeof(T) * m_Total, __FILE__, __LINE__, false);
        }

        T* pA = m_pArray;
        for (int i = 0; i < Count; ++i)
        {
            if (pA[i] == _pValue)
            {
                return i;
            }
        }

        m_pArray[Count] = _pValue;
        return Count++;
    }

    int Add(T _pValue)
    {
        if (Count == m_Total)
        {
            m_Total *= 2;
            m_pArray = (T*)MemoryManager::ReAlloc(m_pArray, sizeof(T) * m_Total, __FILE__, __LINE__, false);
        }

        m_pArray[Count] = _pValue;
        return Count++;
    }

    void Clear()
    {
        Count = 0;
    }

    void Delete(T _pValue)
    {
        int index = 0;
        bool bDeleted = false;
        for (int i = 0; i < Count; ++i)
        {
            m_pArray[index] = m_pArray[i];
            if (m_pArray[i] == _pValue)
            {
                bDeleted = true;
            }
            else
            {
                index++;
            }
        }
        if (bDeleted)
        {
            Count--;
        }
    }

    void Delete(int _index)
    {
        if (_index >= 0 && _index < Count)
        {
            for (int i = _index; i < Count - 1; ++i)
            {
                m_pArray[i] = m_pArray[i + 1];
            }
            Count--;
        }
    }
};

YY_LAYOUT_ASSERT(sizeof(List<void*>) == 12, "List size mismatch");

#endif // __LIST_H__
