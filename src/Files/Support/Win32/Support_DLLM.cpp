// ============================================================================
// Files/Support/Win32/Support_DLLM.cpp
// Win32 LoadLibraryW / GetProcAddress / FreeLibrary external DLL loader and
// RegisterCallbacks hookup.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#ifdef GetCurrentDirectory
#undef GetCurrentDirectory
#endif
#ifdef SetCurrentDirectory
#undef SetCurrentDirectory
#endif

#include <malloc.h>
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

extern bool Extension_Call_DLL_Function(int funcid, int anumb, RValue* arg, RValue* Result);
extern bool F_DsMapAdd_Internal(int index, char* pKey, double val);
extern bool F_DsMapAdd_Internal(int index, char* pKey, char* pVal);

int GetNumArgBytes(int numargs, int* argtypes)
{
    int result = 0;
    for (int i = 0; i < numargs; ++i)
    {
        if (argtypes[i] != ty_real)
        {
            result += 4;
        }
        else
        {
            result += 8;
        }
    }
    return result;
}

int DLL_Define(String _dname, String fname, int ctype, int anumb, int* atype, int rtype)
{
    (void)ctype;

    if (anumb > 16)
    {
        dbg_csol.Output("ERROR :: DLL_Define :: function %s has too many parameters (limit 16) - has %d\n", fname, anumb);
        return -1;
    }

    if (anumb > 4)
    {
        for (int i = 0; i < anumb; ++i)
        {
            if (atype[i] != ty_real)
            {
                dbg_csol.Output("ERROR :: DLL_Define :: function %s has more than 4 parameters and they are not all numbers\n", fname);
                return -1;
            }
        }
    }

    char dname[1024];
    if (LoadSave::SaveFileExists(_dname))
    {
        LoadSave::_GetSaveFileName(dname, sizeof(dname), _dname);
    }
    else if (LoadSave::BundleFileExists(_dname))
    {
        LoadSave::_GetBundleFileName(dname, sizeof(dname), _dname);
    }
    else
    {
        strcpy(dname, _dname);
    }

    HMODULE handle = NULL;
    for (int i = 0; i < function_number; ++i)
    {
        DLL_RFunction* fn = function_loaded.Get(i);
        if (strcmp(dname, fn->dll_name) == 0)
        {
            handle = (HMODULE)fn->dll_handle;
        }
    }

    if (handle == NULL)
    {
        DWORD curDirLen = GetCurrentDirectoryA(0, NULL);
        char* oldDir = (char*)_alloca((size_t)curDirLen + 1);
        GetCurrentDirectoryA(curDirLen, oldDir);

        int wLen = MultiByteToWideChar(CP_UTF8, 0, dname, -1, NULL, 0);
        wchar_t* lpFileName = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)wLen + 2);
        MultiByteToWideChar(CP_UTF8, 0, dname, -1, lpFileName, wLen);

        char* pSlash = strrchr(dname, '/');
        if (pSlash == NULL)
        {
            pSlash = strrchr(dname, '\\');
            if (pSlash == NULL)
            {
                pSlash = dname;
            }
        }

        int dirLen = (int)(pSlash - dname);
        char* pDir = (char*)MemoryManager::Alloc((size_t)(dirLen + 2), __FILE__, __LINE__, true);
        if (dirLen == 0)
        {
            pDir[0] = '\0';
        }
        strncpy(pDir, dname, (size_t)(dirLen + 1));
        pDir[dirLen + 1] = '\0';

        SetCurrentDirectoryA(pDir);
        handle = LoadLibraryW(lpFileName);
        SetCurrentDirectoryA(oldDir);
        MemoryManager::Free(pDir);

        if (handle == NULL)
        {
            DWORD err = GetLastError();
            rel_csol.Output("LoadLibraryA failed with error code %d\n", err);
            return -1;
        }
    }

    int idx = function_number;
    if (idx >= function_loaded.GetLength())
    {
        function_loaded.setLength(idx + 5);
        idx = function_number;
    }

    DLL_RFunction* pFunc = new DLL_RFunction();
    function_loaded.Set(idx, pFunc);

    pFunc = function_loaded.Get(idx);
    pFunc->dll_handle    = (void*)handle;
    pFunc->dll_name      = YYStrDup(dname);
    pFunc->function_name = YYStrDup(fname);

    FARPROC procAddr = GetProcAddress(handle, fname);
    pFunc->calltype  = dll_cdecl;
#if !defined(_WIN64)
    if (procAddr == NULL)
    {
        char decname[512];
        int numBytes = GetNumArgBytes(anumb, atype);
        sprintf(decname, "_%s@%d", fname, numBytes);
        procAddr        = GetProcAddress(handle, decname);
        pFunc->calltype = dll_stdcall;
    }
#endif

    pFunc->function_addr = (void*)procAddr;
    if (procAddr == NULL)
    {
        return -1;
    }

    ++function_number;

    pFunc = function_loaded.Get(idx);
    pFunc->argnumb = anumb;
    for (int i = 0; i < anumb; ++i)
    {
        pFunc->argtype[i] = atype[i];
    }
    pFunc->resulttype = rtype;

    if (strstr(pFunc->function_name, "RegisterCallbacks") != NULL)
    {
        typedef void (__cdecl *PFN_RegisterCallbacks)(
            void (__cdecl *)(int, int),
            int  (__cdecl *)(int, ...),
            bool (__cdecl *)(int, char*, double),
            bool (__cdecl *)(int, char*, char*));

        PFN_RegisterCallbacks pRegister = (PFN_RegisterCallbacks)pFunc->function_addr;
        pRegister(
            CreateAsynEventWithDSMap,
            CreateDsMap,
            (bool (__cdecl *)(int, char*, double))F_DsMapAdd_Internal,
            (bool (__cdecl *)(int, char*, char*))F_DsMapAdd_Internal);
    }

    return idx;
}

void DLL_Free(String dname)
{
    bool freed = false;
    for (int i = 0; i < function_number; ++i)
    {
        DLL_RFunction* fn = function_loaded.Get(i);
        if (strcmp(dname, fn->dll_name) == 0 && fn->dll_handle != NULL)
        {
            if (!freed)
            {
                FreeLibrary((HMODULE)fn->dll_handle);
                fn = function_loaded.Get(i);
            }
            freed          = true;
            fn->dll_handle = NULL;
        }
    }
}

void Ext_Call(int _id, int anumb, RValue* arg, RValue* Result)
{
    Extension_Call_DLL_Function(_id - 500000, anumb, arg, Result);
}
