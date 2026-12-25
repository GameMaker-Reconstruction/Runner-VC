#ifndef __CODE_CONSTANT_H__
#define __CODE_CONSTANT_H__

// ============================================================================
// Files/Code/Code_Constant.h
// Built-in and user-defined GML constant table registration, lookup, and
// initialization/teardown API.
// ============================================================================

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"

// ============================================================================
// Global constant table storage (defined in Files/Code/Code_Constant.cpp)
// ============================================================================

extern String* const_names;
extern RValue* const_values;
extern int     const_numb;

// ============================================================================
// Constant table management API
// ============================================================================

void    AddConstant(String name, RValue* val);
void    AddRealConstant(String name, double val);
void    AddStringConstant(String name, String val);
bool    CheckConstName(String str);
bool    Code_Constant_Find(String name, RValue* val);
RValue* Code_Constant_Find_IgnoreCase(const char* pName);
bool    Code_Constant_Add(String name, String value);
bool    Code_Constant_Prepare();
void    INITIALIZE_Code_Constant();
void    FINALIZE_Code_Constant();

#endif // __CODE_CONSTANT_H__
