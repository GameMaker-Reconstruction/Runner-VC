#ifndef __PHYSICSJOINT_CLASS_H__
#define __PHYSICSJOINT_CLASS_H__

// ============================================================================
// Files/Physics/PhysicsJoint_Class.h
// Wrapper around Box2D b2Joint instances providing unified GML property getter
// and setter dispatch plus global ID-indexed joint factory (CPhysicsJointFactory).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Files/Physics/PhysicsContactStack.h"

class CPhysicsWorld;

// ============================================================================
// CPhysicsJoint (Files/Physics/PhysicsJoint_Class.h:49, sizeof == 28)
// ============================================================================

class CPhysicsJoint
{
    friend class CPhysicsJointFactory;

public:
    /* +0x0000 */ CPhysicsWorld* m_pWorld;
    /* +0x0004 */ b2Joint*       m_pJoint;
    /* +0x0008 */ int            m_jointID;
    /* +0x000c */ CPhysicsJoint* m_pNext;
    /* +0x0010 */ CPhysicsJoint* m_pPrev;
    /* +0x0014 */ int            i_depth;
    /* +0x0018 */ int            i_currentdepth;

    CPhysicsJoint(CPhysicsWorld* _pWorld, b2Joint* _pJoint, int _jointID)
        : m_pWorld(_pWorld)
        , m_pJoint(_pJoint)
        , m_jointID(_jointID)
    {
    }

    ~CPhysicsJoint() {}

    CPhysicsJoint* GetNext() const                 { return m_pNext; }
    void           SetNext(CPhysicsJoint* _pNext)  { m_pNext = _pNext; }
    CPhysicsJoint* GetPrev() const                 { return m_pPrev; }
    void           SetPrev(CPhysicsJoint* _pPrev)  { m_pPrev = _pPrev; }

    int            GetJointID() const              { return m_jointID; }
    b2Joint*       GetJoint() const                { return m_pJoint; }

    void           EnableMotor(bool _enable);
    float          GetValue(int _dataID);
    void           SetValue(int _dataID, float _value);
};

YY_LAYOUT_ASSERT(sizeof(CPhysicsJoint) == 28,                                  "CPhysicsJoint size mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsJoint, m_pWorld)       == 0x0000,            "CPhysicsJoint::m_pWorld offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsJoint, m_pJoint)       == 0x0004,            "CPhysicsJoint::m_pJoint offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsJoint, m_jointID)      == 0x0008,            "CPhysicsJoint::m_jointID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsJoint, m_pNext)        == 0x000c,            "CPhysicsJoint::m_pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsJoint, m_pPrev)        == 0x0010,            "CPhysicsJoint::m_pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsJoint, i_depth)        == 0x0014,            "CPhysicsJoint::i_depth offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsJoint, i_currentdepth) == 0x0018,            "CPhysicsJoint::i_currentdepth offset mismatch");

// ============================================================================
// CPhysicsJointFactory (Files/Physics/PhysicsJoint_Class.h:95, sizeof == 1)
// ============================================================================

class CPhysicsJointFactory
{
private:
    static unsigned int        ms_LastJointID;
    static Hash<CPhysicsJoint> ms_Joints;

    static unsigned int GenerateNewJointID() { return ++ms_LastJointID; }

public:
    static CPhysicsJoint*       CreateJoint(CPhysicsWorld* _pWorld, const b2JointDef& _jointDef);
    static bool                 DestroyJoint(CPhysicsWorld* _pWorld, unsigned int _jointID);
    static CPhysicsJoint*       FindJoint(unsigned int _jointID);
    static CPhysicsJoint*       FindJoint(b2Joint* _joint);
    static Hash<CPhysicsJoint>* GetJointList() { return &ms_Joints; }
};

YY_LAYOUT_ASSERT(sizeof(CPhysicsJointFactory) == 1, "CPhysicsJointFactory size mismatch");

#endif // __PHYSICSJOINT_CLASS_H__
