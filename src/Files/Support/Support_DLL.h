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
    String dll_name;
    void*  dll_handle;
    String function_name;
    void*  function_addr;
    int    calltype;
    int    argnumb;
    int    argtype[17];
    int    resulttype;
    void*  pTarget;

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
