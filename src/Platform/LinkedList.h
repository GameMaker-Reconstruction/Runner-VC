#ifndef __LINKEDLIST_H__
#define __LINKEDLIST_H__

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

// ============================================================================
// Intrusive doubly-linked list template (Platform/LinkedList.h:39, sizeof == 16)
// Element type T must expose GetNext(), SetNext(T*), GetPrev(), SetPrev(T*).
// ============================================================================
template <class T>
class LinkedList
{
public:
    T*          m_pFirst;
    T*          m_pLast;
    int         m_Count;
    eDeleteType m_DeleteType;

    void Init()
    {
        m_pFirst = NULL;
        m_pLast = NULL;
        m_Count = 0;
        m_DeleteType = eDelete_delete;
    }

    LinkedList()
    {
        Init();
    }

    ~LinkedList()
    {
        Clear(m_DeleteType);
    }

    int GetCount()
    {
        return m_Count;
    }

    T* GetFirst()
    {
        return m_pFirst;
    }

    T* GetLast()
    {
        return m_pLast;
    }

    void SetDeleteType(eDeleteType _delType)
    {
        m_DeleteType = _delType;
    }

    void Clear(eDeleteType _delete = eDelete_delete)
    {
        if (_delete != eDelete_none)
        {
            T* pNode = m_pFirst;
            while (pNode != NULL)
            {
                T* pNextNode = pNode->GetNext();
                switch (_delete)
                {
                case eDelete_delete:
                    delete pNode;
                    break;
                case eDelete_free:
                    MemoryManager::Free(pNode);
                    break;
                case eDelete_placementdelete:
                    pNode->~T();
                    MemoryManager::Free(pNode);
                    break;
                default:
                    break;
                }
                pNode = pNextNode;
            }
        }
        m_pFirst = NULL;
        m_pLast = NULL;
        m_Count = 0;
    }

    void AddLast(T* _pNewNode)
    {
        if (m_pLast != NULL)
        {
            m_pLast->SetNext(_pNewNode);
            _pNewNode->SetPrev(m_pLast);
            m_pLast = _pNewNode;
        }
        else
        {
            m_pFirst = _pNewNode;
            m_pLast = _pNewNode;
            _pNewNode->SetPrev(NULL);
        }
        _pNewNode->SetNext(NULL);
        m_Count++;
    }

    void InsertAfter(T* _pAfter, T* _pNewNode)
    {
        if (_pAfter != NULL)
        {
            _pNewNode->SetPrev(_pAfter);
            _pNewNode->SetNext(_pAfter->GetNext());
            if (_pAfter->GetNext() != NULL)
            {
                _pAfter->GetNext()->SetPrev(_pNewNode);
            }
            else
            {
                m_pLast = _pNewNode;
            }
            _pAfter->SetNext(_pNewNode);
            m_Count++;
        }
        else
        {
            AddFirst(_pNewNode);
        }
    }

    void AddFirst(T* _pNewNode)
    {
        if (m_pFirst != NULL)
        {
            m_pFirst->SetPrev(_pNewNode);
            _pNewNode->SetNext(m_pFirst);
            m_pFirst = _pNewNode;
        }
        else
        {
            m_pFirst = _pNewNode;
            m_pLast = _pNewNode;
            _pNewNode->SetNext(NULL);
        }
        _pNewNode->SetPrev(NULL);
        m_Count++;
    }

    bool Delete(T* _pNode, eDeleteType _delete = eDelete_delete)
    {
        if (_pNode == NULL)
        {
            return false;
        }

        T* pPrev = _pNode->GetPrev();
        T* pNext = _pNode->GetNext();

        if (pPrev != NULL)
        {
            pPrev->SetNext(pNext);
        }
        else
        {
            m_pFirst = pNext;
        }

        if (pNext != NULL)
        {
            pNext->SetPrev(pPrev);
        }
        else
        {
            m_pLast = pPrev;
        }

        switch (_delete)
        {
        case eDelete_delete:
            delete _pNode;
            break;
        case eDelete_free:
            MemoryManager::Free(_pNode);
            break;
        case eDelete_placementdelete:
            _pNode->~T();
            MemoryManager::Free(_pNode);
            break;
        default:
            break;
        }

        m_Count--;
        return true;
    }

    bool Remove(T* _pNode)
    {
        return Delete(_pNode, eDelete_none);
    }

    void Merge(LinkedList<T>* _pList)
    {
        if (_pList != NULL && _pList->m_pFirst != NULL)
        {
            if (m_pLast != NULL)
            {
                m_pLast->SetNext(_pList->m_pFirst);
                _pList->m_pFirst->SetPrev(m_pLast);
            }
            else
            {
                // Note: original binary set m_pLast = _pList->m_pFirst before SetPrev(m_pLast),
                // which would create a prev self-link on empty destination; NULL keeps reverse iteration valid.
                m_pFirst = _pList->m_pFirst;
                _pList->m_pFirst->SetPrev(NULL);
            }
            m_pLast = _pList->m_pLast;
            m_Count += _pList->m_Count;

            _pList->m_pFirst = NULL;
            _pList->m_pLast = NULL;
            _pList->m_Count = 0;
        }
    }

    // ------------------------------------------------------------------------
    // Forward iterator (Platform/LinkedList.h:352, sizeof == 4)
    // ------------------------------------------------------------------------
    class iterator
    {
    public:
        T* m_pCurrent;

        iterator(T* _pFirst)
        {
            m_pCurrent = _pFirst;
        }

        iterator()
        {
            m_pCurrent = NULL;
        }

        T* Next()
        {
            if (m_pCurrent != NULL)
            {
                m_pCurrent = m_pCurrent->GetNext();
            }
            return m_pCurrent;
        }

        T* operator*()
        {
            return m_pCurrent;
        }
    };

    // ------------------------------------------------------------------------
    // Reverse iterator (Platform/LinkedList.h:416, sizeof == 4)
    // ------------------------------------------------------------------------
    class reverse_iterator
    {
    public:
        T* m_pCurrent;

        reverse_iterator(T* _pLast)
        {
            m_pCurrent = _pLast;
        }

        reverse_iterator()
        {
            m_pCurrent = NULL;
        }

        T* Prev()
        {
            if (m_pCurrent != NULL)
            {
                m_pCurrent = m_pCurrent->GetPrev();
            }
            return m_pCurrent;
        }

        T* operator*()
        {
            return m_pCurrent;
        }
    };

    iterator GetIterator()
    {
        iterator Iter(m_pFirst);
        return Iter;
    }

    reverse_iterator GetReverseIterator()
    {
        reverse_iterator Iter(m_pLast);
        return Iter;
    }
};

YY_LAYOUT_ASSERT(sizeof(LinkedList<int>) == 16, "LinkedList size mismatch");
YY_LAYOUT_ASSERT(sizeof(LinkedList<int>::iterator) == 4, "LinkedList::iterator size mismatch");
YY_LAYOUT_ASSERT(sizeof(LinkedList<int>::reverse_iterator) == 4, "LinkedList::reverse_iterator size mismatch");

#endif // __LINKEDLIST_H__
