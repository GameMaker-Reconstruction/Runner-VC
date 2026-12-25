// ============================================================================
// Files/Javascript/Javascript_Arguments.cpp
// ECMAScript 5.1 Arguments object (Section 10.6): creation, indexed/named
// property retrieval, and indexed/named property assignment.
// ============================================================================

#include <stdlib.h>
#include "Files/Javascript/Javascript.h"
#include "Files/Code/Code_Variable.h"

// ----------------------------------------------------------------------------
// CreateArgumentsObject (Files/Javascript/Javascript_Arguments.cpp:6)
// Constructs an ECMAScript Arguments object backing a function invocation.
// ----------------------------------------------------------------------------
void CreateArgumentsObject(RValue& result, YYObjectBase* func, int argc, RValue* args, bool strict)
{
    JS_StandardBuiltInObjectConstructor(result, NULL, NULL, 0, NULL);

    YYObjectBase* pObj = result.pObj;
    PushContextStack(pObj);

    pObj->m_flags          |= EOBF_EXTENSIBLE;
    pObj->m_getOwnProperty  = JS_Argument_Get;
    pObj->m_class           = "Arguments";
    pObj->Add("length", argc, JS_BUILTIN_PROPERTY_DEFAULT);

    RValue funcLen;
    funcLen.kind = VALUE_UNDEFINED;
    funcLen.val  = 0.0;
    JS_GetProperty(func, &funcLen, "length");

    int allocCount = argc;
    if (funcLen.val > (double)argc)
    {
        allocCount = (int)funcLen.val;
    }

    YYObjectBase* pInner = YYObjectBase::Alloc((uint32)allocCount, VALUE_UNDEFINED, false);
    RValue* pSlot1       = pObj->GetYYVar(1);
    pSlot1->pObj         = pInner;
    pSlot1->kind         = VALUE_OBJECT;
    DeterminePotentialRoot(pObj, pInner);

    for (int i = argc - 1; i >= 0; --i)
    {
        RValue* pDst = pInner->GetYYVar(i);
        PushContextStack(pInner);
        COPY_RValue(pDst, &args[i]);
        PopContextStack();
        pDst->flags = ERV_Enumerable | ERV_Configurable | ERV_Writable;
    }

    if (!strict)
    {
        RValue calleeDesc;
        calleeDesc.kind  = VALUE_OBJECT;
        calleeDesc.pObj  = func;
        calleeDesc.flags = JS_BUILTIN_PROPERTY_DEFAULT;
        JS_DefineOwnProperty(pObj, "callee", &calleeDesc, false);
    }

    PopContextStack();
}

// ----------------------------------------------------------------------------
// JS_Argument_Get (Files/Javascript/Javascript_Arguments.cpp:66)
// [[GetOwnProperty]] hook for Arguments objects: numeric indices read from the
// backing slot-1 array; all other names delegate to default property lookup.
// ----------------------------------------------------------------------------
void JS_Argument_Get(YYObjectBase* obj, RValue* result, const char* p)
{
    PushContextStack(obj);

    bool isNumeric = true;
    for (const char* s = p; *s != '\0'; ++s)
    {
        if (*s < '0' || *s > '9')
        {
            isNumeric = false;
            break;
        }
    }

    if (isNumeric)
    {
        int idx = (int)strtol(p, NULL, 10);
        YYObjectBase* pInner = obj->GetYYVar(1)->pObj;
        bool outOfRange = (idx >= 0) && ((uint32)idx >= pInner->m_nvars);
        if (!outOfRange)
        {
            RValue* pElem = pInner->GetYYVar(idx);
            COPY_RValue(result, pElem);
            PopContextStack();
            return;
        }
    }

    JS_DefaultGetOwnProperty(obj, result, p);
    PopContextStack();
}

// ----------------------------------------------------------------------------
// JS_Argument_Put (Files/Javascript/Javascript_Arguments.cpp:97)
// Stores an indexed argument into the backing slot-1 array or delegates named
// properties to JS_DefineOwnProperty.
// ----------------------------------------------------------------------------
void JS_Argument_Put(YYObjectBase* obj, RValue* pValue, const char* p)
{
    PushContextStack(obj);

    bool isNumeric = true;
    for (const char* s = p; *s != '\0'; ++s)
    {
        if (*s < '0' || *s > '9')
        {
            isNumeric = false;
            break;
        }
    }

    if (isNumeric)
    {
        int idx = (int)strtol(p, NULL, 10);
        if (obj->yyvars == NULL)
        {
            obj->InternalGetYYVar(1);
        }
        PushContextStack(obj);
        YYObjectBase* pInner = obj->GetYYVar(1)->pObj;
        RValue* pDst         = pInner->GetYYVar(idx);
        COPY_RValue(pDst, pValue);
        PopContextStack();
    }
    else
    {
        JS_DefineOwnProperty(obj, p, pValue, false);
    }

    PopContextStack();
}
