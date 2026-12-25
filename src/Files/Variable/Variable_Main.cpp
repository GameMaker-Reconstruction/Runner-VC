// ============================================================================
// Files/Variable/Variable_Main.cpp
// Implements built-in variable registration/lookup, global variable tracking
// and serialization, JavaScript/GML lexical scope variable access, and
// instance/object-indexed variable get/set dispatch.
// ============================================================================

#include <string.h>

#include "Files/Variable/Variable_Main.h"
#include "Files/Variable/Variable_Class.h"
#include "Files/Base/Utils.h"
#include "Platform/Hash.h"
#include "Platform/List.h"
#include "Platform/LinkedList.h"
#include "Platform/OLinkedList.h"
#include "Platform/SLinkedList.h"
#include "Platform/MemoryManager.h"


#include "Files/Buffer/IBuffer.h"

#include "Files/Object/Object_Class.h"

#include "Files/Instance/Instance_Class.h"

#include "Files/Room/Room_Class.h"

// CScriptRef layout (derived from YYObjectBase, sizeof == 100 + 8 == 108)
class CScriptRef : public YYObjectBase
{
public:
    /* +0x0064 */ void* m_callScript;
    /* +0x0068 */ void* m_callCpp;
};
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_callScript) == 0x64, "CScriptRef::m_callScript offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CScriptRef, m_callCpp) == 0x68, "CScriptRef::m_callCpp offset mismatch");

// ============================================================================
// External runtime globals and functions
// ============================================================================

extern YYObjectBase*     g_pGlobal;
extern YYObjectBase*     g_pScopeHead;
extern int               g_nGlobalVariables;
extern CRoom*            Run_Room;
extern Hash<CObjectGM>*  g_ObjectHash;
extern List<CInstance*>  g_InstanceChangeArray;
extern List<CInstance*>  g_InstanceActivateDeactive;

bool   GET_RValue(RValue* _pDest, RValue* _pSource, int _array_index);
void   SET_RValue(RValue* _pDest, RValue* _pSource, int _array_index);
void   Call_Accessor_Get(YYObjectBase* _pSelf, RValue* _pResult, RValue* _accessor);
void   Call_Accessor_Set(YYObjectBase* _pSelf, RValue* _pVal, RValue* _accessor);
String Code_Variable_Find_Name(const char* fn_name, int objind, int varind);
bool   Code_Function_Find(String name, int* ind);
void   Code_Function_GET_the_function(int ind, String* name, void** routine, int* argnumb, int* funckind);
void   YYSetScriptRef(RValue* _pVal);
String Object_Name(int ind);

// Special object index constant (OBJECT_ALL == -3)
static const int OBJECT_ALL_IND = -3;

// ============================================================================
// Globals owned by Variable_Main.cpp
// ============================================================================

RVariableRoutine               builtin_variables[MAXVARIABLES];
int                            builtin_numb = 0;
cARRAY_STRUCTURE<bool>         globdecl;
CHashMap<const char*, int, 7>* g_builtinVarLookup = NULL;

// ============================================================================
// Helper to test whether an instance belongs to an object type or descendant
// ============================================================================

static inline bool InstanceMatchesObject(CInstance* _pInst, int _obj_ind)
{
    CObjectGM* pObj = _pInst->GetObj();
    if (pObj == NULL)
    {
        return false;
    }
    int id;
    do
    {
        id = pObj->GetID();
        pObj = pObj->GetParentPointer();
    }
    while ((pObj != NULL) && (id != _obj_ind));

    return (id == _obj_ind) && !_pInst->GetMarked() && !_pInst->GetDeactivated();
}

// ============================================================================
// Global variable declaration table
// ============================================================================

void Variable_Global_Init()
{
    globdecl.setLength(10000);
    memset(globdecl.Array, 0, sizeof(bool) * 10000);
}

void Variable_Global_Declare(int var_ind)
{
    int idx = var_ind - 100000;
    if (idx < 0)
    {
        return;
    }

    int oldLen = globdecl.Length;
    if (idx >= oldLen)
    {
        int newLen = oldLen + 1000;
        globdecl.setLength(newLen);
        memset(&globdecl.Array[oldLen], 0, (size_t)(newLen - oldLen));
    }
    globdecl.Array[idx] = true;
}

bool Variable_Global_Declared(int var_ind)
{
    int idx = var_ind - 100000;
    if ((idx >= 0) && (idx < globdecl.Length))
    {
        return globdecl.Array[idx];
    }
    return false;
}

// ============================================================================
// Lexical scope chain variable operations
// ============================================================================

bool Variable_Scope_DeleteVar(int var_ind, int arr_ind)
{
    YYObjectBase* pObj = g_pScopeHead;
    if (pObj == NULL)
    {
        return true;
    }

    const char* pName = NULL;
    while (pObj != NULL)
    {
        if (pObj->m_nvars != 0)
        {
            RValue val;
            GET_RValue(&val, pObj->GetYYVar(var_ind - 100000), arr_ind);
            if (val.kind != VALUE_UNSET)
            {
                if ((val.flags & ERV_Configurable) == 0)
                {
                    return false;
                }
                RValue unset;
                unset.v64  = 0;
                unset.kind = VALUE_UNSET;
                PushContextStack(pObj);
                SET_RValue(pObj->GetYYVar(var_ind - 100000), &unset, arr_ind);
                PopContextStack();
                return true;
            }
        }
        if (pName == NULL)
        {
            pName = Code_Variable_Find_Name(NULL, -11, var_ind);
        }
        pObj = pObj->m_pPrevObject;
    }
    return true;
}

void Variable_Scope_SetVar(int var_ind, int arr_ind, RValue* val)
{
    YYObjectBase* pObj  = g_pScopeHead;
    RValue*       pSlot = NULL;

    if (pObj != NULL)
    {
        const char* pName = NULL;
        int idx = var_ind - 100000;
        while (pObj != NULL)
        {
            if (pObj->m_nvars != 0)
            {
                RValue* pCheck = pObj->GetYYVar(idx);
                if ((pCheck->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
                {
                    pSlot = pObj->GetYYVar(idx);
                    break;
                }
            }
            if (pName == NULL)
            {
                pName = Code_Variable_Find_Name(NULL, -11, var_ind);
            }
            pObj = pObj->m_pPrevObject;
        }
    }

    if (pSlot == NULL)
    {
        pObj = g_pScopeHead;
        if (pObj->m_nvars != 0)
        {
            pSlot = pObj->GetYYVar(var_ind - 100000);
        }
    }

    if (pSlot != NULL)
    {
        if (((pSlot->kind & MASK_KIND_RVALUE) == VALUE_OBJECT) && (pSlot->pObj->m_kind == OBJECT_KIND_ACCESSOR))
        {
            Call_Accessor_Set(pObj, val, pSlot);
        }
        else
        {
            int flags = (pSlot->kind != VALUE_UNSET) ? pSlot->flags : (ERV_Enumerable | ERV_Configurable | ERV_Writable);
            PushContextStack(pObj);
            SET_RValue(pSlot, val, arr_ind);
            PopContextStack();
            pSlot->flags = flags;
        }
    }
}

bool Variable_Scope_GetVar(int var_ind, int arr_ind, RValue* val)
{
    bool res = false;
    val->kind = VALUE_UNSET;

    YYObjectBase* pObj = g_pScopeHead;
    while (pObj != NULL)
    {
        if (pObj->m_nvars != 0)
        {
            res = GET_RValue(val, pObj->GetYYVar(var_ind - 100000), arr_ind);
            if (val->kind != VALUE_UNSET)
            {
                res = true;
                if (((val->kind & MASK_KIND_RVALUE) == VALUE_OBJECT) && (val->pObj != NULL))
                {
                    if (val->pObj->m_kind == OBJECT_KIND_ACCESSOR)
                    {
                        RValue accessor;
                        accessor.kind = VALUE_OBJECT;
                        accessor.pObj = val->pObj;
                        Call_Accessor_Get(pObj, val, &accessor);
                    }
                    if (val->kind == VALUE_UNSET)
                    {
                        break;
                    }
                }
                return true;
            }
        }
        pObj = pObj->m_pPrevObject;
    }

    int func_ind = 0;
    if (Code_Function_Find(NULL, &func_ind))
    {
        String name    = NULL;
        void*  routine = NULL;
        int    argnumb = 0;
        int    funckind = 0;
        Code_Function_GET_the_function(func_ind, &name, &routine, &argnumb, &funckind);
        YYSetScriptRef(val);
        ((CScriptRef*)val->pObj)->m_callCpp = routine;
        return true;
    }

    return res;
}

// ============================================================================
// Global variable get / set
// ============================================================================

void Variable_Global_SetVar(int var_ind, int arr_ind, RValue* val)
{
    __ContextStackHelper __ctx(g_pGlobal);
    if (g_pGlobal->m_nvars != 0)
    {
        RValue* pSlot = g_pGlobal->GetYYVar(var_ind - 100000);
        int flags = pSlot->flags;
        int kind  = pSlot->kind;
        SET_RValue(pSlot, val, arr_ind);
        pSlot->flags = (kind != VALUE_UNSET) ? flags : (ERV_Enumerable | ERV_Configurable | ERV_Writable);
    }
}

bool Variable_Global_GetVar(int var_ind, int arr_ind, RValue* val)
{
    bool res = false;
    if (g_pGlobal->m_nvars != 0)
    {
        res = GET_RValue(val, g_pGlobal->GetYYVar(var_ind - 100000), arr_ind);
        if (val->kind == VALUE_UNSET)
        {
            String pName = Code_Variable_Find_Name(NULL, -5, var_ind);
            int func_ind = 0;
            if (Code_Function_Find(pName, &func_ind))
            {
                String name     = NULL;
                void*  routine  = NULL;
                int    argnumb  = 0;
                int    funckind = 0;
                Code_Function_GET_the_function(func_ind, &name, &routine, &argnumb, &funckind);
                YYSetScriptRef(val);
                ((CScriptRef*)val->pObj)->m_callCpp = routine;
                return true;
            }
        }
    }
    return res;
}

// ============================================================================
// Built-in variable registration and lookup
// ============================================================================

void Variable_BuiltIn_Add(String name, TGetVarRoutine getroutine, TSetVarRoutine setroutine, bool canset)
{
    (void)canset;

    if (builtin_numb == MAXVARIABLES)
    {
        ShowMessage("INTERNAL ERROR: Adding too many variables");
        return;
    }

    if (builtin_variables[builtin_numb].f_name != NULL)
    {
        MemoryManager::Free(builtin_variables[builtin_numb].f_name);
        builtin_variables[builtin_numb].f_name = NULL;
    }

    builtin_variables[builtin_numb].f_name       = YYStrDup(name);
    builtin_variables[builtin_numb].f_getroutine = getroutine;
    builtin_variables[builtin_numb].f_setroutine = setroutine;
    builtin_variables[builtin_numb].f_canset     = (setroutine != NULL);

    g_builtinVarLookup->Insert(name, builtin_numb);
    ++builtin_numb;
}

int Variable_BuiltIn_Find(String name)
{
    int* pInd = g_builtinVarLookup->Find(name);
    if (pInd != NULL)
    {
        return *pInd;
    }
    return -1;
}

String Variable_BuiltIn_Find_Name(int ind)
{
    if ((ind >= 0) && (ind < builtin_numb))
    {
        return builtin_variables[ind].f_name;
    }
    return "<unknown built-in variable>";
}

// ============================================================================
// Direct variable get / set on an explicit YYObjectBase / CInstance
// ============================================================================

bool Variable_GetValue_Direct(YYObjectBase* inst, int var_ind, int array_ind, RValue* res)
{
    if ((unsigned int)var_ind <= 9999u)
    {
        return builtin_variables[var_ind].f_getroutine((CInstance*)inst, array_ind, res);
    }

    if (inst->m_nvars != 0)
    {
        return GET_RValue(res, inst->GetYYVar(var_ind - 100000), array_ind);
    }

    return false;
}

bool Variable_SetValue_Direct(YYObjectBase* inst, int var_ind, int array_ind, RValue* res)
{
    if (var_ind <= 9999)
    {
        if (builtin_variables[var_ind].f_canset)
        {
            return builtin_variables[var_ind].f_setroutine((CInstance*)inst, array_ind, res);
        }
        return false;
    }

    if (inst->m_nvars != 0)
    {
        SET_RValue(inst->GetYYVar(var_ind - 100000), res, array_ind);
    }
    return true;
}

// ============================================================================
// Object-type lookup helpers (weak inline symbols matching ELF STB_WEAK)
// ============================================================================

inline bool Variable_GetValue_OBJTYPE(int obj_ind, int var_ind, int array_ind, RValue* res)
{
    CObjectGM* pObj = g_ObjectHash->Find((unsigned int)obj_ind);
    if (pObj != NULL)
    {
        SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                if ((unsigned int)var_ind <= 9999u)
                {
                    return builtin_variables[var_ind].f_getroutine(pInst, array_ind, res);
                }
                if (pInst->m_nvars != 0)
                {
                    return GET_RValue(res, pInst->GetYYVar(var_ind - 100000), array_ind);
                }
                return false;
            }
            pInst = pNext;
        }
    }

    CInstance* pFound = NULL;
    for (int i = 0; i < g_InstanceChangeArray.Count; ++i)
    {
        CInstance* pInst = g_InstanceChangeArray.m_pArray[i];
        if (InstanceMatchesObject(pInst, obj_ind))
        {
            pFound = pInst;
            break;
        }
    }

    if (pFound == NULL)
    {
        for (int i = 0; i < g_InstanceActivateDeactive.Count; ++i)
        {
            CInstance* pInst = g_InstanceActivateDeactive.m_pArray[i];
            if (InstanceMatchesObject(pInst, obj_ind))
            {
                pFound = pInst;
                break;
            }
        }
    }

    if (pFound == NULL)
    {
        g_fInstanceNotFound = true;
        return false;
    }

    if ((unsigned int)var_ind <= 9999u)
    {
        return builtin_variables[var_ind].f_getroutine(pFound, array_ind, res);
    }

    if (pFound->m_nvars != 0)
    {
        return GET_RValue(res, pFound->GetYYVar(var_ind - 100000), array_ind);
    }

    return false;
}

inline bool YYGML_Variable_GetValue_OBJTYPE(int obj_ind, int var_ind, int array_ind, RValue* res)
{
    CObjectGM* pObj = g_ObjectHash->Find((unsigned int)obj_ind);
    if (pObj != NULL)
    {
        SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                GET_RValue(res, pInst->GetYYVar(var_ind), array_ind);
                return true;
            }
            pInst = pNext;
        }
    }

    for (int i = 0; i < g_InstanceChangeArray.Count; ++i)
    {
        CInstance* pInst = g_InstanceChangeArray.m_pArray[i];
        if ((pInst->GetObjectIndex() == obj_ind) && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            GET_RValue(res, pInst->GetYYVar(var_ind), array_ind);
            return true;
        }
    }

    for (int i = 0; i < g_InstanceActivateDeactive.Count; ++i)
    {
        CInstance* pInst = g_InstanceActivateDeactive.m_pArray[i];
        if ((pInst->GetObjectIndex() == obj_ind) && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            GET_RValue(res, pInst->GetYYVar(var_ind), array_ind);
            return true;
        }
    }

    return false;
}

// ============================================================================
// Object/instance-indexed variable get / set
// ============================================================================

bool Variable_GetValue(int obj_ind, int var_ind, int array_ind, RValue* res)
{
    g_fInstanceNotFound = false;

    CInstance* pInst = NULL;
    if (obj_ind == OBJECT_ALL_IND)
    {
        CInstance* pCur = Run_Room->GetActiveList()->m_pFirst;
        while (pCur != NULL)
        {
            if (!pCur->GetMarked() && !pCur->GetDeactivated())
            {
                pInst = pCur;
                break;
            }
            pCur = pCur->GetNext();
        }
    }
    else if (obj_ind >= 0)
    {
        if (obj_ind <= 99999)
        {
            return Variable_GetValue_OBJTYPE(obj_ind, var_ind, array_ind, res);
        }
        CInstance* pFound = CInstance::Find(obj_ind);
        if ((pFound != NULL) && !pFound->GetMarked())
        {
            pInst = pFound;
        }
    }

    if (pInst == NULL)
    {
        g_fInstanceNotFound = true;
        return false;
    }

    if ((unsigned int)var_ind <= 9999u)
    {
        return builtin_variables[var_ind].f_getroutine(pInst, array_ind, res);
    }

    if (pInst->m_nvars != 0)
    {
        return GET_RValue(res, pInst->GetYYVar(var_ind - 100000), array_ind);
    }

    return false;
}

String Variable_GetObjectName(int obj_ind, int var_ind)
{
    (void)var_ind;

    if (obj_ind == OBJECT_ALL_IND)
    {
        CInstance* pCur = Run_Room->GetActiveList()->m_pFirst;
        while (pCur != NULL)
        {
            if (!pCur->GetMarked() && !pCur->GetDeactivated())
            {
                return Object_Name(pCur->GetObjectIndex());
            }
            pCur = pCur->GetNext();
        }
        g_fInstanceNotFound = true;
        return "<unknown_object>";
    }

    if (obj_ind >= 0)
    {
        if (obj_ind <= 99999)
        {
            return Object_Name(obj_ind);
        }
        CInstance* pFound = CInstance::Find(obj_ind);
        if ((pFound != NULL) && !pFound->GetMarked())
        {
            return Object_Name(pFound->GetObjectIndex());
        }
    }

    return "<unknown_object>";
}

bool YYGML_Variable_GetValue(int obj_ind, int var_ind, int array_ind, RValue* res)
{
    CInstance* pInst = NULL;
    if (obj_ind == OBJECT_ALL_IND)
    {
        CInstance* pCur = Run_Room->GetActiveList()->m_pFirst;
        while (pCur != NULL)
        {
            if (!pCur->GetMarked() && !pCur->GetDeactivated())
            {
                pInst = pCur;
                break;
            }
            pCur = pCur->GetNext();
        }
    }
    else
    {
        if (obj_ind < 0)
        {
            return false;
        }
        if (obj_ind <= 99999)
        {
            return YYGML_Variable_GetValue_OBJTYPE(obj_ind, var_ind, array_ind, res);
        }
        CInstance* pFound = CInstance::Find(obj_ind);
        if ((pFound == NULL) || pFound->GetMarked())
        {
            return false;
        }
        pInst = pFound;
    }

    if (pInst == NULL)
    {
        return false;
    }

    GET_RValue(res, pInst->GetYYVar(var_ind), array_ind);
    return true;
}

bool Variable_SetValue(int obj_ind, int var_ind, int array_ind, RValue* res)
{
    if (obj_ind == OBJECT_ALL_IND)
    {
        CInstance* pCur = Run_Room->GetActiveList()->m_pFirst;
        bool bFound  = false;
        bool bResult = false;
        while (pCur != NULL)
        {
            CInstance* pNext = pCur->GetNext();
            if (!pCur->GetMarked() && !pCur->GetDeactivated())
            {
                if (var_ind <= 9999)
                {
                    if (builtin_variables[var_ind].f_canset)
                    {
                        bResult = builtin_variables[var_ind].f_setroutine(pCur, array_ind, res);
                    }
                    else
                    {
                        bResult = false;
                    }
                }
                else
                {
                    if (pCur->m_nvars != 0)
                    {
                        SET_RValue(pCur->GetYYVar(var_ind - 100000), res, array_ind);
                    }
                    bResult = true;
                }
                bFound = true;
            }
            pCur = pNext;
        }
        if (!bFound)
        {
            YYError("Unable to find any instance for object index '%d'", obj_ind);
        }
        return bResult;
    }

    if (obj_ind < 0)
    {
        return false;
    }

    if (obj_ind > 99999)
    {
        CInstance* pInst = CInstance::Find(obj_ind);
        if ((pInst == NULL) || pInst->GetMarked())
        {
            YYError("Unable to find any instance for object index '%d'", obj_ind);
            return false;
        }
        if (var_ind <= 9999)
        {
            if (builtin_variables[var_ind].f_canset)
            {
                return builtin_variables[var_ind].f_setroutine(pInst, array_ind, res);
            }
            return false;
        }
        if (pInst->m_nvars != 0)
        {
            SET_RValue(pInst->GetYYVar(var_ind - 100000), res, array_ind);
        }
        return true;
    }

    CObjectGM* pObj = g_ObjectHash->Find((unsigned int)obj_ind);
    bool bFound  = false;
    bool bResult = false;

    if (pObj != NULL)
    {
        SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                if (var_ind <= 9999)
                {
                    bResult = builtin_variables[var_ind].f_canset &&
                              builtin_variables[var_ind].f_setroutine(pInst, array_ind, res);
                }
                else
                {
                    if (pInst->m_nvars != 0)
                    {
                        SET_RValue(pInst->GetYYVar(var_ind - 100000), res, array_ind);
                    }
                    bResult = true;
                }
                bFound = true;
            }
            pInst = pNext;
        }
    }

    for (int i = 0; i < g_InstanceChangeArray.Count; ++i)
    {
        CInstance* pInst = g_InstanceChangeArray.m_pArray[i];
        if (InstanceMatchesObject(pInst, obj_ind))
        {
            if (var_ind <= 9999)
            {
                bResult = builtin_variables[var_ind].f_canset &&
                          builtin_variables[var_ind].f_setroutine(pInst, array_ind, res);
            }
            else
            {
                if (pInst->m_nvars != 0)
                {
                    SET_RValue(pInst->GetYYVar(var_ind - 100000), res, array_ind);
                }
                bResult = true;
            }
            bFound = true;
        }
    }

    for (int i = 0; i < g_InstanceActivateDeactive.Count; ++i)
    {
        CInstance* pInst = g_InstanceActivateDeactive.m_pArray[i];
        if (InstanceMatchesObject(pInst, obj_ind))
        {
            if (var_ind <= 9999)
            {
                bResult = builtin_variables[var_ind].f_canset &&
                          builtin_variables[var_ind].f_setroutine(pInst, array_ind, res);
            }
            else
            {
                if (pInst->m_nvars != 0)
                {
                    SET_RValue(pInst->GetYYVar(var_ind - 100000), res, array_ind);
                }
                bResult = true;
            }
            bFound = true;
        }
    }

    if (!bFound)
    {
        YYError("Unable to find any instance for object index '%d' name '%s'",
                obj_ind, (pObj != NULL) ? pObj->GetName() : "(null)");
    }

    return bResult;
}

bool YYGML_Variable_SetValue(int obj_ind, int var_ind, int array_ind, RValue* res)
{
    if (obj_ind == OBJECT_ALL_IND)
    {
        CInstance* pCur = Run_Room->GetActiveList()->m_pFirst;
        while (pCur != NULL)
        {
            CInstance* pNext = pCur->GetNext();
            if (!pCur->GetMarked() && !pCur->GetDeactivated())
            {
                SET_RValue(pCur->GetYYVar(var_ind), res, array_ind);
            }
            pCur = pNext;
        }
        return true;
    }

    if (obj_ind < 0)
    {
        return false;
    }

    if (obj_ind > 99999)
    {
        CInstance* pInst = CInstance::Find(obj_ind);
        if ((pInst != NULL) && !pInst->GetMarked())
        {
            SET_RValue(pInst->GetYYVar(var_ind), res, array_ind);
        }
        return true;
    }

    CObjectGM* pObj = g_ObjectHash->Find((unsigned int)obj_ind);
    if (pObj != NULL)
    {
        SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                SET_RValue(pInst->GetYYVar(var_ind), res, array_ind);
            }
            pInst = pNext;
        }
    }

    for (int i = 0; i < g_InstanceChangeArray.Count; ++i)
    {
        CInstance* pInst = g_InstanceChangeArray.m_pArray[i];
        if ((pInst->GetObjectIndex() == obj_ind) && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            SET_RValue(pInst->GetYYVar(var_ind), res, array_ind);
        }
    }

    return true;
}

// ============================================================================
// Global variable serialization and shutdown
// ============================================================================

void Variable_Global_Serialise(IBuffer* _buffer)
{
    _buffer->Write((int32)g_nGlobalVariables);
    for (int i = 0; i < g_nGlobalVariables; ++i)
    {
        g_pGlobal->GetYYVar(i)->Serialise(_buffer);
    }

    _buffer->Write((int32)globdecl.Length);
    for (int i = 0; i < globdecl.Length; ++i)
    {
        _buffer->Write(globdecl.Array[i]);
    }
}

bool Variable_Global_DeSerialise(IBuffer* _buffer)
{
    int numGlobals = _buffer->ReadS32();
    if (numGlobals != g_nGlobalVariables)
    {
        YYError("Save game format has changed");
    }

    for (int i = 0; i < g_nGlobalVariables; ++i)
    {
        g_pGlobal->GetYYVar(i)->DeSerialise(_buffer);
    }

    int len = _buffer->ReadS32();
    globdecl.setLength(len);
    for (int i = 0; i < len; ++i)
    {
        globdecl.Array[i] = _buffer->ReadBool();
    }

    return true;
}

void FINALIZE_Variable_Main()
{
    for (int i = 0; i < MAXVARIABLES; ++i)
    {
        if (builtin_variables[i].f_name != NULL)
        {
            MemoryManager::Free(builtin_variables[i].f_name);
            builtin_variables[i].f_name = NULL;
        }
    }
    memset(builtin_variables, 0, sizeof(builtin_variables));
    builtin_numb = 0;
    globdecl.setLength(0);
}
