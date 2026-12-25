#ifndef __VARIABLE_CLASS_H__
#define __VARIABLE_CLASS_H__

// ============================================================================
// Files/Variable/Variable_Class.h
// Core variable container types: RVariable (hash-chained variable slot) and
// CVariableList (4-bucket intrusive hash table with pooled free-list).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"

class IBuffer;

// ============================================================================
// Variable list entry (Files/Variable/Variable_Class.h:47, sizeof == 44)
// ============================================================================

struct RVariable
{
    RVariable* pNext;
    RVariable* pNext2;
    RValue     index;
    RValue     value;
    int        hash;

    RVariable(int _ind);
    RVariable(const char* _pName);
    RVariable(const RVariable* _pVariable);
    RVariable(const RValue* _pIndex);
    RVariable(const RValue* _pIndex, const RValue* _pValue);

    void Assign(const RVariable& _other);
};

// ============================================================================
// Four-bucket hash table of RVariable entries with pooled allocation
// (Files/Variable/Variable_Class.h:78, sizeof == 28)
// ============================================================================

class CVariableList
{
public:
    // ------------------------------------------------------------------------
    // Forward iterator over all hash buckets (sizeof == 12)
    // ------------------------------------------------------------------------
    class const_iterator
    {
    public:
        const_iterator(const RVariable** _ppHash, int _size)
        {
            m_ppHash   = _ppHash;
            m_ppEnd    = &_ppHash[_size];
            m_pCurrent = NULL;
            while (m_ppHash != m_ppEnd)
            {
                if (*m_ppHash != NULL)
                {
                    m_pCurrent = *m_ppHash;
                    break;
                }
                ++m_ppHash;
            }
        }

        const_iterator& operator++()
        {
            if (m_pCurrent != NULL)
            {
                m_pCurrent = m_pCurrent->pNext;
                if (m_pCurrent == NULL)
                {
                    while (m_ppHash != m_ppEnd)
                    {
                        ++m_ppHash;
                        if (m_ppHash == m_ppEnd)
                        {
                            m_pCurrent = NULL;
                            break;
                        }
                        if (*m_ppHash != NULL)
                        {
                            m_pCurrent = *m_ppHash;
                            break;
                        }
                    }
                }
            }
            return *this;
        }

        bool operator==(const_iterator& _rhs) const
        {
            return m_pCurrent == _rhs.m_pCurrent;
        }

        bool operator!=(const_iterator _rhs) const
        {
            return !(*this == _rhs);
        }

        const RVariable* operator*() const
        {
            return m_pCurrent;
        }

    protected:
        const RVariable*  m_pCurrent;
        const RVariable** m_ppHash;
        const RVariable** m_ppEnd;
    };

    RVariable* m_pHash[4];
    RVariable* m_pEntries;
    int        m_num;

    static RVariable* ms_freeEntries;

    static RVariable* Alloc(int _ind);
    static RVariable* Alloc(const char* _pName);
    static RVariable* Alloc(const RVariable* _pVar);
    static RVariable* Alloc(const RValue* _pIndex);
    static void       Free(RVariable* _pVariable);
    static void       Free(RVariable* _pVariable, RVariable** __ppFreeList, RVariable** __ppFreeListTail);

    void Add(RVariable* _pVariable);
    void Remove(RVariable* _pVariable);

    CVariableList()
    {
        m_pHash[0] = NULL;
        m_pHash[1] = NULL;
        m_pHash[2] = NULL;
        m_pHash[3] = NULL;
        m_pEntries = NULL;
        m_num      = 0;
    }

    virtual ~CVariableList();

    bool       GetVar(int var_ind, int arr_ind, RValue* val);
    void       SetVar(int var_ind, int arr_ind, RValue* val);
    RVariable* Find(const char* _pName);
    RVariable* Find(const RValue* _pName);
    RVariable* Find(int var_ind);
    void       Assign(CVariableList* val);

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer);

    void Dump(IConsole& _out);
    void Init(int var_ind);
    void Clear();
    void Clear(RVariable** __ppFreeList, RVariable** __ppFreeListTail);
    int  GetCount() const { return m_num; }
    bool Exists(int var_ind);

    const_iterator begin() { return const_iterator((const RVariable**)m_pHash, 4); }
    const_iterator end()   { return const_iterator((const RVariable**)&m_pHash[4], 0); }

    int getNum() const { return m_num; }
};

// ============================================================================
// Diagnostic flags & helper routines (Files/Variable/Variable_Class.cpp)
// ============================================================================

extern bool g_fIndexOutOfRange;
extern bool g_fInstanceNotFound;
extern int  g_nIndexOutOfRange1;
extern int  g_nIndexOutOfRange2;
extern int  g_nMaxIndexRange1;
extern int  g_nMaxIndexRange2;

void FreeRange(CVariableList& _darv);
void FreeRange(CVariableList& _darv, RVariable** __ppFreeList, RVariable** __ppFreeListTail);
void GetVariable(RValue* _pDest, RValue* _pSource);
void OutputValue(IConsole* _pOut, RValue* _pVal);
void OutputVariable(IConsole* _pOut, RVariable* _pV);

#endif // __VARIABLE_CLASS_H__
