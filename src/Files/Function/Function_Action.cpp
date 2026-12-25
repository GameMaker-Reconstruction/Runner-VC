// ============================================================================
// Files/Function/Function_Action.cpp
// Built-in GML Drag-and-Drop legacy action functions (`action_*`) and
// YYGML_action_* C++ wrappers (148 functions, 3 namespace globals).
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Base/Utils.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Error.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Event/Event_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Main.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Command.h"
#include "Files/Run/Run_LoadSave.h"
#include "Files/Run/Run_Score.h"
#include "Files/Motion/Motion_Potential.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Background/Background_Class.h"
#include "Files/Background/Background_Main.h"
#include "Files/Sound/CSound.h"
#include "Files/Sound/Sound_Main.h"
#include "Files/Sound/Sound_DirectX.h"
#include "Files/Sound/Audio_Main.h"
#include "Files/Particle/Particle_Main.h"
#include "Files/Script/Script_Main.h"
#include "Files/Option/Option_Main.h"
#include "Files/IO/IO_Main.h"
#include "Files/Debug/InputQuery.h"
#include "Files/Runner/Runner_Splash.h"
#include "Files/Support/Support_File.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Support/Support_Various.h"
#include "Files/Graphics/Graphics_Draw.h"
#include "Files/Graphics/Graphics_Text.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Window.h"

// ============================================================================
// External cross-module functions
// ============================================================================

extern void F_DrawHighscore(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

extern bool CD_Present();
extern bool CD_Playing();
extern void CD_Play(int start_track, int end_track);
extern void CD_Stop();
extern void CD_Pause();
extern void CD_Resume();

// ============================================================================
// Legacy action particle system state (Files/Function/Function_Action.cpp:1723)
// ============================================================================

namespace Function_Action
{
    int part_syst = -1;
    int part_type[16];
    int part_emit[16];
}

// ============================================================================
// Motion & movement actions
// ============================================================================

void F_ActionUnknown(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_ActionSetSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int spr = YYGetInt32(arg, 0);
    float scale = YYGetFloat(arg, 1);
    Command_SetSprite(selfinst, spr);
    if (scale > 0.0f)
    {
        selfinst->SetImageScaleX(scale);
        selfinst->SetImageScaleY(scale);
    }
}

void F_ActionMove(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    const char* dir = YYGetString(arg, 0);
    float speed = YYGetFloat(arg, 1);
    YYGML_action_move(selfinst, dir, speed);
}

void YYGML_action_move(CInstance* pSelf, const char* _dir, float _speed)
{
    if (_dir == NULL || strlen(_dir) != 9)
    {
        Error_Show_Action("Wrong argument to action_move().", false);
        return;
    }

    if (_dir[0] == '1' || _dir[1] == '1' || _dir[2] == '1' ||
        _dir[3] == '1' || _dir[4] == '1' || _dir[5] == '1' ||
        _dir[6] == '1' || _dir[7] == '1' || _dir[8] == '1')
    {
        float spd = Argument_Relative ? (_speed + pSelf->i_speed) : _speed;
        pSelf->SetSpeed(spd);

        int idx;
        do
        {
            idx = (int)YYRandom(9);
        } while (_dir[idx] != '1');

        switch (idx)
        {
        case 0:
            pSelf->SetDirection(225.0f);
            break;
        case 1:
            pSelf->SetDirection(270.0f);
            break;
        case 2:
            pSelf->SetDirection(315.0f);
            break;
        case 3:
            pSelf->SetDirection(180.0f);
            break;
        case 4:
            pSelf->SetDirection(0.0f);
            pSelf->SetSpeed(0.0f);
            break;
        case 5:
            pSelf->SetDirection(0.0f);
            break;
        case 6:
            pSelf->SetDirection(135.0f);
            break;
        case 7:
            pSelf->SetDirection(90.0f);
            break;
        case 8:
            pSelf->SetDirection(45.0f);
            break;
        default:
            break;
        }
    }
}

void F_ActionSetMotion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float dir = YYGetFloat(arg, 0);
    float speed = YYGetFloat(arg, 1);
    if (Argument_Relative)
    {
        selfinst->AddTo_Speed(dir, speed);
    }
    else
    {
        selfinst->SetDirection(dir);
        selfinst->SetSpeed(speed);
    }
}

void F_ActionSetHspeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float val = YYGetFloat(arg, 0);
    if (Argument_Relative)
    {
        val += selfinst->i_hspeed;
    }
    selfinst->SetHspeed(val);
}

void F_ActionSetVspeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float val = YYGetFloat(arg, 0);
    if (Argument_Relative)
    {
        val += selfinst->i_vspeed;
    }
    selfinst->SetVspeed(val);
}

void F_ActionSetGravity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float dir = YYGetFloat(arg, 0);
    float grav = YYGetFloat(arg, 1);
    YYGML_action_set_gravity(selfinst, dir, grav);
}

void YYGML_action_set_gravity(CInstance* _pSelf, float _dir, float _gravity)
{
    if (Argument_Relative)
    {
        _pSelf->i_gravitydir += _dir;
        _pSelf->i_gravity += _gravity;
    }
    else
    {
        _pSelf->i_gravitydir = _dir;
        _pSelf->i_gravity = _gravity;
    }
}

void F_ActionSetFriction(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float val = YYGetFloat(arg, 0);
    if (Argument_Relative)
    {
        val += selfinst->i_friction;
    }
    selfinst->i_friction = val;
}

void F_ActionMovePoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float speed = YYGetFloat(arg, 2);
    YYGML_action_move_point(selfinst, x, y, speed);
}

void YYGML_action_move_point(CInstance* _pSelf, float _x, float _y, float _speed)
{
    if (Argument_Relative)
    {
        Command_MoveTowards(_pSelf, _x + _pSelf->i_x, _y + _pSelf->i_y, _speed);
    }
    else
    {
        Command_MoveTowards(_pSelf, _x, _y, _speed);
    }
}

void F_ActionMoveTo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    if (Argument_Relative)
    {
        selfinst->SetPosition(x + selfinst->i_x, y + selfinst->i_y);
    }
    else
    {
        selfinst->SetPosition(x, y);
    }
}

void F_ActionMoveStart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc; (void)arg;
    selfinst->SetPosition(selfinst->i_xstart, selfinst->i_ystart);
}

void F_ActionMoveRandom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int xmin = 0;
    int xmax = Run_Room->r_width;
    int ymin = 0;
    int ymax = Run_Room->r_height;

    if (Sprite_Exists(selfinst->i_spriteindex) || Sprite_Exists(selfinst->i_maskindex))
    {
        if (selfinst->m_bbox_dirty)
        {
            selfinst->Compute_BoundingBox(true);
        }
        xmin = (int)lrint((double)(selfinst->i_x - (float)selfinst->i_bbox.left));
        xmax = (int)lrint((double)((float)xmax + selfinst->i_x - (float)selfinst->i_bbox.right));
        ymin = (int)lrint((double)(selfinst->i_y - (float)selfinst->i_bbox.top));
        ymax = (int)lrint((double)((float)ymax + selfinst->i_y - (float)selfinst->i_bbox.bottom));
    }

    int hsnap = YYGetInt32(arg, 0);
    int vsnap = YYGetInt32(arg, 1);

    for (int tries = 1; tries <= 99; ++tries)
    {
        float xx = (float)((unsigned int)xmin + YYRandom(xmax - xmin));
        float yy = (float)((unsigned int)ymin + YYRandom(ymax - ymin));
        if (hsnap > 0)
        {
            xx = (float)(hsnap * (int)floorf(xx / (float)hsnap));
        }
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

void F_ActionSnap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float hsnap = YYGetFloat(arg, 0);
    float vsnap = YYGetFloat(arg, 1);
    Command_Snap(selfinst, hsnap, vsnap);
}

void F_ActionWrap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int dir = YYGetInt32(arg, 0);
    Command_Wrap(selfinst, (dir == 0 || dir == 2), (dir == 1 || dir == 2));
}

void F_ActionReverseXDir(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc; (void)arg;
    selfinst->SetHspeed(-selfinst->i_hspeed);
}

void YYGML_action_reverse_xdir(CInstance* _pSelf)
{
    _pSelf->SetHspeed(-_pSelf->i_hspeed);
}

void F_ActionReverseYDir(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc; (void)arg;
    selfinst->SetVspeed(-selfinst->i_vspeed);
}

void YYGML_action_reverse_ydir(CInstance* _pSelf)
{
    _pSelf->SetVspeed(-_pSelf->i_vspeed);
}

void F_ActionMoveContact(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float dir = YYGetFloat(arg, 0);
    float maxdist = YYGetFloat(arg, 1);
    bool useall = YYGetBool(arg, 2);
    Command_MoveContact(selfinst, dir, maxdist, useall);
}

void F_ActionBounce(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    bool advanced = YYGetBool(arg, 0);
    bool useall = YYGetBool(arg, 1);
    Command_Bounce(selfinst, advanced, useall);
}

// ============================================================================
// Path & motion planning actions
// ============================================================================

void F_ActionPath(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int path = YYGetInt32(arg, 0);
    float speed = YYGetFloat(arg, 1);
    bool relative = !YYGetBool(arg, 3);
    int endact = YYGetInt32(arg, 2);
    selfinst->Assign_Path(path, speed, 1.0f, 0.0f, relative, endact);
}

void YYGML_action_path(CInstance* pSelf, int _path, float _speed, int _endact, bool _relative)
{
    pSelf->Assign_Path(_path, _speed, 1.0f, 0.0f, !_relative, _endact);
}

void F_ActionPathEnd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc; (void)arg;
    selfinst->Assign_Path(-1, 0.0f, 1.0f, 0.0f, false, 0);
}

void F_ActionPathPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float val = YYGetFloat(arg, 0);
    if (Argument_Relative)
    {
        val += selfinst->i_pathposition;
    }
    selfinst->SetPathPosition(val);
}

void F_ActionPathSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float val = YYGetFloat(arg, 0);
    if (Argument_Relative)
    {
        val += selfinst->i_pathspeed;
    }
    selfinst->SetPathSpeed(val);
}

void F_ActionLinearStep(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float speed = YYGetFloat(arg, 2);
    bool checkall = YYGetBool(arg, 3);
    if (Argument_Relative)
    {
        Motion_Linear_Step(selfinst, x + selfinst->i_x, y + selfinst->i_y, speed, OBJECT_ALL, checkall);
    }
    else
    {
        Motion_Linear_Step(selfinst, x, y, speed, OBJECT_ALL, checkall);
    }
}

void YYGML_action_linear_step(CInstance* _self, float _x, float _y, float _speed, bool _checkall)
{
    float x = _x;
    float y = _y;
    if (Argument_Relative)
    {
        x += _self->i_x;
        y += _self->i_y;
    }
    Motion_Linear_Step(_self, x, y, _speed, OBJECT_ALL, _checkall);
}

void F_ActionPotentialStep(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    float speed = YYGetFloat(arg, 2);
    int checkall = YYGetInt32(arg, 3);
    if (Argument_Relative)
    {
        Motion_Potential_Step(selfinst, x + selfinst->i_x, y + selfinst->i_y, speed, OBJECT_ALL, checkall > 0);
    }
    else
    {
        Motion_Potential_Step(selfinst, x, y, speed, OBJECT_ALL, checkall > 0);
    }
}

// ============================================================================
// Instance creation, modification, destruction & sprite actions
// ============================================================================

void F_ActionCreateObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    float x = YYGetFloat(arg, 1);
    float y = YYGetFloat(arg, 2);
    YYGML_action_create_object(selfinst, ind, x, y);
}

void YYGML_action_create_object(CInstance* pSelf, int _ind, float _x, float _y)
{
    if (Object_Exists(_ind))
    {
        float x = _x;
        float y = _y;
        if (Argument_Relative)
        {
            x += pSelf->i_x;
            y += pSelf->i_y;
        }
        CInstance* pInst = Run_Room->AddInstance(x, y, _ind);
        Perform_Event(pInst, pInst, 14, 0);
        Perform_Event(pInst, pInst, 0, 0);
        pInst->m_Created = true;
    }
    else
    {
        char errstr[256];
        errstr[0] = 0;
        snprintf(errstr, sizeof(errstr), "Creating instance for non-existing object: %d", _ind);
        Error_Show_Action(errstr, false);
    }
}

void F_ActionCreateObjectMotion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    float x = YYGetFloat(arg, 1);
    float y = YYGetFloat(arg, 2);
    float speed = YYGetFloat(arg, 3);
    float dir = YYGetFloat(arg, 4);
    YYGML_action_create_object_motion(selfinst, ind, x, y, speed, dir);
}

void YYGML_action_create_object_motion(CInstance* _pSelf, int _ind, float _x, float _y, float _speed, float _dir)
{
    if (Object_Exists(_ind))
    {
        float x = _x;
        float y = _y;
        if (Argument_Relative)
        {
            x += _pSelf->i_x;
            y += _pSelf->i_y;
        }
        CInstance* pInst = Run_Room->AddInstance(x, y, _ind);
        pInst->SetSpeed(_speed);
        pInst->SetDirection(_dir);
        Perform_Event(pInst, pInst, 14, 0);
        Perform_Event(pInst, pInst, 0, 0);
        pInst->m_Created = true;
    }
    else
    {
        char errstr[256];
        errstr[0] = 0;
        snprintf(errstr, sizeof(errstr), "Creating instance for non-existing object: %d", _ind);
        Error_Show_Action(errstr, false);
    }
}

void F_ActionCreateObjectRandom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int objs[4];
    objs[0] = YYGetInt32(arg, 0);
    objs[1] = YYGetInt32(arg, 1);
    objs[2] = YYGetInt32(arg, 2);
    objs[3] = YYGetInt32(arg, 3);
    float x = YYGetFloat(arg, 4);
    float y = YYGetFloat(arg, 5);

    if (Object_Exists(objs[0]) || Object_Exists(objs[1]) || Object_Exists(objs[2]) || Object_Exists(objs[3]))
    {
        int ind;
        do
        {
            ind = objs[YYRandom(4)];
        } while (!Object_Exists(ind));

        CInstance* pInst;
        if (Argument_Relative)
        {
            pInst = Run_Room->AddInstance(x + selfinst->i_x, y + selfinst->i_y, ind);
        }
        else
        {
            pInst = Run_Room->AddInstance(x, y, ind);
        }
        Perform_Event(pInst, pInst, 14, 0);
        Perform_Event(pInst, pInst, 0, 0);
        pInst->m_Created = true;
    }
}

void F_ActionChangeObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int objind = YYGetInt32(arg, 0);
    bool performEvents = YYGetBool(arg, 1);
    Command_Change(selfinst, objind, performEvents);
}

void YYGML_action_change_object(CInstance* _self, int _objind, bool _performEvents)
{
    Command_Change(_self, _objind, _performEvents);
}

void F_ActionKillObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc; (void)arg;
    YYGML_action_kill_object(selfinst);
}

void YYGML_action_kill_object(CInstance* _self)
{
    if (!_self->i_beingDestroyed)
    {
        _self->i_beingDestroyed = true;
        Perform_Event(_self, _self, 1, 0);
        Perform_Event(_self, _self, 12, 0);
        _self->i_marked = true;
        ++CInstance::ms_markedCount;
    }
}

void F_ActionKillPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    if (Argument_Relative)
    {
        Command_DestroyAt(x + selfinst->i_x, y + selfinst->i_y);
    }
    else
    {
        Command_DestroyAt(x, y);
    }
}

void F_ActionSpriteSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int spr = YYGetInt32(arg, 0);
    float subimg = YYGetFloat(arg, 1);
    float spd = YYGetFloat(arg, 2);
    Command_SetSprite(selfinst, spr);
    if (subimg >= 0.0f)
    {
        selfinst->i_imageindex = subimg;
    }
    selfinst->i_imagespeed = spd;
}

void F_ActionSpriteTransform(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float xscale = YYGetFloat(arg, 0);
    float yscale = YYGetFloat(arg, 1);
    float angle = YYGetFloat(arg, 2);
    int mirror = YYGetInt32(arg, 3);
    selfinst->SetImageScaleX(xscale);
    selfinst->SetImageScaleY(yscale);
    selfinst->SetImageAngle(angle);
    if (mirror == 1 || mirror == 3)
    {
        selfinst->SetImageScaleX(-xscale);
    }
    if (mirror == 2 || mirror == 3)
    {
        selfinst->SetImageScaleY(-yscale);
    }
}

void F_ActionSpriteColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    selfinst->i_imageblend = (unsigned int)YYGetInt32(arg, 0);
    selfinst->i_imagealpha = YYGetFloat(arg, 1);
}

// ============================================================================
// Sound actions
// ============================================================================

void F_ActionSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int soundid = YYGetInt32(arg, 0);
    bool loop = YYGetBool(arg, 1);
    YYGML_action_sound(soundid, loop);
}

void YYGML_action_sound(int _soundid, bool _loop)
{
    if (g_UseNewAudio)
    {
        Audio_PlaySound(_soundid, 1.0, _loop ? 1 : 0);
    }
    else
    {
        CSound* snd = Sound_Data(_soundid);
        if (snd != NULL)
        {
            SND_Play(snd->s_origname, snd->GetSoundId(), _loop);
        }
        else
        {
            Error_Show_Action("Trying to play non-existing sound.", false);
        }
    }
}

void F_ActionEndSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int soundid = YYGetInt32(arg, 0);
    YYGML_action_end_sound(soundid);
}

void YYGML_action_end_sound(int _soundid)
{
    if (g_UseNewAudio)
    {
        Audio_StopSound(_soundid);
    }
    else
    {
        CSound* snd = Sound_Data(_soundid);
        if (snd != NULL)
        {
            SND_Stop(snd->s_origname, snd->GetSoundId());
        }
        else
        {
            Error_Show_Action("Trying to stop non-existing sound.", false);
        }
    }
}

void F_ActionIfSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int soundid = YYGetInt32(arg, 0);
    bool playing = false;
    if (g_UseNewAudio)
    {
        playing = Audio_SoundIsPlaying(soundid);
    }
    else
    {
        CSound* snd = Sound_Data(soundid);
        if (snd != NULL)
        {
            playing = SND_IsPlaying(snd->s_origname, snd->GetSoundId());
        }
    }
    Result.kind = VALUE_REAL;
    Result.val = (double)playing;
}

// ============================================================================
// Room, alarm, sleep & timeline actions
// ============================================================================

void F_ActionPreviousRoom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Command_PreviousRoom(0);
}

void F_ActionNextRoom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Command_NextRoom(0);
}

void YYGML_action_next_room()
{
    Command_NextRoom(0);
}

void F_ActionCurrentRoom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Command_CurrentRoom(0);
}

void F_ActionAnotherRoom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    Command_GotoRoom(YYGetInt32(arg, 0), 0);
}

void F_ActionIfPreviousRoom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)(Current_Room != Room_First());
}

void F_ActionIfNextRoom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)(Current_Room != Room_Last());
}

void F_ActionSetAlarm(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int alarmIdx = YYGetInt32(arg, 1);
    int steps = YYGetInt32(arg, 0);
    if (Argument_Relative && selfinst->GetTimer(alarmIdx) >= 0)
    {
        selfinst->SetTimer(alarmIdx, steps + selfinst->GetTimer(alarmIdx));
    }
    else
    {
        selfinst->SetTimer(alarmIdx, steps);
    }
}

void YYGML_action_set_alarm(CInstance* _pSelf, int _alarm, int _val)
{
    // Note: original parameter naming in YoYo source has _alarm = steps and _val = alarm index.
    if (Argument_Relative && _pSelf->GetTimer(_val) >= 0)
    {
        _pSelf->SetTimer(_val, _alarm + _pSelf->GetTimer(_val));
    }
    else
    {
        _pSelf->SetTimer(_val, _alarm);
    }
}

void F_ActionSleep(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    double ms = YYGetReal(arg, 0);
    if (YYGetBool(arg, 1))
    {
        Draw_Room();
        GR_D3D_Finish_Frame(true);
        GR_D3D_Start_Frame();
    }
    Timing_Sleep((int64)lrint(ms * 1000.0));
}

void F_ActionSetTimeline(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int idx = YYGetInt32(arg, 0);
    float pos = YYGetFloat(arg, 1);
    selfinst->i_timelineindex = idx;
    selfinst->i_timelineposition = pos;
    selfinst->i_timelinerunning = true;
}

void F_ActionSetTimelinePosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float pos = YYGetFloat(arg, 0);
    if (Argument_Relative)
    {
        pos += selfinst->i_timelineposition;
    }
    selfinst->i_timelineposition = pos;
}

void F_ActionSetTimelineSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float spd = YYGetFloat(arg, 0);
    if (Argument_Relative)
    {
        spd += selfinst->i_timelinespeed;
    }
    selfinst->i_timelinespeed = spd;
}

void F_ActionTimelineSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int idx = YYGetInt32(arg, 0);
    float pos = YYGetFloat(arg, 1);
    int startImmediately = YYGetInt32(arg, 2);
    int loop = YYGetInt32(arg, 3);
    selfinst->i_timelineindex = idx;
    selfinst->i_timelineposition = pos;
    selfinst->i_timelinerunning = (startImmediately == 0);
    selfinst->i_timelineloop = (loop == 1);
}

void F_ActionTimelineStart(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc; (void)arg;
    selfinst->i_timelinerunning = true;
}

void F_ActionTimelinePause(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc; (void)arg;
    selfinst->i_timelinerunning = false;
}

void F_ActionTimelineStop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc; (void)arg;
    selfinst->i_timelineposition = 0.0f;
    selfinst->i_timelinerunning = false;
}

// ============================================================================
// Dialog, game control & resource replacement actions
// ============================================================================

void F_ActionMessage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int maxLen = 16;
    char* base = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* cur = base;
    *base = '\0';
    STRING_RValue(&cur, &base, &maxLen, &arg[0]);
    String_Replace_Hash(base);
    ShowMessage(base);
    IO_Clear();
    MemoryManager::Free(base);
}

void F_ActionShowInfo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    IO_Clear();
}

void F_ActionShowVideo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    splash_opt_fullscreen = YYGetBool(arg, 1);
    splash_opt_inmain = !splash_opt_fullscreen;
    const char* fname = YYGetString(arg, 0);
    bool loop = YYGetBool(arg, 2);
    if (!Splash_Show_Movie((String)fname, loop))
    {
        Error_Show_Action("Video file not found (or name too long).", false);
    }
    IO_Clear();
}

void F_ActionEndGame(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Command_EndGame();
}

void YYGML_action_end_game()
{
    Command_EndGame();
}

void F_ActionRestartGame(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Command_RestartGame();
}

void YYGML_action_restart_game()
{
    Command_RestartGame();
}

void F_ActionSaveGame(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    Command_SaveGame((String)YYGetString(arg, 0));
}

void F_ActionLoadGame(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    Command_LoadGame((String)YYGetString(arg, 0));
}

void F_ActionReplaceSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    const char* fname = YYGetString(arg, 1);
    int imgnumb = YYGetInt32(arg, 2);
    if (Sprite_Exists(ind))
    {
        if (FileExists((String)fname))
        {
            CSprite* spr = Sprite_Data(ind);
            Sprite_Replace(
                ind,
                (String)fname,
                imgnumb,
                spr->GetCollisionChecking(),
                spr->GetTransparent(),
                spr->GetSmooth(),
                spr->GetPreload(),
                spr->GetXOrigin(),
                spr->GetYOrigin());
        }
        else
        {
            Error_Show_Action("File does not exist.", false);
        }
    }
    else
    {
        Error_Show_Action("Trying to replace non-existing resource.", false);
    }
}

void F_ActionReplaceSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    const char* fname = YYGetString(arg, 1);
    if (Sound_Exists(ind))
    {
        if (FileExists((String)fname))
        {
            CSound* snd = Sound_Data(ind);
            Sound_Replace(ind, (String)fname, snd->s_kind, snd->s_preload);
        }
        else
        {
            Error_Show_Action("File does not exist.", false);
        }
    }
    else
    {
        Error_Show_Action("Trying to replace non-existing resource.", false);
    }
}

void F_ActionReplaceBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    const char* fname = YYGetString(arg, 1);
    if (Background_Exists(ind))
    {
        if (FileExists((String)fname))
        {
            CBackground* bg = Background_Data(ind);
            bool transp = bg->GetTransparent();
            bool smooth = bg->Smooth();
            bool preload = bg->GetPreload();
            Background_Replace(ind, (String)fname, transp, smooth, preload);
        }
        else
        {
            Error_Show_Action("File does not exist.", false);
        }
    }
    else
    {
        Error_Show_Action("Trying to replace non-existing resource.", false);
    }
}

// ============================================================================
// Conditional & script/event actions
// ============================================================================

void F_ActionIfEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    int objects = YYGetInt32(arg, 2);
    if (Argument_Relative)
    {
        x += selfinst->i_x;
        y += selfinst->i_y;
    }
    bool res = (objects != 0) ? Command_IsEmpty(selfinst, x, y) : Command_IsFree(selfinst, x, y);
    Result.val = (double)res;
}

void F_ActionIfCollision(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    int objects = YYGetInt32(arg, 2);
    if (Argument_Relative)
    {
        x += selfinst->i_x;
        y += selfinst->i_y;
    }
    bool res = (objects != 0) ? Command_IsEmpty(selfinst, x, y) : Command_IsFree(selfinst, x, y);
    Result.val = (double)(!res);
}

void F_ActionIf(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    COPY_RValue(&Result, &arg[0]);
}

void F_ActionIfNumber(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int objId = YYGetInt32(arg, 0);
    double val = YYGetReal(arg, 1);
    int typeIf = YYGetInt32(arg, 2);
    Result.kind = VALUE_REAL;
    Result.val = (double)YYGML_action_if_number(objId, val, typeIf);
}

bool YYGML_action_if_number(int _objectID, double _val, int _typeIf)
{
    int numb = Command_InstanceNumber(_objectID);
    if (_typeIf == 1)
    {
        return (double)numb < _val;
    }
    if (_typeIf == 2)
    {
        return (double)numb > _val;
    }
    return (double)numb == _val;
}

void F_ActionIfObject(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    int obj = YYGetInt32(arg, 0);
    float x = YYGetFloat(arg, 1);
    float y = YYGetFloat(arg, 2);
    bool res;
    if (Argument_Relative)
    {
        res = Command_IsMeeting(selfinst, obj, x + selfinst->i_x, y + selfinst->i_y);
    }
    else
    {
        res = Command_IsMeeting(selfinst, obj, x, y);
    }
    Result.kind = VALUE_REAL;
    Result.val = (double)res;
}

void F_ActionIfQuestion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int maxLen = 16;
    char* base = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* cur = base;
    *base = '\0';
    STRING_RValue(&cur, &base, &maxLen, &arg[0]);
    String_Replace_Hash(base);
    Result.kind = VALUE_REAL;
    Result.val = (double)InputQuery::Question("", base);
    IO_Clear();
    MemoryManager::Free(base);
}

void F_ActionIfDice(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double sides = YYGetReal(arg, 0);
    Result.kind = VALUE_REAL;
    if (sides <= 1.0)
    {
        Result.val = 1.0;
    }
    else
    {
        int r = (int)lrint(sides * 1000.0);
        Result.val = (double)(YYRandom(r) < 1001u);
    }
}

void F_ActionIfMouse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int button = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    if (button == 1)
    {
        Result.val = (double)(IO_Button_Down(1, 0) || IO_Button_Released(1, 0));
    }
    else if (button == 2)
    {
        Result.val = (double)(IO_Button_Down(2, 0) || IO_Button_Released(2, 0));
    }
    else if (button == 3)
    {
        Result.val = (double)(IO_Button_Down(3, 0) || IO_Button_Released(3, 0));
    }
    else
    {
        Result.val = (double)(IO_Button_Current_Get(0) == 0);
    }
}

void F_ActionIfAligned(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = 0.0;
    double hsnap = YYGetReal(arg, 0);
    double vsnap = YYGetReal(arg, 1);
    if (hsnap <= 0.0 || fabs((double)selfinst->i_x - (double)lrint((double)selfinst->i_x / hsnap) * hsnap) < 0.001)
    {
        if (vsnap <= 0.0 || fabs((double)selfinst->i_y - (double)lrint((double)selfinst->i_y / vsnap) * vsnap) < 0.001)
        {
            Result.val = 1.0;
        }
    }
}

void F_ActionExecuteScript(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    RValue args[5];
    memset(args, 0, sizeof(args));
    for (int i = 0; i < 5; ++i)
    {
        COPY_RValue(&args[i], &arg[i]);
    }
    DynamicArrayOfRValue arr;
    arr.length = 5;
    arr.arr = args;
    Script_Perform(YYGetInt32(arg, 0), selfinst, otherinst, 5, &Result, &arr);
    if (Code_Error_Occured)
    {
        Error_Show_Action(Code_Error_String->get(), false);
    }
    for (int i = 0; i < 5; ++i)
    {
        FREE_RValue(&args[i]);
    }
}

void F_ActionInherited(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)argc; (void)arg;
    if (Object_Exists(Current_Object))
    {
        int parent = Object_Data(Current_Object)->GetParent();
        if (Object_Exists(parent))
        {
            Perform_Event_Object(selfinst, otherinst, parent, Current_Event_Type, Current_Event_Number);
        }
    }
}

void F_ActionIfVariable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int typeIf = YYGetInt32(arg, 2);
    Result.val = (double)YYGML_action_if_variable(arg[0], arg[1], typeIf);
}

bool YYGML_action_if_variable(const RValue& _val1, const RValue& _val2, int _typeIf)
{
    int cmp = YYCompareVal(_val1, _val2, g_GMLMathEpsilon);
    switch (_typeIf)
    {
    case 1:
        return cmp < 0;
    case 2:
        return cmp > 0;
    case 3:
        return cmp <= 0;
    case 4:
        return cmp >= 0;
    default:
        return cmp == 0;
    }
}

void F_ActionDrawVariable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    char* str = YYGML_string(arg[0]);
    float x = YYGetFloat(arg, 1);
    float y = YYGetFloat(arg, 2);
    if (Argument_Relative)
    {
        GR_Text_Draw(x + selfinst->i_x, y + selfinst->i_y, str, -1, -1);
    }
    else
    {
        GR_Text_Draw(x, y, str, -1, -1);
    }
    MemoryManager::Free(str);
}

// ============================================================================
// Score, lives, health & caption actions
// ============================================================================

void F_ActionSetScore(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int val = YYGetInt32(arg, 0);
    if (Argument_Relative)
    {
        Score += val;
    }
    else
    {
        Score = val;
    }
}

void F_ActionIfScore(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    double val = YYGetReal(arg, 0);
    int typeIf = YYGetInt32(arg, 1);
    bool res;
    if (typeIf == 1)
    {
        res = (double)Score < val;
    }
    else if (typeIf == 2)
    {
        res = (double)Score > val;
    }
    else
    {
        res = (double)Score == val;
    }
    Result.val = (double)res;
}

void F_ActionDrawScore(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int maxLen = 64;
    char* base = (char*)MemoryManager::Alloc(64, __FILE__, __LINE__, true);
    char* cur = base;
    *base = '\0';
    STRING_RValue(&cur, &base, &maxLen, &arg[2]);
    String_Replace_Hash(base);

    char numbuf[64];
    snprintf(numbuf, sizeof(numbuf), "%d", Score);
    size_t nlen = strlen(numbuf);
    size_t blen = strlen(base);
    int total = (int)(blen + nlen);
    if (total >= maxLen)
    {
        char* grown = (char*)MemoryManager::Alloc(total + 1, __FILE__, __LINE__, true);
        memcpy(grown, base, blen + 1);
        MemoryManager::Free(base);
        base = grown;
    }
    strcpy(base + blen, numbuf);

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    if (Argument_Relative)
    {
        GR_Text_Draw(x + selfinst->i_x, y + selfinst->i_y, base, -1, -1);
    }
    else
    {
        GR_Text_Draw(x, y, base, -1, -1);
    }
    MemoryManager::Free(base);
}

void F_ActionHighscoreShow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc; (void)arg;
    int cx = Run_Room->r_width >> 1;
    int cy = Run_Room->r_height >> 1;
    RValue hsArgs[4];
    hsArgs[0].kind = VALUE_REAL;
    hsArgs[0].val = (double)(cx - 100);
    hsArgs[1].kind = VALUE_REAL;
    hsArgs[1].val = (double)(cy - 100);
    hsArgs[2].kind = VALUE_REAL;
    hsArgs[2].val = (double)(cx + 100);
    hsArgs[3].kind = VALUE_REAL;
    hsArgs[3].val = (double)(cx + 100);
    F_DrawHighscore(Result, selfinst, otherinst, 4, hsArgs);
}

void F_ActionHighscoreClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    HighScore_Clear();
}

void F_ActionSetLife(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int val = YYGetInt32(arg, 0);
    int oldLives = Lives;
    if (Argument_Relative)
    {
        Lives += val;
    }
    else
    {
        Lives = val;
    }
    if (oldLives > 0 && Lives <= 0)
    {
        Perform_Event_All(7, 6);
    }
}

void F_ActionIfLife(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int val = YYGetInt32(arg, 0);
    int typeIf = YYGetInt32(arg, 1);
    bool res;
    if (typeIf == 1)
    {
        res = Lives < val;
    }
    else if (typeIf == 2)
    {
        res = Lives > val;
    }
    else
    {
        res = Lives == val;
    }
    Result.kind = VALUE_REAL;
    Result.val = (double)res;
}

void F_ActionDrawLife(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int maxLen = 16;
    char* base = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* cur = base;
    *base = '\0';
    STRING_RValue(&cur, &base, &maxLen, &arg[2]);
    String_Replace_Hash(base);

    char numbuf[64];
    snprintf(numbuf, sizeof(numbuf), "%d", Lives);
    size_t nlen = strlen(numbuf);
    size_t blen = strlen(base);
    int total = (int)(blen + nlen);
    if (total >= maxLen)
    {
        char* grown = (char*)MemoryManager::Alloc(total + 1, __FILE__, __LINE__, true);
        memcpy(grown, base, blen + 1);
        MemoryManager::Free(base);
        base = grown;
    }
    strcpy(base + blen, numbuf);

    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    if (Argument_Relative)
    {
        GR_Text_Draw(x + selfinst->i_x, y + selfinst->i_y, base, -1, -1);
    }
    else
    {
        GR_Text_Draw(x, y, base, -1, -1);
    }
    MemoryManager::Free(base);
}

void F_ActionDrawLifeImages(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x = YYGetFloat(arg, 0);
    float y = YYGetFloat(arg, 1);
    int sprIdx = YYGetInt32(arg, 2);
    if (Sprite_Exists(sprIdx))
    {
        CSprite* spr = Sprite_Data(sprIdx);
        int w = spr->GetWidth();
        for (int i = 0; i < Lives; ++i)
        {
            if (Argument_Relative)
            {
                spr->Draw(0, selfinst->i_x + x + (float)(i * w), selfinst->i_y + y, 1.0f, 1.0f, 0.0f, 0xFFFFFFu, 1.0f);
            }
            else
            {
                spr->Draw(0, x + (float)(i * w), y, 1.0f, 1.0f, 0.0f, 0xFFFFFFu, 1.0f);
            }
        }
    }
}

void F_ActionSetHealth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    double val = YYGetReal(arg, 0);
    double oldHealth = Health;
    if (Argument_Relative)
    {
        Health += val;
    }
    else
    {
        Health = val;
    }
    if (oldHealth > 0.0 && Health <= 0.0)
    {
        Perform_Event_All(7, 9);
    }
}

void F_ActionIfHealth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double val = YYGetReal(arg, 0);
    int typeIf = YYGetInt32(arg, 1);
    bool res;
    if (typeIf == 1)
    {
        res = Health < val;
    }
    else if (typeIf == 2)
    {
        res = Health > val;
    }
    else
    {
        res = Health == val;
    }
    Result.kind = VALUE_REAL;
    Result.val = (double)res;
}

void F_ActionDrawHealth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    static const TColor s_backColors[17] = {
        0x000000u, 0x000000u, 0x808080u, 0xC0C0C0u, 0xFFFFFFu,
        0x000080u, 0x008000u, 0x008080u, 0x800000u, 0x800080u,
        0x808000u, 0x0000FFu, 0x00FF00u, 0x00FFFFu, 0xFF0000u,
        0xFF00FFu, 0xFFFF00u
    };
    static const TColor s_maxColors[18] = {
        0x00FF00u, 0xFFFFFFu, 0x000000u, 0x000000u, 0x000000u, 0x000000u,
        0x000000u, 0x000000u, 0x000000u, 0x000000u, 0x000000u, 0x000000u,
        0x000000u, 0x000000u, 0x000000u, 0x000000u, 0x000000u, 0x000000u
    };
    static const TColor s_midColors[18] = {
        0x00FFFFu, 0x808080u, 0x000000u, 0x000000u, 0x000000u, 0x000000u,
        0x000000u, 0x000000u, 0x000000u, 0x000000u, 0x000000u, 0x000000u,
        0x000000u, 0x000000u, 0x000000u, 0x000000u, 0x000000u, 0x000000u
    };
    static const TColor s_minColors[18] = {
        0x0000FFu, 0x000000u, 0x000000u, 0x808080u, 0xC0C0C0u, 0xFFFFFFu,
        0x000080u, 0x008000u, 0x008080u, 0x800000u, 0x800080u, 0x808000u,
        0x0000FFu, 0x00FF00u, 0x00FFFFu, 0xFF0000u, 0xFF00FFu, 0xFFFF00u
    };

    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    unsigned int backIdx = (unsigned int)YYGetInt32(arg, 4);
    int barIdx = YYGetInt32(arg, 5);
    bool showBack = YYGetBool(arg, 4);

    TColor backcol = (backIdx <= 16u) ? s_backColors[backIdx] : 0u;
    TColor maxcol = 0u;
    TColor midcol = 0u;
    TColor mincol = 0u;
    if ((unsigned int)barIdx <= 17u)
    {
        maxcol = s_maxColors[barIdx];
        midcol = s_midColors[barIdx];
        mincol = s_minColors[barIdx];
    }
    if (barIdx > 1)
    {
        maxcol = mincol;
        midcol = mincol;
    }

    if (Argument_Relative)
    {
        GR_Draw_Healthbar(
            x1 + selfinst->i_x,
            y1 + selfinst->i_y,
            x2 + selfinst->i_x,
            y2 + selfinst->i_y,
            (float)Health,
            backcol,
            mincol,
            midcol,
            maxcol,
            0,
            showBack,
            true);
    }
    else
    {
        GR_Draw_Healthbar(
            x1, y1, x2, y2,
            (float)Health,
            backcol,
            mincol,
            midcol,
            maxcol,
            0,
            showBack,
            true);
    }
}

void F_ActionSetCaption(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    Score_ShowCaptionSet = true;
    Score_ShowCaption = YYGetBool(arg, 0);
    if (Score_Caption != NULL)
    {
        delete Score_Caption;
    }
    Score_Caption = new RefString(YYGetString(arg, 1));

    Lives_ShowCaption = YYGetBool(arg, 2);
    if (Lives_Caption != NULL)
    {
        delete Lives_Caption;
    }
    Lives_Caption = new RefString(YYGetString(arg, 3));

    Health_ShowCaption = YYGetBool(arg, 4);
    if (Health_Caption != NULL)
    {
        delete Health_Caption;
    }
    Health_Caption = new RefString(YYGetString(arg, 5));
}

// ============================================================================
// Particle system, type & emitter actions
// ============================================================================

void F_ActionPartSystCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    ParticleSystem_Clear(Function_Action::part_syst);
    ParticleSystem_Depth(Function_Action::part_syst, YYGetFloat(arg, 0));
    for (int i = 0; i < 16; ++i)
    {
        Function_Action::part_type[i] = -1;
        Function_Action::part_emit[i] = -1;
    }
}

void F_ActionPartSystDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (Function_Action::part_syst >= 0)
    {
        ParticleSystem_Destroy(Function_Action::part_syst);
    }
    Function_Action::part_syst = -1;
}

void F_ActionPartSystClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (Function_Action::part_syst >= 0)
    {
        ParticleSystem_Particles_Clear(Function_Action::part_syst);
    }
}

void F_ActionPartTypeCreateOld(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int shape = YYGetInt32(arg, 1);
    float sizemin = YYGetFloat(arg, 2);
    float sizemax = YYGetFloat(arg, 3);
    TColor col1 = (TColor)YYGetInt32(arg, 4);
    TColor col2 = (TColor)YYGetInt32(arg, 5);

    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_type[ind] < 0)
    {
        Function_Action::part_type[ind] = ParticleType_Create();
    }
    int pt = Function_Action::part_type[ind];
    ParticleType_Shape(pt, shape);
    ParticleType_Size(pt, sizemin, sizemax, 0.0f, 0.0f);
    ParticleType_Color2(pt, col1, col2);
}

void F_ActionPartTypeCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int shape = YYGetInt32(arg, 1);
    int spr = YYGetInt32(arg, 2);
    float sizemin = YYGetFloat(arg, 3);
    float sizemax = YYGetFloat(arg, 4);
    float sizeincr = YYGetFloat(arg, 5);

    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_type[ind] < 0)
    {
        Function_Action::part_type[ind] = ParticleType_Create();
    }
    int pt = Function_Action::part_type[ind];
    ParticleType_Shape(pt, shape);
    ParticleType_Sprite(pt, spr, true, false, false);
    ParticleType_Size(pt, sizemin, sizemax, sizeincr, 0.0f);
}

void F_ActionPartTypeColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int mode = YYGetInt32(arg, 1);
    TColor col1 = (TColor)YYGetInt32(arg, 2);
    TColor col2 = (TColor)YYGetInt32(arg, 3);
    float a1 = YYGetFloat(arg, 4);
    float a2 = YYGetFloat(arg, 5);

    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_type[ind] < 0)
    {
        Function_Action::part_type[ind] = ParticleType_Create();
    }
    int pt = Function_Action::part_type[ind];
    if (mode != 0)
    {
        ParticleType_Color2(pt, col1, col2);
    }
    else
    {
        ParticleType_Color_Mix(pt, col1, col2);
    }
    ParticleType_Alpha2(pt, a1, a2);
}

void F_ActionPartTypeLife(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int lifemin = YYGetInt32(arg, 1);
    int lifemax = YYGetInt32(arg, 2);

    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_type[ind] < 0)
    {
        Function_Action::part_type[ind] = ParticleType_Create();
    }
    ParticleType_Life(Function_Action::part_type[ind], lifemin, lifemax);
}

void F_ActionPartTypeSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    float spmin = YYGetFloat(arg, 1);
    float spmax = YYGetFloat(arg, 2);
    float fric = YYGetFloat(arg, 5);
    float dirmin = YYGetFloat(arg, 3);
    float dirmax = YYGetFloat(arg, 4);

    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_type[ind] < 0)
    {
        Function_Action::part_type[ind] = ParticleType_Create();
    }
    int pt = Function_Action::part_type[ind];
    ParticleType_Speed(pt, spmin, spmax, -fric, 0.0f);
    ParticleType_Direction(pt, dirmin, dirmax, 0.0f, 0.0f);
}

void F_ActionPartTypeGravity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    float grav = YYGetFloat(arg, 1);
    float gravdir = YYGetFloat(arg, 2);

    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_type[ind] < 0)
    {
        Function_Action::part_type[ind] = ParticleType_Create();
    }
    ParticleType_Gravity(Function_Action::part_type[ind], grav, gravdir);
}

void F_ActionPartTypeSecondary(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int stepNumb = YYGetInt32(arg, 2);
    int stepType = YYGetInt32(arg, 1);
    int deathNumb = YYGetInt32(arg, 4);
    int deathType = YYGetInt32(arg, 3);

    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_type[ind] < 0)
    {
        Function_Action::part_type[ind] = ParticleType_Create();
    }
    int pt = Function_Action::part_type[ind];
    ParticleType_Step(pt, stepNumb, Function_Action::part_type[stepType]);
    ParticleType_Death(pt, deathNumb, Function_Action::part_type[deathType]);
}

void F_ActionPartEmitCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int shape = YYGetInt32(arg, 1);
    float xmin = YYGetFloat(arg, 2);
    float xmax = YYGetFloat(arg, 3);
    float ymin = YYGetFloat(arg, 4);
    float ymax = YYGetFloat(arg, 5);

    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_emit[ind] < 0)
    {
        Function_Action::part_emit[ind] = ParticleSystem_Emitter_Create(Function_Action::part_syst);
    }
    ParticleSystem_Emitter_Region(
        Function_Action::part_syst,
        Function_Action::part_emit[ind],
        xmin, xmax, ymin, ymax,
        shape, 0);
}

void F_ActionPartEmitDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_emit[ind] >= 0)
    {
        ParticleSystem_Emitter_Destroy(Function_Action::part_syst, Function_Action::part_emit[ind]);
    }
}

void F_ActionPartEmitBurst(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int type = YYGetInt32(arg, 1);
    int numb = YYGetInt32(arg, 2);
    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_emit[ind] < 0)
    {
        Error_Show_Action("The particle emitter must first be created.", false);
    }
    else
    {
        ParticleSystem_Emitter_Burst(
            Function_Action::part_syst,
            Function_Action::part_emit[ind],
            Function_Action::part_type[type],
            numb);
    }
}

void F_ActionPartEmitStream(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int ind = YYGetInt32(arg, 0);
    int type = YYGetInt32(arg, 1);
    int numb = YYGetInt32(arg, 2);
    if (Function_Action::part_syst < 0)
    {
        Function_Action::part_syst = ParticleSystem_Create(-1, true);
    }
    if (Function_Action::part_emit[ind] < 0)
    {
        Error_Show_Action("The particle emitter must first be created.", false);
    }
    else
    {
        ParticleSystem_Emitter_Stream(
            Function_Action::part_syst,
            Function_Action::part_emit[ind],
            Function_Action::part_type[type],
            numb);
    }
}

// ============================================================================
// CD, cursor, webpage & drawing actions
// ============================================================================

void F_ActionCDPlay(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int startTrack = YYGetInt32(arg, 0);
    int endTrack = YYGetInt32(arg, 1);
    CD_Play(startTrack, endTrack);
}

void F_ActionCDStop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CD_Stop();
}

void F_ActionCDPause(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CD_Pause();
}

void F_ActionCDResume(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CD_Resume();
}

void F_ActionCDPresent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_Present();
}

void F_ActionCDPlaying(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_Playing();
}

void F_ActionSetCursor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    Cursor_Sprite = YYGetInt32(arg, 0);
    int show = YYGetInt32(arg, 1);
    option_showcursor = (show > 0);
    GR_Window_Set_Cursor(option_showcursor ? 0 : -1);
}

void F_ActionWebpage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    String workingdir = GetCurrentDir();
    const char* url = YYGetString(arg, 0);
    if (url == NULL || !File_ShellExecute((String)url, "", workingdir))
    {
        Error_Show_Action("Failed to open the webpage.", false);
    }
    MemoryManager::Free(workingdir);
}

void F_ActionDrawSprite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int sprIdx = YYGetInt32(arg, 0);
    float x = YYGetFloat(arg, 1);
    float y = YYGetFloat(arg, 2);
    int subimg = YYGetInt32(arg, 3);
    if (Sprite_Exists(sprIdx))
    {
        if (subimg < 0)
        {
            subimg = (int)selfinst->i_imageindex;
        }
        CSprite* spr = Sprite_Data(sprIdx);
        if (Argument_Relative)
        {
            spr->Draw(subimg, x + selfinst->i_x, y + selfinst->i_y, 1.0f, 1.0f, 0.0f, 0xFFFFFFu, 1.0f);
        }
        else
        {
            spr->Draw(subimg, x, y, 1.0f, 1.0f, 0.0f, 0xFFFFFFu, 1.0f);
        }
    }
    else
    {
        Error_Show_Action("Trying to draw a non-existing sprite.", false);
    }
}

void F_ActionDrawBackground(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int bgIdx = YYGetInt32(arg, 0);
    float x = YYGetFloat(arg, 1);
    float y = YYGetFloat(arg, 2);
    int tiled = YYGetInt32(arg, 3);
    if (Background_Exists(bgIdx))
    {
        CBackground* bg = Background_Data(bgIdx);
        if (Argument_Relative)
        {
            bg->DrawTiled(
                x + selfinst->i_x,
                y + selfinst->i_y,
                1.0f, 1.0f,
                tiled > 0, tiled > 0,
                0.0f, 0.0f,
                (float)Run_Room->r_width,
                (float)Run_Room->r_height,
                0xFFFFFFu,
                1.0f);
        }
        else
        {
            bg->DrawTiled(
                x, y,
                1.0f, 1.0f,
                tiled > 0, tiled > 0,
                0.0f, 0.0f,
                (float)Run_Room->r_width,
                (float)Run_Room->r_height,
                0xFFFFFFu,
                1.0f);
        }
    }
    else
    {
        Error_Show_Action("Trying to draw a non-existing background.", false);
    }
}

void F_ActionDrawText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int maxLen = 16;
    char* base = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* cur = base;
    *base = '\0';
    STRING_RValue(&cur, &base, &maxLen, &arg[0]);
    String_Replace_Hash(base);

    float x = YYGetFloat(arg, 1);
    float y = YYGetFloat(arg, 2);
    if (Argument_Relative)
    {
        GR_Text_Draw(x + selfinst->i_x, y + selfinst->i_y, base, -1, -1);
    }
    else
    {
        GR_Text_Draw(x, y, base, -1, -1);
    }
    MemoryManager::Free(base);
}

void F_ActionDrawTextTransformed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int maxLen = 16;
    char* base = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    char* cur = base;
    *base = '\0';
    STRING_RValue(&cur, &base, &maxLen, &arg[0]);
    String_Replace_Hash(base);

    float x = YYGetFloat(arg, 1);
    float y = YYGetFloat(arg, 2);
    float xsc = YYGetFloat(arg, 3);
    float ysc = YYGetFloat(arg, 4);
    float angle = YYGetFloat(arg, 5);
    if (Argument_Relative)
    {
        GR_Text_Draw_Transformed(x + selfinst->i_x, y + selfinst->i_y, base, -1, -1, xsc, ysc, angle);
    }
    else
    {
        GR_Text_Draw_Transformed(x, y, base, -1, -1, xsc, ysc, angle);
    }
    MemoryManager::Free(base);
}

void F_ActionDrawRectangle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    bool outline = YYGetInt32(arg, 4) > 0;
    if (Argument_Relative)
    {
        YYGML_draw_rectangle(x1 + selfinst->i_x, y1 + selfinst->i_y, x2 + selfinst->i_x, y2 + selfinst->i_y, outline);
    }
    else
    {
        YYGML_draw_rectangle(x1, y1, x2, y2, outline);
    }
}

void F_ActionDrawGradientHor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    TColor col1 = (TColor)YYGetInt32(arg, 4);
    TColor col2 = (TColor)YYGetInt32(arg, 5);
    if (Argument_Relative)
    {
        GR_Draw_Rectangle_Ext(
            x1 + selfinst->i_x, y1 + selfinst->i_y,
            x2 + selfinst->i_x, y2 + selfinst->i_y,
            col1, col2, col2, col1, false);
    }
    else
    {
        GR_Draw_Rectangle_Ext(x1, y1, x2, y2, col1, col2, col2, col1, false);
    }
}

void F_ActionDrawGradientVert(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    TColor col1 = (TColor)YYGetInt32(arg, 4);
    TColor col2 = (TColor)YYGetInt32(arg, 5);
    if (Argument_Relative)
    {
        GR_Draw_Rectangle_Ext(
            x1 + selfinst->i_x, y1 + selfinst->i_y,
            x2 + selfinst->i_x, y2 + selfinst->i_y,
            col1, col1, col2, col2, false);
    }
    else
    {
        GR_Draw_Rectangle_Ext(x1, y1, x2, y2, col1, col1, col2, col2, false);
    }
}

void F_ActionDrawEllipse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    bool outline = YYGetBool(arg, 4);
    if (Argument_Relative)
    {
        GR_Draw_Ellipse(x1 + selfinst->i_x, y1 + selfinst->i_y, x2 + selfinst->i_x, y2 + selfinst->i_y, outline);
    }
    else
    {
        GR_Draw_Ellipse(x1, y1, x2, y2, outline);
    }
}

void F_ActionDrawEllipseGradient(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    TColor col1 = (TColor)YYGetInt32(arg, 4);
    TColor col2 = (TColor)YYGetInt32(arg, 5);
    if (Argument_Relative)
    {
        GR_Draw_Ellipse_Ext(x1 + selfinst->i_x, y1 + selfinst->i_y, x2 + selfinst->i_x, y2 + selfinst->i_y, col1, col2, false);
    }
    else
    {
        GR_Draw_Ellipse_Ext(x1, y1, x2, y2, col1, col2, false);
    }
}

void F_ActionDrawLine(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    if (Argument_Relative)
    {
        GR_Draw_Line(x1 + selfinst->i_x, y1 + selfinst->i_y, x2 + selfinst->i_x, y2 + selfinst->i_y);
    }
    else
    {
        GR_Draw_Line(x1, y1, x2, y2);
    }
}

void F_ActionDrawArrow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    float x1 = YYGetFloat(arg, 0);
    float y1 = YYGetFloat(arg, 1);
    float x2 = YYGetFloat(arg, 2);
    float y2 = YYGetFloat(arg, 3);
    float size = YYGetFloat(arg, 4);
    if (Argument_Relative)
    {
        GR_Draw_Arrow(x1 + selfinst->i_x, y1 + selfinst->i_y, x2 + selfinst->i_x, y2 + selfinst->i_y, size);
    }
    else
    {
        GR_Draw_Arrow(x1, y1, x2, y2, size);
    }
}

void F_ActionColor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    YYGML_draw_set_colour((TColor)YYGetInt32(arg, 0));
}

void F_ActionFont(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    GR_Text_Set_Font(YYGetInt32(arg, 0));
    GR_Text_Set_HAlign(YYGetInt32(arg, 1));
}

void F_ActionFullScreen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    YYGML_action_fullscreen(YYGetInt32(arg, 0));
}

void YYGML_action_fullscreen(int _type)
{
    if (_type == 2)
    {
        GR_Window_Set_FullScreen(true);
    }
    else if (_type == 1)
    {
        GR_Window_Set_FullScreen(false);
    }
    else
    {
        GR_Window_Set_FullScreen(!GR_Window_Get_FullScreen());
    }
}

void F_ActionSnapshot(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    Command_ScreenShot((String)YYGetString(arg, 0));
}

void F_ActionEffect(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    int kind = YYGetInt32(arg, 0);
    float x = YYGetFloat(arg, 1);
    float y = YYGetFloat(arg, 2);
    int size = YYGetInt32(arg, 3);
    TColor col = (TColor)YYGetInt32(arg, 4);
    bool below = YYGetBool(arg, 5);
    if (Argument_Relative)
    {
        Effect_Create(below, kind, x + selfinst->i_x, y + selfinst->i_y, size, col);
    }
    else
    {
        Effect_Create(below, kind, x, y, size, col);
    }
}

void F_ActionSetRelative(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    Argument_Relative = YYGetBool(arg, 0);
}

void YYGML_action_set_relative(bool _enabled)
{
    Argument_Relative = _enabled;
}

// ============================================================================
// Function table registration (0x006da6f0)
// ============================================================================

void InitActionFunctions()
{
    Function_Action::part_syst = -1;
    for (int i = 0; i < 16; ++i)
    {
        Function_Action::part_type[i] = 0;
        Function_Action::part_emit[i] = 0;
    }

    Function_Add("action_path_old", F_ActionUnknown, 3, false);
    Function_Add("action_set_sprite", F_ActionSetSprite, 2, false);
    Function_Add("action_draw_font", F_ActionUnknown, 1, false);
    Function_Add("action_draw_font_old", F_ActionUnknown, 6, false);
    Function_Add("action_fill_color", F_ActionUnknown, 1, false);
    Function_Add("action_fill_colour", F_ActionUnknown, 1, false);
    Function_Add("action_line_color", F_ActionUnknown, 1, false);
    Function_Add("action_line_colour", F_ActionUnknown, 1, false);
    Function_Add("action_highscore", F_ActionUnknown, 0, false);
    Function_Add("action_set_relative", F_ActionSetRelative, 1, false);
    Function_Add("action_move", F_ActionMove, 2, false);
    Function_Add("action_set_motion", F_ActionSetMotion, 2, false);
    Function_Add("action_set_hspeed", F_ActionSetHspeed, 1, false);
    Function_Add("action_set_vspeed", F_ActionSetVspeed, 1, false);
    Function_Add("action_set_gravity", F_ActionSetGravity, 2, false);
    Function_Add("action_set_friction", F_ActionSetFriction, 1, false);
    Function_Add("action_move_point", F_ActionMovePoint, 3, false);
    Function_Add("action_move_to", F_ActionMoveTo, 2, false);
    Function_Add("action_move_start", F_ActionMoveStart, 0, false);
    Function_Add("action_move_random", F_ActionMoveRandom, 2, false);
    Function_Add("action_snap", F_ActionSnap, 2, false);
    Function_Add("action_wrap", F_ActionWrap, 1, false);
    Function_Add("action_reverse_xdir", F_ActionReverseXDir, 0, false);
    Function_Add("action_reverse_ydir", F_ActionReverseYDir, 0, false);
    Function_Add("action_move_contact", F_ActionMoveContact, 3, false);
    Function_Add("action_bounce", F_ActionBounce, 2, false);
    Function_Add("action_path", F_ActionPath, 4, false);
    Function_Add("action_path_end", F_ActionPathEnd, 0, false);
    Function_Add("action_path_position", F_ActionPathPosition, 1, false);
    Function_Add("action_path_speed", F_ActionPathSpeed, 1, false);
    Function_Add("action_linear_step", F_ActionLinearStep, 4, false);
    Function_Add("action_potential_step", F_ActionPotentialStep, 4, false);
    Function_Add("action_kill_object", F_ActionKillObject, 0, false);
    Function_Add("action_create_object", F_ActionCreateObject, 3, false);
    Function_Add("action_create_object_motion", F_ActionCreateObjectMotion, 5, false);
    Function_Add("action_create_object_random", F_ActionCreateObjectRandom, 6, false);
    Function_Add("action_change_object", F_ActionChangeObject, 2, false);
    Function_Add("action_kill_position", F_ActionKillPosition, 2, false);
    Function_Add("action_sprite_set", F_ActionSpriteSet, 3, false);
    Function_Add("action_sprite_transform", F_ActionSpriteTransform, 4, true);
    Function_Add("action_sprite_color", F_ActionSpriteColor, 2, true);
    Function_Add("action_sprite_colour", F_ActionSpriteColor, 2, true);
    Function_Add("action_sound", F_ActionSound, 2, false);
    Function_Add("action_end_sound", F_ActionEndSound, 1, false);
    Function_Add("action_if_sound", F_ActionIfSound, 1, false);
    Function_Add("action_another_room", F_ActionAnotherRoom, 1, false);
    Function_Add("action_current_room", F_ActionCurrentRoom, 0, false);
    Function_Add("action_previous_room", F_ActionPreviousRoom, 0, false);
    Function_Add("action_next_room", F_ActionNextRoom, 0, false);
    Function_Add("action_if_previous_room", F_ActionIfPreviousRoom, 0, false);
    Function_Add("action_if_next_room", F_ActionIfNextRoom, 0, false);
    Function_Add("action_set_alarm", F_ActionSetAlarm, 2, false);
    Function_Add("action_sleep", F_ActionSleep, 2, false);
    Function_Add("action_set_timeline", F_ActionSetTimeline, 2, false);
    Function_Add("action_set_timeline_position", F_ActionSetTimelinePosition, 1, false);
    Function_Add("action_set_timeline_speed", F_ActionSetTimelineSpeed, 1, false);
    Function_Add("action_timeline_set", F_ActionTimelineSet, 4, false);
    Function_Add("action_timeline_start", F_ActionTimelineStart, 0, false);
    Function_Add("action_timeline_pause", F_ActionTimelinePause, 0, false);
    Function_Add("action_timeline_stop", F_ActionTimelineStop, 0, false);
    Function_Add("action_message", F_ActionMessage, 1, false);
    Function_Add("action_show_info", F_ActionShowInfo, 0, false);
    Function_Add("action_show_video", F_ActionShowVideo, 3, true);
    Function_Add("action_end_game", F_ActionEndGame, 0, false);
    Function_Add("action_restart_game", F_ActionRestartGame, 0, false);
    Function_Add("action_save_game", F_ActionSaveGame, 1, false);
    Function_Add("action_load_game", F_ActionLoadGame, 1, false);
    Function_Add("action_replace_sprite", F_ActionReplaceSprite, 3, true);
    Function_Add("action_replace_sound", F_ActionReplaceSound, 2, true);
    Function_Add("action_replace_background", F_ActionReplaceBackground, 2, true);
    Function_Add("action_if_empty", F_ActionIfEmpty, 3, false);
    Function_Add("action_if_collision", F_ActionIfCollision, 3, false);
    Function_Add("action_if", F_ActionIf, 1, false);
    Function_Add("action_if_number", F_ActionIfNumber, 3, false);
    Function_Add("action_if_object", F_ActionIfObject, 3, false);
    Function_Add("action_if_question", F_ActionIfQuestion, 1, false);
    Function_Add("action_if_dice", F_ActionIfDice, 1, false);
    Function_Add("action_if_mouse", F_ActionIfMouse, 1, false);
    Function_Add("action_if_aligned", F_ActionIfAligned, 2, false);
    Function_Add("action_execute_script", F_ActionExecuteScript, 6, false);
    Function_Add("action_inherited", F_ActionInherited, 0, false);
    Function_Add("action_if_variable", F_ActionIfVariable, 3, false);
    Function_Add("action_draw_variable", F_ActionDrawVariable, 3, false);
    Function_Add("action_set_score", F_ActionSetScore, 1, false);
    Function_Add("action_if_score", F_ActionIfScore, 2, false);
    Function_Add("action_draw_score", F_ActionDrawScore, 3, false);
    Function_Add("action_highscore_show", F_ActionHighscoreShow, 11, false);
    Function_Add("action_highscore_clear", F_ActionHighscoreClear, 0, false);
    Function_Add("action_set_life", F_ActionSetLife, 1, false);
    Function_Add("action_if_life", F_ActionIfLife, 2, false);
    Function_Add("action_draw_life", F_ActionDrawLife, 3, false);
    Function_Add("action_draw_life_images", F_ActionDrawLifeImages, 3, false);
    Function_Add("action_set_health", F_ActionSetHealth, 1, false);
    Function_Add("action_if_health", F_ActionIfHealth, 2, false);
    Function_Add("action_draw_health", F_ActionDrawHealth, 6, false);
    Function_Add("action_set_caption", F_ActionSetCaption, 6, false);
    Function_Add("action_partsyst_create", F_ActionPartSystCreate, 1, true);
    Function_Add("action_partsyst_destroy", F_ActionPartSystDestroy, 0, true);
    Function_Add("action_partsyst_clear", F_ActionPartSystClear, 0, true);
    Function_Add("action_parttype_create_old", F_ActionPartTypeCreateOld, 6, true);
    Function_Add("action_parttype_create", F_ActionPartTypeCreate, 6, true);
    Function_Add("action_parttype_color", F_ActionPartTypeColor, 6, true);
    Function_Add("action_parttype_colour", F_ActionPartTypeColor, 6, true);
    Function_Add("action_parttype_life", F_ActionPartTypeLife, 3, true);
    Function_Add("action_parttype_speed", F_ActionPartTypeSpeed, 6, true);
    Function_Add("action_parttype_gravity", F_ActionPartTypeGravity, 3, true);
    Function_Add("action_parttype_secondary", F_ActionPartTypeSecondary, 5, true);
    Function_Add("action_partemit_create", F_ActionPartEmitCreate, 6, true);
    Function_Add("action_partemit_destroy", F_ActionPartEmitDestroy, 1, true);
    Function_Add("action_partemit_burst", F_ActionPartEmitBurst, 3, true);
    Function_Add("action_partemit_stream", F_ActionPartEmitStream, 3, true);
    Function_Add("action_cd_play", F_ActionCDPlay, 2, true);
    Function_Add("action_cd_stop", F_ActionCDStop, 0, true);
    Function_Add("action_cd_pause", F_ActionCDPause, 0, true);
    Function_Add("action_cd_resume", F_ActionCDResume, 0, true);
    Function_Add("action_cd_present", F_ActionCDPresent, 0, true);
    Function_Add("action_cd_playing", F_ActionCDPlaying, 0, true);
    Function_Add("action_set_cursor", F_ActionSetCursor, 2, true);
    Function_Add("action_webpage", F_ActionWebpage, 1, true);
    Function_Add("action_draw_sprite", F_ActionDrawSprite, 4, false);
    Function_Add("action_draw_background", F_ActionDrawBackground, 4, false);
    Function_Add("action_draw_text", F_ActionDrawText, 3, false);
    Function_Add("action_draw_text_transformed", F_ActionDrawTextTransformed, 6, true);
    Function_Add("action_draw_rectangle", F_ActionDrawRectangle, 5, false);
    Function_Add("action_draw_gradient_hor", F_ActionDrawGradientHor, 6, true);
    Function_Add("action_draw_gradient_vert", F_ActionDrawGradientVert, 6, true);
    Function_Add("action_draw_ellipse", F_ActionDrawEllipse, 5, false);
    Function_Add("action_draw_ellipse_gradient", F_ActionDrawEllipseGradient, 6, true);
    Function_Add("action_draw_line", F_ActionDrawLine, 4, false);
    Function_Add("action_draw_arrow", F_ActionDrawArrow, 5, false);
    Function_Add("action_color", F_ActionColor, 1, false);
    Function_Add("action_colour", F_ActionColor, 1, false);
    Function_Add("action_font", F_ActionFont, 2, false);
    Function_Add("action_fullscreen", F_ActionFullScreen, 1, false);
    Function_Add("action_snapshot", F_ActionSnapshot, 1, true);
    Function_Add("action_effect", F_ActionEffect, 6, true);
}
