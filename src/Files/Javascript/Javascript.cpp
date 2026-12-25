// ============================================================================
// Files/Javascript/Javascript.cpp
// Top-level unity-build translation unit for the embedded ECMAScript 5.1 /
// JavaScript runtime, including David M. Gay's gdtoa routines, utf8proc
// Unicode case-folding tables, all Javascript_*.cpp subsystems in original
// DWARF compilation order, and InitJavaScriptFunctions().
// ============================================================================

#include "Files/Javascript/Javascript.h"
#include "Files/Code/Code_Function.h"

// David M. Gay gdtoa binary-to-decimal conversion routines
#include "Files/Javascript/misc.cpp"
#include "Files/Javascript/gmisc.cpp"
#include "Files/Javascript/dmisc.cpp"
#include "Files/Javascript/dtoa.cpp"
#include "Files/Javascript/g__fmt.cpp"
#include "Files/Javascript/g_dfmt.cpp"

// Unicode case-folding property tables
#include "Files/Javascript/utf8proc.cpp"

// Embedded ECMAScript 5.1 runtime modules (original unity-build order)
#include "Files/Javascript/Javascript_Core.cpp"
#include "Files/Javascript/Javascript_Function.cpp"
#include "Files/Javascript/Javascript_Object.cpp"
#include "Files/Javascript/Javascript_String.cpp"
#include "Files/Javascript/Javascript_Array.cpp"
#include "Files/Javascript/Javascript_Math.cpp"
#include "Files/Javascript/Javascript_Boolean.cpp"
#include "Files/Javascript/Javascript_Error.cpp"
#include "Files/Javascript/Javascript_Number.cpp"
#include "Files/Javascript/Javascript_Date.cpp"
#include "Files/Javascript/JavaScript_RegExp.cpp"
#include "Files/Javascript/Javascript_JSON.cpp"
#include "Files/Javascript/Javascript_Arguments.cpp"

// ============================================================================
// Register all built-in JavaScript VM helper functions (Javascript.cpp:58)
// ============================================================================

void InitJavaScriptFunctions()
{
    Function_Add("$PRINT",                    F_JSPrint,                1, true);
    Function_Add("$FAIL",                     F_JSError,                1, true);
    Function_Add("$ERROR",                    F_JSError,                1, true);
    Function_Add("ERROR",                     F_JSError,                1, true);
    Function_Add("testFailed",                F_JSError,                1, true);
    Function_Add("@@typeof@@",                F_JSTypeof,               1, true);
    Function_Add("@@new@@",                   F_JSNew,                  1, true);
    Function_Add("@@delete@@",                F_JSDelete,               1, true);
    Function_Add("@@try_hook@@",              F_JSTryHook,              2, true);
    Function_Add("@@try_unhook@@",            F_JSTryUnHook,            0, true);
    Function_Add("@@throw@@",                 F_JSThrow,                1, true);
    Function_Add("@@finish_catch@@",          F_JSFinishCatch,          0, true);
    Function_Add("@@finish_finally@@",        F_JSFinishFinally,        0, true);
    Function_Add("@@script_ref@@",            F_JSScriptRef,            0, true);
    Function_Add("@@instanceof@@",            F_JSInstanceOf,           2, true);
    Function_Add("@@This@@",                  F_JSThis,                 0, true);
    Function_Add("@@Null@@",                  F_JSNull,                 0, true);
    Function_Add("@@Other@@",                 F_JSOther,                0, true);
    Function_Add("@@GlobalScope@@",           F_JSGlobalScope,          0, true);
    Function_Add("@@NewGMLArray@@",           F_NewGMLArray,            0, true);
    Function_Add("@@NewArray@@",              F_JSNewArray,             0, true);
    Function_Add("@@NewObject@@",             F_JSNewObject,            0, true);
    Function_Add("@@NewProperty@@",           F_JSNewProperty,          0, true);
    Function_Add("@@ForInIterator@@",         F_JSForInIterator,        0, true);
    Function_Add("@@ForInIteratorGetNext@@",  F_JSForInIteratorGetNext, 0, true);
    Function_Add("@@ForInIteratorDelete@@",   F_JSForInIteratorDelete,  0, true);
}
