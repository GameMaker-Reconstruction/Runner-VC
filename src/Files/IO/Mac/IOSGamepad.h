#ifndef __MAC_IOSGAMEPAD_H__
#define __MAC_IOSGAMEPAD_H__

// ============================================================================
// Files/IO/Mac/IOSGamepad.h
// MFi GameController.framework gamepad definitions and bridge API.
// ============================================================================

enum eIOS_GamepadType
{
    eIOS_Pad_Unknown  = 0,
    eIOS_Pad_Standard = 1,
    eIOS_Pad_Extended = 2,
};

enum eIOS_GamepadButton
{
    eButton_face1             = 0,
    eButton_face2             = 1,
    eButton_face3             = 2,
    eButton_face4             = 3,
    eButton_shoulderL         = 4,
    eButton_shoulderR         = 5,
    eButton_pause             = 6,
    eButton_dpadUp            = 7,
    eButton_dpadDown          = 8,
    eButton_dpadLeft          = 9,
    eButton_dpadRight         = 10,
    eButton_digital_face1     = 11,
    eButton_digital_face2     = 12,
    eButton_digital_face3     = 13,
    eButton_digital_face4     = 14,
    eButton_digital_shoulderL = 15,
    eButton_digital_shoulderR = 16,
    eButton_digital_dpadUp    = 17,
    eButton_digital_dpadDown  = 18,
    eButton_digital_dpadLeft  = 19,
    eButton_digital_dpadRight = 20,
    eButton_Standard_Max      = 21,
    eButton_triggerL          = 21,
    eButton_triggerR          = 22,
    eButton_Max               = 23,
};

enum eIOS_GamepadAxis
{
    eAxis_LeftH  = 0,
    eAxis_LeftV  = 1,
    eAxis_RightH = 2,
    eAxis_RightV = 3,
    eAxis_Max    = 4,
};

void UpdateIOSControllers();
int  TranslateIOSGamepadButton(int _deviceIndex, int _buttonIndex);
int  TranslateIOSGamepadAxis(int _deviceIndex, int _axisIndex);

#endif // __MAC_IOSGAMEPAD_H__
