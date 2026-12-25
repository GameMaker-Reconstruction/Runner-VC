#ifndef __PARTICLE_MAIN_H__
#define __PARTICLE_MAIN_H__

// ============================================================================
// Files/Particle/Particle_Main.h
// Declares built-in particle shape/emitter constants, global particle system
// state, particle type/emitter/system management routines, and built-in
// simple effect routines (Particle_Effect.cpp).
// ============================================================================

#include "Platform/common.h"
#include "Files/Particle/Particle_Structs.h"

struct EmbeddedImage;

// ============================================================================
// Built-in particle shape constants (Files/Particle/Particle_Main.h:40-53)
// ============================================================================

const int PT_SHAPE_PIXEL     = 0;
const int PT_SHAPE_DISK      = 1;
const int PT_SHAPE_SQUARE    = 2;
const int PT_SHAPE_LINE      = 3;
const int PT_SHAPE_STAR      = 4;
const int PT_SHAPE_CIRCLE    = 5;
const int PT_SHAPE_RING      = 6;
const int PT_SHAPE_SPHERE    = 7;
const int PT_SHAPE_FLARE     = 8;
const int PT_SHAPE_SPARK     = 9;
const int PT_SHAPE_EXPLOSION = 10;
const int PT_SHAPE_CLOUD     = 11;
const int PT_SHAPE_SMOKE     = 12;
const int PT_SHAPE_SNOW      = 13;

// ============================================================================
// Emitter distribution & shape constants (Files/Particle/Particle_Main.h:139-147)
// ============================================================================

const int PART_EDISTR_LINEAR      = 0;
const int PART_EDISTR_GAUSSIAN    = 1;
const int PART_EDISTR_INVGAUSSIAN = 2;

const int PART_ESHAPE_RECTANGLE   = 0;
const int PART_ESHAPE_ELLIPSE     = 1;
const int PART_ESHAPE_DIAMOND     = 2;
const int PART_ESHAPE_LINE        = 3;

const int PART_SPRITE_NUMB        = 14;

// ============================================================================
// Global particle state (Particle_Main.cpp & Particle_Effect.cpp)
// ============================================================================

extern void*                         g_pFlatTexture;
extern void*                         g_MouseCursor[16];
extern void*                         g_ParticleTextures[16];
extern EmbeddedImage*                g_ParticleImages[PART_SPRITE_NUMB];
extern SDynamicArrayOfRParticleType  parttypes;
extern int                           ptcount;
extern DynamicArrayOfRParticleSystem partsystems;
extern int                           pscount;

extern bool                          types_created;

// ============================================================================
// Particle math & helper routines (Particle_Main.cpp)
// ============================================================================

float MyRandom(float minval, float maxval, int distr);
void  Vector_To_Direction(float h, float v, float* dir, float* sp);
void  Direction_To_Vector(float dir, float sp, float* h, float* v);
void  Compute_Color(RParticle& part);
void  CreateParticle(float x, float y, int parttype, RParticle& Result);

// ============================================================================
// Particle type API (Particle_Main.cpp)
// ============================================================================

int  ParticleType_Create();
void ParticleType_Destroy(int ind);
void ParticleType_DestroyAll();
bool ParticleType_Exists(int ind);
void ParticleType_Clear(int ind);
void ParticleType_Shape(int ind, int shape);
void ParticleType_Sprite(int ind, int sprite, bool anim, bool stretch, bool rand);
void ParticleType_Size(int ind, float sizemin, float sizemax, float sizeincr, float sizerand);
void ParticleType_Scale(int ind, float xscale, float yscale);
void ParticleType_Life(int ind, int lifemin, int lifemax);
void ParticleType_Step(int ind, int stepnumber, int steptype);
void ParticleType_Death(int ind, int deathnumber, int deathtype);
void ParticleType_Speed(int ind, float spmin, float spmax, float spincr, float sprand);
void ParticleType_Direction(int ind, float dirmin, float dirmax, float dirincr, float dirrand);
void ParticleType_Orientation(int ind, float angmin, float angmax, float angincr, float angrand, bool angdir);
void ParticleType_Gravity(int ind, float grav, float gravdir);
void ParticleType_Color_RGB(int ind, int rmin, int rmax, int gmin, int gmax, int bmin, int bmax);
void ParticleType_Color_Mix(int ind, TColor col1, TColor col2);
void ParticleType_Color_HSV(int ind, int hmin, int hmax, int smin, int smax, int vmin, int vmax);
void ParticleType_Color1(int ind, TColor colstart);
void ParticleType_Color2(int ind, TColor colstart, TColor colend);
void ParticleType_Color3(int ind, TColor colstart, TColor colmiddle, TColor colend);
void ParticleType_Alpha1(int ind, float alphastart);
void ParticleType_Alpha2(int ind, float alphastart, float alphaend);
void ParticleType_Alpha3(int ind, float alphastart, float alphamiddle, float alphaend);
void ParticleType_Blend(int ind, bool additive);

// ============================================================================
// Particle emitter API (Particle_Main.cpp)
// ============================================================================

int  ParticleSystem_Emitter_Create(int ps);
void ParticleSystem_Emitter_Destroy(int ps, int ind);
void ParticleSystem_Emitter_DestroyAll(int ps);
bool ParticleSystem_Emitter_Exists(int ps, int ind);
void ParticleSystem_Emitter_Clear(int ps, int ind);
void ParticleSystem_Emitter_Region(int ps, int ind, float xmin, float xmax, float ymin, float ymax, int shape, int posdistr);
void ParticleSystem_Emitter_Burst(int ps, int ind, int ptype, int numb);
void ParticleSystem_Emitter_Stream(int ps, int ind, int ptype, int numb);

// ============================================================================
// Particle instance API (Particle_Main.cpp)
// ============================================================================

void ParticleSystem_Particles_Create(int ps, float x, float y, int parttype, int numb);
void ParticleSystem_Particles_Create_Color(int ps, float x, float y, int parttype, TColor col, int numb);
void ParticleSystem_Particles_Clear(int ps);
int  ParticleSystem_Particles_Count(int ps);

// ============================================================================
// Particle system management, simulation & rendering API (Particle_Main.cpp)
// ============================================================================

int   ParticleSystem_Create(int _layerID = -1, bool _persistent = true);
bool  ParticleSystem_Exists(int ps);
void  ParticleSystem_Destroy(int ps);
void  ParticleSystem_DestroyAll();
void  ParticleSystem_Clear(int ps);
int   ParticleSystem_GetLayer(int ps);
void  ParticleSystem_Layer(int ps, int layer);
void  ParticleSystem_DrawOrder(int ps, bool oldtonew);
void  ParticleSystem_Depth(int ps, float depth);
void  ParticleSystem_Position(int ps, float x, float y);
void  ParticleSystem_AutomaticUpdate(int ps, bool automatic);
void  ParticleSystem_AutomaticDraw(int ps, bool automatic);

void  HandleLife(int ps);
void  HandleMotion(int ps);
void  HandleShape(int ps);

void  ParticleSystem_Update(int ps);
void  ParticleSystem_UpdateAll();

void  DrawParticles(RParticleSystem* _pSys, int _curr, int _end, int _delta);
void  ParticleSystem_Draw(int ps);
float ParticleSystem_LargestDepth();
float ParticleSystem_NextDepth(float d);
void  ParticleSystem_DrawDepth(float d);
void  ParticleSystem_AutoDraw(int _ps);

void  ParticleSystem_AddAllToLayers();
void  ParticleSystem_RemoveAllFromLayers();

void  Part_SetupEmbeddedImages();
void  Part_CreateTextures();

void  INITIALIZE_Particle_Main();
void  FINALIZE_Particle_Main();

// ============================================================================
// Built-in simple particle effects API (Particle_Effect.cpp)
// ============================================================================

float Speed_Factor();
void  Eff_Create00();
void  Eff_Create01();
void  Eff_Create02();
void  Eff_Create03();
void  Eff_Create04();
void  Eff_Create05();
void  Eff_Create06();
void  Eff_Create07();
void  Eff_Create08();
void  Eff_Create09();
void  Eff_Create10();
void  Eff_Create11();
void  Eff_Effect00(int ps, float x, float y, int size, TColor col);
void  Eff_Effect01(int ps, float x, float y, int size, TColor col);
void  Eff_Effect02(int ps, float x, float y, int size, TColor col);
void  Eff_Effect03(int ps, float x, float y, int size, TColor col);
void  Eff_Effect04(int ps, float x, float y, int size, TColor col);
void  Eff_Effect05(int ps, float x, float y, int size, TColor col);
void  Eff_Effect06(int ps, float x, float y, int size, TColor col);
void  Eff_Effect07(int ps, float x, float y, int size, TColor col);
void  Eff_Effect08(int ps, float x, float y, int size, TColor col);
void  Eff_Effect09(int ps, float x, float y, int size, TColor col);
void  Eff_Effect10(int ps, float x, float y, int size, TColor col);
void  Eff_Effect11(int ps, float x, float y, int size, TColor col);
void  Eff_Create_Types();
void  Eff_Check_Systems();
void  Effect_Create(bool below, int kind, float x, float y, int size, TColor col);
void  Effect_Clear();

#endif // __PARTICLE_MAIN_H__
