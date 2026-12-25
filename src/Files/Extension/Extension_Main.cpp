// ============================================================================
// Files/Extension/Extension_Main.cpp
// Manages loaded extension packages, registers extension constants and DLL
// entry points, executes extension initialization/finalization hooks, and
// dispatches extension DLL calls.
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Runner/YYFile.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Script/Script_Main.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Constant.h"
#include "Files/Code/Code_Error.h"
#include "Files/Support/Support_DLL.h"
#include "Files/Extension/Extension_Class.h"
#include "Files/Extension/Extension_Main.h"

// External platform path helper
extern const char* GetFilePrePend();

// ============================================================================
// File-Scope Globals (Files/Extension/Extension_Main.cpp:41-47)
// ============================================================================

static DynamicArrayOfCExtensionPackage items = { 0, NULL };

int                  Extension_Main_number = 0;
int*                 calllist              = NULL;
int*                 callkind              = NULL;
CExtensionFunction** callextfuncs          = NULL;
DynamicArrayOfCCode  callcode              = { 0, NULL };
int                  maxfunction           = 0;

// ============================================================================
// Extension_Init (0x00740080)
// ============================================================================

void Extension_Init()
{
    items.arr             = NULL;
    items.length          = 0;
    Extension_Main_number = 0;
}

// ============================================================================
// Extension_Prepare (0x007400a0)
// ============================================================================

bool Extension_Prepare()
{
    int  argtype[17];
    char prependBuf[1024];

    argtype[0] = 0;
    memset(prependBuf, 0, sizeof(prependBuf));

    // Pass 1: Discard legacy YoYoGames built-in folder entries and register constants
    for (int i = 0; i < Extension_Main_number; ++i)
    {
        CExtensionPackage* pPkg = items.arr[i];
        if (strcmp(pPkg->GetFolder(), "YoYoGames") == 0)
        {
            items.arr[i] = NULL;
        }
        else
        {
            for (int j = 0; j < pPkg->GetIncludesCount(); ++j)
            {
                CExtensionFile* pFile = pPkg->GetIncludesFile(j);
                for (int k = 0; k < pFile->GetConstantsCount(); ++k)
                {
                    String cName  = pFile->GetConstantsData(k)->GetName();
                    String cValue = pFile->GetConstantsData(k)->GetValue();
                    Code_Constant_Add(cName, cValue);
                }
            }
        }
    }

    // Pass 2: Find maximum function ID across all active extensions
    maxfunction = 0;
    for (int i = 0; i < Extension_Main_number; ++i)
    {
        CExtensionPackage* pPkg = items.arr[i];
        if ((pPkg != NULL) && (strcmp(pPkg->GetFolder(), "YoYoGames") != 0))
        {
            for (int j = 0; j < pPkg->GetIncludesCount(); ++j)
            {
                CExtensionFile* pFile = pPkg->GetIncludesFile(j);
                for (int k = 0; k < pFile->GetFunctionsCount(); ++k)
                {
                    if (pFile->GetFunctionsData(k)->GetId() > maxfunction)
                    {
                        maxfunction = pFile->GetFunctionsData(k)->GetId();
                    }
                }
            }
        }
    }

    size_t tableBytes = (size_t)((maxfunction + 1) * (int)sizeof(int));

    calllist = (int*)MemoryManager::Alloc(tableBytes, __FILE__, __LINE__, true);
    callkind = (int*)MemoryManager::Alloc(tableBytes, __FILE__, __LINE__, true);
    MemoryManager::SetLength((void**)&callcode.arr, tableBytes, __FILE__, __LINE__);
    memset(callkind, 0xff, tableBytes);

    callextfuncs = (CExtensionFunction**)MemoryManager::Alloc(tableBytes, __FILE__, __LINE__, true);
    memset(callextfuncs, 0xff, tableBytes);
    memset(calllist, 0xff, tableBytes);

    // Pass 3: Bind DLL / shared-object functions
    for (int i = 0; i < Extension_Main_number; ++i)
    {
        CExtensionPackage* pPkg = items.arr[i];
        if (pPkg != NULL)
        {
            String pPrepend = YYStrDup(GetFilePrePend());
            if (strcmp(pPkg->GetFolder(), "YoYoGames") != 0)
            {
                snprintf(prependBuf, sizeof(prependBuf), "%s", pPrepend);
                MemoryManager::Free(pPrepend);

                for (int j = 0; j < pPkg->GetIncludesCount(); ++j)
                {
                    CExtensionFile* pFile = pPkg->GetIncludesFile(j);
                    for (int k = 0; k < pFile->GetFunctionsCount(); ++k)
                    {
                        CExtensionFunction* pFunc = pFile->GetFunctionsData(k);
                        pFunc->m_pPackage = pPkg;
                        callextfuncs[pFunc->GetId()] = pFunc;

                        for (int a = 0; a < 17; ++a)
                        {
                            argtype[a] = (pFunc->GetArgType(a) == EXT_ARG_STRING) ? ty_string : ty_real;
                        }
                        int rtype = (pFunc->GetReturnType() == EXT_ARG_STRING) ? ty_string : ty_real;

                        char fullPath[1024];
                        memset(fullPath, 0, sizeof(fullPath));
                        String fileName = pPkg->GetIncludesFile(j)->GetFileName();
                        snprintf(fullPath, sizeof(fullPath), "%s%s", prependBuf, fileName);

                        int ctype = (pFunc->GetKind() == EXT_KIND_CDECL) ? dll_cdecl : dll_stdcall;
                        int dllId = DLL_Define(fileName, pFunc->GetExternalName(), ctype, pFunc->GetArgCount(), argtype, rtype);

                        calllist[pFunc->GetId()] = dllId;
                        callkind[pFunc->GetId()] = 0;
                    }
                }
            }
        }
    }

    return true;
}

// ============================================================================
// Extension_Load (0x00740750)
// ============================================================================

bool Extension_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    uint32* pChunkU32 = (uint32*)_pChunk;
    unsigned int count = pChunkU32[0];

    items.length          = (int)count;
    Extension_Main_number = (int)count;
    MemoryManager::SetLength((void**)&items.arr, count * sizeof(CExtensionPackage*), __FILE__, __LINE__);

    for (unsigned int i = 0; i < count; ++i)
    {
        uint32 extOff = pChunkU32[1 + i];
        if (extOff == 0)
            continue;

        YYExtension* pExt = (YYExtension*)(g_pWADBaseAddress + extOff);
        if (pExt == NULL)
            continue;

        items.arr[i] = new CExtensionPackage();
        CExtensionPackage* pPkg = items.arr[i];

        String pFolder = (pExt->pFolderName != 0) ? (String)(g_pWADBaseAddress + pExt->pFolderName) : NULL;
        pPkg->SetFolder(pFolder);

        String pName = (pExt->pName != 0) ? (String)(g_pWADBaseAddress + pExt->pName) : NULL;
        pPkg->SetName(pName);

        String pClass = (pExt->pClassName != 0) ? (String)(g_pWADBaseAddress + pExt->pClassName) : NULL;
        pPkg->SetClassName(pClass);

        uint32* pIncHdr = (uint32*)(pExt + 1);
        int incCount = (int)pIncHdr[0];
        pPkg->SetIncludesCount(incCount);

        for (int j = 0; j < incCount; ++j)
        {
            uint32 incOff = pIncHdr[1 + j];
            if (incOff == 0)
                continue;

            YYExtensionIncludes* pInc = (YYExtensionIncludes*)(g_pWADBaseAddress + incOff);
            if (pInc == NULL)
                continue;

            CExtensionFile* pFile = pPkg->GetIncludesFile(j);

            String pFilename = (pInc->pFilename != 0) ? (String)(g_pWADBaseAddress + pInc->pFilename) : NULL;
            pFile->SetFileName(pFilename);

            String pFinalFunc = (pInc->pFinalFunc != 0) ? (String)(g_pWADBaseAddress + pInc->pFinalFunc) : NULL;
            pFile->SetFunction_Final(pFinalFunc);

            String pInitFunc = (pInc->pInitFunc != 0) ? (String)(g_pWADBaseAddress + pInc->pInitFunc) : NULL;
            pFile->SetFunction_Init(pInitFunc);

            pFile->SetKind(pInc->Kind);

            uint32* pFuncHdr = (uint32*)(pInc + 1);
            int funcCount = (int)pFuncHdr[0];
            pFile->SetFunctionsCount(funcCount);

            for (int k = 0; k < funcCount; ++k)
            {
                CExtensionFunction* pFunc = pFile->GetFunctionsData(k);
                uint32 funcOff = pFuncHdr[1 + k];
                YYExtensionFunctions* pExtFunc = (funcOff != 0) ? (YYExtensionFunctions*)(g_pWADBaseAddress + funcOff) : NULL;

                String pFuncName = (pExtFunc->pName != 0) ? (String)(g_pWADBaseAddress + pExtFunc->pName) : NULL;
                pFunc->SetName(pFuncName);
                pFunc->SetId(pExtFunc->ID);
                pFunc->SetKind(pExtFunc->Kind);
                pFunc->SetReturnType(pExtFunc->ReturnType);

                String pExtName = (pExtFunc->pExtName != 0) ? (String)(g_pWADBaseAddress + pExtFunc->pExtName) : NULL;
                pFunc->SetExternalName(pExtName);
                pFunc->SetArgCount(pExtFunc->ArgCount);

                int* pArgTypes = (int*)(pExtFunc + 1);
                for (int a = 0; a < pExtFunc->ArgCount; ++a)
                {
                    pFunc->SetArgType(a, pArgTypes[a]);
                }
            }
        }
    }

    return false;
}

// ============================================================================
// Extension_Initialize (0x00740a80)
// ============================================================================

bool Extension_Initialize()
{
    RValue argBuf[16];
    RValue Result;

    memset(argBuf, 0, sizeof(argBuf));
    memset(&Result, 0, sizeof(Result));

    for (int i = 0; i < Extension_Main_number; ++i)
    {
        CExtensionPackage* pPkg = items.arr[i];
        if (pPkg == NULL)
            continue;

        for (int j = 0; j < pPkg->GetIncludesCount(); ++j)
        {
            CExtensionFile* pFile = pPkg->GetIncludesFile(j);
            String initName = pFile->GetFunction_Init();
            if ((initName == NULL) || (initName[0] == '\0'))
                continue;

            DynamicArrayOfRValue args;
            args.length = 16;
            args.arr    = argBuf;

            CInstance selfinst(0.0f, 0.0f, 0, 0, false);

            int scriptIdx = Script_Find(initName);
            if (scriptIdx >= 0)
            {
                if (!Script_Perform(scriptIdx, &selfinst, &selfinst, 0, &Result, &args))
                {
                    Error_Show(Code_Error_String->m_thing, true);
                    return false;
                }
            }
            else
            {
                CExtensionFunction* pFunc = pPkg->FunctionFindName(initName);
                if (pFunc == NULL)
                {
                    char errstr[1024];
                    memset(errstr, 0, sizeof(errstr));
                    snprintf(errstr, sizeof(errstr), "Could not locate initialization function %s", initName);
                    Error_Show(errstr, true);
                    return false;
                }

                Extension_Call_DLL_Function(pFunc->GetId(), 0, args.arr, &Result);
            }
        }
    }

    return true;
}

// ============================================================================
// Extension_Call_DLL_Function (0x00740da0)
// ============================================================================

bool Extension_Call_DLL_Function(int funcid, int anumb, RValue* arg, RValue* Result)
{
    if ((funcid < 0) || (funcid > maxfunction))
        return false;

    int kind = callkind[funcid];
    if (kind == 2)
    {
        Ext_Call(funcid, anumb, arg, Result);
        return true;
    }
    if (kind == 0)
    {
        DLL_Call(calllist[funcid], anumb, arg, Result);
        return true;
    }

    return false;
}

// ============================================================================
// Extension_Finalize (0x00740e20)
// ============================================================================

bool Extension_Finalize()
{
    RValue argBuf[16];
    RValue Result;

    memset(&Result, 0, sizeof(Result));

    for (int i = 0; i < Extension_Main_number; ++i)
    {
        CExtensionPackage* pPkg = items.arr[i];
        if (pPkg == NULL)
            continue;

        for (int j = 0; j < pPkg->GetIncludesCount(); ++j)
        {
            CExtensionFile* pFile = pPkg->GetIncludesFile(j);
            String finalName = pFile->GetFunction_Final();
            if (finalName == NULL)
                continue;

            CInstance selfinst(0.0f, 0.0f, 0, 0, false);

            DynamicArrayOfRValue args;
            args.length = 16;
            args.arr    = argBuf;

            FREE_RValue(&Result);

            if (finalName[0] == '\0')
                continue;

            int scriptIdx = Script_Find(finalName);
            if (scriptIdx >= 0)
            {
                if (!Script_Perform(scriptIdx, &selfinst, &selfinst, 0, &Result, &args))
                {
                    Error_Show(Code_Error_String->m_thing, true);
                    FREE_RValue(&Result);
                    return false;
                }
            }
            else
            {
                CExtensionFunction* pFunc = pPkg->FunctionFindName(finalName);
                if (pFunc == NULL)
                {
                    char errstr[1024];
                    memset(errstr, 0, sizeof(errstr));
                    snprintf(errstr, sizeof(errstr), "Could not locate finalization function %s", finalName);
                    Error_Show(errstr, true);
                    return false;
                }

                Extension_Call_DLL_Function(pFunc->GetId(), 0, args.arr, &Result);
            }
        }
    }

    FREE_RValue(&Result);
    return true;
}

// ============================================================================
// Extension_Function_GetId (0x00741190)
// ============================================================================

int Extension_Function_GetId(String name)
{
    int id = -1;
    for (int i = 0; i < Extension_Main_number; ++i)
    {
        CExtensionPackage* pPkg = items.arr[i];
        if (pPkg != NULL)
        {
            CExtensionFunction* pFunc = pPkg->FunctionFindName(name);
            if (pFunc != NULL)
                id = pFunc->GetId();
            if (id >= 0)
                return id;
        }
    }
    return id;
}

// ============================================================================
// Extension_Function_GetArguments (0x00741200)
// ============================================================================

int Extension_Function_GetArguments(int ind)
{
    int argCount = -100;
    for (int i = 0; i < Extension_Main_number; ++i)
    {
        CExtensionPackage* pPkg = items.arr[i];
        if (pPkg != NULL)
        {
            CExtensionFunction* pFunc = pPkg->FunctionFindId(ind);
            if (pFunc != NULL)
                argCount = pFunc->GetArgCount();
            if (argCount >= 0)
                break;
        }
    }
    return argCount;
}

// ============================================================================
// Extension_Function_GetName (0x00741260)
// ============================================================================

String Extension_Function_GetName(int ind)
{
    String name = NULL;
    for (int i = 0; i < Extension_Main_number; ++i)
    {
        CExtensionPackage* pPkg = items.arr[i];
        if (pPkg != NULL)
        {
            CExtensionFunction* pFunc = pPkg->FunctionFindId(ind);
            if (pFunc != NULL)
                name = pFunc->GetName();
            if ((name != NULL) && (name[0] != '\0'))
                break;
        }
    }
    return name;
}

// ============================================================================
// Extension_Function_GetKind (0x007412c0)
// ============================================================================

int Extension_Function_GetKind(int _ind)
{
    return callkind[_ind];
}

// ============================================================================
// Extension_Function_GetCode (0x007412d0)
// ============================================================================

CCode* Extension_Function_GetCode(int _ind)
{
    return callcode.arr[_ind];
}
