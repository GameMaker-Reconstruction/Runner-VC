// ============================================================================
// Files/Function/Function_Particles.cpp
// Built-in GML function bindings for particle types, particle systems,
// particle emitters, and built-in simple effects, plus their registration
// entry point InitParticlesFunctions().
// ============================================================================

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/Particle/Particle_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Layers.h"

extern bool g_isZeus;

// ============================================================================
// Particle type GML functions
// ============================================================================

void F_PartTypeCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)ParticleType_Create();
}

void F_PartTypeDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    ParticleType_Destroy(ind);
}

void F_PartTypeExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int ind     = YYGetInt32(arg, 0);
    Result.val  = (double)ParticleType_Exists(ind);
}

void F_PartTypeClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    ParticleType_Clear(ind);
}

void F_PartTypeShape(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind   = YYGetInt32(arg, 0);
    int shape = YYGetInt32(arg, 1);
    ParticleType_Shape(ind, shape);
}

void F_PartTypeSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int  ind     = YYGetInt32(arg, 0);
    int  sprite  = YYGetInt32(arg, 1);
    bool anim    = YYGetBool(arg, 2);
    bool stretch = YYGetBool(arg, 3);
    bool rand    = YYGetBool(arg, 4);
    ParticleType_Sprite(ind, sprite, anim, stretch, rand);
}

void F_PartTypeSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind      = YYGetInt32(arg, 0);
    float sizemin  = YYGetFloat(arg, 1);
    float sizemax  = YYGetFloat(arg, 2);
    float sizeincr = YYGetFloat(arg, 3);
    float sizerand = YYGetFloat(arg, 4);
    ParticleType_Size(ind, sizemin, sizemax, sizeincr, sizerand);
}

void F_PartTypeScale(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind    = YYGetInt32(arg, 0);
    float xscale = YYGetFloat(arg, 1);
    float yscale = YYGetFloat(arg, 2);
    ParticleType_Scale(ind, xscale, yscale);
}

void F_PartTypeLife(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind     = YYGetInt32(arg, 0);
    int lifemin = YYGetInt32(arg, 1);
    int lifemax = YYGetInt32(arg, 2);
    ParticleType_Life(ind, lifemin, lifemax);
}

void F_PartTypeStep(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind        = YYGetInt32(arg, 0);
    int stepnumber = YYGetInt32(arg, 1);
    int steptype   = YYGetInt32(arg, 2);
    ParticleType_Step(ind, stepnumber, steptype);
}

void F_PartTypeDeath(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind         = YYGetInt32(arg, 0);
    int deathnumber = YYGetInt32(arg, 1);
    int deathtype   = YYGetInt32(arg, 2);
    ParticleType_Death(ind, deathnumber, deathtype);
}

void F_PartTypeSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind    = YYGetInt32(arg, 0);
    float spmin  = YYGetFloat(arg, 1);
    float spmax  = YYGetFloat(arg, 2);
    float spincr = YYGetFloat(arg, 3);
    float sprand = YYGetFloat(arg, 4);
    ParticleType_Speed(ind, spmin, spmax, spincr, sprand);
}

void F_PartTypeDirection(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind     = YYGetInt32(arg, 0);
    float dirmin  = YYGetFloat(arg, 1);
    float dirmax  = YYGetFloat(arg, 2);
    float dirincr = YYGetFloat(arg, 3);
    float dirrand = YYGetFloat(arg, 4);
    ParticleType_Direction(ind, dirmin, dirmax, dirincr, dirrand);
}

void F_PartTypeOrientation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind     = YYGetInt32(arg, 0);
    float angmin  = YYGetFloat(arg, 1);
    float angmax  = YYGetFloat(arg, 2);
    float angincr = YYGetFloat(arg, 3);
    float angrand = YYGetFloat(arg, 4);
    bool  angdir  = YYGetBool(arg, 5);
    ParticleType_Orientation(ind, angmin, angmax, angincr, angrand, angdir);
}

void F_PartTypeGravity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind     = YYGetInt32(arg, 0);
    float grav    = YYGetFloat(arg, 1);
    float gravdir = YYGetFloat(arg, 2);
    ParticleType_Gravity(ind, grav, gravdir);
}

void F_PartTypeColorMix(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    ind  = YYGetInt32(arg, 0);
    TColor col1 = (TColor)YYGetInt32(arg, 1);
    TColor col2 = (TColor)YYGetInt32(arg, 2);
    ParticleType_Color_Mix(ind, col1, col2);
}

void F_PartTypeColorRGB(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind  = YYGetInt32(arg, 0);
    int rmin = YYGetInt32(arg, 1);
    int rmax = YYGetInt32(arg, 2);
    int gmin = YYGetInt32(arg, 3);
    int gmax = YYGetInt32(arg, 4);
    int bmin = YYGetInt32(arg, 5);
    int bmax = YYGetInt32(arg, 6);
    ParticleType_Color_RGB(ind, rmin, rmax, gmin, gmax, bmin, bmax);
}

void F_PartTypeColorHSV(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind  = YYGetInt32(arg, 0);
    int hmin = YYGetInt32(arg, 1);
    int hmax = YYGetInt32(arg, 2);
    int smin = YYGetInt32(arg, 3);
    int smax = YYGetInt32(arg, 4);
    int vmin = YYGetInt32(arg, 5);
    int vmax = YYGetInt32(arg, 6);
    ParticleType_Color_HSV(ind, hmin, hmax, smin, smax, vmin, vmax);
}

void F_PartTypeColor1(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    ind      = YYGetInt32(arg, 0);
    TColor colstart = (TColor)YYGetInt32(arg, 1);
    ParticleType_Color1(ind, colstart);
}

void F_PartTypeColor2(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    ind      = YYGetInt32(arg, 0);
    TColor colstart = (TColor)YYGetInt32(arg, 1);
    TColor colend   = (TColor)YYGetInt32(arg, 2);
    ParticleType_Color2(ind, colstart, colend);
}

void F_PartTypeColor3(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    ind       = YYGetInt32(arg, 0);
    TColor colstart  = (TColor)YYGetInt32(arg, 1);
    TColor colmiddle = (TColor)YYGetInt32(arg, 2);
    TColor colend    = (TColor)YYGetInt32(arg, 3);
    ParticleType_Color3(ind, colstart, colmiddle, colend);
}

void F_PartTypeAlpha1(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind        = YYGetInt32(arg, 0);
    float alphastart = YYGetFloat(arg, 1);
    ParticleType_Alpha1(ind, alphastart);
}

void F_PartTypeAlpha2(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind        = YYGetInt32(arg, 0);
    float alphastart = YYGetFloat(arg, 1);
    float alphaend   = YYGetFloat(arg, 2);
    ParticleType_Alpha2(ind, alphastart, alphaend);
}

void F_PartTypeAlpha3(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ind         = YYGetInt32(arg, 0);
    float alphastart  = YYGetFloat(arg, 1);
    float alphamiddle = YYGetFloat(arg, 2);
    float alphaend    = YYGetFloat(arg, 3);
    ParticleType_Alpha3(ind, alphastart, alphamiddle, alphaend);
}

void F_PartTypeBlend(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int  ind      = YYGetInt32(arg, 0);
    bool additive = YYGetBool(arg, 1);
    ParticleType_Blend(ind, additive);
}

// ============================================================================
// Particle system GML functions
// ============================================================================

void F_PartSystemCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)ParticleSystem_Create(-1, true);
}

void F_PartSystemCreateLayer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind  = VALUE_REAL;
    CRoom* pRoom = CLayerManager::GetTargetRoomObj();

    CLayer* pLayer = NULL;
    if (KIND_RValue(&arg[0]) == VALUE_STRING)
    {
        const char* pName = YYGetString(arg, 0);
        pLayer            = CLayerManager::GetLayerFromName(pRoom, pName);
    }
    else
    {
        int layerID = YYGetInt32(arg, 0);
        pLayer      = CLayerManager::GetLayerFromID(pRoom, layerID);
    }

    if (pLayer != NULL)
    {
        bool persistent = false;
        if (argc >= 2)
        {
            persistent = YYGetBool(arg, 1);
        }
        Result.val = (double)ParticleSystem_Create(pLayer->m_id, persistent);
    }
    else
    {
        Result.val = -1.0;
    }
}

void F_PartSystemGetLayer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int ps      = YYGetInt32(arg, 0);
    Result.val  = (double)ParticleSystem_GetLayer(ps);
}

void F_PartSystemLayer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    CRoom*  pRoom  = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = NULL;
    if (KIND_RValue(&arg[1]) == VALUE_STRING)
    {
        const char* pName = YYGetString(arg, 1);
        pLayer            = CLayerManager::GetLayerFromName(pRoom, pName);
    }
    else
    {
        int layerID = YYGetInt32(arg, 1);
        pLayer      = CLayerManager::GetLayerFromID(pRoom, layerID);
    }

    if (pLayer != NULL)
    {
        int ps = YYGetInt32(arg, 0);
        ParticleSystem_Layer(ps, pLayer->m_id);
    }
}

void F_PartSystemDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps = YYGetInt32(arg, 0);
    ParticleSystem_Destroy(ps);
}

void F_PartSystemExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int ps      = YYGetInt32(arg, 0);
    Result.val  = (double)ParticleSystem_Exists(ps);
}

void F_PartSystemClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps = YYGetInt32(arg, 0);
    ParticleSystem_Clear(ps);
}

void F_PartSystemDrawOrder(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int  ps       = YYGetInt32(arg, 0);
    bool oldtonew = YYGetBool(arg, 1);
    ParticleSystem_DrawOrder(ps, oldtonew);
}

void F_PartSystemDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ps    = YYGetInt32(arg, 0);
    float depth = YYGetFloat(arg, 1);
    ParticleSystem_Depth(ps, depth);
}

void F_PartSystemPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ps = YYGetInt32(arg, 0);
    float x  = YYGetFloat(arg, 1);
    float y  = YYGetFloat(arg, 2);
    ParticleSystem_Position(ps, x, y);
}

void F_PartSystemAutomaticUpdate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int  ps        = YYGetInt32(arg, 0);
    bool automatic = YYGetBool(arg, 1);
    ParticleSystem_AutomaticUpdate(ps, automatic);
}

void F_PartSystemAutomaticDraw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int  ps        = YYGetInt32(arg, 0);
    bool automatic = YYGetBool(arg, 1);
    ParticleSystem_AutomaticDraw(ps, automatic);
}

void F_PartSystemUpdate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps = YYGetInt32(arg, 0);
    ParticleSystem_Update(ps);
}

void F_PartSystemDrawIt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps = YYGetInt32(arg, 0);
    ParticleSystem_Draw(ps);
}

// ============================================================================
// Particle instance GML functions
// ============================================================================

void F_PartParticlesCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ps       = YYGetInt32(arg, 0);
    float x        = YYGetFloat(arg, 1);
    float y        = YYGetFloat(arg, 2);
    int   parttype = YYGetInt32(arg, 3);
    int   numb     = YYGetInt32(arg, 4);
    ParticleSystem_Particles_Create(ps, x, y, parttype, numb);
}

void F_PartParticlesCreateColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    ps       = YYGetInt32(arg, 0);
    float  x        = YYGetFloat(arg, 1);
    float  y        = YYGetFloat(arg, 2);
    int    parttype = YYGetInt32(arg, 3);
    TColor col      = (TColor)YYGetInt32(arg, 4);
    int    numb     = YYGetInt32(arg, 5);
    ParticleSystem_Particles_Create_Color(ps, x, y, parttype, col, numb);
}

void F_PartParticlesClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps = YYGetInt32(arg, 0);
    ParticleSystem_Particles_Clear(ps);
}

void F_PartParticlesCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int ps      = YYGetInt32(arg, 0);
    Result.val  = (double)ParticleSystem_Particles_Count(ps);
}

// ============================================================================
// Particle emitter GML functions
// ============================================================================

void F_PartEmitterCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int ps      = YYGetInt32(arg, 0);
    Result.val  = (double)ParticleSystem_Emitter_Create(ps);
}

void F_PartEmitterDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps  = YYGetInt32(arg, 0);
    int ind = YYGetInt32(arg, 1);
    ParticleSystem_Emitter_Destroy(ps, ind);
}

void F_PartEmitterDestroyAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps = YYGetInt32(arg, 0);
    ParticleSystem_Emitter_DestroyAll(ps);
}

void F_PartEmitterExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int ps      = YYGetInt32(arg, 0);
    int ind     = YYGetInt32(arg, 1);
    Result.val  = (double)ParticleSystem_Emitter_Exists(ps, ind);
}

void F_PartEmitterClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps  = YYGetInt32(arg, 0);
    int ind = YYGetInt32(arg, 1);
    ParticleSystem_Emitter_Clear(ps, ind);
}

void F_PartEmitterRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   ps       = YYGetInt32(arg, 0);
    int   ind      = YYGetInt32(arg, 1);
    float xmin     = YYGetFloat(arg, 2);
    float xmax     = YYGetFloat(arg, 3);
    float ymin     = YYGetFloat(arg, 4);
    float ymax     = YYGetFloat(arg, 5);
    int   shape    = YYGetInt32(arg, 6);
    int   posdistr = YYGetInt32(arg, 7);
    ParticleSystem_Emitter_Region(ps, ind, xmin, xmax, ymin, ymax, shape, posdistr);
}

void F_PartEmitterBurst(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps    = YYGetInt32(arg, 0);
    int ind   = YYGetInt32(arg, 1);
    int ptype = YYGetInt32(arg, 2);
    int numb  = YYGetInt32(arg, 3);
    ParticleSystem_Emitter_Burst(ps, ind, ptype, numb);
}

void F_PartEmitterStream(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ps    = YYGetInt32(arg, 0);
    int ind   = YYGetInt32(arg, 1);
    int ptype = YYGetInt32(arg, 2);
    int numb  = YYGetInt32(arg, 3);
    ParticleSystem_Emitter_Stream(ps, ind, ptype, numb);
}

// ============================================================================
// Built-in simple particle effect GML functions
// ============================================================================

void F_EffectCreateBelow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    kind = YYGetInt32(arg, 0);
    float  x    = YYGetFloat(arg, 1);
    float  y    = YYGetFloat(arg, 2);
    int    size = YYGetInt32(arg, 3);
    TColor col  = (TColor)YYGetInt32(arg, 4);
    Effect_Create(true, kind, x, y, size, col);
}

void F_EffectCreateAbove(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int    kind = YYGetInt32(arg, 0);
    float  x    = YYGetFloat(arg, 1);
    float  y    = YYGetFloat(arg, 2);
    int    size = YYGetInt32(arg, 3);
    TColor col  = (TColor)YYGetInt32(arg, 4);
    Effect_Create(false, kind, x, y, size, col);
}

void F_EffectClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Effect_Clear();
}

// ============================================================================
// GML particle function registration
// ============================================================================

void InitParticlesFunctions()
{
    Function_Add("part_type_create", F_PartTypeCreate, 0, true);
    Function_Add("part_type_destroy", F_PartTypeDestroy, 1, true);
    Function_Add("part_type_exists", F_PartTypeExists, 1, true);
    Function_Add("part_type_clear", F_PartTypeClear, 1, true);
    Function_Add("part_type_shape", F_PartTypeShape, 2, true);
    Function_Add("part_type_sprite", F_PartTypeSprite, 5, true);
    Function_Add("part_type_size", F_PartTypeSize, 5, true);
    Function_Add("part_type_scale", F_PartTypeScale, 3, true);
    Function_Add("part_type_life", F_PartTypeLife, 3, true);
    Function_Add("part_type_step", F_PartTypeStep, 3, true);
    Function_Add("part_type_death", F_PartTypeDeath, 3, true);
    Function_Add("part_type_speed", F_PartTypeSpeed, 5, true);
    Function_Add("part_type_direction", F_PartTypeDirection, 5, true);
    Function_Add("part_type_orientation", F_PartTypeOrientation, 6, true);
    Function_Add("part_type_gravity", F_PartTypeGravity, 3, true);
    Function_Add("part_type_color_mix", F_PartTypeColorMix, 3, true);
    Function_Add("part_type_color_rgb", F_PartTypeColorRGB, 7, true);
    Function_Add("part_type_color_hsv", F_PartTypeColorHSV, 7, true);
    Function_Add("part_type_color1", F_PartTypeColor1, 2, true);
    Function_Add("part_type_color2", F_PartTypeColor2, 3, true);
    Function_Add("part_type_color3", F_PartTypeColor3, 4, true);
    Function_Add("part_type_color", F_PartTypeColor3, 4, true);
    Function_Add("part_type_colour_mix", F_PartTypeColorMix, 3, true);
    Function_Add("part_type_colour_rgb", F_PartTypeColorRGB, 7, true);
    Function_Add("part_type_colour_hsv", F_PartTypeColorHSV, 7, true);
    Function_Add("part_type_colour1", F_PartTypeColor1, 2, true);
    Function_Add("part_type_colour2", F_PartTypeColor2, 3, true);
    Function_Add("part_type_colour3", F_PartTypeColor3, 4, true);
    Function_Add("part_type_colour", F_PartTypeColor3, 4, true);
    Function_Add("part_type_alpha1", F_PartTypeAlpha1, 2, true);
    Function_Add("part_type_alpha2", F_PartTypeAlpha2, 3, true);
    Function_Add("part_type_alpha3", F_PartTypeAlpha3, 4, true);
    Function_Add("part_type_alpha", F_PartTypeAlpha3, 4, true);
    Function_Add("part_type_blend", F_PartTypeBlend, 2, true);

    Function_Add("part_system_create", F_PartSystemCreate, 0, true);
    Function_Add("part_system_destroy", F_PartSystemDestroy, 1, true);
    Function_Add("part_system_exists", F_PartSystemExists, 1, true);
    Function_Add("part_system_clear", F_PartSystemClear, 1, true);
    Function_Add("part_system_draw_order", F_PartSystemDrawOrder, 2, true);
    Function_Add("part_system_depth", F_PartSystemDepth, 2, true);
    Function_Add("part_system_position", F_PartSystemPosition, 3, true);
    Function_Add("part_system_automatic_update", F_PartSystemAutomaticUpdate, 2, true);
    Function_Add("part_system_automatic_draw", F_PartSystemAutomaticDraw, 2, true);
    Function_Add("part_system_update", F_PartSystemUpdate, 1, true);
    Function_Add("part_system_drawit", F_PartSystemDrawIt, 1, true);
    if (g_isZeus)
    {
        Function_Add("part_system_create_layer", F_PartSystemCreateLayer, 2, true);
        Function_Add("part_system_get_layer", F_PartSystemGetLayer, 1, true);
        Function_Add("part_system_layer", F_PartSystemLayer, 2, true);
    }

    Function_Add("part_particles_create", F_PartParticlesCreate, 5, true);
    Function_Add("part_particles_create_color", F_PartParticlesCreateColor, 6, true);
    Function_Add("part_particles_create_colour", F_PartParticlesCreateColor, 6, true);
    Function_Add("part_particles_clear", F_PartParticlesClear, 1, true);
    Function_Add("part_particles_count", F_PartParticlesCount, 1, true);

    Function_Add("part_emitter_create", F_PartEmitterCreate, 1, true);
    Function_Add("part_emitter_destroy", F_PartEmitterDestroy, 2, true);
    Function_Add("part_emitter_destroy_all", F_PartEmitterDestroyAll, 1, true);
    Function_Add("part_emitter_exists", F_PartEmitterExists, 2, true);
    Function_Add("part_emitter_clear", F_PartEmitterClear, 2, true);
    Function_Add("part_emitter_region", F_PartEmitterRegion, 8, true);
    Function_Add("part_emitter_burst", F_PartEmitterBurst, 4, true);
    Function_Add("part_emitter_stream", F_PartEmitterStream, 4, true);

    Function_Add("effect_create_below", F_EffectCreateBelow, 5, true);
    Function_Add("effect_create_above", F_EffectCreateAbove, 5, true);
    Function_Add("effect_clear", F_EffectClear, 0, true);
}
