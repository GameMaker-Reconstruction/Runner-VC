// ============================================================================
// Files/Script/Script_Main.cpp
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Script/Script_Class.h"
#include "Files/Script/Script_Main.h"


#include "Files/Runner/YYFile.h"


#include "Files/Support/Support_Stream.h"


#include "Files/Code/VMBuffer.h"


#include "Files/Code/Code_Main.h"


#include "Files/Code/Code_Main.h"


#include "Files/Code/Code_Error.h"


extern bool g_fJSGarbageCollection;
extern bool g_bWaitForDebuggerConnect;
extern bool bDebug_GotBreakpoints;
extern void TickDebugger();

typedef void (*PFUNC_YYGMLScript)(CInstance* _pSelf, CInstance* _pOther, RValue* _pResult, int _argc, RValue** _args);

// ============================================================================
// Global script registry state (Files/Script/Script_Main.cpp:40-42)
// ============================================================================

DynamicArrayOfCScript Script_Main_items = { 0, NULL };
String*               Script_Main_names = NULL;
int                   Script_Main_number = 0;

// ============================================================================
// Script registry lifecycle and loading
// ============================================================================

void Script_Init()
{
    if (Script_Main_items.arr != NULL)
    {
        for (int i = 0; i < Script_Main_number; ++i)
        {
            if (Script_Main_items.arr[i] != NULL)
            {
                delete Script_Main_items.arr[i];
            }
        }
        MemoryManager::Free(Script_Main_items.arr);
        Script_Main_items.arr    = NULL;
        Script_Main_items.length = 0;
        MemoryManager::Free(Script_Main_names);
        Script_Main_names  = NULL;
        Script_Main_number = 0;
    }
}

bool Script_Load(CStream* _str)
{
    Script_Init();

    int ver = _str->ReadInteger();
    if (ver != 400 && ver != 800)
    {
        return false;
    }

    Script_Main_number = _str->ReadInteger();
    MemoryManager::SetLength((void**)&Script_Main_items.arr, sizeof(CScript*) * Script_Main_number, __FILE__, __LINE__);
    MemoryManager::SetLength((void**)&Script_Main_names, sizeof(String) * Script_Main_number, __FILE__, __LINE__);

    for (int i = 0; i < Script_Main_number; ++i)
    {
        CStream* pSub = (ver == 800) ? _str->ReadCompressedStream() : _str;
        bool exists = pSub->ReadBoolean();
        Script_Main_items.arr[i] = NULL;
        MemoryManager::Free(Script_Main_names[i]);
        Script_Main_names[i] = NULL;

        if (exists)
        {
            if (Script_Main_names[i] != NULL)
            {
                MemoryManager::Free(Script_Main_names[i]);
                Script_Main_names[i] = NULL;
            }
            pSub->ReadString(Script_Main_names[i]);
            Script_Main_items.arr[i] = new CScript(Script_Main_names[i]);
            if (!Script_Main_items.arr[i]->LoadFromStream(pSub))
            {
                return false;
            }
        }

        if (ver == 800 && pSub != NULL)
        {
            delete pSub;
        }
    }

    return true;
}

bool Script_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;

    uint32 count = *(uint32*)_pChunk;
    Script_Main_number = (int)count + g_numSubFunctions;
    MemoryManager::SetLength((void**)&Script_Main_items.arr, sizeof(CScript*) * Script_Main_number, __FILE__, __LINE__);
    Script_Main_items.length = Script_Main_number;
    MemoryManager::SetLength((void**)&Script_Main_names, sizeof(String) * Script_Main_number, __FILE__, __LINE__);

    for (uint32 i = 0; i < count; ++i)
    {
        uint32 offset = *(uint32*)(_pChunk + 4 + i * 4);
        char* pNameCopy = NULL;
        CScript* pScript = NULL;

        if (offset != 0)
        {
            YYScript* pEntry = (YYScript*)(g_pWADBaseAddress + offset);
            if (pEntry != NULL)
            {
                pScript = new CScript("");
                pScript->LoadFromChunk(pEntry, _pBase);

                const char* pName = (pEntry->pName != 0)
                    ? (const char*)(g_pWADBaseAddress + pEntry->pName)
                    : NULL;
                size_t len = strlen(pName);
                pNameCopy = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
                strcpy(pNameCopy, pName);
            }
        }

        if (Script_Main_names[i] != NULL)
        {
            MemoryManager::Free(Script_Main_names[i]);
            Script_Main_names[i] = NULL;
        }

        Script_Main_items.arr[i] = pScript;
        Script_Main_names[i]     = pNameCopy;
    }

    for (int j = 0; j < g_numSubFunctions; ++j)
    {
        SubFunction* pSub = &g_pSubFunctions[j];
        const char* pName = YYStrDup(pSub->pName);
        CScript* pScript = new CScript(pName);
        pScript->s_compiledIndex = pSub->codeIndex;
        pScript->s_offset        = pSub->offset;
        Script_Main_items.arr[count + j] = pScript;
        Script_Main_names[count + j]     = pName;
    }

    return true;
}

bool Script_Prepare()
{
    for (int i = 0; i < Script_Main_number; ++i)
    {
        if (Script_Main_items.arr[i] != NULL)
        {
            if (!Script_Main_items.arr[i]->Compile())
            {
                const char* pErr  = Code_Error_String->m_thing;
                const char* pName = Script_Main_names[i];
                size_t totalLen = strlen(pErr) + strlen(pName);
                size_t bufSize  = 2 * totalLen + 68;
                char* pBuf = (char*)alloca(bufSize);
                snprintf(pBuf, bufSize, "COMPILATION ERROR in Script: %s\n%s", pName, pErr);
                Error_Show(pBuf, true);
                return false;
            }
        }
    }

    RValue res;
    res.kind = VALUE_UNDEFINED;
    for (int i = 0; i < g_numGlobalScripts; ++i)
    {
        CCode* pCode = new CCode(g_pGlobalScripts[i], false);
        Code_Execute((CInstance*)g_pGlobal, (CInstance*)g_pGlobal, pCode, &res, 0);
        delete pCode;
    }

    if (g_fJSGarbageCollection)
    {
        while (g_bWaitForDebuggerConnect || !bDebug_GotBreakpoints)
        {
            TickDebugger();
        }

        RValue jsRes;
        memset(&jsRes, 0, sizeof(RValue));
        jsRes.kind = VALUE_UNSET;
        for (int i = 0; i < Script_Main_number; ++i)
        {
            CScript* pScript = Script_Data(i);
            if (pScript->GetCode()->i_offset == 0)
            {
                Script_Perform(i, (CInstance*)g_pGlobal, (CInstance*)g_pGlobal, 0, &jsRes, NULL);
            }
        }
        jsRes.v32 = 0;
    }

    return true;
}

void Script_Free()
{
    for (int i = 0; i < Script_Main_number; ++i)
    {
        if (Script_Main_items.arr[i] != NULL)
        {
            Script_Main_items.arr[i]->Free();
            if (Script_Main_names[i] != NULL)
            {
                MemoryManager::Free(Script_Main_names[i]);
                Script_Main_names[i] = NULL;
            }
        }
    }

    MemoryManager::Free(Script_Main_items.arr);
    Script_Main_items.arr    = NULL;
    Script_Main_items.length = 0;
    MemoryManager::Free(Script_Main_names);
    Script_Main_names  = NULL;
    Script_Main_number = 0;
}

CScript* Script_Find_Parent(const char* fn_name)
{
    int foundIdx = Script_Find(fn_name);
    if (foundIdx < 0)
    {
        return NULL;
    }

    CScript* pFound = Script_Data(foundIdx);
    if (pFound == NULL)
    {
        return NULL;
    }

    for (int i = Script_Main_number - 1; i >= 0; --i)
    {
        CScript* pCand = Script_Main_items.arr[i];
        if (pCand != NULL)
        {
            CCode* pCode = pCand->s_code;
            if (pCode->i_offset == 0 && pCode->i_pVM->m_pBuffer == pFound->s_code->i_pVM->m_pBuffer)
            {
                return pCand;
            }
        }
    }

    return NULL;
}

int Script_Number()
{
    return Script_Main_number;
}

bool Script_Exists(int index)
{
    return (index >= 0) && (index < Script_Main_number) && (Script_Main_items.arr[index] != NULL);
}

String Script_Name(int index)
{
    if (index >= 0 && index < Script_Main_number && Script_Main_items.arr[index] != NULL)
    {
        return Script_Main_names[index];
    }
    return "<undefined>";
}

int Script_Find(String name)
{
    for (int i = Script_Main_number - 1; i >= 0; --i)
    {
        if (Script_Main_items.arr[i] != NULL && strcmp(Script_Main_names[i], name) == 0)
        {
            return i;
        }
    }
    return -1;
}

CScript* Script_Data(int index)
{
    if (index >= 0 && index < Script_Main_number)
    {
        return Script_Main_items.arr[index];
    }
    return NULL;
}

CScript* Script_FindCompileIndex(int _index)
{
    for (int i = 0; i < Script_Main_number; ++i)
    {
        CScript* pScript = Script_Main_items.arr[i];
        if (pScript->s_code != NULL && pScript->s_code->i_CodeIndex == _index)
        {
            return pScript;
        }
    }
    return NULL;
}

bool Script_Perform(int ind, CInstance* selfinst, CInstance* otherinst, int argc, RValue* res, DynamicArrayOfRValue* arg)
{
    if (!Script_Exists(ind))
    {
        return false;
    }

    RValue* pOldArgs         = Argument;
    int     oldArgumentCount = g_ArgumentCount;

    CScript* pScript = Script_Main_items.arr[ind];
    CCode*   pCode   = pScript->GetCode();

    if (pCode != NULL)
    {
        if (pCode->i_pFunc != NULL || (pCode->i_pVM != NULL && pCode->i_pVM->m_size == 0))
        {
            return true;
        }
    }

    RValue* pArgArr = (arg != NULL) ? arg->arr : NULL;
    Argument        = pArgArr;
    g_ArgumentCount = argc;

    bool ok;
    if (pCode != NULL)
    {
        ok = Code_Execute_Special(selfinst, otherinst, pCode, res, (selfinst != NULL) ? 1 : 0);
        if (!ok)
        {
            char txt[1024];
            memset(txt, 0, sizeof(txt));
            snprintf(txt, sizeof(txt), "In script %s:\n%s", Script_Name(ind), Code_Error_String->m_thing);
            if (Code_Error_String != NULL)
            {
                delete Code_Error_String;
            }
            Code_Error_String = new RefString(txt);
        }
    }
    else
    {
        RValue** ppArgs = (RValue**)alloca(sizeof(RValue*) * (argc > 0 ? argc : 1));
        for (int i = 0; i < argc; ++i)
        {
            ppArgs[i] = &pArgArr[i];
        }
        ((PFUNC_YYGMLScript)pScript->s_pFunc->pFunc)(selfinst, otherinst, res, argc, ppArgs);
        ok = true;
    }

    for (int i = 0; i < argc; ++i)
    {
        FREE_RValue(&Argument[i]);
    }

    Argument        = pOldArgs;
    g_ArgumentCount = oldArgumentCount;
    return ok;
}

void FINALIZE_Script_Main()
{
    Script_Free();
}
