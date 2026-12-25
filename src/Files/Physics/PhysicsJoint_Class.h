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
    CPhysicsWorld* m_pWorld;
    b2Joint*       m_pJoint;
    int            m_jointID;
    CPhysicsJoint* m_pNext;
    CPhysicsJoint* m_pPrev;
    int            i_depth;
    int            i_currentdepth;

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

#endif // __PHYSICSJOINT_CLASS_H__
