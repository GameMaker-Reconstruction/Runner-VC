// ============================================================================
// Files/Instance/Instance_Class.cpp
// Implements:
//   - RValue pool allocator (GetRValue / FreeRValue / mutex hooks)
//   - CHashMap<YYObjectBase*, ...> and CHashMap<int, ...> key specializations
//   - CGCGeneration generational GC state & class stats
//   - YYObjectBase lifecycle, dynamic variable storage, and GC marking
//   - CScriptRef constructor (slot registration into g_slotObjects)
//   - CInstance lifecycle, physics body creation, kinematics, paths,
//     serialization, debug dumping, and bounding-box / SAT / precise /
//     skeleton collision detection
//   - FINALIZE_Instance_Class global registry teardown
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Platform/LinkedList.h"
#include "Platform/List.h"
#include "Platform/MemoryManager.h"
#include "Platform/OLinkedList.h"
#include "Platform/SLinkedList.h"
#include "Platform/mutex.h"
#include "Files/Base/Common.h"
#include "Files/Platform/cARRAY_STRUCTURE.h"
#include "Files/LLVM/YYGML.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYSlot.h"
#include "Files/Support/yoyo_linked_list.h"
#include "Files/Support/yoyo_unordered_hash.h"
#include "Files/Instance/Instance_Class.h"


// --- Files/Object/Object_Main.h ---
#include "Files/Object/Object_Main.h"

// --- Files/Variable/Variable_Main.h ---
#include "Files/Variable/Variable_Main.h"


// --- Files/Javascript/Javascript.h ---
#include "Files/Javascript/Javascript.h"


// --- Files/Buffer/IBuffer.h ---
#include "Files/Buffer/IBuffer.h"


// --- Files/Animation/SkeletonAnimation_Class.h ---
#include "Files/Animation/SkeletonAnimation_Class.h"


// --- Files/Sprite/Sprite_Class.h ---
#include "Files/Sprite/Sprite_Class.h"


// --- Files/Physics/* ---
#include "Files/Physics/PhysicsObject_Class.h"
#include "Files/Physics/PhysicsFixture_Class.h"
#include "Files/Physics/PhysicsWorld_Class.h"


// --- Files/Path/Path_Class.h ---
#include "Files/Path/Path_Class.h"


// --- Files/Room/Room_Class.h ---
#include "Files/Room/Room_Class.h"


// --- Files/Debug/Debug_Profile.h & Files/Debug/Profiler.h ---
#include "Files/Debug/Debug_Profile.h"
#include "Files/Debug/Profiler.h"


// ============================================================================
// External Engine Globals & Functions Referenced by Instance_Class.cpp
// ============================================================================

extern CRoom*           Run_Room;
extern List<CInstance*> g_InstanceChangeArray;
extern List<CInstance*> g_InstanceChangeDepth;
extern bool             g_isZeus;
extern bool             g_fVMDebug;
extern bool             g_fJSGarbageCollection;
extern int              g_objectstouched;
extern bool             option_use_fast_collision;
extern bool             option_fast_collision_compatibility;

extern "C" void (*pcre_free)(void*);

extern const char* vmGetCallStack();
extern int         Code_Variable_Find_Slot_From_Name(YYObjectBase* _pObj, const char* _pName);
extern int         Code_Variable_FindAlloc_Slot_From_Name(YYObjectBase* _pObj, const char* _pName);
extern const char* Code_Variable_Find_Name(const char* _pName, int _a, int _slot);
extern void        OutputValue(IConsole* _pOut, RValue* _pV);
extern void        Error_Show(const char* _pMsg, bool _abort);
extern void        RemoveFromActiveLists(CInstance* _pInst);
extern void        CollisionRemove(CInstance* _pInst);
extern void        CollisionUpdate(CInstance* _pInst, YYRECT& _oldBBox);

// ============================================================================
// Static Data Members & File-Scope Globals
// ============================================================================

Hash<CInstance>             CInstance::ms_ID2Instance(512);
int64                       CInstance::ms_CurrentCreateCounter = 0;
int                         CInstance::ms_markedCount = 0;

YYObjectBase*               YYObjectBase::ms_pFreeList = NULL;
uint32                      YYObjectBase::ms_currentCounter = 0;

YYSlot<YYObjectBase>        g_slotObjects(128);
CGCGeneration               g_GCGens[GC_GENS];
uint32*                     g_pGCMap = NULL;
uint32                      g_GCMapSize = 0;
CBucket<16, 1048576, false> _rvalue;
RValue*                     g_pRValueFreeList = NULL;
bool                        g_ShouldDispose = true;
Mutex*                      g_rvalueMutex = NULL;
float                       g_GCinitialcollectionefficiency = 4096.0f;
int                         g_MaxGen = GC_GENS;
bool                        g_FirstTime = true;

// ============================================================================
// RValue Pool Allocator & Mutex Helpers
// ============================================================================

RValue* GetRValue()
{
    return (RValue*)_rvalue.Alloc(false);
}

void FreeRValue(RValue* _pRV, RValue** _ppRVFreeList, RValue** _ppRVFreeListTail)
{
    (void)_ppRVFreeList;
    (void)_ppRVFreeListTail;
    _rvalue.Free(_pRV);
}

void CREATE_RVALUE_MUTEX()
{
    if (g_rvalueMutex == NULL)
    {
        g_rvalueMutex = (Mutex*)malloc(sizeof(Mutex));
        g_rvalueMutex->Init("MemoryManagerMutex");
    }
}

void LOCK_RVALUE_MUTEX()
{
}

void UNLOCK_RVALUE_MUTEX()
{
}

// ============================================================================
// CHashMap Key Hash / Equality Specializations
// ============================================================================

template <>
unsigned int CHashMapCalculateHash<YYObjectBase*>(YYObjectBase* _k)
{
    return (unsigned int)(((intptr_t)_k >> 8) + 1);
}

template <>
unsigned int CHashMapCalculateHash<int>(int i)
{
    return (unsigned int)(i + 1);
}

template <>
bool CHashMapCompareKeys<YYObjectBase*>(YYObjectBase* _k, YYObjectBase* _k2)
{
    return (_k == _k2);
}

// ============================================================================
// CGCGeneration Implementation
// ============================================================================

CGCGeneration::CGCGeneration()
{
    m_staticRoots            = new CHashMap<YYObjectBase*, YYObjectBase*, 4>();
    m_dynamicRoots           = NULL;
    m_dynamicRootCapacity    = 0;
    m_numDynamicRoots        = 0;
    m_lastCollectionFrame    = -1;
    m_firstFrameObjectsTouched = 0;
    m_lastObjectsTouched     = 0;
    m_lastObjectsCollected   = 0;
    m_collectionEfficiency   = g_GCinitialcollectionefficiency;
    m_prevOldestCreationAge  = 0;
    m_oldestCreationAge      = 0;
    m_olderGenCollected      = 0;
    m_classStats             = NULL;
    m_numClassStats          = 0;
    m_maxClassStats          = 0;
    minentry                 = 0x7FFFFFFF;
    maxentry                 = -1;
}

CGCGeneration::~CGCGeneration()
{
    delete m_staticRoots;
    m_staticRoots = NULL;
    MemoryManager::Free(m_dynamicRoots);
    m_dynamicRoots = NULL;
}

void CGCGeneration::Reset()
{
    m_numDynamicRoots = 0;
    m_staticRoots->Clear();
    m_staticRoots->Init();
    minentry                   = 0x7FFFFFFF;
    maxentry                   = -1;
    m_lastCollectionFrame      = -1;
    m_firstFrameObjectsTouched = 0;
    m_lastObjectsTouched       = 0;
    m_lastObjectsCollected     = 0;
    m_collectionEfficiency     = g_GCinitialcollectionefficiency;
    m_prevOldestCreationAge    = 0;
    m_oldestCreationAge        = 0;
    m_olderGenCollected        = 0;
}

void CGCGeneration::AddRoot(YYObjectBase* _pObj)
{
    if (_pObj != NULL)
    {
        m_staticRoots->Insert(_pObj, _pObj);
    }
}

bool CGCGeneration::IsRoot(YYObjectBase* _pObj)
{
    if (_pObj == NULL)
    {
        return false;
    }
    return (m_staticRoots->Find(_pObj) != NULL);
}

void CGCGeneration::RemoveRoot(YYObjectBase* _pObj)
{
    if (_pObj != NULL)
    {
        m_staticRoots->DeleteCheckKey(_pObj);
    }
}

void CGCGeneration::AddDynamicRoot(YYObjectBase* _pObj, bool _force)
{
    if ((_pObj != NULL) && (_force || (_pObj->m_GCgen == m_gen)))
    {
        if (m_numDynamicRoots >= m_dynamicRootCapacity)
        {
            int newCap = (m_dynamicRootCapacity == 0) ? 1 : (m_dynamicRootCapacity * 2);
            m_dynamicRootCapacity = newCap;
            m_dynamicRoots = (YYObjectBase**)MemoryManager::ReAlloc(
                m_dynamicRoots, sizeof(YYObjectBase*) * (size_t)newCap, __FILE__, __LINE__, false);
        }
        m_dynamicRoots[m_numDynamicRoots++] = _pObj;
    }
}

void CGCGeneration::ResetDynamicRoots()
{
    m_numDynamicRoots = 0;
}

void CGCGeneration::UpdateRange(int _slot)
{
    if (_slot < minentry)
    {
        minentry = _slot;
    }
    if (_slot > maxentry)
    {
        maxentry = _slot;
    }
}

void CGCGeneration::ResetClassStats()
{
    for (unsigned int i = 0; i < m_numClassStats; ++i)
    {
        MemoryManager::Free(m_classStats[i].pName);
    }
    m_numClassStats = 0;
}

void CGCGeneration::AddClassStat(const char* _pName)
{
    if (_pName != NULL)
    {
        for (unsigned int i = 0; i < m_numClassStats; ++i)
        {
            if ((m_classStats[i].pName != NULL) && (strcmp(m_classStats[i].pName, _pName) == 0))
            {
                m_classStats[i].num++;
                return;
            }
        }
    }
    else
    {
        for (unsigned int i = 0; i < m_numClassStats; ++i)
        {
            if (m_classStats[i].pName == NULL)
            {
                m_classStats[i].num++;
                return;
            }
        }
    }

    if (m_numClassStats == m_maxClassStats)
    {
        unsigned int newMax = (m_maxClassStats == 0) ? 1 : (m_maxClassStats * 2);
        m_maxClassStats = newMax;
        m_classStats = (SClassStat*)MemoryManager::ReAlloc(
            m_classStats, sizeof(SClassStat) * (size_t)newMax, __FILE__, __LINE__, false);
    }

    if (_pName != NULL)
    {
        size_t len = strlen(_pName);
        char* pCopy = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
        strcpy(pCopy, _pName);
        m_classStats[m_numClassStats].pName = pCopy;
    }
    else
    {
        m_classStats[m_numClassStats].pName = NULL;
    }
    m_classStats[m_numClassStats].num = 1;
    m_numClassStats++;
}

void DeterminePotentialRoot(YYObjectBase* _pContainer, YYObjectBase* _pObj)
{
    (void)_pContainer;
    (void)_pObj;
}

// ============================================================================
// YYObjectBase Implementation
// ============================================================================

YYObjectBase* YYObjectBase::Alloc(uint32 _n, int _kind, bool force_allocate_yyvars)
{
    YYObjectBase* pO = ms_pFreeList;
    if (pO != NULL)
    {
        ms_pFreeList = pO->m_pNextObject;
        if (pO->m_capacity < _n)
        {
            pO->m_capacity = _n;
            if (force_allocate_yyvars)
            {
                pO->yyvars = (RValue*)MemoryManager::ReAlloc(
                    pO->yyvars, sizeof(RValue) * (size_t)_n, __FILE__, __LINE__, false);
            }
        }
        pO->m_nvars          = _n;
        pO->m_rvalueInitType = _kind;
        pO->m_kind           = OBJECT_KIND_YYOBJECTBASE;
        if ((_kind != VALUE_UNDEFINED) && (pO->yyvars != NULL))
        {
            for (int i = 0; i < (int)_n; ++i)
            {
                pO->yyvars[i].kind = _kind;
            }
        }
    }
    else
    {
        pO = new YYObjectBase((int)_n, _kind);
    }

    if (force_allocate_yyvars && (pO->yyvars == NULL))
    {
        pO->yyvars = (RValue*)MemoryManager::ReAlloc(
            NULL, sizeof(RValue) * (size_t)_n, __FILE__, __LINE__, false);
        pO->m_capacity = _n;
        if ((_kind != VALUE_UNDEFINED) && (pO->yyvars != NULL))
        {
            for (int i = 0; i < (int)pO->m_nvars; ++i)
            {
                pO->yyvars[i].kind = _kind;
            }
        }
    }

    pO->m_slot            = g_slotObjects.allocSlot(pO);
    pO->m_GCgen           = 0;
    pO->m_GCcreationframe = (int32)ms_currentCounter;
    return pO;
}

void YYObjectBase::Free(YYObjectBase* _pO)
{
    g_slotObjects.freeSlot(_pO->m_slot);
    if (_pO->m_kind == OBJECT_KIND_SCRIPTREF)
    {
        delete _pO;
    }
    else
    {
        _pO->m_slot  = -1;
        _pO->m_GCgen = 0;
        if ((_pO->m_kind == OBJECT_KIND_YYOBJECTBASE) && (_pO->yyvars == NULL) && g_ShouldDispose)
        {
            RValue disposeFunc;
            disposeFunc.v64   = 0;
            disposeFunc.flags = 0;
            disposeFunc.kind  = VALUE_UNSET;
            JS_GetProperty(_pO, &disposeFunc, "dispose");
            if (disposeFunc.kind != VALUE_UNSET)
            {
                if (JS_IsCallable(disposeFunc))
                {
                    Call_RValue(_pO, NULL, &disposeFunc, 0, NULL);
                }
            }
        }
        _pO->m_class     = NULL;
        _pO->m_prototype = NULL;
        FreeVars(_pO, NULL, NULL, NULL, NULL);
        _pO->m_pNextObject = ms_pFreeList;
        _pO->m_pPrevObject = NULL;
        ms_pFreeList       = _pO;
    }
}

void YYObjectBase::FreeVars(
    YYObjectBase* _pO,
    RValue** _ppRVFreeList,
    RValue** _ppRVFreeListTail,
    RVariable** __ppRVariableFreeList,
    RVariable** __ppRVariableFreeListTail)
{
    (void)__ppRVariableFreeList;
    (void)__ppRVariableFreeListTail;

    if (_pO->yyvars != NULL)
    {
        for (int i = 0; i < (int)_pO->m_nvars; ++i)
        {
            FREE_RValue(&_pO->yyvars[i]);
        }
        MemoryManager::Free(_pO->yyvars);
        _pO->yyvars     = NULL;
        _pO->m_capacity = 0;
        _pO->m_nvars    = 0;
    }

    if (_pO->m_yyvarsMap != NULL)
    {
        CHashMap<int, RValue*, 3>::CHashMapElementIterator it = _pO->m_yyvarsMap->get_iterator();
        RValue** ppV = _pO->m_yyvarsMap->iteratorGetNext(it);
        while (ppV != NULL)
        {
            FREE_RValue(*ppV);
            FreeRValue(*ppV, _ppRVFreeList, _ppRVFreeListTail);
            ppV = _pO->m_yyvarsMap->iteratorGetNext(it);
        }
        delete _pO->m_yyvarsMap;
        _pO->m_yyvarsMap = NULL;
    }

    if (_pO->m_pcre != NULL)
    {
        pcre_free(_pO->m_pcre);
        _pO->m_pcre = NULL;
    }
    if (_pO->m_pcreExtra != NULL)
    {
        pcre_free(_pO->m_pcreExtra);
        _pO->m_pcreExtra = NULL;
    }
    _pO->m_prototype = NULL;
}

RValue YYObjectBase::GetDispose(YYObjectBase* _pO)
{
    RValue disposeFunc;
    disposeFunc.kind = VALUE_UNSET;
    if ((_pO->m_kind == OBJECT_KIND_YYOBJECTBASE) &&
        (_pO->yyvars == NULL) &&
        ((_pO->m_flags & EOBF_HAVE_RUN_DISPOSE) == 0))
    {
        disposeFunc.v64   = 0;
        disposeFunc.flags = 0;
        disposeFunc.kind  = VALUE_UNSET;
        JS_GetProperty(_pO, &disposeFunc, "dispose");
        if (disposeFunc.kind != VALUE_UNSET)
        {
            if (!JS_IsCallable(disposeFunc))
            {
                disposeFunc.kind = VALUE_UNSET;
            }
        }
    }
    return disposeFunc;
}

void YYObjectBase::FreeAll()
{
    YYObjectBase* pO = ms_pFreeList;
    while (pO != NULL)
    {
        YYObjectBase* pNext = pO->m_pNextObject;
        delete pO;
        pO = pNext;
    }
    ms_pFreeList = NULL;
}

void YYObjectBase::AllocVars()
{
    m_curSlot   = 0;
    m_yyvarsMap = new CHashMap<int, RValue*, 3>();
}

RValue* YYObjectBase::InternalGetYYVar(int index)
{
    if (m_yyvarsMap == NULL)
    {
        AllocVars();
    }
    RValue** ppV = m_yyvarsMap->Find(index);
    if (ppV != NULL)
    {
        return *ppV;
    }

    RValue* pV = GetRValue();
    pV->kind = m_rvalueInitType;
    pV->v64  = 0;
    m_yyvarsMap->Insert(index, pV);
    return pV;
}

void YYObjectBase::AssignVars(YYObjectBase* inst)
{
    if (inst->m_yyvarsMap != NULL)
    {
        m_yyvarsMap = new CHashMap<int, RValue*, 3>();
        for (int i = 0; i < inst->m_yyvarsMap->Count(); ++i)
        {
            int key = -1;
            RValue** ppSrc = inst->m_yyvarsMap->GetNthElement(i, &key);
            RValue* pDst = GetRValue();
            COPY_RValue__Post(pDst, *ppSrc);
            m_yyvarsMap->Insert(key, pDst);
        }
    }
}

RValue& YYObjectBase::InternalGetYYVarRef(int index)
{
    if (m_yyvarsMap == NULL)
    {
        AllocVars();
    }
    RValue** ppV = m_yyvarsMap->Find(index);
    if (ppV != NULL)
    {
        return **ppV;
    }

    RValue* pV = GetRValue();
    pV->kind = m_rvalueInitType;
    pV->ptr  = NULL;
    m_yyvarsMap->Insert(index, pV);
    return *pV;
}

YYObjectBase::YYObjectBase(int _size, int _kind)
{
    static bool initDone = false;
    if (!initDone)
    {
        _rvalue.Init();
        initDone = true;
    }

    m_prototype       = NULL;
    m_pcreExtra       = NULL;
    m_pcre            = NULL;
    m_visited         = 0;
    m_visitedGC       = ms_currentCounter;
    m_GCgen           = 0;
    m_GCcreationframe = (int32)ms_currentCounter;
    m_nvars           = (uint32)_size;
    m_capacity        = (uint32)_size;
    m_slot            = -1;
    m_kind            = OBJECT_KIND_YYOBJECTBASE;
    yyvars            = NULL;
    m_yyvarsMap       = NULL;
    if (_size == 0)
    {
        m_nvars = 0;
    }
    m_rvalueInitType = _kind;
    m_flags          = EOBF_EXTENSIBLE;
    m_getOwnProperty = NULL;

    if (g_fVMDebug)
    {
        m_pStackTrace   = MemoryManager::GetStackTrace();
        m_pVMStackTrace = vmGetCallStack();
    }
    else
    {
        m_pStackTrace   = NULL;
        m_pVMStackTrace = NULL;
    }
}

YYObjectBase::~YYObjectBase()
{
    if (m_yyvarsMap != NULL)
    {
        CHashMap<int, RValue*, 3>::CHashMapElementIterator it = m_yyvarsMap->get_iterator();
        RValue** ppV = m_yyvarsMap->iteratorGetNext(it);
        while (ppV != NULL)
        {
            FREE_RValue(*ppV);
            FreeRValue(*ppV, NULL, NULL);
            ppV = m_yyvarsMap->iteratorGetNext(it);
        }
        delete m_yyvarsMap;
        m_yyvarsMap = NULL;
    }

    if (yyvars != NULL)
    {
        for (int i = 0; i < (int)m_nvars; ++i)
        {
            FREE_RValue(&yyvars[i]);
        }
        MemoryManager::Free(yyvars);
        yyvars = NULL;
    }

    m_prototype = NULL;
    m_nvars     = 0;

    if (m_pcre != NULL)
    {
        pcre_free(m_pcre);
        m_pcre = NULL;
    }
    if (m_pcreExtra != NULL)
    {
        pcre_free(m_pcreExtra);
        m_pcreExtra = NULL;
    }
    if (m_pStackTrace != NULL)
    {
        MemoryManager::Free(m_pStackTrace);
        m_pStackTrace = NULL;
    }
    if (m_pVMStackTrace != NULL)
    {
        MemoryManager::Free(m_pVMStackTrace);
        m_pVMStackTrace = NULL;
    }
}

// ============================================================================
// Garbage Collector RValue & YYObjectBase Marking
// ============================================================================

void RVALUE_GC(const RValue* _pV, uint32* _pM, int _numObjects)
{
    if (_pV->pObj != NULL)
    {
        int kind = _pV->kind & MASK_KIND_RVALUE;
        if ((kind == VALUE_OBJECT) || (kind == VALUE_ACCESSOR))
        {
            _pV->pObj->Mark4GC(_pM, _numObjects);
        }
    }
}

void YYObjectBase::Mark4GC(uint32* _pM, int _numObjects)
{
    if (g_FirstTime || (m_GCgen <= g_MaxGen))
    {
        g_FirstTime = false;
        if (m_visitedGC < ms_currentCounter)
        {
            m_visitedGC = ms_currentCounter;
            ++g_objectstouched;
            m_flags &= ~EOBF_HAVE_RUN_DISPOSE;

            if (m_kind == OBJECT_KIND_SCRIPTREF)
            {
                CScriptRef* pScriptRef = (CScriptRef*)this;
                RVALUE_GC(&pScriptRef->m_scope, _pM, _numObjects);
                RVALUE_GC(&pScriptRef->m_boundThis, _pM, _numObjects);
            }

            if ((m_slot >= 0) && (m_slot < _numObjects))
            {
                _pM[m_slot >> 5] |= (1U << (m_slot & 31));
            }

            if (m_prototype != NULL)
            {
                m_prototype->Mark4GC(_pM, _numObjects);
            }

            if (m_yyvarsMap != NULL)
            {
                CHashMap<int, RValue*, 3>::CHashMapElementIterator it = m_yyvarsMap->get_iterator();
                for (int i = 0; i < m_yyvarsMap->Count(); ++i)
                {
                    RValue** ppV = m_yyvarsMap->iteratorGetNext(it);
                    if (ppV != NULL)
                    {
                        RVALUE_GC(*ppV, _pM, _numObjects);
                    }
                }
            }

            if (yyvars != NULL)
            {
                for (uint32 i = 0; i < m_nvars; ++i)
                {
                    RVALUE_GC(&yyvars[i], _pM, _numObjects);
                }
            }
        }
    }
}

void RVALUE_GC_ADDROOT(const RValue* _pV, CGCGeneration* _pGen)
{
    if (_pV->pObj != NULL)
    {
        int kind = _pV->kind & MASK_KIND_RVALUE;
        if ((kind == VALUE_OBJECT) || (kind == VALUE_ACCESSOR))
        {
            _pGen->AddDynamicRoot(_pV->pObj, true);
        }
    }
}

void RVALUE_GC_THISONLY(const RValue* _pV, uint32* _pM, int _numObjects)
{
    if (_pV->pObj != NULL)
    {
        int kind = _pV->kind & MASK_KIND_RVALUE;
        if ((kind == VALUE_OBJECT) || (kind == VALUE_ACCESSOR))
        {
            _pV->pObj->MarkThisOnly4GC(_pM, _numObjects);
        }
    }
}

void YYObjectBase::MarkThisOnly4GC(uint32* _pM, int _numObjects)
{
    if (m_visitedGC < ms_currentCounter)
    {
        m_visitedGC = ms_currentCounter;
        if ((m_slot >= 0) && (m_slot < _numObjects))
        {
            _pM[m_slot >> 5] |= (1U << (m_slot & 31));
        }
    }
}

void RVALUE_GEN_GC(const RValue* _pV, uint32** _ppM, int _numObjects, YYObjectBase* _pContainer)
{
    if (_pV->pObj != NULL)
    {
        int kind = _pV->kind & MASK_KIND_RVALUE;
        if ((kind == VALUE_OBJECT) || (kind == VALUE_ACCESSOR))
        {
            _pV->pObj->Mark4GenGC(_ppM, _numObjects, _pContainer);
        }
    }
}

void YYObjectBase::Mark4GenGC(uint32** _ppM, int _numObjects, YYObjectBase* _pContainer)
{
    if (m_visitedGC < ms_currentCounter)
    {
        m_visitedGC = ms_currentCounter;
        ++g_objectstouched;
        if ((m_slot >= 0) && (m_slot < _numObjects))
        {
            uint32* pM = _ppM[m_GCgen];
            pM[m_slot >> 5] |= (1U << (m_slot & 31));
        }

        if (m_prototype != NULL)
        {
            m_prototype->Mark4GenGC(_ppM, _numObjects, _pContainer);
        }

        if (m_yyvarsMap != NULL)
        {
            CHashMap<int, RValue*, 3>::CHashMapElementIterator it = m_yyvarsMap->get_iterator();
            for (int i = 0; i < m_yyvarsMap->Count(); ++i)
            {
                RValue** ppV = m_yyvarsMap->iteratorGetNext(it);
                if (ppV != NULL)
                {
                    RVALUE_GEN_GC(*ppV, _ppM, _numObjects, _pContainer);
                }
            }
        }

        if (yyvars != NULL)
        {
            for (uint32 i = 0; i < m_nvars; ++i)
            {
                RVALUE_GEN_GC(&yyvars[i], _ppM, _numObjects, _pContainer);
            }
        }
    }
}

CScriptRef::CScriptRef(int _n, int _kind)
    : YYObjectBase(_n, _kind)
{
    m_kind            = OBJECT_KIND_SCRIPTREF;
    m_code            = NULL;
    m_hasInstance     = NULL;
    m_construct       = NULL;
    m_callCpp         = NULL;
    m_callScript      = NULL;
    m_scope.v64       = 0;
    m_scope.flags     = 0;
    m_scope.kind      = VALUE_UNSET;
    m_boundThis.v64   = 0;
    m_boundThis.flags = 0;
    m_boundThis.kind  = VALUE_UNSET;
    m_slot            = g_slotObjects.allocSlot(this);
}

void YYObjectBase::MarkOnlyChildren4GC(uint32* _pM, int _numObjects)
{
    if (m_prototype != NULL)
    {
        m_prototype->MarkThisOnly4GC(_pM, _numObjects);
    }

    if (m_yyvarsMap != NULL)
    {
        CHashMap<int, RValue*, 3>::CHashMapElementIterator it = m_yyvarsMap->get_iterator();
        for (int i = 0; i < m_yyvarsMap->Count(); ++i)
        {
            RValue** ppV = m_yyvarsMap->iteratorGetNext(it);
            if (ppV != NULL)
            {
                RVALUE_GC_THISONLY(*ppV, _pM, _numObjects);
            }
        }
    }

    if (yyvars != NULL)
    {
        for (uint32 i = 0; i < m_nvars; ++i)
        {
            RVALUE_GC_THISONLY(&yyvars[i], _pM, _numObjects);
        }
    }
}

// ============================================================================
// YYObjectBase Property Lookup & Mutation Helpers
// ============================================================================

bool YYObjectBase::IsExtensible()
{
    return ((m_flags & EOBF_EXTENSIBLE) != 0);
}

bool YYObjectBase::HasValue(const char* _pName)
{
    if (m_yyvarsMap != NULL)
    {
        int slot = Code_Variable_Find_Slot_From_Name(this, _pName);
        if (slot != -1)
        {
            RValue** ppV = m_yyvarsMap->Find(slot);
            if ((ppV != NULL) && ((*ppV)->kind != VALUE_UNSET))
            {
                return true;
            }
        }
    }
    return false;
}

RValue* YYObjectBase::FindValue(const char* _pName)
{
    int slot = Code_Variable_Find_Slot_From_Name(this, _pName);
    if (slot == -1)
    {
        return NULL;
    }
    return GetYYVar(slot);
}

RValue* YYObjectBase::FindOrAllocValue(const char* _pName)
{
    int slot = Code_Variable_FindAlloc_Slot_From_Name(this, _pName);
    return GetYYVar(slot);
}

void YYObjectBase::Add(const char* _pName, YYObjectBase* _pObj, int _flags)
{
    if (IsExtensible())
    {
        RValue* pV = FindOrAllocValue(_pName);
        FREE_RValue(pV);
        pV->pObj  = _pObj;
        pV->kind  = VALUE_OBJECT;
        pV->flags = _flags;
    }
}

void YYObjectBase::Add(const char* _pName, bool _bool, int _flags)
{
    if (IsExtensible())
    {
        RValue* pV = FindOrAllocValue(_pName);
        FREE_RValue(pV);
        pV->val   = _bool ? 1.0 : 0.0;
        pV->kind  = VALUE_BOOL;
        pV->flags = _flags;
    }
}

void YYObjectBase::Add(const char* _pName, int _val, int _flags)
{
    if (IsExtensible())
    {
        RValue* pV = FindOrAllocValue(_pName);
        FREE_RValue(pV);
        pV->val   = (double)_val;
        pV->kind  = VALUE_REAL;
        pV->flags = _flags;
    }
}

void YYObjectBase::Add(const char* _pName, double _val, int _flags)
{
    if (IsExtensible())
    {
        RValue* pV = FindOrAllocValue(_pName);
        FREE_RValue(pV);
        pV->val   = _val;
        pV->kind  = VALUE_REAL;
        pV->flags = _flags;
    }
}

void YYObjectBase::Add(const char* _pName, int64 _v64, int _flags)
{
    if (IsExtensible())
    {
        RValue* pV = FindOrAllocValue(_pName);
        FREE_RValue(pV);
        pV->v64   = _v64;
        pV->kind  = VALUE_INT64;
        pV->flags = _flags;
    }
}

void YYObjectBase::Add(const char* _pName, const char* _pString, int _flags)
{
    if (IsExtensible())
    {
        RValue* pV = FindOrAllocValue(_pName);
        FREE_RValue(pV);
        YYSetString(pV, _pString);
        pV->flags = _flags;
    }
}

void YYObjectBase::Add(const char* _pName, void* _pPtr, int _flags)
{
    if (IsExtensible())
    {
        RValue* pV = FindOrAllocValue(_pName);
        FREE_RValue(pV);
        pV->ptr   = _pPtr;
        pV->kind  = VALUE_PTR;
        pV->flags = _flags;
    }
}

void YYObjectBase::Add(const char* _pName, RValue& _rv, int _flags)
{
    if (IsExtensible())
    {
        RValue* pV = FindOrAllocValue(_pName);
        {
            __ContextStackHelper __context(this);
            COPY_RValue(pV, &_rv);
        }
        pV->flags = _flags;
    }
}

void YYObjectBase::AddNull(const char* _pName, int _flags)
{
    if (IsExtensible())
    {
        RValue* pV = FindOrAllocValue(_pName);
        FREE_RValue(pV);
        pV->v64   = 0;
        pV->kind  = VALUE_NULL;
        pV->flags = _flags;
    }
}

// ============================================================================
// CInstance Constructor, Destructor, Object Indexing, and Assignment
// ============================================================================

CInstance::CInstance(float xx, float yy, int id, int objectind, bool _AddObjectLink)
    : YYObjectBase(g_nInstanceVariables, VALUE_UNSET)
{
    m_collisionTestNumber = 0xFFFFFFFFU;
    m_collisionLink.Clear();
    m_dirtyLink.Clear();
    m_withLink.Clear();

    m_CreateCounter      = ms_CurrentCreateCounter;
    i_id                 = 0;
    i_depth              = 0.0f;
    i_currentdepth       = 0.0f;
    i_initcode           = NULL;
    i_precreatecode      = NULL;
    m_pObject            = NULL;
    m_pPhysicsObject     = NULL;
    m_pSkeletonAnimation = NULL;
    m_Created            = false;
    i_marked             = false;
    i_deactivated        = false;
    i_beingDestroyed     = false;
    m_Persistent_done    = false;

    i_imageindex         = 0.0f;
    i_imagespeed         = 0.0f;
    i_imagescalex        = 0.0f;
    i_imagescaley        = 0.0f;
    i_imageangle         = 0.0f;
    i_imagealpha         = 0.0f;
    i_imageblend         = 0;
    i_x                  = 0.0f;
    i_y                  = 0.0f;
    i_xstart             = 0.0f;
    i_ystart             = 0.0f;
    i_xprevious          = 0.0f;
    i_yprevious          = 0.0f;
    i_direction          = 0.0f;
    i_speed              = 0.0f;
    i_friction           = 0.0f;
    i_gravitydir         = 0.0f;
    i_gravity            = 0.0f;
    i_hspeed             = 0.0f;
    i_vspeed             = 0.0f;
    for (int i = 0; i < MAXTIMER; ++i)
    {
        i_timer[i] = 0;
    }
    i_pathindex            = 0;
    i_pathposition         = 0.0f;
    i_pathpositionprevious = 0.0f;
    i_pathspeed            = 0.0f;
    i_pathscale            = 0.0f;
    i_pathorientation      = 0.0f;
    i_pathend              = 0;
    i_timelineindex        = 0;
    i_timelineprevposition = 0.0f;
    i_timelineposition     = 0.0f;
    i_timelinespeed        = 0.0f;
    i_timelinerunning      = false;
    i_timelineloop         = false;

    SetObjectIndex(objectind, _AddObjectLink);

    i_x                  = xx;
    i_y                  = yy;
    i_id                 = id;
    i_imageindex         = 0.0f;
    i_imagespeed         = 1.0f;
    i_imagescalex        = 1.0f;
    i_imagescaley        = 1.0f;
    i_imageangle         = 0.0f;
    i_imagealpha         = 1.0f;
    i_imageblend         = 0xFFFFFFU;
    i_xstart             = xx;
    i_ystart             = yy;
    i_xprevious          = xx;
    i_yprevious          = yy;
    i_direction          = 0.0f;
    i_speed              = 0.0f;
    i_hspeed             = 0.0f;
    i_vspeed             = 0.0f;
    i_friction           = 0.0f;
    i_gravitydir         = 270.0f;
    i_gravity            = 0.0f;
    for (int i = 0; i < MAXTIMER; ++i)
    {
        i_timer[i] = -1;
    }
    i_marked               = false;
    i_deactivated          = false;
    i_bbox.left            = 0;
    i_bbox.top             = 0;
    i_bbox.right           = 0;
    i_bbox.bottom          = 0;
    i_pathindex            = -1;
    i_pathposition         = 0.0f;
    i_pathpositionprevious = 0.0f;
    i_pathspeed            = 0.0f;
    i_pathscale            = 1.0f;
    i_pathorientation      = 0.0f;
    i_pathend              = 0;
    i_timelineindex        = -1;
    i_timelineprevposition = 0.0f;
    i_timelineposition     = 0.0f;
    i_timelinespeed        = 1.0f;
    i_initcode             = NULL;
    i_precreatecode        = NULL;
    m_pOldObject           = NULL;
    m_bOutsideRoom         = false;
    m_nMouseOver           = 2;
    m_nLayerID             = -1;
    m_bOnActiveLayer       = false;

    m_slot = g_slotObjects.allocSlot(this);

    if (g_fJSGarbageCollection)
    {
        for (int i = 0; i < builtin_numb; ++i)
        {
            if (!isGlobalBuiltinVar(builtin_variables[i].f_name))
            {
                YYObjectBase* pProp = JS_SetupBuiltinProperty(
                    builtin_variables[i].f_getroutine,
                    builtin_variables[i].f_setroutine);
                YYObjectBase::Add(builtin_variables[i].f_name, pProp, ERV_Enumerable);
            }
        }
    }

    m_kind          = OBJECT_KIND_CINSTANCE;
    m_pStackTrace   = NULL;
    m_pVMStackTrace = NULL;
}

void CInstance::SetObjectIndex(int val, bool _LinkToObjectType)
{
    i_objectindex = val;
    if (m_pObject != NULL)
    {
        m_pObject->RemoveInstance(this);
        m_pObject = NULL;
    }

    if (i_objectindex == -1)
    {
        i_objectindex = 0;
    }

    m_pObject = g_ObjectHash->Find((unsigned int)val);
    if (m_pObject != NULL)
    {
        if (_LinkToObjectType)
        {
            m_pObject->AddInstance(this);
        }
        i_maskindex  = m_pObject->GetMask();
        i_depth      = (float)m_pObject->GetDepth();
        i_solid      = m_pObject->GetSolid();
        i_visible    = m_pObject->GetVisible();
        i_persistent = m_pObject->GetPersistent();
        SetSpriteIndex(m_pObject->GetSpriteIndex());
        SetDirtyBBox(true);
    }
}

CInstance::~CInstance()
{
    RemoveFromActiveLists(this);

    if (m_pPhysicsObject != NULL)
    {
        delete m_pPhysicsObject;
        m_pPhysicsObject = NULL;
    }

    if (m_pObject != NULL)
    {
        m_pObject->RemoveInstance(this);
        m_pObject = NULL;
    }

    if (m_pSkeletonAnimation != NULL)
    {
        delete m_pSkeletonAnimation;
        m_pSkeletonAnimation = NULL;
    }

    g_slotObjects.freeSlot(m_slot);
    m_slot = -1;

    CollisionRemove(this);
}

void CInstance::SetDeactivated(bool value)
{
    if (option_use_fast_collision && !value && i_deactivated)
    {
        CollisionMarkDirty(this);
    }
    i_deactivated = value;
    if (g_isZeus)
    {
        CLayerManager::UpdateInstanceActivation(Run_Room, this);
    }
}

void CInstance::Assign(CInstance* inst, bool _LinkToObjectType)
{
    if (m_pObject != NULL)
    {
        m_pObject->RemoveInstance(this);
        m_pObject = NULL;
    }

    m_Persistent_done = false;
    i_id              = inst->i_id;
    i_spriteindex     = inst->i_spriteindex;
    i_imageindex      = inst->i_imageindex;
    i_imagespeed      = inst->i_imagespeed;
    i_imagescalex     = inst->i_imagescalex;
    i_imagescaley     = inst->i_imagescaley;
    i_imageangle      = inst->i_imageangle;
    i_imagealpha      = inst->i_imagealpha;
    i_imageblend      = inst->i_imageblend;
    i_maskindex       = inst->i_maskindex;
    i_depth           = inst->i_depth;
    i_precise         = inst->i_precise;
    i_x               = inst->i_x;
    i_y               = inst->i_y;
    i_xstart          = inst->i_xstart;
    i_ystart          = inst->i_ystart;
    i_xprevious       = inst->i_xprevious;
    i_yprevious       = inst->i_yprevious;
    i_direction       = inst->i_direction;
    i_speed           = inst->i_speed;
    i_friction        = inst->i_friction;
    i_gravitydir      = inst->i_gravitydir;
    i_gravity         = inst->i_gravity;
    i_hspeed          = inst->i_hspeed;
    i_vspeed          = inst->i_vspeed;
    SetDirtyBBox(inst->m_bbox_dirty);
    i_bbox            = inst->i_bbox;
    i_visible         = inst->i_visible;
    i_solid           = inst->i_solid;
    i_persistent      = inst->i_persistent;
    i_objectindex     = inst->i_objectindex;
    m_pObject         = inst->m_pObject;
    if ((m_pObject != NULL) && _LinkToObjectType)
    {
        m_pObject->AddInstance(this);
    }

    for (int i = 0; i < MAXTIMER; ++i)
    {
        i_timer[i] = inst->i_timer[i];
    }

    AssignVars(inst);

    i_marked               = inst->i_marked;
    i_deactivated          = inst->i_deactivated;
    i_pathindex            = inst->i_pathindex;
    i_pathposition         = inst->i_pathposition;
    i_pathpositionprevious = inst->i_pathpositionprevious;
    i_pathspeed            = inst->i_pathspeed;
    i_pathscale            = inst->i_pathscale;
    i_pathorientation      = inst->i_pathorientation;
    i_pathend              = inst->i_pathend;
    i_timelineindex        = inst->i_timelineindex;
    i_timelineprevposition = inst->i_timelineprevposition;
    i_timelineposition     = inst->i_timelineposition;
    i_timelinespeed        = inst->i_timelinespeed;
    i_timelinerunning      = inst->i_timelinerunning;
    i_timelineloop         = inst->i_timelineloop;
    i_initcode             = inst->i_initcode;
    i_precreatecode        = inst->i_precreatecode;
    m_bOutsideRoom         = inst->m_bOutsideRoom;

    if (inst->m_pSkeletonAnimation != NULL)
    {
        if (m_pSkeletonAnimation != NULL)
        {
            delete m_pSkeletonAnimation;
            m_pSkeletonAnimation = NULL;
        }
        m_pSkeletonAnimation = new CSkeletonInstance(inst->m_pSkeletonAnimation);
    }

    m_nLayerID = inst->m_nLayerID;
}

// ============================================================================
// Separating Axis Theorem (SAT) Collision Primitives
// ============================================================================

struct s_min_max
{
    /* +0x0000 */ float min;
    /* +0x0004 */ float max;

    s_min_max(double _min, double _max)
        : min((float)_min)
        , max((float)_max)
    {
    }
};
YY_LAYOUT_ASSERT(sizeof(s_min_max) == 8, "s_min_max size mismatch");

struct s_axis
{
    /* +0x0000 */ double x;
    /* +0x0008 */ double y;

    s_axis()
        : x(-1.0)
        , y(-1.0)
    {
    }

    s_axis(double _x, double _y)
        : x(_x)
        , y(_y)
    {
    }
};
YY_LAYOUT_ASSERT(sizeof(s_axis) == 16, "s_axis size mismatch");

struct s_point
{
    /* +0x0000 */ double x;
    /* +0x0008 */ double y;
};
YY_LAYOUT_ASSERT(sizeof(s_point) == 16, "s_point size mismatch");

struct s_points
{
    /* +0x0000 */ s_point p[4];
};
YY_LAYOUT_ASSERT(sizeof(s_points) == 64, "s_points size mismatch");

struct s_pointsLine
{
    /* +0x0000 */ s_point p[2];
};
YY_LAYOUT_ASSERT(sizeof(s_pointsLine) == 32, "s_pointsLine size mismatch");

void sa_getAxes(s_points* points, s_axis* results)
{
    for (int i = 0; i < 2; ++i)
    {
        float dx = (float)(points->p[i + 1].x - points->p[i].x);
        float dy = (float)(points->p[i + 1].y - points->p[i].y);
        double len = sqrt((double)(dy * dy + dx * dx));
        float nx = -(float)(dy / len);
        float ny = (float)(dx / len);
        results[i].x = (double)nx;
        results[i].y = (double)ny;
    }
}

s_min_max sa_getProjection(s_points* points, s_axis axis)
{
    float d0 = (float)(points->p[0].x * axis.x + points->p[0].y * axis.y);
    s_min_max mm((double)d0, (double)d0);
    for (int i = 1; i < 4; ++i)
    {
        float d = (float)(points->p[i].x * axis.x + points->p[i].y * axis.y);
        if (d < mm.min)
        {
            mm.min = d;
        }
        else if (d > mm.max)
        {
            mm.max = d;
        }
    }
    return mm;
}

bool sa_checkCollision(s_points* p1, s_points* p2)
{
    s_axis axes1[2];
    s_axis axes2[2];
    sa_getAxes(p1, axes1);
    sa_getAxes(p2, axes2);

    for (int i = 0; i < 2; ++i)
    {
        s_min_max proj1 = sa_getProjection(p1, axes1[i]);
        s_min_max proj2 = sa_getProjection(p2, axes1[i]);
        if ((proj2.min >= proj1.max) || (proj1.min >= proj2.max))
        {
            return false;
        }
    }

    for (int i = 0; i < 2; ++i)
    {
        s_min_max proj1 = sa_getProjection(p1, axes2[i]);
        s_min_max proj2 = sa_getProjection(p2, axes2[i]);
        if ((proj2.min >= proj1.max) || (proj1.min >= proj2.max))
        {
            return false;
        }
    }

    return true;
}

void sa_getAxisLine(s_pointsLine* points, s_axis& results)
{
    float dx = (float)(points->p[1].x - points->p[0].x);
    float dy = (float)(points->p[1].y - points->p[0].y);
    double len = sqrt((double)(dy * dy + dx * dx));
    float nx = -(float)(dy / len);
    float ny = (float)(dx / len);
    results.x = (double)nx;
    results.y = (double)ny;
}

s_min_max sa_getProjectionLine(s_pointsLine* points, s_axis axis)
{
    float d0 = (float)(points->p[0].x * axis.x + points->p[0].y * axis.y);
    s_min_max mm((double)d0, (double)d0);
    float d1 = (float)(points->p[1].x * axis.x + points->p[1].y * axis.y);
    if (d1 < mm.min)
    {
        mm.min = d1;
    }
    else if (d1 > mm.max)
    {
        mm.max = d1;
    }
    return mm;
}

bool sa_checkCollisionLine(s_points* p1, s_pointsLine* p2)
{
    s_axis axes1[2];
    s_axis axis2;
    sa_getAxes(p1, axes1);
    sa_getAxisLine(p2, axis2);

    for (int i = 0; i < 2; ++i)
    {
        s_min_max proj1 = sa_getProjection(p1, axes1[i]);
        s_min_max proj2 = sa_getProjectionLine(p2, axes1[i]);
        if ((proj2.min >= proj1.max) || (proj1.min >= proj2.max))
        {
            return false;
        }
    }

    s_min_max proj1 = sa_getProjection(p1, axis2);
    s_min_max proj2 = sa_getProjectionLine(p2, axis2);
    if ((proj2.min >= proj1.max) || (proj1.min >= proj2.max))
    {
        return false;
    }
    return true;
}

void getPoints(CInstance* i1, s_points* sp)
{
    CSprite* pSpr = (i1->i_maskindex >= 0) ? Sprite_Data(i1->i_maskindex) : Sprite_Data(i1->i_spriteindex);
    int32 bbl = yymin(pSpr->i_bbox.left, pSpr->i_bbox.right);
    int32 bbr = yymax(pSpr->i_bbox.left, pSpr->i_bbox.right);
    int32 bbt = yymin(pSpr->i_bbox.top, pSpr->i_bbox.bottom);
    int32 bbb = yymax(pSpr->i_bbox.top, pSpr->i_bbox.bottom);

    float xmin = (float)(bbl - pSpr->i_xorig) * i1->i_imagescalex;
    float xmax = (float)(bbr + 1 - pSpr->i_xorig) * i1->i_imagescalex;
    float ymin = (float)(bbt - pSpr->i_yorig) * i1->i_imagescaley;
    float ymax = (float)(bbb + 1 - pSpr->i_yorig) * i1->i_imagescaley;

    float rad = (-3.14159265f * i1->i_imageangle) / 180.0f;
    float cc  = cosf(rad);
    float ss  = sinf(rad);

    sp->p[0].x = (double)lrint((double)(i1->i_x + xmin * cc - ymin * ss));
    sp->p[0].y = (double)lrint((double)(i1->i_y + ymin * cc + xmin * ss));

    sp->p[1].x = (double)lrint((double)(i1->i_x + xmax * cc - ymin * ss));
    sp->p[1].y = (double)lrint((double)(i1->i_y + ymin * cc + xmax * ss));

    sp->p[2].x = (double)lrint((double)(i1->i_x + xmax * cc - ymax * ss));
    sp->p[2].y = (double)lrint((double)(i1->i_y + ymax * cc + xmax * ss));

    sp->p[3].x = (double)lrint((double)(i1->i_x + xmin * cc - ymax * ss));
    sp->p[3].y = (double)lrint((double)(i1->i_y + ymax * cc + xmin * ss));
}

void getPointsLine(float x1, float y1, float x2, float y2, s_pointsLine* p)
{
    p->p[0].x = (double)x1;
    p->p[0].y = (double)y1;
    p->p[1].x = (double)x2;
    p->p[1].y = (double)y2;
}

bool SeparatingAxisCollision(CInstance* i1, CInstance* i2)
{
    s_points p1;
    s_points p2;
    getPoints(i1, &p1);
    getPoints(i2, &p2);
    return sa_checkCollision(&p1, &p2);
}

bool SeparatingAxisCollisionLine(CInstance* i1, float x1, float y1, float x2, float y2)
{
    s_points p1;
    s_pointsLine p2;
    getPoints(i1, &p1);
    getPointsLine(x1, y1, x2, y2, &p2);
    return sa_checkCollisionLine(&p1, &p2);
}

// ============================================================================
// CInstance Bounding Box, Kinematics, Sprite/Skeleton, Physics & Object Ops
// ============================================================================

void CInstance::Compute_BoundingBox(bool update_collision_tree)
{
    CProfiler::ScopeBlock __prof(ePRF_Compute_BoundingBox);

    YYRECT bb = i_bbox;
    CSprite* pSpr = (i_maskindex >= 0) ? Sprite_Data(i_maskindex) : Sprite_Data(i_spriteindex);
    if (pSpr != NULL)
    {
        if (i_imageangle == 0.0f)
        {
            i_bbox = pSpr->i_bbox;
            int w = i_bbox.right - i_bbox.left + 1;
            int h = i_bbox.bottom - i_bbox.top + 1;

            float x1 = i_x + (float)(i_bbox.left - pSpr->i_xorig) * i_imagescalex;
            if (option_use_fast_collision && !option_fast_collision_compatibility)
            {
                i_bbox.left  = (int32)x1;
                i_bbox.right = (int32)((float)i_bbox.left + (float)w * i_imagescalex);
            }
            else
            {
                i_bbox.left  = (int32)lrint((double)x1);
                i_bbox.right = (int32)lrint((double)((float)i_bbox.left + (float)w * i_imagescalex));
            }
            if (i_bbox.left > i_bbox.right)
            {
                int32 tmp    = i_bbox.left;
                i_bbox.left  = i_bbox.right;
                i_bbox.right = tmp;
            }

            float y1 = i_y + (float)(i_bbox.top - pSpr->i_yorig) * i_imagescaley;
            if (option_use_fast_collision && !option_fast_collision_compatibility)
            {
                i_bbox.top    = (int32)y1;
                i_bbox.bottom = (int32)((float)i_bbox.top + (float)h * i_imagescaley);
            }
            else
            {
                i_bbox.top    = (int32)lrint((double)y1);
                i_bbox.bottom = (int32)lrint((double)((float)i_bbox.top + (float)h * i_imagescaley));
            }
            if (i_bbox.top > i_bbox.bottom)
            {
                int32 tmp     = i_bbox.top;
                i_bbox.top    = i_bbox.bottom;
                i_bbox.bottom = tmp;
            }

            i_bbox.right  -= 1;
            i_bbox.bottom -= 1;
        }
        else
        {
            int32 bbl = yymin(pSpr->i_bbox.left, pSpr->i_bbox.right);
            int32 bbr = yymax(pSpr->i_bbox.left, pSpr->i_bbox.right);
            int32 bbt = yymin(pSpr->i_bbox.top, pSpr->i_bbox.bottom);
            int32 bbb = yymax(pSpr->i_bbox.top, pSpr->i_bbox.bottom);

            float xmin = (float)(bbl - pSpr->i_xorig) * i_imagescalex;
            float xmax = (float)(bbr + 1 - pSpr->i_xorig) * i_imagescalex;
            float ymin = (float)(bbt - pSpr->i_yorig) * i_imagescaley;
            float ymax = (float)(bbb + 1 - pSpr->i_yorig) * i_imagescaley;

            float cc = cosf((i_imageangle * 3.14159265f) / 180.0f);
            float ss = sinf((i_imageangle * 3.14159265f) / 180.0f);

            float ccxmin = cc * xmin;
            float ccxmax = cc * xmax;
            float ssymin = ss * ymin;
            float ssymax = ss * ymax;

            float fleft  = i_x + fminf(ccxmin, ccxmax) + fminf(ssymin, ssymax);
            float fright = i_x + fmaxf(ccxmin, ccxmax) + fmaxf(ssymin, ssymax);

            if (option_use_fast_collision && !option_fast_collision_compatibility)
            {
                i_bbox.left  = (int32)fleft;
                i_bbox.right = (int32)fright - 1;
            }
            else
            {
                i_bbox.left  = (int32)lrint((double)fleft);
                i_bbox.right = (int32)lrint((double)fright) - 1;
            }

            float ccymin = cc * ymin;
            float ccymax = cc * ymax;
            float ssxmin = ss * xmin;
            float ssxmax = ss * xmax;

            float ftop    = i_y + fminf(ccymin, ccymax) - fmaxf(ssxmin, ssxmax);
            float fbottom = i_y + fmaxf(ccymin, ccymax) - fminf(ssxmin, ssxmax);

            if (option_use_fast_collision && !option_fast_collision_compatibility)
            {
                i_bbox.top    = (int32)ftop;
                i_bbox.bottom = (int32)fbottom - 1;
            }
            else
            {
                i_bbox.top    = (int32)lrint((double)ftop);
                i_bbox.bottom = (int32)lrint((double)fbottom) - 1;
            }
        }
        i_precise = pSpr->i_colcheck;
    }
    else
    {
        i_bbox.left   = (int32)i_x;
        i_bbox.top    = (int32)i_y;
        i_bbox.right  = (int32)i_x;
        i_bbox.bottom = (int32)i_y;
        i_precise     = false;
    }

    m_bbox_dirty = false;
    if (update_collision_tree)
    {
        CollisionUpdate(this, bb);
    }
}

void CInstance::Compute_Speed1()
{
    if (i_hspeed == 0.0f)
    {
        if (i_vspeed > 0.0f)
        {
            i_direction = 270.0f;
        }
        else if (i_vspeed < 0.0f)
        {
            i_direction = 90.0f;
        }
        else
        {
            i_direction = 0.0f;
        }
    }
    else
    {
        float d = (atan2f(i_vspeed, i_hspeed) * 180.0f) / 3.14159265f;
        if (d <= 0.0f)
        {
            i_direction = -d;
        }
        else
        {
            i_direction = 360.0f - d;
        }
    }

    if (fabs((double)(i_direction - (float)lrint((double)i_direction))) < 0.0001f)
    {
        i_direction = (float)lrint((double)i_direction);
    }
    i_direction = (float)fmod((double)i_direction, 360.0);

    i_speed = sqrtf(i_hspeed * i_hspeed + i_vspeed * i_vspeed);
    if (fabs((double)(i_speed - (float)lrint((double)i_speed))) < 0.0001f)
    {
        i_speed = (float)lrint((double)i_speed);
    }

    SetDirtyBBox(true);
}

void CInstance::Compute_Speed2()
{
    i_hspeed = i_speed * cosf((i_direction * 3.14159265f) / 180.0f);
    i_vspeed = -(i_speed * sinf((i_direction * 3.14159265f) / 180.0f));

    if (fabs((double)(i_hspeed - (float)lrint((double)i_hspeed))) < 0.0001f)
    {
        i_hspeed = (float)lrint((double)i_hspeed);
    }
    if (fabs((double)(i_vspeed - (float)lrint((double)i_vspeed))) < 0.0001f)
    {
        i_vspeed = (float)lrint((double)i_vspeed);
    }

    SetDirtyBBox(true);
}

void CInstance::SetSpriteIndex(int val)
{
    i_spriteindex = val;
    int num = 0;
    if (Sprite_Exists(val))
    {
        num = Sprite_Data(val)->i_numb;
        if (m_pSkeletonAnimation != NULL)
        {
            delete m_pSkeletonAnimation;
            m_pSkeletonAnimation = NULL;
        }
        SkeletonAnimation();
    }

    if ((int)i_imageindex >= num)
    {
        i_imageindex = 0.0f;
    }

    SetDirtyBBox(true);
}

CSkeletonInstance* CInstance::SkeletonAnimation()
{
    if (Sprite_Exists(i_spriteindex))
    {
        CSprite* pSpr = Sprite_Data(i_spriteindex);
        if ((pSpr->m_type == 2) && (m_pSkeletonAnimation == NULL))
        {
            m_pSkeletonAnimation = new CSkeletonInstance(pSpr->m_pSkeleton);
        }
    }
    return m_pSkeletonAnimation;
}

void CInstance::Set_MaskIndex(int _val)
{
    if (i_maskindex != _val)
    {
        i_maskindex = _val;
        SetDirtyBBox(true);
    }
}

void CInstance::RelinkObjectTypes()
{
    if (m_pOldObject != NULL)
    {
        m_pOldObject->RemoveInstance(this);
    }
    m_pOldObject = NULL;
    m_pObject->AddInstance(this);

    if (!i_deactivated)
    {
        Run_Room->m_Active.Remove(this);
        Run_Room->m_Active.Add(this);
    }
}

void CInstance::ChangeObjectIndex(int _objindex)
{
    bool found = false;
    for (int i = 0; i < g_InstanceChangeArray.Count; ++i)
    {
        if (g_InstanceChangeArray[i] == this)
        {
            found = true;
            break;
        }
    }
    if (!found)
    {
        g_InstanceChangeArray.Add(this);
    }

    i_objectindex = _objindex;
    if (m_pOldObject == NULL)
    {
        m_pOldObject = m_pObject;
    }

    m_pObject = g_ObjectHash->Find((unsigned int)_objindex);
    if (m_pObject != NULL)
    {
        i_maskindex = m_pObject->GetMask();
        if (!g_isZeus)
        {
            i_depth = (float)m_pObject->GetDepth();
        }
        i_solid      = m_pObject->GetSolid();
        i_visible    = m_pObject->GetVisible();
        i_persistent = m_pObject->GetPersistent();
        SetSpriteIndex(m_pObject->GetSpriteIndex());

        if (!g_isZeus)
        {
            g_InstanceChangeDepth.AddDupCheck(this);
        }

        RebuildPhysicsBody(Run_Room);
        SetDirtyBBox(true);
    }
}

void CInstance::RebuildPhysicsBody(CRoom* _pRoom)
{
    if (m_pPhysicsObject != NULL)
    {
        _pRoom->m_pPhysicsWorld->DestroyBody(m_pPhysicsObject);
        m_pPhysicsObject = NULL;
    }
    if (m_pObject->GetPhysicsData()->m_physicsObject)
    {
        CreatePhysicsBody(_pRoom);
    }
}

void CInstance::CreatePhysicsBody(CRoom* _pRoom)
{
    if ((m_pObject == NULL) || (!m_pObject->GetPhysicsData()->m_physicsObject))
    {
        return;
    }
    if (!Sprite_Exists(i_spriteindex))
    {
        return;
    }
    if (_pRoom->m_pPhysicsWorld == NULL)
    {
        return;
    }

    float pixToMetres = _pRoom->m_pPhysicsWorld->GetPixelToMetreScale();
    const CPhysicsDataGM& physData = *m_pObject->GetPhysicsData();
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::CreateFixture();

    float xoffs = 0.0f;
    float yoffs = 0.0f;

    if ((physData.m_physicsShape == 1) || (physData.m_physicsShape == 2))
    {
        pFixture->SetPolygonShape();
        int vertexCount = physData.m_physicsVertexCount;
        if ((i_imagescalex * i_imagescaley) < 0.0f)
        {
            for (int i = vertexCount - 1; i >= 0; --i)
            {
                float px = physData.m_physicsVertices[i * 2] * pixToMetres * i_imagescalex;
                float py = physData.m_physicsVertices[i * 2 + 1] * pixToMetres * i_imagescaley;
                pFixture->AddShapePoint(px, py);
            }
        }
        else
        {
            for (int i = 0; i < vertexCount; ++i)
            {
                float px = physData.m_physicsVertices[i * 2] * pixToMetres * i_imagescalex;
                float py = physData.m_physicsVertices[i * 2 + 1] * pixToMetres * i_imagescaley;
                pFixture->AddShapePoint(px, py);
            }
        }
    }
    else if (physData.m_physicsShape == 0)
    {
        char errstr[528];
        if (physData.m_physicsVertexCount <= 1)
        {
            sprintf(errstr, "Corrupt shape data for %s\n", m_pObject->GetName());
            Error_Show(errstr, false);
        }

        float scale = i_imagescalex;
        if (fabsf(i_imagescalex - i_imagescaley) >= 0.0001f)
        {
            sprintf(errstr, "Image scale for physics object using circle collision should not vary across axes: %s\n", m_pObject->GetName());
            Error_Show(errstr, false);
            scale = 1.0f;
        }

        float* verts = physData.m_physicsVertices;
        xoffs = -(verts[0] * scale);
        yoffs = -(verts[1] * scale);
        pFixture->SetCircleShape(verts[2] * pixToMetres * scale);
    }

    pFixture->SetAngularDamping(physData.m_physicsAngularDamping);
    pFixture->SetLinearDamping(physData.m_physicsLinearDamping);
    pFixture->SetSensor(physData.m_physicsSensor);
    pFixture->SetCollisionGroup(physData.m_physicsGroup);
    pFixture->SetDensity(physData.m_physicsDensity);
    pFixture->SetRestitution(physData.m_physicsRestitution);
    pFixture->SetFriction(physData.m_physicsFriction);
    pFixture->SetAwake(physData.m_physicsAwake);
    if (physData.m_physicsKinematic)
    {
        pFixture->SetKinematic();
    }

    _pRoom->m_pPhysicsWorld->CreateBody(pFixture, this, xoffs, yoffs);
    CPhysicsFixtureFactory::DestroyFixture(pFixture->GetFixtureID());
}

void CInstance::SetImageScaleX(float _val)
{
    if (i_imagescalex != _val)
    {
        i_imagescalex = _val;
        SetDirtyBBox(true);
    }
}

void CInstance::SetImageScaleY(float _val)
{
    if (i_imagescaley != _val)
    {
        i_imagescaley = _val;
        SetDirtyBBox(true);
    }
}

void CInstance::SetImageAngle(float _val)
{
    if (i_imageangle != _val)
    {
        i_imageangle = _val;
        SetDirtyBBox(true);
    }
}

void CInstance::SetDirection(float _val)
{
    float d = _val;
    while (d < 0.0f)
    {
        d += 360.0f;
    }
    while (d > 360.0f)
    {
        d -= 360.0f;
    }
    i_direction = (float)fmod((double)d, 360.0);
    Compute_Speed2();
}

void CInstance::SetSpeed(float _val)
{
    if (i_speed != _val)
    {
        i_speed = _val;
        Compute_Speed2();
    }
}

void CInstance::SetHspeed(float _val)
{
    if (i_hspeed != _val)
    {
        i_hspeed = _val;
        Compute_Speed1();
    }
}

void CInstance::SetVspeed(float val)
{
    if (i_vspeed != val)
    {
        i_vspeed = val;
        Compute_Speed1();
    }
}

int CInstance::GetTimer(int ind)
{
    if ((ind >= 0) && (ind < MAXTIMER))
    {
        return i_timer[ind];
    }
    return -1;
}

void CInstance::SetTimer(int ind, int val)
{
    if ((ind >= 0) && (ind < MAXTIMER))
    {
        i_timer[ind] = val;
    }
}

int CInstance::GetImageNumber()
{
    if (Sprite_Exists(i_spriteindex))
    {
        CSprite* pSpr = Sprite_Data(i_spriteindex);
        if (pSpr->m_type == 2)
        {
            return SkeletonAnimation()->FrameCount(0);
        }
        return pSpr->i_numb;
    }
    return 0;
}

void CInstance::SetPathPosition(float val)
{
    i_pathposition = fminf(1.0f, fmaxf(0.0f, val));
}

void CInstance::SetPathPositionPrevious(float val)
{
    i_pathpositionprevious = fminf(1.0f, fmaxf(0.0f, val));
}

void CInstance::SetPathSpeed(float val)
{
    i_pathspeed = val;
}

// ============================================================================
// CInstance Debug Dump & Buffer Serialization
// ============================================================================

void CInstance::Dump(IConsole& csol)
{
    csol.Output("i_id                   = %d\n", i_id);
    csol.Output("i_spriteindex          = %d(%s)\n", i_spriteindex, Sprite_Name(i_spriteindex));
    csol.Output("i_imageindex           = %f\n", i_imageindex);
    csol.Output("i_imagespeed           = %f\n", i_imagespeed);
    csol.Output("i_imagescalex          = %f\n", i_imagescalex);
    csol.Output("i_imagescaley          = %f\n", i_imagescaley);
    csol.Output("i_imageangle           = %f\n", i_imageangle);
    csol.Output("i_imagealpha           = %f\n", i_imagealpha);
    csol.Output("i_imageblend           = %d\n", i_imageblend);
    csol.Output("i_maskindex            = %d\n", i_maskindex);
    csol.Output("i_depth                = %f\n", i_depth);
    csol.Output("i_precise              = %d\n", i_precise);
    csol.Output("i_x                    = %f\n", i_x);
    csol.Output("i_y                    = %f\n", i_y);
    csol.Output("i_xstart               = %f\n", i_xstart);
    csol.Output("i_ystart               = %f\n", i_ystart);
    csol.Output("i_xprevious            = %f\n", i_xprevious);
    csol.Output("i_yprevious            = %f\n", i_yprevious);
    csol.Output("i_direction            = %f\n", i_direction);
    csol.Output("i_speed                = %f\n", i_speed);
    csol.Output("i_friction             = %f\n", i_friction);
    csol.Output("i_gravitydir           = %f\n", i_gravitydir);
    csol.Output("i_gravity              = %f\n", i_gravity);
    csol.Output("i_hspeed               = %f\n", i_hspeed);
    csol.Output("i_vspeed               = %f\n", i_vspeed);
    csol.Output("i_bbox.left            = %d\n", i_bbox.left);
    csol.Output("i_bbox.right           = %d\n", i_bbox.right);
    csol.Output("i_bbox.top             = %d\n", i_bbox.top);
    csol.Output("i_bbox.bottom          = %d\n", i_bbox.bottom);
    csol.Output("i_visible              = %d\n", i_visible);
    csol.Output("i_solid                = %d\n", i_solid);
    csol.Output("i_persistent           = %d\n", i_persistent);
    csol.Output("i_objindex             = %d\n", i_objectindex, Object_Name(i_objectindex));

    for (int i = 0; i < MAXTIMER; ++i)
    {
        csol.Output("i_timer[%d]           = %d\n", i, i_timer[i]);
    }

    csol.Output("i_marked               = %d\n", i_marked);
    csol.Output("i_deactivated          = %d\n", i_deactivated);
    csol.Output("i_pathindex            = %d\n", i_pathindex);
    csol.Output("i_pathposition         = %f\n", i_pathposition);
    csol.Output("i_pathpositionprevious = %f\n", i_pathpositionprevious);
    csol.Output("i_pathspeed            = %f\n", i_pathspeed);
    csol.Output("i_pathscale            = %f\n", i_pathscale);
    csol.Output("i_pathorientation      = %f\n", i_pathorientation);
    csol.Output("i_pathend              = %d\n", i_pathend);
    csol.Output("i_pathxstart           = %f\n", i_pathxstart);
    csol.Output("i_pathystart           = %f\n", i_pathystart);
    csol.Output("i_timelineindex        = %d\n", i_timelineindex);
    csol.Output("i_timelineposition     = %f\n", i_timelineposition);
    csol.Output("i_timelinespeed        = %f\n", i_timelinespeed);
    csol.Output("i_timelinerunning\t     = %d\n", i_timelinerunning);
    csol.Output("i_timelineloop         = %d\n", i_timelineloop);

    if (m_yyvarsMap != NULL)
    {
        CHashMap<int, RValue*, 3>::CHashMapElementIterator it = m_yyvarsMap->get_iterator();
        int key = 0;
        RValue** ppV = m_yyvarsMap->iteratorGetNext(it, &key);
        while (ppV != NULL)
        {
            if (((*ppV)->kind & MASK_KIND_RVALUE) != VALUE_UNSET)
            {
                const char* pName = Code_Variable_Find_Name(NULL, -1, key + 100000);
                csol.Output("%s = ", pName);
                OutputValue(&csol, *ppV);
                csol.Output("\n");
            }
            ppV = m_yyvarsMap->iteratorGetNext(it, &key);
        }
    }
}

void CInstance::Serialise(IBuffer* _buffer)
{
    if (m_bbox_dirty)
    {
        Compute_BoundingBox(true);
    }

    _buffer->Write((int32)i_id);
    _buffer->Write(i_deactivated);
    _buffer->Write((int32)i_objectindex);
    _buffer->Write((int32)i_spriteindex);
    _buffer->Write(i_imageindex);
    _buffer->Write(i_imagespeed);
    _buffer->Write(i_imagescalex);
    _buffer->Write(i_imagescaley);
    _buffer->Write(i_imageangle);
    _buffer->Write(i_imagealpha);
    _buffer->Write((uint32)i_imageblend);
    _buffer->Write((int32)i_maskindex);
    _buffer->Write(i_depth);
    _buffer->Write(i_precise);
    _buffer->Write(i_x);
    _buffer->Write(i_y);
    _buffer->Write(i_xstart);
    _buffer->Write(i_ystart);
    _buffer->Write(i_xprevious);
    _buffer->Write(i_yprevious);
    _buffer->Write(i_direction);
    _buffer->Write(i_speed);
    _buffer->Write(i_friction);
    _buffer->Write(i_gravitydir);
    _buffer->Write(i_gravity);
    _buffer->Write(i_hspeed);
    _buffer->Write(i_vspeed);
    _buffer->Write(i_bbox.left);
    _buffer->Write(i_bbox.right);
    _buffer->Write(i_bbox.top);
    _buffer->Write(i_bbox.bottom);
    _buffer->Write(i_visible);
    _buffer->Write(i_solid);
    _buffer->Write(i_persistent);
    for (int i = 0; i < MAXTIMER; ++i)
    {
        _buffer->Write((int32)i_timer[i]);
    }
    _buffer->Write(i_marked);
    _buffer->Write((int32)i_pathindex);
    _buffer->Write(i_pathposition);
    _buffer->Write(i_pathpositionprevious);
    _buffer->Write(i_pathspeed);
    _buffer->Write(i_pathscale);
    _buffer->Write(i_pathorientation);
    _buffer->Write((int32)i_pathend);
    _buffer->Write(i_pathxstart);
    _buffer->Write(i_pathystart);
    _buffer->Write((int32)i_timelineindex);
    _buffer->Write(i_timelineprevposition);
    _buffer->Write(i_timelineposition);
    _buffer->Write(i_timelinespeed);
    _buffer->Write(i_timelinerunning);
    _buffer->Write(i_timelineloop);
    _buffer->Write(m_bOutsideRoom);
    _buffer->Write((int32)m_nLayerID);

    if (m_nvars != 0)
    {
        _buffer->Write((int32)g_nInstanceVariables);
        for (int i = 0; i < g_nInstanceVariables; ++i)
        {
            GetYYVar(i)->Serialise(_buffer);
        }
    }
}

void CInstance::DeSerialise(IBuffer* _buffer, bool _fCurrentRoom)
{
    i_id          = _buffer->ReadS32();
    i_deactivated = _buffer->ReadBool();
    int objind    = _buffer->ReadS32();
    SetObjectIndex(objind, _fCurrentRoom && !i_deactivated);

    i_spriteindex          = _buffer->ReadS32();
    i_imageindex           = _buffer->ReadFloat();
    i_imagespeed           = _buffer->ReadFloat();
    i_imagescalex          = _buffer->ReadFloat();
    i_imagescaley          = _buffer->ReadFloat();
    i_imageangle           = _buffer->ReadFloat();
    i_imagealpha           = _buffer->ReadFloat();
    i_imageblend           = _buffer->ReadU32();
    i_maskindex            = _buffer->ReadS32();
    i_depth                = _buffer->ReadFloat();
    i_precise              = _buffer->ReadBool();
    i_x                    = _buffer->ReadFloat();
    i_y                    = _buffer->ReadFloat();
    i_xstart               = _buffer->ReadFloat();
    i_ystart               = _buffer->ReadFloat();
    i_xprevious            = _buffer->ReadFloat();
    i_yprevious            = _buffer->ReadFloat();
    i_direction            = _buffer->ReadFloat();
    i_speed                = _buffer->ReadFloat();
    i_friction             = _buffer->ReadFloat();
    i_gravitydir           = _buffer->ReadFloat();
    i_gravity              = _buffer->ReadFloat();
    i_hspeed               = _buffer->ReadFloat();
    i_vspeed               = _buffer->ReadFloat();
    i_bbox.left            = _buffer->ReadS32();
    i_bbox.right           = _buffer->ReadS32();
    i_bbox.top             = _buffer->ReadS32();
    i_bbox.bottom          = _buffer->ReadS32();
    i_visible              = _buffer->ReadBool();
    i_solid                = _buffer->ReadBool();
    i_persistent           = _buffer->ReadBool();
    for (int i = 0; i < MAXTIMER; ++i)
    {
        i_timer[i] = _buffer->ReadS32();
    }
    i_marked               = _buffer->ReadBool();
    i_pathindex            = _buffer->ReadS32();
    i_pathposition         = _buffer->ReadFloat();
    i_pathpositionprevious = _buffer->ReadFloat();
    i_pathspeed            = _buffer->ReadFloat();
    i_pathscale            = _buffer->ReadFloat();
    i_pathorientation      = _buffer->ReadFloat();
    i_pathend              = _buffer->ReadS32();
    i_pathxstart           = _buffer->ReadFloat();
    i_pathystart           = _buffer->ReadFloat();
    i_timelineindex        = _buffer->ReadS32();
    i_timelineprevposition = _buffer->ReadFloat();
    i_timelineposition     = _buffer->ReadFloat();
    i_timelinespeed        = _buffer->ReadFloat();
    i_timelinerunning      = _buffer->ReadBool();
    i_timelineloop         = _buffer->ReadBool();
    m_bOutsideRoom         = _buffer->ReadBool();
    m_nLayerID             = _buffer->ReadS32();

    if (m_nvars != 0)
    {
        int num = _buffer->ReadS32();
        if (num != g_nInstanceVariables)
        {
            dbg_csol.Output("WARNING! game_load variable mismatch - unpredictable results!");
        }
        for (int i = 0; i < num; ++i)
        {
            GetYYVar(i)->DeSerialise(_buffer);
        }
    }
}

// ============================================================================
// CInstance Movement & Path Following
// ============================================================================

void CInstance::SetPosition(float _newx, float _newy)
{
    SkeletonAnimation();
    if ((m_pSkeletonAnimation != NULL) || (i_x != _newx) || (i_y != _newy))
    {
        i_x = _newx;
        i_y = _newy;
        SetDirtyBBox(true);
    }
}

void CInstance::AddTo_Speed(float _dir, float _amount)
{
    float rad = (_dir * 3.14159265f) / 180.0f;
    i_hspeed += _amount * cosf(rad);
    i_vspeed -= _amount * sinf(rad);
    Compute_Speed1();
}

void CInstance::Adapt_Speed()
{
    if (i_friction != 0.0f)
    {
        float ns;
        if (i_speed > 0.0f)
        {
            ns = i_speed - i_friction;
        }
        else
        {
            ns = i_speed + i_friction;
        }

        if (((i_speed > 0.0f) && (ns < 0.0f)) || ((i_speed < 0.0f) && (ns > 0.0f)))
        {
            SetSpeed(0.0f);
        }
        else if (i_speed != 0.0f)
        {
            SetSpeed(ns);
        }
    }

    if (i_gravity != 0.0f)
    {
        AddTo_Speed(i_gravitydir, i_gravity);
    }
}

void CInstance::Assign_Path(int ind, float speed, float scale, float orient, bool relative, int endact)
{
    i_pathindex = ind;
    if (ind < 0)
    {
        return;
    }

    CPath* pPath = Path_Data(ind);
    if ((pPath == NULL) || (pPath->GetPathLength() <= 0.0f))
    {
        i_pathindex = -1;
        return;
    }

    i_pathspeed = speed;
    float startPos = (speed < 0.0f) ? 1.0f : 0.0f;
    i_pathposition         = startPos;
    i_pathpositionprevious = startPos;
    i_pathscale            = scale;
    if (scale < 0.0f)
    {
        i_pathindex = -1;
        return;
    }

    i_pathorientation = orient;
    i_pathend         = endact;

    if (relative)
    {
        i_pathxstart = i_x;
        i_pathystart = i_y;
    }
    else
    {
        if (speed >= 0.0f)
        {
            SetPosition(pPath->XPosition(0.0f), pPath->YPosition(0.0f));
        }
        else
        {
            SetPosition(pPath->XPosition(1.0f), pPath->YPosition(1.0f));
        }
        i_pathxstart = pPath->XPosition(0.0f);
        i_pathystart = pPath->YPosition(0.0f);
    }
}

bool CInstance::Adapt_Path()
{
    if (i_pathindex < 0)
    {
        return false;
    }

    CPath* pPath = Path_Data(i_pathindex);
    if ((pPath == NULL) || (pPath->GetPathLength() <= 0.0f))
    {
        return false;
    }

    float rad = (i_pathorientation * 3.14159265f) / 180.0f;
    float xx = 0.0f;
    float yy = 0.0f;
    float sp = 0.0f;
    pPath->GetPosition(i_pathposition, xx, yy, sp);

    sp = sp / (i_pathscale * 100.0f);
    i_pathposition += (sp * i_pathspeed) / pPath->GetPathLength();

    bool endReached = false;
    if ((i_pathposition >= 1.0f) || (i_pathposition <= 0.0f))
    {
        if (i_pathspeed != 0.0f)
        {
            endReached = true;
        }

        switch (i_pathend)
        {
        case 0:
            if (i_pathspeed < 0.0f)
            {
                i_pathposition = 0.0f;
                i_pathindex    = -1;
            }
            else if (i_pathspeed != 0.0f)
            {
                i_pathposition = 1.0f;
                i_pathindex    = -1;
            }
            break;

        case 1:
            if (i_pathposition < 0.0f)
            {
                i_pathposition += 1.0f;
            }
            else
            {
                i_pathposition -= 1.0f;
            }
            break;

        case 2:
        {
            xx = pPath->XPosition(1.0f) - pPath->XPosition(0.0f);
            yy = pPath->YPosition(1.0f) - pPath->YPosition(0.0f);
            float dx = i_pathscale * (xx * cosf(rad) + yy * sinf(rad));
            float dy = i_pathscale * (yy * cosf(rad) - xx * sinf(rad));
            if (i_pathposition < 0.0f)
            {
                i_pathxstart   -= dx;
                i_pathystart   -= dy;
                i_pathposition += 1.0f;
            }
            else
            {
                i_pathxstart   += dx;
                i_pathystart   += dy;
                i_pathposition -= 1.0f;
            }
            break;
        }

        case 3:
            if (i_pathposition < 0.0f)
            {
                i_pathposition = -i_pathposition;
                i_pathspeed    = (float)fabs((double)i_pathspeed);
            }
            else
            {
                i_pathposition = 2.0f - i_pathposition;
                i_pathspeed    = -(float)fabs((double)i_pathspeed);
            }
            break;

        default:
            i_pathposition = 1.0f;
            i_pathindex    = -1;
            break;
        }
    }

    pPath->GetPosition(i_pathposition, xx, yy, sp);
    xx -= pPath->XPosition(0.0f);
    yy -= pPath->YPosition(0.0f);

    float newx = i_pathxstart + i_pathscale * (xx * cosf(rad) + yy * sinf(rad));
    float newy = i_pathystart + i_pathscale * (yy * cosf(rad) - xx * sinf(rad));

    SetHspeed(newx - i_x);
    SetVspeed(newy - i_y);
    SetSpeed(0.0f);
    SetPosition(newx, newy);

    return endReached;
}

// ============================================================================
// CInstance Collision Detection
// ============================================================================

bool InEll(YYRECT* r, int x, int y)
{
    double cx = (double)((r->left + r->right) / 2);
    double cy = (double)((r->top + r->bottom) / 2);
    double rx = (double)((r->right - r->left) / 2);
    double ry = (double)((r->bottom - r->top) / 2);
    double dx = ((double)x - cx) / rx;
    double dy = ((double)y - cy) / ry;
    return (dx * dx + dy * dy) <= 1.0;
}

bool CInstance::Collision_Point(float x, float y, bool prec)
{
    CSkeletonInstance* pSkel = SkeletonAnimation();
    if (pSkel != NULL)
    {
        CInstance* pPrevDraw = CSkeletonSprite::GetDrawInstance();
        CSkeletonSprite::SetDrawInstance(this);
        if (pSkel->ComputeBoundingBox(&i_bbox, (int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle))
        {
            m_bbox_dirty = false;
            i_precise    = true;
        }
        CSkeletonSprite::SetDrawInstance(pPrevDraw);
    }

    if (m_bbox_dirty)
    {
        Compute_BoundingBox(true);
    }

    if (x >= (float)(i_bbox.right + 1))  return false;
    if (x <  (float)i_bbox.left)         return false;
    if (y >= (float)(i_bbox.bottom + 1)) return false;
    if (y <  (float)i_bbox.top)          return false;
    if (i_marked)                        return false;

    CSprite* pSpr = (i_maskindex >= 0) ? Sprite_Data(i_maskindex) : Sprite_Data(i_spriteindex);
    if ((pSpr == NULL) || (pSpr->i_numb == 0))
    {
        return false;
    }

    if (!prec)
    {
        return true;
    }

    if (!pSpr->i_colcheck)
    {
        return true;
    }

    if (pSkel != NULL)
    {
        return pSkel->PointCollision((int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle, x, y);
    }

    return pSpr->PreciseCollisionPoint(
        (int)i_imageindex,
        &i_bbox,
        (int)lrint((double)i_x),
        (int)lrint((double)i_y),
        i_imagescalex,
        i_imagescaley,
        i_imageangle,
        (int)lrint((double)x),
        (int)lrint((double)y));
}

bool CInstance::Collision_Rectangle(float x1, float y1, float x2, float y2, bool prec)
{
    CSkeletonInstance* pSkel = SkeletonAnimation();
    if (pSkel != NULL)
    {
        CInstance* pPrevDraw = CSkeletonSprite::GetDrawInstance();
        CSkeletonSprite::SetDrawInstance(this);
        if (pSkel->ComputeBoundingBox(&i_bbox, (int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle))
        {
            m_bbox_dirty = false;
            i_precise    = true;
        }
        CSkeletonSprite::SetDrawInstance(pPrevDraw);
    }

    if (m_bbox_dirty)
    {
        Compute_BoundingBox(true);
    }

    float bl = fminf(x1, x2);
    float br = fmaxf(x1, x2);
    float bt = fminf(y1, y2);
    float bb = fmaxf(y1, y2);

    if (bl >= (float)(i_bbox.right + 1))  return false;
    if (br <  (float)i_bbox.left)         return false;
    if (bt >= (float)(i_bbox.bottom + 1)) return false;
    if (bb <  (float)i_bbox.top)          return false;
    if (i_marked)                         return false;

    if (!prec)
    {
        return true;
    }

    if (!i_precise)
    {
        return true;
    }

    CSprite* pSpr = (i_maskindex >= 0) ? Sprite_Data(i_maskindex) : Sprite_Data(i_spriteindex);
    if ((pSpr == NULL) || (pSpr->i_numb == 0))
    {
        return false;
    }

    YYRECT rr;
    rr.left   = (int32)lrint((double)bl);
    rr.top    = (int32)lrint((double)bt);
    rr.right  = (int32)lrint((double)br);
    rr.bottom = (int32)lrint((double)bb);

    if (pSkel != NULL)
    {
        return pSkel->RectangleCollision(
            (int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle, x1, y1, x2, y2);
    }

    return pSpr->PreciseCollisionRectangle(
        (int)i_imageindex,
        &i_bbox,
        (int)lrint((double)i_x),
        (int)lrint((double)i_y),
        i_imagescalex,
        i_imagescaley,
        i_imageangle,
        &rr);
}

bool CInstance::Collision_Ellipse(float x1, float y1, float x2, float y2, bool prec)
{
    CSkeletonInstance* pSkel = SkeletonAnimation();
    if (pSkel != NULL)
    {
        CInstance* pPrevDraw = CSkeletonSprite::GetDrawInstance();
        CSkeletonSprite::SetDrawInstance(this);
        if (pSkel->ComputeBoundingBox(&i_bbox, (int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle))
        {
            m_bbox_dirty = false;
            i_precise    = true;
        }
        CSkeletonSprite::SetDrawInstance(pPrevDraw);
    }

    if (m_bbox_dirty)
    {
        Compute_BoundingBox(true);
    }

    float bl = fminf(x1, x2);
    float br = fmaxf(x1, x2);
    float bt = fminf(y1, y2);
    float bb = fmaxf(y1, y2);

    if (bl >= (float)(i_bbox.right + 1))  return false;
    if (br <  (float)i_bbox.left)         return false;
    if (bt >= (float)(i_bbox.bottom + 1)) return false;
    if (bb <  (float)i_bbox.top)          return false;
    if (i_marked)                         return false;

    if ((lrint((double)x1) == lrint((double)x2)) || (lrint((double)y1) == lrint((double)y2)))
    {
        return Collision_Rectangle(x1, y1, x2, y2, prec);
    }

    YYRECT r;
    r.left   = (int32)lrint((double)bl);
    r.top    = (int32)lrint((double)bt);
    r.right  = (int32)lrint((double)br);
    r.bottom = (int32)lrint((double)bb);

    float mx = (x1 + x2) * 0.5f;
    float my = (y1 + y2) * 0.5f;

    bool hit = false;
    if (((mx >= (float)i_bbox.left) && (mx <= (float)i_bbox.right)) ||
        ((my >= (float)i_bbox.top)  && (my <= (float)i_bbox.bottom)))
    {
        hit = true;
    }
    else if (InEll(&r, i_bbox.left,  i_bbox.top) ||
             InEll(&r, i_bbox.left,  i_bbox.bottom) ||
             InEll(&r, i_bbox.right, i_bbox.top) ||
             InEll(&r, i_bbox.right, i_bbox.bottom))
    {
        hit = true;
    }

    if (!hit)
    {
        return false;
    }

    if (!prec)
    {
        return true;
    }

    if (!i_precise)
    {
        return true;
    }

    YYRECT _rr;
    _rr.left   = (int32)lrint((double)bl);
    _rr.top    = (int32)lrint((double)bt);
    _rr.right  = (int32)lrint((double)br);
    _rr.bottom = (int32)lrint((double)bb);

    if (pSkel != NULL)
    {
        return pSkel->EllipseCollision(
            (int)i_imageindex,
            (float)lrint((double)i_x),
            (float)lrint((double)i_y),
            i_imagescalex,
            i_imagescaley,
            i_imageangle,
            &_rr);
    }

    CSprite* pSpr = (i_maskindex >= 0) ? Sprite_Data(i_maskindex) : Sprite_Data(i_spriteindex);
    if ((pSpr == NULL) || (pSpr->i_numb == 0))
    {
        return false;
    }

    return pSpr->PreciseCollisionEllipse(
        (int)i_imageindex,
        &i_bbox,
        (int)lrint((double)i_x),
        (int)lrint((double)i_y),
        i_imagescalex,
        i_imagescaley,
        i_imageangle,
        &_rr);
}

bool CInstance::Collision_Line(float x1, float y1, float x2, float y2, bool prec)
{
    CSkeletonInstance* pSkel = SkeletonAnimation();
    if (pSkel != NULL)
    {
        CInstance* pPrevDraw = CSkeletonSprite::GetDrawInstance();
        CSkeletonSprite::SetDrawInstance(this);
        if (pSkel->ComputeBoundingBox(&i_bbox, (int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle))
        {
            m_bbox_dirty = false;
            i_precise    = true;
        }
        CSkeletonSprite::SetDrawInstance(pPrevDraw);
    }

    if (m_bbox_dirty)
    {
        Compute_BoundingBox(true);
    }

    float r1 = (float)(i_bbox.right + 1);
    float b1 = (float)(i_bbox.bottom + 1);

    if (fminf(x1, x2) >= r1)                 return false;
    if (fmaxf(x1, x2) <  (float)i_bbox.left) return false;
    if (fminf(y1, y2) >= b1)                 return false;
    if (fmaxf(y1, y2) <  (float)i_bbox.top)  return false;
    if (i_marked)                            return false;

    float lx1, ly1, lx2, ly2;
    if (x1 <= x2)
    {
        lx1 = x1; ly1 = y1;
        lx2 = x2; ly2 = y2;
    }
    else
    {
        lx1 = x2; ly1 = y2;
        lx2 = x1; ly2 = y1;
    }

    if (lx1 < (float)i_bbox.left)
    {
        ly1 += ((float)i_bbox.left - lx1) * ((ly2 - ly1 + 1.0f) / (lx2 - lx1 + 1.0f));
        lx1  = (float)i_bbox.left;
    }
    if (lx2 > r1)
    {
        ly2 += ((ly2 - ly1 + 1.0f) / (lx2 - lx1 + 1.0f)) * (r1 - lx2);
        lx2  = r1;
    }

    if ((ly1 < (float)i_bbox.top) && (ly2 < (float)i_bbox.top))
    {
        return false;
    }
    if ((ly1 >= b1) && (ly2 >= b1))
    {
        return false;
    }

    CSprite* pSpr = (i_maskindex >= 0) ? Sprite_Data(i_maskindex) : Sprite_Data(i_spriteindex);
    if ((pSpr == NULL) || (pSpr->i_numb == 0))
    {
        return false;
    }

    if (pSpr->i_rotatedBounds || pSpr->i_colcheck)
    {
        if (!SeparatingAxisCollisionLine(this, lx1, ly1, lx2, ly2))
        {
            return false;
        }
    }

    if (!prec)
    {
        return true;
    }

    if (!i_precise)
    {
        return true;
    }

    if (pSkel != NULL)
    {
        return pSkel->LineCollision(
            (int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle, lx1, ly1, lx2, ly2);
    }

    return pSpr->PreciseCollisionLine(
        (int)i_imageindex,
        &i_bbox,
        (int)lrint((double)i_x),
        (int)lrint((double)i_y),
        i_imagescalex,
        i_imagescaley,
        i_imageangle,
        (int)lrint((double)lx1),
        (int)lrint((double)ly1),
        (int)lrint((double)lx2),
        (int)lrint((double)ly2));
}

bool CInstance::Collision_Skeleton(CInstance* inst, bool prec)
{
    CSkeletonInstance* pSelfSkel  = SkeletonAnimation();
    CSkeletonInstance* pOtherSkel = inst->SkeletonAnimation();

    CInstance* pPrevDraw = CSkeletonSprite::GetDrawInstance();
    CSkeletonSprite::SetDrawInstance(this);
    if (pSelfSkel->ComputeBoundingBox(&i_bbox, (int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle))
    {
        m_bbox_dirty = false;
        i_precise    = true;
    }

    CSkeletonSprite::SetDrawInstance(inst);
    if ((pOtherSkel != NULL) &&
        pOtherSkel->ComputeBoundingBox(&inst->i_bbox, (int)inst->i_imageindex, inst->i_x, inst->i_y,
                                       inst->i_imagescalex, inst->i_imagescaley, inst->i_imageangle))
    {
        inst->m_bbox_dirty = false;
        inst->i_precise    = true;
    }
    CSkeletonSprite::SetDrawInstance(pPrevDraw);

    if (m_bbox_dirty)
    {
        Compute_BoundingBox(true);
    }
    if (inst->m_bbox_dirty)
    {
        inst->Compute_BoundingBox(true);
    }

    if (inst->i_bbox.left   >= i_bbox.right + 1)  return false;
    if (inst->i_bbox.right  <  i_bbox.left)       return false;
    if (inst->i_bbox.top    >= i_bbox.bottom + 1) return false;
    if (inst->i_bbox.bottom <  i_bbox.top)        return false;

    CSprite* pOtherSpr = (inst->i_maskindex >= 0) ? Sprite_Data(inst->i_maskindex) : Sprite_Data(inst->i_spriteindex);
    if ((pOtherSpr == NULL) || (pOtherSpr->i_numb == 0))
    {
        return false;
    }

    if (!prec)
    {
        return true;
    }

    CSprite* pSelfSpr = Sprite_Data(i_spriteindex);
    if (!pSelfSpr->i_colcheck && !pOtherSpr->i_colcheck)
    {
        return true;
    }

    if (pOtherSkel != NULL)
    {
        return pSelfSkel->SkeletonCollision(
            (int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle,
            pOtherSkel, (int)inst->i_imageindex, inst->i_x, inst->i_y,
            inst->i_imagescalex, inst->i_imagescaley, inst->i_imageangle);
    }

    return SkeletonAnimation()->SpriteCollision(
        (int)i_imageindex, i_x, i_y, i_imagescalex, i_imagescaley, i_imageangle,
        pOtherSpr, &inst->i_bbox, (int)inst->i_imageindex, inst->i_x, inst->i_y,
        inst->i_imagescalex, inst->i_imagescaley, inst->i_imageangle);
}

bool CInstance::Collision_Instance(CInstance* inst, bool prec)
{
    CProfiler::ScopeBlock __prof(ePRF_Collision_Instance);

    if ((this == inst) || i_marked || inst->i_marked)
    {
        return false;
    }

    if (SkeletonAnimation() != NULL)
    {
        return Collision_Skeleton(inst, prec);
    }
    if (inst->SkeletonAnimation() != NULL)
    {
        return inst->Collision_Skeleton(this, prec);
    }

    if (inst->m_bbox_dirty)
    {
        inst->Compute_BoundingBox(true);
    }
    if (m_bbox_dirty)
    {
        Compute_BoundingBox(true);
    }

    if (inst->i_bbox.left   >= i_bbox.right + 1)  return false;
    if (inst->i_bbox.right  <  i_bbox.left)       return false;
    if (inst->i_bbox.top    >= i_bbox.bottom + 1) return false;
    if (inst->i_bbox.bottom <  i_bbox.top)        return false;

    CSprite* pSpr1 = (i_maskindex >= 0) ? Sprite_Data(i_maskindex) : Sprite_Data(i_spriteindex);
    if ((pSpr1 == NULL) || (pSpr1->i_numb == 0))
    {
        return false;
    }

    CSprite* pSpr2 = (inst->i_maskindex >= 0) ? Sprite_Data(inst->i_maskindex) : Sprite_Data(inst->i_spriteindex);
    if ((pSpr2 == NULL) || (pSpr2->i_numb == 0))
    {
        return false;
    }

    if (pSpr1->i_rotatedBounds || pSpr2->i_rotatedBounds || pSpr1->i_colcheck || pSpr2->i_colcheck)
    {
        if (!SeparatingAxisCollision(this, inst))
        {
            return false;
        }
    }

    if (!prec)
    {
        return true;
    }

    if (!pSpr1->i_colcheck && !pSpr2->i_colcheck)
    {
        return true;
    }

    if (option_use_fast_collision && !option_fast_collision_compatibility)
    {
        return pSpr1->PreciseCollision(
            (int)i_imageindex, &i_bbox, (int)i_x, (int)i_y, i_imagescalex, i_imagescaley, i_imageangle,
            pSpr2, (int)inst->i_imageindex, &inst->i_bbox, (int)inst->i_x, (int)inst->i_y,
            inst->i_imagescalex, inst->i_imagescaley, inst->i_imageangle);
    }

    return pSpr1->PreciseCollision(
        (int)i_imageindex, &i_bbox, (int)lrint((double)i_x), (int)lrint((double)i_y),
        i_imagescalex, i_imagescaley, i_imageangle,
        pSpr2, (int)inst->i_imageindex, &inst->i_bbox,
        (int)lrint((double)inst->i_x), (int)lrint((double)inst->i_y),
        inst->i_imagescalex, inst->i_imagescaley, inst->i_imageangle);
}

// ============================================================================
// CInstance ID Registry Management & Teardown
// ============================================================================

void CInstance::SetID(int Value, bool _active)
{
    if (_active)
    {
        Remove(this);
        i_id = Value;
        Add(this);
    }
    else
    {
        i_id = Value;
    }
}

void FINALIZE_Instance_Class()
{
    Hash<CInstance>::iterator iter = CInstance::ms_ID2Instance.GetIterator();
    while (*iter != NULL)
    {
        CInstance* pInst = *iter;
        iter.Next();
        CInstance::ms_ID2Instance.Delete(pInst->GetID(), eDelete_delete);
    }
    CInstance::ms_ID2Instance.Clear(eDelete_delete);
}
