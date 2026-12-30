// ============================================================================
// Files/IO/Mac/IOSGamepad.mm
// Apple GameController.framework MFi gamepad polling and button/axis mapping.
// Weak-link safe via NSClassFromString(@"GCController").
// Compiled with Manual Retain-Release (-fno-objc-arc).
// ============================================================================

#import <Foundation/Foundation.h>
#import <GameController/GameController.h>

#include "Files/IO/Gamepad_Class.h"
#include "Files/IO/Mac/IOSGamepad.h"

// ============================================================================
// Module globals
// ============================================================================

float            g_ButtonStates[eButton_Max];
float            g_AxisStates[eAxis_Max];
eIOS_GamepadType g_PadType[4];
bool             g_PausePressed[4];

// ============================================================================
// Controller polling
// ============================================================================

void UpdateIOSControllers()
{
    Class gcControllerClass = NSClassFromString(@"GCController");
    if (gcControllerClass == nil)
    {
        return;
    }

    NSArray* aControllers = [gcControllerClass controllers];
    int      controllerCount = (int)[aControllers count];

    GMGamePad** ppGamePads = GMGamePad::GamePads();
    if (ppGamePads == NULL)
    {
        return;
    }

    for (int iPadIndex = 0; iPadIndex < 4; ++iPadIndex)
    {
        GMGamePad* pPad = ppGamePads[iPadIndex];
        if (pPad == NULL)
        {
            continue;
        }

        if (iPadIndex >= controllerCount)
        {
            g_PadType[iPadIndex] = eIOS_Pad_Unknown;
            if (pPad->Connected())
            {
                pPad->SetDeviceId("");
                pPad->SetConnected(false);
            }
            continue;
        }

        GCController* pController = (GCController*)[aControllers objectAtIndex:(NSUInteger)iPadIndex];
        if ([pController controllerPausedHandler] == nil)
        {
            [pController setPlayerIndex:(GCControllerPlayerIndex)iPadIndex];
            [pController setControllerPausedHandler:^(GCController* controller) {
                NSInteger idx = [controller playerIndex];
                if (idx >= 0 && idx < 4)
                {
                    g_PausePressed[idx] = true;
                }
            }];
        }

        float pauseValue = 0.0f;
        if (g_PausePressed[iPadIndex])
        {
            g_PausePressed[iPadIndex] = false;
            pauseValue                = 1.0f;
        }

        GCExtendedGamepad* extended = [pController extendedGamepad];
        GCGamepad*         standard = [pController gamepad];

        if (extended != nil)
        {
            g_PadType[iPadIndex] = eIOS_Pad_Extended;
            pPad->UpdateCounts(eButton_Max, eAxis_Max);
            if (!pPad->Connected())
            {
                pPad->SetDeviceId("iOS Extended Controller");
                pPad->SetConnected(true);
            }

            g_ButtonStates[eButton_face1]             = [[extended buttonA] value];
            g_ButtonStates[eButton_face2]             = [[extended buttonB] value];
            g_ButtonStates[eButton_face3]             = [[extended buttonX] value];
            g_ButtonStates[eButton_face4]             = [[extended buttonY] value];
            g_ButtonStates[eButton_shoulderL]         = [[extended leftShoulder] value];
            g_ButtonStates[eButton_shoulderR]         = [[extended rightShoulder] value];
            g_ButtonStates[eButton_triggerL]          = [[extended leftTrigger] value];
            g_ButtonStates[eButton_triggerR]          = [[extended rightTrigger] value];
            g_ButtonStates[eButton_pause]             = pauseValue;
            g_ButtonStates[eButton_dpadUp]            = [[[extended dpad] up] value];
            g_ButtonStates[eButton_dpadDown]          = [[[extended dpad] down] value];
            g_ButtonStates[eButton_dpadLeft]          = [[[extended dpad] left] value];
            g_ButtonStates[eButton_dpadRight]         = [[[extended dpad] right] value];

            g_ButtonStates[eButton_digital_face1]     = [[extended buttonA] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_face2]     = [[extended buttonB] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_face3]     = [[extended buttonX] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_face4]     = [[extended buttonY] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_shoulderL] = [[extended leftShoulder] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_shoulderR] = [[extended rightShoulder] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_dpadUp]    = [[[extended dpad] up] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_dpadDown]  = [[[extended dpad] down] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_dpadLeft]  = [[[extended dpad] left] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_dpadRight] = [[[extended dpad] right] isPressed] ? 1.0f : 0.0f;

            g_AxisStates[eAxis_LeftH]  = [[[extended leftThumbstick] xAxis] value];
            g_AxisStates[eAxis_LeftV]  = -[[[extended leftThumbstick] yAxis] value];
            g_AxisStates[eAxis_RightH] = [[[extended rightThumbstick] xAxis] value];
            g_AxisStates[eAxis_RightV] = -[[[extended rightThumbstick] yAxis] value];

            pPad->Update(g_ButtonStates, g_AxisStates);
        }
        else if (standard != nil)
        {
            g_PadType[iPadIndex] = eIOS_Pad_Standard;
            pPad->UpdateCounts(eButton_Standard_Max, 0);
            if (!pPad->Connected())
            {
                pPad->SetDeviceId("iOS Standard Controller");
                pPad->SetConnected(true);
            }

            g_ButtonStates[eButton_face1]             = [[standard buttonA] value];
            g_ButtonStates[eButton_face2]             = [[standard buttonB] value];
            g_ButtonStates[eButton_face3]             = [[standard buttonX] value];
            g_ButtonStates[eButton_face4]             = [[standard buttonY] value];
            g_ButtonStates[eButton_shoulderL]         = [[standard leftShoulder] value];
            g_ButtonStates[eButton_shoulderR]         = [[standard rightShoulder] value];
            g_ButtonStates[eButton_pause]             = pauseValue;
            g_ButtonStates[eButton_dpadUp]            = [[[standard dpad] up] value];
            g_ButtonStates[eButton_dpadDown]          = [[[standard dpad] down] value];
            g_ButtonStates[eButton_dpadLeft]          = [[[standard dpad] left] value];
            g_ButtonStates[eButton_dpadRight]         = [[[standard dpad] right] value];

            g_ButtonStates[eButton_digital_face1]     = [[standard buttonA] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_face2]     = [[standard buttonB] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_face3]     = [[standard buttonX] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_face4]     = [[standard buttonY] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_shoulderL] = [[standard leftShoulder] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_shoulderR] = [[standard rightShoulder] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_dpadUp]    = [[[standard dpad] up] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_dpadDown]  = [[[standard dpad] down] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_dpadLeft]  = [[[standard dpad] left] isPressed] ? 1.0f : 0.0f;
            g_ButtonStates[eButton_digital_dpadRight] = [[[standard dpad] right] isPressed] ? 1.0f : 0.0f;

            pPad->Update(g_ButtonStates, NULL);
        }
        else
        {
            g_PadType[iPadIndex] = eIOS_Pad_Unknown;
            if (!pPad->Connected())
            {
                pPad->SetDeviceId("Unrecognised Controller");
                pPad->SetConnected(true);
            }
        }
    }
}

// ============================================================================
// Button & axis constant translation
// ============================================================================

int TranslateIOSGamepadButton(int _deviceIndex, int _buttonIndex)
{
    if (_buttonIndex < 0x8000)
    {
        return _buttonIndex;
    }

    if (_deviceIndex > 0)
    {
        int idx = _deviceIndex - 1;
        if (idx <= 3)
        {
            eIOS_GamepadType padType = g_PadType[idx];
            if (padType != eIOS_Pad_Unknown)
            {
                switch (_buttonIndex)
                {
                    case gp_face1:      return eButton_digital_face1;
                    case gp_face2:      return eButton_digital_face2;
                    case gp_face3:      return eButton_digital_face3;
                    case gp_face4:      return eButton_digital_face4;
                    case gp_shoulderl:  return eButton_digital_shoulderL;
                    case gp_shoulderr:  return eButton_digital_shoulderR;
                    case gp_shoulderlb: return (padType == eIOS_Pad_Extended) ? eButton_triggerL : -1;
                    case gp_shoulderrb: return (padType == eIOS_Pad_Extended) ? eButton_triggerR : -1;
                    case gp_start:      return eButton_pause;
                    case gp_padu:       return eButton_digital_dpadUp;
                    case gp_padd:       return eButton_digital_dpadDown;
                    case gp_padl:       return eButton_digital_dpadLeft;
                    case gp_padr:       return eButton_digital_dpadRight;
                    default:            return -1;
                }
            }
        }
    }

    return -1;
}

int TranslateIOSGamepadAxis(int _deviceIndex, int _axisIndex)
{
    if (_axisIndex < 0x8000)
    {
        return _axisIndex;
    }

    if (_deviceIndex > 0)
    {
        int idx = _deviceIndex - 1;
        if (idx <= 3 && g_PadType[idx] == eIOS_Pad_Extended)
        {
            int axis = _axisIndex - gp_axislh;
            if (axis >= 0 && axis < eAxis_Max)
            {
                return axis;
            }
        }
    }

    return -1;
}
