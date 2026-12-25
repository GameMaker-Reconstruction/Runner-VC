#ifndef __CODE_FUNCTION_H__
#define __CODE_FUNCTION_H__

// ============================================================================
// Files/Code/Code_Function.h
// Built-in GML function table entry descriptor (`RFunction`), routine callback
// typedef (`TRoutine`), and built-in/script/extension function lookup API.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"

class CInstance;

#ifndef __YY_TPOINTERTOOBJECT_DEFINED__
#define __YY_TPOINTERTOOBJECT_DEFINED__
typedef void* TPointerToObject;
#endif

// Built-in GML C++ routine callback signature (Files/Code/Code_Function.h:70)
typedef void (*TRoutine)(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// ============================================================================
// Built-in function descriptor entry (Files/Code/Code_Function.h:36, sizeof == 80)
// ============================================================================

struct RFunction
{
    char         f_name[64];
    TRoutine     f_routine;
    int          f_argnumb;
    bool         f_regonly;
    unsigned int m_UsageCount;
};

// ============================================================================
// Global built-in function registry (defined in Files/Code/Code_Function.cpp)
// ============================================================================

extern RFunction* the_functions;
extern int        the_numb;

// ============================================================================
// Function table registration, replacement, and lookup API
// ============================================================================

void Code_Function_GET_the_function(int idx, String* name, TPointerToObject* routine, int* argnumb, int* regonly);
void Function_Add(String name, TRoutine routine, int argnumb, bool regonly);
void Function_Replace(String name, TRoutine routine);
int  Function_GetArguments(int ind);
bool Code_Function_Find(String name, int* ind);
void FINALIZE_Code_Function();

#endif // __CODE_FUNCTION_H__
