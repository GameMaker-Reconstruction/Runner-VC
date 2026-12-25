// ============================================================================
// Files/Javascript/Javascript_Array.cpp
// Embedded ECMAScript Array constructor, Array.isArray, length accessor,
// custom GetOwnProperty/DefineOwnProperty/Put, Array.prototype.* methods,
// sort helpers, JSArrayGet/JSArrayPut, F_JSNewArray, and F_NewGMLArray.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "Files/Javascript/Javascript.h"
#include "Files/Code/Code_Main.h"
#include "Files/Base/Common.h"
#include "Platform/MemoryManager.h"

// ============================================================================
// Global Array prototype pointer (Javascript_Array.cpp:7)
// ============================================================================

YYObjectBase* JS_Standard_Builtin_Array_Prototype = NULL;

// ============================================================================
// E_MYSORTVAL (Javascript_Array.cpp:841, sizeof == 4)
// ============================================================================

enum E_MYSORTVAL
{
    E_SORT_THROW_TYPE_ERROR    = -5,
    E_SORT_PROPOGATE_EXCEPTION = -4,
    E_SORT_BEFORE              = -1,
    E_SORT_EQUAL               = 0,
    E_SORT_AFTER               = 1,
};

YY_LAYOUT_ASSERT(sizeof(E_MYSORTVAL) == 4, "E_MYSORTVAL size mismatch");

// ============================================================================
// F_JS_Array_isArray (0x005b36a0, Javascript_Array.cpp:12)
// ============================================================================

void F_JS_Array_isArray(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_BOOL;
    if (argc != 0 && arg[0].kind == VALUE_OBJECT && strcmp(arg[0].pObj->m_class, "Array") == 0)
    {
        Result.val = 1.0;
    }
    else
    {
        Result.val = 0.0;
    }
}

// ============================================================================
// F_JS_Array_getLength (0x005b09c0, Javascript_Array.cpp:28)
// ============================================================================

void F_JS_Array_getLength(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (strcmp(selfinst->m_class, "Array") == 0)
    {
        RValue* pInnerVal = selfinst->GetYYVar(1);
        if (pInnerVal->kind == VALUE_OBJECT)
        {
            Result.val = (double)pInnerVal->pObj->m_nvars;
        }
    }
}

// ============================================================================
// F_JS_Array_setLength (0x005b3700, Javascript_Array.cpp:43)
// ============================================================================

void F_JS_Array_setLength(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    uint32 newLen = YYGetUint32(arg, 0);
    if (strcmp(selfinst->m_class, "Array") != 0)
    {
        return;
    }

    RValue* pInnerVal = selfinst->GetYYVar(1);
    if (pInnerVal->kind != VALUE_OBJECT)
    {
        return;
    }

    YYObjectBase* pInner = pInnerVal->pObj;
    uint32 oldCap = pInner->m_capacity;
    int64 diff = (int64)newLen - (int64)oldCap;

    if (diff < 0)
    {
        RValue* pSlot = pInner->GetYYVar((int)newLen);
        int64 count = -diff;
        for (int64 i = 0; i < count; ++i)
        {
            FREE_RValue(pSlot);
            pSlot->kind = VALUE_UNSET;
            ++pSlot;
        }
        pInner->m_nvars = newLen;
    }

    if (newLen != oldCap)
    {
        pInner->yyvars = (RValue*)MemoryManager::ReAlloc(pInner->yyvars, sizeof(RValue) * newLen);
        pInner->m_capacity = newLen;
    }

    if (diff > 0)
    {
        RValue* pSlot = pInner->GetYYVar((int)oldCap);
        for (int64 i = 0; i < diff; ++i)
        {
            pSlot->kind = VALUE_UNDEFINED;
            pSlot->v32  = 0;
            ++pSlot;
        }
    }
}

// ============================================================================
// JS_Array_DefineOwnProperty (0x005b38c0, Javascript_Array.cpp:85)
// ============================================================================

EJSRetValBool JS_Array_DefineOwnProperty(YYObjectBase* obj, const char* name, RValue* property_descriptor, bool should_throw)
{
    for (const char* p = name; *p != '\0'; ++p)
    {
        if ((unsigned int)(unsigned char)*p - '0' >= 10u)
        {
            return JS_DefineOwnProperty_Internal(obj, name, property_descriptor, should_throw);
        }
    }

    RValue idxVal;
    idxVal.kind = VALUE_REAL;
    idxVal.val  = (double)strtol(name, NULL, 10);

    RValue arrVal;
    arrVal.kind = VALUE_OBJECT;
    arrVal.pObj = obj;

    JSArrayPut(&arrVal, &idxVal, property_descriptor);
    return EJSRVB_TRUE;
}

// ============================================================================
// JS_Array_GetOwnProperty (0x005b39d0, Javascript_Array.cpp:110)
// ============================================================================

void JS_Array_GetOwnProperty(YYObjectBase* obj, RValue* result, const char* p)
{
    for (const char* cur = p; ; ++cur)
    {
        if (*cur == '\0')
        {
            RValue idxVal;
            idxVal.kind = VALUE_REAL;
            idxVal.val  = (double)strtol(p, NULL, 10);

            RValue arrVal;
            arrVal.kind = VALUE_OBJECT;
            arrVal.pObj = obj;

            JSArrayGet(&arrVal, &idxVal, result);
            return;
        }
        if ((unsigned int)(unsigned char)*cur - '0' >= 10u)
        {
            break;
        }
    }

    JS_DefaultGetOwnProperty(obj, result, p);
}

// ============================================================================
// JS_Array_Put (0x005abc70, Javascript_Array.cpp:136)
// ============================================================================

void JS_Array_Put(YYObjectBase* obj, RValue* pValue, const char* p)
{
    for (const char* cur = p; ; ++cur)
    {
        if (*cur == '\0')
        {
            RValue idxVal;
            idxVal.kind = VALUE_REAL;
            idxVal.val  = (double)strtol(p, NULL, 10);

            RValue arrVal;
            arrVal.kind = VALUE_OBJECT;
            arrVal.pObj = obj;

            JSArrayPut(&arrVal, &idxVal, pValue);
            return;
        }
        if ((unsigned int)(unsigned char)*cur - '0' >= 10u)
        {
            break;
        }
    }

    JS_DefineOwnProperty(obj, p, pValue, false);
}

// ============================================================================
// F_JSNewArray_NoArguments (0x005acea0, Javascript_Array.cpp:162)
// ============================================================================

void F_JSNewArray_NoArguments(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    JS_StandardBuiltInObjectConstructor(Result, selfinst, otherinst, argc, arg);

    YYObjectBase* pArr = Result.pObj;
    pArr->m_prototype = JS_Standard_Builtin_Array_Prototype;
    DeterminePotentialRoot(pArr, JS_Standard_Builtin_Array_Prototype);
    pArr->m_class = "Array";
    pArr->m_flags |= EOBF_EXTENSIBLE;
    pArr->m_getOwnProperty    = JS_Array_GetOwnProperty;
    pArr->m_defineOwnProperty = JS_Array_DefineOwnProperty;

    YYObjectBase* pLenProp = JS_SetupProperty(F_JS_Array_getLength, F_JS_Array_setLength);
    pArr->Add("length", pLenProp, ERV_Writable | ERV_Configurable);

    YYObjectBase* pProtoObj = YYObjectBase::Alloc(g_nInstanceVariables, VALUE_UNSET, OBJECT_KIND_YYOBJECTBASE);
    pProtoObj->Add("constructor", Result.pObj, ERV_Writable | ERV_Configurable);
    pProtoObj->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pProtoObj, g_YYJSStandardBuiltInObjectPrototype);

    RValue* pSlot0 = pArr->GetYYVar(0);
    pSlot0->pObj = pProtoObj;
    DeterminePotentialRoot(pArr, pProtoObj);
    pSlot0->kind  = VALUE_OBJECT;
    pSlot0->flags = ERV_None;

    YYObjectBase* pInner = YYObjectBase::Alloc(argc, VALUE_UNSET, OBJECT_KIND_CINSTANCE);
    pInner->m_nvars = 0;

    RValue* pSlot1 = pArr->GetYYVar(1);
    pSlot1->pObj = pInner;
    DeterminePotentialRoot(pArr, pInner);
    pSlot1->kind  = VALUE_OBJECT;
    pSlot1->flags = ERV_None;
}

// ============================================================================
// F_JSArrayCall (0x005ab0a0, Javascript_Array.cpp:195)
// ============================================================================

void F_JSArrayCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    if (argc == 1)
    {
        int kind = arg[0].kind & MASK_KIND_RVALUE;
        if (kind == VALUE_INT64 || kind == VALUE_INT32)
        {
            int64 len = YYGetInt64(&arg[0], 0);
            if ((len >> 32) != 0)
            {
                JSThrowRangeError("NoMessage");
            }
            F_JSNewArray_NoArguments(Result, selfinst, otherinst, (int)len, arg);
            return;
        }
        else if (kind == VALUE_REAL)
        {
            double d = YYGetReal(&arg[0], 0);
            uint32 ulen = (uint32)d;
            if (d < 0.0 || d > 4294967295.0 || isnan(d) || (d - (double)ulen) != 0.0)
            {
                JSThrowRangeError("NoMessage");
            }
            F_JSNewArray_NoArguments(Result, selfinst, otherinst, (int)ulen, arg);
            return;
        }
        else
        {
            F_JSNewArray_NoArguments(Result, selfinst, otherinst, 1, arg);
            YYObjectBase* pInner = Result.pObj->GetYYVar(1)->pObj;
            PushContextStack(pInner);
            COPY_RValue(&pInner->yyvars[0], &arg[0]);
            PopContextStack();
            return;
        }
    }

    F_JSNewArray_NoArguments(Result, selfinst, otherinst, argc, arg);
    YYObjectBase* pInner = Result.pObj->GetYYVar(1)->pObj;
    PushContextStack(pInner);
    pInner->m_nvars = (uint32)argc;
    for (int i = 0; i < argc; ++i)
    {
        COPY_RValue(&pInner->yyvars[i], &arg[i]);
        pInner->yyvars[i].flags = ERV_Writable | ERV_Configurable;
    }
    PopContextStack();
}

// ============================================================================
// JS_Array_prototype_toString (0x005b3b10, Javascript_Array.cpp:258)
// ============================================================================

void JS_Array_prototype_toString(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    RValue func;
    func.kind = VALUE_UNDEFINED;
    F_JS_Object_Get(_self, &func, "join");
    if (JS_IsCallable(func))
    {
        Call_ScriptRef(_self, &result, (CScriptRef*)func.pObj, 0, NULL);
    }
    else
    {
        F_JS_Object_prototype_toString(result, _self, other, argc, arg);
    }
}

// ============================================================================
// JS_Array_prototype_join (0x005b3bc0, Javascript_Array.cpp:274)
// ============================================================================

void JS_Array_prototype_join(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    RValue sepVal;
    sepVal.kind = VALUE_UNDEFINED;
    const char* sep = ",";
    if (argc > 0)
    {
        if (F_JS_ToString(sepVal, &arg[0]) == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("Array.join : toString on seperator caused exception");
            return;
        }
        sep = YYGetString(&sepVal, 0);
    }

    RValue lenVal;
    lenVal.kind = VALUE_UNDEFINED;
    F_JS_Object_Get(_self, &lenVal, "length");
    uint32 len = YYGetUint32(&lenVal, 0);

    YYStrBuilder sb;
    bool skipSep = false;
    for (uint32 k = 0; k < len; ++k)
    {
        if (!skipSep && k != 0)
        {
            sb << sep;
        }

        char idxBuf[32];
        snprintf(idxBuf, sizeof(idxBuf), "%u", k);

        RValue elem;
        elem.kind = VALUE_UNDEFINED;
        F_JS_Object_Get(_self, &elem, idxBuf);

        int elemKind = elem.kind & MASK_KIND_RVALUE;
        skipSep = false;
        if (elemKind == VALUE_UNSET)
        {
            skipSep = true;
        }
        else if (elemKind != VALUE_UNDEFINED && elemKind != VALUE_NULL)
        {
            RValue elemStr;
            elemStr.kind = VALUE_UNDEFINED;
            if (F_JS_ToString(elemStr, &elem) == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Array.join : toString on element caused exception");
                return;
            }
            sb << YYGetString(&elemStr, 0);
            FREE_RValue(&elemStr);
        }
        FREE_RValue(&elem);
    }

    YYCreateString(&result, sb.answer());
    FREE_RValue(&sepVal);
    FREE_RValue(&lenVal);
}

// ============================================================================
// JS_Array_prototype_toLocaleString (0x005b4060, Javascript_Array.cpp:341)
// ============================================================================

void JS_Array_prototype_toLocaleString(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    RValue lenVal;
    lenVal.kind = VALUE_UNDEFINED;
    F_JS_Object_Get(_self, &lenVal, "length");
    uint32 len = YYGetUint32(&lenVal, 0);

    YYStrBuilder sb;
    bool skipSep = false;
    for (uint32 k = 0; k < len; ++k)
    {
        if (k != 0 && !skipSep)
        {
            sb << ',';
        }

        char idxBuf[32];
        snprintf(idxBuf, sizeof(idxBuf), "%u", k);

        RValue elem;
        elem.kind = VALUE_UNDEFINED;
        F_JS_Object_Get(_self, &elem, idxBuf);

        int elemKind = elem.kind & MASK_KIND_RVALUE;
        skipSep = false;
        if (elemKind == VALUE_UNSET)
        {
            skipSep = true;
        }
        else if (elemKind != VALUE_UNDEFINED && elemKind != VALUE_NULL)
        {
            RValue objVal;
            if (F_JS_ToObject(objVal, &elem) == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Array.toLocaleString : toString on element caused exception");
                return;
            }
            if ((objVal.kind & MASK_KIND_RVALUE) != VALUE_UNSET)
            {
                RValue funcVal;
                funcVal.kind = VALUE_UNDEFINED;
                F_JS_Object_Get(objVal.pObj, &funcVal, "toLocaleString");
                if (JS_IsCallable(funcVal))
                {
                    RValue strRes;
                    strRes.kind = VALUE_UNDEFINED;
                    if (Call_ScriptRef(objVal.pObj, &strRes, (CScriptRef*)funcVal.pObj, 0, NULL) == EJSRV_PROPOGATE_EXCEPTION)
                    {
                        FREE_RValue(&strRes);
                        FREE_RValue(&funcVal);
                        FREE_RValue(&elem);
                        FREE_RValue(&lenVal);
                        return;
                    }
                    sb << YYGetString(&strRes, 0);
                    FREE_RValue(&strRes);
                }
                FREE_RValue(&funcVal);
            }
        }
        FREE_RValue(&elem);
    }

    YYCreateString(&result, sb.answer());
    FREE_RValue(&lenVal);
}

// ============================================================================
// SetArrayEntry (0x005b4600, Javascript_Array.cpp:423)
// ============================================================================

bool SetArrayEntry(YYObjectBase* _pInnerArray, size_t _index, RValue* _pEntry)
{
    PushContextStack(_pInnerArray);

    uint32 cap = _pInnerArray->m_capacity;
    if (cap <= _index)
    {
        uint32 newCap = (cap * 3) >> 1;
        if (newCap <= _index)
        {
            newCap = (uint32)(_index + 1);
        }
        RValue* pNewVars = (RValue*)MemoryManager::ReAlloc(_pInnerArray->yyvars, sizeof(RValue) * newCap);
        _pInnerArray->yyvars = pNewVars;
        if (pNewVars != NULL)
        {
            for (uint32 i = _pInnerArray->m_capacity; i < newCap; ++i)
            {
                pNewVars[i].kind = VALUE_UNSET;
            }
            _pInnerArray->m_capacity = newCap;
        }
    }

    if (_pInnerArray->yyvars != NULL)
    {
        if (_pInnerArray->m_nvars <= _index && _pInnerArray->m_capacity > _index)
        {
            if (_index - _pInnerArray->m_nvars >= 2)
            {
                for (size_t i = _pInnerArray->m_nvars; i + 1 < _index; ++i)
                {
                    if (_pInnerArray->yyvars[i].kind == VALUE_UNSET)
                    {
                        _pInnerArray->yyvars[i].kind = VALUE_UNDEFINED;
                    }
                }
            }
            _pInnerArray->m_nvars = (uint32)(_index + 1);
        }

        COPY_RValue(&_pInnerArray->yyvars[_index], _pEntry);
        _pInnerArray->GetYYVar((int)_index)->flags = ERV_Writable | ERV_Configurable;
    }

    PopContextStack();
    return true;
}

// ============================================================================
// JS_Array_prototype_concat (0x005b4830, Javascript_Array.cpp:474)
// ============================================================================

void JS_Array_prototype_concat(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    F_JSNewArray_NoArguments(result, _self, other, 0, NULL);

    RValue selfVal;
    selfVal.kind = VALUE_OBJECT;
    selfVal.pObj = _self;

    YYObjectBase* pDstInner = result.pObj->GetYYVar(1)->pObj;
    size_t outIdx = 0;

    for (int i = 0; i <= argc; ++i)
    {
        RValue* pItem = (i == 0) ? &selfVal : &arg[i - 1];
        if ((pItem->kind & MASK_KIND_RVALUE) == VALUE_OBJECT && strcmp(pItem->pObj->m_class, "Array") == 0)
        {
            YYObjectBase* pSrcInner = pItem->pObj->GetYYVar(1)->pObj;
            for (uint32 j = 0; j < pSrcInner->m_capacity; ++j)
            {
                RValue* pElem = &pSrcInner->yyvars[j];
                if ((pElem->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
                {
                    SetArrayEntry(pDstInner, outIdx++, pElem);
                }
            }
        }
        else
        {
            RValue strVal;
            strVal.kind = VALUE_UNDEFINED;
            if (F_JS_ToString(strVal, pItem) == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Array.concat : toString on element caused exception");
                return;
            }
            SetArrayEntry(pDstInner, outIdx++, &strVal);
            FREE_RValue(&strVal);
        }
    }
}

// ============================================================================
// JS_Array_prototype_pop (0x005b4a00, Javascript_Array.cpp:536)
// ============================================================================

void JS_Array_prototype_pop(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    RValue lenVal;
    memset(&lenVal, 0, sizeof(lenVal));
    lenVal.kind = VALUE_UNSET;
    F_JS_Object_Get(_self, &lenVal, "length");
    uint32 len = YYGetUint32(&lenVal, 0);

    RValue delRes;
    delRes.kind = VALUE_UNDEFINED;
    result.kind = VALUE_UNDEFINED;

    if (len != 0)
    {
        uint32 newLen = len - 1;
        char idxBuf[32];
        snprintf(idxBuf, sizeof(idxBuf), "%u", newLen);

        RValue elem;
        memset(&elem, 0, sizeof(elem));
        elem.kind = VALUE_UNSET;
        F_JS_Object_Get(_self, &elem, idxBuf);
        COPY_RValue(&result, &elem);

        JS_DeleteProperty(_self, &delRes, idxBuf, true);

        lenVal.kind = VALUE_REAL;
        lenVal.val  = (double)newLen;
        JS_Object_Put(_self, &lenVal, "length", false);
    }
}

// ============================================================================
// JS_Array_prototype_push (0x005b4c30, Javascript_Array.cpp:565)
// ============================================================================

void JS_Array_prototype_push(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    if (strcmp(_self->m_class, "Array") == 0 && argc == 1)
    {
        YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
        SetArrayEntry(pInner, pInner->m_nvars, &arg[0]);
        return;
    }

    RValue lenVal;
    memset(&lenVal, 0, sizeof(lenVal));
    lenVal.kind = VALUE_UNSET;
    F_JS_Object_Get(_self, &lenVal, "length");
    uint32 n = YYGetUint32(&lenVal, 0);

    result.v64   = 0;
    result.flags = 0;
    result.kind  = VALUE_UNSET;

    for (int i = 0; i < argc; ++i)
    {
        char idxBuf[32];
        snprintf(idxBuf, sizeof(idxBuf), "%u", n);
        JS_Object_Put(_self, &arg[i], idxBuf, false);
        ++n;
    }

    result.kind = VALUE_REAL;
    result.val  = (double)n;
    JS_Object_Put(_self, &result, "length", false);
}

// ============================================================================
// JS_Array_prototype_reverse (0x005b4db0, Javascript_Array.cpp:595)
// ============================================================================

void JS_Array_prototype_reverse(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    RValue lenVal;
    memset(&lenVal, 0, sizeof(lenVal));
    lenVal.kind = VALUE_UNSET;
    F_JS_Object_Get(_self, &lenVal, "length");
    uint32 len = YYGetUint32(&lenVal, 0);

    uint32 middle = len >> 1;
    for (uint32 lower = 0; lower < middle; ++lower)
    {
        uint32 upper = len - lower - 1;
        char upperP[32];
        char lowerP[32];
        snprintf(upperP, sizeof(upperP), "%u", upper);
        snprintf(lowerP, sizeof(lowerP), "%u", lower);

        RValue upperVal;
        RValue lowerVal;
        memset(&upperVal, 0, sizeof(upperVal));
        upperVal.kind = VALUE_UNSET;
        memset(&lowerVal, 0, sizeof(lowerVal));
        lowerVal.kind = VALUE_UNSET;

        F_JS_Object_Get(_self, &upperVal, upperP);
        F_JS_Object_Get(_self, &lowerVal, lowerP);

        bool lowerExists = JS_HasProperty(_self, lowerP);
        bool upperExists = JS_HasProperty(_self, upperP);

        if (lowerExists && upperExists)
        {
            JS_Object_Put(_self, &lowerVal, upperP, false);
            JS_Object_Put(_self, &upperVal, lowerP, false);
        }
        else if (!lowerExists && upperExists)
        {
            JS_Object_Put(_self, &upperVal, lowerP, false);
            JS_DeleteProperty(_self, &result, upperP, true);
        }
        else if (lowerExists && !upperExists)
        {
            JS_Object_Put(_self, &lowerVal, upperP, false);
            JS_DeleteProperty(_self, &result, lowerP, true);
        }

        FREE_RValue(&upperVal);
        FREE_RValue(&lowerVal);
    }

    result.kind  = VALUE_OBJECT;
    result.pObj  = _self;
    result.flags = 0;
}

// ============================================================================
// JS_Array_prototype_shift (0x005b5170, Javascript_Array.cpp:645)
// ============================================================================

void JS_Array_prototype_shift(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    RValue lenVal;
    memset(&lenVal, 0, sizeof(lenVal));
    lenVal.kind = VALUE_UNSET;
    F_JS_Object_Get(_self, &lenVal, "length");
    uint32 len = YYGetUint32(&lenVal, 0);

    result.kind = VALUE_UNDEFINED;
    if (len == 0)
    {
        lenVal.kind = VALUE_REAL;
        lenVal.val  = 0.0;
        JS_Object_Put(_self, &lenVal, "length", false);
        return;
    }

    RValue tmp;
    memset(&tmp, 0, sizeof(tmp));
    tmp.kind = VALUE_UNSET;

    RValue first;
    memset(&first, 0, sizeof(first));
    first.kind = VALUE_UNSET;
    F_JS_Object_Get(_self, &first, "0");
    COPY_RValue(&result, &first);

    char fromBuf[32];
    char toBuf[32];
    for (uint32 k = 1; k < len; ++k)
    {
        snprintf(fromBuf, sizeof(fromBuf), "%u", k);
        snprintf(toBuf,   sizeof(toBuf),   "%u", k - 1);

        if (JS_HasProperty(_self, fromBuf))
        {
            F_JS_Object_Get(_self, &tmp, fromBuf);
            JS_Object_Put(_self, &tmp, toBuf, false);
        }
        else
        {
            JS_DeleteProperty(_self, &tmp, toBuf, true);
        }
        FREE_RValue(&tmp);
    }

    snprintf(fromBuf, sizeof(fromBuf), "%u", len - 1);
    JS_DeleteProperty(_self, &tmp, fromBuf, true);

    lenVal.kind = VALUE_REAL;
    lenVal.val  = (double)(len - 1);
    JS_Object_Put(_self, &lenVal, "length", false);
}

// ============================================================================
// JS_Array_prototype_unshift (0x005b5560, Javascript_Array.cpp:696)
// ============================================================================

void JS_Array_prototype_unshift(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    uint32 oldLen = pInner->m_nvars;
    uint32 newLen = oldLen + (uint32)argc;

    result.kind = VALUE_REAL;
    result.val  = (double)newLen;

    if (argc > 0)
    {
        PushContextStack(pInner);
        pInner->yyvars = (RValue*)MemoryManager::ReAlloc(pInner->yyvars, sizeof(RValue) * newLen);
        pInner->m_capacity = newLen;
        pInner->m_nvars    = newLen;

        memmove(pInner->GetYYVar(argc), pInner->GetYYVar(0), sizeof(RValue) * oldLen);
        for (int i = 0; i < argc; ++i)
        {
            COPY_RValue(pInner->GetYYVar(i), &arg[i]);
        }
        PopContextStack();
    }
}

// ============================================================================
// JS_Array_prototype_slice (0x005b57c0, Javascript_Array.cpp:718)
// ============================================================================

void JS_Array_prototype_slice(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    F_JSNewArray_NoArguments(result, _self, other, 0, NULL);

    RValue lenVal;
    memset(&lenVal, 0, sizeof(lenVal));
    lenVal.kind = VALUE_UNSET;
    F_JS_Object_Get(_self, &lenVal, "length");
    uint32 len = YYGetUint32(&lenVal, 0);

    int relStart = (argc > 0) ? YYGetInt32(arg, 0) : 0;
    uint32 k = 0;
    if (relStart < 0)
    {
        int tmp = (int)len + relStart;
        k = (tmp < 0) ? 0u : (uint32)tmp;
    }
    else
    {
        k = ((uint32)relStart < len) ? (uint32)relStart : len;
    }

    int relEnd = (argc >= 2) ? YYGetInt32(arg, 1) : (int)len;
    uint32 finalIdx = len;
    if (relEnd < 0)
    {
        int tmp = (int)len + relEnd;
        finalIdx = (tmp < 0) ? 0u : (uint32)tmp;
    }
    else if ((uint32)relEnd < len)
    {
        finalIdx = (uint32)relEnd;
    }

    uint32 n = 0;
    while (k < finalIdx)
    {
        char kBuf[32];
        snprintf(kBuf, sizeof(kBuf), "%u", k);
        if (JS_HasProperty(_self, kBuf))
        {
            char nBuf[32];
            snprintf(nBuf, sizeof(nBuf), "%u", n);

            RValue elem;
            memset(&elem, 0, sizeof(elem));
            elem.kind = VALUE_UNSET;
            F_JS_Object_Get(_self, &elem, kBuf);
            elem.flags |= (ERV_Enumerable | ERV_Writable | ERV_Configurable);
            JS_DefineOwnProperty(result.pObj, nBuf, &elem, false);
            FREE_RValue(&elem);
        }
        ++k;
        ++n;
    }
}

// ============================================================================
// JS_Array_prototype_splice (0x005b5a80, Javascript_Array.cpp:751)
// ============================================================================

void JS_Array_prototype_splice(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    F_JSNewArray_NoArguments(result, _self, other, 0, NULL);

    RValue lenVal;
    memset(&lenVal, 0, sizeof(lenVal));
    lenVal.kind = VALUE_UNSET;
    F_JS_Object_Get(_self, &lenVal, "length");
    uint32 len = YYGetUint32(&lenVal, 0);

    int relStart = YYGetInt32(arg, 0);
    uint32 actualStart = 0;
    if (relStart < 0)
    {
        int tmp = (int)len + relStart;
        actualStart = (tmp < 0) ? 0u : (uint32)tmp;
    }
    else
    {
        actualStart = ((uint32)relStart < len) ? (uint32)relStart : len;
    }

    int delArg = YYGetInt32(arg, 1);
    int clampedDel = (delArg > 0) ? delArg : 0;
    uint32 actualDeleteCount = (clampedDel < (int)(len - actualStart)) ? (uint32)clampedDel : (len - actualStart);

    char fromBuf[32];
    char toBuf[32];

    for (uint32 k = 0; k < actualDeleteCount; ++k)
    {
        snprintf(fromBuf, sizeof(fromBuf), "%u", actualStart + k);
        if (JS_HasProperty(_self, fromBuf))
        {
            snprintf(toBuf, sizeof(toBuf), "%u", k);
            RValue elem;
            memset(&elem, 0, sizeof(elem));
            elem.kind = VALUE_UNSET;
            F_JS_Object_Get(_self, &elem, fromBuf);
            elem.flags |= (ERV_Enumerable | ERV_Writable | ERV_Configurable);
            JS_DefineOwnProperty(result.pObj, toBuf, &elem, false);
            FREE_RValue(&elem);
        }
    }

    RValue delRes;
    memset(&delRes, 0, sizeof(delRes));
    delRes.kind = VALUE_UNSET;

    uint32 itemCount = (uint32)(argc - 2);
    if (itemCount < actualDeleteCount)
    {
        for (uint32 k = actualStart; k < len - actualDeleteCount; ++k)
        {
            snprintf(fromBuf, sizeof(fromBuf), "%u", k + actualDeleteCount);
            snprintf(toBuf,   sizeof(toBuf),   "%u", k + itemCount);
            if (JS_HasProperty(_self, fromBuf))
            {
                RValue elem;
                memset(&elem, 0, sizeof(elem));
                elem.kind = VALUE_UNSET;
                F_JS_Object_Get(_self, &elem, fromBuf);
                JS_Object_Put(_self, &elem, toBuf, false);
                FREE_RValue(&elem);
            }
            else
            {
                JS_DeleteProperty(_self, &delRes, toBuf, true);
            }
        }
        uint32 newLen = len - actualDeleteCount + itemCount;
        for (uint32 k = len; k > newLen; )
        {
            --k;
            snprintf(toBuf, sizeof(toBuf), "%u", k);
            JS_DeleteProperty(_self, &delRes, toBuf, true);
        }
    }
    else if (itemCount > actualDeleteCount)
    {
        for (uint32 k = len - actualDeleteCount; k > actualStart; --k)
        {
            snprintf(fromBuf, sizeof(fromBuf), "%u", k + actualDeleteCount - 1);
            snprintf(toBuf,   sizeof(toBuf),   "%u", k + itemCount - 1);
            if (JS_HasProperty(_self, fromBuf))
            {
                RValue elem;
                memset(&elem, 0, sizeof(elem));
                elem.kind = VALUE_UNSET;
                F_JS_Object_Get(_self, &elem, fromBuf);
                JS_Object_Put(_self, &elem, toBuf, false);
                FREE_RValue(&elem);
            }
            else
            {
                JS_DeleteProperty(_self, &delRes, toBuf, true);
            }
        }
    }

    if (argc > 2)
    {
        for (int i = 0; i < argc - 2; ++i)
        {
            snprintf(toBuf, sizeof(toBuf), "%u", actualStart + (uint32)i);
            JS_Object_Put(_self, &arg[2 + i], toBuf, false);
        }
    }

    lenVal.kind = VALUE_REAL;
    lenVal.val  = (double)(len - actualDeleteCount + itemCount);
    JS_Object_Put(_self, &lenVal, "length", false);
}

// ============================================================================
// translate (0x005b6260, Javascript_Array.cpp:851)
// ============================================================================

E_MYSORTVAL translate(EJSRetVal ejrv)
{
    if (ejrv == EJSRV_PROPOGATE_EXCEPTION)
    {
        return E_SORT_PROPOGATE_EXCEPTION;
    }
    if (ejrv == EJSRV_TYPE_ERROR)
    {
        return E_SORT_THROW_TYPE_ERROR;
    }
    return E_SORT_EQUAL;
}

// ============================================================================
// SortCompareProvided (0x005b6280, Javascript_Array.cpp:864)
// ============================================================================

E_MYSORTVAL SortCompareProvided(RValue* callme, RValue* x, RValue* y)
{
    RValue args[2];
    args[0] = *x;
    args[1] = *y;

    RValue callRes;
    callRes.kind = VALUE_UNDEFINED;
    EJSRetVal rv = Call_RValue(NULL, &callRes, callme, 2, args);
    if (rv != EJSRV_OKAY)
    {
        return translate(rv);
    }

    int cmp = (int)callRes.val;
    if (cmp < 0)
    {
        return E_SORT_BEFORE;
    }
    return (cmp > 0) ? E_SORT_AFTER : E_SORT_EQUAL;
}

// ============================================================================
// SortCompare (0x005b6340, Javascript_Array.cpp:880)
// ============================================================================

E_MYSORTVAL SortCompare(RValue* ignoreme, RValue* x, RValue* y)
{
    (void)ignoreme;

    if ((x->kind & MASK_KIND_RVALUE) == VALUE_UNDEFINED)
    {
        return E_SORT_AFTER;
    }
    if ((y->kind & MASK_KIND_RVALUE) == VALUE_UNDEFINED)
    {
        return E_SORT_BEFORE;
    }

    RValue xStr;
    EJSRetVal rv = F_JS_ToString(xStr, x);
    if (rv != EJSRV_OKAY)
    {
        return translate(rv);
    }

    RValue yStr;
    rv = F_JS_ToString(yStr, y);
    if (rv != EJSRV_OKAY)
    {
        return translate(rv);
    }

    int cmp = strcmp(xStr.pRefString->m_thing, yStr.pRefString->m_thing);
    if (cmp < 0)
    {
        return E_SORT_BEFORE;
    }
    return (cmp > 0) ? E_SORT_AFTER : E_SORT_EQUAL;
}

// ============================================================================
// myswap (0x005b6400, Javascript_Array.cpp:904)
// ============================================================================

void myswap(RValue* v, int x, int y)
{
    RValue tmp = v[x];
    v[x] = v[y];
    v[y] = tmp;
}

// ============================================================================
// mysort (0x005b6460, Javascript_Array.cpp:912)
// ============================================================================

E_MYSORTVAL mysort(RValue* v, int left, int right, RValue* call, E_MYSORTVAL (*comp)(RValue*, RValue*, RValue*))
{
    if (left >= right)
    {
        return E_SORT_EQUAL;
    }

    myswap(v, left, (left + right) / 2);
    int last = left;
    for (int i = left + 1; i <= right; ++i)
    {
        E_MYSORTVAL cmp = comp(call, &v[i], &v[left]);
        if (cmp == E_SORT_THROW_TYPE_ERROR || cmp == E_SORT_PROPOGATE_EXCEPTION)
        {
            return cmp;
        }
        if (cmp < E_SORT_EQUAL)
        {
            myswap(v, ++last, i);
        }
    }
    myswap(v, left, last);
    mysort(v, left, last - 1, call, comp);
    mysort(v, last + 1, right, call, comp);
    return E_SORT_EQUAL;
}

// ============================================================================
// JS_Array_prototype_sort (0x005b6630, Javascript_Array.cpp:936)
// ============================================================================

void JS_Array_prototype_sort(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    uint32 len = pInner->m_nvars;

    RValue* pCall = NULL;
    E_MYSORTVAL (*pComp)(RValue*, RValue*, RValue*) = SortCompare;

    if (argc > 0)
    {
        if (!JS_IsCallable(arg[0]))
        {
            JSThrowTypeError("Could not call comparison function from Array.prototype.sort");
            return;
        }
        pCall = &arg[0];
        pComp = SortCompareProvided;
    }

    E_MYSORTVAL ret = mysort(pInner->yyvars, 0, (int)len - 1, pCall, pComp);
    if (ret == E_SORT_PROPOGATE_EXCEPTION)
    {
        return;
    }
    if (ret == E_SORT_THROW_TYPE_ERROR)
    {
        JSThrowTypeError("Could not convert array entry to string in call to Array.prototype.sort.");
        return;
    }

    result.kind = VALUE_OBJECT;
    result.pObj = _self;
}

// ============================================================================
// JS_Array_prototype_every (0x005b6720, Javascript_Array.cpp:965)
// ============================================================================

void JS_Array_prototype_every(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    result.kind = VALUE_BOOL;
    result.val  = 0.0;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    if (argc <= 0 || !JS_IsCallable(arg[0]))
    {
        JSThrowTypeError("Could not call comparison function from Array.prototype.every");
        return;
    }

    uint32 len = pInner->m_nvars;
    YYObjectBase* pThisArg = (argc >= 2) ? arg[1].pObj : NULL;

    for (uint32 k = 0; k < len; ++k)
    {
        RValue* pElem = pInner->GetYYVar((int)k);
        if ((pElem->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
        {
            RValue callArgs[3];
            callArgs[0] = *pElem;
            callArgs[1].kind = VALUE_REAL;
            callArgs[1].val  = (double)k;
            callArgs[2].kind = VALUE_OBJECT;
            callArgs[2].pObj = pInner;

            RValue callRes;
            EJSRetVal rv = Call_RValue(pThisArg, &callRes, &arg[0], 3, callArgs);
            if (rv == EJSRV_PROPOGATE_EXCEPTION)
            {
                return;
            }
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Type error occurred in function called by Array.prototype.every");
                return;
            }
            if (!JS_ToBoolean(callRes))
            {
                return;
            }
        }
    }

    result.val = 1.0;
}

// ============================================================================
// JS_Array_prototype_some (0x005b69b0, Javascript_Array.cpp:1014)
// ============================================================================

void JS_Array_prototype_some(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    result.kind = VALUE_BOOL;
    result.val  = 1.0;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    if (argc <= 0 || !JS_IsCallable(arg[0]))
    {
        JSThrowTypeError("Could not call comparison function from Array.prototype.some");
        return;
    }

    uint32 len = pInner->m_nvars;
    YYObjectBase* pThisArg = (argc >= 2) ? arg[1].pObj : NULL;

    for (uint32 k = 0; k < len; ++k)
    {
        RValue* pElem = pInner->GetYYVar((int)k);
        if ((pElem->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
        {
            RValue callArgs[3];
            callArgs[0] = *pElem;
            callArgs[1].kind = VALUE_REAL;
            callArgs[1].val  = (double)k;
            callArgs[2].kind = VALUE_OBJECT;
            callArgs[2].pObj = pInner;

            RValue callRes;
            EJSRetVal rv = Call_RValue(pThisArg, &callRes, &arg[0], 3, callArgs);
            if (rv == EJSRV_PROPOGATE_EXCEPTION)
            {
                return;
            }
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Type error occurred in function called by Array.prototype.some");
                return;
            }
            if (JS_ToBoolean(callRes))
            {
                return;
            }
        }
    }

    result.val = 0.0;
}

// ============================================================================
// JS_Array_prototype_forEach (0x005b6c30, Javascript_Array.cpp:1063)
// ============================================================================

void JS_Array_prototype_forEach(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    result.kind = VALUE_UNDEFINED;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    if (argc <= 0 || !JS_IsCallable(arg[0]))
    {
        JSThrowTypeError("Could not call comparison function from Array.prototype.forEach");
        return;
    }

    uint32 len = pInner->m_nvars;
    YYObjectBase* pThisArg = (argc >= 2) ? arg[1].pObj : NULL;

    for (uint32 k = 0; k < len; ++k)
    {
        RValue* pElem = pInner->GetYYVar((int)k);
        if ((pElem->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
        {
            RValue callArgs[3];
            callArgs[0] = *pElem;
            callArgs[1].kind = VALUE_REAL;
            callArgs[1].val  = (double)k;
            callArgs[2].kind = VALUE_OBJECT;
            callArgs[2].pObj = pInner;

            RValue callRes;
            EJSRetVal rv = Call_RValue(pThisArg, &callRes, &arg[0], 3, callArgs);
            if (rv == EJSRV_PROPOGATE_EXCEPTION)
            {
                return;
            }
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Type error occurred in function called by Array.prototype.forEach");
                return;
            }
        }
    }
}

// ============================================================================
// JS_Array_prototype_map (0x005b6e10, Javascript_Array.cpp:1104)
// ============================================================================

void JS_Array_prototype_map(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    result.kind = VALUE_UNDEFINED;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    if (argc <= 0 || !JS_IsCallable(arg[0]))
    {
        JSThrowTypeError("Could not call comparison function from Array.prototype.map");
        return;
    }

    uint32 len = pInner->m_nvars;
    YYObjectBase* pThisArg = (argc >= 2) ? arg[1].pObj : NULL;

    F_JSNewArray_NoArguments(result, _self, other, 0, NULL);

    char idxBuf[128];
    for (uint32 k = 0; k < len; ++k)
    {
        RValue* pElem = pInner->GetYYVar((int)k);
        if ((pElem->kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            _itoa((int)k, idxBuf, 10);
            JS_Array_Put(result.pObj, pInner->GetYYVar((int)k), idxBuf);
        }
        else
        {
            RValue callArgs[3];
            callArgs[0] = *pElem;
            callArgs[1].kind = VALUE_REAL;
            callArgs[1].val  = (double)k;
            callArgs[2].kind = VALUE_OBJECT;
            callArgs[2].pObj = pInner;

            RValue callRes;
            EJSRetVal rv = Call_RValue(pThisArg, &callRes, &arg[0], 3, callArgs);
            if (rv == EJSRV_PROPOGATE_EXCEPTION)
            {
                return;
            }
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Type error occurred in function called by Array.prototype.map");
                return;
            }

            _itoa((int)k, idxBuf, 10);
            JS_Array_Put(result.pObj, &callRes, idxBuf);
        }
    }
}

// ============================================================================
// JS_Array_prototype_filter (0x005b70c0, Javascript_Array.cpp:1159)
// ============================================================================

void JS_Array_prototype_filter(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    result.kind = VALUE_UNDEFINED;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    if (argc <= 0 || !JS_IsCallable(arg[0]))
    {
        JSThrowTypeError("Could not call comparison function from Array.prototype.filter");
        return;
    }

    uint32 len = pInner->m_nvars;
    YYObjectBase* pThisArg = (argc >= 2) ? arg[1].pObj : NULL;

    F_JSNewArray_NoArguments(result, _self, other, 0, NULL);
    YYObjectBase* pOutInner = result.pObj->GetYYVar(1)->pObj;

    char idxBuf[128];
    for (uint32 k = 0; k < len; ++k)
    {
        RValue* pElem = pInner->GetYYVar((int)k);
        if ((pElem->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
        {
            RValue callArgs[3];
            callArgs[0] = *pElem;
            callArgs[1].kind = VALUE_REAL;
            callArgs[1].val  = (double)k;
            callArgs[2].kind = VALUE_OBJECT;
            callArgs[2].pObj = pInner;

            RValue callRes;
            EJSRetVal rv = Call_RValue(pThisArg, &callRes, &arg[0], 3, callArgs);
            if (rv == EJSRV_PROPOGATE_EXCEPTION)
            {
                return;
            }
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Type error occurred in function called by Array.prototype.filter");
                return;
            }

            if (JS_ToBoolean(callRes))
            {
                _itoa((int)pOutInner->m_nvars, idxBuf, 10);
                JS_Array_Put(result.pObj, pInner->GetYYVar((int)k), idxBuf);
            }
        }
    }
}

// ============================================================================
// JS_Array_prototype_reduce (0x005b73f0, Javascript_Array.cpp:1212)
// ============================================================================

void JS_Array_prototype_reduce(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    result.kind = VALUE_UNDEFINED;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    if (argc <= 0 || !JS_IsCallable(arg[0]))
    {
        JSThrowTypeError("Could not call comparison function from Array.prototype.reduce");
        return;
    }

    uint32 len = pInner->m_nvars;
    RValue accumulator = *pInner->GetYYVar(0);
    uint32 startIdx = 1;
    if (argc >= 2)
    {
        accumulator = arg[1];
        startIdx = 0;
    }

    F_JSNewArray_NoArguments(result, _self, other, 0, NULL);

    for (uint32 k = startIdx; k < len; ++k)
    {
        RValue* pElem = pInner->GetYYVar((int)k);
        if ((pElem->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
        {
            RValue callArgs[4];
            callArgs[0] = accumulator;
            callArgs[1] = *pElem;
            callArgs[2].kind = VALUE_REAL;
            callArgs[2].val  = (double)k;
            callArgs[3].kind = VALUE_OBJECT;
            callArgs[3].pObj = pInner;

            RValue callRes;
            EJSRetVal rv = Call_RValue(NULL, &callRes, &arg[0], 3, callArgs);
            if (rv == EJSRV_PROPOGATE_EXCEPTION)
            {
                return;
            }
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Type error occurred in function called by Array.prototype.reduce");
                return;
            }
            accumulator = callRes;
        }
    }

    result = accumulator;
}

// ============================================================================
// JS_Array_prototype_reduceRight (0x005b76c0, Javascript_Array.cpp:1267)
// ============================================================================

void JS_Array_prototype_reduceRight(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    result.kind = VALUE_UNDEFINED;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    if (argc <= 0 || !JS_IsCallable(arg[0]))
    {
        JSThrowTypeError("Could not call comparison function from Array.prototype.reduceRight");
        return;
    }

    int len = (int)pInner->m_nvars;
    int lastIdx = len - 1;
    int startIdx = len - 2;
    RValue accumulator = *pInner->GetYYVar(lastIdx);
    if (argc >= 2)
    {
        accumulator = arg[1];
        startIdx = lastIdx;
    }

    F_JSNewArray_NoArguments(result, _self, other, 0, NULL);
    (void)result.pObj->GetYYVar(1);

    for (int k = startIdx; k >= 0; --k)
    {
        RValue* pElem = pInner->GetYYVar(k);
        if ((pElem->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
        {
            RValue callArgs[4];
            callArgs[0] = accumulator;
            callArgs[1] = *pElem;
            callArgs[2].kind = VALUE_REAL;
            callArgs[2].val  = (double)k;
            callArgs[3].kind = VALUE_OBJECT;
            callArgs[3].pObj = pInner;

            RValue callRes;
            EJSRetVal rv = Call_RValue(NULL, &callRes, &arg[0], 3, callArgs);
            if (rv == EJSRV_PROPOGATE_EXCEPTION)
            {
                return;
            }
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Type error occurred in function called by Array.prototype.reduceRight");
                return;
            }
            accumulator = callRes;
        }
    }

    result = accumulator;
}

// ============================================================================
// JS_Array_prototype_indexOf (0x005b7980, Javascript_Array.cpp:1322)
// ============================================================================

void JS_Array_prototype_indexOf(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    result.kind = VALUE_REAL;
    result.val  = -1.0;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    uint32 len = pInner->m_nvars;
    if (len == 0)
    {
        return;
    }

    RValue searchElement;
    searchElement.kind = VALUE_UNDEFINED;
    uint32 fromIdx = 0;
    if (argc > 0)
    {
        searchElement = arg[0];
        if (argc >= 2)
        {
            fromIdx = (uint32)YYGetInt32(arg, 1);
        }
    }

    for (uint32 k = fromIdx; k < len; ++k)
    {
        RValue* pElem = pInner->GetYYVar((int)k);
        if (JS_Global_abstractStrictEqualityComparison(*pElem, searchElement))
        {
            result.val = (double)k;
            return;
        }
    }
}

// ============================================================================
// JS_Array_prototype_lastIndexOf (0x005b7a90, Javascript_Array.cpp:1360)
// ============================================================================

void JS_Array_prototype_lastIndexOf(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    result.kind = VALUE_REAL;
    result.val  = -1.0;

    YYObjectBase* pInner = _self->GetYYVar(1)->pObj;
    int len = (int)pInner->m_nvars;
    if (len == 0)
    {
        return;
    }

    RValue searchElement;
    searchElement.kind = VALUE_UNDEFINED;
    int fromIdx = len - 1;
    if (argc > 0)
    {
        searchElement = arg[0];
        if (argc >= 2)
        {
            fromIdx = YYGetInt32(arg, 1);
        }
    }

    for (int k = fromIdx; k >= 0; --k)
    {
        RValue* pElem = pInner->GetYYVar(k);
        if (JS_Global_abstractStrictEqualityComparison(searchElement, *pElem))
        {
            result.val = (double)k;
            return;
        }
    }
}

// ============================================================================
// JS_ArrayObjectSetup (0x0059d5f0, Javascript_Array.cpp:1398)
// ============================================================================

void JS_ArrayObjectSetup()
{
    RValue protoVal;
    JS_StandardBuiltInObjectConstructor(protoVal, NULL, NULL, 0, NULL);
    YYObjectBase* pProto = protoVal.pObj;
    JS_Standard_Builtin_Array_Prototype = pProto;
    pProto->m_class = "[[Array]]";
    pProto->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pProto, g_YYJSStandardBuiltInObjectPrototype);
    pProto->m_flags |= EOBF_EXTENSIBLE;

    pProto->Add("toString",       JS_SetupFunction(JS_Array_prototype_toString,       0), ERV_Writable | ERV_Configurable);
    pProto->Add("toLocaleString", JS_SetupFunction(JS_Array_prototype_toLocaleString, 0), ERV_Writable | ERV_Configurable);
    pProto->Add("concat",         JS_SetupFunction(JS_Array_prototype_concat,         1), ERV_Writable | ERV_Configurable);
    pProto->Add("join",           JS_SetupFunction(JS_Array_prototype_join,           0), ERV_Writable | ERV_Configurable);
    pProto->Add("pop",            JS_SetupFunction(JS_Array_prototype_pop,            0), ERV_Writable | ERV_Configurable);
    pProto->Add("push",           JS_SetupFunction(JS_Array_prototype_push,           1), ERV_Writable | ERV_Configurable);
    pProto->Add("reverse",        JS_SetupFunction(JS_Array_prototype_reverse,        0), ERV_Writable | ERV_Configurable);
    pProto->Add("shift",          JS_SetupFunction(JS_Array_prototype_shift,          0), ERV_Writable | ERV_Configurable);
    pProto->Add("slice",          JS_SetupFunction(JS_Array_prototype_slice,          2), ERV_Writable | ERV_Configurable);
    pProto->Add("sort",           JS_SetupFunction(JS_Array_prototype_sort,           1), ERV_Writable | ERV_Configurable);
    pProto->Add("splice",         JS_SetupFunction(JS_Array_prototype_splice,         2), ERV_Writable | ERV_Configurable);
    pProto->Add("unshift",        JS_SetupFunction(JS_Array_prototype_unshift,        1), ERV_Writable | ERV_Configurable);
    pProto->Add("indexOf",        JS_SetupFunction(JS_Array_prototype_indexOf,        1), ERV_Writable | ERV_Configurable);
    pProto->Add("lastIndexOf",    JS_SetupFunction(JS_Array_prototype_lastIndexOf,    1), ERV_Writable | ERV_Configurable);
    pProto->Add("every",          JS_SetupFunction(JS_Array_prototype_every,          1), ERV_Writable | ERV_Configurable);
    pProto->Add("some",           JS_SetupFunction(JS_Array_prototype_some,           1), ERV_Writable | ERV_Configurable);
    pProto->Add("forEach",        JS_SetupFunction(JS_Array_prototype_forEach,        1), ERV_Writable | ERV_Configurable);
    pProto->Add("map",            JS_SetupFunction(JS_Array_prototype_map,            1), ERV_Writable | ERV_Configurable);
    pProto->Add("filter",         JS_SetupFunction(JS_Array_prototype_filter,         1), ERV_Writable | ERV_Configurable);
    pProto->Add("reduce",         JS_SetupFunction(JS_Array_prototype_reduce,         1), ERV_Writable | ERV_Configurable);
    pProto->Add("reduceRight",    JS_SetupFunction(JS_Array_prototype_reduceRight,    1), ERV_Writable | ERV_Configurable);

    CScriptRef* pCtor = JS_SetupFunction(F_JSArrayCall, 0, false);
    pCtor->Add("isArray", JS_SetupFunction(F_JS_Array_isArray, 0), ERV_None);
    pCtor->m_construct = F_JSArrayCall;

    pProto->Add("constructor", pCtor, ERV_None);

    RValue* pProtoSlot = pCtor->GetYYVar(0);
    pProtoSlot->pObj = JS_Standard_Builtin_Array_Prototype;
    DeterminePotentialRoot(pCtor, JS_Standard_Builtin_Array_Prototype);
    pProtoSlot->kind  = VALUE_OBJECT;
    pProtoSlot->flags = ERV_None;

    g_pGlobal->Add("Array", pCtor, ERV_None);
}

// ============================================================================
// JSArrayGet (0x005b3460, Javascript_Array.cpp:1447)
// ============================================================================

bool JSArrayGet(RValue* _pJSArray, RValue* _pIndex, RValue* _pRes)
{
    if (_pJSArray == NULL || _pJSArray->kind != VALUE_OBJECT)
    {
        return false;
    }

    YYObjectBase* pObj = _pJSArray->pObj;
    if (strcmp(pObj->m_class, "Array") != 0)
    {
        RValue* pFound = pObj->FindValue(_pIndex->pRefString->m_thing);
        if (pFound == NULL)
        {
            return false;
        }
        COPY_RValue(_pRes, pFound);
        return true;
    }

    YYObjectBase* pInner = pObj->GetYYVar(1)->pObj;
    if (_pIndex->kind != VALUE_UNDEFINED)
    {
        uint32 idx = (uint32)YYGetInt32(_pIndex, 0);
        if (_pIndex->kind == VALUE_REAL)
        {
            idx = (uint32)(int)_pIndex->val;
        }
        if (idx < pInner->m_nvars)
        {
            COPY_RValue(_pRes, pInner->GetYYVar((int)idx));
            return true;
        }
    }

    _pRes->kind = VALUE_UNDEFINED;
    return true;
}

// ============================================================================
// JSArrayPut (0x005b0040, Javascript_Array.cpp:1492)
// ============================================================================

bool JSArrayPut(RValue* _pJSArray, RValue* _pIndex, RValue* _pRes)
{
    if (_pJSArray == NULL || _pJSArray->kind != VALUE_OBJECT)
    {
        return false;
    }

    YYObjectBase* pObj = _pJSArray->pObj;
    if (strcmp(pObj->m_class, "Array") == 0)
    {
        YYObjectBase* pInner = pObj->GetYYVar(1)->pObj;
        if (_pIndex->kind == VALUE_REAL)
        {
            double d = _pIndex->val;
            if ((double)(int)d == d && (int)d >= 0)
            {
                SetArrayEntry(pInner, (size_t)(int)d, _pRes);
                return true;
            }
        }
        pInner->Add(_pIndex->pRefString->m_thing, *_pRes, ERV_None);
        return false;
    }

    pObj->Add(_pIndex->pRefString->m_thing, *_pRes, ERV_None);
    return false;
}

// ============================================================================
// F_JSNewArray (0x005b7b90, Javascript_Array.cpp:1518)
// ============================================================================

void F_JSNewArray(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    int allocSize = (argc >= 8) ? argc : 8;
    F_JSNewArray_NoArguments(Result, selfinst, otherinst, allocSize, arg);

    YYObjectBase* pInner = Result.pObj->GetYYVar(1)->pObj;
    PushContextStack(pInner);
    pInner->m_nvars = (uint32)argc;
    for (int i = 0; i < argc; ++i)
    {
        COPY_RValue(&pInner->yyvars[i], &arg[i]);
        pInner->yyvars[i].flags = ERV_Enumerable | ERV_Writable | ERV_Configurable;
    }
    PopContextStack();
}

// ============================================================================
// F_NewGMLArray (0x005b7d30, Javascript_Array.cpp:1537)
// ============================================================================

void F_NewGMLArray(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_ARRAY;
    Result.pRefArray = ARRAY_RefAlloc(&Result);
    PushContextStack(NULL);
    for (int i = 0; i < argc; ++i)
    {
        SET_RValue_Array(&Result, &arg[i], i);
    }
    PopContextStack();
}
