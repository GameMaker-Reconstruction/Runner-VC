#ifndef __INSTANCE_CLASS_H__
#define __INSTANCE_CLASS_H__

// ============================================================================
// Files/Instance/Instance_Class.h
// Core runtime object and instance hierarchy:
//   - CInstanceBase         (sizeof == 8)
//   - YYObjectBase          (sizeof == 100)
//   - CInstance             (sizeof == 432)
//   - __ContextStackHelper  (sizeof == 1)
//   - CGCGeneration         (sizeof == 80)
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Platform/MemoryManager.h"
#include "Platform/SLinkedList.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/LLVM/YYSlot.h"
#include "Files/Support/yoyo_linked_list.h"
#include "Files/Support/yoyo_unordered_hash.h"

// Forward declarations for peer engine types
class CInstance;
class YYObjectBase;
struct RVariable;
class IBuffer;
class CPhysicsObject;
class CSkeletonInstance;
class CCode;
class CRoom;
class CEvent;

struct real_pcre8_or_16;
typedef real_pcre8_or_16 pcre;
struct pcre_extra;

// Include peer Object_Class.h when available, otherwise supply an exact
// helpers (AddToObjType, RemoveFromObjType, IsAncestor) compile cleanly.
#include "Files/Object/Object_Class.h"

// External helpers invoked by inline methods in this header
extern void CollisionMarkDirty(CInstance* _pInst);
YYCEXTERN void PushContextStack(YYObjectBase* _pObj);
YYCEXTERN void PopContextStack();

// ============================================================================
// Constants & Enums (Files/Instance/Instance_Class.h:34-86)
// ============================================================================

const int GC_GENS  = 4;
const int MAXTIMER = 12;

enum EObjectBaseFlags
{
    EOBF_NONE             = 0,
    EOBF_EXTENSIBLE       = 1,
    EOBF_HAVE_RUN_DISPOSE = 2,
};

enum EJSRetValBool
{
    EJSRVB_FALSE      = 0,
    EJSRVB_TRUE       = 1,
    EJSRVB_TYPE_ERROR = 2,
};

enum EHasInstanceRetVal
{
    E_FALSE      = 0,
    E_TRUE       = 1,
    E_TYPE_ERROR = 2,
};

typedef void          GetOwnPropertyFunc(YYObjectBase*, RValue*, const char*);
typedef void          DeletePropertyFunc(YYObjectBase*, RValue*, const char*, bool);
typedef EJSRetValBool DefineOwnPropertyFunc(YYObjectBase*, const char*, RValue*, bool);
typedef void*         TPointerToObject;

// Explicit CHashMap key hash/compare specializations implemented in Instance_Class.cpp
template <> unsigned int CHashMapCalculateHash<YYObjectBase*>(YYObjectBase* _k);
template <> unsigned int CHashMapCalculateHash<int>(int i);
template <> bool         CHashMapCompareKeys<YYObjectBase*>(YYObjectBase* _k, YYObjectBase* _k2);

// ============================================================================
// CInstanceBase (Files/Instance/Instance_Class.h:41, sizeof == 8)
// ============================================================================

#ifndef __defined_CInstanceBase__
#define __defined_CInstanceBase__
class CInstanceBase
{
public:
    RValue* yyvars;

    virtual ~CInstanceBase() {}

    RValue& GetYYVarRef(int index)
    {
        if (yyvars != NULL)
        {
            return yyvars[index];
        }
        return InternalGetYYVarRef(index);
    }

    virtual RValue& InternalGetYYVarRef(int index) = 0;
};
#endif // __defined_CInstanceBase__

// ============================================================================
// YYObjectBase (Files/Instance/Instance_Class.h:104, sizeof == 100)
// Base class for dynamic VM/JS objects, script refs, and GML instances.
// ============================================================================

class YYObjectBase : public CInstanceBase
{
public:
    YYObjectBase*              m_pNextObject;
    YYObjectBase*              m_pPrevObject;
    const char*                m_pStackTrace;
    const char*                m_pVMStackTrace;
    YYObjectBase*              m_prototype;
    pcre*                      m_pcre;
    pcre_extra*                m_pcreExtra;
    uint32                     m_nvars;
    uint32                     m_flags;
    uint32                     m_capacity;
    uint32                     m_visited;
    uint32                     m_visitedGC;
    int32                      m_GCgen;
    int32                      m_GCcreationframe;
    const char*                m_class;
    int                        m_slot;
    int                        m_kind;
    GetOwnPropertyFunc*        m_getOwnProperty;
    DeletePropertyFunc*        m_deleteProperty;
    DefineOwnPropertyFunc*     m_defineOwnProperty;
    int                        m_rvalueInitType;
    int                        m_curSlot;
    CHashMap<int, RValue*, 3>* m_yyvarsMap;

    static uint32        ms_currentCounter;
    static YYObjectBase* ms_pFreeList;

    YYObjectBase(int _size = 0, int _kind = VALUE_UNSET);
    virtual ~YYObjectBase();

    void AllocVars();

    RValue* GetYYVar(int index)
    {
        if (yyvars != NULL)
        {
            return &yyvars[index];
        }
        return InternalGetYYVar(index);
    }

    RValue* InternalGetYYVar(int index);
    virtual RValue& InternalGetYYVarRef(int index);

    bool    HasValue(const char* _pName);
    RValue* FindValue(const char* _pName);
    RValue* FindOrAllocValue(const char* _pName);

    void Add(const char* _pName, YYObjectBase* _pObj, int _flags = ERV_Enumerable);
    void Add(const char* _pName, const char* _pString, int _flags = ERV_Enumerable);
    void Add(const char* _pName, bool _bool, int _flags = ERV_Enumerable);
    void Add(const char* _pName, int _val, int _flags = ERV_Enumerable);
    void Add(const char* _pName, int64 _v64, int _flags = ERV_Enumerable);
    void Add(const char* _pName, double _val, int _flags = ERV_Enumerable);
    void Add(const char* _pName, void* _pPtr, int _flags = ERV_Enumerable);
    void Add(const char* _pName, RValue& _rv, int _flags = ERV_Enumerable);
    void AddNull(const char* _pName, int _flags = ERV_Enumerable);

    bool IsExtensible();
    void AssignVars(YYObjectBase* inst);

    void Mark4GC(uint32* _pM, int _numObjects);
    void MarkThisOnly4GC(uint32* _pM, int _numObjects);
    void MarkOnlyChildren4GC(uint32* _pM, int _numObjects);
    void Mark4GenGC(uint32** _ppM, int _numObjects, YYObjectBase* _pContainer = NULL);

    static YYObjectBase* Alloc(uint32 _n, int _kind = VALUE_UNSET, bool force_allocate_yyvars = false);
    static void          Free(YYObjectBase* _pO);
    static void          FreeVars(YYObjectBase* _pO,
                                  RValue** _ppRVFreeList = NULL,
                                  RValue** _ppRVFreeListTail = NULL,
                                  RVariable** __ppRVariableFreeList = NULL,
                                  RVariable** __ppRVariableFreeListTail = NULL);
    static RValue        GetDispose(YYObjectBase* _pO);
    static void          FreeAll();
};

// ============================================================================
// CInstance (Files/Instance/Instance_Class.h:202, sizeof == 432)
// Runtime representation of a GameMaker object instance.
// ============================================================================

class CInstance : public YYObjectBase
{
public:
    bool               m_bbox_dirty;
    bool               i_visible;
    bool               i_solid;
    bool               i_persistent;
    bool               i_marked;
    bool               i_deactivated;
    bool               i_beingDestroyed;
    bool               m_Persistent_done;
    bool               m_Created;
    int64              m_CreateCounter;

    static int64 ms_CurrentCreateCounter;
    static int64 IncCreateCounter() { return ms_CurrentCreateCounter++; }

    int                i_id;
    int                i_objectindex;
    CObjectGM*         m_pObject;
    CPhysicsObject*    m_pPhysicsObject;
    CSkeletonInstance* m_pSkeletonAnimation;

    int                i_spriteindex;
    float              i_imageindex;
    float              i_imagespeed;
    float              i_imagescalex;
    float              i_imagescaley;
    float              i_imageangle;
    float              i_imagealpha;
    unsigned int       i_imageblend;
    int                i_maskindex;
    bool               i_precise;
    float              i_x;
    float              i_y;
    float              i_xstart;
    float              i_ystart;
    float              i_xprevious;
    float              i_yprevious;
    float              i_direction;
    float              i_speed;
    float              i_friction;
    float              i_gravitydir;
    float              i_gravity;
    float              i_hspeed;
    float              i_vspeed;
    YYRECT             i_bbox;
    int                i_timer[MAXTIMER];
    int                i_pathindex;
    float              i_pathposition;
    float              i_pathpositionprevious;
    float              i_pathspeed;
    float              i_pathscale;
    float              i_pathorientation;
    int                i_pathend;
    float              i_pathxstart;
    float              i_pathystart;
    int                i_timelineindex;
    float              i_timelineprevposition;
    float              i_timelineposition;
    float              i_timelinespeed;
    bool               i_timelinerunning;
    bool               i_timelineloop;
    bool               m_bOutsideRoom;
    CCode*             i_initcode;
    CCode*             i_precreatecode;
    CObjectGM*         m_pOldObject;

    void Compute_BoundingBox(bool update_collision_tree = true);
    void Compute_Speed1();
    void Compute_Speed2();

    int                m_nMouseOver;
    int                m_nLayerID;
    bool               m_bOnActiveLayer;

    CInstance(float xx, float yy, int id, int objectind, bool _AddObjectLink = true);
    virtual ~CInstance();

    void CreatePhysicsBody(CRoom* _pRoom);
    void RebuildPhysicsBody(CRoom* _pRoom);

    CInstance*         m_pNext;
    CInstance*         m_pPrev;
    float              i_depth;
    float              i_currentdepth;
    unsigned int       m_collisionTestNumber;
    SLink              m_collisionLink;
    SLink              m_dirtyLink;
    SLink              m_withLink;

    static int             ms_markedCount;
    static Hash<CInstance> ms_ID2Instance;

    // Intrusive list accessors
    CInstance* GetNext() { return m_pNext; }
    void       SetNext(CInstance* _pNewNext) { m_pNext = _pNewNext; }
    CInstance* GetPrev() { return m_pPrev; }
    void       SetPrev(CInstance* _pNewPrev) { m_pPrev = _pNewPrev; }

    // Physics body accessors
    void            SetPhysicsObject(CPhysicsObject* pPO) { m_pPhysicsObject = pPO; }
    CPhysicsObject* GetPhysicsObject() const { return m_pPhysicsObject; }

    // Object type membership helpers
    void AddToObjType() { m_pObject->AddInstance(this); }
    void RemoveFromObjType() { m_pObject->RemoveInstance(this); }

    // Lifecycle & state flags
    bool GetMarked() { return i_marked; }
    void SetMarked(bool m) { i_marked = m; if (m) ms_markedCount++; }

    bool GetCreated() { return m_Created; }
    void SetCreated(bool _created) { m_Created = _created; }
    bool GetPersistend_Done() { return m_Persistent_done; }
    void SetPersistend_Done(bool _value) { m_Persistent_done = _value; }

    bool GetDirtyBBox() { return m_bbox_dirty; }
    void SetDirtyBBox(bool _dirty) { m_bbox_dirty = _dirty; if (_dirty) CollisionMarkDirty(this); }

    int  GetID() { return i_id; }
    void SetIDEx(int _val) { i_id = _val; }
    void SetID(int Value, bool _active = true);

    // Sprite / rendering properties
    int          GetSpriteIndex() { return i_spriteindex; }
    void         SetImageIndex(float value) { i_imageindex = value; }
    float        GetImageIndex() { return i_imageindex; }
    void         SetImageSpeed(float value) { i_imagespeed = value; }
    float        GetImageSpeed() { return i_imagespeed; }
    float        GetImageScaleX() { return i_imagescalex; }
    float        GetImageScaleY() { return i_imagescaley; }
    float        GetImageAngle() { return i_imageangle; }
    float        GetImageAlpha() { return i_imagealpha; }
    void         SetImageAlpha(float val) { i_imagealpha = val; }
    int          GetMaskIndex() { return i_maskindex; }
    float        GetDepth() { return i_depth; }
    void         SetDepth(float val) { i_depth = val; }
    bool         GetPrecise() { return i_precise; }

    // Kinematics properties
    float GetX() { return i_x; }
    void  SetX(float val) { i_x = val; }
    float GetY() { return i_y; }
    void  SetY(float val) { i_y = val; }
    float GetXprevious() { return i_xprevious; }
    void  SetXprevious(float val) { i_xprevious = val; }
    float GetYprevious() { return i_yprevious; }
    void  SetYprevious(float val) { i_yprevious = val; }
    float GetXstart() { return i_xstart; }
    void  SetXstart(float val) { i_xstart = val; }
    float GetYstart() { return i_ystart; }
    void  SetYstart(float val) { i_ystart = val; }
    float GetDirection() { return i_direction; }
    float GetSpeed() { return i_speed; }
    float GetHspeed() { return i_hspeed; }
    float GetVspeed() { return i_vspeed; }
    float GetFriction() { return i_friction; }
    void  SetFriction(float val) { i_friction = val; }
    float GetGravity() { return i_gravity; }
    void  SetGravity(float val) { i_gravity = val; }
    float GetGravityDir() { return i_gravitydir; }
    void  SetGravityDir(float val) { i_gravitydir = val; }

    // Visibility / solid / persistence / activation
    void SetVisible(bool val) { i_visible = val; }
    bool GetVisible() { return i_visible; }
    bool GetSolid() { return i_solid; }
    void SetSolid(bool val) { i_solid = val; }
    bool GetPersistent() { return i_persistent; }
    void SetPersistent(bool val) { i_persistent = val; }
    int  GetObjectIndex() { return i_objectindex; }
    bool GetDeactivated() { return i_deactivated; }
    void SetDeactivated(bool value);

    // Path state
    void  SetPathIndex(int val) { i_pathindex = val; }
    int   GetPathIndex() { return i_pathindex; }
    void  SetPathPositionEx(float val) { i_pathposition = val; }
    float GetPathPosition() { return i_pathposition; }
    void  SetPathPositionPreviousEx(float val) { i_pathpositionprevious = val; }
    float GetPathPositionPrevious() { return i_pathpositionprevious; }
    float GetPathSpeed() { return i_pathspeed; }
    void  SetPathScale(float val) { i_pathscale = val; }
    float GetPathScale() { return i_pathscale; }
    void  SetPathOrientation(float val) { i_pathorientation = val; }
    float GetPathOrientation() { return i_pathorientation; }
    void  SetPathEnd(int val) { i_pathend = val; }
    int   GetPathEnd() { return i_pathend; }

    // Timeline state
    void  SetTimelineIndex(int val) { i_timelineindex = val; }
    int   GetTimelineIndex() { return i_timelineindex; }
    void  SetTimelinePosition(float val) { i_timelineposition = val; }
    float GetTimelinePosition() { return i_timelineposition; }
    void  SetTimelineSpeed(float val) { i_timelinespeed = val; }
    float GetTimelineSpeed() { return i_timelinespeed; }
    void  SetTimelineRunning(bool _flag) { i_timelinerunning = _flag; }
    bool  GetTimelineRunning() { return i_timelinerunning; }
    void  SetTimelineLoop(bool _flag) { i_timelineloop = _flag; }
    bool  GetTimelineLoop() { return i_timelineloop; }

    // Creation code, object link, blend, and layer metadata
    void         SetInitCode(CCode* _code) { i_initcode = _code; }
    CCode*       GetInitCode() { return i_initcode; }
    void         SetPreCreateCode(CCode* _code) { i_precreatecode = _code; }
    CCode*       GetPreCreateCode() { return i_precreatecode; }
    CObjectGM*   GetObj() { return m_pObject; }
    unsigned int GetImageBlend() { return i_imageblend; }
    void         SetImageBlend(unsigned int val) { i_imageblend = val; }

    int  GetLayerID() { return m_nLayerID; }
    void SetLayerID(int _layerID) { m_nLayerID = _layerID; }
    bool GetOnActiveLayer() { return m_bOnActiveLayer; }
    void SetOnActiveLayer(bool _onLayer) { m_bOnActiveLayer = _onLayer; }

    bool IsAncestor(int _objInd)
    {
        CObjectGM* pObj = m_pObject;
        while (pObj != NULL)
        {
            if (pObj->GetID() == _objInd)
            {
                return true;
            }
            pObj = pObj->GetParentPointer();
        }
        return false;
    }

    YYRECT* GetBBox()
    {
        if (m_bbox_dirty)
        {
            Compute_BoundingBox(true);
        }
        return &i_bbox;
    }

    // Out-of-line mutators & queries (defined in Instance_Class.cpp)
    void Set_MaskIndex(int _val);
    void SetSpriteIndex(int val);
    int  GetImageNumber();
    void SetImageScaleX(float _val);
    void SetImageScaleY(float _val);
    void SetImageAngle(float _val);
    void SetSpeed(float _val);
    void SetDirection(float _val);
    void SetHspeed(float _val);
    void SetVspeed(float val);
    int  GetTimer(int ind);
    void SetTimer(int ind, int val);
    void SetObjectIndex(int val, bool _LinkToObjectType = true);
    void SetPathPosition(float val);
    void SetPathPositionPrevious(float val);
    void SetPathSpeed(float val);

    CSkeletonInstance* SkeletonAnimation();

    void Assign(CInstance* inst, bool _LinkToObjectType = true);
    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer, bool _fCurrentRoom = true);
    void SetPosition(float _newx, float _newy);
    void AddTo_Speed(float _dir, float _amount);
    void Adapt_Speed();
    void Assign_Path(int ind, float speed, float scale, float orient, bool relative, int endact);
    bool Adapt_Path();

    bool Collision_Point(float x, float y, bool prec);
    bool Collision_Rectangle(float x1, float y1, float x2, float y2, bool prec);
    bool Collision_Ellipse(float x1, float y1, float x2, float y2, bool prec);
    bool Collision_Line(float x1, float y1, float x2, float y2, bool prec);
    bool Collision_Instance(CInstance* inst, bool prec);

    void ChangeObjectIndex(int _objindex);
    void RelinkObjectTypes();
    void Dump(IConsole& csol);

    // Static global instance registry helpers
    static CInstance*       Find(int _ID) { return ms_ID2Instance.Find(_ID); }
    static void             Add(CInstance* _pInst) { ms_ID2Instance.Add(_pInst->GetID(), _pInst); }
    static void             Remove(CInstance* _pInst) { ms_ID2Instance.Remove(_pInst->GetID()); }
    static TPointerToObject CInstance_Create(float xx, float yy, int id, int objectind) { return new CInstance(xx, yy, id, objectind); }
    static void             CInstance_Free(TPointerToObject _pInst) { delete (CInstance*)_pInst; }

private:
    bool Collision_Skeleton(CInstance* inst, bool prec);
};

// ============================================================================
// __ContextStackHelper (Files/Instance/Instance_Class.h:496, sizeof == 1)
// RAII scope guard pushing/popping the active container on the GC context stack.
// ============================================================================

class __ContextStackHelper
{
public:
    __ContextStackHelper(YYObjectBase* _pObj) { PushContextStack(_pObj); }
    ~__ContextStackHelper() { PopContextStack(); }
};

// ============================================================================
// CGCGeneration (Files/Instance/Instance_Class.h:507, sizeof == 80)
// Generational garbage collector tracking bucket.
// ============================================================================

class CGCGeneration
{
public:
    struct SClassStat
    {
        char*        pName;
        unsigned int num;
    };

    CHashMap<YYObjectBase*, YYObjectBase*, 4>* m_staticRoots;
    YYObjectBase** m_dynamicRoots;
    int            m_numDynamicRoots;
    int            m_dynamicRootCapacity;
    int            m_gen;
    int            minentry;
    int            maxentry;
    int            m_lastCollectionFrame;
    int            m_firstFrameObjectsTouched;
    int            m_lastObjectsTouched;
    int            m_lastObjectsCollected;
    float          m_collectionEfficiency;
    int            m_prevOldestCreationAge;
    int            m_oldestCreationAge;
    int            m_olderGenCollected;
    int64          m_executionTime;
    SClassStat*    m_classStats;
    unsigned int   m_numClassStats;
    unsigned int   m_maxClassStats;

    CGCGeneration();
    ~CGCGeneration();

    void Reset();

    void AddRoot(YYObjectBase* _pObj);
    bool IsRoot(YYObjectBase* _pObj);
    void RemoveRoot(YYObjectBase* _pObj);

    void AddDynamicRoot(YYObjectBase* _pObj, bool _force = false);
    void ResetDynamicRoots();

    void UpdateRange(int _slot);

    void ResetClassStats();
    void AddClassStat(const char* _pName);
};

// ============================================================================
// Globals & Free Functions Exported by Files/Instance/Instance_Class.cpp
// ============================================================================

extern YYSlot<YYObjectBase>          g_slotObjects;
extern CGCGeneration                 g_GCGens[GC_GENS];
extern uint32*                       g_pGCMap;
extern uint32                        g_GCMapSize;
extern CBucket<16, 1048576, false>   _rvalue;
extern RValue*                       g_pRValueFreeList;
extern bool                          g_ShouldDispose;
extern float                         g_GCinitialcollectionefficiency;
extern int                           g_MaxGen;
extern bool                          g_FirstTime;

#ifdef GetRValue
#undef GetRValue
#endif
RValue* GetRValue();
void    FreeRValue(RValue* _pRV, RValue** _ppRVFreeList = NULL, RValue** _ppRVFreeListTail = NULL);

void CREATE_RVALUE_MUTEX();
void LOCK_RVALUE_MUTEX();
void UNLOCK_RVALUE_MUTEX();

void RVALUE_GC(const RValue* _pV, uint32* _pM, int _numObjects);
void RVALUE_GC_ADDROOT(const RValue* _pV, CGCGeneration* _pGen);
void RVALUE_GC_THISONLY(const RValue* _pV, uint32* _pM, int _numObjects);
void RVALUE_GEN_GC(const RValue* _pV, uint32** _ppM, int _numObjects, YYObjectBase* _pContainer);

bool SeparatingAxisCollision(CInstance* i1, CInstance* i2);
bool SeparatingAxisCollisionLine(CInstance* i1, float x1, float y1, float x2, float y2);
bool InEll(YYRECT* r, int x, int y);

void FINALIZE_Instance_Class();

#endif // __INSTANCE_CLASS_H__
