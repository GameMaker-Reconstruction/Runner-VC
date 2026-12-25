// ============================================================================
// Files/Function/Function_Math.cpp
// Implements UTF-8 string utilities, type-checking and array GML built-ins,
// PRNG routines, mathematical and trigonometric functions, string manipulation
// functions, 2D/3D vector and direction helpers, math epsilon controls, and
// `InitMathFunctions()`.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <ctype.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wctype.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/LLVM/Ref.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Main.h"
#include "Files/Variable/Variable_Class.h"
#include "Files/Script/Script_Class.h"
#include "Files/Script/Script_Main.h"
#include "Files/Object/Object_Class.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Support/Support_Various.h"

#ifndef __YY_YYWCHAR_DEFINED__
#define __YY_YYWCHAR_DEFINED__
typedef unsigned short yywchar;
#endif

// ============================================================================
// Peer declarations (Files/Javascript/Javascript.h & Files/Function/Function_Draw.cpp)
// ============================================================================

typedef void               (*TObjectCall)(RValue&, CInstance*, CInstance*, int, RValue*);
typedef EHasInstanceRetVal (JSHasInstanceFunc)(YYObjectBase*, RValue*);
typedef void               (JSConstructorFunc)(RValue&, CInstance*, CInstance*, int, RValue*);

// Callable script/method reference object (Files/Javascript/Javascript.h:158, sizeof == 156)
class CScriptRef : public YYObjectBase
{
public:
    /* +0x0064 */ CScript*           m_callScript;
    /* +0x0068 */ TObjectCall        m_callCpp;
    /* +0x006c */ RValue             m_scope;
    /* +0x007c */ RValue             m_boundThis;
    /* +0x008c */ CCode*             m_code;
    /* +0x0090 */ JSHasInstanceFunc* m_hasInstance;
    /* +0x0094 */ JSConstructorFunc* m_construct;
    /* +0x0098 */ char*              m_tag;
};

YY_LAYOUT_ASSERT(sizeof(CScriptRef) == 156,                      "CScriptRef size mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_callScript)  == 0x64,    "CScriptRef::m_callScript offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_callCpp)     == 0x68,    "CScriptRef::m_callCpp offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_scope)       == 0x6c,    "CScriptRef::m_scope offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_boundThis)   == 0x7c,    "CScriptRef::m_boundThis offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_code)        == 0x8c,    "CScriptRef::m_code offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_hasInstance) == 0x90,    "CScriptRef::m_hasInstance offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_construct)   == 0x94,    "CScriptRef::m_construct offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_tag)         == 0x98,    "CScriptRef::m_tag offset mismatch");

extern bool          JS_IsCallable(RValue& _val);
extern CScriptRef*   JS_SetupFunction(TRoutine _pFunc, int _argCount, bool _bConstructor);
extern void          GetTextFromArg(const RValue* _pArg, int _maxLen, char** _ppOut);

// Single-precision PI matching original Runner constants (3.1415927f)
static const float  kPiF       = 3.1415927f;
static const double kPiDFromF  = (double)3.1415927f;
static const double kLog2Val   = 0.6931471805599453;
static const float  kTrigEpsF  = 0.00001f;
static const double kTrigEpsD  = (double)0.00001f;
static const float  kLenDirEps = 0.0001f;

// ============================================================================
// UTF-8 String Helpers (extern "C" C-API + C++ helpers)
// ============================================================================

extern "C" {

// ----------------------------------------------------------------------------
// utf8_get_char (Files/Function/Function_Math.cpp:89)
// Decodes the first UTF-8 code unit (up to 3-byte BMP) at `str`.
// ----------------------------------------------------------------------------
yywchar utf8_get_char(const char* str)
{
    yywchar c = (yywchar)(signed char)(*str);
    if ((c & 0x80u) != 0)
    {
        if ((c & 0x20u) != 0)
        {
            return (yywchar)(((c << 12) | ((str[1] & 0x3F) << 6) | (str[2] & 0x3F)));
        }
        else
        {
            return (yywchar)(((c & 0x1F) << 6) | (str[1] & 0x3F));
        }
    }
    return c;
}

// ----------------------------------------------------------------------------
// utf8_extract_char (Files/Function/Function_Math.cpp:108)
// Decodes a UTF-8 character and advances `*str` past its bytes.
// ----------------------------------------------------------------------------
yywchar utf8_extract_char(const char** str)
{
    const char* p = *str;
    yywchar c = (yywchar)(signed char)(*p);
    if ((c & 0x80u) == 0)
    {
        *str = p + 1;
        return c;
    }
    if ((c & 0x20u) != 0)
    {
        yywchar res = (yywchar)(((c << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F)));
        *str = p + 3;
        return res;
    }
    else
    {
        yywchar res = (yywchar)(((c & 0x1F) << 6) | (p[1] & 0x3F));
        *str = p + 2;
        return res;
    }
}

// ----------------------------------------------------------------------------
// utf8_add_char (Files/Function/Function_Math.cpp:137)
// Encodes a 16-bit code point into UTF-8 at `*str` and advances `*str`.
// ----------------------------------------------------------------------------
void utf8_add_char(char** str, yywchar i)
{
    if (i < 0x80u)
    {
        *(*str)++ = (char)i;
    }
    else if (i < 0x800u)
    {
        (*str)[0] = (char)(((i >> 6) & 0x1F) | 0xC0);
        (*str)[1] = (char)((i & 0x3F) | 0x80);
        *str += 2;
    }
    else
    {
        (*str)[0] = (char)((i >> 12) | 0xE0);
        (*str)[1] = (char)(((i >> 6) & 0x3F) | 0x80);
        (*str)[2] = (char)((i & 0x3F) | 0x80);
        *str += 3;
    }
}

// ----------------------------------------------------------------------------
// utf8_char_size (Files/Function/Function_Math.cpp:162)
// Returns the UTF-8 encoded byte length (1, 2, or 3) for code point `i`.
// ----------------------------------------------------------------------------
int utf8_char_size(yywchar i)
{
    if (i < 0x80u)
        return 1;
    if (i < 0x800u)
        return 2;
    return 3;
}

// ----------------------------------------------------------------------------
// utf8_strlen (Files/Function/Function_Math.cpp:182)
// Counts the number of UTF-8 characters in a null-terminated string.
// ----------------------------------------------------------------------------
int utf8_strlen(const char* pStr)
{
    const char* p = pStr;
    int len = 0;
    while (*p != '\0')
    {
        if (*p < 0)
        {
            if ((*p & 0x20) != 0)
                p += 3;
            else
                p += 2;
        }
        else
        {
            ++p;
        }
        ++len;
    }
    return len;
}

// ----------------------------------------------------------------------------
// utf8_strrchr (Files/Function/Function_Math.cpp:57)
// Searches backward from the end of `_fn` for either `_c` or `_c1`.
// ----------------------------------------------------------------------------
const char* utf8_strrchr(const char* _fn, char _c, char _c1)
{
    int len = (int)strlen(_fn);
    if (len < 0)
        return NULL;

    const char* p = &_fn[len];
    while (p >= _fn)
    {
        yywchar lead = (yywchar)(signed char)(*p);
        yywchar ch = lead;
        if ((lead & 0x80u) != 0)
        {
            if ((lead & 0x20u) != 0)
                ch = (yywchar)(((lead << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F)));
            else
                ch = (yywchar)(((lead & 0x1F) << 6) | (p[1] & 0x3F));
        }

        if ((int)ch == (int)_c || (int)ch == (int)_c1)
            return p;

        if ((lead & 0x80u) == 0)
        {
            --p;
        }
        else
        {
            do
            {
                --p;
            } while (((*p) & 0xC0) == 0x80);
        }
    }
    return NULL;
}

// ----------------------------------------------------------------------------
// utf8_strcmp (Files/Function/Function_Math.cpp:200)
// Compares two UTF-8 strings by decoded code points.
// ----------------------------------------------------------------------------
int utf8_strcmp(const char* pSource, const char* pDest)
{
    const char* pPrevSrc;
    const char* pPrevDst;
    for (;;)
    {
        pPrevSrc = pSource;
        pPrevDst = pDest;
        if (*pSource == '\0' || *pDest == '\0')
            break;

        yywchar c1 = utf8_extract_char(&pSource);
        yywchar c2 = utf8_extract_char(&pDest);
        if (c1 != c2)
            break;
    }
    return (int)utf8_get_char(pPrevSrc) - (int)utf8_get_char(pPrevDst);
}

// ----------------------------------------------------------------------------
// utf8_stricmp (Files/Function/Function_Math.cpp:223)
// Case-insensitive UTF-8 string comparison using `tolower`.
// ----------------------------------------------------------------------------
int utf8_stricmp(const char* pSource, const char* pDest)
{
    const char* pPrevSrc;
    const char* pPrevDst;
    for (;;)
    {
        pPrevSrc = pSource;
        pPrevDst = pDest;
        if (*pSource == '\0' || *pDest == '\0')
            break;

        yywchar c1 = utf8_extract_char(&pSource);
        yywchar c2 = utf8_extract_char(&pDest);
        if (tolower((int)c1) != tolower((int)c2))
            break;
    }
    return (int)utf8_get_char(pPrevSrc) - (int)utf8_get_char(pPrevDst);
}

// ----------------------------------------------------------------------------
// utf8_strncmp (Files/Function/Function_Math.cpp:246)
// Compares up to `nCount` UTF-8 characters of two strings.
// ----------------------------------------------------------------------------
int utf8_strncmp(const char* pSource, const char* pDest, int nCount)
{
    while (*pSource != '\0' && *pDest != '\0' && nCount > 0)
    {
        const char* pNextSrc = pSource;
        const char* pNextDst = pDest;
        yywchar c1 = utf8_extract_char(&pNextSrc);
        yywchar c2 = utf8_extract_char(&pNextDst);
        if (c1 != c2)
            break;

        pSource = pNextSrc;
        pDest   = pNextDst;
        --nCount;
    }
    if (nCount == 0)
        return 0;
    return (int)utf8_get_char(pSource) - (int)utf8_get_char(pDest);
}

} // extern "C"

// ----------------------------------------------------------------------------
// utf8_strcpy (Files/Function/Function_Math.cpp:193) [C++ linkage]
// Copies null-terminated UTF-8 string `pSource` into `pDest`.
// ----------------------------------------------------------------------------
void utf8_strcpy(char* pDest, const char* pSource)
{
    size_t len = strlen(pSource);
    memcpy(pDest, pSource, len + 1);
}

// ----------------------------------------------------------------------------
// utf8_strstr (Files/Function/Function_Math.cpp:270) [C++ linkage]
// Finds the first occurrence of UTF-8 substring `_pSub` in `_pOriginal`.
// ----------------------------------------------------------------------------
const char* utf8_strstr(const char* _pOriginal, const char* _pSub)
{
    int origLen = utf8_strlen(_pOriginal);
    int subLen  = utf8_strlen(_pSub);
    const char* p = _pOriginal;
    for (int i = 0; i < origLen; ++i)
    {
        if (utf8_strncmp(p, _pSub, subLen) == 0)
            return p;

        if (*p < 0)
        {
            if ((*p & 0x20) != 0)
                p += 3;
            else
                p += 2;
        }
        else
        {
            ++p;
        }
    }
    return NULL;
}

// ============================================================================
// Type Inspection & Method Binding Functions
// ============================================================================

void F_IsReal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_REAL) ? 1.0 : 0.0;
}

void F_IsBool(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_BOOL) ? 1.0 : 0.0;
}

void F_IsArray(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_ARRAY) ? 1.0 : 0.0;
}

void F_IsString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_STRING) ? 1.0 : 0.0;
}

void F_IsPtr(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_PTR) ? 1.0 : 0.0;
}

void F_IsUndefined(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_UNDEFINED) ? 1.0 : 0.0;
}

void F_IsInt32(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_INT32) ? 1.0 : 0.0;
}

void F_IsInt64(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_INT64) ? 1.0 : 0.0;
}

void F_IsVec3(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_VEC3) ? 1.0 : 0.0;
}

void F_IsVec4(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_VEC4) ? 1.0 : 0.0;
}

void F_IsMatrix(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (arg[0].kind == VALUE_VEC44) ? 1.0 : 0.0;
}

void F_IsMethod(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    bool callable = false;
    if (arg[0].kind == VALUE_OBJECT)
    {
        callable = JS_IsCallable(arg[0]);
    }
    Result.val = callable ? 1.0 : 0.0;
}

void F_Method(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int ind = YYGetInt32(arg, 0);
    WithObjIterator it(ind, selfinst, otherinst, false);
    CInstance* pInstance = *it;

    if (JS_IsCallable(arg[1]))
    {
        COPY_RValue(&Result, &arg[1]);
        return;
    }

    int32 rawId = YYGetInt32(arg, 1);
    int   id    = rawId & 0x00FFFFFF;
    int   flag  = rawId & 0x01000000;

    if (flag != 0 && id < the_numb)
    {
        Result.kind  = VALUE_OBJECT;
        Result.pObj  = JS_SetupFunction(the_functions[id].f_routine, the_functions[id].f_argnumb, false);
        Result.flags = 1;
    }
    else if (flag == 0)
    {
        CScript* pScript = Script_FindCompileIndex(id);
        if (pScript != NULL)
        {
            CCode* pCode = pScript->GetCode();
            YYSetScriptRef(&Result);
            CScriptRef* pRef = (CScriptRef*)Result.pObj;
            pRef->m_boundThis.kind = VALUE_OBJECT;
            pRef->m_boundThis.pObj = pInstance;
            if (pCode != NULL)
            {
                pRef->m_callScript = pScript;
            }
            else
            {
                pRef->m_callCpp = (TObjectCall)(void*)pScript->s_pFunc->pFunc;
            }
        }
    }
}

// ============================================================================
// Array Functions
// ============================================================================

void F_ArrayLength1D(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double len = 0.0;
    if (arg[0].kind == VALUE_ARRAY && arg[0].pRefArray != NULL)
    {
        if (arg[0].pRefArray->pArray != NULL)
        {
            len = (double)arg[0].pRefArray->pArray[0].length;
        }
    }
    Result.val = len;
}

void F_ArrayLength2D(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int32 row = YYGetInt32(arg, 1);
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (arg[0].kind == VALUE_ARRAY && arg[0].pRefArray != NULL)
    {
        if (arg[0].pRefArray->length > row)
        {
            Result.val = (double)arg[0].pRefArray->pArray[row].length;
        }
    }
}

void F_ArrayHeight2D(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_ARRAY && arg[0].pRefArray != NULL)
    {
        Result.val = (double)arg[0].pRefArray->length;
    }
}

void F_ArrayGet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (arg[0].kind == VALUE_ARRAY && arg[0].pRefArray != NULL)
    {
        int index = YYGetInt32(arg, 1);
        GET_RValue(&Result, &arg[0], index);
        if (g_fIndexOutOfRange)
        {
            YYError("array_get :: Index [%d,%d] out of range [%d,%d]",
                    g_nIndexOutOfRange1,
                    g_nIndexOutOfRange2,
                    g_nMaxIndexRange1,
                    g_nMaxIndexRange2);
        }
    }
    else
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
    }
}

void F_ArraySet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst;
    if (arg[0].kind != VALUE_ARRAY)
    {
        YYError("array_set :: argument 0 is not an array");
        return;
    }
    if (argc != 3 || arg[0].pRefArray == NULL)
    {
        YYError("array_set :: takes 3 arguments");
        return;
    }
    int index = YYGetInt32(arg, 1);
    SET_RValue_Array(&arg[0], &arg[2], index);
}

void F_ArraySetPre(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    if (arg[0].kind != VALUE_ARRAY)
    {
        YYError("array_set :: argument 0 is not an array");
        return;
    }
    if (argc != 3 || arg[0].pRefArray == NULL)
    {
        YYError("array_set :: takes 3 arguments");
        return;
    }
    int index = YYGetInt32(arg, 1);
    SET_RValue_Array(&arg[0], &arg[2], index);
    COPY_RValue(&Result, &arg[2]);
}

void F_ArraySetPost(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int index = YYGetInt32(arg, 1);
    GET_RValue(&Result, &arg[0], index);
    SET_RValue_Array(&arg[0], &arg[2], index);
}

void F_ArrayGet2D(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    if (argc == 3 && arg[0].kind == VALUE_ARRAY && arg[0].pRefArray != NULL)
    {
        int row = YYGetInt32(arg, 1);
        int col = YYGetInt32(arg, 2);
        GET_RValue(&Result, &arg[0], row * VARIABLE_ARRAY_MAX_DIMENSION + col);
    }
}

void F_ArraySet2D(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst;
    if (arg[0].kind != VALUE_ARRAY)
    {
        YYError("array_set_2d :: argument 0 is not an array");
        return;
    }
    if (argc != 4 || arg[0].pRefArray == NULL)
    {
        YYError("array_set_2d :: takes 4 arguments");
        return;
    }
    int row = YYGetInt32(arg, 1);
    int col = YYGetInt32(arg, 2);
    SET_RValue_Array(&arg[0], &arg[3], row * VARIABLE_ARRAY_MAX_DIMENSION + col);
}

void F_ArraySet2DPre(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    if (arg[0].kind != VALUE_ARRAY)
    {
        YYError("array_set_2d :: argument 0 is not an array");
        return;
    }
    if (argc != 4 || arg[0].pRefArray == NULL)
    {
        YYError("array_set_2d :: takes 4 arguments");
        return;
    }
    int row = YYGetInt32(arg, 1);
    int col = YYGetInt32(arg, 2);
    SET_RValue_Array(&arg[0], &arg[3], row * VARIABLE_ARRAY_MAX_DIMENSION + col);
    COPY_RValue(&Result, &arg[3]);
}

void F_ArraySet2DPost(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    if (arg[0].kind != VALUE_ARRAY)
    {
        YYError("array_set_2d :: argument 0 is not an array");
        return;
    }
    if (argc != 4 || arg[0].pRefArray == NULL)
    {
        YYError("array_set_2d :: takes 4 arguments");
        return;
    }
    int index = YYGetInt32(arg, 1) * VARIABLE_ARRAY_MAX_DIMENSION + YYGetInt32(arg, 2);
    GET_RValue(&Result, &arg[0], index);
    SET_RValue_Array(&arg[0], &arg[3], index);
}

void F_ArrayEquals(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_BOOL;
    Result.val  = 0.0;

    if (argc != 2)
    {
        YYError("array_equals :: takes 2 arguments");
        return;
    }

    if ((arg[0].kind & MASK_KIND_RVALUE) != VALUE_ARRAY || (arg[1].kind & MASK_KIND_RVALUE) != VALUE_ARRAY)
    {
        if (arg[0].kind == VALUE_ARRAY)
            YYError("array_equals :: argument 1 is not an array");
        else
            YYError("array_equals :: argument 0 is not an array");
        return;
    }

    RefDynamicArrayOfRValue* pArr0 = arg[0].pRefArray;
    RefDynamicArrayOfRValue* pArr1 = arg[1].pRefArray;

    bool equal = false;
    if (pArr1->length == pArr0->length)
    {
        equal = true;
        for (int i = 0; i < pArr0->length; ++i)
        {
            DynamicArrayOfRValue* pRow0 = &pArr0->pArray[i];
            DynamicArrayOfRValue* pRow1 = &pArr1->pArray[i];
            if (pRow1->length != pRow0->length)
            {
                equal = false;
                break;
            }
            for (int j = 0; j < pRow0->length; ++j)
            {
                if (YYCompareVal(pRow1->arr[j], pRow0->arr[j], g_GMLMathEpsilon) != 0)
                {
                    equal = false;
                    break;
                }
            }
            if (!equal)
                break;
        }
    }

    Result.kind = VALUE_BOOL;
    Result.val  = equal ? 1.0 : 0.0;
}

void F_ArrayCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind      = VALUE_ARRAY;
    Result.pRefArray = ARRAY_RefAlloc(&Result);

    int size = YYGetInt32(arg, 0);
    if (size > 0)
    {
        if (argc < 2)
        {
            RValue zero;
            zero.v64   = 0;
            zero.flags = 0;
            zero.kind  = VALUE_REAL;
            SET_RValue_Array(&Result, &zero, size - 1);
        }
        else
        {
            for (int i = size - 1; i >= 0; --i)
            {
                SET_RValue_Array(&Result, &arg[1], i);
            }
        }
    }
}

void F_ArrayCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst;
    if (argc != 5)
    {
        YYError("array_copy :: takes 5 arguments");
        return;
    }

    if ((arg[0].kind & MASK_KIND_RVALUE) != VALUE_ARRAY || (arg[2].kind & MASK_KIND_RVALUE) != VALUE_ARRAY)
    {
        if (arg[0].kind == VALUE_ARRAY)
            YYError("array_copy :: argument 2 is not an array");
        else
            YYError("array_copy :: argument 0 is not an array");
        return;
    }

    int32 destIndex = YYGetInt32(arg, 1);
    int32 srcIndex  = YYGetInt32(arg, 3);
    int32 length    = YYGetInt32(arg, 4);

    for (int i = length - 1; i >= 0; --i)
    {
        RValue* pVal = ARRAY_RVAL_RValue(&arg[2], srcIndex + i);
        if (pVal != NULL)
        {
            SET_RValue_Array(&arg[0], pVal, destIndex + i);
        }
    }
}

// ============================================================================
// Random Number Functions
// ============================================================================

int64 iScript_Random(int64 _range)
{
    uint32 a = YYRandom();
    uint32 b = YYRandom() & 0x7FFFFFFFu;
    int64  r = ((int64)b << 32) | (int64)a;
    int64  sign_r = (_range < 0) ? -1 : 1;
    return sign_r * (r % (_range * sign_r));
}

void F_Random(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double r = fYYRandom(1.0);
    Result.val = r * YYGetReal(arg, 0);
}

double YYGML_random(double _v)
{
    return fYYRandom(1.0) * _v;
}

void F_RandomRange(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double a = YYGetReal(arg, 0);
    double b = YYGetReal(arg, 1);
    double base, range;
    if (b <= a)
    {
        base  = b;
        range = a - b;
    }
    else
    {
        base  = a;
        range = b - a;
    }
    Result.val = range * fYYRandom(1.0) + base;
}

double YYGML_random_range(double _base, double _end)
{
    double base, range;
    if (_end <= _base)
    {
        base  = _end;
        range = _base - _end;
    }
    else
    {
        base  = _base;
        range = _end - _base;
    }
    return range * fYYRandom(1.0) + base;
}

int YYGML_irandom_range(int _base, int _end)
{
    int base  = (_base <= _end) ? _base : _end;
    int range = (_base < _end) ? (_end - _base) : (_base - _end);
    return base + (int)iScript_Random((int64)(range + 1));
}

void F_IRandom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int64 v    = YYGetInt64(arg, 0);
    int64 sign = (v < 0) ? -1 : 1;
    Result.kind = VALUE_REAL;
    Result.val  = (double)iScript_Random(v + sign);
}

int YYGML_irandom(int _range)
{
    double sign = (_range < 0) ? -1.0 : 1.0;
    return (int)iScript_Random((int64)(sign + (double)_range));
}

void F_IRandomRange(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int64 b     = YYGetInt64(arg, 0);
    int64 e     = YYGetInt64(arg, 1);
    int64 base  = (b <= e) ? b : e;
    int64 range = (b < e) ? (e - b) : (b - e);
    Result.kind = VALUE_REAL;
    Result.val  = (double)(base + iScript_Random(range + 1));
}

void F_RandomSetSeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    uint32 seed = YYGetUint32(arg, 0);
    InitRandom(seed);
}

void F_RandomUseOldVersion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    int32 val = YYGetInt32(arg, 0);
    ChangeToOldPoly(val > 0);
}

void F_RandomGetSeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_nRandSeed;
}

void F_Randomize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    int64  t    = g_TimingStart + Timing_Time();
    uint32 lo   = (uint32)t;
    uint32 hi   = (uint32)((uint64)t >> 32);
    uint32 seed = (lo + hi) ^ ((lo << 16) | (lo >> 16));
    Result.val  = (double)InitRandom(seed);
}

// ============================================================================
// Basic Math & Trigonometric Functions
// ============================================================================

void F_Abs(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = fabs(YYGetReal(arg, 0));
}

double YYGML_abs(double _val)
{
    return fabs(_val);
}

void F_Round(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)llrint(YYGetReal(arg, 0));
}

void F_Floor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = floor(YYGetReal(arg, 0));
}

void F_Ceil(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = ceil(YYGetReal(arg, 0));
}

void F_Sign(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double v = YYGetReal(arg, 0);
    Result.kind = VALUE_REAL;
    if (v < 0.0)
        Result.val = -1.0;
    else if (v == 0.0)
        Result.val = 0.0;
    else
        Result.val = 1.0;
}

double YYGML_sign(double _val)
{
    if (_val < 0.0)
        return -1.0;
    else if (_val == 0.0)
        return 0.0;
    else
        return 1.0;
}

void F_Frac(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double iptr = 0.0;
    Result.kind = VALUE_REAL;
    Result.val  = modf(YYGetReal(arg, 0), &iptr);
}

void F_Sqrt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double v = YYGetReal(arg, 0);
    if (v >= 0.0)
        Result.val = sqrt(v);
    else
        Error_Show_Action("Cannot apply sqrt to negative number.", false);
}

void F_Sqr(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double v = YYGetReal(arg, 0);
    Result.val = v * v;
}

void F_Exp(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = exp(YYGetReal(arg, 0));
}

void F_Ln(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = log(YYGetReal(arg, 0));
}

void F_Log2(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = log(YYGetReal(arg, 0)) / kLog2Val;
}

void F_Log10(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = log10(YYGetReal(arg, 0));
}

void F_Sin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float v = sinf(YYGetFloat(arg, 0));
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

double YYGML_sins(double _val)
{
    double v = sin(_val);
    return (fabs(v) >= kTrigEpsD) ? v : 0.0;
}

void F_DSin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float deg = YYGetFloat(arg, 0);
    float v   = sinf((deg * kPiF) / 180.0f);
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

void F_Cos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float v = cosf(YYGetFloat(arg, 0));
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

double YYGML_cos(double _val)
{
    double v = cos(_val);
    return (fabs(v) >= kTrigEpsD) ? v : 0.0;
}

void F_DCos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float deg = YYGetFloat(arg, 0);
    float v   = cosf((deg * kPiF) / 180.0f);
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

void F_Tan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float v = tanf(YYGetFloat(arg, 0));
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

void F_DTan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float deg = YYGetFloat(arg, 0);
    float v   = tanf((deg * kPiF) / 180.0f);
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

void F_ArcSin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float x = YYGetFloat(arg, 0);
    if (x < -1.0f || x > 1.0f)
    {
        Error_Show_Action("Error in function arcsin().", false);
    }
    else
    {
        float v = asinf(x);
        Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
    }
}

void F_DArcSin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float x = YYGetFloat(arg, 0);
    if (x < -1.0f || x > 1.0f)
    {
        Error_Show_Action("Error in function arcsin().", false);
    }
    else
    {
        float v = (asinf(x) * 180.0f) / kPiF;
        Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
    }
}

void F_ArcCos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    float x = YYGetFloat(arg, 0);
    if (x < -1.0f || x > 1.0f)
    {
        Error_Show_Action("Error in function arccos().", false);
    }
    else
    {
        float v = acosf(x);
        Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
    }
}

void F_DArcCos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    float x = YYGetFloat(arg, 0);
    if (x < -1.0f || x > 1.0f)
    {
        Error_Show_Action("Error in function arccos().", false);
    }
    else
    {
        float v = (acosf(x) * 180.0f) / kPiF;
        Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
    }
}

void F_ArcTan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float v = atanf(YYGetFloat(arg, 0));
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

void F_DArcTan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float v = (atanf(YYGetFloat(arg, 0)) * 180.0f) / kPiF;
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

void F_ArcTan2(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float y = YYGetFloat(arg, 0);
    float x = YYGetFloat(arg, 1);
    float v = atan2f(y, x);
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

void F_DArcTan2(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float y = YYGetFloat(arg, 0);
    float x = YYGetFloat(arg, 1);
    float v = (atan2f(y, x) * 180.0f) / kPiF;
    Result.val = (fabsf(v) >= kTrigEpsF) ? (double)v : 0.0;
}

void F_DegToRad(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (YYGetReal(arg, 0) * kPiDFromF) / 180.0;
}

double YYGML_degtorad(double _val)
{
    return (_val * kPiDFromF) / 180.0;
}

void F_RadToDeg(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (YYGetReal(arg, 0) * 180.0) / kPiDFromF;
}

void F_Power(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double base = YYGetReal(arg, 0);
    double expn = YYGetReal(arg, 1);
    Result.val  = pow(base, expn);
}

void F_Logn(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double n = YYGetReal(arg, 1);
    double b = YYGetReal(arg, 0);
    Result.val = log(n) / log(b);
}

// ============================================================================
// Aggregate, Selection, Clamping & Interpolation Functions
// ============================================================================

void F_Min(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 0)
        return;

    COPY_RValue__Post(&Result, &arg[0]);
    double best = YYGetReal(arg, 0);
    for (int i = 1; i < argc; ++i)
    {
        double cur = YYGetReal(arg, i);
        if (cur < best)
        {
            best = cur;
            COPY_RValue(&Result, &arg[i]);
        }
    }
}

YYRValue& YYGML_min(YYRValue& ret, int _count, YYRValue** _args)
{
    ret.kind = VALUE_REAL;
    ret.val  = 0.0;
    if (_count == 0)
        return ret;

    COPY_RValue__Post(&ret, _args[0]);
    double best = YYGetReal(_args[0], 0);
    for (int i = 1; i < _count; ++i)
    {
        double cur = YYGetReal(_args[i], 0);
        if (cur < best)
        {
            best = cur;
            COPY_RValue(&ret, _args[i]);
        }
    }
    return ret;
}

void F_Max(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 0)
        return;

    COPY_RValue__Post(&Result, &arg[0]);
    double best = YYGetReal(arg, 0);
    for (int i = 1; i < argc; ++i)
    {
        double cur = YYGetReal(arg, i);
        if (cur > best)
        {
            best = cur;
            COPY_RValue(&Result, &arg[i]);
        }
    }
}

YYRValue& YYGML_max(YYRValue& ret, int _count, YYRValue** _args)
{
    ret.kind = VALUE_REAL;
    ret.val  = 0.0;
    if (_count == 0)
        return ret;

    COPY_RValue__Post(&ret, _args[0]);
    double best = YYGetReal(_args[0], 0);
    for (int i = 1; i < _count; ++i)
    {
        double cur = YYGetReal(_args[i], 0);
        if (cur > best)
        {
            best = cur;
            COPY_RValue(&ret, _args[i]);
        }
    }
    return ret;
}

void F_Min3(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    F_Min(Result, selfinst, otherinst, argc, arg);
}

void F_Max3(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    F_Max(Result, selfinst, otherinst, argc, arg);
}

void F_Mean(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 0)
        return;

    double sum = 0.0;
    for (int i = 0; i < argc; ++i)
    {
        sum += YYGetReal(arg, i);
    }
    Result.kind = VALUE_REAL;
    Result.val  = sum / (double)argc;
}

int FUNC_double_sort(const void* _p1, const void* _p2)
{
    double diff = *(const double*)_p1 - *(const double*)_p2;
    if (diff == 0.0)
        return 0;
    return (diff < 0.0) ? -1 : 1;
}

void F_Median(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc <= 0)
        return;

    double* pVals = (double*)alloca((size_t)argc * sizeof(double));
    for (int i = 0; i < argc; ++i)
    {
        pVals[i] = YYGetReal(arg, i);
    }
    qsort(pVals, (size_t)argc, sizeof(double), FUNC_double_sort);
    Result.val = pVals[argc / 2];
}

void F_Choose(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 0)
        return;

    int rnd = (int)floorf((float)YYRandom(argc));
    if (rnd >= argc)
        rnd = argc - 1;
    COPY_RValue(&Result, &arg[rnd]);
}

YYRValue& YYGML_choose(YYRValue& ret, int _count, YYRValue** _args)
{
    int       rnd  = (int)floorf((float)YYRandom(_count));
    YYRValue* pArg = _args[rnd];
    COPY_RValue(&ret, pArg);
    return ret;
}

void F_Clamp(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double val  = YYGetReal(arg, 0);
    double minv = YYGetReal(arg, 1);
    double maxv = YYGetReal(arg, 2);
    double tmp  = (val > minv) ? val : minv;
    Result.val  = (tmp < maxv) ? tmp : maxv;
}

void F_Lerp(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double a = YYGetReal(arg, 0);
    double b = YYGetReal(arg, 1);
    double t = YYGetReal(arg, 2);
    Result.val = a + (b - a) * t;
}

// ============================================================================
// Type Conversion & String Manipulation Functions
// ============================================================================

String UTF8ToASCII(String _pStr)
{
    if (_pStr == NULL || *_pStr == '\0')
        return NULL;

    int len = utf8_strlen(_pStr);
    char* pOut = (char*)MemoryManager::Alloc((size_t)(len + 1), __FILE__, __LINE__, true);
    char* pDest = pOut;
    const char* pSrc = _pStr;
    while (*pSrc != '\0')
    {
        yywchar ch = utf8_extract_char(&pSrc);
        if (ch <= 0x7Fu)
        {
            *pDest++ = (char)ch;
        }
    }
    *pDest = '\0';
    return pOut;
}

void F_Real(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    if ((arg[0].kind & MASK_KIND_RVALUE) != VALUE_REAL)
        Result.val = REAL_RValue_Ex(&arg[0]);
    else
        Result.val = arg[0].val;
}

void F_Bool(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_BOOL;
    Result.val  = BOOL_RValue(&arg[0]) ? 1.0 : 0.0;
}

void F_String(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_STRING;
    int   maxLen   = 256;
    char* pBase    = (char*)MemoryManager::Alloc((size_t)maxLen, __FILE__, __LINE__, true);
    char* pCurrent = pBase;
    *pBase = '\0';
    STRING_RValue(&pCurrent, &pBase, &maxLen, &arg[0]);
    char* pFinal = (char*)MemoryManager::ReAlloc(pBase, (size_t)((pCurrent - pBase) + 1));
    YYCreateString(&Result, pFinal);
    MemoryManager::Free(pFinal);
}

void F_Int64(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_INT64;
    Result.v64  = INT64_RValue(&arg[0]);
}

void F_Ptr(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_PTR;
    Result.ptr  = PTR_RValue(&arg[0]);
}

char* YYGML_string(const RValue& _val)
{
    int   maxLen   = 256;
    char* pBase    = (char*)MemoryManager::Alloc((size_t)maxLen, __FILE__, __LINE__, true);
    char* pCurrent = pBase;
    *pBase = '\0';
    STRING_RValue(&pCurrent, &pBase, &maxLen, &_val);
    return (char*)MemoryManager::ReAlloc(pBase, (size_t)((pCurrent - pBase) + 1));
}

void F_StringFormat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (arg[0].kind == VALUE_STRING)
    {
        YYCreateString(&Result, YYGetString(arg, 0));
    }
    else
    {
        double val = YYGetReal(arg, 0);
        int    tot = YYGetInt32(arg, 1);
        int    dec = YYGetInt32(arg, 2);
        if (tot < 0) tot = 0;
        if (dec < 0) dec = 0;

        char fmt[140];
        char out[256];
        sprintf(fmt, "%%%d.%df", tot + dec, dec);
        sprintf(out, fmt, val);
        YYCreateString(&Result, out);
    }
}

void F_Chr(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_STRING;
    int  code = YYGetInt32(arg, 0);
    char buf[4];
    if (code <= 127)
    {
        buf[0] = (char)(code & 0x7F);
        buf[1] = '\0';
    }
    else if (code <= 2047)
    {
        buf[0] = (char)((((unsigned int)code >> 6) & 0x1F) | 0xC0);
        buf[1] = (char)((code & 0x3F) | 0x80);
        buf[2] = '\0';
    }
    else
    {
        buf[0] = (char)((((unsigned int)code >> 12) & 0x0F) | 0xE0);
        buf[1] = (char)((((unsigned int)code >> 6) & 0x3F) | 0x80);
        buf[2] = (char)((code & 0x3F) | 0x80);
        buf[3] = '\0';
    }
    YYCreateString(&Result, buf);
}

void F_AnsiChar(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    char buf[2];
    buf[0] = (char)YYGetInt32(arg, 0);
    buf[1] = '\0';
    YYCreateString(&Result, buf);
}

void F_Ord(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr = YYGetString(arg, 0);
    Result.kind = VALUE_REAL;
    if (pStr != NULL && *pStr != '\0')
    {
        Result.val = (double)utf8_get_char(pStr);
    }
    else
    {
        Result.val = 0.0;
    }
}

int YYGML_ord(const char* _pStr)
{
    if (_pStr == NULL)
        return 0;
    return (int)utf8_get_char(_pStr);
}

void F_StringLength(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr = YYGetString(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = (pStr != NULL) ? (double)utf8_strlen(pStr) : 0.0;
}

void F_StringByteLength(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr = YYGetString(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = (pStr != NULL) ? (double)strlen(pStr) : 0.0;
}

int StringPos(String substring, String str)
{
    if (str == NULL || substring == NULL || *str == '\0' || *substring == '\0')
        return -1;

    int subLen = utf8_strlen(substring);
    const char* p = str;
    int pos = 0;
    while (*p != '\0')
    {
        if (utf8_strncmp(p, substring, subLen) == 0)
            return pos;

        if (*p < 0)
            p += ((*p & 0x20) != 0) ? 3 : 2;
        else
            ++p;
        ++pos;
    }
    return -1;
}

void F_StringPos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pSub = YYGetString(arg, 0);
    const char* pStr = YYGetString(arg, 1);
    Result.kind = VALUE_REAL;
    if (pSub != NULL && pStr != NULL)
    {
        int pos = StringPos(pSub, pStr);
        Result.val = (pos >= 0) ? (double)(pos + 1) : 0.0;
    }
    else
    {
        Result.val = 0.0;
    }
}

void F_StringCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr  = YYGetString(arg, 0);
    int         index = YYGetInt32(arg, 1);
    int         len   = YYGetInt32(arg, 2);

    index = (index > 0) ? (index - 1) : 0;
    if (len < 0)
        len = 0;

    if (pStr == NULL)
    {
        Result.kind       = VALUE_STRING;
        Result.pRefString = new RefString(0);
        ((char*)Result.pRefString->get())[0] = '\0';
        return;
    }

    for (int i = 0; i < index; ++i)
    {
        if (*pStr < 0)
            pStr += ((*pStr & 0x20) != 0) ? 3 : 2;
        else
            ++pStr;
    }

    const char* pEnd = pStr;
    for (int i = 0; i < len; ++i)
    {
        if (utf8_extract_char(&pEnd) == 0)
        {
            --pEnd;
            break;
        }
    }

    size_t n = (size_t)(pEnd - pStr);
    Result.kind       = VALUE_STRING;
    Result.pRefString = new RefString((int)n);
    char* pDest = (char*)Result.pRefString->get();
    memcpy(pDest, pStr, n);
    pDest[n] = '\0';
}

void F_StringCharAt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr = YYGetString(arg, 0);
    int         idx  = YYGetInt32(arg, 1) - 1;
    if (idx < 0)
        idx = 0;

    if (pStr == NULL || *pStr == '\0')
    {
        YYCreateString(&Result, "");
        return;
    }

    int len = utf8_strlen(pStr);
    if (idx >= len)
    {
        YYCreateString(&Result, "");
        return;
    }

    for (int i = 0; i < idx; ++i)
    {
        if (*pStr < 0)
            pStr += ((*pStr & 0x20) != 0) ? 3 : 2;
        else
            ++pStr;
    }

    yywchar ch = utf8_get_char(pStr);
    char  buf[4];
    char* pBuf = buf;
    utf8_add_char(&pBuf, ch);
    *pBuf = '\0';
    YYCreateString(&Result, buf);
}

void F_StringOrdAt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr = YYGetString(arg, 0);
    int         idx  = YYGetInt32(arg, 1) - 1;
    if (idx < 0)
        idx = 0;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    int len = utf8_strlen(pStr);
    if (idx < len)
    {
        yywchar ch = 0;
        for (int i = 0; i <= idx; ++i)
        {
            ch = utf8_extract_char(&pStr);
        }
        Result.val = (double)ch;
    }
}

double YYGML_StringByteAt(const char* string, int _index)
{
    int len = (int)strlen(string);
    int idx = (_index > 0) ? (_index - 1) : 0;
    if (idx >= len)
        idx = len - 1;
    return (double)(unsigned char)string[idx];
}

void F_StringByteAt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr = YYGetString(arg, 0);
    int         idx  = YYGetInt32(arg, 1);
    Result.kind = VALUE_REAL;
    Result.val  = YYGML_StringByteAt(pStr, idx);
}

void F_StringSetByteAt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr = YYGetString(arg, 0);
    int         pos  = YYGetInt32(arg, 1);
    char        byte = (char)YYGetInt32(arg, 2);

    char* pCopy = (char*)YYStrDup(pStr);
    if (pos > 0 && pos <= (int)strlen(pStr))
    {
        pCopy[pos - 1] = byte;
    }
    else
    {
        Error_Show_Action("string_set_byte_at : index beyond end of string", false);
    }
    YYCreateString(&Result, pCopy);
    YYFree(pCopy);
}

void Delete(String& S, int Index, int Count)
{
    if (S == NULL || Count <= 0)
        return;

    int srclen = utf8_strlen(S);
    int index  = Index - 1;
    if (index < 0 || index >= srclen)
        return;

    int count = Count;
    if (count > srclen - index)
        count = srclen - index;

    const char* pS = S;
    char*       pD = (char*)S;
    int         n  = index + count;
    for (int i = 0; i < n; ++i)
    {
        if (i == index)
            pD = (char*)pS;
        if (*pS < 0)
            pS += ((*pS & 0x20) != 0) ? 3 : 2;
        else
            ++pS;
    }

    for (int i = n; i < srclen; ++i)
    {
        yywchar ch = utf8_extract_char(&pS);
        utf8_add_char(&pD, ch);
    }
    *pD = '\0';
}

void F_StringDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr   = YYGetString(arg, 0);
    int         index  = YYGetInt32(arg, 1);
    int         count  = YYGetInt32(arg, 2);
    char*       pCopy  = (char*)YYStrDup(pStr);
    String      s      = pCopy;
    Delete(s, index, count);
    YYCreateString(&Result, pCopy);
    YYFree(pCopy);
}

void F_StringInsert(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pInsert   = YYGetString(arg, 0);
    const char* pOriginal = YYGetString(arg, 1);
    int         index     = YYGetInt32(arg, 2);

    int numchars1 = utf8_strlen(pOriginal);
    int numbytes0 = (int)strlen(pInsert);
    int numbytes1 = (int)strlen(pOriginal);

    int n = 0;
    if (index > 0)
    {
        n = index - 1;
        if (n > numchars1)
            n = numchars1;
    }

    int   total = numbytes0 + numbytes1 + 1;
    char* v     = new char[total];
    memset(v, 0, (size_t)total);

    char*       d  = v;
    const char* pC = pOriginal;
    for (int i = 0; i < n; ++i)
    {
        yywchar ch = utf8_extract_char(&pC);
        utf8_add_char(&d, ch);
    }

    memcpy(d, pInsert, (size_t)numbytes0);
    d += numbytes0;

    for (int i = n; i < numchars1; ++i)
    {
        yywchar ch = utf8_extract_char(&pC);
        utf8_add_char(&d, ch);
    }

    YYCreateString(&Result, v);
    delete[] v;
}

void F_StringLower(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr = YYGetString(arg, 0);
    setlocale(LC_ALL, "");

    size_t outBytes = 1;
    if (*pStr != '\0')
    {
        const char* p = pStr;
        int sum = 0;
        while (*p != '\0')
        {
            wint_t ch = (wint_t)utf8_extract_char(&p);
            if (iswupper(ch) != 0)
                ch = towlower(ch);
            sum += utf8_char_size((yywchar)ch);
        }
        outBytes = (size_t)(sum + 1);
    }

    char* pOut  = (char*)MemoryManager::Alloc(outBytes, __FILE__, __LINE__, true);
    char* pDest = pOut;
    const char* pSrc = pStr;
    while (*pSrc != '\0')
    {
        wint_t ch = (wint_t)utf8_extract_char(&pSrc);
        if (iswupper(ch) != 0)
            ch = towlower(ch);
        utf8_add_char(&pDest, (yywchar)ch);
    }
    *pDest = '\0';

    setlocale(LC_ALL, "C");
    YYCreateString(&Result, pOut);
    YYFree(pOut);
}

void F_StringUpper(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr = YYGetString(arg, 0);
    setlocale(LC_ALL, "");

    size_t outBytes = 1;
    if (*pStr != '\0')
    {
        const char* p = pStr;
        int sum = 0;
        while (*p != '\0')
        {
            wint_t ch = (wint_t)utf8_extract_char(&p);
            if (iswlower(ch) != 0)
                ch = towupper(ch);
            sum += utf8_char_size((yywchar)ch);
        }
        outBytes = (size_t)(sum + 1);
    }

    char* pOut  = (char*)MemoryManager::Alloc(outBytes, __FILE__, __LINE__, true);
    char* pDest = pOut;
    const char* pSrc = pStr;
    while (*pSrc != '\0')
    {
        wint_t ch = (wint_t)utf8_extract_char(&pSrc);
        if (iswlower(ch) != 0)
            ch = towupper(ch);
        utf8_add_char(&pDest, (yywchar)ch);
    }
    *pDest = '\0';

    setlocale(LC_ALL, "C");
    YYCreateString(&Result, pOut);
    YYFree(pOut);
}

void F_StringRepeat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr  = YYGetString(arg, 0);
    int         count = YYGetInt32(arg, 1);
    char*       out;
    if (count <= 0)
    {
        out = (char*)YYStrDup("");
    }
    else
    {
        size_t len = strlen(pStr);
        out = (char*)MemoryManager::Alloc((size_t)count * len + 1, __FILE__, __LINE__, true);
        for (int i = 0; i < count; ++i)
        {
            strcat(out, pStr);
        }
    }
    YYCreateString(&Result, out);
    YYFree(out);
}

void F_StringLetters(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr  = YYGetString(arg, 0);
    size_t      len   = strlen(pStr);
    char*       pOut  = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
    char*       pDest = pOut;
    const char* pSrc  = pStr;
    while (*pSrc != '\0')
    {
        yywchar ch = utf8_extract_char(&pSrc);
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))
        {
            *pDest++ = (char)ch;
        }
    }
    *pDest = '\0';
    YYCreateString(&Result, pOut);
    YYFree(pOut);
}

void F_StringDigits(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr  = YYGetString(arg, 0);
    size_t      len   = strlen(pStr != NULL ? pStr : "");
    char*       pOut  = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
    char*       pDest = pOut;
    const char* pSrc  = pStr;
    while (*pSrc != '\0')
    {
        yywchar ch = utf8_extract_char(&pSrc);
        if (ch >= '0' && ch <= '9')
        {
            *pDest++ = (char)ch;
        }
    }
    *pDest = '\0';
    YYCreateString(&Result, pOut);
    YYFree(pOut);
}

void F_StringLettersDigits(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pStr  = YYGetString(arg, 0);
    size_t      len   = strlen(pStr);
    char*       pOut  = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
    char*       pDest = pOut;
    const char* pSrc  = pStr;
    while (*pSrc != '\0')
    {
        yywchar ch = utf8_extract_char(&pSrc);
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))
        {
            *pDest++ = (char)ch;
        }
    }
    *pDest = '\0';
    YYCreateString(&Result, pOut);
    YYFree(pOut);
}

void String_Copy(String& Result, String str, int first, int length)
{
    MemoryManager::Free(Result);
    Result = NULL;

    int srcLen = utf8_strlen(str);
    int count  = 0;
    if (srcLen >= first)
    {
        count = length;
        if (srcLen - first <= length)
            count = srcLen - first;
    }

    size_t byteLen = strlen(str);
    char*  pOut    = (char*)MemoryManager::Alloc(byteLen + 1, __FILE__, __LINE__, true);
    Result = pOut;

    char*       pDest = pOut;
    const char* pSrc  = str;
    if (srcLen > first)
    {
        for (int i = 0; i < first; ++i)
        {
            if (*pSrc < 0)
                pSrc += ((*pSrc & 0x20) != 0) ? 3 : 2;
            else
                ++pSrc;
        }
        for (int i = 0; i < count; ++i)
        {
            yywchar ch = utf8_extract_char(&pSrc);
            utf8_add_char(&pDest, ch);
        }
    }
    *pDest = '\0';
}

void String_Add(String& _out, String _other)
{
    size_t curLen   = (_out != NULL) ? strlen(_out) : 0;
    size_t otherLen = strlen(_other);
    char*  pNew     = (char*)MemoryManager::Alloc(curLen + otherLen + 1, __FILE__, __LINE__, true);
    if (curLen > 0)
        memcpy(pNew, _out, curLen);
    memcpy(pNew + curLen, _other, otherLen);
    YYFree(_out);
    _out = pNew;
}

void StringReplace(String& Result, const String S, const String OldPattern, const String NewPattern, bool replaceall)
{
    if (S == NULL)
        return;

    String tmp       = NULL;
    String SearchStr = YYStrDup(S);
    String Patt      = YYStrDup(OldPattern);
    String NewStr    = YYStrDup(S);

    while (SearchStr != NULL && *SearchStr != '\0')
    {
        int Offset = StringPos(Patt, SearchStr);
        if (Offset < 0)
        {
            String_Add(Result, NewStr);
            break;
        }

        String_Copy(tmp, NewStr, 0, Offset);
        String_Add(Result, tmp);
        String_Add(Result, NewPattern);
        MemoryManager::Free(tmp);
        tmp = NULL;

        String_Copy(tmp, NewStr, Offset + utf8_strlen(OldPattern), 0x7FFFFFFF);
        MemoryManager::Free(NewStr);
        NewStr = (tmp != NULL) ? YYStrDup(tmp) : NULL;
        MemoryManager::Free(tmp);
        tmp = NULL;

        if (!replaceall)
        {
            String_Add(Result, NewStr);
            break;
        }

        String_Copy(tmp, SearchStr, Offset + utf8_strlen(Patt), 0x7FFFFFFF);
        MemoryManager::Free(SearchStr);
        SearchStr = (tmp != NULL) ? YYStrDup(tmp) : NULL;
        MemoryManager::Free(tmp);
        tmp = NULL;
    }

    MemoryManager::Free(tmp);
    tmp = NULL;
    MemoryManager::Free(SearchStr);
    MemoryManager::Free(Patt);
    MemoryManager::Free(NewStr);

    if (Result == NULL)
    {
        String_Add(Result, S);
    }
}

void F_StringReplace(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    String      out        = NULL;
    const char* s          = YYGetString(arg, 0);
    const char* oldPattern = YYGetString(arg, 1);
    const char* newPattern = YYGetString(arg, 2);
    StringReplace(out, s, oldPattern, newPattern, false);
    YYCreateString(&Result, out);
    YYFree(out);
}

void F_StringReplaceAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    String      out        = NULL;
    const char* s          = YYGetString(arg, 0);
    const char* oldPattern = YYGetString(arg, 1);
    const char* newPattern = YYGetString(arg, 2);
    StringReplace(out, s, oldPattern, newPattern, true);
    YYCreateString(&Result, out);
    YYFree(out);
}

void F_StringCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pSub    = YYGetString(arg, 0);
    const char* pStr    = YYGetString(arg, 1);
    const char* pStrEnd = pStr + strlen(pStr);
    int         count   = 0;

    while (pStr < pStrEnd)
    {
        pStr = utf8_strstr(pStr, pSub);
        if (pStr == NULL)
            break;
        ++count;
        ++pStr;
    }

    Result.kind = VALUE_REAL;
    Result.val  = (double)count;
}

void F_StringHashToNewline(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    char* pOriginal = NULL;
    bool  allocated = false;
    if ((arg[0].kind & MASK_KIND_RVALUE) == VALUE_STRING)
    {
        pOriginal = (char*)YYGetString(arg, 0);
    }
    else
    {
        GetTextFromArg(&arg[0], 1024, &pOriginal);
        allocated = true;
    }

    YYStrBuilder sb;
    char arr[5];
    memset(arr, 0, sizeof(arr));

    bool        fPreviousSlash = false;
    const char* pSource        = pOriginal;
    while (*pSource != '\0')
    {
        yywchar w1 = utf8_extract_char(&pSource);
        if (w1 == '#')
        {
            if (!fPreviousSlash)
            {
                char* pArr = arr;
                utf8_add_char(&pArr, '\r');
                *pArr = '\0';
                sb << arr;
                w1 = '\n';
            }
            fPreviousSlash = false;
        }
        else if (w1 == '\\')
        {
            fPreviousSlash = true;
        }
        else
        {
            fPreviousSlash = false;
        }

        char* pArr = arr;
        utf8_add_char(&pArr, w1);
        *pArr = '\0';
        sb << arr;
    }

    YYCreateString(&Result, sb.answer());
    if (allocated)
    {
        MemoryManager::Free(pOriginal);
    }
}

// ============================================================================
// Geometry, Vector, Direction, Epsilon & Introspection Functions
// ============================================================================

void F_PointDistance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float x2 = YYGetFloat(arg, 2);
    float x1 = YYGetFloat(arg, 0);
    float y2 = YYGetFloat(arg, 3);
    float y1 = YYGetFloat(arg, 1);
    float dx = x2 - x1;
    float dy = y2 - y1;
    Result.val = (double)sqrtf(dx * dx + dy * dy);
}

void F_PointDistance_3D(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float x2 = YYGetFloat(arg, 3);
    float x1 = YYGetFloat(arg, 0);
    float y2 = YYGetFloat(arg, 4);
    float y1 = YYGetFloat(arg, 1);
    float z2 = YYGetFloat(arg, 5);
    float z1 = YYGetFloat(arg, 2);
    float dx = x2 - x1;
    float dy = y2 - y1;
    float dz = z2 - z1;
    Result.val = (double)sqrtf(dx * dx + dy * dy + dz * dz);
}

void F_DotProduct(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double x1 = YYGetReal(arg, 0);
    double y1 = YYGetReal(arg, 1);
    double x2 = YYGetReal(arg, 2);
    double y2 = YYGetReal(arg, 3);
    Result.val = x1 * x2 + y1 * y2;
}

void F_DotProduct_3D(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double x1 = YYGetReal(arg, 0);
    double y1 = YYGetReal(arg, 1);
    double z1 = YYGetReal(arg, 2);
    double x2 = YYGetReal(arg, 3);
    double y2 = YYGetReal(arg, 4);
    double z2 = YYGetReal(arg, 5);
    Result.val = x1 * x2 + y1 * y2 + z1 * z2;
}

void F_DotProduct_Normalised(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    float l1 = sqrtf(x1 * x1 + y1 * y1);
    float l2 = sqrtf(x2 * x2 + y2 * y2);
    Result.val = (double)((x1 * x2 + y1 * y2) / (l1 * l2));
}

void F_DotProduct_3D_Normalised(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float z1 = YYGetFloat(arg, 2);
    float x2 = YYGetFloat(arg, 3);
    float y2 = YYGetFloat(arg, 4);
    float z2 = YYGetFloat(arg, 5);
    float l1 = sqrtf(x1 * x1 + y1 * y1 + z1 * z1);
    float l2 = sqrtf(x2 * x2 + y2 * y2 + z2 * z2);
    Result.val = (double)((x1 * x2 + y1 * y2 + z1 * z2) / (l1 * l2));
}

float YYGML_point_direction(float _x1, float _y1, float _x2, float _y2)
{
    float dx = _x2 - _x1;
    float dy = _y2 - _y1;
    if (dx == 0.0f)
    {
        if (dy > 0.0f)
            return 270.0f;
        else if (dy < 0.0f)
            return 90.0f;
        else
            return 0.0f;
    }
    else
    {
        float ang = (atan2f(dy, dx) * 180.0f) / kPiF;
        if (ang <= 0.0f)
            return -ang;
        else
            return 360.0f - ang;
    }
}

void F_PointDirection(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    Result.val = (double)YYGML_point_direction(x1, y1, x2, y2);
}

float YYGML_lengthdir_x(float _deltaX, float _deltaY)
{
    float res = _deltaX * cosf((_deltaY * kPiF) / 180.0f);
    float iptr = 0.0f;
    float frac = modff(res, &iptr);
    return (fabsf(frac) < kLenDirEps) ? iptr : res;
}

void F_LengthDirX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float len = YYGetFloat(arg, 0);
    float dir = YYGetFloat(arg, 1);
    Result.val = (double)YYGML_lengthdir_x(len, dir);
}

float YYGML_lengthdir_y(float _deltaX, float _deltaY)
{
    float res = -(_deltaX * sinf((_deltaY * kPiF) / 180.0f));
    float iptr = 0.0f;
    float frac = modff(res, &iptr);
    return (fabsf(frac) < kLenDirEps) ? iptr : res;
}

void F_LengthDirY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float len = YYGetFloat(arg, 0);
    float dir = YYGetFloat(arg, 1);
    Result.val = (double)YYGML_lengthdir_y(len, dir);
}

void F_MathSetEpsilon(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    double v = YYGetReal(arg, 0);
    if (v >= 0.0 && v < 1.0)
    {
        if (v == 0.0)
            v = 1e-11;
        g_GMLMathEpsilon = v;
        if (g_pSetLLVMVar != NULL)
        {
            YYRValue val;
            val.val = v;
            g_pSetLLVMVar(eYYVar_MathEpsilon, &val);
        }
    }
}

void F_MathGetEpsilon(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = g_GMLMathEpsilon;
}

void F_MathAngleDifference(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    float dest = YYGetFloat(arg, 0);
    float src  = YYGetFloat(arg, 1);
    Result.kind = VALUE_REAL;
    float d = fmodf(dest - src, 360.0f);
    d = fmodf(d + 540.0f, 360.0f) - 180.0f;
    Result.val = (double)d;
}

void F_Typeof(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    YYCreateString(&Result, KindName(&arg[0]));
}

// ============================================================================
// Registration (Files/Function/Function_Math.cpp:2799)
// ============================================================================

void InitMathFunctions()
{
    Function_Add("is_bool", F_IsBool, 1, false);
    Function_Add("is_real", F_IsReal, 1, false);
    Function_Add("is_string", F_IsString, 1, false);
    Function_Add("is_array", F_IsArray, 1, false);
    Function_Add("is_undefined", F_IsUndefined, 1, false);
    Function_Add("is_int32", F_IsInt32, 1, false);
    Function_Add("is_int64", F_IsInt64, 1, false);
    Function_Add("is_ptr", F_IsPtr, 1, false);
    Function_Add("is_vec3", F_IsVec3, 1, false);
    Function_Add("is_vec4", F_IsVec4, 1, false);
    Function_Add("is_matrix", F_IsMatrix, 1, false);
    Function_Add("typeof", F_Typeof, 1, false);
    Function_Add("array_length_1d", F_ArrayLength1D, 1, false);
    Function_Add("array_length_2d", F_ArrayLength2D, 2, false);
    Function_Add("array_height_2d", F_ArrayHeight2D, 1, false);
    Function_Add("array_get", F_ArrayGet, 2, false);
    Function_Add("array_set", F_ArraySet, 3, false);
    Function_Add("array_set_pre", F_ArraySetPre, 3, false);
    Function_Add("array_set_post", F_ArraySetPost, 3, false);
    Function_Add("array_get_2D", F_ArrayGet2D, 2, false);
    Function_Add("array_set_2D", F_ArraySet2D, 3, false);
    Function_Add("array_set_2D_pre", F_ArraySet2DPre, 3, false);
    Function_Add("array_set_2D_post", F_ArraySet2DPost, 3, false);
    Function_Add("array_equals", F_ArrayEquals, 2, false);
    Function_Add("array_create", F_ArrayCreate, -1, false);
    Function_Add("array_copy", F_ArrayCopy, 5, false);
    Function_Add("random", F_Random, 1, false);
    Function_Add("random_range", F_RandomRange, 2, false);
    Function_Add("irandom", F_IRandom, 1, false);
    Function_Add("irandom_range", F_IRandomRange, 2, false);
    Function_Add("random_use_old_version", F_RandomUseOldVersion, 1, false);
    Function_Add("random_set_seed", F_RandomSetSeed, 1, false);
    Function_Add("random_get_seed", F_RandomGetSeed, 0, false);
    Function_Add("randomize", F_Randomize, 0, false);
    Function_Add("randomise", F_Randomize, 0, false);
    Function_Add("abs", F_Abs, 1, false);
    Function_Add("round", F_Round, 1, false);
    Function_Add("floor", F_Floor, 1, false);
    Function_Add("ceil", F_Ceil, 1, false);
    Function_Add("sign", F_Sign, 1, false);
    Function_Add("frac", F_Frac, 1, false);
    Function_Add("sqrt", F_Sqrt, 1, false);
    Function_Add("sqr", F_Sqr, 1, false);
    Function_Add("exp", F_Exp, 1, false);
    Function_Add("ln", F_Ln, 1, false);
    Function_Add("log2", F_Log2, 1, false);
    Function_Add("log10", F_Log10, 1, false);
    Function_Add("sin", F_Sin, 1, false);
    Function_Add("cos", F_Cos, 1, false);
    Function_Add("tan", F_Tan, 1, false);
    Function_Add("arcsin", F_ArcSin, 1, false);
    Function_Add("arccos", F_ArcCos, 1, false);
    Function_Add("arctan", F_ArcTan, 1, false);
    Function_Add("arctan2", F_ArcTan2, 2, false);
    Function_Add("dsin", F_DSin, 1, false);
    Function_Add("dcos", F_DCos, 1, false);
    Function_Add("dtan", F_DTan, 1, false);
    Function_Add("darcsin", F_DArcSin, 1, false);
    Function_Add("darccos", F_DArcCos, 1, false);
    Function_Add("darctan", F_DArcTan, 1, false);
    Function_Add("darctan2", F_DArcTan2, 2, false);
    Function_Add("degtorad", F_DegToRad, 1, false);
    Function_Add("radtodeg", F_RadToDeg, 1, false);
    Function_Add("power", F_Power, 2, false);
    Function_Add("logn", F_Logn, 2, false);
    Function_Add("min", F_Min, -1, false);
    Function_Add("max", F_Max, -1, false);
    Function_Add("min3", F_Min3, 3, false);
    Function_Add("max3", F_Max3, 3, false);
    Function_Add("mean", F_Mean, -1, false);
    Function_Add("median", F_Median, -1, false);
    Function_Add("choose", F_Choose, -1, false);
    Function_Add("clamp", F_Clamp, 3, true);
    Function_Add("lerp", F_Lerp, 3, true);
    Function_Add("real", F_Real, 1, false);
    Function_Add("bool", F_Bool, 1, false);
    Function_Add("string", F_String, 1, false);
    Function_Add("int64", F_Int64, 1, false);
    Function_Add("ptr", F_Ptr, 1, false);
    Function_Add("string_format", F_StringFormat, 3, false);
    Function_Add("chr", F_Chr, 1, false);
    Function_Add("ansi_char", F_AnsiChar, 1, false);
    Function_Add("ord", F_Ord, 1, false);
    Function_Add("string_length", F_StringLength, 1, false);
    Function_Add("string_pos", F_StringPos, 2, false);
    Function_Add("string_copy", F_StringCopy, 3, false);
    Function_Add("string_char_at", F_StringCharAt, 2, false);
    Function_Add("string_ord_at", F_StringOrdAt, 2, false);
    Function_Add("string_byte_length", F_StringByteLength, 1, false);
    Function_Add("string_byte_at", F_StringByteAt, 2, false);
    Function_Add("string_set_byte_at", F_StringSetByteAt, 3, false);
    Function_Add("string_delete", F_StringDelete, 3, false);
    Function_Add("string_insert", F_StringInsert, 3, false);
    Function_Add("string_lower", F_StringLower, 1, false);
    Function_Add("string_upper", F_StringUpper, 1, false);
    Function_Add("string_repeat", F_StringRepeat, 2, false);
    Function_Add("string_letters", F_StringLetters, 1, false);
    Function_Add("string_digits", F_StringDigits, 1, false);
    Function_Add("string_lettersdigits", F_StringLettersDigits, 1, false);
    Function_Add("string_replace", F_StringReplace, 3, false);
    Function_Add("string_replace_all", F_StringReplaceAll, 3, false);
    Function_Add("string_count", F_StringCount, 2, false);
    Function_Add("string_hash_to_newline", F_StringHashToNewline, 1, false);
    Function_Add("point_distance", F_PointDistance, 4, false);
    Function_Add("point_direction", F_PointDirection, 4, false);
    Function_Add("lengthdir_x", F_LengthDirX, 2, false);
    Function_Add("lengthdir_y", F_LengthDirY, 2, false);
    Function_Add("point_distance_3d", F_PointDistance_3D, 6, false);
    Function_Add("dot_product", F_DotProduct, 4, false);
    Function_Add("dot_product_normalised", F_DotProduct_Normalised, 4, false);
    Function_Add("dot_product_normalized", F_DotProduct_Normalised, 4, false);
    Function_Add("dot_product_3d", F_DotProduct_3D, 6, false);
    Function_Add("dot_product_3d_normalised", F_DotProduct_3D_Normalised, 6, false);
    Function_Add("dot_product_3d_normalized", F_DotProduct_3D_Normalised, 6, false);
    Function_Add("math_set_epsilon", F_MathSetEpsilon, 1, false);
    Function_Add("math_get_epsilon", F_MathGetEpsilon, 0, false);
    Function_Add("angle_difference", F_MathAngleDifference, 1, false);
}
