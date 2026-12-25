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
    /* +0x0004 */ RValue* yyvars;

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

YY_LAYOUT_ASSERT(sizeof(CInstanceBase) == 8, "CInstanceBase size mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstanceBase, yyvars) == 0x04, "CInstanceBase::yyvars offset mismatch");

// ============================================================================
// YYObjectBase (Files/Instance/Instance_Class.h:104, sizeof == 100)
// Base class for dynamic VM/JS objects, script refs, and GML instances.
// ============================================================================

class YYObjectBase : public CInstanceBase
{
public:
    /* +0x0008 */ YYObjectBase*              m_pNextObject;
    /* +0x000c */ YYObjectBase*              m_pPrevObject;
    /* +0x0010 */ const char*                m_pStackTrace;
    /* +0x0014 */ const char*                m_pVMStackTrace;
    /* +0x0018 */ YYObjectBase*              m_prototype;
    /* +0x001c */ pcre*                      m_pcre;
    /* +0x0020 */ pcre_extra*                m_pcreExtra;
    /* +0x0024 */ uint32                     m_nvars;
    /* +0x0028 */ uint32                     m_flags;
    /* +0x002c */ uint32                     m_capacity;
    /* +0x0030 */ uint32                     m_visited;
    /* +0x0034 */ uint32                     m_visitedGC;
    /* +0x0038 */ int32                      m_GCgen;
    /* +0x003c */ int32                      m_GCcreationframe;
    /* +0x0040 */ const char*                m_class;
    /* +0x0044 */ int                        m_slot;
    /* +0x0048 */ int                        m_kind;
    /* +0x004c */ GetOwnPropertyFunc*        m_getOwnProperty;
    /* +0x0050 */ DeletePropertyFunc*        m_deleteProperty;
    /* +0x0054 */ DefineOwnPropertyFunc*     m_defineOwnProperty;
    /* +0x0058 */ int                        m_rvalueInitType;
    /* +0x005c */ int                        m_curSlot;
    /* +0x0060 */ CHashMap<int, RValue*, 3>* m_yyvarsMap;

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

YY_LAYOUT_ASSERT(sizeof(YYObjectBase) == 100, "YYObjectBase size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_pNextObject) == 0x08, "YYObjectBase::m_pNextObject offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_pStackTrace) == 0x10, "YYObjectBase::m_pStackTrace offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_prototype) == 0x18, "YYObjectBase::m_prototype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_nvars) == 0x24, "YYObjectBase::m_nvars offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_flags) == 0x28, "YYObjectBase::m_flags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_GCgen) == 0x38, "YYObjectBase::m_GCgen offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_class) == 0x40, "YYObjectBase::m_class offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_slot) == 0x44, "YYObjectBase::m_slot offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_kind) == 0x48, "YYObjectBase::m_kind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_getOwnProperty) == 0x4c, "YYObjectBase::m_getOwnProperty offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_rvalueInitType) == 0x58, "YYObjectBase::m_rvalueInitType offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_curSlot) == 0x5c, "YYObjectBase::m_curSlot offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectBase, m_yyvarsMap) == 0x60, "YYObjectBase::m_yyvarsMap offset mismatch");

// ============================================================================
// CInstance (Files/Instance/Instance_Class.h:202, sizeof == 432)
// Runtime representation of a GameMaker object instance.
// ============================================================================

class CInstance : public YYObjectBase
{
public:
    /* +0x0064 */ bool               m_bbox_dirty;
    /* +0x0065 */ bool               i_visible;
    /* +0x0066 */ bool               i_solid;
    /* +0x0067 */ bool               i_persistent;
    /* +0x0068 */ bool               i_marked;
    /* +0x0069 */ bool               i_deactivated;
    /* +0x006a */ bool               i_beingDestroyed;
    /* +0x006b */ bool               m_Persistent_done;
    /* +0x006c */ bool               m_Created;
    /* +0x0070 */ int64              m_CreateCounter;

    static int64 ms_CurrentCreateCounter;
    static int64 IncCreateCounter() { return ms_CurrentCreateCounter++; }

    /* +0x0078 */ int                i_id;
    /* +0x007c */ int                i_objectindex;
    /* +0x0080 */ CObjectGM*         m_pObject;
    /* +0x0084 */ CPhysicsObject*    m_pPhysicsObject;
    /* +0x0088 */ CSkeletonInstance* m_pSkeletonAnimation;

    /* +0x008c */ int                i_spriteindex;
    /* +0x0090 */ float              i_imageindex;
    /* +0x0094 */ float              i_imagespeed;
    /* +0x0098 */ float              i_imagescalex;
    /* +0x009c */ float              i_imagescaley;
    /* +0x00a0 */ float              i_imageangle;
    /* +0x00a4 */ float              i_imagealpha;
    /* +0x00a8 */ unsigned int       i_imageblend;
    /* +0x00ac */ int                i_maskindex;
    /* +0x00b0 */ bool               i_precise;
    /* +0x00b4 */ float              i_x;
    /* +0x00b8 */ float              i_y;
    /* +0x00bc */ float              i_xstart;
    /* +0x00c0 */ float              i_ystart;
    /* +0x00c4 */ float              i_xprevious;
    /* +0x00c8 */ float              i_yprevious;
    /* +0x00cc */ float              i_direction;
    /* +0x00d0 */ float              i_speed;
    /* +0x00d4 */ float              i_friction;
    /* +0x00d8 */ float              i_gravitydir;
    /* +0x00dc */ float              i_gravity;
    /* +0x00e0 */ float              i_hspeed;
    /* +0x00e4 */ float              i_vspeed;
    /* +0x00e8 */ YYRECT             i_bbox;
    /* +0x00f8 */ int                i_timer[MAXTIMER];
    /* +0x0128 */ int                i_pathindex;
    /* +0x012c */ float              i_pathposition;
    /* +0x0130 */ float              i_pathpositionprevious;
    /* +0x0134 */ float              i_pathspeed;
    /* +0x0138 */ float              i_pathscale;
    /* +0x013c */ float              i_pathorientation;
    /* +0x0140 */ int                i_pathend;
    /* +0x0144 */ float              i_pathxstart;
    /* +0x0148 */ float              i_pathystart;
    /* +0x014c */ int                i_timelineindex;
    /* +0x0150 */ float              i_timelineprevposition;
    /* +0x0154 */ float              i_timelineposition;
    /* +0x0158 */ float              i_timelinespeed;
    /* +0x015c */ bool               i_timelinerunning;
    /* +0x015d */ bool               i_timelineloop;
    /* +0x015e */ bool               m_bOutsideRoom;
    /* +0x0160 */ CCode*             i_initcode;
    /* +0x0164 */ CCode*             i_precreatecode;
    /* +0x0168 */ CObjectGM*         m_pOldObject;

    void Compute_BoundingBox(bool update_collision_tree = true);
    void Compute_Speed1();
    void Compute_Speed2();

    /* +0x016c */ int                m_nMouseOver;
    /* +0x0170 */ int                m_nLayerID;
    /* +0x0174 */ bool               m_bOnActiveLayer;

    CInstance(float xx, float yy, int id, int objectind, bool _AddObjectLink = true);
    virtual ~CInstance();

    void CreatePhysicsBody(CRoom* _pRoom);
    void RebuildPhysicsBody(CRoom* _pRoom);

    /* +0x0178 */ CInstance*         m_pNext;
    /* +0x017c */ CInstance*         m_pPrev;
    /* +0x0180 */ float              i_depth;
    /* +0x0184 */ float              i_currentdepth;
    /* +0x0188 */ unsigned int       m_collisionTestNumber;
    /* +0x018c */ SLink              m_collisionLink;
    /* +0x0198 */ SLink              m_dirtyLink;
    /* +0x01a4 */ SLink              m_withLink;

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

YY_LAYOUT_ASSERT(sizeof(CInstance) == 432, "CInstance size mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_bbox_dirty) == 0x064, "CInstance::m_bbox_dirty offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_Created) == 0x06c, "CInstance::m_Created offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_CreateCounter) == 0x070, "CInstance::m_CreateCounter offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_id) == 0x078, "CInstance::i_id offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_pObject) == 0x080, "CInstance::m_pObject offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_pPhysicsObject) == 0x084, "CInstance::m_pPhysicsObject offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_pSkeletonAnimation) == 0x088, "CInstance::m_pSkeletonAnimation offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_spriteindex) == 0x08c, "CInstance::i_spriteindex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_maskindex) == 0x0ac, "CInstance::i_maskindex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_precise) == 0x0b0, "CInstance::i_precise offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_x) == 0x0b4, "CInstance::i_x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_bbox) == 0x0e8, "CInstance::i_bbox offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_timer) == 0x0f8, "CInstance::i_timer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_pathindex) == 0x128, "CInstance::i_pathindex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_timelineindex) == 0x14c, "CInstance::i_timelineindex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_bOutsideRoom) == 0x15e, "CInstance::m_bOutsideRoom offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_initcode) == 0x160, "CInstance::i_initcode offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_pOldObject) == 0x168, "CInstance::m_pOldObject offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_nLayerID) == 0x170, "CInstance::m_nLayerID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_bOnActiveLayer) == 0x174, "CInstance::m_bOnActiveLayer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_pNext) == 0x178, "CInstance::m_pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, i_depth) == 0x180, "CInstance::i_depth offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_collisionTestNumber) == 0x188, "CInstance::m_collisionTestNumber offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_collisionLink) == 0x18c, "CInstance::m_collisionLink offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_dirtyLink) == 0x198, "CInstance::m_dirtyLink offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CInstance, m_withLink) == 0x1a4, "CInstance::m_withLink offset mismatch");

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

YY_LAYOUT_ASSERT(sizeof(__ContextStackHelper) == 1, "__ContextStackHelper size mismatch");

// ============================================================================
// CGCGeneration (Files/Instance/Instance_Class.h:507, sizeof == 80)
// Generational garbage collector tracking bucket.
// ============================================================================

class CGCGeneration
{
public:
    struct SClassStat
    {
        /* +0x0000 */ char*        pName;
        /* +0x0004 */ unsigned int num;
    };

    /* +0x0000 */ CHashMap<YYObjectBase*, YYObjectBase*, 4>* m_staticRoots;
    /* +0x0004 */ YYObjectBase** m_dynamicRoots;
    /* +0x0008 */ int            m_numDynamicRoots;
    /* +0x000c */ int            m_dynamicRootCapacity;
    /* +0x0010 */ int            m_gen;
    /* +0x0014 */ int            minentry;
    /* +0x0018 */ int            maxentry;
    /* +0x001c */ int            m_lastCollectionFrame;
    /* +0x0020 */ int            m_firstFrameObjectsTouched;
    /* +0x0024 */ int            m_lastObjectsTouched;
    /* +0x0028 */ int            m_lastObjectsCollected;
    /* +0x002c */ float          m_collectionEfficiency;
    /* +0x0030 */ int            m_prevOldestCreationAge;
    /* +0x0034 */ int            m_oldestCreationAge;
    /* +0x0038 */ int            m_olderGenCollected;
    /* +0x003c */ int64          m_executionTime;
    /* +0x0044 */ SClassStat*    m_classStats;
    /* +0x0048 */ unsigned int   m_numClassStats;
    /* +0x004c */ unsigned int   m_maxClassStats;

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

YY_LAYOUT_ASSERT(sizeof(CGCGeneration) == 80, "CGCGeneration size mismatch");
YY_LAYOUT_ASSERT(sizeof(CGCGeneration::SClassStat) == 8, "CGCGeneration::SClassStat size mismatch");
YY_LAYOUT_ASSERT(offsetof(CGCGeneration, m_staticRoots) == 0x00, "CGCGeneration::m_staticRoots offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGCGeneration, m_dynamicRoots) == 0x04, "CGCGeneration::m_dynamicRoots offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGCGeneration, m_gen) == 0x10, "CGCGeneration::m_gen offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGCGeneration, m_executionTime) == 0x3c, "CGCGeneration::m_executionTime offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGCGeneration, m_classStats) == 0x44, "CGCGeneration::m_classStats offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGCGeneration, m_maxClassStats) == 0x4c, "CGCGeneration::m_maxClassStats offset mismatch");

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
