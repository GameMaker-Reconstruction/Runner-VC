// ============================================================================
// Files/Javascript/Javascript_String.cpp
// ECMAScript 5.1 String built-in object (Section 15.5): UTF-8 / UTF-16
// conversion helpers, CCodepointIterator_UTF8, C_UTF16String, all
// String.prototype methods (charAt, charCodeAt, concat, indexOf, lastIndexOf,
// localeCompare, match, replace, search, slice, split, substring, toLowerCase,
// toUpperCase, trim), String constructor, and prototype setup.
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Variable.h"
#include "Files/Javascript/Javascript.h"
#include "Files/Javascript/PCRE/pcre.h"

// PCRE substring helpers not declared in the minimal PCRE fallback header
extern "C" {
int  pcre_get_substring(const char* subject, int* ovector, int stringcount, int stringnumber, const char** stringptr);
void pcre_free_substring(const char* stringptr);
}

// Cross-subfile declarations not in Javascript.h
extern int32         utf8_tolower(int32 c);
extern int32         utf8_toupper(int32 c);
extern const char*   utf8_strstr(const char* _pHaystack, const char* _pNeedle);
extern YYObjectBase* g_pScopeHead;
extern bool          myisinf(double v);

// ============================================================================
// Globals (Javascript_String.cpp:934)
// ============================================================================

YYObjectBase* JS_Standard_Builtin_String_Prototype = NULL;

// ============================================================================
// Internal helper: encode a Unicode codepoint to UTF-8 matching original rules
// ============================================================================

static inline void JS_EncodeUTF8Codepoint(char* _pBuf, int& _counter, int _cp)
{
    if (_cp <= 126)
    {
        _pBuf[_counter++] = (char)_cp;
    }
    else if (_cp <= 2046)
    {
        _pBuf[_counter]     = (char)((((unsigned int)_cp >> 6) & 0x1F) | 0xC0);
        _pBuf[_counter + 1] = (char)((_cp & 0x3F) | 0x80);
        _counter += 2;
    }
    else if (_cp <= 65534)
    {
        _pBuf[_counter]     = (char)((((unsigned int)_cp >> 12) & 0x0F) | 0xE0);
        _pBuf[_counter + 1] = (char)((((unsigned int)_cp >> 6) & 0x3F) | 0x80);
        _pBuf[_counter + 2] = (char)((_cp & 0x3F) | 0x80);
        _counter += 3;
    }
    else if (_cp <= 2097150)
    {
        _pBuf[_counter]     = (char)((((unsigned int)_cp >> 18) & 0x0E) | 0xF0);
        _pBuf[_counter + 1] = (char)((((unsigned int)_cp >> 12) & 0x3F) | 0x80);
        _pBuf[_counter + 2] = (char)((((unsigned int)_cp >> 6) & 0x3F) | 0x80);
        _pBuf[_counter + 3] = (char)((_cp & 0x3F) | 0x80);
        _counter += 4;
    }
}

// ============================================================================
// Conversion and coercion helpers (Javascript_String.cpp:7-155)
// ============================================================================

void JS_ToUint16(RValue& result, RValue& input)
{
    result.kind = VALUE_REAL;
    RValue value;
    memset(&value, 0, 12);
    value.kind = VALUE_UNSET;

    F_JS_ToNumber(value, input);
    if (value.val == 0.0 || myisinf(value.val) || isnan(value.val))
    {
        result.val = 0.0;
    }
    else
    {
        result.val = (double)(uint16)(int64)value.val;
    }
}

void JS_String_fromCharCode(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    (void)self;
    (void)other;

    result.kind = VALUE_STRING;
    size_t bufSize = (size_t)((6 * argc) | 1);
    char* pBuf = (char*)alloca(bufSize);
    memset(pBuf, 0, bufSize);

    int counter = 0;
    for (int i = 0; i < argc; ++i)
    {
        bool firstUnit = true;
        int codepoint = 0;

        while (i < argc)
        {
            RValue rvU16;
            JS_ToUint16(rvU16, arg[i]);
            double val = rvU16.val;

            if (val <= 55295.0)
            {
                codepoint = (int)val;
                break;
            }
            int u = (int)val;
            if (val > 57344.0 && val <= 65535.0)
            {
                codepoint = u;
                break;
            }
            if ((u & 0x0400) != 0)
            {
                // Low surrogate (0xDC00..0xDFFF)
                if (firstUnit)
                {
                    codepoint = u;
                }
                else
                {
                    codepoint |= (u - 0xDC00);
                }
                break;
            }
            // High surrogate (0xD800..0xDBFF)
            if (i + 1 == argc)
            {
                codepoint = u;
                break;
            }
            codepoint = ((u - 0xD800) << 10) + 0x10000;
            firstUnit = false;
            ++i;
        }

        JS_EncodeUTF8Codepoint(pBuf, counter, codepoint);
    }

    YYCreateString(&result, pBuf);
}

void JS_String_prototype_toString(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    if (strcmp(_self->m_class, "String") == 0)
    {
        RValue* pVal = _self->FindValue("[[PrimitiveValue]]");
        YYCreateString(&result, YYGetString(pVal, 0));
    }
    else
    {
        JSThrowTypeError("NoMessage");
    }
}

EJSRetVal JS_CheckObjectCoercible(RValue& rv)
{
    switch (rv.kind & MASK_KIND_RVALUE)
    {
        case VALUE_REAL:
        case VALUE_STRING:
        case VALUE_OBJECT:
        case VALUE_INT32:
        case VALUE_INT64:
            return EJSRV_OKAY;
        default:
            return EJSRV_TYPE_ERROR;
    }
}

// ============================================================================
// CCodepointIterator_UTF8 methods (declared in Javascript.h, defined here)
// ============================================================================

CCodepointIterator_UTF8::CCodepointIterator_UTF8(const char* _pInput)
{
    m_input = _pInput;
    m_pos = _pInput;
    len = strlen(_pInput);
}

void CCodepointIterator_UTF8::Reset()
{
    m_pos = m_input;
}

int CCodepointIterator_UTF8::GetNext()
{
    const char* p = m_pos;
    int result = *p;
    if ((result & 0x80) == 0)
    {
        m_pos = p + 1;
    }
    else if ((result & 0x10) != 0)
    {
        result = ((result & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
        m_pos = p + 4;
    }
    else if ((result & 0x20) != 0)
    {
        result = ((result & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        m_pos = p + 3;
    }
    else
    {
        result = ((result & 0x1F) << 6) | (p[1] & 0x3F);
        m_pos = p + 2;
    }
    return result;
}

// ============================================================================
// UTF-16 indexing and character accessors (Javascript_String.cpp:201-338)
// ============================================================================

int CodepointToUTF16(int codepoint, uint16& one, uint16& two)
{
    if (codepoint > 0xFFFF)
    {
        uint32 adj = (uint32)(codepoint - 0x10000);
        one = (uint16)(((adj >> 10) & 0x3FF) | 0xD800);
        two = (uint16)((adj & 0x3FF) | 0xDC00);
        return 2;
    }
    one = (uint16)codepoint;
    return 1;
}

uint16 UTF8_get_U16_at_pos(RValue& input, int _pos)
{
    CCodepointIterator_UTF8 it(input.GetString());
    int idx = 0;
    for (;;)
    {
        int cp = it.GetNext();
        if (cp == 0)
            return 0;

        uint16 u1 = 0;
        uint16 u2 = 0;
        int n = CodepointToUTF16(cp, u1, u2);
        if (idx == _pos)
            return u1;
        if (n == 2 && idx + 1 == _pos)
            return u2;
        idx += n;
    }
}

void JS_String_prototype_charAt(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    if (F_JS_ToString(rvStr, &rvSelf) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    int pos = (argc > 0) ? (int)F_JS_ToInteger(arg[0]) : 0;
    RValue rvChar;
    rvChar.kind = VALUE_REAL;
    rvChar.val = (double)UTF8_get_U16_at_pos(rvStr, pos);
    JS_String_fromCharCode(result, _self, other, 1, &rvChar);
}

void JS_String_prototype_charCodeAt(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    if (F_JS_ToString(rvStr, &rvSelf) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    int pos = (argc > 0) ? (int)F_JS_ToInteger(arg[0]) : 0;
    result.kind = VALUE_REAL;
    result.val = (double)UTF8_get_U16_at_pos(rvStr, pos);
}

void JS_String_prototype_concat(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    F_JS_ToString(rvStr, &rvSelf);

    const char* pSelfStr = rvStr.GetString();
    size_t totalLen = strlen(pSelfStr);
    for (int i = 0; i < argc; ++i)
    {
        totalLen += strlen(arg[i].GetString());
    }

    char* pBuf = (char*)MemoryManager::Alloc(totalLen + 1, __FILE__, __LINE__, true);
    pBuf[0] = '\0';
    strcpy(pBuf, pSelfStr);
    for (int i = 0; i < argc; ++i)
    {
        strcat(pBuf, arg[i].GetString());
    }

    FREE_RValue(&rvStr);
    YYCreateString(&result, pBuf);
}

// ============================================================================
// C_UTF16String (Javascript_String.cpp:339, sizeof == 12)
// ============================================================================

class C_UTF16String : public COwnedObject
{
public:
    /* +0x0004 */ uint16* m_value;
    /* +0x0008 */ int     m_len;

    C_UTF16String(const char* str)
    {
        CCodepointIterator_UTF8 it(str);
        int len = 0;
        for (;;)
        {
            int cp = it.GetNext();
            if (cp == 0)
                break;
            len += (cp > 0xFFFF) ? 2 : 1;
        }
        m_len = len;
        size_t bytes = (size_t)len * sizeof(uint16);
        m_value = (uint16*)MemoryManager::Alloc(bytes, __FILE__, __LINE__, true);
        memset(m_value, 0, bytes);

        it.Reset();
        int idx = 0;
        for (;;)
        {
            int cp = it.GetNext();
            if (cp == 0)
                break;
            if (cp <= 0xFFFF)
            {
                m_value[idx++] = (uint16)cp;
            }
            else
            {
                uint32 adj = (uint32)(cp - 0x10000);
                m_value[idx]     = (uint16)(((adj >> 10) & 0x3FF) | 0xD800);
                m_value[idx + 1] = (uint16)((adj & 0x3FF) | 0xDC00);
                idx += 2;
            }
        }
    }

    C_UTF16String(uint16* _pValue, int _len)
    {
        m_value = _pValue;
        m_len = _len;
    }

    virtual ~C_UTF16String()
    {
        if (m_value != NULL)
        {
            MemoryManager::Free(m_value);
        }
    }

    void ToUTF8(RValue& output, int start, int len)
    {
        size_t bufSize = (size_t)((6 * len) | 1);
        char* pBuf = (char*)alloca(bufSize);
        memset(pBuf, 0, bufSize);

        int end = start + len;
        int counter = 0;
        for (int i = start; i < end; ++i)
        {
            bool firstUnit = true;
            int codepoint = 0;
            while (i < end)
            {
                uint16 u = m_value[i];
                if (u <= 0xD7FFU)
                {
                    codepoint = (int)u;
                    break;
                }
                if (u > 0xE000U)
                {
                    codepoint = (int)u;
                    break;
                }
                if ((u & 0x0400U) != 0)
                {
                    if (firstUnit)
                        codepoint = (int)u;
                    else
                        codepoint |= ((int)u - 0xDC00);
                    break;
                }
                if (i + 1 == end)
                {
                    codepoint = (int)u;
                    break;
                }
                codepoint = (((int)u - 0xD800) << 10) + 0x10000;
                firstUnit = false;
                ++i;
            }

            JS_EncodeUTF8Codepoint(pBuf, counter, codepoint);
        }

        YYCreateString(&output, pBuf);
    }

    int IndexOf(C_UTF16String* _pSearch, int _pos)
    {
        if (_pos < 0)
            _pos = 0;
        if (_pos > m_len)
            _pos = m_len;
        if (_pSearch->m_len == 0)
            return _pos;
        if (_pos < m_len)
        {
            size_t cmpBytes = (size_t)_pSearch->m_len * sizeof(uint16);
            for (int k = _pos; k < m_len; ++k)
            {
                if (memcmp(&m_value[k], _pSearch->m_value, cmpBytes) == 0)
                    return k;
            }
        }
        return -1;
    }
};

YY_LAYOUT_ASSERT(sizeof(C_UTF16String) == 12, "C_UTF16String size mismatch");
YY_LAYOUT_ASSERT(offsetof(C_UTF16String, m_value) == 0x04, "C_UTF16String::m_value offset mismatch");
YY_LAYOUT_ASSERT(offsetof(C_UTF16String, m_len)   == 0x08, "C_UTF16String::m_len offset mismatch");

// ============================================================================
// String.prototype search/slice/case/trim methods (Javascript_String.cpp:507-883)
// ============================================================================

void JS_String_prototype_indexOf(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    F_JS_ToString(rvStr, &rvSelf);
    C_UTF16String str16(rvStr.GetString());

    RValue rvSearch;
    memset(&rvSearch, 0, 12);
    rvSearch.kind = VALUE_UNSET;
    if (argc >= 1)
    {
        F_JS_ToString(rvSearch, &arg[0]);
    }
    else
    {
        RValue rvUndef;
        memset(&rvUndef, 0, 12);
        rvUndef.kind = VALUE_UNDEFINED;
        F_JS_ToString(rvSearch, &rvUndef);
    }
    C_UTF16String search16(rvSearch.GetString());

    int pos = (argc >= 2) ? (int)F_JS_ToInteger(arg[1]) : 0;
    result.val = (double)str16.IndexOf(&search16, pos);
    result.kind = VALUE_REAL;

    FREE_RValue(&rvStr);
    FREE_RValue(&rvSearch);
}

void JS_String_prototype_lastIndexOf(RValue& Result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    F_JS_ToString(rvStr, &rvSelf);
    C_UTF16String str16(rvStr.GetString());

    RValue rvSearch;
    memset(&rvSearch, 0, 12);
    rvSearch.kind = VALUE_UNSET;
    if (argc >= 1)
    {
        F_JS_ToString(rvSearch, &arg[0]);
    }
    else
    {
        RValue rvUndef;
        memset(&rvUndef, 0, 12);
        rvUndef.kind = VALUE_UNDEFINED;
        F_JS_ToString(rvSearch, &rvUndef);
    }
    C_UTF16String search16(rvSearch.GetString());

    int pos = (argc >= 2) ? (int)F_JS_ToInteger(arg[1]) : str16.m_len;
    int start = str16.m_len - search16.m_len;
    if (pos < start)
        start = pos;

    if (start >= 0)
    {
        size_t cmpBytes = (size_t)search16.m_len * sizeof(uint16);
        for (int k = start; k >= 0; --k)
        {
            if (memcmp(&str16.m_value[k], search16.m_value, cmpBytes) == 0)
            {
                Result.val = (double)k;
                break;
            }
        }
    }

    FREE_RValue(&rvStr);
    FREE_RValue(&rvSearch);
}

void JS_String_prototype_localeCompare(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    F_JS_ToString(rvStr, &rvSelf);

    RValue rvOther;
    memset(&rvOther, 0, 12);
    rvOther.kind = VALUE_UNSET;
    if (argc >= 1)
    {
        F_JS_ToString(rvOther, &arg[0]);
    }
    else
    {
        RValue rvUndef;
        memset(&rvUndef, 0, 12);
        rvUndef.kind = VALUE_UNDEFINED;
        F_JS_ToString(rvOther, &rvUndef);
    }

    result.kind = VALUE_REAL;
    result.val = (double)strcmp(rvStr.GetString(), rvOther.GetString());
}

void JS_String_prototype_slice(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    F_JS_ToString(rvStr, &rvSelf);
    C_UTF16String str16(rvStr.GetString());

    int len = str16.m_len;
    int start = (argc >= 1) ? (int)F_JS_ToInteger(arg[0]) : 0;
    int end = (argc >= 2 && arg[1].kind != VALUE_UNDEFINED) ? (int)F_JS_ToInteger(arg[1]) : len;

    if (start < 0)
    {
        start += len;
        if (start < 0)
            start = 0;
    }
    else if (start > len)
    {
        start = len;
    }

    if (end < 0)
    {
        end += len;
        if (end < 0)
            end = 0;
    }
    else if (end > len)
    {
        end = len;
    }

    int span = end - start;
    if (span < 0)
        span = 0;

    str16.ToUTF8(result, start, span);
}

void JS_String_prototype_substring(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    F_JS_ToString(rvStr, &rvSelf);
    C_UTF16String str16(rvStr.GetString());

    int len = str16.m_len;
    int intStart = (argc >= 1) ? (int)F_JS_ToInteger(arg[0]) : 0;
    int intEnd = (argc >= 2 && arg[1].kind != VALUE_UNDEFINED) ? (int)F_JS_ToInteger(arg[1]) : len;

    if (intStart < 0)
        intStart = 0;
    if (intStart > len)
        intStart = len;
    if (intEnd < 0)
        intEnd = 0;
    if (intEnd > len)
        intEnd = len;

    int from = (intStart < intEnd) ? intStart : intEnd;
    int to   = (intStart > intEnd) ? intStart : intEnd;
    str16.ToUTF8(result, from, to - from);
}

void JS_String_prototype_toLowerCase(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    F_JS_ToString(rvStr, &rvSelf);

    const char* pStr = rvStr.GetString();
    size_t bufSize = 4 * strlen(pStr) + 1;
    char* pBuf = (char*)alloca(bufSize);
    memset(pBuf, 0, bufSize);

    CCodepointIterator_UTF8 it(pStr);
    int counter = 0;
    for (;;)
    {
        int cp = it.GetNext();
        if (cp == 0)
            break;
        cp = utf8_tolower(cp);
        JS_EncodeUTF8Codepoint(pBuf, counter, cp);
    }

    YYCreateString(&result, pBuf);
}

void JS_String_prototype_toUpperCase(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    F_JS_ToString(rvStr, &rvSelf);

    const char* pStr = rvStr.GetString();
    size_t bufSize = 4 * strlen(pStr) + 1;
    char* pBuf = (char*)alloca(bufSize);
    memset(pBuf, 0, bufSize);

    CCodepointIterator_UTF8 it(pStr);
    int counter = 0;
    for (;;)
    {
        int cp = it.GetNext();
        if (cp == 0)
            break;
        cp = utf8_toupper(cp);
        JS_EncodeUTF8Codepoint(pBuf, counter, cp);
    }

    YYCreateString(&result, pBuf);
}

bool JS_isWhitespace(int codepoint)
{
    switch (codepoint)
    {
        case '\t':   // 0x0009
        case '\n':   // 0x000A
        case '\f':   // 0x000C
        case '\r':   // 0x000D
        case ' ':    // 0x0020
        case 0x00A0: // NBSP
        case 0x2028: // Line separator
        case 0x2029: // Paragraph separator
            return true;
        default:
            return false;
    }
}

void JS_String_prototype_trim(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)other;
    (void)argc;
    (void)arg;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    F_JS_ToString(rvStr, &rvSelf);

    const char* pStr = rvStr.GetString();
    size_t bufSize = 4 * strlen(pStr) + 1;
    char* pBuf = (char*)alloca(bufSize);
    memset(pBuf, 0, bufSize);

    CCodepointIterator_UTF8 it(pStr);
    bool seenNonWs = false;
    int lastNonWsEnd = 0;
    int counter = 0;

    for (;;)
    {
        int cp = it.GetNext();
        if (cp == 0)
            break;

        bool isWs = JS_isWhitespace(cp);
        if (!seenNonWs && isWs)
            continue;

        seenNonWs = true;
        JS_EncodeUTF8Codepoint(pBuf, counter, cp);
        if (!isWs)
        {
            lastNonWsEnd = counter;
        }
    }

    if (counter > lastNonWsEnd)
    {
        pBuf[lastNonWsEnd] = '\0';
    }

    YYCreateString(&result, pBuf);
}

// ============================================================================
// String own-property lookup & constructors (Javascript_String.cpp:884-1012)
// ============================================================================

void JS_String_GetOwnProperty(YYObjectBase* obj, RValue* result, const char* p)
{
    int slot = Code_Variable_Find_Slot_From_Local_Name(p);
    if (slot != -1)
    {
        RValue* pVar = obj->GetYYVar(slot);
        *result = *pVar;
        if (result->kind != VALUE_UNDEFINED && result->kind != VALUE_UNSET)
            return;
    }

    RValue rvKey;
    memset(&rvKey, 0, 12);
    rvKey.kind = VALUE_UNDEFINED;
    YYCreateString(&rvKey, p);
    int idx = (int)F_JS_ToInteger(rvKey);
    FREE_RValue(&rvKey);

    RValue rvAbs;
    rvAbs.kind = VALUE_REAL;
    rvAbs.val = (double)((idx < 0) ? -idx : idx);

    RValue rvIdxStr;
    memset(&rvIdxStr, 0, 12);
    rvIdxStr.kind = VALUE_UNSET;
    F_JS_ToString(rvIdxStr, &rvAbs);

    if (strcmp(rvIdxStr.GetString(), p) == 0)
    {
        FREE_RValue(&rvIdxStr);
        C_UTF16String* pUtf16 = (C_UTF16String*)obj->FindValue("[[PrimitiveValue_UTF16]]")->ptr;
        if (idx >= pUtf16->m_len)
        {
            result->kind = VALUE_UNDEFINED;
        }
        else
        {
            RValue rvArg;
            rvArg.kind = VALUE_REAL;
            rvArg.val = (double)idx;
            JS_String_prototype_charAt(*result, (CInstance*)obj, NULL, 1, &rvArg);
            result->flags = ERV_Enumerable;
        }
    }
    else
    {
        result->kind = VALUE_UNSET;
        FREE_RValue(&rvIdxStr);
    }
}

void JS_String(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    (void)self;
    (void)other;

    YYSetInstance(&result);
    YYObjectBase* pObj = result.pObj;
    pObj->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pObj, g_YYJSStandardBuiltInObjectPrototype);
    pObj->m_class = "Object";
    pObj->m_flags |= EOBF_EXTENSIBLE;
    pObj->m_getOwnProperty = JS_DefaultGetOwnProperty;
    pObj->m_deleteProperty = JS_DeleteProperty;
    pObj->m_defineOwnProperty = JS_DefineOwnProperty_Internal;

    pObj->m_class = "String";
    pObj->m_prototype = JS_Standard_Builtin_String_Prototype;
    DeterminePotentialRoot(pObj, JS_Standard_Builtin_String_Prototype);
    pObj->m_flags |= EOBF_EXTENSIBLE;
    pObj->m_getOwnProperty = JS_String_GetOwnProperty;

    if (argc != 0)
    {
        RValue rvStr;
        memset(&rvStr, 0, 12);
        rvStr.kind = VALUE_UNSET;
        EJSRetVal ret = F_JS_ToString(rvStr, &arg[0]);
        if (ret == EJSRV_PROPOGATE_EXCEPTION)
            return;
        if (ret == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("Could not convert argument to a string in new String");
            return;
        }

        const char* pStr = rvStr.GetString();
        pObj->Add("[[PrimitiveValue]]", pStr, 0);

        C_UTF16String* pUtf16 = new C_UTF16String(pStr);
        pObj->Add("[[PrimitiveValue_UTF16]]", (void*)pUtf16, ERV_Owned);

        for (int i = 0; i < pUtf16->m_len; ++i)
        {
            char keyBuf[64];
            sprintf(keyBuf, "%d", i);
            RValue rvUndef;
            rvUndef.kind = VALUE_UNDEFINED;
            pObj->Add(keyBuf, rvUndef, ERV_Enumerable | ERV_Configurable | ERV_Writable);
        }

        pObj->Add("length", pUtf16->m_len, 0);
        FREE_RValue(&rvStr);
    }
    else
    {
        RValue rvEmpty;
        memset(&rvEmpty, 0, 12);
        rvEmpty.kind = VALUE_UNSET;
        YYCreateString(&rvEmpty, "");
        pObj->Add("[[PrimitiveValue]]", rvEmpty, 0);

        C_UTF16String* pUtf16 = new C_UTF16String(rvEmpty.GetString());
        pObj->Add("[[PrimitiveValue_UTF16]]", (void*)pUtf16, ERV_Owned);
        pObj->Add("length", 0, 0);
        FREE_RValue(&rvEmpty);
    }
}

void F_JSStringCall(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    (void)self;
    (void)other;

    if (argc != 0 && arg[0].kind != VALUE_UNSET)
    {
        if (F_JS_ToString(result, &arg[0]) == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("NoMessage");
        }
    }
    else
    {
        YYCreateString(&result, "");
    }
}

// ============================================================================
// String.prototype.split helpers & implementation (Javascript_String.cpp:1013)
// ============================================================================

struct SMatchState
{
    /* +0x0000 */ int   endIndex;
    /* +0x0004 */ void* captures;

    SMatchState(int _endIndex, void* _captures)
        : endIndex(_endIndex), captures(_captures)
    {
    }
};

YY_LAYOUT_ASSERT(sizeof(SMatchState) == 8, "SMatchState size mismatch");

SMatchState* JS_SplitMatch(const char* S, int q, const char* R)
{
    size_t r = strlen(R);
    size_t s = strlen(S);
    if ((size_t)q + r > s)
        return NULL;

    for (size_t i = 0; i < r; ++i)
    {
        if (S[q + i] != R[i])
            return NULL;
    }
    return new SMatchState(q + (int)r, NULL);
}

void JS_String_prototype_split_RegEx(
    RValue& result,
    YYObjectBase* _pRegEx,
    const char* _pString,
    int _limit,
    int _lengthString,
    RValue* _pS)
{
    int subStrVec[100];

    if (_lengthString == 0)
    {
        if (pcre_exec(_pRegEx->m_pcre, _pRegEx->m_pcreExtra, _pString, 0, 0, 0, subStrVec, 100) > 0)
        {
            JS_Array_Put(result.pObj, _pS, "0");
        }
        return;
    }

    YYStrBuilder builder;
    int p = 0;
    int q = 0;
    int lengthA = 0;

    for (;;)
    {
        int rc = 0;
        bool matched = false;
        while (q < _lengthString)
        {
            rc = pcre_exec(_pRegEx->m_pcre, _pRegEx->m_pcreExtra, _pString, _lengthString, q, 0, subStrVec, 100);
            if (rc > 0 && subStrVec[1] != p)
            {
                matched = true;
                break;
            }
            ++q;
        }

        if (!matched)
        {
            builder.reset();
            for (int i = p; i < _lengthString; ++i)
            {
                builder << _pString[i];
            }
            RValue rvElem;
            memset(&rvElem, 0, 12);
            rvElem.kind = VALUE_UNSET;
            YYCreateString(&rvElem, builder.answer());

            RValue rvIdx;
            rvIdx.kind = VALUE_REAL;
            rvIdx.val = (double)lengthA;
            JSArrayPut(&result, &rvIdx, &rvElem);
            return;
        }

        int matchStart = subStrVec[0];
        int matchEnd   = subStrVec[1];

        builder.reset();
        for (int i = p; i < matchStart; ++i)
        {
            builder << _pString[i];
        }
        RValue rvElem;
        memset(&rvElem, 0, 12);
        rvElem.kind = VALUE_UNSET;
        YYCreateString(&rvElem, builder.answer());

        RValue rvIdx;
        rvIdx.kind = VALUE_REAL;
        rvIdx.val = (double)lengthA;
        JSArrayPut(&result, &rvIdx, &rvElem);

        ++lengthA;
        if (lengthA == _limit)
            return;

        for (int c = 1; c < rc; ++c)
        {
            const char* pCap = NULL;
            pcre_get_substring(_pString, subStrVec, rc, c, &pCap);

            RValue rvCap;
            memset(&rvCap, 0, 12);
            rvCap.kind = VALUE_UNSET;
            if (pCap != NULL)
            {
                YYCreateString(&rvCap, pCap);
            }
            else
            {
                rvCap.kind = VALUE_UNDEFINED;
            }

            RValue rvCapIdx;
            rvCapIdx.kind = VALUE_REAL;
            rvCapIdx.val = (double)lengthA;
            JSArrayPut(&result, &rvCapIdx, &rvCap);

            pcre_free_substring(pCap);

            ++lengthA;
            if (lengthA == _limit)
                return;
        }

        p = matchEnd;
        q = matchEnd;
        if (p == _lengthString)
        {
            builder.reset();
            RValue rvTail;
            memset(&rvTail, 0, 12);
            rvTail.kind = VALUE_UNSET;
            YYCreateString(&rvTail, builder.answer());

            RValue rvTailIdx;
            rvTailIdx.kind = VALUE_REAL;
            rvTailIdx.val = (double)lengthA;
            JSArrayPut(&result, &rvTailIdx, &rvTail);
            return;
        }
    }
}

static int JS_GetArrayLength(YYObjectBase* _pArr)
{
    if (_pArr != NULL && strcmp(_pArr->m_class, "Array") == 0)
    {
        RValue* pInner = _pArr->GetYYVar(1);
        if (pInner != NULL && pInner->kind == VALUE_OBJECT && pInner->pObj != NULL)
        {
            return (int)pInner->pObj->m_nvars;
        }
    }
    return 0;
}

void JS_String_prototype_split(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvS;
    memset(&rvS, 0, 12);
    rvS.kind = VALUE_UNSET;
    EJSRetVal ret = F_JS_ToString(rvS, &rvSelf);
    if (ret == EJSRV_PROPOGATE_EXCEPTION)
        return;
    if (ret == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    F_JSNewArray_NoArguments(result, _self, other, 0, NULL);

    int lim = -1;
    if (argc >= 2 && arg[1].kind != VALUE_UNDEFINED)
    {
        RValue rvLim;
        memset(&rvLim, 0, 12);
        rvLim.kind = VALUE_UNSET;
        if (F_JS_ToUint32(rvLim, arg[1]) != EJSRV_OKAY)
        {
            FREE_RValue(&rvLim);
            lim = 0;
        }
        else
        {
            lim = (int)(uint32)rvLim.val;
        }
    }

    const char* pS = rvS.GetString();
    int s = (int)strlen(pS);

    RValue rvR;
    memset(&rvR, 0, 12);
    rvR.kind = VALUE_UNSET;

    if (argc == 0 || arg[0].kind == VALUE_UNDEFINED)
    {
        JS_Array_Put(result.pObj, &rvS, "0");
        return;
    }

    bool isRegExp = false;
    if ((arg[0].kind & MASK_KIND_RVALUE) == VALUE_OBJECT &&
        arg[0].pObj != NULL &&
        strcmp(arg[0].pObj->m_class, "RegExp") == 0)
    {
        isRegExp = true;
    }
    else
    {
        EJSRetVal rRet = F_JS_ToString(rvR, &arg[0]);
        if (rRet == EJSRV_PROPOGATE_EXCEPTION)
            return;
        if (rRet == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("NoMessage");
            FREE_RValue(&rvS);
            return;
        }
    }

    if (lim == 0)
    {
        FREE_RValue(&rvR);
        FREE_RValue(&rvS);
        return;
    }

    if (isRegExp)
    {
        JS_String_prototype_split_RegEx(result, arg[0].pObj, pS, lim, s, &rvS);
        FREE_RValue(&rvR);
        FREE_RValue(&rvS);
        return;
    }

    const char* pR = rvR.GetString();
    if (s == 0)
    {
        SMatchState* pZ = JS_SplitMatch(pS, 0, pR);
        if (pZ != NULL)
        {
            delete pZ;
        }
        else
        {
            JS_Array_Put(result.pObj, &rvS, "0");
        }
        FREE_RValue(&rvR);
        FREE_RValue(&rvS);
        return;
    }

    int lengthA = 0;
    int p = 0;
    int q = 0;

    while (q != s)
    {
        SMatchState* pZ = JS_SplitMatch(pS, q, pR);
        if (pZ == NULL)
        {
            ++q;
            continue;
        }

        int e = pZ->endIndex;
        delete pZ;

        if (e == p)
        {
            ++q;
            continue;
        }

        int subLen = q - p;
        char* pSub = (char*)alloca((size_t)subLen + 1);
        memset(pSub, 0, (size_t)subLen + 1);
        strncpy(pSub, &pS[p], (size_t)subLen);

        RValue rvSub;
        memset(&rvSub, 0, 12);
        rvSub.kind = VALUE_UNSET;
        YYCreateString(&rvSub, pSub);

        char keyBuf[128];
        _itoa(JS_GetArrayLength(result.pObj), keyBuf, 10);
        JS_Array_Put(result.pObj, &rvSub, keyBuf);
        FREE_RValue(&rvSub);

        ++lengthA;
        if (lengthA == lim)
        {
            FREE_RValue(&rvR);
            FREE_RValue(&rvS);
            return;
        }

        p = e;
        q = p;
    }

    int tailLen = s - p;
    char* pTail = (char*)alloca((size_t)tailLen + 1);
    memset(pTail, 0, (size_t)tailLen + 1);
    strncpy(pTail, &pS[p], (size_t)tailLen);

    RValue rvTail;
    memset(&rvTail, 0, 12);
    rvTail.kind = VALUE_UNSET;
    YYCreateString(&rvTail, pTail);

    char keyBuf[128];
    _itoa(JS_GetArrayLength(result.pObj), keyBuf, 10);
    JS_Array_Put(result.pObj, &rvTail, keyBuf);

    FREE_RValue(&rvR);
    FREE_RValue(&rvS);
    FREE_RValue(&rvTail);
}

// ============================================================================
// RegExp replace/search/match helpers (Javascript_String.cpp:1311-1957)
// ============================================================================

struct SMatch
{
    /* +0x0000 */ int         start;
    /* +0x0004 */ int         end;
    /* +0x0008 */ const char* pMatchStr;
};

YY_LAYOUT_ASSERT(sizeof(SMatch) == 12, "SMatch size mismatch");

struct SMatches
{
    /* +0x0000 */ int     numMatches;
    /* +0x0004 */ SMatch* pMatches;
};

YY_LAYOUT_ASSERT(sizeof(SMatches) == 8, "SMatches size mismatch");

void DoReplace(
    YYStrBuilder& build,
    CInstance* _self,
    bool fIsCallable,
    RValue* _pReplaceValue,
    RValue* _pRVstring,
    int _startIndex,
    SMatches** ppMatches,
    int _numMatches,
    int _lastIndex)
{
    (void)_self;
    (void)_lastIndex;

    const char* pS = YYGetString(_pRVstring, 0);
    int lengthSourceString = (int)strlen(pS);

    if (fIsCallable)
    {
        bool firstMatch = true;
        for (int m = 0; m < _numMatches; ++m)
        {
            SMatches* pM = ppMatches[m];
            int nextMatchStart = (m + 1 < _numMatches) ? ppMatches[m + 1]->pMatches[0].start : lengthSourceString;
            int startIndex = pM->pMatches[0].start;
            int endIndex   = pM->pMatches[0].end;

            int argCount = pM->numMatches + 2;
            RValue* pArgs = (RValue*)alloca((size_t)argCount * sizeof(RValue));
            for (int c = 0; c < pM->numMatches; ++c)
            {
                memset(&pArgs[c], 0, 12);
                pArgs[c].kind = VALUE_UNSET;
                YYCreateString(&pArgs[c], pM->pMatches[c].pMatchStr);
            }
            pArgs[pM->numMatches].kind = VALUE_REAL;
            pArgs[pM->numMatches].val  = (double)startIndex;
            pArgs[pM->numMatches + 1]  = *_pRVstring;

            RValue callableResult;
            memset(&callableResult, 0, sizeof(callableResult));
            if ((_pReplaceValue->kind & MASK_KIND_RVALUE) == VALUE_OBJECT &&
                _pReplaceValue->pObj != NULL &&
                _pReplaceValue->pObj->m_kind == OBJECT_KIND_SCRIPTREF)
            {
                Call_ScriptRef(g_pScopeHead, &callableResult, (CScriptRef*)_pReplaceValue->pObj, argCount, pArgs);
            }

            for (int c = 0; c < pM->numMatches; ++c)
            {
                FREE_RValue(&pArgs[c]);
            }

            if (firstMatch)
            {
                for (int idx = _startIndex; idx < startIndex; ++idx)
                {
                    build << pS[idx];
                }
                firstMatch = false;
            }

            build << *(const YYRValue*)&callableResult;

            for (int idx = endIndex; idx < nextMatchStart; ++idx)
            {
                build << pS[idx];
            }
        }
    }
    else
    {
        YYStrBuilder replaceValue;
        replaceValue << *(const YYRValue*)_pReplaceValue;

        bool firstMatch = true;
        int curPos = _startIndex;

        for (int m = 0; m < _numMatches; ++m)
        {
            SMatches* pM = ppMatches[m];
            int nextMatchStart = (m + 1 < _numMatches) ? ppMatches[m + 1]->pMatches[0].start : lengthSourceString;
            int startIndex = pM->pMatches[0].start;
            int endIndex   = pM->pMatches[0].end;

            const char* pCur = (replaceValue.m_curr != 0) ? replaceValue.m_pBuffer : "";

            if (firstMatch)
            {
                for (int idx = curPos; idx < startIndex; ++idx)
                {
                    build << pS[idx];
                }
                firstMatch = false;
                curPos = endIndex;
            }

            while (*pCur != '\0')
            {
                if (*pCur == '$')
                {
                    ++pCur;
                    char c = *pCur;
                    switch (c)
                    {
                        case '$':
                            build << "$";
                            break;
                        case '&':
                            build << pM->pMatches[0].pMatchStr;
                            break;
                        case '`':
                            for (int idx = _startIndex; idx < startIndex; ++idx)
                            {
                                build << pS[idx];
                            }
                            break;
                        case '\'':
                            for (int idx = endIndex; idx < lengthSourceString; ++idx)
                            {
                                build << pS[idx];
                            }
                            break;
                        case '0':
                        case '1':
                        case '2':
                        case '3':
                        case '4':
                        case '5':
                        case '6':
                        case '7':
                        case '8':
                        case '9':
                        {
                            int capIdx = c - '0';
                            if (pM->numMatches >= 10)
                            {
                                unsigned int d2 = (unsigned int)(pCur[2] - '0');
                                if (d2 < 10)
                                {
                                    capIdx = (int)d2;
                                    ++pCur;
                                }
                            }
                            if (capIdx < pM->numMatches)
                            {
                                build << pM->pMatches[capIdx].pMatchStr;
                            }
                            break;
                        }
                        default:
                            build << '$';
                            build << c;
                            break;
                    }
                    ++pCur;
                }
                else
                {
                    build << *pCur;
                    ++pCur;
                }
            }

            for (int idx = endIndex; idx < nextMatchStart; ++idx)
            {
                build << pS[idx];
            }
        }
    }

    for (int m = 0; m < _numMatches; ++m)
    {
        SMatches* pM = ppMatches[m];
        for (int c = 0; c < pM->numMatches; ++c)
        {
            pcre_free_substring(pM->pMatches[c].pMatchStr);
        }
    }
}

int DoRegExpExec(
    YYObjectBase* _pRegEx,
    const char* pS,
    int lengthSourceString,
    int* pSubStrVec,
    int sizeofSubVec,
    int* pNumMatches,
    int _startIndex)
{
    RValue pValue;
    memset(&pValue, 0, sizeof(pValue));

    for (;;)
    {
        if (_startIndex < 0 || _startIndex > lengthSourceString)
        {
            pValue.kind = VALUE_REAL;
            pValue.val = 0.0;
            JS_Object_Put(_pRegEx, &pValue, "lastIndex", false);
            return -1;
        }

        int rc = pcre_exec(
            _pRegEx->m_pcre,
            _pRegEx->m_pcreExtra,
            pS,
            lengthSourceString,
            _startIndex,
            0,
            pSubStrVec,
            sizeofSubVec);

        if (rc >= 0)
        {
            int endIdx = pSubStrVec[2 * rc - 1];
            pValue.kind = VALUE_REAL;
            pValue.val = (double)endIdx;
            JS_Object_Put(_pRegEx, &pValue, "lastIndex", true);
            *pNumMatches = rc;
            return endIdx;
        }

        switch (rc)
        {
            case -6:
                dbg_csol.Output("PCRE_ERROR_NOMEMORY error\n");
                break;
            case -5:
                dbg_csol.Output("PCRE_ERROR_UNKNOWN_NODE error\n");
                break;
            case -4:
                dbg_csol.Output("PCRE_ERROR_BADMAGIC error\n");
                break;
            case -3:
                dbg_csol.Output("PCRE_ERROR_BADOPTION error\n");
                break;
            case -2:
                dbg_csol.Output("PCRE_ERROR_NULL error\n");
                break;
            case -1:
                ++_startIndex;
                break;
            default:
                dbg_csol.Output("unkown error\n");
                break;
        }
    }
}

void JS_String_prototype_replace_RegEx(
    RValue& result,
    CInstance* _self,
    CInstance* _other,
    YYObjectBase* _pRegEx,
    RValue* _pRVstring,
    RValue* _pReplaceValue)
{
    (void)_other;

    RValue global;
    memset(&global, 0, sizeof(global));
    F_JS_Object_Get(_pRegEx, &global, "global");
    bool isGlobal = YYGetBool(&global, 0);

    RValue RVreplaceValue;
    memset(&RVreplaceValue, 0, sizeof(RVreplaceValue));
    bool fIsCallable = false;

    if (JS_IsCallable(*_pReplaceValue))
    {
        RVreplaceValue = *_pReplaceValue;
        fIsCallable = true;
    }
    else
    {
        memset(&RVreplaceValue, 0, 12);
        RVreplaceValue.kind = VALUE_UNSET;
        if (F_JS_ToString(RVreplaceValue, _pReplaceValue) == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("NoMessage");
            return;
        }
        fIsCallable = false;
    }

    YYStrBuilder build;
    const char* pS = YYGetString(_pRVstring, 0);
    int lengthSourceString = (int)strlen(pS);
    int numMatches = 0;
    int capturecount = 0;
    int subStrVec[100];

    pcre_fullinfo(_pRegEx->m_pcre, _pRegEx->m_pcreExtra, PCRE_INFO_CAPTURECOUNT, &capturecount);

    if (isGlobal)
    {
        RValue lastIndexRV;
        lastIndexRV.kind = VALUE_REAL;
        lastIndexRV.val = 0.0;
        JS_Object_Put(_pRegEx, &lastIndexRV, "lastIndex", false);

        SMatches* pMatches[100];
        memset(pMatches, 0, sizeof(pMatches));
        int totalMatches = 0;
        int startIndex = 0;

        for (;;)
        {
            int thisIndex = DoRegExpExec(_pRegEx, pS, lengthSourceString, subStrVec, 100, &numMatches, startIndex);
            if (thisIndex == -1)
                break;

            SMatches* pEntry = (SMatches*)alloca(sizeof(SMatches));
            pEntry->numMatches = numMatches;
            pEntry->pMatches = (SMatch*)alloca((size_t)numMatches * sizeof(SMatch));
            for (int c = 0; c < numMatches; ++c)
            {
                pEntry->pMatches[c].start = subStrVec[2 * c];
                pEntry->pMatches[c].end   = subStrVec[2 * c + 1];
                pcre_get_substring(pS, subStrVec, numMatches, c, &pEntry->pMatches[c].pMatchStr);
            }

            if (totalMatches < 100)
            {
                pMatches[totalMatches++] = pEntry;
            }

            startIndex = thisIndex + ((thisIndex == startIndex) ? 1 : 0);
        }

        DoReplace(build, _self, fIsCallable, _pReplaceValue, _pRVstring, 0, pMatches, totalMatches, 0);
    }
    else
    {
        DoRegExpExec(_pRegEx, pS, lengthSourceString, subStrVec, 100, &numMatches, 0);
        SMatches matches;
        matches.numMatches = numMatches;
        matches.pMatches = (SMatch*)alloca((size_t)numMatches * sizeof(SMatch));
        for (int c = 0; c < numMatches; ++c)
        {
            matches.pMatches[c].start = subStrVec[2 * c];
            matches.pMatches[c].end   = subStrVec[2 * c + 1];
            pcre_get_substring(pS, subStrVec, numMatches, c, &matches.pMatches[c].pMatchStr);
        }
        SMatches* pMatchesSingle = &matches;
        DoReplace(build, _self, fIsCallable, _pReplaceValue, _pRVstring, 0, &pMatchesSingle, 1, 0);
    }

    YYCreateString(&result, build.answer());
}

void JS_String_prototype_replace(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    (void)argc;

    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue RVstring;
    memset(&RVstring, 0, 12);
    RVstring.kind = VALUE_UNSET;
    if (F_JS_ToString(RVstring, &rvSelf) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    const char* pString = RVstring.GetString();
    if ((arg[0].kind & MASK_KIND_RVALUE) == VALUE_OBJECT &&
        arg[0].pObj != NULL &&
        strcmp(arg[0].pObj->m_class, "RegExp") == 0)
    {
        JS_String_prototype_replace_RegEx(result, _self, other, arg[0].pObj, &RVstring, &arg[1]);
        return;
    }

    RValue RVsearchString;
    memset(&RVsearchString, 0, 12);
    RVsearchString.kind = VALUE_UNSET;
    if (F_JS_ToString(RVsearchString, &arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    const char* pSearchString = RVsearchString.GetString();
    const char* pFound = utf8_strstr(pString, pSearchString);
    if (pFound == NULL)
    {
        YYCreateString(&result, pString);
        return;
    }

    if (JS_IsCallable(arg[1]))
    {
        RValue replaceResult;
        memset(&replaceResult, 0, 12);
        replaceResult.kind = VALUE_UNSET;

        RValue arguments[3];
        arguments[0] = RVsearchString;
        int matchOffset = (int)(pFound - pString);
        arguments[1].kind = VALUE_REAL;
        arguments[1].val  = (double)matchOffset;
        arguments[2] = RVstring;

        Call_ScriptRef(g_pScopeHead, &replaceResult, (CScriptRef*)arg[1].pObj, 3, arguments);

        const char* pRepl = replaceResult.GetString();
        size_t outSize = strlen(pString) + strlen(pRepl) + 1;
        char* pOut = (char*)alloca(outSize);
        snprintf(pOut, outSize, "%.*s%s%s", matchOffset, pString, pRepl, pFound + strlen(pSearchString));
        YYCreateString(&result, pOut);
        return;
    }

    RValue RVnewstring;
    memset(&RVnewstring, 0, 12);
    RVnewstring.kind = VALUE_UNSET;
    EJSRetVal ret = F_JS_ToString(RVnewstring, &arg[1]);
    if (ret == EJSRV_PROPOGATE_EXCEPTION)
        return;
    if (ret == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    const char* pReplStr = RVnewstring.GetString();
    size_t prefixLen = (size_t)(pFound - pString);
    char* pPrefix = (char*)alloca(prefixLen + 1);
    memset(pPrefix, 0, prefixLen + 1);
    strncpy(pPrefix, pString, prefixLen);
    pPrefix[prefixLen] = '\0';

    const char* pFollows = pString + prefixLen + strlen(pSearchString);
    char* pOutBuf = (char*)MemoryManager::Alloc(0x8000, __FILE__, __LINE__, true);
    strcat(pOutBuf, pPrefix);

    while (*pReplStr != '\0')
    {
        if (*pReplStr == '$')
        {
            ++pReplStr;
            char c = *pReplStr;
            if (c == '$')
            {
                strcat(pOutBuf, "$");
            }
            else if (c == '&')
            {
                strcat(pOutBuf, pSearchString);
            }
            else if (c == '\'')
            {
                strcat(pOutBuf, pFollows);
            }
            else if (c == '`')
            {
                strcat(pOutBuf, pPrefix);
            }
            else
            {
                char tmp[2] = { c, '\0' };
                strcat(pOutBuf, "$");
                strcat(pOutBuf, tmp);
            }
            ++pReplStr;
        }
        else
        {
            char tmp[2] = { *pReplStr, '\0' };
            strcat(pOutBuf, tmp);
            ++pReplStr;
        }
    }

    strcat(pOutBuf, pFollows);
    YYCreateString(&result, pOutBuf);
}

void JS_String_prototype_search(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    if (F_JS_ToString(rvStr, &rvSelf) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    const char* pStr = rvStr.GetString();

    RValue rvDefault;
    memset(&rvDefault, 0, 12);
    rvDefault.kind = VALUE_UNDEFINED;
    RValue* pArg0 = (argc > 0) ? &arg[0] : &rvDefault;

    YYObjectBase* pRegEx = NULL;
    if ((pArg0->kind & MASK_KIND_RVALUE) == VALUE_OBJECT &&
        pArg0->pObj != NULL &&
        strcmp(pArg0->pObj->m_class, "RegExp") == 0)
    {
        pRegEx = pArg0->pObj;
    }
    else
    {
        RValue rvRegEx;
        memset(&rvRegEx, 0, 12);
        rvRegEx.kind = VALUE_UNSET;
        JS_RegExp(rvRegEx, _self, other, 1, pArg0);
        if ((rvRegEx.kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
        {
            result.kind = VALUE_REAL;
            result.val = -1.0;
            return;
        }
        pRegEx = rvRegEx.pObj;
    }

    result.kind = VALUE_REAL;
    result.val = -1.0;

    if (pRegEx != NULL)
    {
        int length = (int)strlen(pStr);
        int startOffset = 0;
        int offsets[30];

        while (startOffset >= 0 && startOffset <= length)
        {
            int rc = pcre_exec(pRegEx->m_pcre, pRegEx->m_pcreExtra, pStr, length, startOffset, 0, offsets, 30);
            if (rc >= 0)
            {
                result.val = (double)offsets[0];
                return;
            }
            switch (rc)
            {
                case -6:
                    dbg_csol.Output("PCRE_ERROR_NOMEMORY error\n");
                    break;
                case -5:
                    dbg_csol.Output("PCRE_ERROR_UNKNOWN_NODE error\n");
                    break;
                case -4:
                    dbg_csol.Output("PCRE_ERROR_BADMAGIC error\n");
                    break;
                case -3:
                    dbg_csol.Output("PCRE_ERROR_BADOPTION error\n");
                    break;
                case -2:
                    dbg_csol.Output("PCRE_ERROR_NULL error\n");
                    break;
                case -1:
                    ++startOffset;
                    break;
                default:
                    dbg_csol.Output("unknown error\n");
                    break;
            }
        }
    }
}

void JS_String_prototype_match(RValue& result, CInstance* _self, CInstance* other, int argc, RValue* arg)
{
    RValue rvSelf;
    rvSelf.kind = VALUE_OBJECT;
    rvSelf.pObj = _self;

    RValue rvStr;
    memset(&rvStr, 0, 12);
    rvStr.kind = VALUE_UNSET;
    if (F_JS_ToString(rvStr, &rvSelf) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("NoMessage");
        return;
    }

    RValue rvDefault;
    memset(&rvDefault, 0, 12);
    rvDefault.kind = VALUE_UNDEFINED;
    RValue* pArg0 = (argc > 0) ? &arg[0] : &rvDefault;

    YYObjectBase* pRegEx = NULL;
    if ((pArg0->kind & MASK_KIND_RVALUE) == VALUE_OBJECT &&
        pArg0->pObj != NULL &&
        strcmp(pArg0->pObj->m_class, "RegExp") == 0)
    {
        pRegEx = pArg0->pObj;
    }
    else
    {
        RValue rvRegEx;
        memset(&rvRegEx, 0, 12);
        rvRegEx.kind = VALUE_UNSET;
        JS_RegExp(rvRegEx, _self, other, 1, pArg0);
        if ((rvRegEx.kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
            return;
        pRegEx = rvRegEx.pObj;
    }

    if (pRegEx == NULL)
        return;

    RValue rvGlobal;
    memset(&rvGlobal, 0, sizeof(rvGlobal));
    F_JS_Object_Get(pRegEx, &rvGlobal, "global");

    if (!YYGetBool(&rvGlobal, 0))
    {
        JS_RegExp_prototype_exec(result, (CInstance*)pRegEx, other, 1, &rvStr);
        return;
    }

    RValue rvLastIdx;
    rvLastIdx.kind = VALUE_REAL;
    rvLastIdx.val = 0.0;
    JS_Object_Put(pRegEx, &rvLastIdx, "lastIndex", false);

    F_JSNewArray_NoArguments(result, _self, other, 0, NULL);

    int previousLastIndex = 0;
    int n = 0;

    for (;;)
    {
        RValue rvExec;
        memset(&rvExec, 0, 12);
        rvExec.kind = VALUE_UNSET;
        JS_RegExp_prototype_exec(rvExec, (CInstance*)pRegEx, other, 1, &rvStr);

        if ((rvExec.kind & MASK_KIND_RVALUE) == VALUE_NULL)
            break;

        RValue rvCurLastIdx;
        memset(&rvCurLastIdx, 0, sizeof(rvCurLastIdx));
        F_JS_Object_Get(pRegEx, &rvCurLastIdx, "lastIndex");
        int thisIndex = INT32_RValue(&rvCurLastIdx);

        if (thisIndex == previousLastIndex)
        {
            rvCurLastIdx.kind = VALUE_REAL;
            rvCurLastIdx.val = (double)(previousLastIndex + 1);
            JS_Object_Put(pRegEx, &rvCurLastIdx, "lastIndex", false);
            thisIndex = previousLastIndex + 1;
        }
        previousLastIndex = thisIndex;

        RValue rvZero;
        rvZero.kind = VALUE_REAL;
        rvZero.val = 0.0;

        RValue rvMatchStr;
        memset(&rvMatchStr, 0, 12);
        rvMatchStr.kind = VALUE_UNSET;
        JSArrayGet(&rvExec, &rvZero, &rvMatchStr);
        rvMatchStr.flags = ERV_Enumerable | ERV_Configurable | ERV_Writable;

        RValue rvOutIdx;
        rvOutIdx.kind = VALUE_REAL;
        rvOutIdx.val = (double)n;
        JSArrayPut(&result, &rvOutIdx, &rvMatchStr);
        ++n;
    }

    if (n == 0)
    {
        result.kind = VALUE_NULL;
    }
}

// ============================================================================
// String built-in prototype & constructor setup (Javascript_String.cpp:1958)
// ============================================================================

void JS_StringSetup()
{
    RValue protoVal;
    memset(&protoVal, 0, 12);
    protoVal.kind = VALUE_UNSET;
    YYSetInstance(&protoVal);

    YYObjectBase* pProto = protoVal.pObj;
    pProto->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pProto, g_YYJSStandardBuiltInObjectPrototype);
    pProto->m_class = "[[String]]";
    pProto->m_flags |= EOBF_EXTENSIBLE;
    pProto->m_getOwnProperty = JS_DefaultGetOwnProperty;
    pProto->m_deleteProperty = JS_DeleteProperty;
    pProto->m_defineOwnProperty = JS_DefineOwnProperty_Internal;
    JS_Standard_Builtin_String_Prototype = pProto;

    pProto->Add("toString",          (YYObjectBase*)JS_SetupFunction(JS_String_prototype_toString,      0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("valueOf",           (YYObjectBase*)JS_SetupFunction(JS_String_prototype_toString,      0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("charAt",            (YYObjectBase*)JS_SetupFunction(JS_String_prototype_charAt,        1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("charCodeAt",        (YYObjectBase*)JS_SetupFunction(JS_String_prototype_charCodeAt,    1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("concat",            (YYObjectBase*)JS_SetupFunction(JS_String_prototype_concat,        1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("indexOf",           (YYObjectBase*)JS_SetupFunction(JS_String_prototype_indexOf,       1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("lastIndexOf",       (YYObjectBase*)JS_SetupFunction(JS_String_prototype_lastIndexOf,   1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("localeCompare",     (YYObjectBase*)JS_SetupFunction(JS_String_prototype_localeCompare, 1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("match",             (YYObjectBase*)JS_SetupFunction(JS_String_prototype_match,         1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("replace",           (YYObjectBase*)JS_SetupFunction(JS_String_prototype_replace,       2, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("search",            (YYObjectBase*)JS_SetupFunction(JS_String_prototype_search,        1, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("slice",             (YYObjectBase*)JS_SetupFunction(JS_String_prototype_slice,         2, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("split",             (YYObjectBase*)JS_SetupFunction(JS_String_prototype_split,         2, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("substring",         (YYObjectBase*)JS_SetupFunction(JS_String_prototype_substring,     2, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toLowerCase",       (YYObjectBase*)JS_SetupFunction(JS_String_prototype_toLowerCase,   0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toLocaleLowerCase", (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented,           0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toUpperCase",       (YYObjectBase*)JS_SetupFunction(JS_String_prototype_toUpperCase,   0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toLocaleUpperCase", (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented,           0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("trim",              (YYObjectBase*)JS_SetupFunction(JS_String_prototype_trim,          0, false), JS_BUILTIN_PROPERTY_DEFAULT);

    pProto->Add("length", 0, 0);

    RValue rvEmpty;
    memset(&rvEmpty, 0, sizeof(rvEmpty));
    YYCreateString(&rvEmpty, "");
    pProto->Add("[[PrimitiveValue]]", rvEmpty, 0);

    CScriptRef* pStringCtor = JS_SetupFunction(F_JSStringCall, 1, false);
    pStringCtor->Add("fromCharCode", (YYObjectBase*)JS_SetupFunction(JS_String_fromCharCode, 1, false), 0);
    pStringCtor->m_construct = JS_String;

    pProto->Add("constructor", (YYObjectBase*)pStringCtor, 0);

    RValue* pProtoSlot = pStringCtor->GetYYVar(0);
    pProtoSlot->pObj = JS_Standard_Builtin_String_Prototype;
    DeterminePotentialRoot(pStringCtor, JS_Standard_Builtin_String_Prototype);
    pProtoSlot->kind = VALUE_OBJECT;
    pProtoSlot->flags = ERV_None;

    g_pGlobal->Add("String", (YYObjectBase*)pStringCtor, 0);
}
