// ============================================================================
// Files/Javascript/Javascript_Boolean.cpp
// ECMAScript 5.1 Boolean built-in object (Section 15.6): constructor,
// conversion call, Boolean.prototype.toString / valueOf, and setup.
// ============================================================================

#include <string.h>
#include "Files/Javascript/Javascript.h"
#include "Files/LLVM/Ref.h"
#include "Files/Code/Code_Main.h"

YYObjectBase* JS_Standard_Builtin_Boolean_Prototype = NULL;

// ----------------------------------------------------------------------------
// F_JSBooleanCall (Files/Javascript/Javascript_Boolean.cpp:7)
// Boolean(value) called as a function: returns primitive boolean.
// ----------------------------------------------------------------------------
void F_JSBooleanCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc <= 0)
    {
        Result.kind = VALUE_BOOL;
        Result.val  = 0.0;
    }
    else
    {
        bool bVal   = JS_ToBoolean(arg[0]);
        Result.kind = VALUE_BOOL;
        Result.val  = bVal ? 1.0 : 0.0;
    }
}

// ----------------------------------------------------------------------------
// F_JSBooleanConstruct (Files/Javascript/Javascript_Boolean.cpp:23)
// new Boolean(value): creates a Boolean wrapper object.
// ----------------------------------------------------------------------------
void F_JSBooleanConstruct(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    bool bVal = false;
    if (argc > 0)
    {
        bVal = JS_ToBoolean(arg[0]);
    }

    JS_StandardBuiltInObjectConstructor(Result, selfinst, otherinst, argc, arg);

    YYObjectBase* pObj = Result.pObj;
    pObj->m_prototype = JS_Standard_Builtin_Boolean_Prototype;
    DeterminePotentialRoot(pObj, JS_Standard_Builtin_Boolean_Prototype);
    pObj->m_class  = "Boolean";
    pObj->m_flags |= EOBF_EXTENSIBLE;
    pObj->Add("[[PrimitiveValue]]", bVal, ERV_None);

    YYObjectBase* pProtoObj = YYObjectBase::Alloc(g_nInstanceVariables, VALUE_UNSET, false);
    pProtoObj->Add("constructor", Result.pObj, JS_BUILTIN_PROPERTY_DEFAULT);
    pProtoObj->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pProtoObj, g_YYJSStandardBuiltInObjectPrototype);

    RValue* pSlot0 = pObj->GetYYVar(0);
    pSlot0->pObj   = pProtoObj;
    DeterminePotentialRoot(pObj, pProtoObj);
    pObj->GetYYVar(0)->kind  = VALUE_OBJECT;
    pObj->GetYYVar(0)->flags = JS_BUILTIN_PROPERTY_DEFAULT;
}

// ----------------------------------------------------------------------------
// JS_Boolean_prototype_toString (Files/Javascript/Javascript_Boolean.cpp:51)
// ----------------------------------------------------------------------------
void JS_Boolean_prototype_toString(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    if (strcmp(_self->m_class, "Boolean") != 0)
    {
        JSThrowTypeError("Boolean.toString : object is not a Boolean");
        return;
    }

    RValue* pPrim = _self->FindValue("[[PrimitiveValue]]");
    const char* pStr = "unknown-bool";
    if (pPrim != NULL)
    {
        pStr = (pPrim->val == 0.0) ? "false" : "true";
    }
    YYSetString(&result, pStr);
}

// ----------------------------------------------------------------------------
// JS_Boolean_prototype_valueOf (Files/Javascript/Javascript_Boolean.cpp:70)
// ----------------------------------------------------------------------------
void JS_Boolean_prototype_valueOf(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    if (strcmp(_self->m_class, "Boolean") != 0)
    {
        JSThrowTypeError("Boolean.valueOf : object is not a Boolean");
        return;
    }

    RValue* pPrim = _self->FindValue("[[PrimitiveValue]]");
    if (pPrim != NULL)
    {
        result.kind = VALUE_BOOL;
        result.val  = (pPrim->v64 != 0) ? 1.0 : 0.0;
    }
}

// ----------------------------------------------------------------------------
// JS_BooleanObjectSetup (Files/Javascript/Javascript_Boolean.cpp:89)
// Initializes Boolean.prototype and global Boolean constructor.
// ----------------------------------------------------------------------------
void JS_BooleanObjectSetup()
{
    RValue protoRV;
    JS_StandardBuiltInObjectConstructor(protoRV, NULL, NULL, 0, NULL);

    YYObjectBase* pProto = protoRV.pObj;
    JS_Standard_Builtin_Boolean_Prototype = pProto;
    pProto->m_class     = "Boolean";
    pProto->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pProto, g_YYJSStandardBuiltInObjectPrototype);
    pProto->m_flags    |= EOBF_EXTENSIBLE;
    pProto->Add("[[PrimitiveValue]]", false, ERV_None);

    pProto->Add("toString", JS_SetupFunction(JS_Boolean_prototype_toString, 0, false), ERV_None);
    pProto->Add("valueOf",  JS_SetupFunction(JS_Boolean_prototype_valueOf,  0, false), ERV_None);

    CScriptRef* pCtor = JS_SetupFunction(F_JSBooleanCall, 0, false);
    pCtor->m_construct = F_JSBooleanConstruct;
    pProto->Add("constructor", pCtor, ERV_None);

    RValue* pSlot0 = pCtor->GetYYVar(0);
    pSlot0->pObj   = JS_Standard_Builtin_Boolean_Prototype;
    DeterminePotentialRoot(pCtor, JS_Standard_Builtin_Boolean_Prototype);
    pCtor->GetYYVar(0)->kind  = VALUE_OBJECT;
    pCtor->GetYYVar(0)->flags = JS_BUILTIN_PROPERTY_DEFAULT;

    g_pGlobal->Add("Boolean", pCtor, ERV_None);
}
