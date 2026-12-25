// ============================================================================
// Files/IO/Win32/GamepadM.cpp
// Win32 XInput dynamic loader, controller polling, rumble feedback, and
// DirectInput gamepad integration for slots 4..11.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <xinput.h>
#include <string.h>

// DirectX SDK (June 2010) xinput.h misspells this constant as XINPUT_DEVSUBTYPE_FLIGHT_SICK
#ifndef XINPUT_DEVSUBTYPE_FLIGHT_STICK
#define XINPUT_DEVSUBTYPE_FLIGHT_STICK 0x04
#endif

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/Gamepad_Class.h"
#include "Files/IO/Win32/DirectInput.h"

// External globals owned by Runner / GameMaker
extern uint64 g_FunctionClassifications;
extern bool   g_NoDirectInput;
extern void*  g_pMainWindow;

// Function classification bit for Gamepad API usage
static const uint64 eFunctionClassification_Gamepad = 4ULL;

// ============================================================================
// Dynamic XInput DLL function pointers
// ============================================================================

typedef DWORD (WINAPI *PFN_XInputGetCapabilities)(DWORD dwUserIndex, DWORD dwFlags, XINPUT_CAPABILITIES* pCapabilities);
typedef DWORD (WINAPI *PFN_XInputGetState)(DWORD dwUserIndex, XINPUT_STATE* pState);
typedef DWORD (WINAPI *PFN_XInputSetState)(DWORD dwUserIndex, XINPUT_VIBRATION* pVibration);
typedef void  (WINAPI *PFN_XInputEnable)(BOOL enable);

static HMODULE                   s_hXInput                 = NULL;
static PFN_XInputGetCapabilities s_FnXInputGetCapabilities = NULL;
static PFN_XInputGetState        s_FnXInputGetState        = NULL;
static PFN_XInputSetState        s_FnXInputSetState        = NULL;
static PFN_XInputEnable          s_FnXInputEnable          = NULL;

// ============================================================================
// XInput initialization & device helpers
// ============================================================================

static void SetupXInput()
{
    s_hXInput = LoadLibraryW(L"xinput1_3.dll");
    if (s_hXInput == NULL)
    {
        s_hXInput = LoadLibraryW(L"xinput1_4.dll");
    }

    if (s_hXInput != NULL)
    {
        s_FnXInputGetCapabilities = (PFN_XInputGetCapabilities)GetProcAddress(s_hXInput, "XInputGetCapabilities");
        s_FnXInputGetState        = (PFN_XInputGetState)GetProcAddress(s_hXInput, "XInputGetState");
        s_FnXInputSetState        = (PFN_XInputSetState)GetProcAddress(s_hXInput, "XInputSetState");
        s_FnXInputEnable          = (PFN_XInputEnable)GetProcAddress(s_hXInput, "XInputEnable");
    }
}

void GamepadInitM()
{
    SetupXInput();
}

void UpdateGamePad(int _gamepadIndex, XINPUT_STATE& _state)
{
    float buttonValues[16];
    float axisValues[4];

    WORD wButtons = _state.Gamepad.wButtons;
    for (int i = 0; i < 16; ++i)
    {
        buttonValues[i] = ((wButtons & (1 << i)) != 0) ? 1.0f : 0.0f;
    }

    // Store analog triggers in unused button bits 10 and 11
    buttonValues[10] = (float)((double)_state.Gamepad.bLeftTrigger * (1.0 / 256.0));
    buttonValues[11] = (float)((double)_state.Gamepad.bRightTrigger * (1.0 / 256.0));

    axisValues[0] = (float)((double)_state.Gamepad.sThumbLX * (1.0 / 32768.0));
    axisValues[1] = (float)((double)_state.Gamepad.sThumbLY * (1.0 / 32768.0));
    axisValues[2] = (float)((double)_state.Gamepad.sThumbRX * (1.0 / 32768.0));
    axisValues[3] = (float)((double)_state.Gamepad.sThumbRY * (1.0 / 32768.0));

    GMGamePad* pGamepad = GMGamePad::GamePads()[_gamepadIndex];
    pGamepad->Update(buttonValues, axisValues);

    XINPUT_VIBRATION vibrationState;
    vibrationState.wLeftMotorSpeed  = (WORD)(int)(pGamepad->GetLeftMotorSpeed() * 65535.0f);
    vibrationState.wRightMotorSpeed = (WORD)(int)(pGamepad->GetRightMotorSpeed() * 65535.0f);
    s_FnXInputSetState((DWORD)_gamepadIndex, &vibrationState);
}

static void EnumerateDeviceDescription(int _gamepadIndex)
{
    XINPUT_CAPABILITIES caps;
    memset(&caps, 0, sizeof(caps));

    if (s_FnXInputGetCapabilities((DWORD)_gamepadIndex, 0, &caps) == ERROR_SUCCESS)
    {
        GMGamePad* pGamepad = GMGamePad::GamePads()[_gamepadIndex];
        switch (caps.SubType)
        {
            case XINPUT_DEVSUBTYPE_GAMEPAD:
                pGamepad->SetDeviceId("Xbox 360 Controller (XInput STANDARD GAMEPAD)");
                break;
            case XINPUT_DEVSUBTYPE_WHEEL:
                pGamepad->SetDeviceId("Xbox 360 Controller (XInput WHEEL)");
                break;
            case XINPUT_DEVSUBTYPE_ARCADE_STICK:
                pGamepad->SetDeviceId("Xbox 360 Controller (XInput ARCADE STICK)");
                break;
            case XINPUT_DEVSUBTYPE_FLIGHT_STICK:
                pGamepad->SetDeviceId("Xbox 360 Controller (XInput FLIGHT STICK)");
                break;
            case XINPUT_DEVSUBTYPE_DANCE_PAD:
                pGamepad->SetDeviceId("Xbox 360 Controller (XInput DANCE PAD)");
                break;
            case XINPUT_DEVSUBTYPE_GUITAR:
                pGamepad->SetDeviceId("Xbox 360 Controller (XInput GUITAR)");
                break;
            case XINPUT_DEVSUBTYPE_DRUM_KIT:
                pGamepad->SetDeviceId("Xbox 360 Controller (XInput DRUM KIT)");
                break;
            default:
                break;
        }
    }
}

static void InvalidateGamepad(GMGamePad* _pGamepad)
{
    if (_pGamepad->Connected())
    {
        _pGamepad->SetDeviceId("");
    }
    _pGamepad->SetConnected(false);
}

void PollGamepadConnections()
{
    if (s_hXInput != NULL && (g_FunctionClassifications & eFunctionClassification_Gamepad) != 0)
    {
        GMGamePad** ppPads = GMGamePad::GamePads();
        for (DWORD i = 0; i < 4; ++i)
        {
            XINPUT_STATE state;
            memset(&state, 0, sizeof(state));

            if (s_FnXInputGetState(i, &state) == ERROR_SUCCESS)
            {
                if (!ppPads[i]->Connected())
                {
                    ppPads[i]->SetConnected(true);
                    EnumerateDeviceDescription((int)i);
                }
            }
            else
            {
                InvalidateGamepad(ppPads[i]);
            }
        }
    }
}

void GamepadUpdateM()
{
    if (!g_NoDirectInput)
    {
        UpdateDirectInput();
    }

    if (s_hXInput != NULL &&
        (g_FunctionClassifications & eFunctionClassification_Gamepad) != 0 &&
        GetActiveWindow() == (HWND)g_pMainWindow)
    {
        GMGamePad** ppPads = GMGamePad::GamePads();
        for (DWORD i = 0; i < 4; ++i)
        {
            if (ppPads[i]->Connected())
            {
                XINPUT_STATE state;
                memset(&state, 0, sizeof(state));

                if (s_FnXInputGetState(i, &state) == ERROR_SUCCESS)
                {
                    UpdateGamePad((int)i, state);
                }
                else
                {
                    InvalidateGamepad(ppPads[i]);
                }
            }
        }
    }
}

bool GamepadSupportedM()
{
    return s_hXInput != NULL;
}

void GamepadReportFailureM()
{
    static bool sFailureReported = false;
    if (!sFailureReported && s_hXInput == NULL)
    {
        dbg_csol.Output("!!!!! %s not found. Gamepad support disabled", "xinput1_3.dll");
        sFailureReported = true;
    }
}

// ============================================================================
// GML button / axis constant translation (XInput slots 0..3, DirectInput 4+)
// ============================================================================

static int GetButtonIndexFromBitShift(int _bitMask)
{
    for (int i = 0; i < 16; ++i)
    {
        if ((_bitMask & (1 << i)) != 0)
        {
            return i;
        }
    }
    return 0;
}

int TranslateGamepadButtonM(int _deviceIndex, int _buttonIndex)
{
    if (_buttonIndex < 0x8000)
    {
        return _buttonIndex;
    }

    if (_deviceIndex >= 4)
    {
        return TranslateDirectInputGamepadButtonM(_deviceIndex, _buttonIndex);
    }

    switch (_buttonIndex)
    {
        case gp_face1:      return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_A);
        case gp_face2:      return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_B);
        case gp_face3:      return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_X);
        case gp_face4:      return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_Y);
        case gp_shoulderl:  return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_LEFT_SHOULDER);
        case gp_shoulderr:  return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_RIGHT_SHOULDER);
        case gp_shoulderlb: return 10;
        case gp_shoulderrb: return 11;
        case gp_select:     return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_BACK);
        case gp_start:      return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_START);
        case gp_stickl:     return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_LEFT_THUMB);
        case gp_stickr:     return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_RIGHT_THUMB);
        case gp_padu:       return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_DPAD_UP);
        case gp_padd:       return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_DPAD_DOWN);
        case gp_padl:       return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_DPAD_LEFT);
        case gp_padr:       return GetButtonIndexFromBitShift(XINPUT_GAMEPAD_DPAD_RIGHT);
        default:            return 0;
    }
}

int TranslateGamepadAxisM(int _deviceIndex, int _axisIndex)
{
    if (_axisIndex < 0x8000)
    {
        return _axisIndex;
    }

    if (_deviceIndex >= 4)
    {
        return TranslateDirectInputGamepadAxisM(_deviceIndex, _axisIndex);
    }

    switch (_axisIndex)
    {
        case gp_axislh: return 0;
        case gp_axislv: return 1 | GP_AXIS_INVERT_BIT;
        case gp_axisrh: return 2;
        case gp_axisrv: return 3 | GP_AXIS_INVERT_BIT;
        default:        return 0;
    }
}

// ============================================================================
// Lifecycle finalization & shutdown
// ============================================================================

void GamepadInit_Finalize(int _numDIGamepads)
{
    GMGamePad::SetGamePadCount(_numDIGamepads + 4);
    GMGamePad** ppPads = GMGamePad::GamePads();

    for (int i = 0; i < 4; ++i)
    {
        ppPads[i] = new GMGamePad(16, 4);
    }

    if (!g_NoDirectInput)
    {
        InitDirectInputDevices(&ppPads[4], _numDIGamepads);
    }

    PollGamepadConnections();
}

void GamepadQuitM()
{
    GMGamePad** ppPads = GMGamePad::GamePads();
    int         count  = GMGamePad::GamePadCount();

    for (int i = 0; i < count; ++i)
    {
        if (ppPads[i] != NULL)
        {
            delete ppPads[i];
        }
    }

    GMGamePad::SetGamePadCount(0);

    if (!g_NoDirectInput)
    {
        QuitDirectInput();
    }
}
