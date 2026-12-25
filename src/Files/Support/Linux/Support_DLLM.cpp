// ============================================================================
// Files/Support/Linux/Support_DLLM.cpp
// Linux POSIX dlopen/dlsym/dlclose shared-object extension loader and
// RegisterCallbacks hookup.
// ============================================================================

#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/IO/LoadSave.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_DLL.h"

// External extension dispatch & DS map callback helpers
extern bool Extension_Call_DLL_Function(int funcid, int anumb, RValue* arg, RValue* Result);
extern bool F_DsMapAdd_Internal(int index, char* pKey, double val);
extern bool F_DsMapAdd_Internal(int index, char* pKey, char* pVal);

// ============================================================================
// TryLoadModule (0x00672310)
// ============================================================================

void* TryLoadModule(String _dname, char* _pOutputBuffer, int _sizeofBuffer)
{
    if (LoadSave::SaveFileExists(_dname))
    {
        LoadSave::_GetSaveFileName(_pOutputBuffer, _sizeofBuffer, _dname);
    }
    else if (LoadSave::BundleFileExists(_dname))
    {
        LoadSave::_GetBundleFileName(_pOutputBuffer, _sizeofBuffer, _dname);
    }
    else
    {
        strcpy(_pOutputBuffer, _dname);
    }

    void* handle = NULL;
    for (int i = 0; i < function_number; ++i)
    {
        if (strcmp(_pOutputBuffer, function_loaded.Array[i]->dll_name) == 0)
        {
            handle = function_loaded.Array[i]->dll_handle;
        }
    }

    if (handle == NULL)
    {
        handle = dlopen(_pOutputBuffer, RTLD_LAZY);
        if (handle == NULL)
        {
            dbg_csol.Output("error trying to load %s - %s\n", _pOutputBuffer, dlerror());
            return NULL;
        }
    }

    return handle;
}

// ============================================================================
// DLL_Define (0x00672400)
// ============================================================================

int DLL_Define(String _dname, String fname, int ctype, int anumb, int* atype, int rtype)
{
    if (anumb > 16)
        return -1;

    if (anumb > 4)
    {
        for (int i = 0; i < anumb; ++i)
        {
            if (atype[i] != ty_real)
                return -1;
        }
    }

    char resolvedName[1024];
    void* handle = TryLoadModule(_dname, resolvedName, sizeof(resolvedName));

    if (handle == NULL)
    {
        // Strip file extension (e.g. ".dll") and probe Linux shared-library naming patterns
        char* pDot = strrchr((char*)_dname, '.');
        if (pDot == NULL)
            return -1;

        *pDot = '\0';

        static const char* const s_linuxLibPatterns[4] = {
            "%s.so",
            "lib%s.so",
            "%s_linux.so",
            "lib%s_linux.so"
        };

        char candidate[1024];
        for (int i = 0; i < 4; ++i)
        {
            sprintf(candidate, s_linuxLibPatterns[i], _dname);
            handle = TryLoadModule(candidate, resolvedName, sizeof(resolvedName));
            if (handle != NULL)
                break;
        }

        *pDot = '.';
    }

    if (handle == NULL)
        return -1;

    int idx = function_number;
    if (function_number >= function_loaded.Length)
    {
        function_loaded.setLength(function_number + 5);
        idx = function_number;
    }

    DLL_RFunction* fn = new DLL_RFunction();
    function_loaded.Array[idx] = fn;

    fn->dll_handle    = handle;
    fn->dll_name      = NULL;
    fn->function_name = NULL;
    fn->dll_name      = YYStrDup(resolvedName);
    fn->function_name = YYStrDup(fname);
    fn->function_addr = dlsym(handle, fname);

    if (fn->function_addr == NULL)
        return -1;

    ++function_number;

    fn = function_loaded.Array[idx];
    fn->calltype = ctype;
    fn->argnumb  = anumb;
    for (int i = 0; i < anumb; ++i)
    {
        fn->argtype[i] = atype[i];
    }
    fn->resulttype = rtype;

    if (strstr(fn->function_name, "RegisterCallbacks") != NULL)
    {
        typedef void (*PFN_RegisterCallbacks)(
            void (*)(int, int),
            int  (*)(int, ...),
            bool (*)(int, char*, double),
            bool (*)(int, char*, char*));

        PFN_RegisterCallbacks pRegister = (PFN_RegisterCallbacks)fn->function_addr;
        pRegister(
            CreateAsynEventWithDSMap,
            CreateDsMap,
            (bool (*)(int, char*, double))F_DsMapAdd_Internal,
            (bool (*)(int, char*, char*))F_DsMapAdd_Internal);
    }

    return idx;
}

// ============================================================================
// DLL_Free (0x00672690)
// ============================================================================

void DLL_Free(String dname)
{
    bool closed = false;
    for (int i = 0; i < function_number; ++i)
    {
        DLL_RFunction* fn = function_loaded.Array[i];
        if ((strcmp(dname, fn->dll_name) == 0) && (fn->dll_handle != NULL))
        {
            if (!closed)
            {
                dlclose(fn->dll_handle);
                fn = function_loaded.Array[i];
            }
            fn->dll_handle = NULL;
            closed = true;
        }
    }
}

// ============================================================================
// Ext_Call (0x00672720)
// ============================================================================

void Ext_Call(int _id, int anumb, RValue* arg, RValue* Result)
{
    Extension_Call_DLL_Function(_id - 500000, anumb, arg, Result);
}
