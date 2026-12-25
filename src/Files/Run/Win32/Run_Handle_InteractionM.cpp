// ============================================================================
// Files/Run/Win32/Run_Handle_InteractionM.cpp
// Win32 multimedia joystick event polling and legacy joystick event dispatch.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

#include "GameMaker.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Run/Run_Handle_Interaction.h"

// ============================================================================
// Joystick connection & event detection state
// ============================================================================

static DWORD sJoystickFlags           = 0x10000u;
bool         g_anyJoyEvents           = false;
bool         g_checkedForAnyJoyEvents = false;

// ============================================================================
// PollJoystickConnections
// ============================================================================

void PollJoystickConnections()
{
    JOYINFO ji;
    if (g_anyJoyEvents)
    {
        if (joyGetPos(JOYSTICKID1, &ji) != JOYERR_NOERROR)
        {
            sJoystickFlags &= ~1u;
        }
        else
        {
            sJoystickFlags |= 1u;
        }

        if (joyGetPos(JOYSTICKID2, &ji) != JOYERR_NOERROR)
        {
            sJoystickFlags &= ~2u;
        }
        else
        {
            sJoystickFlags |= 2u;
        }
    }
}

// ============================================================================
// HandleJoystick
// ============================================================================

void HandleJoystick()
{
    JOYINFOEX joyinfo;

    if (g_NoDirectInput)
    {
        return;
    }

    if (!g_checkedForAnyJoyEvents)
    {
        g_checkedForAnyJoyEvents = true;
        int totalJoyEvents =
            obj_numb_event[EVENT_MOUSE][16] +
            obj_numb_event[EVENT_MOUSE][17] +
            obj_numb_event[EVENT_MOUSE][18] +
            obj_numb_event[EVENT_MOUSE][19] +
            obj_numb_event[EVENT_MOUSE][21] +
            obj_numb_event[EVENT_MOUSE][22] +
            obj_numb_event[EVENT_MOUSE][23] +
            obj_numb_event[EVENT_MOUSE][24] +
            obj_numb_event[EVENT_MOUSE][25] +
            obj_numb_event[EVENT_MOUSE][26] +
            obj_numb_event[EVENT_MOUSE][27] +
            obj_numb_event[EVENT_MOUSE][28] +
            obj_numb_event[EVENT_MOUSE][31] +
            obj_numb_event[EVENT_MOUSE][32] +
            obj_numb_event[EVENT_MOUSE][33] +
            obj_numb_event[EVENT_MOUSE][34] +
            obj_numb_event[EVENT_MOUSE][36] +
            obj_numb_event[EVENT_MOUSE][37] +
            obj_numb_event[EVENT_MOUSE][38] +
            obj_numb_event[EVENT_MOUSE][39] +
            obj_numb_event[EVENT_MOUSE][40] +
            obj_numb_event[EVENT_MOUSE][41] +
            obj_numb_event[EVENT_MOUSE][42] +
            obj_numb_event[EVENT_MOUSE][43];
        g_anyJoyEvents = (totalJoyEvents > 0);
    }

    if (!g_anyJoyEvents)
    {
        return;
    }

    if ((sJoystickFlags & 0x10000u) != 0)
    {
        sJoystickFlags &= ~0x10000u;
        PollJoystickConnections();
    }

    if (sJoystickFlags == 0)
    {
        return;
    }

    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNALL;
    if ((sJoystickFlags & 1u) != 0 && joyGetPosEx(JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
    {
        if (joyinfo.dwXpos < 20000) HandleJoy(16);
        if (joyinfo.dwXpos > 44000) HandleJoy(17);
        if (joyinfo.dwYpos < 20000) HandleJoy(18);
        if (joyinfo.dwYpos > 44000) HandleJoy(19);
        if (joyinfo.dwButtons != 0)
        {
            HandleJoy(21);
            HandleJoy(22);
            HandleJoy(23);
            HandleJoy(24);
            HandleJoy(25);
            HandleJoy(26);
            HandleJoy(27);
            HandleJoy(28);
        }
    }

    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNALL;
    if ((sJoystickFlags & 2u) != 0 && joyGetPosEx(JOYSTICKID2, &joyinfo) == JOYERR_NOERROR)
    {
        if (joyinfo.dwXpos < 20000) HandleJoy(31);
        if (joyinfo.dwXpos > 44000) HandleJoy(32);
        if (joyinfo.dwYpos < 20000) HandleJoy(33);
        if (joyinfo.dwYpos > 44000) HandleJoy(34);
        if (joyinfo.dwButtons != 0)
        {
            HandleJoy(36);
            HandleJoy(37);
            HandleJoy(38);
            HandleJoy(39);
            HandleJoy(40);
            HandleJoy(41);
            HandleJoy(42);
            HandleJoy(43);
        }
    }
}
