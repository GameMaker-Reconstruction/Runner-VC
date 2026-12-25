// ============================================================================
// Files/Physics/PhysicsWorld_Class.cpp
// Implements CPhysicsWorld: rigid-body world lifecycle, per-step simulation,
// path synchronization, collision category allocation, contact dispatch,
// Box2D joint creation, overlap queries, debug rendering, and LiquidFun
// particle/particle-group management and rendering.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Files/Physics/PhysicsWorld_Class.h"
#include "Files/Physics/PhysicsContactListener.h"
#include "Files/Physics/PhysicsContactStack.h"
#include "Files/Physics/PhysicsFixture_Class.h"
#include "Files/Physics/PhysicsJoint_Class.h"
#include "Files/Physics/PhysicsObject_Class.h"
#include "Files/Physics/PhysicsWorldDebugRender.h"

#include "Platform/MemoryManager.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Code/Code_Error.h"
#include "Files/Event/Event_Main.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Object/Object_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Runner/YYFile.h"
#include "Files/Sprite/Sprite_Class.h"

#include "Files/Debug/Debug_Profile.h"
#include "Files/Debug/Profiler.h"


// ============================================================================
// Static debug trace buffer & Box2D release-assert hook
// ============================================================================

char CPhysicsWorld::ms_debugTraceMsg[512];

inline void yoyo_b2relassert(bool _assertion, const wchar_t* _expression)
{
    if (!_assertion)
    {
        char errstr[1024];
        sprintf(errstr, "%ls %s", _expression, CPhysicsWorld::ms_debugTraceMsg);
        Error_Show_Action(errstr, false);
    }
}

void CPhysicsWorld::SetDebugMode()
{
    b2relassert        = (b2AssertFn)yoyo_b2relassert;
    ms_debugTraceMsg[0] = '\0';
}

void CPhysicsWorld::SetTraceMsg(char* _pTraceMsg)
{
    if (b2relassert == (b2AssertFn)yoyo_b2relassert)
    {
        strncpy(ms_debugTraceMsg, _pTraceMsg, sizeof(ms_debugTraceMsg) - 1);
    }
}

// ============================================================================
// Construction, initialization, and teardown
// ============================================================================

CPhysicsWorld::CPhysicsWorld(float _pixelToMetreScale, int _defaultSpeed)
{
    m_updateIterations  = 10;
    m_updateSpeed       = _defaultSpeed;
    m_pixelToMetreScale = _pixelToMetreScale;

    b2Vec2 gravity;
    gravity.x = 0.0f;
    gravity.y = 10.0f;
    m_pWorld  = new b2World(gravity);

    Init();
}

CPhysicsWorld::CPhysicsWorld(CPhysicsWorld* _pWorldToCopy)
{
    m_updateIterations  = _pWorldToCopy->m_updateIterations;
    m_updateSpeed       = _pWorldToCopy->m_updateSpeed;
    m_pixelToMetreScale = _pWorldToCopy->m_pixelToMetreScale;

    b2Vec2 gravity = _pWorldToCopy->m_pWorld->GetGravity();
    m_pWorld       = new b2World(gravity);

    Init();
}

void CPhysicsWorld::Init()
{
    m_paused             = false;
    m_pCurrentContact    = NULL;
    m_ppParticleGroups   = NULL;
    m_particleGroupCount = 0;

    m_pContactListener = new CRunnerContactListener(this);
    m_pWorld->SetContactListener(m_pContactListener);

    for (int i = 0; i < 32; ++i)
    {
        m_objectToCollisionCategory[i].objectIndex = -1;
    }

    m_pDebugRenderer = new CPhysicsDebugRender(this);
    m_pWorld->SetDebugDraw(m_pDebugRenderer);
}

CPhysicsWorld::~CPhysicsWorld()
{
    if ((uintptr_t)m_pWorld != 0xFEEEFEEEu)
    {
        for (int i = 0; i < m_particleGroupCount; ++i)
        {
            DeleteParticleGroup(i);
        }

        m_pWorld->SetContactListener(NULL);
        delete m_pContactListener;

        if (Run_Room != NULL && Run_Room->GetPhysicsWorld() == this)
        {
            DestroyBodies();
            DestroyJoints();
        }

        delete m_pWorld;
    }

    delete m_pDebugRenderer;
}

void CPhysicsWorld::DestroyBodies()
{
    CInstance* pInst = Run_Room->GetActiveList()->m_pFirst;
    if ((uintptr_t)pInst == 0xFEEEFEEEu)
    {
        return;
    }

    while (pInst != NULL)
    {
        CPhysicsObject* pPhys = pInst->GetPhysicsObject();
        if (pPhys != NULL)
        {
            for (b2Body* pBody = m_pWorld->GetBodyList(); pBody != NULL; pBody = pBody->GetNext())
            {
                if (pPhys->GetPhysicsBody() == pBody)
                {
                    delete pPhys;
                    pInst->SetPhysicsObject(NULL);
                    break;
                }
            }
        }
        pInst = pInst->GetNext();
    }
}

void CPhysicsWorld::DestroyJoints()
{
    b2Joint* pJoint = m_pWorld->GetJointList();
    while (pJoint != NULL)
    {
        b2Joint*       pNext      = pJoint->GetNext();
        CPhysicsJoint* pPhysJoint = CPhysicsJointFactory::FindJoint(pJoint);
        if (pPhysJoint != NULL)
        {
            CPhysicsJointFactory::DestroyJoint(this, (unsigned int)pPhysJoint->GetJointID());
        }
        pJoint = pNext;
    }
}

bool CPhysicsWorld::DeleteJoint(int _jointID)
{
    return CPhysicsJointFactory::DestroyJoint(this, (unsigned int)_jointID);
}

// ============================================================================
// Per-step simulation, path synchronization, and contact event dispatch
// ============================================================================

void CPhysicsWorld::UpdatePaths()
{
    CInstance* pInst = Run_Room->GetActiveList()->m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->GetNext();
        if (pInst->GetPathIndex() >= 0)
        {
            CPhysicsObject* pPhys = pInst->GetPhysicsObject();
            if (pPhys != NULL && pPhys->GetPhysicsBody()->GetType() != b2_dynamicBody)
            {
                if (pInst->Adapt_Path())
                {
                    Perform_Event(pInst, pInst, EVENT_OTHER, EVENT_OTHER_ENDOFPATH);
                }
                pPhys->SetPosition(
                    pInst->GetX() * m_pixelToMetreScale,
                    pInst->GetY() * m_pixelToMetreScale);
            }
            else
            {
                if (pInst->Adapt_Path())
                {
                    Perform_Event(pInst, pInst, EVENT_OTHER, EVENT_OTHER_ENDOFPATH);
                }
            }
        }
        pInst = pNext;
    }
}

void CPhysicsWorld::StorePreviousPositions()
{
    for (b2Body* pBody = m_pWorld->GetBodyList(); pBody != NULL; pBody = pBody->GetNext())
    {
        CInstance* pInst = (CInstance*)pBody->GetUserData();
        if (pInst != NULL)
        {
            CPhysicsObject* pPhys = pInst->GetPhysicsObject();
            pPhys->m_previousPosition = pBody->GetPosition();
        }
    }
}

void CPhysicsWorld::Update(int _roomSpeedHz, bool _UpdatePaths)
{
    if (g_bProfile)
    {
        g_Profiler.Push(6, ePRF_PhysicsWorldUpdate);
    }

    if (_roomSpeedHz > 0)
    {
        if (_UpdatePaths)
        {
            UpdatePaths();
        }

        if (!m_paused)
        {
            StorePreviousPositions();

            float updateSpeed = (float)m_updateSpeed;
            float numSteps    = updateSpeed / (float)_roomSpeedHz;
            if (numSteps > 0.0f)
            {
                float baseStep = 1.0f / updateSpeed;
                do
                {
                    float dt = (numSteps <= 1.0f) ? (baseStep * numSteps) : baseStep;
                    m_pWorld->Step(dt, m_updateIterations, m_updateIterations);
                    numSteps -= 1.0f;
                }
                while (numSteps > 0.0f);
            }

            m_pWorld->ClearForces();
            TransferPhysicalPositions();
            DispatchContactEvents();
        }
    }

    if (g_bProfile)
    {
        g_Profiler.Pop();
    }
}

void CPhysicsWorld::ApplyVisualOffset(float _angle, const b2Vec2& _visualOffs, b2Vec2& _outOffs)
{
    if (_visualOffs.x == 0.0f && _visualOffs.y == 0.0f)
    {
        _outOffs.x = _visualOffs.x;
        _outOffs.y = 0.0f;
    }
    else
    {
        float c    = cosf(_angle);
        float s    = sinf(_angle);
        _outOffs.x = (_visualOffs.x * c) - (_visualOffs.y * s);
        _outOffs.y = (_visualOffs.x * s) + (_visualOffs.y * c);
    }
}

void CPhysicsWorld::TransferPhysicalPositions()
{
    b2Body* pBody = m_pWorld->GetBodyList();
    if (pBody == NULL)
    {
        return;
    }

    float metreToPixel = 1.0f / m_pixelToMetreScale;
    do
    {
        CInstance* pInst = (CInstance*)pBody->GetUserData();
        if (pInst != NULL)
        {
            float           angle = pBody->GetAngle();
            CPhysicsObject* pPhys = pInst->GetPhysicsObject();
            b2Vec2          offs;
            ApplyVisualOffset(angle, pPhys->GetVisualOffset(), offs);

            pInst->i_x = (pBody->GetPosition().x * metreToPixel) + offs.x;
            pInst->i_y = (pBody->GetPosition().y * metreToPixel) + offs.y;
            pInst->SetImageAngle((pBody->GetAngle() * -180.0f) / 3.1415927f);
            pInst->SetDirtyBBox(true);
        }
        pBody = pBody->GetNext();
    }
    while (pBody != NULL);
}

void CPhysicsWorld::DispatchContactEvents()
{
    for (;;)
    {
        AggregatedContactResult* pResult = m_contactsStack.Pop();
        if (pResult == NULL)
        {
            break;
        }

        if (pResult->fixture1 != NULL && pResult->fixture2 != NULL)
        {
            b2Body* pBody1 = pResult->fixture1->GetBody();
            b2Body* pBody2 = pResult->fixture2->GetBody();
            if (pBody1 != NULL && pBody2 != NULL)
            {
                CInstance* pInst1 = (CInstance*)pBody1->GetUserData();
                CInstance* pInst2 = (CInstance*)pBody2->GetUserData();
                m_pCurrentContact = pResult;
                if (pInst1 != NULL && pInst2 != NULL)
                {
                    Perform_Event(pInst1, pInst2, EVENT_COLLISION, pInst2->GetObjectIndex());
                    Perform_Event(pInst2, pInst1, EVENT_COLLISION, pInst1->GetObjectIndex());
                }
                m_pCurrentContact = NULL;
            }
        }
    }
}

void CPhysicsWorld::RegisterContactResult(b2Contact* _result)
{
    m_contactsStack.Push(_result);
}

void CPhysicsWorld::InvalidateFixture(b2Fixture* pFixture)
{
    int count = m_contactsStack.Size();
    for (int i = 0; i < count; ++i)
    {
        AggregatedContactResult* pElem = m_contactsStack.GetElement(i);
        if (pElem->fixture1 == pFixture)
        {
            pElem->fixture1 = NULL;
        }
        if (pElem->fixture2 == pFixture)
        {
            pElem->fixture2 = NULL;
        }
    }
}

void CPhysicsWorld::DebugRender(uint32 _flags)
{
    uint32 b2Flags = (_flags & 0x03u)
                   | ((_flags << 2) & 0x10u)
                   | ((_flags >> 1) & 0x04u)
                   | ((_flags >> 3) & 0x08u);
    m_pDebugRenderer->SetFlags(b2Flags);
    m_pWorld->DrawDebugData();
    m_pDebugRenderer->SetFlags(0u);
}

// ============================================================================
// Collision category allocation & body creation/destruction
// ============================================================================

int CPhysicsWorld::GetCollisionCategory(int _objectIndex)
{
    for (int i = 0; i < 32; ++i)
    {
        if (m_objectToCollisionCategory[i].objectIndex == _objectIndex)
        {
            return i;
        }
    }
    return -1;
}

int CPhysicsWorld::AssignCollisionCategory(int _objectIndex)
{
    int existing = GetCollisionCategory(_objectIndex);
    if (existing != -1)
    {
        return existing;
    }

    for (int i = 0; i < 32; ++i)
    {
        if (m_objectToCollisionCategory[i].objectIndex == -1)
        {
            m_objectToCollisionCategory[i].objectIndex  = _objectIndex;
            m_objectToCollisionCategory[i].categoryBits = 1u << i;
            m_objectToCollisionCategory[i].maskBits     = 0u;
            return i;
        }
    }

    char errstr[1024];
    sprintf(
        errstr,
        "Unable to assign a collision category for object %s.\n"
        "Consider using parenting to reduce collision overheads where possible.",
        Object_Name(_objectIndex));
    Error_Show_Action(errstr, false);
    return -1;
}

int CPhysicsWorld::FindBaseObjectForCollisions(int _objectIndex, int _collisionSetSize)
{
    int        baseObjIndex = _objectIndex;
    CObjectGM* pObj         = Object_Data(_objectIndex);

    for (;;)
    {
        int parentIndex = pObj->GetParent();
        if (parentIndex < 0 || !Object_Exists(parentIndex))
        {
            return baseObjIndex;
        }

        CObjectGM* pParent = Object_Data(parentIndex);
        int        parentID = pParent->GetID();
        int        parentCollisions = 0;
        for (int i = 0; i < obj_col_numb; ++i)
        {
            int other = -1;
            if (obj_col_pairs.arr[i].obj1 == parentID)
            {
                other = obj_col_pairs.arr[i].obj2;
            }
            else if (obj_col_pairs.arr[i].obj2 == parentID)
            {
                other = obj_col_pairs.arr[i].obj1;
            }
            if (other != -1)
            {
                ++parentCollisions;
            }
        }

        if (parentCollisions != _collisionSetSize)
        {
            return baseObjIndex;
        }

        pObj         = pParent;
        baseObjIndex = parentID;
    }
}

int CPhysicsWorld::BuildCollisionBits(int _objectIndex)
{
    int numPairs = obj_col_numb;
    if (numPairs <= 0)
    {
        return -1;
    }

    int* pCollisions    = (int*)alloca(sizeof(int) * (size_t)numPairs);
    int  collisionCount = 0;

    for (int i = 0; i < numPairs; ++i)
    {
        int other = -1;
        if (obj_col_pairs.arr[i].obj1 == _objectIndex)
        {
            other = obj_col_pairs.arr[i].obj2;
        }
        else if (obj_col_pairs.arr[i].obj2 == _objectIndex)
        {
            other = obj_col_pairs.arr[i].obj1;
        }
        if (other != -1)
        {
            pCollisions[collisionCount++] = other;
        }
    }

    if (collisionCount == 0)
    {
        return -1;
    }

    int baseObj  = FindBaseObjectForCollisions(_objectIndex, collisionCount);
    int category = AssignCollisionCategory(baseObj);
    if (category == -1)
    {
        return -1;
    }

    for (int i = 0; i < collisionCount; ++i)
    {
        int otherObj = pCollisions[i];
        for (int j = 0; j < 32; ++j)
        {
            if (m_objectToCollisionCategory[j].objectIndex == otherObj)
            {
                m_objectToCollisionCategory[category].maskBits |= m_objectToCollisionCategory[j].categoryBits;
                m_objectToCollisionCategory[j].maskBits        |= m_objectToCollisionCategory[category].categoryBits;
            }
        }
    }

    return category;
}

void CPhysicsWorld::UpdateInstantiatedShapesCollisionBits()
{
    for (b2Body* pBody = m_pWorld->GetBodyList(); pBody != NULL; pBody = pBody->GetNext())
    {
        CInstance* pInst = (CInstance*)pBody->GetUserData();
        if (pInst != NULL)
        {
            CPhysicsObject* pPhys = pInst->GetPhysicsObject();
            if (pPhys != NULL && pPhys->m_collisionCategory != -1)
            {
                b2Filter filter;
                filter.categoryBits = m_objectToCollisionCategory[pPhys->m_collisionCategory].categoryBits;
                filter.maskBits     = m_objectToCollisionCategory[pPhys->m_collisionCategory].maskBits;

                for (b2Fixture* pFix = pBody->GetFixtureList(); pFix != NULL; pFix = pFix->GetNext())
                {
                    filter.groupIndex = pFix->GetFilterData().groupIndex;
                    pFix->SetFilterData(filter);
                }
            }
        }
    }
}

int CPhysicsWorld::CreateBody(CPhysicsFixture* _pFixture, CInstance* _pInst, float _xoffs, float _yoffs)
{
    _pFixture->Finalise(_pInst);
    b2FixtureDef* pFixDef = _pFixture->GetFixtureDef();
    if (pFixDef->shape == NULL)
    {
        char errstr[1024];
        sprintf(errstr, "No fixture shape data present for %s\n", _pInst->GetObj()->GetName());
        Error_Show(errstr, true);
        return -1;
    }

    int category = BuildCollisionBits(_pInst->GetObjectIndex());
    if (category == -1)
    {
        pFixDef->filter.categoryBits = 0u;
        pFixDef->filter.maskBits     = 0u;
    }
    else
    {
        pFixDef->filter.categoryBits = m_objectToCollisionCategory[category].categoryBits;
        pFixDef->filter.maskBits     = m_objectToCollisionCategory[category].maskBits;
    }

    b2BodyType bodyType = b2_dynamicBody;
    if (pFixDef->density <= 0.0f)
    {
        bodyType = _pFixture->m_kinematic ? b2_kinematicBody : b2_staticBody;
    }

    CPhysicsObject* pExisting = _pInst->GetPhysicsObject();
    if (pExisting != NULL)
    {
        b2Body* pBody = pExisting->GetPhysicsBody();
        if (pBody->GetFixtureList() == NULL)
        {
            pBody->SetType(bodyType);
        }
        b2Fixture* pFix = pBody->CreateFixture(pFixDef);
        return pExisting->GetFixtureIndex(pFix);
    }

    b2BodyDef bodyDef;
    bodyDef.type           = bodyType;
    bodyDef.linearDamping  = _pFixture->m_linearDamping;
    bodyDef.angularDamping = _pFixture->m_angularDamping;
    bodyDef.userData       = _pInst;
    bodyDef.angle          = (_pInst->GetImageAngle() * -3.1415927f) / 180.0f;
    bodyDef.awake          = _pFixture->m_awake;

    b2Vec2 visualOffs;
    visualOffs.x = _xoffs;
    visualOffs.y = _yoffs;
    b2Vec2 rotOffs;
    ApplyVisualOffset(bodyDef.angle, visualOffs, rotOffs);

    bodyDef.position.x = (_pInst->GetX() - rotOffs.x) * m_pixelToMetreScale;
    bodyDef.position.y = (_pInst->GetY() - rotOffs.y) * m_pixelToMetreScale;

    b2Body*    pBody = m_pWorld->CreateBody(&bodyDef);
    b2Fixture* pFix  = pBody->CreateFixture(pFixDef);

    CPhysicsObject* pPhys = new CPhysicsObject(pBody, category, _xoffs, _yoffs);
    _pInst->SetPhysicsObject(pPhys);

    int fixtureIndex = pPhys->GetFixtureIndex(pFix);
    UpdateInstantiatedShapesCollisionBits();
    return fixtureIndex;
}

void CPhysicsWorld::DestroyBody(CPhysicsObject* pBody)
{
    m_pWorld->DestroyBody(pBody->GetPhysicsBody());
}

void CPhysicsWorld::SetGravity(float _xAcc, float _yAcc)
{
    b2Vec2 gravity;
    gravity.x = _xAcc;
    gravity.y = _yAcc;
    m_pWorld->SetGravity(gravity);

    if (_xAcc != 0.0f || _yAcc != 0.0f)
    {
        for (b2Body* pBody = m_pWorld->GetBodyList(); pBody != NULL; pBody = pBody->GetNext())
        {
            if (pBody->GetType() == b2_dynamicBody)
            {
                pBody->SetAwake(true);
            }
        }
    }
}

// ============================================================================
// Current collision contact queries
// ============================================================================

AggregatedContactResult* CPhysicsWorld::GetValidCollisionData(CInstance* _inst)
{
    if (m_pCurrentContact == NULL)
    {
        return NULL;
    }

    if (m_pCurrentContact->fixture1->GetBody()->GetUserData() != _inst &&
        m_pCurrentContact->fixture2->GetBody()->GetUserData() != _inst)
    {
        return NULL;
    }

    return m_pCurrentContact;
}

bool CPhysicsWorld::GetCurrentContactPosition(CInstance* _inst, int _index, float& _outX, float& _outY)
{
    AggregatedContactResult* pContact = GetValidCollisionData(_inst);
    if (pContact == NULL)
    {
        return false;
    }

    int   manifoldCount = pContact->Manifolds();
    int   pointOffset   = 0;
    float metreToPixel  = 1.0f / m_pixelToMetreScale;

    for (int i = 0; i < manifoldCount; ++i)
    {
        int nextOffset = pointOffset + pContact->manifolds[i].pointCount;
        if (nextOffset >= _index)
        {
            int localIdx = _index - pointOffset;
            _outX        = pContact->worldManifolds[i].points[localIdx].x * metreToPixel;
            _outY        = pContact->worldManifolds[i].points[localIdx].y * metreToPixel;
            return true;
        }
        pointOffset = nextOffset;
    }

    return false;
}

bool CPhysicsWorld::GetCurrentContactNormal(CInstance* _inst, int _index, float& _outX, float& _outY)
{
    AggregatedContactResult* pContact = GetValidCollisionData(_inst);
    if (pContact == NULL)
    {
        return false;
    }

    int manifoldCount = pContact->Manifolds();
    int pointOffset   = 0;

    for (int i = 0; i < manifoldCount; ++i)
    {
        pointOffset += pContact->manifolds[i].pointCount;
        if (pointOffset >= _index)
        {
            _outX = pContact->worldManifolds[i].normal.x;
            _outY = pContact->worldManifolds[i].normal.y;
            return true;
        }
    }

    return false;
}

int CPhysicsWorld::GetCurrentContactPointCount(CInstance* _inst)
{
    AggregatedContactResult* pContact = GetValidCollisionData(_inst);
    if (pContact == NULL)
    {
        return 0;
    }

    int total         = 0;
    int manifoldCount = pContact->Manifolds();
    for (int i = 0; i < manifoldCount; ++i)
    {
        total += pContact->manifolds[i].pointCount;
    }
    return total;
}

// ============================================================================
// Box2D joint creation helpers
// ============================================================================

int CPhysicsWorld::CreateDistanceJoint(
    CPhysicsObject* _bodyA,
    CPhysicsObject* _bodyB,
    float           _xWorldAnchorA,
    float           _yWorldAnchorA,
    float           _xWorldAnchorB,
    float           _yWorldAnchorB,
    bool            _collideConnected)
{
    b2Body* bA = _bodyA->GetPhysicsBody();
    b2Body* bB = _bodyB->GetPhysicsBody();
    bA->SetAwake(true);
    bB->SetAwake(true);

    b2Vec2 anchorA;
    anchorA.x = _xWorldAnchorA * m_pixelToMetreScale;
    anchorA.y = _yWorldAnchorA * m_pixelToMetreScale;

    b2Vec2 anchorB;
    anchorB.x = _xWorldAnchorB * m_pixelToMetreScale;
    anchorB.y = _yWorldAnchorB * m_pixelToMetreScale;

    b2DistanceJointDef jointDef;
    jointDef.Initialize(bA, bB, anchorA, anchorB);
    jointDef.collideConnected = _collideConnected;

    return CPhysicsJointFactory::CreateJoint(this, jointDef)->GetJointID();
}

int CPhysicsWorld::CreateRopeJoint(
    CPhysicsObject* _bodyA,
    CPhysicsObject* _bodyB,
    float           _xWorldAnchorA,
    float           _yWorldAnchorA,
    float           _xWorldAnchorB,
    float           _yWorldAnchorB,
    float           _maxLength,
    bool            _collideConnected)
{
    b2Body* bA = _bodyA->GetPhysicsBody();
    b2Body* bB = _bodyB->GetPhysicsBody();
    bA->SetAwake(true);
    bB->SetAwake(true);

    b2Vec2 worldAnchorA;
    worldAnchorA.x = _xWorldAnchorA * m_pixelToMetreScale;
    worldAnchorA.y = _yWorldAnchorA * m_pixelToMetreScale;

    b2Vec2 worldAnchorB;
    worldAnchorB.x = _xWorldAnchorB * m_pixelToMetreScale;
    worldAnchorB.y = _yWorldAnchorB * m_pixelToMetreScale;

    b2RopeJointDef jointDef;
    jointDef.bodyA            = bA;
    jointDef.bodyB            = bB;
    jointDef.localAnchorA     = bA->GetLocalPoint(worldAnchorA);
    jointDef.localAnchorB     = bB->GetLocalPoint(worldAnchorB);
    jointDef.maxLength        = _maxLength * m_pixelToMetreScale;
    jointDef.collideConnected = _collideConnected;

    return CPhysicsJointFactory::CreateJoint(this, jointDef)->GetJointID();
}

int CPhysicsWorld::CreateRevoluteJoint(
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
    bool            _collideConnected)
{
    b2Body* bA = _bodyA->GetPhysicsBody();
    b2Body* bB = _bodyB->GetPhysicsBody();
    bA->SetAwake(true);
    bB->SetAwake(true);

    b2Vec2 anchor;
    anchor.x = _xWorldAnchor * m_pixelToMetreScale;
    anchor.y = _yWorldAnchor * m_pixelToMetreScale;

    b2RevoluteJointDef jointDef;
    jointDef.Initialize(bA, bB, anchor);
    jointDef.lowerAngle       = _lowerAngleLimit;
    jointDef.upperAngle       = _upperAngleLimit;
    jointDef.enableLimit      = _useLimits;
    jointDef.maxMotorTorque   = _maxMotorTorque;
    jointDef.motorSpeed       = _maxSpeed;
    jointDef.enableMotor      = _useMotor;
    jointDef.collideConnected = _collideConnected;

    return CPhysicsJointFactory::CreateJoint(this, jointDef)->GetJointID();
}

int CPhysicsWorld::CreatePrismaticJoint(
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
    bool            _collideConnected)
{
    b2Body* bA = _bodyA->GetPhysicsBody();
    b2Body* bB = _bodyB->GetPhysicsBody();
    bA->SetAwake(true);
    bB->SetAwake(true);

    b2Vec2 anchor;
    anchor.x = _xWorldAnchor * m_pixelToMetreScale;
    anchor.y = _yWorldAnchor * m_pixelToMetreScale;

    b2Vec2 axis;
    axis.x = _xWorldAxis;
    axis.y = _yWorldAxis;

    b2PrismaticJointDef jointDef;
    jointDef.Initialize(bA, bB, anchor, axis);
    jointDef.lowerTranslation = _lowerTranslationLimit * m_pixelToMetreScale;
    jointDef.upperTranslation = _upperTranslationLimit * m_pixelToMetreScale;
    jointDef.enableLimit      = _useLimits;
    jointDef.maxMotorForce    = _maxMotorForce;
    jointDef.motorSpeed       = _maxSpeed;
    jointDef.enableMotor      = _useMotor;
    jointDef.collideConnected = _collideConnected;

    return CPhysicsJointFactory::CreateJoint(this, jointDef)->GetJointID();
}

int CPhysicsWorld::CreatePulleyJoint(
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
    bool            _collideConnected)
{
    b2Body* bA = _bodyA->GetPhysicsBody();
    b2Body* bB = _bodyB->GetPhysicsBody();
    bA->SetAwake(true);
    bB->SetAwake(true);

    b2Vec2 groundA;
    groundA.x = _xWorldGroundAnchorA * m_pixelToMetreScale;
    groundA.y = _yWorldGroundAnchorA * m_pixelToMetreScale;

    b2Vec2 groundB;
    groundB.x = _xWorldGroundAnchorB * m_pixelToMetreScale;
    groundB.y = _yWorldGroundAnchorB * m_pixelToMetreScale;

    b2Vec2 localA;
    localA.x = _xLocalAnchorA;
    localA.y = _yLocalAnchorA;
    b2Vec2 anchorA = bA->GetWorldPoint(localA);

    b2Vec2 localB;
    localB.x = _xLocalAnchorB;
    localB.y = _yLocalAnchorB;
    b2Vec2 anchorB = bB->GetWorldPoint(localB);

    b2PulleyJointDef jointDef;
    jointDef.Initialize(bA, bB, groundA, groundB, anchorA, anchorB, _ratio);
    jointDef.collideConnected = _collideConnected;

    return CPhysicsJointFactory::CreateJoint(this, jointDef)->GetJointID();
}

int CPhysicsWorld::CreateWheelJoint(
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
    bool            _collideConnected)
{
    b2Body* bA = _bodyA->GetPhysicsBody();
    b2Body* bB = _bodyB->GetPhysicsBody();
    bA->SetAwake(true);
    bB->SetAwake(true);

    b2Vec2 anchor;
    anchor.x = _xWorldAnchor * m_pixelToMetreScale;
    anchor.y = _yWorldAnchor * m_pixelToMetreScale;

    b2Vec2 axis;
    axis.x = _xWorldAxis;
    axis.y = _yWorldAxis;

    b2WheelJointDef jointDef;
    jointDef.Initialize(bA, bB, anchor, axis);
    jointDef.enableMotor      = _enableMotor;
    jointDef.maxMotorTorque   = _maxMotorTorque;
    jointDef.motorSpeed       = _motorSpeed;
    jointDef.frequencyHz      = _freqHz;
    jointDef.dampingRatio     = _dampingRatio;
    jointDef.collideConnected = _collideConnected;

    return CPhysicsJointFactory::CreateJoint(this, jointDef)->GetJointID();
}

int CPhysicsWorld::CreateWeldJoint(
    CPhysicsObject* _bodyA,
    CPhysicsObject* _bodyB,
    float           _xWorldAnchor,
    float           _yWorldAnchor,
    float           _refAngle,
    float           _freqHz,
    float           _dampingRatio,
    bool            _collideConnected)
{
    b2Body* bA = _bodyA->GetPhysicsBody();
    b2Body* bB = _bodyB->GetPhysicsBody();
    bA->SetAwake(true);
    bB->SetAwake(true);

    b2Vec2 anchor;
    anchor.x = _xWorldAnchor * m_pixelToMetreScale;
    anchor.y = _yWorldAnchor * m_pixelToMetreScale;

    b2WeldJointDef jointDef;
    jointDef.Initialize(bA, bB, anchor);
    jointDef.referenceAngle   = (_refAngle * -180.0f) / 3.1415927f;
    jointDef.frequencyHz      = _freqHz;
    jointDef.dampingRatio     = _dampingRatio;
    jointDef.collideConnected = _collideConnected;

    return CPhysicsJointFactory::CreateJoint(this, jointDef)->GetJointID();
}

int CPhysicsWorld::CreateFrictionJoint(
    CPhysicsObject* _bodyA,
    CPhysicsObject* _bodyB,
    float           _xWorldAnchor,
    float           _yWorldAnchor,
    float           _maxForce,
    float           _maxTorque,
    bool            _collideConnected)
{
    b2Body* bA = _bodyA->GetPhysicsBody();
    b2Body* bB = _bodyB->GetPhysicsBody();
    bA->SetAwake(true);
    bB->SetAwake(true);

    b2Vec2 anchor;
    anchor.x = _xWorldAnchor * m_pixelToMetreScale;
    anchor.y = _yWorldAnchor * m_pixelToMetreScale;

    b2FrictionJointDef jointDef;
    jointDef.Initialize(bA, bB, anchor);
    jointDef.maxForce         = _maxForce;
    jointDef.maxTorque        = _maxTorque;
    jointDef.collideConnected = _collideConnected;

    return CPhysicsJointFactory::CreateJoint(this, jointDef)->GetJointID();
}

int CPhysicsWorld::CreateGearJoint(
    CPhysicsObject* _bodyA,
    CPhysicsObject* _bodyB,
    CPhysicsJoint*  _jointA,
    CPhysicsJoint*  _jointB,
    float           _ratio)
{
    b2JointType typeA = _jointA->GetJoint()->GetType();
    b2JointType typeB = _jointB->GetJoint()->GetType();

    // Preserve the original Runner condition checking whether either joint is
    // revolute or prismatic before accepting the gear joint request.
    if ((typeA != e_revoluteJoint && typeA != e_prismaticJoint) &&
        (typeB != e_revoluteJoint && typeB != e_prismaticJoint))
    {
        return -1;
    }

    b2Body* bA = _bodyA->GetPhysicsBody();
    b2Body* bB = _bodyB->GetPhysicsBody();
    bA->SetAwake(true);
    bB->SetAwake(true);

    b2GearJointDef jointDef;
    jointDef.bodyA  = bA;
    jointDef.bodyB  = bB;
    jointDef.joint1 = _jointA->GetJoint();
    jointDef.joint2 = _jointB->GetJoint();
    jointDef.ratio  = _ratio;

    return CPhysicsJointFactory::CreateJoint(this, jointDef)->GetJointID();
}

// ============================================================================
// Shape overlap query
// ============================================================================

bool CPhysicsWorld::TestOverlap(CInstance* _inst, CInstance* _other, float _instx, float _insty, float _instrot)
{
    b2Transform xfA;
    xfA.p.x = _instx;
    xfA.p.y = _insty;
    xfA.q.s = sinf(_instrot);
    xfA.q.c = cosf(_instrot);

    CPhysicsObject* pPhysA = _inst->GetPhysicsObject();
    CPhysicsObject* pPhysB = _other->GetPhysicsObject();
    if (pPhysA == NULL || pPhysB == NULL)
    {
        return false;
    }

    const b2Transform& xfB = pPhysB->GetPhysicsBody()->GetTransform();
    for (b2Fixture* pFixA = pPhysA->GetPhysicsBody()->GetFixtureList(); pFixA != NULL; pFixA = pFixA->GetNext())
    {
        for (b2Fixture* pFixB = pPhysB->GetPhysicsBody()->GetFixtureList(); pFixB != NULL; pFixB = pFixB->GetNext())
        {
            if (b2TestOverlap(pFixA->GetShape(), 0, pFixB->GetShape(), 0, xfA, xfB))
            {
                return true;
            }
        }
    }

    return false;
}

// ============================================================================
// LiquidFun particle & particle-group lifecycle
// ============================================================================

int CPhysicsWorld::CreateParticle(
    uint32 _flags,
    float  _x,
    float  _y,
    float  _xspeed,
    float  _yspeed,
    TColor _col,
    float  _alpha,
    int    _category)
{
    b2ParticleDef def;
    def.flags      = _flags;
    def.position.x = _x * m_pixelToMetreScale;
    def.position.y = _y * m_pixelToMetreScale;
    def.velocity.x = _xspeed * m_pixelToMetreScale;
    def.velocity.y = _yspeed * m_pixelToMetreScale;
    def.color.r    = (uint8)(_col & 0xFFu);
    def.color.g    = (uint8)((_col >> 8) & 0xFFu);
    def.color.b    = (uint8)((_col >> 16) & 0xFFu);
    def.color.a    = (uint8)(int)(_alpha * 255.0f);
    def.userData   = (void*)(intptr_t)_category;
    return m_pWorld->CreateParticle(def);
}

void CPhysicsWorld::DeleteParticle(int _particleIndex)
{
    m_pWorld->DestroyParticle(_particleIndex, false);
}

void CPhysicsWorld::BeginParticleGroup(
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
    int    _category)
{
    m_particleGroupDef.flags                = _typeflags;
    m_particleGroupDef.groupFlags           = _groupflags;
    m_particleGroupDef.angle                = (_ang * -3.1415927f) / 180.0f;
    m_particleGroupDef.angularVelocity      = (_omega * 3.1415927f) / 180.0f;
    m_particleGroupDef.position.x           = _x * m_pixelToMetreScale;
    m_particleGroupDef.position.y           = _y * m_pixelToMetreScale;
    m_particleGroupDef.linearVelocity.x     = _xspeed * m_pixelToMetreScale;
    m_particleGroupDef.linearVelocity.y     = _yspeed * m_pixelToMetreScale;
    m_particleGroupDef.color.r              = (uint8)(_col & 0xFFu);
    m_particleGroupDef.color.g              = (uint8)((_col >> 8) & 0xFFu);
    m_particleGroupDef.color.b              = (uint8)((_col >> 16) & 0xFFu);
    m_particleGroupDef.color.a              = (uint8)(int)(_alpha * 255.0f);
    m_particleGroupDef.strength             = _strength;
    m_particleGroupDef.destroyAutomatically = true;
    m_particleGroupDef.userData             = (void*)(intptr_t)_category;
}

void CPhysicsWorld::ParticleGroupCircle(float _radius)
{
    if (m_particleGroupDef.shape != NULL)
    {
        delete m_particleGroupDef.shape;
    }

    b2CircleShape* pCircle = new b2CircleShape();
    pCircle->m_radius      = fabsf(_radius * m_pixelToMetreScale);
    m_particleGroupDef.shape = pCircle;
}

void CPhysicsWorld::ParticleGroupBox(float _halfWidth, float _halfHeight)
{
    if (_halfWidth == 0.0f)
    {
        _halfWidth = 1.0f;
    }
    if (_halfHeight == 0.0f)
    {
        _halfHeight = 1.0f;
    }

    if (m_particleGroupDef.shape != NULL)
    {
        delete m_particleGroupDef.shape;
    }

    b2PolygonShape* pBox = new b2PolygonShape();
    pBox->SetAsBox(_halfWidth * m_pixelToMetreScale, _halfHeight * m_pixelToMetreScale);
    m_particleGroupDef.shape = pBox;
}

void CPhysicsWorld::ParticleGroupPoly()
{
    if (m_particleGroupDef.shape != NULL)
    {
        delete m_particleGroupDef.shape;
    }

    m_particleGroupDef.shape = new b2PolygonShape();
}

void CPhysicsWorld::ParticleGroupAddPoint(float _x, float _y)
{
    if (m_particleGroupDef.shape != NULL && m_particleGroupDef.shape->GetType() == b2Shape::e_polygon)
    {
        b2PolygonShape* pPoly = (b2PolygonShape*)m_particleGroupDef.shape;
        if (pPoly->m_count < 8)
        {
            int idx               = pPoly->m_count++;
            pPoly->m_vertices[idx].x = _x * m_pixelToMetreScale;
            pPoly->m_vertices[idx].y = _y * m_pixelToMetreScale;
        }
    }
}

int CPhysicsWorld::GetFreeParticleGroupSlot()
{
    for (int i = 0; i < m_particleGroupCount; ++i)
    {
        if (m_ppParticleGroups[i] == NULL)
        {
            return i;
        }
    }

    int oldCount         = m_particleGroupCount;
    int newCount         = (3 * oldCount + 3) / 2;
    m_particleGroupCount = newCount;
    m_ppParticleGroups   = (b2ParticleGroup**)MemoryManager::ReAlloc(
        m_ppParticleGroups,
        sizeof(b2ParticleGroup*) * (size_t)newCount);

    for (int i = oldCount; i < m_particleGroupCount; ++i)
    {
        m_ppParticleGroups[i] = NULL;
    }

    return oldCount;
}

int CPhysicsWorld::EndParticleGroup()
{
    if (m_particleGroupDef.shape != NULL && m_particleGroupDef.shape->GetType() == b2Shape::e_polygon)
    {
        b2PolygonShape* pPoly = (b2PolygonShape*)m_particleGroupDef.shape;
        b2Vec2          verts[8];
        for (int i = 0; i < pPoly->m_count; ++i)
        {
            verts[i] = pPoly->m_vertices[i];
        }
        pPoly->Set(verts, pPoly->m_count);
    }

    b2ParticleGroup* pGroup = m_pWorld->CreateParticleGroup(m_particleGroupDef);
    int              slot   = GetFreeParticleGroupSlot();
    m_ppParticleGroups[slot] = pGroup;
    return slot;
}

b2ParticleGroup* CPhysicsWorld::GetParticleGroup(int _groupIndex)
{
    if (_groupIndex >= 0 && _groupIndex < m_particleGroupCount)
    {
        return m_ppParticleGroups[_groupIndex];
    }
    return NULL;
}

void CPhysicsWorld::JoinParticleGroups(int _groupTo, int _groupFrom)
{
    b2ParticleGroup* pTo   = GetParticleGroup(_groupTo);
    b2ParticleGroup* pFrom = GetParticleGroup(_groupFrom);
    if (pTo != NULL && pFrom != NULL)
    {
        m_pWorld->JoinParticleGroups(pTo, pFrom);
        m_ppParticleGroups[_groupFrom] = NULL;
    }
}

void CPhysicsWorld::DeleteParticleGroup(int _groupIndex)
{
    if (_groupIndex >= 0 && _groupIndex < m_particleGroupCount)
    {
        b2ParticleGroup* pGroup = m_ppParticleGroups[_groupIndex];
        if (pGroup != NULL)
        {
            m_pWorld->DestroyParticlesInGroup(pGroup, false);
            m_ppParticleGroups[_groupIndex] = NULL;
        }
    }
}

void CPhysicsWorld::DeleteParticleCircleRegion(float _x, float _y, float _radius)
{
    b2CircleShape shape;
    shape.m_radius = _radius * m_pixelToMetreScale;

    b2Transform xf;
    xf.p.x = _x * m_pixelToMetreScale;
    xf.p.y = _y * m_pixelToMetreScale;
    xf.q.s = 0.0f;
    xf.q.c = 1.0f;

    m_pWorld->DestroyParticlesInShape(shape, xf, false);
}

void CPhysicsWorld::DeleteParticleBoxRegion(float _x, float _y, float _halfWidth, float _halfHeight)
{
    b2PolygonShape shape;
    shape.SetAsBox(_halfWidth * m_pixelToMetreScale, _halfHeight * m_pixelToMetreScale);

    b2Transform xf;
    xf.p.x = _x * m_pixelToMetreScale;
    xf.p.y = _y * m_pixelToMetreScale;
    xf.q.s = 0.0f;
    xf.q.c = 1.0f;

    m_pWorld->DestroyParticlesInShape(shape, xf, false);
}

void CPhysicsWorld::DeleteParticlePolyRegion(float* _points, int _count)
{
    int    n = (_count > 8) ? 8 : _count;
    b2Vec2 vertices[8];
    for (int i = 0; i < n; ++i)
    {
        vertices[i].x = _points[2 * i] * m_pixelToMetreScale;
        vertices[i].y = _points[2 * i + 1] * m_pixelToMetreScale;
    }

    b2PolygonShape shape;
    shape.Set(vertices, n);

    b2Transform xf;
    xf.p.x = 0.0f;
    xf.p.y = 0.0f;
    xf.q.s = 0.0f;
    xf.q.c = 1.0f;

    m_pWorld->DestroyParticlesInShape(shape, xf, false);
}

// ============================================================================
// Particle flags, buffer extraction, and group property queries
// ============================================================================

void CPhysicsWorld::SetParticleFlags(int _ind, uint32 _flags)
{
    if (_ind >= 0 && _ind < m_pWorld->GetParticleCount())
    {
        m_pWorld->GetParticleFlagsBuffer()[_ind] = _flags;
    }
}

void CPhysicsWorld::SetParticleCategoryFlags(int _category, uint32 _flags)
{
    int32   count     = m_pWorld->GetParticleCount();
    uint32* pFlags    = m_pWorld->GetParticleFlagsBuffer();
    void**  pUserData = m_pWorld->GetParticleUserDataBuffer();

    if (_category != 0)
    {
        void* pTarget = (void*)(intptr_t)_category;
        for (int32 i = 0; i < count; ++i)
        {
            if (pUserData[i] == pTarget)
            {
                pFlags[i] = _flags;
            }
        }
    }
    else
    {
        for (int32 i = 0; i < count; ++i)
        {
            pFlags[i] = _flags;
        }
    }
}

void CPhysicsWorld::SetParticleGroupFlags(int _groupIndex, uint32 _flags)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        pGroup->SetGroupFlags((int32)_flags);
    }
}

int32 CPhysicsWorld::GetParticleGroupFlags(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetGroupFlags();
    }
    return 0;
}

void CPhysicsWorld::GetParticleData(IBuffer* _buffer, uint32 _dataFlags, int _startIndex, int _endIndex)
{
    int32 total = m_pWorld->GetParticleCount();
    if (_startIndex < 0 || _startIndex >= total || _endIndex < _startIndex || _endIndex > total)
    {
        return;
    }

    uint32*          pFlags    = m_pWorld->GetParticleFlagsBuffer();
    b2Vec2*          pPos      = m_pWorld->GetParticlePositionBuffer();
    b2Vec2*          pVel      = m_pWorld->GetParticleVelocityBuffer();
    b2ParticleColor* pCol      = m_pWorld->GetParticleColorBuffer();
    void**           pUserData = m_pWorld->GetParticleUserDataBuffer();

    int   savedIndex   = _buffer->Tell();
    float metreToPixel = 1.0f / m_pixelToMetreScale;

    for (int i = _startIndex; i < _endIndex; ++i)
    {
        if ((_dataFlags & 0x01u) != 0u)
        {
            _buffer->Write(pFlags[i]);
        }
        if ((_dataFlags & 0x02u) != 0u)
        {
            _buffer->Write(pPos[i].x * metreToPixel);
            _buffer->Write(pPos[i].y * metreToPixel);
        }
        if ((_dataFlags & 0x04u) != 0u)
        {
            _buffer->Write(pVel[i].x * metreToPixel);
            _buffer->Write(pVel[i].y * metreToPixel);
        }
        if ((_dataFlags & 0x08u) != 0u)
        {
            uint32 packed = ((uint32)pCol[i].a << 24)
                          | ((uint32)pCol[i].r << 16)
                          | ((uint32)pCol[i].g << 8)
                          | (uint32)pCol[i].b;
            _buffer->Write(packed);
        }
        if ((_dataFlags & 0x10u) != 0u)
        {
            _buffer->Write((int32)(intptr_t)pUserData[i]);
        }
    }

    _buffer->Seek(eBuffer_Start, savedIndex);
}

void CPhysicsWorld::GetParticleData(IBuffer* _buffer, uint32 _dataFlags)
{
    GetParticleData(_buffer, _dataFlags, 0, m_pWorld->GetParticleCount());
}

void CPhysicsWorld::GetParticleDataParticle(int _index, IBuffer* _buffer, uint32 _dataFlags)
{
    GetParticleData(_buffer, _dataFlags, _index, _index + 1);
}

int32 CPhysicsWorld::GetParticleGroupCount(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetParticleCount();
    }
    return 0;
}

void CPhysicsWorld::GetParticleDataGroup(int _groupIndex, IBuffer* _buffer, uint32 _dataFlags)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        int32 startIdx = pGroup->GetBufferIndex();
        int32 endIdx   = startIdx + pGroup->GetParticleCount();
        GetParticleData(_buffer, _dataFlags, startIdx, endIdx);
    }
}

float CPhysicsWorld::GetParticleGroupMass(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetMass();
    }
    return 0.0f;
}

float CPhysicsWorld::GetParticleGroupInertia(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetInertia();
    }
    return 0.0f;
}

float CPhysicsWorld::GetParticleGroupCentreX(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetCenter().x / m_pixelToMetreScale;
    }
    return 0.0f;
}

float CPhysicsWorld::GetParticleGroupCentreY(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetCenter().y / m_pixelToMetreScale;
    }
    return 0.0f;
}

float CPhysicsWorld::GetParticleGroupVelocityX(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetLinearVelocity().x / m_pixelToMetreScale;
    }
    return 0.0f;
}

float CPhysicsWorld::GetParticleGroupVelocityY(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetLinearVelocity().y / m_pixelToMetreScale;
    }
    return 0.0f;
}

float CPhysicsWorld::GetParticleGroupOmega(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return (pGroup->GetAngularVelocity() * 180.0f) / 3.1415927f;
    }
    return 0.0f;
}

float CPhysicsWorld::GetParticleGroupX(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetPosition().x / m_pixelToMetreScale;
    }
    return 0.0f;
}

float CPhysicsWorld::GetParticleGroupY(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return pGroup->GetPosition().y / m_pixelToMetreScale;
    }
    return 0.0f;
}

float CPhysicsWorld::GetParticleGroupAngle(int _groupIndex)
{
    b2ParticleGroup* pGroup = GetParticleGroup(_groupIndex);
    if (pGroup != NULL)
    {
        return (pGroup->GetAngle() * 180.0f) / 3.1415927f;
    }
    return 0.0f;
}

// ============================================================================
// Batched sprite rendering of LiquidFun particles
// ============================================================================

void CPhysicsWorld::DrawParticles(uint32 _typeMask, int _category, CSprite* _spr, int _subimg)
{
    if (_spr->i_ppTPE == NULL)
    {
        return;
    }

    int imgIdx = _subimg % _spr->i_numb;
    if (imgIdx < 0)
    {
        imgIdx += _spr->i_numb;
    }

    YYTPageEntry* pTPE = _spr->i_ppTPE[imgIdx];
    if (!GR_Texture_Exists(pTPE->tp))
    {
        return;
    }

    RTexture*        pTex      = tex_textures.arr[pTPE->tp];
    b2Vec2*          pPos      = m_pWorld->GetParticlePositionBuffer();
    b2ParticleColor* pCol      = m_pWorld->GetParticleColorBuffer();
    uint32*          pFlags    = m_pWorld->GetParticleFlagsBuffer();
    void**           pUserData = m_pWorld->GetParticleUserDataBuffer();

    int32 totalCount = m_pWorld->GetParticleCount();
    if (totalCount <= 0)
    {
        return;
    }

    float metreToPixel = 1.0f / m_pixelToMetreScale;
    void* pCategory    = (void*)(intptr_t)_category;
    int   matchedCount = 0;

    for (int32 i = 0; i < totalCount; ++i)
    {
        if ((pFlags[i] == 0u || (pFlags[i] & _typeMask) != 0u) &&
            (_category == 0 || pUserData[i] == pCategory))
        {
            ++matchedCount;
        }
    }

    if (matchedCount <= 0)
    {
        return;
    }

    if (pTPE->CropWidth == 0)
    {
        pTPE->CropWidth = 1;
    }
    if (pTPE->CropHeight == 0)
    {
        pTPE->CropHeight = 1;
    }

    float offLeft   = (float)(pTPE->XOffset - _spr->i_xorig);
    float offTop    = (float)(pTPE->YOffset - _spr->i_yorig);
    float offRight  = offLeft + (float)pTPE->CropWidth;
    float offBottom = offTop  + (float)pTPE->CropHeight;

    float u1 = (float)pTPE->x * pTex->wt;
    float v1 = (float)pTPE->y * pTex->ht;
    float u2 = (float)(pTPE->x + pTPE->w) * pTex->wt;
    float v2 = (float)(pTPE->y + pTPE->h) * pTex->ht;

    int   vertsRemaining = matchedCount * 6;
    int32 pIdx           = 0;

    while (vertsRemaining > 0)
    {
        int maxVerts   = Graphics::GetMaxDynamicVertexCount();
        int batchVerts = (vertsRemaining <= maxVerts) ? vertsRemaining : maxVerts;
        SVertex* pVert = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pTex->tex, (int)sizeof(SVertex), batchVerts);

        int vertsWritten = 0;
        for (; pIdx < totalCount; ++pIdx)
        {
            if ((pFlags[pIdx] == 0u || (pFlags[pIdx] & _typeMask) != 0u) &&
                (_category == 0 || pUserData[pIdx] == pCategory))
            {
                int    alphaByte = (int)(((float)pCol[pIdx].a / 255.0f) * 255.0f);
                uint32 alphaBits;
                if (alphaByte > 255)
                {
                    alphaBits = 0xFF000000u;
                }
                else if (alphaByte < 0)
                {
                    alphaBits = 0u;
                }
                else
                {
                    alphaBits = (uint32)alphaByte << 24;
                }

                uint32 color = alphaBits
                             | (uint32)pCol[pIdx].r
                             | ((uint32)pCol[pIdx].g << 8)
                             | ((uint32)pCol[pIdx].b << 16);

                float px = pPos[pIdx].x * metreToPixel;
                float py = pPos[pIdx].y * metreToPixel;

                float x1 = px + offLeft;
                float y1 = py + offTop;
                float x2 = px + offRight;
                float y2 = py + offBottom;

                pVert[0].u = u1; pVert[0].v = v1; pVert[0].color = color; pVert[0].x = x1; pVert[0].y = y1;
                pVert[1].u = u2; pVert[1].v = v1; pVert[1].color = color; pVert[1].x = x2; pVert[1].y = y1;
                pVert[2].u = u2; pVert[2].v = v2; pVert[2].color = color; pVert[2].x = x2; pVert[2].y = y2;
                pVert[3].u = u2; pVert[3].v = v2; pVert[3].color = color; pVert[3].x = x2; pVert[3].y = y2;
                pVert[4].u = u1; pVert[4].v = v2; pVert[4].color = color; pVert[4].x = x1; pVert[4].y = y2;
                pVert[5].u = u1; pVert[5].v = v1; pVert[5].color = color; pVert[5].x = x1; pVert[5].y = y1;

                pVert        += 6;
                vertsWritten += 6;
                if (vertsWritten + 6 > batchVerts)
                {
                    ++pIdx;
                    break;
                }
            }
        }

        vertsRemaining -= vertsWritten;
        if (vertsWritten == 0)
        {
            break;
        }
    }
}

void CPhysicsWorld::DrawParticlesExt(
    uint32   _typeMask,
    int      _category,
    CSprite* _spr,
    int      _subimg,
    float    _xsc,
    float    _ysc,
    float    _ang,
    TColor   _col,
    float    _alpha)
{
    if (_spr->i_ppTPE == NULL)
    {
        return;
    }

    int imgIdx = _subimg % _spr->i_numb;
    if (imgIdx < 0)
    {
        imgIdx += _spr->i_numb;
    }

    YYTPageEntry* pTPE = _spr->i_ppTPE[imgIdx];
    if (!GR_Texture_Exists(pTPE->tp))
    {
        return;
    }

    RTexture* pTex      = tex_textures.arr[pTPE->tp];
    b2Vec2*   pPos      = m_pWorld->GetParticlePositionBuffer();
    uint32*   pFlags    = m_pWorld->GetParticleFlagsBuffer();
    void**    pUserData = m_pWorld->GetParticleUserDataBuffer();

    int32 totalCount = m_pWorld->GetParticleCount();
    if (totalCount <= 0)
    {
        return;
    }

    float metreToPixel = 1.0f / m_pixelToMetreScale;
    void* pCategory    = (void*)(intptr_t)_category;
    int   matchedCount = 0;

    for (int32 i = 0; i < totalCount; ++i)
    {
        if ((pFlags[i] == 0u || (pFlags[i] & _typeMask) != 0u) &&
            (_category == 0 || pUserData[i] == pCategory))
        {
            ++matchedCount;
        }
    }

    if (matchedCount == 0)
    {
        return;
    }

    int    alphaByte = (int)(_alpha * 255.0f);
    uint32 alphaBits;
    if (alphaByte > 255)
    {
        alphaBits = 0xFF000000u;
    }
    else if (alphaByte < 0)
    {
        alphaBits = 0u;
    }
    else
    {
        alphaBits = (uint32)alphaByte << 24;
    }

    if (pTPE->CropWidth == 0)
    {
        pTPE->CropWidth = 1;
    }
    if (pTPE->CropHeight == 0)
    {
        pTPE->CropHeight = 1;
    }

    uint32   color = (_col & 0x00FFFFFFu) | alphaBits;
    SVertex* pVert = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pTex->tex, (int)sizeof(SVertex), matchedCount * 6);

    float origX  = (float)(_spr->i_xorig - pTPE->XOffset) * _xsc;
    float origY  = (float)(_spr->i_yorig - pTPE->YOffset) * _ysc;
    float left   = -origX;
    float top    = -origY;
    float right  = ((float)pTPE->CropWidth  * _xsc) - origX;
    float bottom = ((float)pTPE->CropHeight * _ysc) - origY;

    float u1 = (float)pTPE->x * pTex->wt;
    float v1 = (float)pTPE->y * pTex->ht;
    float u2 = (float)(pTPE->x + pTPE->w) * pTex->wt;
    float v2 = (float)(pTPE->y + pTPE->h) * pTex->ht;

    if (fabsf(_ang) >= 0.001f)
    {
        float s = sinf(_ang);
        float c = cosf(_ang);

        float lc = left   * c;
        float rc = right  * c;
        float tc = top    * c;
        float bc = bottom * c;

        float ls = left   * s;
        float rs = right  * s;
        float ts = top    * s;
        float bs = bottom * s;

        for (int32 i = 0; i < totalCount; ++i)
        {
            if ((pFlags[i] == 0u || (pFlags[i] & _typeMask) != 0u) &&
                (_category == 0 || pUserData[i] == pCategory))
            {
                float px = pPos[i].x * metreToPixel;
                float py = pPos[i].y * metreToPixel;

                float xTL = (px + lc) + ts;
                float yTL = (py - ls) + tc;
                float xTR = (px + rc) + ts;
                float yTR = (py - rs) + tc;
                float xBR = (px + rc) + bs;
                float yBR = (py - rs) + bc;
                float xBL = (px + lc) + bs;
                float yBL = (py - ls) + bc;

                pVert[0].u = u1; pVert[0].v = v1; pVert[0].color = color; pVert[0].x = xTL; pVert[0].y = yTL;
                pVert[1].u = u2; pVert[1].v = v1; pVert[1].color = color; pVert[1].x = xTR; pVert[1].y = yTR;
                pVert[2].u = u2; pVert[2].v = v2; pVert[2].color = color; pVert[2].x = xBR; pVert[2].y = yBR;
                pVert[3].u = u2; pVert[3].v = v2; pVert[3].color = color; pVert[3].x = xBR; pVert[3].y = yBR;
                pVert[4].u = u1; pVert[4].v = v2; pVert[4].color = color; pVert[4].x = xBL; pVert[4].y = yBL;
                pVert[5].u = u1; pVert[5].v = v1; pVert[5].color = color; pVert[5].x = xTL; pVert[5].y = yTL;

                pVert += 6;
            }
        }
    }
    else
    {
        for (int32 i = 0; i < totalCount; ++i)
        {
            if ((pFlags[i] == 0u || (pFlags[i] & _typeMask) != 0u) &&
                (_category == 0 || pUserData[i] == pCategory))
            {
                float px = pPos[i].x * metreToPixel;
                float py = pPos[i].y * metreToPixel;

                float x1 = px + left;
                float y1 = py + top;
                float x2 = px + right;
                float y2 = py + bottom;

                pVert[0].u = u1; pVert[0].v = v1; pVert[0].color = color; pVert[0].x = x1; pVert[0].y = y1;
                pVert[1].u = u2; pVert[1].v = v1; pVert[1].color = color; pVert[1].x = x2; pVert[1].y = y1;
                pVert[2].u = u2; pVert[2].v = v2; pVert[2].color = color; pVert[2].x = x2; pVert[2].y = y2;
                pVert[3].u = u2; pVert[3].v = v2; pVert[3].color = color; pVert[3].x = x2; pVert[3].y = y2;
                pVert[4].u = u1; pVert[4].v = v2; pVert[4].color = color; pVert[4].x = x1; pVert[4].y = y2;
                pVert[5].u = u1; pVert[5].v = v1; pVert[5].color = color; pVert[5].x = x1; pVert[5].y = y1;

                pVert += 6;
            }
        }
    }
}
