#ifndef __PHYSICSFIXTURE_CLASS_H__
#define __PHYSICSFIXTURE_CLASS_H__

// ============================================================================
// Files/Physics/PhysicsFixture_Class.h
// Builder wrapper around Box2D b2FixtureDef and b2Shape subclasses plus global
// ID-indexed fixture factory (CPhysicsFixtureFactory).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Files/Physics/PhysicsContactStack.h"

class CInstance;
class CPhysicsWorld;

// ============================================================================
// CPhysicsFixture (Files/Physics/PhysicsFixture_Class.h:19, sizeof == 36)
// ============================================================================

class CPhysicsFixture
{
    friend class CPhysicsFixtureFactory;
    friend class CPhysicsWorld;

public:
    float         m_linearDamping;
    float         m_angularDamping;
    bool          m_awake;
    int           m_vertexCount;
    int           m_vertexStorageSize;
    b2Vec2*       m_pVertices;
    bool          m_kinematic;
    bool          m_loopChain;
    unsigned int  m_fixtureID;
    b2FixtureDef* m_pFixtureDef;

    void          AllocVertices(int _vertexCount);
    b2FixtureDef* GetFixtureDef() const { return m_pFixtureDef; }

    CPhysicsFixture(int _fixtureID);
    void          DeleteShape();
    void          Finalise(CInstance* _pInst);
    bool          CheckPolygonIntegrity();
    ~CPhysicsFixture();

    unsigned int  GetFixtureID() { return m_fixtureID; }

    void SetCircleShape(float _radius);
    void SetBoxShape(float _halfWidth, float _halfHeight);
    void SetEdgeShape(float x1, float y1, float x2, float y2);
    void SetPolygonShape();
    void SetChainShape(bool _loop);
    bool AddShapePoint(float _x, float _y);

    void SetCollisionGroup(int _group)      { m_pFixtureDef->filter.groupIndex = (int16)_group; }
    void SetFriction(float _friction)       { m_pFixtureDef->friction = _friction; }
    void SetRestitution(float _restitution) { m_pFixtureDef->restitution = _restitution; }
    void SetDensity(float _density)         { m_pFixtureDef->density = _density; }
    void SetSensor(bool _sensor)            { m_pFixtureDef->isSensor = _sensor; }
    void SetLinearDamping(float _damping)   { m_linearDamping = _damping; }
    void SetAngularDamping(float _damping)  { m_angularDamping = _damping; }
    void SetKinematic()                     { m_kinematic = true; }
    void SetAwake(bool _awake)              { m_awake = _awake; }
};

// ============================================================================
// CPhysicsFixtureFactory (Files/Physics/PhysicsFixture_Class.h:89, sizeof == 1)
// ============================================================================

class CPhysicsFixtureFactory
{
private:
    static unsigned int          ms_LastFixtureID;
    static Hash<CPhysicsFixture> ms_Fixtures;

    static unsigned int GenerateNewFixtureID() { return ++ms_LastFixtureID; }

public:
    static CPhysicsFixture*       CreateFixture();
    static bool                   DestroyFixture(unsigned int _fixtureID);
    static CPhysicsFixture*       FindFixture(unsigned int _fixtureID);
    static Hash<CPhysicsFixture>* GetFixtureList() { return &ms_Fixtures; }
};

#endif // __PHYSICSFIXTURE_CLASS_H__
