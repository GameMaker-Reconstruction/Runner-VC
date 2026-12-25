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
    int          sprite;
    bool         spriteanim;
    bool         spritestretch;
    bool         spriterandom;
    int          shape;
    float        sizemin;
    float        sizemax;
    float        sizeincr;
    float        sizerand;
    float        xscale;
    float        yscale;
    int          lifemin;
    int          lifemax;
    int          deathtype;
    int          deathnumber;
    int          steptype;
    int          stepnumber;

    float        spmin;
    float        spmax;
    float        spincr;
    float        sprand;
    float        dirmin;
    float        dirmax;
    float        dirincr;
    float        dirrand;
    float        grav;
    float        gravdir;
    float        angmin;
    float        angmax;
    float        angincr;
    float        angrand;
    bool         angdir;
    int          colmode;
    unsigned int colpar[6];

    float        alphastart;
    float        alphamiddle;
    float        alphaend;

    bool         additiveblend;
};

// ============================================================================
// SDynamicArrayOfRParticleType (Files/Particle/Particle_Structs.h:87, sizeof == 8)
// ============================================================================

struct SDynamicArrayOfRParticleType
{
    int             length;
    SParticleType** arr;
};

// ============================================================================
// SEmitter (Files/Particle/Particle_Structs.h:100, sizeof == 36 / 0x24)
// ============================================================================

struct SEmitter
{
    bool  created;
    int   number;
    float xmin;
    float xmax;
    float ymin;
    float ymax;
    int   posdistr;
    int   shape;
    int   parttype;
};

// ============================================================================
// DynamicArrayOfREmitter (Files/Particle/Particle_Structs.h:120, sizeof == 8)
// ============================================================================

struct DynamicArrayOfREmitter
{
    int        length;
    SEmitter** arr;
};

// ============================================================================
// RParticle (Files/Particle/Particle_Structs.h:132, sizeof == 64 / 0x40)
// ============================================================================

struct RParticle
{
    bool   alive;
    int    parttype;
    int    age;
    int    lifetime;
    float  x;
    float  y;
    float  xold;
    float  yold;
    float  speed;
    float  dir;
    float  ang;
    TColor color;
    float  alpha;
    float  size;
    int    spritestart;
    int    ran;
};

// ============================================================================
// DynamicArrayOfRParticle (Files/Particle/Particle_Structs.h:152, sizeof == 8)
// ============================================================================

struct DynamicArrayOfRParticle
{
    int         length;
    RParticle** arr;
};

// ============================================================================
// RParticleSystem (Files/Particle/Particle_Structs.h:158, sizeof == 56 / 0x38)
// ============================================================================

struct RParticleSystem
{
    DynamicArrayOfRParticle particles;
    int                     pcount;
    DynamicArrayOfREmitter  emitters;
    int                     ecount;
    bool                    oldtonew;
    float                   depth;
    float                   xdraw;
    float                   ydraw;
    bool                    automaticupdate;
    bool                    automaticdraw;
    int                     m_elementID;
    int                     m_origLayerID;
    bool                    m_volatile;
};

// ============================================================================
// DynamicArrayOfRParticleSystem (Files/Particle/Particle_Structs.h:178, sizeof == 8)
// ============================================================================

struct DynamicArrayOfRParticleSystem
{
    int               length;
    RParticleSystem** arr;
};

#endif // __PARTICLE_STRUCTS_H__
