// ============================================================================
// Files/Physics/PhysicsContactListener.cpp
// Box2D b2ContactListener implementation forwarding sensor BeginContact and
// solid PostSolve callbacks to CPhysicsWorld::RegisterContactResult().
// ============================================================================

#include "Files/Physics/PhysicsContactListener.h"
#include "Files/Physics/PhysicsWorld_Class.h"

// ============================================================================
// CRunnerContactListener::BeginContact (0x006c9220)
// ============================================================================

void CRunnerContactListener::BeginContact(b2Contact* contact)
{
    if (contact->GetFixtureA()->IsSensor() || contact->GetFixtureB()->IsSensor())
    {
        m_pPhysicsWorld->RegisterContactResult(contact);
    }
}

// ============================================================================
// CRunnerContactListener::EndContact (0x006c9250)
// ============================================================================

void CRunnerContactListener::EndContact(b2Contact* contact)
{
    (void)contact;
}

// ============================================================================
// CRunnerContactListener::PreSolve (0x006c9260)
// ============================================================================

void CRunnerContactListener::PreSolve(b2Contact* contact, const b2Manifold* oldManifold)
{
    (void)contact;
    (void)oldManifold;
}

// ============================================================================
// CRunnerContactListener::PostSolve (0x006c9270)
// ============================================================================

void CRunnerContactListener::PostSolve(b2Contact* contact, const b2ContactImpulse* impulse)
{
    (void)impulse;
    m_pPhysicsWorld->RegisterContactResult(contact);
}
