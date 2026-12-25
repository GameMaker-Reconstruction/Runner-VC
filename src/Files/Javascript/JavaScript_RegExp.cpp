// ============================================================================
// Files/Javascript/JavaScript_RegExp.cpp
// Embedded ECMAScript RegExp constructor, call wrapper, prototype methods
// (toString, exec, test), and global RegExp object setup backed by PCRE.
// ============================================================================

#include <string.h>
#include "Files/Javascript/Javascript.h"
#include "Files/Javascript/PCRE/pcre.h"
#include "Files/Code/Code_Main.h"
#include "Files/Base/Common.h"

#ifndef PCRE_ERROR_UNKNOWN_NODE
#define PCRE_ERROR_UNKNOWN_NODE (-5)
#endif
#ifndef PCRE_ERROR_NOMEMORY
#define PCRE_ERROR_NOMEMORY     (-6)
#endif

extern "C" {
int  pcre_get_substring(const char* subject, int* ovector, int stringcount, int stringnumber, const char** stringptr);
void pcre_free_substring(const char* stringptr);
}

// ============================================================================
// Global RegExp prototype pointer (JavaScript_RegExp.cpp:5)
// ============================================================================

YYObjectBase* JS_Standard_Builtin_RegExp_Prototype = NULL;

// ============================================================================
// JS_RegExp (0x005b24f0, JavaScript_RegExp.cpp:7)
// ============================================================================

void JS_RegExp(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    F_JSObjectConstructor_Internal(result, self, other, 0, NULL);
    YYObjectBase* pRegExp = result.pObj;
    pRegExp->m_class = "RegExp";
    pRegExp->m_prototype = JS_Standard_Builtin_RegExp_Prototype;
    DeterminePotentialRoot(pRegExp, JS_Standard_Builtin_RegExp_Prototype);
    pRegExp->m_flags |= EOBF_EXTENSIBLE;

    RValue RVundefined;
    RVundefined.flags = 0;
    RVundefined.kind = VALUE_UNDEFINED;
    RVundefined.v64 = 0;

    RValue* pPatternArg = (argc > 0) ? &arg[0] : &RVundefined;
    RValue* pFlagsArg   = (argc > 1) ? &arg[1] : &RVundefined;

    int patternKind = pPatternArg->kind & MASK_KIND_RVALUE;
    int flagsKind   = pFlagsArg->kind & MASK_KIND_RVALUE;

    const char* pPatternStr = NULL;
    const char* pFlagsStr   = NULL;

    if (patternKind == VALUE_OBJECT && strcmp(pPatternArg->pObj->m_class, "RegExp") == 0)
    {
        if (flagsKind != VALUE_UNDEFINED)
        {
            JSThrowTypeError("flags is not undefined at RegExp construction");
            return;
        }

        RValue source;
        RValue global;
        RValue ignore;
        RValue multiline;
        memset(&source, 0, sizeof(source));
        memset(&global, 0, sizeof(global));
        memset(&ignore, 0, sizeof(ignore));
        memset(&multiline, 0, sizeof(multiline));

        F_JS_Object_Get(pPatternArg->pObj, &source,    "source");
        F_JS_Object_Get(pPatternArg->pObj, &global,    "global");
        F_JS_Object_Get(pPatternArg->pObj, &ignore,    "ignoreCase");
        F_JS_Object_Get(pPatternArg->pObj, &multiline, "multiline");

        pPatternStr = YYStrDup(YYGetString(&source, 0));

        bool bGlobal    = YYGetBool(&global, 0);
        bool bIgnore    = YYGetBool(&ignore, 0);
        bool bMultiline = YYGetBool(&multiline, 0);

        char flagsBuf[4];
        char* pOut = flagsBuf;
        if (bGlobal)    *pOut++ = 'g';
        if (bIgnore)    *pOut++ = 'i';
        if (bMultiline) *pOut++ = 'm';
        *pOut = '\0';

        pFlagsStr = YYStrDup(flagsBuf);
        FREE_RValue(&source);
    }
    else
    {
        if (patternKind == VALUE_UNDEFINED)
        {
            pPatternStr = YYStrDup("");
        }
        else
        {
            RValue str;
            memset(&str, 0, sizeof(str));
            str.kind = VALUE_UNSET;
            EJSRetVal rv = F_JS_ToString(str, pPatternArg);
            if (rv == EJSRV_PROPOGATE_EXCEPTION)
            {
                return;
            }
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert pattern argument to a string in new RegExp");
                return;
            }
            pPatternStr = YYGetString(&str, 0);
        }

        if (flagsKind == VALUE_UNDEFINED)
        {
            pFlagsStr = YYStrDup("");
        }
        else
        {
            RValue str;
            memset(&str, 0, sizeof(str));
            str.kind = VALUE_UNSET;
            EJSRetVal rv = F_JS_ToString(str, pFlagsArg);
            if (rv == EJSRV_PROPOGATE_EXCEPTION)
            {
                return;
            }
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert flags argument to a string in new RegExp");
                return;
            }
            pFlagsStr = YYGetString(&str, 0);
        }
    }

    bool bGlobal    = false;
    bool bIgnore    = false;
    bool bMultiline = false;
    bool bMalformed = false;

    for (const char* p = pFlagsStr; *p != '\0'; ++p)
    {
        switch (*p)
        {
        case 'g':
            if (bGlobal) bMalformed = true;
            bGlobal = true;
            break;
        case 'i':
            if (bIgnore) bMalformed = true;
            bIgnore = true;
            break;
        case 'm':
            if (bMultiline) bMalformed = true;
            bMultiline = true;
            break;
        default:
            bMalformed = true;
            break;
        }
    }

    if (bMalformed)
    {
        JSThrowSyntaxError("malformed flags in RegExp");
    }

    int options = PCRE_JAVASCRIPT_COMPAT;
    if (bIgnore)    options |= PCRE_CASELESS;
    if (bMultiline) options |= PCRE_MULTILINE;

    const char* pcreErrorStr = NULL;
    int pcreErrorOffset = 0;
    pcre* re = pcre_compile(pPatternStr, options, &pcreErrorStr, &pcreErrorOffset, NULL);
    if (re == NULL)
    {
        JSThrowSyntaxError(pcreErrorStr);
        return;
    }

    pRegExp->m_pcre = re;
    pRegExp->m_pcreExtra = pcre_study(re, 0, &pcreErrorStr);

    pRegExp->Add("source",     pPatternStr, ERV_None);
    pRegExp->Add("global",     bGlobal,     ERV_None);
    pRegExp->Add("ignoreCase", bIgnore,     ERV_None);
    pRegExp->Add("multiline",  bMultiline,  ERV_None);
    pRegExp->Add("lastIndex",  0,           ERV_Configurable);

    YYFree(pPatternStr);
    YYFree(pFlagsStr);
}

// ============================================================================
// F_JSRegExpCall (0x005bd6e0, JavaScript_RegExp.cpp:141)
// ============================================================================

void F_JSRegExpCall(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    JS_RegExp(result, self, other, argc, arg);
}

// ============================================================================
// JS_RegExp_prototype_toString (0x005bd710, JavaScript_RegExp.cpp:146)
// ============================================================================

void JS_RegExp_prototype_toString(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    if (strcmp(_self->m_class, "RegExp") != 0)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue source;
    RValue global;
    RValue ignore;
    RValue multiline;
    memset(&source, 0, sizeof(source));
    memset(&global, 0, sizeof(global));
    memset(&ignore, 0, sizeof(ignore));
    memset(&multiline, 0, sizeof(multiline));

    F_JS_Object_Get(_self, &source,    "source");
    F_JS_Object_Get(_self, &global,    "global");
    F_JS_Object_Get(_self, &ignore,    "ignoreCase");
    F_JS_Object_Get(_self, &multiline, "multiline");

    const char* pPattern = YYGetString(&source, 0);
    bool bGlobal    = YYGetBool(&global, 0);
    bool bIgnore    = YYGetBool(&ignore, 0);
    bool bMultiline = YYGetBool(&multiline, 0);

    char flagsBuf[4];
    char* pOut = flagsBuf;
    if (bGlobal)    *pOut++ = 'g';
    if (bIgnore)    *pOut++ = 'i';
    if (bMultiline) *pOut++ = 'm';
    *pOut = '\0';

    YYStrBuilder sb;
    sb << '/' << pPattern << '/' << flagsBuf;
    YYCreateString(&result, sb.answer());

    FREE_RValue(&source);
}

// ============================================================================
// JS_RegExp_prototype_exec (0x005b2f40, JavaScript_RegExp.cpp:182)
// ============================================================================

void JS_RegExp_prototype_exec(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;

    if (strcmp(_self->m_class, "RegExp") != 0)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue strVal;
    memset(&strVal, 0, sizeof(strVal));
    strVal.kind = VALUE_UNSET;

    EJSRetVal rv = F_JS_ToString(strVal, &arg[0]);
    if (rv == EJSRV_PROPOGATE_EXCEPTION)
    {
        return;
    }
    if (rv == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("Could not convert pattern argument to a string in new RegExp");
        return;
    }

    const char* subject = YYGetString(&strVal, 0);
    int length = (int)strlen(subject);

    RValue lastIndexVal;
    RValue globalVal;
    memset(&lastIndexVal, 0, sizeof(lastIndexVal));
    memset(&globalVal, 0, sizeof(globalVal));

    F_JS_Object_Get(_self, &lastIndexVal, "lastIndex");
    F_JS_Object_Get(_self, &globalVal,    "global");

    int lastIndex = YYGetInt32(&lastIndexVal, 0);
    int startOffset = YYGetBool(&globalVal, 0) ? lastIndex : 0;

    int ovector[100];
    int rc = 0;

    for (;;)
    {
        if (startOffset < 0 || startOffset > length)
        {
            lastIndexVal.kind = VALUE_REAL;
            lastIndexVal.val = 0.0;
            JS_Object_Put(_self, &lastIndexVal, "lastIndex", false);
            result.kind = VALUE_NULL;
            return;
        }

        rc = pcre_exec(_self->m_pcre, _self->m_pcreExtra, subject, length, startOffset, 0, ovector, 100);
        if (rc >= 0)
        {
            break;
        }

        switch (rc)
        {
        case PCRE_ERROR_NOMATCH:
            ++startOffset;
            break;
        case PCRE_ERROR_NULL:
            dbg_csol.Output("PCRE_ERROR_NULL error\n");
            break;
        case PCRE_ERROR_BADOPTION:
            dbg_csol.Output("PCRE_ERROR_BADOPTION error\n");
            break;
        case PCRE_ERROR_BADMAGIC:
            dbg_csol.Output("PCRE_ERROR_BADMAGIC error\n");
            break;
        case PCRE_ERROR_UNKNOWN_NODE:
            dbg_csol.Output("PCRE_ERROR_UNKNOWN_NODE error\n");
            break;
        case PCRE_ERROR_NOMEMORY:
            dbg_csol.Output("PCRE_ERROR_NOMEMORY error\n");
            break;
        default:
            dbg_csol.Output("unkown error\n");
            break;
        }
    }

    int captureCount = 0;
    pcre_fullinfo(_self->m_pcre, _self->m_pcreExtra, PCRE_INFO_CAPTURECOUNT, &captureCount);

    int matchStart = ovector[0];
    int matchEnd   = ovector[2 * rc - 1];

    lastIndexVal.kind = VALUE_REAL;
    lastIndexVal.val = (double)matchEnd;
    JS_Object_Put(_self, &lastIndexVal, "lastIndex", true);

    F_JSNewArray_NoArguments(result, NULL, NULL, 0, NULL);
    YYObjectBase* pArr = result.pObj;
    pArr->Add("index", matchStart, ERV_Enumerable | ERV_Writable | ERV_Configurable);
    pArr->Add("input", subject,    ERV_Enumerable | ERV_Writable | ERV_Configurable);

    RValue idxVal;
    memset(&idxVal, 0, sizeof(idxVal));
    idxVal.kind = VALUE_REAL;
    idxVal.val = (double)(captureCount + 1);
    JS_Object_Put(pArr, &idxVal, "length", false);

    RValue entryVal;
    entryVal.flags = 0;
    entryVal.kind = VALUE_UNDEFINED;
    entryVal.v64 = 0;

    for (int i = 0; i <= captureCount; ++i)
    {
        const char* pSubStr = NULL;
        pcre_get_substring(subject, ovector, rc, i, &pSubStr);
        idxVal.val = (double)i;
        if (pSubStr != NULL)
        {
            YYCreateString(&entryVal, pSubStr);
        }
        else
        {
            entryVal.kind = VALUE_UNDEFINED;
            entryVal.v32 = 0;
        }
        entryVal.flags = ERV_Enumerable | ERV_Writable | ERV_Configurable;
        JSArrayPut(&result, &idxVal, &entryVal);
        pcre_free_substring(pSubStr);
    }
}

// ============================================================================
// JS_RegExp_prototype_test (0x005bdbc0, JavaScript_RegExp.cpp:289)
// ============================================================================

void JS_RegExp_prototype_test(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;

    if (strcmp(_self->m_class, "RegExp") != 0)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue strVal;
    memset(&strVal, 0, sizeof(strVal));
    strVal.kind = VALUE_UNSET;

    EJSRetVal rv = F_JS_ToString(strVal, &arg[0]);
    if (rv == EJSRV_PROPOGATE_EXCEPTION)
    {
        return;
    }
    if (rv == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("Could not convert pattern argument to a string in new RegExp");
        return;
    }

    const char* subject = YYGetString(&strVal, 0);
    int length = (int)strlen(subject);

    RValue lastIndexVal;
    RValue globalVal;
    memset(&lastIndexVal, 0, sizeof(lastIndexVal));
    memset(&globalVal, 0, sizeof(globalVal));

    F_JS_Object_Get(_self, &lastIndexVal, "lastIndex");
    F_JS_Object_Get(_self, &globalVal,    "global");

    int lastIndex = YYGetInt32(&lastIndexVal, 0);
    int startOffset = YYGetBool(&globalVal, 0) ? lastIndex : 0;

    int ovector[30];
    for (;;)
    {
        if (startOffset < 0 || startOffset > length)
        {
            result.kind = VALUE_BOOL;
            result.val = 0.0;
            return;
        }

        int rc = pcre_exec(_self->m_pcre, _self->m_pcreExtra, subject, length, startOffset, 0, ovector, 30);
        if (rc >= 0)
        {
            result.kind = VALUE_BOOL;
            result.val = 1.0;
            return;
        }

        switch (rc)
        {
        case PCRE_ERROR_NOMATCH:
            ++startOffset;
            break;
        case PCRE_ERROR_NULL:
            dbg_csol.Output("PCRE_ERROR_NULL error\n");
            break;
        case PCRE_ERROR_BADOPTION:
            dbg_csol.Output("PCRE_ERROR_BADOPTION error\n");
            break;
        case PCRE_ERROR_BADMAGIC:
            dbg_csol.Output("PCRE_ERROR_BADMAGIC error\n");
            break;
        case PCRE_ERROR_UNKNOWN_NODE:
            dbg_csol.Output("PCRE_ERROR_UNKNOWN_NODE error\n");
            break;
        case PCRE_ERROR_NOMEMORY:
            dbg_csol.Output("PCRE_ERROR_NOMEMORY error\n");
            break;
        default:
            dbg_csol.Output("unkown error\n");
            break;
        }
    }
}

// ============================================================================
// JS_RegExpObjectSetup (0x005a2810, JavaScript_RegExp.cpp:359)
// ============================================================================

void JS_RegExpObjectSetup()
{
    RValue protoVal;
    F_JSObjectConstructor_Internal(protoVal, NULL, NULL, 0, NULL);
    YYObjectBase* pProto = protoVal.pObj;
    JS_Standard_Builtin_RegExp_Prototype = pProto;
    pProto->m_class = "RegExp";
    pProto->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pProto, g_YYJSStandardBuiltInObjectPrototype);
    pProto->m_flags |= EOBF_EXTENSIBLE;

    pProto->Add("toString", JS_SetupFunction(JS_RegExp_prototype_toString, 0, false), ERV_Writable | ERV_Configurable);
    pProto->Add("exec",     JS_SetupFunction(JS_RegExp_prototype_exec,     1, false), ERV_Writable | ERV_Configurable);
    pProto->Add("test",     JS_SetupFunction(JS_RegExp_prototype_test,     1, false), ERV_Writable | ERV_Configurable);

    CScriptRef* pCtor = JS_SetupFunction(F_JSRegExpCall, 2, false);
    pCtor->m_construct = JS_RegExp;
    pProto->Add("constructor", pCtor, ERV_None);

    RValue* pProtoSlot = pCtor->GetYYVar(0);
    pProtoSlot->pObj = JS_Standard_Builtin_RegExp_Prototype;
    pProtoSlot->kind = VALUE_OBJECT;
    pProtoSlot->flags = ERV_Writable | ERV_Configurable;

    g_pGlobal->Add("RegExp", pCtor, ERV_None);
}
