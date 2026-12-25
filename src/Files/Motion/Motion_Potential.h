#ifndef __MOTION_POTENTIAL_H__
#define __MOTION_POTENTIAL_H__

// ============================================================================
// Files/Motion/Motion_Potential.h
// Linear and potential-field step/path motion planning helpers (`mp_linear_*`,
// `mp_potential_*`).
// ============================================================================

#include "Platform/common.h"

class CInstance;
class CPath;

// ============================================================================
// Potential-field tuning parameters (defined in Motion_Potential.cpp)
// ============================================================================

namespace Motion_Potential
{
    extern float Pot_Maxrot;
    extern float Pot_Step;
    extern float Pot_Ahead;
    extern bool  Pot_OnSpot;
}

// ============================================================================
// Motion planning entry points (Files/Motion/Motion_Potential.cpp)
// ============================================================================

bool  TestFree(CInstance* inst, float x, float y, int objind, bool checkall);
float ComputeDir(float x1, float y1, float x2, float y2);
float DiffDir(float dir1, float dir2);
bool  Motion_Linear_Step(CInstance* inst, float x, float y, float speed, int objind, bool checkall);
bool  Motion_Linear_Path(CInstance* inst, CPath* path, float xg, float yg, float stepsize, int objind, bool checkall);
void  Motion_Potential_Settings(float maxrot, float stepsize, float ahead, bool onspot);
bool  TryDir(float dir, CInstance* inst, float speed, int objind, bool checkall);
bool  Motion_Potential_Step(CInstance* inst, float x, float y, float speed, int objind, bool checkall);
bool  Motion_Potential_Path(CInstance* inst, CPath* path, float xg, float yg, float stepsize, float lenfact, int objind, bool checkall);

#endif // __MOTION_POTENTIAL_H__
