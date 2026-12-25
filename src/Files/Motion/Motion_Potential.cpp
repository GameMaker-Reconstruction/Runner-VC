// ============================================================================
// Files/Motion/Motion_Potential.cpp
// Linear and potential-field local obstacle avoidance step and path builders.
// ============================================================================

#include <math.h>

#include "Platform/common.h"
#include "Files/Object/Object_Main.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Path/Path_Class.h"
#include "Files/Run/Run_Command.h"
#include "Files/Motion/Motion_Potential.h"

// ============================================================================
// Namespace Globals (.data initial values verified from ELF 0x008374c0..0x008374cc)
// ============================================================================

namespace Motion_Potential
{
    float Pot_Maxrot = 30.0f;
    float Pot_Step   = 10.0f;
    float Pot_Ahead  = 3.0f;
    bool  Pot_OnSpot = true;
}

// ============================================================================
// TestFree (0x00594a10)
// ============================================================================

bool TestFree(CInstance* inst, float x, float y, int objind, bool checkall)
{
    if (objind == -3)
    {
        if (checkall)
            return Command_IsEmpty(inst, x, y);
        else
            return Command_IsFree(inst, x, y);
    }
    return !Command_IsMeeting(inst, objind, x, y);
}

// ============================================================================
// ComputeDir (0x00594a90)
// ============================================================================

float ComputeDir(float x1, float y1, float x2, float y2)
{
    float dx = x2 - x1;
    float dy = y2 - y1;

    if (dx == 0.0f)
    {
        if (dy > 0.0f)
            return 270.0f;
        if (dy < 0.0f)
            return 90.0f;
        return 0.0f;
    }

    float angle = (atan2f(dy, dx) * 180.0f) / 3.1415927f;
    if (angle <= 0.0f)
        return -angle;
    return 360.0f - angle;
}

// ============================================================================
// DiffDir (0x00594b40)
// ============================================================================

float DiffDir(float dir1, float dir2)
{
    while (dir1 <= 0.0f)
        dir1 += 360.0f;
    while (dir1 >= 360.0f)
        dir1 -= 360.0f;

    while (dir2 < 0.0f)
        dir2 += 360.0f;
    while (dir2 >= 360.0f)
        dir2 -= 360.0f;

    float diff = dir2 - dir1;
    if (diff < 0.0f)
        diff = -diff;
    if (diff > 180.0f)
        diff = 360.0f - diff;
    return diff;
}

// ============================================================================
// Motion_Linear_Step (0x00594c20)
// ============================================================================

bool Motion_Linear_Step(CInstance* inst, float x, float y, float speed, int objind, bool checkall)
{
    if ((inst->i_x == x) && (inst->i_y == y))
        return true;

    float dx   = inst->i_x - x;
    float dy   = inst->i_y - y;
    float dist = sqrtf(dx * dx + dy * dy);

    float nx, ny;
    bool reached;
    if (speed >= dist)
    {
        nx      = x;
        ny      = y;
        reached = true;
    }
    else
    {
        nx      = inst->i_x + ((x - inst->i_x) * speed) / dist;
        ny      = inst->i_y + ((y - inst->i_y) * speed) / dist;
        reached = false;
    }

    if (TestFree(inst, nx, ny, objind, checkall))
    {
        inst->SetDirection(ComputeDir(inst->i_x, inst->i_y, nx, ny));
        inst->SetPosition(nx, ny);
    }

    return reached;
}

// ============================================================================
// Motion_Linear_Path (0x00594e40)
// ============================================================================

bool Motion_Linear_Path(CInstance* inst, CPath* path, float xg, float yg, float stepsize, int objind, bool checkall)
{
    if ((path == NULL) || (stepsize <= 0.0f))
        return false;

    float oldx   = inst->i_x;
    float oldy   = inst->i_y;
    float olddir = inst->i_direction;

    path->Clear();
    path->SetKind(P_STRAIGHT);
    path->SetClosed(false);
    path->AddPoint(inst->i_x, inst->i_y, 100.0f);

    float prevx = inst->i_x;
    float prevy = inst->i_y;
    bool  res   = true;

    while (!Motion_Linear_Step(inst, xg, yg, stepsize, objind, checkall))
    {
        if ((inst->i_x == prevx) && (inst->i_y == prevy))
        {
            res = false;
            break;
        }
        path->AddPoint(inst->i_x, inst->i_y, 100.0f);
        prevx = inst->i_x;
        prevy = inst->i_y;
    }

    if (res)
    {
        path->AddPoint(xg, yg, 100.0f);
    }

    inst->SetPosition(oldx, oldy);
    inst->SetDirection(olddir);

    return res;
}

// ============================================================================
// Motion_Potential_Settings (0x00595020)
// ============================================================================

void Motion_Potential_Settings(float maxrot, float stepsize, float ahead, bool onspot)
{
    Motion_Potential::Pot_Maxrot = fmaxf(1.0f, maxrot);
    Motion_Potential::Pot_Step   = fmaxf(1.0f, stepsize);
    Motion_Potential::Pot_Ahead  = fmaxf(1.0f, ahead);
    Motion_Potential::Pot_OnSpot = onspot;
}

// ============================================================================
// TryDir (0x00595070)
// ============================================================================

bool TryDir(float dir, CInstance* inst, float speed, int objind, bool checkall)
{
    if (DiffDir(dir, inst->i_direction) > Motion_Potential::Pot_Maxrot)
        return false;

    float rad = (3.1415927f * dir) / 180.0f;
    float ax  = inst->i_x + (Motion_Potential::Pot_Ahead * speed) * cosf(rad);
    float ay  = inst->i_y - (Motion_Potential::Pot_Ahead * speed) * sinf(rad);
    if (!TestFree(inst, ax, ay, objind, checkall))
        return false;

    float nx = inst->i_x + speed * cosf(rad);
    float ny = inst->i_y - speed * sinf(rad);
    if (!TestFree(inst, nx, ny, objind, checkall))
        return false;

    inst->SetDirection(dir);
    inst->SetPosition(nx, ny);
    return true;
}

// ============================================================================
// Motion_Potential_Step (0x005953c0)
// ============================================================================

bool Motion_Potential_Step(CInstance* inst, float x, float y, float speed, int objind, bool checkall)
{
    if ((inst->i_x == x) && (inst->i_y == y))
        return true;

    float dx   = inst->i_x - x;
    float dy   = inst->i_y - y;
    float dist = sqrtf(dx * dx + dy * dy);

    if (speed >= dist)
    {
        if (TestFree(inst, x, y, objind, checkall))
        {
            inst->SetDirection(ComputeDir(inst->i_x, inst->i_y, x, y));
            inst->SetPosition(x, y);
        }
        return true;
    }

    float goaldir = ComputeDir(inst->i_x, inst->i_y, x, y);
    float delta   = 0.0f;

    while (delta < 180.0f)
    {
        if (TryDir(goaldir - delta, inst, speed, objind, checkall))
            break;
        if (TryDir(goaldir + delta, inst, speed, objind, checkall))
            break;

        delta += Motion_Potential::Pot_Step;
        if (delta >= 180.0f)
        {
            if (Motion_Potential::Pot_OnSpot)
            {
                inst->SetDirection(inst->i_direction + Motion_Potential::Pot_Maxrot);
            }
            break;
        }
    }

    return false;
}

// ============================================================================
// Motion_Potential_Path (0x00595700)
// ============================================================================

bool Motion_Potential_Path(CInstance* inst, CPath* path, float xg, float yg, float stepsize, float lenfact, int objind, bool checkall)
{
    if ((lenfact < 1.0f) || (path == NULL) || (stepsize <= 0.0f))
        return false;

    float dx     = xg - inst->i_x;
    float dy     = yg - inst->i_y;
    float maxlen = lenfact * sqrtf(dx * dx + dy * dy);

    float oldx   = inst->i_x;
    float oldy   = inst->i_y;
    float olddir = inst->i_direction;

    path->Clear();
    path->SetKind(P_STRAIGHT);
    path->SetClosed(false);
    path->AddPoint(inst->i_x, inst->i_y, 100.0f);

    float prevLen   = 0.0f;
    int   sameCount = 0;
    bool  res       = false;

    if (Motion_Potential_Step(inst, xg, yg, stepsize, objind, checkall))
    {
        path->AddPoint(xg, yg, 100.0f);
        res = true;
    }
    else
    {
        for (;;)
        {
            path->AddPoint(inst->i_x, inst->i_y, 100.0f);
            float curLen = path->GetPathLength();
            if (curLen > maxlen)
            {
                res = false;
                break;
            }
            if (curLen == prevLen)
            {
                if (sameCount > 99)
                {
                    res = false;
                    break;
                }
                ++sameCount;
            }
            else
            {
                sameCount = 0;
            }
            prevLen = curLen;

            if (Motion_Potential_Step(inst, xg, yg, stepsize, objind, checkall))
            {
                path->AddPoint(xg, yg, 100.0f);
                res = true;
                break;
            }
        }
    }

    inst->SetPosition(oldx, oldy);
    inst->SetDirection(olddir);

    return res;
}
