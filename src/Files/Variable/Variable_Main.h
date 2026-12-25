#ifndef __VARIABLE_MAIN_H__
#define __VARIABLE_MAIN_H__

// ============================================================================
// Files/Variable/Variable_Main.h
// Built-in variable registry, global/scope variable management, and direct /
// object-indexed variable lookup & assignment entry points.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Platform/cARRAY_STRUCTURE.h"
#include "Files/Support/yoyo_unordered_hash.h"

class CInstance;
class YYObjectBase;
class IBuffer;

// Maximum number of registered built-in GML variables
const int MAXVARIABLES = 500;

typedef bool (*TGetVarRoutine)(CInstance*, int, RValue*);
typedef bool (*TSetVarRoutine)(CInstance*, int, RValue*);

// ============================================================================
// Built-in variable descriptor entry (Files/Variable/Variable_Main.h:42, sizeof == 16)
// ============================================================================

typedef struct RVariableRoutine_t
{
    /* +0x0000 */ String         f_name;
    /* +0x0004 */ TGetVarRoutine f_getroutine;
    /* +0x0008 */ TSetVarRoutine f_setroutine;
    /* +0x000c */ bool           f_canset;
} RVariableRoutine;

YY_LAYOUT_ASSERT(sizeof(RVariableRoutine_t) == 16, "RVariableRoutine_t size mismatch");
YY_LAYOUT_ASSERT(offsetof(RVariableRoutine_t, f_name) == 0, "RVariableRoutine_t::f_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RVariableRoutine_t, f_getroutine) == 4, "RVariableRoutine_t::f_getroutine offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RVariableRoutine_t, f_setroutine) == 8, "RVariableRoutine_t::f_setroutine offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RVariableRoutine_t, f_canset) == 12, "RVariableRoutine_t::f_canset offset mismatch");

// ============================================================================
// Global variable tables (defined in Variable_Main.cpp)
// ============================================================================

extern RVariableRoutine                 builtin_variables[MAXVARIABLES];
extern int                              builtin_numb;
extern cARRAY_STRUCTURE<bool>           globdecl;
extern CHashMap<const char*, int, 7>*   g_builtinVarLookup;

// ============================================================================
// Variable management functions
// ============================================================================

void   Variable_Global_Init();
void   Variable_Global_Declare(int var_ind);
bool   Variable_Global_Declared(int var_ind);

bool   Variable_Scope_DeleteVar(int var_ind, int arr_ind);
void   Variable_Scope_SetVar(int var_ind, int arr_ind, RValue* val);
bool   Variable_Scope_GetVar(int var_ind, int arr_ind, RValue* val);

void   Variable_Global_SetVar(int var_ind, int arr_ind, RValue* val);
bool   Variable_Global_GetVar(int var_ind, int arr_ind, RValue* val);

void   Variable_BuiltIn_Add(String name, TGetVarRoutine getroutine, TSetVarRoutine setroutine, bool canset);
int    Variable_BuiltIn_Find(String name);
String Variable_BuiltIn_Find_Name(int ind);

bool   Variable_GetValue_Direct(YYObjectBase* inst, int var_ind, int array_ind, RValue* res);
bool   Variable_SetValue_Direct(YYObjectBase* inst, int var_ind, int array_ind, RValue* res);
bool   Variable_GetValue(int obj_ind, int var_ind, int array_ind, RValue* res);
String Variable_GetObjectName(int obj_ind, int var_ind);
bool   YYGML_Variable_GetValue(int obj_ind, int var_ind, int array_ind, RValue* res);
bool   Variable_SetValue(int obj_ind, int var_ind, int array_ind, RValue* res);
bool   YYGML_Variable_SetValue(int obj_ind, int var_ind, int array_ind, RValue* res);

void   Variable_Global_Serialise(IBuffer* _buffer);
bool   Variable_Global_DeSerialise(IBuffer* _buffer);
void   FINALIZE_Variable_Main();

#endif // __VARIABLE_MAIN_H__
