// ============================================================================
// Files/Physics/PhysicsContactStack.cpp
// Aggregates Box2D b2Contact manifolds per fixture pair into a copy-stack so
// GML collision events can query all contact points and normals for the step.
// ============================================================================

#include "Files/Physics/PhysicsContactStack.h"

// ============================================================================
// ContactsStack::Push (0x006c7b80)
// ============================================================================

void ContactsStack::Push(b2Contact* _contactResult)
{
    b2Fixture* pFixA = _contactResult->GetFixtureA();
    b2Fixture* pFixB = _contactResult->GetFixtureB();

    b2WorldManifold worldManifold;
    worldManifold.Initialize(
        _contactResult->GetManifold(),
        pFixA->GetBody()->GetTransform(),
        pFixA->GetShape()->m_radius,
        pFixB->GetBody()->GetTransform(),
        pFixB->GetShape()->m_radius);

    int count = m_contactsStack.Size();
    for (int i = 0; i < count; ++i)
    {
        AggregatedContactResult* pExisting = m_contactsStack.GetElement(i);
        if (pExisting != NULL)
        {
            if ((pExisting->fixture1 == pFixA && pExisting->fixture2 == pFixB) ||
                (pExisting->fixture1 == pFixB && pExisting->fixture2 == pFixA))
            {
                pExisting->AddManifolds(_contactResult->GetManifold(), &worldManifold);
                return;
            }
        }
    }

    AggregatedContactResult newEntry;
    newEntry.fixture1 = pFixA;
    newEntry.fixture2 = pFixB;
    newEntry.AddManifolds(_contactResult->GetManifold(), &worldManifold);
    m_contactsStack.Push(&newEntry);
}

// ============================================================================
// ContactsStack::Pop (0x006c7e70)
// ============================================================================

AggregatedContactResult* ContactsStack::Pop()
{
    return m_contactsStack.Pop();
}
