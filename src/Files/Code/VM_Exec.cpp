// ============================================================================
// Files/Code/VM_Exec.cpp
// Core GML Bytecode Virtual Machine execution engine:
//   - Context stack & multithreaded/incremental/generational garbage collector
//   - Bytecode opcode handlers (arithmetic, bitwise, conversion, push/pop,
//     comparison/set, calls, branches, dup, with-iterators, env, ret/exit/break)
//   - VM::Exec / VM::ExecRelease / VM::ExecDebug execution loops
//   - Breakpoints, live debugger inspection & data-structure get/poke API
//   - String & RValue runtime helpers
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Thread.h"
#include "Platform/YYStrBuilder.h"
#include "Platform/Hash.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/LLVM/YYSlot.h"
#include "Files/Support/yoyo_linked_list.h"
#include "Files/Support/yoyo_unordered_hash.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/Variable/Variable_Class.h"
#include "Files/Variable/Variable_Main.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Layers.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Script/Script_Class.h"
#include "Files/Script/Script_Main.h"
#include "Files/Code/VMBuffer.h"
#include "Platform/List.h"
#include "Files/Code/VM.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Variable.h"
#include "Files/Code/Code_Error.h"

// ----------------------------------------------------------------------------
// Complete definitions for YYRValue & SYYStackTrace when YYLLVM is not defined
// ----------------------------------------------------------------------------

#if !defined(YYLLVM) && !defined(__YYLLVM__)
struct SYYStackTrace
{
    SYYStackTrace* pNext;
    const char*    pName;
    int            line;
    static SYYStackTrace* s_pStart;
};
#endif

// YYRValue is defined in Files/LLVM/YYGML.h (sizeof == 16)

#include "Files/Support/Support_Data_Structures.h"
#include "Files/Debug/Profiler.h"
#include "Files/Debug/Debug_NetworkInterface.h"
#include "Files/Physics/PhysicsObject_Class.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Javascript/Javascript.h"
#include "Files/Run/Run_Global.h"

// Variable error state globals (defined in Files/Variable/Variable_Main.cpp)
extern bool g_fIndexOutOfRange;
extern bool g_fInstanceNotFound;
extern int  g_nIndexOutOfRange1;
extern int  g_nIndexOutOfRange2;
extern int  g_nMaxIndexRange1;
extern int  g_nMaxIndexRange2;

// Peer Runner_Form / Extension / Exception / Instance globals
extern bool                   g_bLaunchedFromPlayer;
extern bool                   g_fDoExceptionUnwind;
extern VMExec*                g_caughtExec;
extern uint8*                 g_pExceptionSP;
extern RValue                 g_exceptionVar;
extern int                    g_nLocalVariables;
extern int                    g_nInstanceVariables;
extern uint32*                g_ppYYString;
extern uint8*                 g_pWADBaseAddress;
extern char**                 g_ppDebugPatchStrings;
extern int*                   callkind;
extern int*                   calllist;
extern List<CInstance*>       g_InstanceChangeArray;
extern List<CInstance*>       g_InstanceActivateDeactive;
extern bool Extension_Call_DLL_Function(int _id, int _argc, RValue* _pArgs, RValue* _pResult);
extern void DLL_Call(int _id, int _argc, RValue* _pArgs, RValue* _pResult);
extern void Ext_Call(int _id, int _argc, RValue* _pArgs, RValue* _pResult);

// Built-in variable getters used by VM::WriteInstanceBuiltInVariables
extern bool GV_PhysicsLinearVelocityX(CInstance* _pInst, int _index, RValue* _pVal);
extern bool GV_PhysicsLinearVelocityY(CInstance* _pInst, int _index, RValue* _pVal);
extern bool GV_PhysicsSpeedX(CInstance* _pInst, int _index, RValue* _pVal);
extern bool GV_PhysicsSpeedY(CInstance* _pInst, int _index, RValue* _pVal);
extern bool GV_PhysicsPositionX(CInstance* _pInst, int _index, RValue* _pVal);
extern bool GV_PhysicsPositionY(CInstance* _pInst, int _index, RValue* _pVal);
extern bool GV_PhysicsCOM_X(CInstance* _pInst, int _index, RValue* _pVal);
extern bool GV_PhysicsCOM_Y(CInstance* _pInst, int _index, RValue* _pVal);
extern bool GV_Layer(CInstance* _pInst, int _index, RValue* _pVal);

// External GC / object helpers
extern void DeterminePotentialRoot(YYObjectBase* _pContainer, YYObjectBase* _pObj);
extern YYObjectBase* g_pGlobal;
extern CInstance* g_pSelf;
extern CInstance* g_pOther;
extern int g_DebugStepCount;

// Timing helpers (extern "C")
extern "C"
{
    int64 Timing_Time();
    void  Timing_Wait(int64 _micros);
}

// Forward declarations for opcode handlers referenced in g_instructions
uint8* DoPush(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoPushLocal(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoPushGlobal(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoPushBuiltin(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoPushImmediate(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoPop(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoDup(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoConv(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoMul(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoDiv(uint32 d, uint8* pSP, const uint8* pParm, VMExec* pVMExec);
uint8* DoRem(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoMod(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoAdd(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoSub(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoAnd(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoOr(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoXor(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoNeg(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoNot(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoShl(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoShr(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoSet(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoBranch(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoBranchTrue(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoBranchFalse(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoCall(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoPushEnv(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoPopEnv(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoRet(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoExit(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* DoPopNull(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec);
uint8* PerformReturn(uint8* pSP, VMExec* pVMExec);
uint8* DoBreak(uint32 d, uint8 arg, uint8* pSP, const uint8* pParam, VMExec* pVMExec, bool _do_offset);
uint8* DoCallScript(CScript* pScript, int argc, uint8* pSP, VMExec* pVMExec, YYObjectBase* pLocals, YYObjectBase* pArguments);

// ============================================================================
// Global VM & Garbage Collector State (exact ELF .data/.bss layout & defaults)
// ============================================================================

bool                          g_UseMultithreadedGC    = true;
bool                          g_TargetMultithreadedGC = true;
double                        g_GMLMathEpsilon        = 1e-10;
SYYStackTrace**               g_ppYYStackTrace        = NULL;
int                           g_InstructionCount      = 0;
VMExec*                       g_pCurrentExec          = NULL;
bool                          g_DoSingleStep          = false;
bool                          g_DoLineSingleStep      = false;
bool                          g_fJSGarbageCollection  = false;
bool                          g_fJSIgnoreBadRefs      = false;
const char*                   g_SingleStepCurrentScript = NULL;
int                           g_SingleStepCurrentLine = -1;
int                           g_SingleStepRetCount    = 0;
int                           g_DebugStepType         = -1;
char*                         g_pEvalName             = "eval";
RFunction*                    g_pFunction             = NULL;
bool                          g_fVMUse                = true;

YYObjectBase**                g_ContextStack          = NULL;
int                           g_ContextStackTop       = 0;
int                           g_ContextStackMax       = 0;

YYObjectBase**                g_pObjectsToGC          = NULL;
YYObjectBase*                 g_pObjectGCFreeList     = NULL;
YYObjectBase*                 g_pObjectGCFreeListTail = NULL;
uint32                        g_ObjectsToGCSize       = 0;
uint32                        g_ObjectsToGCCapacity   = 0;

YYObjectBase**                g_pObjectsToDispose         = NULL;
uint32                        g_ObjectsToDisposeSize      = 0;
uint32                        g_ObjectsToDisposeCapacity  = 0;

RValue*                       g_pGCRValueFreeList         = NULL;
RValue*                       g_pGCRValueFreeListTail     = NULL;
RVariable*                    g_pGCRVariableFreeList      = NULL;
RVariable*                    g_pGCRVariableFreeListTail  = NULL;
volatile int                  g_ObjectGCcleanframe        = 0;
volatile int                  g_ObjectGCbuildframe        = 0;
CThread*                      g_pGCThread                 = NULL;
double                        g_GCThreadFuncWaitMargin    = 0.9;
double                        g_GCThreadFuncWaitBlend     = 0.02;

static SLinkList<CInstance*>  handledInstances(offsetof(CInstance, m_withLink));

char                          targetStr[16384];
int                           g_maxSizeStack          = 0;
bool                          g_fVMDebug              = false;
bool                          g_fVMDisasm             = false;
bool                          g_fVMTrace              = false;
bool                          g_fSuppressErrors       = false;
int                           g_ArgumentCount         = 0;
VMBreakpoint                  VM::m_breakpoints[256];

int                           g_GCWatermark           = 0;
int                           g_GCRangeStart          = 0;
int                           g_GCRangeNum            = 256;
int                           g_GCsweepStart          = 0;
bool                          g_GCmarking             = true;
uint32*                       g_DBGmap                = NULL;
int                           g_DBGMapsize            = 0;
int                           g_objectstouched        = 0;
int*                          g_slottraversalmap[2]      = { NULL, NULL };
int                           g_slottraversalnum[2]      = { 0, 0 };
int                           g_slottraversalcapacity[2] = { 0, 0 };
int                           g_currslottraversalmap     = 0;
int                           g_check                 = 0;
int                           g_rangecheck            = 1;
int                           g_GenToCollect          = 0;
int                           g_GCframe               = 0;
float                         g_GCgrowththresh        = 2.0f;
int                           g_GCobjectthresh        = 200;
float                         g_GCefficiencythresh    = 4.0f;
float                         g_GCefficiencythreshscale = 0.5f;
float                         g_GCefficiencyupscale   = 1.1f;
float                         g_GCtimescalethresh     = 2.0f;
int                           g_GCrootagethresh       = 30;

CBucket<32768, 1048576, false> stackPages;

int                           g_branchCount           = 0;
int                           g_retCount              = 0;
int                           g_execCount             = 0;

// Bytecode operand parameter byte size table (VM_Exec.cpp)
int g_paramSize[16] =
{
    8, // eVMT_Double
    4, // eVMT_Float
    4, // eVMT_Int
    8, // eVMT_Long
    4, // eVMT_Bool
    4, // eVMT_Variable
    4, // eVMT_String
    4, // eVMT_GMDebug_StringPatch
    0, // eVMT_Delete
    0, // eVMT_Undefined
    0,
    0,
    0,
    0,
    0,
    0, // eVMT_Error
};

// Direct-dispatch base opcode handler table (32 entries, indices 30 & 31 both DoPopNull)
PFUNC_DoInstruction g_instructions[eVMB_LastOne] =
{
    DoPush,          // 0:  eVMB_Push
    DoPushLocal,     // 1:  eVMB_Push_Local
    DoPushGlobal,    // 2:  eVMB_Push_Global
    DoPushBuiltin,   // 3:  eVMB_Push_Builtin
    DoPushImmediate, // 4:  eVMB_Push_Immediate
    DoPop,           // 5:  eVMB_Pop
    DoDup,           // 6:  eVMB_Dup
    DoConv,          // 7:  eVMB_Conv
    DoMul,           // 8:  eVMB_Mul
    DoDiv,           // 9:  eVMB_Div
    DoRem,           // 10: eVMB_Rem
    DoMod,           // 11: eVMB_Mod
    DoAdd,           // 12: eVMB_Add
    DoSub,           // 13: eVMB_Sub
    DoAnd,           // 14: eVMB_And
    DoOr,            // 15: eVMB_Or
    DoXor,           // 16: eVMB_Xor
    DoNeg,           // 17: eVMB_Neg
    DoNot,           // 18: eVMB_Not
    DoShl,           // 19: eVMB_Shl
    DoShr,           // 20: eVMB_Shr
    DoSet,           // 21: eVMB_Set
    DoBranch,        // 22: eVMB_Branch
    DoBranchTrue,    // 23: eVMB_Btrue
    DoBranchFalse,   // 24: eVMB_Bfalse
    DoCall,          // 25: eVMB_Call
    DoPushEnv,       // 26: eVMB_Pushenv
    DoPopEnv,        // 27: eVMB_Popenv
    DoRet,           // 28: eVMB_Ret
    DoExit,          // 29: eVMB_Exit
    DoPopNull,       // 30: eVMB_Popnull
    DoPopNull,       // 31: unused -> DoPopNull
};

// ============================================================================
// Context Stack Helpers (VM_Exec.cpp:146-176)
// ============================================================================

void PushContextStack(YYObjectBase* _pObj)
{
    if (g_fJSGarbageCollection)
    {
        if (g_ContextStackTop == g_ContextStackMax)
        {
            g_ContextStackMax = (g_ContextStackTop != 0) ? (g_ContextStackTop * 2) : 1;
            g_ContextStack = (YYObjectBase**)MemoryManager::ReAlloc(
                g_ContextStack, (size_t)g_ContextStackMax * sizeof(YYObjectBase*), __FILE__, __LINE__, false);
        }
        g_ContextStack[g_ContextStackTop++] = _pObj;
    }
}

void PopContextStack()
{
    if (g_ContextStackTop > 0)
    {
        --g_ContextStackTop;
    }
}

YYObjectBase* GetContextStackTop()
{
    if (g_ContextStackTop > 0)
    {
        return g_ContextStack[g_ContextStackTop - 1];
    }
    return NULL;
}

// ============================================================================
// GC Free List & Dispose List Helpers (VM_Exec.cpp:203-295)
// ============================================================================

void AddObjectToGCFreeList(YYObjectBase* _pObj)
{
    if (_pObj != NULL)
    {
        if (g_ObjectsToGCSize == g_ObjectsToGCCapacity)
        {
            g_ObjectsToGCCapacity = (g_ObjectsToGCSize != 0) ? (g_ObjectsToGCSize * 2) : 1;
            g_pObjectsToGC = (YYObjectBase**)MemoryManager::ReAlloc(
                g_pObjectsToGC, (size_t)g_ObjectsToGCCapacity * sizeof(YYObjectBase*), __FILE__, __LINE__, false);
        }
        g_pObjectsToGC[g_ObjectsToGCSize++] = _pObj;
    }
}

void ResetObjectGCList()
{
    if ((g_pObjectGCFreeListTail != NULL) && (g_pObjectGCFreeList != NULL))
    {
        g_pObjectGCFreeListTail->m_pNextObject = YYObjectBase::ms_pFreeList;
        YYObjectBase::ms_pFreeList = g_pObjectGCFreeList;
        g_pObjectGCFreeList     = NULL;
        g_pObjectGCFreeListTail = NULL;
    }

    if ((g_pGCRValueFreeList != NULL) && (g_pGCRValueFreeListTail != NULL))
    {
        g_pGCRValueFreeListTail->ptr = g_pRValueFreeList;
        g_pRValueFreeList       = g_pGCRValueFreeList;
        g_pGCRValueFreeList     = NULL;
        g_pGCRValueFreeListTail = NULL;
    }
    else if ((g_pGCRValueFreeList != NULL) && (g_pGCRValueFreeListTail != NULL))
    {
        g_pGCRVariableFreeListTail->pNext2 = CVariableList::ms_freeEntries;
        CVariableList::ms_freeEntries = g_pGCRVariableFreeList;
        g_pGCRVariableFreeList     = NULL;
        g_pGCRVariableFreeListTail = NULL;
    }

    g_ObjectsToGCSize = 0;
}

void AddObjectToDisposeList(YYObjectBase* _pObj)
{
    if (_pObj != NULL)
    {
        if (g_ObjectsToDisposeSize == g_ObjectsToDisposeCapacity)
        {
            g_ObjectsToDisposeCapacity = (g_ObjectsToDisposeSize != 0) ? (g_ObjectsToDisposeSize * 2) : 1;
            g_pObjectsToDispose = (YYObjectBase**)MemoryManager::ReAlloc(
                g_pObjectsToDispose, (size_t)g_ObjectsToDisposeCapacity * sizeof(YYObjectBase*), __FILE__, __LINE__, false);
        }
        g_pObjectsToDispose[g_ObjectsToDisposeSize++] = _pObj;
    }
}

void ProcessObjectDisposeList()
{
    for (uint32 i = 0; i < g_ObjectsToDisposeSize; ++i)
    {
        YYObjectBase* pObj = g_pObjectsToDispose[i];
        RValue result;
        CLEAR_RValue(result);
        JS_GetProperty(pObj, &result, "dispose");
        Call_RValue(pObj, NULL, &result, 0, NULL);
        pObj->m_flags |= EOBF_HAVE_RUN_DISPOSE;
    }
    g_ObjectsToDisposeSize = 0;
}

// ============================================================================
// Background Garbage Collector Thread (VM_Exec.cpp:302-430)
// ============================================================================

void* GCThreadFunc(CThread* _pThread)
{
    int64 lastSleep = -1;
    int64 lastTime  = -1;
    int64 nextTime  = -1;

    while (!_pThread->m_bTerminate)
    {
        if (g_ObjectGCcleanframe < g_ObjectGCbuildframe)
        {
            int64 curTime = Timing_Time();
            if (lastTime != -1)
            {
                int64 diff = curTime - lastTime;
                if (diff > 40000)
                {
                    diff = 40000;
                }
                nextTime = curTime + diff;
            }
            lastTime = curTime;

            for (uint32 i = 0; i < g_ObjectsToGCSize; ++i)
            {
                YYObjectBase::FreeVars(
                    g_pObjectsToGC[i],
                    &g_pGCRValueFreeList,
                    &g_pGCRValueFreeListTail,
                    &g_pGCRVariableFreeList,
                    &g_pGCRVariableFreeListTail);

                if (g_pObjectGCFreeList == NULL)
                {
                    g_pObjectGCFreeListTail = g_pObjectsToGC[i];
                }
                g_pObjectsToGC[i]->m_pNextObject = g_pObjectGCFreeList;
                g_pObjectsToGC[i]->m_pPrevObject = NULL;
                g_pObjectGCFreeList = g_pObjectsToGC[i];
            }

            ++g_ObjectGCcleanframe;

            if (nextTime != -1)
            {
                int64 remaining = nextTime - Timing_Time();
                int64 slp       = 0;
                if (lastSleep != -1)
                {
                    double scaled = (double)remaining * g_GCThreadFuncWaitMargin;
                    if ((double)lastSleep <= scaled)
                    {
                        slp = (int64)((double)lastSleep + (double)(remaining - lastSleep) * g_GCThreadFuncWaitBlend);
                    }
                    else
                    {
                        slp = (int64)scaled;
                    }
                }
                if (slp < 0)
                {
                    slp = 0;
                }
                Timing_Wait(slp);
                lastSleep = slp;
            }
        }
    }
    return NULL;
}

void StartGCThread()
{
    if (g_pGCThread == NULL)
    {
        g_pGCThread = new CThread();
        g_pGCThread->Start((PThreadFunc)GCThreadFunc, NULL);
    }
}

void EndGCThread()
{
    if (g_pGCThread != NULL)
    {
        g_pGCThread->RequestTerminate();
        g_pGCThread->WaitForExit();
        delete g_pGCThread;
        g_pGCThread = NULL;
    }
}

void WaitForGCThread()
{
    while (g_ObjectGCcleanframe < g_ObjectGCbuildframe)
    {
    }
}

void KickOffGCThread()
{
    ++g_ObjectGCbuildframe;
}

// ============================================================================
// Handled Instances Container for `with` Iterators (VM_Exec.cpp:438-510)
// ============================================================================

void InitialiseHandledContainer()
{
}

void ClearHandledContainer()
{
    handledInstances.Clear();
}

bool InstanceHandled(CInstance* pInstance)
{
    bool wasHandled = (pInstance->m_withLink.list == &handledInstances);
    handledInstances.AddTail(pInstance->m_withLink);
    return wasHandled;
}

void HandleInstance(CInstance* pInstance)
{
    handledInstances.AddTail(pInstance->m_withLink);
}

void CheckInstances(int number)
{
    int count = 0;
    for (SLink* p = handledInstances.head; handledInstances.NotEnd(p); p = p->next)
    {
        ++count;
    }
    if (count != number)
    {
        dbg_csol.Output("CheckInstances %d is bad!!\n", number);
#if defined(_MSC_VER)
        __debugbreak();
#else
        __builtin_trap();
#endif
    }
    dbg_csol.Output("CheckInstances %d is okay\n", number);
}

int CountInstances()
{
    int count = 0;
    for (SLink* p = handledInstances.head; handledInstances.NotEnd(p); p = p->next)
    {
        ++count;
    }
    return count;
}

YYObjectBase** IterateInstances(YYObjectBase** ppInstances, VMExec* pVMExec)
{
    YYObjectBase** ppOut = ppInstances;
    SLink* pCurr = handledInstances.head;
    if (handledInstances.NotEnd(pCurr))
    {
        YYObjectBase* pPrevObj = NULL;
        do
        {
            CInstance* pInst = handledInstances.GetData(pCurr);
            *ppOut = pPrevObj;
            pVMExec->pSelf = pInst;
            SLink* pNext = pCurr->next;
            handledInstances.Remove(pInst->m_withLink);
            ++ppOut;
            pPrevObj = pInst;
            pCurr = pNext;
        }
        while (handledInstances.NotEnd(pCurr));
    }
    return ppOut;
}

// ============================================================================
// TErrStreamConsole & Runtime Error / Logging Helpers (VM_Exec.cpp:512-725)
// ============================================================================

TErrStreamConsole::TErrStreamConsole()
{
    m_outputBufferSize = 102400;
    m_outputBuffer = (char*)MemoryManager::Alloc(m_outputBufferSize, __FILE__, __LINE__, false);
    m_outputBuffer[0] = '\0';
}

void TErrStreamConsole::Output(const char* szOutput, ...)
{
    va_list args;
    va_start(args, szOutput);
    vsnprintf(targetStr, sizeof(targetStr), szOutput, args);
    va_end(args);

    size_t curLen = strlen(m_outputBuffer);
    size_t addLen = strlen(targetStr);
    if (curLen + addLen + 2 >= m_outputBufferSize)
    {
        m_outputBufferSize += (unsigned int)addLen + 1024;
        m_outputBuffer = (char*)MemoryManager::ReAlloc(m_outputBuffer, m_outputBufferSize, __FILE__, __LINE__, false);
    }
    strcat(m_outputBuffer, targetStr);
}

YYObjectBase* YYAllocLocalStackNew(int _numVars)
{
    YYObjectBase* pObj = YYObjectBase::Alloc((uint32)_numVars, VALUE_UNSET, false);
    pObj->m_class       = "Locals";
    pObj->m_pPrevObject = NULL;
    return pObj;
}

void VMError(VMExec* pVMExec, const char* pFormat, ...)
{
    char errstr[1024];
    va_list args;
    va_start(args, pFormat);
    Code_Error_Occured = true;
    if (g_fSuppressErrors)
    {
        pVMExec->offs     = pVMExec->bufferSize;
        pVMExec->retCount = 0;
    }
    else
    {
        vsprintf(errstr, pFormat, args);
        if (!g_fSuppressErrors)
        {
            Error_Show_Action(errstr, true);
            if (!g_bLaunchedFromPlayer)
            {
                exit(-1);
            }
            YYGML_game_end();
        }
    }
    va_end(args);
}

void YYError(const char* pFormat, ...)
{
    char errstr[1024];
    va_list args;
    va_start(args, pFormat);
    if (g_fSuppressErrors)
    {
        Code_Error_Occured = true;
    }
    else
    {
        vsprintf(errstr, pFormat, args);
        if (!g_fSuppressErrors)
        {
            Error_Show_Action(errstr, true);
            if (!g_bLaunchedFromPlayer)
            {
                exit(1);
            }
            YYGML_game_end();
        }
    }
    va_end(args);
}

void YYprintf(const char* pFormat, ...)
{
    char buff[1024];
    va_list args;
    va_start(args, pFormat);
    vsprintf(buff, pFormat, args);
    va_end(args);
    dbg_csol.Output(buff);
}

char* yyitoa(int _n, char* _pDest, int _radix)
{
    return _itoa(_n, _pDest, _radix);
}

// ============================================================================
// Additional Peer Externs for Garbage Collector
// ============================================================================

#include "Files/Graphics/Graphics_Support.h"

extern YYObjectBase* g_YYJSStandardBuiltInObjectPrototype;
extern YYObjectBase* JS_Standard_Builtin_Function_Prototype;
extern YYObjectBase* g_pScopeHead;
extern int           length_slot;

// ============================================================================
// Garbage Collector (VM_Exec.cpp:732-1990)
// ============================================================================

void MarkObjectAsCurrent(void* _pObj)
{
    if (_pObj != NULL)
    {
        ((YYObjectBase*)_pObj)->m_visitedGC = YYObjectBase::ms_currentCounter;
    }
}

void IncrementalMarkAndSweep()
{
    if (!g_fJSGarbageCollection)
    {
        return;
    }

    static uint32* pMap    = NULL;
    static int     mapsize = 0;

    int iterations = 10;
    do
    {
        int numObjects = g_slotObjects.m_nCapacity;
        int neededWords = (numObjects + 31) / 32;
        if (mapsize < neededWords)
        {
            mapsize = neededWords;
            pMap = (uint32*)MemoryManager::ReAlloc(pMap, (size_t)mapsize * sizeof(uint32), __FILE__, __LINE__, false);
        }

        if (g_GCmarking)
        {
            if (g_GCsweepStart == 0)
            {
                ++YYObjectBase::ms_currentCounter;
                memset(pMap, 0, (size_t)mapsize * sizeof(uint32));
                g_pGlobal->MarkThisOnly4GC(pMap, numObjects);

                if (Run_Room != NULL)
                {
                    for (CInstance* pInst = Run_Room->m_Active.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
                    {
                        pInst->MarkThisOnly4GC(pMap, numObjects);
                    }
                    for (CInstance* pInst = Run_Room->m_Deactive.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
                    {
                        pInst->MarkThisOnly4GC(pMap, numObjects);
                    }
                    if (CLayerManager::m_pScriptInstance != NULL)
                    {
                        CLayerManager::m_pScriptInstance->MarkThisOnly4GC(pMap, numObjects);
                    }
                    if (g_CM.m_pScriptInstance != NULL)
                    {
                        g_CM.m_pScriptInstance->MarkThisOnly4GC(pMap, numObjects);
                    }

                    DS_AutoMutex lock;
                    for (int i = 0; i < mapnumb; ++i)
                    {
                        if (themaps.arr[i] != NULL)
                        {
                            themaps.arr[i]->MarkOnlyChildren4GC(pMap, numObjects);
                        }
                    }
                    for (int i = 0; i < listnumb; ++i)
                    {
                        if (thelists.arr[i] != NULL)
                        {
                            thelists.arr[i]->MarkOnlyChildren4GC(pMap, numObjects);
                        }
                    }

                    int stackCount = 0;
                    CDS_Stack** ppStacks = GetTheStacks(stackCount);
                    for (int i = 0; i < stackCount; ++i)
                    {
                        if (ppStacks[i] != NULL)
                        {
                            ppStacks[i]->MarkOnlyChildren4GC(pMap, numObjects);
                        }
                    }

                    int queueCount = 0;
                    CDS_Queue** ppQueues = GetTheQueues(queueCount);
                    for (int i = 0; i < queueCount; ++i)
                    {
                        if (ppQueues[i] != NULL)
                        {
                            ppQueues[i]->MarkOnlyChildren4GC(pMap, numObjects);
                        }
                    }

                    int gridCount = 0;
                    CDS_Grid** ppGrids = GetTheGrids(gridCount);
                    for (int i = 0; i < gridCount; ++i)
                    {
                        if (ppGrids[i] != NULL)
                        {
                            ppGrids[i]->MarkOnlyChildren4GC(pMap, numObjects);
                        }
                    }

                    int prioCount = 0;
                    CDS_Priority** ppPrios = GetThePriorityQueues(prioCount);
                    for (int i = 0; i < prioCount; ++i)
                    {
                        if (ppPrios[i] != NULL)
                        {
                            ppPrios[i]->MarkOnlyChildren4GC(pMap, numObjects);
                        }
                    }
                }
            }

            int sweepEnd = g_GCsweepStart + numObjects;
            if (sweepEnd > numObjects)
            {
                sweepEnd = numObjects;
            }
            for (int i = g_GCsweepStart; i < sweepEnd; ++i)
            {
                if (g_slotObjects.m_ppEntries[i] != NULL)
                {
                    g_slotObjects.m_ppEntries[i]->MarkOnlyChildren4GC(pMap, numObjects);
                }
            }
            g_GCsweepStart = sweepEnd;
            if (sweepEnd == numObjects)
            {
                g_GCmarking    = false;
                g_GCWatermark  = numObjects;
                g_GCsweepStart = 0;
            }
            else if (g_GCmarking)
            {
                continue;
            }
        }

        g_GCRangeNum = g_GCWatermark;
        int rangeEnd = g_GCRangeStart + g_GCWatermark;
        if (rangeEnd > g_GCWatermark)
        {
            rangeEnd = g_GCWatermark;
        }

        int wordStart = g_GCRangeStart / 32;
        int wordEnd   = (rangeEnd + 31) / 32;
        int remBits   = numObjects % 32;
        if (remBits != 0)
        {
            pMap[mapsize - 1] |= (~0U << remBits);
        }

        YYObjectBase** ppEntries = g_slotObjects.m_ppEntries;
        int bitStart = g_GCRangeStart % 32;
        for (int w = wordStart; w < wordEnd; ++w)
        {
            uint32 bits = pMap[w];
            if (bits != 0xFFFFFFFFU)
            {
                int baseSlot = w * 32;
                for (int b = bitStart; b < 32; ++b)
                {
                    if ((bits & (1U << b)) == 0)
                    {
                        YYObjectBase* pObj = ppEntries[baseSlot + b];
                        if ((pObj != NULL) && (pObj->m_visitedGC != YYObjectBase::ms_currentCounter))
                        {
                            YYObjectBase::Free(pObj);
                        }
                    }
                }
            }
            bitStart = 0;
        }

        if (rangeEnd == g_GCWatermark)
        {
            g_GCRangeStart = 0;
            g_GCmarking    = true;
            if (iterations == 0)
            {
                g_DBGmap = (uint32*)MemoryManager::ReAlloc(
                    g_DBGmap, (size_t)mapsize * sizeof(uint32), __FILE__, __LINE__, false);
                g_DBGMapsize = mapsize;
                memcpy(g_DBGmap, pMap, (size_t)mapsize * sizeof(uint32));
                MarkAndSweep(NULL);
                return;
            }
        }
        else
        {
            g_GCRangeStart = rangeEnd;
        }
    }
    while (iterations-- > 0);
}

void AddToSlotTraversalMap(int _slot)
{
    int idx = g_currslottraversalmap;
    if (g_slottraversalnum[idx] >= g_slottraversalcapacity[idx])
    {
        g_slottraversalcapacity[idx] = (g_slottraversalcapacity[idx] != 0) ? (g_slottraversalcapacity[idx] * 2) : 1;
        g_slottraversalmap[idx] = (int*)MemoryManager::ReAlloc(
            g_slottraversalmap[idx], (size_t)g_slottraversalcapacity[idx] * sizeof(int), __FILE__, __LINE__, false);
    }
    g_slottraversalmap[idx][g_slottraversalnum[idx]++] = _slot;
}

void ResetSlotTraversalMap()
{
    g_slottraversalnum[g_currslottraversalmap] = 0;
}

void SetCurrSlotTraversalMap(int _curr)
{
    g_currslottraversalmap = _curr;
}

int GetFirstSlotTraversalDivergence(int _first, int _second)
{
    int n1   = g_slottraversalnum[_first];
    int n2   = g_slottraversalnum[_second];
    int nMin = (n1 <= n2) ? n1 : n2;

    for (int i = 0; i < nMin; ++i)
    {
        if (g_slottraversalmap[_first][i] != g_slottraversalmap[_second][i])
        {
            return i;
        }
    }
    return (n1 == n2) ? -1 : nMin;
}

void RemoveGCRoot(YYObjectBase* _pObj)
{
    for (int g = 0; g <= _pObj->m_GCgen; ++g)
    {
        g_GCGens[g].RemoveRoot(_pObj);
    }
}

void MarkAndSweepGen(int _gen, int _frame, bool injectdynamicroots)
{
    if (!g_fJSGarbageCollection || (_gen < 0) || (_gen >= GC_GENS))
    {
        return;
    }

    ++YYObjectBase::ms_currentCounter;
    CGCGeneration* pGen = &g_GCGens[_gen];
    int64 startTime = Timing_Time();

    int numObjects  = g_slotObjects.m_nCapacity;
    int totalCount  = g_slotObjects.m_nCount;
    int neededWords = (numObjects + 31) / 32;
    if (g_GCMapSize != (uint32)neededWords)
    {
        g_pGCMap = (uint32*)MemoryManager::ReAlloc(
            g_pGCMap, (size_t)neededWords * sizeof(uint32), __FILE__, __LINE__, false);
        g_GCMapSize = (uint32)neededWords;
    }
    memset(g_pGCMap, 0, (size_t)neededWords * sizeof(uint32));

    pGen->ResetDynamicRoots();

    if ((Run_Room != NULL) && injectdynamicroots)
    {
        for (CInstance* pInst = Run_Room->m_Active.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
        {
            pGen->AddDynamicRoot(pInst, true);
        }
        for (CInstance* pInst = Run_Room->m_Deactive.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
        {
            pGen->AddDynamicRoot(pInst, true);
        }
        if (CLayerManager::m_pScriptInstance != NULL)
        {
            pGen->AddDynamicRoot(CLayerManager::m_pScriptInstance, true);
        }
        if (g_CM.m_pScriptInstance != NULL)
        {
            pGen->AddDynamicRoot(g_CM.m_pScriptInstance, true);
        }

        DS_AutoMutex lock;
        for (int i = 0; i < mapnumb; ++i)
        {
            if (themaps.arr[i] != NULL)
            {
                themaps.arr[i]->Add4GC(pGen);
            }
        }
        for (int i = 0; i < listnumb; ++i)
        {
            if (thelists.arr[i] != NULL)
            {
                thelists.arr[i]->Add4GC(pGen);
            }
        }

        int stackCount = 0;
        CDS_Stack** ppStacks = GetTheStacks(stackCount);
        for (int i = 0; i < stackCount; ++i)
        {
            if (ppStacks[i] != NULL)
            {
                ppStacks[i]->Add4GC(pGen);
            }
        }

        int queueCount = 0;
        CDS_Queue** ppQueues = GetTheQueues(queueCount);
        for (int i = 0; i < queueCount; ++i)
        {
            if (ppQueues[i] != NULL)
            {
                ppQueues[i]->Add4GC(pGen);
            }
        }

        int gridCount = 0;
        CDS_Grid** ppGrids = GetTheGrids(gridCount);
        for (int i = 0; i < gridCount; ++i)
        {
            if (ppGrids[i] != NULL)
            {
                ppGrids[i]->Add4GC(pGen);
            }
        }

        int prioCount = 0;
        CDS_Priority** ppPrios = GetThePriorityQueues(prioCount);
        for (int i = 0; i < prioCount; ++i)
        {
            if (ppPrios[i] != NULL)
            {
                ppPrios[i]->Add4GC(pGen);
            }
        }
    }

    g_objectstouched = 0;
    g_MaxGen         = _gen;

    uint32 oldestAge = 0;
    CHashMap<YYObjectBase*, YYObjectBase*, 4>::CHashMapElementIterator rootIt = pGen->m_staticRoots->get_iterator();
    YYObjectBase** ppRootObj = NULL;
    while ((ppRootObj = pGen->m_staticRoots->iteratorGetNext(rootIt)) != NULL)
    {
        g_FirstTime = true;
        YYObjectBase* pObj = *ppRootObj;
        if (pObj->m_GCgen == _gen)
        {
            uint32 age = YYObjectBase::ms_currentCounter - (uint32)pObj->m_GCcreationframe;
            if (age > oldestAge)
            {
                oldestAge = age;
            }
        }
        pObj->Mark4GC(g_pGCMap, numObjects);
    }

    for (int i = 0; i < pGen->m_numDynamicRoots; ++i)
    {
        YYObjectBase* pObj = pGen->m_dynamicRoots[i];
        if (pObj != NULL)
        {
            g_FirstTime = true;
            pObj->Mark4GC(g_pGCMap, numObjects);
        }
    }

    g_MaxGen = GC_GENS;
    YYObjectBase** ppEntries = g_slotObjects.m_ppEntries;

    int minEntry = g_GCGens[_gen].minentry;
    int maxEntry = g_GCGens[_gen].maxentry;
    for (int g = 0; g < _gen; ++g)
    {
        if (minEntry > g_GCGens[g].minentry)
        {
            minEntry = g_GCGens[g].minentry;
        }
        if (maxEntry < g_GCGens[g].maxentry)
        {
            maxEntry = g_GCGens[g].maxentry;
        }
    }

    int wordStart = minEntry / 32;
    int wordEnd   = ((maxEntry + 32) / 32) - 1;
    int seenCount = 0;
    int curWord   = wordStart;
    int bitIdx    = 0;

    g_GCGens[_gen].m_lastObjectsCollected = 0;

    while (curWord < wordEnd)
    {
        uint32 bits = g_pGCMap[curWord];
        if (bits == 0xFFFFFFFFU)
        {
            seenCount += 32;
        }
        else
        {
            int baseSlot = curWord * 32;
            for (int b = 0; b < 32; ++b)
            {
                if ((bits & (1U << b)) != 0)
                {
                    ++seenCount;
                }
                else
                {
                    YYObjectBase* pObj = ppEntries[baseSlot + b];
                    if (pObj != NULL)
                    {
                        if (pObj->m_GCgen <= _gen)
                        {
                            if (pObj->m_slot != baseSlot + b)
                            {
                                dbg_csol.Output("Entry in wrong slot - entry = %d, actual = %d\n", pObj->m_slot, baseSlot + b);
                            }
                            for (int g = 0; g <= _gen; ++g)
                            {
                                g_GCGens[g].RemoveRoot(pObj);
                            }
                            YYObjectBase::Free(pObj);
                            ++g_GCGens[_gen].m_lastObjectsCollected;
                        }
                        ++seenCount;
                    }
                }
            }
            bitIdx = 32;
            if (seenCount >= totalCount)
            {
                break;
            }
        }
        ++curWord;
        bitIdx = 0;
    }

    int tailSlot = curWord * 32;
    if ((tailSlot < maxEntry + 1) && (seenCount < totalCount))
    {
        uint32 bits = g_pGCMap[curWord];
        while (tailSlot < maxEntry + 1)
        {
            if ((bits & (1U << (bitIdx & 31))) == 0)
            {
                YYObjectBase* pObj = ppEntries[tailSlot];
                if ((pObj != NULL) && (pObj->m_GCgen <= _gen))
                {
                    for (int g = 0; g <= _gen; ++g)
                    {
                        g_GCGens[g].RemoveRoot(pObj);
                    }
                    YYObjectBase::Free(pObj);
                    ++g_GCGens[_gen].m_lastObjectsCollected;
                }
            }
            ++tailSlot;
            ++bitIdx;
        }
    }

    // Promote static roots from younger generations
    for (int g = _gen - 2; g >= 0; --g)
    {
        CGCGeneration* pYoung = &g_GCGens[g];
        CHashMap<YYObjectBase*, YYObjectBase*, 4>::CHashMapElementIterator youngIt = pYoung->m_staticRoots->get_iterator();
        YYObjectBase** ppYoungObj = NULL;
        while ((ppYoungObj = pYoung->m_staticRoots->iteratorGetNext(youngIt)) != NULL)
        {
            YYObjectBase* pObj = *ppYoungObj;
            if (pObj != NULL)
            {
                g_GCGens[g + 1].AddRoot(pObj);
            }
        }
        pYoung->m_staticRoots->Clear();
    }

    // Compact object slots & age generations when collecting gen >= 2
    if (_gen >= 2)
    {
        for (int g = 0; g < GC_GENS; ++g)
        {
            g_GCGens[g].minentry = 0x7FFFFFFF;
            g_GCGens[g].maxentry = -1;
        }

        int freeScan = 0;
        for (int j = 0; j < numObjects; ++j)
        {
            YYObjectBase* pObj = ppEntries[j];
            if (pObj != NULL)
            {
                if (pObj->m_GCgen < _gen - 1)
                {
                    ++pObj->m_GCgen;
                }

                int destSlot = j;
                while (freeScan < j)
                {
                    if (ppEntries[freeScan] == NULL)
                    {
                        ppEntries[freeScan] = pObj;
                        ppEntries[j]        = NULL;
                        pObj->m_slot        = freeScan;
                        destSlot            = freeScan;
                        ++freeScan;
                        break;
                    }
                    ++freeScan;
                }
                g_GCGens[ppEntries[destSlot]->m_GCgen].UpdateRange(destSlot);
            }
        }
    }

    int lastFrame = g_GCGens[_gen].m_lastCollectionFrame;
    if (lastFrame == -1)
    {
        g_GCGens[_gen].m_firstFrameObjectsTouched = g_objectstouched;
        g_GCGens[_gen].m_olderGenCollected        = _gen;
    }
    else if (lastFrame + 1 < _frame)
    {
        g_GCGens[_gen].m_olderGenCollected = _gen;
        for (int g = _gen + 1; g < GC_GENS; ++g)
        {
            if (g_GCGens[g].m_lastCollectionFrame > lastFrame)
            {
                g_GCGens[_gen].m_firstFrameObjectsTouched = g_objectstouched;
                if (g_objectstouched <= 0)
                {
                    g_GCGens[_gen].m_collectionEfficiency = g_GCinitialcollectionefficiency;
                }
                else
                {
                    g_GCGens[_gen].m_collectionEfficiency =
                        (float)g_GCGens[_gen].m_lastObjectsCollected / (float)g_objectstouched;
                }
                g_GCGens[_gen].m_prevOldestCreationAge = g_GCGens[_gen].m_oldestCreationAge;
                g_GCGens[_gen].m_olderGenCollected     = g;
            }
        }
    }

    g_GCGens[_gen].m_oldestCreationAge   = (int)oldestAge;
    g_GCGens[_gen].m_lastCollectionFrame = _frame;
    g_GCGens[_gen].m_lastObjectsTouched  = g_objectstouched;
    g_GCGens[_gen].m_executionTime       = Timing_Time() - startTime;
}

void ResetGC()
{
    if (g_fJSGarbageCollection)
    {
        g_GenToCollect = 0;
        g_GCframe      = 0;
        for (int g = 0; g < GC_GENS; ++g)
        {
            g_GCGens[g].Reset();
        }
    }
}

void FreeAllObjects()
{
    if (g_fJSGarbageCollection)
    {
        g_ShouldDispose = false;
        while (g_slotObjects.m_nCount > 0)
        {
            int cap = g_slotObjects.m_nCapacity;
            for (int i = 0; i < cap; ++i)
            {
                if (g_slotObjects.m_ppEntries[i] != NULL)
                {
                    YYObjectBase::Free(g_slotObjects.m_ppEntries[i]);
                }
            }
        }
        g_pGlobal                              = NULL;
        g_YYJSStandardBuiltInObjectPrototype   = NULL;
        JS_Standard_Builtin_Function_Prototype = NULL;
        g_pScopeHead                           = NULL;
        length_slot                            = -1;
        g_ShouldDispose                        = true;
    }
}

void DoGenerationalGC()
{
    if (!g_fJSGarbageCollection)
    {
        return;
    }

    MarkAndSweepGen(g_GenToCollect, g_GCframe, true);
    int curGen = g_GenToCollect;
    CGCGeneration& gen = g_GCGens[curGen];

    if ((gen.m_firstFrameObjectsTouched == 0) || (gen.m_lastObjectsTouched <= g_GCobjectthresh))
    {
        g_GenToCollect = 0;
        ++g_GCframe;
        return;
    }

    float touched = (float)gen.m_lastObjectsTouched;
    float growth  = touched / (float)gen.m_firstFrameObjectsTouched;
    int   step    = (growth > g_GCgrowththresh) ? 1 : 0;

    if ((gen.m_lastObjectsTouched > 0) && (growth <= g_GCgrowththresh))
    {
        float eff = gen.m_collectionEfficiency;
        if (eff > 0.0f)
        {
            float curEff = (float)gen.m_lastObjectsCollected / touched;
            if ((curEff < g_GCefficiencythresh) && ((curEff / eff) < g_GCefficiencythreshscale))
            {
                step = 1;
            }
            gen.m_collectionEfficiency = eff * g_GCefficiencyupscale;
        }
    }

    if ((step <= 0) && (curGen == 1))
    {
        if (g_GCGens[0].m_executionTime > 0)
        {
            float ratio = (float)((double)g_GCGens[1].m_executionTime / (double)g_GCGens[0].m_executionTime);
            if (ratio > g_GCtimescalethresh)
            {
                step = 1;
            }
        }
    }

    if (curGen <= 1)
    {
        if (gen.m_oldestCreationAge > g_GCrootagethresh)
        {
            int diff = gen.m_olderGenCollected - curGen;
            step = 1;
            if ((diff > 0) && (gen.m_oldestCreationAge >= gen.m_prevOldestCreationAge))
            {
                step = (diff > 1) ? 2 : (diff + 1);
            }
        }
    }

    if (step > 0)
    {
        g_GenToCollect = curGen + step;
        if (g_GenToCollect >= GC_GENS)
        {
            g_GenToCollect = 0;
            g_GCGens[3].m_firstFrameObjectsTouched = g_GCGens[3].m_lastObjectsTouched;
        }
    }
    else
    {
        g_GenToCollect = 0;
    }

    ++g_GCframe;
}

bool MarkAndSweep(YYObjectBase* ptr_to_check)
{
    if (!g_fJSGarbageCollection)
    {
        return false;
    }

    ++YYObjectBase::ms_currentCounter;
    int     numObjects = g_slotObjects.m_nCapacity;
    int     numWords   = (numObjects + 31) / 32;
    uint32* pMap       = (uint32*)MemoryManager::Alloc((size_t)numWords * sizeof(uint32), __FILE__, __LINE__, true);

    g_pGlobal->Mark4GC(pMap, numObjects);
    if (Run_Room != NULL)
    {
        for (CInstance* pInst = Run_Room->m_Active.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
        {
            pInst->Mark4GC(pMap, numObjects);
        }
        for (CInstance* pInst = Run_Room->m_Deactive.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
        {
            pInst->Mark4GC(pMap, numObjects);
        }
        if (CLayerManager::m_pScriptInstance != NULL)
        {
            CLayerManager::m_pScriptInstance->Mark4GC(pMap, numObjects);
        }
        if (g_CM.m_pScriptInstance != NULL)
        {
            g_CM.m_pScriptInstance->Mark4GC(pMap, numObjects);
        }

        DS_AutoMutex lock;
        for (int i = 0; i < mapnumb; ++i)
        {
            if (themaps.arr[i] != NULL)
            {
                themaps.arr[i]->Mark4GC(pMap, numObjects);
            }
        }
        for (int i = 0; i < listnumb; ++i)
        {
            if (thelists.arr[i] != NULL)
            {
                thelists.arr[i]->Mark4GC(pMap, numObjects);
            }
        }

        int stackCount = 0;
        CDS_Stack** ppStacks = GetTheStacks(stackCount);
        for (int i = 0; i < stackCount; ++i)
        {
            if (ppStacks[i] != NULL)
            {
                ppStacks[i]->Mark4GC(pMap, numObjects);
            }
        }

        int queueCount = 0;
        CDS_Queue** ppQueues = GetTheQueues(queueCount);
        for (int i = 0; i < queueCount; ++i)
        {
            if (ppQueues[i] != NULL)
            {
                ppQueues[i]->Mark4GC(pMap, numObjects);
            }
        }

        int gridCount = 0;
        CDS_Grid** ppGrids = GetTheGrids(gridCount);
        for (int i = 0; i < gridCount; ++i)
        {
            if (ppGrids[i] != NULL)
            {
                ppGrids[i]->Mark4GC(pMap, numObjects);
            }
        }

        int prioCount = 0;
        CDS_Priority** ppPrios = GetThePriorityQueues(prioCount);
        for (int i = 0; i < prioCount; ++i)
        {
            if (ppPrios[i] != NULL)
            {
                ppPrios[i]->Mark4GC(pMap, numObjects);
            }
        }
    }

    bool bWouldFree = false;
    if (ptr_to_check != NULL)
    {
        int slot = ptr_to_check->m_slot;
        bWouldFree = ((pMap[slot / 32] & (1U << (slot & 31))) == 0);
    }
    else
    {
        if (g_GCRangeStart == 0)
        {
            g_GCWatermark = numObjects;
            g_GCRangeNum  = numObjects;
        }

        int rangeEnd = g_GCRangeStart + g_GCRangeNum;
        if (rangeEnd > g_GCWatermark)
        {
            rangeEnd = g_GCWatermark;
        }

        int wordStart = g_GCRangeStart / 32;
        int wordEnd   = (rangeEnd + 31) / 32;
        int remBits   = numObjects % 32;
        if (remBits != 0)
        {
            pMap[numWords - 1] |= (~0U << remBits);
        }

        YYObjectBase** ppEntries = g_slotObjects.m_ppEntries;
        int bitStart = g_GCRangeStart % 32;
        for (int w = wordStart; w < wordEnd; ++w)
        {
            uint32 bits = pMap[w];
            if (bits != 0xFFFFFFFFU)
            {
                int baseSlot = w * 32;
                for (int b = bitStart; b < 32; ++b)
                {
                    if ((bits & (1U << b)) == 0)
                    {
                        YYObjectBase* pObj = ppEntries[baseSlot + b];
                        if (pObj != NULL)
                        {
                            YYObjectBase::Free(pObj);
                        }
                    }
                }
            }
            bitStart = 0;
        }

        g_GCRangeStart = (rangeEnd == g_GCWatermark) ? 0 : rangeEnd;
        bWouldFree     = false;
    }

    MemoryManager::Free(pMap);
    return bWouldFree;
}

// ============================================================================
// Internal Stack & String Helpers for VM Opcode Handlers
// ============================================================================

static inline void PopOperandToRValue(uint8*& pSP, int vmType, RValue& out)
{
    switch (vmType)
    {
    case eVMT_Double:
        out.kind = VALUE_REAL;
        out.val  = *(double*)pSP;
        pSP += 8;
        break;
    case eVMT_Float:
        out.kind = VALUE_REAL;
        out.val  = (double)(*(float*)pSP);
        pSP += 4;
        break;
    case eVMT_Int:
        out.kind = VALUE_REAL;
        out.val  = (double)(*(int32*)pSP);
        pSP += 4;
        break;
    case eVMT_Long:
        out.kind = VALUE_REAL;
        out.val  = (double)(*(int64*)pSP);
        pSP += 8;
        break;
    case eVMT_Bool:
        out.kind = VALUE_BOOL;
        out.val  = (double)(*(int32*)pSP);
        pSP += 4;
        break;
    case eVMT_Variable:
        out.v64   = *(int64*)pSP;
        out.flags = *(uint32*)(pSP + 8);
        out.kind  = *(uint32*)(pSP + 12);
        pSP += 16;
        break;
    case eVMT_String:
        out.kind       = VALUE_STRING;
        out.pRefString = *(RefString**)pSP;
        pSP += sizeof(RefString*);
        break;
    case eVMT_Undefined:
        out.kind = VALUE_UNDEFINED;
        out.v64  = 0;
        break;
    default:
        break;
    }
}

static inline RefString* AllocRefStringCopy(const char* pStr)
{
    return new RefString(pStr);
}

static inline uint8* AllocBinaryResultSlot(uint8 origTypes, uint8*& pSP, uint8*& pRVOut, bool allowStr, bool allowBool, bool isShift)
{
    pRVOut = NULL;
    switch (origTypes)
    {
    case 0x00: case 0x02: case 0x03:
    case 0x20: case 0x23:
    case 0x30: case 0x32: case 0x33:
        pSP -= 8;
        return pSP;

    case 0x22:
        pSP -= 4;
        return pSP;

    case 0x05: case 0x25: case 0x35:
    case 0x50: case 0x52: case 0x55:
        pSP -= 16;
        pRVOut = pSP;
        return pSP;

    case 0x53:
        if (!isShift)
        {
            pSP -= 16;
            pRVOut = pSP;
            return pSP;
        }
        return NULL;

    case 0x44:
        if (allowBool || isShift)
        {
            pSP -= 4;
            return pSP;
        }
        return NULL;

    case 0x45: case 0x54:
        if (allowBool)
        {
            pSP -= 16;
            pRVOut = pSP;
            return pSP;
        }
        return NULL;

    case 0x56: case 0x65:
        if (allowStr)
        {
            pSP -= 16;
            pRVOut = pSP;
            return pSP;
        }
        return NULL;

    case 0x66:
        if (allowStr)
        {
            pSP -= sizeof(RefString*);
            return pSP;
        }
        return NULL;

    default:
        return NULL;
    }
}

// ============================================================================
// Arithmetic, Conversion & Bitwise Opcode Handlers (VM_Exec.cpp:2135-5506)
// ============================================================================

uint8* DoAdd(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    uint8 jsMode = (uint8)((d >> 8) & 0xF);
    if (jsMode == 2)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before '+'");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after '+'");
            return pSP;
        }

        RValue lnum, rnum;
        CLEAR_RValue(lnum);
        CLEAR_RValue(rnum);
        int r1 = F_JS_ToNumber(lnum, lhs);
        if (r1 != EJSRV_OKAY)
        {
            if (r1 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert left-hand-side of add operator to a number # 2");
            }
            return pSP;
        }
        int r2 = F_JS_ToNumber(rnum, rhs);
        if (r2 != EJSRV_OKAY)
        {
            if (r2 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of add operator to a number # 2");
            }
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = lnum.val + rnum.val;

        FREE_RValue(&lhs);
        FREE_RValue(&rhs);
        FREE_RValue(&lnum);
        FREE_RValue(&rnum);
        return pSP;
    }

    if (jsMode == 1)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before '+' operator");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after '+' operator");
            return pSP;
        }

        RValue lprim, rprim;
        CLEAR_RValue(lprim);
        CLEAR_RValue(rprim);

        int rp1 = F_JS_ToPrimitive(lprim, lhs, 0);
        if (rp1 != EJSRV_OKAY)
        {
            if (rp1 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert left-hand-side of add operator to a primitive");
            }
            FREE_RValue(&lhs);
            FREE_RValue(&rhs);
            return pSP;
        }

        int rp2 = F_JS_ToPrimitive(rprim, rhs, 0);
        if (rp2 != EJSRV_OKAY)
        {
            if (rp2 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of add operator to a primitive");
            }
            FREE_RValue(&lhs);
            FREE_RValue(&rhs);
            FREE_RValue(&lprim);
            FREE_RValue(&rprim);
            return pSP;
        }

        if (((lprim.kind & MASK_KIND_RVALUE) == VALUE_STRING) || ((rprim.kind & MASK_KIND_RVALUE) == VALUE_STRING))
        {
            RValue lstr, rstr;
            CLEAR_RValue(lstr);
            CLEAR_RValue(rstr);
            F_JS_ToString(lstr, &lprim);
            F_JS_ToString(rstr, &rprim);

            const char* s1 = (lstr.pRefString != NULL) ? lstr.pRefString->m_thing : NULL;
            const char* s2 = (rstr.pRefString != NULL) ? rstr.pRefString->m_thing : NULL;
            int         n1 = (lstr.pRefString != NULL) ? lstr.pRefString->m_size : 0;
            int         n2 = (rstr.pRefString != NULL) ? rstr.pRefString->m_size : 0;

            RefString* pNew = new RefString(n1 + n2);
            char*      pBuf = (char*)pNew->m_thing;
            if (s1 != NULL) strcpy(pBuf, s1);
            if (s2 != NULL) strcpy(pBuf + n1, s2);
            pBuf[n1 + n2] = '\0';

            pSP -= 16;
            ((RValue*)pSP)->kind       = VALUE_STRING;
            ((RValue*)pSP)->pRefString = pNew;

            FREE_RValue(&lstr);
            FREE_RValue(&rstr);
        }
        else
        {
            RValue lnum, rnum;
            CLEAR_RValue(lnum);
            CLEAR_RValue(rnum);
            int rn1 = F_JS_ToNumber(lnum, lprim);
            if (rn1 != EJSRV_OKAY)
            {
                if (rn1 == EJSRV_TYPE_ERROR)
                {
                    JSThrowTypeError("Could not convert left-hand-side of add operator to a number");
                }
            }
            else
            {
                int rn2 = F_JS_ToNumber(rnum, rprim);
                if (rn2 != EJSRV_OKAY)
                {
                    if (rn2 == EJSRV_TYPE_ERROR)
                    {
                        JSThrowTypeError("Could not convert right-hand-side of add operator to a number");
                    }
                }
                else
                {
                    pSP -= 16;
                    ((RValue*)pSP)->kind = VALUE_REAL;
                    ((RValue*)pSP)->val  = lnum.val + rnum.val;
                    FREE_RValue(&lnum);
                    FREE_RValue(&rnum);
                }
            }
        }

        FREE_RValue(&lhs);
        FREE_RValue(&rhs);
        FREE_RValue(&lprim);
        FREE_RValue(&rprim);
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_String:
        pLhs = pSP + sizeof(RefString*);
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    types = (uint8)((types & 0xF0) | eVMT_String); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoAdd :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoAdd :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoAdd :1: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoAdd :1: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_String:
        pEnd = pLhs + sizeof(RefString*);
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    types = (uint8)((types & 0x0F) | (eVMT_String << 4)); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoAdd :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoAdd :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoAdd :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoAdd :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    default:
        break;
    }

    uint8* pRVOut = NULL;
    uint8* pDst   = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, true, false, false);
    int    resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00: *(double*)pDst = *(double*)pLhs + *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x02: *(double*)pDst = *(double*)pLhs + (double)(*(int32*)pRhs); resKind = VALUE_REAL; break;
    case 0x03: *(double*)pDst = *(double*)pLhs + (double)(*(int64*)pRhs); resKind = VALUE_REAL; break;
    case 0x20: *(double*)pDst = (double)(*(int32*)pLhs) + *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x22: *(int32*)pDst  = *(int32*)pLhs + *(int32*)pRhs; resKind = VALUE_INT32; break;
    case 0x23: *(int64*)pDst  = (int64)(*(int32*)pLhs) + *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x30: *(double*)pDst = (double)(*(int64*)pLhs) + *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x32: *(int64*)pDst  = *(int64*)pLhs + (int64)(*(int32*)pRhs); resKind = VALUE_INT64; break;
    case 0x33: *(int64*)pDst  = *(int64*)pLhs + *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x66:
    {
        RefString* pS1 = *(RefString**)pLhs;
        RefString* pS2 = *(RefString**)pRhs;
        const char* s1 = (pS1 != NULL) ? pS1->m_thing : NULL;
        const char* s2 = (pS2 != NULL) ? pS2->m_thing : NULL;
        int         n1 = (pS1 != NULL) ? pS1->m_size : 0;
        int         n2 = (pS2 != NULL) ? pS2->m_size : 0;

        RefString* pNew = new RefString(n1 + n2);
        char*      pBuf = (char*)pNew->m_thing;
        if (s1 != NULL) strcpy(pBuf, s1);
        if (s2 != NULL) strcpy(pBuf + n1, s2);
        pBuf[n1 + n2] = '\0';

        *(RefString**)pDst = pNew;
        if (pS2 != NULL) pS2->dec();
        if (pS1 != NULL) pS1->dec();
        resKind = VALUE_STRING;
        break;
    }
    default:
        VMError(pVMExec, "DoAdd :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoSub(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if ((d & 0xF00) == 0x100)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before '-'");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after '-'");
            return pSP;
        }

        RValue lnum, rnum;
        CLEAR_RValue(lnum);
        CLEAR_RValue(rnum);
        int r1 = F_JS_ToNumber(lnum, lhs);
        if (r1 != EJSRV_OKAY)
        {
            if (r1 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of subtraction operator to a number");
            }
            FREE_RValue(&lnum);
            return pSP;
        }
        int r2 = F_JS_ToNumber(rnum, rhs);
        if (r2 != EJSRV_OKAY)
        {
            if (r2 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of subtraction operator to a number");
            }
            FREE_RValue(&lnum);
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = lnum.val - rnum.val;
        FREE_RValue(&lnum);
        FREE_RValue(&rnum);
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    VMError(pVMExec, "DoSub :: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoSub :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoSub :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoSub :1: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoSub :1: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoSub :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    VMError(pVMExec, "DoSub :: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoSub :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoSub :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoSub :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoSub :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoSub :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, true, false, false);
    int    resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00: *(double*)pDst = *(double*)pLhs - *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x02: *(double*)pDst = *(double*)pLhs - (double)(*(int32*)pRhs); resKind = VALUE_REAL; break;
    case 0x03: *(double*)pDst = *(double*)pLhs - (double)(*(int64*)pRhs); resKind = VALUE_REAL; break;
    case 0x20: *(double*)pDst = (double)(*(int32*)pLhs) - *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x22: *(int32*)pDst  = *(int32*)pLhs - *(int32*)pRhs; resKind = VALUE_INT32; break;
    case 0x23: *(int64*)pDst  = (int64)(*(int32*)pLhs) - *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x30: *(double*)pDst = (double)(*(int64*)pLhs) - *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x32: *(int64*)pDst  = *(int64*)pLhs - (int64)(*(int32*)pRhs); resKind = VALUE_INT64; break;
    case 0x33: *(int64*)pDst  = *(int64*)pLhs - *(int64*)pRhs; resKind = VALUE_INT64; break;
    default:
        VMError(pVMExec, "DoSub:: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoMul(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if ((d & 0xF00) == 0x100)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if (((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET) || ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET))
        {
            JSThrowReferenceError("could not find lhs variable on multiply");
            return pSP;
        }

        RValue lnum, rnum;
        CLEAR_RValue(lnum);
        CLEAR_RValue(rnum);
        int r1 = F_JS_ToNumber(lnum, lhs);
        if (r1 != EJSRV_OKAY)
        {
            if (r1 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of '*' operator to a number");
            }
            FREE_RValue(&lnum);
            return pSP;
        }
        int r2 = F_JS_ToNumber(rnum, rhs);
        if (r2 != EJSRV_OKAY)
        {
            if (r2 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of '*' operator to a number");
            }
            FREE_RValue(&lnum);
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = lnum.val * rnum.val;
        FREE_RValue(&lnum);
        FREE_RValue(&rnum);
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_String:
        pLhs = pSP + sizeof(RefString*);
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    types = (uint8)((types & 0xF0) | eVMT_String); break;
        case VALUE_ARRAY:     VMError(pVMExec, "illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "Variable is malformed"); break;
        }
        pLhs = pSP + 16;
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_String:
        pEnd = pLhs + sizeof(RefString*);
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    types = (uint8)((types & 0x0F) | (eVMT_String << 4)); break;
        case VALUE_PTR:       VMError(pVMExec, "illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "Variable is malformed"); break;
        }
        pEnd = pLhs + 16;
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, true, false, false);
    int    resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00: *(double*)pDst = *(double*)pLhs * *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x02: *(double*)pDst = *(double*)pLhs * (double)(*(int32*)pRhs); resKind = VALUE_REAL; break;
    case 0x03: *(double*)pDst = *(double*)pLhs * (double)(*(int64*)pRhs); resKind = VALUE_REAL; break;
    case 0x20: *(double*)pDst = (double)(*(int32*)pLhs) * *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x22: *(int32*)pDst  = *(int32*)pLhs * *(int32*)pRhs; resKind = VALUE_INT32; break;
    case 0x23: *(int64*)pDst  = (int64)(*(int32*)pLhs) * *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x30: *(double*)pDst = (double)(*(int64*)pLhs) * *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x32: *(int64*)pDst  = *(int64*)pLhs * (int64)(*(int32*)pRhs); resKind = VALUE_INT64; break;
    case 0x33: *(int64*)pDst  = *(int64*)pLhs * *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x06:
    case 0x26:
    {
        RefString*  pRef = *(RefString**)pRhs;
        const char* pStr = (pRef != NULL) ? pRef->m_thing : NULL;
        int         rep  = 0;
        if ((types >> 4) == eVMT_Int)
        {
            rep = *(int32*)pLhs;
        }
        else if ((types >> 4) == eVMT_Double)
        {
            rep = (int)(*(double*)pLhs);
        }
        size_t len  = strlen(pStr);
        char*  pTmp = (char*)MemoryManager::Alloc((size_t)rep * len + 1, __FILE__, __LINE__, true);
        pTmp[0] = '\0';
        for (int i = rep; i > 0; --i)
        {
            strcat(pTmp, pStr);
        }
        *(RefString**)pDst = AllocRefStringCopy(pTmp);
        MemoryManager::Free(pTmp);
        if (pRef != NULL) pRef->dec();
        resKind = VALUE_STRING;
        break;
    }
    default:
        VMError(pVMExec, "DoMul :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoDiv(uint32 d, uint8* pSP, const uint8* pParm, VMExec* pVMExec)
{
    (void)pParm;
    if ((d & 0xF00) == 0x100)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if (((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET) || ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET))
        {
            JSThrowReferenceError("could not find lhs variable on div");
            return pSP;
        }

        RValue lnum, rnum;
        CLEAR_RValue(lnum);
        CLEAR_RValue(rnum);
        int r1 = F_JS_ToNumber(lnum, lhs);
        if (r1 != EJSRV_OKAY)
        {
            if (r1 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of '*' operator to a number");
            }
            FREE_RValue(&lnum);
            return pSP;
        }
        int r2 = F_JS_ToNumber(rnum, rhs);
        if (r2 != EJSRV_OKAY)
        {
            if (r2 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of '*' operator to a number");
            }
            FREE_RValue(&lnum);
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = lnum.val / rnum.val;
        FREE_RValue(&lnum);
        FREE_RValue(&rnum);
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    VMError(pVMExec, "DoDiv :1: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoDiv :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoDiv :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoDiv :1: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoDiv :1: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoDiv :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    VMError(pVMExec, "DoDiv :: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoDiv :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoDiv :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoDiv :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoDiv :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoDiv :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, false, false, false);
    int    resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00: *(double*)pDst = *(double*)pLhs / *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x02: *(double*)pDst = *(double*)pLhs / (double)(*(int32*)pRhs); resKind = VALUE_REAL; break;
    case 0x03: *(double*)pDst = *(double*)pLhs / (double)(*(int64*)pRhs); resKind = VALUE_REAL; break;
    case 0x20: *(double*)pDst = (double)(*(int32*)pLhs) / *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x22:
        if (*(int32*)pRhs != 0) *(int32*)pDst = *(int32*)pLhs / *(int32*)pRhs;
        else VMError(pVMExec, "DoDiv :: Divide by zero");
        resKind = VALUE_INT32;
        break;
    case 0x23:
        if (*(int64*)pRhs != 0) *(int64*)pDst = (int64)(*(int32*)pLhs) / *(int64*)pRhs;
        else VMError(pVMExec, "DoDiv :: Divide by zero");
        resKind = VALUE_INT64;
        break;
    case 0x30: *(double*)pDst = (double)(*(int64*)pLhs) / *(double*)pRhs; resKind = VALUE_REAL; break;
    case 0x32:
        if (*(int32*)pRhs != 0) *(int64*)pDst = *(int64*)pLhs / (int64)(*(int32*)pRhs);
        else VMError(pVMExec, "DoDiv :: Divide by zero");
        resKind = VALUE_INT64;
        break;
    case 0x33:
        if (*(int64*)pRhs != 0) *(int64*)pDst = *(int64*)pLhs / *(int64*)pRhs;
        else VMError(pVMExec, "DoDiv :: Divide by zero");
        resKind = VALUE_INT64;
        break;
    default:
        VMError(pVMExec, "DoDiv :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoRem(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    VMError(pVMExec, "DoRem :1: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoRem :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoRem :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoRem :1: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoRem :1: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoRem :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    VMError(pVMExec, "DoRem :: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoRem :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoRem :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoRem :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoRem :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoRem :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, false, false, false);
    int    resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00:
        if ((int)fabs(*(double*)pRhs) != 0) *(double*)pDst = (double)((int64)(*(double*)pLhs) / (int64)(*(double*)pRhs));
        else VMError(pVMExec, "DoRem :: Divide by zero");
        resKind = VALUE_REAL;
        break;
    case 0x02:
        if (*(int32*)pRhs != 0) *(double*)pDst = (double)((int64)(*(double*)pLhs) / (int64)(*(int32*)pRhs));
        else VMError(pVMExec, "DoRem :: Divide by zero");
        resKind = VALUE_REAL;
        break;
    case 0x03:
        if (*(int64*)pRhs != 0)
        {
            *(int64*)pDst = (int64)(*(double*)pLhs) / *(int64*)pRhs;
            resKind = VALUE_INT64;
        }
        else
        {
            VMError(pVMExec, "DoRem :: Divide by zero");
            resKind = VALUE_REAL;
        }
        break;
    case 0x20:
        if ((int)fabs(*(double*)pRhs) != 0) *(double*)pDst = (double)(*(int32*)pLhs / (int)(*(double*)pRhs));
        else VMError(pVMExec, "DoRem :: Divide by zero");
        resKind = VALUE_REAL;
        break;
    case 0x22:
        if (*(int32*)pRhs != 0)
        {
            *(int32*)pDst = *(int32*)pLhs / *(int32*)pRhs;
            resKind = VALUE_INT32;
        }
        else
        {
            VMError(pVMExec, "DoRem :: Divide by zero");
            resKind = VALUE_REAL;
        }
        break;
    case 0x23:
        if (*(int64*)pRhs != 0)
        {
            *(int64*)pDst = (int64)(*(int32*)pLhs) / *(int64*)pRhs;
            resKind = VALUE_INT64;
        }
        else
        {
            VMError(pVMExec, "DoRem :: Divide by zero");
            resKind = VALUE_REAL;
        }
        break;
    case 0x30:
        if ((int)fabs(*(double*)pRhs) != 0) *(double*)pDst = (double)(*(int64*)pLhs / (int64)(*(double*)pRhs));
        else VMError(pVMExec, "DoRem :: Divide by zero");
        resKind = VALUE_REAL;
        break;
    case 0x32:
        if (*(int32*)pRhs != 0)
        {
            *(int32*)pDst = (int32)(*(int64*)pLhs / (int64)(*(int32*)pRhs));
            resKind = VALUE_INT32;
        }
        else
        {
            VMError(pVMExec, "DoRem :: Divide by zero");
            resKind = VALUE_REAL;
        }
        break;
    case 0x33:
        if (*(int64*)pRhs != 0)
        {
            *(int64*)pDst = *(int64*)pLhs / *(int64*)pRhs;
            resKind = VALUE_INT64;
        }
        else
        {
            VMError(pVMExec, "DoRem :: Divide by zero");
            resKind = VALUE_REAL;
        }
        break;
    default:
        VMError(pVMExec, "DoRem :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoMod(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if ((d & 0xF00) == 0x100)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if (((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET) || ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET))
        {
            JSThrowReferenceError("could not find lhs variable on mod");
            return pSP;
        }

        RValue lnum, rnum;
        CLEAR_RValue(lnum);
        CLEAR_RValue(rnum);
        int r1 = F_JS_ToNumber(lnum, lhs);
        if (r1 != EJSRV_OKAY)
        {
            if (r1 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of '%' operator to a number");
            }
            FREE_RValue(&lnum);
            return pSP;
        }
        int r2 = F_JS_ToNumber(rnum, rhs);
        if (r2 != EJSRV_OKAY)
        {
            if (r2 == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("Could not convert right-hand-side of '%' operator to a number");
            }
            FREE_RValue(&lnum);
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = fmod(lnum.val, rnum.val);

        if (isnan(rnum.val) || isnan(lnum.val) || yyisinf(lnum) || (rnum.val == 0.0))
        {
            ((RValue*)pSP)->v64 = 0x7FFFFFFFFFFFFFFFLL;
        }
        else if (yyisinf(rnum) || ((lnum.val == 0.0) && (rnum.val != 0.0)))
        {
            ((RValue*)pSP)->v64 = lnum.v64;
        }

        FREE_RValue(&lnum);
        FREE_RValue(&rnum);
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    VMError(pVMExec, "DoMod :1: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoMod :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoMod :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoMod :1: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoMod :1: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoMod :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    VMError(pVMExec, "DoMod :: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoMod :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoMod :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoMod :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoMod :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoMod :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, false, false, false);
    int    resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00:
        if (fabs(*(double*)pRhs) >= g_GMLMathEpsilon) *(double*)pDst = fmod(*(double*)pLhs, *(double*)pRhs);
        else VMError(pVMExec, "DoMod :: Divide by zero");
        resKind = VALUE_REAL;
        break;
    case 0x02:
        if (*(int32*)pRhs != 0) *(double*)pDst = fmod(*(double*)pLhs, (double)(*(int32*)pRhs));
        else VMError(pVMExec, "DoMod :: Divide by zero");
        resKind = VALUE_REAL;
        break;
    case 0x03:
        if (*(int64*)pRhs != 0) *(double*)pDst = fmod(*(double*)pLhs, (double)(*(int64*)pRhs));
        else VMError(pVMExec, "DoMod :: Divide by zero");
        resKind = VALUE_REAL;
        break;
    case 0x20:
        if (fabs(*(double*)pRhs) >= g_GMLMathEpsilon) *(double*)pDst = fmod((double)(*(int32*)pLhs), *(double*)pRhs);
        else VMError(pVMExec, "DoMod :: Divide by zero");
        resKind = VALUE_REAL;
        break;
    case 0x22:
        *(int32*)pDst = *(int32*)pLhs % *(int32*)pRhs;
        resKind = VALUE_INT32;
        break;
    case 0x23:
        if (*(int64*)pRhs != 0) *(int64*)pDst = (int64)(*(int32*)pLhs) % *(int64*)pRhs;
        else VMError(pVMExec, "DoMod :: Divide by zero");
        resKind = VALUE_INT64;
        break;
    case 0x30:
        if (fabs(*(double*)pRhs) >= g_GMLMathEpsilon) *(double*)pDst = fmod((double)(*(int64*)pLhs), *(double*)pRhs);
        else VMError(pVMExec, "DoMod :: Divide by zero");
        resKind = VALUE_REAL;
        break;
    case 0x32:
        if (*(int32*)pRhs != 0) *(int64*)pDst = *(int64*)pLhs % (int64)(*(int32*)pRhs);
        else VMError(pVMExec, "DoMod :: Divide by zero");
        resKind = VALUE_INT64;
        break;
    case 0x33:
        *(int64*)pDst = *(int64*)pLhs % *(int64*)pRhs;
        resKind = VALUE_INT64;
        break;
    default:
        VMError(pVMExec, "DoMod :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoConvIntToVariable(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)d;
    (void)pParam;
    (void)pVMExec;
    *(double*)(pSP - 12) = (double)(*(int32*)pSP);
    *(uint32*)pSP        = VALUE_REAL;
    return pSP - 12;
}

uint8* DoConv(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if ((d & 0xF00) != 0)
    {
        if ((d & 0x100) != 0)
        {
            RValue val;
            CLEAR_RValue(val);
            PopOperandToRValue(pSP, (d >> 16) & 0xF, val);
            if ((val.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
            {
                JSThrowReferenceError("could not find lhs variable on conv");
                return pSP;
            }
            pSP -= 4;
            *(int32*)pSP = JS_ToBoolean(val) ? 1 : 0;
            return pSP;
        }
        if ((d & 0x200) != 0)
        {
            RValue val;
            CLEAR_RValue(val);
            PopOperandToRValue(pSP, (d >> 16) & 0xF, val);
            if ((val.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
            {
                JSThrowReferenceError("could not find lhs variable on conv");
                return pSP;
            }
            RValue num;
            CLEAR_RValue(num);
            int r = F_JS_ToNumber(num, val);
            if (r != EJSRV_OKAY)
            {
                if (r == EJSRV_TYPE_ERROR)
                {
                    JSThrowTypeError("DoConv - could not convert expr to a number");
                }
                return pSP;
            }
            pSP -= 16;
            ((RValue*)pSP)->kind = VALUE_REAL;
            ((RValue*)pSP)->v64  = num.v64;
            return pSP;
        }
    }

    uint8  types = (uint8)((d >> 16) & 0xFF);
    uint8* pSrc  = pSP;
    uint8* pEnd  = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pSP + 4;
        break;
    case eVMT_String:
        pEnd = pSP + sizeof(RefString*);
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    types = (uint8)((types & 0xF0) | eVMT_String); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoConv :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoConv :1: illegal pointer use"); break;
        case VALUE_UNDEFINED:
        case VALUE_NULL:      types = (uint8)((types & 0xF0) | eVMT_Bool); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        case VALUE_UNSET:
            VMError(pVMExec, "DoConv :1: Could not find variable");
            return pSP;
        default:
            VMError(pVMExec, "DoConv :1: Malformed variable");
            break;
        }
        pEnd = pSP + 16;
        break;
    default:
        break;
    }

    switch ((d >> 20) & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd -= 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd -= 4;
        break;
    case eVMT_String:
        pEnd -= sizeof(RefString*);
        break;
    case eVMT_Variable:
        pEnd -= 16;
        break;
    default:
        break;
    }

    switch (types)
    {
    case 0x00:
    case 0x33:
        *(int64*)pEnd = *(int64*)pSrc;
        break;
    case 0x01:
        *(double*)pEnd = (double)(int)(*(float*)pSrc);
        break;
    case 0x02:
        *(double*)pEnd = (double)(*(int32*)pSrc);
        break;
    case 0x03:
        *(double*)pEnd = (double)(*(int64*)pSrc);
        break;
    case 0x04:
        *(double*)pEnd = (*(int32*)pSrc != 0) ? 1.0 : 0.0;
        break;
    case 0x05:
        *(double*)pEnd = YYGetReal((RValue*)pSrc, 0);
        FREE_RValue((RValue*)pSrc);
        break;
    case 0x06:
    {
        RefString*  pRef = *(RefString**)pSrc;
        const char* pStr = (pRef != NULL) ? pRef->m_thing : NULL;
        *(double*)pEnd = strtod(pStr, NULL);
        if (pRef != NULL) pRef->dec();
        break;
    }

    case 0x10:
        *(float*)pEnd = (float)(*(double*)pSrc);
        break;
    case 0x11:
    case 0x22:
    case 0x23:
        *(int32*)pEnd = *(int32*)pSrc;
        break;
    case 0x66:
        *(RefString**)pEnd = *(RefString**)pSrc;
        break;
    case 0x12:
        *(float*)pEnd = (float)(*(int32*)pSrc);
        break;
    case 0x13:
        *(float*)pEnd = (float)(*(int64*)pSrc);
        break;
    case 0x14:
        *(float*)pEnd = (*(int32*)pSrc != 0) ? 1.0f : 0.0f;
        break;
    case 0x15:
        *(float*)pEnd = YYGetFloat((RValue*)pSrc, 0);
        FREE_RValue((RValue*)pSrc);
        break;
    case 0x16:
    {
        RefString*  pRef = *(RefString**)pSrc;
        const char* pStr = (pRef != NULL) ? pRef->m_thing : NULL;
        *(float*)pEnd = (float)strtod(pStr, NULL);
        if (pRef != NULL) pRef->dec();
        break;
    }

    case 0x20:
        *(int32*)pEnd = (int32)(*(double*)pSrc);
        break;
    case 0x21:
        *(int32*)pEnd = (int32)(*(float*)pSrc);
        break;
    case 0x24:
    case 0x44:
        *(int32*)pEnd = (*(int32*)pSrc != 0) ? 1 : 0;
        break;
    case 0x25:
        *(int32*)pEnd = YYGetInt32((RValue*)pSrc, 0);
        FREE_RValue((RValue*)pSrc);
        break;
    case 0x26:
    {
        RefString*  pRef = *(RefString**)pSrc;
        const char* pStr = (pRef != NULL) ? pRef->m_thing : NULL;
        *(int32*)pEnd = (int32)strtol(pStr, NULL, 10);
        if (pRef != NULL) pRef->dec();
        break;
    }

    case 0x30:
        *(int64*)pEnd = (int64)(*(double*)pSrc);
        break;
    case 0x31:
        *(int64*)pEnd = (int64)(*(float*)pSrc);
        break;
    case 0x32:
        *(int64*)pEnd = (int64)(*(int32*)pSrc);
        break;
    case 0x34:
        *(int64*)pEnd = (*(int32*)pSrc != 0) ? 1LL : 0LL;
        break;
    case 0x35:
        *(int64*)pEnd = YYGetInt64((RValue*)pSrc, 0);
        FREE_RValue((RValue*)pSrc);
        break;
    case 0x36:
    {
        RefString*  pRef = *(RefString**)pSrc;
        const char* pStr = (pRef != NULL) ? pRef->m_thing : NULL;
        *(int64*)pEnd = (int64)strtol(pStr, NULL, 10);
        if (pRef != NULL) pRef->dec();
        break;
    }

    case 0x40:
        *(int32*)pEnd = (*(double*)pSrc > 0.5) ? 1 : 0;
        break;
    case 0x41:
        *(int32*)pEnd = (*(float*)pSrc > 0.5f) ? 1 : 0;
        break;
    case 0x42:
        *(int32*)pEnd = (*(int32*)pSrc > 0) ? 1 : 0;
        break;
    case 0x43:
        *(int32*)pEnd = (*(int64*)pSrc > 0) ? 1 : 0;
        break;
    case 0x45:
        if (((RValue*)pSrc)->kind != VALUE_STRING)
        {
            *(int32*)pEnd = YYGetBool((RValue*)pSrc, 0) ? 1 : 0;
        }
        else
        {
            const char* pStr = (((RValue*)pSrc)->pRefString != NULL) ? ((RValue*)pSrc)->pRefString->m_thing : NULL;
            *(int32*)pEnd = (strcmp(pStr, "true") == 0) ? 1 : 0;
            FREE_RValue((RValue*)pSrc);
        }
        break;
    case 0x46:
    {
        RefString*  pRef = *(RefString**)pSrc;
        const char* pStr = (pRef != NULL) ? pRef->m_thing : NULL;
        *(int32*)pEnd = (strcmp(pStr, "true") == 0) ? 1 : 0;
        if (pRef != NULL) pRef->dec();
        break;
    }

    case 0x50:
        ((RValue*)pEnd)->val  = *(double*)pSrc;
        ((RValue*)pEnd)->kind = VALUE_REAL;
        break;
    case 0x51:
        ((RValue*)pEnd)->val  = (double)(*(float*)pSrc);
        ((RValue*)pEnd)->kind = VALUE_REAL;
        break;
    case 0x52:
        ((RValue*)pEnd)->val  = (double)(*(int32*)pSrc);
        ((RValue*)pEnd)->kind = VALUE_REAL;
        break;
    case 0x53:
        ((RValue*)pEnd)->v64  = *(int64*)pSrc;
        ((RValue*)pEnd)->kind = VALUE_INT64;
        break;
    case 0x54:
        ((RValue*)pEnd)->val  = (*(int32*)pSrc != 0) ? 1.0 : 0.0;
        ((RValue*)pEnd)->kind = VALUE_BOOL;
        break;
    case 0x56:
        ((RValue*)pEnd)->pRefString = *(RefString**)pSrc;
        ((RValue*)pEnd)->kind       = VALUE_STRING;
        break;

    case 0x60:
    {
        char buff[64];
        snprintf(buff, sizeof(buff), "%g", *(double*)pSrc);
        char* pTmp = (char*)MemoryManager::Alloc(strlen(buff) + 1, __FILE__, __LINE__, true);
        strcpy(pTmp, buff);
        *(RefString**)pEnd = AllocRefStringCopy(pTmp);
        break;
    }
    case 0x61:
    {
        char buff[64];
        snprintf(buff, sizeof(buff), "%g", (double)(*(float*)pSrc));
        char* pTmp = (char*)MemoryManager::Alloc(strlen(buff) + 1, __FILE__, __LINE__, true);
        strcpy(pTmp, buff);
        *(RefString**)pEnd = AllocRefStringCopy(pTmp);
        MemoryManager::Free(pTmp);
        break;
    }
    case 0x62:
    {
        char buff[64];
        snprintf(buff, sizeof(buff), "%d", *(int32*)pSrc);
        char* pTmp = (char*)MemoryManager::Alloc(strlen(buff) + 1, __FILE__, __LINE__, true);
        strcpy(pTmp, buff);
        *(RefString**)pEnd = AllocRefStringCopy(pTmp);
        break;
    }
    case 0x63:
    {
        char buff[64];
        snprintf(buff, sizeof(buff), "%lld", *(int64*)pSrc);
        char* pTmp = (char*)MemoryManager::Alloc(strlen(buff) + 1, __FILE__, __LINE__, true);
        strcpy(pTmp, buff);
        *(RefString**)pEnd = AllocRefStringCopy(pTmp);
        MemoryManager::Free(pTmp);
        break;
    }
    case 0x64:
    {
        char buff[64];
        snprintf(buff, sizeof(buff), "%s", (*(int32*)pSrc != 0) ? "true" : "false");
        char* pTmp = (char*)MemoryManager::Alloc(strlen(buff) + 1, __FILE__, __LINE__, true);
        strcpy(pTmp, buff);
        *(RefString**)pEnd = AllocRefStringCopy(pTmp);
        MemoryManager::Free(pTmp);
        break;
    }
    case 0x65:
        if (((RValue*)pSrc)->kind == VALUE_STRING)
        {
            RefString* pRef = ((RValue*)pSrc)->pRefString;
            *(RefString**)pEnd = pRef;
            pRef->inc();
        }
        else
        {
            int   maxLen = 16;
            char* pBase  = (char*)MemoryManager::Alloc((size_t)maxLen, __FILE__, __LINE__, true);
            char* pCurr  = pBase;
            pBase[0]     = '\0';
            STRING_RValue(&pCurr, &pBase, &maxLen, (RValue*)pSrc);
            *(RefString**)pEnd = AllocRefStringCopy(pBase);
            MemoryManager::Free(pBase);
        }
        break;

    default:
        VMError(pVMExec, "DoConv :: Execution Error");
        break;
    }

    return pEnd;
}

uint8* DoAnd(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if ((d & 0xF00) != 0)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before '&'");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after '&'");
            return pSP;
        }

        RValue lnum, rnum;
        CLEAR_RValue(lnum);
        CLEAR_RValue(rnum);
        int r1 = F_JS_ToInt32(lnum, lhs);
        if (r1 != EJSRV_OKAY)
        {
            if (r1 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoAdd - could not convert lhs expr to a number");
            return pSP;
        }
        int r2 = F_JS_ToInt32(rnum, rhs);
        if (r2 != EJSRV_OKAY)
        {
            if (r2 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoAdd - could not convert rhs expr to a number");
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = (double)((int32)lnum.val & (int32)rnum.val);
        FREE_RValue(&lnum);
        FREE_RValue(&rnum);
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    VMError(pVMExec, "DoAnd :1: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoAnd :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoAnd :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoAnd :1: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoAnd :1: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoAnd :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    VMError(pVMExec, "DoAnd :2: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoAnd :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoAnd :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoAnd :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoAnd :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoAnd :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, false, true, false);
    int    resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00: *(double*)pDst = (double)((int64)(*(double*)pLhs) & (int64)(*(double*)pRhs)); resKind = VALUE_REAL; break;
    case 0x02:
    case 0x04: *(double*)pDst = (double)((int64)(*(double*)pLhs) & (int64)(*(int32*)pRhs)); resKind = VALUE_REAL; break;
    case 0x03: *(double*)pDst = (double)((int64)(*(double*)pLhs) & *(int64*)pRhs); resKind = VALUE_REAL; break;
    case 0x20:
    case 0x40: *(double*)pDst = (double)((int64)(*(int32*)pLhs) & (int64)(*(double*)pRhs)); resKind = VALUE_REAL; break;
    case 0x22: *(int32*)pDst  = *(int32*)pLhs & *(int32*)pRhs; resKind = VALUE_INT32; break;
    case 0x23: *(int64*)pDst  = (int64)(*(int32*)pLhs) & *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x30: *(double*)pDst = (double)(*(int64*)pLhs & (int64)(*(double*)pRhs)); resKind = VALUE_REAL; break;
    case 0x32: *(int64*)pDst  = *(int64*)pLhs & (int64)(*(int32*)pRhs); resKind = VALUE_INT64; break;
    case 0x33: *(int64*)pDst  = *(int64*)pLhs & *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x44: *(int32*)pDst  = ((*(int32*)pLhs != 0) && (*(int32*)pRhs != 0)) ? 1 : 0; resKind = VALUE_BOOL; break;
    default:
        VMError(pVMExec, "DoAnd :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoOr(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if ((d & 0xF00) != 0)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before '|'");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after '|'");
            return pSP;
        }

        RValue lnum, rnum;
        CLEAR_RValue(lnum);
        CLEAR_RValue(rnum);
        int r1 = F_JS_ToInt32(lnum, lhs);
        if (r1 != EJSRV_OKAY)
        {
            if (r1 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoOr - could not convert lhs expr to a number");
            return pSP;
        }
        int r2 = F_JS_ToInt32(rnum, rhs);
        if (r2 != EJSRV_OKAY)
        {
            if (r2 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoOr - could not convert rhs expr to a number");
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = (double)((int32)lnum.val | (int32)rnum.val);
        FREE_RValue(&lnum);
        FREE_RValue(&rnum);
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    VMError(pVMExec, "DoOr :1: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoOr :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoOr :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoOr :1: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoOr :1: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoOr :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    VMError(pVMExec, "DoOr :2: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoOr :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoOr :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoOr :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoOr :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoOr :2: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, false, true, false);
    int    resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00: *(double*)pDst = (double)((int64)(*(double*)pLhs) | (int64)(*(double*)pRhs)); resKind = VALUE_REAL; break;
    case 0x02: *(double*)pDst = (double)((int64)(*(double*)pLhs) | (int64)(*(int32*)pRhs)); resKind = VALUE_REAL; break;
    case 0x03: *(double*)pDst = (double)((int64)(*(double*)pLhs) | *(int64*)pRhs); resKind = VALUE_REAL; break;
    case 0x04: *(double*)pDst = (double)((int64)(*(double*)pLhs) | (int64)(*(int32*)pLhs == 1 ? 1 : 0)); resKind = VALUE_REAL; break;
    case 0x20: *(double*)pDst = (double)((int64)(*(int32*)pLhs) | (int64)(*(double*)pRhs)); resKind = VALUE_REAL; break;
    case 0x22: *(int32*)pDst  = *(int32*)pLhs | *(int32*)pRhs; resKind = VALUE_INT32; break;
    case 0x23: *(int64*)pDst  = (int64)(*(int32*)pLhs) | *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x30: *(double*)pDst = (double)(*(int64*)pLhs | (int64)(*(double*)pRhs)); resKind = VALUE_REAL; break;
    case 0x32: *(int64*)pDst  = *(int64*)pLhs | (int64)(*(int32*)pRhs); resKind = VALUE_INT64; break;
    case 0x33: *(int64*)pDst  = *(int64*)pLhs | *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x40: *(double*)pDst = (double)((int64)(*(double*)pRhs) | (int64)(*(int32*)pLhs == 1 ? 1 : 0)); resKind = VALUE_REAL; break;
    case 0x44: *(int32*)pDst  = ((*(int32*)pLhs != 0) || (*(int32*)pRhs != 0)) ? 1 : 0; resKind = VALUE_BOOL; break;
    default:
        VMError(pVMExec, "DoOr :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoXor(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if ((d & 0xF00) != 0)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before '^'");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after '^'");
            return pSP;
        }

        RValue lnum, rnum;
        CLEAR_RValue(lnum);
        CLEAR_RValue(rnum);
        int r1 = F_JS_ToInt32(lnum, lhs);
        if (r1 != EJSRV_OKAY)
        {
            if (r1 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoXor - could not convert lhs expr to a number");
            return pSP;
        }
        int r2 = F_JS_ToInt32(rnum, rhs);
        if (r2 != EJSRV_OKAY)
        {
            if (r2 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoXor - could not convert rhs expr to a number");
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = (double)((int32)lnum.val ^ (int32)rnum.val);
        FREE_RValue(&lnum);
        FREE_RValue(&rnum);
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    VMError(pVMExec, "DoXor :1: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoXor :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoXor :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoXor :1: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoXor :1: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoXor :1: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    VMError(pVMExec, "DoXor :2: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoXor :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoXor :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoXor :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoXor :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoXor :2: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, false, false, false);
    if (origTypes == 0x44)
    {
        pEnd -= 4;
        pDst = pEnd;
    }
    int resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00: *(double*)pDst = (double)((int64)(*(double*)pLhs) ^ (int64)(*(double*)pRhs)); resKind = VALUE_REAL; break;
    case 0x02: *(double*)pDst = (double)((int64)(*(double*)pLhs) ^ (int64)(*(int32*)pRhs)); resKind = VALUE_REAL; break;
    case 0x03: *(double*)pDst = (double)((int64)(*(double*)pLhs) ^ *(int64*)pRhs); resKind = VALUE_REAL; break;
    case 0x20: *(double*)pDst = (double)((int64)(*(int32*)pLhs) ^ (int64)(*(double*)pRhs)); resKind = VALUE_REAL; break;
    case 0x22: *(int32*)pDst  = *(int32*)pLhs ^ *(int32*)pRhs; resKind = VALUE_INT32; break;
    case 0x23: *(int64*)pDst  = (int64)(*(int32*)pLhs) ^ *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x30: *(double*)pDst = (double)(*(int64*)pLhs ^ (int64)(*(double*)pRhs)); resKind = VALUE_REAL; break;
    case 0x32: *(int64*)pDst  = *(int64*)pLhs ^ (int64)(*(int32*)pRhs); resKind = VALUE_INT64; break;
    case 0x33: *(int64*)pDst  = *(int64*)pLhs ^ *(int64*)pRhs; resKind = VALUE_INT64; break;
    case 0x44: *(int32*)pDst  = ((*(int32*)pLhs != 0) ^ (*(int32*)pRhs != 0)) ? 1 : 0; resKind = VALUE_BOOL; break;
    default:
        VMError(pVMExec, "DoXor :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoNeg(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    uint8 jsMode = (uint8)((d >> 8) & 0xF);
    int   t1     = (d >> 16) & 0xF;

    if (jsMode == 2)
    {
        RValue val;
        CLEAR_RValue(val);
        PopOperandToRValue(pSP, t1, val);
        if ((val.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find lhs variable in unary - #2");
            return pSP;
        }
        RValue num;
        CLEAR_RValue(num);
        int r = F_JS_ToNumber(num, val);
        if (r != EJSRV_OKAY)
        {
            if (r == EJSRV_TYPE_ERROR) JSThrowTypeError("Unary - could not convert expr to a number");
            FREE_RValue(&num);
            return pSP;
        }
        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->v64  = num.v64;
        return pSP;
    }

    if (jsMode == 1)
    {
        RValue val;
        CLEAR_RValue(val);
        PopOperandToRValue(pSP, t1, val);
        if ((val.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find lhs variable in unary-");
            return pSP;
        }
        RValue num;
        CLEAR_RValue(num);
        int r = F_JS_ToNumber(num, val);
        if (r != EJSRV_OKAY)
        {
            if (r == EJSRV_TYPE_ERROR) JSThrowTypeError("Unary - could not convert expr to a number");
            FREE_RValue(&num);
            return pSP;
        }
        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        if (isnan(num.val))
        {
            ((RValue*)pSP)->v64 = 0x7FFFFFFFFFFFFFFFLL;
        }
        else
        {
            ((RValue*)pSP)->val = -num.val;
        }
        return pSP;
    }

    switch (t1)
    {
    case eVMT_Double:
        *(double*)pSP = -(*(double*)pSP);
        break;
    case eVMT_Float:
        *(float*)pSP = -(*(float*)pSP);
        break;
    case eVMT_Int:
    case eVMT_Bool:
        *(int32*)pSP = -(*(int32*)pSP);
        break;
    case eVMT_Long:
        *(int64*)pSP = -(*(int64*)pSP);
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      ((RValue*)pSP)->val = -((RValue*)pSP)->val; break;
        case VALUE_STRING:    VMError(pVMExec, "DoNeg :1: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoNeg :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoNeg :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoNeg :1: undefined value"); break;
        case VALUE_INT32:     ((RValue*)pSP)->v32 = -((RValue*)pSP)->v32; break;
        case VALUE_INT64:     ((RValue*)pSP)->v64 = -((RValue*)pSP)->v64; break;
        default:              VMError(pVMExec, "DoNeg :1: Malformed variable"); break;
        }
        break;
    case eVMT_String:
        VMError(pVMExec, "DoNeg :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }
    return pSP;
}

uint8* DoNot(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    uint8 jsMode = (uint8)((d >> 8) & 0xF);
    int   t1     = (d >> 16) & 0xF;

    if (jsMode == 2)
    {
        RValue val;
        CLEAR_RValue(val);
        PopOperandToRValue(pSP, t1, val);
        if ((val.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find lhs variable in binary not");
            return pSP;
        }
        RValue num;
        CLEAR_RValue(num);
        int r = F_JS_ToInt32(num, val);
        if (r != EJSRV_OKAY)
        {
            if (r == EJSRV_TYPE_ERROR) JSThrowTypeError("Unary ~ could not convert expr to a number");
            return pSP;
        }
        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = (double)(~(int32)num.val);
        return pSP;
    }

    if (jsMode == 1)
    {
        RValue val;
        CLEAR_RValue(val);
        PopOperandToRValue(pSP, t1, val);
        if ((val.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find lhs variable in logical not");
            return pSP;
        }
        pSP -= 4;
        *(int32*)pSP = JS_ToBoolean(val) ? 0 : 1;
        return pSP;
    }

    switch (t1)
    {
    case eVMT_Double:
        *(double*)pSP = (double)(~(int64)(*(double*)pSP));
        break;
    case eVMT_Float:
        *(float*)pSP = (float)(~(int32)(*(float*)pSP));
        break;
    case eVMT_Int:
        *(int32*)pSP = ~(*(int32*)pSP);
        break;
    case eVMT_Long:
        *(int64*)pSP = ~(*(int64*)pSP);
        break;
    case eVMT_Bool:
        *(int32*)pSP = (*(int32*)pSP == 0) ? 1 : 0;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:   ((RValue*)pSP)->val = (double)(~(int64)((RValue*)pSP)->val); break;
        case VALUE_STRING: VMError(pVMExec, "DoNot :: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:  VMError(pVMExec, "DoNot :: illegal array use"); break;
        case VALUE_INT32:  ((RValue*)pSP)->v32 = ~((RValue*)pSP)->v32; break;
        case VALUE_INT64:  ((RValue*)pSP)->v64 = ~((RValue*)pSP)->v64; break;
        default:           VMError(pVMExec, "DoNot :: Malformed variable"); break;
        }
        break;
    case eVMT_String:
        VMError(pVMExec, "DoNot :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }
    return pSP;
}

uint8* DoShl(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if ((d & 0xF00) != 0)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before '<<'");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after '<<'");
            return pSP;
        }

        RValue lnum, rnum;
        CLEAR_RValue(lnum);
        CLEAR_RValue(rnum);
        int r1 = F_JS_ToInt32(lnum, lhs);
        if (r1 != EJSRV_OKAY)
        {
            if (r1 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoOr - could not convert lhs expr to a number");
            return pSP;
        }
        int r2 = F_JS_ToInt32(rnum, rhs);
        if (r2 != EJSRV_OKAY)
        {
            if (r2 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoOr - could not convert rhs expr to a number");
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->val  = (double)((int32)lnum.val << ((uint32)(int32)rnum.val & 0x1F));
        FREE_RValue(&lnum);
        FREE_RValue(&rnum);
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    VMError(pVMExec, "DoShl :: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoShl :: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoShl :: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoShl :: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoShl :: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoShl :: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    VMError(pVMExec, "DoShl :2: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoShl :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoShl :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoShl :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoShl :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoShl :2: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, false, false, true);
    int    resKind = VALUE_REAL;

    switch (types)
    {
    case 0x00: *(double*)pDst = (double)((int64)(*(double*)pLhs) << ((int64)(*(double*)pRhs) & 63)); resKind = VALUE_REAL; break;
    case 0x02: *(double*)pDst = (double)((int64)(*(double*)pLhs) << (*(int32*)pRhs & 63)); resKind = VALUE_REAL; break;
    case 0x03: *(double*)pDst = (double)((int64)(*(double*)pLhs) << (*(int64*)pRhs & 63)); resKind = VALUE_REAL; break;
    case 0x20: *(double*)pDst = (double)(*(int32*)pLhs << ((int32)(int64)(*(double*)pRhs) & 31)); resKind = VALUE_REAL; break;
    case 0x22: *(int32*)pDst  = *(int32*)pLhs << (*(int32*)pRhs & 31); resKind = VALUE_INT32; break;
    case 0x23: *(int64*)pDst  = (int64)(*(int32*)pLhs) << (*(int64*)pRhs & 63); resKind = VALUE_INT64; break;
    case 0x30: *(double*)pDst = (double)(*(int64*)pLhs << ((int64)(*(double*)pRhs) & 63)); resKind = VALUE_REAL; break;
    case 0x32: *(int64*)pDst  = *(int64*)pLhs << (*(int32*)pRhs & 63); resKind = VALUE_INT64; break;
    case 0x33: *(int64*)pDst  = *(int64*)pLhs << (*(int64*)pRhs & 63); resKind = VALUE_INT64; break;
    default:
        VMError(pVMExec, "DoShl :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

uint8* DoShr(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if ((d & 0xF00) != 0)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before '>>'");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after '>>'");
            return pSP;
        }

        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;

        if ((d & 0x8000) != 0)
        {
            RValue lnum, rnum;
            CLEAR_RValue(lnum);
            CLEAR_RValue(rnum);
            int r1 = F_JS_ToUint32(lnum, lhs);
            if (r1 != EJSRV_OKAY)
            {
                if (r1 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoOr - could not convert lhs expr to a number #1");
                return pSP;
            }
            int r2 = F_JS_ToUint32(rnum, rhs);
            if (r2 != EJSRV_OKAY)
            {
                if (r2 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoOr - could not convert rhs expr to a number #1");
                return pSP;
            }
            uint32 shift = ((uint32)rnum.val) & 0x1F;
            uint32 mask  = ((32 - shift) >= 32) ? 0xFFFFFFFFU : ((1U << (32 - shift)) - 1U);
            uint32 res   = (((uint32)lnum.val) >> shift) & mask;
            ((RValue*)pSP)->val = (double)res;
            FREE_RValue(&lnum);
            FREE_RValue(&rnum);
        }
        else
        {
            RValue lnum, rnum;
            CLEAR_RValue(lnum);
            CLEAR_RValue(rnum);
            int r1 = F_JS_ToInt32(lnum, lhs);
            if (r1 != EJSRV_OKAY)
            {
                if (r1 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoOr - could not convert lhs expr to a number #2");
                return pSP;
            }
            int r2 = F_JS_ToUint32(rnum, rhs);
            if (r2 != EJSRV_OKAY)
            {
                if (r2 == EJSRV_TYPE_ERROR) JSThrowTypeError("DoOr - could not convert rhs expr to a number #2");
                return pSP;
            }
            uint32 shift = ((uint32)rnum.val) & 0x1F;
            ((RValue*)pSP)->val = (double)((int32)lnum.val >> shift);
            FREE_RValue(&lnum);
            FREE_RValue(&rnum);
        }
        return pSP;
    }

    uint8  origTypes = (uint8)((d >> 16) & 0xFF);
    uint8  types     = origTypes;
    uint8* pRhs      = pSP;
    uint8* pLhs      = pSP;

    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pLhs = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pLhs = pSP + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pSP)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    VMError(pVMExec, "DoShr :1: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoShr :1: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoShr :1: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoShr :1: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_INT64:     types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoShr :1: Malformed variable"); break;
        }
        pLhs = pSP + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoShr :1: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pEnd = pLhs;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pLhs + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pLhs + 4;
        break;
    case eVMT_Variable:
        switch (((RValue*)pLhs)->kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    VMError(pVMExec, "DoShr :2: Execution Engine - Cannot operate on string type"); break;
        case VALUE_ARRAY:     VMError(pVMExec, "DoShr :2: illegal array use"); break;
        case VALUE_PTR:       VMError(pVMExec, "DoShr :2: illegal pointer use"); break;
        case VALUE_UNDEFINED: VMError(pVMExec, "DoShr :2: undefined value"); break;
        case VALUE_INT32:     types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_INT64:     types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoShr :2: Malformed variable"); break;
        }
        pEnd = pLhs + 16;
        break;
    case eVMT_String:
        VMError(pVMExec, "DoShr :2: Execution Engine - Cannot operate on string type");
        break;
    default:
        break;
    }

    uint8* pRVOut  = NULL;
    uint8* pDst    = AllocBinaryResultSlot(origTypes, pEnd, pRVOut, false, false, true);
    int    resKind = VALUE_REAL;

    uint32 signMask32 = ((d & 0x8000) != 0) ? 0x7FFFFFFFU : 0xFFFFFFFFU;
    uint64 signMask64 = ((uint64)signMask32 << 32) | 0xFFFFFFFFULL;

    switch (types)
    {
    case 0x00:
    {
        uint64 r = (uint64)((int64)(*(double*)pLhs) >> ((int64)(*(double*)pRhs) & 63)) & signMask64;
        *(double*)pDst = (double)r;
        resKind = VALUE_REAL;
        break;
    }
    case 0x02:
    {
        uint64 r = (uint64)((int64)(*(double*)pLhs) >> (*(int32*)pRhs & 63)) & signMask64;
        *(double*)pDst = (double)r;
        resKind = VALUE_REAL;
        break;
    }
    case 0x03:
    {
        uint64 r = (uint64)((int64)(*(double*)pLhs) >> (*(int64*)pRhs & 63)) & signMask64;
        *(double*)pDst = (double)r;
        resKind = VALUE_REAL;
        break;
    }
    case 0x20:
    {
        uint32 r = (uint32)(*(int32*)pLhs >> ((int32)(int64)(*(double*)pRhs) & 31)) & signMask32;
        *(double*)pDst = (double)r;
        resKind = VALUE_REAL;
        break;
    }
    case 0x22:
        *(int32*)pDst = (int32)((uint32)(*(int32*)pLhs >> (*(int32*)pRhs & 31)) & signMask32);
        resKind = VALUE_INT32;
        break;
    case 0x23:
        *(int64*)pDst = (int64)((uint64)((int64)(*(int32*)pLhs) >> (*(int64*)pRhs & 63)) & signMask64);
        resKind = VALUE_INT64;
        break;
    case 0x30:
    {
        uint64 r = (uint64)(*(int64*)pLhs >> ((int64)(*(double*)pRhs) & 63)) & signMask64;
        *(double*)pDst = (double)r;
        resKind = VALUE_REAL;
        break;
    }
    case 0x32:
    {
        uint32 r = (uint32)(*(int64*)pLhs >> (*(int32*)pRhs & 63)) & signMask32;
        *(int64*)pDst = (int64)(uint64)r;
        resKind = VALUE_INT64;
        break;
    }
    case 0x33:
        *(int64*)pDst = (int64)((uint64)(*(int64*)pLhs >> (*(int64*)pRhs & 63)) & signMask64);
        resKind = VALUE_INT64;
        break;
    default:
        VMError(pVMExec, "DoShr :: Execution Error");
        resKind = VALUE_REAL;
        break;
    }

    if (pRVOut != NULL)
    {
        ((RValue*)pRVOut)->kind = resKind;
    }
    return pEnd;
}

// ============================================================================
// Stack Push / Pop / Box / Comparison Handlers (VM_Exec.cpp:5520-7435)
// ============================================================================

uint8* DoPush(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    PushContextStack(NULL);

    uint8* pNewSP = pSP;
    switch ((d >> 16) & 0xF)
    {
    case eVMT_Double:
    case eVMT_Float:
    case eVMT_Long:
        pNewSP = pSP - 8;
        *(int64*)pNewSP = *(const int64*)pParam;
        break;

    case eVMT_Int:
    case eVMT_Bool:
        pNewSP = pSP - 4;
        *(int32*)pNewSP = *(const int32*)pParam;
        break;

    case eVMT_Error:
        pNewSP = pSP - 4;
        *(int32*)pNewSP = (int32)(int16)d;
        break;

    case eVMT_String:
    {
        uint32 strOff = g_ppYYString[*(const uint32*)pParam];
        const char* pStr = (strOff != 0) ? (const char*)(&g_pWADBaseAddress[strOff] + 4) : (const char*)4;
        RefString* pRef = AllocRefStringCopy(pStr);
        pNewSP = pSP - sizeof(RefString*);
        *(RefString**)pNewSP = pRef;
        break;
    }

    case eVMT_GMDebug_StringPatch:
    {
        const char* pPatchStr = g_ppDebugPatchStrings[*(const uint32*)pParam];
        pNewSP = pSP - sizeof(RefString*);
        if (pPatchStr != NULL)
        {
            *(RefString**)pNewSP = AllocRefStringCopy(pPatchStr);
        }
        else
        {
            *(RefString**)pNewSP = NULL;
        }
        break;
    }

    case eVMT_Variable:
    {
        int    objind = (int)(int16)d;
        int    arrind = (int)0x80000000;
        int    varind = -1;
        uint8* pCurSP = pSP;

        if ((d & 0x40000000) != 0)
        {
            int32 varInfo = *(const int32*)pParam;
            if (varInfo >= 0)
            {
                arrind = *(int32*)pCurSP;
                pCurSP += 4;
            }
            if ((varInfo & 0x20000000) == 0)
            {
                objind = *(int32*)pCurSP;
                pCurSP += 4;
            }
            if ((varInfo & 0x40000000) != 0)
            {
                objind += 100000;
            }
            varind = varInfo & 0x0FFFFFFF;
        }

        bool    bOk  = false;
        RValue* pOut = NULL;

        if (objind == -10)
        {
            RValue refVal   = *(RValue*)pCurSP;
            RValue refIndex = *((RValue*)pCurSP + 1);
            pOut            = (RValue*)pCurSP + 1;
            pNewSP          = (uint8*)pOut;
            CLEAR_RValue(*pOut);
            g_fInstanceNotFound = false;

            RValue toObj;
            CLEAR_RValue(toObj);

            if ((refVal.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
            {
                char msgBuf[2048];
                String varName = Code_Variable_Find_Name(pVMExec->pName, -10, varind);
                String objName = Variable_GetObjectName(-10, varind);
                snprintf(msgBuf, sizeof(msgBuf), "Variable %s.%s(%d, %d) cannot be resolved.", objName, varName, varind, arrind);
                msgBuf[sizeof(msgBuf) - 1] = '\0';
                JSThrowReferenceError(msgBuf);
                pOut->kind = VALUE_UNDEFINED;
                pOut->v64  = 0;
                PopContextStack();
                return pNewSP;
            }

            YYObjectBase* pObj = NULL;
            switch (refVal.kind & MASK_KIND_RVALUE)
            {
            case VALUE_ARRAY:
                GET_RValue(pOut, &refVal, (int)refIndex.val);
                FREE_RValue(&refVal);
                bOk = true;
                break;

            case VALUE_PTR:
            case VALUE_OBJECT:
                pObj = refVal.pObj;
                break;

            case VALUE_UNDEFINED:
            {
                char msgBuf[2048];
                String varName = Code_Variable_Find_Name(pVMExec->pName, -10, varind);
                String objName = Variable_GetObjectName(-10, varind);
                snprintf(msgBuf, sizeof(msgBuf), "Variable %s.%s(%d, %d) cannot be resolved.", objName, varName, varind, arrind);
                msgBuf[sizeof(msgBuf) - 1] = '\0';
                JSThrowTypeError(msgBuf);
                PopContextStack();
                return pNewSP;
            }

            default:
                if (F_JS_ToObject(toObj, &refVal) == EJSRV_TYPE_ERROR)
                {
                    JSThrowTypeError("unable to convert to object");
                    PopContextStack();
                    return pNewSP;
                }
                pObj = toObj.pObj;
                break;
            }

            if (!bOk)
            {
                if ((pObj->m_class != NULL) && (strcmp(pObj->m_class, "Array") == 0))
                {
                    bOk = JSArrayGet(&refVal, &refIndex, pOut);
                }
                else
                {
                    RValue keyStr;
                    keyStr.kind = VALUE_UNDEFINED;
                    F_JS_ToString(keyStr, &refIndex);
                    pOut->kind = VALUE_UNDEFINED;

                    RValue propVal;
                    CLEAR_RValue(propVal);
                    F_JS_Object_Get(pObj, &propVal, keyStr.pRefString->m_thing);
                    COPY_RValue(pOut, &propVal);
                    FREE_RValue(&keyStr);
                    bOk = true;
                }
                if (pOut->kind == VALUE_UNSET)
                {
                    pOut->kind = VALUE_UNDEFINED;
                }
                FREE_RValue(&toObj);
            }
        }
        else if (objind == -9)
        {
            RValue refVal = *(RValue*)pCurSP;
            pOut          = (RValue*)pCurSP;
            pNewSP        = (uint8*)pOut;
            CLEAR_RValue(*pOut);
            g_fInstanceNotFound = false;

            RValue toObj;
            CLEAR_RValue(toObj);

            bool bSkipLookup = false;
            YYObjectBase* pObj = NULL;

            if ((refVal.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
            {
                if (!g_fJSIgnoreBadRefs)
                {
                    char msgBuf[2048];
                    String varName = Code_Variable_Find_Name(pVMExec->pName, -9, varind);
                    String objName = Variable_GetObjectName(-9, varind);
                    snprintf(msgBuf, sizeof(msgBuf), "Variable %s.%s(%d, %d) cannot be resolved.", objName, varName, varind, arrind);
                    msgBuf[sizeof(msgBuf) - 1] = '\0';
                    JSThrowReferenceError(msgBuf);
                    PopContextStack();
                    return pNewSP;
                }
                pOut->kind  = VALUE_UNDEFINED;
                pOut->v64   = 0;
                bSkipLookup = true;
            }
            else
            {
                switch (refVal.kind & MASK_KIND_RVALUE)
                {
                case VALUE_PTR:
                case VALUE_OBJECT:
                    pObj = refVal.pObj;
                    break;

                case VALUE_UNDEFINED:
                    if (!g_fJSIgnoreBadRefs)
                    {
                        char msgBuf[2048];
                        String varName = Code_Variable_Find_Name(pVMExec->pName, -9, varind);
                        String objName = Variable_GetObjectName(-9, varind);
                        snprintf(msgBuf, sizeof(msgBuf), "Variable %s.%s(%d, %d) cannot be resolved.", objName, varName, varind, arrind);
                        msgBuf[sizeof(msgBuf) - 1] = '\0';
                        JSThrowTypeError(msgBuf);
                        PopContextStack();
                        return pNewSP;
                    }
                    pOut->kind  = VALUE_UNDEFINED;
                    bSkipLookup = true;
                    break;

                default:
                    if (F_JS_ToObject(toObj, &refVal) == EJSRV_TYPE_ERROR)
                    {
                        JSThrowTypeError("unable to convert to object");
                        PopContextStack();
                        return pNewSP;
                    }
                    pObj = toObj.pObj;
                    break;
                }
            }

            if (!bSkipLookup)
            {
                int slotKey = varind - 100000;
                if (pObj != NULL)
                {
                    RValue** ppFound = (pObj->m_yyvarsMap != NULL) ? pObj->m_yyvarsMap->Find(slotKey) : NULL;
                    if (ppFound != NULL)
                    {
                        GET_RValue(pOut, *ppFound, arrind);
                    }

                    if (pOut->kind == VALUE_UNSET)
                    {
                        for (YYObjectBase* pProto = pObj->m_prototype; pProto != NULL; pProto = pProto->m_prototype)
                        {
                            RValue** ppProtoVal = (pProto->m_yyvarsMap != NULL) ? pProto->m_yyvarsMap->Find(slotKey) : NULL;
                            if (ppProtoVal != NULL)
                            {
                                GET_RValue(pOut, *ppProtoVal, arrind);
                            }
                            if (pOut->kind != VALUE_UNSET)
                            {
                                break;
                            }
                        }
                    }
                }

                if (((pOut->kind & MASK_KIND_RVALUE) == VALUE_OBJECT) && (pOut->pObj != NULL) &&
                    (pOut->pObj->m_kind == OBJECT_KIND_ACCESSOR))
                {
                    RValue accessor;
                    accessor.kind = VALUE_OBJECT;
                    accessor.pObj = pOut->pObj;
                    Call_Accessor_Get(pObj, pOut, &accessor);
                }

                if (pOut->kind == VALUE_UNSET)
                {
                    pOut->kind = VALUE_UNDEFINED;
                }
            }

            FREE_RValue(&toObj);
            FREE_RValue(&refVal);
            bOk = true;
        }
        else
        {
            pOut   = (RValue*)(pCurSP - 16);
            pNewSP = (uint8*)pOut;
            CLEAR_RValue(*pOut);
            g_fInstanceNotFound = false;

            switch (objind)
            {
            case -14:
                pOut->kind = VALUE_UNSET;
                bOk        = true;
                break;

            case -13:
            {
                int argIdx = varind & 0xFF;
                int depth  = (varind >> 8) & 0xFF;
                if (depth != 0)
                {
                    YYObjectBase* pLoc = pVMExec->pLocals;
                    for (int k = 0; (k < depth) && (pLoc != NULL); ++k)
                    {
                        pLoc = pLoc->m_pPrevObject;
                    }
                    RValue* pSlot0 = pLoc->GetYYVar(0);
                    if ((pSlot0 != NULL) && (pSlot0->pObj != NULL))
                    {
                        YYObjectBase* pScopeObj = pSlot0->pObj;
                        YYObjectBase* pArgsObj  = pScopeObj->GetYYVar(1)->pObj;
                        RValue*       pArgVar   = pArgsObj->GetYYVar(argIdx);
                        COPY_RValue(pOut, pArgVar);
                        bOk = true;
                    }
                    else
                    {
                        bOk = false;
                    }
                }
                else
                {
                    COPY_RValue__Post(pOut, &Argument[argIdx]);
                    bOk = true;
                }
                break;
            }

            case -12:
            {
                RValue tmp;
                tmp.kind = VALUE_UNSET;
                YYObjectBase* pLoc = pVMExec->pLocals;
                bOk = false;
                if (pLoc != NULL)
                {
                    uint32 slotIdx = (uint32)(varind - 100000);
                    while ((pLoc != NULL) && ((tmp.kind & MASK_KIND_RVALUE) == VALUE_UNSET))
                    {
                        if ((pLoc->m_nvars != 0) && (slotIdx < pLoc->m_nvars))
                        {
                            bOk = GET_RValue(&tmp, pLoc->GetYYVar((int)slotIdx), arrind);
                        }
                        pLoc = pLoc->m_pPrevObject;
                    }
                }
                COPY_RValue(pOut, &tmp);
                break;
            }

            case -11:
                bOk = Variable_Scope_GetVar(varind, arrind, pOut);
                break;

            case -8:
            {
                int slotIdx = varind - 100000;
                bOk = false;
                if ((slotIdx >= 0) && (pVMExec->pLocals != NULL))
                {
                    bOk = GET_RValue(pOut, pVMExec->pLocals->GetYYVar(slotIdx), arrind);
                    if (bOk)
                    {
                        break;
                    }
                }
                if (pVMExec->pSelf != NULL)
                {
                    bOk = Variable_GetValue_Direct(pVMExec->pSelf, varind, arrind, pOut);
                }
                break;
            }

            case -7:
                bOk = false;
                if ((pVMExec->pLocals != NULL) && (pVMExec->pLocals->m_nvars != 0))
                {
                    bOk = GET_RValue(pOut, pVMExec->pLocals->GetYYVar(varind - 100000), arrind);
                }
                break;

            case -6:
                if (Variable_Global_Declared(varind))
                {
                    bOk = Variable_Global_GetVar(varind, arrind, pOut);
                }
                else
                {
                    bOk = Variable_GetValue_Direct(pVMExec->pSelf, varind, arrind, pOut);
                }
                break;

            case -5:
                bOk = Variable_Global_GetVar(varind, arrind, pOut);
                break;

            case -4:
                g_fInstanceNotFound = true;
                bOk                 = false;
                break;

            case -2:
                bOk = Variable_GetValue_Direct(pVMExec->pOther, varind, arrind, pOut);
                break;

            case -1:
                bOk = Variable_GetValue_Direct(pVMExec->pSelf, varind, arrind, pOut);
                break;

            default:
                bOk = Variable_GetValue(objind, varind, arrind, pOut);
                if (!bOk && !g_fIndexOutOfRange && g_fInstanceNotFound)
                {
                    VMError(pVMExec, "Unable to find any instance for object index '%d' name '%s'",
                            objind, Object_Name(objind));
                }
                break;
            }
        }

        if (pOut->kind == VALUE_UNSET)
        {
            String varName = Code_Variable_Find_Name(pVMExec->pName, objind, varind);
            int    effObj  = (objind == -1) ? ((CInstance*)pVMExec->pSelf)->i_id : objind;
            String objName = Variable_GetObjectName(effObj, varind);
            if (!g_fJSGarbageCollection)
            {
                VMError(pVMExec, "Variable %s.%s(%d, %d) not set before reading it.",
                        objName, varName, varind, arrind);
            }
        }

        if (!bOk)
        {
            String varName = Code_Variable_Find_Name(pVMExec->pName, objind, varind);
            if (g_fIndexOutOfRange)
            {
                VMError(pVMExec,
                        "Push :: Execution Error - Variable Index [%d,%d] out of range [%d,%d] - %d.%s(%d,%d)",
                        g_nIndexOutOfRange1, g_nIndexOutOfRange2,
                        g_nMaxIndexRange1, g_nMaxIndexRange2,
                        objind, varName, varind, arrind);
            }
            else if (g_fInstanceNotFound)
            {
                VMError(pVMExec, "Unable to find any instance for object index '%d' name '%s'",
                        objind, Object_Name(objind));
            }
            else
            {
                int effObj = (objind == -1) ? ((CInstance*)pVMExec->pSelf)->i_id : objind;
                VMError(pVMExec, "Push :: Execution Error - Variable Get %d.%s(%d, %d)",
                        effObj, varName, varind, arrind);
            }
        }
        break;
    }

    default:
        break;
    }

    PopContextStack();
    return pNewSP;
}

uint8* DoPushLocal(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)d;
    int     varind = *(const int32*)pParam & 0x0FFFFFFF;
    RValue* pOut   = (RValue*)(pSP - 16);
    CLEAR_RValue(*pOut);

    RValue* pVar = pVMExec->pLocals->GetYYVar(varind - 100000);
    COPY_RValue__Post(pOut, pVar);

    if (pOut->kind == VALUE_UNSET)
    {
        String varName = Code_Variable_Find_Name(pVMExec->pName, -7, varind);
        VMError(pVMExec, "local variable %s(%d, %d) not set before reading it.",
                varName, varind, (int)0x80000000);
    }
    return (uint8*)pOut;
}

uint8* DoPushGlobal(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)d;
    int     varind = *(const int32*)pParam & 0x0FFFFFFF;
    RValue* pOut   = (RValue*)(pSP - 16);
    CLEAR_RValue(*pOut);

    RValue* pVar = g_pGlobal->GetYYVar(varind - 100000);
    COPY_RValue__Post(pOut, pVar);

    if (pOut->kind == VALUE_UNSET)
    {
        String varName = Code_Variable_Find_Name(pVMExec->pName, -5, varind);
        VMError(pVMExec, "global variable name '%s' index (%d) not set before reading it.",
                varName, varind);
    }
    return (uint8*)pOut;
}

uint8* DoPushBuiltin(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)d;
    int     varind = *(const int32*)pParam & 0x0FFFFFFF;
    RValue* pOut   = (RValue*)(pSP - 16);
    pOut->v64      = 0;
    pOut->flags    = 0;
    pOut->kind     = VALUE_REAL;

    if (varind >= builtin_numb)
    {
        VMError(pVMExec, "DoPushBuiltin :: variable index is out of range %d max is %d",
                varind, builtin_numb);
    }
    else
    {
        builtin_variables[varind].f_getroutine(NULL, (int)0x80000000, pOut);
    }
    return (uint8*)pOut;
}

uint8* DoPushImmediate(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    (void)pVMExec;
    pSP -= 4;
    *(int32*)pSP = (int32)(int16)d;
    return pSP;
}

int ParamSizeOnStack(int _arg)
{
    static const int s_stackSizes[7] = { 8, 4, 4, 8, 4, 16, (int)sizeof(RefString*) };
    if ((uint32)_arg > 6)
    {
        return 0;
    }
    return s_stackSizes[_arg];
}

uint8* DoPopLocalVariable(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)d;
    int32  varInfo = *(const int32*)pParam;
    int    arrind  = (int)0x80000000;
    uint8* pCurSP  = pSP;

    if (varInfo >= 0)
    {
        arrind = *(int32*)pCurSP;
        pCurSP += 4;
    }
    if ((varInfo & 0x20000000) == 0)
    {
        pCurSP += 4;
    }

    RValue*       pVal    = (RValue*)pCurSP;
    YYObjectBase* pLocals = pVMExec->pLocals;
    if (pLocals != NULL)
    {
        PushContextStack(pLocals);
        if (pLocals->m_nvars != 0)
        {
            int slotIdx = (varInfo & 0x0FFFFFFF) - 100000;
            SET_RValue(pLocals->GetYYVar(slotIdx), pVal, arrind);
        }
        PopContextStack();
    }

    FREE_RValue(pVal);
    return (uint8*)(pVal + 1);
}

uint8* DoPop(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    uint32 type1 = (d >> 16) & 0xF;
    if ((type1 == eVMT_Int) || (type1 == eVMT_Variable))
    {
        uint8* pCurSP  = pSP;
        int32  varInfo = -1;
        if ((d & 0x40000000) != 0)
        {
            varInfo = *(const int32*)pParam;
        }

        RValue  res;
        CLEAR_RValue(res);
        RValue* pVal = &res;

        if (type1 == eVMT_Int)
        {
            switch ((d >> 20) & 0xF)
            {
            case eVMT_Double:
                res.kind = VALUE_REAL;
                res.val  = *(double*)pCurSP;
                pCurSP += 8;
                break;
            case eVMT_Int:
                res.kind = VALUE_REAL;
                res.val  = (double)(*(int32*)pCurSP);
                pCurSP += 4;
                break;
            case eVMT_Long:
                res.kind = VALUE_REAL;
                res.val  = (double)(*(int64*)pCurSP);
                pCurSP += 8;
                break;
            case eVMT_Bool:
                res.kind = VALUE_BOOL;
                res.val  = (double)(*(int32*)pCurSP != 0);
                pCurSP += 4;
                break;
            case eVMT_Variable:
                pVal = (RValue*)pCurSP;
                pCurSP += 16;
                break;
            case eVMT_String:
                res.kind       = VALUE_STRING;
                res.pRefString = *(RefString**)pCurSP;
                pCurSP += sizeof(RefString*);
                break;
            default:
                VMError(pVMExec, "Pop :: Execution Engine");
                break;
            }
        }

        int objind = (int)(int16)d;
        int arrind = (int)0x80000000;
        int varind = varInfo;

        if ((d & 0x40000000) != 0)
        {
            if ((varInfo & 0x10000000) != 0)
            {
                pVal->flags &= ~ERV_Configurable;
            }
            if (varInfo >= 0)
            {
                arrind = *(int32*)pCurSP;
                pCurSP += 4;
            }
            if ((varInfo & 0x20000000) == 0)
            {
                objind = *(int32*)pCurSP;
                pCurSP += 4;
            }
            if ((varInfo & 0x40000000) != 0)
            {
                objind += 100000;
            }
            varind = varInfo & 0x0FFFFFFF;
        }

        RValue refVal, refIndex;
        CLEAR_RValue(refVal);
        CLEAR_RValue(refIndex);

        if (objind == -10)
        {
            refVal   = *(RValue*)pCurSP;
            refIndex = *((RValue*)pCurSP + 1);
            pCurSP += 32;
        }
        else if (objind == -9)
        {
            refVal = *(RValue*)pCurSP;
            pCurSP += 16;
        }

        bool bDelete = false;
        if (type1 == eVMT_Variable)
        {
            switch ((d >> 20) & 0xF)
            {
            case eVMT_Double:
                res.kind = VALUE_REAL;
                res.val  = *(double*)pCurSP;
                pCurSP += 8;
                break;
            case eVMT_Int:
                res.kind = VALUE_REAL;
                res.val  = (double)(*(int32*)pCurSP);
                pCurSP += 4;
                break;
            case eVMT_Long:
                res.kind = VALUE_INT64;
                res.v64  = *(int64*)pCurSP;
                pCurSP += 8;
                break;
            case eVMT_Bool:
                res.kind = VALUE_BOOL;
                res.val  = (double)(*(int32*)pCurSP != 0);
                pCurSP += 4;
                break;
            case eVMT_Variable:
                pVal = (RValue*)pCurSP;
                pCurSP += 16;
                break;
            case eVMT_String:
                res.kind       = VALUE_STRING;
                res.pRefString = *(RefString**)pCurSP;
                pCurSP += sizeof(RefString*);
                break;
            case eVMT_Delete:
                pVal    = NULL;
                bDelete = true;
                if (((objind == -10) || (objind == -9)) &&
                    ((refVal.kind & MASK_KIND_RVALUE) == VALUE_UNSET))
                {
                    JSThrowReferenceError("Cannot find variable to delete");
                    return pCurSP;
                }
                break;
            case eVMT_Undefined:
                if (objind == -12)
                {
                    RValue tmp;
                    tmp.kind = VALUE_UNDEFINED;
                    tmp.v64  = 0;
                    if (varind != 100000)
                    {
                        YYObjectBase* pLocals = pVMExec->pLocals;
                        PushContextStack(pLocals);
                        if (pLocals->m_nvars != 0)
                        {
                            SET_RValue(pLocals->GetYYVar(varind - 100000), &tmp, arrind);
                        }
                        PopContextStack();
                    }
                    return pCurSP;
                }
                break;
            default:
                VMError(pVMExec, "Pop :: Execution Engine");
                break;
            }
        }

        if (!bDelete && g_fJSGarbageCollection && (pVal != NULL) &&
            ((pVal->kind & MASK_KIND_RVALUE) == VALUE_UNSET))
        {
            char temp_buffer[2048];
            String varName = Code_Variable_Find_Name(pVMExec->pName, objind, varind);
            snprintf(temp_buffer, sizeof(temp_buffer), "Attempting to set variable %s to an invalid value", varName);
            temp_buffer[sizeof(temp_buffer) - 1] = '\0';
            JSThrowReferenceError(temp_buffer);
            return pCurSP;
        }

        g_fIndexOutOfRange = false;
        bool bOk = false;

        if (objind >= 0)
        {
            bOk = Variable_SetValue(objind, varind, arrind, pVal);
        }
        else
        {
            switch (objind)
            {
            case -13:
            {
                if (bDelete)
                {
                    pCurSP -= 16;
                    ((RValue*)pCurSP)->kind = VALUE_BOOL;
                    ((RValue*)pCurSP)->v64  = 0;
                    return pCurSP;
                }
                int argIdx = varind & 0xFF;
                int depth  = (varind >> 8) & 0xFF;
                if (depth != 0)
                {
                    YYObjectBase* pLoc = pVMExec->pLocals;
                    for (int k = 0; (k < depth) && (pLoc != NULL); ++k)
                    {
                        pLoc = pLoc->m_pPrevObject;
                    }
                    if (pLoc == NULL)
                    {
                        VMError(pVMExec, "Unable to find any instance for argument scope '%d / %d'", argIdx, depth);
                        return pCurSP;
                    }
                    YYObjectBase* pScopeObj = pLoc->GetYYVar(0)->pObj;
                    YYObjectBase* pArgsObj  = pScopeObj->GetYYVar(1)->pObj;
                    COPY_RValue(pArgsObj->GetYYVar(argIdx), pVal);
                    bOk = true;
                }
                else
                {
                    COPY_RValue(&Argument[argIdx], pVal);
                    bOk = true;
                }
                break;
            }

            case -12:
            {
                YYObjectBase* pLoc = pVMExec->pLocals;
                if (pLoc == NULL)
                {
                    if (bDelete)
                    {
                        pCurSP -= 16;
                        ((RValue*)pCurSP)->kind = VALUE_BOOL;
                        ((RValue*)pCurSP)->v64  = 0;
                        return pCurSP;
                    }
                    bOk = true;
                    break;
                }

                uint32 slotIdx = (uint32)(varind - 100000);
                while (pLoc != NULL)
                {
                    if ((pLoc->m_nvars != 0) && (slotIdx < pLoc->m_nvars))
                    {
                        if ((pLoc->GetYYVar((int)slotIdx)->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
                        {
                            break;
                        }
                    }
                    pLoc = pLoc->m_pPrevObject;
                }

                if (pLoc == NULL)
                {
                    bOk = false;
                    break;
                }

                if (bDelete)
                {
                    pCurSP -= 16;
                    RValue* pRet = (RValue*)pCurSP;
                    pRet->kind   = VALUE_BOOL;
                    RValue* pVar = pLoc->GetYYVar((int)slotIdx);
                    if ((pVar->flags & ERV_Configurable) != 0)
                    {
                        pRet->val = 1.0;
                        RValue undef;
                        undef.kind = VALUE_UNDEFINED;
                        PushContextStack(pLoc);
                        SET_RValue(pLoc->GetYYVar((int)slotIdx), &undef, arrind);
                        PopContextStack();
                    }
                    else
                    {
                        pRet->val = 0.0;
                    }
                    return pCurSP;
                }

                PushContextStack(pLoc);
                SET_RValue(pLoc->GetYYVar((int)slotIdx), pVal, arrind);
                PopContextStack();
                bOk = true;
                break;
            }

            case -11:
                if (bDelete)
                {
                    bool deleted = Variable_Scope_DeleteVar(varind, arrind);
                    pCurSP -= 16;
                    ((RValue*)pCurSP)->kind = VALUE_BOOL;
                    ((RValue*)pCurSP)->val  = deleted ? 1.0 : 0.0;
                    return pCurSP;
                }
                Variable_Scope_SetVar(varind, arrind, pVal);
                bOk = true;
                break;

            case -10:
                if ((refVal.kind & MASK_KIND_RVALUE) == VALUE_OBJECT)
                {
                    RValue keyStr;
                    CLEAR_RValue(keyStr);
                    int rc = F_JS_ToString(keyStr, &refIndex);
                    if (rc != EJSRV_OKAY)
                    {
                        if (rc == EJSRV_TYPE_ERROR)
                        {
                            JSThrowTypeError("could not convert array-style access key to a string");
                        }
                        return pCurSP;
                    }

                    if (bDelete)
                    {
                        pCurSP -= 16;
                        refVal.pObj->m_deleteProperty(refVal.pObj, (RValue*)pCurSP, keyStr.pRefString->m_thing, false);
                        FREE_RValue(&keyStr);
                        return pCurSP;
                    }

                    int slot = Code_Variable_Find_Slot_From_Name(refVal.pObj, keyStr.pRefString->m_thing);
                    if (slot != -1)
                    {
                        RValue* pExisting = refVal.pObj->GetYYVar(slot);
                        if ((pExisting != NULL) && ((pExisting->kind & MASK_KIND_RVALUE) == VALUE_OBJECT) &&
                            (pExisting->pObj->m_kind == OBJECT_KIND_ACCESSOR))
                        {
                            RValue acc;
                            acc.kind = VALUE_OBJECT;
                            acc.pObj = pExisting->pObj;
                            Call_Accessor_Set(refVal.pObj, pVal, &acc);
                            FREE_RValue(&keyStr);
                            return pCurSP;
                        }
                    }

                    JS_Object_Put(refVal.pObj, pVal, keyStr.pRefString->m_thing, false);
                    FREE_RValue(&keyStr);
                    bOk = true;
                }
                else if ((refVal.kind & MASK_KIND_RVALUE) == VALUE_ARRAY)
                {
                    RValue copy = refVal;
                    FREE_RValue(&copy);
                    SET_RValue(&refVal, pVal, (int)refIndex.val);
                    bOk = true;
                }
                else
                {
                    if (!g_fJSIgnoreBadRefs)
                    {
                        char temp_buffer[2048];
                        String varName = Code_Variable_Find_Name(pVMExec->pName, -10, varind);
                        String objName = Variable_GetObjectName(-10, varind);
                        snprintf(temp_buffer, sizeof(temp_buffer), "Variable %s[%s](%d, %d) cannot be resolved.",
                                 objName, varName, varind, arrind);
                        temp_buffer[sizeof(temp_buffer) - 1] = '\0';
                        JSThrowTypeError(temp_buffer);
                        return pCurSP;
                    }
                    bOk = true;
                }
                break;

            case -9:
            {
                if (((refVal.kind & MASK_KIND_RVALUE) == VALUE_OBJECT) ||
                    ((refVal.kind & MASK_KIND_RVALUE) == VALUE_PTR))
                {
                    YYObjectBase* pObj = refVal.pObj;
                    if (pObj != NULL)
                    {
                        PushContextStack(pObj);
                        int      slotKey = varind - 100000;
                        RValue** ppFound = (pObj->m_yyvarsMap != NULL) ? pObj->m_yyvarsMap->Find(slotKey) : NULL;
                        RValue*  pTarget = (ppFound != NULL) ? *ppFound : NULL;

                        YYObjectBase* pCur = pObj;
                        while (((ppFound == NULL) || (*ppFound == NULL) || ((*ppFound)->kind == VALUE_UNSET)) && (pCur != NULL))
                        {
                            YYObjectBase* pProto = pCur->m_prototype;
                            pCur    = pProto;
                            ppFound = ((pProto != NULL) && (pProto->m_yyvarsMap != NULL)) ? pProto->m_yyvarsMap->Find(slotKey) : NULL;
                            if ((ppFound != NULL) && (*ppFound != NULL) &&
                                (((*ppFound)->kind & MASK_KIND_RVALUE) == VALUE_OBJECT) &&
                                ((*ppFound)->pObj->m_kind == OBJECT_KIND_ACCESSOR))
                            {
                                pTarget = *ppFound;
                            }
                        }

                        if (pTarget != NULL)
                        {
                            if (!bDelete && ((pTarget->kind & MASK_KIND_RVALUE) == VALUE_OBJECT) &&
                                (pTarget->pObj->m_kind == OBJECT_KIND_ACCESSOR))
                            {
                                RValue acc;
                                acc.kind = VALUE_OBJECT;
                                acc.pObj = pTarget->pObj;
                                Call_Accessor_Set(pObj, pVal, &acc);
                                PopContextStack();
                                return pCurSP;
                            }
                        }
                        else
                        {
                            String propName = Code_Variable_Find_Name("", -9, varind);
                            pTarget = pObj->FindOrAllocValue(propName);
                        }

                        String propName = Code_Variable_Find_Name("", -9, varind);
                        if (bDelete)
                        {
                            String delName = Code_Variable_Find_Name("", -9, varind);
                            pCurSP -= 16;
                            pObj->m_deleteProperty(pObj, (RValue*)pCurSP, delName, false);
                            PopContextStack();
                            return pCurSP;
                        }

                        uint32 oldFlags = pTarget->flags;
                        int    oldKind  = pTarget->kind;

                        if (!JS_CanPut(pObj, propName) ||
                            (((oldFlags & ERV_Writable) == 0) && (oldKind != VALUE_UNSET)))
                        {
                            FREE_RValue(pVal);
                            PopContextStack();
                            return pCurSP;
                        }

                        if ((oldKind == VALUE_UNSET) && !pObj->IsExtensible())
                        {
                            pTarget->kind = VALUE_UNDEFINED;
                            FREE_RValue(pVal);
                            PopContextStack();
                            return pCurSP;
                        }

                        COPY_RValue(pTarget, pVal);
                        pTarget->flags = (oldKind == VALUE_UNSET)
                            ? (ERV_Enumerable | ERV_Configurable | ERV_Writable)
                            : oldFlags;

                        PopContextStack();
                        bOk = true;
                        break;
                    }
                }
                else
                {
                    if (!g_fJSIgnoreBadRefs)
                    {
                        char temp_buffer[2048];
                        String varName = Code_Variable_Find_Name(pVMExec->pName, -9, varind);
                        String objName = Variable_GetObjectName(-9, varind);
                        snprintf(temp_buffer, sizeof(temp_buffer), "Variable %s.%s(%d, %d) cannot be resolved.",
                                 objName, varName, varind, arrind);
                        temp_buffer[sizeof(temp_buffer) - 1] = '\0';
                        JSThrowTypeError(temp_buffer);
                        return pCurSP;
                    }
                }

                if (bDelete)
                {
                    pCurSP -= 16;
                    ((RValue*)pCurSP)->kind = VALUE_REAL;
                    ((RValue*)pCurSP)->v64  = 0;
                    return pCurSP;
                }
                bOk = true;
                break;
            }

            case -8:
            case -6:
                if (Variable_Global_Declared(varind))
                {
                    Variable_Global_SetVar(varind, arrind, pVal);
                    bOk = true;
                }
                else
                {
                    bOk = Variable_SetValue_Direct(pVMExec->pSelf, varind, arrind, pVal);
                }
                break;

            case -7:
            {
                YYObjectBase* pLocals = pVMExec->pLocals;
                if (pLocals == NULL)
                {
                    if (bDelete)
                    {
                        pCurSP -= 16;
                        ((RValue*)pCurSP)->kind = VALUE_BOOL;
                        ((RValue*)pCurSP)->v64  = 0;
                        return pCurSP;
                    }
                    bOk = true;
                    break;
                }

                PushContextStack(pLocals);
                if (pLocals->m_nvars != 0)
                {
                    int slotIdx = varind - 100000;
                    if (bDelete)
                    {
                        static const double realvalue[2] = { 0.0, 1.0 };
                        pCurSP -= 16;
                        RValue* pRet = (RValue*)pCurSP;
                        pRet->kind   = VALUE_BOOL;
                        RValue* pVar = pLocals->GetYYVar(slotIdx);
                        pRet->val    = realvalue[((pVar->kind & MASK_KIND_RVALUE) == VALUE_UNDEFINED) ? 1 : 0];
                        return pCurSP;
                    }
                    SET_RValue(pLocals->GetYYVar(slotIdx), pVal, arrind);
                }
                PopContextStack();
                bOk = true;
                break;
            }

            case -5:
                Variable_Global_SetVar(varind, arrind, pVal);
                bOk = true;
                break;

            case -2:
                bOk = Variable_SetValue_Direct(pVMExec->pOther, varind, arrind, pVal);
                break;

            case -1:
                bOk = Variable_SetValue_Direct(pVMExec->pSelf, varind, arrind, pVal);
                break;

            default:
                VMError(pVMExec, "Pop :: Execution Error - Variable references invalid object (%d).%s",
                        objind, Code_Variable_Find_Name(pVMExec->pName, objind, varind));
                bOk = true;
                break;
            }
        }

        if (!bOk || g_fIndexOutOfRange)
        {
            String varName = Code_Variable_Find_Name(pVMExec->pName, objind, varind);
            if (g_fIndexOutOfRange)
            {
                VMError(pVMExec,
                        "Pop :: Execution Error - Variable Index [%d,%d] out of range [%d,%d] - %d.%s(%d,%d)",
                        g_nIndexOutOfRange1, g_nIndexOutOfRange2,
                        g_nMaxIndexRange1, g_nMaxIndexRange2,
                        objind, varName, varind, arrind);
            }
            else
            {
                VMError(pVMExec, "Pop :: Execution Error - Variable set failed %s - read only variable?", varName);
            }
        }

        FREE_RValue(pVal);
        return pCurSP;
    }

    if (type1 == eVMT_Error)
    {
        int   size     = ParamSizeOnStack((d >> 20) & 0xF);
        void* pTmp     = alloca((size_t)size);
        int   swapOffs = (int)(int8)(d & 0xFF) * 4;
        memcpy(pTmp, pSP, (size_t)size);
        memmove(pSP + swapOffs - size, pSP + swapOffs, (size_t)swapOffs);
        memcpy(pSP + swapOffs, pTmp, (size_t)size);
        return pSP + (((int16)d >> 6) & ~3);
    }

    VMError(pVMExec, "Pop :: Execution Error - Instruction malformed");
    return pSP;
}

uint8* DoPopNull(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    if (d >= 0xFF000000U)
    {
        return DoBreak(d, 0, pSP, pParam, pVMExec, true);
    }

    switch ((d >> 16) & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        return pSP + 8;

    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        return pSP + 4;

    case eVMT_Variable:
        if ((((RValue*)pSP)->kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("DoPopNull : Could not find variable");
        }
        FREE_RValue((RValue*)pSP);
        return pSP + 16;

    case eVMT_String:
        if (*(RefString**)pSP != NULL)
        {
            (*(RefString**)pSP)->dec();
        }
        return pSP + sizeof(RefString*);

    default:
        return pSP;
    }
}

uint8* boxType(RValue& result, eVM_Type type, uint8* pSP)
{
    switch ((int)type)
    {
    case eVMT_Double:
        result.kind = VALUE_REAL;
        result.val  = *(double*)pSP;
        return pSP + 8;

    case eVMT_Float:
        result.kind = VALUE_REAL;
        result.val  = (double)(*(float*)pSP);
        return pSP + 4;

    case eVMT_Int:
        result.kind = VALUE_REAL;
        result.val  = (double)(*(int32*)pSP);
        return pSP + 4;

    case eVMT_Long:
        result.kind = VALUE_REAL;
        result.val  = (double)(*(int64*)pSP);
        return pSP + 8;

    case eVMT_Bool:
        result.kind = VALUE_BOOL;
        result.val  = (double)(*(int32*)pSP);
        return pSP + 4;

    case eVMT_Variable:
        result.v64   = *(int64*)pSP;
        result.flags = *(uint32*)(pSP + 8);
        result.kind  = *(uint32*)(pSP + 12);
        return pSP + 16;

    case eVMT_String:
        result.kind       = VALUE_STRING;
        result.pRefString = *(RefString**)pSP;
        return pSP + sizeof(RefString*);

    case eVMT_Undefined:
        result.kind = VALUE_UNDEFINED;
        result.v64  = 0;
        return pSP;

    default:
        return pSP;
    }
}

static inline int EvalEpsilonCond(double diff, int cond)
{
    switch (cond)
    {
    case eVMCC_LT: return (diff < -g_GMLMathEpsilon) ? 1 : 0;
    case eVMCC_LE: return (diff <= g_GMLMathEpsilon) ? 1 : 0;
    case eVMCC_EQ: return ((diff >= -g_GMLMathEpsilon) && (diff <= g_GMLMathEpsilon)) ? 1 : 0;
    case eVMCC_NE: return ((diff < -g_GMLMathEpsilon) || (diff > g_GMLMathEpsilon)) ? 1 : 0;
    case eVMCC_GE: return (diff >= -g_GMLMathEpsilon) ? 1 : 0;
    case eVMCC_GT: return (diff > g_GMLMathEpsilon) ? 1 : 0;
    default:       return 0;
    }
}

uint8* DoSet(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    int cond = (d >> 8) & 0xF;

    if ((cond == 7) || (cond == 8) || (cond == 9) || (cond == 10))
    {
        RValue left, right;
        CLEAR_RValue(left);
        CLEAR_RValue(right);
        bool leftFirst = false;

        if ((cond == 8) || (cond == 9))
        {
            PopOperandToRValue(pSP, (d >> 16) & 0xF, left);
            PopOperandToRValue(pSP, (d >> 20) & 0xF, right);
            leftFirst = false;
        }
        else
        {
            PopOperandToRValue(pSP, (d >> 16) & 0xF, right);
            PopOperandToRValue(pSP, (d >> 20) & 0xF, left);
            leftFirst = true;
        }

        if (((left.kind & MASK_KIND_RVALUE) == VALUE_UNSET) ||
            ((right.kind & MASK_KIND_RVALUE) == VALUE_UNSET))
        {
            JSThrowReferenceError("could not find lhs variable on assignment");
            return pSP;
        }

        RValue cmpRes;
        CLEAR_RValue(cmpRes);
        if (JS_Global_abstractRelationalComparison(cmpRes, left, right, leftFirst) == EJSRV_OKAY)
        {
            pSP -= 4;
            if ((cond == 7) || (cond == 8))
            {
                *(int32*)pSP = ((cmpRes.kind == VALUE_UNDEFINED) || (cmpRes.val == 0.0)) ? 0 : 1;
            }
            else
            {
                *(int32*)pSP = ((cmpRes.kind == VALUE_UNDEFINED) || (cmpRes.val == 1.0)) ? 0 : 1;
            }
            FREE_RValue(&left);
            FREE_RValue(&right);
        }
        return pSP;
    }

    if ((cond == 12) || (cond == 13))
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before comparison");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after comparison");
            return pSP;
        }

        RValue eqRes;
        eqRes.kind = VALUE_UNDEFINED;
        if (JS_Global_abstractEqualityComparison(eqRes, lhs, rhs) == EJSRV_OKAY)
        {
            pSP -= 4;
            *(int32*)pSP = ((cond == 12) ^ (eqRes.val == 0.0)) ? 1 : 0;
            FREE_RValue(&lhs);
            FREE_RValue(&rhs);
        }
        return pSP;
    }

    if (cond == 11)
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before 'in'");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
        {
            if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
            {
                JSThrowReferenceError("could not find variable after 'in'");
            }
            else
            {
                JSThrowTypeError("right-hand side of in operator must be an object");
            }
            return pSP;
        }

        RValue propStr;
        CLEAR_RValue(propStr);
        int rc = F_JS_ToString(propStr, &lhs);
        if (rc != EJSRV_OKAY)
        {
            if (rc == EJSRV_TYPE_ERROR)
            {
                JSThrowTypeError("could not convert left-hand side of in operator to a string");
            }
            return pSP;
        }

        RValue propVal;
        propVal.kind = VALUE_UNDEFINED;
        JS_GetProperty(rhs.pObj, &propVal, propStr.pRefString->m_thing);
        pSP -= 4;
        *(int32*)pSP = ((propVal.kind & MASK_KIND_RVALUE) != VALUE_UNSET) ? 1 : 0;

        FREE_RValue(&propStr);
        FREE_RValue(&lhs);
        FREE_RValue(&rhs);
        return pSP;
    }

    if ((cond == 14) || (cond == 15))
    {
        RValue lhs, rhs;
        CLEAR_RValue(lhs);
        CLEAR_RValue(rhs);
        PopOperandToRValue(pSP, (d >> 16) & 0xF, rhs);
        PopOperandToRValue(pSP, (d >> 20) & 0xF, lhs);

        if ((lhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable before '==='/'!=='");
            return pSP;
        }
        if ((rhs.kind & MASK_KIND_RVALUE) == VALUE_UNSET)
        {
            JSThrowReferenceError("could not find variable after '==='/'!=='");
            return pSP;
        }

        bool bEq = JS_Global_abstractStrictEqualityComparison(lhs, rhs);
        pSP -= 4;
        *(int32*)pSP = (cond == 14) ? (bEq ? 1 : 0) : (bEq ? 0 : 1);

        FREE_RValue(&lhs);
        FREE_RValue(&rhs);
        return pSP;
    }

    // Standard GML comparison (cond 1..6)
    uint8 types = (uint8)((d >> 16) & 0xFF);
    RValue rvRhs, rvLhs;
    CLEAR_RValue(rvRhs);
    CLEAR_RValue(rvLhs);

    uint8* pRhs = pSP;
    uint8* pCur = pSP;
    switch (types & 0xF)
    {
    case eVMT_Double:
    case eVMT_Long:
        pCur = pSP + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pCur = pSP + 4;
        break;
    case eVMT_Variable:
        rvRhs = *(RValue*)pSP;
        switch (rvRhs.kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      pRhs = (uint8*)&rvRhs; types = (uint8)((types & 0xF0) | eVMT_Double); break;
        case VALUE_STRING:    pRhs = (uint8*)&rvRhs; types = (uint8)((types & 0xF0) | eVMT_String); break;
        case VALUE_ARRAY:
        case VALUE_PTR:
        case VALUE_OBJECT:
        case VALUE_INT32:     pRhs = (uint8*)&rvRhs; types = (uint8)((types & 0xF0) | eVMT_Int); break;
        case VALUE_UNDEFINED: pRhs = (uint8*)&rvRhs; types = (uint8)(types | 0x0F); break;
        case VALUE_INT64:     pRhs = (uint8*)&rvRhs; types = (uint8)((types & 0xF0) | eVMT_Long); break;
        default:              VMError(pVMExec, "DoSet :1: Malformed variable"); pRhs = pSP; break;
        }
        pCur = pSP + 16;
        break;
    case eVMT_String:
        rvRhs.kind       = VALUE_STRING;
        rvRhs.pRefString = *(RefString**)pSP;
        pRhs             = (uint8*)&rvRhs;
        pCur             = pSP + sizeof(RefString*);
        break;
    default:
        break;
    }

    uint8* pLhs = pCur;
    uint8* pEnd = pCur;
    switch (types >> 4)
    {
    case eVMT_Double:
    case eVMT_Long:
        pEnd = pCur + 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        pEnd = pCur + 4;
        break;
    case eVMT_Variable:
        rvLhs = *(RValue*)pCur;
        switch (rvLhs.kind)
        {
        case VALUE_REAL:
        case VALUE_BOOL:      pLhs = (uint8*)&rvLhs; types = (uint8)((types & 0x0F) | (eVMT_Double << 4)); break;
        case VALUE_STRING:    pLhs = (uint8*)&rvLhs; types = (uint8)((types & 0x0F) | (eVMT_String << 4)); break;
        case VALUE_ARRAY:
        case VALUE_PTR:
        case VALUE_OBJECT:
        case VALUE_INT32:     pLhs = (uint8*)&rvLhs; types = (uint8)((types & 0x0F) | (eVMT_Int << 4)); break;
        case VALUE_UNDEFINED: pLhs = (uint8*)&rvLhs; types = (uint8)(types | 0xF0); break;
        case VALUE_INT64:     pLhs = (uint8*)&rvLhs; types = (uint8)((types & 0x0F) | (eVMT_Long << 4)); break;
        default:              VMError(pVMExec, "DoSet :2: Malformed variable"); pLhs = pCur; break;
        }
        pEnd = pCur + 16;
        break;
    case eVMT_String:
        rvLhs.kind       = VALUE_STRING;
        rvLhs.pRefString = *(RefString**)pCur;
        pLhs             = (uint8*)&rvLhs;
        pEnd             = pCur + sizeof(RefString*);
        break;
    default:
        break;
    }

    uint8* pRes = pEnd - 4;
    int32  res  = 0;

    switch (types)
    {
    case 0x00: res = EvalEpsilonCond(*(double*)pLhs - *(double*)pRhs, cond); break;
    case 0x02: res = EvalEpsilonCond(*(double*)pLhs - (double)(*(int32*)pRhs), cond); break;
    case 0x03: res = EvalEpsilonCond(*(double*)pLhs - (double)(*(int64*)pRhs), cond); break;
    case 0x04: res = EvalEpsilonCond((double)(int)(*(double*)pLhs - (double)(*(int32*)pRhs)), cond); break;
    case 0x20: res = EvalEpsilonCond((double)(*(int32*)pLhs) - *(double*)pRhs, cond); break;
    case 0x22:
    case 0x24:
    case 0x42:
    case 0x44:
    case 0xFF: res = EvalEpsilonCond((double)(*(int32*)pLhs - *(int32*)pRhs), cond); break;
    case 0x23: res = EvalEpsilonCond((double)((int64)(*(int32*)pLhs) - *(int64*)pRhs), cond); break;
    case 0x30: res = EvalEpsilonCond((double)(*(int64*)pLhs) - *(double*)pRhs, cond); break;
    case 0x32: res = EvalEpsilonCond((double)(*(int64*)pLhs - (int64)(*(int32*)pRhs)), cond); break;
    case 0x33: res = EvalEpsilonCond((double)(*(int64*)pLhs - *(int64*)pRhs), cond); break;
    case 0x40: res = EvalEpsilonCond((double)(int)((double)(*(int32*)pLhs) - *(double*)pRhs), cond); break;
    case 0x46:
    {
        int rhsEmpty = (*(RefString**)pRhs == NULL) ? 1 : 0;
        res = EvalEpsilonCond((double)(rhsEmpty + *(int32*)pLhs - 1), cond);
        break;
    }
    case 0x64:
    {
        int lhsNonNull = (*(RefString**)pLhs != NULL) ? 1 : 0;
        res = EvalEpsilonCond((double)(lhsNonNull - *(int32*)pRhs), cond);
        break;
    }
    case 0x66:
    {
        RefString*  pS1 = *(RefString**)pLhs;
        RefString*  pS2 = *(RefString**)pRhs;
        const char* s1  = (pS1 != NULL) ? pS1->m_thing : NULL;
        const char* s2  = (pS2 != NULL) ? pS2->m_thing : NULL;
        int cmp;
        if ((s1 != NULL) && (s2 != NULL))
        {
            cmp = strcmp(s1, s2);
        }
        else if ((s1 == NULL) && (s2 != NULL) && (s2[0] == '\0'))
        {
            cmp = 0;
        }
        else if ((s1 != NULL) && (s2 == NULL) && (s1[0] == '\0'))
        {
            cmp = 0;
        }
        else
        {
            cmp = (s1 != s2) ? 1 : 0;
        }

        switch (cond)
        {
        case eVMCC_LT: res = (cmp < 0) ? 1 : 0; break;
        case eVMCC_LE: res = (cmp <= 0) ? 1 : 0; break;
        case eVMCC_EQ: res = (cmp == 0) ? 1 : 0; break;
        case eVMCC_NE: res = (cmp != 0) ? 1 : 0; break;
        case eVMCC_GE: res = (cmp >= 0) ? 1 : 0; break;
        case eVMCC_GT: res = (cmp > 0) ? 1 : 0; break;
        default:       res = 0; break;
        }
        break;
    }
    default:
        res = (cond == eVMCC_NE) ? 1 : 0;
        break;
    }

    *(int32*)pRes = (res != 0) ? 1 : 0;
    FREE_RValue(&rvRhs);
    FREE_RValue(&rvLhs);
    return pRes;
}

// ============================================================================
// Call / Branch / Dup / With-Iterator / Env / Return / Break Handlers
// (VM_Exec.cpp:7438-9550)
// ============================================================================

YYRValue& YYGML_CallExtensionFunction(
    CInstance* _pSelf,
    CInstance* _pOther,
    YYRValue&  _result,
    int        _argc,
    int        _id,
    YYRValue** _args)
{
    (void)_pSelf;
    (void)_pOther;

    RValue* pArgs = (RValue*)alloca((size_t)_argc * sizeof(RValue));
    memset(pArgs, 0, (size_t)_argc * sizeof(RValue));
    for (int i = 0; i < _argc; ++i)
    {
        COPY_RValue(&pArgs[i], _args[i]);
    }

    int kind = callkind[_id - 500000];
    if (kind == 2)
    {
        Ext_Call(_id - 500000, _argc, pArgs, &_result);
    }
    else if (kind == 0)
    {
        DLL_Call(calllist[_id - 500000], _argc, pArgs, &_result);
    }

    for (int i = 0; i < _argc; ++i)
    {
        FREE_RValue(&pArgs[i]);
    }
    return _result;
}

YYRValue& YYGML_CallLegacyFunction(
    CInstance* _pSelf,
    CInstance* _pOther,
    YYRValue&  _result,
    int        _argc,
    int        _id,
    YYRValue** _args)
{
    RValue* pArgs = (RValue*)alloca((size_t)_argc * sizeof(RValue));
    for (int i = 0; i < _argc; ++i)
    {
        pArgs[i] = *_args[i];
    }

    RFunction* pFunction = &the_functions[_id];
    FREE_RValue(&_result);

    RFunction* temp = g_pFunction;
    g_pFunction = pFunction;
    pFunction->f_routine(_result, _pSelf, _pOther, _argc, pArgs);
    g_pFunction = temp;
    return _result;
}

YYRValue& YYGML_CallScriptFunction(
    CInstance* _pSelf,
    CInstance* _pOther,
    YYRValue&  _result,
    int        _argc,
    int        _id,
    YYRValue** _args)
{
    CScript* pScript = Script_Data(_id);
    _result.kind = VALUE_REAL;
    _result.v64  = 0;
    if (pScript->s_compiledIndex >= 0)
    {
        typedef void (*PFUNC_YYGMLScript)(CInstance*, CInstance*, YYRValue&, int, YYRValue**);
        ((PFUNC_YYGMLScript)(void*)pScript->s_pFunc->pFunc)(_pSelf, _pOther, _result, _argc, _args);
    }
    return _result;
}

uint8* DoCallScript(
    CScript*      pScript,
    int           argc,
    uint8*        pSP,
    VMExec*       pVMExec,
    YYObjectBase* pLocals,
    YYObjectBase* pArguments)
{
    if (pScript == NULL)
    {
        VMError(pVMExec, "call to non-existent script\n");
    }

    if (pScript->GetCode()->i_pVM == NULL)
    {
        pSP -= 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->v64  = 0;
        return pSP;
    }

    if (g_fVMTrace)
    {
        dbg_csol.Output("script call = %s\n", pScript->s_name);
    }

    uint8* pOldStack = pVMExec->pStack;
    if (pSP < pOldStack + 1024)
    {
        uint8* pNewStack = (uint8*)MemoryManager::Alloc((size_t)(pVMExec->stackSize + 0x4000), __FILE__, __LINE__, true);
        pVMExec->pStack  = pNewStack;
        memcpy(pNewStack + 0x4000, pOldStack, (size_t)pVMExec->stackSize);
        pVMExec->stackSize += 0x4000;

        ptrdiff_t delta = (pNewStack + 0x4000) - pOldStack;
        pSP            += delta;
        pVMExec->pBP   += delta;
        Argument        = (RValue*)((uint8*)Argument + delta);

        bool bInBucket = false;
        for (CBucket<32768, 1048576, false>::Page* pPage = stackPages.m_pages; pPage != NULL; pPage = pPage->m_next)
        {
            if ((pOldStack >= pPage->m_data) && (pOldStack < pPage->m_data + 0x100000))
            {
                CBucket<32768, 1048576, false>::Entry* pEntry = (CBucket<32768, 1048576, false>::Entry*)pOldStack;
                pEntry->m_next        = stackPages.m_freelist;
                stackPages.m_freelist = pEntry;
                ++stackPages.m_numFree;
                --stackPages.m_numAllocs;
                bInBucket = true;
                break;
            }
        }
        if (!bInBucket)
        {
            MemoryManager::Free(pOldStack);
        }
    }

    RValue* pPrevArgs = Argument;
    Argument          = (RValue*)pSP;

    VMCall* pFrame       = (VMCall*)(pSP - sizeof(VMCall));
    pFrame->pSelf        = pVMExec->pSelf;
    pFrame->pOther       = pVMExec->pOther;
    pFrame->offs         = pVMExec->offs;
    pFrame->pBuffer      = pVMExec->pBuffer;
    pFrame->pScript      = pVMExec->pScript;
    pFrame->pDebugInfo   = pVMExec->pDebugInfo;
    pFrame->pName        = pVMExec->pName;
    pFrame->line         = pVMExec->line;
    pFrame->pBP          = (pVMExec->pBP != NULL)
        ? (int)((pVMExec->pStack + pVMExec->stackSize) - pVMExec->pBP)
        : -1;
    pFrame->pTry         = NULL;
    pFrame->pLocals      = pVMExec->pLocals;
    pFrame->localCount   = pVMExec->localCount;
    pFrame->argumentCount = g_ArgumentCount;
    pFrame->args         = (int)((pVMExec->pStack + pVMExec->stackSize) - (uint8*)pPrevArgs);

    CCode*    pCode   = pScript->GetCode();
    VMBuffer* pVM     = pCode->i_pVM;
    pVMExec->offs     = pCode->i_offset;
    pVMExec->pBuffer  = pVM;
    pVMExec->pCode    = pVM->m_pBuffer;
    pVMExec->bufferSize = pVM->m_size;
    pVMExec->pDebugInfo = pCode->i_pVMDebugInfo;
    pVMExec->pScript  = pCode->i_pCode;
    pVMExec->pName    = pCode->i_pName;
    pVMExec->line     = 0;
    pVMExec->pBP      = (uint8*)pFrame;

    pVM->convertBuffer();
    pVMExec->buff     = pVM->m_pConvertedBuffer;
    pVMExec->jt       = pVMExec->pBuffer->m_pJumpBuffer;
    pVMExec->boffs    = pVMExec->jt[pVMExec->offs / 4];

    g_ArgumentCount   = argc;

    if (((pScript->GetCode()->i_flags & ESEF_NO_LOCAL_OBJECT) != 0) || (pLocals != NULL))
    {
        pVMExec->pLocals    = ((pScript->GetCode()->i_flags & ESEF_NO_LOCAL_OBJECT) != 0) ? NULL : pLocals;
        pVMExec->localCount = 1;
        if (g_fJSGarbageCollection && (pLocals != NULL))
        {
            PushContextStack(pLocals);
            RValue* pSlot0 = pVMExec->pLocals->GetYYVar(0);
            switch (pSlot0->kind & MASK_KIND_RVALUE)
            {
            case VALUE_ARRAY:
                FREE_RValue(pSlot0);
                break;
            case VALUE_STRING:
                if (pSlot0->pRefString != NULL)
                {
                    pSlot0->pRefString->dec();
                }
                pSlot0->pRefString = NULL;
                break;
            default:
                break;
            }
            pSlot0->kind  = VALUE_OBJECT;
            pSlot0->flags = ERV_Enumerable | ERV_Writable;
            pSlot0->pObj  = pArguments;
            if (pArguments != NULL)
            {
                DeterminePotentialRoot(GetContextStackTop(), pArguments);
            }
            PopContextStack();
        }
    }
    else
    {
        YYObjectBase* pNewLocals   = YYObjectBase::Alloc((uint32)pCode->i_locals, VALUE_UNSET, false);
        pNewLocals->m_class        = "Locals";
        pNewLocals->m_pPrevObject  = NULL;
        pVMExec->pLocals           = pNewLocals;
        pVMExec->localCount        = 0;
    }

    ++pVMExec->retCount;
    if (g_bProfile)
    {
        g_Profiler.Push(1, pScript->GetCode()->i_CodeIndex);
    }
    return (uint8*)pFrame;
}

uint8* DoCallLibrary(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    int        funcId = *(const int32*)pParam;
    RFunction* pFunc  = &the_functions[funcId];
    RValue     res;
    res.v64   = 0;
    res.flags = 0;
    res.kind  = VALUE_REAL;

    if (g_bProfile)
    {
        g_Profiler.Push(0, funcId);
    }

    RFunction* pPrevFunc = g_pFunction;
    g_pFunction          = pFunc;

    SYYStackTrace trace;
    trace.pNext             = SYYStackTrace::s_pStart;
    trace.pName             = pFunc->f_name;
    trace.line              = -1;
    SYYStackTrace::s_pStart = &trace;

    PushContextStack(NULL);
    pFunc->f_routine(res, (CInstance*)pVMExec->pSelf, (CInstance*)pVMExec->pOther, (int)(d & 0xFFFF), (RValue*)pSP);
    PopContextStack();

    g_pFunction    = pPrevFunc;
    g_pCurrentExec = pVMExec;

    if (g_bProfile)
    {
        g_Profiler.Pop();
    }

    RValue* pArgs = (RValue*)pSP;
    if (!g_fDoExceptionUnwind)
    {
        int argc = (int)(d & 0xFFFF);
        for (int i = 0; i < argc; ++i)
        {
            if (((pArgs->kind - 1) & (MASK_KIND_RVALUE & ~3)) == 0)
            {
                FREE_RValue__Pre(pArgs);
            }
            ++pArgs;
        }
        --pArgs;
        *pArgs = res;
    }

    SYYStackTrace::s_pStart = trace.pNext;
    return (uint8*)pArgs;
}

uint8* DoCallGML(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    CScript* pScript = Script_Data(*(const int32*)pParam - 100000);
    return DoCallScript(pScript, (int)(d & 0xFFFF), pSP, pVMExec, NULL, NULL);
}

uint8* DoCall(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    uint32 callType = (d >> 16) & 0xF;
    if (callType == eVMT_Int)
    {
        int funcId = *(const int32*)pParam;
        if (funcId <= 99999)
        {
            RFunction* pFunc = &the_functions[funcId];
            RValue     res;
            memset(&res, 0, sizeof(res));

            if (g_bProfile)
            {
                g_Profiler.Push(0, funcId);
            }

            RFunction* pPrevFunc = g_pFunction;
            g_pFunction          = pFunc;

            SYYStackTrace trace;
            trace.pNext             = SYYStackTrace::s_pStart;
            trace.pName             = pFunc->f_name;
            trace.line              = -1;
            SYYStackTrace::s_pStart = &trace;

            pFunc->f_routine(res, (CInstance*)pVMExec->pSelf, (CInstance*)pVMExec->pOther, (int)(d & 0xFFFF), (RValue*)pSP);

            g_pFunction    = pPrevFunc;
            g_pCurrentExec = pVMExec;

            if (g_bProfile)
            {
                g_Profiler.Pop();
            }

            if (g_fDoExceptionUnwind)
            {
                SYYStackTrace::s_pStart = trace.pNext;
                return pSP;
            }

            RValue* pArgs = (RValue*)pSP;
            int     argc  = (int)(d & 0xFFFF);
            for (int i = 0; i < argc; ++i)
            {
                FREE_RValue(pArgs);
                ++pArgs;
            }
            --pArgs;
            *pArgs = res;

            SYYStackTrace::s_pStart = trace.pNext;
            return (uint8*)pArgs;
        }

        if (funcId < 500001)
        {
            int     argc  = (int)(d & 0xFFFF);
            RValue* pArgs = (RValue*)pSP;
            if (funcId == 499999)
            {
                funcId = YYGetInt32(pArgs, 0) + 100000;
                ++pArgs;
                --argc;
            }
            CScript* pScript = Script_Data(funcId - 100000);
            return DoCallScript(pScript, argc, (uint8*)pArgs, pVMExec, NULL, NULL);
        }

        // Extension DLL function call (funcId >= 500001)
        RValue res;
        memset(&res, 0, sizeof(res));
        int argc = (int)(d & 0xFFFF);
        Extension_Call_DLL_Function(funcId - 500000, argc, (RValue*)pSP, &res);
        g_pCurrentExec = pVMExec;

        RValue* pArgs = (RValue*)pSP;
        for (int i = 0; i < argc; ++i)
        {
            FREE_RValue(pArgs);
            ++pArgs;
        }
        --pArgs;
        *pArgs = res;
        return (uint8*)pArgs;
    }

    if (callType == eVMT_Variable)
    {
        RValue* pStack  = (RValue*)pSP;
        RValue* pThisRV = &pStack[1];
        int     kind    = pStack[0].kind & MASK_KIND_RVALUE;

        if (kind == VALUE_UNSET)
        {
            JSThrowReferenceError("Invalid callv target");
            return (uint8*)pThisRV;
        }

        if ((kind == VALUE_OBJECT) && (pStack[0].pObj->m_kind == OBJECT_KIND_SCRIPTREF))
        {
            CScriptRef* pScriptRef = (CScriptRef*)pStack[0].pObj;
            if (pScriptRef->m_callScript != NULL)
            {
                CScript* pScript = pScriptRef->m_callScript;
                RValue   toObj;
                memset(&toObj, 0, sizeof(toObj));

                CCode*        pCode   = pScript->GetCode();
                YYObjectBase* pLocals = NULL;
                if ((pCode->i_flags & ESEF_NO_LOCAL_OBJECT) == 0)
                {
                    pLocals = YYObjectBase::Alloc((uint32)g_nLocalVariables, VALUE_UNSET, false);
                    pLocals->m_class       = "Locals";
                    pLocals->m_pPrevObject = NULL;
                    if (pScriptRef->m_scope.kind == VALUE_OBJECT)
                    {
                        pLocals->m_pPrevObject = pScriptRef->m_scope.pObj;
                    }
                }

                RValue*       pArgs   = &pStack[2];
                int           argc    = (int)(d & 0xFFFF);
                YYObjectBase* pNewSelf = NULL;

                if (pScriptRef->m_boundThis.kind == VALUE_OBJECT)
                {
                    pNewSelf = pScriptRef->m_boundThis.pObj;
                    RValue* pBoundVal = pScriptRef->FindValue("[[BoundArgs]]");
                    if ((pBoundVal != NULL) && (pBoundVal->kind == VALUE_OBJECT))
                    {
                        YYObjectBase* pArrData = pBoundVal->pObj->GetYYVar(1)->pObj;
                        int           nBound   = (int)pArrData->m_nvars;
                        if (nBound > 0)
                        {
                            RValue* pDst = &pStack[1];
                            for (int k = nBound - 1; k >= 0; --k)
                            {
                                COPY_RValue(pDst, &pArrData->yyvars[k]);
                                --pDst;
                            }
                            argc += nBound;
                            pArgs = pDst + 1;
                        }
                    }
                }
                else
                {
                    int thisKind = pThisRV->kind & MASK_KIND_RVALUE;
                    if ((thisKind == VALUE_OBJECT) || (thisKind == VALUE_PTR))
                    {
                        pNewSelf = pThisRV->pObj;
                    }
                    else
                    {
                        if (F_JS_ToObject(toObj, pThisRV) == EJSRV_TYPE_ERROR)
                        {
                            VMError(pVMExec, "could not convert rvalue of kind=%d to object", pThisRV->kind);
                        }
                        pNewSelf = toObj.pObj;
                    }
                }

                if (length_slot == -1)
                {
                    length_slot = Code_Variable_Find_Slot_From_Name(pScriptRef, "length");
                }
                int minArgs = (int)pScriptRef->GetYYVar(length_slot)->val;
                if (minArgs > argc)
                {
                    int     pad   = minArgs - argc;
                    RValue* pDest = pArgs - pad;
                    memmove(pDest, pArgs, (size_t)argc * sizeof(RValue));
                    for (int k = argc; k < minArgs; ++k)
                    {
                        pDest[k].v64   = 0;
                        pDest[k].flags = 0;
                        pDest[k].kind  = VALUE_UNDEFINED;
                    }
                    argc  = minArgs;
                    pArgs = pDest;
                }

                uint8* pRetSP = NULL;
                if ((pScript->GetCode()->i_flags & ESEF_USES_ARGUMENTS_OBJECT) != 0)
                {
                    RValue argsObj;
                    CLEAR_RValue(argsObj);
                    CreateArgumentsObject(argsObj, pScriptRef, argc, pArgs, false);
                    pRetSP = DoCallScript(pScript, argc, (uint8*)pArgs, pVMExec, pLocals, argsObj.pObj);
                }
                else
                {
                    pRetSP = DoCallScript(pScript, argc, (uint8*)pArgs, pVMExec, pLocals, NULL);
                }

                if ((pLocals != NULL) && ((pScript->GetCode()->i_flags & ESEF_USES_GC_LOCAL_OBJECT) == 0))
                {
                    pVMExec->localCount = 0;
                }
                pVMExec->pSelf = pNewSelf;
                FREE_RValue(&toObj);
                return pRetSP;
            }

            if (pScriptRef->m_callCpp != NULL)
            {
                RValue res;
                res.v64   = 0;
                res.flags = 0;
                res.kind  = VALUE_UNDEFINED;

                RValue toObj;
                CLEAR_RValue(toObj);

                RValue*       pArgs    = &pStack[2];
                int           argc     = (int)(d & 0xFFFF);
                YYObjectBase* pNewSelf = NULL;

                if (pScriptRef->m_boundThis.kind == VALUE_OBJECT)
                {
                    pNewSelf = pScriptRef->m_boundThis.pObj;
                    RValue* pBoundVal = pScriptRef->FindValue("[[BoundArgs]]");
                    if ((pBoundVal != NULL) && (pBoundVal->kind == VALUE_OBJECT))
                    {
                        YYObjectBase* pArrData = pBoundVal->pObj->GetYYVar(1)->pObj;
                        int           nBound   = (int)pArrData->m_nvars;
                        if (nBound > 0)
                        {
                            RValue* pDst = &pStack[1];
                            for (int k = nBound - 1; k >= 0; --k)
                            {
                                COPY_RValue(pDst, &pArrData->yyvars[k]);
                                --pDst;
                            }
                            argc += nBound;
                            pArgs = pDst + 1;
                        }
                    }
                }
                else
                {
                    int thisKind = pThisRV->kind & MASK_KIND_RVALUE;
                    if ((thisKind == VALUE_OBJECT) || (thisKind == VALUE_PTR))
                    {
                        pNewSelf = pThisRV->pObj;
                    }
                    else
                    {
                        if (F_JS_ToObject(toObj, pThisRV) == EJSRV_TYPE_ERROR)
                        {
                            VMError(pVMExec, "could not convert rvalue of kind=%d to object", pThisRV->kind);
                        }
                        pNewSelf = toObj.pObj;
                    }
                }

                PushContextStack(NULL);
                pScriptRef->m_callCpp(res, (CInstance*)pNewSelf, (CInstance*)pVMExec->pOther, argc, pArgs);
                PopContextStack();
                FREE_RValue(&toObj);

                if (g_fDoExceptionUnwind)
                {
                    return (uint8*)pArgs;
                }

                for (int i = 0; i < argc; ++i)
                {
                    FREE_RValue(&pArgs[i]);
                }
                RValue* pRetSlot = &pArgs[argc] - 1;
                *pRetSlot = res;
                return (uint8*)pRetSlot;
            }

            JSThrowTypeError("Invalid callv target #1");
            return (uint8*)pThisRV;
        }

        if (!g_fJSIgnoreBadRefs)
        {
            JSThrowTypeError("Invalid callv target #2");
        }
        return (uint8*)pThisRV;
    }

    VMError(pVMExec, "DoCall :: Execution Engine type error");
    return pSP;
}

uint8* DoBranch(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    int newOffs    = (((int32)(d << 9)) >> 7) + pVMExec->offs - 4;
    pVMExec->offs  = newOffs;
    pVMExec->boffs = pVMExec->jt[newOffs / 4];
    return pSP;
}

uint8* DoBranchTrue(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if (*(int32*)pSP != 0)
    {
        int newOffs    = (((int32)(d << 9)) >> 7) + pVMExec->offs - 4;
        pVMExec->offs  = newOffs;
        pVMExec->boffs = pVMExec->jt[newOffs / 4];
    }
    return pSP + 4;
}

uint8* DoBranchFalse(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    if (*(int32*)pSP == 0)
    {
        int newOffs    = (((int32)(d << 9)) >> 7) + pVMExec->offs - 4;
        pVMExec->offs  = newOffs;
        pVMExec->boffs = pVMExec->jt[newOffs / 4];
    }
    return pSP + 4;
}

uint8* DoDup(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    (void)pVMExec;
    uint8 vmType = (uint8)((d >> 16) & 0xFF);

    if (((d >> 8) & 0xFF) != 0)
    {
        if (vmType == eVMT_Variable)
        {
            size_t topBytes = (size_t)(d & 0xF0);
            size_t botBytes = (size_t)(d & 0x0F) * 16;
            void*  pTmp     = alloca(topBytes);
            memcpy(pTmp, pSP, topBytes);
            memmove(pSP, pSP + topBytes, botBytes);
            memcpy(pSP + botBytes, pTmp, topBytes);
            return pSP;
        }
        if (vmType <= eVMT_String)
        {
            YYError("Argument type %d currently unhandled by DoDup swap mode", (int)vmType);
        }
        return pSP;
    }

    int count   = (int)(d & 0xFF) + 1;
    int srcOffs = (int)((d & 0xFF) & ((int16)d >> 15));

    switch (vmType)
    {
    case eVMT_Double:
    case eVMT_Long:
    {
        size_t bytes = (size_t)count * 8;
        uint8* pDst  = pSP - bytes;
        memcpy(pDst, pSP + srcOffs * 8, bytes);
        return pDst;
    }

    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
    {
        size_t bytes = (size_t)count * 4;
        uint8* pDst  = pSP - bytes;
        memcpy(pDst, pSP + srcOffs * 4, bytes);
        return pDst;
    }

    case eVMT_Variable:
    {
        RValue* pSrc = (RValue*)pSP + srcOffs;
        RValue* pDst = (RValue*)pSP - count;
        for (int i = 0; i < count; ++i)
        {
            pDst[i].kind = VALUE_UNDEFINED;
            pDst[i].ptr  = NULL;
            COPY_RValue__Post(&pDst[i], &pSrc[i]);
        }
        return (uint8*)pDst;
    }

    case eVMT_String:
    {
        const char** pSrc = (const char**)pSP + srcOffs;
        char**       pDst = (char**)pSP - count;
        for (int i = 0; i < count; ++i)
        {
            const char* s = pSrc[i];
            char* pCopy   = (char*)MemoryManager::Alloc(strlen(s) + 1, __FILE__, __LINE__, true);
            strcpy(pCopy, s);
            pDst[i] = pCopy;
        }
        return (uint8*)pDst;
    }

    default:
        return pSP;
    }
}

void AddActiveInstances(CObjectGM* pObj)
{
    SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
    for (CInstance* pInst = *it; pInst != NULL; pInst = it.Next())
    {
        if (!pInst->i_marked && !pInst->i_deactivated)
        {
            HandleInstance(pInst);
        }
    }
}

void AddChangingInstances(CObjectGM* pObj)
{
    int count = g_InstanceChangeArray.Count;
    if (count > 0)
    {
        int id = pObj->GetID();
        for (int i = 0; i < count; ++i)
        {
            CInstance* pInst = g_InstanceChangeArray.m_pArray[i];
            if ((pInst->i_objectindex == id) && !pInst->i_marked && !pInst->i_deactivated)
            {
                HandleInstance(pInst);
            }
        }
    }
}

void AddDeactivatingInstances(CObjectGM* pObj)
{
    int count = g_InstanceActivateDeactive.Count;
    if (count > 0)
    {
        int id = pObj->GetID();
        for (int i = 0; i < count; ++i)
        {
            CInstance* pInst = g_InstanceActivateDeactive.m_pArray[i];
            if ((pInst->i_objectindex == id) && !pInst->i_marked && !pInst->i_deactivated)
            {
                HandleInstance(pInst);
            }
        }
    }
}

int YYGML_NewWithIteratorEx(SWithIterator* pIterator, YYObjectBase** ppSelf, YYObjectBase** ppOther, int _objind)
{
    CObjectGM* pObj = NULL;
    for (HashNode<CObjectGM>* pNode = g_ObjectHash->m_pHashingTable[_objind & g_ObjectHash->m_HashingMask].m_pFirst;
         pNode != NULL;
         pNode = pNode->m_pNext)
    {
        if (pNode->m_ID == (uint32)_objind)
        {
            pObj = pNode->m_pObj;
            break;
        }
    }

    if (pObj == NULL)
    {
        return 0;
    }

    ClearHandledContainer();
    AddActiveInstances(pObj);
    AddChangingInstances(pObj);
    AddDeactivatingInstances(pObj);

    int count = CountInstances();
    if (count <= 0)
    {
        return 0;
    }

    YYObjectBase** ppBuf = (YYObjectBase**)MemoryManager::Alloc((size_t)count * sizeof(YYObjectBase*), __FILE__, __LINE__, true);
    pIterator->ppBufferBase = ppBuf;
    *ppOther                = pIterator->pOriginalSelf;

    YYObjectBase* pPrev = NULL;
    YYObjectBase* pLast = NULL;
    SLink* pLink = handledInstances.head;
    while (pLink != (SLink*)&handledInstances)
    {
        CInstance* pInst = (CInstance*)((char*)pLink - handledInstances.offset);
        *ppBuf++ = pPrev;
        SLink* pNext = pLink->next;
        handledInstances.Remove(pInst->m_withLink);
        pPrev = pInst;
        pLast = pInst;
        pLink = pNext;
    }
    ClearHandledContainer();

    *ppSelf              = pLast;
    pIterator->ppCurrent = ppBuf;
    return count;
}

int YYGML_NewWithIterator(SWithIterator* pIterator, YYObjectBase** ppSelf, YYObjectBase** ppOther, int _objind)
{
    pIterator->pOriginalSelf  = *ppSelf;
    pIterator->pOriginalOther = *ppOther;
    pIterator->ppBufferBase   = NULL;
    pIterator->ppCurrent      = NULL;

    switch (_objind)
    {
    case -7:
    case -5:
    case -4:
        return -1;

    case -6:
    case -1:
    {
        YYObjectBase** ppBuf = (YYObjectBase**)MemoryManager::Alloc(sizeof(YYObjectBase*), __FILE__, __LINE__, true);
        pIterator->ppBufferBase = ppBuf;
        *ppBuf                  = NULL;
        pIterator->ppCurrent    = ppBuf + 1;
        *ppOther                = pIterator->pOriginalSelf;
        return 1;
    }

    case -2:
    {
        YYObjectBase** ppBuf = (YYObjectBase**)MemoryManager::Alloc(sizeof(YYObjectBase*), __FILE__, __LINE__, true);
        pIterator->ppBufferBase = ppBuf;
        *ppBuf                  = NULL;
        pIterator->ppCurrent    = ppBuf + 1;
        *ppSelf                 = pIterator->pOriginalOther;
        *ppOther                = pIterator->pOriginalSelf;
        return 1;
    }

    case -3:
    {
        int count = 0;
        for (CInstance* pInst = Run_Room->m_Active.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
        {
            if (!pInst->i_marked && !pInst->i_deactivated)
            {
                ++count;
            }
        }
        if (count <= 0)
        {
            return 0;
        }

        YYObjectBase** ppBuf    = (YYObjectBase**)MemoryManager::Alloc((size_t)count * sizeof(YYObjectBase*), __FILE__, __LINE__, true);
        pIterator->ppBufferBase = ppBuf;
        *ppOther                = pIterator->pOriginalSelf;

        CInstance* pPrev = NULL;
        CInstance* pLast = NULL;
        for (CInstance* pInst = Run_Room->m_Active.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
        {
            if (!pInst->i_marked && !pInst->i_deactivated)
            {
                *ppBuf++ = pPrev;
                pPrev    = pInst;
                pLast    = pInst;
            }
        }
        *ppSelf              = pLast;
        pIterator->ppCurrent = ppBuf;
        return count;
    }

    default:
        if (_objind < 0)
        {
            return 0;
        }
        if (_objind <= 99999)
        {
            return YYGML_NewWithIteratorEx(pIterator, ppSelf, ppOther, _objind);
        }
        for (HashNode<CInstance>* pNode = CInstance::ms_ID2Instance.m_pHashingTable[_objind & CInstance::ms_ID2Instance.m_HashingMask].m_pFirst;
             pNode != NULL;
             pNode = pNode->m_pNext)
        {
            if (pNode->m_ID == (uint32)_objind)
            {
                CInstance* pInst = pNode->m_pObj;
                if ((pInst != NULL) && !pInst->i_marked && !pInst->i_deactivated)
                {
                    YYObjectBase** ppBuf = (YYObjectBase**)MemoryManager::Alloc(sizeof(YYObjectBase*), __FILE__, __LINE__, true);
                    pIterator->ppBufferBase = ppBuf;
                    *ppBuf                  = NULL;
                    pIterator->ppCurrent    = ppBuf + 1;
                    *ppOther                = pIterator->pOriginalSelf;
                    *ppSelf                 = pInst;
                    return 1;
                }
                return 0;
            }
        }
        return 0;
    }
}

bool YYGML_WithIteratorNext(SWithIterator* pIterator, YYObjectBase** ppSelf, YYObjectBase** ppOther)
{
    (void)ppOther;
    if (pIterator->ppBufferBase == NULL)
    {
        return false;
    }
    --pIterator->ppCurrent;
    if (*pIterator->ppCurrent == NULL)
    {
        return false;
    }
    *ppSelf = *pIterator->ppCurrent;
    return true;
}

void YYGML_DeleteWithIterator(SWithIterator* pIterator, YYObjectBase** ppSelf, YYObjectBase** ppOther)
{
    if (pIterator->ppBufferBase != NULL)
    {
        MemoryManager::Free(pIterator->ppBufferBase);
        pIterator->ppBufferBase = NULL;
    }
    *ppSelf  = pIterator->pOriginalSelf;
    *ppOther = pIterator->pOriginalOther;
}

uint8* DoPushEnv(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;

    if ((d & 0x800000) != 0)
    {
        RValue* pRV = (RValue*)pSP;
        if ((pRV->kind & MASK_KIND_RVALUE) != VALUE_OBJECT)
        {
            VMError(pVMExec, "FOo");
            return pSP + 16;
        }
        YYObjectBase*  pTarget = pRV->pObj;
        YYObjectBase** pEnv    = (YYObjectBase**)(pSP + 16);
        pEnv[-1]               = pVMExec->pSelf;
        pEnv[-2]               = pVMExec->pOther;
        pEnv[-3]               = NULL;
        pVMExec->pOther        = pVMExec->pSelf;
        pVMExec->pSelf         = pTarget;
        return (uint8*)(pEnv - 3);
    }

    int            objind = *(int32*)pSP;
    YYObjectBase** pEnv   = (YYObjectBase**)(pSP + 4);
    switch (objind)
    {
    case -7:
        VMError(pVMExec, "Cannot use local in with statement");
        return pSP + 4;

    case -5:
        VMError(pVMExec, "Cannot use global in with statement");
        return pSP + 4;

    case -6:
    case -1:
        pEnv[-1]        = pVMExec->pSelf;
        pEnv[-2]        = pVMExec->pOther;
        pEnv[-3]        = NULL;
        pVMExec->pOther = pVMExec->pSelf;
        return (uint8*)(pEnv - 3);

    case -2:
    {
        YYObjectBase* pOldSelf  = pVMExec->pSelf;
        YYObjectBase* pOldOther = pVMExec->pOther;
        pEnv[-1]                = pOldSelf;
        pEnv[-2]                = pOldOther;
        pEnv[-3]                = NULL;
        pVMExec->pSelf          = pOldOther;
        pVMExec->pOther         = pOldSelf;
        return (uint8*)(pEnv - 3);
    }

    case -4:
        pEnv[-1] = pVMExec->pSelf;
        pEnv[-2] = pVMExec->pOther;
        pEnv[-3] = NULL;
        {
            int newOffs    = (((int32)(d << 9)) >> 7) + pVMExec->offs - 4;
            pVMExec->offs  = newOffs;
            pVMExec->boffs = pVMExec->jt[newOffs / 4];
        }
        return (uint8*)(pEnv - 3);

    case -3:
    {
        pEnv[-1]        = pVMExec->pSelf;
        pEnv[-2]        = pVMExec->pOther;
        pVMExec->pOther = pVMExec->pSelf;

        int        count = 0;
        CInstance* pLast = NULL;
        for (CInstance* pInst = Run_Room->m_Active.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
        {
            if (!pInst->i_marked && !pInst->i_deactivated)
            {
                pVMExec->pSelf = pLast;
                ++count;
                pLast = pInst;
            }
        }

        if (count >= 3)
        {
            CInstance** ppBuf = (CInstance**)MemoryManager::Alloc((size_t)count * sizeof(CInstance*), __FILE__, __LINE__, true);
            CInstance** ppCur = ppBuf;
            CInstance*  pPrev = NULL;
            for (CInstance* pInst = Run_Room->m_Active.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
            {
                if (!pInst->i_marked && !pInst->i_deactivated)
                {
                    *ppCur++       = pPrev;
                    pVMExec->pSelf = pInst;
                    pPrev          = pInst;
                }
            }
            pEnv[-3] = (YYObjectBase*)ppBuf;
            pEnv[-4] = (YYObjectBase*)ppCur;
            pEnv[-5] = (YYObjectBase*)(intptr_t)-1;
            return (uint8*)(pEnv - 5);
        }
        if (count == 2)
        {
            pEnv[-3] = NULL;
            pEnv[-4] = pLast;
            return (uint8*)(pEnv - 4);
        }
        if (count == 1)
        {
            pEnv[-3]       = NULL;
            pVMExec->pSelf = pLast;
            return (uint8*)(pEnv - 3);
        }

        pEnv[-3] = NULL;
        {
            int newOffs    = (((int32)(d << 9)) >> 7) + pVMExec->offs - 4;
            pVMExec->offs  = newOffs;
            pVMExec->boffs = pVMExec->jt[newOffs / 4];
        }
        return (uint8*)(pEnv - 3);
    }

    default:
    {
        YYObjectBase* pOldSelf = pVMExec->pSelf;
        pEnv[-1]               = pOldSelf;
        pEnv[-2]               = pVMExec->pOther;

        if (objind >= 0)
        {
            if (objind > 99999)
            {
                for (HashNode<CInstance>* pNode = CInstance::ms_ID2Instance.m_pHashingTable[objind & CInstance::ms_ID2Instance.m_HashingMask].m_pFirst;
                     pNode != NULL;
                     pNode = pNode->m_pNext)
                {
                    if (pNode->m_ID == (uint32)objind)
                    {
                        CInstance* pInst = pNode->m_pObj;
                        if ((pInst != NULL) && !pInst->i_marked && !pInst->i_deactivated)
                        {
                            pEnv[-3]        = NULL;
                            pVMExec->pSelf  = pInst;
                            pVMExec->pOther = pOldSelf;
                            return (uint8*)(pEnv - 3);
                        }
                        break;
                    }
                }
            }
            else
            {
                pVMExec->pOther = pOldSelf;
                CObjectGM* pObj = NULL;
                for (HashNode<CObjectGM>* pNode = g_ObjectHash->m_pHashingTable[objind & g_ObjectHash->m_HashingMask].m_pFirst;
                     pNode != NULL;
                     pNode = pNode->m_pNext)
                {
                    if (pNode->m_ID == (uint32)objind)
                    {
                        pObj = pNode->m_pObj;
                        break;
                    }
                }

                if (pObj != NULL)
                {
                    int        count = 0;
                    CInstance* pLast = NULL;

                    SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
                    for (CInstance* pInst = *it; pInst != NULL; pInst = it.Next())
                    {
                        if (!pInst->i_marked && !pInst->i_deactivated)
                        {
                            HandleInstance(pInst);
                            pVMExec->pSelf = pLast;
                            ++count;
                            pLast = pInst;
                        }
                    }

                    int objID = pObj->GetID();
                    for (int i = 0; i < g_InstanceChangeArray.Count; ++i)
                    {
                        CInstance* pInst = g_InstanceChangeArray.m_pArray[i];
                        if ((pInst->i_objectindex == objID) && !pInst->i_marked && !pInst->i_deactivated)
                        {
                            bool bAlready = InstanceHandled(pInst);
                            HandleInstance(pInst);
                            if (!bAlready)
                            {
                                pVMExec->pSelf = pLast;
                                ++count;
                                pLast = pInst;
                            }
                        }
                    }

                    for (int i = 0; i < g_InstanceActivateDeactive.Count; ++i)
                    {
                        CInstance* pInst = g_InstanceActivateDeactive.m_pArray[i];
                        if ((pInst->i_objectindex == objID) && !pInst->i_marked && !pInst->i_deactivated)
                        {
                            bool bAlready = InstanceHandled(pInst);
                            HandleInstance(pInst);
                            if (!bAlready)
                            {
                                pVMExec->pSelf = pLast;
                                ++count;
                                pLast = pInst;
                            }
                        }
                    }

                    uint8* pRetSP = NULL;
                    if (count >= 3)
                    {
                        CInstance** ppBuf = (CInstance**)MemoryManager::Alloc((size_t)count * sizeof(CInstance*), __FILE__, __LINE__, true);
                        CInstance** ppCur = ppBuf;
                        CInstance*  pPrev = NULL;
                        SLink* pLink = handledInstances.head;
                        while (pLink != (SLink*)&handledInstances)
                        {
                            CInstance* pInst = (CInstance*)((char*)pLink - handledInstances.offset);
                            *ppCur++         = pPrev;
                            pVMExec->pSelf   = pInst;
                            SLink* pNext     = pLink->next;
                            handledInstances.Remove(pInst->m_withLink);
                            pPrev = pInst;
                            pLink = pNext;
                        }
                        pEnv[-3] = (YYObjectBase*)ppBuf;
                        pEnv[-4] = (YYObjectBase*)ppCur;
                        pEnv[-5] = (YYObjectBase*)(intptr_t)-1;
                        pRetSP   = (uint8*)(pEnv - 5);
                    }
                    else if (count == 2)
                    {
                        pEnv[-3] = NULL;
                        pEnv[-4] = pLast;
                        pRetSP   = (uint8*)(pEnv - 4);
                    }
                    else if (count == 1)
                    {
                        pEnv[-3]       = NULL;
                        pVMExec->pSelf = pLast;
                        pRetSP         = (uint8*)(pEnv - 3);
                    }
                    else
                    {
                        pEnv[-3]       = NULL;
                        int newOffs    = (((int32)(d << 9)) >> 7) + pVMExec->offs - 4;
                        pVMExec->offs  = newOffs;
                        pVMExec->boffs = pVMExec->jt[newOffs / 4];
                        pRetSP         = (uint8*)(pEnv - 3);
                    }

                    ClearHandledContainer();
                    return pRetSP;
                }
            }
        }

        pEnv[-3] = NULL;
        {
            int newOffs    = (((int32)(d << 9)) >> 7) + pVMExec->offs - 4;
            pVMExec->offs  = newOffs;
            pVMExec->boffs = pVMExec->jt[newOffs / 4];
        }
        return (uint8*)(pEnv - 3);
    }
    }
}

uint8* DoPopEnv(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    YYObjectBase** pCur  = (YYObjectBase**)pSP;
    YYObjectBase*  pNext = pCur[0];

    if ((d & 0xFF0000) == 0xF00000)
    {
        if (pNext == (YYObjectBase*)(intptr_t)-1)
        {
            MemoryManager::Free((void*)pCur[2]);
            pCur += 3;
        }
        else
        {
            while (true)
            {
                ++pCur;
                if (pNext == NULL)
                {
                    break;
                }
                pNext = pCur[0];
            }
        }
        pVMExec->pOther = pCur[0];
        pVMExec->pSelf  = pCur[1];
        return (uint8*)(pCur + 2);
    }

    if (pNext == (YYObjectBase*)(intptr_t)-1)
    {
        YYObjectBase** ppCur = (YYObjectBase**)pCur[1] - 1;
        void*          pBase = (void*)pCur[2];
        pCur[1]              = (YYObjectBase*)ppCur;
        pNext                = *ppCur;
        if (pNext == NULL)
        {
            MemoryManager::Free(pBase);
            pCur += 3;
            pVMExec->pOther = pCur[0];
            pVMExec->pSelf  = pCur[1];
            return (uint8*)(pCur + 2);
        }
    }
    else
    {
        ++pCur;
        if (pNext == NULL)
        {
            pVMExec->pOther = pCur[0];
            pVMExec->pSelf  = pCur[1];
            return (uint8*)(pCur + 2);
        }
    }

    pVMExec->pSelf = pNext;
    int newOffs    = (((int32)(d << 9)) >> 7) + pVMExec->offs - 4;
    pVMExec->offs  = newOffs;
    pVMExec->boffs = pVMExec->jt[newOffs / 4];
    return (uint8*)pCur;
}

uint8* DoRet(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)pParam;
    ++g_retCount;

    if (pVMExec->retCount == 0)
    {
        pVMExec->offs  = pVMExec->bufferSize;
        pVMExec->boffs = (pVMExec->jt != NULL) ? pVMExec->jt[pVMExec->bufferSize / 4] : 0;
        return pSP;
    }

    uint8* pSrc     = pSP;
    size_t retBytes = 0;
    switch ((d >> 16) & 0xFF)
    {
    case eVMT_Double:
    case eVMT_Long:
        retBytes = 8;
        break;
    case eVMT_Float:
    case eVMT_Int:
    case eVMT_Bool:
        retBytes = 4;
        break;
    case eVMT_String:
        retBytes = sizeof(RefString*);
        break;
    case eVMT_Variable:
        retBytes = 16;
        break;
    case eVMT_Error:
        pSrc -= 16;
        ((RValue*)pSrc)->v64  = 0;
        ((RValue*)pSrc)->kind = VALUE_UNDEFINED;
        retBytes = 16;
        break;
    default:
        break;
    }

    --pVMExec->retCount;
    if (g_bProfile)
    {
        g_Profiler.Pop();
    }

    VMCall*   pFrame  = (VMCall*)pVMExec->pBP;
    VMBuffer* pBuffer = pFrame->pBuffer;
    if (pBuffer == NULL)
    {
        return pVMExec->pBP + sizeof(VMCall);
    }

    pVMExec->pSelf      = pFrame->pSelf;
    pVMExec->pOther     = pFrame->pOther;
    pVMExec->offs       = pFrame->offs;
    pVMExec->pBuffer    = pBuffer;
    pVMExec->pDebugInfo = pFrame->pDebugInfo;
    pVMExec->pScript    = pFrame->pScript;
    pVMExec->pName      = pFrame->pName;
    pVMExec->line       = pFrame->line;
    pVMExec->pBP        = (pFrame->pBP >= 0) ? (pVMExec->pStack + pVMExec->stackSize - pFrame->pBP) : NULL;

    if (pVMExec->localCount == 0)
    {
        YYObjectBase::Free(pVMExec->pLocals);
        pBuffer = pVMExec->pBuffer;
    }

    pVMExec->pLocals    = pFrame->pLocals;
    pVMExec->localCount = pFrame->localCount;
    pVMExec->pCode      = pBuffer->m_pBuffer;
    pVMExec->bufferSize = pBuffer->m_size;
    pBuffer->convertBuffer();
    pVMExec->buff       = pBuffer->m_pConvertedBuffer;
    pVMExec->jt         = pVMExec->pBuffer->m_pJumpBuffer;
    pVMExec->boffs      = pVMExec->jt[pVMExec->offs / 4];

    if (pFrame->pTry != NULL)
    {
        delete pFrame->pTry;
    }

    int oldArgc = g_ArgumentCount;
    for (int i = 0; i < oldArgc; ++i)
    {
        FREE_RValue(&Argument[i]);
    }

    Argument        = (RValue*)(pVMExec->pStack + pVMExec->stackSize - pFrame->args);
    g_ArgumentCount = pFrame->argumentCount;

    uint8* pDst = (uint8*)pFrame + sizeof(VMCall) + oldArgc * 16 - 16;
    memcpy(pDst, pSrc, retBytes);
    return pDst;
}

uint8* PerformReturn(uint8* pSP, VMExec* pVMExec)
{
    (void)pSP;
    ++g_retCount;
    if (g_bProfile)
    {
        g_Profiler.Pop();
    }

    VMCall* pFrame = (VMCall*)pVMExec->pBP;
    --pVMExec->retCount;
    VMBuffer* pBuffer = pFrame->pBuffer;
    if (pBuffer == NULL)
    {
        return (uint8*)pFrame + sizeof(VMCall);
    }

    pVMExec->pSelf      = pFrame->pSelf;
    pVMExec->pOther     = pFrame->pOther;
    pVMExec->offs       = pFrame->offs;
    pVMExec->pBuffer    = pBuffer;
    pVMExec->pDebugInfo = pFrame->pDebugInfo;
    pVMExec->pScript    = pFrame->pScript;
    pVMExec->pName      = pFrame->pName;
    pVMExec->line       = pFrame->line;
    pVMExec->pBP        = (pFrame->pBP >= 0) ? (pVMExec->pStack + pVMExec->stackSize - pFrame->pBP) : NULL;
    pVMExec->pCode      = pBuffer->m_pBuffer;
    pVMExec->bufferSize = pBuffer->m_size;

    if (pVMExec->localCount == 0)
    {
        YYObjectBase::Free(pVMExec->pLocals);
        pBuffer = pVMExec->pBuffer;
    }

    pVMExec->pLocals    = pFrame->pLocals;
    pVMExec->localCount = pFrame->localCount;
    pBuffer->convertBuffer();
    pVMExec->buff       = pBuffer->m_pConvertedBuffer;
    pVMExec->jt         = pVMExec->pBuffer->m_pJumpBuffer;
    pVMExec->boffs      = pVMExec->jt[pVMExec->offs / 4];

    if (pFrame->pTry != NULL)
    {
        delete pFrame->pTry;
    }

    int oldArgc = g_ArgumentCount;
    for (int i = 0; i < oldArgc; ++i)
    {
        FREE_RValue(&Argument[i]);
    }

    Argument        = (RValue*)(pVMExec->pStack + pVMExec->stackSize - pFrame->args);
    g_ArgumentCount = pFrame->argumentCount;
    return (uint8*)pFrame + sizeof(VMCall) + oldArgc * 16;
}

uint8* DoExit(uint32 d, uint8* pSP, const uint8* pParam, VMExec* pVMExec)
{
    (void)d;
    (void)pParam;
    if (pVMExec->retCount <= 0)
    {
        pVMExec->offs  = pVMExec->bufferSize;
        pVMExec->boffs = (pVMExec->jt != NULL) ? pVMExec->jt[pVMExec->bufferSize / 4] : 0;
        return pSP;
    }

    uint8* pNewSP = PerformReturn(pSP, pVMExec);
    pNewSP -= 16;
    ((RValue*)pNewSP)->kind = VALUE_REAL;
    ((RValue*)pNewSP)->v64  = 0;
    return pNewSP;
}

uint8* DoBreak(uint32 d, uint8 arg, uint8* pSP, const uint8* pParam, VMExec* pVMExec, bool _do_offset)
{
    (void)arg;
    (void)pParam;

    uint16 breakCode = (uint16)(d & 0xFFFF);
    if (breakCode == 0xFFFF)
    {
        int32 idx = *(int32*)pSP;
        if (idx < 0)
        {
            VMError(pVMExec, "Array index must be positive");
        }
        else if (idx >= VARIABLE_ARRAY_MAX_DIMENSION)
        {
            VMError(pVMExec, "Array index must be < %d", VARIABLE_ARRAY_MAX_DIMENSION);
        }
        return pSP;
    }

    if (breakCode != 0)
    {
        return pSP;
    }

    bool bShouldBreak = true;
    if (g_isZeus)
    {
        uint32* pCurAddr = (uint32*)&pVMExec->pCode[pVMExec->offs - 4];
        VMBreakpoint* pBP = NULL;
        for (int i = 0; i < 255; ++i)
        {
            if (VM::m_breakpoints[i].pVMAddress == pCurAddr)
            {
                pBP = &VM::m_breakpoints[i];
                break;
            }
        }
        if ((pBP != NULL) && (pBP->vmBufCondition != NULL))
        {
            Buffer_Standard* pCondBuf = new Buffer_Standard(pBP->vmBufCondition, (int)pBP->vmBufSize, eBuffer_Format_Fast, 1, false);
            RValue condRes = Debug_ExecuteBreakCondition(pCondBuf);
            if (Code_Error_Occured)
            {
                Code_Error_Occured = false;
            }
            else
            {
                Code_Error_Occured = false;
                if (condRes.val <= 0.5)
                {
                    bShouldBreak = false;
                }
            }
        }
    }

    if (bShouldBreak)
    {
        g_Profiler.Pause(true);
    }

    if (_do_offset)
    {
        pVMExec->offs -= 4;
    }

    VM::ClearBreakpointsFromMemory();

    if ((g_pServer != NULL) && bShouldBreak)
    {
        DebuggerMessageLoop();
    }

    const uint8* pCode    = pVMExec->pCode;
    int          offs     = pVMExec->offs;
    uint32       origInst = *(const uint32*)&pCode[offs];
    pVMExec->offs         = offs + 4;
    const uint8* pInstParam = &pCode[offs + 4];
    g_pCurrentExec        = pVMExec;

    if ((origInst & 0x40000000) != 0)
    {
        pVMExec->offs += g_paramSize[(origInst >> 16) & 0xF];
    }

    uint8* pNewSP = g_instructions[(origInst >> 24) & 0x1F](origInst, pSP, pInstParam, pVMExec);
    g_pCurrentExec = pVMExec;

    VM::WriteBreakpointsToMemory();
    return pNewSP;
}

// ============================================================================
// VM Execution Loops, Lifecycle & Breakpoint Management
// ============================================================================

void VM::Exec(
    CCode*        _pCCode,
    YYObjectBase* _pSelf,
    YYObjectBase* _pOther,
    RValue*       _pVal,
    YYObjectBase* _pLocals,
    int           _argc,
    RValue*       _pArgs,
    int           flags,
    YYObjectBase* argumentsObject)
{
    (void)flags;

    static bool initDone = false;
    if (!initDone)
    {
        stackPages.Init();
        initDone = true;
    }

    const char* _pName      = _pCCode->i_pName;
    VMBuffer*   _pCode      = _pCCode->i_pVM;
    VMBuffer*   _pDebugInfo = _pCCode->i_pVMDebugInfo;
    const char* _pScript    = _pCCode->i_pCode;
    int         _numLocals  = g_nLocalVariables;

    if (g_fVMTrace)
    {
        dbg_csol.Output("script = %s\n", _pName);
    }
    if (g_fVMDisasm)
    {
        VM::Disasm(_pName, _pCode, dbg_csol);
    }

    VMExec exec;
    exec.pSelf      = _pSelf;
    exec.pOther     = _pOther;
    exec.stackSize  = 16384;
    exec.pStack     = (uint8*)stackPages.Alloc();
    exec.pCode      = _pCode->m_pBuffer;
    exec.pBuffer    = _pCode;
    exec.bufferSize = _pCode->m_size;
    exec.pDebugInfo = _pDebugInfo;
    exec.pScript    = _pScript;
    exec.pName      = _pName;

    int argSize = _argc * (int)sizeof(RValue);
    uint8* pSP  = exec.pStack + exec.stackSize - 16 - argSize;
    memcpy(pSP, _pArgs, (size_t)argSize);

    int     prevArgumentCount = g_ArgumentCount;
    RValue* prevArguments     = Argument;
    g_ArgumentCount           = _argc;
    Argument                  = (RValue*)pSP;

    exec.pArgs         = (RValue*)pSP;
    exec.argumentCount = _argc;
    exec.pBP           = pSP - sizeof(VMCall);
    memset(exec.pBP, 0, sizeof(VMCall));
    ((VMCall*)exec.pBP)->pBP = -1;

    exec.offs     = _pCCode->i_offset;
    exec.retCount = 0;

    if (g_pCurrentExec != NULL)
    {
        g_pCurrentExec->pPrev = &exec;
    }
    exec.pNext     = g_pCurrentExec;
    exec.pPrev     = NULL;
    g_pCurrentExec = &exec;

    exec.pBuffer->convertBuffer();
    exec.buff = exec.pBuffer->m_pConvertedBuffer;
    exec.jt   = exec.pBuffer->m_pJumpBuffer;

    if (_pLocals != NULL)
    {
        exec.pLocals    = _pLocals;
        exec.localCount = 1;
    }
    else
    {
        YYObjectBase* pLoc = YYObjectBase::Alloc((uint32)_numLocals, VALUE_UNSET, false);
        pLoc->m_class       = "Locals";
        pLoc->m_pPrevObject = NULL;
        exec.pLocals        = pLoc;
        exec.localCount     = 0;
    }

    if (g_fJSGarbageCollection)
    {
        PushContextStack(exec.pLocals);
        RValue* pSlot0 = exec.pLocals->GetYYVar(0);
        switch (pSlot0->kind & MASK_KIND_RVALUE)
        {
        case VALUE_ARRAY:
            FREE_RValue(pSlot0);
            break;
        case VALUE_STRING:
            if (pSlot0->pRefString != NULL)
            {
                pSlot0->pRefString->dec();
            }
            pSlot0->pRefString = NULL;
            break;
        default:
            break;
        }
        pSlot0->kind  = VALUE_OBJECT;
        pSlot0->flags = ERV_Enumerable | ERV_Writable;
        pSlot0->pObj  = argumentsObject;
        if (argumentsObject != NULL)
        {
            DeterminePotentialRoot(GetContextStackTop(), argumentsObject);
        }
        PopContextStack();
    }

    if (g_pServer != NULL)
    {
        VM::ExecDebug(exec, _pVal, false);
    }
    else
    {
        VM::ExecRelease(exec, _pVal);
    }

    if (exec.pNext != NULL)
    {
        exec.pNext->pPrev = NULL;
    }
    g_pCurrentExec  = exec.pNext;
    g_ArgumentCount = prevArgumentCount;
    Argument        = prevArguments;

    if ((exec.localCount == 0) && (exec.pLocals != NULL))
    {
        YYObjectBase::Free(exec.pLocals);
    }
}

void VM::ExecRelease(VMExec& exec, RValue* _pVal)
{
    ++g_execCount;
    uint8* pSP       = exec.pBP;
    int    prevcount = g_ArgumentCount;
    g_pCurrentExec   = &exec;

    while (true)
    {
        int offs   = exec.offs;
        int boffs  = exec.jt[offs / 4];
        exec.boffs = boffs + 1;

        if (offs < exec.bufferSize)
        {
            PFUNC_DoInstruction pFunc = (PFUNC_DoInstruction)exec.buff[boffs];
            do
            {
                exec.prevoffs        = offs;
                uint32       d       = *(const uint32*)&exec.pCode[offs];
                const uint8* pParam  = &exec.pCode[offs + 4];
                int          size    = 4;
                if ((d & 0x40000000) != 0)
                {
                    size += g_paramSize[(d >> 16) & 0xF];
                }
                exec.offs = offs + size;

                pSP = pFunc(d, pSP, pParam, &exec);

                int nextBoffs = exec.boffs;
                exec.boffs    = nextBoffs + 1;
                pFunc         = (PFUNC_DoInstruction)exec.buff[nextBoffs];

                if (g_fDoExceptionUnwind)
                {
                    if (g_pCurrentExec != g_caughtExec)
                    {
                        break;
                    }
                    pSP = g_pExceptionSP - 16;
                    *(RValue*)pSP = g_exceptionVar;
                    g_fDoExceptionUnwind = false;
                }
                offs = exec.offs;
            }
            while (offs < exec.bufferSize);
        }

        if (exec.retCount <= 0)
        {
            break;
        }

        uint8* pRet = PerformReturn(pSP, &exec);
        pSP = pRet - 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->v64  = 0;
    }

    g_ArgumentCount = prevcount;
    if ((_pVal != NULL) && (pSP < exec.pBP))
    {
        *_pVal = *(RValue*)pSP;
    }

    bool bInBucket = false;
    for (CBucket<32768, 1048576, false>::Page* pPage = stackPages.m_pages; pPage != NULL; pPage = pPage->m_next)
    {
        if ((exec.pStack >= pPage->m_data) && (exec.pStack < pPage->m_data + 0x100000))
        {
            CBucket<32768, 1048576, false>::Entry* pEntry = (CBucket<32768, 1048576, false>::Entry*)exec.pStack;
            pEntry->m_next        = stackPages.m_freelist;
            stackPages.m_freelist = pEntry;
            ++stackPages.m_numFree;
            --stackPages.m_numAllocs;
            bInBucket = true;
            break;
        }
    }
    if (!bInBucket)
    {
        MemoryManager::Free(exec.pStack);
    }

    if ((exec.localCount == 0) && (exec.pLocals != NULL))
    {
        YYObjectBase::Free(exec.pLocals);
        exec.pLocals = NULL;
    }
}

void VM::ExecDebug(VMExec& exec, RValue* _pVal, bool freeLocals)
{
    ++g_execCount;
    uint8* pSP       = exec.pBP;
    int    prevcount = g_ArgumentCount;

    while (true)
    {
        while (true)
        {
            int offs = exec.offs;
            if (offs >= exec.bufferSize)
            {
                break;
            }

            exec.prevoffs       = offs;
            const uint8* pCode  = exec.pCode;
            uint32       d      = *(const uint32*)&pCode[offs];
            exec.offs           = offs + 4;
            const uint8* pParam = &pCode[offs + 4];

            if (g_pServer != NULL)
            {
                if (g_DebugStepType >= 0)
                {
                    VMDebugInfo* pInfo = VM::DebugInfo(exec.pDebugInfo, exec.offs);
                    int          line  = VM::DebugLineNumber(pInfo, exec.pScript, NULL);

                    int depth = 0;
                    for (VMExec* pCur = g_pCurrentExec; pCur != NULL; pCur = pCur->pNext)
                    {
                        depth += pCur->retCount + 1;
                    }

                    if ((exec.pScript != NULL) &&
                        ((g_SingleStepCurrentScript != exec.pScript) || (line != g_SingleStepCurrentLine)))
                    {
                        if (g_DebugStepType == 0)
                        {
                            g_DoSingleStep = true;
                        }
                        else if (g_DebugStepType == 2)
                        {
                            if ((g_SingleStepCurrentScript != exec.pScript) && (depth <= g_SingleStepRetCount))
                            {
                                g_DoSingleStep = true;
                            }
                        }
                        else if (depth <= g_SingleStepRetCount)
                        {
                            g_DoSingleStep = true;
                        }
                    }
                }

                if (g_DoSingleStep)
                {
                    g_DoSingleStep  = false;
                    g_DebugStepType = -1;
                    d               = 0xFF0F0000U;
                }
            }

            g_pCurrentExec = &exec;
            if ((d & 0x40000000) != 0)
            {
                exec.offs += g_paramSize[(d >> 16) & 0xF];
            }

            pSP = g_instructions[(d >> 24) & 0x1F](d, pSP, pParam, &exec);
            g_pCurrentExec = &exec;

            if (g_fDoExceptionUnwind)
            {
                if (g_caughtExec != &exec)
                {
                    break;
                }
                pSP = g_pExceptionSP - 16;
                *(RValue*)pSP = g_exceptionVar;
                g_fDoExceptionUnwind = false;
            }
        }

        if (exec.retCount <= 0)
        {
            break;
        }

        uint8* pRet = PerformReturn(pSP, &exec);
        pSP = pRet - 16;
        ((RValue*)pSP)->kind = VALUE_REAL;
        ((RValue*)pSP)->v64  = 0;
    }

    g_ArgumentCount = prevcount;
    if ((_pVal != NULL) && (pSP < exec.pBP))
    {
        *_pVal = *(RValue*)pSP;
    }

    bool bInBucket = false;
    for (CBucket<32768, 1048576, false>::Page* pPage = stackPages.m_pages; pPage != NULL; pPage = pPage->m_next)
    {
        if ((exec.pStack >= pPage->m_data) && (exec.pStack < pPage->m_data + 0x100000))
        {
            CBucket<32768, 1048576, false>::Entry* pEntry = (CBucket<32768, 1048576, false>::Entry*)exec.pStack;
            pEntry->m_next        = stackPages.m_freelist;
            stackPages.m_freelist = pEntry;
            ++stackPages.m_numFree;
            --stackPages.m_numAllocs;
            bInBucket = true;
            break;
        }
    }
    if (!bInBucket)
    {
        MemoryManager::Free(exec.pStack);
    }

    if (freeLocals && (exec.localCount > 0) && (exec.pLocals != NULL))
    {
        YYObjectBase::Free(exec.pLocals);
        exec.pLocals = NULL;
    }
}

void VM::Quit()
{
}

void VM::Init()
{
    for (int i = 0; i < 256; ++i)
    {
        m_breakpoints[i].pVMAddress  = (unsigned int*)-1;
        m_breakpoints[i].Instruction = 0;
    }
    g_InstructionCount = 0;
}

void VM::ResetBreakpoints()
{
    for (int i = 0; i < 256; ++i)
    {
        m_breakpoints[i].pVMAddress  = (unsigned int*)-1;
        m_breakpoints[i].Instruction = 0;
    }
}

void VM::SetBreakpoint(unsigned int* _pAddress, uint32 _vmBufSize, uint8* _vmBuffer)
{
    for (int i = 0; i < 255; ++i)
    {
        if (m_breakpoints[i].pVMAddress == _pAddress)
        {
            return;
        }
    }
    for (int i = 0; i < 255; ++i)
    {
        if (m_breakpoints[i].pVMAddress == (unsigned int*)-1)
        {
            m_breakpoints[i].pVMAddress     = _pAddress;
            m_breakpoints[i].vmBufSize      = _vmBufSize;
            m_breakpoints[i].vmBufCondition = _vmBuffer;
            m_breakpoints[i].Instruction    = *_pAddress;
            return;
        }
    }
}

void VM::ClearBreakpoint(unsigned int* _pAddress)
{
    for (int i = 0; i < 255; ++i)
    {
        if (m_breakpoints[i].pVMAddress == _pAddress)
        {
            m_breakpoints[i].pVMAddress  = (unsigned int*)-1;
            m_breakpoints[i].Instruction = 0;
            return;
        }
    }
}

VMBreakpoint* VM::GetBreakpoint(unsigned int* _pAddress)
{
    for (int i = 0; i < 255; ++i)
    {
        if (m_breakpoints[i].pVMAddress == _pAddress)
        {
            return &m_breakpoints[i];
        }
    }
    return NULL;
}

void VM::ClearBreakpointsFromMemory()
{
    for (int i = 255; i >= 0; --i)
    {
        if (m_breakpoints[i].pVMAddress != (unsigned int*)-1)
        {
            *m_breakpoints[i].pVMAddress = m_breakpoints[i].Instruction;
        }
    }
}

void VM::WriteBreakpointsToMemory()
{
    for (int i = 0; i < 256; ++i)
    {
        if (m_breakpoints[i].pVMAddress != (unsigned int*)-1)
        {
            *m_breakpoints[i].pVMAddress = 0xFFFF0000U;
        }
    }
}

// ============================================================================
// Live Debugger Inspection & Data-Structure Serialization / Poking
// ============================================================================

void VM::WriteRValueToBuffer(RValue* pValue, Buffer_Standard* _pBuffer)
{
    uint32 kind = pValue->kind;
    _pBuffer->Write(kind);

    switch (kind & 0x0FFFFFFFU)
    {
    case VALUE_REAL:
    case VALUE_BOOL:
        _pBuffer->Write(pValue->val);
        break;

    case VALUE_STRING:
    {
        const char* pStr = NULL;
        if (((kind & MASK_KIND_RVALUE) == VALUE_STRING) && (pValue->pRefString != NULL))
        {
            pStr = pValue->pRefString->m_thing;
        }
        WriteString(_pBuffer, pStr);
        break;
    }

    case VALUE_ARRAY:
    case VALUE_PTR:
    case VALUE_OBJECT:
        _pBuffer->Write((uint64)(uintptr_t)pValue->ptr);
        break;

    case VALUE_INT32:
        _pBuffer->Write(pValue->v32);
        break;

    case VALUE_INT64:
        _pBuffer->Write((uint64)pValue->v64);
        break;

    default:
        break;
    }
}

void VM::GetLocalVariables(Buffer_Standard* _pBuffer, YYObjectBase* pLocalObject, bool _bGetData, int offset)
{
    (void)offset;
    int pos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    if ((pLocalObject == NULL) || (pLocalObject->m_yyvarsMap == NULL) || !_bGetData)
    {
        return;
    }

    uint32 total = 0;
    CHashMap<int, RValue*, 3>* pMap = pLocalObject->m_yyvarsMap;
    int numUsed = pMap->Count();
    for (int i = 0; i < numUsed; ++i)
    {
        int      key  = 0;
        RValue** ppRV = pMap->GetNthElement(i, &key);
        RValue*  rv   = (ppRV != NULL) ? *ppRV : NULL;
        _pBuffer->Write((int32)key);
        VM::WriteRValueToBuffer(rv, _pBuffer);
        ++total;
        pMap    = pLocalObject->m_yyvarsMap;
        numUsed = pMap->Count();
    }

    int endpos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, pos);
    _pBuffer->Write(total);
    _pBuffer->Seek(eBuffer_Start, endpos);
}

void VM::GetInstanceVariables(Buffer_Standard* _pBuffer, YYObjectBase* O, bool _bGetData, int offset, int num_vars)
{
    (void)num_vars;
    int pos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    if ((O == NULL) || !_bGetData || (O->m_yyvarsMap == NULL))
    {
        return;
    }

    CHashMap<int, RValue*, 3>* pMap = O->m_yyvarsMap;
    int    max   = pMap->Count();
    uint32 total = 0;

    for (int i = 0; i < max; ++i)
    {
        int      key  = 0;
        RValue** ppRV = pMap->GetNthElement(i, &key);
        if (ppRV != NULL)
        {
            RValue* rv = *ppRV;
            if ((rv->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
            {
                _pBuffer->Write((int32)(key + offset));
                VM::WriteRValueToBuffer(rv, _pBuffer);
                ++total;
            }
        }
        pMap = O->m_yyvarsMap;
    }

    int endpos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, pos);
    _pBuffer->Write(total);
    _pBuffer->Seek(eBuffer_Start, endpos);
}

void VM::GetObjectBaseVariables(Buffer_Standard* _pBuffer, YYObjectBase* O, bool _bGetData)
{
    int pos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    if ((O == NULL) || !_bGetData)
    {
        return;
    }

    YYObject_PropertyNameIterator piter(O, 0);
    piter.m_includeInternals = true;

    RValue P;
    uint32 total = 0;
    while (piter.Next(&P))
    {
        RValue descObj;
        descObj.kind = VALUE_UNDEFINED;
        JS_GetOwnProperty(O, &descObj, P.pRefString->m_thing);
        WriteString(_pBuffer, P.pRefString->m_thing);
        VM::WriteRValueToBuffer(&descObj, _pBuffer);
        ++total;
    }

    int endpos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, pos);
    _pBuffer->Write(total);
    _pBuffer->Seek(eBuffer_Start, endpos);
}

void VM::GetGlobalVariables(Buffer_Standard* _pBuffer, bool _bGetData)
{
    int pos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    if ((g_pGlobal == NULL) || !_bGetData || (g_pGlobal->m_yyvarsMap == NULL))
    {
        return;
    }

    uint32 total = 0;
    CHashMap<int, RValue*, 3>::CHashMapElementIterator it = g_pGlobal->m_yyvarsMap->get_iterator();
    int      key  = 0;
    RValue** ppRV = NULL;
    while ((ppRV = g_pGlobal->m_yyvarsMap->iteratorGetNext(it, &key)) != NULL)
    {
        RValue* rv = *ppRV;
        if ((rv->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
        {
            _pBuffer->Write((int32)key);
            if (g_isZeus)
            {
                if (DebuggerNeedsGlobalName(key))
                {
                    const char* pName = (key < g_VarNamesGlobal.Length) ? (const char*)g_VarNamesGlobal.Array[key] : NULL;
                    WriteString(_pBuffer, pName);
                    dbg_csol.Output("Sending global name: varind:%d name:%s\n", key, pName);
                }
                else
                {
                    _pBuffer->Write((uint32)0);
                }
            }
            VM::WriteRValueToBuffer(rv, _pBuffer);
            ++total;
        }
    }

    int endpos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, pos);
    _pBuffer->Write(total);
    _pBuffer->Seek(eBuffer_Start, endpos);
}

void VM::WriteRenderStates(Buffer_Standard* _pBuffer, bool _bWrite)
{
    if (_bWrite)
    {
        _pBuffer->Write((uint32)37);
        g_States.WriteStatesToBuffer(_pBuffer);
        _pBuffer->Write((uint32)Draw_Color);
        _pBuffer->Write((uint32)Draw_Alpha);
        _pBuffer->Write((uint32)(GR_3DMode ? 1 : 0));
    }
    else
    {
        _pBuffer->Write((uint32)0);
    }
}

void VM::WriteInstanceBuiltInVariables(Buffer_Standard* _pBuffer, CInstance* _pInst)
{
    _pBuffer->Write((uint32)_pInst->i_id);
    _pBuffer->Write((uint32)_pInst->i_objectindex);
    _pBuffer->Write(_pInst->i_x);
    _pBuffer->Write(_pInst->i_y);
    _pBuffer->Write(_pInst->i_direction);
    _pBuffer->Write(_pInst->i_friction);
    _pBuffer->Write(_pInst->i_gravity);
    _pBuffer->Write(_pInst->i_gravitydir);
    _pBuffer->Write(_pInst->i_hspeed);
    _pBuffer->Write(_pInst->i_vspeed);
    _pBuffer->Write(_pInst->i_speed);
    _pBuffer->Write(_pInst->i_xprevious);
    _pBuffer->Write(_pInst->i_yprevious);
    _pBuffer->Write((uint32)_pInst->i_spriteindex);
    _pBuffer->Write(_pInst->i_imagealpha);
    _pBuffer->Write(_pInst->i_imageangle);
    _pBuffer->Write((uint32)_pInst->i_imageblend);
    _pBuffer->Write(_pInst->i_imageindex);
    _pBuffer->Write((uint32)_pInst->GetImageNumber());
    _pBuffer->Write(_pInst->i_imagespeed);
    _pBuffer->Write(_pInst->i_imagescalex);
    _pBuffer->Write(_pInst->i_imagescaley);

    for (int i = 0; i < MAXTIMER; ++i)
    {
        _pBuffer->Write((uint32)_pInst->GetTimer(i));
    }

    _pBuffer->Write((uint32)_pInst->i_pathindex);
    _pBuffer->Write(_pInst->i_pathposition);
    _pBuffer->Write(_pInst->i_pathpositionprevious);
    _pBuffer->Write((uint32)_pInst->i_pathend);
    _pBuffer->Write(_pInst->i_pathscale);
    _pBuffer->Write(_pInst->i_pathspeed);
    _pBuffer->Write(_pInst->i_pathorientation);
    _pBuffer->Write(_pInst->i_xstart);
    _pBuffer->Write(_pInst->i_ystart);
    _pBuffer->Write((uint32)(_pInst->i_persistent ? 1 : 0));
    _pBuffer->Write(_pInst->i_depth);
    _pBuffer->Write((uint32)(_pInst->i_visible ? 1 : 0));
    _pBuffer->Write((int32)_pInst->i_maskindex);
    _pBuffer->Write((uint32)(_pInst->i_solid ? 1 : 0));

    if (_pInst->m_bbox_dirty)
    {
        _pInst->Compute_BoundingBox(true);
    }
    _pBuffer->Write((int32)_pInst->i_bbox.top);
    _pBuffer->Write((int32)_pInst->i_bbox.bottom);
    _pBuffer->Write((int32)_pInst->i_bbox.left);
    _pBuffer->Write((int32)_pInst->i_bbox.right);

    CSprite* pSprite = Sprite_Data(_pInst->i_spriteindex);
    if (pSprite != NULL)
    {
        _pBuffer->Write((float)pSprite->i_w * _pInst->i_imagescalex);
        _pBuffer->Write((float)pSprite->i_h * _pInst->i_imagescaley);
        _pBuffer->Write((float)pSprite->i_xorig * _pInst->i_imagescalex);
        _pBuffer->Write((float)pSprite->i_yorig * _pInst->i_imagescaley);
    }
    else
    {
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
    }

    RValue          val;
    CPhysicsObject* pPhy = _pInst->m_pPhysicsObject;
    if (pPhy != NULL)
    {
        b2Body* pBody = pPhy->GetPhysicsBody();
        _pBuffer->Write((uint32)(pBody->IsActive() ? 1 : 0));
        _pBuffer->Write((uint32)(pBody->IsFixedRotation() ? 1 : 0));
        _pBuffer->Write((pBody->GetAngularVelocity() * 180.0f) / 3.1415927f);

        _pBuffer->Write(GV_PhysicsLinearVelocityX(_pInst, 0, &val) ? 0.0f : (float)val.val);
        _pBuffer->Write(GV_PhysicsLinearVelocityY(_pInst, 0, &val) ? 0.0f : (float)val.val);
        _pBuffer->Write(GV_PhysicsSpeedX(_pInst, 0, &val) ? 0.0f : (float)val.val);
        _pBuffer->Write(GV_PhysicsSpeedY(_pInst, 0, &val) ? 0.0f : (float)val.val);
        _pBuffer->Write(GV_PhysicsPositionX(_pInst, 0, &val) ? 0.0f : (float)val.val);
        _pBuffer->Write(GV_PhysicsPositionY(_pInst, 0, &val) ? 0.0f : (float)val.val);

        _pBuffer->Write((pBody->GetAngle() * 180.0f) / 3.1415927f);
        _pBuffer->Write((uint32)(pBody->IsBullet() ? 1 : 0));

        _pBuffer->Write(GV_PhysicsCOM_X(_pInst, 0, &val) ? 0.0f : (float)val.val);
        _pBuffer->Write(GV_PhysicsCOM_Y(_pInst, 0, &val) ? 0.0f : (float)val.val);

        _pBuffer->Write((uint32)((pBody->GetType() == b2_dynamicBody) ? 1 : 0));
        _pBuffer->Write((uint32)((pBody->GetType() == b2_kinematicBody) ? 1 : 0));
        _pBuffer->Write(pBody->GetInertia());
        _pBuffer->Write(pBody->GetMass());
        _pBuffer->Write((uint32)(!pBody->IsAwake() ? 1 : 0));
    }
    else
    {
        _pBuffer->Write((uint32)0);
        _pBuffer->Write((uint32)0);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write((uint32)0);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write((uint32)0);
        _pBuffer->Write((uint32)0);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
        _pBuffer->Write(0.0f);
    }

    _pBuffer->Write((uint32)_pInst->i_timelineindex);
    _pBuffer->Write((uint32)(_pInst->i_timelinerunning ? 1 : 0));
    _pBuffer->Write(_pInst->i_timelinespeed);
    _pBuffer->Write(_pInst->i_timelineposition);
    _pBuffer->Write((uint32)(_pInst->i_timelineloop ? 1 : 0));

    if (g_isZeus)
    {
        GV_Layer(_pInst, 0, &val);
        _pBuffer->Write((float)val.val);
    }

    VM::GetInstanceVariables(_pBuffer, _pInst, true, 100000);
}

void VM::WriteCallStack(Buffer_Standard* _pBuffer, VMExec* pVMExec, bool _bWriteCallStack)
{
    if (!_bWriteCallStack)
    {
        _pBuffer->Write((uint32)0xFFFFFFFEU);
        return;
    }

    _pBuffer->Write((uint32)g_ArgumentCount);
    for (int i = 0; i < g_ArgumentCount; ++i)
    {
        VM::WriteRValueToBuffer(&Argument[i], _pBuffer);
    }

    int pos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    uint32 nCount = 0;
    bool   bFirst = true;
    for (VMExec* pVMExecLoop = pVMExec; pVMExecLoop != NULL; pVMExecLoop = pVMExecLoop->pNext)
    {
        if (bFirst)
        {
            bFirst = false;
        }
        else
        {
            _pBuffer->Write((uint64)(uintptr_t)pVMExecLoop->pBuffer->m_pBuffer);
            _pBuffer->Write((uint32)pVMExecLoop->offs);
            _pBuffer->Write((uint32)((CInstance*)pVMExecLoop->pSelf)->i_id);
            _pBuffer->Write((uint32)((CInstance*)pVMExecLoop->pOther)->i_id);
            _pBuffer->Write((uint32)pVMExecLoop->argumentCount);
            for (int i = 0; i < pVMExecLoop->argumentCount; ++i)
            {
                VM::WriteRValueToBuffer(&pVMExecLoop->pArgs[i], _pBuffer);
            }
            VM::GetLocalVariables(_pBuffer, pVMExecLoop->pLocals, true);
            ++nCount;
        }

        uint8* pBP    = pVMExecLoop->pBP;
        int    nStack = pVMExecLoop->retCount;
        if (nStack > 100)
        {
            nStack = 100;
        }
        while (nStack > 0)
        {
            VMCall* pFrame = (VMCall*)pBP;
            if (pFrame->pBuffer == NULL)
            {
                break;
            }
            _pBuffer->Write((uint64)(uintptr_t)pFrame->pBuffer->m_pBuffer);
            _pBuffer->Write((uint32)pFrame->offs);
            _pBuffer->Write((uint32)((CInstance*)pFrame->pSelf)->i_id);
            _pBuffer->Write((uint32)((CInstance*)pFrame->pOther)->i_id);
            _pBuffer->Write((uint32)pFrame->argumentCount);
            if (pFrame->argumentCount > 0)
            {
                RValue* pFrameArgs = (RValue*)(pVMExecLoop->pStack + pFrame->args);
                for (int i = 0; i < pFrame->argumentCount; ++i)
                {
                    VM::WriteRValueToBuffer(&pFrameArgs[i], _pBuffer);
                }
            }
            VM::GetLocalVariables(_pBuffer, pFrame->pLocals, true);
            ++nCount;
            --nStack;
            pBP = pVMExecLoop->pStack + pVMExecLoop->stackSize - pFrame->pBP;
        }
    }

    int endpos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, pos);
    _pBuffer->Write(nCount);
    _pBuffer->Seek(eBuffer_Start, endpos);
}

void VM::GetRuntimeState(Buffer_Standard* _pBuffer, int _flags)
{
    if (g_pCurrentExec != NULL)
    {
        _pBuffer->Write((uint64)(uintptr_t)g_pCurrentExec->pCode);
        _pBuffer->Write((uint32)g_pCurrentExec->offs);

        if (g_fJSGarbageCollection)
        {
            RValue rv;
            rv.kind = VALUE_OBJECT;
            rv.pObj = g_pCurrentExec->pSelf;
            VM::WriteRValueToBuffer(&rv, _pBuffer);
            rv.pObj = g_pCurrentExec->pOther;
            VM::WriteRValueToBuffer(&rv, _pBuffer);
        }
        else
        {
            uint32 selfId  = (g_pCurrentExec->pSelf != NULL)  ? (uint32)((CInstance*)g_pCurrentExec->pSelf)->i_id  : 0;
            uint32 otherId = (g_pCurrentExec->pOther != NULL) ? (uint32)((CInstance*)g_pCurrentExec->pOther)->i_id : 0;
            _pBuffer->Write(selfId);
            _pBuffer->Write(otherId);
        }

        VM::GetLocalVariables(_pBuffer, g_pCurrentExec->pLocals, (_flags & 0x10) != 0);

        if (((_flags & 0x20) != 0) && (g_pCurrentExec->pSelf != NULL) &&
            (g_pCurrentExec->pSelf->m_kind == OBJECT_KIND_CINSTANCE))
        {
            _pBuffer->Write((uint32)1);
            VM::WriteInstanceBuiltInVariables(_pBuffer, (CInstance*)g_pCurrentExec->pSelf);
        }
        else
        {
            _pBuffer->Write((uint32)0);
        }

        VM::WriteCallStack(_pBuffer, g_pCurrentExec, (_flags & 0x40) != 0);
    }
    else
    {
        _pBuffer->Write((uint64)-1LL);
    }

    VM::GetGlobalVariables(_pBuffer, (_flags & 0x08) != 0);
    Debug_WriteOutput(_pBuffer);
    VM::GetStructureCounts(_pBuffer);
    VM::GetAllInstanceIDs(_pBuffer, (_flags & 0x01) != 0);
    VM::WriteRenderStates(_pBuffer, (_flags & 0x02) != 0);
    Debug_WriteSurfaceIds(_pBuffer, (_flags & 0x04) != 0);
    Debug_WriteErrorMessage(_pBuffer);
}

void VM::GetRuntimeStateRealtime(Buffer_Standard* _pBuffer, int _flags)
{
    VM::GetGlobalVariables(_pBuffer, (_flags & 0x08) != 0);
    VM::GetStructureCounts(_pBuffer);
    VM::GetAllInstanceIDs(_pBuffer, (_flags & 0x01) != 0);
}

void VM::GetStructureCounts(Buffer_Standard* _pBuffer)
{
    int stacknumb = 0;
    int queuenumb = 0;
    int prionumb  = 0;
    int gridnumb  = 0;

    GetTheStacks(stacknumb);
    GetTheQueues(queuenumb);
    GetThePriorityQueues(prionumb);
    GetTheGrids(gridnumb);

    _pBuffer->Write((uint32)listnumb);
    _pBuffer->Write((uint32)stacknumb);
    _pBuffer->Write((uint32)mapnumb);
    _pBuffer->Write((uint32)queuenumb);
    _pBuffer->Write((uint32)prionumb);
    _pBuffer->Write((uint32)gridnumb);
}

void VM::GetAllInstanceIDs(Buffer_Standard* _pBuffer, bool _bGetInstanceIds)
{
    int pos = _pBuffer->Tell();
    _pBuffer->Write((uint32)0);

    if (!_bGetInstanceIds)
    {
        return;
    }

    uint32 instCount = 0;
    if (Run_Room != NULL)
    {
        for (CInstance* pInstance = Run_Room->m_Active.m_pFirst; pInstance != NULL; pInstance = pInstance->m_pNext)
        {
            ++instCount;
            _pBuffer->Write((uint32)pInstance->i_id);
            _pBuffer->Write((uint32)pInstance->i_objectindex);
        }
    }

    int endpos = _pBuffer->Tell();
    _pBuffer->Seek(eBuffer_Start, pos);
    _pBuffer->Write(instCount);
    _pBuffer->Seek(eBuffer_Start, endpos);
}

int VM::WriteDSSizeCount(Buffer_Standard* _pBuffer, int dsSize, int& startIndex)
{
    _pBuffer->Write((uint32)dsSize);
    int count;
    if (startIndex < 0)
    {
        startIndex = 0;
        count = (dsSize <= 50) ? dsSize : 0;
    }
    else
    {
        int rem = dsSize - startIndex;
        count   = (rem <= 50) ? rem : 50;
    }
    _pBuffer->Write((uint32)count);
    return count;
}

void VM::GetDSList(Buffer_Standard* _pBuffer, int index, int startIndex)
{
    if ((index >= 0) && (index < listnumb) && (thelists.arr[index] != NULL))
    {
        CDS_List* pList = thelists.arr[index];
        int       count = VM::WriteDSSizeCount(_pBuffer, pList->i_numb, startIndex);
        for (int i = 0; i < count; ++i)
        {
            VM::WriteRValueToBuffer(&pList->i_val.arr[startIndex + i], _pBuffer);
        }
    }
    else
    {
        _pBuffer->Write((uint32)0xFFFFFFFEU);
    }
}

void VM::GetDSMap(Buffer_Standard* _pBuffer, int index, int startIndex)
{
    DS_AutoMutex lock;
    if ((index >= 0) && (index < mapnumb) && (themaps.arr[index] != NULL))
    {
        CDS_Map* pMap    = themaps.arr[index];
        int      mapSize = pMap->Size();
        int      count   = VM::WriteDSSizeCount(_pBuffer, mapSize, startIndex);
        if (count > 0)
        {
            Hash<MapStore>*     pHash = pMap->m_pHashTable;
            int                 bucket = 0;
            HashNode<MapStore>* pNode  = NULL;
            while (bucket <= pHash->m_HashingMask)
            {
                pNode = pHash->m_pHashingTable[bucket].m_pFirst;
                if (pNode != NULL)
                {
                    break;
                }
                ++bucket;
            }
            if (pNode == NULL)
            {
                bucket = -1;
            }

            for (int i = 0; i < startIndex; ++i)
            {
                if (pNode != NULL)
                {
                    if (pNode->m_pNext != NULL)
                    {
                        pNode = pNode->m_pNext;
                    }
                    else
                    {
                        pNode = NULL;
                        ++bucket;
                        while (bucket <= pHash->m_HashingMask)
                        {
                            if (pHash->m_pHashingTable[bucket].m_pFirst != NULL)
                            {
                                pNode = pHash->m_pHashingTable[bucket].m_pFirst;
                                break;
                            }
                            ++bucket;
                        }
                        if (pNode == NULL)
                        {
                            bucket = -1;
                        }
                    }
                }
            }

            for (int i = 0; i < count; ++i)
            {
                if ((pNode != NULL) && (pNode->m_pObj != NULL))
                {
                    MapStore* pStore = pNode->m_pObj;
                    VM::WriteRValueToBuffer(&pStore->key, _pBuffer);
                    VM::WriteRValueToBuffer(&pStore->value, _pBuffer);

                    if (pNode->m_pNext != NULL)
                    {
                        pNode = pNode->m_pNext;
                    }
                    else
                    {
                        pNode = NULL;
                        ++bucket;
                        while (bucket <= pHash->m_HashingMask)
                        {
                            if (pHash->m_pHashingTable[bucket].m_pFirst != NULL)
                            {
                                pNode = pHash->m_pHashingTable[bucket].m_pFirst;
                                break;
                            }
                            ++bucket;
                        }
                        if (pNode == NULL)
                        {
                            bucket = -1;
                        }
                    }
                }
                else
                {
                    dbg_csol.Output("GetDSMap ERROR: mapSize=%d startIndex=%d count=%d\n", mapSize, startIndex, count);
                }
            }
        }
    }
    else
    {
        _pBuffer->Write((uint32)0xFFFFFFFEU);
    }
}

void VM::GetDSStack(Buffer_Standard* _pBuffer, int index, int startIndex)
{
    int         stacknumb  = 0;
    CDS_Stack** stacks_arr = GetTheStacks(stacknumb);
    if ((index >= 0) && (index < stacknumb) && (stacks_arr[index] != NULL))
    {
        CDS_Stack* pStack    = stacks_arr[index];
        int        stackSize = pStack->i_numb;
        int        count     = VM::WriteDSSizeCount(_pBuffer, stackSize, startIndex);
        for (int i = 0; i < count; ++i)
        {
            VM::WriteRValueToBuffer(&pStack->i_val.arr[stackSize - 1 - startIndex - i], _pBuffer);
        }
    }
    else
    {
        _pBuffer->Write((uint32)0xFFFFFFFEU);
    }
}

void VM::GetDSQueue(Buffer_Standard* _pBuffer, int index, int startIndex)
{
    int         queuenumb  = 0;
    CDS_Queue** queues_arr = GetTheQueues(queuenumb);
    if ((index >= 0) && (index < queuenumb) && (queues_arr[index] != NULL))
    {
        CDS_Queue* pQ    = queues_arr[index];
        int        qsize = pQ->i_first - pQ->i_last;
        int        count = VM::WriteDSSizeCount(_pBuffer, qsize, startIndex);
        for (int i = 0; i < count; ++i)
        {
            VM::WriteRValueToBuffer(&pQ->i_val.arr[pQ->i_last + startIndex + i], _pBuffer);
        }
    }
    else
    {
        _pBuffer->Write((uint32)0xFFFFFFFEU);
    }
}

void VM::GetDSPriority(Buffer_Standard* _pBuffer, int index, int startIndex)
{
    int            prionumb = 0;
    CDS_Priority** prio_arr = GetThePriorityQueues(prionumb);
    if ((index >= 0) && (index < prionumb) && (prio_arr[index] != NULL))
    {
        CDS_Priority* pPrio = prio_arr[index];
        int           count = VM::WriteDSSizeCount(_pBuffer, pPrio->i_numb, startIndex);
        for (int i = 0; i < count; ++i)
        {
            VM::WriteRValueToBuffer(&pPrio->i_val.arr[startIndex + i], _pBuffer);
            _pBuffer->Write(pPrio->i_priority.arr[startIndex + i].val);
        }
    }
    else
    {
        _pBuffer->Write((uint32)0xFFFFFFFEU);
    }
}

void VM::GetDSGrid(Buffer_Standard* _pBuffer, int index, int startIndex)
{
    int        gridnumb  = 0;
    CDS_Grid** grids_arr = GetTheGrids(gridnumb);
    if ((index >= 0) && (index < gridnumb) && (grids_arr[index] != NULL))
    {
        CDS_Grid* pGrid  = grids_arr[index];
        int       grid_w = pGrid->i_w;
        int       grid_h = pGrid->i_h;
        _pBuffer->Write((uint32)grid_w);
        _pBuffer->Write((uint32)grid_h);

        int colCount = 1;
        if (startIndex < 0)
        {
            startIndex = 0;
            colCount   = (grid_w * grid_h > 400) ? 0 : grid_w;
        }
        _pBuffer->Write((uint32)colCount);

        for (int x = startIndex; x < startIndex + colCount; ++x)
        {
            for (int y = 0; y < grid_h; ++y)
            {
                VM::WriteRValueToBuffer(&pGrid->m_pGrid[x + y * pGrid->i_w], _pBuffer);
            }
        }
    }
    else
    {
        _pBuffer->Write((uint32)0xFFFFFFFEU);
    }
}

bool VM::PokeDSList(int dsIndex, int dsPos, RValue& rval)
{
    if ((dsIndex >= 0) && (dsIndex < listnumb))
    {
        CDS_List* pList = thelists.arr[dsIndex];
        if ((pList != NULL) && (dsPos >= 0) && (dsPos < pList->i_numb))
        {
            RValue* pDest = &pList->i_val.arr[dsPos];
            FREE_RValue(pDest);
            COPY_RValue__Post(pDest, &rval);
            return true;
        }
    }
    return false;
}

bool VM::PokeDSMap(int dsIndex, int dsPos, RValue& rval)
{
    if ((dsIndex < 0) || (dsIndex >= mapnumb))
    {
        return false;
    }

    DS_AutoMutex lock;
    CDS_Map* pMap = themaps.arr[dsIndex];
    if ((pMap == NULL) || (dsPos < 0) || (dsPos >= pMap->Size()))
    {
        return false;
    }

    Hash<MapStore>*     pHash  = pMap->m_pHashTable;
    int                 bucket = 0;
    HashNode<MapStore>* pNode  = NULL;
    while (bucket <= pHash->m_HashingMask)
    {
        pNode = pHash->m_pHashingTable[bucket].m_pFirst;
        if (pNode != NULL)
        {
            break;
        }
        ++bucket;
    }
    if (pNode == NULL)
    {
        bucket = -1;
    }

    for (int i = 0; i < dsPos; ++i)
    {
        if (pNode != NULL)
        {
            if (pNode->m_pNext != NULL)
            {
                pNode = pNode->m_pNext;
            }
            else
            {
                pNode = NULL;
                ++bucket;
                while (bucket <= pHash->m_HashingMask)
                {
                    if (pHash->m_pHashingTable[bucket].m_pFirst != NULL)
                    {
                        pNode = pHash->m_pHashingTable[bucket].m_pFirst;
                        break;
                    }
                    ++bucket;
                }
                if (pNode == NULL)
                {
                    bucket = -1;
                }
            }
        }
    }

    if ((pNode != NULL) && (pNode->m_pObj != NULL))
    {
        RValue* pDest = &pNode->m_pObj->value;
        FREE_RValue(pDest);
        COPY_RValue__Post(pDest, &rval);
        return true;
    }
    return false;
}

bool VM::PokeDSStack(int dsIndex, int dsPos, RValue& rval)
{
    int         stacknumb  = 0;
    CDS_Stack** stacks_arr = GetTheStacks(stacknumb);
    if ((dsIndex >= 0) && (dsIndex < stacknumb))
    {
        CDS_Stack* pStack = stacks_arr[dsIndex];
        if ((pStack != NULL) && (dsPos >= 0) && (dsPos < pStack->i_numb))
        {
            RValue* pDest = &pStack->i_val.arr[pStack->i_numb - 1 - dsPos];
            FREE_RValue(pDest);
            COPY_RValue__Post(pDest, &rval);
            return true;
        }
    }
    return false;
}

bool VM::PokeDSQueue(int dsIndex, int dsPos, RValue& rval)
{
    int         queuenumb  = 0;
    CDS_Queue** queues_arr = GetTheQueues(queuenumb);
    if ((dsIndex >= 0) && (dsIndex < queuenumb) && (dsPos >= 0))
    {
        CDS_Queue* pQ = queues_arr[dsIndex];
        if ((pQ->i_first - pQ->i_last) >= dsPos)
        {
            RValue* pDest = &pQ->i_val.arr[pQ->i_last + dsPos];
            FREE_RValue(pDest);
            COPY_RValue__Post(pDest, &rval);
            return true;
        }
    }
    return false;
}

bool VM::PokeDSPriority(int dsIndex, int dsPos, RValue& rval)
{
    int            prionumb = 0;
    CDS_Priority** prio_arr = GetThePriorityQueues(prionumb);
    if ((dsIndex >= 0) && (dsIndex < prionumb))
    {
        CDS_Priority* pPrio = prio_arr[dsIndex];
        if ((pPrio != NULL) && (dsPos >= 0) && (dsPos < pPrio->i_numb))
        {
            RValue* pDest = &pPrio->i_val.arr[dsPos];
            FREE_RValue(pDest);
            COPY_RValue__Post(pDest, &rval);
            return true;
        }
    }
    return false;
}

bool VM::PokeDSGrid(int dsIndex, int xpos, int ypos, RValue& rval)
{
    int        gridnumb  = 0;
    CDS_Grid** grids_arr = GetTheGrids(gridnumb);
    if ((dsIndex >= 0) && (dsIndex < gridnumb))
    {
        CDS_Grid* pGrid = grids_arr[dsIndex];
        if ((pGrid != NULL) && (xpos >= 0) && (xpos < pGrid->i_w) && (ypos >= 0) && (ypos < pGrid->i_h))
        {
            pGrid->Set(xpos, ypos, &rval);
            return true;
        }
    }
    return false;
}

// ============================================================================
// Callstack & String / RValue Runtime Helpers (VM_Exec.cpp:10637-11522)
// ============================================================================

void F_VMGetCallStack(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    int nStack = 1;
    if (g_ppYYStackTrace != NULL)
    {
        for (SYYStackTrace* pCur = *g_ppYYStackTrace; pCur != NULL; pCur = pCur->pNext)
        {
            ++nStack;
        }
    }

    Result.kind       = VALUE_ARRAY;
    Result.pRefArray  = ARRAY_RefAlloc(&Result);
    Result.pRefArray->length = 1;
    Result.pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(
        sizeof(DynamicArrayOfRValue), __FILE__, __LINE__, true);
    Result.pRefArray->pArray->arr = (RValue*)MemoryManager::Alloc(
        (size_t)nStack * sizeof(RValue), __FILE__, __LINE__, true);
    Result.pRefArray->pArray->length = nStack;

    YYStrBuilder sb;
    if (g_ppYYStackTrace != NULL)
    {
        int index = 0;
        for (SYYStackTrace* pCur = *g_ppYYStackTrace; pCur != NULL; pCur = pCur->pNext, ++index)
        {
            if (pCur->line >= 0)
            {
                sb.reset();
                sb << pCur->pName << ':' << (pCur->line + 1);
                YYCreateString(&Result.pRefArray->pArray->arr[index++], sb.buffer());
            }
            else
            {
                YYCreateString(&Result.pRefArray->pArray->arr[index++], pCur->pName);
            }
        }
    }
}

const char* vmGetCallStack()
{
    for (SYYStackTrace** pCur = g_ppYYStackTrace; pCur != NULL; pCur = *(SYYStackTrace***)pCur)
    {
    }
    return "";
}

char* YYGML_AddString(const char* _first, const char* _second)
{
    if ((_first != NULL) && (_second != NULL))
    {
        size_t len1 = strlen(_first);
        size_t len2 = strlen(_second);
        char*  pRet = (char*)MemoryManager::Alloc(len1 + len2 + 1, __FILE__, __LINE__, false);
        strcpy(pRet, _first);
        strcpy(pRet + len1, _second);
        return pRet;
    }
    if ((_first != NULL) && (_second == NULL))
    {
        return (char*)YYStrDup(_first);
    }
    if ((_first == NULL) && (_second != NULL))
    {
        return (char*)YYStrDup(_second);
    }
    return NULL;
}

const char* YYStrDup(const char* _pS)
{
    memLogPushContext("string copy");
    char* ret = NULL;
    if (_pS != NULL)
    {
        size_t len = strlen(_pS) + 1;
        ret = (char*)MemoryManager::Alloc(len, __FILE__, __LINE__, false);
        memcpy(ret, _pS, len);
    }
    memLogPopContext();
    return ret;
}

void YYCreateString(RValue* _pVal, const char* _pS)
{
    FREE_RValue(_pVal);
    YYSetString(_pVal, _pS);
}

void YYSetString(RValue* _pVal, const char* _pS)
{
    _pVal->pRefString = AllocRefStringCopy(_pS);
    _pVal->kind       = VALUE_STRING;
}

void YYCreateString(RValue* _pVal, RefString* _pS)
{
    FREE_RValue(_pVal);
    YYSetString(_pVal, _pS);
}

void YYSetString(RValue* _pVal, RefString* _pS)
{
    _pVal->kind       = VALUE_STRING;
    _pVal->pRefString = new RefString(*_pS);
}

void YYSetInstance(RValue* _pVal)
{
    _pVal->kind = VALUE_OBJECT;
    _pVal->pObj = YYObjectBase::Alloc((uint32)g_nInstanceVariables, VALUE_UNSET, false);
}

void YYSetScriptRef(RValue* _pVal)
{
    _pVal->kind = VALUE_OBJECT;
    _pVal->pObj = new CScriptRef(g_nInstanceVariables, VALUE_UNSET);
}

int YYstrnlen(const char* _pS, int n)
{
    const void* pEnd = memchr(_pS, 0, (size_t)n);
    if (pEnd != NULL)
    {
        return (int)((const char*)pEnd - _pS);
    }
    return n;
}

void YYStrFree(const char* _pS)
{
    MemoryManager::Free(_pS);
}
