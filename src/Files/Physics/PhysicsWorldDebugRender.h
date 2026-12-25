#ifndef __PHYSICSWORLDDEBUGRENDER_H__
#define __PHYSICSWORLDDEBUGRENDER_H__

// ============================================================================
// Files/Physics/PhysicsWorldDebugRender.h
// Box2D/LiquidFun b2Draw implementation translating metre-space physics shapes,
// joints, transforms, and particles into GameMaker 2D draw primitives.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Physics/PhysicsContactStack.h"

typedef unsigned int TColor;

class CPhysicsWorld;

// ============================================================================
// CPhysicsDebugRender (Files/Physics/PhysicsWorldDebugRender.h:17, sizeof == 12)
// ============================================================================

class CPhysicsDebugRender : public b2Draw
{
private:
    /* +0x0008 */ CPhysicsWorld* m_pWorld;

    TColor TranslateColour(const b2Color& color);

public:
    CPhysicsDebugRender(CPhysicsWorld* _pWorld)
        : m_pWorld(_pWorld)
    {
    }

    virtual void DrawPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color);
    virtual void DrawSolidPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color);
    virtual void DrawCircle(const b2Vec2& center, float32 radius, const b2Color& color);
    virtual void DrawSolidCircle(const b2Vec2& center, float32 radius, const b2Vec2& axis, const b2Color& color);
    virtual void DrawParticles(const b2Vec2* centers, float32 radius, const b2ParticleColor* colors, int32 count);
    virtual void DrawSegment(const b2Vec2& p1, const b2Vec2& p2, const b2Color& color);
    virtual void DrawTransform(const b2Transform& xf);
};

YY_LAYOUT_ASSERT(sizeof(CPhysicsDebugRender) == 12, "CPhysicsDebugRender size mismatch");

#endif // __PHYSICSWORLDDEBUGRENDER_H__
