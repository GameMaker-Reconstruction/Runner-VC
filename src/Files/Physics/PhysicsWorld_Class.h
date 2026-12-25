#ifndef __PHYSICSWORLD_CLASS_H__
#define __PHYSICSWORLD_CLASS_H__

// ============================================================================
// Files/Physics/PhysicsWorld_Class.h
// Per-room Box2D/LiquidFun physics world controller managing rigid bodies,
// joints, collision category bitmasks, contact dispatch, debug rendering, and
// LiquidFun particle systems / particle groups.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Physics/PhysicsContactStack.h"

typedef unsigned int TColor;

class CInstance;
class CSprite;
class IBuffer;
class CPhysicsFixture;
class CPhysicsObject;
class CPhysicsJoint;
class CPhysicsDebugRender;
class CRunnerContactListener;

// ============================================================================
// CPhysicsWorld (Files/Physics/PhysicsWorld_Class.h:42, sizeof == 488)
// ============================================================================

class CPhysicsWorld
{
public:
    typedef struct
    {
        int          objectIndex;
        unsigned int categoryBits;
        unsigned int maskBits;
    } tCollisionSettings;

    static char ms_debugTraceMsg[512];
    static void SetDebugMode();
    static void SetTraceMsg(char* _pTraceMsg);

    ContactsStack           m_contactsStack;
    AggregatedContactResult* m_pCurrentContact;
    b2World*                m_pWorld;
    b2ParticleGroupDef      m_particleGroupDef;
    b2ParticleGroup**       m_ppParticleGroups;
    int                     m_particleGroupCount;
    CPhysicsDebugRender*    m_pDebugRenderer;
    CRunnerContactListener* m_pContactListener;
    int                     m_updateSpeed;
    int                     m_updateIterations;
    float                   m_pixelToMetreScale;
    bool                    m_paused;
    tCollisionSettings      m_objectToCollisionCategory[32];

private:
    void                     Init();
    void                     ContactCallback();
    void                     UpdatePaths();
    void                     StorePreviousPositions();
    void                     TransferPhysicalPositions();
    void                     DispatchContactEvents();
    AggregatedContactResult* GetValidCollisionData(CInstance* _inst);
    void                     DestroyBodies();
    void                     DestroyJoints();

    int                      GetCollisionCategory(int _objectIndex);
    int                      AssignCollisionCategory(int _objectIndex);
    int                      FindBaseObjectForCollisions(int _objectIndex, int _collisionSetSize);
    int                      BuildCollisionBits(int _objectIndex);
    int                      BuildCollisionFilter(int _objectIndex);
    void                     UpdateInstantiatedShapesCollisionBits();
    int                      GetFixtureIndex(b2Body* _pBody, b2Fixture* _pFixture);
    void                     ApplyVisualOffset(float _angle, const b2Vec2& _visualOffs, b2Vec2& _outOffs);
    int                      GetFreeParticleGroupSlot();
    void                     GetParticleData(IBuffer* _buffer, uint32 _dataFlags, int _startIndex, int _endIndex);
    b2ParticleGroup*         GetParticleGroup(int _groupIndex);

public:
    CPhysicsWorld(float _pixelToMetreScale, int _defaultSpeed);
    CPhysicsWorld(CPhysicsWorld* _pWorldToCopy);
    ~CPhysicsWorld();

    b2World* GetWorld() const                      { return m_pWorld; }
    float    GetPixelToMetreScale() const          { return m_pixelToMetreScale; }
    int      GetUpdateSpeed() const                { return m_updateSpeed; }

    void     SetUpdateSpeed(int _speed)            { m_updateSpeed = _speed; }
    void     SetUpdateIterations(int _iterations)  { m_updateIterations = _iterations; }
    void     SetPixelToMetreScale(float _scale)    { m_pixelToMetreScale = _scale; }
    void     Pause()                               { m_paused = true; }
    void     Resume()                              { m_paused = false; }

    void     Update(int _roomSpeedHz, bool _UpdatePaths = true);
    void     DebugRender(uint32 _flags);

    int      CreateBody(CPhysicsFixture* _pFixture, CInstance* _pInst, float _xoffs = 0.0f, float _yoffs = 0.0f);
    void     DestroyBody(CPhysicsObject* pBody);
    void     RemoveFixture(int _fixtureID);
    void     InvalidateFixture(b2Fixture* pFixture);

    int CreateDistanceJoint(
        CPhysicsObject* _bodyA,
        CPhysicsObject* _bodyB,
        float           _xWorldAnchorA,
        float           _yWorldAnchorA,
        float           _xWorldAnchorB,
        float           _yWorldAnchorB,
        bool            _collideConnected);

    int CreateRopeJoint(
        CPhysicsObject* _bodyA,
        CPhysicsObject* _bodyB,
        float           _xWorldAnchorA,
        float           _yWorldAnchorA,
        float           _xWorldAnchorB,
        float           _yWorldAnchorB,
        float           _maxLength,
        bool            _collideConnected);

    int CreateRevoluteJoint(
        CPhysicsObject* _bodyA,
        CPhysicsObject* _bodyB,
        float           _xWorldAnchor,
        float           _yWorldAnchor,
        float           _lowerAngleLimit,
        float           _upperAngleLimit,
        bool            _useLimits,
        float           _maxMotorTorque,
        float           _maxSpeed,
        bool            _useMotor,
        bool            _collideConnected);

    int CreatePrismaticJoint(
        CPhysicsObject* _bodyA,
        CPhysicsObject* _bodyB,
        float           _xWorldAnchor,
        float           _yWorldAnchor,
        float           _xWorldAxis,
        float           _yWorldAxis,
        float           _lowerTranslationLimit,
        float           _upperTranslationLimit,
        bool            _useLimits,
        float           _maxMotorForce,
        float           _maxSpeed,
        bool            _useMotor,
        bool            _collideConnected);

    int CreatePulleyJoint(
        CPhysicsObject* _bodyA,
        CPhysicsObject* _bodyB,
        float           _xWorldGroundAnchorA,
        float           _yWorldGroundAnchorA,
        float           _xWorldGroundAnchorB,
        float           _yWorldGroundAnchorB,
        float           _xLocalAnchorA,
        float           _yLocalAnchorA,
        float           _xLocalAnchorB,
        float           _yLocalAnchorB,
        float           _ratio,
        bool            _collideConnected);

    int CreateWheelJoint(
        CPhysicsObject* _bodyA,
        CPhysicsObject* _bodyB,
        float           _xWorldAnchor,
        float           _yWorldAnchor,
        float           _xWorldAxis,
        float           _yWorldAxis,
        bool            _enableMotor,
        float           _maxMotorTorque,
        float           _motorSpeed,
        float           _freqHz,
        float           _dampingRatio,
        bool            _collideConnected);

    int CreateWeldJoint(
        CPhysicsObject* _bodyA,
        CPhysicsObject* _bodyB,
        float           _xWorldAnchor,
        float           _yWorldAnchor,
        float           _refAngle,
        float           _freqHz,
        float           _dampingRatio,
        bool            _collideConnected);

    int CreateFrictionJoint(
        CPhysicsObject* _bodyA,
        CPhysicsObject* _bodyB,
        float           _xWorldAnchor,
        float           _yWorldAnchor,
        float           _maxForce,
        float           _maxTorque,
        bool            _collideConnected);

    int CreateGearJoint(
        CPhysicsObject* _bodyA,
        CPhysicsObject* _bodyB,
        CPhysicsJoint*  _jointA,
        CPhysicsJoint*  _jointB,
        float           _ratio);

    bool DeleteJoint(int _jointID);
    void SetGravity(float _xAcc, float _yAcc);

    bool GetCurrentContactPosition(CInstance* _inst, int _index, float& _outX, float& _outY);
    bool GetCurrentContactNormal(CInstance* _inst, int _index, float& _outX, float& _outY);
    int  GetCurrentContactPointCount(CInstance* _inst);

    void RegisterContactResult(b2Contact* _result);
    bool TestOverlap(CInstance* _inst, CInstance* _other, float _instx, float _insty, float _instrot);

    // LiquidFun particle system API
    int  CreateParticle(uint32 _flags, float _x, float _y, float _xspeed, float _yspeed, TColor _col, float _alpha, int _category);
    void DeleteParticle(int _particleIndex);

    void BeginParticleGroup(
        uint32 _typeflags,
        uint32 _groupflags,
        float  _x,
        float  _y,
        float  _ang,
        float  _xspeed,
        float  _yspeed,
        float  _omega,
        TColor _col,
        float  _alpha,
        float  _strength,
        int    _category);
    void ParticleGroupCircle(float _radius);
    void ParticleGroupBox(float _halfWidth, float _halfHeight);
    void ParticleGroupPoly();
    void ParticleGroupAddPoint(float _x, float _y);
    int  EndParticleGroup();
    void JoinParticleGroups(int _groupTo, int _groupFrom);
    void DeleteParticleGroup(int _groupIndex);

    void DeleteParticleCircleRegion(float _x, float _y, float _radius);
    void DeleteParticleBoxRegion(float _x, float _y, float _halfWidth, float _halfHeight);
    void DeleteParticlePolyRegion(float* _points, int _count);

    void  SetParticleFlags(int _ind, uint32 _flags);
    void  SetParticleCategoryFlags(int _category, uint32 _flags);
    void  SetParticleGroupFlags(int _groupIndex, uint32 _flags);
    int32 GetParticleGroupFlags(int _groupIndex);

    int32 GetParticleCount() const { return m_pWorld->GetParticleCount(); }
    int32 GetParticleCountExt(uint32 _typeMask, int _category)
    {
        uint32* pFlags    = m_pWorld->GetParticleFlagsBuffer();
        void**  pUserData = m_pWorld->GetParticleUserDataBuffer();
        int32   total     = m_pWorld->GetParticleCount();
        int32   matched   = 0;
        for (int32 i = 0; i < total; ++i)
        {
            if ((pFlags[i] == 0u || (pFlags[i] & _typeMask) != 0u) &&
                (_category == 0 || pUserData[i] == (void*)(intptr_t)_category))
            {
                ++matched;
            }
        }
        return matched;
    }

    void  GetParticleData(IBuffer* _buffer, uint32 _dataFlags);
    void  GetParticleDataParticle(int _index, IBuffer* _buffer, uint32 _dataFlags);
    int32 GetParticleGroupCount(int _groupIndex);
    void  GetParticleDataGroup(int _groupIndex, IBuffer* _buffer, uint32 _dataFlags);

    int32 GetParticleMaxCount() const                { return m_pWorld->GetParticleMaxCount(); }
    float GetParticleRadius() const                  { return m_pWorld->GetParticleRadius() / m_pixelToMetreScale; }
    float GetParticleDensity() const                 { return m_pWorld->GetParticleDensity(); }
    float GetParticleDamping() const                 { return m_pWorld->GetParticleDamping(); }
    float GetParticleGravityScale() const            { return m_pWorld->GetParticleGravityScale(); }

    void  SetParticleMaxCount(int32 _count)          { m_pWorld->SetParticleMaxCount(_count); }
    void  SetParticleRadius(float _radius)           { m_pWorld->SetParticleRadius(_radius * m_pixelToMetreScale); }
    void  SetParticleDensity(float _density)         { m_pWorld->SetParticleDensity(_density); }
    void  SetParticleDamping(float _damping)         { m_pWorld->SetParticleDamping(_damping); }
    void  SetParticleGravityScale(float _scale)      { m_pWorld->SetParticleGravityScale(_scale); }

    float GetParticleGroupMass(int _groupIndex);
    float GetParticleGroupInertia(int _groupIndex);
    float GetParticleGroupCentreX(int _groupIndex);
    float GetParticleGroupCentreY(int _groupIndex);
    float GetParticleGroupVelocityX(int _groupIndex);
    float GetParticleGroupVelocityY(int _groupIndex);
    float GetParticleGroupOmega(int _groupIndex);
    float GetParticleGroupX(int _groupIndex);
    float GetParticleGroupY(int _groupIndex);
    float GetParticleGroupAngle(int _groupIndex);

    void DrawParticles(uint32 _typeMask, int _category, CSprite* _spr, int _subimg);
    void DrawParticlesExt(
        uint32 _typeMask,
        int    _category,
        CSprite* _spr,
        int    _subimg,
        float  _xsc,
        float  _ysc,
        float  _ang,
        TColor _col,
        float  _alpha);
};

#endif // __PHYSICSWORLD_CLASS_H__
