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
    bool   m_physicsObject;
    bool   m_physicsSensor;
    int    m_physicsShape;
    int    m_physicsGroup;
    float  m_physicsDensity;
    float  m_physicsRestitution;
    float  m_physicsLinearDamping;
    float  m_physicsAngularDamping;
    float  m_physicsFriction;
    bool   m_physicsAwake;
    bool   m_physicsKinematic;
    int    m_physicsVertexCount;
    float* m_physicsVertices;
} CPhysicsDataGM;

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
    uint32                 m_Flags;
    int                    m_spriteindex;
    int                    m_depth;
    int                    m_parent;
    int                    m_mask;
    char*                  m_pName;
    int                    m_ID;
    CPhysicsDataGM         m_physicsData;
    CObjectGM*             m_pParent;
    DynamicArrayOfCEvent   m_events[MAX_EVENT_TYPE + 1];
    SLinkedList<CInstance> m_Instances;
    SLinkedList<CInstance> m_Instances_Recursive;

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

struct CObjectGM_LayoutCheck
{
};

// ----------------------------------------------------------------------------
// WithObjIterator (Files/Object/Object_Class.h:248, sizeof == 36)
// Iterates instances matching an object index, special selector (OBJECT_SELF /
// OBJECT_OTHER / OBJECT_ALL), or concrete instance ID (>= 100000).
// ----------------------------------------------------------------------------
class WithObjIterator
{
public:
    SLinkedList<CInstance>::iterator m_iterator;
    OLinkedList<CInstance>::iterator m_iteratorAll;
    LinkedList<CInstance>::iterator  m_iteratorDeactive;
    CObjectGM*                       m_pObj;
    CInstance*                       m_pInstance;
    int                              m_objind;
    int                              m_state;
    int                              m_counter;
    bool                             m_checkDeactive;

    WithObjIterator(int _objind, CInstance* selfinst, CInstance* otherinst, bool _checkDeactive = false);
    CInstance* operator*();
    void Next();
};

// ----------------------------------------------------------------------------
// Module globals & shutdown hook
// ----------------------------------------------------------------------------
extern unsigned int g_CrackDetected;

void FINALIZE_Object_Class();

#endif // __OBJECT_CLASS_H__
