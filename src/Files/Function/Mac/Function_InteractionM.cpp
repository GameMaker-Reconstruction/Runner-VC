// ============================================================================
// Files/Function/Mac/Function_InteractionM.cpp
// macOS platform implementations of keyboard, mouse button, legacy joystick,
// and virtual keyboard GML functions.
// ============================================================================

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/IO/IO_Main.h"

extern "C" {
void FakeKeyDown(int val);
void FakeKeyUp(int val);
}

void F_KeyboardGetNumlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_KeyboardSetNumlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_KeyboardKeyPress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int key = YYGetInt32(arg, 0);
    FakeKeyDown(key);
}

void F_KeyboardKeyRelease(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int key = YYGetInt32(arg, 0);
    FakeKeyUp(key);
}

void F_CheckKeyDirect(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_KeyboardVirtualShow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_KeyboardVirtualHide(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_KeyboardVirtualGetStatus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_KeyboardVirtualGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_CheckMouseButton_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device)
{
    (void)selfinst; (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    switch (button)
    {
        case -1:
            Result.val = 0.0;
            if (IO_Button_Down(1, device)) Result.val = 1.0;
            if (IO_Button_Down(2, device)) Result.val = 1.0;
            if (IO_Button_Down(3, device)) Result.val = 1.0;
            break;

        case 0:
            Result.val = 1.0;
            if (IO_Button_Down(1, device)) Result.val = 0.0;
            if (IO_Button_Down(2, device)) Result.val = 0.0;
            if (IO_Button_Down(3, device)) Result.val = 0.0;
            break;

        case 1:
            Result.val = IO_Button_Down(1, device) ? 1.0 : 0.0;
            break;

        case 2:
            Result.val = IO_Button_Down(2, device) ? 1.0 : 0.0;
            break;

        case 3:
            Result.val = IO_Button_Down(3, device) ? 1.0 : 0.0;
            break;

        default:
            break;
    }
}

void F_CheckMouseButtonPressed_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device)
{
    (void)selfinst; (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    switch (button)
    {
        case -1:
            Result.val = 0.0;
            if (IO_Button_Pressed(1, device)) Result.val = 1.0;
            if (IO_Button_Pressed(2, device)) Result.val = 1.0;
            if (IO_Button_Pressed(3, device)) Result.val = 1.0;
            break;

        case 0:
            Result.val = 1.0;
            if (IO_Button_Pressed(1, device)) Result.val = 0.0;
            if (IO_Button_Pressed(2, device)) Result.val = 0.0;
            if (IO_Button_Pressed(3, device)) Result.val = 0.0;
            break;

        case 1:
            Result.val = IO_Button_Pressed(1, device) ? 1.0 : 0.0;
            break;

        case 2:
            Result.val = IO_Button_Pressed(2, device) ? 1.0 : 0.0;
            break;

        case 3:
            Result.val = IO_Button_Pressed(3, device) ? 1.0 : 0.0;
            break;

        default:
            break;
    }
}

void F_CheckMouseButtonReleased_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device)
{
    (void)selfinst; (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    switch (button)
    {
        case -1:
            Result.val = 0.0;
            if (IO_Button_Released(1, device)) Result.val = 1.0;
            if (IO_Button_Released(2, device)) Result.val = 1.0;
            if (IO_Button_Released(3, device)) Result.val = 1.0;
            break;

        case 0:
            Result.val = 1.0;
            if (IO_Button_Released(1, device)) Result.val = 0.0;
            if (IO_Button_Released(2, device)) Result.val = 0.0;
            if (IO_Button_Released(3, device)) Result.val = 0.0;
            break;

        case 1:
            Result.val = IO_Button_Released(1, device) ? 1.0 : 0.0;
            break;

        case 2:
            Result.val = IO_Button_Released(2, device) ? 1.0 : 0.0;
            break;

        case 3:
            Result.val = IO_Button_Released(3, device) ? 1.0 : 0.0;
            break;

        default:
            break;
    }
}

void F_CheckMouseButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 0);
    F_CheckMouseButton_Common(Result, selfinst, otherinst, button, 0);
}

void F_CheckMouseButtonPressed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 0);
    F_CheckMouseButtonPressed_Common(Result, selfinst, otherinst, button, 0);
}

void F_CheckMouseButtonReleased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 0);
    F_CheckMouseButtonReleased_Common(Result, selfinst, otherinst, button, 0);
}

void F_JoystickExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickDirection(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickAxes(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickButtons(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickHasPov(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickCheckButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickXpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickYpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickZpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickRpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickUpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickVpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_JoystickPov(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_KeyboardWait(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_MouseWait(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}
