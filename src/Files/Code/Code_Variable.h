#ifndef __CODE_VARIABLE_H__
#define __CODE_VARIABLE_H__

// ============================================================================
// Files/Code/Code_Variable.h
// Variable scope enumeration, per-function local variable metadata, and
// global / instance / local variable name & slot resolution tables.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Support/yoyo_unordered_hash.h"

class YYObjectBase;

// ============================================================================
// Variable lookup scope classification (Files/Code/Code_Variable.h:81)
// ============================================================================

enum EVariableType
{
    EGLOBAL        = 0,
    EINSTANCE      = 1,
    ELOCAL         = 2,
    E_TYPE_UNKNOWN = 3,
};

YY_LAYOUT_ASSERT(sizeof(EVariableType) == 4, "EVariableType size mismatch");

// ============================================================================
// Per-function local variable name table (Files/Code/Code_Variable.h:110, sizeof == 12)
// ============================================================================

struct SLocalVariablesForFunction
{
    /* +0x0000 */ const char* functionName;
    /* +0x0004 */ int         numVariables;
    /* +0x0008 */ char**      variableNames;
};

YY_LAYOUT_ASSERT(sizeof(SLocalVariablesForFunction) == 12, "SLocalVariablesForFunction size mismatch");
YY_LAYOUT_ASSERT(offsetof(SLocalVariablesForFunction, functionName)  == 0x00, "SLocalVariablesForFunction::functionName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SLocalVariablesForFunction, numVariables)  == 0x04, "SLocalVariablesForFunction::numVariables offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SLocalVariablesForFunction, variableNames) == 0x08, "SLocalVariablesForFunction::variableNames offset mismatch");

// ============================================================================
// Global variable name & slot registries (defined in Files/Code/Code_Variable.cpp)
// ============================================================================

extern String*                        VarNames;
extern int                            VarNumb;
extern SLocalVariablesForFunction*    g_localVariableNamesForFunctions;
extern int                            g_numFunctionsForLocalVars;
extern cARRAY_OF_POINTERS             g_VarNamesGlobal;
extern cARRAY_OF_POINTERS             g_VarNamesInstance;
extern cARRAY_OF_POINTERS             g_VarNamesLocal;
extern CHashMap<const char*, int, 7>* g_instanceVarLookup;

// ============================================================================
// Variable name and slot resolution API
// ============================================================================

int    Variable_FindName(String name);
int    Variable_FindNameNoAlloc(String name);
String Variable_GetName(int numb);
int    New_Code_Variable_Find(String name, EVariableType _type);
int    Code_Variable_Find(String name);
void   Code_Variable_Init(int num_global, int num_instance, int num_local);
int    Code_Variable_Find_Set(String name, int scope, int setme);
int    Code_Variable_Find_Slot_From_Name(YYObjectBase* obj, String name);
int    Code_Variable_FindAlloc_Slot_From_Name(YYObjectBase* obj, String name);
int    Code_Variable_Find_Slot_From_Local_Name(String name);
int    Code_Variable_Find_Slot_From_Global_Name(String name);
String Variable_GetName_Scope(const char* fn_name, int scope, int numb);
void   Code_Variable_Read_Local_Names(uint8* _pChunk);
String Code_Variable_Find_Name(const char* fn_name, int objind, int varind);
void   FINALIZE_Code_Variable();

#endif // __CODE_VARIABLE_H__
