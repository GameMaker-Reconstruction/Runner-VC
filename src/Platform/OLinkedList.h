#ifndef __OLINKEDLIST_H__
#define __OLINKEDLIST_H__

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

// ============================================================================
// Depth-ordered intrusive doubly-linked list template
// (Platform/OLinkedList.h:39, sizeof == 12)
// Used for CRoom::m_Active (CInstance). Elements are ordered in ascending
// i_currentdepth order (searched from tail to head on insertion) and expose
// m_pNext, m_pPrev, i_depth, i_currentdepth, GetNext, SetNext, GetPrev, SetPrev.
// ============================================================================
template <class T>
class OLinkedList
{
public:
    T*  m_pFirst;
    T*  m_pLast;
    int m_Count;

    OLinkedList()
    {
        m_pFirst = NULL;
        m_pLast = NULL;
        m_Count = 0;
    }

    ~OLinkedList()
    {
        Clear(eDelete_delete);
    }

    int GetCount()
    {
        return m_Count;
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

    void Add(T* _pNewNode)
    {
        m_Count++;
        T* pCurrent = m_pLast;
        if (pCurrent != NULL)
        {
            float depth = _pNewNode->i_depth;
            while (depth < pCurrent->i_currentdepth)
            {
                pCurrent = pCurrent->m_pPrev;
                if (pCurrent == NULL)
                {
                    _pNewNode->i_currentdepth = depth;
                    m_pFirst->m_pPrev = _pNewNode;
                    _pNewNode->m_pNext = m_pFirst;
                    m_pFirst = _pNewNode;
                    _pNewNode->m_pPrev = NULL;
                    return;
                }
            }

            _pNewNode->m_pPrev = pCurrent;
            if (pCurrent->m_pNext != NULL)
            {
                _pNewNode->m_pNext = pCurrent->m_pNext;
                pCurrent->m_pNext->m_pPrev = _pNewNode;
                pCurrent->m_pNext = _pNewNode;
            }
            else
            {
                pCurrent->m_pNext = _pNewNode;
                m_pLast = _pNewNode;
                _pNewNode->m_pNext = NULL;
            }
            _pNewNode->i_currentdepth = depth;
        }
        else
        {
            m_pFirst = _pNewNode;
            m_pLast = _pNewNode;
            _pNewNode->m_pPrev = NULL;
            _pNewNode->m_pNext = NULL;
            _pNewNode->i_currentdepth = _pNewNode->i_depth;
        }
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

        _pNode->SetNext(NULL);
        _pNode->SetPrev(NULL);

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

    // ------------------------------------------------------------------------
    // Forward iterator (Platform/OLinkedList.h:247, sizeof == 4)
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
    // Reverse iterator (Platform/OLinkedList.h:311, sizeof == 4)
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

YY_LAYOUT_ASSERT(sizeof(OLinkedList<int>) == 12, "OLinkedList size mismatch");
YY_LAYOUT_ASSERT(sizeof(OLinkedList<int>::iterator) == 4, "OLinkedList::iterator size mismatch");
YY_LAYOUT_ASSERT(sizeof(OLinkedList<int>::reverse_iterator) == 4, "OLinkedList::reverse_iterator size mismatch");

#endif // __OLINKEDLIST_H__
