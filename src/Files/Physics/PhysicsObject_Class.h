#ifndef __PHYSICSOBJECT_CLASS_H__
#define __PHYSICSOBJECT_CLASS_H__

// ============================================================================
// Files/Physics/PhysicsObject_Class.h
// Per-instance rigid body controller wrapping a Box2D b2Body, visual offset,
// previous-step position, collision category index, and bound fixture map.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Files/Physics/PhysicsContactStack.h"

class CPhysicsWorld;

// ============================================================================
// CPhysicsObject (Files/Physics/PhysicsObject_Class.h:25, sizeof == 32)
// ============================================================================

class CPhysicsObject
{
    friend class CPhysicsWorld;

public:
    class b2FixtureContainer {};

    /* +0x0000 */ b2Body*                   m_pBody;
    /* +0x0004 */ b2Vec2                    m_visualOffset;
    /* +0x000c */ b2Vec2                    m_previousPosition;
    /* +0x0014 */ int                       m_collisionCategory;
    /* +0x0018 */ unsigned int              m_nextFixtureIndex;
    /* +0x001c */ Hash<b2FixtureContainer>* m_pFixtureMap;

    CPhysicsObject(b2Body* _pBody, int _collisionCategory, float _xVisualOffset, float _yVisualOffset)
        : m_pBody(_pBody)
        , m_collisionCategory(_collisionCategory)
        , m_nextFixtureIndex(0)
    {
        m_previousPosition = _pBody->GetPosition();
        m_visualOffset.x   = _xVisualOffset;
        m_visualOffset.y   = _yVisualOffset;
        m_pFixtureMap      = new Hash<b2FixtureContainer>(16);
    }

    ~CPhysicsObject();

    void DebugRenderShapes(float _scale);
    void DebugRenderJoints(float _scale);

    b2Body* GetPhysicsBody() const { return m_pBody; }
    b2Vec2  GetVisualOffset() const { return m_visualOffset; }

    void ApplyImpulse(float _xWorld, float _yWorld, float _xForceWorld, float _yForceWorld);
    void ApplyForce(float _xWorld, float _yWorld, float _xForceWorld, float _yForceWorld);
    void ApplyLocalForce(float _xLocal, float _yLocal, float _xForceLocal, float _yForceLocal);
    void ApplyLocalImpulse(float _xLocal, float _yLocal, float _xForceLocal, float _yForceLocal);
    void ApplyAngularImpulse(float _impulse);
    void ApplyTorque(float _torque);

    void SetMass(float _mass, float _cxMetres, float _cyMetres, float _inertia);

    void SetPosition(float _xMetres, float _yMetres);
    void SetRotation(float _angleDegrees);
    void SetLinearVelocity(float _xs, float _ys);
    void SetAngularVelocity(float _omega);

    void SetBullet(bool _flag)          { m_pBody->SetBullet(_flag); }
    void SetFixedRotation(bool _flag)   { m_pBody->SetFixedRotation(_flag); }
    void SetActive(bool _flag)          { m_pBody->SetActive(_flag); }
    void SetAngularDamping(float _damp) { m_pBody->SetAngularDamping(_damp); }
    void SetLinearDamping(float _damp)  { m_pBody->SetLinearDamping(_damp); }
    void SetKinematic()                 { m_pBody->SetType(b2_kinematicBody); }

    float GetRotation()           { return (m_pBody->GetAngle() * 180.0f) / 3.14159265358979323846f; }
    float GetAngularVelocity()    { return (m_pBody->GetAngularVelocity() * 180.0f) / 3.14159265358979323846f; }
    float GetPositionX()          { return m_pBody->GetPosition().x; }
    float GetPositionY()          { return m_pBody->GetPosition().y; }
    float GetPositionXPrevious()  { return m_previousPosition.x; }
    float GetPositionYPrevious()  { return m_previousPosition.y; }
    float GetLinearVelocityX()    { return m_pBody->GetLinearVelocity().x; }
    float GetLinearVelocityY()    { return m_pBody->GetLinearVelocity().y; }
    float GetAngularDamping()     { return m_pBody->GetAngularDamping(); }
    float GetLinearDamping()      { return m_pBody->GetLinearDamping(); }

    bool  IsBullet() const        { return m_pBody->IsBullet(); }
    bool  IsFixedRotation() const { return m_pBody->IsFixedRotation(); }
    bool  IsActive() const        { return m_pBody->IsActive(); }

    float GetMass()               { return m_pBody->GetMass(); }
    float GetInertia()            { return m_pBody->GetInertia(); }
    float GetCentreOfMassX()      { return m_pBody->GetWorldCenter().x; }
    float GetCentreOfMassY()      { return m_pBody->GetWorldCenter().y; }
    float GetLocalCentreOfMassX() { return m_pBody->GetLocalCenter().x; }
    float GetLocalCentreOfMassY() { return m_pBody->GetLocalCenter().y; }

    bool  IsDynamic() const       { return m_pBody->GetType() == b2_dynamicBody; }
    bool  IsKinematic() const     { return m_pBody->GetType() == b2_kinematicBody; }
    bool  IsSleeping() const      { return !m_pBody->IsAwake(); }

    int   GetFixtureIndex(b2Fixture* _pFixture);
    bool  RemoveFixture(int _fixtureIndex);

    float GetFriction(int _fixtureIndex);
    float GetDensity(int _fixtureIndex);
    float GetRestitution(int _fixtureIndex);

    void  SetFriction(int _fixtureIndex, float _friction);
    void  SetDensity(int _fixtureIndex, float _density);
    void  SetRestitution(int _fixtureIndex, float _restitution);

    void  DebugRender(float _metreToPixelScale);
};

YY_LAYOUT_ASSERT(sizeof(CPhysicsObject) == 32,                                   "CPhysicsObject size mismatch");
YY_LAYOUT_ASSERT(sizeof(CPhysicsObject::b2FixtureContainer) == 1,                "b2FixtureContainer size mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsObject, m_pBody)             == 0x0000,        "CPhysicsObject::m_pBody offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsObject, m_visualOffset)      == 0x0004,        "CPhysicsObject::m_visualOffset offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsObject, m_previousPosition)  == 0x000c,        "CPhysicsObject::m_previousPosition offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsObject, m_collisionCategory) == 0x0014,        "CPhysicsObject::m_collisionCategory offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsObject, m_nextFixtureIndex)  == 0x0018,        "CPhysicsObject::m_nextFixtureIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsObject, m_pFixtureMap)       == 0x001c,        "CPhysicsObject::m_pFixtureMap offset mismatch");

#endif // __PHYSICSOBJECT_CLASS_H__
