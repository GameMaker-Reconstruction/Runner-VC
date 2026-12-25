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
    /* +0x0000 */ float         m_linearDamping;
    /* +0x0004 */ float         m_angularDamping;
    /* +0x0008 */ bool          m_awake;
    /* +0x000c */ int           m_vertexCount;
    /* +0x0010 */ int           m_vertexStorageSize;
    /* +0x0014 */ b2Vec2*       m_pVertices;
    /* +0x0018 */ bool          m_kinematic;
    /* +0x0019 */ bool          m_loopChain;
    /* +0x001c */ unsigned int  m_fixtureID;
    /* +0x0020 */ b2FixtureDef* m_pFixtureDef;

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

YY_LAYOUT_ASSERT(sizeof(CPhysicsFixture) == 36,                                "CPhysicsFixture size mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_linearDamping)     == 0x0000,     "CPhysicsFixture::m_linearDamping offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_angularDamping)    == 0x0004,     "CPhysicsFixture::m_angularDamping offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_awake)             == 0x0008,     "CPhysicsFixture::m_awake offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_vertexCount)       == 0x000c,     "CPhysicsFixture::m_vertexCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_vertexStorageSize) == 0x0010,     "CPhysicsFixture::m_vertexStorageSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_pVertices)         == 0x0014,     "CPhysicsFixture::m_pVertices offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_kinematic)         == 0x0018,     "CPhysicsFixture::m_kinematic offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_loopChain)         == 0x0019,     "CPhysicsFixture::m_loopChain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_fixtureID)         == 0x001c,     "CPhysicsFixture::m_fixtureID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPhysicsFixture, m_pFixtureDef)       == 0x0020,     "CPhysicsFixture::m_pFixtureDef offset mismatch");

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

YY_LAYOUT_ASSERT(sizeof(CPhysicsFixtureFactory) == 1, "CPhysicsFixtureFactory size mismatch");

#endif // __PHYSICSFIXTURE_CLASS_H__
