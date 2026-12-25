// ============================================================================
// Files/Javascript/Javascript_Error.cpp
// ECMAScript 5.1 Error and NativeError built-in objects (Section 15.11):
// Error, EvalError, RangeError, ReferenceError, SyntaxError, TypeError,
// URIError constructors, Error.prototype.toString, and runtime setup.
// ============================================================================

#include <string.h>
#include "Files/Javascript/Javascript.h"
#include "Files/LLVM/Ref.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/VM.h"

YYObjectBase* JS_Standard_Builtin_Error_Prototype          = NULL;
YYObjectBase* JS_Standard_Builtin_EvalError_Prototype      = NULL;
YYObjectBase* JS_Standard_Builtin_RangeError_Prototype     = NULL;
YYObjectBase* JS_Standard_Builtin_ReferenceError_Prototype = NULL;
YYObjectBase* JS_Standard_Builtin_SyntaxError_Prototype    = NULL;
YYObjectBase* JS_Standard_Builtin_TypeError_Prototype      = NULL;
YYObjectBase* JS_Standard_Builtin_URIError_Prototype       = NULL;

// ----------------------------------------------------------------------------
// NativeErrorCall (Files/Javascript/Javascript_Error.cpp:13)
// Shared constructor/call body for Error and all NativeError subtypes.
// ----------------------------------------------------------------------------
void NativeErrorCall(
    const char*   _pName,
    YYObjectBase* pPrototype,
    RValue&       Result,
    CInstance*    selfinst,
    CInstance*    otherinst,
    int           argc,
    RValue*       arg)
{
    const char* pMsg = "";
    if (argc > 0)
    {
        pMsg = YYGetString(arg, 0);
    }

    JS_StandardBuiltInObjectConstructor(Result, selfinst, otherinst, argc, arg);

    YYObjectBase* pObj = Result.pObj;
    pObj->m_prototype = pPrototype;
    DeterminePotentialRoot(pObj, pPrototype);
    pObj->m_class  = "Error";
    pObj->m_flags |= EOBF_EXTENSIBLE;

    pObj->Add("message",   pMsg,           ERV_None);
    pObj->Add("name",      _pName,         ERV_None);
    pObj->Add("callstack", vmGetCallStack(), ERV_None);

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
// F_JSErrorCall (Files/Javascript/Javascript_Error.cpp:40)
// ----------------------------------------------------------------------------
void F_JSErrorCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    NativeErrorCall("Error", JS_Standard_Builtin_Error_Prototype, Result, selfinst, otherinst, argc, arg);
}

// ----------------------------------------------------------------------------
// F_JSEvalErrorCall (Files/Javascript/Javascript_Error.cpp:45)
// ----------------------------------------------------------------------------
void F_JSEvalErrorCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    NativeErrorCall("EvalError", JS_Standard_Builtin_EvalError_Prototype, Result, selfinst, otherinst, argc, arg);
}

// ----------------------------------------------------------------------------
// F_JSRangeErrorCall (Files/Javascript/Javascript_Error.cpp:50)
// ----------------------------------------------------------------------------
void F_JSRangeErrorCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    NativeErrorCall("RangeError", JS_Standard_Builtin_RangeError_Prototype, Result, selfinst, otherinst, argc, arg);
}

// ----------------------------------------------------------------------------
// F_JSReferenceErrorCall (Files/Javascript/Javascript_Error.cpp:55)
// ----------------------------------------------------------------------------
void F_JSReferenceErrorCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    NativeErrorCall("ReferenceError", JS_Standard_Builtin_ReferenceError_Prototype, Result, selfinst, otherinst, argc, arg);
}

// ----------------------------------------------------------------------------
// F_JSSyntaxErrorCall (Files/Javascript/Javascript_Error.cpp:60)
// ----------------------------------------------------------------------------
void F_JSSyntaxErrorCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    NativeErrorCall("SyntaxError", JS_Standard_Builtin_SyntaxError_Prototype, Result, selfinst, otherinst, argc, arg);
}

// ----------------------------------------------------------------------------
// F_JSTypeErrorCall (Files/Javascript/Javascript_Error.cpp:65)
// ----------------------------------------------------------------------------
void F_JSTypeErrorCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    NativeErrorCall("TypeError", JS_Standard_Builtin_TypeError_Prototype, Result, selfinst, otherinst, argc, arg);
}

// ----------------------------------------------------------------------------
// F_JSURIErrorCall (Files/Javascript/Javascript_Error.cpp:70)
// ----------------------------------------------------------------------------
void F_JSURIErrorCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    NativeErrorCall("URIError", JS_Standard_Builtin_URIError_Prototype, Result, selfinst, otherinst, argc, arg);
}

// ----------------------------------------------------------------------------
// JS_Error_prototype_toString (Files/Javascript/Javascript_Error.cpp:75)
// ----------------------------------------------------------------------------
void JS_Error_prototype_toString(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    if (strcmp(_self->m_class, "Error") != 0)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue nameProp;
    nameProp.kind = VALUE_UNDEFINED;
    RValue nameStr;
    nameStr.kind = VALUE_UNDEFINED;
    F_JS_Object_Get(_self, &nameProp, "name");
    F_JS_ToString(nameStr, &nameProp);
    const char* pName = YYGetString(&nameStr, 0);

    RValue msgProp;
    msgProp.kind = VALUE_UNDEFINED;
    RValue msgStr;
    msgStr.kind = VALUE_UNDEFINED;
    F_JS_Object_Get(_self, &msgProp, "message");
    F_JS_ToString(msgStr, &msgProp);
    const char* pMsg = YYGetString(&msgStr, 0);

    YYStrBuilder sb;
    if (pName != NULL && pName[0] != '\0')
    {
        if (pMsg != NULL && pMsg[0] != '\0')
        {
            sb << pName << ": " << pMsg;
        }
        else
        {
            sb << pName;
        }
    }
    else
    {
        if (pMsg != NULL)
        {
            sb << pMsg;
        }
    }

    YYSetString(&result, sb.answer());
}

// ----------------------------------------------------------------------------
// JS_CreateNativeErrorSetup (Files/Javascript/Javascript_Error.cpp:113)
// Builds a NativeError prototype + constructor pair linked to `_proto`.
// ----------------------------------------------------------------------------
YYObjectBase* JS_CreateNativeErrorSetup(
    const char*    pName,
    TObjectCall    _constructor,
    YYObjectBase** ppPrototype,
    YYObjectBase*  _proto)
{
    RValue protoRV;
    JS_StandardBuiltInObjectConstructor(protoRV, NULL, NULL, 0, NULL);

    YYObjectBase* pProto = protoRV.pObj;
    if (ppPrototype != NULL)
    {
        *ppPrototype = pProto;
    }

    pProto->m_class     = "[[Error]]";
    pProto->m_prototype = _proto;
    DeterminePotentialRoot(pProto, _proto);
    pProto->m_flags    |= EOBF_EXTENSIBLE;

    pProto->Add("name",     pName, JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("message",  "",    JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toString", JS_SetupFunction(JS_Error_prototype_toString, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);

    CScriptRef* pCtor = JS_SetupFunction(_constructor, 0, false);
    pCtor->m_construct = _constructor;
    pProto->Add("constructor", pCtor, ERV_None);

    RValue* pSlot0 = pCtor->GetYYVar(0);
    pSlot0->pObj   = pProto;
    DeterminePotentialRoot(pCtor, pProto);
    pCtor->GetYYVar(0)->kind  = VALUE_OBJECT;
    pCtor->GetYYVar(0)->flags = JS_BUILTIN_PROPERTY_DEFAULT;

    return pCtor;
}

// ----------------------------------------------------------------------------
// JS_ErrorObjectSetup (Files/Javascript/Javascript_Error.cpp:145)
// Registers Error and all 6 NativeError constructors on global object.
// ----------------------------------------------------------------------------
void JS_ErrorObjectSetup()
{
    YYObjectBase* pError = JS_CreateNativeErrorSetup(
        "Error",
        F_JSErrorCall,
        &JS_Standard_Builtin_Error_Prototype,
        g_YYJSStandardBuiltInObjectPrototype);
    YYObjectBase* pEvalError = JS_CreateNativeErrorSetup(
        "EvalError",
        F_JSEvalErrorCall,
        &JS_Standard_Builtin_EvalError_Prototype,
        JS_Standard_Builtin_Error_Prototype);
    YYObjectBase* pRangeError = JS_CreateNativeErrorSetup(
        "RangeError",
        F_JSRangeErrorCall,
        &JS_Standard_Builtin_RangeError_Prototype,
        JS_Standard_Builtin_Error_Prototype);
    YYObjectBase* pReferenceError = JS_CreateNativeErrorSetup(
        "ReferenceError",
        F_JSReferenceErrorCall,
        &JS_Standard_Builtin_ReferenceError_Prototype,
        JS_Standard_Builtin_Error_Prototype);
    YYObjectBase* pSyntaxError = JS_CreateNativeErrorSetup(
        "SyntaxError",
        F_JSSyntaxErrorCall,
        &JS_Standard_Builtin_SyntaxError_Prototype,
        JS_Standard_Builtin_Error_Prototype);
    YYObjectBase* pTypeError = JS_CreateNativeErrorSetup(
        "TypeError",
        F_JSTypeErrorCall,
        &JS_Standard_Builtin_TypeError_Prototype,
        JS_Standard_Builtin_Error_Prototype);
    YYObjectBase* pURIError = JS_CreateNativeErrorSetup(
        "URIError",
        F_JSURIErrorCall,
        &JS_Standard_Builtin_URIError_Prototype,
        JS_Standard_Builtin_Error_Prototype);

    g_pGlobal->Add("Error",          pError,          ERV_None);
    g_pGlobal->Add("EvalError",      pEvalError,      ERV_None);
    g_pGlobal->Add("RangeError",     pRangeError,     ERV_None);
    g_pGlobal->Add("ReferenceError", pReferenceError, ERV_None);
    g_pGlobal->Add("SyntaxError",    pSyntaxError,    ERV_None);
    g_pGlobal->Add("TypeError",      pTypeError,      ERV_None);
    g_pGlobal->Add("URIError",       pURIError,       ERV_None);
}
