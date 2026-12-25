#ifndef __SLINKEDLIST_H__
#define __SLINKEDLIST_H__

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

// ============================================================================
// Non-intrusive node-based doubly-linked list template
// (Platform/SLinkedList.h:32, sizeof == 12)
// ============================================================================
template <class T>
class SLinkedList
{
public:
    struct SLinkedListNode
    {
        SLinkedListNode* m_pNext;
        SLinkedListNode* m_pPrev;
        T*               m_pObj;
    };

    SLinkedListNode* m_pFirst;
    SLinkedListNode* m_pLast;
    int              m_Count;

    SLinkedList()
    {
        m_pFirst = NULL;
        m_pLast = NULL;
        m_Count = 0;
    }

    ~SLinkedList()
    {
        Clear(eDelete_delete);
    }

    int GetCount()
    {
        return m_Count;
    }

    void Clear(eDeleteType _delete = eDelete_delete)
    {
        SLinkedListNode* pNode = m_pFirst;
        while (pNode != NULL)
        {
            SLinkedListNode* pNextNode = pNode->m_pNext;
            switch (_delete)
            {
            case eDelete_delete:
                if (pNode->m_pObj != NULL)
                {
                    delete pNode->m_pObj;
                }
                break;
            case eDelete_free:
                if (pNode->m_pObj != NULL)
                {
                    MemoryManager::Free(pNode->m_pObj);
                }
                break;
            case eDelete_placementdelete:
                if (pNode->m_pObj != NULL)
                {
                    pNode->m_pObj->~T();
                    MemoryManager::Free(pNode->m_pObj);
                }
                break;
            default:
                break;
            }
            MemoryManager::Free(pNode);
            pNode = pNextNode;
        }
        m_pFirst = NULL;
        m_pLast = NULL;
        m_Count = 0;
    }

    void AddLast(T* _pObj)
    {
        SLinkedListNode* pNewNode = (SLinkedListNode*)MemoryManager::Alloc(
            sizeof(SLinkedListNode), __FILE__, __LINE__, true);
        pNewNode->m_pObj = _pObj;

        if (m_pLast != NULL)
        {
            m_pLast->m_pNext = pNewNode;
            pNewNode->m_pPrev = m_pLast;
            m_pLast = pNewNode;
        }
        else
        {
            m_pFirst = pNewNode;
            m_pLast = pNewNode;
            pNewNode->m_pPrev = NULL;
        }
        pNewNode->m_pNext = NULL;
        m_Count++;
    }

    void AddFirst(T* _pObj)
    {
        SLinkedListNode* pNewNode = (SLinkedListNode*)MemoryManager::Alloc(
            sizeof(SLinkedListNode), __FILE__, __LINE__, true);
        pNewNode->m_pObj = _pObj;

        if (m_pFirst != NULL)
        {
            m_pFirst->m_pPrev = pNewNode;
            pNewNode->m_pNext = m_pFirst;
            m_pFirst = pNewNode;
        }
        else
        {
            m_pFirst = pNewNode;
            m_pLast = pNewNode;
            pNewNode->m_pNext = NULL;
        }
        pNewNode->m_pPrev = NULL;
        m_Count++;
    }

    bool Delete(T* _pObj, eDeleteType _delete = eDelete_delete)
    {
        SLinkedListNode* pNode = m_pFirst;
        while (pNode != NULL)
        {
            if (pNode->m_pObj == _pObj)
            {
                SLinkedListNode* pPrev = pNode->m_pPrev;
                SLinkedListNode* pNext = pNode->m_pNext;

                if (pPrev != NULL)
                {
                    pPrev->m_pNext = pNext;
                }
                else
                {
                    m_pFirst = pNext;
                }

                if (pNext != NULL)
                {
                    pNext->m_pPrev = pPrev;
                }
                else
                {
                    m_pLast = pPrev;
                }

                switch (_delete)
                {
                case eDelete_delete:
                    if (pNode->m_pObj != NULL)
                    {
                        delete pNode->m_pObj;
                    }
                    break;
                case eDelete_free:
                    if (pNode->m_pObj != NULL)
                    {
                        MemoryManager::Free(pNode->m_pObj);
                    }
                    break;
                case eDelete_placementdelete:
                    if (pNode->m_pObj != NULL)
                    {
                        pNode->m_pObj->~T();
                        MemoryManager::Free(pNode->m_pObj);
                    }
                    break;
                default:
                    break;
                }

                MemoryManager::Free(pNode);
                m_Count--;
                return true;
            }
            pNode = pNode->m_pNext;
        }
        return false;
    }

    bool Remove(T* _pObj)
    {
        return Delete(_pObj, eDelete_none);
    }

    // ------------------------------------------------------------------------
    // Forward iterator (Platform/SLinkedList.h:259, sizeof == 4)
    // ------------------------------------------------------------------------
    class iterator
    {
    public:
        SLinkedListNode* m_pCurrent;

        iterator(SLinkedListNode* _pFirst)
        {
            m_pCurrent = _pFirst;
        }

        iterator()
        {
            m_pCurrent = NULL;
        }

        iterator(iterator* _pIter)
        {
            m_pCurrent = (_pIter != NULL) ? _pIter->m_pCurrent : NULL;
        }

        T* Next()
        {
            if (m_pCurrent != NULL)
            {
                m_pCurrent = m_pCurrent->m_pNext;
                if (m_pCurrent != NULL)
                {
                    return m_pCurrent->m_pObj;
                }
            }
            return NULL;
        }

        T* operator*()
        {
            if (m_pCurrent != NULL)
            {
                return m_pCurrent->m_pObj;
            }
            return NULL;
        }
    };

    // ------------------------------------------------------------------------
    // Reverse iterator (sizeof == 4)
    // ------------------------------------------------------------------------
    class reverse_iterator
    {
    public:
        SLinkedListNode* m_pCurrent;

        reverse_iterator(SLinkedListNode* _pLast)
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
                m_pCurrent = m_pCurrent->m_pPrev;
                if (m_pCurrent != NULL)
                {
                    return m_pCurrent->m_pObj;
                }
            }
            return NULL;
        }

        T* operator*()
        {
            if (m_pCurrent != NULL)
            {
                return m_pCurrent->m_pObj;
            }
            return NULL;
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

    bool Find(T* _pObj)
    {
        SLinkedListNode* pNode = m_pFirst;
        while (pNode != NULL)
        {
            if (pNode->m_pObj == _pObj)
            {
                return true;
            }
            pNode = pNode->m_pNext;
        }
        return false;
    }
};

YY_LAYOUT_ASSERT(sizeof(SLinkedList<int>) == 12, "SLinkedList size mismatch");
YY_LAYOUT_ASSERT(sizeof(SLinkedList<int>::SLinkedListNode) == 12, "SLinkedListNode size mismatch");
YY_LAYOUT_ASSERT(sizeof(SLinkedList<int>::iterator) == 4, "SLinkedList::iterator size mismatch");
YY_LAYOUT_ASSERT(sizeof(SLinkedList<int>::reverse_iterator) == 4, "SLinkedList::reverse_iterator size mismatch");

#endif // __SLINKEDLIST_H__
