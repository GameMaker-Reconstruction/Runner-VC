// ============================================================================
// Files/IO/Win32/IO_MainM.cpp
// Win32 keyboard, mouse, wheel, and shift-key state polling with double-
// buffered event latching into cross-platform IO_Main arrays.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/IO/IO_InputEvents.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/Win32/DirectInput.h"

// External dependencies owned by Font_Class and Win32/GameMakerM
extern size_t          yywcslen(const yywchar* _pStr);
extern SInputEventList g_localInputEvents[MAX_INPUT_EVENTS];

// ============================================================================
// Globals
// ============================================================================

yywchar l_IO_LastChar = 0;
yywchar l_IO_InputString[1025];

int     l_IO_LastUniqueKey = 0;
int     l_IO_LastKey       = 0;
int     l_IO_CurrentKey    = 0;
bool    l_IO_KeyDown[256];
bool    l_IO_KeyReleased[256];
bool    l_IO_KeyPressed[256];

int     l_IO_LastButton    = 0;
int     l_IO_CurrentButton = 0;
bool    l_IO_ButtonDown[3];
bool    l_IO_ButtonReleased[3];
bool    l_IO_ButtonPressed[3];
bool    l_IO_WheelUp       = false;
bool    l_IO_WheelDown     = false;

int     g_IO_MouseX = 0;
int     g_IO_MouseY = 0;

bool    g_ProfileFrameRequested = false;

static bool l_init = true;

// ============================================================================
// Per-step Win32 input state synchronization
// ============================================================================

void IO_UpdateM()
{
    if (l_init)
    {
        memcpy(l_IO_InputString, _IO_InputString, sizeof(l_IO_InputString));
        l_IO_LastKey    = _IO_LastKey;
        l_IO_LastChar   = _IO_LastChar;
        memcpy(l_IO_KeyDown, _IO_KeyDown, sizeof(l_IO_KeyDown));
        l_IO_LastButton    = _IO_LastButton[0];
        l_IO_CurrentKey    = _IO_CurrentKey;
        memcpy(l_IO_KeyReleased, _IO_KeyReleased, sizeof(l_IO_KeyReleased));
        memcpy(l_IO_KeyPressed, _IO_KeyPressed, sizeof(l_IO_KeyPressed));
        memcpy(l_IO_ButtonDown, _IO_ButtonDown[0], sizeof(l_IO_ButtonDown));
        l_IO_CurrentButton = _IO_CurrentButton[0];
        memcpy(l_IO_ButtonReleased, _IO_ButtonReleased[0], sizeof(l_IO_ButtonReleased));
        memcpy(l_IO_ButtonPressed, _IO_ButtonPressed[0], sizeof(l_IO_ButtonPressed));
        l_IO_WheelUp   = _IO_WheelUp[0];
        l_IO_WheelDown = _IO_WheelDown[0];
        l_init         = false;
    }

    YY_LAYOUT_ASSERT(sizeof(YYPOINT) == sizeof(POINT), "YYPOINT/POINT layout mismatch");
    GetCursorPos((LPPOINT)&g_IO_MousePos);

    g_MousePosX[0]               = g_IO_MouseX;
    g_MouseX                     = g_IO_MouseX;
    g_MousePosY[0]               = g_IO_MouseY;
    g_MouseY                     = g_IO_MouseY;
    g_localInputEvents[0].x      = g_IO_MouseX;
    g_localInputEvents[0].y      = g_IO_MouseY;
    g_localInputEvents[0].device = 0;

    // Poll left and right shift keys directly because WM_KEYDOWN does not distinguish them reliably
    bool lshiftDown    = (GetKeyState(VK_LSHIFT) & 0x80) != 0;
    bool lshiftWasDown = IO_Key_Down(VK_LSHIFT);
    if (lshiftDown)
    {
        l_IO_KeyDown[VK_LSHIFT]     = true;
        l_IO_KeyPressed[VK_LSHIFT]  = (lshiftDown != lshiftWasDown);
        l_IO_KeyReleased[VK_LSHIFT] = false;
    }
    else
    {
        l_IO_KeyDown[VK_LSHIFT]     = false;
        l_IO_KeyPressed[VK_LSHIFT]  = false;
        l_IO_KeyReleased[VK_LSHIFT] = lshiftWasDown;
    }

    bool rshiftDown    = (GetKeyState(VK_RSHIFT) & 0x80) != 0;
    bool rshiftWasDown = IO_Key_Down(VK_RSHIFT);
    if (rshiftDown)
    {
        l_IO_KeyDown[VK_RSHIFT]     = true;
        l_IO_KeyPressed[VK_RSHIFT]  = (rshiftDown != rshiftWasDown);
        l_IO_KeyReleased[VK_RSHIFT] = false;
    }
    else
    {
        l_IO_KeyDown[VK_RSHIFT]     = false;
        l_IO_KeyPressed[VK_RSHIFT]  = false;
        l_IO_KeyReleased[VK_RSHIFT] = rshiftWasDown;
    }

    memcpy(_IO_InputString, l_IO_InputString, sizeof(_IO_InputString));
    _IO_CurrentKey = l_IO_CurrentKey;
    _IO_LastKey    = l_IO_LastKey;
    _IO_LastChar   = l_IO_LastChar;
    memcpy(_IO_KeyDown, l_IO_KeyDown, sizeof(_IO_KeyDown));

    for (int i = 0; i < 256; ++i)
    {
        if (l_IO_KeyPressed[i])
        {
            _IO_KeyPressed[i] = true;
        }
        if (l_IO_KeyReleased[i])
        {
            _IO_KeyReleased[i] = true;
        }
    }

    _IO_CurrentButton[0] = l_IO_CurrentButton;
    _IO_LastButton[0]    = l_IO_LastButton;
    memcpy(_IO_ButtonDown[0], l_IO_ButtonDown, sizeof(l_IO_ButtonDown));
    _IO_WheelUp[0]       = l_IO_WheelUp;
    _IO_WheelDown[0]     = l_IO_WheelDown;

    for (int j = 0; j < 3; ++j)
    {
        if (l_IO_ButtonPressed[j])
        {
            _IO_ButtonPressed[0][j] = true;
        }
        if (l_IO_ButtonReleased[j])
        {
            _IO_ButtonReleased[0][j] = true;
        }
    }

    memset(l_IO_KeyPressed, 0, sizeof(l_IO_KeyPressed));
    memset(l_IO_KeyReleased, 0, sizeof(l_IO_KeyReleased));
    l_IO_WheelUp   = false;
    l_IO_WheelDown = false;
    memset(l_IO_ButtonPressed, 0, sizeof(l_IO_ButtonPressed));
    memset(l_IO_ButtonReleased, 0, sizeof(l_IO_ButtonReleased));
}

void IO_SetupM(IniFile* _pIni)
{
    (void)_pIni;
}

// ============================================================================
// Win32 window message callbacks invoked from TFormM
// ============================================================================

void TCallback_FormKeyDown(unsigned int* Key, TShiftState Shift, bool Repeating)
{
    (void)Shift;
    unsigned int mapped = (unsigned int)IO_Keymap_Get((int)*Key);
    if (mapped <= 255)
    {
        if (l_IO_LastUniqueKey != l_IO_CurrentKey)
        {
            l_IO_LastUniqueKey = l_IO_CurrentKey;
        }
        l_IO_LastKey    = (int)mapped;
        l_IO_CurrentKey = (int)mapped;
        if (!l_IO_KeyDown[mapped] && !Repeating)
        {
            l_IO_KeyPressed[mapped] = true;
        }
        l_IO_KeyDown[mapped] = true;
    }
}

void TCallback_FormKeyPress(unsigned int* Key)
{
    l_IO_LastChar = (yywchar)(*Key);
    if (g_IO_String_Curr >= 1023)
    {
        yywchar last = l_IO_InputString[1023];
        memset(l_IO_InputString, 0, 1025);
        l_IO_InputString[0] = last;
        g_IO_String_Curr    = 1;
    }

    if ((*Key == 8) && (yywcslen(l_IO_InputString) != 0))
    {
        if (g_IO_String_Curr > 0)
        {
            --g_IO_String_Curr;
        }
        l_IO_InputString[g_IO_String_Curr] = 0;
    }
    else
    {
        if (*Key >= 32)
        {
            l_IO_InputString[g_IO_String_Curr++] = (yywchar)(*Key);
        }
        l_IO_InputString[g_IO_String_Curr] = 0;
    }
}

void TCallback_FormKeyUp(unsigned int* Key, TShiftState Shift)
{
    (void)Shift;
    unsigned int mapped = (unsigned int)IO_Keymap_Get((int)*Key);
    if (mapped <= 255)
    {
        if ((int)mapped == l_IO_CurrentKey)
        {
            if (l_IO_KeyDown[l_IO_LastUniqueKey] && (l_IO_LastUniqueKey != (int)mapped))
            {
                l_IO_CurrentKey = l_IO_LastUniqueKey;
            }
            else
            {
                l_IO_CurrentKey = 0;
            }
        }
        l_IO_KeyDown[mapped]     = false;
        l_IO_KeyReleased[mapped] = true;
    }
}

void TCallback_FormMouseDown(int _button, int _x, int _y)
{
    l_IO_LastButton    = _button;
    l_IO_CurrentButton = _button;
    if (!l_IO_ButtonDown[_button - 1])
    {
        l_IO_ButtonPressed[_button - 1] = true;
    }
    l_IO_ButtonDown[_button - 1] = true;

    if (_button == 1)
    {
        g_localInputEvents[0].x      = _x;
        g_localInputEvents[0].y      = _y;
        g_localInputEvents[0].device = 0;
        g_localInputEvents[0].Flags  = (int)0x80000003u;
    }
}

void TCallback_FormMouseUp(int _button, int _x, int _y)
{
    l_IO_CurrentButton               = 0;
    l_IO_ButtonDown[_button - 1]     = false;
    l_IO_ButtonPressed[_button - 1]  = false;
    l_IO_ButtonReleased[_button - 1] = true;

    if (_button == 1)
    {
        g_localInputEvents[0].x      = _x;
        g_localInputEvents[0].y      = _y;
        g_localInputEvents[0].device = 0;
        g_localInputEvents[0].Flags  = 0;
    }
}

void TCallback_FormMouseWheelUp(TShiftState Shift, YYPOINT MousePos, bool* Handled)
{
    (void)Shift;
    (void)MousePos;
    l_IO_WheelUp = true;
    *Handled     = true;
}

void TCallback_FormMouseWheelDown(TShiftState Shift, YYPOINT MousePos, bool* Handled)
{
    (void)Shift;
    (void)MousePos;
    l_IO_WheelDown = true;
    *Handled       = true;
}
