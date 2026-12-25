#ifndef __PARTICLE_STRUCTS_H__
#define __PARTICLE_STRUCTS_H__

// ============================================================================
// Files/Particle/Particle_Structs.h
// Core particle type, emitter, particle instance, and particle system
// structures with exact 32-bit i386 binary layouts.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

#ifndef __defined_TColor__
#define __defined_TColor__
typedef unsigned int TColor;
#endif

// ============================================================================
// Particle colour interpolation modes (Files/Particle/Particle_Structs.h:24-29)
// ============================================================================

const int COLMODE_ONE   = 0;
const int COLMODE_TWO   = 1;
const int COLMODE_THREE = 2;
const int COLMODE_RGB   = 3;
const int COLMODE_HSV   = 4;
const int COLMODE_MIX   = 5;

// ============================================================================
// SParticleType (Files/Particle/Particle_Structs.h:37, sizeof == 164 / 0xa4)
// ============================================================================

struct SParticleType
{
    /* +0x0000 */ int          sprite;
    /* +0x0004 */ bool         spriteanim;
    /* +0x0005 */ bool         spritestretch;
    /* +0x0006 */ bool         spriterandom;
    /* +0x0008 */ int          shape;
    /* +0x000c */ float        sizemin;
    /* +0x0010 */ float        sizemax;
    /* +0x0014 */ float        sizeincr;
    /* +0x0018 */ float        sizerand;
    /* +0x001c */ float        xscale;
    /* +0x0020 */ float        yscale;
    /* +0x0024 */ int          lifemin;
    /* +0x0028 */ int          lifemax;
    /* +0x002c */ int          deathtype;
    /* +0x0030 */ int          deathnumber;
    /* +0x0034 */ int          steptype;
    /* +0x0038 */ int          stepnumber;

    /* +0x003c */ float        spmin;
    /* +0x0040 */ float        spmax;
    /* +0x0044 */ float        spincr;
    /* +0x0048 */ float        sprand;
    /* +0x004c */ float        dirmin;
    /* +0x0050 */ float        dirmax;
    /* +0x0054 */ float        dirincr;
    /* +0x0058 */ float        dirrand;
    /* +0x005c */ float        grav;
    /* +0x0060 */ float        gravdir;
    /* +0x0064 */ float        angmin;
    /* +0x0068 */ float        angmax;
    /* +0x006c */ float        angincr;
    /* +0x0070 */ float        angrand;
    /* +0x0074 */ bool         angdir;
    /* +0x0078 */ int          colmode;
    /* +0x007c */ unsigned int colpar[6];

    /* +0x0094 */ float        alphastart;
    /* +0x0098 */ float        alphamiddle;
    /* +0x009c */ float        alphaend;

    /* +0x00a0 */ bool         additiveblend;
};

YY_LAYOUT_ASSERT(sizeof(SParticleType) == 164, "SParticleType size mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, sprite)        == 0x00, "SParticleType::sprite offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, spriteanim)    == 0x04, "SParticleType::spriteanim offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, spritestretch) == 0x05, "SParticleType::spritestretch offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, spriterandom)  == 0x06, "SParticleType::spriterandom offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, shape)         == 0x08, "SParticleType::shape offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, sizemin)       == 0x0c, "SParticleType::sizemin offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, xscale)        == 0x1c, "SParticleType::xscale offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, lifemin)       == 0x24, "SParticleType::lifemin offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, deathtype)     == 0x2c, "SParticleType::deathtype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, steptype)      == 0x34, "SParticleType::steptype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, spmin)         == 0x3c, "SParticleType::spmin offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, dirmin)        == 0x4c, "SParticleType::dirmin offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, grav)          == 0x5c, "SParticleType::grav offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, angmin)        == 0x64, "SParticleType::angmin offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, angdir)        == 0x74, "SParticleType::angdir offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, colmode)       == 0x78, "SParticleType::colmode offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, colpar)        == 0x7c, "SParticleType::colpar offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, alphastart)    == 0x94, "SParticleType::alphastart offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SParticleType, additiveblend) == 0xa0, "SParticleType::additiveblend offset mismatch");

// ============================================================================
// SDynamicArrayOfRParticleType (Files/Particle/Particle_Structs.h:87, sizeof == 8)
// ============================================================================

struct SDynamicArrayOfRParticleType
{
    /* +0x0000 */ int             length;
    /* +0x0004 */ SParticleType** arr;
};

YY_LAYOUT_ASSERT(sizeof(SDynamicArrayOfRParticleType) == 8, "SDynamicArrayOfRParticleType size mismatch");
YY_LAYOUT_ASSERT(offsetof(SDynamicArrayOfRParticleType, length) == 0x00, "SDynamicArrayOfRParticleType::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SDynamicArrayOfRParticleType, arr)    == 0x04, "SDynamicArrayOfRParticleType::arr offset mismatch");

// ============================================================================
// SEmitter (Files/Particle/Particle_Structs.h:100, sizeof == 36 / 0x24)
// ============================================================================

struct SEmitter
{
    /* +0x0000 */ bool  created;
    /* +0x0004 */ int   number;
    /* +0x0008 */ float xmin;
    /* +0x000c */ float xmax;
    /* +0x0010 */ float ymin;
    /* +0x0014 */ float ymax;
    /* +0x0018 */ int   posdistr;
    /* +0x001c */ int   shape;
    /* +0x0020 */ int   parttype;
};

YY_LAYOUT_ASSERT(sizeof(SEmitter) == 36, "SEmitter size mismatch");
YY_LAYOUT_ASSERT(offsetof(SEmitter, created)  == 0x00, "SEmitter::created offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SEmitter, number)   == 0x04, "SEmitter::number offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SEmitter, xmin)     == 0x08, "SEmitter::xmin offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SEmitter, posdistr) == 0x18, "SEmitter::posdistr offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SEmitter, shape)    == 0x1c, "SEmitter::shape offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SEmitter, parttype) == 0x20, "SEmitter::parttype offset mismatch");

// ============================================================================
// DynamicArrayOfREmitter (Files/Particle/Particle_Structs.h:120, sizeof == 8)
// ============================================================================

struct DynamicArrayOfREmitter
{
    /* +0x0000 */ int        length;
    /* +0x0004 */ SEmitter** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfREmitter) == 8, "DynamicArrayOfREmitter size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfREmitter, length) == 0x00, "DynamicArrayOfREmitter::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfREmitter, arr)    == 0x04, "DynamicArrayOfREmitter::arr offset mismatch");

// ============================================================================
// RParticle (Files/Particle/Particle_Structs.h:132, sizeof == 64 / 0x40)
// ============================================================================

struct RParticle
{
    /* +0x0000 */ bool   alive;
    /* +0x0004 */ int    parttype;
    /* +0x0008 */ int    age;
    /* +0x000c */ int    lifetime;
    /* +0x0010 */ float  x;
    /* +0x0014 */ float  y;
    /* +0x0018 */ float  xold;
    /* +0x001c */ float  yold;
    /* +0x0020 */ float  speed;
    /* +0x0024 */ float  dir;
    /* +0x0028 */ float  ang;
    /* +0x002c */ TColor color;
    /* +0x0030 */ float  alpha;
    /* +0x0034 */ float  size;
    /* +0x0038 */ int    spritestart;
    /* +0x003c */ int    ran;
};

YY_LAYOUT_ASSERT(sizeof(RParticle) == 64, "RParticle size mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticle, alive)       == 0x00, "RParticle::alive offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticle, parttype)    == 0x04, "RParticle::parttype offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticle, x)           == 0x10, "RParticle::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticle, speed)       == 0x20, "RParticle::speed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticle, color)       == 0x2c, "RParticle::color offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticle, alpha)       == 0x30, "RParticle::alpha offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticle, size)        == 0x34, "RParticle::size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticle, spritestart) == 0x38, "RParticle::spritestart offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticle, ran)         == 0x3c, "RParticle::ran offset mismatch");

// ============================================================================
// DynamicArrayOfRParticle (Files/Particle/Particle_Structs.h:152, sizeof == 8)
// ============================================================================

struct DynamicArrayOfRParticle
{
    /* +0x0000 */ int         length;
    /* +0x0004 */ RParticle** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfRParticle) == 8, "DynamicArrayOfRParticle size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRParticle, length) == 0x00, "DynamicArrayOfRParticle::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRParticle, arr)    == 0x04, "DynamicArrayOfRParticle::arr offset mismatch");

// ============================================================================
// RParticleSystem (Files/Particle/Particle_Structs.h:158, sizeof == 56 / 0x38)
// ============================================================================

struct RParticleSystem
{
    /* +0x0000 */ DynamicArrayOfRParticle particles;
    /* +0x0008 */ int                     pcount;
    /* +0x000c */ DynamicArrayOfREmitter  emitters;
    /* +0x0014 */ int                     ecount;
    /* +0x0018 */ bool                    oldtonew;
    /* +0x001c */ float                   depth;
    /* +0x0020 */ float                   xdraw;
    /* +0x0024 */ float                   ydraw;
    /* +0x0028 */ bool                    automaticupdate;
    /* +0x0029 */ bool                    automaticdraw;
    /* +0x002c */ int                     m_elementID;
    /* +0x0030 */ int                     m_origLayerID;
    /* +0x0034 */ bool                    m_volatile;
};

YY_LAYOUT_ASSERT(sizeof(RParticleSystem) == 56, "RParticleSystem size mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, particles)       == 0x00, "RParticleSystem::particles offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, pcount)          == 0x08, "RParticleSystem::pcount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, emitters)        == 0x0c, "RParticleSystem::emitters offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, ecount)          == 0x14, "RParticleSystem::ecount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, oldtonew)        == 0x18, "RParticleSystem::oldtonew offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, depth)           == 0x1c, "RParticleSystem::depth offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, xdraw)           == 0x20, "RParticleSystem::xdraw offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, ydraw)           == 0x24, "RParticleSystem::ydraw offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, automaticupdate) == 0x28, "RParticleSystem::automaticupdate offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, automaticdraw)   == 0x29, "RParticleSystem::automaticdraw offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, m_elementID)     == 0x2c, "RParticleSystem::m_elementID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, m_origLayerID)   == 0x30, "RParticleSystem::m_origLayerID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RParticleSystem, m_volatile)      == 0x34, "RParticleSystem::m_volatile offset mismatch");

// ============================================================================
// DynamicArrayOfRParticleSystem (Files/Particle/Particle_Structs.h:178, sizeof == 8)
// ============================================================================

struct DynamicArrayOfRParticleSystem
{
    /* +0x0000 */ int               length;
    /* +0x0004 */ RParticleSystem** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfRParticleSystem) == 8, "DynamicArrayOfRParticleSystem size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRParticleSystem, length) == 0x00, "DynamicArrayOfRParticleSystem::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfRParticleSystem, arr)    == 0x04, "DynamicArrayOfRParticleSystem::arr offset mismatch");

#endif // __PARTICLE_STRUCTS_H__
