// ============================================================================
// Files/Code/Code_Main.cpp
// Core GML execution infrastructure:
//   - CCode lifecycle, WAD/YYC/debug-info binding, and global code block list
//   - Argument type extraction (YYGet*) and RValue conversions (*_RValue)
//   - Copy-on-write 2D RValue array accessors (GET_RValue, SET_RValue, ARRAY_*)
//   - RValue binary buffer serialization (RValue::Serialise / DeSerialise)
//   - YYAlloc / YYRealloc / YYFree wrappers and VM/YYC ExecuteIt dispatch
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/CRC.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Runner/YYFile.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Code/Code_Main.h"


extern bool MemoryInWad(void* _pMem);

#include "Files/Code/VMBuffer.h"
#include "Files/Debug/Profiler.h"


// Forward VM::Exec entry point (defined in Files/Code/VM_Exec.cpp)
class VM
{
public:
    static void Exec(CCode* _pCode, YYObjectBase* _pSelf, YYObjectBase* _pOther, RValue* _pRes,
                     YYObjectBase* _pLocals, int _argc, RValue* _pArgs, int _flags, YYObjectBase* _pScopeHead);
};


// External runtime / VM / JavaScript helpers
extern RFunction* g_pFunction;
extern bool       g_fVMUse;
extern bool       g_fIndexOutOfRange;
extern int        g_nIndexOutOfRange1;
extern int        g_nIndexOutOfRange2;
extern int        g_nMaxIndexRange1;
extern int        g_nMaxIndexRange2;

bool JS_IsCallable_Object(YYObjectBase* _pObj);
bool JS_IsCallable(RValue& _val);
void JS_GetProperty(YYObjectBase* _pObj, RValue* _pRes, const char* _pName);
void Call_RValue(YYObjectBase* _pObj, RValue* _pRes, RValue* _pFunc, int _argc, RValue* _pArgs);
void F_JS_ToNumber(RValue& _result, RValue& _val);

// ============================================================================
// Global code execution state (Files/Code/Code_Main.cpp:51-59, 915-917)
// ============================================================================

bool    Argument_Relative         = false;
RValue* Argument                  = NULL;

int     g_TotalCodeBlocks         = 0;
CCode*  g_pFirstCode              = NULL;

CCode** g_ppCodeEntries           = NULL;
int     g_nCodeEntries            = 0;
int     g_nCodeCurrEntry          = 0;

int     g_countSTRING_RValue      = 0;
uint32  g_countInOutSTRING_RValue = 0;
uint32  g_comparisonSTRING_RValue = 0;

// ============================================================================
// RValue type inspection & GML function argument extractors
// ============================================================================

const char* KindName(const RValue* _pV)
{
    switch (KIND_RValue(_pV))
    {
        case VALUE_REAL:      return "number";
        case VALUE_STRING:    return "string";
        case VALUE_ARRAY:     return "array";
        case VALUE_PTR:       return "ptr";
        case VALUE_VEC3:      return "vec3";
        case VALUE_UNDEFINED: return "undefined";
        case VALUE_OBJECT:    return JS_IsCallable_Object(_pV->pObj) ? "method" : "object";
        case VALUE_INT32:     return "int32";
        case VALUE_VEC4:      return "vec4";
        case VALUE_VEC44:     return "vec44";
        case VALUE_INT64:     return "int64";
        case VALUE_ACCESSOR:  return "accessor";
        case VALUE_NULL:      return "null";
        case VALUE_BOOL:      return "bool";
        case VALUE_ITERATOR:  return "iterator";
        default:              return "unknown";
    }
}

intptr_t YYGetPtrOrInt(const RValue* _pV, int _argNum)
{
    const RValue* pV = &_pV[_argNum];
    switch (KIND_RValue(pV))
    {
        case VALUE_REAL:  return (intptr_t)(int)pV->val;
        case VALUE_PTR:   return (intptr_t)pV->ptr;
        case VALUE_INT32: return (intptr_t)pV->v32;
        case VALUE_INT64: return (intptr_t)pV->v64;
        default:
            YYError("%s argument %d incorrect type (%s) expecting a Number or Pointer",
                    g_pFunction->f_name, _argNum + 1, KindName(pV));
            return -1;
    }
}

bool YYGetBool(const RValue* _pV, int _argNum)
{
    const RValue* pV = &_pV[_argNum];
    switch (KIND_RValue(pV))
    {
        case VALUE_REAL:  return pV->val > 0.5;
        case VALUE_INT32: return pV->v32 > 0;
        case VALUE_INT64: return pV->v64 > 0;
        case VALUE_BOOL:  return pV->val != 0.0;
        default:
            YYError("%s argument %d incorrect type (%s) expecting a Number (YYGB)",
                    g_pFunction->f_name, _argNum + 1, KindName(pV));
            return false;
    }
}

int32 YYGetInt32(const RValue* _pV, int _argNum)
{
    const RValue* pV = &_pV[_argNum];
    switch (KIND_RValue(pV))
    {
        case VALUE_REAL:
        case VALUE_BOOL:
            return (int32)(int64)pV->val;
        case VALUE_STRING:
        case VALUE_OBJECT:
        {
            RValue converted;
            F_JS_ToNumber(converted, *(RValue*)pV);
            return YYGetInt32(&converted, 0);
        }
        case VALUE_INT32:
        case VALUE_INT64:
            return pV->v32;
        default:
            YYError("%s argument %d incorrect type (%s) expecting a Number (YYGI32)",
                    g_pFunction->f_name, _argNum + 1, KindName(pV));
            return 0;
    }
}

uint32 YYGetUint32(const RValue* _pV, int _argNum)
{
    const RValue* pV = &_pV[_argNum];
    switch (KIND_RValue(pV))
    {
        case VALUE_REAL:
        case VALUE_BOOL:
            return (uint32)pV->val;
        case VALUE_STRING:
        case VALUE_OBJECT:
        {
            RValue converted;
            F_JS_ToNumber(converted, *(RValue*)pV);
            return YYGetUint32(&converted, 0);
        }
        case VALUE_INT32:
        case VALUE_INT64:
            return (uint32)pV->v32;
        default:
            YYError("%s argument %d incorrect type (%s) expecting a Number (YYGU32)",
                    g_pFunction->f_name, _argNum + 1, KindName(pV));
            return 0;
    }
}

int64 YYGetInt64(const RValue* _pV, int _argNum)
{
    const RValue* pV = &_pV[_argNum];
    switch (KIND_RValue(pV))
    {
        case VALUE_REAL:
        case VALUE_BOOL:
            return (int64)pV->val;
        case VALUE_STRING:
        case VALUE_OBJECT:
        {
            RValue converted;
            F_JS_ToNumber(converted, *(RValue*)pV);
            return YYGetInt64(&converted, 0);
        }
        case VALUE_INT32:
            return (int64)pV->v32;
        case VALUE_INT64:
            return pV->v64;
        default:
            YYError("%s argument %d incorrect type (%s) expecting a Number",
                    g_pFunction->f_name, _argNum + 1, KindName(pV));
            return 0;
    }
}

double YYGetReal(const RValue* _pV, int _argNum)
{
    const RValue* pV = &_pV[_argNum];
    switch (KIND_RValue(pV))
    {
        case VALUE_REAL:
        case VALUE_BOOL:
            return pV->val;
        case VALUE_STRING:
        case VALUE_OBJECT:
        {
            RValue converted;
            F_JS_ToNumber(converted, *(RValue*)pV);
            return converted.val;
        }
        case VALUE_INT32:
            return (double)pV->v32;
        case VALUE_INT64:
            return (double)pV->v64;
        default:
            YYError("%s argument %d incorrect type (%s) expecting a Number (YYGR)",
                    g_pFunction->f_name, _argNum + 1, KindName(pV));
            return 0.0;
    }
}

void* YYGetPtr(const RValue* _pV, int _argNum)
{
    const RValue* pV = &_pV[_argNum];
    if (KIND_RValue(pV) == VALUE_PTR)
    {
        return pV->ptr;
    }

    YYError("%s argument %d incorrect type (%s) expecting a Pointer",
            g_pFunction->f_name, _argNum + 1, KindName(pV));
    return NULL;
}

float YYGetFloat(const RValue* _pV, int _argNum)
{
    const RValue* pV = &_pV[_argNum];
    switch (KIND_RValue(pV))
    {
        case VALUE_REAL:
        case VALUE_BOOL:
            return (float)pV->val;
        case VALUE_INT32:
            return (float)pV->v32;
        case VALUE_INT64:
            return (float)pV->v64;
        default:
            YYError("%s argument %d incorrect type (%s) expecting a Number (YYGF)",
                    g_pFunction->f_name, _argNum + 1, KindName(pV));
            return 0.0f;
    }
}

const char* YYGetString(const RValue* _pV, int _argNum)
{
    const RValue* pV = &_pV[_argNum];
    switch (KIND_RValue(pV))
    {
        case VALUE_STRING:
            return GET_STRING_RValue(pV);
        case VALUE_REAL:
        case VALUE_OBJECT:
        case VALUE_INT32:
        case VALUE_INT64:
        case VALUE_BOOL:
        {
            int   maxLen   = 16;
            char* pBase    = (char*)MemoryManager::Alloc((size_t)maxLen, __FILE__, __LINE__, true);
            char* pCurrent = pBase;
            *pBase = '\0';
            STRING_RValue(&pCurrent, &pBase, &maxLen, pV);
            return pBase;
        }
        default:
            YYError("%s argument %d incorrect type (%s) expecting a String (YYGS)",
                    g_pFunction->f_name, _argNum + 1, KindName(pV));
            return NULL;
    }
}

// ============================================================================
// STRING_RValue formatting helper & implementation (Code_Main.cpp:907-1045)
// ============================================================================

static void AppendStringToBuffer(char** _ppCurrent, char** _ppBase, int* _pMaxLen, const char* _pStr)
{
    int curOffset = (int)(*_ppCurrent - *_ppBase);
    int len       = (int)strlen(_pStr);
    if (*_pMaxLen < (curOffset + len + 1))
    {
        int newLen = yymax(*_pMaxLen * 2, curOffset + len + 2);
        *_ppBase    = (char*)MemoryManager::ReAlloc(*_ppBase, (size_t)newLen, __FILE__, __LINE__, false);
        *_ppCurrent = *_ppBase + curOffset;
        *_pMaxLen   = newLen;
    }
    strcpy(*_ppCurrent, _pStr);
    *_ppCurrent += len;
}

void STRING_RValue(char** _ppCurrent, char** _ppBase, int* _pMaxLen, const RValue* _pV)
{
    int curCount = ++g_countSTRING_RValue;
    if (g_countInOutSTRING_RValue == 0)
    {
        g_comparisonSTRING_RValue = (uint32)curCount;
    }
    ++g_countInOutSTRING_RValue;

    if (KIND_RValue(_pV) == VALUE_UNSET)
    {
        YYError("STRING argument is unset");
    }
    else
    {
        char buf[512];
        switch (KIND_RValue(_pV))
        {
            case VALUE_REAL:
            {
                double val = _pV->val;
                if (isnan(val))
                {
                    AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, "NaN");
                }
                else
                {
                    int64 i64 = (int64)val;
                    if (val == (double)i64)
                    {
                        snprintf(buf, 256, "%lld", (long long)i64);
                    }
                    else
                    {
                        snprintf(buf, sizeof(buf), "%.2f", val);
                    }
                    AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, buf);
                }
                break;
            }

            case VALUE_STRING:
            {
                const char* pStr = GET_STRING_RValue(_pV);
                if (pStr != NULL)
                {
                    AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, pStr);
                }
                break;
            }

            case VALUE_ARRAY:
            {
                AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, "{ ");
                RefDynamicArrayOfRValue* pRef = _pV->pRefArray;
                if ((pRef != NULL) && ((uint32)pRef->visited < g_comparisonSTRING_RValue))
                {
                    pRef->visited = g_countSTRING_RValue;
                    for (int i = 0; i < pRef->length; ++i)
                    {
                        if (pRef->length > 0)
                        {
                            AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, "{ ");
                        }
                        DynamicArrayOfRValue* pRow = &pRef->pArray[i];
                        for (int j = 0; j < pRow->length; ++j)
                        {
                            if (j != 0)
                            {
                                AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, ",");
                                g_comparisonSTRING_RValue = (uint32)g_countSTRING_RValue;
                            }
                            STRING_RValue(_ppCurrent, _ppBase, _pMaxLen, &pRow->arr[j]);
                        }
                        if (pRef->length > 0)
                        {
                            AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, " }, ");
                        }
                    }
                }
                AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, " }");
                break;
            }

            case VALUE_PTR:
                snprintf(buf, 256, "%p", _pV->ptr);
                AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, buf);
                break;

            case VALUE_UNDEFINED:
                AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, "undefined");
                break;

            case VALUE_OBJECT:
            {
                YYObjectBase* pObj = _pV->pObj;
                if (pObj != NULL)
                {
                    if (pObj->m_visited < g_comparisonSTRING_RValue)
                    {
                        pObj->m_visited = (uint32)curCount;
                        RValue prop;
                        prop.kind = VALUE_UNDEFINED;
                        JS_GetProperty(pObj, &prop, "toString");
                        if (JS_IsCallable(prop))
                        {
                            RValue callRes;
                            CLEAR_RValue(callRes);
                            Call_RValue(pObj, &callRes, &prop, 0, NULL);
                            if (callRes.kind == VALUE_STRING)
                            {
                                const char* pStr = callRes.pRefString->get();
                                if (pStr != NULL)
                                {
                                    AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, pStr);
                                }
                            }
                            FREE_RValue(&callRes);
                        }
                    }
                }
                else
                {
                    AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, "null");
                }
                break;
            }

            case VALUE_INT32:
                snprintf(buf, 256, "%d", _pV->v32);
                AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, buf);
                break;

            case VALUE_INT64:
                snprintf(buf, 256, "%lld", (long long)_pV->v64);
                AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, buf);
                break;

            case VALUE_BOOL:
                AppendStringToBuffer(_ppCurrent, _ppBase, _pMaxLen, (_pV->val != 0.0) ? "1" : "0");
                break;

            default:
                break;
        }
    }

    --g_countInOutSTRING_RValue;
}

// ============================================================================
// Global code entry table (Files/Code/Code_Main.cpp:448-484)
// ============================================================================

int Code_CreateEntry(uint32 _index, bool _flag)
{
    if (g_nCodeCurrEntry >= g_nCodeEntries)
    {
        int newSize = (g_nCodeEntries * 3 + 1) / 2;
        if (newSize == 0)
        {
            newSize = g_nYYCode;
        }
        g_ppCodeEntries = (CCode**)MemoryManager::ReAlloc(g_ppCodeEntries, sizeof(CCode*) * (size_t)newSize, __FILE__, __LINE__, false);
        g_nCodeEntries  = newSize;
    }

    if (g_ppCodeEntries == NULL)
    {
        return 0;
    }

    CCode* pCode = NULL;
    if ((g_fCompiledToVM || g_fYYC) && (_index != (uint32)-1))
    {
        pCode = new CCode((int)_index, _flag);
    }

    int entryIdx = g_nCodeCurrEntry++;
    g_ppCodeEntries[entryIdx] = pCode;
    return entryIdx;
}

CCode* Code_GetEntry(int _index)
{
    if (_index < g_nCodeCurrEntry)
    {
        return g_ppCodeEntries[_index];
    }
    return NULL;
}

// ============================================================================
// Reference-counted 2D RValue arrays & copy-on-write helpers
// ============================================================================

RefDynamicArrayOfRValue* ARRAY_RefAlloc(void* pOwner)
{
    RefDynamicArrayOfRValue* pRef = (RefDynamicArrayOfRValue*)MemoryManager::Alloc(
        sizeof(RefDynamicArrayOfRValue), __FILE__, __LINE__, true);
    pRef->refcount = 0;
    pRef->pArray   = NULL;
    pRef->pOwner   = NULL;
    pRef->visited  = 0;
    pRef->length   = 0;
    pRef->refcount = 1;
    pRef->pOwner   = pOwner;
    return pRef;
}

RefDynamicArrayOfRValue* CopyRefArrayAndUnref(RefDynamicArrayOfRValue* _pSource, void* _pOwner)
{
    if (_pSource == NULL)
    {
        return NULL;
    }

    RefDynamicArrayOfRValue* pDest = ARRAY_RefAlloc(_pOwner);
    pDest->length = _pSource->length;
    pDest->pArray = NULL;

    if (_pSource->length > 0)
    {
        MemoryManager::SetLength((void**)&pDest->pArray, sizeof(DynamicArrayOfRValue) * (size_t)_pSource->length, __FILE__, __LINE__);
        for (int i = 0; i < pDest->length; ++i)
        {
            DynamicArrayOfRValue* pSrcRow  = &_pSource->pArray[i];
            DynamicArrayOfRValue* pDestRow = &pDest->pArray[i];
            if (pSrcRow->length <= 0)
            {
                pDestRow->length = 0;
                pDestRow->arr    = NULL;
            }
            else
            {
                pDestRow->length = pSrcRow->length;
                MemoryManager::SetLength((void**)&pDestRow->arr, sizeof(RValue) * (size_t)pSrcRow->length, __FILE__, __LINE__);
                for (int j = 0; j < pSrcRow->length; ++j)
                {
                    COPY_RValue(&pDestRow->arr[j], &pSrcRow->arr[j]);
                }
            }
        }
    }

    --_pSource->refcount;
    return pDest;
}

void DEEP_COPY_RValue(RValue* _pDest, const RValue* _pSource)
{
    _pDest->kind = _pSource->kind;
    switch (KIND_RValue(_pSource))
    {
        case VALUE_REAL:
        case VALUE_INT64:
            _pDest->v64 = _pSource->v64;
            break;
        case VALUE_STRING:
            _pDest->pRefString = RefString::assign(_pSource->pRefString);
            break;
        case VALUE_ARRAY:
            _pDest->pRefArray = CopyRefArrayAndUnref(_pSource->pRefArray, _pDest);
            break;
        case VALUE_PTR:
        case VALUE_INT32:
            _pDest->v32 = _pSource->v32;
            break;
        default:
            break;
    }
}

bool GET_RValue(RValue* _pRet, RValue* _pV, int _index)
{
    if (KIND_RValue(_pV) != VALUE_ARRAY)
    {
        if (_index != ARRAY_INDEX_NO_INDEX)
        {
            YYError("trying to index a variable which is not an array");
        }
        COPY_RValue(_pRet, _pV);
        return true;
    }

    if (_index == ARRAY_INDEX_NO_INDEX)
    {
        if (_pV->pRefArray->pOwner == NULL)
        {
            _pV->pRefArray->pOwner = _pV;
        }
        COPY_RValue(_pRet, _pV);
        return true;
    }

    ldiv_t d = ldiv(_index, VARIABLE_ARRAY_MAX_DIMENSION);
    DynamicArrayOfRValue* pRow = NULL;
    if (KIND_RValue(_pV) == VALUE_ARRAY)
    {
        if (_pV->pRefArray->pOwner == NULL)
        {
            _pV->pRefArray->pOwner = _pV;
        }
        if ((d.quot >= 0) && (_pV->pRefArray != NULL) && (d.quot < _pV->pRefArray->length))
        {
            pRow = &_pV->pRefArray->pArray[d.quot];
            if ((d.rem >= 0) && (d.rem < pRow->length))
            {
                RValue* pElem = &pRow->arr[d.rem];
                if (pElem != NULL)
                {
                    COPY_RValue(_pRet, pElem);
                    return true;
                }
            }
        }
    }

    g_fIndexOutOfRange  = true;
    g_nIndexOutOfRange1 = (int)d.quot;
    g_nIndexOutOfRange2 = (int)d.rem;
    g_nMaxIndexRange1   = ((KIND_RValue(_pV) == VALUE_ARRAY) && (_pV->pRefArray != NULL)) ? _pV->pRefArray->length : 0;
    g_nMaxIndexRange2   = (pRow != NULL) ? pRow->length : -1;
    _pRet->kind         = VALUE_REAL;
    _pRet->val          = 0.0;
    return false;
}

void SET_RValue_Array(RValue* _pDest, RValue* _pV, int _index)
{
    memLogPushContext("Array Set Value");

    RefDynamicArrayOfRValue* pRef = _pDest->pRefArray;
    ldiv_t d = ldiv(_index, VARIABLE_ARRAY_MAX_DIMENSION);

    if (d.quot >= pRef->length)
    {
        pRef->length = (int)d.quot + 1;
        MemoryManager::SetLength((void**)&pRef->pArray, sizeof(DynamicArrayOfRValue) * (size_t)pRef->length, __FILE__, __LINE__);
    }

    DynamicArrayOfRValue* pRow = (d.quot >= 0) ? &pRef->pArray[d.quot] : NULL;
    if ((pRow != NULL) && (d.rem >= 0) && (d.rem >= pRow->length))
    {
        pRow->length = (int)d.rem + 1;
        MemoryManager::SetLength((void**)&pRow->arr, sizeof(RValue) * (size_t)pRow->length, __FILE__, __LINE__);
    }

    if ((pRow != NULL) && (d.rem >= 0))
    {
        RValue* pElem = &pRow->arr[d.rem];
        FREE_RValue(pElem);
        COPY_RValue__Post(pElem, _pV);
    }
    else
    {
        g_fIndexOutOfRange  = true;
        g_nIndexOutOfRange1 = (int)d.quot;
        g_nIndexOutOfRange2 = (int)d.rem;
        g_nMaxIndexRange1   = pRef->length;
        g_nMaxIndexRange2   = (pRow != NULL) ? pRow->length : -1;
    }

    memLogPopContext();
}

void SET_RValue(RValue* _pDest, RValue* _pV, int _index)
{
    int destKind = KIND_RValue(_pDest);
    if ((destKind != VALUE_ARRAY) && (_index == ARRAY_INDEX_NO_INDEX))
    {
        FREE_RValue(_pDest);
        COPY_RValue__Post(_pDest, _pV);
        return;
    }

    if ((destKind == VALUE_ARRAY) && (_index == ARRAY_INDEX_NO_INDEX))
    {
        if ((KIND_RValue(_pV) == VALUE_ARRAY) && (_pV->pRefArray != NULL) && (_pV->pRefArray->pOwner == NULL))
        {
            _pV->pRefArray->pOwner = _pV;
        }
        FREE_RValue(_pDest);
        COPY_RValue__Post(_pDest, _pV);
        return;
    }

    RefDynamicArrayOfRValue* pRef;
    if (destKind != VALUE_ARRAY)
    {
        _pDest->kind      = VALUE_ARRAY;
        pRef              = ARRAY_RefAlloc(_pDest);
        _pDest->pRefArray = pRef;
    }
    else if (_pDest->pRefArray == NULL)
    {
        pRef              = ARRAY_RefAlloc(_pDest);
        _pDest->pRefArray = pRef;
    }
    else
    {
        pRef = _pDest->pRefArray;
        if ((pRef->pOwner != _pDest) && (pRef->refcount != 1))
        {
            pRef              = CopyRefArrayAndUnref(pRef, _pDest);
            _pDest->pRefArray = pRef;
        }
    }

    if (pRef->pOwner == NULL)
    {
        pRef->pOwner = _pV;
    }

    SET_RValue_Array(_pDest, _pV, _index);
}

RValue* ARRAY_RVAL_RValue(const RValue* pV, int _index)
{
    ldiv_t d = ldiv(_index, VARIABLE_ARRAY_MAX_DIMENSION);
    int kind = KIND_RValue(pV);
    if (kind == VALUE_UNSET)
    {
        YYError("ARRAY argument is unset");
        return NULL;
    }

    if (kind == VALUE_ARRAY)
    {
        RefDynamicArrayOfRValue* pRef = pV->pRefArray;
        if ((pRef != NULL) && (d.quot >= 0) && (d.quot < pRef->length) && (d.rem >= 0))
        {
            DynamicArrayOfRValue* pRow = &pRef->pArray[d.quot];
            if (d.rem < pRow->length)
            {
                return &pRow->arr[d.rem];
            }
        }
    }

    return NULL;
}

YYRValue* ARRAY_LVAL_RValue(YYRValue* pV, int _index)
{
    ldiv_t d = ldiv(_index, VARIABLE_ARRAY_MAX_DIMENSION);

    RefDynamicArrayOfRValue* pRef;
    if ((KIND_RValue(pV) != VALUE_ARRAY) || (pV->pRefArray == NULL))
    {
        FREE_RValue(pV);
        pV->kind      = VALUE_ARRAY;
        pRef          = ARRAY_RefAlloc(pV);
        pV->pRefArray = pRef;
    }
    else
    {
        pRef = pV->pRefArray;
        if ((pRef->pOwner != pV) && (pRef->refcount != 1))
        {
            pRef          = CopyRefArrayAndUnref(pRef, pV);
            pV->pRefArray = pRef;
        }
    }

    if (d.quot >= pRef->length)
    {
        pRef->length = (int)d.quot + 1;
        MemoryManager::SetLength((void**)&pRef->pArray, sizeof(DynamicArrayOfRValue) * (size_t)pRef->length, __FILE__, __LINE__);
    }

    DynamicArrayOfRValue* pRow = (d.quot >= 0) ? &pRef->pArray[d.quot] : NULL;
    if ((pRow != NULL) && (d.rem >= 0) && (d.rem >= pRow->length))
    {
        pRow->length = (int)d.rem + 1;
        MemoryManager::SetLength((void**)&pRow->arr, sizeof(RValue) * (size_t)pRow->length, __FILE__, __LINE__);
    }

    if ((pRow == NULL) || (d.rem < 0))
    {
        return NULL;
    }

    return (YYRValue*)&pRow->arr[d.rem];
}

// ============================================================================
// RValue primitive conversion helpers (Files/Code/Code_Main.cpp:1049-1289)
// ============================================================================

double REAL_RValue_Ex(const RValue* _pV)
{
    for (;;)
    {
        switch (KIND_RValue(_pV))
        {
            case VALUE_REAL:
            case VALUE_BOOL:
                return _pV->val;
            case VALUE_STRING:
            {
                const char* pStr = GET_STRING_RValue(_pV);
                return (pStr != NULL) ? strtod(pStr, NULL) : 0.0;
            }
            case VALUE_ARRAY:
                _pV = ARRAY_LVAL_RValue((YYRValue*)_pV, 0);
                if (KIND_RValue(_pV) == VALUE_REAL)
                {
                    return _pV->val;
                }
                continue;
            case VALUE_UNDEFINED:
                return 0.0;
            case VALUE_INT32:
                return (double)_pV->v32;
            case VALUE_INT64:
                return (double)_pV->v64;
            case VALUE_UNSET:
                YYError("REAL argument is unset");
                return 0.0;
            default:
                YYError("REAL argument incorrect type %d", KIND_RValue(_pV));
                return 0.0;
        }
    }
}

void* PTR_RValue(const RValue* _pV)
{
    for (;;)
    {
        int kind = KIND_RValue(_pV);
        if (kind == VALUE_UNSET)
        {
            YYError("PTR argument is unset");
            return NULL;
        }

        switch (kind)
        {
            case VALUE_REAL:
            case VALUE_BOOL:
                return (void*)(intptr_t)(int64)_pV->val;
            case VALUE_STRING:
            {
                const char* pStr = GET_STRING_RValue(_pV);
                return (pStr != NULL) ? (void*)(intptr_t)strtoll(pStr, NULL, 16) : NULL;
            }
            case VALUE_ARRAY:
                _pV = ARRAY_LVAL_RValue((YYRValue*)_pV, 0);
                continue;
            case VALUE_PTR:
            case VALUE_OBJECT:
            case VALUE_INT32:
            case VALUE_INT64:
                return _pV->ptr;
            case VALUE_UNDEFINED:
                return NULL;
            default:
                YYError("PTR argument incorrect type %d", kind);
                return NULL;
        }
    }
}

int64 INT64_RValue(const RValue* _pV)
{
    for (;;)
    {
        int kind = KIND_RValue(_pV);
        if (kind == VALUE_UNSET)
        {
            YYError("I64 argument is unset");
            return 0;
        }

        switch (kind)
        {
            case VALUE_REAL:
            case VALUE_BOOL:
                return (int64)_pV->val;
            case VALUE_STRING:
            {
                const char* pStr = GET_STRING_RValue(_pV);
                return (pStr != NULL) ? (int64)strtoll(pStr, NULL, 10) : 0;
            }
            case VALUE_ARRAY:
                _pV = ARRAY_LVAL_RValue((YYRValue*)_pV, 0);
                continue;
            case VALUE_PTR:
                return (int64)(uintptr_t)_pV->ptr;
            case VALUE_UNDEFINED:
                return 0;
            case VALUE_INT32:
                return (int64)_pV->v32;
            case VALUE_INT64:
                return _pV->v64;
            default:
                YYError("I64 argument incorrect type %d", kind);
                return 0;
        }
    }
}

int32 INT32_RValue(const RValue* _pV)
{
    for (;;)
    {
        int kind = KIND_RValue(_pV);
        if (kind == VALUE_UNSET)
        {
            YYError("I32 argument is unset");
            return 0;
        }

        switch (kind)
        {
            case VALUE_REAL:
            case VALUE_BOOL:
                return (int32)_pV->val;
            case VALUE_STRING:
            {
                const char* pStr = GET_STRING_RValue(_pV);
                return (pStr != NULL) ? (int32)strtol(pStr, NULL, 10) : 0;
            }
            case VALUE_ARRAY:
                _pV = ARRAY_LVAL_RValue((YYRValue*)_pV, 0);
                continue;
            case VALUE_PTR:
            case VALUE_INT32:
            case VALUE_INT64:
                return _pV->v32;
            case VALUE_UNDEFINED:
                return 0;
            default:
                YYError("I32 argument incorrect type %d", kind);
                return 0;
        }
    }
}

bool BOOL_RValue(const RValue* _pV)
{
    for (;;)
    {
        int kind = KIND_RValue(_pV);
        if (kind == VALUE_UNSET)
        {
            YYError("bool argument is unset");
            return false;
        }

        switch (kind)
        {
            case VALUE_REAL:
            case VALUE_BOOL:
                return _pV->val > 0.5;
            case VALUE_STRING:
            {
                const char* pStr = GET_STRING_RValue(_pV);
                return (pStr != NULL) ? (strtod(pStr, NULL) > 0.5) : false;
            }
            case VALUE_ARRAY:
                _pV = ARRAY_LVAL_RValue((YYRValue*)_pV, 0);
                continue;
            case VALUE_PTR:
            case VALUE_INT32:
                return _pV->v32 > 0;
            case VALUE_UNDEFINED:
                return false;
            case VALUE_INT64:
                return _pV->v64 > 0;
            default:
                YYError("bool argument incorrect type %d", kind);
                return false;
        }
    }
}

int HASH_RValue(const RValue* _pVS)
{
    int kind = KIND_RValue(_pVS);
    int res  = _pVS->v32;

    switch (kind)
    {
        case VALUE_REAL:
            res = (int)_pVS->val;
            break;
        case VALUE_STRING:
            if (_pVS->pRefString != NULL)
            {
                return (int)CalcCRC_string(_pVS->pRefString->get());
            }
            res = 0;
            break;
        case VALUE_ARRAY:
        case VALUE_UNDEFINED:
            res = (_pVS->pRefArray != NULL) ? (int)(intptr_t)_pVS->pRefArray->pArray : 0;
            break;
        case VALUE_INT32:
            res = _pVS->v32;
            break;
        case VALUE_INT64:
            res = (int)_pVS->v64;
            break;
        case VALUE_UNSET:
            YYError("HASH argument is unset");
            break;
        default:
            break;
    }

    return res;
}

// ============================================================================
// Memory allocator wrappers & Argument_Relative accessors
// ============================================================================

void* YYAlloc(int _size)
{
    return MemoryManager::Alloc((size_t)_size, __FILE__, __LINE__, false);
}

void* YYRealloc(void* _p, int _size)
{
    return MemoryManager::ReAlloc(_p, (size_t)_size, __FILE__, __LINE__, false);
}

void YYFree(const void* _p)
{
    MemoryManager::Free(_p);
}

int Code_Main_GET_Argument_Relative()
{
    return Argument_Relative ? 1 : 0;
}

void Code_Main_SET_Argument_Relative(int b)
{
    Argument_Relative = (b == 1);
}

// ============================================================================
// Code block execution dispatch (Files/Code/Code_Main.cpp:1323-1390)
// ============================================================================

bool ExecuteIt(CInstance* selfinst, CInstance* otherinst, CCode* code, RValue* res, int flags)
{
    if (!g_fVMUse)
    {
        return true;
    }

    Code_Error_Occured = false;

    if ((code->i_kind == 1) || (code->i_kind == 2))
    {
        if (code->i_pFunc != NULL)
        {
            code->i_pFunc->pFunc(selfinst, otherinst);
        }
        else if ((code->i_pVM != NULL) && (code->i_pVM->m_size > 0))
        {
            if (g_bProfile)
            {
                g_Profiler.Push(1, code->i_CodeIndex);
            }
            VM::Exec(code, selfinst, otherinst, res, NULL, 0, NULL, flags, NULL);
            if (g_bProfile)
            {
                g_Profiler.Pop();
            }
        }
    }
    else if (code->i_kind == 3)
    {
        COPY_RValue(res, &code->i_value);
    }

    return true;
}

bool Code_Execute(CInstance* selfinst, CInstance* otherinst, CCode* code, RValue* res, int flags)
{
    ExecuteIt(selfinst, otherinst, code, res, flags);
    return true;
}

bool Code_Execute_Special(CInstance* selfinst, CInstance* otherinst, CCode* code, RValue* res, int flags)
{
    ExecuteIt(selfinst, otherinst, code, res, flags);
    return true;
}

// ============================================================================
// CCode lifecycle (Files/Code/Code_Main.h:343-386)
// ============================================================================

CCode::CCode(int _code, bool _isexp)
{
    i_watch        = false;
    i_CodeIndex    = _code;
    i_pVM          = NULL;
    i_pVMDebugInfo = NULL;
    i_pFunc        = NULL;
    i_offset       = 0;
    i_locals       = 0;

    if (g_fYYC)
    {
        YYGMLFuncs* pFunc = &g_pLLVMVars->pGMLFuncs[_code];
        i_pName = pFunc->pName;
        i_str   = "";
        i_pFunc = pFunc;
    }
    else if ((_code < 0) || (_code >= g_nYYCode))
    {
        i_pName = NULL;
        i_str   = "";
        i_pVM   = NULL;
    }
    else
    {
        i_pVM = new VMBuffer();

        uint32 codeOffs = g_ppYYCode[_code];
        YYCode* pYYCode = (codeOffs != 0) ? (YYCode*)(g_pWADBaseAddress + codeOffs) : NULL;
        i_pName = (pYYCode->NameOffset != 0) ? (const char*)(g_pWADBaseAddress + pYYCode->NameOffset) : NULL;

        i_str = NULL;
        if (g_ppDebugScript != NULL)
        {
            YYDebugScript* pDbgScr = (YYDebugScript*)(g_pDEBUGBaseAddress + g_ppDebugScript[_code]);
            i_str = (pDbgScr->pScript != 0) ? (const char*)(g_pDEBUGBaseAddress + pDbgScr->pScript) : NULL;
        }

        if (g_subFunctionsOption)
        {
            i_pVM->m_pBuffer = (const uint8*)((uint8*)&pYYCode->offsetCodeBase + pYYCode->offsetCodeBase);
        }
        else
        {
            i_pVM->m_pBuffer = (const uint8*)((uint8*)pYYCode + 8);
        }

        i_pVM->m_size             = pYYCode->size;
        i_pVM->m_numLocalVarsUsed = pYYCode->numlocalvars;
        i_pVM->m_numArguments     = pYYCode->numargs;

        if (g_subFunctionsOption)
        {
            i_locals = pYYCode->numlocalvars;
            i_offset = pYYCode->offsetStart;
            i_args   = pYYCode->numargs & 0x1FFF;
        }
        else
        {
            i_locals = 0;
            i_offset = 0;
            i_args   = 0;
        }
        i_flags = pYYCode->numargs >> 13;

        if (g_ppDebugInfo != NULL)
        {
            uint32 dbgOffs = g_ppDebugInfo[_code];
            YYDebugInfo* pDbgInfo = (dbgOffs != 0) ? (YYDebugInfo*)(g_pDEBUGBaseAddress + dbgOffs) : NULL;
            i_pVMDebugInfo            = new VMBuffer();
            i_pVMDebugInfo->m_pBuffer = (const uint8*)(pDbgInfo + 1);
            i_pVMDebugInfo->m_size    = pDbgInfo->count * 4;
        }
    }

    i_pCode    = (char*)i_str;
    i_compiled = true;
    i_kind     = _isexp ? 2 : 1;

    memset(&i_token, 0, sizeof(RToken));
    memset(&i_value, 0, sizeof(RValue));

    if (_code >= 0)
    {
        if (g_pFirstCode != NULL)
        {
            m_pNext      = g_pFirstCode;
            g_pFirstCode = this;
        }
        else
        {
            g_pFirstCode = this;
            m_pNext      = NULL;
        }
        ++g_TotalCodeBlocks;
    }
}

CCode::~CCode()
{
    if (!i_watch)
    {
        CCode* pCur  = g_pFirstCode;
        CCode* pPrev = NULL;
        while (pCur != NULL)
        {
            if (pCur == this)
            {
                if (pPrev != NULL)
                {
                    pPrev->m_pNext = m_pNext;
                }
                else
                {
                    g_pFirstCode = m_pNext;
                }
                break;
            }
            pPrev = pCur;
            pCur  = pCur->m_pNext;
        }
        --g_TotalCodeBlocks;
    }

    if (i_pVM != NULL)
    {
        delete i_pVM;
    }
}

String CCode::GetText()
{
    return i_str;
}

void FINALIZE_Code_Main()
{
}

// ============================================================================
// RValue binary serialization (declared in Files/LLVM/YYGML.h:441-442)
// ============================================================================

void RValue::Serialise(IBuffer* _buffer)
{
    _buffer->Write((int32)kind);
    switch (kind)
    {
        case VALUE_REAL:
        case VALUE_BOOL:
            _buffer->Write(val);
            break;

        case VALUE_STRING:
            _buffer->Write(GET_STRING_RValue(this));
            break;

        case VALUE_ARRAY:
            if (pRefArray != NULL)
            {
                _buffer->Write((int32)pRefArray->length);
                for (int i = 0; i < pRefArray->length; ++i)
                {
                    DynamicArrayOfRValue* pRow = &pRefArray->pArray[i];
                    _buffer->Write((int32)pRow->length);
                    for (int j = 0; j < pRow->length; ++j)
                    {
                        pRow->arr[j].Serialise(_buffer);
                    }
                }
            }
            break;

        case VALUE_PTR:
            _buffer->WritePtr((uint64)(int64)(intptr_t)ptr);
            break;

        case VALUE_INT32:
            _buffer->Write(v32);
            break;

        case VALUE_INT64:
            _buffer->Write((uint64)v64);
            break;

        default:
            break;
    }
}

void RValue::DeSerialise(IBuffer* _buffer)
{
    v64  = 0;
    kind = _buffer->ReadS32();
    switch (kind)
    {
        case VALUE_REAL:
        case VALUE_BOOL:
            val = _buffer->ReadD64();
            break;

        case VALUE_STRING:
            YYCreateString(this, _buffer->ReadString());
            break;

        case VALUE_ARRAY:
            pRefArray         = ARRAY_RefAlloc(this);
            pRefArray->length = _buffer->ReadS32();
            MemoryManager::SetLength((void**)&pRefArray->pArray, sizeof(DynamicArrayOfRValue) * (size_t)pRefArray->length, __FILE__, __LINE__);
            for (int i = 0; i < pRefArray->length; ++i)
            {
                DynamicArrayOfRValue* pRow = &pRefArray->pArray[i];
                pRow->length = _buffer->ReadS32();
                MemoryManager::SetLength((void**)&pRow->arr, sizeof(RValue) * (size_t)pRow->length, __FILE__, __LINE__);
                for (int j = 0; j < pRow->length; ++j)
                {
                    pRow->arr[j].DeSerialise(_buffer);
                }
            }
            break;

        case VALUE_PTR:
            ptr = (void*)(uintptr_t)_buffer->ReadPtr();
            break;

        case VALUE_INT32:
            v32 = _buffer->ReadS32();
            break;

        case VALUE_INT64:
            v64 = (int64)_buffer->ReadU64();
            break;

        default:
            break;
    }
}
