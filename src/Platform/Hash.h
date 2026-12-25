#ifndef __HASH_H__
#define __HASH_H__

#include <stddef.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

// ============================================================================
// Hash bucket head/tail pair (Platform/Hash.h:30, sizeof == 8)
// ============================================================================
template <class T>
class HashLink
{
public:
    T* m_pFirst;
    T* m_pLast;
};

// ============================================================================
// Hash table chain node (Platform/Hash.h:42, sizeof == 16)
// ============================================================================
template <class T>
class HashNode
{
public:
    HashNode<T>* m_pPrev;
    HashNode<T>* m_pNext;
    unsigned int m_ID;
    T*           m_pObj;
};

// ============================================================================
// Chained power-of-two hash table mapping uint32 ID -> T*
// (Platform/Hash.h:58, sizeof == 12)
// ============================================================================
template <class T>
class Hash
{
public:
    HashLink<HashNode<T> >* m_pHashingTable;
    int                     m_HashingMask;
    int                     m_Count;

    // ------------------------------------------------------------------------
    // Forward iterator across all hash buckets (Platform/Hash.h:72, sizeof == 12)
    // ------------------------------------------------------------------------
    class iterator
    {
    public:
        int          m_CurrentHashIndex;
        HashNode<T>* m_pCurrentNode;
        Hash<T>*     m_pBase;

        iterator(Hash<T>* _pBase)
        {
            m_pBase = _pBase;
            m_CurrentHashIndex = 0;
            m_pCurrentNode = NULL;
            GetNext_FIRST_entry();
        }

        T* GetNext_FIRST_entry()
        {
            if (m_pBase == NULL || m_pBase->m_pHashingTable == NULL)
            {
                m_pCurrentNode = NULL;
                return NULL;
            }
            while (m_CurrentHashIndex <= m_pBase->m_HashingMask)
            {
                m_pCurrentNode = m_pBase->m_pHashingTable[m_CurrentHashIndex].m_pFirst;
                if (m_pCurrentNode != NULL)
                {
                    return m_pCurrentNode->m_pObj;
                }
                m_CurrentHashIndex++;
            }
            m_pCurrentNode = NULL;
            return NULL;
        }

        T* operator*()
        {
            if (m_pCurrentNode != NULL)
            {
                return m_pCurrentNode->m_pObj;
            }
            return NULL;
        }

        T* Next()
        {
            if (m_pCurrentNode != NULL)
            {
                m_pCurrentNode = m_pCurrentNode->m_pNext;
                if (m_pCurrentNode != NULL)
                {
                    return m_pCurrentNode->m_pObj;
                }
            }

            if (m_CurrentHashIndex >= m_pBase->m_HashingMask)
            {
                return NULL;
            }

            m_CurrentHashIndex++;
            return GetNext_FIRST_entry();
        }
    };

    Hash(int _HashArraySize = 128)
    {
        m_HashingMask = _HashArraySize - 1;
        m_Count = 0;
        size_t size = sizeof(HashLink<HashNode<T> >) * (size_t)_HashArraySize;
        m_pHashingTable = (HashLink<HashNode<T> >*)MemoryManager::Alloc(size, __FILE__, __LINE__, true);
        memset(m_pHashingTable, 0, size);
    }

    ~Hash()
    {
        Clear(eDelete_delete);
        MemoryManager::Free(m_pHashingTable);
        m_pHashingTable = NULL;
        m_HashingMask   = 0;
        m_Count         = 0;
    }

    int GetCount()
    {
        return m_Count;
    }

    void Clear(eDeleteType _delete = eDelete_delete)
    {
        if (m_pHashingTable == NULL)
        {
            return;
        }
        for (int i = m_HashingMask; i >= 0; --i)
        {
            HashLink<HashNode<T> >* pLinks = &m_pHashingTable[i];
            HashNode<T>* pNode = pLinks->m_pFirst;
            pLinks->m_pFirst = NULL;
            pLinks->m_pLast = NULL;

            while (pNode != NULL)
            {
                HashNode<T>* pNextNode = pNode->m_pNext;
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
                pNode = pNextNode;
            }
        }
    }

    T* Find(unsigned int _ID)
    {
        if (m_pHashingTable == NULL)
        {
            return NULL;
        }
        int hashindex = (int)(_ID & (unsigned int)m_HashingMask);
        HashLink<HashNode<T> >* pLinks = &m_pHashingTable[hashindex];
        HashNode<T>* pNode = pLinks->m_pFirst;
        while (pNode != NULL)
        {
            if (pNode->m_ID == _ID)
            {
                return pNode->m_pObj;
            }
            pNode = pNode->m_pNext;
        }
        return NULL;
    }

    void Add(unsigned int _ID, T* _pObj)
    {
        if (m_pHashingTable == NULL)
        {
            return;
        }
        int hashindex = (int)(_ID & (unsigned int)m_HashingMask);
        HashLink<HashNode<T> >* pLinks = &m_pHashingTable[hashindex];
        HashNode<T>* pNode = (HashNode<T>*)MemoryManager::Alloc(
            sizeof(HashNode<T>), __FILE__, __LINE__, true);
        pNode->m_ID = _ID;
        pNode->m_pObj = _pObj;

        if (pLinks->m_pFirst != NULL)
        {
            pNode->m_pPrev = pLinks->m_pLast;
            pLinks->m_pLast->m_pNext = pNode;
            pLinks->m_pLast = pNode;
            pNode->m_pNext = NULL;
        }
        else
        {
            pLinks->m_pFirst = pNode;
            pLinks->m_pLast = pNode;
            pNode->m_pNext = NULL;
            pNode->m_pPrev = NULL;
        }
        m_Count++;
    }

    bool Delete(unsigned int _ID, eDeleteType _delete = eDelete_delete)
    {
        if (m_pHashingTable == NULL)
        {
            return false;
        }
        int hashindex = (int)(_ID & (unsigned int)m_HashingMask);
        HashLink<HashNode<T> >* pLinks = &m_pHashingTable[hashindex];
        HashNode<T>* pNode = pLinks->m_pFirst;
        while (pNode != NULL)
        {
            if (pNode->m_ID == _ID)
            {
                HashNode<T>* pPrev = pNode->m_pPrev;
                HashNode<T>* pNext = pNode->m_pNext;

                if (pPrev != NULL)
                {
                    pPrev->m_pNext = pNext;
                }
                else
                {
                    pLinks->m_pFirst = pNext;
                }

                if (pNext != NULL)
                {
                    pNext->m_pPrev = pPrev;
                }
                else
                {
                    pLinks->m_pLast = pPrev;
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

    bool Remove(unsigned int _ID)
    {
        return Delete(_ID, eDelete_none);
    }

    iterator GetIterator()
    {
        iterator Iter(this);
        return Iter;
    }
};

YY_LAYOUT_ASSERT(sizeof(HashLink<HashNode<int> >) == 8, "HashLink size mismatch");
YY_LAYOUT_ASSERT(sizeof(HashNode<int>) == 16, "HashNode size mismatch");
YY_LAYOUT_ASSERT(sizeof(Hash<int>) == 12, "Hash size mismatch");
YY_LAYOUT_ASSERT(sizeof(Hash<int>::iterator) == 12, "Hash::iterator size mismatch");

#endif // __HASH_H__
