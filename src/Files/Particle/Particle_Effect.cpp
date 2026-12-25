// ============================================================================
// Files/Particle/Particle_Effect.cpp
// Implements the 12 built-in simple particle effects (explosion, ring,
// ellipse, firework, smoke, smokeup, star, spark, flare, cloud, rain, snow),
// their shared above/below particle systems, FPS-based speed scaling, and
// effect creation / clearing entry points.
// ============================================================================

#include <math.h>
#include <stddef.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Room/Room_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Particle/Particle_Structs.h"
#include "Files/Particle/Particle_Main.h"

// ============================================================================
// Global effect system & particle type registry (Particle_Effect.cpp:17-37)
// ============================================================================

bool types_created = false;

int ps_below = -1;
int ps_above = -1;

int pt_ellipse[3];
int pt_smoke[3];
int pt_explosion[6];
int pt_ring[3];
int pt_firework[3];
int pt_smokeup[3];
int pt_star[3];
int pt_cloud[3];
int pt_rain;
int pt_snow;
int pt_spark[3];
int pt_flare[3];

// ============================================================================
// Speed_Factor (Particle_Effect.cpp:41)
// Computes the 30-FPS reference scaling factor used by built-in effects.
// ============================================================================

float Speed_Factor()
{
    int roomSpeed = g_isZeus ? (int)g_GameTimer.GetFPS() : Run_Room->r_speed;
    if (roomSpeed >= 31 && Fps >= 31)
    {
        if ((float)roomSpeed / (float)Fps >= 1.2f)
        {
            return 30.0f / (float)Fps;
        }
        return 30.0f / (float)roomSpeed;
    }
    return 1.0f;
}

// ============================================================================
// Effect 00: Explosion
// ============================================================================

void Eff_Create00()
{
    pt_explosion[0] = ParticleType_Create();
    pt_explosion[1] = ParticleType_Create();
    pt_explosion[2] = ParticleType_Create();
    pt_explosion[3] = ParticleType_Create();
    pt_explosion[4] = ParticleType_Create();
    pt_explosion[5] = ParticleType_Create();
}

void Eff_Effect00(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_explosion[4], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_explosion[4], 0.4f, 0.4f, 0.2f * sf, 0.0f);
        ParticleType_Orientation(pt_explosion[4], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Direction(pt_explosion[4], 0.0f, 360.0f, 0.0f, 0.0f);
        ParticleType_Speed(pt_explosion[4], 7.0f * sf, 7.0f * sf, -0.2f * sf, 0.0f);
        ParticleType_Alpha2(pt_explosion[4], 0.6f, 0.0f);
        ParticleType_Life(pt_explosion[4], (int)lrint(15.0f / sf), (int)lrint(20.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_explosion[4], col, 20);

        ParticleType_Shape(pt_explosion[5], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_explosion[5], 0.4f, 0.4f, 0.4f * sf, 0.0f);
        ParticleType_Orientation(pt_explosion[5], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Alpha2(pt_explosion[5], 0.8f, 0.0f);
        ParticleType_Life(pt_explosion[5], (int)lrint(20.0f / sf), (int)lrint(20.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_explosion[5], clBlack, 1);
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_explosion[0], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_explosion[0], 0.1f, 0.1f, 0.05f * sf, 0.0f);
        ParticleType_Orientation(pt_explosion[0], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Direction(pt_explosion[0], 0.0f, 360.0f, 0.0f, 0.0f);
        ParticleType_Speed(pt_explosion[0], 2.0f * sf, 2.0f * sf, -0.1f * sf, 0.0f);
        ParticleType_Alpha2(pt_explosion[0], 0.6f, 0.0f);
        ParticleType_Life(pt_explosion[0], (int)lrint(10.0f / sf), (int)lrint(15.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_explosion[0], col, 20);

        ParticleType_Shape(pt_explosion[1], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_explosion[1], 0.1f, 0.1f, 0.1f * sf, 0.0f);
        ParticleType_Orientation(pt_explosion[1], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Alpha2(pt_explosion[1], 0.8f, 0.0f);
        ParticleType_Life(pt_explosion[1], (int)lrint(15.0f / sf), (int)lrint(15.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_explosion[1], clBlack, 1);
    }
    else
    {
        ParticleType_Shape(pt_explosion[2], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_explosion[2], 0.3f, 0.3f, 0.1f * sf, 0.0f);
        ParticleType_Orientation(pt_explosion[2], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Direction(pt_explosion[2], 0.0f, 360.0f, 0.0f, 0.0f);
        ParticleType_Speed(pt_explosion[2], 4.0f * sf, 4.0f * sf, -0.18f * sf, 0.0f);
        ParticleType_Alpha2(pt_explosion[2], 0.6f, 0.0f);
        ParticleType_Life(pt_explosion[2], (int)lrint(12.0f / sf), (int)lrint(17.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_explosion[2], col, 20);

        ParticleType_Shape(pt_explosion[3], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_explosion[3], 0.3f, 0.3f, 0.2f * sf, 0.0f);
        ParticleType_Orientation(pt_explosion[3], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Alpha2(pt_explosion[3], 0.8f, 0.0f);
        ParticleType_Life(pt_explosion[3], (int)lrint(17.0f / sf), (int)lrint(17.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_explosion[3], clBlack, 1);
    }
}

// ============================================================================
// Effect 01: Ring
// ============================================================================

void Eff_Create01()
{
    pt_ring[0] = ParticleType_Create();
    pt_ring[1] = ParticleType_Create();
    pt_ring[2] = ParticleType_Create();
}

void Eff_Effect01(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_ring[2], PT_SHAPE_RING);
        ParticleType_Size(pt_ring[2], 0.0f, 0.0f, 0.4f * sf, 0.0f);
        ParticleType_Alpha2(pt_ring[2], 1.0f, 0.0f);
        ParticleType_Life(pt_ring[2], (int)lrint(18.0f / sf), (int)lrint(20.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_ring[2], col, 1);
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_ring[0], PT_SHAPE_RING);
        ParticleType_Size(pt_ring[0], 0.0f, 0.0f, 0.15f * sf, 0.0f);
        ParticleType_Alpha2(pt_ring[0], 1.0f, 0.0f);
        ParticleType_Life(pt_ring[0], (int)lrint(10.0f / sf), (int)lrint(12.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_ring[0], col, 1);
    }
    else
    {
        ParticleType_Shape(pt_ring[1], PT_SHAPE_RING);
        ParticleType_Size(pt_ring[1], 0.0f, 0.0f, 0.25f * sf, 0.0f);
        ParticleType_Alpha2(pt_ring[1], 1.0f, 0.0f);
        ParticleType_Life(pt_ring[1], (int)lrint(13.0f / sf), (int)lrint(15.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_ring[1], col, 1);
    }
}

// ============================================================================
// Effect 02: Ellipse
// ============================================================================

void Eff_Create02()
{
    pt_ellipse[0] = ParticleType_Create();
    pt_ellipse[1] = ParticleType_Create();
    pt_ellipse[2] = ParticleType_Create();
}

void Eff_Effect02(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_ellipse[2], PT_SHAPE_RING);
        ParticleType_Size(pt_ellipse[2], 0.0f, 0.0f, 0.6f * sf, 0.0f);
        ParticleType_Alpha2(pt_ellipse[2], 1.0f, 0.0f);
        ParticleType_Scale(pt_ellipse[2], 1.0f, 0.5f);
        ParticleType_Life(pt_ellipse[2], (int)lrint(18.0f / sf), (int)lrint(20.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_ellipse[2], col, 1);
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_ellipse[0], PT_SHAPE_RING);
        ParticleType_Size(pt_ellipse[0], 0.0f, 0.0f, 0.2f * sf, 0.0f);
        ParticleType_Alpha2(pt_ellipse[0], 1.0f, 0.0f);
        ParticleType_Scale(pt_ellipse[0], 1.0f, 0.5f);
        ParticleType_Life(pt_ellipse[0], (int)lrint(10.0f / sf), (int)lrint(12.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_ellipse[0], col, 1);
    }
    else
    {
        ParticleType_Shape(pt_ellipse[1], PT_SHAPE_RING);
        ParticleType_Size(pt_ellipse[1], 0.0f, 0.0f, 0.35f * sf, 0.0f);
        ParticleType_Alpha2(pt_ellipse[1], 1.0f, 0.0f);
        ParticleType_Scale(pt_ellipse[1], 1.0f, 0.5f);
        ParticleType_Life(pt_ellipse[1], (int)lrint(13.0f / sf), (int)lrint(15.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_ellipse[1], col, 1);
    }
}

// ============================================================================
// Effect 03: Firework
// Note: Original Runner uses pt_firework[1] across all three size branches.
// ============================================================================

void Eff_Create03()
{
    pt_firework[0] = ParticleType_Create();
    pt_firework[1] = ParticleType_Create();
    pt_firework[2] = ParticleType_Create();
}

void Eff_Effect03(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_firework[1], PT_SHAPE_FLARE);
        ParticleType_Size(pt_firework[1], 0.1f, 0.2f, 0.0f, 0.0f);
        ParticleType_Direction(pt_firework[1], 0.0f, 360.0f, 0.0f, 0.0f);
        ParticleType_Speed(pt_firework[1], 0.5f * sf, 8.0f * sf, 0.0f, 0.0f);
        ParticleType_Alpha2(pt_firework[1], 1.0f, 0.4f);
        ParticleType_Life(pt_firework[1], (int)lrint(30.0f / sf), (int)lrint(40.0f / sf));
        ParticleType_Gravity(pt_firework[1], 0.17f * sf, 270.0f);
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_firework[1], col, 250);
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_firework[1], PT_SHAPE_FLARE);
        ParticleType_Size(pt_firework[1], 0.1f, 0.2f, 0.0f, 0.0f);
        ParticleType_Direction(pt_firework[1], 0.0f, 360.0f, 0.0f, 0.0f);
        ParticleType_Speed(pt_firework[1], 0.5f * sf, 3.0f * sf, 0.0f, 0.0f);
        ParticleType_Alpha2(pt_firework[1], 1.0f, 0.4f);
        ParticleType_Life(pt_firework[1], (int)lrint(15.0f / sf), (int)lrint(25.0f / sf));
        ParticleType_Gravity(pt_firework[1], 0.1f * sf, 270.0f);
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_firework[1], col, 75);
    }
    else
    {
        ParticleType_Shape(pt_firework[1], PT_SHAPE_FLARE);
        ParticleType_Size(pt_firework[1], 0.1f, 0.2f, 0.0f, 0.0f);
        ParticleType_Direction(pt_firework[1], 0.0f, 360.0f, 0.0f, 0.0f);
        ParticleType_Speed(pt_firework[1], 0.5f * sf, 6.0f * sf, 0.0f, 0.0f);
        ParticleType_Alpha2(pt_firework[1], 1.0f, 0.4f);
        ParticleType_Life(pt_firework[1], (int)lrint(20.0f / sf), (int)lrint(30.0f / sf));
        ParticleType_Gravity(pt_firework[1], 0.15f * sf, 270.0f);
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_firework[1], col, 150);
    }
}

// ============================================================================
// Effect 04: Smoke
// ============================================================================

void Eff_Create04()
{
    pt_smoke[0] = ParticleType_Create();
    pt_smoke[1] = ParticleType_Create();
    pt_smoke[2] = ParticleType_Create();
}

void Eff_Effect04(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_smoke[2], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_smoke[2], 0.4f, 1.0f, -0.01f * sf, 0.0f);
        ParticleType_Alpha2(pt_smoke[2], 0.4f, 0.0f);
        ParticleType_Life(pt_smoke[2], (int)lrint(50.0f / sf), (int)lrint(50.0f / sf));
        for (int i = 0; i <= 15; ++i)
        {
            float px = x - 30.0f + (float)YYRandom(60);
            float py = y - 30.0f + (float)YYRandom(60);
            ParticleSystem_Particles_Create_Color(ps, px, py, pt_smoke[2], col, 1);
        }
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_smoke[0], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_smoke[0], 0.2f, 0.4f, -0.01f * sf, 0.0f);
        ParticleType_Alpha2(pt_smoke[0], 0.4f, 0.0f);
        ParticleType_Life(pt_smoke[0], (int)lrint(25.0f / sf), (int)lrint(25.0f / sf));
        for (int i = 0; i <= 5; ++i)
        {
            float px = x - 5.0f + (float)YYRandom(10);
            float py = y - 5.0f + (float)YYRandom(10);
            ParticleSystem_Particles_Create_Color(ps, px, py, pt_smoke[0], col, 1);
        }
    }
    else
    {
        ParticleType_Shape(pt_smoke[1], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_smoke[1], 0.4f, 0.7f, -0.01f * sf, 0.0f);
        ParticleType_Alpha2(pt_smoke[1], 0.4f, 0.0f);
        ParticleType_Life(pt_smoke[1], (int)lrint(30.0f / sf), (int)lrint(30.0f / sf));
        for (int i = 0; i <= 10; ++i)
        {
            float px = x - 15.0f + (float)YYRandom(30);
            float py = y - 15.0f + (float)YYRandom(30);
            ParticleSystem_Particles_Create_Color(ps, px, py, pt_smoke[1], col, 1);
        }
    }
}

// ============================================================================
// Effect 05: Smoke Up
// ============================================================================

void Eff_Create05()
{
    pt_smokeup[0] = ParticleType_Create();
    pt_smokeup[1] = ParticleType_Create();
    pt_smokeup[2] = ParticleType_Create();
}

void Eff_Effect05(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_smokeup[2], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_smokeup[2], 0.4f, 1.0f, -0.01f * sf, 0.0f);
        ParticleType_Alpha2(pt_smokeup[2], 0.4f, 0.0f);
        ParticleType_Life(pt_smokeup[2], (int)lrint(50.0f / sf), (int)lrint(50.0f / sf));
        ParticleType_Direction(pt_smokeup[2], 90.0f, 90.0f, 0.0f, 0.0f);
        ParticleType_Speed(pt_smokeup[2], 6.0f * sf, 7.0f * sf, 0.0f, 0.0f);
        for (int i = 0; i <= 15; ++i)
        {
            float px = x - 30.0f + (float)YYRandom(60);
            float py = y - 30.0f + (float)YYRandom(60);
            ParticleSystem_Particles_Create_Color(ps, px, py, pt_smokeup[2], col, 1);
        }
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_smokeup[0], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_smokeup[0], 0.2f, 0.4f, -0.01f * sf, 0.0f);
        ParticleType_Alpha2(pt_smokeup[0], 0.4f, 0.0f);
        ParticleType_Life(pt_smokeup[0], (int)lrint(25.0f / sf), (int)lrint(25.0f / sf));
        ParticleType_Direction(pt_smokeup[0], 90.0f, 90.0f, 0.0f, 0.0f);
        ParticleType_Speed(pt_smokeup[0], 3.0f * sf, 4.0f * sf, 0.0f, 0.0f);
        for (int i = 0; i <= 5; ++i)
        {
            float px = x - 5.0f + (float)YYRandom(10);
            float py = y - 5.0f + (float)YYRandom(10);
            ParticleSystem_Particles_Create_Color(ps, px, py, pt_smokeup[0], col, 1);
        }
    }
    else
    {
        ParticleType_Shape(pt_smokeup[1], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_smokeup[1], 0.4f, 0.7f, -0.01f * sf, 0.0f);
        ParticleType_Alpha2(pt_smokeup[1], 0.4f, 0.0f);
        ParticleType_Life(pt_smokeup[1], (int)lrint(30.0f / sf), (int)lrint(30.0f / sf));
        ParticleType_Direction(pt_smokeup[1], 90.0f, 90.0f, 0.0f, 0.0f);
        ParticleType_Speed(pt_smokeup[1], 5.0f * sf, 6.0f * sf, 0.0f, 0.0f);
        for (int i = 0; i <= 10; ++i)
        {
            float px = x - 15.0f + (float)YYRandom(30);
            float py = y - 15.0f + (float)YYRandom(30);
            ParticleSystem_Particles_Create_Color(ps, px, py, pt_smokeup[1], col, 1);
        }
    }
}

// ============================================================================
// Effect 06: Star
// ============================================================================

void Eff_Create06()
{
    pt_star[0] = ParticleType_Create();
    pt_star[1] = ParticleType_Create();
    pt_star[2] = ParticleType_Create();
}

void Eff_Effect06(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_star[2], PT_SHAPE_STAR);
        ParticleType_Size(pt_star[2], 1.2f, 1.2f, -0.04f * sf, 0.0f);
        ParticleType_Orientation(pt_star[2], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Life(pt_star[2], (int)lrint(30.0f / sf), (int)lrint(30.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_star[2], col, 1);
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_star[0], PT_SHAPE_STAR);
        ParticleType_Size(pt_star[0], 0.4f, 0.3f, -0.02f * sf, 0.0f);
        ParticleType_Orientation(pt_star[0], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Life(pt_star[0], (int)lrint(20.0f / sf), (int)lrint(20.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_star[0], col, 1);
    }
    else
    {
        ParticleType_Shape(pt_star[1], PT_SHAPE_STAR);
        ParticleType_Size(pt_star[1], 0.75f, 0.75f, -0.03f * sf, 0.0f);
        ParticleType_Orientation(pt_star[1], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Life(pt_star[1], (int)lrint(25.0f / sf), (int)lrint(25.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_star[1], col, 1);
    }
}

// ============================================================================
// Effect 07: Spark
// ============================================================================

void Eff_Create07()
{
    pt_spark[0] = ParticleType_Create();
    pt_spark[1] = ParticleType_Create();
    pt_spark[2] = ParticleType_Create();
}

void Eff_Effect07(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_spark[2], PT_SHAPE_SPARK);
        ParticleType_Size(pt_spark[2], 1.2f, 1.2f, -0.04f * sf, 0.0f);
        ParticleType_Orientation(pt_spark[2], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Life(pt_spark[2], (int)lrint(30.0f / sf), (int)lrint(30.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_spark[2], col, 1);
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_spark[0], PT_SHAPE_SPARK);
        ParticleType_Size(pt_spark[0], 0.4f, 0.4f, -0.02f * sf, 0.0f);
        ParticleType_Orientation(pt_spark[0], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Life(pt_spark[0], (int)lrint(20.0f / sf), (int)lrint(20.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_spark[0], col, 1);
    }
    else
    {
        ParticleType_Shape(pt_spark[1], PT_SHAPE_SPARK);
        ParticleType_Size(pt_spark[1], 0.75f, 0.75f, -0.03f * sf, 0.0f);
        ParticleType_Orientation(pt_spark[1], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Life(pt_spark[1], (int)lrint(25.0f / sf), (int)lrint(25.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_spark[1], col, 1);
    }
}

// ============================================================================
// Effect 08: Flare
// ============================================================================

void Eff_Create08()
{
    pt_flare[0] = ParticleType_Create();
    pt_flare[1] = ParticleType_Create();
    pt_flare[2] = ParticleType_Create();
}

void Eff_Effect08(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_flare[2], PT_SHAPE_FLARE);
        ParticleType_Size(pt_flare[2], 1.2f, 1.2f, -0.04f * sf, 0.0f);
        ParticleType_Orientation(pt_flare[2], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Life(pt_flare[2], (int)lrint(30.0f / sf), (int)lrint(30.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_flare[2], col, 1);
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_flare[0], PT_SHAPE_FLARE);
        ParticleType_Size(pt_flare[0], 0.4f, 0.4f, -0.02f * sf, 0.0f);
        ParticleType_Orientation(pt_flare[0], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Life(pt_flare[0], (int)lrint(20.0f / sf), (int)lrint(20.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_flare[0], col, 1);
    }
    else
    {
        ParticleType_Shape(pt_flare[1], PT_SHAPE_FLARE);
        ParticleType_Size(pt_flare[1], 0.75f, 0.75f, -0.03f * sf, 0.0f);
        ParticleType_Orientation(pt_flare[1], 0.0f, 360.0f, 0.0f, 0.0f, false);
        ParticleType_Life(pt_flare[1], (int)lrint(25.0f / sf), (int)lrint(25.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_flare[1], col, 1);
    }
}

// ============================================================================
// Effect 09: Cloud
// ============================================================================

void Eff_Create09()
{
    pt_cloud[0] = ParticleType_Create();
    pt_cloud[1] = ParticleType_Create();
    pt_cloud[2] = ParticleType_Create();
}

void Eff_Effect09(int ps, float x, float y, int size, TColor col)
{
    float sf = Speed_Factor();
    if (size == 2)
    {
        ParticleType_Shape(pt_cloud[2], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_cloud[2], 8.0f, 8.0f, 0.0f, 0.0f);
        ParticleType_Scale(pt_cloud[2], 1.0f, 0.5f);
        ParticleType_Alpha3(pt_cloud[2], 0.0f, 0.3f, 0.0f);
        ParticleType_Life(pt_cloud[2], (int)lrint(100.0f / sf), (int)lrint(100.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_cloud[2], col, 1);
    }
    else if (size == 0)
    {
        ParticleType_Shape(pt_cloud[0], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_cloud[0], 2.0f, 2.0f, 0.0f, 0.0f);
        ParticleType_Scale(pt_cloud[0], 1.0f, 0.5f);
        ParticleType_Alpha3(pt_cloud[0], 0.0f, 0.3f, 0.0f);
        ParticleType_Life(pt_cloud[0], (int)lrint(100.0f / sf), (int)lrint(100.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_cloud[0], col, 1);
    }
    else
    {
        ParticleType_Shape(pt_cloud[1], PT_SHAPE_EXPLOSION);
        ParticleType_Size(pt_cloud[1], 4.0f, 4.0f, 0.0f, 0.0f);
        ParticleType_Scale(pt_cloud[1], 1.0f, 0.5f);
        ParticleType_Alpha3(pt_cloud[1], 0.0f, 0.3f, 0.0f);
        ParticleType_Life(pt_cloud[1], (int)lrint(100.0f / sf), (int)lrint(100.0f / sf));
        ParticleSystem_Particles_Create_Color(ps, x, y, pt_cloud[1], col, 1);
    }
}

// ============================================================================
// Effect 10: Rain
// ============================================================================

void Eff_Create10()
{
    pt_rain = ParticleType_Create();
}

void Eff_Effect10(int ps, float x, float y, int size, TColor col)
{
    (void)x;
    (void)y;

    float sf = Speed_Factor();
    ParticleType_Shape(pt_rain, PT_SHAPE_LINE);
    ParticleType_Size(pt_rain, 0.2f, 0.3f, 0.0f, 0.0f);
    ParticleType_Orientation(pt_rain, 0.0f, 0.0f, 0.0f, 0.0f, true);
    ParticleType_Speed(pt_rain, 7.0f * sf, 7.0f * sf, 0.0f, 0.0f);
    ParticleType_Direction(pt_rain, 260.0f, 260.0f, 0.0f, 0.0f);
    ParticleType_Alpha1(pt_rain, 0.4f);
    int life = (int)lrint(((float)Run_Room->r_height * 0.2f) / sf);
    ParticleType_Life(pt_rain, life, life);

    int count;
    if (size == 2)
    {
        count = 9;
    }
    else if (size == 0)
    {
        count = 2;
    }
    else
    {
        count = 5;
    }

    for (int i = 0; i < count; ++i)
    {
        float px = (float)((double)Run_Room->r_width * (fYYRandom(1.0) * (double)1.2f));
        float py = (float)(fYYRandom(20.0) - 30.0);
        ParticleSystem_Particles_Create_Color(ps, px, py, pt_rain, col, 1);
    }
}

// ============================================================================
// Effect 11: Snow
// ============================================================================

void Eff_Create11()
{
    pt_snow = ParticleType_Create();
}

void Eff_Effect11(int ps, float x, float y, int size, TColor col)
{
    (void)x;
    (void)y;

    float sf = Speed_Factor();
    ParticleType_Shape(pt_snow, PT_SHAPE_SNOW);
    ParticleType_Size(pt_snow, 0.1f, 0.25f, 0.0f, 0.0f);
    ParticleType_Alpha1(pt_snow, 0.6f);
    ParticleType_Orientation(pt_snow, 0.0f, 360.0f, 0.0f, 0.0f, false);
    ParticleType_Speed(pt_snow, 2.5f * sf, 3.0f * sf, 0.0f, 0.0f);
    ParticleType_Direction(pt_snow, 240.0f, 300.0f, 0.0f, 20.0f);
    int life = (int)lrint(((float)Run_Room->r_height * 0.5f) / sf);
    ParticleType_Life(pt_snow, life, life);

    int count;
    if (size == 2)
    {
        count = 7;
    }
    else if (size == 0)
    {
        count = 1;
    }
    else
    {
        count = 3;
    }

    for (int i = 0; i < count; ++i)
    {
        float px = (float)((double)Run_Room->r_width * (fYYRandom(1.0) * (double)1.2f) - 60.0);
        float py = (float)(fYYRandom(20.0) - 30.0);
        ParticleSystem_Particles_Create_Color(ps, px, py, pt_snow, col, 1);
    }
}

// ============================================================================
// Effect management & dispatch (Particle_Effect.cpp:427-492)
// ============================================================================

void Eff_Create_Types()
{
    types_created = true;
    Eff_Create00();
    Eff_Create01();
    Eff_Create02();
    Eff_Create03();
    Eff_Create04();
    Eff_Create05();
    Eff_Create06();
    Eff_Create07();
    Eff_Create08();
    Eff_Create09();
    Eff_Create10();
    Eff_Create11();
}

void Eff_Check_Systems()
{
    if (!ParticleSystem_Exists(ps_below))
    {
        ps_below = ParticleSystem_Create(-1, true);
        ParticleSystem_Depth(ps_below, g_isZeus ? 50.0f : 100000.0f);
    }
    if (!ParticleSystem_Exists(ps_above))
    {
        ps_above = ParticleSystem_Create(-1, true);
        ParticleSystem_Depth(ps_above, g_isZeus ? -15000.0f : -100000.0f);
    }
    if (!types_created)
    {
        Eff_Create_Types();
    }
}

void Effect_Create(bool below, int kind, float x, float y, int size, TColor col)
{
    Eff_Check_Systems();
    int ps = below ? ps_below : ps_above;
    switch (kind)
    {
    case 0:  Eff_Effect00(ps, x, y, size, col); break;
    case 1:  Eff_Effect01(ps, x, y, size, col); break;
    case 2:  Eff_Effect02(ps, x, y, size, col); break;
    case 3:  Eff_Effect03(ps, x, y, size, col); break;
    case 4:  Eff_Effect04(ps, x, y, size, col); break;
    case 5:  Eff_Effect05(ps, x, y, size, col); break;
    case 6:  Eff_Effect06(ps, x, y, size, col); break;
    case 7:  Eff_Effect07(ps, x, y, size, col); break;
    case 8:  Eff_Effect08(ps, x, y, size, col); break;
    case 9:  Eff_Effect09(ps, x, y, size, col); break;
    case 10: Eff_Effect10(ps, x, y, size, col); break;
    case 11: Eff_Effect11(ps, x, y, size, col); break;
    default: break;
    }
}

void Effect_Clear()
{
    ParticleSystem_Particles_Clear(ps_below);
    ParticleSystem_Particles_Clear(ps_above);
}
