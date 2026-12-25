// ============================================================================
// Files/Javascript/Javascript_Function.cpp
// ECMAScript 5.1 Function built-in object (Section 15.3): Function.prototype
// methods (toString, apply, call, bind), function wrapper setup, and debug
// object-to-string formatter.
// ============================================================================

#include <stdio.h>
#include <string.h>
#include "Files/Javascript/Javascript.h"
#include "Files/LLVM/Ref.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Variable.h"
#include "Files/Script/Script_Class.h"
#include "Files/Runner/Runner_Form.h"

YYObjectBase* JS_Standard_Builtin_Function_Prototype = NULL;

// Internal helper struct preserved from DWARF (Javascript_Function.cpp:235, sizeof == 4)
struct StringBuilder
{
    /* +0x0000 */ char* m_pBase;
};

YY_LAYOUT_ASSERT(sizeof(StringBuilder) == 4, "StringBuilder size mismatch");

// ----------------------------------------------------------------------------
// ObjectBaseToString (Files/Javascript/Javascript_Function.cpp:4)
// Formats all own properties (including internals) of a YYObjectBase into a
// newline-delimited "key = value\n" string allocated via YYStrDup.
// ----------------------------------------------------------------------------
const char* ObjectBaseToString(YYObjectBase* pBase)
{
    YYObject_PropertyNameIterator it(pBase, ERV_None);
    it.m_includeInternals = true;

    YYStrBuilder sb;
    RValue keyRV;
    memset(&keyRV, 0, 12);
    keyRV.kind = VALUE_UNSET;

    while (it.Next(&keyRV))
    {
        RValue valRV;
        memset(&valRV, 0, 12);
        valRV.kind = VALUE_UNDEFINED;

        const char* pKey = keyRV.pRefString->m_thing;
        JS_GetOwnProperty(pBase, &valRV, pKey);

        pKey = keyRV.pRefString->m_thing;
        sb << pKey << " = " << *(const YYRValue*)&valRV << "\n";
    }

    return YYStrDup(sb.answer());
}

// ----------------------------------------------------------------------------
// JS_Function_prototype_toString (Files/Javascript/Javascript_Function.cpp:24)
// ----------------------------------------------------------------------------
void JS_Function_prototype_toString(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    if (strcmp(_self->m_class, "Function") != 0)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    CScriptRef* pRef = (CScriptRef*)_self;
    char buf[1024];
    if (pRef->m_callScript != NULL)
    {
        snprintf(buf, sizeof(buf), "function %s() {}", pRef->m_callScript->s_name);
    }
    else
    {
        snprintf(buf, sizeof(buf), "function %p() {}", (void*)pRef->m_callCpp);
    }

    YYCreateString(&result, YYStrDup(buf));
}

// ----------------------------------------------------------------------------
// JS_Function_prototype_apply (Files/Javascript/Javascript_Function.cpp:54)
// ----------------------------------------------------------------------------
void JS_Function_prototype_apply(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;

    CScriptRef* pFunc = (CScriptRef*)_self;
    if (pFunc->m_kind != OBJECT_KIND_SCRIPTREF)
    {
        JSThrowTypeError("Using Function.prototype.apply on a non-callable object");
        return;
    }

    YYObjectBase* pThis = NULL;
    int thisKind = arg[0].kind & MASK_KIND_RVALUE;
    if (thisKind == VALUE_OBJECT)
    {
        pThis = arg[0].pObj;
    }
    else
    {
        pThis = g_pScopeHead;
        if (F_JS_IsPrimitive(arg[0]))
        {
            RValue tmpObj;
            if (F_JS_ToObject(tmpObj, &arg[0]) == EJSRV_OKAY)
            {
                pThis = tmpObj.pObj;
            }
            else
            {
                pThis = g_pScopeHead;
            }
        }
    }

    int argArrKind = arg[1].kind & MASK_KIND_RVALUE;
    switch (argArrKind)
    {
    case VALUE_UNDEFINED:
    case VALUE_NULL:
        Call_ScriptRef(pThis, &result, pFunc, 0, NULL);
        break;

    case VALUE_OBJECT:
    {
        RValue lenVal;
        memset(&lenVal, 0, 12);
        lenVal.kind = VALUE_UNSET;
        F_JS_Object_Get(arg[1].pObj, &lenVal, "length");

        int numArgs = (int)lenVal.val;
        RValue* pArgList = (RValue*)MemoryManager::Alloc(
            (size_t)(int)(lenVal.val * (double)sizeof(RValue)),
            __FILE__,
            __LINE__,
            true);

        for (int i = 0; (double)i < lenVal.val; ++i)
        {
            char keyBuf[16];
            keyBuf[0] = '\0';
            sprintf(keyBuf, "%d", i);
            F_JS_Object_Get(arg[1].pObj, &pArgList[i], keyBuf);
        }

        Call_ScriptRef(pThis, &result, pFunc, numArgs, pArgList);
        MemoryManager::Free(pArgList);
        break;
    }

    default:
        JSThrowTypeError("Second argument to Function.prototype.apply is not an object");
        break;
    }
}

// ----------------------------------------------------------------------------
// JS_Function_prototype_call (Files/Javascript/Javascript_Function.cpp:113)
// ----------------------------------------------------------------------------
void JS_Function_prototype_call(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    CScriptRef* pFunc = (CScriptRef*)_self;
    if (pFunc->m_kind != OBJECT_KIND_SCRIPTREF)
    {
        JSThrowTypeError("Using Function.prototype.call on a non-callable object");
        return;
    }

    YYObjectBase* pThis = NULL;
    int thisKind = arg[0].kind & MASK_KIND_RVALUE;
    if (thisKind == VALUE_OBJECT)
    {
        pThis = arg[0].pObj;
    }
    else
    {
        pThis = g_pScopeHead;
        if (F_JS_IsPrimitive(arg[0]))
        {
            RValue tmpObj;
            if (F_JS_ToObject(tmpObj, &arg[0]) == EJSRV_OKAY)
            {
                pThis = tmpObj.pObj;
            }
            else
            {
                pThis = g_pScopeHead;
            }
        }
    }

    Call_ScriptRef(pThis, &result, pFunc, argc - 1, arg + 1);
}

// ----------------------------------------------------------------------------
// F_JSThrowTypeError (Files/Javascript/Javascript_Function.cpp:143)
// ThrowTypeError intrinsic accessor used for strict/bound caller & arguments.
// ----------------------------------------------------------------------------
void F_JSThrowTypeError(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    JSThrowTypeError("NoMessage");
}

// ----------------------------------------------------------------------------
// JS_Function_prototype_bind (Files/Javascript/Javascript_Function.cpp:150)
// ----------------------------------------------------------------------------
void JS_Function_prototype_bind(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    if (_self->m_kind != OBJECT_KIND_SCRIPTREF)
    {
        JSThrowTypeError("Using Function.prototype.bind on a non-callable object");
        return;
    }

    RValue boundRV;
    YYSetScriptRef(&boundRV);
    CScriptRef* pBound = (CScriptRef*)boundRV.pObj;
    pBound->AssignVars(_self);

    YYObjectBase* pCallerProp = JS_SetupProperty(F_JSThrowTypeError, F_JSThrowTypeError);
    pBound->Add("caller", pCallerProp, ERV_None);

    int argSlot = Code_Variable_Find_Slot_From_Name(pBound, "arguments");
    RValue* pArgSlotVar = pBound->GetYYVar(argSlot);
    pArgSlotVar->pObj   = JS_SetupProperty(F_JSThrowTypeError, F_JSThrowTypeError);
    pArgSlotVar->kind   = VALUE_OBJECT;
    pArgSlotVar->flags  = ERV_None;

    YYObjectBase* pArgsProp = JS_SetupProperty(F_JSThrowTypeError, F_JSThrowTypeError);
    pBound->Add("arguments", pArgsProp, ERV_None);

    int lenSlot = Code_Variable_Find_Slot_From_Name(pBound, "length");
    RValue* pLenVar = NULL;
    if (lenSlot < 0)
    {
        pLenVar = pBound->FindValue("length");
    }
    else
    {
        pLenVar = pBound->GetYYVar(lenSlot);
    }

    if (pLenVar != NULL)
    {
        int32 origLen = INT32_RValue(pLenVar);
        pLenVar->kind = VALUE_REAL;
        int newLen = origLen - (argc - 1);
        pLenVar->val = (newLen >= 0) ? (double)newLen : 0.0;
    }

    YYObjectBase* pBoundThis = NULL;
    int thisKind = arg[0].kind & MASK_KIND_RVALUE;
    if (thisKind == VALUE_OBJECT)
    {
        pBoundThis = arg[0].pObj;
    }
    else
    {
        pBoundThis = g_pScopeHead;
        if (F_JS_IsPrimitive(arg[0]))
        {
            RValue tmpObj;
            if (F_JS_ToObject(tmpObj, &arg[0]) == EJSRV_OKAY)
            {
                pBoundThis = tmpObj.pObj;
            }
            else
            {
                pBoundThis = g_pScopeHead;
            }
        }
    }

    pBound->m_boundThis.pObj = pBoundThis;
    pBound->m_boundThis.kind = VALUE_OBJECT;

    RValue boundArgs;
    boundArgs.kind = VALUE_UNDEFINED;
    F_JSArrayCall(boundArgs, _self, other, argc - 1, arg + 1);
    pBound->Add("[[BoundArgs]]", boundArgs, ERV_None);

    result.kind = VALUE_OBJECT;
    result.pObj = pBound;
}

// ----------------------------------------------------------------------------
// F_JS_Function_constructor (Files/Javascript/Javascript_Function.cpp:270)
// ----------------------------------------------------------------------------
void F_JS_Function_constructor(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    (void)result;
    (void)self;
    (void)other;
    (void)argc;
    (void)arg;
}

// ----------------------------------------------------------------------------
// JS_Function_prototype_Call (Files/Javascript/Javascript_Function.cpp:275)
// Function.prototype itself is callable and returns undefined.
// ----------------------------------------------------------------------------
void JS_Function_prototype_Call(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    (void)self;
    (void)other;
    (void)argc;
    (void)arg;

    result.kind = VALUE_UNDEFINED;
}

// ----------------------------------------------------------------------------
// JS_SetupFunction (Files/Javascript/Javascript_Function.cpp:280)
// Creates a built-in Function CScriptRef wrapping a C++ routine.
// ----------------------------------------------------------------------------
CScriptRef* JS_SetupFunction(TObjectCall cppCall, int length, bool has_construct)
{
    RValue funcRV;
    JS_StandardScriptRefConstructor(funcRV, NULL, NULL, 0, NULL);

    CScriptRef* pFunc = (CScriptRef*)funcRV.pObj;
    pFunc->m_callCpp     = cppCall;
    pFunc->m_hasInstance = HasInstance;
    if (has_construct)
    {
        pFunc->m_construct = JS_StandardBuiltInObjectConstructor;
    }
    pFunc->Add("length", length, JS_BUILTIN_LENGTH_PROPERTY_DEFAULT);
    return pFunc;
}

// ----------------------------------------------------------------------------
// JS_FunctionSetup (Files/Javascript/Javascript_Function.cpp:299)
// Initializes Function.prototype and global Function constructor.
// ----------------------------------------------------------------------------
void JS_FunctionSetup()
{
    RValue protoRV;
    memset(&protoRV, 0, sizeof(protoRV));
    JS_StandardScriptRefConstructor(protoRV, NULL, NULL, 0, NULL);

    CScriptRef* pProto = (CScriptRef*)protoRV.pObj;
    JS_Standard_Builtin_Function_Prototype = pProto;
    pProto->m_class  = "[[Function]]";
    pProto->m_flags |= EOBF_EXTENSIBLE;

    pProto->Add("toString", JS_SetupFunction(JS_Function_prototype_toString, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("apply",    JS_SetupFunction(JS_Function_prototype_apply,    1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("call",     JS_SetupFunction(JS_Function_prototype_call,     1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("bind",     JS_SetupFunction(JS_Function_prototype_bind,     1, false), JS_BUILTIN_PROPERTY_DEFAULT);

    pProto->m_callCpp = JS_Function_prototype_Call;
    pProto->Add("length", 0, JS_BUILTIN_LENGTH_PROPERTY_DEFAULT);

    CScriptRef* pCtor = JS_SetupFunction(F_JS_Function_constructor, 0, false);
    pCtor->m_construct = F_JS_Function_constructor;
    pProto->Add("constructor", pCtor, ERV_None);

    RValue* pSlot0 = pCtor->GetYYVar(0);
    pSlot0->pObj   = JS_Standard_Builtin_Function_Prototype;
    DeterminePotentialRoot(pCtor, JS_Standard_Builtin_Function_Prototype);
    pCtor->GetYYVar(0)->kind  = VALUE_OBJECT;
    pCtor->GetYYVar(0)->flags = JS_BUILTIN_PROPERTY_DEFAULT;

    g_pGlobal->Add("Function", pCtor, ERV_None);
}
