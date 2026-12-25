// ============================================================================
// Files/Physics/PhysicsWorldDebugRender.cpp
// Box2D/LiquidFun b2Draw implementation rendering polygons, circles, segments,
// local transforms, and LiquidFun particles using GameMaker 2D draw APIs.
// ============================================================================

#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Physics/PhysicsWorldDebugRender.h"
#include "Files/Physics/PhysicsWorld_Class.h"

// ============================================================================
// CPhysicsDebugRender::TranslateColour (0x006c8b00)
// ============================================================================

TColor CPhysicsDebugRender::TranslateColour(const b2Color& color)
{
    return GR_Draw_Create_Color(
        (unsigned char)(int)(color.r * 256.0f),
        (unsigned char)(int)(color.g * 256.0f),
        (unsigned char)(int)(color.b * 256.0f));
}

// ============================================================================
// CPhysicsDebugRender::DrawPolygon (0x006c8b50)
// ============================================================================

void CPhysicsDebugRender::DrawPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color)
{
    YYGML_draw_set_colour(TranslateColour(color));

    if (vertexCount > 0)
    {
        float scale = 1.0f / m_pWorld->GetPixelToMetreScale();
        for (int32 i = 0; i < vertexCount; ++i)
        {
            int32 next = (i + 1 == vertexCount) ? 0 : (i + 1);
            GR_Draw_Line(
                vertices[i].x * scale,
                vertices[i].y * scale,
                vertices[next].x * scale,
                vertices[next].y * scale);
        }
    }
}

// ============================================================================
// CPhysicsDebugRender::DrawSolidPolygon (0x006c8c50)
// ============================================================================

void CPhysicsDebugRender::DrawSolidPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color)
{
    YYGML_draw_set_colour(TranslateColour(color));

    if (vertexCount >= 3)
    {
        float scale = 1.0f / m_pWorld->GetPixelToMetreScale();
        for (int32 i = 2; i < vertexCount; ++i)
        {
            GR_Draw_Triangle(
                vertices[0].x * scale,
                vertices[0].y * scale,
                vertices[i - 1].x * scale,
                vertices[i - 1].y * scale,
                vertices[i].x * scale,
                vertices[i].y * scale,
                false);
        }
    }
}

// ============================================================================
// CPhysicsDebugRender::DrawCircle (0x006c8d60)
// ============================================================================

void CPhysicsDebugRender::DrawCircle(const b2Vec2& center, float32 radius, const b2Color& color)
{
    YYGML_draw_set_colour(TranslateColour(color));
    float scale = 1.0f / m_pWorld->GetPixelToMetreScale();
    GR_Draw_Ellipse(
        (center.x - radius) * scale,
        (center.y - radius) * scale,
        (center.x + radius) * scale,
        (center.y + radius) * scale,
        true);
}

// ============================================================================
// CPhysicsDebugRender::DrawSolidCircle (0x006c8e30)
// ============================================================================

void CPhysicsDebugRender::DrawSolidCircle(const b2Vec2& center, float32 radius, const b2Vec2& axis, const b2Color& color)
{
    (void)axis;
    YYGML_draw_set_colour(TranslateColour(color));
    float scale = 1.0f / m_pWorld->GetPixelToMetreScale();
    GR_Draw_Ellipse(
        (center.x - radius) * scale,
        (center.y - radius) * scale,
        (center.x + radius) * scale,
        (center.y + radius) * scale,
        false);
}

// ============================================================================
// CPhysicsDebugRender::DrawSegment (0x006c8f00)
// ============================================================================

void CPhysicsDebugRender::DrawSegment(const b2Vec2& p1, const b2Vec2& p2, const b2Color& color)
{
    YYGML_draw_set_colour(TranslateColour(color));
    float scale = 1.0f / m_pWorld->GetPixelToMetreScale();
    GR_Draw_Line(p1.x * scale, p1.y * scale, p2.x * scale, p2.y * scale);
}

// ============================================================================
// CPhysicsDebugRender::DrawTransform (0x006c8fc0)
// ============================================================================

void CPhysicsDebugRender::DrawTransform(const b2Transform& xf)
{
    const float kAxisScale = 0.4f;
    float scale = 1.0f / m_pWorld->GetPixelToMetreScale();

    float x1 = xf.p.x * scale;
    float y1 = xf.p.y * scale;

    float xAxisX = xf.p.x + xf.q.c * kAxisScale;
    float xAxisY = xf.p.y + xf.q.s * kAxisScale;
    YYGML_draw_set_colour(0x000000FFu);
    GR_Draw_Line(x1, y1, xAxisX * scale, xAxisY * scale);

    float yAxisX = xf.p.x - xf.q.s * kAxisScale;
    float yAxisY = xf.p.y + xf.q.c * kAxisScale;
    YYGML_draw_set_colour(0x00FF0000u);
    GR_Draw_Line(x1, y1, yAxisX * scale, yAxisY * scale);
}

// ============================================================================
// CPhysicsDebugRender::DrawParticles (0x006c9110)
// ============================================================================

void CPhysicsDebugRender::DrawParticles(const b2Vec2* centers, float32 radius, const b2ParticleColor* colors, int32 count)
{
    for (int32 i = 0; i < count; ++i)
    {
        float  scale = 1.0f / m_pWorld->GetPixelToMetreScale();
        TColor col   = ((uint32)colors[i].a << 24) |
                       ((uint32)colors[i].b << 16) |
                       ((uint32)colors[i].g << 8)  |
                       ((uint32)colors[i].r);
        YYGML_draw_set_colour(col);
        GR_Draw_Ellipse(
            (centers[i].x - radius) * scale,
            (centers[i].y - radius) * scale,
            (centers[i].x + radius) * scale,
            (centers[i].y + radius) * scale,
            true);
    }
}
