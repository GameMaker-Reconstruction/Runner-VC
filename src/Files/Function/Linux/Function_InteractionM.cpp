// ============================================================================
// Files/Function/Linux/Function_InteractionM.cpp
// Linux platform implementations of keyboard, mouse button, legacy joystick,
// virtual keyboard, and file-dialog GML functions.
// ============================================================================

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/IO/IO_Main.h"

// ----------------------------------------------------------------------------
// F_KeyboardGetNumlock (0x0073a380)
// ----------------------------------------------------------------------------
void F_KeyboardGetNumlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

// ----------------------------------------------------------------------------
// F_KeyboardSetNumlock (0x0073a390)
// ----------------------------------------------------------------------------
void F_KeyboardSetNumlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

// ----------------------------------------------------------------------------
// F_KeyboardKeyPress (0x0073a3a0)
// ----------------------------------------------------------------------------
void F_KeyboardKeyPress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    int32 cKey = YYGetInt32(arg, 0);
    FormKeyDown((uint32)cKey);
    FormKeyPress((uint32)cKey, (char)cKey);
}

// ----------------------------------------------------------------------------
// F_KeyboardKeyRelease (0x0073a3e0)
// ----------------------------------------------------------------------------
void F_KeyboardKeyRelease(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    uint32 key = (uint32)YYGetInt32(arg, 0);
    FormKeyUp(key);
}

// ----------------------------------------------------------------------------
// F_CheckKeyDirect (0x0073a410)
// ----------------------------------------------------------------------------
void F_CheckKeyDirect(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind = VALUE_REAL;
    int key     = YYGetInt32(arg, 0);
    Result.val  = YYGML_keyboard_check(key) ? 1.0 : 0.0;
}

// ----------------------------------------------------------------------------
// F_KeyboardVirtualShow (0x0073a450)
// ----------------------------------------------------------------------------
void F_KeyboardVirtualShow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

// ----------------------------------------------------------------------------
// F_KeyboardVirtualHide (0x0073a460)
// ----------------------------------------------------------------------------
void F_KeyboardVirtualHide(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

// ----------------------------------------------------------------------------
// F_KeyboardVirtualGetStatus (0x0073a470)
// ----------------------------------------------------------------------------
void F_KeyboardVirtualGetStatus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

// ----------------------------------------------------------------------------
// F_KeyboardVirtualGetHeight (0x0073a480)
// ----------------------------------------------------------------------------
void F_KeyboardVirtualGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

// ----------------------------------------------------------------------------
// F_CheckMouseButton_Common (0x0073a490)
// ----------------------------------------------------------------------------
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

// ----------------------------------------------------------------------------
// F_CheckMouseButtonPressed_Common (0x0073a5f0)
// ----------------------------------------------------------------------------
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

// ----------------------------------------------------------------------------
// F_CheckMouseButtonReleased_Common (0x0073a750)
// ----------------------------------------------------------------------------
void F_CheckMouseButtonReleased_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device)
{
    (void)selfinst; (void)otherinst; (void)device;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    switch (button)
    {
        case -1:
            Result.val = 0.0;
            if (IO_Button_Released(1, 0)) Result.val = 1.0;
            if (IO_Button_Released(2, 0)) Result.val = 1.0;
            if (IO_Button_Released(3, 0)) Result.val = 1.0;
            break;

        case 0:
            Result.val = 1.0;
            if (IO_Button_Released(1, 0)) Result.val = 0.0;
            if (IO_Button_Released(2, 0)) Result.val = 0.0;
            if (IO_Button_Released(3, 0)) Result.val = 0.0;
            break;

        case 1:
            Result.val = IO_Button_Released(1, 0) ? 1.0 : 0.0;
            break;

        case 2:
            Result.val = IO_Button_Released(2, 0) ? 1.0 : 0.0;
            break;

        case 3:
            Result.val = IO_Button_Released(3, 0) ? 1.0 : 0.0;
            break;

        default:
            break;
    }
}

// ----------------------------------------------------------------------------
// F_CheckMouseButton (0x0073a8d0)
// ----------------------------------------------------------------------------
void F_CheckMouseButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 0);
    F_CheckMouseButton_Common(Result, selfinst, otherinst, button, 0);
}

// ----------------------------------------------------------------------------
// F_CheckMouseButtonPressed (0x0073a910)
// ----------------------------------------------------------------------------
void F_CheckMouseButtonPressed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 0);
    F_CheckMouseButtonPressed_Common(Result, selfinst, otherinst, button, 0);
}

// ----------------------------------------------------------------------------
// F_CheckMouseButtonReleased (0x0073a950)
// ----------------------------------------------------------------------------
void F_CheckMouseButtonReleased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 0);
    F_CheckMouseButtonReleased_Common(Result, selfinst, otherinst, button, 0);
}

// ----------------------------------------------------------------------------
// Legacy joystick stubs (0x0073a980 .. 0x0073aa50)
// ----------------------------------------------------------------------------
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

// ----------------------------------------------------------------------------
// Wait and native file dialog stubs (0x0073aa60 .. 0x0073aa90)
// ----------------------------------------------------------------------------
void F_KeyboardWait(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_MouseWait(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

char* YYGetOpenFileName(char* _filter, char* _filename, char* _directory, char* _title)
{
    (void)_filter; (void)_filename; (void)_directory; (void)_title;
    return NULL;
}

char* YYGetSaveFileName(char* _filter, char* _filename, char* _directory, char* _title)
{
    (void)_filter; (void)_filename; (void)_directory; (void)_title;
    return NULL;
}
