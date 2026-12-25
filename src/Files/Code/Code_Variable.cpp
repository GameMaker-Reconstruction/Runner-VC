// ============================================================================
// Files/Code/Code_Variable.cpp
// Global, instance, and per-function local variable name registries,
// Robin Hood hash-map lookup table (`g_instanceVarLookup`), and variable slot
// allocation/resolution routines.
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Support/yoyo_unordered_hash.h"
#include "Files/Object/Object_Main.h"
#include "Files/Variable/Variable_Main.h"
#include "Files/Script/Script_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Code/Code_Variable.h"


#include "Files/Code/VM.h"


// Explicit string hash specializations defined in Files/Sprite/Sprite_Main.cpp
template <> unsigned int CHashMapCalculateHash<const char*>(const char* _k);
template <> bool         CHashMapCompareKeys<const char*>(const char* _k, const char* _k2);

extern VMExec* g_pCurrentExec;
extern bool    g_fJSGarbageCollection;

// ============================================================================
// Global variable name registries (Files/Code/Code_Variable.cpp:55-176)
// ============================================================================

String*                        VarNames                         = NULL;
int                            VarNumb                          = 0;
SLocalVariablesForFunction*    g_localVariableNamesForFunctions = NULL;
int                            g_numFunctionsForLocalVars       = 0;
cARRAY_OF_POINTERS             g_VarNamesGlobal(8);
cARRAY_OF_POINTERS             g_VarNamesInstance(8);
cARRAY_OF_POINTERS             g_VarNamesLocal(8);
CHashMap<const char*, int, 7>* g_instanceVarLookup              = NULL;

// ============================================================================
// Legacy flat variable table helpers (pre-subfunctions WADs)
// ============================================================================

int Variable_FindName(String name)
{
    for (int i = 0; i < VarNumb; ++i)
    {
        if (strcmp(VarNames[i], name) == 0)
        {
            return i + 100000;
        }
    }

    ++VarNumb;
    MemoryManager::SetLength((void**)&VarNames, sizeof(String) * (size_t)VarNumb, __FILE__, __LINE__);
    VarNames[VarNumb - 1] = YYStrDup(name);
    return VarNumb - 1 + 100000;
}

int Variable_FindNameNoAlloc(String name)
{
    for (int i = 0; i < VarNumb; ++i)
    {
        if (strcmp(VarNames[i], name) == 0)
        {
            return i + 100000;
        }
    }
    return -1;
}

String Variable_GetName(int numb)
{
    int idx = numb - 100000;
    if ((idx >= 0) && (idx < VarNumb))
    {
        return VarNames[idx];
    }
    return "<unknown variable>";
}

// ============================================================================
// Scoped variable lookup (Files/Code/Code_Variable.cpp:119-169)
// ============================================================================

int New_Code_Variable_Find(String name, EVariableType _type)
{
    int v = Variable_BuiltIn_Find(name);
    if (v >= 0)
    {
        return v;
    }

    if ((_type == EINSTANCE) || (_type == E_TYPE_UNKNOWN))
    {
        int* pSlot = g_instanceVarLookup->FindCheckKey(name);
        if ((pSlot != NULL) && (*pSlot >= 0))
        {
            return *pSlot + 100000;
        }
    }

    if ((_type == EGLOBAL) || (_type == E_TYPE_UNKNOWN))
    {
        int slotsUsed = g_VarNamesGlobal.Count();
        for (int i = 0; i < slotsUsed; ++i)
        {
            const char* pName = (const char*)g_VarNamesGlobal.Get(i);
            if ((pName != NULL) && (strcmp(name, pName) == 0))
            {
                return i + 100000;
            }
        }
    }

    if ((g_pCurrentExec != NULL) && ((_type == ELOCAL) || (_type == E_TYPE_UNKNOWN)))
    {
        const char* pCurFn = g_pCurrentExec->pName;
        for (int i = 0; i < g_numFunctionsForLocalVars; ++i)
        {
            if (strcmp(g_localVariableNamesForFunctions[i].functionName, pCurFn) == 0)
            {
                int numVars = g_localVariableNamesForFunctions[i].numVariables;
                char** ppVars = g_localVariableNamesForFunctions[i].variableNames;
                for (int j = 0; j < numVars; ++j)
                {
                    if (strcmp(ppVars[j], name) == 0)
                    {
                        return j + 100000;
                    }
                }
                break;
            }
        }
    }

    return -1;
}

int Code_Variable_Find(String name)
{
    int idx = Variable_BuiltIn_Find(name);
    if (idx >= 0)
    {
        return idx;
    }
    return Variable_FindName(name);
}

// ============================================================================
// Scoped variable table initialization & WAD registration
// ============================================================================

void Code_Variable_Init(int num_global, int num_instance, int num_local)
{
    (void)num_local;

    g_VarNamesGlobal.setLength(0);
    g_VarNamesGlobal.setLength(num_global);

    g_VarNamesInstance.setLength(0);
    g_VarNamesInstance.setLength(num_instance);

    g_instanceVarLookup = new CHashMap<const char*, int, 7>();
}

int Code_Variable_Find_Set(String name, int scope, int setme)
{
    switch (scope)
    {
        case OBJECT_NOTSPECIFIED: // -6
        {
            int slotsUsed = g_VarNamesGlobal.Count();
            for (int i = 0; i < slotsUsed; ++i)
            {
                const char* pName = (const char*)g_VarNamesGlobal.Get(i);
                if ((pName != NULL) && (strcmp(name, pName) == 0))
                {
                    return i + 100000;
                }
            }

            int* pSlot = g_instanceVarLookup->FindCheckKey(name);
            if ((pSlot != NULL) && (*pSlot >= 0))
            {
                return *pSlot + 100000;
            }

            return Variable_BuiltIn_Find(name);
        }

        case OBJECT_GLOBAL: // -5
            g_VarNamesGlobal.Set(setme, (void*)YYStrDup(name));
            return setme + 100000;

        case OBJECT_SELF: // -1
            if (setme < g_VarNamesInstance.GetLength())
            {
                g_VarNamesInstance.Set(setme, (void*)YYStrDup(name));
            }
            g_instanceVarLookup->Insert(YYStrDup(name), setme);
            return setme + 100000;

        default:
            return setme + 100000;
    }
}

// ============================================================================
// Runtime slot resolution by object / scope
// ============================================================================

int Code_Variable_Find_Slot_From_Name(YYObjectBase* obj, String name)
{
    if ((obj == g_pGlobal) && !g_fJSGarbageCollection)
    {
        int slotsUsed = g_VarNamesGlobal.Count();
        for (int i = 0; i < slotsUsed; ++i)
        {
            const char* pName = (const char*)g_VarNamesGlobal.Get(i);
            if ((pName != NULL) && (strcmp(name, pName) == 0))
            {
                return i;
            }
        }
        return -1;
    }

    int* pSlot = g_instanceVarLookup->FindCheckKey(name);
    return (pSlot != NULL) ? *pSlot : -1;
}

int Code_Variable_FindAlloc_Slot_From_Name(YYObjectBase* obj, String name)
{
    if ((obj == g_pGlobal) && !g_fJSGarbageCollection)
    {
        int slotsUsed = g_VarNamesGlobal.Count();
        for (int i = 0; i < slotsUsed; ++i)
        {
            const char* pName = (const char*)g_VarNamesGlobal.Get(i);
            if ((pName != NULL) && (strcmp(name, pName) == 0))
            {
                return i;
            }
        }
        return g_VarNamesGlobal.AddPointer((void*)YYStrDup(name));
    }

    int* pSlot = g_instanceVarLookup->FindCheckKey(name);
    if ((pSlot != NULL) && (*pSlot >= 0))
    {
        return *pSlot;
    }

    const char* pDup = YYStrDup(name);
    int newSlot = g_VarNamesInstance.AddPointer((void*)pDup);
    g_instanceVarLookup->Insert(pDup, newSlot);
    return newSlot;
}

int Code_Variable_Find_Slot_From_Local_Name(String name)
{
    int* pSlot = g_instanceVarLookup->FindCheckKey(name);
    return (pSlot != NULL) ? *pSlot : -1;
}

int Code_Variable_Find_Slot_From_Global_Name(String name)
{
    int slotsUsed = g_VarNamesGlobal.Count();
    for (int i = 0; i < slotsUsed; ++i)
    {
        const char* pName = (const char*)g_VarNamesGlobal.Get(i);
        if ((pName != NULL) && (strcmp(name, pName) == 0))
        {
            return i;
        }
    }
    return -1;
}

// ============================================================================
// Reverse variable ID -> name resolution & local-name chunk loader
// ============================================================================

String Variable_GetName_Scope(const char* fn_name, int scope, int numb)
{
    int idx = numb - 100000;
    if (!g_subFunctionsOption)
    {
        if ((idx >= 0) && (idx < VarNumb))
        {
            return VarNames[idx];
        }
        return "<unknown variable>";
    }

    if (idx < 0)
    {
        return "<unknown variable>";
    }

    if ((scope == OBJECT_LOCAL) || (scope == OBJECT_LOCAL_CHAIN))
    {
        for (int i = 0; i < g_numFunctionsForLocalVars; ++i)
        {
            if (strcmp(g_localVariableNamesForFunctions[i].functionName, fn_name) == 0)
            {
                return g_localVariableNamesForFunctions[i].variableNames[idx];
            }
        }

        if (g_fJSGarbageCollection)
        {
            CScript* pParent = Script_Find_Parent(fn_name);
            if (pParent != NULL)
            {
                char parentFn[4096];
                snprintf(parentFn, sizeof(parentFn), "gml_Script_%s", pParent->s_name);
                for (int i = 0; i < g_numFunctionsForLocalVars; ++i)
                {
                    if (strcmp(g_localVariableNamesForFunctions[i].functionName, parentFn) == 0)
                    {
                        return g_localVariableNamesForFunctions[i].variableNames[idx];
                    }
                }
            }
        }

        return "<unknown variable>";
    }

    if (scope == OBJECT_GLOBAL)
    {
        if (idx < g_VarNamesGlobal.Count())
        {
            return (String)g_VarNamesGlobal.Get(idx);
        }
        return "<unknown variable>";
    }

    if ((scope > 100000) || (scope == OBJECT_SELF) || (scope == OBJECT_REF) || (scope == OBJECT_SCOPE_CHAIN))
    {
        if (idx < g_VarNamesInstance.Count())
        {
            return (String)g_VarNamesInstance.Get(idx);
        }

        for (int i = g_instanceVarLookup->Count() - 1; i >= 0; --i)
        {
            const char* pKey = NULL;
            int* pVal = g_instanceVarLookup->GetNthElement(i, &pKey);
            if ((pVal != NULL) && (*pVal == idx))
            {
                return pKey;
            }
        }
    }

    return "<unknown variable>";
}

void Code_Variable_Read_Local_Names(uint8* _pChunk)
{
    int numFuncs = *(int*)_pChunk;
    g_localVariableNamesForFunctions = (SLocalVariablesForFunction*)YYAlloc((int)(sizeof(SLocalVariablesForFunction) * (size_t)numFuncs));
    g_numFunctionsForLocalVars = numFuncs;

    int* pCursor = (int*)(_pChunk + 4);
    for (int i = 0; i < numFuncs; ++i)
    {
        int numVars    = pCursor[0];
        int fnNameOffs = pCursor[1];
        const char* pFnName = (fnNameOffs != 0) ? (const char*)(g_pWADBaseAddress + fnNameOffs) : NULL;

        g_localVariableNamesForFunctions[i].functionName  = YYStrDup(pFnName);
        g_localVariableNamesForFunctions[i].numVariables  = numVars;
        g_localVariableNamesForFunctions[i].variableNames = (char**)YYAlloc((int)(sizeof(char*) * (size_t)numVars));

        for (int j = 0; j < numVars; ++j)
        {
            int varNameOffs = pCursor[2 + j * 2 + 1];
            const char* pVarName = (varNameOffs != 0) ? (const char*)(g_pWADBaseAddress + varNameOffs) : NULL;
            g_localVariableNamesForFunctions[i].variableNames[j] = (char*)YYStrDup(pVarName);
        }

        pCursor += 2 + numVars * 2;
    }
}

String Code_Variable_Find_Name(const char* fn_name, int objind, int varind)
{
    if (varind < 100000)
    {
        return Variable_BuiltIn_Find_Name(varind);
    }
    return Variable_GetName_Scope(fn_name, objind, varind);
}

void FINALIZE_Code_Variable()
{
}
