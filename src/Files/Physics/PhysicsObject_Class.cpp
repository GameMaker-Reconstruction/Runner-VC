// ============================================================================
// Files/Physics/PhysicsObject_Class.cpp
// Rigid-body wrapper around Box2D b2Body: forces/impulses, transforms,
// velocities, per-fixture property accessors, fixture binding/removal,
// and legacy shape/joint debug drawing.
// ============================================================================

#include <math.h>
#include <stdint.h>

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Run/Run_Global.h"
#include "Files/Room/Room_Class.h"
#include "Files/Physics/PhysicsJoint_Class.h"
#include "Files/Physics/PhysicsObject_Class.h"
#include "Files/Physics/PhysicsWorld_Class.h"

static const float kPhysicsObjPi = 3.1415927f;

// ============================================================================
// CPhysicsObject::~CPhysicsObject (0x006c5ee0)
// ============================================================================

CPhysicsObject::~CPhysicsObject()
{
    CPhysicsWorld* pWorld = Run_Room->GetPhysicsWorld();
    if (pWorld != NULL && (uintptr_t)pWorld != 0xFEEEFEEEu)
    {
        b2JointEdge* pEdge = m_pBody->GetJointList();
        while (pEdge != NULL)
        {
            b2Joint* pJoint = pEdge->joint;
            pEdge = pEdge->next;
            CPhysicsJoint* pWrap = CPhysicsJointFactory::FindJoint(pJoint);
            if (pWrap != NULL)
            {
                pWorld->DeleteJoint(pWrap->GetJointID());
            }
        }

        pWorld->DestroyBody(this);
    }

    m_pFixtureMap->Clear(eDelete_none);
    delete m_pFixtureMap;
}

// ============================================================================
// CPhysicsObject::SetMass (0x006c6020)
// ============================================================================

void CPhysicsObject::SetMass(float _mass, float _cxMetres, float _cyMetres, float _inertia)
{
    b2MassData data;
    data.mass     = _mass;
    data.center.x = _cxMetres;
    data.center.y = _cyMetres;
    data.I        = _inertia;
    m_pBody->SetMassData(&data);
}

// ============================================================================
// CPhysicsObject::SetPosition (0x006c6070)
// ============================================================================

void CPhysicsObject::SetPosition(float _xMetres, float _yMetres)
{
    b2Vec2 pos;
    pos.x = _xMetres;
    pos.y = _yMetres;
    m_pBody->SetTransform(pos, m_pBody->GetAngle());
    m_pBody->SetAwake(true);
}

// ============================================================================
// CPhysicsObject::SetRotation (0x006c60d0)
// ============================================================================

void CPhysicsObject::SetRotation(float _angleDegrees)
{
    float radians = (_angleDegrees * kPhysicsObjPi) / 180.0f;
    m_pBody->SetTransform(m_pBody->GetPosition(), radians);
    m_pBody->SetAwake(true);
}

// ============================================================================
// CPhysicsObject::SetLinearVelocity (0x006c6130)
// ============================================================================

void CPhysicsObject::SetLinearVelocity(float _xs, float _ys)
{
    if ((_xs * _xs + _ys * _ys) > 0.0f && m_pBody->GetType() == b2_staticBody)
    {
        m_pBody->SetType(b2_kinematicBody);
    }

    b2Vec2 vel;
    vel.x = _xs;
    vel.y = _ys;
    m_pBody->SetLinearVelocity(vel);
    m_pBody->SetAwake(true);
}

// ============================================================================
// CPhysicsObject::SetAngularVelocity (0x006c6200)
// ============================================================================

void CPhysicsObject::SetAngularVelocity(float _omega)
{
    m_pBody->SetAngularVelocity((_omega * kPhysicsObjPi) / 180.0f);
    m_pBody->SetAwake(true);
}

// ============================================================================
// CPhysicsObject::ApplyImpulse / Force / Torque (0x006c6270 .. 0x006c65a0)
// ============================================================================

void CPhysicsObject::ApplyImpulse(float _xWorld, float _yWorld, float _xForceWorld, float _yForceWorld)
{
    b2Vec2 impulse;
    impulse.x = _xForceWorld;
    impulse.y = _yForceWorld;
    b2Vec2 point;
    point.x = _xWorld;
    point.y = _yWorld;
    m_pBody->ApplyLinearImpulse(impulse, point, true);
}

void CPhysicsObject::ApplyForce(float _xWorld, float _yWorld, float _xForceWorld, float _yForceWorld)
{
    b2Vec2 force;
    force.x = _xForceWorld;
    force.y = _yForceWorld;
    b2Vec2 point;
    point.x = _xWorld;
    point.y = _yWorld;
    m_pBody->ApplyForce(force, point, true);
}

void CPhysicsObject::ApplyLocalForce(float _xLocal, float _yLocal, float _xForceLocal, float _yForceLocal)
{
    b2Vec2 localPt;
    localPt.x = _xLocal;
    localPt.y = _yLocal;
    b2Vec2 localForce;
    localForce.x = _xForceLocal;
    localForce.y = _yForceLocal;

    b2Vec2 worldPt    = m_pBody->GetWorldPoint(localPt);
    b2Vec2 worldForce = m_pBody->GetWorldVector(localForce);
    m_pBody->ApplyForce(worldForce, worldPt, true);
}

void CPhysicsObject::ApplyLocalImpulse(float _xLocal, float _yLocal, float _xForceLocal, float _yForceLocal)
{
    b2Vec2 localPt;
    localPt.x = _xLocal;
    localPt.y = _yLocal;
    b2Vec2 localImpulse;
    localImpulse.x = _xForceLocal;
    localImpulse.y = _yForceLocal;

    b2Vec2 worldPt      = m_pBody->GetWorldPoint(localPt);
    b2Vec2 worldImpulse = m_pBody->GetWorldVector(localImpulse);
    m_pBody->ApplyLinearImpulse(worldImpulse, worldPt, true);
}

void CPhysicsObject::ApplyTorque(float _torque)
{
    m_pBody->ApplyTorque(_torque, true);
}

void CPhysicsObject::ApplyAngularImpulse(float _impulse)
{
    m_pBody->ApplyAngularImpulse(_impulse, true);
}

// ============================================================================
// CPhysicsObject::DebugRender / Shapes / Joints (0x006c65f0 .. 0x006c6b82)
// ============================================================================

void CPhysicsObject::DebugRender(float _metreToPixelScale)
{
    if (m_pBody != NULL)
    {
        DebugRenderShapes(_metreToPixelScale);
        DebugRenderJoints(_metreToPixelScale);
    }
}

void CPhysicsObject::DebugRenderShapes(float _scale)
{
    for (b2Fixture* pFix = m_pBody->GetFixtureList(); pFix != NULL; pFix = pFix->GetNext())
    {
        b2Shape* pShape = pFix->GetShape();
        if (pShape->GetType() == b2Shape::e_polygon)
        {
            b2PolygonShape* pPoly = (b2PolygonShape*)pShape;
            float s = sinf(m_pBody->GetAngle());
            float c = cosf(m_pBody->GetAngle());

            for (int32 i = 0; i < pPoly->m_count; ++i)
            {
                int32 next = (i + 1) % pPoly->m_count;
                float x1   = (c * pPoly->m_vertices[i].x    - s * pPoly->m_vertices[i].y    + m_pBody->GetPosition().x) * _scale;
                float y1   = (s * pPoly->m_vertices[i].x    + c * pPoly->m_vertices[i].y    + m_pBody->GetPosition().y) * _scale;
                float x2   = (c * pPoly->m_vertices[next].x - s * pPoly->m_vertices[next].y + m_pBody->GetPosition().x) * _scale;
                float y2   = (s * pPoly->m_vertices[next].x + c * pPoly->m_vertices[next].y + m_pBody->GetPosition().y) * _scale;
                GR_Draw_Line(x1, y1, x2, y2);
            }
        }
        else if (pShape->GetType() == b2Shape::e_circle)
        {
            float r = pShape->m_radius;
            GR_Draw_Ellipse(
                (m_pBody->GetPosition().x - r) * _scale,
                (m_pBody->GetPosition().y - r) * _scale,
                (m_pBody->GetPosition().x + r) * _scale,
                (m_pBody->GetPosition().y + r) * _scale,
                true);
        }
    }
}

void CPhysicsObject::DebugRenderJoints(float _scale)
{
    for (b2JointEdge* pEdge = m_pBody->GetJointList(); pEdge != NULL; pEdge = pEdge->next)
    {
        b2Joint* pJoint = pEdge->joint;
        switch (pJoint->GetType())
        {
        case e_revoluteJoint:
        {
            b2Vec2 a = pJoint->GetAnchorA();
            GR_Draw_Line(a.x * _scale - 2.0f, a.y * _scale - 2.0f, a.x * _scale + 2.0f, a.y * _scale + 2.0f);
            GR_Draw_Line(a.x * _scale - 2.0f, a.y * _scale + 2.0f, a.x * _scale + 2.0f, a.y * _scale - 2.0f);
            break;
        }

        case e_prismaticJoint:
        {
            b2Vec2 a = pJoint->GetAnchorA();
            GR_Draw_Line(a.x * _scale, a.y * _scale, m_pBody->GetPosition().x * _scale, m_pBody->GetPosition().y * _scale);
            break;
        }

        case e_distanceJoint:
        {
            b2Vec2 a = pJoint->GetAnchorA();
            b2Vec2 b = pJoint->GetAnchorB();
            GR_Draw_Line(a.x * _scale, a.y * _scale, b.x * _scale, b.y * _scale);
            break;
        }

        case e_pulleyJoint:
        {
            b2PulleyJoint* pPulley = (b2PulleyJoint*)pJoint;
            b2Vec2         anchor;
            b2Vec2         ground;
            if (pJoint->GetBodyA() == m_pBody)
            {
                anchor = pJoint->GetAnchorA();
                ground = pPulley->GetGroundAnchorA();
            }
            else
            {
                anchor = pJoint->GetAnchorB();
                ground = pPulley->GetGroundAnchorB();
            }
            GR_Draw_Line(anchor.x * _scale, anchor.y * _scale, ground.x * _scale, ground.y * _scale);

            b2Vec2 gA = pPulley->GetGroundAnchorA();
            b2Vec2 gB = pPulley->GetGroundAnchorB();
            GR_Draw_Line(gA.x * _scale, gA.y * _scale, gB.x * _scale, gB.y * _scale);
            break;
        }

        default:
            break;
        }
    }
}

// ============================================================================
// Fixture map & per-fixture material properties (0x006c6b90 .. 0x006c6ea0)
// ============================================================================

int CPhysicsObject::GetFixtureIndex(b2Fixture* _pFixture)
{
    unsigned int idx = m_nextFixtureIndex++;
    b2Fixture*   cur = m_pBody->GetFixtureList();
    while (cur != NULL && cur != _pFixture)
    {
        cur = cur->GetNext();
    }

    if (cur == _pFixture)
    {
        m_pFixtureMap->Add(idx, (b2FixtureContainer*)_pFixture);
    }

    return (int)idx;
}

bool CPhysicsObject::RemoveFixture(int _fixtureIndex)
{
    b2Fixture* pFix = (b2Fixture*)m_pFixtureMap->Find((unsigned int)_fixtureIndex);
    if (pFix == NULL)
    {
        return false;
    }

    Run_Room->GetPhysicsWorld()->InvalidateFixture(pFix);
    m_pBody->DestroyFixture(pFix);
    m_pFixtureMap->Remove((unsigned int)_fixtureIndex);
    return true;
}

float CPhysicsObject::GetFriction(int _fixtureIndex)
{
    b2Fixture* pFix = (b2Fixture*)m_pFixtureMap->Find((unsigned int)_fixtureIndex);
    return (pFix != NULL) ? pFix->GetFriction() : 0.0f;
}

float CPhysicsObject::GetDensity(int _fixtureIndex)
{
    b2Fixture* pFix = (b2Fixture*)m_pFixtureMap->Find((unsigned int)_fixtureIndex);
    return (pFix != NULL) ? pFix->GetDensity() : 0.0f;
}

float CPhysicsObject::GetRestitution(int _fixtureIndex)
{
    b2Fixture* pFix = (b2Fixture*)m_pFixtureMap->Find((unsigned int)_fixtureIndex);
    return (pFix != NULL) ? pFix->GetRestitution() : 0.0f;
}

void CPhysicsObject::SetFriction(int _fixtureIndex, float _friction)
{
    b2Fixture* pFix = (b2Fixture*)m_pFixtureMap->Find((unsigned int)_fixtureIndex);
    if (pFix != NULL)
    {
        pFix->SetFriction(_friction);
    }
}

void CPhysicsObject::SetDensity(int _fixtureIndex, float _density)
{
    b2Fixture* pFix = (b2Fixture*)m_pFixtureMap->Find((unsigned int)_fixtureIndex);
    if (pFix != NULL)
    {
        pFix->SetDensity(_density);
        m_pBody->ResetMassData();
    }
}

void CPhysicsObject::SetRestitution(int _fixtureIndex, float _restitution)
{
    b2Fixture* pFix = (b2Fixture*)m_pFixtureMap->Find((unsigned int)_fixtureIndex);
    if (pFix != NULL)
    {
        pFix->SetRestitution(_restitution);
    }
}
