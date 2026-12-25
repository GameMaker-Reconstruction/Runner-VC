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
    /* +0x0000 */ char         f_name[64];
    /* +0x0040 */ TRoutine     f_routine;
    /* +0x0044 */ int          f_argnumb;
    /* +0x0048 */ bool         f_regonly;
    /* +0x004c */ unsigned int m_UsageCount;
};

YY_LAYOUT_ASSERT(sizeof(RFunction) == 80, "RFunction size mismatch");
YY_LAYOUT_ASSERT(offsetof(RFunction, f_name)       == 0x00, "RFunction::f_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RFunction, f_routine)    == 0x40, "RFunction::f_routine offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RFunction, f_argnumb)    == 0x44, "RFunction::f_argnumb offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RFunction, f_regonly)    == 0x48, "RFunction::f_regonly offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RFunction, m_UsageCount) == 0x4c, "RFunction::m_UsageCount offset mismatch");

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
