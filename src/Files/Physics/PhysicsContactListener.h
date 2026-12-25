#ifndef __PHYSICSCONTACTLISTENER_H__
#define __PHYSICSCONTACTLISTENER_H__

// ============================================================================
// Files/Physics/PhysicsContactListener.h
// Box2D b2ContactListener bridge forwarding sensor BeginContact and solid
// PostSolve callbacks into CPhysicsWorld::RegisterContactResult().
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Physics/PhysicsContactStack.h"

class CPhysicsWorld;

// ============================================================================
// CRunnerContactListener (Files/Physics/PhysicsContactListener.h:19, sizeof == 8)
// ============================================================================

class CRunnerContactListener : public b2ContactListener
{
private:
    /* +0x0004 */ CPhysicsWorld* m_pPhysicsWorld;

public:
    CRunnerContactListener(CPhysicsWorld* _pWorld)
        : m_pPhysicsWorld(_pWorld)
    {
    }

    virtual void BeginContact(b2Contact* contact);
    virtual void EndContact(b2Contact* contact);
    virtual void PreSolve(b2Contact* contact, const b2Manifold* oldManifold);
    virtual void PostSolve(b2Contact* contact, const b2ContactImpulse* impulse);
};

YY_LAYOUT_ASSERT(sizeof(CRunnerContactListener) == 8, "CRunnerContactListener size mismatch");

#endif // __PHYSICSCONTACTLISTENER_H__
