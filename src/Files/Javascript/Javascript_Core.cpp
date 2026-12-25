// ============================================================================
// Files/Javascript/Javascript_Core.cpp
// Core embedded ECMAScript 5.1 runtime: top-level INITIALIZE_JavaScript,
// global/resource object setup, radix & parseInt/parseFloat helpers,
// YYObject_PropertyNameIterator implementation, type conversions (ToObject,
// ToBoolean, ToNumber, ToUint32, ToInt32, ToInteger, ToPrimitive, ToString),
// property descriptors, Call_Accessor_Get/Set, Call_ScriptRef, Call_RValue,
// VM helper functions (typeof, new, delete, instanceof, for-in, try/catch/
// finally/throw, exception unwinding), and abstract comparison operators.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include "Files/Javascript/Javascript.h"
#include "Files/Code/Code_Variable.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Constant.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/VM.h"
#include "Files/Variable/Variable_Main.h"
#include "Files/Script/Script_Class.h"
#include "Files/Script/Script_Main.h"
#include "Files/Object/Object_Main.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Sound/Sound_Main.h"
#include "Files/Sound/Audio_Main.h"
#include "Files/Background/Background_Main.h"
#include "Files/Path/Path_Main.h"
#include "Files/Font/Font_Main.h"
#include "Files/TimeLine/TimeLine_Main.h"
#include "Files/Room/Room_Main.h"
#include "Files/Shader/Shader_Main.h"
#include "Files/Shader/Shader_Class.h"
#include "Files/Debug/Profiler.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Base/Common.h"
#include "Platform/MemoryManager.h"

// External VM & UTF-8 helpers defined in peer translation units
extern YYObjectBase* YYAllocLocalStackNew(int _numVars);
extern uint8*        PerformReturn(uint8* pSP, VMExec* pVMExec);
extern "C" yywchar   utf8_extract_char(const char** str);

// ============================================================================
// Core JavaScript runtime globals (exact DWARF names & initializers)
// ============================================================================

static RValue s_JSnan;
static RValue s_JSinfinity;
static RValue s_JSundefined;

YYObjectBase* g_pGMObject = NULL;

const char* global_builtin_vars[131] = {
    "application_surface",
    "argument",
    "argument0",
    "argument1",
    "argument10",
    "argument11",
    "argument12",
    "argument13",
    "argument14",
    "argument15",
    "argument2",
    "argument3",
    "argument4",
    "argument5",
    "argument6",
    "argument7",
    "argument8",
    "argument9",
    "argument_count",
    "argument_relative",
    "async_load",
    "background_alpha",
    "background_blend",
    "background_color",
    "background_colour",
    "background_foreground",
    "background_height",
    "background_hspeed",
    "background_htiled",
    "background_index",
    "background_showcolor",
    "background_showcolour",
    "background_visible",
    "background_vspeed",
    "background_vtiled",
    "background_width",
    "background_x",
    "background_xscale",
    "background_y",
    "background_yscale",
    "browser_height",
    "browser_width",
    "caption_health",
    "caption_lives",
    "caption_score",
    "current_day",
    "current_hour",
    "current_minute",
    "current_month",
    "current_second",
    "current_time",
    "current_weekday",
    "current_year",
    "cursor_sprite",
    "debug_mode",
    "delta_time",
    "display_aa",
    "error_last",
    "error_occurred",
    "event_action",
    "event_number",
    "event_object",
    "event_type",
    "fps",
    "fps_real",
    "game_display_name",
    "game_id",
    "game_project_name",
    "game_save_id",
    "gamemaker_pro",
    "gamemaker_registered",
    "gamemaker_version",
    "health",
    "iap_data",
    "instance_count",
    "instance_id",
    "keyboard_key",
    "keyboard_lastchar",
    "keyboard_lastkey",
    "keyboard_string",
    "lives",
    "mouse_button",
    "mouse_lastbutton",
    "mouse_x",
    "mouse_y",
    "os_browser",
    "os_device",
    "os_type",
    "os_version",
    "pointer_invalid",
    "pointer_null",
    "program_directory",
    "room",
    "room_caption",
    "room_first",
    "room_height",
    "room_last",
    "room_persistent",
    "room_speed",
    "room_width",
    "score",
    "secure_mode",
    "show_health",
    "show_lives",
    "show_score",
    "temp_directory",
    "transition_color",
    "transition_kind",
    "transition_steps",
    "undefined",
    "view_angle",
    "view_current",
    "view_enabled",
    "view_hborder",
    "view_hport",
    "view_hspeed",
    "view_hview",
    "view_object",
    "view_surface_id",
    "view_camera",
    "view_vborder",
    "view_visible",
    "view_vspeed",
    "view_wport",
    "view_wview",
    "view_xport",
    "view_xview",
    "view_yport",
    "view_yview",
    "webgl_enabled",
    "working_directory",
};

char radixChars[36] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
    'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j',
    'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't',
    'u', 'v', 'w', 'x', 'y', 'z',
};

char upperRadixChars[36] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J',
    'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T',
    'U', 'V', 'W', 'X', 'Y', 'Z',
};

int length_slot = -1;

bool    g_fThrownExceptionUnwinding = false;
bool    g_fDoExceptionUnwind        = false;
uint8*  g_pExceptionSP              = NULL;
RValue  g_exceptionVar;
VMExec* g_caughtExec                = NULL;

// ============================================================================
// Internal helper: ECMAScript whitespace check used by F_JS_ToNumber
// ============================================================================

static bool JS_Core_IsToNumberWhitespace(yywchar ch)
{
    if (ch <= 0x2027u)
    {
        if ((ch >= 9u && ch <= 13u) || ch == 0x20u || ch == 0xA0u)
        {
            return true;
        }
    }
    else if (ch == 0x2028u)
    {
        return true;
    }

    if (ch >= 0xA1u && ch != 0x2028u)
    {
        const utf8proc_property_t* prop = utf8proc_get_property((int32)ch);
        if (prop != NULL)
        {
            uint32 cat = (uint32)(int)prop->category;
            if (cat <= 29u && ((0x3F800080u >> cat) & 1u) != 0)
            {
                return true;
            }
        }
    }

    return (ch == 0x2028u);
}

// ============================================================================
// INITIALIZE_JavaScript (0x0059bb80, Javascript_Core.cpp:38)
// ============================================================================

void INITIALIZE_JavaScript()
{
    JS_FunctionSetup();
    JS_GlobalObjectSetup();
    JS_ObjectSetup();
    JS_ArrayObjectSetup();
    JS_StringSetup();
    JS_MathObjectSetup();
    JS_BooleanObjectSetup();
    JS_ErrorObjectSetup();
    JS_NumberObjectSetup();
    JS_DateObjectSetup();
    JS_RegExpObjectSetup();
    JS_JSONObjectSetup();
}

// ============================================================================
// isGlobalBuiltinVar (0x005a2d50, Javascript_Core.cpp:59)
// ============================================================================

bool isGlobalBuiltinVar(const char* in)
{
    for (int i = 0; i <= 128; ++i)
    {
        if (strcmp(global_builtin_vars[i], in) == 0)
        {
            return true;
        }
    }
    return false;
}

// ============================================================================
// JS_GlobalObjectSetup (0x0059c000, Javascript_Core.cpp:71)
// ============================================================================

void JS_GlobalObjectSetup()
{
    s_JSundefined.kind  = VALUE_UNDEFINED;
    s_JSundefined.flags = 0;
    s_JSundefined.v64   = 0;
    g_pGlobal->Add("undefined", s_JSundefined, ERV_None);

    s_JSnan.kind  = VALUE_REAL;
    s_JSnan.flags = 0;
    s_JSnan.v64   = 0x7FFFFFFFFFFFFFFFLL;
    g_pGlobal->Add("NaN", s_JSnan, ERV_None);

    s_JSinfinity.kind  = VALUE_REAL;
    s_JSinfinity.flags = 0;
    s_JSinfinity.v64   = 0x7FF0000000000000LL;
    g_pGlobal->Add("Infinity", s_JSinfinity, ERV_None);

    g_pGlobal->Add("isNaN",              JS_SetupFunction(F_JS_IsNaN,              0), ERV_Writable | ERV_Configurable);
    g_pGlobal->Add("isFinite",           JS_SetupFunction(F_JS_IsFinite,           0), ERV_Writable | ERV_Configurable);
    g_pGlobal->Add("parseInt",           JS_SetupFunction(JS_Global_parseInt,      0), ERV_Writable | ERV_Configurable);
    g_pGlobal->Add("parseFloat",         JS_SetupFunction(JS_Global_parseFloat,    0), ERV_Writable | ERV_Configurable);
    g_pGlobal->Add("decodeURI",          JS_SetupFunction(JS_Global_unimplemented, 0), ERV_Writable | ERV_Configurable);
    g_pGlobal->Add("decodeURIComponent", JS_SetupFunction(JS_Global_unimplemented, 0), ERV_Writable | ERV_Configurable);
    g_pGlobal->Add("encodeURI",          JS_SetupFunction(JS_Global_unimplemented, 0), ERV_Writable | ERV_Configurable);
    g_pGlobal->Add("encodeURIComponent", JS_SetupFunction(JS_Global_unimplemented, 0), ERV_Writable | ERV_Configurable);

    g_pGlobal->m_prototype         = g_YYJSStandardBuiltInObjectPrototype;
    g_pGlobal->m_class             = "Object";
    g_pGlobal->m_flags            |= 1u;
    g_pGlobal->m_getOwnProperty    = JS_DefaultGetOwnProperty;
    g_pGlobal->m_deleteProperty    = JS_DeleteProperty;
    g_pGlobal->m_defineOwnProperty = JS_DefineOwnProperty_Internal;

    RValue gmVal;
    memset(&gmVal, 0, sizeof(gmVal));
    gmVal.kind = VALUE_UNSET;
    JS_StandardBuiltInObjectConstructor(gmVal, NULL, NULL, 0, NULL);
    g_pGMObject = gmVal.pObj;

    for (int i = 0; i < the_numb; ++i)
    {
        CScriptRef* pFunc = JS_SetupFunction(the_functions[i].f_routine, the_functions[i].f_argnumb, false);
        g_pGMObject->Add(the_functions[i].f_name, pFunc, ERV_Enumerable);
    }

    for (int i = 0; i < const_numb; ++i)
    {
        if (strcmp(const_names[i], "global") != 0)
        {
            g_pGMObject->Add(const_names[i], const_values[i], ERV_Enumerable);
        }
    }

    for (int i = 0; i < builtin_numb; ++i)
    {
        if (isGlobalBuiltinVar(builtin_variables[i].f_name))
        {
            YYObjectBase* pProp = JS_SetupBuiltinProperty(
                builtin_variables[i].f_getroutine,
                builtin_variables[i].f_setroutine
            );
            g_pGMObject->Add(builtin_variables[i].f_name, pProp, ERV_Enumerable);
        }
    }

    g_pGlobal->Add("gm",     g_pGMObject, ERV_Enumerable);
    g_pGlobal->Add("global", g_pGlobal,   ERV_Enumerable);

    g_pScopeHead->m_pPrevObject = g_pGMObject;
    g_pGMObject->m_pPrevObject  = NULL;
}

// ============================================================================
// JS_ResourceSetup (0x005a3d10, Javascript_Core.cpp:154)
// ============================================================================

void JS_ResourceSetup()
{
    RValue resVal;
    memset(&resVal, 0, sizeof(resVal));
    resVal.kind = VALUE_UNSET;
    JS_StandardBuiltInObjectConstructor(resVal, NULL, NULL, 0, NULL);
    YYObjectBase* pRes = resVal.pObj;

    for (int i = 0; i < g_ObjectNumber; ++i)
    {
        if (Object_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(Object_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < Sprite_Number(); ++i)
    {
        if (Sprite_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(Sprite_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < Sound_Number(); ++i)
    {
        if (Sound_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(Sound_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < Audio_Number(); ++i)
    {
        if (Audio_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(Audio_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < Background_Number(); ++i)
    {
        if (Background_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(Background_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < Path_Number(); ++i)
    {
        if (Path_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(Path_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < Font_Number(); ++i)
    {
        if (Font_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(Font_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < TimeLine_Number(); ++i)
    {
        if (TimeLine_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(TimeLine_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < Script_Number(); ++i)
    {
        if (Script_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(Script_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < Room_Number(); ++i)
    {
        if (Room_Exists(i))
        {
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(Room_Name(i), v, ERV_Enumerable);
        }
    }

    for (int i = 0; i < g_ShaderTotal; ++i)
    {
        if (ShaderExists(i))
        {
            Shader* pShader = GetShader(i);
            RValue v;
            v.kind = VALUE_REAL;
            v.val  = (double)i;
            pRes->Add(pShader->m_pName, v, ERV_Enumerable);
        }
    }

    g_pGlobal->Add("resource", pRes, ERV_Enumerable);
}

// ============================================================================
// getRadixChar / isValidRadixChar (0x005a41f0, 0x005a4230, lines 296, 308)
// ============================================================================

int getRadixChar(char c, int radix)
{
    for (int i = 0; i < radix; ++i)
    {
        if (radixChars[i] == c || upperRadixChars[i] == c)
        {
            return i;
        }
    }
    return -1;
}

bool isValidRadixChar(char c, int radix)
{
    for (int i = 0; i < radix; ++i)
    {
        if (radixChars[i] == c || upperRadixChars[i] == c)
        {
            return true;
        }
    }
    return false;
}

// ============================================================================
// JS_Global_parseInt (0x005a2f50, Javascript_Core.cpp:320)
// ============================================================================

void JS_Global_parseInt(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    (void)self;
    (void)other;

    if (argc == 0)
    {
        result.kind = VALUE_REAL;
        result.v64  = 0x7FFFFFFFFFFFFFFFLL;
        return;
    }

    RValue strVal;
    memset(&strVal, 0, sizeof(strVal));
    strVal.kind = VALUE_UNSET;

    if (F_JS_ToString(strVal, &arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("parseInt expects a string as the first argument");
        return;
    }

    const char* p = strVal.pRefString->m_thing;
    while (*p == '\t' || *p == '\n' || *p == '\f' || *p == '\r' || *p == ' ')
    {
        ++p;
    }

    int sign = 1;
    if (*p == '+')
    {
        ++p;
    }
    else if (*p == '-')
    {
        ++p;
        sign = -1;
    }

    int radix = 0;
    if (argc > 1)
    {
        RValue radixVal;
        memset(&radixVal, 0, sizeof(radixVal));
        radixVal.kind = VALUE_UNSET;
        F_JS_ToInt32(radixVal, arg[1]);
        radix = (int)radixVal.val;
    }

    bool stripPrefix = true;
    if (radix != 0)
    {
        if (radix < 2 || radix > 36)
        {
            result.kind = VALUE_REAL;
            result.v64  = 0x7FFFFFFFFFFFFFFFLL;
            return;
        }
        if (radix != 16)
        {
            stripPrefix = false;
        }
    }
    else
    {
        radix = 10;
    }

    if (stripPrefix && p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
    {
        p += 2;
        radix = 16;
    }

    if (!isValidRadixChar(*p, radix))
    {
        result.kind = VALUE_REAL;
        result.v64  = 0x7FFFFFFFFFFFFFFFLL;
        return;
    }

    int accum = 0;
    while (*p != '\0' && isValidRadixChar(*p, radix))
    {
        accum = accum * radix + getRadixChar(*p, radix);
        ++p;
    }

    result.val  = (double)(sign * accum);
    result.kind = VALUE_REAL;
}

// ============================================================================
// JS_Global_unimplemented (0x005a32b0, Javascript_Core.cpp:416)
// ============================================================================

void JS_Global_unimplemented(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    (void)result;
    (void)self;
    (void)other;
    (void)argc;
    (void)arg;

    JSThrowReferenceError("unimplemented function");
}

// ============================================================================
// JS_Global_parseFloat (0x005a3160, Javascript_Core.cpp:421)
// ============================================================================

void JS_Global_parseFloat(RValue& result, CInstance* self, CInstance* other, int argc, RValue* arg)
{
    (void)self;
    (void)other;

    if (argc != 0)
    {
        RValue strVal;
        memset(&strVal, 0, sizeof(strVal));
        strVal.kind = VALUE_UNSET;

        if (F_JS_ToString(strVal, &arg[0]) == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("parseFloat expects a string as the first argument");
            return;
        }

        const char* p = strVal.pRefString->m_thing;
        const char* nptr = NULL;
        if (p != NULL)
        {
            while (*p == '\t' || *p == '\n' || *p == '\f' || *p == '\r' || *p == ' ')
            {
                ++p;
            }
            nptr = p;
        }

        char* endptr = NULL;
        double d = strtod(nptr, &endptr);
        if (errno == ERANGE)
        {
            if (d < INFINITY && d > -INFINITY && endptr != nptr)
            {
                result.val  = d;
                result.kind = VALUE_REAL;
                return;
            }
        }
        else if (endptr != nptr)
        {
            result.val  = d;
            result.kind = VALUE_REAL;
            return;
        }
    }

    result.kind = VALUE_REAL;
    result.v64  = 0x7FFFFFFFFFFFFFFFLL;
}

// ============================================================================
// F_JSInstanceOf (0x005a4920, Javascript_Core.cpp:462)
// ============================================================================

void F_JSInstanceOf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    if ((arg[1].kind & MASK_KIND_RVALUE) == VALUE_UNSET)
    {
        JSThrowReferenceError("lhs of instanceof does not exist");
        return;
    }
    if ((arg[0].kind & MASK_KIND_RVALUE) == VALUE_UNSET)
    {
        JSThrowReferenceError("rhs of instanceof does not exist");
        return;
    }

    Result.kind = VALUE_BOOL;
    Result.val  = 0.0;

    if ((arg[0].kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        JSThrowTypeError("Trying to look for instances of something which isn't an object");
        return;
    }

    YYObjectBase* pRhs = arg[0].pObj;
    if (pRhs != NULL)
    {
        if (pRhs->m_kind != OBJECT_KIND_SCRIPTREF)
        {
            JSThrowTypeError("Trying to find instances of something which isn't a function (2)");
            return;
        }
        CScriptRef* pRef = (CScriptRef*)pRhs;
        if (pRef->m_hasInstance == NULL)
        {
            JSThrowTypeError("Trying to find instances of something which isn't a function (1)");
            return;
        }
        EHasInstanceRetVal ret = pRef->m_hasInstance(pRef, &arg[1]);
        if (ret == E_TYPE_ERROR)
        {
            JSThrowTypeError("Left-hand side of instanceof is not an object");
        }
        else
        {
            Result.val = (ret == E_TRUE) ? 1.0 : 0.0;
        }
    }
}

// ============================================================================
// F_JSThis / F_JSNull / F_JSOther / F_JSGlobalScope (lines 525-545)
// ============================================================================

void F_JSThis(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_OBJECT;
    Result.pObj = selfinst;
}

void F_JSNull(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_NULL;
    Result.v64  = 0;
}

void F_JSOther(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_OBJECT;
    Result.pObj = otherinst;
}

void F_JSGlobalScope(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_OBJECT;
    Result.pObj = g_pScopeHead;
}

// ============================================================================
// F_JSForInIterator / GetNext / Delete (lines 553-592)
// ============================================================================

void F_JSForInIterator(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int kind = arg[0].kind & MASK_KIND_RVALUE;
    if (kind == VALUE_UNDEFINED || kind == VALUE_NULL || kind == VALUE_UNSET)
    {
        Result.kind = VALUE_UNDEFINED;
        Result.v64  = 0;
        return;
    }

    RValue objVal;
    memset(&objVal, 0, sizeof(objVal));
    objVal.kind = VALUE_UNSET;
    if (F_JS_ToObject(objVal, &arg[0]) == EJSRV_TYPE_ERROR)
    {
        JSThrowTypeError("Cannot convert argument of for-in loop to an object");
        return;
    }

    YYObject_EnumerablePropertyNameIterator* pIter = new YYObject_EnumerablePropertyNameIterator(objVal.pObj);
    pIter->m_includePrototypeChain = true;
    Result.kind = VALUE_ITERATOR;
    Result.ptr  = pIter;
}

void F_JSForInIteratorGetNext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    if ((arg[0].kind & MASK_KIND_RVALUE) != VALUE_ITERATOR)
    {
        YYError("For-in loop stack inbalance - expecting the iterator to be on top of the stack at this point");
    }

    YYObject_PropertyNameIterator* pIter = (YYObject_PropertyNameIterator*)arg[0].ptr;
    if (!pIter->Next(&Result))
    {
        Result.v64   = 0;
        Result.flags = 0;
        Result.kind  = VALUE_UNDEFINED;
    }
}

void F_JSForInIteratorDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int kind = arg[0].kind & MASK_KIND_RVALUE;
    if (kind != VALUE_UNDEFINED)
    {
        if (kind != VALUE_ITERATOR)
        {
            YYError("For-in loop stack inbalance - expecting the iterator to be on top of the stack at this point");
        }
        delete (YYObject_PropertyNameIterator*)arg[0].ptr;
    }
}

// ============================================================================
// F_JSNewObject (0x005a5150, Javascript_Core.cpp:608)
// ============================================================================

void F_JSNewObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    JS_StandardBuiltInObjectConstructor(Result, selfinst, otherinst, argc, arg);
    YYObjectBase* pObj = Result.pObj;
    PushContextStack(pObj);

    for (int i = 0; i < argc; i += 2)
    {
        int slot = Code_Variable_FindAlloc_Slot_From_Name(pObj, arg[i].pRefString->m_thing);
        RValue* pDest = pObj->GetYYVar(slot);
        COPY_RValue(pDest, &arg[i + 1]);
        pObj->GetYYVar(slot)->flags = ERV_Enumerable | ERV_Writable | ERV_Configurable;
    }

    PopContextStack();
}

// ============================================================================
// F_JSNewProperty (0x005a5340, Javascript_Core.cpp:625)
// ============================================================================

void F_JSNewProperty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    YYObjectBase* pAcc = YYObjectBase::Alloc(2, VALUE_UNSET, OBJECT_KIND_YYOBJECTBASE);
    pAcc->m_kind = OBJECT_KIND_ACCESSOR;

    Result.pObj = pAcc;
    Result.kind = VALUE_OBJECT;

    RValue* pSlot0 = pAcc->GetYYVar(0);
    pSlot0->pObj = arg[1].pObj;
    DeterminePotentialRoot(pAcc, arg[1].pObj);
    pSlot0->kind = VALUE_ACCESSOR;

    RValue* pSlot1 = pAcc->GetYYVar(1);
    pSlot1->pObj = arg[0].pObj;
    DeterminePotentialRoot(pAcc, arg[0].pObj);
    pSlot1->kind = VALUE_ACCESSOR;
}

// ============================================================================
// JS_SetupProperty (0x005a5430, Javascript_Core.cpp:646)
// ============================================================================

YYObjectBase* JS_SetupProperty(TObjectCall _get, TObjectCall _set)
{
    YYObjectBase* pAcc = YYObjectBase::Alloc(2, VALUE_UNSET, OBJECT_KIND_YYOBJECTBASE);
    pAcc->m_kind = OBJECT_KIND_ACCESSOR;

    CScriptRef* pGetFunc = JS_SetupFunction(_get, 0, false);
    RValue* pSlot0 = pAcc->GetYYVar(0);
    pSlot0->pObj = pGetFunc;
    DeterminePotentialRoot(pAcc, pSlot0->pObj);
    pSlot0->kind = VALUE_ACCESSOR;

    CScriptRef* pSetFunc = JS_SetupFunction(_set, 0, false);
    RValue* pSlot1 = pAcc->GetYYVar(1);
    pSlot1->pObj = pSetFunc;
    DeterminePotentialRoot(pAcc, pSlot1->pObj);
    pSlot1->kind = VALUE_ACCESSOR;

    return pAcc;
}

// ============================================================================
// JS_SetupBuiltinAccessorFunction (0x005a5630, Javascript_Core.cpp:662)
// ============================================================================

YYObjectBase* JS_SetupBuiltinAccessorFunction(TGetVarRoutine cppCall, int length)
{
    RValue funcVal;
    memset(&funcVal, 0, sizeof(funcVal));
    funcVal.kind = VALUE_UNSET;
    YYSetScriptRef(&funcVal);

    CScriptRef* pFunc = (CScriptRef*)funcVal.pObj;
    pFunc->Add("[[Call_Cpp_Builtin]]", (void*)cppCall, ERV_None);
    pFunc->m_hasInstance = HasInstance;
    pFunc->m_construct   = JS_StandardBuiltInObjectConstructor;
    pFunc->Add("length", length, ERV_None);
    return pFunc;
}

// ============================================================================
// JS_SetupBuiltinProperty (0x005a3af0, Javascript_Core.cpp:677)
// ============================================================================

YYObjectBase* JS_SetupBuiltinProperty(TGetVarRoutine _get, TSetVarRoutine _set)
{
    YYObjectBase* pAcc = YYObjectBase::Alloc(2, VALUE_UNSET, OBJECT_KIND_YYOBJECTBASE);
    pAcc->m_kind = OBJECT_KIND_ACCESSOR;

    if (_get != NULL)
    {
        YYObjectBase* pGetFunc = JS_SetupBuiltinAccessorFunction(_get, 0);
        RValue* pSlot0 = pAcc->GetYYVar(0);
        pSlot0->pObj = pGetFunc;
        DeterminePotentialRoot(pAcc, pSlot0->pObj);
        pSlot0->kind = VALUE_ACCESSOR;
    }

    if (_set != NULL)
    {
        YYObjectBase* pSetFunc = JS_SetupBuiltinAccessorFunction((TGetVarRoutine)_set, 1);
        RValue* pSlot1 = pAcc->GetYYVar(1);
        pSlot1->pObj = pSetFunc;
        DeterminePotentialRoot(pAcc, pSlot1->pObj);
        pSlot1->kind = VALUE_ACCESSOR;
    }

    return pAcc;
}

// ============================================================================
// YYObject_PropertyNameIterator methods
// (0x005a5750, 0x005a57a0, 0x005a4df0; Javascript_Core.cpp:700, 709, 782)
// ============================================================================

YYObject_PropertyNameIterator::YYObject_PropertyNameIterator(YYObjectBase* _object, int flags)
{
    m_object                = _object;
    m_state                 = EPE_YYVARS;
    m_yyvarIndex            = 0;
    m_testFlags             = flags;
    m_includeInternals      = false;
    m_prototypeIterator     = NULL;
    m_includePrototypeChain = false;
    m_original              = NULL;

    if (_object->m_nvars == 0 || _object->m_yyvarsMap == NULL)
    {
        m_state = EPE_DONE;
    }
}

bool YYObject_PropertyNameIterator::NextInternal(RValue* result, RValue* value)
{
    if (m_state == EPE_ARRAY)
    {
        if (m_object->m_nvars >= 2 &&
            (m_object->GetYYVar(1)->kind & MASK_KIND_RVALUE) == VALUE_OBJECT &&
            (int)m_object->GetYYVar(1)->pObj->m_nvars > 0)
        {
            char buf[64];
            snprintf(buf, sizeof(buf), "%d", m_yyvarIndex);
            buf[63] = '\0';

            YYObjectBase* pInner = m_object->GetYYVar(1)->pObj;
            int innerLen = (int)pInner->m_nvars;

            RValue* pElem = pInner->GetYYVar(m_yyvarIndex);
            *value = *pElem;

            ++m_yyvarIndex;
            if (m_yyvarIndex >= innerLen)
            {
                m_state = EPE_DONE;
            }
            YYCreateString(result, buf);
        }
        else
        {
            YYCreateString(result, "");
            m_state = EPE_DONE;
        }
        return true;
    }

    if (m_state == EPE_YYVARS)
    {
        CHashMap<int, RValue*, 3>* pMap = m_object->m_yyvarsMap;
        uint32 numUsed = (uint32)pMap->Count();

        int key = -1;
        RValue** ppVal = pMap->GetNthElement(m_yyvarIndex, &key);
        int varInd = (ppVal != NULL) ? (key + 100000) : 99999;

        const char* pName = Code_Variable_Find_Name(NULL, -9, varInd);
        *value = **ppVal;

        ++m_yyvarIndex;
        if ((uint32)m_yyvarIndex >= numUsed)
        {
            if (m_object->m_nvars < 2)
            {
                m_state = EPE_DONE;
            }
            else
            {
                m_yyvarIndex = 0;
                m_state = EPE_ARRAY;
            }
        }
        YYCreateString(result, pName);
        return true;
    }

    return false;
}

bool YYObject_PropertyNameIterator::Next(RValue* result)
{
    while (m_state != EPE_DONE)
    {
        RValue val;
        memset(&val, 0, sizeof(val));
        val.kind = VALUE_UNSET;
        NextInternal(result, &val);

        if ((result->kind & MASK_KIND_RVALUE) == VALUE_STRING)
        {
            const char* pName = result->pRefString->m_thing;
            bool skip = false;
            if (!m_includeInternals && strlen(pName) >= 3 && pName[0] == '[' && pName[1] == '[')
            {
                skip = true;
            }
            if ((m_testFlags != 0 && (m_testFlags & (int)val.flags) == 0) || val.kind == VALUE_UNSET)
            {
                skip = true;
            }

            if (skip)
            {
                FREE_RValue(result);
            }
            else
            {
                if (m_original == NULL)
                {
                    return true;
                }

                RValue origVal;
                memset(&origVal, 0, sizeof(origVal));
                origVal.kind = VALUE_UNSET;
                RValue curVal;
                memset(&curVal, 0, sizeof(curVal));
                curVal.kind = VALUE_UNSET;

                JS_GetProperty(m_original, &origVal, pName);
                JS_GetProperty(m_object,   &curVal,  pName);

                if (origVal.kind == curVal.kind && origVal.v64 == curVal.v64)
                {
                    return true;
                }
                FREE_RValue(result);
            }
        }
    }

    if (!m_includePrototypeChain)
    {
        return false;
    }

    if (m_prototypeIterator == NULL)
    {
        if (m_object->m_prototype == NULL)
        {
            return false;
        }
        m_prototypeIterator = new YYObject_PropertyNameIterator(m_object->m_prototype, m_testFlags);
        m_prototypeIterator->m_includePrototypeChain = true;
        m_prototypeIterator->m_original = (m_original != NULL) ? m_original : m_object;
    }

    if (!m_prototypeIterator->Next(result))
    {
        delete m_prototypeIterator;
        m_prototypeIterator = NULL;
        return false;
    }

    return true;
}

// ============================================================================
// F_JS_ToObject (pointer overload) (0x005a5a40, Javascript_Core.cpp:851)
// ============================================================================

EJSRetVal F_JS_ToObject(RValue* result, RValue* input)
{
    switch (input->kind & MASK_KIND_RVALUE)
    {
    case VALUE_REAL:
    case VALUE_INT32:
    case VALUE_INT64:
        dbg_csol.Output("should be converting this to a Boolean or Number but they don't exist yet");
        return EJSRV_TYPE_ERROR;
    case VALUE_STRING:
        dbg_csol.Output("should be converting this to a String but they don't exist yet");
        return EJSRV_TYPE_ERROR;
    case VALUE_UNDEFINED:
    case VALUE_NULL:
        return EJSRV_TYPE_ERROR;
    case VALUE_OBJECT:
        *result = *input;
        return EJSRV_OKAY;
    default:
        YYError("unhandled type for F_JS_ToObject");
        return EJSRV_TYPE_ERROR;
    }
}

// ============================================================================
// JS_ToBoolean (0x005a5ac0, Javascript_Core.cpp:880)
// ============================================================================

bool JS_ToBoolean(RValue& in)
{
    int kind = in.kind & MASK_KIND_RVALUE;
    switch (kind)
    {
    case VALUE_REAL:
    case VALUE_INT32:
    case VALUE_INT64:
        if (in.val == 0.0)
        {
            return false;
        }
        return !isnan(in.val);
    case VALUE_STRING:
        return in.pRefString->m_thing[0] != '\0';
    case VALUE_UNDEFINED:
    case VALUE_NULL:
        return false;
    case VALUE_OBJECT:
        return true;
    case VALUE_BOOL:
        return in.val != 0.0;
    default:
        YYError("unhandled type (%d) for JS_ToBoolean", kind);
        return false;
    }
}

// ============================================================================
// JS_IsCallable_Object / JS_IsCallable (0x005a5b40, 0x005a5b50, lines 905-910)
// ============================================================================

bool JS_IsCallable_Object(YYObjectBase* obj)
{
    return obj->m_kind == OBJECT_KIND_SCRIPTREF;
}

bool JS_IsCallable(RValue& in)
{
    int kind = in.kind & MASK_KIND_RVALUE;
    switch (kind)
    {
    case VALUE_UNSET:
    case VALUE_REAL:
    case VALUE_STRING:
    case VALUE_UNDEFINED:
    case VALUE_INT32:
    case VALUE_INT64:
    case VALUE_NULL:
    case VALUE_BOOL:
        return false;
    case VALUE_OBJECT:
        return in.pObj->m_kind == OBJECT_KIND_SCRIPTREF;
    default:
        YYError("unhandled type for JS_IsCallable %d", kind);
        return false;
    }
}

// ============================================================================
// F_JS_ToPropertyDescriptor (0x005a5bb0, Javascript_Core.cpp:932)
// ============================================================================

EJSRetVal F_JS_ToPropertyDescriptor(RValue* Result, RValue* v)
{
    if ((v->kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
    {
        return EJSRV_TYPE_ERROR;
    }

    YYObjectBase* pObj = v->pObj;

    Result->flags = 0;
    Result->v64   = 0;
    Result->kind  = VALUE_UNDEFINED;

    RValue tmp;
    tmp.v64   = 0;
    tmp.flags = 0;
    tmp.kind  = VALUE_UNDEFINED;

    bool isData = false;

    if (JS_HasProperty(pObj, "value"))
    {
        JS_GetProperty(pObj, Result, "value");
        Result->flags = 0;
        isData = true;
    }

    if (JS_HasProperty(pObj, "enumerable"))
    {
        JS_GetProperty(pObj, &tmp, "enumerable");
        if (JS_ToBoolean(tmp))
        {
            Result->flags |= ERV_Enumerable;
        }
    }

    if (JS_HasProperty(pObj, "configurable"))
    {
        JS_GetProperty(pObj, &tmp, "configurable");
        if (JS_ToBoolean(tmp))
        {
            Result->flags |= ERV_Configurable;
        }
    }

    if (JS_HasProperty(pObj, "writable"))
    {
        JS_GetProperty(pObj, &tmp, "writable");
        isData = true;
        if (JS_ToBoolean(tmp))
        {
            Result->flags |= ERV_Writable;
        }
    }

    if (JS_HasProperty(pObj, "get"))
    {
        JS_GetProperty(pObj, &tmp, "get");
        if ((tmp.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            return EJSRV_TYPE_ERROR;
        }
        if (!JS_IsCallable(tmp) && (tmp.kind & MASK_KIND_RVALUE) != VALUE_UNDEFINED)
        {
            return EJSRV_TYPE_ERROR;
        }
        if (isData)
        {
            return EJSRV_TYPE_ERROR;
        }

        YYObjectBase* pAcc = YYObjectBase::Alloc(2, VALUE_UNSET, OBJECT_KIND_YYOBJECTBASE);
        pAcc->m_kind = OBJECT_KIND_ACCESSOR;
        Result->kind = VALUE_OBJECT;
        Result->pObj = pAcc;

        RValue* pSlot0 = pAcc->GetYYVar(0);
        pSlot0->pObj = tmp.pObj;
        DeterminePotentialRoot(pAcc, tmp.pObj);
        pSlot0->kind = VALUE_ACCESSOR;
    }

    if (JS_HasProperty(pObj, "set"))
    {
        JS_GetProperty(pObj, &tmp, "set");
        if ((tmp.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            return EJSRV_TYPE_ERROR;
        }
        if (!JS_IsCallable(tmp) && (tmp.kind & MASK_KIND_RVALUE) != VALUE_UNDEFINED)
        {
            return EJSRV_TYPE_ERROR;
        }
        if (isData)
        {
            return EJSRV_TYPE_ERROR;
        }

        YYObjectBase* pAcc = Result->pObj;
        if (pAcc == NULL)
        {
            pAcc = YYObjectBase::Alloc(2, VALUE_UNSET, OBJECT_KIND_YYOBJECTBASE);
            pAcc->m_kind = OBJECT_KIND_ACCESSOR;
            Result->kind = VALUE_OBJECT;
            Result->pObj = pAcc;
        }

        RValue* pSlot1 = pAcc->GetYYVar(1);
        pSlot1->pObj = tmp.pObj;
        DeterminePotentialRoot(Result->pObj, tmp.pObj);
        pSlot1->kind = VALUE_ACCESSOR;
    }

    return EJSRV_OKAY;
}

// ============================================================================
// F_JS_FromPropertyDescriptor (0x005a6590, Javascript_Core.cpp:1027)
// ============================================================================

void F_JS_FromPropertyDescriptor(RValue* Result, RValue* Desc)
{
    if (Desc->kind == VALUE_UNDEFINED || Desc->kind == VALUE_UNSET)
    {
        Result->kind = VALUE_UNDEFINED;
        return;
    }

    RValue propDesc;
    memset(&propDesc, 0, sizeof(propDesc));
    propDesc.kind = VALUE_UNSET;

    JS_StandardBuiltInObjectConstructor(*Result, NULL, NULL, 0, NULL);
    YYObjectBase* pObj = Result->pObj;

    if (JS_IsDataDescriptor(Desc))
    {
        propDesc = *Desc;
        propDesc.flags |= (ERV_Enumerable | ERV_Writable | ERV_Configurable);
        JS_DefineOwnProperty(pObj, "value", &propDesc, false);

        propDesc.kind = VALUE_BOOL;
        propDesc.val  = (Desc->flags & ERV_Writable) ? 1.0 : 0.0;
        JS_DefineOwnProperty(pObj, "writable", &propDesc, false);
    }
    else
    {
        propDesc.pObj  = Desc->pObj->GetYYVar(0)->pObj;
        propDesc.kind  = VALUE_OBJECT;
        propDesc.flags |= (ERV_Enumerable | ERV_Writable | ERV_Configurable);
        JS_DefineOwnProperty(pObj, "get", &propDesc, false);

        propDesc.pObj = Desc->pObj->GetYYVar(1)->pObj;
        JS_DefineOwnProperty(pObj, "set", &propDesc, false);
    }

    propDesc.kind   = VALUE_BOOL;
    propDesc.flags |= (ERV_Enumerable | ERV_Writable | ERV_Configurable);
    propDesc.val    = (Desc->flags & ERV_Enumerable) ? 1.0 : 0.0;
    JS_DefineOwnProperty(pObj, "enumerable", &propDesc, false);

    propDesc.val = (Desc->flags & ERV_Configurable) ? 1.0 : 0.0;
    JS_DefineOwnProperty(pObj, "configurable", &propDesc, false);
}

// ============================================================================
// Descriptor classification & JS_SameValue (lines 1069-1103)
// ============================================================================

bool JS_IsDataDescriptor(RValue* property_descriptor)
{
    int kind = property_descriptor->kind & MASK_KIND_RVALUE;
    if (kind == VALUE_UNSET)
    {
        return false;
    }
    return kind != VALUE_OBJECT || property_descriptor->pObj->m_kind != OBJECT_KIND_ACCESSOR;
}

bool JS_IsAccessorDescriptor(RValue* property_descriptor)
{
    return (property_descriptor->kind & MASK_KIND_RVALUE) == VALUE_OBJECT &&
           property_descriptor->pObj->m_kind == OBJECT_KIND_ACCESSOR;
}

bool JS_IsGenericDescriptor(RValue* property_descriptor)
{
    return (property_descriptor->kind & MASK_KIND_RVALUE) == VALUE_UNSET;
}

bool JS_SameValue(RValue* a, RValue* b)
{
    int kindA = a->kind & MASK_KIND_RVALUE;
    if (kindA != (b->kind & MASK_KIND_RVALUE))
    {
        return false;
    }

    switch (kindA)
    {
    case VALUE_REAL:
    case VALUE_INT32:
    case VALUE_INT64:
        return a->val == b->val;
    case VALUE_STRING:
        return strcmp(a->pRefString->m_thing, b->pRefString->m_thing) == 0;
    case VALUE_UNDEFINED:
    case VALUE_NULL:
        return true;
    case VALUE_OBJECT:
        return a->pObj == b->pObj;
    default:
        return false;
    }
}

// ============================================================================
// Call_Accessor_Get (0x005a6ac0, Javascript_Core.cpp:1135)
// ============================================================================

void Call_Accessor_Get(YYObjectBase* set_this_value, RValue* result, RValue* _accessor)
{
    if ((_accessor->kind & MASK_KIND_RVALUE) != VALUE_OBJECT ||
        _accessor->pObj->m_kind != OBJECT_KIND_ACCESSOR)
    {
        return;
    }

    YYObjectBase* pAcc = _accessor->pObj;
    RValue* pSlot0 = pAcc->GetYYVar(0);
    if (pSlot0->kind == VALUE_UNSET)
    {
        result->kind = VALUE_UNDEFINED;
        return;
    }

    CScriptRef* pFunc = (CScriptRef*)pSlot0->pObj;
    if (pFunc == NULL)
    {
        return;
    }

    CScript* pScript = pFunc->m_callScript;
    if (pScript != NULL)
    {
        YYObjectBase* pLocals = YYAllocLocalStackNew(g_nLocalVariables);
        if (pFunc->m_scope.kind == VALUE_OBJECT)
        {
            pLocals->m_pPrevObject = pFunc->m_scope.pObj;
        }

        RValue argumentsObject;
        memset(&argumentsObject, 0, sizeof(argumentsObject));
        argumentsObject.kind = VALUE_UNSET;
        if ((pScript->GetCode()->i_flags & 1) != 0)
        {
            CreateArgumentsObject(argumentsObject, pFunc, 0, NULL, false);
        }

        if (g_bProfile)
        {
            g_Profiler.Push(1, pScript->s_code->i_CodeIndex);
        }
        PushContextStack(pLocals);
        VM::Exec(pScript->s_code, set_this_value, set_this_value, result, pLocals, 0, NULL, 0, argumentsObject.pObj);
        PopContextStack();
        if (g_bProfile)
        {
            g_Profiler.Pop();
        }
        if ((pScript->GetCode()->i_flags & 2) == 0)
        {
            YYObjectBase::Free(pLocals);
        }
    }
    else if (pFunc->m_callCpp != NULL)
    {
        PushContextStack(pFunc);
        pFunc->m_callCpp(*result, (CInstance*)set_this_value, (CInstance*)set_this_value, 0, NULL);
        PopContextStack();
    }
    else
    {
        RValue* pBuiltin = pFunc->FindValue("[[Call_Cpp_Builtin]]");
        if (pBuiltin != NULL && pBuiltin->kind == VALUE_PTR)
        {
            TGetVarRoutine pGet = (TGetVarRoutine)pBuiltin->ptr;
            PushContextStack(pFunc);
            pGet((CInstance*)set_this_value, 0, result);
            PopContextStack();
        }
    }
}

// ============================================================================
// Call_Accessor_Set (0x005a7050, Javascript_Core.cpp:1211)
// ============================================================================

void Call_Accessor_Set(YYObjectBase* set_this_value, RValue* pValue, RValue* _accessor)
{
    RValue dummyResult;
    dummyResult.kind = VALUE_UNDEFINED;

    if ((_accessor->kind & MASK_KIND_RVALUE) != VALUE_OBJECT ||
        _accessor->pObj->m_kind != OBJECT_KIND_ACCESSOR)
    {
        return;
    }

    YYObjectBase* pAcc = _accessor->pObj;
    RValue* pSlot1 = pAcc->GetYYVar(1);
    if (pSlot1->kind == VALUE_UNSET)
    {
        _accessor->kind = VALUE_UNDEFINED;
        return;
    }

    CScriptRef* pFunc = (CScriptRef*)pSlot1->pObj;
    if (pFunc == NULL)
    {
        return;
    }

    CScript* pScript = pFunc->m_callScript;
    if (pScript != NULL)
    {
        YYObjectBase* pLocals = YYAllocLocalStackNew(g_nLocalVariables);
        if (pFunc->m_scope.kind == VALUE_OBJECT)
        {
            pLocals->m_pPrevObject = pFunc->m_scope.pObj;
        }

        RValue argumentsObject;
        memset(&argumentsObject, 0, sizeof(argumentsObject));
        argumentsObject.kind = VALUE_UNSET;
        if ((pScript->GetCode()->i_flags & 1) != 0)
        {
            CreateArgumentsObject(argumentsObject, pFunc, 1, pValue, false);
        }

        if (g_bProfile)
        {
            g_Profiler.Push(1, pScript->s_code->i_CodeIndex);
        }
        PushContextStack(pLocals);
        VM::Exec(pScript->s_code, set_this_value, set_this_value, &dummyResult, pLocals, 1, pValue, 0, argumentsObject.pObj);
        PopContextStack();
        if (g_bProfile)
        {
            g_Profiler.Pop();
        }
        if ((pScript->GetCode()->i_flags & 2) == 0)
        {
            YYObjectBase::Free(pLocals);
        }
    }
    else if (pFunc->m_callCpp != NULL)
    {
        PushContextStack(pFunc);
        pFunc->m_callCpp(dummyResult, (CInstance*)set_this_value, (CInstance*)set_this_value, 1, pValue);
        PopContextStack();
    }
    else
    {
        RValue* pBuiltin = pFunc->FindValue("[[Call_Cpp_Builtin]]");
        if (pBuiltin != NULL && pBuiltin->kind == VALUE_PTR)
        {
            TSetVarRoutine pSet = (TSetVarRoutine)pBuiltin->ptr;
            PushContextStack(pFunc);
            pSet((CInstance*)set_this_value, 0, pValue);
            PopContextStack();
        }
    }
}

// ============================================================================
// Call_ScriptRef (0x005a7270, Javascript_Core.cpp:1292)
// ============================================================================

EJSRetVal Call_ScriptRef(YYObjectBase* set_this_value, RValue* result, CScriptRef* call, int argc, RValue* args)
{
    YYObjectBase* pThis = (call->m_boundThis.kind == VALUE_OBJECT) ? call->m_boundThis.pObj : set_this_value;
    CScript* pScript = call->m_callScript;

    if (pScript != NULL)
    {
        YYObjectBase* pLocals = YYAllocLocalStackNew(g_nLocalVariables);
        if (call->m_scope.kind == VALUE_OBJECT)
        {
            pLocals->m_pPrevObject = call->m_scope.pObj;
        }

        if (length_slot == -1)
        {
            length_slot = Code_Variable_Find_Slot_From_Name(call, "length");
        }

        RValue* pLenVar = call->GetYYVar(length_slot);
        int expectedLen = (int)pLenVar->val;

        int callArgc = argc;
        RValue* pCallArgs = args;
        bool allocatedArgs = false;

        if (pLenVar->val > (double)argc && expectedLen > argc)
        {
            RValue* pPadded = (RValue*)MemoryManager::Alloc(sizeof(RValue) * expectedLen, __FILE__, __LINE__, true);
            memcpy(pPadded, args, sizeof(RValue) * argc);
            for (int i = argc; i < expectedLen; ++i)
            {
                pPadded[i].v64   = 0;
                pPadded[i].flags = 0;
                pPadded[i].kind  = VALUE_UNDEFINED;
            }
            pCallArgs     = pPadded;
            callArgc      = expectedLen;
            allocatedArgs = true;
        }

        RValue argumentsObject;
        argumentsObject.pObj = NULL;
        if ((pScript->GetCode()->i_flags & 1) != 0)
        {
            CreateArgumentsObject(argumentsObject, call, callArgc, pCallArgs, false);
        }

        if (g_bProfile)
        {
            g_Profiler.Push(1, pScript->s_code->i_CodeIndex);
        }
        VM::Exec(pScript->s_code, pThis, pThis, result, pLocals, callArgc, pCallArgs, 0, argumentsObject.pObj);
        if (g_bProfile)
        {
            g_Profiler.Pop();
        }

        if (allocatedArgs)
        {
            MemoryManager::Free(pCallArgs);
        }

        if ((pScript->GetCode()->i_flags & 2) == 0 && (pScript->GetCode()->i_flags & 1) == 0)
        {
            YYObjectBase::Free(pLocals);
        }
    }
    else if (call->m_callCpp != NULL)
    {
        PushContextStack(call);
        call->m_callCpp(*result, (CInstance*)pThis, (CInstance*)pThis, argc, args);
        PopContextStack();
    }

    return g_fDoExceptionUnwind ? EJSRV_PROPOGATE_EXCEPTION : EJSRV_OKAY;
}

// ============================================================================
// Call_RValue (0x005a7510, Javascript_Core.cpp:1385)
// ============================================================================

EJSRetVal Call_RValue(YYObjectBase* set_this_value, RValue* result, RValue* _call, int argc, RValue* args)
{
    if ((_call->kind & MASK_KIND_RVALUE) == VALUE_OBJECT && _call->pObj->m_kind == OBJECT_KIND_SCRIPTREF)
    {
        return Call_ScriptRef(set_this_value, result, (CScriptRef*)_call->pObj, argc, args);
    }
    return EJSRV_TYPE_ERROR;
}

// ============================================================================
// F_JS_ToNumber (0x005a7570, Javascript_Core.cpp:1426)
// ============================================================================

EJSRetVal F_JS_ToNumber(RValue& Result, RValue& input)
{
    switch (input.kind & MASK_KIND_RVALUE)
    {
    case VALUE_REAL:
    case VALUE_BOOL:
        Result.val  = input.val;
        Result.kind = VALUE_REAL;
        return EJSRV_OKAY;

    case VALUE_INT32:
        Result.val  = (double)input.v32;
        Result.kind = VALUE_REAL;
        return EJSRV_OKAY;

    case VALUE_INT64:
        Result.val  = (double)input.v64;
        Result.kind = VALUE_REAL;
        return EJSRV_OKAY;

    case VALUE_NULL:
        Result.val  = 0.0;
        Result.kind = VALUE_REAL;
        return EJSRV_OKAY;

    case VALUE_UNDEFINED:
        Result = s_JSnan;
        return EJSRV_OKAY;

    case VALUE_STRING:
    {
        const char* pCur = input.pRefString->m_thing;
        Result.kind = VALUE_REAL;

        if (pCur == NULL || *pCur == '\0')
        {
            Result.val = 0.0;
            return EJSRV_OKAY;
        }

        const char* pStart = pCur;
        for (;;)
        {
            yywchar ch = utf8_extract_char(&pCur);
            if (!JS_Core_IsToNumberWhitespace(ch))
            {
                pCur = pStart;
                break;
            }
            pStart = pCur;
            if (*pCur == '\0')
            {
                Result.val = 0.0;
                return EJSRV_OKAY;
            }
        }

        if (*pStart == '\0')
        {
            Result.val = 0.0;
            return EJSRV_OKAY;
        }

        const char* pPeek = pStart;
        char* endptr = (char*)pStart;
        yywchar firstCh = utf8_extract_char(&pPeek);

        if ((firstCh == '0' && pStart[1] == 'x') || pStart[1] == 'X')
        {
            const char* pHex = pStart + 2;
            if (!isValidRadixChar(*pHex, 16))
            {
                Result.v64 = 0x7FFFFFFFFFFFFFFFLL;
                return EJSRV_OKAY;
            }
            int accum = 0;
            while (*pHex != '\0' && isValidRadixChar(*pHex, 16))
            {
                accum = accum * 16 + getRadixChar(*pHex, 16);
                ++pHex;
            }
            endptr = (char*)pHex;
            Result.val = (double)accum;
        }
        else if (firstCh == '+')
        {
            if (strncmp(pStart, "+Infinity", 9) == 0)
            {
                Result.v64 = 0x7FF0000000000000LL;
                endptr = (char*)(pStart + 9);
            }
            else
            {
                Result.val = strtod(pStart, &endptr);
            }
        }
        else if (firstCh == '-')
        {
            if (strncmp(pStart, "-Infinity", 9) == 0)
            {
                Result.v64 = (int64)0xFFF0000000000000ULL;
                endptr = (char*)(pStart + 9);
            }
            else
            {
                Result.val = strtod(pStart, &endptr);
            }
        }
        else if (firstCh == 'I' && strncmp(pStart, "Infinity", 8) == 0)
        {
            Result.v64 = 0x7FF0000000000000LL;
            endptr = (char*)(pStart + 8);
        }
        else if ((firstCh >= '0' && firstCh <= '9') || firstCh == '.')
        {
            Result.val = strtod(pStart, &endptr);
        }

        const char* pTrail = endptr;
        const char* pTrailPrev = pTrail;
        while (*pTrailPrev != '\0')
        {
            yywchar ch = utf8_extract_char(&pTrail);
            if (!JS_Core_IsToNumberWhitespace(ch))
            {
                if (*pTrailPrev != '\0')
                {
                    Result.v64 = 0x7FFFFFFFFFFFFFFFLL;
                }
                return EJSRV_OKAY;
            }
            pTrailPrev = pTrail;
        }
        return EJSRV_OKAY;
    }

    case VALUE_OBJECT:
    {
        RValue prim;
        memset(&prim, 0, sizeof(prim));
        prim.kind = VALUE_UNSET;

        EJSRetVal rv = F_JS_ToPrimitive(prim, input, VALUE_REAL);
        if (rv != EJSRV_OKAY)
        {
            FREE_RValue(&prim);
            return rv;
        }

        rv = F_JS_ToNumber(Result, prim);
        FREE_RValue(&prim);
        return (rv == EJSRV_TYPE_ERROR) ? EJSRV_TYPE_ERROR : EJSRV_OKAY;
    }

    default:
        return EJSRV_OKAY;
    }
}

// ============================================================================
// yyisinf / F_JS_ToUint32 / F_JS_ToInt32 / F_JS_ToInteger (lines 1560-1611)
// ============================================================================

bool yyisinf(RValue& val)
{
    uint32 hi = (uint32)((uint64)val.v64 >> 32);
    return (~hi & 0x7FF00000u) == 0;
}

EJSRetVal F_JS_ToUint32(RValue& result, RValue& val)
{
    RValue num;
    memset(&num, 0, sizeof(num));
    num.kind = VALUE_UNSET;

    EJSRetVal rv = F_JS_ToNumber(num, val);
    if (rv != EJSRV_OKAY)
    {
        FREE_RValue(&num);
        return rv;
    }

    result.kind = VALUE_REAL;
    result.val  = 0.0;
    if (!isnan(num.val) && !yyisinf(num) && num.val != 0.0)
    {
        result.val = (double)(uint32)(int64)num.val;
    }
    return EJSRV_OKAY;
}

EJSRetVal F_JS_ToInt32(RValue& result, RValue& val)
{
    RValue num;
    memset(&num, 0, sizeof(num));
    num.kind = VALUE_UNSET;

    EJSRetVal rv = F_JS_ToNumber(num, val);
    if (rv != EJSRV_OKAY)
    {
        FREE_RValue(&num);
        return rv;
    }

    result.kind = VALUE_REAL;
    result.val  = 0.0;
    if (!isnan(num.val) && !yyisinf(num) && num.val != 0.0)
    {
        int absInt = abs((int)num.val);
        double sign = (num.val < 0.0) ? -1.0 : 1.0;
        double u = (double)(uint32)(int64)(sign * floor((double)absInt));
        if (u > 2147483648.0)
        {
            u -= 4294967296.0;
        }
        result.val = u;
    }
    return EJSRV_OKAY;
}

double F_JS_ToInteger(RValue& val)
{
    RValue num;
    memset(&num, 0, sizeof(num));
    num.kind = VALUE_UNSET;
    F_JS_ToNumber(num, val);

    if (isnan(num.val))
    {
        return 0.0;
    }
    if (yyisinf(num) || num.val == 0.0)
    {
        return num.val;
    }

    int absInt = abs((int)num.val);
    double sign = (num.val < 0.0) ? -1.0 : 1.0;
    return sign * floor((double)absInt);
}

// ============================================================================
// F_JS_IsNaN / F_JS_IsFinite (0x005a2e40, 0x005a2ee0, lines 1624-1639)
// ============================================================================

void F_JS_IsNaN(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    RValue num;
    memset(&num, 0, sizeof(num));
    num.kind = VALUE_UNSET;
    F_JS_ToNumber(num, arg[0]);

    Result.kind = VALUE_BOOL;
    Result.val  = 0.0;
    uint64 bits = (uint64)num.v64;
    if (isnan(num.val) && ((bits & 0x000FFFFFFFFFFFFFULL) != 0))
    {
        Result.val = 1.0;
    }
}

void F_JS_IsFinite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    RValue num;
    memset(&num, 0, sizeof(num));
    num.kind = VALUE_UNSET;
    F_JS_ToNumber(num, arg[0]);

    Result.kind = VALUE_BOOL;
    Result.val  = yyisinf(num) ? 0.0 : 1.0;
}

// ============================================================================
// F_JS_ToPrimitive (0x005a7a40, Javascript_Core.cpp:1654)
// ============================================================================

EJSRetVal F_JS_ToPrimitive(RValue& Result, RValue& input, int PreferredType)
{
    int kind = input.kind & MASK_KIND_RVALUE;
    switch (kind)
    {
    case VALUE_REAL:
    case VALUE_STRING:
    case VALUE_UNDEFINED:
    case VALUE_INT32:
    case VALUE_INT64:
    case VALUE_NULL:
    case VALUE_BOOL:
        COPY_RValue(&Result, &input);
        return EJSRV_OKAY;
    case VALUE_OBJECT:
        return F_JS_Object_DefaultValue(input.pObj, Result, PreferredType);
    default:
        YYError("unhandled type for F_JS_ToPrimitive (%d)", kind);
        return EJSRV_TYPE_ERROR;
    }
}

// ============================================================================
// F_JS_ToObject (reference overload) (0x005a4b80, Javascript_Core.cpp:1680)
// ============================================================================

EJSRetVal F_JS_ToObject(RValue& Result, RValue* input)
{
    switch (input->kind & MASK_KIND_RVALUE)
    {
    case VALUE_REAL:
        JS_Number_Constructor(Result, NULL, NULL, 1, input);
        return EJSRV_OKAY;
    case VALUE_STRING:
        JS_String(Result, NULL, NULL, 1, input);
        return EJSRV_OKAY;
    case VALUE_UNDEFINED:
    case VALUE_NULL:
        return EJSRV_TYPE_ERROR;
    case VALUE_OBJECT:
        COPY_RValue(&Result, input);
        return EJSRV_OKAY;
    case VALUE_INT32:
    case VALUE_INT64:
    case VALUE_BOOL:
        F_JSBooleanConstruct(Result, NULL, NULL, 1, input);
        return EJSRV_OKAY;
    default:
        YYError("unhandled type (%d) for F_JS_ToObject", input->kind);
        return EJSRV_TYPE_ERROR;
    }
}

// ============================================================================
// F_JS_ToString (0x005a4270, Javascript_Core.cpp:1714)
// ============================================================================

EJSRetVal F_JS_ToString(RValue& Result, RValue* v)
{
    Result.v64   = 0;
    Result.flags = 0;
    Result.kind  = VALUE_UNSET;

    const char* pStr = "[[unknown]]";
    char buf[268];

    switch (v->kind & MASK_KIND_RVALUE)
    {
    case VALUE_REAL:
    case VALUE_INT32:
    case VALUE_INT64:
    {
        double d = v->val;
        if (isnan(d))
        {
            pStr = "NaN";
        }
        else if (yyisinf(*v))
        {
            pStr = (d > 0.0) ? "Infinity" : "-Infinity";
        }
        else if (d == 0.0)
        {
            pStr = "0";
        }
        else
        {
            g_dfmt(buf, &v->val, 0, 256);
            pStr = buf;
        }
        YYCreateString(&Result, pStr);
        return EJSRV_OKAY;
    }

    case VALUE_STRING:
        COPY_RValue__Post(&Result, v);
        return EJSRV_OKAY;

    case VALUE_UNDEFINED:
        YYCreateString(&Result, "undefined");
        return EJSRV_OKAY;

    case VALUE_NULL:
        YYCreateString(&Result, "null");
        return EJSRV_OKAY;

    case VALUE_BOOL:
        YYCreateString(&Result, (v->val != 0.0) ? "true" : "false");
        return EJSRV_OKAY;

    case VALUE_OBJECT:
    {
        RValue prim;
        memset(&prim, 0, sizeof(prim));
        prim.kind = VALUE_UNSET;

        EJSRetVal rv = F_JS_ToPrimitive(prim, *v, VALUE_STRING);
        if (rv == EJSRV_PROPOGATE_EXCEPTION)
        {
            return EJSRV_PROPOGATE_EXCEPTION;
        }
        if (rv == EJSRV_TYPE_ERROR)
        {
            FREE_RValue(&prim);
            return EJSRV_TYPE_ERROR;
        }

        rv = F_JS_ToString(Result, &prim);
        FREE_RValue(&prim);
        return (rv == EJSRV_TYPE_ERROR) ? EJSRV_TYPE_ERROR : EJSRV_OKAY;
    }

    default:
        YYCreateString(&Result, pStr);
        return EJSRV_OKAY;
    }
}

// ============================================================================
// F_JSScriptRef (0x005a8c50, Javascript_Core.cpp:1797)
// ============================================================================

void F_JSScriptRef(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    int scriptIdx = YYGetInt32(arg, 0);
    CScript* pScript = Script_Data(scriptIdx);
    if (pScript == NULL)
    {
        return;
    }

    JS_StandardScriptRefConstructor(Result, selfinst, otherinst, argc, arg);
    CScriptRef* pRef = (CScriptRef*)Result.pObj;

    pRef->m_callCpp     = NULL;
    pRef->m_hasInstance = HasInstance;

    YYObjectBase* pScope = NULL;
    if (g_pCurrentExec != NULL)
    {
        pScope = g_pCurrentExec->pLocals;
        ++g_pCurrentExec->localCount;
    }
    pRef->m_scope.pObj = pScope;
    pRef->m_scope.kind = VALUE_OBJECT;
    DeterminePotentialRoot(pRef, pScope);

    CCode* pCode = pScript->s_code;
    pRef->m_code       = pCode;
    pRef->m_callScript = pScript;

    int numArgs = (pCode != NULL) ? pCode->i_args : 0;
    pRef->Add("length", numArgs, ERV_None);
    pRef->m_construct = F_JSObjectConstructor;

    YYObjectBase* pFuncProto = YYObjectBase::Alloc(g_nInstanceVariables, VALUE_UNSET, OBJECT_KIND_YYOBJECTBASE);
    pFuncProto->Add("constructor", Result.pObj, ERV_Writable | ERV_Configurable);
    pFuncProto->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    pFuncProto->m_class     = "FunctionPrototype";
    DeterminePotentialRoot(pFuncProto, g_YYJSStandardBuiltInObjectPrototype);

    RValue* pSlot0 = pRef->GetYYVar(0);
    pSlot0->pObj = pFuncProto;
    DeterminePotentialRoot(pRef, pFuncProto);
    pSlot0->kind  = VALUE_OBJECT;
    pSlot0->flags = ERV_Writable | ERV_Configurable;
}

// ============================================================================
// F_JSToObject (0x005a8fa0, Javascript_Core.cpp:1849)
// ============================================================================

EToObjectRetVal F_JSToObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    switch (arg[0].kind)
    {
    case VALUE_REAL:
    case VALUE_INT32:
        JS_Number_Constructor(Result, selfinst, otherinst, argc, arg);
        return ETORV_SUCCESS;
    case VALUE_STRING:
        JS_String(Result, selfinst, otherinst, argc, arg);
        return ETORV_SUCCESS;
    case VALUE_UNDEFINED:
    case VALUE_NULL:
        return ETORV_TYPEERROR;
    case VALUE_OBJECT:
        COPY_RValue(&Result, &arg[0]);
        return ETORV_SUCCESS;
    case VALUE_BOOL:
        F_JSBooleanConstruct(Result, selfinst, otherinst, argc, arg);
        return ETORV_SUCCESS;
    default:
        YYError("Calling ToObject on an unhandled type %d", arg[0].kind);
        return ETORV_SUCCESS;
    }
}

// ============================================================================
// F_JSError / F_JSPrint / F_JSTypeof / F_JSNew / F_JSDelete (lines 1882-1956)
// ============================================================================

void F_JSError(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    YYError(YYGetString(arg, 0));
}

void F_JSPrint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    dbg_csol.Output(YYGetString(arg, 0));
}

void F_JSTypeof(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* pTypeStr = "[[unknown]]";
    switch (arg[0].kind & MASK_KIND_RVALUE)
    {
    case VALUE_REAL:
    case VALUE_INT32:
    case VALUE_INT64:
        pTypeStr = "number";
        break;
    case VALUE_STRING:
        pTypeStr = "string";
        break;
    case VALUE_UNDEFINED:
    case VALUE_UNSET:
        pTypeStr = "undefined";
        break;
    case VALUE_OBJECT:
        if (arg[0].pObj != NULL && arg[0].pObj->m_kind == OBJECT_KIND_SCRIPTREF)
        {
            pTypeStr = "function";
        }
        else
        {
            pTypeStr = "object";
        }
        break;
    case VALUE_NULL:
        pTypeStr = "object";
        break;
    case VALUE_BOOL:
        pTypeStr = "boolean";
        break;
    default:
        pTypeStr = "[[unknown]]";
        break;
    }
    YYCreateString(&Result, pTypeStr);
}

void F_JSNew(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;

    int kind = arg[0].kind & MASK_KIND_RVALUE;
    if (argc > 0 && kind == VALUE_OBJECT)
    {
        if (arg[0].pObj->m_kind == OBJECT_KIND_SCRIPTREF)
        {
            CScriptRef* pRef = (CScriptRef*)arg[0].pObj;
            if (pRef->m_construct != NULL)
            {
                PushContextStack(pRef);
                pRef->m_construct(Result, (CInstance*)pRef, otherinst, argc - 1, arg + 1);
                PopContextStack();
            }
            else
            {
                JSThrowTypeError("Trying to construct something that does not have a constructor");
            }
        }
        else
        {
            JSThrowTypeError("Trying to construct something that isn't a function");
        }
    }
    else if (kind == VALUE_UNSET)
    {
        JSThrowReferenceError("Trying to find a constructor which does not exist");
    }
    else
    {
        JSThrowTypeError("Trying to construct something which isn't an object");
    }
}

void F_JSDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    FREE_RValue(&arg[0]);
    Result.kind = VALUE_UNDEFINED;
    Result.v32  = 0;
}

// ============================================================================
// Exception handling & stack unwinding (lines 1970-2131)
// ============================================================================

void F_JSTryHook(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    VMCall* pFrame = (VMCall*)g_pCurrentExec->pBP;
    if (pFrame != NULL)
    {
        VMTry* pTry = new VMTry();
        pTry->pPrev       = pFrame->pTry;
        pTry->offsCatch   = YYGetInt32(arg, 0);
        pTry->offsFinally = YYGetInt32(arg, 1);
        pFrame->pTry = pTry;
    }
}

void F_JSTryUnHook(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    VMCall* pFrame = (VMCall*)g_pCurrentExec->pBP;
    if (pFrame != NULL && pFrame->pTry != NULL)
    {
        VMTry* pTry = pFrame->pTry;
        pFrame->pTry = pTry->pPrev;
        delete pTry;
    }
}

void F_JSFinishCatch(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    g_fThrownExceptionUnwinding = false;
    g_caughtExec = NULL;
}

void UnwindExceptionStack()
{
    VMExec* pExec = g_pCurrentExec;
    bool caught = false;

    while (pExec != NULL && !caught)
    {
        uint8* pSP = pExec->pBP;
        while (pExec->retCount > 0 && pExec->pBP != NULL && ((VMCall*)pExec->pBP)->pTry == NULL)
        {
            pSP = PerformReturn(pSP, pExec);
        }

        g_pExceptionSP       = pSP;
        g_fDoExceptionUnwind = true;

        if (pExec->pBP != NULL)
        {
            VMTry* pTry = ((VMCall*)pExec->pBP)->pTry;
            if (pTry != NULL)
            {
                int targetOffs = (pTry->offsCatch != -1) ? pTry->offsCatch : pTry->offsFinally;
                if (targetOffs != -1)
                {
                    pExec->offs  = targetOffs;
                    pExec->boffs = pExec->jt[targetOffs / 4];
                    g_caughtExec = pExec;
                    caught       = true;
                }
            }
        }

        pExec = pExec->pNext;
    }

    if (!caught)
    {
        g_fDoExceptionUnwind = false;
        RValue strVal;
        memset(&strVal, 0, sizeof(strVal));
        strVal.kind = VALUE_UNSET;
        F_JS_ToString(strVal, &g_exceptionVar);
        if (strVal.pRefString != NULL)
        {
            int slot = Code_Variable_Find_Slot_From_Local_Name("callstack");
            const char* pCallstack = "NO CALLSTACK";
            if (g_exceptionVar.pObj->HasValue("callstack"))
            {
                pCallstack = g_exceptionVar.pObj->GetYYVar(slot)->pRefString->m_thing;
            }
            YYError("Unable to find a handler for exception %s\n%s\n", strVal.pRefString->m_thing, pCallstack);
        }
    }
}

void F_JSFinishFinally(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    if (g_fThrownExceptionUnwinding)
    {
        UnwindExceptionStack();
        Result = g_exceptionVar;
    }
}

void F_JSThrow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    COPY_RValue(&g_exceptionVar, &arg[0]);
    g_fThrownExceptionUnwinding = true;
    UnwindExceptionStack();
}

void JSThrowTypeError(const char* _pMessage)
{
    RValue msgArg;
    RValue errObj;
    RValue dummy;
    memset(&msgArg, 0, sizeof(msgArg));
    memset(&errObj, 0, sizeof(errObj));
    memset(&dummy,  0, sizeof(dummy));

    YYCreateString(&msgArg, _pMessage);
    NativeErrorCall("TypeError", JS_Standard_Builtin_TypeError_Prototype, errObj, NULL, NULL, 1, &msgArg);
    F_JSThrow(dummy, NULL, NULL, 1, &errObj);

    FREE_RValue(&msgArg);
    FREE_RValue(&errObj);
    FREE_RValue(&dummy);
}

void JSThrowSyntaxError(const char* _pMessage)
{
    RValue msgArg;
    RValue errObj;
    RValue dummy;
    memset(&msgArg, 0, sizeof(msgArg));
    memset(&errObj, 0, sizeof(errObj));
    memset(&dummy,  0, sizeof(dummy));

    YYCreateString(&msgArg, _pMessage);
    NativeErrorCall("SyntaxError", JS_Standard_Builtin_SyntaxError_Prototype, errObj, NULL, NULL, 1, &msgArg);
    F_JSThrow(dummy, NULL, NULL, 1, &errObj);

    FREE_RValue(&msgArg);
    FREE_RValue(&errObj);
    FREE_RValue(&dummy);
}

void JSThrowRangeError(const char* _pMessage)
{
    RValue msgArg;
    RValue errObj;
    RValue dummy;
    memset(&msgArg, 0, sizeof(msgArg));
    memset(&errObj, 0, sizeof(errObj));
    memset(&dummy,  0, sizeof(dummy));

    YYCreateString(&msgArg, _pMessage);
    NativeErrorCall("RangeError", JS_Standard_Builtin_RangeError_Prototype, errObj, NULL, NULL, 1, &msgArg);
    F_JSThrow(dummy, NULL, NULL, 1, &errObj);

    FREE_RValue(&msgArg);
    FREE_RValue(&errObj);
    FREE_RValue(&dummy);
}

void JSThrowReferenceError(const char* _pMessage)
{
    RValue msgArg;
    RValue errObj;
    RValue dummy;
    memset(&msgArg, 0, sizeof(msgArg));
    memset(&errObj, 0, sizeof(errObj));
    memset(&dummy,  0, sizeof(dummy));

    YYCreateString(&msgArg, _pMessage);
    NativeErrorCall("ReferenceError", JS_Standard_Builtin_ReferenceError_Prototype, errObj, NULL, NULL, 1, &msgArg);
    F_JSThrow(dummy, NULL, NULL, 1, &errObj);

    FREE_RValue(&msgArg);
    FREE_RValue(&errObj);
    FREE_RValue(&dummy);
}

// ============================================================================
// JS_Global_abstractRelationalComparison (0x005a99d0, Javascript_Core.cpp:2278)
// ============================================================================

EJSRetVal JS_Global_abstractRelationalComparison(RValue& result, RValue& left, RValue& right, bool leftFirst)
{
    result.kind = VALUE_REAL;

    RValue px;
    RValue py;
    memset(&px, 0, sizeof(px));
    px.kind = VALUE_UNSET;
    memset(&py, 0, sizeof(py));
    py.kind = VALUE_UNSET;

    EJSRetVal rv = EJSRV_OKAY;
    if (leftFirst)
    {
        rv = F_JS_ToPrimitive(px, left, VALUE_REAL);
        if (rv == EJSRV_OKAY)
        {
            rv = F_JS_ToPrimitive(py, right, VALUE_REAL);
        }
    }
    else
    {
        rv = F_JS_ToPrimitive(py, right, VALUE_REAL);
        if (rv == EJSRV_OKAY)
        {
            rv = F_JS_ToPrimitive(px, left, VALUE_REAL);
        }
    }

    if (rv != EJSRV_OKAY)
    {
        if (rv == EJSRV_TYPE_ERROR)
        {
            JSThrowTypeError("Comparison failed to convert left argument to primitive value.");
            return EJSRV_TYPE_ERROR;
        }
        return rv;
    }

    if ((px.kind & MASK_KIND_RVALUE) == VALUE_STRING && (py.kind & MASK_KIND_RVALUE) == VALUE_STRING)
    {
        const char* sx = px.pRefString->m_thing;
        const char* sy = py.pRefString->m_thing;

        if (strncmp(sx, sy, strlen(sy)) == 0)
        {
            result.val = 0.0;
            return EJSRV_OKAY;
        }
        if (strncmp(sy, sx, strlen(sx)) == 0)
        {
            result.val = 1.0;
            return EJSRV_OKAY;
        }

        const char* pxCur = sx;
        const char* pyCur = sy;
        for (;;)
        {
            int cx = *pxCur;
            if ((cx & 0x80) == 0)
            {
                ++pxCur;
            }
            else if ((cx & 0x10) != 0)
            {
                cx = ((cx & 0x07) << 18) | ((pxCur[1] & 0x3F) << 12) | ((pxCur[2] & 0x3F) << 6) | (pxCur[3] & 0x3F);
                pxCur += 4;
            }
            else if ((cx & 0x20) != 0)
            {
                cx = ((cx & 0x0F) << 12) | ((pxCur[1] & 0x3F) << 6) | (pxCur[2] & 0x3F);
                pxCur += 3;
            }
            else
            {
                cx = ((cx & 0x1F) << 6) | (pxCur[1] & 0x3F);
                pxCur += 2;
            }

            int cy = *pyCur;
            if ((cy & 0x80) == 0)
            {
                ++pyCur;
            }
            else if ((cy & 0x10) != 0)
            {
                cy = ((cy & 0x07) << 18) | ((pyCur[1] & 0x3F) << 12) | ((pyCur[2] & 0x3F) << 6) | (pyCur[3] & 0x3F);
                pyCur += 4;
            }
            else if ((cy & 0x20) != 0)
            {
                cy = ((cy & 0x0F) << 12) | ((pyCur[1] & 0x3F) << 6) | (pyCur[2] & 0x3F);
                pyCur += 3;
            }
            else
            {
                cy = ((cy & 0x1F) << 6) | (pyCur[1] & 0x3F);
                pyCur += 2;
            }

            if (cx == 0 || cy == 0)
            {
                YYError("I don't think we should get here...");
                result.val = 1.0;
                return EJSRV_OKAY;
            }
            if (cx != cy)
            {
                result.val = (cx < cy) ? 1.0 : 0.0;
                return EJSRV_OKAY;
            }
        }
    }

    RValue nx;
    RValue ny;
    memset(&nx, 0, sizeof(nx));
    nx.kind = VALUE_UNSET;
    memset(&ny, 0, sizeof(ny));
    ny.kind = VALUE_UNSET;

    F_JS_ToNumber(nx, px);
    F_JS_ToNumber(ny, py);

    double dx = nx.val;
    double dy = ny.val;

    if (isnan(dx) || isnan(dy))
    {
        result.kind = VALUE_UNDEFINED;
        return EJSRV_OKAY;
    }

    if (dx == dy || (dx == 0.0 && dy == 0.0))
    {
        result.val = 0.0;
        return EJSRV_OKAY;
    }

    if (yyisinf(nx) && dx > 0.0)
    {
        result.val = 0.0;
        return EJSRV_OKAY;
    }

    if (yyisinf(ny))
    {
        if (dy > 0.0)
        {
            result.val = 1.0;
            return EJSRV_OKAY;
        }
        if (dy < 0.0)
        {
            result.val = 0.0;
            return EJSRV_OKAY;
        }
    }

    if (yyisinf(nx) && dx < 0.0)
    {
        result.val = 1.0;
        return EJSRV_OKAY;
    }

    result.val = (dx < dy) ? 1.0 : 0.0;
    return EJSRV_OKAY;
}

// ============================================================================
// IsNotCompatibleKind (0x005a9e40, Javascript_Core.cpp:2393)
// ============================================================================

bool IsNotCompatibleKind(int _left, int _right)
{
    if (_left == _right)
    {
        return false;
    }

    bool leftNum  = (_left  == VALUE_REAL || _left  == VALUE_INT32 || _left  == VALUE_INT64 || _left  == VALUE_BOOL);
    bool rightNum = (_right == VALUE_REAL || _right == VALUE_INT32 || _right == VALUE_INT64 || _right == VALUE_BOOL);
    return !(leftNum && rightNum);
}

// ============================================================================
// JS_Global_abstractStrictEqualityComparison (0x005a9e80, line 2417)
// ============================================================================

bool JS_Global_abstractStrictEqualityComparison(RValue& left, RValue& right)
{
    int leftKind  = left.kind  & MASK_KIND_RVALUE;
    int rightKind = right.kind & MASK_KIND_RVALUE;

    if (IsNotCompatibleKind(leftKind, rightKind))
    {
        return false;
    }

    switch (leftKind)
    {
    case VALUE_REAL:
    {
        double dy = REAL_RValue_Ex(&right);
        double dx = left.val;
        if (isnan(dx) || isnan(dy))
        {
            return false;
        }
        if (dx == dy)
        {
            return true;
        }
        if (dx == 0.0 && dy == 0.0)
        {
            return true;
        }
        return false;
    }
    case VALUE_STRING:
        return strcmp(left.pRefString->m_thing, right.pRefString->m_thing) == 0;
    case VALUE_UNDEFINED:
    case VALUE_NULL:
        return true;
    case VALUE_OBJECT:
        return left.pObj == right.pObj;
    case VALUE_BOOL:
    {
        double dy = REAL_RValue_Ex(&right);
        return left.val == dy;
    }
    default:
        return false;
    }
}

// ============================================================================
// JS_Global_abstractEqualityComparison (0x005a9fa0, line 2475)
// ============================================================================

EJSRetVal JS_Global_abstractEqualityComparison(RValue& result, RValue& left, RValue& right)
{
    int leftKind  = left.kind  & MASK_KIND_RVALUE;
    int rightKind = right.kind & MASK_KIND_RVALUE;

    if (leftKind == rightKind)
    {
        switch (leftKind)
        {
        case VALUE_REAL:
            if (isnan(left.val) || isnan(right.val))
            {
                result.val = 0.0;
                return EJSRV_OKAY;
            }
            if (left.val == right.val || (left.val == 0.0 && right.val == 0.0))
            {
                result.val = 1.0;
                return EJSRV_OKAY;
            }
            result.val = 0.0;
            return EJSRV_OKAY;
        case VALUE_STRING:
            result.val = (strcmp(left.pRefString->m_thing, right.pRefString->m_thing) == 0) ? 1.0 : 0.0;
            return EJSRV_OKAY;
        case VALUE_UNDEFINED:
        case VALUE_NULL:
            result.val = 1.0;
            return EJSRV_OKAY;
        case VALUE_OBJECT:
            result.val = (left.pObj == right.pObj) ? 1.0 : 0.0;
            return EJSRV_OKAY;
        case VALUE_BOOL:
            result.val = (left.val == right.val) ? 1.0 : 0.0;
            return EJSRV_OKAY;
        default:
            result.val = 0.0;
            return EJSRV_OKAY;
        }
    }

    if ((leftKind == VALUE_UNDEFINED && rightKind == VALUE_NULL) ||
        (leftKind == VALUE_NULL && rightKind == VALUE_UNDEFINED))
    {
        result.val = 1.0;
        return EJSRV_OKAY;
    }

    if (leftKind == VALUE_REAL && rightKind == VALUE_STRING)
    {
        RValue numRight;
        memset(&numRight, 0, sizeof(numRight));
        numRight.kind = VALUE_UNSET;
        EJSRetVal rv = F_JS_ToNumber(numRight, right);
        if (rv != EJSRV_OKAY)
        {
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Failed to convert right-hand-side of == to a number.");
            }
            FREE_RValue(&numRight);
            return rv;
        }
        rv = JS_Global_abstractEqualityComparison(result, left, numRight);
        FREE_RValue(&numRight);
        return rv;
    }

    if (leftKind == VALUE_STRING && rightKind == VALUE_REAL)
    {
        RValue numLeft;
        memset(&numLeft, 0, sizeof(numLeft));
        numLeft.kind = VALUE_UNSET;
        EJSRetVal rv = F_JS_ToNumber(numLeft, left);
        if (rv != EJSRV_OKAY)
        {
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Failed to convert left-hand-side of == to a number.");
            }
            FREE_RValue(&numLeft);
            return rv;
        }
        rv = JS_Global_abstractEqualityComparison(result, numLeft, right);
        FREE_RValue(&numLeft);
        return rv;
    }

    if (leftKind == VALUE_BOOL)
    {
        RValue numLeft;
        memset(&numLeft, 0, sizeof(numLeft));
        numLeft.kind = VALUE_UNSET;
        EJSRetVal rv = F_JS_ToNumber(numLeft, left);
        if (rv != EJSRV_OKAY)
        {
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Failed to convert left-hand-side of == to a number.");
            }
            FREE_RValue(&numLeft);
            return rv;
        }
        rv = JS_Global_abstractEqualityComparison(result, numLeft, right);
        FREE_RValue(&numLeft);
        return rv;
    }

    if (rightKind == VALUE_BOOL)
    {
        RValue numRight;
        memset(&numRight, 0, sizeof(numRight));
        numRight.kind = VALUE_UNSET;
        EJSRetVal rv = F_JS_ToNumber(numRight, right);
        if (rv != EJSRV_OKAY)
        {
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Failed to convert right-hand-side of == to a number.");
            }
            FREE_RValue(&numRight);
            return rv;
        }
        rv = JS_Global_abstractEqualityComparison(result, left, numRight);
        FREE_RValue(&numRight);
        return rv;
    }

    if ((leftKind == VALUE_REAL || leftKind == VALUE_STRING) && rightKind == VALUE_OBJECT)
    {
        RValue primRight;
        memset(&primRight, 0, sizeof(primRight));
        primRight.kind = VALUE_UNSET;
        EJSRetVal rv = F_JS_ToPrimitive(primRight, right, VALUE_REAL);
        if (rv != EJSRV_OKAY)
        {
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Failed to convert right-hand-side of == to a primitive.");
            }
            FREE_RValue(&primRight);
            return rv;
        }
        rv = JS_Global_abstractEqualityComparison(result, left, primRight);
        FREE_RValue(&primRight);
        return rv;
    }

    if ((rightKind == VALUE_REAL || rightKind == VALUE_STRING) && leftKind == VALUE_OBJECT)
    {
        RValue primLeft;
        memset(&primLeft, 0, sizeof(primLeft));
        primLeft.kind = VALUE_UNSET;
        EJSRetVal rv = F_JS_ToPrimitive(primLeft, left, VALUE_REAL);
        if (rv == EJSRV_TYPE_ERROR)
        {
            rv = F_JS_ToPrimitive(primLeft, left, VALUE_REAL);
        }
        if (rv != EJSRV_OKAY)
        {
            if (rv == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Failed to convert left-hand-side of == to a primitive.");
            }
            FREE_RValue(&primLeft);
            return rv;
        }
        rv = JS_Global_abstractEqualityComparison(result, primLeft, right);
        FREE_RValue(&primLeft);
        return rv;
    }

    result.val = 0.0;
    return EJSRV_OKAY;
}
