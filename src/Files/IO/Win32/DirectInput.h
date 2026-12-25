#ifndef __WIN32_DIRECTINPUT_H__
#define __WIN32_DIRECTINPUT_H__

// ============================================================================
// Files/IO/Win32/DirectInput.h
// Win32 DirectInput 8 gamepad enumeration, polling, and button/axis mapping
// interface shared with GamepadM.cpp and TFormM.cpp.
// ============================================================================

class GMGamePad;
struct DIDevice;

void SetupGamepadStructures();
int  SetupDirectInput();
void InitDirectInputDevices(GMGamePad** _ppDevices, int _numDIDevices);
void PollDirectInputConnections();
void UpdateDirectInput();
void QuitDirectInput();

int  TranslateDirectInputGamepadButtonM(int _deviceIndex, int _buttonIndex);
int  TranslateDirectInputGamepadAxisM(int _deviceIndex, int _axisIndex);

// Implemented in Files/IO/Win32/GamepadM.cpp
void GamepadInit_Finalize(int _numDIGamepads);
void PollGamepadConnections();

#endif // __WIN32_DIRECTINPUT_H__
