// ============================================================================
// Files/Variable/Variable_Class.cpp
// Implementation of RVariable, CVariableList, pooled free-list management,
// variable serialization/deserialization, and console diagnostic dumping.
// ============================================================================

#include <math.h>
#include <string.h>

#include "Files/Variable/Variable_Class.h"
#include "Platform/CRC.h"
#include "Platform/MemoryManager.h"


#include "Files/Buffer/IBuffer.h"

// External runtime functions and globals defined in Code / Options modules
extern bool option_variableerrors;

int    HASH_RValue(const RValue* _pVal);
bool   GET_RValue(RValue* _pDest, RValue* _pSource, int _array_index);
void   SET_RValue(RValue* _pDest, RValue* _pSource, int _array_index);
String Code_Variable_Find_Name(const char* fn_name, int objind, int varind);
int    Variable_FindNameNoAlloc(const char* _pName);

// ============================================================================
// Globals owned by Variable_Class.cpp
// ============================================================================

RVariable* CVariableList::ms_freeEntries = NULL;

bool g_fIndexOutOfRange  = false;
bool g_fInstanceNotFound = false;
int  g_nIndexOutOfRange1 = 0;
int  g_nIndexOutOfRange2 = 0;
int  g_nMaxIndexRange1   = 0;
int  g_nMaxIndexRange2   = 0;

// ============================================================================
// RVariable constructors and assignment
// ============================================================================

RVariable::RVariable(int _ind)
{
    pNext       = NULL;
    pNext2      = NULL;
    value.v64   = 0;
    value.kind  = VALUE_REAL;
    index.v32   = _ind;
    index.kind  = VALUE_INT32;
}

RVariable::RVariable(const char* _pName)
{
    pNext      = NULL;
    pNext2     = NULL;
    value.v64  = 0;
    value.kind = VALUE_REAL;
    YYSetString(&index, _pName);
    hash = (int)CalcCRC_string(_pName);
}

RVariable::RVariable(const RVariable* _pVariable)
{
    pNext  = NULL;
    pNext2 = NULL;
    COPY_RValue(&value, &_pVariable->value);
    COPY_RValue(&index, &_pVariable->index);
}

RVariable::RVariable(const RValue* _pIndex)
{
    pNext  = NULL;
    pNext2 = NULL;
    hash   = HASH_RValue(_pIndex);
    COPY_RValue(&index, _pIndex);
    value.v32  = 0;
    value.kind = VALUE_REAL;
}

RVariable::RVariable(const RValue* _pIndex, const RValue* _pValue)
{
    pNext  = NULL;
    pNext2 = NULL;
    hash   = HASH_RValue(_pIndex);
    COPY_RValue(&index, _pIndex);
    COPY_RValue(&value, _pValue);
}

void RVariable::Assign(const RVariable& _other)
{
    pNext  = NULL;
    pNext2 = NULL;
    COPY_RValue(&value, &_other.value);
    COPY_RValue(&index, &_other.index);
}

// ============================================================================
// CVariableList pooled allocation and deallocation
// ============================================================================

RVariable* CVariableList::Alloc(int _ind)
{
    RVariable* pRet;
    if (ms_freeEntries != NULL)
    {
        pRet = ms_freeEntries;
        ms_freeEntries = pRet->pNext2;
    }
    else
    {
        pRet = new RVariable(_ind);
    }

    pRet->value.v64  = 0;
    pRet->value.kind = VALUE_REAL;
    pRet->index.v32  = _ind;
    pRet->index.kind = VALUE_INT32;
    pRet->hash       = _ind & 3;
    return pRet;
}

RVariable* CVariableList::Alloc(const char* _pName)
{
    RVariable* pRet;
    if (ms_freeEntries != NULL)
    {
        pRet = ms_freeEntries;
        ms_freeEntries = pRet->pNext2;
        pRet->hash       = (int)CalcCRC_string(_pName);
        pRet->value.v64  = 0;
        pRet->value.kind = VALUE_REAL;
        YYSetString(&pRet->index, _pName);
    }
    else
    {
        pRet = new RVariable(_pName);
    }
    return pRet;
}

RVariable* CVariableList::Alloc(const RVariable* _pVar)
{
    RVariable* pRet;
    if (ms_freeEntries != NULL)
    {
        pRet = ms_freeEntries;
        ms_freeEntries = pRet->pNext2;
        pRet->Assign(RVariable(_pVar));
    }
    else
    {
        pRet = new RVariable(_pVar);
    }
    pRet->hash = _pVar->hash;
    return pRet;
}

RVariable* CVariableList::Alloc(const RValue* _pIndex)
{
    RVariable* pRet;
    if (ms_freeEntries != NULL)
    {
        pRet = ms_freeEntries;
        ms_freeEntries = pRet->pNext2;
        pRet->hash = HASH_RValue(_pIndex);
        COPY_RValue(&pRet->index, _pIndex);
    }
    else
    {
        pRet = new RVariable(_pIndex);
    }
    return pRet;
}

void CVariableList::Free(RVariable* _pVariable, RVariable** __ppFreeList, RVariable** __ppFreeListTail)
{
    if (*__ppFreeListTail == NULL)
    {
        *__ppFreeListTail = _pVariable;
    }
    _pVariable->pNext2 = *__ppFreeList;
    *__ppFreeList = _pVariable;
    FREE_RValue(&_pVariable->index);
    FREE_RValue(&_pVariable->value);
}

void CVariableList::Free(RVariable* _pVariable)
{
    _pVariable->pNext2 = ms_freeEntries;
    ms_freeEntries = _pVariable;
    FREE_RValue(&_pVariable->index);
    FREE_RValue(&_pVariable->value);
}

// ============================================================================
// CVariableList list operations
// ============================================================================

void CVariableList::Add(RVariable* _pVariable)
{
    int bucket = _pVariable->hash & 3;
    _pVariable->pNext  = m_pHash[bucket];
    _pVariable->pNext2 = m_pEntries;
    m_pHash[bucket]    = _pVariable;
    m_pEntries         = _pVariable;
    ++m_num;
}

void CVariableList::Remove(RVariable* _pVariable)
{
    int bucket = _pVariable->hash & 3;
    RVariable* pV    = m_pHash[bucket];
    RVariable* pPrev = NULL;

    // Preserve the original Runner pointer-advance quirk (++pV instead of pV = pV->pNext)
    for (; (pV != NULL) && (pV != _pVariable); pPrev = pV, ++pV)
    {
    }

    if (pV == _pVariable)
    {
        if (pPrev != NULL)
        {
            pPrev->pNext = _pVariable->pNext;
        }
        else
        {
            m_pHash[bucket] = _pVariable->pNext;
        }
    }

    Free(_pVariable);
}

void FreeRange(CVariableList& _darv)
{
    CVariableList::const_iterator it = _darv.begin();
    for (; it != _darv.end(); ++it)
    {
        CVariableList::Free((RVariable*)(*it));
    }
}

void FreeRange(CVariableList& _darv, RVariable** __ppFreeList, RVariable** __ppFreeListTail)
{
    CVariableList::const_iterator it = _darv.begin();
    for (; it != _darv.end(); ++it)
    {
        CVariableList::Free((RVariable*)(*it), __ppFreeList, __ppFreeListTail);
    }
}

void CVariableList::Clear()
{
    FreeRange(*this);
    m_pHash[0] = NULL;
    m_pHash[1] = NULL;
    m_pHash[2] = NULL;
    m_pHash[3] = NULL;
    m_pEntries = NULL;
    m_num      = 0;
}

void CVariableList::Clear(RVariable** __ppFreeList, RVariable** __ppFreeListTail)
{
    FreeRange(*this, __ppFreeList, __ppFreeListTail);
    m_pHash[0] = NULL;
    m_pHash[1] = NULL;
    m_pHash[2] = NULL;
    m_pHash[3] = NULL;
    m_pEntries = NULL;
    m_num      = 0;
}

CVariableList::~CVariableList()
{
    Clear();
}

RVariable* CVariableList::Find(const char* _pName)
{
    int hash = (int)CalcCRC_string(_pName);
    RVariable* pV = m_pHash[hash & 3];
    while (pV != NULL)
    {
        if ((pV->hash == hash) && (pV->index.kind == VALUE_STRING))
        {
            RefString* pRef = pV->index.pRefString;
            if ((pRef != NULL) && (pRef->get() != NULL) && (strcmp(pRef->get(), _pName) == 0))
            {
                return pV;
            }
        }
        pV = pV->pNext;
    }
    return NULL;
}

RVariable* CVariableList::Find(const RValue* _pName)
{
    int hash = HASH_RValue(_pName);
    RVariable* pV = m_pHash[hash & 3];
    while (pV != NULL)
    {
        if ((pV->hash == hash) && (YYCompareVal(pV->index, *_pName, g_GMLMathEpsilon) == 0))
        {
            return pV;
        }
        pV = pV->pNext;
    }
    return NULL;
}

RVariable* CVariableList::Find(int var_ind)
{
    RVariable* pV = m_pHash[var_ind & 3];
    while (pV != NULL)
    {
        if (pV->index.v32 == var_ind)
        {
            return pV;
        }
        pV = pV->pNext;
    }
    return NULL;
}

void CVariableList::Assign(CVariableList* val)
{
    Clear();
    const_iterator it = val->begin();
    for (; it != val->end(); ++it)
    {
        RVariable* pNew = Alloc(*it);
        Add(pNew);
    }
}

bool CVariableList::Exists(int var_ind)
{
    RVariable* pV = m_pHash[var_ind & 3];
    while (pV != NULL)
    {
        if (pV->index.v32 == var_ind)
        {
            return true;
        }
        pV = pV->pNext;
    }
    return false;
}

void CVariableList::SetVar(int var_ind, int arr_ind, RValue* val)
{
    g_fIndexOutOfRange = false;
    RVariable* pV = Find(var_ind);
    if (pV == NULL)
    {
        pV = Alloc(var_ind);
        Add(pV);
    }
    SET_RValue(&pV->value, val, arr_ind);
}

void GetVariable(RValue* _pDest, RValue* _pSource)
{
    COPY_RValue(_pDest, _pSource);
}

bool CVariableList::GetVar(int var_ind, int arr_ind, RValue* val)
{
    g_fIndexOutOfRange  = false;
    g_fInstanceNotFound = false;

    RVariable* pV = Find(var_ind);
    if (pV != NULL)
    {
        return GET_RValue(val, &pV->value, arr_ind);
    }

    val->kind = VALUE_REAL;
    if (option_variableerrors)
    {
        val->val = 12345678.9;
        return false;
    }
    else
    {
        val->val = 0.0;
        return true;
    }
}

void CVariableList::Init(int var_ind)
{
    RVariable* pV = m_pHash[var_ind & 3];
    while (pV != NULL)
    {
        if (pV->hash == var_ind)
        {
            return;
        }
        pV = pV->pNext;
    }

    pV = Alloc(var_ind);
    Add(pV);
}

// ============================================================================
// Serialization / Deserialization
// ============================================================================

void CVariableList::Serialise(IBuffer* _buffer)
{
    _buffer->Write((int32)m_num);

    const_iterator it = begin();
    for (; it != end(); ++it)
    {
        const RVariable* pV = *it;
        String name = Code_Variable_Find_Name(NULL, -1, (int)pV->index.val);
        _buffer->Write(name);
        ((RVariable*)pV)->value.Serialise(_buffer);
    }
}

void CVariableList::DeSerialise(IBuffer* _buffer)
{
    Clear();

    int count = _buffer->ReadS32();
    for (int i = 0; i < count; ++i)
    {
        const char* pName = _buffer->ReadString();
        int ind = Variable_FindNameNoAlloc(pName);
        if (ind == -1)
        {
            dbg_csol.Output("WARNING: Load game failed to find variable \"%s\"\n", pName);
            RValue dummy;
            dummy.DeSerialise(_buffer);
            FREE_RValue(&dummy);
        }
        else
        {
            RVariable* pV = Alloc(ind);
            pV->hash = ind;
            pV->value.DeSerialise(_buffer);
            Add(pV);
        }
        MemoryManager::Free(pName);
    }
}

// ============================================================================
// Diagnostic console output
// ============================================================================

void OutputValue(IConsole* _pOut, RValue* _pVal)
{
    switch (_pVal->kind)
    {
    case VALUE_REAL:
        if (_pVal->val == (double)lrint(_pVal->val))
        {
            _pOut->Output("%d", (int)_pVal->val);
        }
        else
        {
            _pOut->Output("%f", _pVal->val);
        }
        break;

    case VALUE_STRING:
    {
        const char* pStr = (_pVal->pRefString != NULL) ? _pVal->pRefString->get() : NULL;
        _pOut->Output("\"%s\"", pStr);
        break;
    }

    case VALUE_ARRAY:
    {
        _pOut->Output("{ ");
        RefDynamicArrayOfRValue* pRefArr = _pVal->pRefArray;
        if (pRefArr != NULL)
        {
            int outerLen = pRefArr->length;
            bool outerTrunc = (outerLen > 30);
            int outerLimit = outerTrunc ? 30 : outerLen;
            for (int i = 0; i < outerLimit; ++i)
            {
                DynamicArrayOfRValue* pArr = &pRefArr->pArray[i];
                _pOut->Output("{ ");
                int innerLen = pArr->length;
                bool innerTrunc = (innerLen > 30);
                int innerLimit = innerTrunc ? 30 : innerLen;
                for (int j = 0; j < innerLimit; ++j)
                {
                    if (j != 0)
                    {
                        _pOut->Output(" ,");
                    }
                    OutputValue(_pOut, &pArr->arr[j]);
                }
                if (innerTrunc)
                {
                    _pOut->Output(" ... ");
                }
                _pOut->Output("},  ");
            }
            if (outerTrunc)
            {
                _pOut->Output(" ... ");
            }
        }
        _pOut->Output(" }");
        break;
    }

    case VALUE_PTR:
        _pOut->Output("%p", _pVal->ptr);
        break;

    case VALUE_UNDEFINED:
        _pOut->Output("undefined");
        break;

    case VALUE_OBJECT:
        _pOut->Output("[[Object %p]]", _pVal->pObj);
        break;

    case VALUE_INT32:
        _pOut->Output("%d", _pVal->v32);
        break;

    case VALUE_INT64:
        _pOut->Output("%ld", _pVal->v64);
        break;

    case VALUE_BOOL:
        if (_pVal->val == 0.0)
        {
            _pOut->Output("false");
        }
        else
        {
            _pOut->Output("true");
        }
        break;

    case VALUE_ITERATOR:
        _pOut->Output("iterator");
        break;

    case VALUE_UNSET:
        _pOut->Output("unset");
        break;

    default:
        _pOut->Output("UNKNOWN TYPE!!!");
        break;
    }
}

void OutputVariable(IConsole* _pOut, RVariable* _pV)
{
    if (_pV->index.kind == VALUE_STRING)
    {
        if (_pV->index.pRefString != NULL)
        {
            _pOut->Output("%s = ", _pV->index.pRefString->get());
        }
        else
        {
            _pOut->Output("NULL = ");
        }
    }
    else
    {
        String name = Code_Variable_Find_Name("", -1, _pV->index.v32);
        _pOut->Output("%s(%d) = ", name, _pV->index.v32);
    }
    OutputValue(_pOut, &_pV->value);
    _pOut->Output("\n");
}

void CVariableList::Dump(IConsole& _out)
{
    const_iterator it = begin();
    for (; it != end(); ++it)
    {
        OutputVariable(&_out, (RVariable*)(*it));
    }
}
