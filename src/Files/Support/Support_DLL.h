#ifndef __SUPPORT_DLL_H__
#define __SUPPORT_DLL_H__

// ============================================================================
// Files/Support/Support_DLL.h
// External DLL / shared-object function descriptor (`DLL_RFunction`), loaded
// function table, and dynamic call dispatch API.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/LLVM/YYGML.h"

// Calling convention identifiers (DLL_RFunction::calltype)
static const int dll_cdecl   = 0;
static const int dll_stdcall = 1;

// Argument / return type identifiers (DLL_RFunction::argtype / resulttype)
static const int ty_real     = 0;
static const int ty_string   = 1;

// ============================================================================
// DLL_RFunction (Files/Support/Support_DLL.h:37, sizeof == 100 on i386)
// ============================================================================

class DLL_RFunction
{
public:
    /* +0x0000 */ String dll_name;
    /* +0x0004 */ void*  dll_handle;
    /* +0x0008 */ String function_name;
    /* +0x000c */ void*  function_addr;
    /* +0x0010 */ int    calltype;
    /* +0x0014 */ int    argnumb;
    /* +0x0018 */ int    argtype[17];
    /* +0x005c */ int    resulttype;
    /* +0x0060 */ void*  pTarget;

    DLL_RFunction()
    {
        dll_name      = NULL;
        function_name = NULL;
        pTarget       = NULL;
    }

    ~DLL_RFunction()
    {
        if (dll_name != NULL)
        {
            MemoryManager::Free(dll_name);
            dll_name = NULL;
        }
        if (function_name != NULL)
        {
            MemoryManager::Free(function_name);
            function_name = NULL;
        }
    }
};

YY_LAYOUT_ASSERT(sizeof(DLL_RFunction) == 100,                      "DLL_RFunction size mismatch");
YY_LAYOUT_ASSERT(offsetof(DLL_RFunction, dll_name)      == 0x0000,  "DLL_RFunction::dll_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DLL_RFunction, dll_handle)    == 0x0004,  "DLL_RFunction::dll_handle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DLL_RFunction, function_name) == 0x0008,  "DLL_RFunction::function_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DLL_RFunction, function_addr) == 0x000c,  "DLL_RFunction::function_addr offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DLL_RFunction, calltype)      == 0x0010,  "DLL_RFunction::calltype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DLL_RFunction, argnumb)       == 0x0014,  "DLL_RFunction::argnumb offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DLL_RFunction, argtype)       == 0x0018,  "DLL_RFunction::argtype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DLL_RFunction, resulttype)    == 0x005c,  "DLL_RFunction::resulttype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DLL_RFunction, pTarget)       == 0x0060,  "DLL_RFunction::pTarget offset mismatch");

// ============================================================================
// Globals (defined in Files/Support/Support_DLL.cpp)
// ============================================================================

extern bool                         ExtDisabled;
extern cARRAY_CLASS<DLL_RFunction*> function_loaded;
extern int                          function_number;

// ============================================================================
// Platform-independent DLL call dispatch API (Files/Support/Support_DLL.cpp)
// ============================================================================

void Call_Real_std(int id, double* r, RValue* Result);
void Call_Normal_std(int id, double* r, String* s, RValue* Result);
void Call_Real(int id, double* r, RValue* Result);
void Call_Normal(int id, double* r, String* s, RValue* Result);
void DLL_Call(int id, int anumb, RValue* arg, RValue* Result);
void DLL_Free_All();
void FINALIZATION_Support_DLL();

// ============================================================================
// Platform-specific dynamic library loader API (Linux/Support_DLLM.cpp)
// ============================================================================

void* TryLoadModule(String _dname, char* _pOutputBuffer, int _sizeofBuffer);
int   DLL_Define(String _dname, String fname, int ctype, int anumb, int* atype, int rtype);
void  DLL_Free(String dname);
void  Ext_Call(int _id, int anumb, RValue* arg, RValue* Result);

#endif // __SUPPORT_DLL_H__
