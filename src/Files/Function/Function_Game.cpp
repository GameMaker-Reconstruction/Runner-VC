// ============================================================================
// Files/Function/Function_Game.cpp
// Built-in GML gameplay, movement, motion-planning, collision, instance
// management, room navigation, game lifecycle, and 2D geometry functions
// (131 CU functions, 3 local types, 5 exported/static globals).
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "Platform/common.h"
#include "Platform/List.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/VM.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Event/Event_Main.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Path/Path_Class.h"
#include "Files/Path/Path_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Main.h"
#include "Files/Run/RTree.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Main.h"
#include "Files/Run/Run_Command.h"
#include "Files/Run/Run_Handle_Collision.h"
#include "Files/Run/Run_LoadSave.h"
#include "Files/Motion/Motion_Potential.h"
#include "Files/Motion/Motion_Grid.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Variable/Variable_BuiltIn.h"

// ============================================================================
// External cross-module functions
// ============================================================================

extern CDS_List* F_DsListGetCDS(int _index);

// ============================================================================
// File-scope constants and globals
// ============================================================================

static const char error_ga0001[] = "Trying to assign to a non-existing path.";

List<CInstance*>* g_ActiveDeactiveList = NULL;

// ============================================================================
// Movement & placement functions
// ============================================================================

void F_MoveRandom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    int minx = 0;
    int maxx = Run_Room->r_width;
    int miny = 0;
    int maxy = Run_Room->r_height;

    if (Sprite_Exists(selfinst->i_spriteindex) || Sprite_Exists(selfinst->i_maskindex))
    {
        YYRECT* pBBox = selfinst->GetBBox();
        minx = (int)lrint((double)(selfinst->i_x - (float)pBBox->left));
        maxx = (int)lrint((double)(((float)maxx + selfinst->i_x) - (float)pBBox->right));
        miny = (int)lrint((double)(selfinst->i_y - (float)pBBox->top));
        maxy = (int)lrint((double)(((float)maxy + selfinst->i_y) - (float)pBBox->bottom));
    }

    int hsnap = YYGetInt32(arg, 0);
    int vsnap = YYGetInt32(arg, 1);

    for (int tries = 1; tries <= 100; ++tries)
    {
        float xx = (float)((unsigned int)minx + YYRandom(maxx - minx));
        if (hsnap > 0)
        {
            xx = (float)(hsnap * (int)floorf(xx / (float)hsnap));
        }

        float yy = (float)((unsigned int)miny + YYRandom(maxy - miny));
        if (vsnap > 0)
        {
            yy = (float)(vsnap * (int)floorf(yy / (float)vsnap));
        }

        if (Command_IsFree(selfinst, xx, yy))
        {
            selfinst->SetPosition(xx, yy);
            return;
        }
    }
}

void F_PlaceEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    float xx = YYGetFloat(arg, 0);
    float yy = YYGetFloat(arg, 1);
    Result.val = Command_IsEmpty(selfinst, xx, yy) ? 1.0 : 0.0;
}

void F_PlaceFree(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    float xx = YYGetFloat(arg, 0);
    float yy = YYGetFloat(arg, 1);
    Result.val = Command_IsFree(selfinst, xx, yy) ? 1.0 : 0.0;
}

bool YYGML_place_free(CInstance* pSelf, float _x, float _y)
{
    return Command_IsFree(pSelf, _x, _y);
}

void F_PlaceMeeting(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;

    Result.kind = VALUE_REAL;
    int ind = YYGetInt32(arg, 2);
    if (ind == OBJECT_SELF && selfinst != NULL)
    {
        ind = selfinst->i_id;
    }
    if (ind == OBJECT_OTHER && otherinst != NULL)
    {
        ind = otherinst->i_id;
    }
    if (ind == OBJECT_NOONE)
    {
        Result.val = 0.0;
    }
    else
    {
        float xx = YYGetFloat(arg, 0);
        float yy = YYGetFloat(arg, 1);
        Result.val = Command_IsMeeting(selfinst, ind, xx, yy) ? 1.0 : 0.0;
    }
}

void F_PlaceSnapped(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    double hsnap = YYGetReal(arg, 0);
    double vsnap = YYGetReal(arg, 1);

    if ((hsnap <= 0.0) || (fabs((double)selfinst->i_x - (double)lrint((double)selfinst->i_x / hsnap) * hsnap) < 0.001))
    {
        if ((vsnap <= 0.0) || (fabs((double)selfinst->i_y - (double)lrint((double)selfinst->i_y / vsnap) * vsnap) < 0.001))
        {
            Result.val = 1.0;
        }
    }
}

void F_MoveSnap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    float hsnap = YYGetFloat(arg, 0);
    float vsnap = YYGetFloat(arg, 1);
    Command_Snap(selfinst, hsnap, vsnap);
}

void YYGML_move_snap(CInstance* _self, float _x, float _y)
{
    Command_Snap(_self, _x, _y);
}

void F_MoveTowardsPoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    float xx = YYGetFloat(arg, 0);
    float yy = YYGetFloat(arg, 1);
    float sp = YYGetFloat(arg, 2);
    Command_MoveTowards(selfinst, xx, yy, sp);
}

void F_MoveBounceSolid(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    bool adv = YYGetBool(arg, 0);
    Command_Bounce(selfinst, adv, false);
}

void F_MoveBounceAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    bool adv = YYGetBool(arg, 0);
    Command_Bounce(selfinst, adv, true);
}

void F_MoveContact(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    float dir = YYGetFloat(arg, 0);
    if (Command_IsFree(selfinst, selfinst->i_x, selfinst->i_y))
    {
        Command_MoveContact(selfinst, dir, -1.0f, false);
    }
    else
    {
        Command_MoveOutside(selfinst, dir, -1.0f, false);
    }
}

void F_MoveContactSolid(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    float dir     = YYGetFloat(arg, 0);
    float maxdist = YYGetFloat(arg, 1);
    Command_MoveContact(selfinst, dir, maxdist, false);
}

void F_MoveContactAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    float dir     = YYGetFloat(arg, 0);
    float maxdist = YYGetFloat(arg, 1);
    Command_MoveContact(selfinst, dir, maxdist, true);
}

void F_MoveOutsideSolid(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    float dir     = YYGetFloat(arg, 0);
    float maxdist = YYGetFloat(arg, 1);
    Command_MoveOutside(selfinst, dir, maxdist, false);
}

void F_MoveOutsideAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    float dir     = YYGetFloat(arg, 0);
    float maxdist = YYGetFloat(arg, 1);
    Command_MoveOutside(selfinst, dir, maxdist, true);
}

void F_MoveWrap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    bool  hor  = YYGetBool(arg, 0);
    bool  vert = YYGetBool(arg, 1);
    float marg = YYGetFloat(arg, 2);

    if (hor)
    {
        if (selfinst->i_x < -marg)
        {
            selfinst->SetPosition(selfinst->i_x + (float)Run_Room->r_width + (2.0f * marg), selfinst->i_y);
        }
        if (selfinst->i_x > (float)Run_Room->r_width + marg)
        {
            selfinst->SetPosition(selfinst->i_x - (float)Run_Room->r_width - (2.0f * marg), selfinst->i_y);
        }
    }

    if (vert)
    {
        if (selfinst->i_y < -marg)
        {
            selfinst->SetPosition(selfinst->i_x, selfinst->i_y + (float)Run_Room->r_height + (2.0f * marg));
        }
        if (selfinst->i_y > (float)Run_Room->r_height + marg)
        {
            selfinst->SetPosition(selfinst->i_x, selfinst->i_y - (float)Run_Room->r_height - (2.0f * marg));
        }
    }
}

void F_MotionSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    selfinst->SetDirection(YYGetFloat(arg, 0));
    selfinst->SetSpeed(YYGetFloat(arg, 1));
}

void YYGML_motion_set(CInstance* _pSelf, float _dir, float _speed)
{
    _pSelf->SetDirection(_dir);
    _pSelf->SetSpeed(_speed);
}

void F_MotionAdd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    float dir   = YYGetFloat(arg, 0);
    float speed = YYGetFloat(arg, 1);
    selfinst->AddTo_Speed(dir, speed);
}

void F_DistanceToPoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    double xx = YYGetReal(arg, 0);
    double yy = YYGetReal(arg, 1);

    YYRECT* pBBox = selfinst->GetBBox();
    Result.kind = VALUE_REAL;

    double xd = 0.0;
    if (xx > (double)pBBox->right)
    {
        xd = xx - (double)pBBox->right;
    }
    if (xx < (double)pBBox->left)
    {
        xd = xx - (double)pBBox->left;
    }

    double yd = 0.0;
    if (yy > (double)pBBox->bottom)
    {
        yd = yy - (double)pBBox->bottom;
    }
    if (yy < (double)pBBox->top)
    {
        yd = yy - (double)pBBox->top;
    }

    Result.val = sqrt(xd * xd + yd * yd);
}

float FindDist(CInstance* inst, CInstance* selfinst)
{
    if ((inst == NULL) || (inst == selfinst) || inst->GetMarked() || inst->GetDeactivated())
    {
        return 1000000.0f;
    }

    YYRECT* pBBox1 = inst->GetBBox();
    YYRECT* pBBox2 = selfinst->GetBBox();

    int xd = 0;
    if (pBBox1->left > pBBox2->right)
    {
        xd = pBBox1->left - pBBox2->right;
    }
    if (pBBox1->right < pBBox2->left)
    {
        xd = pBBox1->right - pBBox2->left;
    }

    int yd = 0;
    if (pBBox1->top > pBBox2->bottom)
    {
        yd = pBBox1->top - pBBox2->bottom;
    }
    if (pBBox1->bottom < pBBox2->top)
    {
        yd = pBBox1->bottom - pBBox2->top;
    }

    return sqrtf((float)(xd * xd + yd * yd));
}

void F_DistanceToObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 1000000.0;

    int objind = YYGetInt32(arg, 0);
    WithObjIterator iterator(objind, selfinst, otherinst, false);
    while (*iterator != NULL)
    {
        CInstance* pInst = *iterator;
        iterator.Next();
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            double dist = (double)FindDist(pInst, selfinst);
            if (dist <= Result.val)
            {
                Result.val = dist;
            }
        }
    }
}

void F_PathStart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    int   path     = YYGetInt32(arg, 0);
    float speed    = YYGetFloat(arg, 1);
    bool  relative = !YYGetBool(arg, 3);
    int   endact   = YYGetInt32(arg, 2);
    selfinst->Assign_Path(path, speed, 1.0f, 0.0f, relative, endact);
}

void F_PathEnd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;
    (void)arg;

    selfinst->Assign_Path(-1, 0.0f, 1.0f, 0.0f, false, 0);
}

// ============================================================================
// Motion planning functions (`mp_linear_*`, `mp_potential_*`, `mp_grid_*`)
// ============================================================================

void F_MpLinearStep(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    float x        = YYGetFloat(arg, 0);
    float y        = YYGetFloat(arg, 1);
    float speed    = YYGetFloat(arg, 2);
    bool  checkall = YYGetBool(arg, 3);
    Result.val = Motion_Linear_Step(selfinst, x, y, speed, OBJECT_ALL, checkall) ? 1.0 : 0.0;
}

void F_MpPotentialStep(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    float x        = YYGetFloat(arg, 0);
    float y        = YYGetFloat(arg, 1);
    float speed    = YYGetFloat(arg, 2);
    bool  checkall = YYGetBool(arg, 3);
    Result.val = Motion_Potential_Step(selfinst, x, y, speed, OBJECT_ALL, checkall) ? 1.0 : 0.0;
}

void F_MpLinearStepObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    float x      = YYGetFloat(arg, 0);
    float y      = YYGetFloat(arg, 1);
    float speed  = YYGetFloat(arg, 2);
    int   objind = YYGetInt32(arg, 3);
    Result.val = Motion_Linear_Step(selfinst, x, y, speed, objind, true) ? 1.0 : 0.0;
}

void F_MpPotentialStepObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    float x      = YYGetFloat(arg, 0);
    float y      = YYGetFloat(arg, 1);
    float speed  = YYGetFloat(arg, 2);
    int   objind = YYGetInt32(arg, 3);
    Result.val = Motion_Potential_Step(selfinst, x, y, speed, objind, true) ? 1.0 : 0.0;
}

void F_MpPotentialSettings(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float maxrot   = YYGetFloat(arg, 0);
    float stepsize = YYGetFloat(arg, 1);
    float ahead    = YYGetFloat(arg, 2);
    bool  onspot   = YYGetBool(arg, 3);
    Motion_Potential_Settings(maxrot, stepsize, ahead, onspot);
}

void F_MpLinearPath(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (!Path_Exists(ind))
    {
        Error_Show_Action(error_ga0001, false);
        return;
    }

    Result.kind = VALUE_REAL;
    CPath* path     = Path_Data(ind);
    float  xg       = YYGetFloat(arg, 1);
    float  yg       = YYGetFloat(arg, 2);
    float  stepsize = YYGetFloat(arg, 3);
    bool   checkall = YYGetBool(arg, 4);
    Result.val = Motion_Linear_Path(selfinst, path, xg, yg, stepsize, OBJECT_ALL, checkall) ? 1.0 : 0.0;
}

void F_MpPotentialPath(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (!Path_Exists(ind))
    {
        Error_Show_Action(error_ga0001, false);
        return;
    }

    Result.kind = VALUE_REAL;
    CPath* path     = Path_Data(ind);
    float  xg       = YYGetFloat(arg, 1);
    float  yg       = YYGetFloat(arg, 2);
    float  stepsize = YYGetFloat(arg, 3);
    float  lenfact  = YYGetFloat(arg, 4);
    bool   checkall = YYGetBool(arg, 5);
    Result.val = Motion_Potential_Path(selfinst, path, xg, yg, stepsize, lenfact, OBJECT_ALL, checkall) ? 1.0 : 0.0;
}

void F_MpLinearPathObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (!Path_Exists(ind))
    {
        Error_Show_Action(error_ga0001, false);
        return;
    }

    Result.kind = VALUE_REAL;
    CPath* path     = Path_Data(ind);
    float  xg       = YYGetFloat(arg, 1);
    float  yg       = YYGetFloat(arg, 2);
    float  stepsize = YYGetFloat(arg, 3);
    int    objind   = YYGetInt32(arg, 4);
    Result.val = Motion_Linear_Path(selfinst, path, xg, yg, stepsize, objind, true) ? 1.0 : 0.0;
}

void F_MpPotentialPathObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    if (!Path_Exists(ind))
    {
        Error_Show_Action(error_ga0001, false);
        return;
    }

    Result.kind = VALUE_REAL;
    CPath* path     = Path_Data(ind);
    float  xg       = YYGetFloat(arg, 1);
    float  yg       = YYGetFloat(arg, 2);
    float  stepsize = YYGetFloat(arg, 3);
    float  lenfact  = YYGetFloat(arg, 4);
    int    objind   = YYGetInt32(arg, 5);
    Result.val = Motion_Potential_Path(selfinst, path, xg, yg, stepsize, lenfact, objind, true) ? 1.0 : 0.0;
}

void F_MpGridCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int left   = YYGetInt32(arg, 0);
    int top    = YYGetInt32(arg, 1);
    int hcells = YYGetInt32(arg, 2);
    int vcells = YYGetInt32(arg, 3);
    int cellw  = YYGetInt32(arg, 4);
    int cellh  = YYGetInt32(arg, 5);
    Result.val = (double)Motion_Grid_Create(left, top, hcells, vcells, cellw, cellh);
}

void F_MpGridDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Motion_Grid_Destroy(YYGetInt32(arg, 0));
}

void F_MpGridClearAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Motion_Grid_ClearAll(YYGetInt32(arg, 0));
}

void F_MpGridClearCell(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    int h  = YYGetInt32(arg, 1);
    int v  = YYGetInt32(arg, 2);
    Motion_Grid_ClearCell(id, h, v);
}

void F_MpGridClearRectangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    int x1 = YYGetInt32(arg, 1);
    int y1 = YYGetInt32(arg, 2);
    int x2 = YYGetInt32(arg, 3);
    int y2 = YYGetInt32(arg, 4);
    Motion_Grid_ClearRectangle(id, x1, y1, x2, y2);
}

void F_MpGridAddCell(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    int h  = YYGetInt32(arg, 1);
    int v  = YYGetInt32(arg, 2);
    Motion_Grid_AddCell(id, h, v);
}

void F_MpGridGetCell(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int id = YYGetInt32(arg, 0);
    int h  = YYGetInt32(arg, 1);
    int v  = YYGetInt32(arg, 2);
    Result.val = (double)Motion_Grid_GetCell(id, h, v);
}

void F_MpGridAddRectangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int id = YYGetInt32(arg, 0);
    int x1 = YYGetInt32(arg, 1);
    int y1 = YYGetInt32(arg, 2);
    int x2 = YYGetInt32(arg, 3);
    int y2 = YYGetInt32(arg, 4);
    Motion_Grid_AddRectangle(id, x1, y1, x2, y2);
}

void F_MpGridAddInstances(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)argc;

    int  id     = YYGetInt32(arg, 0);
    int  objind = YYGetInt32(arg, 1);
    bool prec   = YYGetBool(arg, 2);

    WithObjIterator iterator(objind, selfinst, otherinst, false);
    while (*iterator != NULL)
    {
        CInstance* pInst = *iterator;
        iterator.Next();
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            Motion_Grid_AddInstance(id, pInst, prec);
        }
    }
}

void F_MpGridPath(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int pathind = YYGetInt32(arg, 1);
    if (!Path_Exists(pathind))
    {
        Error_Show_Action(error_ga0001, false);
        return;
    }

    Result.kind = VALUE_REAL;
    int    id        = YYGetInt32(arg, 0);
    CPath* path      = Path_Data(pathind);
    int    xs        = YYGetInt32(arg, 2);
    int    ys        = YYGetInt32(arg, 3);
    int    xg        = YYGetInt32(arg, 4);
    int    yg        = YYGetInt32(arg, 5);
    bool   allowdiag = YYGetBool(arg, 6);
    Result.val = Motion_Grid_Path(id, path, xs, ys, xg, yg, allowdiag) ? 1.0 : 0.0;
}

void F_MpGridDraw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Motion_Grid_Draw(YYGetInt32(arg, 0));
}

void F_MpGrid_to_DSGrid(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int src  = YYGetInt32(arg, 0);
    int dest = YYGetInt32(arg, 1);
    Motion_Grid_to_dsGrid(src, dest);
}

// ============================================================================
// Collision query functions & sorted collision list helper
// ============================================================================

struct SortEl
{
    /* +0x0000 */ int   instanceId;
    /* +0x0004 */ float distance;
};

YY_LAYOUT_ASSERT(sizeof(SortEl) == 8,                    "SortEl size mismatch");
YY_LAYOUT_ASSERT(offsetof(SortEl, instanceId) == 0x00,   "SortEl::instanceId offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SortEl, distance)   == 0x04,   "SortEl::distance offset mismatch");

void F_CollisionPoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    float x         = YYGetFloat(arg, 0);
    float y         = YYGetFloat(arg, 1);
    int   objectind = YYGetInt32(arg, 2);
    bool  prec      = YYGetBool(arg, 3);
    bool  notme     = YYGetBool(arg, 4);

    CInstance* pInst = Command_CollisionPoint(selfinst, x, y, objectind, prec, notme, NULL);
    Result.kind = VALUE_REAL;
    Result.val  = (pInst != NULL) ? (double)pInst->i_id : (double)OBJECT_NOONE;
}

int SortFunc(const void* pA, const void* pB)
{
    const SortEl* a = (const SortEl*)pA;
    const SortEl* b = (const SortEl*)pB;
    float diff = a->distance - b->distance;
    if (diff < 0.0f)
    {
        return -1;
    }
    return (diff > 0.0f) ? 1 : 0;
}

void AppendCollisionResults(CDS_List* pInstList, CDS_List* pDestList, float _px, float _py, bool _bSorted)
{
    int count = pInstList->Size();
    if (count == 0)
    {
        return;
    }

    if (_bSorted)
    {
        SortEl* pSort = (SortEl*)MemoryManager::Alloc((size_t)(count * (int)sizeof(SortEl)), __FILE__, __LINE__, false);
        for (int i = 0; i < count; ++i)
        {
            CInstance* pInst = (CInstance*)pInstList->GetValue(i)->ptr;
            float dx = pInst->i_x - _px;
            float dy = pInst->i_y - _py;
            pSort[i].instanceId = pInst->i_id;
            pSort[i].distance   = (dx * dx) + (dy * dy);
        }

        qsort(pSort, (size_t)count, sizeof(SortEl), SortFunc);

        for (int i = 0; i < count; ++i)
        {
            RValue val;
            val.kind = VALUE_REAL;
            val.val  = (double)pSort[i].instanceId;
            pDestList->Add(&val);
        }

        MemoryManager::Free(pSort);
    }
    else
    {
        for (int i = 0; i < count; ++i)
        {
            CInstance* pInst = (CInstance*)pInstList->GetValue(i)->ptr;
            RValue val;
            val.kind = VALUE_REAL;
            val.val  = (double)pInst->i_id;
            pDestList->Add(&val);
        }
    }
}

void F_CollisionPointList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    CDS_List* pDestList = F_DsListGetCDS(YYGetInt32(arg, 5));
    if (pDestList == NULL)
    {
        return;
    }

    bool  bSorted = YYGetBool(arg, 6);
    float x       = YYGetFloat(arg, 0);
    float y       = YYGetFloat(arg, 1);

    CDS_List* pInstList = new CDS_List();
    int  objectind = YYGetInt32(arg, 2);
    bool prec      = YYGetBool(arg, 3);
    bool notme     = YYGetBool(arg, 4);

    Command_CollisionPoint(selfinst, x, y, objectind, prec, notme, pInstList);
    int num = pInstList->Size();
    AppendCollisionResults(pInstList, pDestList, x, y, bSorted);
    delete pInstList;

    Result.kind = VALUE_REAL;
    Result.val  = (double)num;
}

void F_CollisionRectangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    float x1        = YYGetFloat(arg, 0);
    float y1        = YYGetFloat(arg, 1);
    float x2        = YYGetFloat(arg, 2);
    float y2        = YYGetFloat(arg, 3);
    int   objectind = YYGetInt32(arg, 4);
    bool  prec      = YYGetBool(arg, 5);
    bool  notme     = YYGetBool(arg, 6);

    CInstance* pInst = Command_CollisionRectangle(selfinst, x1, y1, x2, y2, objectind, prec, notme, NULL);
    Result.kind = VALUE_REAL;
    Result.val  = (pInst != NULL) ? (double)pInst->i_id : (double)OBJECT_NOONE;
}

void F_CollisionRectangleList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    CDS_List* pDestList = F_DsListGetCDS(YYGetInt32(arg, 7));
    if (pDestList == NULL)
    {
        return;
    }

    bool  bSorted = YYGetBool(arg, 8);
    float x1      = YYGetFloat(arg, 0);
    float y1      = YYGetFloat(arg, 1);
    float x2      = YYGetFloat(arg, 2);
    float y2      = YYGetFloat(arg, 3);

    CDS_List* pInstList = new CDS_List();
    int  objectind = YYGetInt32(arg, 4);
    bool prec      = YYGetBool(arg, 5);
    bool notme     = YYGetBool(arg, 6);

    Command_CollisionRectangle(selfinst, x1, y1, x2, y2, objectind, prec, notme, pInstList);
    int num = pInstList->Size();
    AppendCollisionResults(pInstList, pDestList, (x1 + x2) * 0.5f, (y1 + y2) * 0.5f, bSorted);
    delete pInstList;

    Result.kind = VALUE_REAL;
    Result.val  = (double)num;
}

void F_CollisionEllipse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    float x1        = YYGetFloat(arg, 0);
    float y1        = YYGetFloat(arg, 1);
    float x2        = YYGetFloat(arg, 2);
    float y2        = YYGetFloat(arg, 3);
    int   objectind = YYGetInt32(arg, 4);
    bool  prec      = YYGetBool(arg, 5);
    bool  notme     = YYGetBool(arg, 6);

    CInstance* pInst = Command_CollisionEllipse(selfinst, x1, y1, x2, y2, objectind, prec, notme, NULL);
    Result.kind = VALUE_REAL;
    Result.val  = (pInst != NULL) ? (double)pInst->i_id : (double)OBJECT_NOONE;
}

void F_CollisionEllipseList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    CDS_List* pDestList = F_DsListGetCDS(YYGetInt32(arg, 7));
    if (pDestList == NULL)
    {
        return;
    }

    bool  bSorted = YYGetBool(arg, 8);
    float x1      = YYGetFloat(arg, 0);
    float y1      = YYGetFloat(arg, 1);
    float x2      = YYGetFloat(arg, 2);
    float y2      = YYGetFloat(arg, 3);

    CDS_List* pInstList = new CDS_List();
    int  objectind = YYGetInt32(arg, 4);
    bool prec      = YYGetBool(arg, 5);
    bool notme     = YYGetBool(arg, 6);

    Command_CollisionEllipse(selfinst, x1, y1, x2, y2, objectind, prec, notme, pInstList);
    int num = pInstList->Size();
    AppendCollisionResults(pInstList, pDestList, (x1 + x2) * 0.5f, (y1 + y2) * 0.5f, bSorted);
    delete pInstList;

    Result.kind = VALUE_REAL;
    Result.val  = (double)num;
}

void F_CollisionCircle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    float xc        = YYGetFloat(arg, 0);
    float yc        = YYGetFloat(arg, 1);
    float rad       = YYGetFloat(arg, 2);
    int   objectind = YYGetInt32(arg, 3);
    bool  prec      = YYGetBool(arg, 4);
    bool  notme     = YYGetBool(arg, 5);

    CInstance* pInst = Command_CollisionEllipse(selfinst, xc - rad, yc - rad, xc + rad, yc + rad, objectind, prec, notme, NULL);
    Result.kind = VALUE_REAL;
    Result.val  = (pInst != NULL) ? (double)pInst->i_id : (double)OBJECT_NOONE;
}

void F_CollisionCircleList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    CDS_List* pDestList = F_DsListGetCDS(YYGetInt32(arg, 6));
    if (pDestList == NULL)
    {
        return;
    }

    (void)pDestList->Size();

    float xc        = YYGetFloat(arg, 0);
    float yc        = YYGetFloat(arg, 1);
    float rad       = YYGetFloat(arg, 2);
    int   objectind = YYGetInt32(arg, 3);
    bool  prec      = YYGetBool(arg, 4);
    bool  notme     = YYGetBool(arg, 5);
    bool  bSorted   = YYGetBool(arg, 7);

    CDS_List* pInstList = new CDS_List();
    Command_CollisionEllipse(selfinst, xc - rad, yc - rad, xc + rad, yc + rad, objectind, prec, notme, pInstList);
    int num = pInstList->Size();
    AppendCollisionResults(pInstList, pDestList, xc, yc, bSorted);
    delete pInstList;

    Result.kind = VALUE_REAL;
    Result.val  = (double)num;
}

void F_CollisionLine(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    float x1        = YYGetFloat(arg, 0);
    float y1        = YYGetFloat(arg, 1);
    float x2        = YYGetFloat(arg, 2);
    float y2        = YYGetFloat(arg, 3);
    int   objectind = YYGetInt32(arg, 4);
    bool  prec      = YYGetBool(arg, 5);
    bool  notme     = YYGetBool(arg, 6);

    CInstance* pInst = Command_CollisionLine(selfinst, x1, y1, x2, y2, objectind, prec, notme, NULL);
    Result.kind = VALUE_REAL;
    Result.val  = (pInst != NULL) ? (double)pInst->i_id : (double)OBJECT_NOONE;
}

void F_CollisionLineList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    CDS_List* pDestList = F_DsListGetCDS(YYGetInt32(arg, 7));
    if (pDestList == NULL)
    {
        return;
    }

    float x1        = YYGetFloat(arg, 0);
    float y1        = YYGetFloat(arg, 1);
    float x2        = YYGetFloat(arg, 2);
    float y2        = YYGetFloat(arg, 3);
    int   objectind = YYGetInt32(arg, 4);
    bool  prec      = YYGetBool(arg, 5);
    bool  notme     = YYGetBool(arg, 6);
    bool  bSorted   = YYGetBool(arg, 8);

    CDS_List* pInstList = new CDS_List();
    Command_CollisionLine(selfinst, x1, y1, x2, y2, objectind, prec, notme, pInstList);
    int num = pInstList->Size();
    AppendCollisionResults(pInstList, pDestList, x1, y1, bSorted);
    delete pInstList;

    Result.kind = VALUE_REAL;
    Result.val  = (double)num;
}

// ============================================================================
// Instance lookup, creation, destruction, and mutation functions
// ============================================================================

void F_InstanceFind(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;

    int objind = YYGetInt32(arg, 0);
    int n      = YYGetInt32(arg, 1);

    WithObjIterator iterator(objind, selfinst, otherinst, false);
    int count = -1;
    CInstance* pFound = NULL;

    do
    {
        CInstance* pInst = *iterator;
        pFound = NULL;
        if (pInst == NULL)
        {
            break;
        }
        pFound = pInst;
        iterator.Next();
        if (!pFound->GetMarked() && !pFound->GetDeactivated())
        {
            ++count;
        }
    }
    while (count != n);

    if (g_fJSGarbageCollection)
    {
        Result.kind = VALUE_OBJECT;
        Result.pObj = pFound;
    }
    else
    {
        Result.kind = VALUE_REAL;
        Result.val  = (pFound != NULL) ? (double)pFound->i_id : (double)OBJECT_NOONE;
    }
}

void F_InstanceExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;

    Result.kind = VALUE_REAL;
    int objind = YYGetInt32(arg, 0);

    WithObjIterator iterator(objind, selfinst, otherinst, false);
    while (*iterator != NULL)
    {
        CInstance* pInst = *iterator;
        iterator.Next();
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            Result.val = 1.0;
            return;
        }
    }
    Result.val = 0.0;
}

bool YYGML_instance_waiting_for_activation(int _objind)
{
    for (int i = 0; i < g_InstanceActivateDeactive.Count; ++i)
    {
        CInstance* pInst = g_InstanceActivateDeactive[i];
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if (pInst->IsAncestor(_objind))
            {
                return true;
            }
        }
    }
    return false;
}

bool YYGML_instance_exists(CInstance* pSelf, CInstance* pOther, int _objind)
{
    WithObjIterator iterator(_objind, pSelf, pOther, false);
    while (*iterator != NULL)
    {
        CInstance* pInst = *iterator;
        iterator.Next();
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            return true;
        }
    }
    return false;
}

void F_InstanceNumber(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;

    int objind = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = (double)YYGML_instance_number(selfinst, otherinst, objind);
}

int YYGML_instance_number(CInstance* _pSelf, CInstance* _pOther, int _objind)
{
    if (_objind == OBJECT_OTHER)
    {
        if (_pOther != NULL)
        {
            return (!_pOther->GetMarked() && !_pOther->GetDeactivated()) ? 1 : 0;
        }
        return 0;
    }
    else if (_objind == OBJECT_SELF)
    {
        if (_pSelf != NULL)
        {
            return (!_pSelf->GetMarked() && !_pSelf->GetDeactivated()) ? 1 : 0;
        }
        return 0;
    }
    else
    {
        return Command_InstanceNumber(_objind);
    }
}

void F_InstancePosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x         = YYGetFloat(arg, 0);
    float y         = YYGetFloat(arg, 1);
    int   objectind = YYGetInt32(arg, 2);

    CInstance* pInst = Command_InstancePosition(x, y, objectind, NULL);
    Result.kind = VALUE_REAL;
    Result.val  = (pInst != NULL) ? (double)pInst->i_id : (double)OBJECT_NOONE;
}

void F_InstancePositionList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    CDS_List* pDestList = F_DsListGetCDS(YYGetInt32(arg, 3));
    if (pDestList == NULL)
    {
        return;
    }

    bool  bSorted = YYGetBool(arg, 4);
    float x       = YYGetFloat(arg, 0);
    float y       = YYGetFloat(arg, 1);

    CDS_List* pInstList = new CDS_List();
    int objectind = YYGetInt32(arg, 2);

    Command_InstancePosition(x, y, objectind, pInstList);
    int num = pInstList->Size();
    AppendCollisionResults(pInstList, pDestList, x, y, bSorted);
    delete pInstList;

    Result.kind = VALUE_REAL;
    Result.val  = (double)num;
}

void F_InstanceNearest(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x         = YYGetFloat(arg, 0);
    float y         = YYGetFloat(arg, 1);
    int   objectind = YYGetInt32(arg, 2);

    CInstance* pInst = Command_InstanceNearest(x, y, objectind);
    Result.kind = VALUE_REAL;
    Result.val  = (pInst != NULL) ? (double)pInst->i_id : (double)OBJECT_NOONE;
}

void F_InstanceFurthest(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x         = YYGetFloat(arg, 0);
    float y         = YYGetFloat(arg, 1);
    int   objectind = YYGetInt32(arg, 2);

    CInstance* pInst = Command_InstanceFurthest(x, y, objectind);
    Result.kind = VALUE_REAL;
    Result.val  = (pInst != NULL) ? (double)pInst->i_id : (double)OBJECT_NOONE;
}

void F_InstancePlace(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    float x         = YYGetFloat(arg, 0);
    float y         = YYGetFloat(arg, 1);
    int   objectind = YYGetInt32(arg, 2);

    CInstance* pInst = Command_InstancePlace(selfinst, x, y, objectind, NULL);
    Result.kind = VALUE_REAL;
    Result.val  = (pInst != NULL) ? (double)pInst->i_id : (double)OBJECT_NOONE;
}

void F_InstancePlaceList(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    CDS_List* pDestList = F_DsListGetCDS(YYGetInt32(arg, 3));
    if (pDestList == NULL)
    {
        return;
    }

    bool  bSorted = YYGetBool(arg, 4);
    float x       = YYGetFloat(arg, 0);
    float y       = YYGetFloat(arg, 1);

    CDS_List* pInstList = new CDS_List();
    int objectind = YYGetInt32(arg, 2);

    Command_InstancePlace(selfinst, x, y, objectind, pInstList);
    int num = pInstList->Size();
    AppendCollisionResults(pInstList, pDestList, x, y, bSorted);
    delete pInstList;

    Result.kind = VALUE_REAL;
    Result.val  = (double)num;
}

void F_InstanceCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   objind = YYGetInt32(arg, 2);
    float x      = YYGetFloat(arg, 0);
    float y      = YYGetFloat(arg, 1);

    CInstance* pInst = Command_Create(objind, x, y);
    if (g_fJSGarbageCollection)
    {
        Result.kind = VALUE_OBJECT;
        Result.pObj = pInst;
    }
    else
    {
        Result.kind = VALUE_REAL;
        Result.val  = (pInst != NULL) ? (double)pInst->i_id : -1.0;
    }
}

int YYGML_instance_create(float _x, float _y, int _objind)
{
    CInstance* pInst = Command_Create(_objind, _x, _y);
    return (pInst != NULL) ? pInst->i_id : -1;
}

void F_InstanceCreateDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   objind = YYGetInt32(arg, 3);
    float x      = YYGetFloat(arg, 0);
    float y      = YYGetFloat(arg, 1);
    int   depth  = YYGetInt32(arg, 2);

    CInstance* pInst = Command_Create_Depth(objind, x, y, depth);
    if (g_fJSGarbageCollection)
    {
        Result.kind = VALUE_OBJECT;
        Result.pObj = pInst;
    }
    else
    {
        Result.kind = VALUE_REAL;
        Result.val  = (pInst != NULL) ? (double)pInst->i_id : -1.0;
    }
}

void F_InstanceCreateLayer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int   kind   = arg[2].kind;
    int   objind = YYGetInt32(arg, 3);
    float x      = YYGetFloat(arg, 0);
    float y      = YYGetFloat(arg, 1);

    CInstance* pInstance = NULL;
    if (kind == VALUE_STRING)
    {
        const char* pLayerName = YYGetString(arg, 2);
        pInstance = Command_Create_Layer(objind, x, y, pLayerName);
    }
    else
    {
        int layerID = YYGetInt32(arg, 2);
        pInstance = Command_Create_Layer(objind, x, y, layerID);
    }

    if (g_fJSGarbageCollection)
    {
        Result.kind = VALUE_OBJECT;
        Result.pObj = pInstance;
    }
    else
    {
        Result.kind = VALUE_REAL;
        Result.val  = (pInstance != NULL) ? (double)pInstance->i_id : (double)OBJECT_NOONE;
    }
}

void F_InstanceCopy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    CInstance* newinst = Run_Room->AddInstance(selfinst->GetX(), selfinst->GetY(), selfinst->GetObjectIndex());
    int id = newinst->GetID();
    newinst->Assign(selfinst, true);
    newinst->SetIDEx(id);
    g_InstanceChangeDepth.AddDupCheck(newinst);

    if (YYGetBool(arg, 0))
    {
        Perform_Event(newinst, newinst, EVENT_PRE_CREATE, 0);
        Perform_Event(newinst, newinst, EVENT_CREATE, 0);
        newinst->SetCreated(true);
    }

    Result.kind = VALUE_REAL;
    Result.val  = (double)id;
}

void DoDestroy(CInstance* pInstance, bool fExecuteEvent)
{
    if ((pInstance != NULL) && !pInstance->GetMarked() && !pInstance->GetDeactivated())
    {
        if (fExecuteEvent)
        {
            Command_Destroy(pInstance);
        }
        else
        {
            Perform_Event(pInstance, pInstance, EVENT_CLEAN_UP, 0);
            pInstance->SetMarked(true);
        }
    }
}

void DoInstanceDestroy(CInstance* selfinst, CInstance* otherinst, int id, bool fExecuteEvent)
{
    WithObjIterator iterator(id, selfinst, otherinst, false);
    while (*iterator != NULL)
    {
        CInstance* pInstance = *iterator;
        DoDestroy(pInstance, fExecuteEvent);
        iterator.Next();
    }
}

void F_InstanceDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;

    int  id            = OBJECT_SELF;
    bool fExecuteEvent = true;

    if (argc >= 2)
    {
        fExecuteEvent = YYGetBool(arg, 1);
    }
    if (argc > 0)
    {
        id = YYGetInt32(arg, 0);
    }

    DoInstanceDestroy(selfinst, otherinst, id, fExecuteEvent);
}

void YYGML_instance_destroy(CInstance* selfinst, CInstance* otherinst, int argc, YYRValue** arg)
{
    int  id            = OBJECT_SELF;
    bool fExecuteEvent = true;

    if (argc >= 2)
    {
        fExecuteEvent = BOOL_RValue(arg[1]);
    }
    if (argc > 0)
    {
        id = INT32_RValue(arg[0]);
    }

    DoInstanceDestroy(selfinst, otherinst, id, fExecuteEvent);
}

void F_InstanceChange(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    int  objind        = YYGetInt32(arg, 0);
    bool performevents = YYGetBool(arg, 1);
    Command_Change(selfinst, objind, performevents);
}

void YYGML_instance_change(CInstance* _self, int _objind, bool _performEvents)
{
    Command_Change(_self, _objind, _performEvents);
}

void F_InstanceSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    Command_SetSprite(selfinst, YYGetInt32(arg, 0));
}

void F_InstanceIdGet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;

    GV_InstanceId(selfinst, YYGetInt32(arg, 0), &Result);
}

// ============================================================================
// Position query & mutation functions
// ============================================================================

void F_PositionDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    Command_DestroyAt(x, y);
}

void F_PositionChange(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x             = YYGetFloat(arg, 0);
    float y             = YYGetFloat(arg, 1);
    int   objectind     = YYGetInt32(arg, 2);
    bool  performevents = YYGetBool(arg, 3);
    Command_ChangeAt(x, y, objectind, performevents);
}

void F_PositionEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    Result.val = Command_ObjectAt(x, y, OBJECT_ALL) ? 0.0 : 1.0;
}

static bool s_result = false;
static int  s_positionMeetingX = 0;
static int  s_positionMeetingY = 0;

bool collisionResultPM(CInstance* inst2, void* _context)
{
    int objind = (int)(intptr_t)_context;
    if (!CollisionIsRemoved(inst2)
        && !inst2->GetMarked()
        && !inst2->GetDeactivated()
        && (inst2->m_kind == OBJECT_KIND_CINSTANCE))
    {
        if (objind >= 100000)
        {
            if (inst2->i_id != objind)
            {
                return true;
            }
        }
        else
        {
            CObjectGM* pObj = inst2->GetObj();
            if ((pObj->GetID() != objind) && !pObj->IsDecendentOf(objind))
            {
                return true;
            }
        }

        if (inst2->Collision_Point((float)s_positionMeetingX, (float)s_positionMeetingY, true))
        {
            s_result = true;
            return false;
        }
    }
    return true;
}

void F_PositionMeeting(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;

    int ind = YYGetInt32(arg, 2);
    Result.val  = 0.0;
    Result.kind = VALUE_BOOL;

    if (ind == OBJECT_SELF && selfinst != NULL)
    {
        ind = selfinst->GetID();
    }
    if (ind == OBJECT_OTHER && otherinst != NULL)
    {
        ind = otherinst->GetID();
    }

    CObjectGM* pObj = NULL;
    int col = ShouldUseFastCollision(ind, &pObj);
    if (col == COLLISION_USE_ORIGINAL_COLLISION)
    {
        float x = YYGetFloat(arg, 0);
        float y = YYGetFloat(arg, 1);
        Result.val = Command_ObjectAt(x, y, ind) ? 1.0 : 0.0;
    }
    else if (col == COLLISION_USE_TREE_COLLISION)
    {
        UpdateTree();
        int x = YYGetInt32(arg, 0);
        int y = YYGetInt32(arg, 1);
        s_result           = false;
        s_positionMeetingX = x;
        s_positionMeetingY = y;
        int bbmin[2] = { x, y };
        int bbmax[2] = { x, y };
        g_tree->Search(bbmin, bbmax, collisionResultPM, (void*)(intptr_t)ind);
        Result.val = s_result ? 1.0 : 0.0;
    }
}

bool YYGML_position_meeting(CInstance* _self, CInstance* _other, float _x, float _y, int ind)
{
    if (ind == OBJECT_SELF && _self != NULL)
    {
        ind = _self->GetID();
    }
    if (ind == OBJECT_OTHER && _other != NULL)
    {
        ind = _other->GetID();
    }

    CObjectGM* pObj = NULL;
    int col = ShouldUseFastCollision(ind, &pObj);
    if (col == COLLISION_USE_ORIGINAL_COLLISION)
    {
        return Command_ObjectAt(_x, _y, ind);
    }
    else if (col == COLLISION_USE_TREE_COLLISION)
    {
        UpdateTree();
        s_result           = false;
        s_positionMeetingX = (int)_x;
        s_positionMeetingY = (int)_y;
        int bbmin[2] = { (int)_x, (int)_y };
        int bbmax[2] = { (int)_x, (int)_y };
        g_tree->Search(bbmin, bbmax, collisionResultPM, (void*)(intptr_t)ind);
        return s_result;
    }

    return false;
}

// ============================================================================
// Instance activation & deactivation region helpers
// ============================================================================

struct _instance_region
{
    /* +0x0000 */ bool  wantinside;
    /* +0x0004 */ float x;
    /* +0x0008 */ float y;
    /* +0x000c */ float x_width;
    /* +0x0010 */ float y_height;
};

YY_LAYOUT_ASSERT(sizeof(_instance_region) == 20,                   "_instance_region size mismatch");
YY_LAYOUT_ASSERT(offsetof(_instance_region, wantinside) == 0x00,   "_instance_region::wantinside offset mismatch");
YY_LAYOUT_ASSERT(offsetof(_instance_region, x)          == 0x04,   "_instance_region::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(_instance_region, y)          == 0x08,   "_instance_region::y offset mismatch");
YY_LAYOUT_ASSERT(offsetof(_instance_region, x_width)    == 0x0c,   "_instance_region::x_width offset mismatch");
YY_LAYOUT_ASSERT(offsetof(_instance_region, y_height)   == 0x10,   "_instance_region::y_height offset mismatch");

static _instance_region g_instanceRegion;

void InstanceRegionActivate(CInstance* pInstance)
{
    bool isoutside = false;
    if (Sprite_Exists(pInstance->GetSpriteIndex()) || Sprite_Exists(pInstance->GetMaskIndex()))
    {
        YYRECT* r = pInstance->GetBBox();
        if (((float)r->right  < g_instanceRegion.x)
            || ((float)r->left   > g_instanceRegion.x_width)
            || ((float)r->bottom < g_instanceRegion.y)
            || ((float)r->top    > g_instanceRegion.y_height))
        {
            isoutside = true;
        }
    }
    else
    {
        if ((pInstance->GetX() < g_instanceRegion.x)
            || (pInstance->GetX() > g_instanceRegion.x_width)
            || (pInstance->GetY() < g_instanceRegion.y)
            || (pInstance->GetY() > g_instanceRegion.y_height))
        {
            isoutside = true;
        }
    }

    if (isoutside != g_instanceRegion.wantinside)
    {
        if (!pInstance->GetMarked() && pInstance->GetDeactivated())
        {
            g_InstanceActivateDeactive.Add(pInstance);
            pInstance->SetDeactivated(false);
        }
    }
}

void InstanceRegionDeactivate(CInstance* pInstance)
{
    if (!pInstance->GetMarked() && !pInstance->GetDeactivated())
    {
        YYRECT* r = pInstance->GetBBox();
        bool isoutside = false;
        if (((float)r->right  < g_instanceRegion.x)
            || ((float)r->left   > g_instanceRegion.x_width)
            || ((float)r->bottom < g_instanceRegion.y)
            || ((float)r->top    > g_instanceRegion.y_height))
        {
            isoutside = true;
        }

        if (isoutside != g_instanceRegion.wantinside)
        {
            g_InstanceActivateDeactive.Add(pInstance);
            pInstance->SetDeactivated(true);
        }
    }
}

class CObjectSet
{
public:
    /* +0x0000 */ RValue arr;

    CObjectSet(RValue& rv)
    {
        arr.kind = VALUE_UNSET;
        if (KIND_RValue(&rv) == VALUE_ARRAY)
        {
            COPY_RValue(&arr, &rv);
        }
    }

    bool Contains(CInstance* ci)
    {
        if (arr.kind == VALUE_UNSET)
        {
            return false;
        }
        if (arr.pRefArray->pArray->length <= 0)
        {
            return false;
        }
        RValue*    rvs    = arr.pRefArray->pArray->arr;
        CObjectGM* ci_obj = ci->GetObj();
        for (int i = 0; i < arr.pRefArray->pArray->length; ++i)
        {
            double v = rvs[i].val;
            if (((double)ci->i_objectindex == v) || ((double)ci->i_id == v))
            {
                return true;
            }
            if (Object_Data((int)v) != NULL)
            {
                if (ci_obj->IsDecendentOf((int)v))
                {
                    return true;
                }
            }
        }
        return false;
    }
};

YY_LAYOUT_ASSERT(sizeof(CObjectSet) == 16,               "CObjectSet size mismatch");
YY_LAYOUT_ASSERT(offsetof(CObjectSet, arr) == 0x00,      "CObjectSet::arr offset mismatch");

CObjectSet* g_instanceRegionActivateSet   = NULL;
CObjectSet* g_instanceRegionDeactivateSet = NULL;

void InstanceRegionDeactivateSpecial(CInstance* pInstance)
{
    if (pInstance->GetMarked())
    {
        return;
    }

    if (pInstance->GetDeactivated())
    {
        if (g_instanceRegionActivateSet->Contains(pInstance))
        {
            g_InstanceActivateDeactive.Add(pInstance);
            pInstance->SetDeactivated(false);
        }
        return;
    }

    if (g_instanceRegionDeactivateSet->Contains(pInstance))
    {
        g_InstanceActivateDeactive.Add(pInstance);
        pInstance->SetDeactivated(true);
        return;
    }

    if (g_instanceRegionActivateSet->Contains(pInstance))
    {
        return;
    }

    YYRECT* r = pInstance->GetBBox();
    bool isoutside = false;
    if (((float)r->right  < g_instanceRegion.x)
        || ((float)r->left   > g_instanceRegion.x_width)
        || ((float)r->bottom < g_instanceRegion.y)
        || ((float)r->top    > g_instanceRegion.y_height))
    {
        isoutside = true;
    }

    if (isoutside != g_instanceRegion.wantinside)
    {
        g_InstanceActivateDeactive.Add(pInstance);
        pInstance->SetDeactivated(true);
    }
}

List<CInstance*>* GetActiveList(void (*ptCallbackFn)(CInstance*))
{
    if (g_ActiveDeactiveList == NULL)
    {
        g_ActiveDeactiveList = new List<CInstance*>();
    }
    g_ActiveDeactiveList->Clear();

    CInstance* pInst = Run_Room->m_Active.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->GetNext();
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if (ptCallbackFn != NULL)
            {
                ptCallbackFn(pInst);
            }
            else
            {
                g_ActiveDeactiveList->Add(pInst);
            }
        }
        pInst = pNext;
    }

    pInst = Run_Room->m_Deactive.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->GetNext();
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if (ptCallbackFn != NULL)
            {
                ptCallbackFn(pInst);
            }
            else
            {
                g_ActiveDeactiveList->Add(pInst);
            }
        }
        pInst = pNext;
    }

    return g_ActiveDeactiveList;
}

List<CInstance*>* GetDeactiveList(void (*ptCallbackFn)(CInstance*))
{
    if (g_ActiveDeactiveList == NULL)
    {
        g_ActiveDeactiveList = new List<CInstance*>();
    }
    g_ActiveDeactiveList->Clear();

    CInstance* pInst = Run_Room->m_Active.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->GetNext();
        if (!pInst->GetMarked() && pInst->GetDeactivated())
        {
            if (ptCallbackFn != NULL)
            {
                ptCallbackFn(pInst);
            }
            g_ActiveDeactiveList->Add(pInst);
        }
        pInst = pNext;
    }

    pInst = Run_Room->m_Deactive.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->GetNext();
        if (!pInst->GetMarked() && pInst->GetDeactivated())
        {
            if (ptCallbackFn != NULL)
            {
                ptCallbackFn(pInst);
            }
            g_ActiveDeactiveList->Add(pInst);
        }
        pInst = pNext;
    }

    return g_ActiveDeactiveList;
}

// ============================================================================
// Instance activation & deactivation GML functions
// ============================================================================

void F_InstanceDeactivateAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    List<CInstance*>* pList = GetActiveList(NULL);
    for (int i = 0; i < pList->Count; ++i)
    {
        CInstance* pInst = (*pList)[i];
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            g_InstanceActivateDeactive.Add(pInst);
            pInst->SetDeactivated(true);
        }
    }

    if (selfinst != NULL && YYGetBool(arg, 0) && !selfinst->GetMarked())
    {
        g_InstanceActivateDeactive.Add(selfinst);
        selfinst->SetDeactivated(false);
    }
}

void F_InstanceDeactivateObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)argc;

    int objind = YYGetInt32(arg, 0);
    List<CInstance*> list;

    WithObjIterator iterator(objind, selfinst, otherinst, false);
    while (*iterator != NULL)
    {
        CInstance* pInst = *iterator;
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            list.Add(pInst);
            pInst->SetDeactivated(true);
        }
        iterator.Next();
    }

    for (int i = 0; i < list.Count; ++i)
    {
        g_InstanceActivateDeactive.Add(list[i]);
    }
}

void F_InstanceDeactivateRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    g_instanceRegion.wantinside = YYGetBool(arg, 4);
    g_instanceRegion.x          = YYGetFloat(arg, 0);
    g_instanceRegion.y          = YYGetFloat(arg, 1);
    g_instanceRegion.x_width    = g_instanceRegion.x + YYGetFloat(arg, 2);
    g_instanceRegion.y_height   = g_instanceRegion.y + YYGetFloat(arg, 3);

    bool notme = YYGetBool(arg, 5);
    GetActiveList(InstanceRegionDeactivate);

    if (selfinst != NULL && notme && !selfinst->GetMarked() && selfinst->GetDeactivated())
    {
        g_InstanceActivateDeactive.Add(selfinst);
        selfinst->SetDeactivated(false);
    }
}

void F_InstanceActivateAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    List<CInstance*>* pList = GetDeactiveList(NULL);
    for (int i = 0; i < pList->Count; ++i)
    {
        CInstance* pInst = (*pList)[i];
        if (!pInst->GetMarked() && pInst->GetDeactivated())
        {
            g_InstanceActivateDeactive.Add(pInst);
            pInst->SetDeactivated(false);
        }
    }
}

void F_InstanceActivateObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)argc;

    int objind = YYGetInt32(arg, 0);
    switch (objind)
    {
    case OBJECT_ALL:
        {
            List<CInstance*>* pList = GetDeactiveList(NULL);
            for (int i = 0; i < pList->Count; ++i)
            {
                CInstance* pInst = (*pList)[i];
                if (!pInst->GetMarked() && pInst->GetDeactivated())
                {
                    g_InstanceActivateDeactive.Add(pInst);
                    pInst->SetDeactivated(false);
                }
            }
        }
        break;

    case OBJECT_OTHER:
        if (otherinst != NULL && !otherinst->GetMarked())
        {
            g_InstanceActivateDeactive.Add(otherinst);
            otherinst->SetDeactivated(false);
        }
        break;

    case OBJECT_SELF:
        if (selfinst != NULL && !selfinst->GetMarked())
        {
            g_InstanceActivateDeactive.Add(selfinst);
            selfinst->SetDeactivated(false);
        }
        break;

    default:
        if (objind >= 100000)
        {
            CInstance* pInst = CInstance::Find(objind);
            if (pInst != NULL && !pInst->GetMarked() && pInst->GetDeactivated())
            {
                g_InstanceActivateDeactive.Add(pInst);
                pInst->SetDeactivated(false);
            }
        }
        else
        {
            List<CInstance*>* pList = GetDeactiveList(NULL);
            for (int i = 0; i < pList->Count; ++i)
            {
                CInstance* pInst = (*pList)[i];
                if (!pInst->GetMarked()
                    && pInst->GetDeactivated()
                    && ((pInst->GetObjectIndex() == objind) || pInst->GetObj()->IsDecendentOf(objind)))
                {
                    g_InstanceActivateDeactive.Add(pInst);
                    pInst->SetDeactivated(false);
                }
            }
        }
        break;
    }
}

void F_InstanceActivateRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    g_instanceRegion.wantinside = YYGetBool(arg, 4);
    g_instanceRegion.x          = YYGetFloat(arg, 0);
    g_instanceRegion.y          = YYGetFloat(arg, 1);
    g_instanceRegion.x_width    = g_instanceRegion.x + YYGetFloat(arg, 2);
    g_instanceRegion.y_height   = g_instanceRegion.y + YYGetFloat(arg, 3);

    GetDeactiveList(InstanceRegionActivate);
}

void F_InstanceDeactivateRegionSpecial(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)otherinst;
    (void)argc;

    g_instanceRegion.wantinside = YYGetBool(arg, 4);
    g_instanceRegion.x          = YYGetFloat(arg, 0);
    g_instanceRegion.y          = YYGetFloat(arg, 1);
    g_instanceRegion.x_width    = g_instanceRegion.x + YYGetFloat(arg, 2);
    g_instanceRegion.y_height   = g_instanceRegion.y + YYGetFloat(arg, 3);

    g_instanceRegionActivateSet   = new CObjectSet(arg[6]);
    g_instanceRegionDeactivateSet = new CObjectSet(arg[7]);

    GetActiveList(InstanceRegionDeactivateSpecial);

    delete g_instanceRegionActivateSet;
    delete g_instanceRegionDeactivateSet;

    bool notme = YYGetBool(arg, 5);
    if (selfinst != NULL && notme && !selfinst->GetMarked() && selfinst->GetDeactivated())
    {
        g_InstanceActivateDeactive.Add(selfinst);
        selfinst->SetDeactivated(false);
    }
}

// ============================================================================
// Room navigation, game lifecycle, save/load, transition, and sleep functions
// ============================================================================

void F_RoomGoto(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Command_GotoRoom(YYGetInt32(arg, 0));
}

void F_RoomGotoPrevious(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Command_PreviousRoom();
}

void YYGML_room_goto_previous()
{
    Command_PreviousRoom();
}

void F_RoomGotoNext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Command_NextRoom();
}

void YYGML_room_goto_next()
{
    Command_NextRoom();
}

void F_RoomPrevious(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    if (Room_Exists(ind) && (ind != Room_First()))
    {
        Result.val = (double)Room_Previous(ind);
    }
    else
    {
        Result.val = -1.0;
    }
}

void F_RoomNext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int ind = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    if (Room_Exists(ind) && (ind != Room_Last()))
    {
        Result.val = (double)Room_Next(ind);
    }
    else
    {
        Result.val = -1.0;
    }
}

void F_RoomRestart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Command_CurrentRoom();
}

void YYGML_room_restart()
{
    Command_CurrentRoom();
}

void F_GameEnd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Command_EndGame();
}

void YYGML_game_end()
{
    Command_EndGame();
}

void F_GameRestart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Command_RestartGame();
}

void YYGML_game_restart()
{
    Command_RestartGame();
}

void F_GameLoad(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Command_LoadGame(YYGetString(arg, 0));
}

void F_GameSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Command_SaveGame(YYGetString(arg, 0));
}

void F_GameSaveBuffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Command_SaveGame(YYGetInt32(arg, 0));
}

void F_GameLoadBuffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Command_LoadGame(YYGetInt32(arg, 0));
}

void F_TransitionDefine(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

void F_TransitionExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

void F_Sleep(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Timing_Sleep((int64)(YYGetInt32(arg, 0) * 1000));
}

// ============================================================================
// 2D geometric containment & overlap functions
// ============================================================================

void F_Point_In_Rectangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    float px = YYGetFloat(arg, 0);
    float py = YYGetFloat(arg, 1);
    float x1 = YYGetFloat(arg, 2);
    float y1 = YYGetFloat(arg, 3);
    float x2 = YYGetFloat(arg, 4);
    float y2 = YYGetFloat(arg, 5);

    if ((px >= x1) && (px <= x2) && (py >= y1) && (py <= y2))
    {
        Result.val = 1.0;
    }
}

void F_Rectangle_In_Rectangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;

    float px1 = YYGetFloat(arg, 0);
    float py1 = YYGetFloat(arg, 1);
    float px2 = YYGetFloat(arg, 2);
    float py2 = YYGetFloat(arg, 3);
    float x1  = YYGetFloat(arg, 4);
    float y1  = YYGetFloat(arg, 5);
    float x2  = YYGetFloat(arg, 6);
    float y2  = YYGetFloat(arg, 7);

    float swap;
    if (px1 > px2) { swap = px1; px1 = px2; px2 = swap; }
    if (py1 > py2) { swap = py1; py1 = py2; py2 = swap; }
    if (x1 > x2)   { swap = x1;  x1  = x2;  x2  = swap; }
    if (y1 > y2)   { swap = y1;  y1  = y2;  y2  = swap; }

    int IN = 0;
    if ((px1 >= x1) && (px1 <= x2) && (py1 >= y1) && (py1 <= y2)) IN |= 1;
    if ((px2 >= x1) && (px2 <= x2) && (py1 >= y1) && (py1 <= y2)) IN |= 2;
    if ((px2 >= x1) && (px2 <= x2) && (py2 >= y1) && (py2 <= y2)) IN |= 4;
    if ((px1 >= x1) && (px1 <= x2) && (py2 >= y1) && (py2 <= y2)) IN |= 8;

    if (IN == 15)
    {
        Result.val = 1.0;
        return;
    }
    if (IN != 0)
    {
        Result.val = 2.0;
        return;
    }

    Result.val = 0.0;

    IN = 0;
    if ((x1 >= px1) && (x1 <= px2) && (y1 >= py1) && (y1 <= py2)) IN |= 1;
    if ((x2 >= px1) && (x2 <= px2) && (y1 >= py1) && (y1 <= py2)) IN |= 2;
    if ((x2 >= px1) && (x2 <= px2) && (y2 >= py1) && (y2 <= py2)) IN |= 4;
    if ((x1 >= px1) && (x1 <= px2) && (y2 >= py1) && (y2 <= py2)) IN |= 8;

    if (IN != 0)
    {
        Result.val = 2.0;
        return;
    }

    IN = 0;
    if ((x1 >= px1) && (x1 <= px2) && (py1 >= y1) && (py1 <= y2)) IN |= 1;
    if ((x2 >= px1) && (x2 <= px2) && (py1 >= y1) && (py1 <= y2)) IN |= 2;
    if ((x2 >= px1) && (x2 <= px2) && (py2 >= y1) && (py2 <= y2)) IN |= 4;
    if ((x1 >= px1) && (x1 <= px2) && (py2 >= y1) && (py2 <= y2)) IN |= 8;

    if (IN != 0)
    {
        Result.val = 2.0;
        return;
    }

    IN = 0;
    if ((px1 >= x1) && (px1 <= x2) && (y1 >= py1) && (y1 <= py2)) IN |= 1;
    if ((px2 >= x1) && (px2 <= x2) && (y1 >= py1) && (y1 <= py2)) IN |= 2;
    if ((px2 >= x1) && (px2 <= x2) && (y2 >= py1) && (y2 <= py2)) IN |= 4;
    if ((px1 >= x1) && (px1 <= x2) && (y2 >= py1) && (y2 <= py2)) IN |= 8;

    if (IN != 0)
    {
        Result.val = 2.0;
        return;
    }
}

bool Point_In_Triangle(float px, float py, float x1, float y1, float x2, float y2, float x3, float y3)
{
    float v0x = x3 - x1;
    float v0y = y3 - y1;
    float v1x = x2 - x1;
    float v1y = y2 - y1;
    float v2x = px - x1;
    float v2y = py - y1;

    float dot00 = (v0x * v0x) + (v0y * v0y);
    float dot01 = (v0x * v1x) + (v0y * v1y);
    float dot02 = (v0x * v2x) + (v0y * v2y);
    float dot11 = (v1x * v1x) + (v1y * v1y);
    float dot12 = (v1x * v2x) + (v1y * v2y);

    float invDenom = 1.0f / ((dot00 * dot11) - (dot01 * dot01));
    float u = ((dot11 * dot02) - (dot01 * dot12)) * invDenom;
    float v = ((dot00 * dot12) - (dot01 * dot02)) * invDenom;

    return (u >= 0.0f) && (v >= 0.0f) && ((u + v) < 1.0f);
}

void F_Point_In_Triangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    float px = YYGetFloat(arg, 0);
    float py = YYGetFloat(arg, 1);
    float x1 = YYGetFloat(arg, 2);
    float y1 = YYGetFloat(arg, 3);
    float x2 = YYGetFloat(arg, 4);
    float y2 = YYGetFloat(arg, 5);
    float x3 = YYGetFloat(arg, 6);
    float y3 = YYGetFloat(arg, 7);

    Result.val = Point_In_Triangle(px, py, x1, y1, x2, y2, x3, y3) ? 1.0 : 0.0;
}

void F_Rectangle_In_Triangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float sx1 = YYGetFloat(arg, 0);
    float sy1 = YYGetFloat(arg, 1);
    float sx2 = YYGetFloat(arg, 2);
    float sy2 = YYGetFloat(arg, 3);
    float x1  = YYGetFloat(arg, 4);
    float y1  = YYGetFloat(arg, 5);
    float x2  = YYGetFloat(arg, 6);
    float y2  = YYGetFloat(arg, 7);
    float x3  = YYGetFloat(arg, 8);
    float y3  = YYGetFloat(arg, 9);

    Result.kind = VALUE_REAL;

    int IN = 0;
    if (Point_In_Triangle(sx1, sy1, x1, y1, x2, y2, x3, y3)) IN |= 1;
    if (Point_In_Triangle(sx2, sy1, x1, y1, x2, y2, x3, y3)) IN |= 2;
    if (Point_In_Triangle(sx2, sy2, x1, y1, x2, y2, x3, y3)) IN |= 4;
    if (Point_In_Triangle(sx1, sy2, x1, y1, x2, y2, x3, y3)) IN |= 8;

    if (IN == 15)
    {
        Result.val = 1.0;
    }
    else if (IN != 0)
    {
        Result.val = 2.0;
    }
    else
    {
        Result.val = 0.0;
    }
}

static inline bool Point_In_Circle(float _px, float _py, float _cx, float _cy, float _rad_squared)
{
    float dx = _px - _cx;
    float dy = _py - _cy;
    float d  = (dx * dx) + (dy * dy);
    return (d <= _rad_squared);
}

void F_Point_In_Circle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    float px  = YYGetFloat(arg, 0);
    float py  = YYGetFloat(arg, 1);
    float cx  = YYGetFloat(arg, 2);
    float cy  = YYGetFloat(arg, 3);
    float rad = YYGetFloat(arg, 4);

    float d = sqrtf(((px - cx) * (px - cx)) + ((py - cy) * (py - cy)));
    if (d <= rad)
    {
        Result.val = 1.0;
    }
}

void F_Rectangle_In_Circle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;

    float x1  = YYGetFloat(arg, 0);
    float y1  = YYGetFloat(arg, 1);
    float x2  = YYGetFloat(arg, 2);
    float y2  = YYGetFloat(arg, 3);
    float cx  = YYGetFloat(arg, 4);
    float cy  = YYGetFloat(arg, 5);
    float rad = YYGetFloat(arg, 6);

    float intersectx  = (x1 > cx) ? x1 : cx;
    if (x2 < intersectx) intersectx = x2;
    float intersecty  = (y1 > cy) ? y1 : cy;
    if (y2 < intersecty) intersecty = y2;
    float dist        = ((intersectx - cx) * (intersectx - cx)) + ((intersecty - cy) * (intersecty - cy));
    float rad_squared = rad * rad;

    if (dist > rad_squared)
    {
        Result.val = 0.0;
        return;
    }

    Result.val = 2.0;

    if (Point_In_Circle(x1, y1, cx, cy, rad_squared)
        && Point_In_Circle(x2, y1, cx, cy, rad_squared)
        && Point_In_Circle(x2, y2, cx, cy, rad_squared)
        && Point_In_Circle(x1, y2, cx, cy, rad_squared))
    {
        Result.val = 1.0;
    }
}

void F_Circle_In_Rectangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    float x1  = YYGetFloat(arg, 0);
    float y1  = YYGetFloat(arg, 1);
    float x2  = YYGetFloat(arg, 2);
    float y2  = YYGetFloat(arg, 3);
    float cx  = YYGetFloat(arg, 4);
    float cy  = YYGetFloat(arg, 5);
    float rad = YYGetFloat(arg, 6);

    float intersectx  = (x1 > cx) ? x1 : cx;
    if (x2 < intersectx) intersectx = x2;
    float intersecty  = (y1 > cy) ? y1 : cy;
    if (y2 < intersecty) intersecty = y2;
    float dist        = ((intersectx - cx) * (intersectx - cx)) + ((intersecty - cy) * (intersecty - cy));
    float rad_squared = rad * rad;

    if (dist > rad_squared)
    {
        Result.val = 0.0;
        return;
    }

    Result.val = 2.0;

    if ((fabsf(cx - x1) > rad)
        && (fabsf(cx - x2) > rad)
        && (fabsf(cy - y1) > rad)
        && (fabsf(cy - y2) > rad))
    {
        Result.val = 1.0;
    }
}

// ============================================================================
// Game function registration
// ============================================================================

void InitGameFunctions()
{
    Function_Add("move_random",                      F_MoveRandom,                      2,  false);
    Function_Add("place_free",                       F_PlaceFree,                       2,  false);
    Function_Add("place_empty",                      F_PlaceEmpty,                      2,  false);
    Function_Add("place_meeting",                    F_PlaceMeeting,                    3,  false);
    Function_Add("place_snapped",                    F_PlaceSnapped,                    2,  false);
    Function_Add("move_snap",                        F_MoveSnap,                        2,  false);
    Function_Add("move_towards_point",               F_MoveTowardsPoint,                3,  false);
    Function_Add("move_contact",                     F_MoveContact,                     1,  false);
    Function_Add("move_contact_solid",               F_MoveContactSolid,                2,  false);
    Function_Add("move_contact_all",                 F_MoveContactAll,                  2,  false);
    Function_Add("move_outside_solid",               F_MoveOutsideSolid,                2,  false);
    Function_Add("move_outside_all",                 F_MoveOutsideAll,                  2,  false);
    Function_Add("move_bounce",                      F_MoveBounceSolid,                 1,  false);
    Function_Add("move_bounce_solid",                F_MoveBounceSolid,                 1,  false);
    Function_Add("move_bounce_all",                  F_MoveBounceAll,                   1,  false);
    Function_Add("move_wrap",                        F_MoveWrap,                        3,  false);
    Function_Add("motion_set",                       F_MotionSet,                       2,  false);
    Function_Add("motion_add",                       F_MotionAdd,                       2,  false);
    Function_Add("distance_to_point",                F_DistanceToPoint,                 2,  false);
    Function_Add("distance_to_object",               F_DistanceToObject,                1,  false);
    Function_Add("path_start",                       F_PathStart,                       4,  false);
    Function_Add("path_end",                         F_PathEnd,                         0,  false);
    Function_Add("mp_linear_step",                   F_MpLinearStep,                    4,  false);
    Function_Add("mp_linear_path",                   F_MpLinearPath,                    5,  true);
    Function_Add("mp_linear_step_object",            F_MpLinearStepObject,              4,  false);
    Function_Add("mp_linear_path_object",            F_MpLinearPathObject,              5,  true);
    Function_Add("mp_potential_settings",            F_MpPotentialSettings,             4,  false);
    Function_Add("mp_potential_step",                F_MpPotentialStep,                 4,  false);
    Function_Add("mp_potential_path",                F_MpPotentialPath,                 6,  true);
    Function_Add("mp_potential_step_object",         F_MpPotentialStepObject,           4,  false);
    Function_Add("mp_potential_path_object",         F_MpPotentialPathObject,           6,  true);
    Function_Add("mp_grid_create",                   F_MpGridCreate,                    6,  true);
    Function_Add("mp_grid_destroy",                  F_MpGridDestroy,                   1,  true);
    Function_Add("mp_grid_clear_all",                F_MpGridClearAll,                  1,  true);
    Function_Add("mp_grid_clear_cell",               F_MpGridClearCell,                 3,  true);
    Function_Add("mp_grid_clear_rectangle",          F_MpGridClearRectangle,            5,  true);
    Function_Add("mp_grid_add_cell",                 F_MpGridAddCell,                   3,  true);
    Function_Add("mp_grid_get_cell",                 F_MpGridGetCell,                   3,  true);
    Function_Add("mp_grid_add_rectangle",            F_MpGridAddRectangle,              5,  true);
    Function_Add("mp_grid_add_instances",            F_MpGridAddInstances,              3,  true);
    Function_Add("mp_grid_path",                     F_MpGridPath,                      7,  true);
    Function_Add("mp_grid_draw",                     F_MpGridDraw,                      1,  true);
    Function_Add("mp_grid_to_ds_grid",               F_MpGrid_to_DSGrid,                1,  true);
    Function_Add("collision_point",                  F_CollisionPoint,                  5,  false);
    Function_Add("collision_point_list",             F_CollisionPointList,              7,  false);
    Function_Add("collision_rectangle",              F_CollisionRectangle,              7,  false);
    Function_Add("collision_rectangle_list",         F_CollisionRectangleList,          9,  false);
    Function_Add("collision_circle",                 F_CollisionCircle,                 6,  false);
    Function_Add("collision_circle_list",            F_CollisionCircleList,             8,  false);
    Function_Add("collision_ellipse",                F_CollisionEllipse,                7,  false);
    Function_Add("collision_ellipse_list",           F_CollisionEllipseList,            9,  false);
    Function_Add("collision_line",                   F_CollisionLine,                   7,  false);
    Function_Add("collision_line_list",              F_CollisionLineList,               9,  false);
    Function_Add("instance_find",                    F_InstanceFind,                    2,  false);
    Function_Add("instance_exists",                  F_InstanceExists,                  1,  false);
    Function_Add("instance_number",                  F_InstanceNumber,                  1,  false);
    Function_Add("instance_position",                F_InstancePosition,                3,  false);
    Function_Add("instance_position_list",           F_InstancePositionList,            4,  false);
    Function_Add("instance_nearest",                 F_InstanceNearest,                 3,  false);
    Function_Add("instance_furthest",                F_InstanceFurthest,                3,  false);
    Function_Add("instance_place",                   F_InstancePlace,                   3,  false);
    Function_Add("instance_place_list",              F_InstancePlaceList,               5,  false);
    if (!g_isZeus)
    {
        Function_Add("instance_create",              F_InstanceCreate,                  3,  false);
    }
    Function_Add("instance_create_depth",            F_InstanceCreateDepth,             4,  false);
    Function_Add("instance_create_layer",            F_InstanceCreateLayer,             4,  false);
    Function_Add("instance_copy",                    F_InstanceCopy,                    1,  false);
    Function_Add("instance_change",                  F_InstanceChange,                  2,  false);
    Function_Add("instance_destroy",                 F_InstanceDestroy,                 -1, false);
    Function_Add("instance_sprite",                  F_InstanceSprite,                  1,  false);
    Function_Add("position_empty",                   F_PositionEmpty,                   2,  false);
    Function_Add("position_meeting",                 F_PositionMeeting,                 3,  false);
    Function_Add("position_destroy",                 F_PositionDestroy,                 2,  false);
    Function_Add("position_change",                  F_PositionChange,                  4,  false);
    Function_Add("instance_id_get",                  F_InstanceIdGet,                   1,  false);
    Function_Add("instance_deactivate_all",          F_InstanceDeactivateAll,           1,  false);
    Function_Add("instance_deactivate_object",       F_InstanceDeactivateObject,        1,  false);
    Function_Add("instance_deactivate_region",       F_InstanceDeactivateRegion,        6,  false);
    Function_Add("instance_activate_all",            F_InstanceActivateAll,             0,  false);
    Function_Add("instance_activate_object",         F_InstanceActivateObject,          1,  false);
    Function_Add("instance_activate_region",         F_InstanceActivateRegion,          5,  false);
    Function_Add("instance_deactivate_region_special", F_InstanceDeactivateRegionSpecial, 5, false);
    Function_Add("room_goto",                        F_RoomGoto,                        1,  false);
    Function_Add("room_goto_previous",               F_RoomGotoPrevious,                0,  false);
    Function_Add("room_goto_next",                   F_RoomGotoNext,                    0,  false);
    Function_Add("room_previous",                    F_RoomPrevious,                    1,  false);
    Function_Add("room_next",                        F_RoomNext,                        1,  false);
    Function_Add("room_restart",                     F_RoomRestart,                     0,  false);
    Function_Add("game_end",                         F_GameEnd,                         0,  false);
    Function_Add("game_restart",                     F_GameRestart,                     0,  false);
    Function_Add("game_load",                        F_GameLoad,                        1,  false);
    Function_Add("game_save",                        F_GameSave,                        1,  false);
    Function_Add("game_save_buffer",                 F_GameSaveBuffer,                  1,  false);
    Function_Add("game_load_buffer",                 F_GameLoadBuffer,                  1,  false);
    Function_Add("transition_define",                F_TransitionDefine,                2,  true);
    Function_Add("transition_exists",                F_TransitionExists,                1,  true);
    Function_Add("sleep",                            F_Sleep,                           1,  false);
    Function_Add("point_in_rectangle",               F_Point_In_Rectangle,              6,  true);
    Function_Add("point_in_triangle",                F_Point_In_Triangle,               8,  true);
    Function_Add("point_in_circle",                  F_Point_In_Circle,                 5,  true);
    Function_Add("rectangle_in_rectangle",           F_Rectangle_In_Rectangle,          8,  true);
    Function_Add("rectangle_in_triangle",            F_Rectangle_In_Triangle,           10, true);
    Function_Add("rectangle_in_circle",              F_Rectangle_In_Circle,             7,  true);
}
