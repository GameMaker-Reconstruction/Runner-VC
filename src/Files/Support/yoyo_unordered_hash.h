#ifndef __YOYO_UNORDERED_HASH_H__
#define __YOYO_UNORDERED_HASH_H__

#include <stddef.h>
#include <string.h>
#include <new>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

// ============================================================================
// Robin Hood open-addressing hash map (Files/Support/yoyo_unordered_hash.h:7)
// Specializations / overloads of CHashMapCalculateHash and CHashMapCompareKeys
// are defined in their respective Runner modules (e.g. Sprite_Main.cpp,
// Instance_Class.cpp, VMBuffer.cpp, Room_Layers.cpp).
// ============================================================================

template <typename Key>
unsigned int CHashMapCalculateHash(Key _k);

template <typename Key>
bool CHashMapCompareKeys(Key _k, Key _k2);

template <typename Key, typename Value, int START_SIZE = 3>
class CHashMap
{
public:
    typedef unsigned int Hash;

    struct Element
    {
        /* +0x0000 */ Key   k;
        /* +0x0004 */ Value v;
        /* +0x0008 */ Hash  h;

        Element(Key& _k, Value& _v)
            : k(_k)
            , v(_v)
        {
        }
    };

protected:
    /* +0x0000 */ int      m_curSize;
    /* +0x0004 */ int      m_numUsed;
    /* +0x0008 */ int      m_curMask;
    /* +0x000c */ int      m_growThreshold;
    /* +0x0010 */ Element* m_elements;

    void CheckListIntegrity()
    {
    }

    void Grow()
    {
        Element* old = m_elements;
        int old_size = m_curSize;
        m_curSize <<= 1;
        Init();
        for (int i = 0; i < old_size; ++i)
        {
            Element& e = old[i];
            Hash hash = e.h;
            if ((hash != 0) && ((hash & 0x80000000U) == 0))
            {
                Insert(e.k, e.v);
            }
        }
        MemoryManager::Free(old);
        m_growThreshold = (int)((float)m_curSize * 0.6f);
    }

    Hash GetHashAt(int pos)
    {
        return m_elements[pos].h;
    }

    void SetHashAt(int pos, Hash new_hash)
    {
        m_elements[pos].h = new_hash;
    }

    Key& GetKeyAt(int pos)
    {
        return m_elements[pos].k;
    }

    void SetKeyAt(int pos, Key& _k)
    {
        m_elements[pos].k = _k;
    }

    Value& GetValueAt(int pos)
    {
        return m_elements[pos].v;
    }

    void SetValueAt(int pos, Value& v)
    {
        m_elements[pos].v = v;
    }

    void ConstructElementInPlace(int pos, Hash hash, Key& _k, Value& _v)
    {
        new (&m_elements[pos]) Element(_k, _v);
        SetHashAt(pos, hash);
    }

    int CalculateDistance(Hash _h, int pos)
    {
        return (pos + m_curSize - GetIdealPosition(_h)) & m_curMask;
    }

    Hash CalculateHash(Key& _k)
    {
        Hash h = CHashMapCalculateHash(_k);
        h &= 0x7FFFFFFFU;
        return h;
    }

    int GetIdealPosition(Hash _h)
    {
        return (int)(_h & (Hash)m_curMask);
    }

    bool ItemIsDeleted(int pos)
    {
        return (GetHashAt(pos) & 0x80000000U) != 0;
    }

    int FindPosition(Key& _k)
    {
        Hash hash = CalculateHash(_k);
        int pos = GetIdealPosition(hash);
        int distance = 0;
        for (;;)
        {
            Hash hash_at_pos = GetHashAt(pos);
            if (hash_at_pos == 0)
            {
                return -1;
            }
            if (hash_at_pos == hash)
            {
                return pos;
            }
            if (distance > CalculateDistance(hash_at_pos, pos))
            {
                return -1;
            }
            pos = (pos + 1) & m_curMask;
            ++distance;
        }
    }

    int FindPositionCheckKey(Key& _k)
    {
        Hash hash = CalculateHash(_k);
        int pos = GetIdealPosition(hash);
        int distance = 0;
        for (;;)
        {
            Hash hash_at_pos = GetHashAt(pos);
            if (hash_at_pos == 0)
            {
                return -1;
            }
            if ((hash_at_pos == hash) && CHashMapCompareKeys(GetKeyAt(pos), _k))
            {
                return pos;
            }
            if (distance > CalculateDistance(hash_at_pos, pos))
            {
                return -1;
            }
            pos = (pos + 1) & m_curMask;
            ++distance;
        }
    }

    void CommonDelete(int pos)
    {
        if (pos == -1)
        {
            return;
        }
        int next_pos = (pos + 1) & m_curMask;
        for (;;)
        {
            Hash next_hash = GetHashAt(next_pos);
            if (next_hash == 0)
            {
                break;
            }
            if (CalculateDistance(next_hash, next_pos) == 0)
            {
                break;
            }
            SetHashAt(pos, next_hash);
            SetKeyAt(pos, GetKeyAt(next_pos));
            SetValueAt(pos, GetValueAt(next_pos));
            pos = next_pos;
            next_pos = (next_pos + 1) & m_curMask;
        }
        SetHashAt(pos, 0);
        --m_numUsed;
    }

public:
    CHashMap()
    {
        m_elements = NULL;
        m_curSize  = 1 << START_SIZE;
        Init();
    }

    ~CHashMap()
    {
        if (m_elements != NULL)
        {
            MemoryManager::Free(m_elements);
            m_elements = NULL;
        }
    }

    void Init()
    {
        m_curMask = m_curSize - 1;
        int size = (int)(sizeof(Element) * m_curSize);
        m_elements = (Element*)MemoryManager::Alloc(size, __FILE__, __LINE__, true);
        memset((void*)m_elements, 0, size);
        m_numUsed = 0;
        m_growThreshold = (int)((float)m_curSize * 0.6f);
        for (int i = 0; i < m_curSize; ++i)
        {
            SetHashAt(i, 0);
        }
    }

    void Insert(Key _k, Value _v)
    {
        if (m_numUsed > m_growThreshold)
        {
            Grow();
        }
        ++m_numUsed;
        Hash hash = CalculateHash(_k);
        int pos = GetIdealPosition(hash);
        int distance = 0;
        for (;;)
        {
            Hash existingHash = GetHashAt(pos);
            if (existingHash == 0)
            {
                ConstructElementInPlace(pos, hash, _k, _v);
                return;
            }
            int existingDistance = CalculateDistance(existingHash, pos);
            if (existingDistance < distance)
            {
                Hash temp = existingHash;
                SetHashAt(pos, hash);
                hash = temp;

                Key tempKey = GetKeyAt(pos);
                SetKeyAt(pos, _k);
                _k = tempKey;

                Value tempValue = GetValueAt(pos);
                SetValueAt(pos, _v);
                _v = tempValue;

                distance = existingDistance;
            }
            else if ((existingDistance == distance) && (existingHash == hash) && (GetKeyAt(pos) == _k))
            {
                ConstructElementInPlace(pos, existingHash, _k, _v);
                --m_numUsed;
                return;
            }
            pos = (pos + 1) & m_curMask;
            ++distance;
        }
    }

    Value* Find(Key k)
    {
        int pos = FindPosition(k);
        return (pos != -1) ? &m_elements[pos].v : NULL;
    }

    Value* FindCheckKey(Key k)
    {
        int pos = FindPositionCheckKey(k);
        return (pos != -1) ? &m_elements[pos].v : NULL;
    }

    void Delete(Key k)
    {
        int pos = FindPosition(k);
        if (pos != -1)
        {
            CommonDelete(pos);
        }
    }

    void DeleteCheckKey(Key k)
    {
        int pos = FindPositionCheckKey(k);
        if (pos != -1)
        {
            CommonDelete(pos);
        }
    }

    void Clear()
    {
        if (m_elements != NULL)
        {
            MemoryManager::Free(m_elements);
        }
        m_elements = NULL;
    }

    int Count()
    {
        return m_numUsed;
    }

    Value* GetNthElement(int n, Key* out_key = NULL)
    {
        int pos = 0;
        for (int i = 0; i <= n; ++i)
        {
            while (pos < m_curSize)
            {
                Hash h = GetHashAt(pos);
                if ((h != 0) && !ItemIsDeleted(pos))
                {
                    if (i == n)
                    {
                        if (out_key != NULL)
                        {
                            *out_key = GetKeyAt(pos);
                        }
                        return &GetValueAt(pos);
                    }
                    ++pos;
                    break;
                }
                ++pos;
            }
            if (pos >= m_curSize)
            {
                return NULL;
            }
        }
        return NULL;
    }

    struct CHashMapElementIterator
    {
        /* +0x0000 */ int cur;

        CHashMapElementIterator()
            : cur(0)
        {
        }
    };

    CHashMapElementIterator get_iterator()
    {
        return CHashMapElementIterator();
    }

    Value* iteratorGetNext(CHashMapElementIterator& iter, Key* out_key = NULL)
    {
        while (iter.cur < m_curSize)
        {
            int pos = iter.cur++;
            Hash h = GetHashAt(pos);
            if ((h != 0) && !ItemIsDeleted(pos))
            {
                if (out_key != NULL)
                {
                    *out_key = GetKeyAt(pos);
                }
                return &GetValueAt(pos);
            }
        }
        return NULL;
    }
};

YY_LAYOUT_ASSERT((sizeof(CHashMap<const char*, int, 3>) == 20), "CHashMap<const char*, int, 3> size mismatch");
YY_LAYOUT_ASSERT((sizeof(CHashMap<const char*, int, 3>::Element) == 12), "CHashMap::Element size mismatch");
YY_LAYOUT_ASSERT((sizeof(CHashMap<const char*, int, 3>::CHashMapElementIterator) == 4), "CHashMapElementIterator size mismatch");

#endif // __YOYO_UNORDERED_HASH_H__
