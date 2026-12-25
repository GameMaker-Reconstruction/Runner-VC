// ============================================================================
// Files/Physics/PhysicsFixture_Class.cpp
// Physics fixture factory, Box2D shape construction (circle, box, edge,
// polygon, chain), convex clockwise winding validation, and finalization.
// ============================================================================

#include <stdio.h>

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Platform/MemoryManager.h"
#include "Files/Code/Code_Error.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Object/Object_Class.h"
#include "Files/Physics/PhysicsFixture_Class.h"

// ============================================================================
// Static factory state (PhysicsFixture_Class.cpp:100)
// ============================================================================

unsigned int          CPhysicsFixtureFactory::ms_LastFixtureID = 0;
Hash<CPhysicsFixture> CPhysicsFixtureFactory::ms_Fixtures(1024);

// ============================================================================
// CPhysicsFixtureFactory::CreateFixture (0x006c6ee0)
// ============================================================================

CPhysicsFixture* CPhysicsFixtureFactory::CreateFixture()
{
    unsigned int     fixtureID = GenerateNewFixtureID();
    CPhysicsFixture* pFixture  = new CPhysicsFixture((int)fixtureID);
    ms_Fixtures.Add(fixtureID, pFixture);
    return pFixture;
}

// ============================================================================
// CPhysicsFixtureFactory::DestroyFixture (0x006c7010)
// ============================================================================

bool CPhysicsFixtureFactory::DestroyFixture(unsigned int _fixtureID)
{
    CPhysicsFixture* pFixture = ms_Fixtures.Find(_fixtureID);
    if (pFixture == NULL)
    {
        return false;
    }

    ms_Fixtures.Remove(pFixture->GetFixtureID());
    delete pFixture;
    return true;
}

// ============================================================================
// CPhysicsFixtureFactory::FindFixture (0x006c7110)
// ============================================================================

CPhysicsFixture* CPhysicsFixtureFactory::FindFixture(unsigned int _fixtureID)
{
    return ms_Fixtures.Find(_fixtureID);
}

// ============================================================================
// CPhysicsFixture::CPhysicsFixture (0x006c7140)
// ============================================================================

CPhysicsFixture::CPhysicsFixture(int _fixtureID)
{
    m_linearDamping     = 0.0f;
    m_angularDamping    = 0.0f;
    m_fixtureID         = (unsigned int)_fixtureID;
    m_kinematic         = false;
    m_awake             = true;
    m_pFixtureDef       = new b2FixtureDef();
    m_pFixtureDef->shape = NULL;
    m_loopChain         = false;
    m_vertexCount       = 0;
    m_vertexStorageSize = 0;
    m_pVertices         = NULL;
}

// ============================================================================
// CPhysicsFixture::~CPhysicsFixture (0x006c71d0)
// ============================================================================

CPhysicsFixture::~CPhysicsFixture()
{
    DeleteShape();
    if (m_pFixtureDef != NULL)
    {
        delete m_pFixtureDef;
        m_pFixtureDef = NULL;
    }
}

// ============================================================================
// CPhysicsFixture::DeleteShape (0x006c7230)
// ============================================================================

void CPhysicsFixture::DeleteShape()
{
    if (m_pFixtureDef->shape != NULL)
    {
        delete m_pFixtureDef->shape;
        m_pFixtureDef->shape = NULL;
    }

    if (m_pVertices != NULL)
    {
        MemoryManager::Free(m_pVertices);
        m_pVertices = NULL;
    }
}

// ============================================================================
// CPhysicsFixture::AllocVertices (0x006c7270)
// ============================================================================

void CPhysicsFixture::AllocVertices(int _vertexCount)
{
    m_vertexStorageSize = _vertexCount;
    m_pVertices         = (b2Vec2*)MemoryManager::ReAlloc(
        m_pVertices, sizeof(b2Vec2) * (size_t)_vertexCount, __FILE__, __LINE__, false);
}

// ============================================================================
// CPhysicsFixture::SetCircleShape (0x006c72c0)
// ============================================================================

void CPhysicsFixture::SetCircleShape(float _radius)
{
    DeleteShape();
    b2CircleShape* pCircle = new b2CircleShape();
    pCircle->m_radius      = _radius;
    m_pFixtureDef->shape   = pCircle;
}

// ============================================================================
// CPhysicsFixture::SetBoxShape (0x006c7340)
// ============================================================================

void CPhysicsFixture::SetBoxShape(float _halfWidth, float _halfHeight)
{
    DeleteShape();
    b2PolygonShape* pBox = new b2PolygonShape();
    pBox->SetAsBox(_halfWidth, _halfHeight);
    m_pFixtureDef->shape = pBox;
}

// ============================================================================
// CPhysicsFixture::SetEdgeShape (0x006c73e0)
// ============================================================================

void CPhysicsFixture::SetEdgeShape(float x1, float y1, float x2, float y2)
{
    DeleteShape();
    b2EdgeShape* pEdge  = new b2EdgeShape();
    m_vertexCount       = 2;
    AllocVertices(2);
    m_pVertices[0].x    = x1;
    m_pVertices[0].y    = y1;
    m_pVertices[1].x    = x2;
    m_pVertices[1].y    = y2;
    pEdge->Set(m_pVertices[0], m_pVertices[1]);
    m_pFixtureDef->shape = pEdge;
}

// ============================================================================
// CPhysicsFixture::SetPolygonShape (0x006c74f0)
// ============================================================================

void CPhysicsFixture::SetPolygonShape()
{
    DeleteShape();
    m_pFixtureDef->shape = new b2PolygonShape();
    AllocVertices(8);
}

// ============================================================================
// CPhysicsFixture::SetChainShape (0x006c75b0)
// ============================================================================

void CPhysicsFixture::SetChainShape(bool _loop)
{
    DeleteShape();
    m_loopChain          = _loop;
    m_pFixtureDef->shape = new b2ChainShape();
    m_vertexCount        = 0;
    AllocVertices(8);
}

// ============================================================================
// CPhysicsFixture::AddShapePoint (0x006c7670)
// ============================================================================

bool CPhysicsFixture::AddShapePoint(float _x, float _y)
{
    b2Shape::Type type = m_pFixtureDef->shape->GetType();
    if (type == b2Shape::e_chain)
    {
        if (m_vertexCount >= m_vertexStorageSize)
        {
            AllocVertices((m_vertexCount * 3) / 2);
        }
        m_pVertices[m_vertexCount].x = _x;
        m_pVertices[m_vertexCount].y = _y;
        ++m_vertexCount;
        return true;
    }
    else if (type == b2Shape::e_polygon)
    {
        if (m_vertexCount >= 8)
        {
            return false;
        }
        m_pVertices[m_vertexCount].x = _x;
        m_pVertices[m_vertexCount].y = _y;
        ++m_vertexCount;
        return CheckPolygonIntegrity();
    }

    return false;
}

// ============================================================================
// CPhysicsFixture::CheckPolygonIntegrity (0x006c77f0)
// ============================================================================

bool CPhysicsFixture::CheckPolygonIntegrity()
{
    if (m_vertexCount < 3)
    {
        return true;
    }

    for (int i = 0; i < m_vertexCount; ++i)
    {
        int   next = (i + 1) % m_vertexCount;
        float ex   = m_pVertices[next].x - m_pVertices[i].x;
        float ey   = m_pVertices[next].y - m_pVertices[i].y;

        for (int j = 0; j < m_vertexCount; ++j)
        {
            if (j != i && j != next)
            {
                float px    = m_pVertices[j].x - m_pVertices[i].x;
                float py    = m_pVertices[j].y - m_pVertices[i].y;
                float cross = ex * py - ey * px;
                if (cross <= -0.00001f)
                {
                    YYError("ERROR: The polygon shape for fixture %d is concave or ordered anti-clockwise", m_fixtureID);
                    return false;
                }
            }
        }
    }

    return true;
}

// ============================================================================
// CPhysicsFixture::Finalise (0x006c78a0)
// ============================================================================

void CPhysicsFixture::Finalise(CInstance* _pInst)
{
    if (m_pVertices == NULL)
    {
        return;
    }

    b2Shape*      pShape = (b2Shape*)m_pFixtureDef->shape;
    b2Shape::Type type   = pShape->GetType();
    if (type == b2Shape::e_chain)
    {
        b2ChainShape* pChain = (b2ChainShape*)pShape;
        if (m_loopChain)
        {
            pChain->CreateLoop(m_pVertices, m_vertexCount);
        }
        else
        {
            pChain->CreateChain(m_pVertices, m_vertexCount);
        }
    }
    else if (type == b2Shape::e_polygon)
    {
        if (m_vertexCount > 2)
        {
            ((b2PolygonShape*)pShape)->Set(m_pVertices, m_vertexCount);
        }
        else
        {
            char errstr[1024];
            snprintf(errstr, sizeof(errstr), "Too few vertices in polygon shape fixture for %s", _pInst->m_pObject->GetName());
            Error_Show_Action(errstr, true);
        }
    }
}
