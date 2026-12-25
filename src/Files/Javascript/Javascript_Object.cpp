// ============================================================================
// Files/Javascript/Javascript_Object.cpp
// Embedded ECMAScript Object constructor, built-in Object.* static methods,
// Object.prototype.* methods, property descriptor helpers, Get/Put/Delete/
// DefineOwnProperty/DefaultValue abstract operations, and Object global setup.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <alloca.h>
#endif
#include "Files/Javascript/Javascript.h"
#include "Files/Code/Code_Variable.h"
#include "Files/Code/Code_Main.h"
#include "Platform/LinkedList.h"
#include "Files/Base/Common.h"

// ============================================================================
// Global Object prototype pointer & static constructor ref
// (Javascript_Object.cpp:9, 1279)
// ============================================================================

YYObjectBase* g_YYJSStandardBuiltInObjectPrototype = NULL;
static RValue s_JSObject;

// ============================================================================
// TDescriptorPair (Javascript_Object.cpp:743, sizeof == 40)
// Intrusive doubly-linked node used by Object.defineProperties to hold
// (propertyName, propertyDescriptor) pairs before applying them.
// ============================================================================

struct TDescriptorPair
{
    /* +0x0000 */ RValue           name;
    /* +0x0010 */ RValue           desc;
    /* +0x0020 */ TDescriptorPair* next;
    /* +0x0024 */ TDescriptorPair* prev;

    TDescriptorPair()
        : next(NULL)
        , prev(NULL)
    {
        memset(&name, 0, sizeof(name));
        memset(&desc, 0, sizeof(desc));
    }

    ~TDescriptorPair()
    {
        FREE_RValue(&name);
        FREE_RValue(&desc);
    }

    TDescriptorPair* GetNext() { return next; }
    void SetNext(TDescriptorPair* _pNext) { next = _pNext; }
    TDescriptorPair* GetPrev() { return prev; }
    void SetPrev(TDescriptorPair* _pPrev) { prev = _pPrev; }
};

YY_LAYOUT_ASSERT(sizeof(TDescriptorPair) == 40, "TDescriptorPair size mismatch");
YY_LAYOUT_ASSERT(offsetof(TDescriptorPair, name) == 0x00, "TDescriptorPair::name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TDescriptorPair, desc) == 0x10, "TDescriptorPair::desc offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TDescriptorPair, next) == 0x20, "TDescriptorPair::next offset mismatch");
YY_LAYOUT_ASSERT(offsetof(TDescriptorPair, prev) == 0x24, "TDescriptorPair::prev offset mismatch");

// ============================================================================
// JS_StandardBuiltInObjectConstructor (0x005a3aa0, Javascript_Object.cpp:11)
// ============================================================================

void JS_StandardBuiltInObjectConstructor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    YYSetInstance(&Result);
    YYObjectBase* pObj = Result.pObj;
    pObj->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pObj, g_YYJSStandardBuiltInObjectPrototype);
    pObj->m_class = "Object";
    pObj->m_flags |= EOBF_EXTENSIBLE;
    pObj->m_getOwnProperty    = JS_DefaultGetOwnProperty;
    pObj->m_deleteProperty    = JS_DeleteProperty;
    pObj->m_defineOwnProperty = JS_DefineOwnProperty_Internal;
}

// ============================================================================
// JS_StandardScriptRefConstructor (0x005a8e20, Javascript_Object.cpp:25)
// ============================================================================

void JS_StandardScriptRefConstructor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    YYSetScriptRef(&Result);
    YYObjectBase* pObj = Result.pObj;
    pObj->m_prototype = JS_Standard_Builtin_Function_Prototype;
    DeterminePotentialRoot(pObj, JS_Standard_Builtin_Function_Prototype);
    pObj->m_class = "Function";
    pObj->m_flags |= EOBF_EXTENSIBLE;
    pObj->m_getOwnProperty    = JS_DefaultGetOwnProperty;
    pObj->m_deleteProperty    = JS_DeleteProperty;
    pObj->m_defineOwnProperty = JS_DefineOwnProperty_Internal;
}

// ============================================================================
// HasInstance (0x005a56d0, Javascript_Object.cpp:39)
// ============================================================================

EHasInstanceRetVal HasInstance(YYObjectBase* F, RValue* _V)
{
    if ((_V->kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        return E_FALSE;
    }

    RValue* pProtoVal = F->GetYYVar(0);
    if ((pProtoVal->kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        return E_TYPE_ERROR;
    }

    YYObjectBase* pTargetProto = pProtoVal->pObj;
    YYObjectBase* pCur = _V->pObj->m_prototype;
    while (pCur != NULL)
    {
        if (pCur == pTargetProto)
        {
            return E_TRUE;
        }
        pCur = pCur->m_prototype;
        DeterminePotentialRoot(_V->pObj, pCur);
    }
    return E_FALSE;
}

// ============================================================================
// F_JSObjectConstructor (0x005a8e70, Javascript_Object.cpp:70)
// ============================================================================

void F_JSObjectConstructor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;

    JS_StandardBuiltInObjectConstructor(Result, selfinst, otherinst, argc, arg);

    YYObjectBase* pSelf = (YYObjectBase*)selfinst;
    if (pSelf->m_kind == OBJECT_KIND_SCRIPTREF)
    {
        CScriptRef* pScriptRef = (CScriptRef*)pSelf;
        YYObjectBase* pNewObj = Result.pObj;

        RValue* pProtoVal = pScriptRef->GetYYVar(0);
        if (pProtoVal != NULL && (pProtoVal->kind & MASK_KIND_RVALUE) == VALUE_OBJECT)
        {
            pNewObj->m_prototype = pProtoVal->pObj;
            DeterminePotentialRoot(pNewObj, pProtoVal->pObj);
        }
        else
        {
            pNewObj->m_prototype = NULL;
        }

        if (pScriptRef->m_callScript != NULL)
        {
            RValue callRes;
            memset(&callRes, 0, sizeof(callRes));
            callRes.kind = VALUE_UNSET;
            Call_ScriptRef(pNewObj, &callRes, pScriptRef, argc, arg);
            FREE_RValue(&callRes);
        }
    }
}

// ============================================================================
// F_JSObjectConstructor_Internal (0x005ab480, Javascript_Object.cpp:101)
// ============================================================================

void F_JSObjectConstructor_Internal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    if (argc > 0)
    {
        int kind = arg[0].kind & MASK_KIND_RVALUE;
        switch (kind)
        {
        case VALUE_REAL:
        case VALUE_STRING:
        case VALUE_INT32:
        case VALUE_INT64:
        case VALUE_BOOL:
            if (F_JS_ToObject(Result, &arg[0]) == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert argument to new Object");
            }
            return;
        case VALUE_OBJECT:
            COPY_RValue(&Result, &arg[0]);
            return;
        default:
            break;
        }
    }

    JS_StandardBuiltInObjectConstructor(Result, selfinst, otherinst, argc, arg);
}

// ============================================================================
// F_JSObjectCall (0x005ab5f0, Javascript_Object.cpp:124)
// ============================================================================

void F_JSObjectCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    if (argc == 0 || arg[0].kind == VALUE_UNDEFINED || arg[0].kind == VALUE_NULL)
    {
        JS_StandardBuiltInObjectConstructor(Result, selfinst, otherinst, argc, arg);
    }
    else if (F_JSToObject(Result, selfinst, otherinst, argc, arg) == ETORV_TYPEERROR)
    {
        JSThrowTypeError("NoMessage");
    }
}

// ============================================================================
// F_JS_Object_defineProperty (0x005ab680, Javascript_Object.cpp:142)
// ============================================================================

void F_JS_Object_defineProperty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue propName;
    memset(&propName, 0, sizeof(propName));
    propName.kind = VALUE_UNSET;
    if (F_JS_ToString(propName, &arg[1]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue desc;
    memset(&desc, 0, sizeof(desc));
    desc.kind = VALUE_UNSET;
    if (F_JS_ToPropertyDescriptor(&desc, &arg[2]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    EJSRetValBool ret = JS_DefineOwnProperty(arg[0].pObj, propName.pRefString->m_thing, &desc, true);
    if (ret == EJSRVB_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
    }
    else
    {
        Result = arg[0];
    }
}

// ============================================================================
// JS_DefineOwnProperty_Internal (0x005a3580, Javascript_Object.cpp:185)
// ============================================================================

EJSRetValBool JS_DefineOwnProperty_Internal(YYObjectBase* obj, const char* name, RValue* property_descriptor, bool should_throw)
{
    PushContextStack(obj);
    EJSRetValBool rejectRet = should_throw ? EJSRVB_TYPE_ERROR : EJSRVB_FALSE;

    RValue current;
    memset(&current, 0, sizeof(current));
    current.kind = VALUE_UNSET;

    JS_GetOwnProperty(obj, &current, name);

    int curKind = current.kind & MASK_KIND_RVALUE;
    if (curKind == VALUE_UNDEFINED || curKind == VALUE_UNSET)
    {
        if (!obj->IsExtensible())
        {
            PopContextStack();
            return rejectRet;
        }

        int slot = Code_Variable_FindAlloc_Slot_From_Name(obj, name);
        if (slot >= 0)
        {
            PushContextStack(obj);
            RValue* pDest = obj->GetYYVar(slot);
            COPY_RValue(pDest, property_descriptor);
            PopContextStack();
        }
        PopContextStack();
        return EJSRVB_TRUE;
    }

    int descKind = property_descriptor->kind & MASK_KIND_RVALUE;
    if (descKind == VALUE_UNSET)
    {
        PopContextStack();
        return EJSRVB_TRUE;
    }

    if (JS_SameValue(&current, property_descriptor) && current.flags == property_descriptor->flags)
    {
        PopContextStack();
        return EJSRVB_TRUE;
    }

    uint32 newFlags = property_descriptor->flags;
    if ((current.flags & ERV_Configurable) == 0)
    {
        if ((newFlags & ERV_Configurable) != 0)
        {
            PopContextStack();
            return rejectRet;
        }
        if ((newFlags & ERV_Enumerable) != 0 &&
            (newFlags & ERV_Enumerable) != (current.flags & ERV_Enumerable))
        {
            PopContextStack();
            return rejectRet;
        }
    }

    bool curIsAccessor  = (curKind  == VALUE_OBJECT && current.pObj->m_kind == OBJECT_KIND_ACCESSOR);
    bool descIsAccessor = (descKind == VALUE_OBJECT && property_descriptor->pObj->m_kind == OBJECT_KIND_ACCESSOR);

    if (descIsAccessor != curIsAccessor)
    {
        if ((current.flags & ERV_Configurable) == 0)
        {
            PopContextStack();
            return rejectRet;
        }
        newFlags = (current.flags | ~(ERV_Enumerable | ERV_Configurable)) & newFlags;
    }
    else if (curIsAccessor || descIsAccessor)
    {
        YYError("these are both accessors i guess??");
    }
    else
    {
        if ((current.flags & (ERV_Configurable | ERV_Writable)) == 0)
        {
            if ((newFlags & ERV_Writable) != 0 || !JS_SameValue(&current, property_descriptor))
            {
                PopContextStack();
                return rejectRet;
            }
        }
    }

    int slot = Code_Variable_Find_Slot_From_Name(obj, name);
    if (slot < 0)
    {
        obj->Add(name, *property_descriptor, (int)newFlags);
    }
    else
    {
        RValue* pDest = obj->GetYYVar(slot);
        PushContextStack(obj);
        COPY_RValue(pDest, property_descriptor);
        PopContextStack();
        pDest->flags = newFlags;
    }

    PopContextStack();
    return EJSRVB_TRUE;
}

// ============================================================================
// JS_DefineOwnProperty (0x005a6970, Javascript_Object.cpp:287)
// ============================================================================

EJSRetValBool JS_DefineOwnProperty(YYObjectBase* obj, const char* name, RValue* property_descriptor, bool should_throw)
{
    YYObjectBase* pCur = obj;
    while (pCur != NULL)
    {
        if (pCur->m_defineOwnProperty != NULL)
        {
            return pCur->m_defineOwnProperty(obj, name, property_descriptor, should_throw);
        }
        pCur = pCur->m_prototype;
    }
    return JS_DefineOwnProperty_Internal(obj, name, property_descriptor, should_throw);
}

// ============================================================================
// JS_DefineOwnPropertyRV (0x005ab7a0, Javascript_Object.cpp:310)
// ============================================================================

EJSRetValBool JS_DefineOwnPropertyRV(YYObjectBase* obj, RValue* name, RValue* property_descriptor, bool should_throw)
{
    return JS_DefineOwnProperty(obj, name->pRefString->m_thing, property_descriptor, should_throw);
}

// ============================================================================
// JS_GetOwnProperty (0x005aa980, Javascript_Object.cpp:315)
// ============================================================================

void JS_GetOwnProperty(YYObjectBase* obj, RValue* result, const char* p)
{
    YYObjectBase* pCur = obj;
    while (pCur != NULL)
    {
        if (pCur->m_getOwnProperty != NULL)
        {
            pCur->m_getOwnProperty(obj, result, p);
            return;
        }
        pCur = pCur->m_prototype;
    }
    result->kind = VALUE_UNSET;
}

// ============================================================================
// JS_DeleteProperty (0x005a3390, Javascript_Object.cpp:342)
// ============================================================================

void JS_DeleteProperty(YYObjectBase* obj, RValue* result, const char* p, bool _throw)
{
    bool isNumeric = false;
    if (p[0] != '\0')
    {
        isNumeric = true;
        for (int i = 0; p[i] != '\0'; ++i)
        {
            unsigned int d = (unsigned int)(unsigned char)p[i] - '0';
            if (d >= 10u)
            {
                isNumeric = false;
                break;
            }
        }
    }

    result->kind = VALUE_BOOL;

    if (isNumeric && (strcmp(obj->m_class, "Array") == 0 || strcmp(obj->m_class, "Arguments") == 0))
    {
        YYObjectBase* pInner = obj->GetYYVar(1)->pObj;
        long idx = strtol(p, NULL, 10);
        if (idx >= 0 && idx < (long)pInner->m_nvars)
        {
            RValue* pElem = pInner->GetYYVar((int)idx);
            pElem->kind  = VALUE_UNDEFINED;
            pElem->v64   = 0;
            pElem->flags = 0;
            result->val  = 1.0;
        }
        else
        {
            result->val = 0.0;
        }
        return;
    }

    int slot = Code_Variable_Find_Slot_From_Name(obj, p);
    if (slot == -1)
    {
        result->val = 1.0;
        return;
    }

    RValue* pVar = obj->GetYYVar(slot);
    if ((pVar->kind & MASK_KIND_RVALUE) == VALUE_UNSET)
    {
        result->val = 1.0;
        return;
    }

    if ((pVar->flags & ERV_Configurable) == 0)
    {
        if (_throw)
        {
            JSThrowTypeError("Trying to delete a non-configurable variable in a strict mode script.");
        }
        result->val = 0.0;
        return;
    }

    FREE_RValue(pVar);
    obj->GetYYVar(slot)->kind = VALUE_UNSET;
    result->val = 1.0;
}

// ============================================================================
// JS_DefaultGetOwnProperty (0x005a32d0, Javascript_Object.cpp:414)
// ============================================================================

void JS_DefaultGetOwnProperty(YYObjectBase* obj, RValue* result, const char* p)
{
    result->kind = VALUE_UNSET;
    if (obj->m_yyvarsMap != NULL)
    {
        int slot = Code_Variable_FindAlloc_Slot_From_Name(obj, p);
        RValue** ppV = obj->m_yyvarsMap->Find(slot);
        if (ppV != NULL)
        {
            *result = **ppV;
        }
    }
}

// ============================================================================
// JS_GetProperty (0x005a59c0, Javascript_Object.cpp:444)
// ============================================================================

void JS_GetProperty(YYObjectBase* obj, RValue* result, const char* p)
{
    YYObjectBase* pCur = obj;
    while (pCur != NULL)
    {
        JS_GetOwnProperty(pCur, result, p);
        if ((result->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
        {
            return;
        }
        pCur = pCur->m_prototype;
    }
    result->kind = VALUE_UNSET;
}

// ============================================================================
// JS_HasProperty (0x005a6500, Javascript_Object.cpp:467)
// ============================================================================

bool JS_HasProperty(YYObjectBase* obj, const char* P)
{
    RValue desc;
    desc.kind = VALUE_UNDEFINED;
    JS_GetProperty(obj, &desc, P);
    return (desc.kind & MASK_KIND_RVALUE) != VALUE_UNSET;
}

// ============================================================================
// JS_Object_Delete (0x005ab810, Javascript_Object.cpp:479)
// ============================================================================

bool JS_Object_Delete(YYObjectBase* O, const char* P, bool fThrow)
{
    RValue desc;
    desc.kind = VALUE_UNDEFINED;
    JS_GetOwnProperty(O, &desc, P);
    if ((desc.kind & MASK_KIND_RVALUE) == VALUE_UNDEFINED)
    {
        return true;
    }
    if ((desc.flags & ERV_Configurable) != 0)
    {
        return true;
    }
    if (fThrow)
    {
        JSThrowTypeError("NoMessage");
    }
    return false;
}

// ============================================================================
// JS_CanPut (0x005ab890, Javascript_Object.cpp:499)
// ============================================================================

bool JS_CanPut(YYObjectBase* O, const char* P)
{
    RValue desc;
    desc.kind = VALUE_UNDEFINED;
    JS_GetOwnProperty(O, &desc, P);

    int descKind = desc.kind & MASK_KIND_RVALUE;
    if (descKind != VALUE_UNDEFINED && descKind != VALUE_UNSET)
    {
        if (descKind == VALUE_OBJECT && desc.pObj->m_kind == OBJECT_KIND_ACCESSOR)
        {
            RValue* pSetter = desc.pObj->GetYYVar(1);
            return pSetter->kind != VALUE_UNSET && pSetter->kind != VALUE_UNDEFINED;
        }
        return (desc.flags & ERV_Writable) != 0;
    }

    if (O->m_prototype == NULL)
    {
        return O->IsExtensible();
    }

    RValue inherited;
    inherited.kind = VALUE_UNDEFINED;
    JS_GetProperty(O, &inherited, P);

    int inhKind = inherited.kind & MASK_KIND_RVALUE;
    if (inhKind == VALUE_UNDEFINED || inhKind == VALUE_UNSET)
    {
        return O->IsExtensible();
    }
    if (inhKind == VALUE_OBJECT && inherited.pObj->m_kind == OBJECT_KIND_ACCESSOR)
    {
        return O->IsExtensible();
    }
    return (inherited.flags & ERV_Writable) != 0;
}

// ============================================================================
// JS_Object_Put (0x005ab9f0, Javascript_Object.cpp:545)
// ============================================================================

void JS_Object_Put(YYObjectBase* O, RValue* pValue, const char* P, bool fThrow)
{
    if (!JS_CanPut(O, P))
    {
        if (fThrow)
        {
            JSThrowTypeError("NoMessage");
        }
        return;
    }

    RValue ownDesc;
    memset(&ownDesc, 0, sizeof(ownDesc));
    ownDesc.kind = VALUE_UNSET;
    JS_GetOwnProperty(O, &ownDesc, P);

    int ownKind = ownDesc.kind & MASK_KIND_RVALUE;
    if (ownKind != VALUE_UNSET && !(ownKind == VALUE_OBJECT && ownDesc.pObj->m_kind == OBJECT_KIND_ACCESSOR))
    {
        RValue valueDesc;
        valueDesc.v64   = pValue->v64;
        valueDesc.kind  = pValue->kind;
        valueDesc.flags = ownDesc.flags;

        if (strcmp(O->m_class, "Array") == 0)
        {
            JS_Array_Put(O, &valueDesc, P);
        }
        else if (strcmp(O->m_class, "Arguments") == 0)
        {
            JS_Argument_Put(O, &valueDesc, P);
        }
        else
        {
            JS_DefineOwnProperty(O, P, &valueDesc, fThrow);
        }
        return;
    }

    RValue desc;
    memset(&desc, 0, sizeof(desc));
    desc.kind = VALUE_UNSET;
    JS_GetProperty(O, &desc, P);
    if ((desc.kind & MASK_KIND_RVALUE) == VALUE_OBJECT && desc.pObj->m_kind == OBJECT_KIND_ACCESSOR)
    {
        Call_Accessor_Set(O, pValue, &desc);
        return;
    }

    RValue newDesc;
    newDesc.v64   = pValue->v64;
    newDesc.kind  = pValue->kind;
    newDesc.flags = ERV_Enumerable | ERV_Writable | ERV_Configurable;
    JS_DefineOwnProperty(O, P, &newDesc, fThrow);
}

// ============================================================================
// F_JS_Object_Get (0x005aac70, Javascript_Object.cpp:591)
// ============================================================================

void F_JS_Object_Get(YYObjectBase* O, RValue* result, const char* P)
{
    JS_GetProperty(O, result, P);

    if (result->kind == VALUE_UNSET || result->kind == VALUE_UNDEFINED)
    {
        return;
    }

    if ((result->kind & MASK_KIND_RVALUE) == VALUE_OBJECT && result->pObj->m_kind == OBJECT_KIND_ACCESSOR)
    {
        RValue* pGetter = result->pObj->GetYYVar(0);
        if (pGetter->kind == VALUE_UNDEFINED || pGetter->kind == VALUE_UNSET)
        {
            result->v64   = 0;
            result->flags = 0;
            result->kind  = VALUE_UNDEFINED;
        }
        else
        {
            RValue getRes;
            Call_Accessor_Get(O, &getRes, result);
            *result = getRes;
        }
    }
}

// ============================================================================
// F_JS_IsPrimitive (0x005aac40, Javascript_Object.cpp:622)
// ============================================================================

bool F_JS_IsPrimitive(RValue& r)
{
    switch (r.kind)
    {
    case VALUE_REAL:
    case VALUE_STRING:
    case VALUE_UNDEFINED:
    case VALUE_INT32:
    case VALUE_INT64:
    case VALUE_NULL:
    case VALUE_BOOL:
        return true;
    default:
        return false;
    }
}

// ============================================================================
// F_JS_Object_DefaultValue (0x005a7d90, Javascript_Object.cpp:639)
// ============================================================================

EJSRetVal F_JS_Object_DefaultValue(YYObjectBase* O, RValue& Result, int PreferredType)
{
    if (PreferredType != VALUE_REAL && PreferredType != VALUE_STRING &&
        PreferredType != VALUE_INT32 && PreferredType != VALUE_INT64)
    {
        PreferredType = (strcmp(O->m_class, "Date") == 0) ? VALUE_STRING : VALUE_REAL;
    }

    if (PreferredType == VALUE_STRING)
    {
        RValue toStringVal;
        toStringVal.kind = VALUE_UNDEFINED;
        F_JS_Object_Get(O, &toStringVal, "toString");
        if (JS_IsCallable(toStringVal))
        {
            RValue str;
            str.kind = VALUE_UNDEFINED;
            if (Call_ScriptRef(O, &str, (CScriptRef*)toStringVal.pObj, 0, NULL) == EJSRV_PROPOGATE_EXCEPTION)
            {
                return EJSRV_PROPOGATE_EXCEPTION;
            }
            if (F_JS_IsPrimitive(str))
            {
                COPY_RValue(&Result, &str);
                FREE_RValue(&str);
                return EJSRV_OKAY;
            }
            FREE_RValue(&str);
        }

        RValue valueOfVal;
        valueOfVal.kind = VALUE_UNDEFINED;
        F_JS_Object_Get(O, &valueOfVal, "valueOf");
        if (JS_IsCallable(valueOfVal))
        {
            RValue val;
            val.kind = VALUE_UNDEFINED;
            if (Call_ScriptRef(O, &val, (CScriptRef*)valueOfVal.pObj, 0, NULL) == EJSRV_PROPOGATE_EXCEPTION)
            {
                return EJSRV_PROPOGATE_EXCEPTION;
            }
            if (F_JS_IsPrimitive(val))
            {
                COPY_RValue(&Result, &val);
                FREE_RValue(&val);
                return EJSRV_OKAY;
            }
            FREE_RValue(&val);
        }
        return EJSRV_TYPE_ERROR;
    }
    else if (PreferredType == VALUE_REAL || PreferredType == VALUE_INT32 || PreferredType == VALUE_INT64)
    {
        RValue valueOfVal;
        valueOfVal.kind = VALUE_UNDEFINED;
        F_JS_Object_Get(O, &valueOfVal, "valueOf");
        if (JS_IsCallable(valueOfVal))
        {
            RValue val;
            val.kind = VALUE_UNDEFINED;
            if (Call_ScriptRef(O, &val, (CScriptRef*)valueOfVal.pObj, 0, NULL) == EJSRV_PROPOGATE_EXCEPTION)
            {
                return EJSRV_PROPOGATE_EXCEPTION;
            }
            if (F_JS_IsPrimitive(val))
            {
                COPY_RValue(&Result, &val);
                FREE_RValue(&val);
                return EJSRV_OKAY;
            }
            FREE_RValue(&val);
        }

        RValue toStringVal;
        toStringVal.kind = VALUE_UNDEFINED;
        F_JS_Object_Get(O, &toStringVal, "toString");
        if (JS_IsCallable(toStringVal))
        {
            RValue str;
            str.kind = VALUE_UNDEFINED;
            if (Call_ScriptRef(O, &str, (CScriptRef*)toStringVal.pObj, 0, NULL) == EJSRV_PROPOGATE_EXCEPTION)
            {
                return EJSRV_PROPOGATE_EXCEPTION;
            }
            if (F_JS_IsPrimitive(str))
            {
                COPY_RValue(&Result, &str);
                FREE_RValue(&str);
                return EJSRV_OKAY;
            }
            FREE_RValue(&str);
        }
        return EJSRV_TYPE_ERROR;
    }

    YYError("unhandled type for JS_Object_DefaultValue");
    return EJSRV_TYPE_ERROR;
}

// ============================================================================
// F_JS_Object_defineProperties (0x005abf90, Javascript_Object.cpp:779)
// ============================================================================

void F_JS_Object_defineProperties(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue propsObj;
    if (F_JS_ToObject(&propsObj, &arg[1]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    YYObjectBase* pProps = propsObj.pObj;
    LinkedList<TDescriptorPair> descriptors;
    YYObject_EnumerablePropertyNameIterator it(pProps);

    RValue propName;
    memset(&propName, 0, sizeof(propName));
    propName.kind = VALUE_UNSET;

    while (it.Next(&propName))
    {
        RValue descObj;
        F_JS_Object_Get(pProps, &descObj, propName.pRefString->m_thing);
        if (descObj.kind != VALUE_UNSET)
        {
            TDescriptorPair* pPair = new TDescriptorPair();
            COPY_RValue__Post(&pPair->name, &propName);
            if (F_JS_ToPropertyDescriptor(&pPair->desc, &descObj) == EJSRV_TYPE_ERROR)
            {
                descriptors.Clear(eDelete_delete);
                JSThrowTypeError("NoMessage");
                return;
            }
            descriptors.AddLast(pPair);
        }
    }

    for (TDescriptorPair* pCur = descriptors.GetFirst(); pCur != NULL; pCur = pCur->GetNext())
    {
        if (JS_DefineOwnProperty(arg[0].pObj, pCur->name.pRefString->m_thing, &pCur->desc, true) == EJSRVB_TYPE_ERROR)
        {
            descriptors.Clear(eDelete_delete);
            JSThrowTypeError("NoMessage");
            return;
        }
    }

    descriptors.Clear(eDelete_delete);
    Result = arg[0];
}

// ============================================================================
// F_JS_Object_getPrototypeOf (0x005ac460, Javascript_Object.cpp:852)
// ============================================================================

void F_JS_Object_getPrototypeOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc != 0 && (arg[0].kind & MASK_KIND_RVALUE) == VALUE_OBJECT)
    {
        Result.kind = VALUE_OBJECT;
        Result.pObj = arg[0].pObj->m_prototype;
    }
    else
    {
        JSThrowTypeError("NoMessage");
    }
}

// ============================================================================
// F_JS_Object_isExtensible (0x005ac4b0, Javascript_Object.cpp:864)
// ============================================================================

void F_JS_Object_isExtensible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc != 0 && (arg[0].kind & MASK_KIND_RVALUE) == VALUE_OBJECT)
    {
        Result.kind = VALUE_BOOL;
        Result.val  = (double)(arg[0].pObj->IsExtensible() ? 1 : 0);
    }
    else
    {
        JSThrowTypeError("NoMessage");
    }
}

// ============================================================================
// F_JS_Object_isSealed (0x005ac500, Javascript_Object.cpp:876)
// ============================================================================

void F_JS_Object_isSealed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    Result.kind = VALUE_BOOL;
    YYObjectBase* pObj = arg[0].pObj;
    YYObject_EnumerablePropertyNameIterator it(pObj);
    RValue propName;
    while (it.Next(&propName))
    {
        RValue desc;
        desc.kind = VALUE_UNDEFINED;
        JS_GetOwnProperty(pObj, &desc, propName.pRefString->m_thing);
        if ((desc.flags & ERV_Configurable) != 0)
        {
            Result.val = 0.0;
            return;
        }
    }

    Result.val = pObj->IsExtensible() ? 0.0 : 1.0;
}

// ============================================================================
// F_JS_Object_isFrozen (0x005ac630, Javascript_Object.cpp:913)
// ============================================================================

void F_JS_Object_isFrozen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    Result.kind = VALUE_BOOL;
    YYObjectBase* pObj = arg[0].pObj;
    YYObject_EnumerablePropertyNameIterator it(pObj);
    RValue propName;
    while (it.Next(&propName))
    {
        RValue desc;
        desc.kind = VALUE_UNDEFINED;
        JS_GetOwnProperty(pObj, &desc, propName.pRefString->m_thing);
        int descKind = desc.kind & MASK_KIND_RVALUE;
        if (descKind != VALUE_UNSET && !(descKind == VALUE_OBJECT && desc.pObj->m_kind == OBJECT_KIND_ACCESSOR))
        {
            if ((desc.flags & ERV_Writable) != 0)
            {
                Result.val = 0.0;
                return;
            }
        }
        if ((desc.flags & ERV_Configurable) != 0)
        {
            Result.val = 0.0;
            return;
        }
    }

    Result.val = pObj->IsExtensible() ? 0.0 : 1.0;
}

// ============================================================================
// F_JS_Object_getOwnPropertyDescriptor (0x005ac7b0, Javascript_Object.cpp:956)
// ============================================================================

void F_JS_Object_getOwnPropertyDescriptor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue propName;
    EJSRetVal rv = F_JS_ToString(propName, &arg[1]);
    if (rv == EJSRV_PROPOGATE_EXCEPTION)
    {
        return;
    }
    if (rv == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("Could not convert property name to a string");
        return;
    }

    RValue desc;
    desc.kind = VALUE_UNDEFINED;
    JS_GetOwnProperty(arg[0].pObj, &desc, propName.pRefString->m_thing);
    F_JS_FromPropertyDescriptor(&Result, &desc);
}

// ============================================================================
// F_JS_Object_freeze (0x005ac860, Javascript_Object.cpp:977)
// ============================================================================

void F_JS_Object_freeze(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    YYObjectBase* pObj = arg[0].pObj;
    YYObject_PropertyNameIterator it(pObj);
    RValue propName;
    while (it.Next(&propName))
    {
        RValue desc;
        desc.kind = VALUE_UNDEFINED;
        JS_GetOwnProperty(pObj, &desc, propName.pRefString->m_thing);
        desc.flags &= ~(ERV_Configurable | ERV_Writable);
        if (JS_DefineOwnProperty_Internal(pObj, propName.pRefString->m_thing, &desc, true) == EJSRVB_TYPE_ERROR)
        {
            JSThrowTypeError("NoMessage");
            return;
        }
    }

    pObj->m_flags &= ~EOBF_EXTENSIBLE;
    Result = arg[0];
}

// ============================================================================
// F_JS_Object_seal (0x005ac990, Javascript_Object.cpp:1011)
// ============================================================================

void F_JS_Object_seal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    YYObjectBase* pObj = arg[0].pObj;
    YYObject_PropertyNameIterator it(pObj);
    RValue propName;
    while (it.Next(&propName))
    {
        RValue desc;
        desc.kind = VALUE_UNDEFINED;
        JS_GetOwnProperty(pObj, &desc, propName.pRefString->m_thing);
        desc.flags &= ~ERV_Configurable;
        if (JS_DefineOwnProperty_Internal(pObj, propName.pRefString->m_thing, &desc, true) == EJSRVB_TYPE_ERROR)
        {
            JSThrowTypeError("NoMessage");
            return;
        }
    }

    pObj->m_flags &= ~EOBF_EXTENSIBLE;
    Result = arg[0];
}

// ============================================================================
// F_JS_Object_preventExtensions (0x005acac0, Javascript_Object.cpp:1044)
// ============================================================================

void F_JS_Object_preventExtensions(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    arg[0].pObj->m_flags &= ~EOBF_EXTENSIBLE;
    Result = arg[0];
}

// ============================================================================
// F_JS_Object_create (0x005acb10, Javascript_Object.cpp:1059)
// ============================================================================

void F_JS_Object_create(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    if (argc == 0 || ((arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT && (arg[0].kind & MASK_KIND_RVALUE) != VALUE_NULL))
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    JS_StandardBuiltInObjectConstructor(Result, selfinst, otherinst, argc, arg);
    Result.pObj->m_prototype = arg[0].pObj;
    DeterminePotentialRoot(Result.pObj, arg[0].pObj);

    if (argc >= 2)
    {
        F_JS_Object_defineProperties(Result, selfinst, otherinst, 2, arg);
    }
}

// ============================================================================
// F_JS_Object_getOwnPropertyNames (0x005acbd0, Javascript_Object.cpp:1078)
// ============================================================================

void F_JS_Object_getOwnPropertyNames(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    YYObjectBase* pObj = arg[0].pObj;
    RValue propName;

    int count = 0;
    {
        YYObject_PropertyNameIterator countIt(pObj);
        while (countIt.Next(&propName))
        {
            ++count;
        }
    }

    F_JSNewArray_NoArguments(Result, selfinst, otherinst, count, NULL);
    YYObjectBase* pInner = Result.pObj->GetYYVar(1)->pObj;

    YYObject_PropertyNameIterator it(pObj);
    PushContextStack(pInner);
    int idx = 0;
    while (it.Next(&propName))
    {
        propName.flags = ERV_Enumerable | ERV_Writable | ERV_Configurable;
        COPY_RValue(pInner->GetYYVar(idx), &propName);
        ++idx;
    }
    PopContextStack();
}

// ============================================================================
// F_JS_Object_keys (0x005ad0c0, Javascript_Object.cpp:1116)
// ============================================================================

void F_JS_Object_keys(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    if (argc == 0 || (arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    YYObjectBase* pObj = arg[0].pObj;
    RValue propName;

    int count = 0;
    {
        YYObject_EnumerablePropertyNameIterator countIt(pObj);
        while (countIt.Next(&propName))
        {
            ++count;
        }
    }

    F_JSNewArray_NoArguments(Result, selfinst, otherinst, count, NULL);
    YYObjectBase* pInner = Result.pObj->GetYYVar(1)->pObj;

    YYObject_EnumerablePropertyNameIterator it(pObj);
    PushContextStack(pInner);
    int idx = 0;
    while (it.Next(&propName))
    {
        propName.flags = ERV_Enumerable | ERV_Writable | ERV_Configurable;
        COPY_RValue(pInner->GetYYVar(idx), &propName);
        ++idx;
    }
    PopContextStack();
}

// ============================================================================
// F_JS_Object_prototype_toString (0x005ad390, Javascript_Object.cpp:1154)
// ============================================================================

void F_JS_Object_prototype_toString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;

    const char* pClass = selfinst->m_class;
    size_t bufLen = strlen(pClass) + 10;
    char* pBuf = (char*)alloca(bufLen);
    snprintf(pBuf, bufLen, "%s%s%s", "[object ", pClass, "]");
    YYCreateString(&Result, pBuf);
}

// ============================================================================
// F_JS_Object_prototype_toLocaleString (0x005ad410, Javascript_Object.cpp:1181)
// ============================================================================

void F_JS_Object_prototype_toLocaleString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;

    RValue toStringVal;
    toStringVal.kind = VALUE_UNDEFINED;
    JS_GetProperty(selfinst, &toStringVal, "toString");
    if (JS_IsCallable(toStringVal))
    {
        Call_ScriptRef(selfinst, &Result, (CScriptRef*)toStringVal.pObj, 0, NULL);
    }
    else
    {
        JSThrowTypeError("NoMessage");
    }
}

// ============================================================================
// F_JS_Object_prototype_valueOf (0x005ad510, Javascript_Object.cpp:1195)
// ============================================================================

void F_JS_Object_prototype_valueOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_OBJECT;
    Result.pObj = selfinst;
}

// ============================================================================
// F_JS_Object_prototype_hasOwnProperty (0x005ad530, Javascript_Object.cpp:1202)
// ============================================================================

void F_JS_Object_prototype_hasOwnProperty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    RValue propName;
    F_JS_ToString(propName, &arg[0]);

    RValue desc;
    desc.kind = VALUE_UNDEFINED;
    JS_GetOwnProperty(selfinst, &desc, propName.pRefString->m_thing);

    Result.kind = VALUE_BOOL;
    Result.val  = (desc.kind != VALUE_UNSET) ? 1.0 : 0.0;
}

// ============================================================================
// F_JS_Object_prototype_isPrototypeOf (0x005ad5d0, Javascript_Object.cpp:1224)
// ============================================================================

void F_JS_Object_prototype_isPrototypeOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    if (arg[0].kind == VALUE_OBJECT)
    {
        YYObjectBase* pCur = arg[0].pObj->m_prototype;
        while (pCur != NULL)
        {
            if (pCur == selfinst)
            {
                Result.kind = VALUE_BOOL;
                Result.val  = 1.0;
                return;
            }
            pCur = pCur->m_prototype;
        }
        Result.kind = VALUE_BOOL;
        Result.val  = 0.0;
    }
    else
    {
        Result.kind = VALUE_REAL;
        Result.val  = 0.0;
    }
}

// ============================================================================
// F_JS_Object_prototype_propertyIsEnumerable (0x005ad630, Javascript_Object.cpp:1257)
// ============================================================================

void F_JS_Object_prototype_propertyIsEnumerable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    RValue propName;
    F_JS_ToString(propName, &arg[0]);

    RValue desc;
    desc.kind = VALUE_UNDEFINED;
    JS_GetOwnProperty(selfinst, &desc, propName.pRefString->m_thing);

    if (desc.kind == VALUE_UNDEFINED || desc.kind == VALUE_UNSET)
    {
        Result.kind = VALUE_REAL;
        Result.val  = 0.0;
    }
    else
    {
        Result.kind = VALUE_REAL;
        Result.val  = (desc.flags & ERV_Enumerable) ? 1.0 : 0.0;
    }
}

// ============================================================================
// JS_ObjectSetup (0x0059c8f0, Javascript_Object.cpp:1281)
// ============================================================================

void JS_ObjectSetup()
{
    RValue protoVal;
    YYSetInstance(&protoVal);
    YYObjectBase* pProto = protoVal.pObj;

    CScriptRef* pObjFunc = JS_SetupFunction(F_JSObjectCall, 0, false);
    s_JSObject.pObj = pObjFunc;
    s_JSObject.kind = VALUE_OBJECT;

    pProto->m_prototype = NULL;
    pProto->m_class = "[[Object]]";
    pProto->m_flags |= EOBF_EXTENSIBLE;

    pProto->Add("constructor",          pObjFunc,                                                        ERV_Writable | ERV_Configurable);
    pProto->Add("toString",             JS_SetupFunction(F_JS_Object_prototype_toString,             0), ERV_Writable | ERV_Configurable);
    pProto->Add("toLocaleString",       JS_SetupFunction(F_JS_Object_prototype_toLocaleString,       0), ERV_Writable | ERV_Configurable);
    pProto->Add("valueOf",              JS_SetupFunction(F_JS_Object_prototype_valueOf,              0), ERV_Writable | ERV_Configurable);
    pProto->Add("hasOwnProperty",       JS_SetupFunction(F_JS_Object_prototype_hasOwnProperty,       0), ERV_Writable | ERV_Configurable);
    pProto->Add("isPrototypeOf",        JS_SetupFunction(F_JS_Object_prototype_isPrototypeOf,        0), ERV_Writable | ERV_Configurable);
    pProto->Add("propertyIsEnumerable", JS_SetupFunction(F_JS_Object_prototype_propertyIsEnumerable, 0), ERV_Writable | ERV_Configurable);

    pProto->m_getOwnProperty    = JS_DefaultGetOwnProperty;
    pProto->m_deleteProperty    = JS_DeleteProperty;
    pProto->m_defineOwnProperty = JS_DefineOwnProperty_Internal;

    g_YYJSStandardBuiltInObjectPrototype = pProto;
    JS_Standard_Builtin_Function_Prototype->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(JS_Standard_Builtin_Function_Prototype, g_YYJSStandardBuiltInObjectPrototype);

    pObjFunc->Add("length",                   1,                                                      ERV_None);
    pObjFunc->Add("getPrototypeOf",           JS_SetupFunction(F_JS_Object_getPrototypeOf,           1), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("getOwnPropertyDescriptor", JS_SetupFunction(F_JS_Object_getOwnPropertyDescriptor, 2), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("getOwnPropertyNames",      JS_SetupFunction(F_JS_Object_getOwnPropertyNames,      1), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("create",                   JS_SetupFunction(F_JS_Object_create,                   2), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("defineProperty",           JS_SetupFunction(F_JS_Object_defineProperty,           3), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("defineProperties",         JS_SetupFunction(F_JS_Object_defineProperties,         2), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("seal",                     JS_SetupFunction(F_JS_Object_seal,                     1), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("freeze",                   JS_SetupFunction(F_JS_Object_freeze,                   1), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("preventExtensions",        JS_SetupFunction(F_JS_Object_preventExtensions,        1), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("isSealed",                 JS_SetupFunction(F_JS_Object_isSealed,                 1), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("isFrozen",                 JS_SetupFunction(F_JS_Object_isFrozen,                 1), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("isExtensible",             JS_SetupFunction(F_JS_Object_isExtensible,             1), ERV_Writable | ERV_Configurable);
    pObjFunc->Add("keys",                     JS_SetupFunction(F_JS_Object_keys,                     1), ERV_Writable | ERV_Configurable);

    pObjFunc->m_construct = F_JSObjectConstructor_Internal;

    RValue* pProtoSlot = pObjFunc->GetYYVar(0);
    pProtoSlot->pObj = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pObjFunc, g_YYJSStandardBuiltInObjectPrototype);
    pProtoSlot->kind  = VALUE_OBJECT;
    pProtoSlot->flags = ERV_Writable | ERV_Configurable;

    g_pGlobal->Add("Object", s_JSObject, ERV_None);
}
