#ifndef __OBJECT_CLASS_H__
#define __OBJECT_CLASS_H__

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/SLinkedList.h"
#include "Platform/OLinkedList.h"
#include "Platform/LinkedList.h"

#include "Files/Event/Event_Class.h"


// ============================================================================
// Object resource definition, event tables, physics properties, and
// instance iteration support
// ============================================================================

class CInstance;
struct YYObject;

// ----------------------------------------------------------------------------
// Event type and sub-event constants (Files/Object/Object_Class.h:29-120)
// ----------------------------------------------------------------------------

const int MAX_EVENT_TYPE = 14;

const int EVENT_CREATE      = 0;
const int EVENT_DESTROY     = 1;
const int EVENT_ALARM       = 2;
const int EVENT_STEP        = 3;
const int EVENT_COLLISION   = 4;
const int EVENT_KEYBOARD    = 5;
const int EVENT_MOUSE       = 6;
const int EVENT_OTHER       = 7;
const int EVENT_DRAW        = 8;
const int EVENT_KEYPRESS    = 9;
const int EVENT_KEYRELEASE  = 10;
const int EVENT_TRIGGER     = 11;
const int EVENT_CLEAN_UP    = 12;
const int EVENT_GESTURE     = 13;
const int EVENT_PRE_CREATE  = 14;

const int EVENT_STEP_NORMAL = 0;
const int EVENT_STEP_BEGIN  = 1;
const int EVENT_STEP_END    = 2;

const int EVENT_OTHER_OUTSIDE           = 0;
const int EVENT_OTHER_BOUNDARY          = 1;
const int EVENT_OTHER_STARTGAME         = 2;
const int EVENT_OTHER_ENDGAME           = 3;
const int EVENT_OTHER_STARTROOM         = 4;
const int EVENT_OTHER_ENDROOM           = 5;
const int EVENT_OTHER_NOLIVES           = 6;
const int EVENT_OTHER_ANIMATIONEND      = 7;
const int EVENT_OTHER_ENDOFPATH         = 8;
const int EVENT_OTHER_NOHEALTH          = 9;

const int EVENT_OTHER_OUTSIDE_VIEW0     = 40;
const int EVENT_OTHER_BOUNDARY_VIEW0    = 50;
const int EVENT_OTHER_ANIMATION_UPDATE  = 58;
const int EVENT_OTHER_ANIMATION_EVENT   = 59;

const int EVENT_OTHER_WEB_IMAGE_LOAD    = 60;
const int EVENT_OTHER_WEB_ASYNC         = 62;
const int EVENT_OTHER_DIALOG_ASYNC      = 63;
const int EVENT_OTHER_WEB_IAP           = 66;
const int EVENT_OTHER_WEB_CLOUD         = 67;
const int EVENT_OTHER_WEB_NETWORKING    = 68;
const int EVENT_OTHER_WEB_STEAM         = 69;
const int EVENT_OTHER_SOCIAL            = 70;
const int EVENT_OTHER_PUSH_NOTIFICATION = 71;
const int EVENT_OTHER_ASYNC_SAVE_LOAD   = 72;
const int EVENT_OTHER_AUDIO_RECORDING   = 73;
const int EVENT_OTHER_AUDIO_PLAYBACK    = 74;
const int EVENT_OTHER_SYSTEM_EVENT      = 75;

const int EVENT_DRAW_GUI                = 64;
const int EVENT_DRAW_RESIZE             = 65;
const int EVENT_DRAW_BEGIN              = 72;
const int EVENT_DRAW_END                = 73;
const int EVENT_DRAW_GUI_BEGIN          = 74;
const int EVENT_DRAW_GUI_END            = 75;
const int EVENT_DRAW_PRE                = 76;
const int EVENT_DRAW_POST               = 77;

const int EVENT_GESTURE_TAP             = 0;
const int EVENT_GESTURE_DOUBLE_TAP      = 1;
const int EVENT_GESTURE_DRAG_START      = 2;
const int EVENT_GESTURE_DRAG_MOVE       = 3;
const int EVENT_GESTURE_DRAG_END        = 4;
const int EVENT_GESTURE_FLICK           = 5;
const int EVENT_GESTURE_PINCH_START     = 6;
const int EVENT_GESTURE_PINCH_IN        = 7;
const int EVENT_GESTURE_PINCH_OUT       = 8;
const int EVENT_GESTURE_PINCH_END       = 9;
const int EVENT_GESTURE_ROTATE_START    = 10;
const int EVENT_GESTURE_ROTATING        = 11;
const int EVENT_GESTURE_ROTATE_END      = 12;

const int EVENT_GESTURE_GLOBAL_TAP          = 64;
const int EVENT_GESTURE_GLOBAL_DOUBLE_TAP   = 65;
const int EVENT_GESTURE_GLOBAL_DRAG_START   = 66;
const int EVENT_GESTURE_GLOBAL_DRAG_MOVE    = 67;
const int EVENT_GESTURE_GLOBAL_DRAG_END     = 68;
const int EVENT_GESTURE_GLOBAL_FLICK        = 69;
const int EVENT_GESTURE_GLOBAL_PINCH_START  = 70;
const int EVENT_GESTURE_GLOBAL_PINCH_IN     = 71;
const int EVENT_GESTURE_GLOBAL_PINCH_OUT    = 72;
const int EVENT_GESTURE_GLOBAL_PINCH_END    = 73;
const int EVENT_GESTURE_GLOBAL_ROTATE_START = 74;
const int EVENT_GESTURE_GLOBAL_ROTATING     = 75;
const int EVENT_GESTURE_GLOBAL_ROTATE_END   = 76;

// ----------------------------------------------------------------------------
// CPhysicsDataGM (Files/Object/Object_Class.h:150, sizeof == 44)
// ----------------------------------------------------------------------------
typedef struct
{
    /* +0x0000 */ bool   m_physicsObject;
    /* +0x0001 */ bool   m_physicsSensor;
    /* +0x0004 */ int    m_physicsShape;
    /* +0x0008 */ int    m_physicsGroup;
    /* +0x000c */ float  m_physicsDensity;
    /* +0x0010 */ float  m_physicsRestitution;
    /* +0x0014 */ float  m_physicsLinearDamping;
    /* +0x0018 */ float  m_physicsAngularDamping;
    /* +0x001c */ float  m_physicsFriction;
    /* +0x0020 */ bool   m_physicsAwake;
    /* +0x0021 */ bool   m_physicsKinematic;
    /* +0x0024 */ int    m_physicsVertexCount;
    /* +0x0028 */ float* m_physicsVertices;
} CPhysicsDataGM;

YY_LAYOUT_ASSERT(sizeof(CPhysicsDataGM) == 44, "CPhysicsDataGM size mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsObject) == 0x00, "CPhysicsDataGM::m_physicsObject offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsSensor) == 0x01, "CPhysicsDataGM::m_physicsSensor offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsShape) == 0x04, "CPhysicsDataGM::m_physicsShape offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsGroup) == 0x08, "CPhysicsDataGM::m_physicsGroup offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsDensity) == 0x0c, "CPhysicsDataGM::m_physicsDensity offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsRestitution) == 0x10, "CPhysicsDataGM::m_physicsRestitution offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsLinearDamping) == 0x14, "CPhysicsDataGM::m_physicsLinearDamping offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsAngularDamping) == 0x18, "CPhysicsDataGM::m_physicsAngularDamping offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsFriction) == 0x1c, "CPhysicsDataGM::m_physicsFriction offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsAwake) == 0x20, "CPhysicsDataGM::m_physicsAwake offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsKinematic) == 0x21, "CPhysicsDataGM::m_physicsKinematic offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsVertexCount) == 0x24, "CPhysicsDataGM::m_physicsVertexCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsDataGM, m_physicsVertices) == 0x28, "CPhysicsDataGM::m_physicsVertices offset mismatch");

// ----------------------------------------------------------------------------
// CObjectGM (Files/Object/Object_Class.h:158, sizeof == 220)
//
// Flag bits in m_Flags:
//   0x01: solid
//   0x02: visible
//   0x04: persistent
//   0x08: participates in collision events
//   0x10: fast collision enabled
// ----------------------------------------------------------------------------
class CObjectGM
{
    friend struct CObjectGM_LayoutCheck;

private:
    /* +0x0000 */ uint32                 m_Flags;
    /* +0x0004 */ int                    m_spriteindex;
    /* +0x0008 */ int                    m_depth;
    /* +0x000c */ int                    m_parent;
    /* +0x0010 */ int                    m_mask;
    /* +0x0014 */ char*                  m_pName;
    /* +0x0018 */ int                    m_ID;
    /* +0x001c */ CPhysicsDataGM         m_physicsData;
    /* +0x0048 */ CObjectGM*             m_pParent;
    /* +0x004c */ DynamicArrayOfCEvent   m_events[MAX_EVENT_TYPE + 1];
    /* +0x00c4 */ SLinkedList<CInstance> m_Instances;
    /* +0x00d0 */ SLinkedList<CInstance> m_Instances_Recursive;

public:
    CObjectGM(int _ID);
    ~CObjectGM();

    CObjectGM* GetParentPointer() { return m_pParent; }
    void       SetParentPointer(CObjectGM* _pParent) { m_pParent = _pParent; }
    int        GetParent() { return m_parent; }
    void       SetParent(int _parent) { m_parent = _parent; }

    uint32                GetFlags() { return m_Flags; }
    DynamicArrayOfCEvent* GetEvents(int _etype) { return &m_events[_etype]; }

    const CPhysicsDataGM* GetPhysicsData() { return &m_physicsData; }

    int GetInstanceCount() { return m_Instances.GetCount(); }
    int GetRecursiveInstanceCount() { return m_Instances_Recursive.GetCount(); }
    SLinkedList<CInstance>::iterator GetIterator() { return m_Instances.GetIterator(); }
    SLinkedList<CInstance>::iterator GetRecursiveIterator() { return m_Instances_Recursive.GetIterator(); }

    void SetID(int _ID) { m_ID = _ID; }
    int  GetID() { return m_ID; }
    int  GetSpriteIndex() { return m_spriteindex; }
    void SetSpriteIndex(int _spriteindex) { m_spriteindex = _spriteindex; }
    int  GetDepth() { return m_depth; }
    void SetDepth(int _depth) { m_depth = _depth; }
    int  GetMask() { return m_mask; }
    void SetMask(int _mask) { m_mask = _mask; }

    bool GetSolid() { return (m_Flags & 0x01u) != 0; }
    void SetSolid(bool _solid)
    {
        if (_solid)
        {
            m_Flags |= 0x01u;
        }
        else
        {
            m_Flags &= ~0x01u;
        }
    }

    bool GetVisible() { return (m_Flags & 0x02u) != 0; }
    void SetVisible(bool _visible)
    {
        if (_visible)
        {
            m_Flags |= 0x02u;
        }
        else
        {
            m_Flags &= ~0x02u;
        }
    }

    bool GetPersistent() { return (m_Flags & 0x04u) != 0; }
    void SetPersistent(bool _persistent)
    {
        if (_persistent)
        {
            m_Flags |= 0x04u;
        }
        else
        {
            m_Flags &= ~0x04u;
        }
    }

    void SetCollision() { m_Flags |= 0x08u; }
    void SetFastCollision(bool _fast)
    {
        if (_fast)
        {
            m_Flags |= 0x10u;
        }
        else
        {
            m_Flags &= ~0x10u;
        }
    }

    void  SetName(char* _pStr);
    void  SetNameRef(char* _pStrRef);
    char* GetName() { return m_pName; }

    void AddInstance(CInstance* _pInstance);
    void RemoveInstance(CInstance* _pInstance);

    void    Clear();
    void    ClearInstanceInfo();
    CEvent* YYCreateEvent(int etype, int enumb);
    bool    LoadFromChunk(YYObject* _pObject, uint8* _pBase);
    bool    Compile();
    CEvent* GetEventDirect(int etype, int enumb);
    CEvent* GetEventRecursive(int etype, int enumb);
    bool    HasEventRecursive(int etype, int _subtype);
    bool    IsDecendentOf(int objind);
};

YY_LAYOUT_ASSERT(sizeof(CObjectGM) == 220, "CObjectGM size mismatch");

struct CObjectGM_LayoutCheck
{
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_Flags) == 0x00, "CObjectGM::m_Flags offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_spriteindex) == 0x04, "CObjectGM::m_spriteindex offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_depth) == 0x08, "CObjectGM::m_depth offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_parent) == 0x0c, "CObjectGM::m_parent offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_mask) == 0x10, "CObjectGM::m_mask offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_pName) == 0x14, "CObjectGM::m_pName offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_ID) == 0x18, "CObjectGM::m_ID offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_physicsData) == 0x1c, "CObjectGM::m_physicsData offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_pParent) == 0x48, "CObjectGM::m_pParent offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_events) == 0x4c, "CObjectGM::m_events offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_Instances) == 0xc4, "CObjectGM::m_Instances offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CObjectGM, m_Instances_Recursive) == 0xd0, "CObjectGM::m_Instances_Recursive offset mismatch");
};

// ----------------------------------------------------------------------------
// WithObjIterator (Files/Object/Object_Class.h:248, sizeof == 36)
// Iterates instances matching an object index, special selector (OBJECT_SELF /
// OBJECT_OTHER / OBJECT_ALL), or concrete instance ID (>= 100000).
// ----------------------------------------------------------------------------
class WithObjIterator
{
public:
    /* +0x0000 */ SLinkedList<CInstance>::iterator m_iterator;
    /* +0x0004 */ OLinkedList<CInstance>::iterator m_iteratorAll;
    /* +0x0008 */ LinkedList<CInstance>::iterator  m_iteratorDeactive;
    /* +0x000c */ CObjectGM*                       m_pObj;
    /* +0x0010 */ CInstance*                       m_pInstance;
    /* +0x0014 */ int                              m_objind;
    /* +0x0018 */ int                              m_state;
    /* +0x001c */ int                              m_counter;
    /* +0x0020 */ bool                             m_checkDeactive;

    WithObjIterator(int _objind, CInstance* selfinst, CInstance* otherinst, bool _checkDeactive = false);
    CInstance* operator*();
    void Next();
};

YY_LAYOUT_ASSERT(sizeof(WithObjIterator) == 36, "WithObjIterator size mismatch");
YY_LAYOUT_ASSERT(offsetof(WithObjIterator, m_iterator) == 0x00, "WithObjIterator::m_iterator offset mismatch");
YY_LAYOUT_ASSERT(offsetof(WithObjIterator, m_iteratorAll) == 0x04, "WithObjIterator::m_iteratorAll offset mismatch");
YY_LAYOUT_ASSERT(offsetof(WithObjIterator, m_iteratorDeactive) == 0x08, "WithObjIterator::m_iteratorDeactive offset mismatch");
YY_LAYOUT_ASSERT(offsetof(WithObjIterator, m_pObj) == 0x0c, "WithObjIterator::m_pObj offset mismatch");
YY_LAYOUT_ASSERT(offsetof(WithObjIterator, m_pInstance) == 0x10, "WithObjIterator::m_pInstance offset mismatch");
YY_LAYOUT_ASSERT(offsetof(WithObjIterator, m_objind) == 0x14, "WithObjIterator::m_objind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(WithObjIterator, m_state) == 0x18, "WithObjIterator::m_state offset mismatch");
YY_LAYOUT_ASSERT(offsetof(WithObjIterator, m_counter) == 0x1c, "WithObjIterator::m_counter offset mismatch");
YY_LAYOUT_ASSERT(offsetof(WithObjIterator, m_checkDeactive) == 0x20, "WithObjIterator::m_checkDeactive offset mismatch");

// ----------------------------------------------------------------------------
// Module globals & shutdown hook
// ----------------------------------------------------------------------------
extern unsigned int g_CrackDetected;

void FINALIZE_Object_Class();

#endif // __OBJECT_CLASS_H__
