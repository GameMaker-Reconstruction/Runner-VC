// ============================================================================
// Files/Support/Support_Data_Structures.cpp
// Full implementation of GML runtime data structures: CDS_Stack, CDS_Queue,
// CDS_List, CDS_Map, CDS_Priority, CDS_Grid, value comparison & serialization,
// and high-level DS helper wrappers.
// ============================================================================

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/CRC.h"
#include "Platform/Hash.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Support/Support_Stream.h"
#include "Files/Support/Support_Data_Structures.h"

// ============================================================================
// External runtime globals & GML DS function entry points
// ============================================================================

extern bool g_DebugMode;
extern int  g_Network_DSMAP;

extern void F_DsMapDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsListDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsQueueCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsQueueEnqueue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsQueueDequeue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsQueueSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsQueueClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// ============================================================================
// File-scope globals (Files/Support/Support_Data_Structures.cpp)
// ============================================================================

double    theprec      = 1e-8;
char      g_HexText[17] = "0123456789ABCDEF";
int       g_ascending  = 0;
int       g_sortColumn = -1;
CDS_Grid* g_pCurrGrid  = NULL;

// ============================================================================
// Internal helpers
// ============================================================================

static unsigned int CalcKeyHash(const RValue* _key)
{
    int kind = _key->kind & MASK_KIND_RVALUE;
    if (kind == VALUE_UNSET)
    {
        return 0;
    }

    switch (kind)
    {
    case VALUE_REAL:
    {
        double d = _key->val;
        return CalcCRC((const char*)&d, 8);
    }
    case VALUE_STRING:
        return CalcCRC_string(GET_STRING_RValue(_key));
    case VALUE_ARRAY:
    case VALUE_PTR:
    case VALUE_VEC3:
    case VALUE_OBJECT:
    case VALUE_VEC4:
    case VALUE_VEC44:
    case VALUE_ACCESSOR:
        return CalcCRC((const char*)_key, 8);
    case VALUE_UNDEFINED:
        return 0;
    default:
    {
        double d = REAL_RValue_Ex(_key);
        return CalcCRC((const char*)&d, 8);
    }
    }
}

static inline unsigned char DecodeHexByte(unsigned char hi, unsigned char lo)
{
    unsigned char h = (unsigned char)((hi > 0x40u) ? ((hi - 55) << 4) : ((hi - 48) << 4));
    unsigned char l = (unsigned char)((lo > 0x40u) ? (lo - 55) : (lo - 48));
    return (unsigned char)(h | l);
}

// ============================================================================
// DS_SetPrecision (Files/Support/Support_Data_Structures.cpp:51, 0x0065ff90)
// ============================================================================

void DS_SetPrecision(double prec)
{
    theprec = fabs(prec);
}

// ============================================================================
// YYCompareVal (Files/Support/Support_Data_Structures.cpp:67, 0x0065ffb0)
// ============================================================================

int YYCompareVal(const RValue& val1, const RValue& val2, double _prec)
{
    int k1 = val1.kind & MASK_KIND_RVALUE;
    int k2 = val2.kind & MASK_KIND_RVALUE;
    int combo = (k1 << 4) + k2;

    switch (combo)
    {
    case (VALUE_REAL << 4) | VALUE_REAL:
    case (VALUE_REAL << 4) | VALUE_BOOL:
    case (VALUE_BOOL << 4) | VALUE_REAL:
    case (VALUE_BOOL << 4) | VALUE_BOOL:
    {
        double diff = val1.val - val2.val;
        if (fabs(diff) <= _prec)
        {
            return 0;
        }
        return (diff < 0.0) ? -1 : 1;
    }

    case (VALUE_REAL << 4) | VALUE_INT32:
    {
        float diff = (float)val1.val - (float)val2.v32;
        if ((double)fabsf(diff) <= _prec)
        {
            return 0;
        }
        return (diff < 0.0f) ? -1 : 1;
    }

    case (VALUE_INT32 << 4) | VALUE_REAL:
    {
        float diff = (float)val1.v32 - (float)val2.val;
        if ((double)fabsf(diff) <= _prec)
        {
            return 0;
        }
        return (diff < 0.0f) ? -1 : 1;
    }

    case (VALUE_INT32 << 4) | VALUE_INT32:
    {
        int d = val1.v32 - val2.v32;
        if (d == 0)
            return 0;
        return (d < 0) ? -1 : 1;
    }

    case (VALUE_INT32 << 4) | VALUE_BOOL:
    {
        int d = val1.v32 - (int)val2.val;
        if (d == 0)
            return 0;
        return (d < 0) ? -1 : 1;
    }

    case (VALUE_BOOL << 4) | VALUE_INT32:
    {
        int d = (int)val1.val - val2.v32;
        if (d == 0)
            return 0;
        return (d < 0) ? -1 : 1;
    }

    case (VALUE_REAL << 4) | VALUE_INT64:
    case (VALUE_BOOL << 4) | VALUE_INT64:
    {
        int64 a = (int64)val1.val;
        int64 b = val2.v64;
        if (a == b)
            return 0;
        return (a < b) ? -1 : 1;
    }

    case (VALUE_INT64 << 4) | VALUE_REAL:
    case (VALUE_INT64 << 4) | VALUE_BOOL:
    {
        int64 a = val1.v64;
        int64 b = (int64)val2.val;
        if (a == b)
            return 0;
        return (a < b) ? -1 : 1;
    }

    case (VALUE_INT32 << 4) | VALUE_INT64:
    {
        int64 a = (int64)val1.v32;
        int64 b = val2.v64;
        if (a == b)
            return 0;
        return (a < b) ? -1 : 1;
    }

    case (VALUE_INT64 << 4) | VALUE_INT32:
    {
        int64 a = val1.v64;
        int64 b = (int64)val2.v32;
        if (a == b)
            return 0;
        return (a < b) ? -1 : 1;
    }

    case (VALUE_INT64 << 4) | VALUE_INT64:
    {
        int64 a = val1.v64;
        int64 b = val2.v64;
        if (a == b)
            return 0;
        return (a < b) ? -1 : 1;
    }

    case (VALUE_STRING << 4) | VALUE_STRING:
    {
        if (val1.pRefString == NULL || val2.pRefString == NULL)
        {
            return 1;
        }
        const char* s1 = val1.pRefString->get();
        const char* s2 = val2.pRefString->get();
        if (s1 == s2)
        {
            return 0;
        }
        if (s1 == NULL)
        {
            return (*s2 == '\0') ? 0 : 1;
        }
        if (s2 == NULL)
        {
            return (*s1 == '\0') ? 0 : 1;
        }
        int c = strcmp(s1, s2);
        if (c < 0)
            return -1;
        return (c > 0) ? 1 : 0;
    }

    case (VALUE_ARRAY << 4) | VALUE_ARRAY:
    {
        if (val1.pRefArray != NULL && val1.pRefArray == val2.pRefArray)
        {
            return 0;
        }
        return 1;
    }

    case (VALUE_PTR << 4) | VALUE_PTR:
    {
        if (val1.ptr == val2.ptr)
        {
            return 0;
        }
        return ((uintptr_t)val1.ptr < (uintptr_t)val2.ptr) ? 1 : -1;
    }

    case (VALUE_UNDEFINED << 4) | VALUE_UNDEFINED:
        return 0;

    default:
        return (k1 == VALUE_REAL) ? -1 : 1;
    }
}

// ============================================================================
// DoOperation (Files/Support/Support_Data_Structures.cpp:226, 0x006603d0)
// ============================================================================

void DoOperation(int op, RValue* val1, RValue* val2)
{
    if (op == CDS_GRID_MULT)
    {
        if (val1->kind != VALUE_STRING && val2->kind != VALUE_STRING)
        {
            double a = REAL_RValue(val1);
            double b = REAL_RValue(val2);
            val1->val  = a * b;
            val1->kind = VALUE_REAL;
        }
        return;
    }

    if (op == CDS_GRID_ADD)
    {
        if (val1->kind == VALUE_STRING)
        {
            if (val2->kind == VALUE_STRING)
            {
                char buf[1024];
                memset(buf, 0, sizeof(buf));
                snprintf(buf, sizeof(buf), "%s%s", val1->pRefString->get(), val2->pRefString->get());
                YYCreateString(val1, buf);
                return;
            }
        }
        else if (val2->kind != VALUE_STRING)
        {
            double a = REAL_RValue(val1);
            double b = REAL_RValue(val2);
            val1->val  = a + b;
            val1->kind = VALUE_REAL;
            return;
        }
        // Mismatched string/numeric in ADD falls through to SET
        COPY_RValue(val1, val2);
        return;
    }

    if (op == CDS_GRID_SET)
    {
        COPY_RValue(val1, val2);
    }
}

// ============================================================================
// WriteValue / ReadValue (0x00660630, 0x006607a0)
// ============================================================================

void WriteValue(CStream& str, RValue& val)
{
    str.WriteInteger(val.kind);
    switch (val.kind)
    {
    case VALUE_REAL:
    case VALUE_BOOL:
        str.WriteReal(val.val);
        break;
    case VALUE_STRING:
        str.WriteString(GET_STRING_RValue(&val));
        break;
    case VALUE_ARRAY:
    {
        RefDynamicArrayOfRValue* pArr = val.pRefArray;
        if (pArr != NULL)
        {
            str.WriteInteger(pArr->length);
            for (int i = 0; i < pArr->length; ++i)
            {
                DynamicArrayOfRValue& row = pArr->pArray[i];
                str.WriteInteger(row.length);
                for (int j = 0; j < row.length; ++j)
                {
                    WriteValue(str, row.arr[j]);
                }
            }
        }
        else
        {
            str.WriteInteger(0);
        }
        break;
    }
    case VALUE_PTR:
        str.WriteInteger64((int64)(uintptr_t)val.ptr);
        break;
    case VALUE_UNDEFINED:
        break;
    case VALUE_INT32:
        str.WriteInteger(val.v32);
        break;
    case VALUE_INT64:
        str.WriteInteger64(val.v64);
        break;
    default:
        dbg_csol.Output("Attempting to WriteValue for unsupported type %d\n", val.kind);
        break;
    }
}

void ReadValue(RValue& Result, CStream& str, int Version)
{
    String tmpStr = NULL;
    FREE_RValue(&Result);

    int kind = str.ReadInteger();
    Result.kind = kind;

    if (Version == 2)
    {
        if (kind == VALUE_REAL)
        {
            Result.val = str.ReadReal();
        }
        else if (kind == VALUE_STRING)
        {
            str.ReadString(tmpStr);
            YYSetString(&Result, tmpStr);
        }
        else if (kind == VALUE_ARRAY)
        {
            RefDynamicArrayOfRValue* pArr = ARRAY_RefAlloc(&Result);
            int len = str.ReadInteger();
            pArr->length = len;
            MemoryManager::SetLength((void**)&pArr->pArray, sizeof(DynamicArrayOfRValue) * (size_t)len);
            for (int i = 0; i < pArr->length; ++i)
            {
                int rowLen = str.ReadInteger();
                pArr->pArray[i].length = rowLen;
                MemoryManager::SetLength((void**)&pArr->pArray[i].arr, sizeof(RValue) * (size_t)rowLen);
                for (int j = 0; j < pArr->pArray[i].length; ++j)
                {
                    ReadValue(pArr->pArray[i].arr[j], str, Version);
                }
            }
            Result.pRefArray = pArr;
        }
    }
    else if (Version == 1)
    {
        Result.val = str.ReadReal();
        str.ReadString(tmpStr);
        YYCreateString(&Result, tmpStr);
    }
    else
    {
        switch (kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:
            Result.val = str.ReadReal();
            break;
        case VALUE_STRING:
            str.ReadString(tmpStr);
            YYSetString(&Result, (tmpStr != NULL) ? tmpStr : "");
            MemoryManager::Free(tmpStr);
            break;
        case VALUE_ARRAY:
        {
            RefDynamicArrayOfRValue* pArr = ARRAY_RefAlloc(&Result);
            int len = str.ReadInteger();
            pArr->length = len;
            MemoryManager::SetLength((void**)&pArr->pArray, sizeof(DynamicArrayOfRValue) * (size_t)len);
            for (int i = 0; i < pArr->length; ++i)
            {
                int rowLen = str.ReadInteger();
                pArr->pArray[i].length = rowLen;
                MemoryManager::SetLength((void**)&pArr->pArray[i].arr, sizeof(RValue) * (size_t)rowLen);
                for (int j = 0; j < pArr->pArray[i].length; ++j)
                {
                    ReadValue(pArr->pArray[i].arr[j], str, Version);
                }
            }
            Result.pRefArray = pArr;
            break;
        }
        case VALUE_PTR:
            Result.ptr = (void*)(uintptr_t)str.ReadInteger64();
            break;
        case VALUE_UNDEFINED:
            break;
        case VALUE_INT32:
            Result.v32 = str.ReadInteger();
            break;
        case VALUE_INT64:
            Result.v64 = str.ReadInteger64();
            break;
        default:
            dbg_csol.Output("Attempting to ReadValue for unsupported type %d\n", kind);
            Result.kind = VALUE_UNDEFINED;
            break;
        }
    }
}

// ============================================================================
// CDS_Stack (0x00660af0 .. 0x0066144a, 0x00669670)
// ============================================================================

CDS_Stack::CDS_Stack()
{
    i_val.arr    = NULL;
    i_val.length = 0;
    i_numb       = 0;
    Clear();
}

CDS_Stack::~CDS_Stack()
{
    Clear();
}

void CDS_Stack::Clear()
{
    for (int i = 0; i < i_numb; ++i)
    {
        FREE_RValue(&i_val.arr[i]);
    }
    i_numb       = 0;
    i_val.length = 0;
    MemoryManager::Free(i_val.arr);
    i_val.arr = NULL;
}

void CDS_Stack::Assign(CDS_Stack* data)
{
    if (data == NULL)
    {
        Clear();
        return;
    }

    i_numb = data->i_numb;
    MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)data->i_val.length);
    i_val.length = data->i_val.length;

    for (int i = 0; i < data->i_val.length; ++i)
    {
        COPY_RValue(&i_val.arr[i], &data->i_val.arr[i]);
    }
}

void CDS_Stack::WriteToString(String& Result)
{
    CStream* pStr = new CStream(0);
    pStr->WriteInteger(102);
    pStr->WriteInteger(i_numb);
    for (int i = 0; i < i_numb; ++i)
    {
        WriteValue(*pStr, i_val.arr[i]);
    }
    pStr->ConvertToString(Result);
    delete pStr;
}

bool CDS_Stack::ReadFromString(String str, bool _fLegacy)
{
    CStream* pStr = new CStream(0);
    pStr->ConvertFromString(str);
    int magic = pStr->ReadInteger();
    if (magic != 101 && magic != 102)
    {
        delete pStr;
        return false;
    }

    int version = _fLegacy ? 1 : ((magic == 101) ? 2 : 0);
    Clear();
    i_numb = pStr->ReadInteger();
    MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)i_numb);
    i_val.length = i_numb;
    for (int i = 0; i < i_numb; ++i)
    {
        ReadValue(i_val.arr[i], *pStr, version);
    }

    delete pStr;
    return true;
}

void CDS_Stack::Push(RValue* val)
{
    if (i_numb >= i_val.length)
    {
        MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)(i_numb + 16));
        i_val.length = i_numb + 16;
    }
    COPY_RValue(&i_val.arr[i_numb], val);
    ++i_numb;
}

RValue* CDS_Stack::Pop()
{
    if (i_numb == 0)
    {
        return NULL;
    }
    --i_numb;
    return &i_val.arr[i_numb];
}

RValue* CDS_Stack::Top()
{
    if (i_numb == 0)
    {
        return NULL;
    }
    return &i_val.arr[i_numb - 1];
}

bool CDS_Stack::Empty()
{
    return i_numb == 0;
}

int CDS_Stack::Size()
{
    return i_numb;
}

void CDS_Stack::Mark4GC(uint32* _pM, int _num)
{
    for (int i = 0; i < i_numb; ++i)
    {
        RVALUE_GC(&i_val.arr[i], _pM, _num);
    }
}

void CDS_Stack::Add4GC(CGCGeneration* _pGen)
{
    for (int i = 0; i < i_numb; ++i)
    {
        RVALUE_GC_ADDROOT(&i_val.arr[i], _pGen);
    }
}

void CDS_Stack::MarkOnlyChildren4GC(uint32* _pM, int _num)
{
    for (int i = 0; i < i_numb; ++i)
    {
        RVALUE_GC_THISONLY(&i_val.arr[i], _pM, _num);
    }
}

// ============================================================================
// CDS_Queue (0x00661450 .. 0x00661f94, 0x00669680)
// ============================================================================

int CDS_Queue::GetSize()
{
    return i_first - i_last;
}

CDS_Queue::CDS_Queue()
{
    i_last       = 0;
    i_first      = 0;
    i_val.arr    = NULL;
    i_val.length = 0;
}

CDS_Queue::~CDS_Queue()
{
    Clear();
    MemoryManager::Free(i_val.arr);
    i_val.arr = NULL;
}

void CDS_Queue::Clear()
{
    i_first = 0;
    i_last  = 0;
    for (int i = 0; i < i_val.length; ++i)
    {
        FREE_RValue(&i_val.arr[i]);
    }
    i_val.length = 0;
}

void CDS_Queue::Assign(CDS_Queue* data)
{
    if (data == NULL)
    {
        Clear();
        return;
    }

    i_first = data->i_first;
    i_last  = data->i_last;
    MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)data->i_val.length);
    i_val.length = data->i_val.length;

    for (int i = 0; i < data->i_val.length; ++i)
    {
        COPY_RValue(&i_val.arr[i], &data->i_val.arr[i]);
    }
}

void CDS_Queue::WriteToString(String& Result)
{
    CStream* pStr = new CStream(0);
    pStr->WriteInteger(202);
    pStr->WriteInteger(i_first);
    pStr->WriteInteger(i_last);
    pStr->WriteInteger(i_val.length);
    for (int i = 0; i < i_val.length; ++i)
    {
        WriteValue(*pStr, i_val.arr[i]);
    }
    pStr->ConvertToString(Result);
    delete pStr;
}

bool CDS_Queue::ReadFromString(String str, bool _fLegacy)
{
    CStream* pStr = new CStream(0);
    pStr->ConvertFromString(str);
    int magic = pStr->ReadInteger();
    if (magic != 201 && magic != 202)
    {
        delete pStr;
        return false;
    }

    int version = _fLegacy ? 1 : ((magic == 201) ? 2 : 0);
    Clear();
    i_first = pStr->ReadInteger();
    i_last  = pStr->ReadInteger();
    int len = pStr->ReadInteger();
    MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)len);
    i_val.length = len;
    for (int i = 0; i < len; ++i)
    {
        ReadValue(i_val.arr[i], *pStr, version);
    }

    delete pStr;
    return true;
}

void CDS_Queue::Enqueue(RValue* val)
{
    if (i_first >= i_val.length)
    {
        MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)(i_first + 16));
        i_val.length = i_first + 16;
    }
    COPY_RValue(&i_val.arr[i_first], val);
    ++i_first;
}

RValue* CDS_Queue::Dequeue()
{
    if (i_last == i_first)
    {
        return NULL;
    }

    int     oldLast = i_last;
    RValue* pRes    = &i_val.arr[oldLast];
    ++i_last;

    if (oldLast >= 16 && oldLast >= i_first / 2)
    {
        int remaining = i_first - i_last;
        for (int i = 0; i < remaining; ++i)
        {
            COPY_RValue(&i_val.arr[i], &i_val.arr[i_last + i]);
        }
        i_first = remaining;
        i_last  = 0;
    }

    return pRes;
}

RValue* CDS_Queue::Head()
{
    if (i_last == i_first)
    {
        return NULL;
    }
    return &i_val.arr[i_last];
}

RValue* CDS_Queue::Tail()
{
    if (i_last == i_first)
    {
        return NULL;
    }
    return &i_val.arr[i_first - 1];
}

bool CDS_Queue::Empty()
{
    return i_first == i_last;
}

int CDS_Queue::Size()
{
    return i_first - i_last;
}

void CDS_Queue::Mark4GC(uint32* _pM, int _num)
{
    for (int i = 0; i < i_val.length; ++i)
    {
        RVALUE_GC(&i_val.arr[i], _pM, _num);
    }
}

void CDS_Queue::Add4GC(CGCGeneration* _pGen)
{
    for (int i = 0; i < i_val.length; ++i)
    {
        RVALUE_GC_ADDROOT(&i_val.arr[i], _pGen);
    }
}

void CDS_Queue::MarkOnlyChildren4GC(uint32* _pM, int _num)
{
    for (int i = 0; i < i_val.length; ++i)
    {
        RVALUE_GC_THISONLY(&i_val.arr[i], _pM, _num);
    }
}

// ============================================================================
// CDS_List (0x00661fa0 .. 0x0066307d, 0x00669690)
// ============================================================================

CDS_List::CDS_List()
{
    i_val.length = 0;
    i_val.arr    = NULL;
    i_numb       = 0;
}

CDS_List::~CDS_List()
{
    Clear();
    MemoryManager::Free(i_val.arr);
    i_val.arr = NULL;
}

void CDS_List::Clear()
{
    DS_AutoMutex lock;
    for (int i = 0; i < i_numb; ++i)
    {
        if ((uint32)i_val.arr[i].kind >= kDS_ListFlag)
        {
            int idx  = INT32_RValue(&i_val.arr[i]);
            int kind = i_val.arr[i].kind;
            if ((uint32)kind & kDS_MapFlag)
            {
                if (idx >= 0 && idx < mapnumb && themaps.arr[idx] != NULL)
                {
                    delete themaps.arr[idx];
                    themaps.arr[idx] = NULL;
                }
            }
            else if ((uint32)kind & kDS_ListFlag)
            {
                if (idx >= 0 && idx < listnumb && thelists.arr[idx] != NULL)
                {
                    delete thelists.arr[idx];
                    thelists.arr[idx] = NULL;
                }
            }
        }
        i_val.arr[i].kind &= 0xFFFF;
        FREE_RValue(&i_val.arr[i]);
    }
    i_numb = 0;
}

void CDS_List::Assign(CDS_List* data)
{
    if (data == NULL)
    {
        Clear();
        return;
    }

    i_numb = data->i_numb;
    MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)data->i_val.length);
    i_val.length = data->i_val.length;

    for (int i = 0; i < data->i_val.length; ++i)
    {
        COPY_RValue(&i_val.arr[i], &data->i_val.arr[i]);
    }
}

void CDS_List::WriteToString(String& Result)
{
    CStream* pStr = new CStream(0);
    pStr->WriteInteger(302);
    pStr->WriteInteger(i_numb);
    for (int i = 0; i < i_numb; ++i)
    {
        WriteValue(*pStr, i_val.arr[i]);
    }
    pStr->ConvertToString(Result);
    delete pStr;
}

bool CDS_List::ReadFromString(String str, bool _fLegacy)
{
    CStream* pStr = new CStream(0);
    pStr->ConvertFromString(str);
    int magic = pStr->ReadInteger();
    if (magic != 301 && magic != 302)
    {
        delete pStr;
        return false;
    }

    int version = _fLegacy ? 1 : ((magic == 301) ? 2 : 0);
    Clear();
    i_numb = pStr->ReadInteger();
    MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)i_numb);
    i_val.length = i_numb;
    for (int i = 0; i < i_numb; ++i)
    {
        ReadValue(i_val.arr[i], *pStr, version);
    }

    delete pStr;
    return true;
}

void CDS_List::Add(RValue* val)
{
    if (i_numb >= i_val.length)
    {
        int grow = i_val.length >> 3;
        if (grow < 16)
        {
            grow = 16;
        }
        MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)(i_numb + grow));
        i_val.length = i_numb + grow;
    }
    COPY_RValue(&i_val.arr[i_numb], val);
    ++i_numb;
}

RValue* CDS_List::Set(int ind, RValue* val, RValue* _pOrig)
{
    if (ind < 0)
    {
        return NULL;
    }

    if (i_numb <= ind)
    {
        i_numb = ind + 1;
    }

    if (i_numb >= i_val.length)
    {
        MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)(i_numb + 16));
        i_val.length = i_numb + 16;
    }

    if (_pOrig != NULL)
    {
        COPY_RValue(_pOrig, &i_val.arr[ind]);
    }
    COPY_RValue(&i_val.arr[ind], val);
    return _pOrig;
}

void CDS_List::Insert(int ind, RValue* val)
{
    if (ind < 0 || ind > i_numb)
    {
        return;
    }

    if (i_numb >= i_val.length)
    {
        MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)(i_numb + 16));
        i_val.length = i_numb + 16;
    }

    memmove(&i_val.arr[ind + 1], &i_val.arr[ind], sizeof(RValue) * (size_t)(i_numb - ind));
    i_val.arr[ind].v64   = 0;
    i_val.arr[ind].flags = 0;
    i_val.arr[ind].kind  = VALUE_REAL;
    COPY_RValue(&i_val.arr[ind], val);
    ++i_numb;
}

void CDS_List::Replace(int ind, RValue* val)
{
    if (ind >= 0 && ind < i_numb)
    {
        FREE_RValue(&i_val.arr[ind]);
        COPY_RValue(&i_val.arr[ind], val);
    }
}

void CDS_List::Delete(int ind)
{
    if (ind >= 0 && ind < i_numb)
    {
        FREE_RValue(&i_val.arr[ind]);
        memmove(&i_val.arr[ind], &i_val.arr[ind + 1], sizeof(RValue) * (size_t)(i_numb - 1 - ind));
        --i_numb;
        i_val.arr[i_numb].v32  = 0;
        i_val.arr[i_numb].kind = VALUE_REAL;
    }
}

bool CDS_List::Empty()
{
    return i_numb == 0;
}

int CDS_List::Find(RValue* val)
{
    for (int i = 0; i < i_numb; ++i)
    {
        if (YYCompareVal(i_val.arr[i], *val, theprec) == 0)
        {
            return i;
        }
    }
    return -1;
}

RValue* CDS_List::GetValue(int ind)
{
    if (ind >= 0 && ind < i_numb)
    {
        return &i_val.arr[ind];
    }
    return NULL;
}

void CDS_List::Sort(bool ascend)
{
    for (int i = 1; i < i_numb; ++i)
    {
        for (int j = i; j > 0; --j)
        {
            int cmp = YYCompareVal(i_val.arr[j - 1], i_val.arr[j], theprec);
            if ((cmp > 0) != ascend)
            {
                break;
            }
            RValue tmp       = i_val.arr[j - 1];
            i_val.arr[j - 1] = i_val.arr[j];
            i_val.arr[j]     = tmp;
        }
    }
}

void CDS_List::Shuffle()
{
    if (i_numb <= 0)
    {
        return;
    }

    for (int i = 0; i < 8 * i_numb; ++i)
    {
        int ind1 = (int)YYRandom(i_numb);
        int ind2 = (int)YYRandom(i_numb);
        if (ind1 < 0 || ind1 >= i_numb)
        {
            dbg_csol.Output("ind1=%d", ind1);
        }
        if (ind2 < 0 || ind2 >= i_numb)
        {
            dbg_csol.Output("ind2=%d", ind2);
        }
        RValue tmp      = i_val.arr[ind1];
        i_val.arr[ind1] = i_val.arr[ind2];
        i_val.arr[ind2] = tmp;
    }
}

int CDS_List::Size()
{
    return i_numb;
}

void CDS_List::Mark4GC(uint32* _pM, int _num)
{
    for (int i = 0; i < i_numb; ++i)
    {
        RVALUE_GC(&i_val.arr[i], _pM, _num);
    }
}

void CDS_List::Add4GC(CGCGeneration* _pGen)
{
    for (int i = 0; i < i_numb; ++i)
    {
        RVALUE_GC_ADDROOT(&i_val.arr[i], _pGen);
    }
}

void CDS_List::MarkOnlyChildren4GC(uint32* _pM, int _num)
{
    for (int i = 0; i < i_numb; ++i)
    {
        RVALUE_GC_THISONLY(&i_val.arr[i], _pM, _num);
    }
}

// ============================================================================
// CDS_Map (0x00663080 .. 0x00664c11, 0x006696a0)
// ============================================================================

CDS_Map::CDS_Map()
{
    m_pHashTable = new Hash<MapStore>(256);
}

CDS_Map::CDS_Map(int _mapsize)
{
    m_pHashTable = new Hash<MapStore>(_mapsize);
}

CDS_Map::~CDS_Map()
{
    Clear();
    if (m_pHashTable != NULL)
    {
        delete m_pHashTable;
        m_pHashTable = NULL;
    }
}

MapStore* CDS_Map::Find(RValue* _key)
{
    unsigned int hash  = CalcKeyHash(_key);
    int          index = (int)(hash & (unsigned int)m_pHashTable->m_HashingMask);
    HashNode<MapStore>* pNode = m_pHashTable->m_pHashingTable[index].m_pFirst;
    while (pNode != NULL)
    {
        if (pNode->m_ID == hash)
        {
            MapStore* pStore = pNode->m_pObj;
            if (YYCompareVal(pStore->key, *_key, theprec) == 0)
            {
                return pStore;
            }
        }
        pNode = pNode->m_pNext;
    }
    return NULL;
}

void CDS_Map::Assign(CDS_Map* _pMap)
{
    m_pHashTable->Clear(eDelete_delete);

    Hash<MapStore>::iterator it(_pMap->m_pHashTable);
    for (MapStore* pSrc = *it; pSrc != NULL; pSrc = it.Next())
    {
        unsigned int hash = CalcKeyHash(&pSrc->key);
        MapStore* pNew = new MapStore();
        pNew->SetKey(&pSrc->key);
        pNew->SetValue(&pSrc->value);
        m_pHashTable->Add(hash, pNew);
    }
}

void CDS_Map::WriteToString(String& Result)
{
    CStream* pStr = new CStream(0);
    pStr->WriteInteger(402);
    pStr->WriteInteger(m_pHashTable->GetCount());

    Hash<MapStore>::iterator it(m_pHashTable);
    for (MapStore* pStore = *it; pStore != NULL; pStore = it.Next())
    {
        WriteValue(*pStr, pStore->key);
        WriteValue(*pStr, pStore->value);
    }

    pStr->ConvertToString(Result);
    delete pStr;
}

bool CDS_Map::ReadFromString(String str, bool _fLegacy)
{
    (void)_fLegacy;
    Clear();

    if (str == NULL || strlen(str) < 2)
    {
        return false;
    }

    // Legacy text format: "<type_digit>:<hex_key>,<hex_val>,..."
    if (str[1] == ':')
    {
        const unsigned char* p = (const unsigned char*)str;
        while (*p != '\0')
        {
            MapStore* pStore = new MapStore();
            int typeBits = (int)(*p - '0');
            int keyIsStr = typeBits & 1;
            int valIsStr = (typeBits & 2) != 0;

            p += 2; // skip "<digit>:"
            pStore->key.kind   = keyIsStr ? VALUE_STRING : VALUE_REAL;
            pStore->value.kind = valIsStr ? VALUE_STRING : VALUE_REAL;

            unsigned int hash = 0;
            if (keyIsStr)
            {
                int hexLen = 0;
                while (p[hexLen] != '\0' && p[hexLen] != ',' && p[hexLen] != ':')
                {
                    ++hexLen;
                }
                int   byteLen = hexLen >> 1;
                char* buf     = (char*)MemoryManager::Alloc((size_t)(byteLen + 1), __FILE__, __LINE__, true);
                for (int i = 0; i < byteLen; ++i)
                {
                    buf[i] = (char)DecodeHexByte(p[0], p[1]);
                    p += 2;
                }
                buf[byteLen] = '\0';
                YYSetString(&pStore->key, buf);
                hash = CalcCRC_string(GET_STRING_RValue(&pStore->key));
            }
            else
            {
                unsigned char bytes[8];
                memset(bytes, 0, sizeof(bytes));
                for (int j = 7; j >= 0 && *p != '\0' && *p != ',' && *p != ':'; --j)
                {
                    bytes[j] = DecodeHexByte(p[0], p[1]);
                    p += 2;
                }
                memcpy(&pStore->key.v64, bytes, sizeof(bytes));
                hash = CalcCRC((const char*)&pStore->key, 8);
            }

            if (*p != '\0')
            {
                ++p; // skip separator
            }

            if (valIsStr)
            {
                int hexLen = 0;
                while (p[hexLen] != '\0' && p[hexLen] != ',' && p[hexLen] != ':')
                {
                    ++hexLen;
                }
                int   byteLen = hexLen >> 1;
                char* buf     = (char*)MemoryManager::Alloc((size_t)(byteLen + 1), __FILE__, __LINE__, true);
                for (int i = 0; i < byteLen; ++i)
                {
                    buf[i] = (char)DecodeHexByte(p[0], p[1]);
                    p += 2;
                }
                buf[byteLen] = '\0';
                YYSetString(&pStore->value, buf);
            }
            else
            {
                unsigned char bytes[8];
                memset(bytes, 0, sizeof(bytes));
                for (int j = 7; j >= 0 && *p != '\0' && *p != ',' && *p != ':'; --j)
                {
                    bytes[j] = DecodeHexByte(p[0], p[1]);
                    p += 2;
                }
                memcpy(&pStore->value.v64, bytes, sizeof(bytes));
            }

            m_pHashTable->Add(hash, pStore);

            if (*p == '\0')
            {
                break;
            }
            ++p;
        }
        return true;
    }

    // Binary hex stream format (magic 401 / 402)
    CStream* pStr = new CStream(0);
    pStr->ConvertFromString(str);
    int magic = pStr->ReadInteger();
    if (magic != 401 && magic != 402)
    {
        delete pStr;
        return false;
    }

    int count = pStr->ReadInteger();
    for (int i = 0; i < count; ++i)
    {
        RValue keyVal;
        RValue dataVal;
        memset(&keyVal, 0, sizeof(keyVal));
        memset(&dataVal, 0, sizeof(dataVal));
        ReadValue(keyVal, *pStr, 0);
        ReadValue(dataVal, *pStr, 0);
        Add(&keyVal, &dataVal);
        FREE_RValue(&keyVal);
        FREE_RValue(&dataVal);
    }

    delete pStr;
    return true;
}

void CDS_Map::Clear()
{
    DS_AutoMutex lock;
    Hash<MapStore>::iterator it(m_pHashTable);
    for (MapStore* pStore = *it; pStore != NULL; pStore = it.Next())
    {
        if ((uint32)pStore->value.kind >= kDS_ListFlag)
        {
            int idx  = INT32_RValue(&pStore->value);
            int kind = pStore->value.kind;
            if ((uint32)kind & kDS_MapFlag)
            {
                if (idx >= 0 && idx < mapnumb && themaps.arr[idx] != NULL)
                {
                    delete themaps.arr[idx];
                    themaps.arr[idx] = NULL;
                }
            }
            else if ((uint32)kind & kDS_ListFlag)
            {
                if (idx >= 0 && idx < listnumb && thelists.arr[idx] != NULL)
                {
                    delete thelists.arr[idx];
                    thelists.arr[idx] = NULL;
                }
            }
        }
        FREE_RValue(&pStore->key);
        FREE_RValue(&pStore->value);
    }
    m_pHashTable->Clear(eDelete_delete);
}

void CDS_Map::Set(RValue* key, RValue* val, RValue* _pOrig)
{
    MapStore* pFound = Find(key);
    if (pFound != NULL)
    {
        if (_pOrig != NULL)
        {
            COPY_RValue(_pOrig, &pFound->value);
        }
        COPY_RValue(&pFound->key, key);
        COPY_RValue(&pFound->value, val);
        return;
    }

    unsigned int hash = CalcKeyHash(key);
    if (_pOrig != NULL)
    {
        COPY_RValue(_pOrig, val);
    }

    MapStore* pStore = new MapStore();
    pStore->SetKey(key);
    pStore->SetValue(val);
    m_pHashTable->Add(hash, pStore);
}

bool CDS_Map::Add(RValue* key, RValue* val)
{
    unsigned int hash = CalcKeyHash(key);
    if (Find(key) != NULL)
    {
        return false;
    }

    MapStore* pStore = new MapStore();
    pStore->SetKey(key);
    pStore->SetValue(val);
    m_pHashTable->Add(hash, pStore);
    return true;
}

bool CDS_Map::Add(const char* _key, double _realvalue, const char* _stringvalue)
{
    RValue keyVal;
    RValue dataVal;
    memset(&keyVal, 0, sizeof(keyVal));
    memset(&dataVal, 0, sizeof(dataVal));

    keyVal.kind  = VALUE_STRING;
    dataVal.kind = VALUE_REAL;
    YYSetString(&keyVal, _key);
    dataVal.val = _realvalue;
    if (_stringvalue != NULL)
    {
        YYSetString(&dataVal, _stringvalue);
    }

    bool ok = Add(&keyVal, &dataVal);
    FREE_RValue(&keyVal);
    FREE_RValue(&dataVal);
    return ok;
}

bool CDS_Map::Replace(RValue* _key, RValue* _val)
{
    MapStore* pFound = Find(_key);
    if (pFound != NULL)
    {
        pFound->SetValue(_val);
        return true;
    }
    Add(_key, _val);
    return false;
}

void CDS_Map::Delete(RValue* _key)
{
    unsigned int hash = CalcKeyHash(_key);
    m_pHashTable->Delete(hash, eDelete_delete);
}

bool CDS_Map::Empty()
{
    return m_pHashTable->GetCount() == 0;
}

bool CDS_Map::Exists(RValue* key)
{
    return Find(key) != NULL;
}

MapStore* CDS_Map::FindPrevious(RValue* _key)
{
    MapStore* pPrev = NULL;
    Hash<MapStore>::iterator it(m_pHashTable);
    for (MapStore* pCur = *it; pCur != NULL; pCur = it.Next())
    {
        RValue k = pCur->key;
        k.kind &= MASK_KIND_RVALUE;
        if (YYCompareVal(*_key, k, theprec) == 0)
        {
            return pPrev;
        }
        pPrev = pCur;
    }
    return NULL;
}

MapStore* CDS_Map::FindNext(RValue* _key)
{
    bool found = false;
    Hash<MapStore>::iterator it(m_pHashTable);
    for (MapStore* pCur = *it; pCur != NULL; pCur = it.Next())
    {
        if (found)
        {
            return pCur;
        }
        RValue k = pCur->key;
        k.kind &= MASK_KIND_RVALUE;
        if (YYCompareVal(*_key, k, theprec) == 0)
        {
            found = true;
        }
    }
    return NULL;
}

MapStore* CDS_Map::FindFirst()
{
    for (int i = 0; i <= m_pHashTable->m_HashingMask; ++i)
    {
        HashNode<MapStore>* pNode = m_pHashTable->m_pHashingTable[i].m_pFirst;
        if (pNode != NULL)
        {
            return pNode->m_pObj;
        }
    }
    return NULL;
}

MapStore* CDS_Map::FindLast()
{
    MapStore* pLast = NULL;
    Hash<MapStore>::iterator it(m_pHashTable);
    for (MapStore* pCur = *it; pCur != NULL; pCur = it.Next())
    {
        pLast = pCur;
    }
    return pLast;
}

int CDS_Map::Size()
{
    return m_pHashTable->GetCount();
}

void CDS_Map::Mark4GC(uint32* _pM, int _num)
{
    Hash<MapStore>::iterator it(m_pHashTable);
    for (MapStore* pCur = *it; pCur != NULL; pCur = it.Next())
    {
        RVALUE_GC(&pCur->key, _pM, _num);
        RVALUE_GC(&pCur->value, _pM, _num);
    }
}

void CDS_Map::Add4GC(CGCGeneration* _pGen)
{
    Hash<MapStore>::iterator it(m_pHashTable);
    for (MapStore* pCur = *it; pCur != NULL; pCur = it.Next())
    {
        RVALUE_GC_ADDROOT(&pCur->key, _pGen);
        RVALUE_GC_ADDROOT(&pCur->value, _pGen);
    }
}

void CDS_Map::MarkOnlyChildren4GC(uint32* _pM, int _num)
{
    Hash<MapStore>::iterator it(m_pHashTable);
    for (MapStore* pCur = *it; pCur != NULL; pCur = it.Next())
    {
        RVALUE_GC_THISONLY(&pCur->key, _pM, _num);
        RVALUE_GC_THISONLY(&pCur->value, _pM, _num);
    }
}

// ============================================================================
// CDS_Priority (0x00664c20 .. 0x0066622f, 0x006696b0)
// ============================================================================

CDS_Priority::CDS_Priority()
{
    i_val.arr         = NULL;
    i_val.length      = 0;
    i_priority.arr    = NULL;
    i_priority.length = 0;
    Clear();
}

CDS_Priority::~CDS_Priority()
{
    Clear();
}

void CDS_Priority::Clear()
{
    i_numb = 0;
    for (int i = 0; i < i_val.length; ++i)
    {
        FREE_RValue(&i_val.arr[i]);
    }
    i_val.length = 0;
    MemoryManager::Free(i_val.arr);
    i_val.arr = NULL;

    for (int i = 0; i < i_priority.length; ++i)
    {
        FREE_RValue(&i_priority.arr[i]);
    }
    i_priority.length = 0;
    MemoryManager::Free(i_priority.arr);
    i_priority.arr = NULL;
}

void CDS_Priority::Assign(CDS_Priority* data)
{
    if (data == NULL)
    {
        Clear();
        return;
    }

    i_numb = data->i_numb;
    MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)data->i_val.length);
    i_val.length = data->i_val.length;
    for (int i = 0; i < data->i_val.length; ++i)
    {
        COPY_RValue(&i_val.arr[i], &data->i_val.arr[i]);
    }

    MemoryManager::SetLength((void**)&i_priority.arr, sizeof(RValue) * (size_t)data->i_priority.length);
    i_priority.length = data->i_priority.length;
    for (int i = 0; i < data->i_priority.length; ++i)
    {
        COPY_RValue(&i_priority.arr[i], &data->i_priority.arr[i]);
    }
}

void CDS_Priority::WriteToString(String& Result)
{
    CStream* pStr = new CStream(0);
    pStr->WriteInteger(502);
    pStr->WriteInteger(i_numb);
    for (int i = 0; i < i_numb; ++i)
    {
        WriteValue(*pStr, i_priority.arr[i]);
    }
    for (int i = 0; i < i_numb; ++i)
    {
        WriteValue(*pStr, i_val.arr[i]);
    }
    pStr->ConvertToString(Result);
    delete pStr;
}

bool CDS_Priority::ReadFromString(String str, bool _fLegacy)
{
    CStream* pStr = new CStream(0);
    pStr->ConvertFromString(str);
    int magic = pStr->ReadInteger();
    if (magic != 501 && magic != 502)
    {
        delete pStr;
        return false;
    }

    int version = _fLegacy ? 1 : ((magic == 501) ? 2 : 0);
    Clear();
    i_numb = pStr->ReadInteger();

    MemoryManager::SetLength((void**)&i_priority.arr, sizeof(RValue) * (size_t)i_numb);
    i_priority.length = i_numb;
    for (int i = 0; i < i_numb; ++i)
    {
        ReadValue(i_priority.arr[i], *pStr, version);
    }

    MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)i_numb);
    i_val.length = i_numb;
    for (int i = 0; i < i_numb; ++i)
    {
        ReadValue(i_val.arr[i], *pStr, version);
    }

    delete pStr;
    return true;
}

void CDS_Priority::Add(RValue* val, RValue* priority)
{
    if (i_numb >= i_val.length)
    {
        MemoryManager::SetLength((void**)&i_val.arr, sizeof(RValue) * (size_t)(i_numb + 16));
        i_val.length = i_numb + 16;
        MemoryManager::SetLength((void**)&i_priority.arr, sizeof(RValue) * (size_t)(i_numb + 16));
        i_priority.length = i_numb + 16;
    }
    COPY_RValue(&i_val.arr[i_numb], val);
    COPY_RValue(&i_priority.arr[i_numb], priority);
    ++i_numb;
}

void CDS_Priority::Change(RValue* val, RValue* priority)
{
    for (int i = 0; i < i_numb; ++i)
    {
        if (YYCompareVal(i_val.arr[i], *val, theprec) == 0)
        {
            FREE_RValue(&i_priority.arr[i]);
            COPY_RValue(&i_priority.arr[i], priority);
            return;
        }
    }
}

RValue* CDS_Priority::Find(RValue* val)
{
    for (int i = 0; i < i_numb; ++i)
    {
        if (YYCompareVal(i_val.arr[i], *val, theprec) == 0)
        {
            return &i_priority.arr[i];
        }
    }
    return NULL;
}

void CDS_Priority::Delete(RValue* val)
{
    for (int i = 0; i < i_numb; ++i)
    {
        if (YYCompareVal(i_val.arr[i], *val, theprec) == 0)
        {
            FREE_RValue(&i_val.arr[i]);
            FREE_RValue(&i_priority.arr[i]);
            COPY_RValue(&i_val.arr[i], &i_val.arr[i_numb - 1]);
            COPY_RValue(&i_priority.arr[i], &i_priority.arr[i_numb - 1]);
            --i_numb;
            return;
        }
    }
}

void CDS_Priority::DeleteMin(RValue* Result)
{
    Result->kind = VALUE_REAL;
    Result->v64  = 0;
    if (i_numb == 0)
    {
        return;
    }

    int best = 0;
    for (int i = 1; i < i_numb; ++i)
    {
        if (YYCompareVal(i_priority.arr[i], i_priority.arr[best], theprec) < 0)
        {
            best = i;
        }
    }

    Result->ptr = NULL;
    COPY_RValue__Post(Result, &i_val.arr[best]);
    FREE_RValue(&i_val.arr[best]);
    FREE_RValue(&i_priority.arr[best]);

    i_val.arr[best]              = i_val.arr[i_numb - 1];
    i_val.arr[i_numb - 1].kind   = VALUE_REAL;
    i_priority.arr[best]         = i_priority.arr[i_numb - 1];
    i_priority.arr[i_numb - 1].kind = VALUE_REAL;
    --i_numb;
}

RValue* CDS_Priority::FindMin()
{
    if (i_numb == 0)
    {
        return NULL;
    }

    int best = 0;
    for (int i = 1; i < i_numb; ++i)
    {
        if (YYCompareVal(i_priority.arr[i], i_priority.arr[best], theprec) < 0)
        {
            best = i;
        }
    }
    return &i_val.arr[best];
}

void CDS_Priority::DeleteMax(RValue* Result)
{
    Result->kind = VALUE_REAL;
    Result->v64  = 0;
    if (i_numb == 0)
    {
        return;
    }

    int best = 0;
    for (int i = 1; i < i_numb; ++i)
    {
        if (YYCompareVal(i_priority.arr[i], i_priority.arr[best], theprec) > 0)
        {
            best = i;
        }
    }

    Result->ptr = NULL;
    COPY_RValue__Post(Result, &i_val.arr[best]);
    FREE_RValue(&i_val.arr[best]);
    FREE_RValue(&i_priority.arr[best]);

    i_val.arr[best]              = i_val.arr[i_numb - 1];
    i_val.arr[i_numb - 1].kind   = VALUE_REAL;
    i_priority.arr[best]         = i_priority.arr[i_numb - 1];
    i_priority.arr[i_numb - 1].kind = VALUE_REAL;
    --i_numb;
}

RValue* CDS_Priority::FindMax()
{
    if (i_numb == 0)
    {
        return NULL;
    }

    int best = 0;
    for (int i = 1; i < i_numb; ++i)
    {
        if (YYCompareVal(i_priority.arr[i], i_priority.arr[best], theprec) > 0)
        {
            best = i;
        }
    }
    return &i_val.arr[best];
}

bool CDS_Priority::Empty()
{
    return i_numb == 0;
}

int CDS_Priority::Size()
{
    return i_numb;
}

void CDS_Priority::Mark4GC(uint32* _pM, int _num)
{
    for (int i = 0; i < i_val.length; ++i)
    {
        RVALUE_GC(&i_val.arr[i], _pM, _num);
    }
    for (int i = 0; i < i_priority.length; ++i)
    {
        RVALUE_GC(&i_priority.arr[i], _pM, _num);
    }
}

void CDS_Priority::Add4GC(CGCGeneration* _pGen)
{
    for (int i = 0; i < i_val.length; ++i)
    {
        RVALUE_GC_ADDROOT(&i_val.arr[i], _pGen);
    }
    for (int i = 0; i < i_priority.length; ++i)
    {
        RVALUE_GC_ADDROOT(&i_priority.arr[i], _pGen);
    }
}

void CDS_Priority::MarkOnlyChildren4GC(uint32* _pM, int _num)
{
    for (int i = 0; i < i_val.length; ++i)
    {
        RVALUE_GC_THISONLY(&i_val.arr[i], _pM, _num);
    }
    for (int i = 0; i < i_priority.length; ++i)
    {
        RVALUE_GC_THISONLY(&i_priority.arr[i], _pM, _num);
    }
}

// ============================================================================
// CDS_Grid (0x00666230 .. 0x00669664)
// ============================================================================

CDS_Grid::CDS_Grid(int w, int h)
{
    m_pGrid = NULL;
    i_w     = 0;
    i_h     = 0;
    SetSize(w, h);
    i_w = w;
    i_h = h;
}

CDS_Grid::~CDS_Grid()
{
    if (m_pGrid != NULL)
    {
        int total = i_w * i_h;
        for (int i = 0; i < total; ++i)
        {
            FREE_RValue(&m_pGrid[i]);
        }
    }
    MemoryManager::Free(m_pGrid);
    m_pGrid = NULL;
    i_w     = 0;
    i_h     = 0;
}

void CDS_Grid::SetSize(int _w, int _h)
{
    if (m_pGrid != NULL)
    {
        int total = i_w * i_h;
        for (int i = 0; i < total; ++i)
        {
            FREE_RValue(&m_pGrid[i]);
        }
    }

    if (_w != 0 && _h != 0)
    {
        int total = _w * _h;
        m_pGrid = (RValue*)MemoryManager::ReAlloc(m_pGrid, sizeof(RValue) * (size_t)total);
        i_w     = _w;
        i_h     = _h;
        for (int i = 0; i < total; ++i)
        {
            m_pGrid[i].kind  = VALUE_REAL;
            m_pGrid[i].v64   = 0;
            m_pGrid[i].flags = 0;
        }
    }
    else
    {
        MemoryManager::Free(m_pGrid);
        m_pGrid = NULL;
        i_w     = _w;
        i_h     = _h;
    }
}

void CDS_Grid::Assign(CDS_Grid* _pGrid)
{
    SetSize(_pGrid->i_w, _pGrid->i_h);
    int total = i_w * i_h;
    for (int i = 0; i < total; ++i)
    {
        COPY_RValue(&m_pGrid[i], &_pGrid->m_pGrid[i]);
    }
}

void CDS_Grid::WriteToString(String& Result)
{
    CStream* pStr = new CStream(0);
    pStr->WriteInteger(602);
    pStr->WriteInteger(i_w);
    pStr->WriteInteger(i_h);
    for (int x = 0; x < i_w; ++x)
    {
        for (int y = 0; y < i_h; ++y)
        {
            WriteValue(*pStr, m_pGrid[x + (y * i_w)]);
        }
    }
    pStr->ConvertToString(Result);
    delete pStr;
}

bool CDS_Grid::ReadFromString(String str, bool _fLegacy)
{
    CStream* pStr = new CStream(0);
    pStr->ConvertFromString(str);
    int magic = pStr->ReadInteger();
    if (magic != 601 && magic != 602)
    {
        delete pStr;
        return false;
    }

    int w = pStr->ReadInteger();
    int h = pStr->ReadInteger();
    SetSize(w, h);

    int version = _fLegacy ? 1 : ((magic == 601) ? 2 : 0);
    for (int x = 0; x < i_w; ++x)
    {
        for (int y = 0; y < i_h; ++y)
        {
            ReadValue(m_pGrid[x + (y * i_w)], *pStr, version);
        }
    }

    delete pStr;
    return true;
}

void CDS_Grid::Resize(int w, int h)
{
    RValue* oldGrid = m_pGrid;
    int     oldW    = i_w;
    int     oldH    = i_h;

    m_pGrid = NULL;
    i_w     = 0;
    i_h     = 0;
    SetSize(w, h);

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            if (x < oldW && y < oldH)
            {
                Set(x, y, &oldGrid[x + (y * oldW)]);
            }
        }
    }

    if (oldGrid != NULL)
    {
        int oldTotal = oldW * oldH;
        for (int i = 0; i < oldTotal; ++i)
        {
            FREE_RValue(&oldGrid[i]);
        }
        MemoryManager::Free(oldGrid);
    }
}

void CDS_Grid::Clear(RValue* val)
{
    for (int x = 0; x < i_w; ++x)
    {
        for (int y = 0; y < i_h; ++y)
        {
            Set(x, y, val);
        }
    }
}

void CDS_Grid::Cell_Operation(int _id, int op, int x, int y, RValue* val)
{
    if (x < 0 || x >= i_w || y < 0 || y >= i_h)
    {
        dbg_csol.Output("Grid %d, index out of bounds writing [%d,%d] - size is [%d,%d]\n",
                        _id, x, y, i_w, i_h);
        return;
    }
    DoOperation(op, &m_pGrid[x + (y * i_w)], val);
}

void CDS_Grid::Region_Operation(int op, int x1, int y1, int x2, int y2, RValue* val)
{
    int minX = (x1 <= x2) ? x1 : x2;
    int maxX = (x1 >= x2) ? x1 : x2;
    if (minX < 0)
        minX = 0;
    if (maxX >= i_w)
        maxX = i_w - 1;

    int minY = (y1 <= y2) ? y1 : y2;
    int maxY = (y1 >= y2) ? y1 : y2;
    if (minY < 0)
        minY = 0;
    if (maxY >= i_h)
        maxY = i_h - 1;

    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            DoOperation(op, &m_pGrid[x + (y * i_w)], val);
        }
    }
}

void CDS_Grid::Disk_Operation(int op, double x, double y, double r, RValue* val)
{
    int minX = (floor(x - r) >= 0.0) ? (int)floor(x - r) : 0;
    int maxX = (int)fmin((double)(i_w - 1), ceil(x + r));
    int minY = (floor(y - r) >= 0.0) ? (int)floor(y - r) : 0;
    int maxY = (int)fmin((double)(i_h - 1), ceil(y + r));

    double r2 = r * r;
    for (int gx = minX; gx <= maxX; ++gx)
    {
        double dx2 = ((double)gx - x) * ((double)gx - x);
        for (int gy = minY; gy <= maxY; ++gy)
        {
            double dy = (double)gy - y;
            if (dx2 + dy * dy <= r2)
            {
                DoOperation(op, &m_pGrid[gx + (gy * i_w)], val);
            }
        }
    }
}

void CDS_Grid::Grid_Operation(int op, CDS_Grid* _pSrc, int x1, int y1, int x2, int y2, int xpos, int ypos)
{
    int sx1 = (x1 <= x2) ? x1 : x2;
    int sx2 = (x1 >= x2) ? x1 : x2;
    if (sx1 < 0)
        sx1 = 0;
    if (sx2 >= _pSrc->i_w)
        sx2 = _pSrc->i_w - 1;

    int sy1 = (y1 <= y2) ? y1 : y2;
    int sy2 = (y1 >= y2) ? y1 : y2;
    if (sy1 < 0)
        sy1 = 0;
    if (sy2 >= _pSrc->i_h)
        sy2 = _pSrc->i_h - 1;

    if (xpos < 0)
    {
        sx1 -= xpos;
        xpos = 0;
    }
    if (ypos < 0)
    {
        sy1 -= ypos;
        ypos = 0;
    }

    int dx = xpos - sx1;
    int dy = ypos - sy1;
    if (sx2 + dx >= i_w)
        sx2 = i_w - 1 - dx;
    if (sy2 + dy >= i_h)
        sy2 = i_h - 1 - dy;

    if (ypos <= sy1 && xpos <= sx1)
    {
        for (int x = sx1; x <= sx2; ++x)
        {
            for (int y = sy1; y <= sy2; ++y)
            {
                int tx = x + dx;
                int ty = y + dy;
                if (tx >= 0 && tx < i_w && ty >= 0 && ty < i_h &&
                    x >= 0 && x < _pSrc->i_w && y >= 0 && y < _pSrc->i_h)
                {
                    DoOperation(op, &m_pGrid[tx + (ty * i_w)], &_pSrc->m_pGrid[x + (y * _pSrc->i_w)]);
                }
            }
        }
    }
    else if (ypos <= sy1 && xpos > sx1)
    {
        for (int x = sx2; x >= sx1; --x)
        {
            for (int y = sy1; y <= sy2; ++y)
            {
                int tx = x + dx;
                int ty = y + dy;
                if (tx >= 0 && tx < i_w && ty >= 0 && ty < i_h &&
                    x >= 0 && x < _pSrc->i_w && y >= 0 && y < _pSrc->i_h)
                {
                    DoOperation(op, &m_pGrid[tx + (ty * i_w)], &_pSrc->m_pGrid[x + (y * _pSrc->i_w)]);
                }
            }
        }
    }
    else if (ypos > sy1 && xpos <= sx1)
    {
        for (int x = sx1; x <= sx2; ++x)
        {
            for (int y = sy2; y >= sy1; --y)
            {
                int tx = x + dx;
                int ty = y + dy;
                if (tx >= 0 && tx < i_w && ty >= 0 && ty < i_h &&
                    x >= 0 && x < _pSrc->i_w && y >= 0 && y < _pSrc->i_h)
                {
                    DoOperation(op, &m_pGrid[tx + (ty * i_w)], &_pSrc->m_pGrid[x + (y * _pSrc->i_w)]);
                }
            }
        }
    }
    else if (ypos > sy1 && xpos > sx1)
    {
        for (int x = sx2; x >= sx1; --x)
        {
            for (int y = sy2; y >= sy1; --y)
            {
                int tx = x + dx;
                int ty = y + dy;
                if (tx >= 0 && tx < i_w && ty >= 0 && ty < i_h &&
                    x >= 0 && x < _pSrc->i_w && y >= 0 && y < _pSrc->i_h)
                {
                    DoOperation(op, &m_pGrid[tx + (ty * i_w)], &_pSrc->m_pGrid[x + (y * _pSrc->i_w)]);
                }
            }
        }
    }
}

void CDS_Grid::Get_Sum(RValue& Result, int x1, int y1, int x2, int y2)
{
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int minX = (x1 <= x2) ? x1 : x2;
    int maxX = (x1 >= x2) ? x1 : x2;
    if (minX < 0)
        minX = 0;
    if (maxX >= i_w)
        maxX = i_w - 1;

    int minY = (y1 <= y2) ? y1 : y2;
    int maxY = (y1 >= y2) ? y1 : y2;
    if (minY < 0)
        minY = 0;
    if (maxY >= i_h)
        maxY = i_h - 1;

    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            Result.val += YYGetReal(&m_pGrid[x + (y * i_w)], 0);
        }
    }
}

void CDS_Grid::Get_Max(RValue& Result, int x1, int y1, int x2, int y2)
{
    int minX = (x1 <= x2) ? x1 : x2;
    int maxX = (x1 >= x2) ? x1 : x2;
    if (minX < 0)
        minX = 0;
    if (maxX >= i_w)
        maxX = i_w - 1;

    int minY = (y1 <= y2) ? y1 : y2;
    int maxY = (y1 >= y2) ? y1 : y2;
    if (minY < 0)
        minY = 0;
    if (maxY >= i_h)
        maxY = i_h - 1;

    const RValue* pBest = NULL;
    bool          mixed = false;
    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            const RValue* pCell = &m_pGrid[x + (y * i_w)];
            if (pBest == NULL)
            {
                pBest = pCell;
            }
            else
            {
                if (g_DebugMode && ((pBest->kind == VALUE_STRING) != (pCell->kind == VALUE_STRING)))
                {
                    mixed = true;
                }
                if (YYCompareVal(*pBest, *pCell, theprec) < 0)
                {
                    pBest = pCell;
                }
            }
        }
    }

    if (pBest != NULL)
    {
        if (mixed)
        {
            dbg_csol.Output("Warning:: ds_grid_get_max called on grid with mix of strings and numerical values\n");
        }
        COPY_RValue(&Result, pBest);
    }
}

void CDS_Grid::Get_Min(RValue& Result, int x1, int y1, int x2, int y2)
{
    int minX = (x1 <= x2) ? x1 : x2;
    int maxX = (x1 >= x2) ? x1 : x2;
    if (minX < 0)
        minX = 0;
    if (maxX >= i_w)
        maxX = i_w - 1;

    int minY = (y1 <= y2) ? y1 : y2;
    int maxY = (y1 >= y2) ? y1 : y2;
    if (minY < 0)
        minY = 0;
    if (maxY >= i_h)
        maxY = i_h - 1;

    const RValue* pBest = NULL;
    bool          mixed = false;
    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            const RValue* pCell = &m_pGrid[x + (y * i_w)];
            if (pBest == NULL)
            {
                pBest = pCell;
            }
            else
            {
                if (g_DebugMode && ((pBest->kind == VALUE_STRING) != (pCell->kind == VALUE_STRING)))
                {
                    mixed = true;
                }
                if (YYCompareVal(*pBest, *pCell, theprec) > 0)
                {
                    pBest = pCell;
                }
            }
        }
    }

    if (pBest != NULL)
    {
        if (mixed)
        {
            dbg_csol.Output("Warning:: ds_grid_get_min called on grid with mix of strings and numerical values\n");
        }
        COPY_RValue(&Result, pBest);
    }
}

void CDS_Grid::Get_Mean(RValue& Result, int x1, int y1, int x2, int y2)
{
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int minX = (x1 <= x2) ? x1 : x2;
    int maxX = (x1 >= x2) ? x1 : x2;
    if (minX < 0)
        minX = 0;
    if (maxX >= i_w)
        maxX = i_w - 1;

    int minY = (y1 <= y2) ? y1 : y2;
    int maxY = (y1 >= y2) ? y1 : y2;
    if (minY < 0)
        minY = 0;
    if (maxY >= i_h)
        maxY = i_h - 1;

    int    count = 0;
    double sum   = 0.0;
    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            const RValue& cell = m_pGrid[x + (y * i_w)];
            if (cell.kind == VALUE_REAL)
            {
                ++count;
                sum += cell.val;
                Result.val = sum;
            }
        }
    }

    if (count > 0)
    {
        Result.val = sum / (double)count;
    }
}

void CDS_Grid::Get_Disk_Sum(RValue& Result, double x, double y, double r)
{
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int minX = (floor(x - r) >= 0.0) ? (int)floor(x - r) : 0;
    int maxX = (int)fmin((double)(i_w - 1), ceil(x + r));
    int minY = (floor(y - r) >= 0.0) ? (int)floor(y - r) : 0;
    int maxY = (int)fmin((double)(i_h - 1), ceil(y + r));

    double r2  = r * r;
    double sum = 0.0;
    for (int gx = minX; gx <= maxX; ++gx)
    {
        double dx2 = ((double)gx - x) * ((double)gx - x);
        for (int gy = minY; gy <= maxY; ++gy)
        {
            double dy = (double)gy - y;
            if (dx2 + dy * dy <= r2)
            {
                const RValue& cell = m_pGrid[gx + (gy * i_w)];
                if (cell.kind == VALUE_REAL)
                {
                    sum += cell.val;
                    Result.val = sum;
                }
            }
        }
    }
}

void CDS_Grid::Get_Disk_Max(RValue& Result, double x, double y, double r)
{
    int minX = (floor(x - r) >= 0.0) ? (int)floor(x - r) : 0;
    int maxX = (int)fmin((double)(i_w - 1), ceil(x + r));
    int minY = (floor(y - r) >= 0.0) ? (int)floor(y - r) : 0;
    int maxY = (int)fmin((double)(i_h - 1), ceil(y + r));

    double        r2    = r * r;
    const RValue* pBest = NULL;
    bool          mixed = false;
    for (int gx = minX; gx <= maxX; ++gx)
    {
        double dx2 = ((double)gx - x) * ((double)gx - x);
        for (int gy = minY; gy <= maxY; ++gy)
        {
            double dy = (double)gy - y;
            if (dx2 + dy * dy <= r2)
            {
                const RValue* pCell = &m_pGrid[gx + (gy * i_w)];
                if (pBest == NULL)
                {
                    pBest = pCell;
                }
                else
                {
                    if (g_DebugMode && ((pBest->kind == VALUE_STRING) != (pCell->kind == VALUE_STRING)))
                    {
                        mixed = true;
                    }
                    if (YYCompareVal(*pBest, *pCell, theprec) < 0)
                    {
                        pBest = pCell;
                    }
                }
            }
        }
    }

    if (pBest != NULL)
    {
        if (mixed)
        {
            dbg_csol.Output("Warning:: ds_grid_get_max called on grid with mix of strings and numerical values\n");
        }
        COPY_RValue(&Result, pBest);
    }
}

void CDS_Grid::Get_Disk_Min(RValue& Result, double x, double y, double r)
{
    int minX = (floor(x - r) >= 0.0) ? (int)floor(x - r) : 0;
    int maxX = (int)fmin((double)(i_w - 1), ceil(x + r));
    int minY = (floor(y - r) >= 0.0) ? (int)floor(y - r) : 0;
    int maxY = (int)fmin((double)(i_h - 1), ceil(y + r));

    double        r2    = r * r;
    const RValue* pBest = NULL;
    bool          mixed = false;
    for (int gx = minX; gx <= maxX; ++gx)
    {
        double dx2 = ((double)gx - x) * ((double)gx - x);
        for (int gy = minY; gy <= maxY; ++gy)
        {
            double dy = (double)gy - y;
            if (dx2 + dy * dy <= r2)
            {
                const RValue* pCell = &m_pGrid[gx + (gy * i_w)];
                if (pBest == NULL)
                {
                    pBest = pCell;
                }
                else
                {
                    if (g_DebugMode && ((pBest->kind == VALUE_STRING) != (pCell->kind == VALUE_STRING)))
                    {
                        mixed = true;
                    }
                    if (YYCompareVal(*pBest, *pCell, theprec) > 0)
                    {
                        pBest = pCell;
                    }
                }
            }
        }
    }

    if (pBest != NULL)
    {
        if (mixed)
        {
            dbg_csol.Output("Warning:: ds_grid_get_disk_min called on grid with mix of strings and numerical values\n");
        }
        COPY_RValue(&Result, pBest);
    }
}

void CDS_Grid::Get_Disk_Mean(RValue& Result, double x, double y, double r)
{
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int minX = (floor(x - r) >= 0.0) ? (int)floor(x - r) : 0;
    int maxX = (int)fmin((double)(i_w - 1), ceil(x + r));
    int minY = (floor(y - r) >= 0.0) ? (int)floor(y - r) : 0;
    int maxY = (int)fmin((double)(i_h - 1), ceil(y + r));

    double r2    = r * r;
    int    count = 0;
    double sum   = 0.0;
    for (int gx = minX; gx <= maxX; ++gx)
    {
        double dx2 = ((double)gx - x) * ((double)gx - x);
        for (int gy = minY; gy <= maxY; ++gy)
        {
            double dy = (double)gy - y;
            if (dx2 + dy * dy <= r2)
            {
                const RValue& cell = m_pGrid[gx + (gy * i_w)];
                if (cell.kind == VALUE_REAL)
                {
                    ++count;
                    sum += cell.val;
                    Result.val = sum;
                }
            }
        }
    }

    if (count > 0)
    {
        Result.val = sum / (double)count;
    }
}

void CDS_Grid::Value_Exists(RValue& Result, int x1, int y1, int x2, int y2, RValue* val)
{
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int minX = (x1 <= x2) ? x1 : x2;
    int maxX = (x1 >= x2) ? x1 : x2;
    if (minX < 0)
        minX = 0;
    if (maxX >= i_w)
        maxX = i_w - 1;

    int minY = (y1 <= y2) ? y1 : y2;
    int maxY = (y1 >= y2) ? y1 : y2;
    if (minY < 0)
        minY = 0;
    if (maxY >= i_h)
        maxY = i_h - 1;

    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            if (YYCompareVal(m_pGrid[x + (y * i_w)], *val, theprec) == 0)
            {
                Result.val = 1.0;
                return;
            }
        }
    }
}

void CDS_Grid::Value_X(RValue& Result, int x1, int y1, int x2, int y2, RValue* val)
{
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int minX = (x1 <= x2) ? x1 : x2;
    int maxX = (x1 >= x2) ? x1 : x2;
    if (minX < 0)
        minX = 0;
    if (maxX >= i_w)
        maxX = i_w - 1;

    int minY = (y1 <= y2) ? y1 : y2;
    int maxY = (y1 >= y2) ? y1 : y2;
    if (minY < 0)
        minY = 0;
    if (maxY >= i_h)
        maxY = i_h - 1;

    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            if (YYCompareVal(m_pGrid[x + (y * i_w)], *val, theprec) == 0)
            {
                Result.val = (double)x;
                return;
            }
        }
    }
}

void CDS_Grid::Value_Y(RValue& Result, int x1, int y1, int x2, int y2, RValue* val)
{
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int minX = (x1 <= x2) ? x1 : x2;
    int maxX = (x1 >= x2) ? x1 : x2;
    if (minX < 0)
        minX = 0;
    if (maxX >= i_w)
        maxX = i_w - 1;

    int minY = (y1 <= y2) ? y1 : y2;
    int maxY = (y1 >= y2) ? y1 : y2;
    if (minY < 0)
        minY = 0;
    if (maxY >= i_h)
        maxY = i_h - 1;

    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            if (YYCompareVal(m_pGrid[x + (y * i_w)], *val, theprec) == 0)
            {
                Result.val = (double)y;
                return;
            }
        }
    }
}

void CDS_Grid::Value_Disk_Exists(RValue& Result, double x, double y, double r, RValue* val)
{
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    int minX = (floor(x - r) >= 0.0) ? (int)floor(x - r) : 0;
    int maxX = (int)fmin((double)(i_w - 1), ceil(x + r));
    int minY = (floor(y - r) >= 0.0) ? (int)floor(y - r) : 0;
    int maxY = (int)fmin((double)(i_h - 1), ceil(y + r));

    double r2 = r * r;
    for (int gx = minX; gx <= maxX; ++gx)
    {
        double dx2 = ((double)gx - x) * ((double)gx - x);
        for (int gy = minY; gy <= maxY; ++gy)
        {
            double dy = (double)gy - y;
            if (dx2 + dy * dy <= r2)
            {
                if (YYCompareVal(m_pGrid[gx + (gy * i_w)], *val, theprec) == 0)
                {
                    Result.val = 1.0;
                    return;
                }
            }
        }
    }
}

void CDS_Grid::Value_Disk_X(RValue& Result, double x, double y, double r, RValue* val)
{
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int minX = (floor(x - r) >= 0.0) ? (int)floor(x - r) : 0;
    int maxX = (int)fmin((double)(i_w - 1), ceil(x + r));
    int minY = (floor(y - r) >= 0.0) ? (int)floor(y - r) : 0;
    int maxY = (int)fmin((double)(i_h - 1), ceil(y + r));

    double r2 = r * r;
    for (int gx = minX; gx <= maxX; ++gx)
    {
        double dx2 = ((double)gx - x) * ((double)gx - x);
        for (int gy = minY; gy <= maxY; ++gy)
        {
            double dy = (double)gy - y;
            if (dx2 + dy * dy <= r2)
            {
                if (YYCompareVal(m_pGrid[gx + (gy * i_w)], *val, theprec) == 0)
                {
                    Result.val = (double)gx;
                    return;
                }
            }
        }
    }
}

void CDS_Grid::Value_Disk_Y(RValue& Result, double x, double y, double r, RValue* val)
{
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int minX = (floor(x - r) >= 0.0) ? (int)floor(x - r) : 0;
    int maxX = (int)fmin((double)(i_w - 1), ceil(x + r));
    int minY = (floor(y - r) >= 0.0) ? (int)floor(y - r) : 0;
    int maxY = (int)fmin((double)(i_h - 1), ceil(y + r));

    double r2 = r * r;
    for (int gx = minX; gx <= maxX; ++gx)
    {
        double dx2 = ((double)gx - x) * ((double)gx - x);
        for (int gy = minY; gy <= maxY; ++gy)
        {
            double dy = (double)gy - y;
            if (dx2 + dy * dy <= r2)
            {
                if (YYCompareVal(m_pGrid[gx + (gy * i_w)], *val, theprec) == 0)
                {
                    Result.val = (double)gy;
                    return;
                }
            }
        }
    }
}

void CDS_Grid::Shuffle()
{
    RValue tmp;
    memset(&tmp, 0, sizeof(tmp));

    int iterations = 8 * i_w * i_h;
    for (int i = 0; i < iterations; ++i)
    {
        int x1 = (int)YYRandom(i_w);
        int x2 = (int)YYRandom(i_w);
        int y1 = (int)YYRandom(i_h);
        int y2 = (int)YYRandom(i_h);

        if (x1 != x2 || y1 != y2)
        {
            COPY_RValue(&tmp, &m_pGrid[x1 + (y1 * i_w)]);
            Set(x1, y1, &m_pGrid[x2 + (y2 * i_w)]);
            Set(x2, y2, &tmp);
            FREE_RValue(&tmp);
        }
    }
}

int FUNC_GridSort(const void* _p0, const void* _p1)
{
    int           row0 = *(const int*)_p0;
    int           row1 = *(const int*)_p1;
    const RValue* v0   = &g_pCurrGrid->m_pGrid[g_sortColumn + (row0 * g_pCurrGrid->i_w)];
    const RValue* v1   = &g_pCurrGrid->m_pGrid[g_sortColumn + (row1 * g_pCurrGrid->i_w)];
    int           cmp  = 0;
    if (v0 != NULL && v1 != NULL)
    {
        cmp = YYCompareVal(*v0, *v1, theprec);
    }
    return g_ascending * cmp;
}

void CDS_Grid::Sort(int _column, int _ascending)
{
    if (_column >= i_w)
    {
        return;
    }

    g_sortColumn = _column;
    g_ascending  = _ascending;
    g_pCurrGrid  = this;

    int* rowIndices = (int*)alloca(sizeof(int) * (size_t)i_h);
    for (int i = 0; i < i_h; ++i)
    {
        rowIndices[i] = i;
    }

    qsort(rowIndices, (size_t)i_h, sizeof(int), FUNC_GridSort);

    RValue* pCopy = (RValue*)MemoryManager::Alloc(sizeof(RValue) * (size_t)(i_h * i_w), __FILE__, __LINE__, true);
    for (int y = 0; y < i_h; ++y)
    {
        for (int x = 0; x < i_w; ++x)
        {
            pCopy[x + (y * i_w)] = m_pGrid[x + (y * i_w)];
        }
    }

    for (int y = 0; y < i_h; ++y)
    {
        int srcRow = rowIndices[y];
        if (srcRow != y)
        {
            for (int x = 0; x < i_w; ++x)
            {
                m_pGrid[x + (y * i_w)] = pCopy[x + (srcRow * i_w)];
            }
        }
    }

    MemoryManager::Free(pCopy);
}

void CDS_Grid::Mark4GC(uint32* _pM, int _num)
{
    for (int y = 0; y < i_h; ++y)
    {
        for (int x = 0; x < i_w; ++x)
        {
            RVALUE_GC(&m_pGrid[x + (y * i_w)], _pM, _num);
        }
    }
}

void CDS_Grid::Add4GC(CGCGeneration* _pGen)
{
    for (int y = 0; y < i_h; ++y)
    {
        for (int x = 0; x < i_w; ++x)
        {
            RVALUE_GC_ADDROOT(&m_pGrid[x + (y * i_w)], _pGen);
        }
    }
}

void CDS_Grid::MarkOnlyChildren4GC(uint32* _pM, int _num)
{
    for (int y = 0; y < i_h; ++y)
    {
        for (int x = 0; x < i_w; ++x)
        {
            RVALUE_GC_THISONLY(&m_pGrid[x + (y * i_w)], _pM, _num);
        }
    }
}

// ============================================================================
// High-level C / runtime DS helpers (0x006696c0 .. 0x0066a1d9)
// ============================================================================

int CreateDsMap(int _num, ...)
{
    CDS_Map* pMap = new CDS_Map();

    va_list args;
    va_start(args, _num);
    for (int i = 0; i < _num; ++i)
    {
        RValue keyVal;
        RValue dataVal;
        memset(&keyVal, 0, sizeof(keyVal));
        memset(&dataVal, 0, sizeof(dataVal));

        keyVal.kind = VALUE_STRING;
        const char* pKey = va_arg(args, const char*);
        YYSetString(&keyVal, pKey);

        double      realVal = va_arg(args, double);
        const char* strVal  = va_arg(args, const char*);
        if (strVal != NULL)
        {
            YYSetString(&dataVal, strVal);
        }
        else
        {
            dataVal.val  = realVal;
            dataVal.kind = VALUE_REAL;
        }

        pMap->Add(&keyVal, &dataVal);
        FREE_RValue(&keyVal);
        FREE_RValue(&dataVal);
    }
    va_end(args);

    int index = FindFreeDsMapIndex();
    themaps.arr[index] = pMap;
    return index;
}

CDS_Map* GetDsMap(int _num)
{
    if (_num >= 0 && _num < themaps.length)
    {
        DS_AutoMutex lock;
        return themaps.arr[_num];
    }
    return NULL;
}

bool AddToDsMap(int _num, char* _pKey, double _val)
{
    if (_pKey == NULL)
    {
        return false;
    }

    CDS_Map* pMap = GetDsMap(_num);
    if (pMap == NULL)
    {
        return false;
    }

    RValue keyVal;
    RValue dataVal;
    memset(&keyVal, 0, sizeof(keyVal));
    memset(&dataVal, 0, sizeof(dataVal));

    keyVal.kind  = VALUE_STRING;
    YYSetString(&keyVal, _pKey);
    dataVal.val  = _val;
    dataVal.kind = VALUE_REAL;

    pMap->Add(&keyVal, &dataVal);
    FREE_RValue(&keyVal);
    FREE_RValue(&dataVal);
    return true;
}

bool AddToDsMap(int _num, char* _pKey, char* _pS)
{
    if (_pKey == NULL)
    {
        return false;
    }

    CDS_Map* pMap = GetDsMap(_num);
    if (pMap == NULL)
    {
        return false;
    }

    RValue keyVal;
    RValue dataVal;
    memset(&keyVal, 0, sizeof(keyVal));
    memset(&dataVal, 0, sizeof(dataVal));

    keyVal.kind = VALUE_STRING;
    YYSetString(&keyVal, _pKey);
    YYSetString(&dataVal, _pS);

    pMap->Add(&keyVal, &dataVal);
    FREE_RValue(&keyVal);
    FREE_RValue(&dataVal);
    return true;
}

void DestroyDsMap(int _map)
{
    RValue arg;
    RValue res;
    res.v32  = 0;
    arg.kind = VALUE_REAL;
    arg.val  = (double)_map;
    F_DsMapDestroy(res, NULL, NULL, 1, &arg);
}

void DestroyDsList(int _index)
{
    RValue arg;
    RValue res;
    res.v32  = 0;
    arg.kind = VALUE_REAL;
    arg.val  = (double)_index;
    F_DsListDestroy(res, NULL, NULL, 1, &arg);
}

int DsQueueCreate()
{
    RValue res;
    res.v32 = 0;
    F_DsQueueCreate(res, NULL, NULL, 0, NULL);
    return (int)lrint(res.val);
}

void DsQueueEnqueue(int _dsqueue, int _num, ...)
{
    if (_dsqueue < 0)
    {
        return;
    }

    RValue args[2];
    RValue res;
    res.v32     = 0;
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_dsqueue;

    va_list ap;
    va_start(ap, _num);
    for (int i = 0; i < _num; ++i)
    {
        double      realVal = va_arg(ap, double);
        const char* strVal  = va_arg(ap, const char*);
        args[1].kind = VALUE_REAL;
        args[1].val  = realVal;
        if (strVal != NULL)
        {
            YYSetString(&args[1], strVal);
        }
        F_DsQueueEnqueue(res, NULL, NULL, 2, args);
    }
    va_end(ap);
}

void DsQueueEnqueuePtr(int _dsqueue, int _num, ...)
{
    if (_dsqueue < 0)
    {
        return;
    }

    RValue args[2];
    RValue res;
    res.v32       = 0;
    args[0].flags = 0;
    args[0].kind  = VALUE_REAL;
    args[0].val   = (double)_dsqueue;
    args[1].v64   = 0;
    args[1].flags = 0;
    args[1].kind  = VALUE_UNSET;

    va_list ap;
    va_start(ap, _num);
    for (int i = 0; i < _num; ++i)
    {
        double realVal = va_arg(ap, double);
        void*  ptrVal  = va_arg(ap, void*);
        args[1].kind = VALUE_REAL;
        args[1].val  = realVal;
        if (ptrVal != NULL)
        {
            args[1].ptr  = ptrVal;
            args[1].kind = VALUE_PTR;
        }
        F_DsQueueEnqueue(res, NULL, NULL, 2, args);
    }
    va_end(ap);
}

void DsQueueDequeue(int _dsqueue, RValue& Result)
{
    if (_dsqueue < 0)
    {
        return;
    }
    RValue arg;
    arg.kind = VALUE_REAL;
    arg.val  = (double)_dsqueue;
    F_DsQueueDequeue(Result, NULL, NULL, 1, &arg);
}

int DsQueueSize(int _dsqueue)
{
    if (_dsqueue < 0)
    {
        return 0;
    }
    RValue arg;
    RValue res;
    res.v32  = 0;
    arg.kind = VALUE_REAL;
    arg.val  = (double)_dsqueue;
    F_DsQueueSize(res, NULL, NULL, 1, &arg);
    return (int)lrint(res.val);
}

void DsQueueClear(int _dsqueue)
{
    if (_dsqueue < 0)
    {
        return;
    }
    RValue arg;
    RValue res;
    res.v32  = 0;
    arg.kind = VALUE_REAL;
    arg.val  = (double)_dsqueue;
    F_DsQueueClear(res, NULL, NULL, 1, &arg);
}

void FreeAllDataStructures()
{
    DS_AutoMutex lock;

    for (int i = 0; i < mapnumb; ++i)
    {
        DestroyDsMap(i);
    }

    for (int i = 0; i < listnumb; ++i)
    {
        DestroyDsList(i);
    }

    int         numStacks = 0;
    CDS_Stack** ppStacks  = GetTheStacks(numStacks);
    for (int i = 0; i < numStacks; ++i)
    {
        if (ppStacks[i] != NULL)
        {
            delete ppStacks[i];
            ppStacks[i] = NULL;
        }
    }

    int         numQueues = 0;
    CDS_Queue** ppQueues  = GetTheQueues(numQueues);
    for (int i = 0; i < numQueues; ++i)
    {
        if (ppQueues[i] != NULL)
        {
            delete ppQueues[i];
            ppQueues[i] = NULL;
        }
    }

    int        numGrids = 0;
    CDS_Grid** ppGrids  = GetTheGrids(numGrids);
    for (int i = 0; i < numGrids; ++i)
    {
        if (ppGrids[i] != NULL)
        {
            delete ppGrids[i];
            ppGrids[i] = NULL;
        }
    }

    int            numPrios = 0;
    CDS_Priority** ppPrios  = GetThePriorityQueues(numPrios);
    for (int i = 0; i < numPrios; ++i)
    {
        if (ppPrios[i] != NULL)
        {
            delete ppPrios[i];
            ppPrios[i] = NULL;
        }
    }

    g_Network_DSMAP  = -1;
    g_HTTP_AsyncLoad = -1;
}
