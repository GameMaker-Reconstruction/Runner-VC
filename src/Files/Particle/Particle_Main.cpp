// ============================================================================
// Files/Particle/Particle_Main.cpp
// Implements the full GameMaker particle engine:
//   - Random distribution helpers and polar/Cartesian vector conversions
//   - Particle type creation, configuration, clearing, and destruction
//   - Particle emitter lifecycle, region/shape sampling, burst, and stream
//   - Particle system lifecycle, layer integration, depth queries, simulation
//     (life, motion, shape), and hardware-accelerated / embedded-image drawing
//   - Embedded particle image lookup, RomDisk texture loading, and teardown
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Base/VCL.h"
#include "Files/Code/Code_Error.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Layers.h"
#include "Files/Run/Run_Global.h"
#include "Files/Runner/YYFile.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Particle/Particle_Structs.h"
#include "Files/Particle/Particle_Main.h"


#include "Files/Debug/Debug_Profile.h"
#include "Files/Debug/Profiler.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/VertexFormats.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Platform/RomDisk.h"
#include "Files/Support/Support_Color.h"


// ============================================================================
// Global particle state (Particle_Main.cpp:51-65)
// ============================================================================

void*                         g_pFlatTexture = NULL;
void*                         g_MouseCursor[16];
void*                         g_ParticleTextures[16];
EmbeddedImage*                g_ParticleImages[PART_SPRITE_NUMB];
SDynamicArrayOfRParticleType  parttypes;
int                           ptcount = 0;
DynamicArrayOfRParticleSystem partsystems;
int                           pscount = 0;

// ============================================================================
// MyRandom (Particle_Main.cpp:85)
// ============================================================================

float MyRandom(float minval, float maxval, int distr)
{
    if (maxval - minval <= 0.0f)
    {
        return minval;
    }

    if (distr == PART_EDISTR_INVGAUSSIAN)
    {
        float x;
        do
        {
            x = (float)((fYYRandom(1.0) - 0.5) * 6.0);
        } while (exp((double)((x * x) * -0.5f)) <= fYYRandom(1.0));

        if (x < 0.0f)
        {
            x += 6.0f;
        }
        return minval + (maxval - minval) * (x / 6.0f);
    }
    else if (distr == PART_EDISTR_GAUSSIAN)
    {
        float x;
        do
        {
            x = (float)((fYYRandom(1.0) - 0.5) * 6.0);
        } while (exp((double)((x * x) * -0.5f)) <= fYYRandom(1.0));

        return minval + (maxval - minval) * ((x + 3.0f) / 6.0f);
    }
    else
    {
        return (float)((double)(maxval - minval) * fYYRandom(1.0) + (double)minval);
    }
}

// ============================================================================
// Vector_To_Direction (Particle_Main.cpp:143)
// ============================================================================

void Vector_To_Direction(float h, float v, float* dir, float* sp)
{
    float d;
    if (h == 0.0f)
    {
        if (v <= 0.0f)
        {
            d = 90.0f;
        }
        else
        {
            d = 270.0f;
        }
    }
    else
    {
        float deg = (atan2f(v, h) * 180.0f) / 3.1415927f;
        if (deg <= 0.0f)
        {
            d = -deg;
        }
        else
        {
            d = 360.0f - deg;
        }
    }
    *dir = d - (float)(int)floorf(d / 360.0f) * 360.0f;
    *sp  = sqrtf(v * v + h * h);
}

// ============================================================================
// Direction_To_Vector (Particle_Main.cpp:185)
// ============================================================================

void Direction_To_Vector(float dir, float sp, float* h, float* v)
{
    float rad = (dir * 3.1415927f) / 180.0f;
    *h = cosf(rad) * sp;
    *v = -(sinf(rad) * sp);
}

// ============================================================================
// Compute_Color (Particle_Main.cpp:261)
// ============================================================================

void Compute_Color(RParticle& part)
{
    SParticleType* pt = parttypes.arr[part.parttype];
    if (part.age <= 0 || part.lifetime <= 0)
    {
        switch (pt->colmode)
        {
        case COLMODE_ONE:
        case COLMODE_TWO:
        case COLMODE_THREE:
            part.color = pt->colpar[0];
            break;

        case COLMODE_RGB:
        {
            float rmin = (float)pt->colpar[0];
            float rmax = (float)pt->colpar[1];
            float r    = (rmax - rmin > 0.0f) ? (float)((double)(rmax - rmin) * fYYRandom(1.0) + (double)rmin) : rmin;

            float gmin = (float)pt->colpar[2];
            float gmax = (float)pt->colpar[3];
            float g    = (gmax - gmin > 0.0f) ? (float)((double)(gmax - gmin) * fYYRandom(1.0) + (double)gmin) : gmin;

            float bmin = (float)pt->colpar[4];
            float bmax = (float)pt->colpar[5];
            float b    = (bmax - bmin > 0.0f) ? (float)((double)(bmax - bmin) * fYYRandom(1.0) + (double)bmin) : bmin;

            TRGB rgb   = Color_RGB((int)r, (int)g, (int)b);
            part.color = Color_RGBToColor(rgb);
            break;
        }

        case COLMODE_HSV:
        {
            float hmin = (float)pt->colpar[0];
            float hmax = (float)pt->colpar[1];
            float h    = (hmax - hmin > 0.0f) ? (float)((double)(hmax - hmin) * fYYRandom(1.0) + (double)hmin) : hmin;

            float smin = (float)pt->colpar[2];
            float smax = (float)pt->colpar[3];
            float s    = (smax - smin > 0.0f) ? (float)((double)(smax - smin) * fYYRandom(1.0) + (double)smin) : smin;

            float vmin = (float)pt->colpar[4];
            float vmax = (float)pt->colpar[5];
            float v    = (vmax - vmin > 0.0f) ? (float)((double)(vmax - vmin) * fYYRandom(1.0) + (double)vmin) : vmin;

            THSV hsv   = Color_HSV((int)h, (int)s, (int)v);
            part.color = Color_HSVToColor(hsv);
            break;
        }

        case COLMODE_MIX:
            part.color = Color_Merge(pt->colpar[0], pt->colpar[1], (float)fYYRandom(1.0));
            break;

        default:
            break;
        }
    }
    else
    {
        if (pt->colmode == COLMODE_THREE)
        {
            float t = fminf(2.0f, (float)(part.age * 2) / (float)part.lifetime);
            if (t >= 1.0f)
            {
                part.color = Color_Merge(pt->colpar[1], pt->colpar[2], t - 1.0f);
            }
            else
            {
                part.color = Color_Merge(pt->colpar[0], pt->colpar[1], t);
            }
        }
        else if (pt->colmode == COLMODE_TWO)
        {
            float t = fminf(1.0f, (float)part.age / (float)part.lifetime);
            part.color = Color_Merge(pt->colpar[0], pt->colpar[1], t);
        }
    }
}

// ============================================================================
// CreateParticle (Particle_Main.cpp:365)
// ============================================================================

void CreateParticle(float x, float y, int parttype, RParticle& Result)
{
    if (parttype < 0 || parttype >= ptcount || parttypes.arr[parttype] == NULL)
    {
        return;
    }

    SParticleType* pt = parttypes.arr[parttype];
    Result.alive    = true;
    Result.parttype = parttype;
    Result.x        = x;
    Result.y        = y;
    Result.xold     = x;
    Result.yold     = y;

    float sp = pt->spmin;
    if (pt->spmax - sp > 0.0f)
    {
        sp = (float)((double)(pt->spmax - sp) * fYYRandom(1.0) + (double)sp);
    }
    Result.speed = sp;

    float dir = pt->dirmin;
    if (pt->dirmax - dir > 0.0f)
    {
        dir = (float)((double)(pt->dirmax - dir) * fYYRandom(1.0) + (double)dir);
    }
    Result.dir = dir;

    float ang = pt->angmin;
    if (pt->angmax - ang > 0.0f)
    {
        ang = (float)((double)(pt->angmax - ang) * fYYRandom(1.0) + (double)ang);
    }
    Result.ang = ang;

    float life = (float)pt->lifemin;
    if ((float)pt->lifemax - life > 0.0f)
    {
        life = (float)((double)((float)pt->lifemax - life) * fYYRandom(1.0) + (double)life);
    }
    Result.lifetime = (int)life;
    Result.age      = 0;

    Compute_Color(Result);
    Result.alpha = pt->alphastart;

    float sz = pt->sizemin;
    if (pt->sizemax - sz > 0.0f)
    {
        sz = (float)((double)(pt->sizemax - sz) * fYYRandom(1.0) + (double)sz);
    }
    Result.size = sz;

    if (pt->spriterandom)
    {
        Result.spritestart = (int)YYRandom(10000);
    }
    else
    {
        Result.spritestart = 0;
    }
    Result.ran = (int)YYRandom(100000);
}

// ============================================================================
// ParticleType_* API (Particle_Main.cpp:424-1041)
// ============================================================================

bool ParticleType_Exists(int ind)
{
    if (ind >= 0 && ind < ptcount)
    {
        return (parttypes.arr[ind] != NULL);
    }
    return false;
}

int ParticleType_Create()
{
    int ind = 0;
    while (ind < ptcount && parttypes.arr[ind] != NULL)
    {
        ++ind;
    }

    if (ind == ptcount)
    {
        ++ptcount;
        MemoryManager::SetLength((void**)&parttypes.arr, (size_t)ptcount * sizeof(SParticleType*), __FILE__, __LINE__);
        parttypes.length = ptcount;
    }

    parttypes.arr[ind] = (SParticleType*)MemoryManager::Alloc(sizeof(SParticleType), __FILE__, __LINE__, true);
    ParticleType_Clear(ind);
    return ind;
}

void ParticleType_Clear(int ind)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->sprite        = -1;
    pt->spriteanim    = true;
    pt->spritestretch = false;
    pt->spriterandom  = false;
    pt->shape         = 0;
    pt->sizemin       = 1.0f;
    pt->sizemax       = 1.0f;
    pt->sizeincr      = 0.0f;
    pt->sizerand      = 0.0f;
    pt->xscale        = 1.0f;
    pt->yscale        = 1.0f;
    pt->lifemin       = 100;
    pt->lifemax       = 100;
    pt->deathnumber   = 0;
    pt->deathtype     = 0;
    pt->stepnumber    = 0;
    pt->steptype      = 0;
    pt->spmax         = 0.0f;
    pt->spmin         = 0.0f;
    pt->sprand        = 0.0f;
    pt->spincr        = 0.0f;
    pt->dirmax        = 0.0f;
    pt->dirmin        = 0.0f;
    pt->dirrand       = 0.0f;
    pt->dirincr       = 0.0f;
    pt->grav          = 0.0f;
    pt->angmax        = 0.0f;
    pt->angmin        = 0.0f;
    pt->angrand       = 0.0f;
    pt->angincr       = 0.0f;
    pt->angdir        = false;
    pt->gravdir       = 270.0f;
    pt->colmode       = COLMODE_ONE;
    pt->colpar[0]     = clWhite;
    pt->colpar[1]     = clWhite;
    pt->colpar[2]     = clWhite;
    pt->alphastart    = 1.0f;
    pt->alphamiddle   = 1.0f;
    pt->alphaend      = 1.0f;
}

void ParticleType_Destroy(int ind)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    ParticleType_Clear(ind);
    MemoryManager::Free(parttypes.arr[ind]);
    parttypes.arr[ind] = NULL;
}

void ParticleType_DestroyAll()
{
    if (parttypes.arr != NULL)
    {
        for (int i = 0; i < parttypes.length; ++i)
        {
            MemoryManager::Free(parttypes.arr[i]);
            parttypes.arr[i] = NULL;
        }
        MemoryManager::Free(parttypes.arr);
        parttypes.arr = NULL;
        ptcount       = 0;
        types_created = false;
    }
}

void ParticleType_Shape(int ind, int shape)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->shape  = shape;
    pt->sprite = -1;
}

void ParticleType_Sprite(int ind, int sprite, bool anim, bool stretch, bool rand)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->sprite        = sprite;
    pt->spriteanim    = anim;
    pt->spritestretch = stretch;
    pt->spriterandom  = rand;
}

void ParticleType_Size(int ind, float sizemin, float sizemax, float sizeincr, float sizerand)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->sizemin  = sizemin;
    pt->sizemax  = sizemax;
    pt->sizeincr = sizeincr;
    pt->sizerand = sizerand;
}

void ParticleType_Scale(int ind, float xscale, float yscale)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->xscale = xscale;
    pt->yscale = yscale;
}

void ParticleType_Life(int ind, int lifemin, int lifemax)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->lifemin = lifemin;
    pt->lifemax = lifemax;
}

void ParticleType_Step(int ind, int stepnumber, int steptype)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->stepnumber = stepnumber;
    pt->steptype   = steptype;
}

void ParticleType_Death(int ind, int deathnumber, int deathtype)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->deathnumber = deathnumber;
    pt->deathtype   = deathtype;
}

void ParticleType_Speed(int ind, float spmin, float spmax, float spincr, float sprand)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->spmin  = spmin;
    pt->spmax  = spmax;
    pt->spincr = spincr;
    pt->sprand = sprand;
}

void ParticleType_Direction(int ind, float dirmin, float dirmax, float dirincr, float dirrand)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->dirmin  = dirmin;
    pt->dirmax  = dirmax;
    pt->dirincr = dirincr;
    pt->dirrand = dirrand;
}

void ParticleType_Orientation(int ind, float angmin, float angmax, float angincr, float angrand, bool angdir)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->angmin  = angmin;
    pt->angmax  = angmax;
    pt->angincr = angincr;
    pt->angrand = angrand;
    pt->angdir  = angdir;
}

void ParticleType_Gravity(int ind, float grav, float gravdir)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->grav    = grav;
    pt->gravdir = gravdir;
}

void ParticleType_Color_RGB(int ind, int rmin, int rmax, int gmin, int gmax, int bmin, int bmax)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->colmode   = COLMODE_RGB;
    pt->colpar[0] = (unsigned int)rmin;
    pt->colpar[1] = (unsigned int)rmax;
    pt->colpar[2] = (unsigned int)gmin;
    pt->colpar[3] = (unsigned int)gmax;
    pt->colpar[4] = (unsigned int)bmin;
    pt->colpar[5] = (unsigned int)bmax;
}

void ParticleType_Color_Mix(int ind, TColor col1, TColor col2)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->colmode   = COLMODE_MIX;
    pt->colpar[0] = col1;
    pt->colpar[1] = col2;
}

void ParticleType_Color_HSV(int ind, int hmin, int hmax, int smin, int smax, int vmin, int vmax)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->colmode   = COLMODE_HSV;
    pt->colpar[0] = (unsigned int)hmin;
    pt->colpar[1] = (unsigned int)hmax;
    pt->colpar[2] = (unsigned int)smin;
    pt->colpar[3] = (unsigned int)smax;
    pt->colpar[4] = (unsigned int)vmin;
    pt->colpar[5] = (unsigned int)vmax;
}

void ParticleType_Color1(int ind, TColor colstart)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->colmode   = COLMODE_ONE;
    pt->colpar[0] = colstart;
}

void ParticleType_Color2(int ind, TColor colstart, TColor colend)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->colmode   = COLMODE_TWO;
    pt->colpar[0] = colstart;
    pt->colpar[1] = colend;
}

void ParticleType_Color3(int ind, TColor colstart, TColor colmiddle, TColor colend)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->colmode   = COLMODE_THREE;
    pt->colpar[0] = colstart;
    pt->colpar[1] = colmiddle;
    pt->colpar[2] = colend;
}

void ParticleType_Alpha1(int ind, float alphastart)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->alphastart  = alphastart;
    pt->alphamiddle = alphastart;
    pt->alphaend    = alphastart;
}

void ParticleType_Alpha2(int ind, float alphastart, float alphaend)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->alphastart  = alphastart;
    pt->alphamiddle = (alphastart + alphaend) * 0.5f;
    pt->alphaend    = alphaend;
}

void ParticleType_Alpha3(int ind, float alphastart, float alphamiddle, float alphaend)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    SParticleType* pt = parttypes.arr[ind];
    pt->alphastart  = alphastart;
    pt->alphamiddle = alphamiddle;
    pt->alphaend    = alphaend;
}

void ParticleType_Blend(int ind, bool additive)
{
    if (!ParticleType_Exists(ind))
    {
        return;
    }

    parttypes.arr[ind]->additiveblend = additive;
}

// ============================================================================
// ParticleSystem_Emitter_* API (Particle_Main.cpp:1058-1334)
// ============================================================================

bool ParticleSystem_Exists(int ps)
{
    if (ps >= 0 && ps < pscount)
    {
        return (partsystems.arr[ps] != NULL);
    }
    return false;
}

bool ParticleSystem_Emitter_Exists(int ps, int ind)
{
    if (!ParticleSystem_Exists(ps))
    {
        return false;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    if (ind >= 0 && ind < pSys->ecount)
    {
        return pSys->emitters.arr[ind]->created;
    }
    return false;
}

int ParticleSystem_Emitter_Create(int ps)
{
    if (!ParticleSystem_Exists(ps))
    {
        return -1;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    int ind = 0;
    while (ind < pSys->ecount && pSys->emitters.arr[ind]->created)
    {
        ++ind;
    }

    if (ind == pSys->ecount)
    {
        ++pSys->ecount;
        MemoryManager::SetLength((void**)&pSys->emitters.arr, (size_t)pSys->ecount * sizeof(SEmitter*), __FILE__, __LINE__);
        pSys->emitters.length = pSys->ecount;
    }

    pSys->emitters.arr[ind]          = new SEmitter();
    pSys->emitters.arr[ind]->created = true;
    ParticleSystem_Emitter_Clear(ps, ind);
    return ind;
}

void ParticleSystem_Emitter_Clear(int ps, int ind)
{
    if (!ParticleSystem_Emitter_Exists(ps, ind))
    {
        return;
    }

    SEmitter* pEmit = partsystems.arr[ps]->emitters.arr[ind];
    pEmit->xmin     = 0.0f;
    pEmit->xmax     = 0.0f;
    pEmit->ymin     = 0.0f;
    pEmit->ymax     = 0.0f;
    pEmit->posdistr = 0;
    pEmit->shape    = 0;
    pEmit->number   = 0;
    pEmit->parttype = 0;
}

void ParticleSystem_Emitter_Destroy(int ps, int ind)
{
    if (!ParticleSystem_Emitter_Exists(ps, ind))
    {
        return;
    }

    partsystems.arr[ps]->emitters.arr[ind]->created = false;
}

void ParticleSystem_Emitter_DestroyAll(int ps)
{
    if (!ParticleSystem_Exists(ps))
    {
        return;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    for (int i = 0; i < pSys->emitters.length; ++i)
    {
        MemoryManager::Free(pSys->emitters.arr[i]);
        pSys->emitters.arr[i] = NULL;
    }
    MemoryManager::Free(pSys->emitters.arr);
    pSys->emitters.arr    = NULL;
    pSys->emitters.length = 0;
    pSys->ecount          = 0;
}

void ParticleSystem_Emitter_Region(int ps, int ind, float xmin, float xmax, float ymin, float ymax, int shape, int posdistr)
{
    if (!ParticleSystem_Emitter_Exists(ps, ind))
    {
        return;
    }

    SEmitter* pEmit = partsystems.arr[ps]->emitters.arr[ind];
    pEmit->xmin     = xmin;
    pEmit->xmax     = xmax;
    pEmit->ymin     = ymin;
    pEmit->ymax     = ymax;
    pEmit->shape    = shape;
    pEmit->posdistr = posdistr;
}

void ParticleSystem_Emitter_Burst(int ps, int ind, int ptype, int numb)
{
    if (!ParticleSystem_Emitter_Exists(ps, ind))
    {
        return;
    }

    if (numb < 0)
    {
        if (YYRandom(-numb) != 0)
        {
            return;
        }
        numb = 1;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    int needed = pSys->pcount + numb;
    if (pSys->particles.length <= needed)
    {
        MemoryManager::SetLength((void**)&pSys->particles.arr, (size_t)needed * sizeof(RParticle*), __FILE__, __LINE__);
        pSys->particles.length = pSys->pcount + numb;
    }

    SEmitter* pEmit = pSys->emitters.arr[ind];
    for (int i = 0; i < numb; ++i)
    {
        float rx;
        float ry;
        while (true)
        {
            rx = MyRandom(0.0f, 1.0f, pEmit->posdistr);
            ry = MyRandom(0.0f, 1.0f, pEmit->posdistr);

            if (pEmit->posdistr == PART_EDISTR_INVGAUSSIAN)
            {
                if (pEmit->shape == PART_ESHAPE_LINE)
                {
                    break;
                }
                if (fYYRandom(1.0) >= 0.5)
                {
                    ry = (float)fYYRandom(1.0);
                }
                else
                {
                    rx = (float)fYYRandom(1.0);
                }
            }

            if (pEmit->shape == PART_ESHAPE_ELLIPSE)
            {
                float dx = rx - 0.5f;
                float dy = ry - 0.5f;
                if (dx * dx + dy * dy <= 0.25f)
                {
                    break;
                }
            }
            else if (pEmit->shape == PART_ESHAPE_DIAMOND)
            {
                if (fabsf(rx - 0.5f) + fabsf(ry - 0.5f) <= 0.5f)
                {
                    break;
                }
            }
            else
            {
                break;
            }
        }

        float px = pEmit->xmin + rx * (pEmit->xmax - pEmit->xmin);
        float py;
        if (pEmit->shape == PART_ESHAPE_LINE)
        {
            py = pEmit->ymin + rx * (pEmit->ymax - pEmit->ymin);
        }
        else
        {
            py = pEmit->ymin + ry * (pEmit->ymax - pEmit->ymin);
        }
        ParticleSystem_Particles_Create(ps, px, py, ptype, 1);
    }
}

void ParticleSystem_Emitter_Stream(int ps, int ind, int ptype, int numb)
{
    if (!ParticleSystem_Exists(ps))
    {
        dbg_csol.Output("part_emitter_stream :: particle system does not exist!");
        return;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    if (ind < 0 || ind >= pSys->emitters.length)
    {
        dbg_csol.Output("part_emitter_stream :: specified emitter does not exist");
        return;
    }

    SEmitter* pEmit = pSys->emitters.arr[ind];
    pEmit->number   = numb;
    pEmit->parttype = ptype;
}

// ============================================================================
// ParticleSystem_Particles_* API (Particle_Main.cpp:1390-1497)
// ============================================================================

void ParticleSystem_Particles_Create(int ps, float x, float y, int parttype, int numb)
{
    if (!ParticleSystem_Exists(ps))
    {
        dbg_csol.Output("part_particles_create :: particle system does not exist!");
        return;
    }

    if (!ParticleType_Exists(parttype))
    {
        dbg_csol.Output("part_particles_create :: particle type does not exist!");
        return;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    for (int i = 0; i < numb; ++i)
    {
        if (pSys->particles.length <= pSys->pcount)
        {
            int newLen = pSys->pcount + 100;
            MemoryManager::SetLength((void**)&pSys->particles.arr, (size_t)newLen * sizeof(RParticle*), __FILE__, __LINE__);
            pSys->particles.length = pSys->pcount + 100;
        }

        int idx = pSys->pcount++;
        if (pSys->particles.arr[idx] != NULL)
        {
            MemoryManager::Free(pSys->particles.arr[idx]);
        }
        pSys->particles.arr[idx] = (RParticle*)MemoryManager::Alloc(sizeof(RParticle), __FILE__, __LINE__, true);
        CreateParticle(x, y, parttype, *pSys->particles.arr[pSys->pcount - 1]);
    }
}

void ParticleSystem_Particles_Create_Color(int ps, float x, float y, int parttype, TColor col, int numb)
{
    if (!ParticleSystem_Exists(ps))
    {
        dbg_csol.Output("part_particles_create :: particle system does not exist!");
        return;
    }

    if (!ParticleType_Exists(parttype))
    {
        dbg_csol.Output("part_particles_create :: particle type does not exist!");
        return;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    for (int i = 0; i < numb; ++i)
    {
        if (pSys->particles.length <= pSys->pcount)
        {
            int newLen = pSys->pcount + 100;
            MemoryManager::SetLength((void**)&pSys->particles.arr, (size_t)newLen * sizeof(RParticle*), __FILE__, __LINE__);
            pSys->particles.length = pSys->pcount + 100;
        }

        int idx = pSys->pcount++;
        if (pSys->particles.arr[idx] != NULL)
        {
            MemoryManager::Free(pSys->particles.arr[idx]);
        }
        pSys->particles.arr[idx] = (RParticle*)MemoryManager::Alloc(sizeof(RParticle), __FILE__, __LINE__, true);
        CreateParticle(x, y, parttype, *pSys->particles.arr[pSys->pcount - 1]);
        pSys->particles.arr[pSys->pcount - 1]->color = col;
    }
}

void ParticleSystem_Particles_Clear(int ps)
{
    if (!ParticleSystem_Exists(ps))
    {
        return;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    for (int i = 0; i < pSys->particles.length; ++i)
    {
        MemoryManager::Free(pSys->particles.arr[i]);
        pSys->particles.arr[i] = NULL;
    }
    MemoryManager::Free(pSys->particles.arr);
    pSys->particles.arr    = NULL;
    pSys->particles.length = 0;
    pSys->pcount           = 0;
}

int ParticleSystem_Particles_Count(int ps)
{
    if (ParticleSystem_Exists(ps))
    {
        return partsystems.arr[ps]->pcount;
    }
    return 0;
}

// ============================================================================
// ParticleSystem_* lifecycle & configuration (Particle_Main.cpp:1532-1877)
// ============================================================================

int ParticleSystem_Create(int _layerID, bool _persistent)
{
    CLayerParticleElement* pElem = NULL;
    if (g_isZeus)
    {
        if (_layerID == -1)
        {
            pElem = CLayerManager::GetNewParticleElement();
            CLayerManager::AddNewElementAtDepth(Run_Room, 0, pElem, true, true);
        }
        else
        {
            CRoom* pRoom = CLayerManager::GetTargetRoomObj();
            if (pRoom == NULL)
            {
                return -1;
            }
            CLayer* pLayer = CLayerManager::GetLayerFromID(pRoom, _layerID);
            if (pLayer == NULL)
            {
                return -1;
            }
            pElem = CLayerManager::GetNewParticleElement();
            if (pRoom == Run_Room)
            {
                if (CLayerManager::AddNewElement(pRoom, pLayer, pElem, true) == -1)
                {
                    CLayerManager::RemoveElement(pRoom, pElem->m_id, true, false);
                    return -1;
                }
            }
            else
            {
                CLayerManager::AddNewElementAtDepth(Run_Room, 0, pElem, true, true);
            }
        }

        if (pElem == NULL)
        {
            return -1;
        }
    }

    int ind = 0;
    while (ind < pscount && partsystems.arr[ind] != NULL)
    {
        ++ind;
    }

    if (ind == pscount)
    {
        ++pscount;
        MemoryManager::SetLength((void**)&partsystems.arr, (size_t)pscount * sizeof(RParticleSystem*), __FILE__, __LINE__);
        partsystems.length = pscount;
    }

    partsystems.arr[ind] = (RParticleSystem*)MemoryManager::Alloc(sizeof(RParticleSystem), __FILE__, __LINE__, true);
    if (g_isZeus)
    {
        partsystems.arr[ind]->m_elementID   = -1;
        partsystems.arr[ind]->m_origLayerID = -1;
    }

    ParticleSystem_Clear(ind);

    if (g_isZeus)
    {
        pElem->m_systemID                = ind;
        partsystems.arr[ind]->m_elementID = pElem->m_id;
        partsystems.arr[ind]->m_volatile  = !_persistent;
        if (_layerID != -1)
        {
            partsystems.arr[ind]->m_origLayerID = _layerID;
            partsystems.arr[ind]->depth         = (float)pElem->m_pLayer->m_depth;
        }
    }

    return ind;
}

void ParticleSystem_Clear(int ps)
{
    if (!ParticleSystem_Exists(ps))
    {
        return;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    for (int i = 0; i < pSys->particles.length; ++i)
    {
        MemoryManager::Free(pSys->particles.arr[i]);
        pSys->particles.arr[i] = NULL;
    }
    MemoryManager::Free(pSys->particles.arr);
    pSys->particles.arr    = NULL;
    pSys->particles.length = 0;
    pSys->pcount           = 0;

    for (int i = 0; i < pSys->emitters.length; ++i)
    {
        if (pSys->emitters.arr[i] != NULL)
        {
            delete pSys->emitters.arr[i];
        }
    }
    MemoryManager::Free(pSys->emitters.arr);
    pSys->emitters.arr    = NULL;
    pSys->emitters.length = 0;
    pSys->ecount          = 0;

    pSys->oldtonew        = true;
    pSys->depth           = 0.0f;
    pSys->xdraw           = 0.0f;
    pSys->ydraw           = 0.0f;
    pSys->automaticupdate = true;
    pSys->automaticdraw   = true;

    if (g_isZeus)
    {
        CLayerManager::RemoveElement(Run_Room, pSys->m_elementID, true, false);
        pSys->m_elementID   = -1;
        pSys->m_origLayerID = -1;
        pSys->m_volatile    = false;
    }
}

void ParticleSystem_Destroy(int ps)
{
    if (!ParticleSystem_Exists(ps))
    {
        return;
    }

    ParticleSystem_Clear(ps);
    MemoryManager::Free(partsystems.arr[ps]);
    partsystems.arr[ps] = NULL;
}

void ParticleSystem_DestroyAll()
{
    for (int i = 0; i < pscount; ++i)
    {
        if (ParticleSystem_Exists(i))
        {
            ParticleSystem_Destroy(i);
        }
    }

    for (int i = 0; i < partsystems.length; ++i)
    {
        MemoryManager::Free(partsystems.arr[i]);
        partsystems.arr[i] = NULL;
    }
    MemoryManager::Free(partsystems.arr);
    partsystems.arr    = NULL;
    partsystems.length = 0;
    pscount            = 0;
}

int ParticleSystem_GetLayer(int ps)
{
    if (ParticleSystem_Exists(ps))
    {
        return partsystems.arr[ps]->m_origLayerID;
    }
    return -1;
}

void ParticleSystem_Layer(int ps, int layer)
{
    if (!ParticleSystem_Exists(ps) || !g_isZeus)
    {
        return;
    }

    CLayerManager::RemoveElement(Run_Room, partsystems.arr[ps]->m_elementID, true, false);
    CLayerParticleElement* pElem = CLayerManager::GetNewParticleElement();
    pElem->m_systemID            = ps;
    partsystems.arr[ps]->m_origLayerID = layer;

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom != NULL)
    {
        CLayer* pLayer = CLayerManager::GetLayerFromID(pRoom, layer);
        if (pLayer != NULL && pRoom == Run_Room)
        {
            int elemID = CLayerManager::AddNewElement(pRoom, pLayer, pElem, true);
            partsystems.arr[ps]->m_elementID = elemID;
            if (elemID == -1)
            {
                CLayerManager::RemoveElement(pRoom, pElem->m_id, true, false);
                pElem = NULL;
            }
        }
        if (partsystems.arr[ps]->m_elementID == -1)
        {
            partsystems.arr[ps]->m_elementID = CLayerManager::AddNewElementAtDepth(
                Run_Room, (int)partsystems.arr[ps]->depth, pElem, true, true);
        }
    }
}

void ParticleSystem_DrawOrder(int ps, bool oldtonew)
{
    if (ParticleSystem_Exists(ps))
    {
        partsystems.arr[ps]->oldtonew = oldtonew;
    }
}

void ParticleSystem_Depth(int ps, float depth)
{
    if (!ParticleSystem_Exists(ps))
    {
        return;
    }

    partsystems.arr[ps]->depth = depth;
    if (g_isZeus)
    {
        CLayerManager::RemoveElement(Run_Room, partsystems.arr[ps]->m_elementID, true, false);
        CLayerParticleElement* pElem = CLayerManager::GetNewParticleElement();
        pElem->m_systemID            = ps;
        partsystems.arr[ps]->m_origLayerID = -1;
        partsystems.arr[ps]->m_elementID   = CLayerManager::AddNewElementAtDepth(
            Run_Room, (int)partsystems.arr[ps]->depth, pElem, true, true);
    }
}

void ParticleSystem_Position(int ps, float x, float y)
{
    if (ParticleSystem_Exists(ps))
    {
        partsystems.arr[ps]->xdraw = x;
        partsystems.arr[ps]->ydraw = y;
    }
}

void ParticleSystem_AutomaticUpdate(int ps, bool automatic)
{
    if (ParticleSystem_Exists(ps))
    {
        partsystems.arr[ps]->automaticupdate = automatic;
    }
}

void ParticleSystem_AutomaticDraw(int ps, bool automatic)
{
    if (ParticleSystem_Exists(ps))
    {
        partsystems.arr[ps]->automaticdraw = automatic;
    }
}

// ============================================================================
// Simulation helpers: HandleLife, HandleMotion, HandleShape
// ============================================================================

void HandleLife(int ps)
{
    RParticleSystem* pSys = partsystems.arr[ps];
    int pcount = pSys->pcount;
    for (int i = 0; i < pcount; ++i)
    {
        RParticle*     pPart = pSys->particles.arr[i];
        SParticleType* pt    = parttypes.arr[pPart->parttype];

        ++pPart->age;
        if (pPart->age >= pPart->lifetime)
        {
            pPart->alive = false;
            if (pt != NULL)
            {
                int deathNumb = pt->deathnumber;
                if (deathNumb < 0)
                {
                    if ((double)(-deathNumb) * fYYRandom(1.0) == 0.0)
                    {
                        deathNumb = 1;
                    }
                    else
                    {
                        deathNumb = 0;
                    }
                }
                if (deathNumb > 0)
                {
                    pPart = pSys->particles.arr[i];
                    ParticleSystem_Particles_Create(ps, pPart->x, pPart->y, pt->deathtype, deathNumb);
                }
            }
        }

        pPart = pSys->particles.arr[i];
        if (pPart->alive && pt != NULL)
        {
            int stepNumb = pt->stepnumber;
            if (stepNumb < 0)
            {
                if ((int)((double)(-stepNumb) * fYYRandom(1.0)) == 0)
                {
                    stepNumb = 1;
                }
                else
                {
                    stepNumb = 0;
                }
            }
            if (stepNumb > 0)
            {
                pPart = pSys->particles.arr[i];
                if (pt->steptype == pPart->parttype)
                {
                    Error_Show_Action("Error: a particle cannot spawn another of the same type", false);
                }
                else
                {
                    ParticleSystem_Particles_Create(ps, pPart->x, pPart->y, pt->steptype, stepNumb);
                }
            }
        }

        pcount = pSys->pcount;
    }

    int liveCount = 0;
    for (int i = 0; i < pSys->pcount; ++i)
    {
        RParticle* pPart = pSys->particles.arr[i];
        if (pPart->alive)
        {
            if (i != liveCount)
            {
                *pSys->particles.arr[liveCount] = *pPart;
            }
            ++liveCount;
        }
    }
    pSys->pcount = liveCount;
}

void HandleMotion(int ps)
{
    RParticleSystem* pSys = partsystems.arr[ps];
    for (int i = 0; i < pSys->pcount; ++i)
    {
        RParticle*     pPart = pSys->particles.arr[i];
        SParticleType* pt    = parttypes.arr[pPart->parttype];
        if (pt == NULL)
        {
            continue;
        }

        pPart->xold  = pPart->x;
        pPart->yold  = pPart->y;
        pPart->speed = fmaxf(0.0f, pPart->speed + pt->spincr);
        pPart->dir   = pPart->dir + pt->dirincr;
        pPart->ang   = pPart->ang + pt->angincr;

        if (pt->grav != 0.0f)
        {
            float h1, v1, h2, v2;
            Direction_To_Vector(pPart->dir, pPart->speed, &h1, &v1);
            Direction_To_Vector(pt->gravdir, pt->grav, &h2, &v2);
            Vector_To_Direction(h1 + h2, v1 + v2, &pPart->dir, &pPart->speed);
        }

        float wr1 = (float)((pPart->age + 3 * pPart->ran) % 24) / 6.0f;
        if (wr1 > 2.0f)
        {
            wr1 = 4.0f - wr1;
        }
        float dir = pPart->dir + (wr1 - 1.0f) * pt->dirrand;

        float wr2 = (float)((pPart->age + 4 * pPart->ran) % 20) / 5.0f;
        if (wr2 > 2.0f)
        {
            wr2 = 4.0f - wr2;
        }
        float spd = pPart->speed + (wr2 - 1.0f) * pt->sprand;

        float dx, dy;
        Direction_To_Vector(dir, spd, &dx, &dy);
        pPart->x += dx;
        pPart->y += dy;
    }
}

void HandleShape(int ps)
{
    RParticleSystem* pSys = partsystems.arr[ps];
    for (int i = 0; i < pSys->pcount; ++i)
    {
        RParticle*     pPart = pSys->particles.arr[i];
        SParticleType* pt    = parttypes.arr[pPart->parttype];
        if (pt == NULL)
        {
            continue;
        }

        pPart->size = fmaxf(0.0f, pPart->size + pt->sizeincr);
        Compute_Color(*pPart);

        float t = 1.0f;
        if (pPart->lifetime > 0)
        {
            t = (float)(pPart->age * 2) / (float)pPart->lifetime;
        }
        if (t < 1.0f)
        {
            pPart->alpha = (1.0f - t) * pt->alphastart + t * pt->alphamiddle;
        }
        else
        {
            pPart->alpha = (2.0f - t) * pt->alphamiddle + (t - 1.0f) * pt->alphaend;
        }
    }
}

// ============================================================================
// ParticleSystem_Update / ParticleSystem_UpdateAll (Particle_Main.cpp:2151-2191)
// ============================================================================

void ParticleSystem_Update(int ps)
{
    if (!ParticleSystem_Exists(ps))
    {
        return;
    }

    HandleLife(ps);
    HandleMotion(ps);
    HandleShape(ps);

    RParticleSystem* pSys = partsystems.arr[ps];
    for (int i = 0; i < pSys->ecount; ++i)
    {
        SEmitter* pEmit = pSys->emitters.arr[i];
        if (pEmit->created && pEmit->number != 0)
        {
            ParticleSystem_Emitter_Burst(ps, i, pEmit->parttype, pEmit->number);
        }
    }
}

void ParticleSystem_UpdateAll()
{
    CProfiler::ScopeBlock profileScope(ePRF_ParticleSystem_UpdateAll);
    for (int i = 0; i < pscount; ++i)
    {
        if (ParticleSystem_Exists(i) && partsystems.arr[i]->automaticupdate)
        {
            ParticleSystem_Update(i);
        }
    }
}

// ============================================================================
// DrawParticles & depth-sorted drawing API (Particle_Main.cpp:2226-2526)
// ============================================================================

void DrawParticles(RParticleSystem* _pSys, int _curr, int _end, int _delta)
{
    float xdraw     = _pSys->xdraw;
    float ydraw     = _pSys->ydraw;
    bool  additive  = false;

    for (int i = _curr; i != _end; i += _delta)
    {
        RParticle* pPart = _pSys->particles.arr[i];
        if (pPart->lifetime <= 0)
        {
            return;
        }

        SParticleType* pt = parttypes.arr[pPart->parttype];
        if (pt == NULL)
        {
            continue;
        }

        CSprite*       pSpr     = NULL;
        int            subimg   = 0;
        EmbeddedImage* pEmbed   = NULL;
        void*          pTexture = NULL;
        bool           useSprite = false;
        bool           useEmbed  = false;

        if (Sprite_Exists(pt->sprite))
        {
            pSpr = Sprite_Data(pt->sprite);
            if (pSpr->i_numb <= 0)
            {
                return;
            }
            if (pt->spriteanim)
            {
                int frame = pPart->age;
                if (pt->spritestretch)
                {
                    frame = (pSpr->i_numb * frame) / pPart->lifetime;
                }
                subimg = pPart->spritestart + frame;
            }
            else
            {
                subimg = pPart->spritestart;
            }
            useSprite = true;
        }
        else
        {
            int shape = pt->shape;
            if (shape < 0 || shape >= PART_SPRITE_NUMB)
            {
                return;
            }
            pEmbed = g_ParticleImages[shape];
            if (pEmbed != NULL)
            {
                useEmbed = true;
            }
            else
            {
                pTexture = g_ParticleTextures[shape];
            }
        }

        float wrAng = (float)((pPart->age + 2 * pPart->ran) % 16) * 0.25f;
        if (wrAng > 2.0f)
        {
            wrAng = 4.0f - wrAng;
        }
        float ang = pPart->ang;
        if (pt->angdir)
        {
            ang += pPart->dir;
        }
        ang += (wrAng - 1.0f) * pt->angrand;

        float wrSize = (float)((pPart->age + pPart->ran) % 16) * 0.25f;
        if (wrSize > 2.0f)
        {
            wrSize = 4.0f - wrSize;
        }
        float sz = pPart->size + (wrSize - 1.0f) * pt->sizerand;

        if (pt->additiveblend && !additive)
        {
            GR_D3D_Set_Blend(1);
            additive = true;
        }
        else if (!pt->additiveblend && additive)
        {
            GR_D3D_Set_Blend(0);
            additive = false;
        }

        if (useEmbed)
        {
            GR_Texture_Draw(
                pEmbed->pTPE,
                32.0f,
                32.0f,
                pPart->x + xdraw,
                pPart->y + ydraw,
                pt->xscale * sz,
                pt->yscale * sz,
                ang * 0.017453292f,
                pPart->color,
                pPart->alpha);
        }
        else if (useSprite)
        {
            pSpr->Draw(
                subimg,
                pPart->x + xdraw,
                pPart->y + ydraw,
                pt->xscale * sz,
                pt->yscale * sz,
                ang,
                pPart->color,
                pPart->alpha);
        }
        else
        {
            SVertex* pVerts = (SVertex*)Graphics::AllocVerts(ePrimType_TRILIST, pTexture, sizeof(SVertex), 6);
            float xs = pt->xscale * sz;
            float ys = pt->yscale * sz;
            int   ix = (int)(pPart->x + xdraw);
            int   iy = (int)(pPart->y + ydraw);

            float x1 = xs * -32.0f;
            float y1 = ys * -32.0f;
            float x2 = x1 + xs * 64.0f;
            float y2 = y1 + ys * 64.0f;

            if (fabsf(ang) >= 0.0001f)
            {
                float rad = ang * 0.017453292f;
                float ss  = sinf(rad);
                float cc  = cosf(rad);

                float x1c = x1 * cc;
                float x2c = x2 * cc;
                float y1c = y1 * cc;
                float y2c = y2 * cc;

                float x1s = x1 * ss;
                float x2s = x2 * ss;
                float y1s = y1 * ss;
                float y2s = y2 * ss;

                float fx = (float)ix;
                float fy = (float)iy;

                pVerts[0].x = fx + x1c + y1s;
                pVerts[0].y = fy - x1s + y1c;
                pVerts[5].x = pVerts[0].x;
                pVerts[5].y = pVerts[0].y;

                pVerts[1].x = fx + x2c + y1s;
                pVerts[1].y = fy - x2s + y1c;

                pVerts[2].x = fx + x2c + y2s;
                pVerts[2].y = fy - x2s + y2c;
                pVerts[3].x = pVerts[2].x;
                pVerts[3].y = pVerts[2].y;

                pVerts[4].x = fx + x1c + y2s;
                pVerts[4].y = fy - x1s + y2c;
            }
            else
            {
                float fx = (float)ix;
                float fy = (float)iy;

                pVerts[0].x = fx + x1;
                pVerts[0].y = fy + y1;
                pVerts[4].x = pVerts[0].x;
                pVerts[5].x = pVerts[0].x;
                pVerts[1].y = pVerts[0].y;
                pVerts[5].y = pVerts[0].y;

                pVerts[1].x = fx + x2;
                pVerts[2].x = pVerts[1].x;
                pVerts[3].x = pVerts[1].x;

                pVerts[2].y = fy + y2;
                pVerts[3].y = pVerts[2].y;
                pVerts[4].y = pVerts[2].y;
            }

            float z = GR_Depth;
            pVerts[0].z = z;
            pVerts[1].z = z;
            pVerts[2].z = z;
            pVerts[3].z = z;
            pVerts[4].z = z;
            pVerts[5].z = z;

            int alphaInt = (int)(pPart->alpha * 255.0f);
            uint32 alphaByte;
            if (alphaInt > 255)
            {
                alphaByte = 0xFF000000U;
            }
            else if (alphaInt < 0)
            {
                alphaByte = 0;
            }
            else
            {
                alphaByte = (uint32)(alphaInt << 24);
            }
#if defined(_WIN32)
            uint32 pc = pPart->color;
            uint32 packedCol = alphaByte | ((pc & 0x0000FFu) << 16) | (pc & 0x00FF00u) | ((pc >> 16) & 0x0000FFu);
#else
            uint32 packedCol = alphaByte | (pPart->color & 0xFFFFFFU);
#endif

            pVerts[0].color = packedCol;
            pVerts[1].color = packedCol;
            pVerts[2].color = packedCol;
            pVerts[3].color = packedCol;
            pVerts[4].color = packedCol;
            pVerts[5].color = packedCol;

            pVerts[0].u = 0.0f; pVerts[0].v = 0.0f;
            pVerts[1].u = 1.0f; pVerts[1].v = 0.0f;
            pVerts[2].u = 1.0f; pVerts[2].v = 1.0f;
            pVerts[3].u = 1.0f; pVerts[3].v = 1.0f;
            pVerts[4].u = 0.0f; pVerts[4].v = 1.0f;
            pVerts[5].u = 0.0f; pVerts[5].v = 0.0f;
        }
    }

    GR_D3D_Set_Blend(0);
}

void ParticleSystem_Draw(int ps)
{
    if (!ParticleSystem_Exists(ps))
    {
        return;
    }

    RParticleSystem* pSys = partsystems.arr[ps];
    if (pSys->oldtonew)
    {
        DrawParticles(pSys, 0, pSys->pcount, 1);
    }
    else
    {
        DrawParticles(pSys, pSys->pcount - 1, -1, -1);
    }
}

float ParticleSystem_LargestDepth()
{
    float res = -1000000000.0f;
    for (int i = 0; i < pscount; ++i)
    {
        if (ParticleSystem_Exists(i) && partsystems.arr[i]->automaticdraw)
        {
            if (partsystems.arr[i]->depth > res)
            {
                res = partsystems.arr[i]->depth;
            }
        }
    }
    return res;
}

float ParticleSystem_NextDepth(float d)
{
    float res = -1000000000.0f;
    for (int i = 0; i < pscount; ++i)
    {
        if (ParticleSystem_Exists(i) && partsystems.arr[i]->automaticdraw)
        {
            float depth = partsystems.arr[i]->depth;
            if (depth > res && depth < d)
            {
                res = depth;
            }
        }
    }
    return res;
}

void ParticleSystem_DrawDepth(float d)
{
    for (int i = 0; i < pscount; ++i)
    {
        if (ParticleSystem_Exists(i) && partsystems.arr[i]->automaticdraw)
        {
            RParticleSystem* pSys = partsystems.arr[i];
            if (fabsf(pSys->depth - d) < 0.01f)
            {
                if (pSys->oldtonew)
                {
                    DrawParticles(pSys, 0, pSys->pcount, 1);
                }
                else
                {
                    DrawParticles(pSys, pSys->pcount - 1, -1, -1);
                }
            }
        }
    }
}

// ============================================================================
// Embedded image & RomDisk texture setup (Particle_Main.cpp:2540-2605)
// ============================================================================

void Part_SetupEmbeddedImages()
{
    g_ParticleImages[PT_SHAPE_PIXEL]     = EmbeddedImage_Find("pt_shape_pixel",     true);
    g_ParticleImages[PT_SHAPE_DISK]      = EmbeddedImage_Find("pt_shape_disk",      true);
    g_ParticleImages[PT_SHAPE_SQUARE]    = EmbeddedImage_Find("pt_shape_square",    true);
    g_ParticleImages[PT_SHAPE_LINE]      = EmbeddedImage_Find("pt_shape_line",      true);
    g_ParticleImages[PT_SHAPE_STAR]      = EmbeddedImage_Find("pt_shape_star",      true);
    g_ParticleImages[PT_SHAPE_CIRCLE]    = EmbeddedImage_Find("pt_shape_circle",    true);
    g_ParticleImages[PT_SHAPE_RING]      = EmbeddedImage_Find("pt_shape_ring",      true);
    g_ParticleImages[PT_SHAPE_SPHERE]    = EmbeddedImage_Find("pt_shape_sphere",    true);
    g_ParticleImages[PT_SHAPE_FLARE]     = EmbeddedImage_Find("pt_shape_flare",     true);
    g_ParticleImages[PT_SHAPE_SPARK]     = EmbeddedImage_Find("pt_shape_spark",     true);
    g_ParticleImages[PT_SHAPE_EXPLOSION] = EmbeddedImage_Find("pt_shape_explosion", true);
    g_ParticleImages[PT_SHAPE_CLOUD]     = EmbeddedImage_Find("pt_shape_cloud",     true);
    g_ParticleImages[PT_SHAPE_SMOKE]     = EmbeddedImage_Find("pt_shape_smoke",     true);
    g_ParticleImages[PT_SHAPE_SNOW]      = EmbeddedImage_Find("pt_shape_snow",      true);
}

void Part_CreateTextures()
{
    for (int i = 0; i < 16; ++i)
    {
        g_ParticleTextures[i] = NULL;
    }

    for (int i = 0; i < PART_SPRITE_NUMB; ++i)
    {
        g_ParticleTextures[i] = RomDisk::LoadTexture(i + 1);
    }

    uint8* pRaw = (uint8*)MemoryManager::Alloc(0x4010, __FILE__, __LINE__, true);
    memset(pRaw + 16, 0xFF, 0x4000);
    uint32* pHeader = (uint32*)pRaw;
    pHeader[0] = 0x20574152U; // "RAW "
    pHeader[1] = 64;
    pHeader[2] = 64;
    pHeader[3] = 0;

    ImageInfo info;
    g_ParticleTextures[14] = Graphics::CreateTextureFromFile(pRaw, 0x4010, &info, eTextureFormat_UnknownFormat, true);
    g_pFlatTexture         = g_ParticleTextures[14];
}

// ============================================================================
// Room layer integration (Particle_Main.cpp:2614-2672)
// ============================================================================

void ParticleSystem_AddAllToLayers()
{
    if (!g_isZeus)
    {
        return;
    }

    for (int i = 0; i < partsystems.length; ++i)
    {
        RParticleSystem* pSys = partsystems.arr[i];
        if (pSys != NULL && pSys->m_elementID == -1)
        {
            CLayerParticleElement* pElem = CLayerManager::GetNewParticleElement();
            pElem->m_systemID = i;

            pSys = partsystems.arr[i];
            if (pSys->m_origLayerID != -1)
            {
                CLayer* pLayer = CLayerManager::GetLayerFromID(Run_Room, pSys->m_origLayerID);
                if (pLayer != NULL)
                {
                    partsystems.arr[i]->m_elementID = CLayerManager::AddNewElement(Run_Room, pLayer, pElem, true);
                }
            }

            if (partsystems.arr[i]->m_elementID == -1)
            {
                partsystems.arr[i]->m_elementID = CLayerManager::AddNewElementAtDepth(
                    Run_Room, (int)partsystems.arr[i]->depth, pElem, true, true);
            }
        }
    }
}

void ParticleSystem_RemoveAllFromLayers()
{
    if (!g_isZeus)
    {
        return;
    }

    for (int i = 0; i < partsystems.length; ++i)
    {
        RParticleSystem* pSys = partsystems.arr[i];
        if (pSys != NULL)
        {
            if (pSys->m_elementID != -1)
            {
                CLayerManager::RemoveElement(Run_Room, pSys->m_elementID, true, false);
                partsystems.arr[i]->m_elementID = -1;
            }
            if (partsystems.arr[i]->m_volatile)
            {
                ParticleSystem_Destroy(i);
            }
        }
    }
}

void ParticleSystem_AutoDraw(int _ps)
{
    if (!ParticleSystem_Exists(_ps))
    {
        return;
    }

    RParticleSystem* pSys = partsystems.arr[_ps];
    if (pSys->automaticdraw)
    {
        if (pSys->oldtonew)
        {
            DrawParticles(pSys, 0, pSys->pcount, 1);
        }
        else
        {
            DrawParticles(pSys, pSys->pcount - 1, -1, -1);
        }
    }
}

// ============================================================================
// Lifecycle initialization & finalization (Particle_Main.cpp:2688-2699)
// ============================================================================

void INITIALIZE_Particle_Main()
{
    ParticleType_DestroyAll();
    ParticleSystem_DestroyAll();
}

void FINALIZE_Particle_Main()
{
    for (int i = 0; i < partsystems.length; ++i)
    {
        RParticleSystem* pSys = partsystems.arr[i];
        if (pSys != NULL)
        {
            for (int j = 0; j < pSys->particles.length; ++j)
            {
                MemoryManager::Free(pSys->particles.arr[j]);
                pSys->particles.arr[j] = NULL;
            }
            MemoryManager::Free(pSys->particles.arr);
            pSys->particles.arr    = NULL;
            pSys->particles.length = 0;
            pSys->pcount           = 0;

            for (int j = 0; j < pSys->emitters.length; ++j)
            {
                if (pSys->emitters.arr[j] != NULL)
                {
                    delete pSys->emitters.arr[j];
                }
            }
            MemoryManager::Free(pSys->emitters.arr);
            pSys->emitters.arr    = NULL;
            pSys->emitters.length = 0;
            pSys->ecount          = 0;
        }
    }

    ParticleType_DestroyAll();
    ParticleSystem_DestroyAll();

    for (int i = 0; i < 15; ++i)
    {
        if (g_ParticleTextures[i] != NULL)
        {
            Graphics::FreeTexture(g_ParticleTextures[i]);
            g_ParticleTextures[i] = NULL;
        }
    }
    g_pFlatTexture = NULL;
}
