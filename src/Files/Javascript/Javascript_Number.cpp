// ============================================================================
// Files/Javascript/Javascript_Number.cpp
// ECMAScript 5.1 Number built-in object (Section 15.7): Number call and
// constructor, Number.prototype formatting methods (toString, toLocaleString,
// valueOf, toFixed, toExponential, toPrecision), numeric constants, and setup.
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "Files/Javascript/Javascript.h"
#include "Files/Code/Code_Main.h"

YYObjectBase* JS_Standard_Builtin_Number_Prototype = NULL;

static const int  MAX_CONV_STR_LEN = 1280;
static const char lookupStr[36] = {
    '0','1','2','3','4','5','6','7','8','9',
    'a','b','c','d','e','f','g','h','i','j',
    'k','l','m','n','o','p','q','r','s','t',
    'u','v','w','x','y','z'
};

// ----------------------------------------------------------------------------
// JS_Number_Call (Files/Javascript/Javascript_Number.cpp:4)
// Number(value) called as a function: converts argument to primitive number.
// ----------------------------------------------------------------------------
void JS_Number_Call(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    if (argc == 0)
    {
        Result.val  = 0.0;
        Result.kind = VALUE_REAL;
    }
    else
    {
        if (F_JS_ToNumber(Result, arg[0]) == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("Could not convert to a number");
        }
    }
}

// ----------------------------------------------------------------------------
// JS_Number_Constructor (Files/Javascript/Javascript_Number.cpp:26)
// new Number(value): creates a Number wrapper object.
// ----------------------------------------------------------------------------
void JS_Number_Constructor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    JS_StandardBuiltInObjectConstructor(Result, selfinst, otherinst, argc, arg);

    YYObjectBase* pObj = Result.pObj;
    pObj->m_class     = "Number";
    pObj->m_prototype = JS_Standard_Builtin_Number_Prototype;
    DeterminePotentialRoot(pObj, JS_Standard_Builtin_Number_Prototype);
    pObj->m_flags    |= EOBF_EXTENSIBLE;

    RValue numVal;
    memset(&numVal, 0, sizeof(numVal));
    if (argc > 0)
    {
        F_JS_ToNumber(numVal, arg[0]);
    }

    pObj->Add("[[PrimitiveValue]]", numVal, ERV_None);
}

// ----------------------------------------------------------------------------
// JS_Number_Prototype_toString (Files/Javascript/Javascript_Number.cpp:84)
// ----------------------------------------------------------------------------
void JS_Number_Prototype_toString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;

    if (strcmp(selfinst->m_class, "Number") != 0)
    {
        JSThrowTypeError("Cannot use Number.prototype.toString on an object which is not of type Number.");
        return;
    }

    if (argc != 1 || (arg[0].kind & MASK_KIND_RVALUE) == VALUE_UNDEFINED)
    {
        RValue* pPrim = selfinst->FindValue("[[PrimitiveValue]]");
        F_JS_ToString(Result, pPrim);
        return;
    }

    int radix = (int)F_JS_ToInteger(arg[0]);
    if (radix == 10)
    {
        RValue* pPrim = selfinst->FindValue("[[PrimitiveValue]]");
        F_JS_ToString(Result, pPrim);
        return;
    }

    if (radix < 2 || radix > 36)
    {
        JSThrowRangeError("Number.prototype.toString radix must be between 2 and 36 inclusive.");
        return;
    }

    char outBuf[MAX_CONV_STR_LEN];
    memset(outBuf, 0, sizeof(outBuf));

    double val = selfinst->FindValue("[[PrimitiveValue]]")->val;
    if (isnan(val))
    {
        YYCreateString(&Result, "NaN");
        return;
    }

    if (yyisinf(*selfinst->FindValue("[[PrimitiveValue]]")))
    {
        RValue* pPrim = selfinst->FindValue("[[PrimitiveValue]]");
        F_JS_ToString(Result, pPrim);
        return;
    }

    double intPart = 0.0;
    double fracPart = modf(val, &intPart);

    if (intPart < 0.0)
    {
        outBuf[0] = '-';
        outBuf[1] = '\0';
        intPart = -intPart;
    }

    if (intPart == 0.0)
    {
        size_t pos = strlen(outBuf);
        outBuf[pos]     = '0';
        outBuf[pos + 1] = '\0';
    }
    else
    {
        char revBuf[MAX_CONV_STR_LEN];
        size_t startLen = strlen(outBuf);
        double dRadix   = (double)radix;
        double cur      = intPart;
        int    digits   = 0;

        do
        {
            revBuf[digits++] = lookupStr[(int)fmod(cur, dRadix)];
            cur = floor(cur / dRadix);
        } while (cur > 0.0);

        for (int i = 0; i < digits; ++i)
        {
            outBuf[startLen + (size_t)i] = revBuf[digits - 1 - i];
        }
        outBuf[startLen + (size_t)digits] = '\0';
    }

    if (fracPart != 0.0)
    {
        size_t pos = strlen(outBuf);
        outBuf[pos]     = '.';
        outBuf[pos + 1] = '\0';

        size_t fracStart = strlen(outBuf);
        double dRadix    = (double)radix;
        double cur       = fracPart;
        int    fracCount = 0;

        while (cur > 0.0)
        {
            double whole = 0.0;
            cur = modf(cur * dRadix, &whole);
            outBuf[fracStart + (size_t)fracCount] = lookupStr[(int)whole];
            ++fracCount;
        }
        outBuf[fracStart + (size_t)fracCount] = '\0';
    }

    YYCreateString(&Result, outBuf);
}

// ----------------------------------------------------------------------------
// JS_Number_Prototype_toLocaleString (Files/Javascript/Javascript_Number.cpp:162)
// ----------------------------------------------------------------------------
void JS_Number_Prototype_toLocaleString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (strcmp(selfinst->m_class, "Number") != 0)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue* pPrim = selfinst->FindValue("[[PrimitiveValue]]");
    F_JS_ToString(Result, pPrim);
}

// ----------------------------------------------------------------------------
// JS_Number_Prototype_valueOf (Files/Javascript/Javascript_Number.cpp:180)
// ----------------------------------------------------------------------------
void JS_Number_Prototype_valueOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (strcmp(selfinst->m_class, "Number") != 0)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    Result.kind = VALUE_REAL;
    Result.val  = selfinst->FindValue("[[PrimitiveValue]]")->val;
}

// ----------------------------------------------------------------------------
// JS_Number_Prototype_toFixed (Files/Javascript/Javascript_Number.cpp:198)
// ----------------------------------------------------------------------------
void JS_Number_Prototype_toFixed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;

    double f = 0.0;
    if (argc > 0)
    {
        f = F_JS_ToInteger(arg[0]);
    }

    if ((f < 0.0 || f > 20.0) && !isnan(f))
    {
        JSThrowRangeError("Number.prototype.toFixed fraction digits should be >= 1 and <= 20");
        return;
    }

    RValue x_rv;
    x_rv.kind = VALUE_REAL;
    double x  = selfinst->FindValue("[[PrimitiveValue]]")->val;
    x_rv.val  = x;

    if (isnan(x))
    {
        YYCreateString(&Result, "NaN");
        return;
    }

    char buf[256];
    memset(buf, 0, sizeof(buf));
    if (x < 1.0e21)
    {
        sprintf(buf, "%.*f", (int)f, x);
        YYCreateString(&Result, buf);
    }
    else
    {
        F_JS_ToString(Result, &x_rv);
    }
}

// ----------------------------------------------------------------------------
// JS_Number_Prototype_toExponential (Files/Javascript/Javascript_Number.cpp:241)
// ----------------------------------------------------------------------------
void JS_Number_Prototype_toExponential(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;

    double f = 5.0;
    if (argc > 0 && (arg[0].kind & MASK_KIND_RVALUE) != VALUE_UNDEFINED)
    {
        f = F_JS_ToInteger(arg[0]);
    }

    if ((f < 0.0 || f > 20.0) && !isnan(f))
    {
        JSThrowRangeError("Number.prototype.toExponential fraction digits should be >= 1 and <= 20");
        return;
    }

    double x = selfinst->FindValue("[[PrimitiveValue]]")->val;
    if (isnan(x))
    {
        YYCreateString(&Result, "NaN");
        return;
    }

    char buf[256];
    memset(buf, 0, sizeof(buf));
    sprintf(buf, "%.*e", (int)f, x);
    YYCreateString(&Result, buf);
}

// ----------------------------------------------------------------------------
// JS_Number_Prototype_toPrecision (Files/Javascript/Javascript_Number.cpp:284)
// ----------------------------------------------------------------------------
void JS_Number_Prototype_toPrecision(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;

    double p = 0.0;
    bool bUndefined = true;
    if (argc > 0 && (arg[0].kind & MASK_KIND_RVALUE) != VALUE_UNDEFINED)
    {
        p = F_JS_ToInteger(arg[0]);
        if ((p < 1.0 || p > 20.0) && !isnan(p))
        {
            JSThrowRangeError("Number.prototype.toPrecision fraction digits should be > 1 and <= 20");
            return;
        }
        bUndefined = false;
    }

    RValue x_rv;
    x_rv.kind = VALUE_REAL;
    double x  = selfinst->FindValue("[[PrimitiveValue]]")->val;
    x_rv.val  = x;

    if (isnan(x))
    {
        YYCreateString(&Result, "NaN");
        return;
    }

    if (bUndefined)
    {
        F_JS_ToString(Result, &x_rv);
        return;
    }

    char buf[256];
    memset(buf, 0, sizeof(buf));
    sprintf(buf, "%.*g", (int)p, x);

    double curLen = (double)(uint32)strlen(buf);
    if (p > curLen)
    {
        if (strchr(buf, '.') == NULL)
        {
            sprintf(buf, "%.*f", (int)(p - curLen), x);
        }
    }

    YYCreateString(&Result, buf);
}

// ----------------------------------------------------------------------------
// JS_NumberObjectSetup (Files/Javascript/Javascript_Number.cpp:339)
// Initializes Number.prototype, Number constructor, and IEEE 754 constants.
// ----------------------------------------------------------------------------
void JS_NumberObjectSetup()
{
    RValue protoRV;
    JS_StandardBuiltInObjectConstructor(protoRV, NULL, NULL, 0, NULL);

    YYObjectBase* pProto = protoRV.pObj;
    JS_Standard_Builtin_Number_Prototype = pProto;
    pProto->m_class     = "Number";
    pProto->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pProto, g_YYJSStandardBuiltInObjectPrototype);
    pProto->m_flags    |= EOBF_EXTENSIBLE;

    pProto->Add("toString",       JS_SetupFunction(JS_Number_Prototype_toString,       0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toLocaleString", JS_SetupFunction(JS_Number_Prototype_toLocaleString, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("valueOf",        JS_SetupFunction(JS_Number_Prototype_valueOf,        0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toFixed",        JS_SetupFunction(JS_Number_Prototype_toFixed,        1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toExponential",  JS_SetupFunction(JS_Number_Prototype_toExponential,  1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toPrecision",    JS_SetupFunction(JS_Number_Prototype_toPrecision,    1, false), JS_BUILTIN_PROPERTY_DEFAULT);

    RValue primZero;
    primZero.kind  = VALUE_REAL;
    primZero.v64   = 0;
    primZero.flags = ERV_None;
    pProto->Add("[[PrimitiveValue]]", primZero, ERV_None);

    CScriptRef* pCtor = JS_SetupFunction(JS_Number_Call, 0, false);
    pCtor->m_construct = JS_Number_Constructor;
    pProto->Add("constructor", pCtor, ERV_None);

    RValue maxVal;
    maxVal.v64   = 0x7FEFFFFFFFFFFFFFLL;
    maxVal.kind  = VALUE_REAL;
    maxVal.flags = ERV_None;
    pCtor->Add("MAX_VALUE", maxVal, ERV_None);

    RValue minVal;
    minVal.v64   = 0x0000000000000001LL;
    minVal.kind  = VALUE_REAL;
    minVal.flags = ERV_None;
    pCtor->Add("MIN_VALUE", minVal, ERV_None);

    RValue nanVal;
    nanVal.v64   = 0x7FFFFFFFFFFFFFFFLL;
    nanVal.kind  = VALUE_REAL;
    nanVal.flags = ERV_None;
    pCtor->Add("NaN", nanVal, ERV_None);

    RValue negInf;
    negInf.v64   = (int64)0xFFF0000000000000ULL;
    negInf.kind  = VALUE_REAL;
    negInf.flags = ERV_None;
    pCtor->Add("NEGATIVE_INFINITY", negInf, ERV_None);

    RValue posInf;
    posInf.v64   = 0x7FF0000000000000LL;
    posInf.kind  = VALUE_REAL;
    posInf.flags = ERV_None;
    pCtor->Add("POSITIVE_INFINITY", posInf, ERV_None);

    pCtor->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pCtor, g_YYJSStandardBuiltInObjectPrototype);

    RValue* pSlot0 = pCtor->GetYYVar(0);
    pSlot0->pObj   = JS_Standard_Builtin_Number_Prototype;
    DeterminePotentialRoot(pCtor, JS_Standard_Builtin_Number_Prototype);
    pCtor->GetYYVar(0)->kind  = VALUE_OBJECT;
    pCtor->GetYYVar(0)->flags = JS_BUILTIN_PROPERTY_DEFAULT;

    g_pGlobal->Add("Number", pCtor, ERV_None);
}
