// ============================================================================
// Files/IO/Linux/IO_MainM.cpp
// Linux X11 keyboard/mouse input translation, double-buffered event latching,
// and per-step state synchronization with cross-platform IO_Main.
// ============================================================================

#include <ctype.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/IO/IO_Main.h"

// External VM toggle flag owned by later layers
extern bool g_fVMUse;

// ============================================================================
// Globals (Files/IO/Linux/IO_MainM.cpp:45-90, 438)
// ============================================================================

char         g_mac_IO_String[1025];
int          g_mac_lastchar = 0;
int          g_mac_curkey   = 0;
int          g_mac_lastkey  = 0;
bool         g_mac_keysDown[256];
bool         g_mac_keysDownEdge[256];
bool         g_mac_keysUpEdge[256];

yywchar      l_IO_LastChar = 0;
yywchar      l_IO_InputString[1025];

int          l_IO_LastUniqueKey = 0;
int          l_IO_LastKey       = 0;
int          l_IO_CurrentKey    = 0;
bool         l_IO_KeyDown[256];
bool         l_IO_KeyReleased[256];
bool         l_IO_KeyPressed[256];

int          l_IO_LastButton    = 0;
int          l_IO_CurrentButton = 0;
bool         l_IO_ButtonDown[3];
bool         l_IO_ButtonReleased[3];
bool         l_IO_ButtonPressed[3];
bool         l_IO_WheelUp       = false;
bool         l_IO_WheelDown     = false;

int          g_IO_MouseX = 0;
int          g_IO_MouseY = 0;

unsigned int g_PrevButtons           = 0;
bool         g_ProfileFrameRequested = false;

int          g_DoMouseButton[10];
int          g_DoMouseButton_Last[10];

int          g_ClickOnTap = 1;
int          lastbut      = 0;

static bool  l_init       = false;

// ============================================================================
// X11 KeySym -> GameMaker Virtual Key translation
// ============================================================================

uint32 ConvertKey(uint32 Key, char cKey)
{
    switch (Key)
    {
        case 0xFE03: return 165; // XK_ISO_Level3_Shift -> VK_RMENU

        case 0xFF08: return 8;   // XK_BackSpace
        case 0xFF09: return 9;   // XK_Tab
        case 0xFF0D: return 13;  // XK_Return
        case 0xFF13: return 19;  // XK_Pause
        case 0xFF1B: return 27;  // XK_Escape

        case 0xFF50: return 36;  // XK_Home
        case 0xFF51: return 37;  // XK_Left
        case 0xFF52: return 38;  // XK_Up
        case 0xFF53: return 39;  // XK_Right
        case 0xFF54: return 40;  // XK_Down
        case 0xFF55: return 33;  // XK_Prior (Page Up)
        case 0xFF56: return 34;  // XK_Next (Page Down)
        case 0xFF57: return 35;  // XK_End
        case 0xFF63: return 45;  // XK_Insert
        case 0xFF67: return 93;  // XK_Menu (VK_APPS)

        case 0xFF95: // XK_KP_Home
        case 0xFFB7: // XK_KP_7
            return 103;
        case 0xFF96: // XK_KP_Left
        case 0xFFB4: // XK_KP_4
            return 100;
        case 0xFF97: // XK_KP_Up
        case 0xFFB8: // XK_KP_8
            return 104;
        case 0xFF98: // XK_KP_Right
        case 0xFFB6: // XK_KP_6
            return 102;
        case 0xFF99: // XK_KP_Down
        case 0xFFB2: // XK_KP_2
            return 98;
        case 0xFF9A: // XK_KP_Prior
        case 0xFFB9: // XK_KP_9
            return 105;
        case 0xFF9B: // XK_KP_Next
        case 0xFFB3: // XK_KP_3
            return 99;
        case 0xFF9C: // XK_KP_End
        case 0xFFB1: // XK_KP_1
            return 97;
        case 0xFF9D: // XK_KP_Begin
        case 0xFFB5: // XK_KP_5
            return 101;
        case 0xFF9E: // XK_KP_Insert
        case 0xFFB0: // XK_KP_0
            return 96;
        case 0xFF9F: // XK_KP_Delete
        case 0xFFAE: // XK_KP_Decimal
            return 110;

        case 0xFFAA: return 106; // XK_KP_Multiply
        case 0xFFAB: return 107; // XK_KP_Add
        case 0xFFAD: return 109; // XK_KP_Subtract
        case 0xFFAF: return 111; // XK_KP_Divide

        case 0xFFBE: return 112; // XK_F1
        case 0xFFBF: return 113; // XK_F2
        case 0xFFC0: return 114; // XK_F3
        case 0xFFC1: return 115; // XK_F4
        case 0xFFC2: return 116; // XK_F5
        case 0xFFC3: return 117; // XK_F6
        case 0xFFC4: return 118; // XK_F7
        case 0xFFC5: return 119; // XK_F8
        case 0xFFC6: return 120; // XK_F9
        case 0xFFC7: return 121; // XK_F10
        case 0xFFC8: return 128; // XK_F11 (original Runner mapping)
        case 0xFFC9: return 129; // XK_F12 (original Runner mapping)

        case 0xFFE1: return 160; // XK_Shift_L
        case 0xFFE2: return 161; // XK_Shift_R
        case 0xFFE3: return 162; // XK_Control_L
        case 0xFFE4: return 163; // XK_Control_R
        case 0xFFE5: return 20;  // XK_Caps_Lock
        case 0xFFE9: return 164; // XK_Alt_L
        case 0xFFEA: return 165; // XK_Alt_R
        case 0xFFEB: return 91;  // XK_Super_L
        case 0xFFEC: return 92;  // XK_Super_R

        case 0xFFFF: return 46;  // XK_Delete

        case 18:     return 93;
        case ' ':    return 32;
        case '#':    return 222;
        case '\'':   return 192;
        case ',':    return 188;
        case '-':    return 189;
        case '.':    return 190;
        case '/':    return 191;
        case ';':    return 186;
        case '=':    return 187;
        case '[':    return 219;
        case '\\':   return 220;
        case ']':    return 221;
        case '`':    return 223;

        default:
            return (uint32)toupper((int)cKey);
    }
}

// ============================================================================
// Form keyboard & mouse callbacks
// ============================================================================

void FormKeyPress(uint32 Key, char cKey)
{
    (void)Key;
    if (cKey != 0)
    {
        l_IO_LastChar = (yywchar)cKey;
    }

    if (g_IO_String_Curr >= 1023)
    {
        yywchar last = l_IO_InputString[1023];
        memset(l_IO_InputString, 0, 1025);
        g_IO_String_Curr    = 1;
        l_IO_InputString[0] = last;
    }

    unsigned char uc = (unsigned char)cKey;
    if (uc == 8)
    {
        if (((l_IO_InputString[0] & 0xFF) != 0) && (g_IO_String_Curr > 0))
        {
            --g_IO_String_Curr;
        }
    }
    else if (uc >= 32)
    {
        l_IO_InputString[g_IO_String_Curr++] = (yywchar)cKey;
    }

    l_IO_InputString[g_IO_String_Curr] = 0;
}

void TCallback_FormKeyPress(uint32 Key, char cKey)
{
    FormKeyPress(Key, cKey);
}

void FormKeyDown(uint32 Key)
{
    int mapped = IO_Keymap_Get((int)Key);
    if ((mapped >= 0) && (mapped <= 255))
    {
        if (l_IO_LastUniqueKey != l_IO_CurrentKey)
        {
            l_IO_LastUniqueKey = l_IO_CurrentKey;
        }
        l_IO_LastKey    = mapped;
        l_IO_CurrentKey = mapped;
        if (!l_IO_KeyDown[mapped])
        {
            l_IO_KeyPressed[mapped] = true;
        }
        l_IO_KeyDown[mapped] = true;
    }
}

void TCallback_FormKeyDown(uint32 Key, TShiftState Shift, char cKey)
{
    (void)Shift;
    FormKeyDown(ConvertKey(Key, cKey));
}

void FormKeyUp(uint32 Key)
{
    int mapped = IO_Keymap_Get((int)Key);
    if ((mapped >= 0) && (mapped <= 255))
    {
        if (mapped == l_IO_CurrentKey)
        {
            if (l_IO_KeyDown[l_IO_LastUniqueKey] && (l_IO_LastUniqueKey != mapped))
            {
                l_IO_CurrentKey = l_IO_LastUniqueKey;
            }
            else
            {
                l_IO_CurrentKey = 0;
            }
        }
        l_IO_KeyDown[mapped]     = false;
        l_IO_KeyPressed[mapped]  = false;
        l_IO_KeyReleased[mapped] = true;
    }
}

void TCallback_FormKeyUp(uint32 Key, TShiftState Shift, char cKey)
{
    (void)Shift;
    FormKeyUp(ConvertKey(Key, cKey));
}

void TCallback_FormMouseDown(int _button, int _x, int _y)
{
    (void)_x;
    (void)_y;
    if (_button == 5)
    {
        l_IO_WheelDown = true;
    }
    else if (_button == 4)
    {
        l_IO_WheelUp = true;
    }
    else
    {
        l_IO_LastButton    = _button;
        l_IO_CurrentButton = _button;
        if (!l_IO_ButtonDown[_button - 1])
        {
            l_IO_ButtonPressed[_button - 1] = true;
        }
        l_IO_ButtonDown[_button - 1] = true;
    }
}

void TCallback_FormMouseUp(int _button, int _x, int _y)
{
    (void)_x;
    (void)_y;
    if ((_button != 4) && (_button != 5))
    {
        l_IO_CurrentButton               = 0;
        l_IO_ButtonDown[_button - 1]     = false;
        l_IO_ButtonPressed[_button - 1]  = false;
        l_IO_ButtonReleased[_button - 1] = true;
    }
}

// ============================================================================
// Debug / profiling triggers & platform IO step synchronization
// ============================================================================

void ProfileFrameRequest(uint32 _curr, uint32 _diff)
{
    if ((_curr == 0) && (_diff != 0))
    {
        g_ProfileFrameRequested = true;
    }
}

void VMFlipRequest(uint32 _curr, uint32 _diff)
{
    if ((_curr == 0) && (_diff != 0))
    {
        g_fVMUse = !g_fVMUse;
        if (g_fVMUse)
        {
            dbg_csol.Output("VM ENABLED\n");
        }
        else
        {
            dbg_csol.Output("VM DISABLED\n");
        }
    }
}

void IO_SetupM(IniFile* _pIni)
{
    g_ClickOnTap = _pIni->ReadInt("IPAD_OPTIONS", "CLICK_ON_TAP", 0);
}

void IO_UpdateM()
{
    if (!l_init)
    {
        l_init        = true;
        l_IO_LastChar = _IO_LastChar;
        memcpy(l_IO_InputString, _IO_InputString, sizeof(l_IO_InputString));
        l_IO_LastKey    = _IO_LastKey;
        l_IO_CurrentKey = _IO_CurrentKey;
        memcpy(l_IO_KeyDown, _IO_KeyDown, sizeof(l_IO_KeyDown));
        memcpy(l_IO_KeyReleased, _IO_KeyReleased, sizeof(l_IO_KeyReleased));
        memcpy(l_IO_KeyPressed, _IO_KeyPressed, sizeof(l_IO_KeyPressed));
        l_IO_LastButton    = _IO_LastButton[0];
        l_IO_CurrentButton = _IO_CurrentButton[0];
        memcpy(l_IO_ButtonDown, _IO_ButtonDown[0], sizeof(l_IO_ButtonDown));
        memcpy(l_IO_ButtonReleased, _IO_ButtonReleased[0], sizeof(l_IO_ButtonReleased));
        memcpy(l_IO_ButtonPressed, _IO_ButtonPressed[0], sizeof(l_IO_ButtonPressed));
        l_IO_WheelUp   = _IO_WheelUp[0];
        l_IO_WheelDown = _IO_WheelDown[0];
    }

    g_MousePosX[0] = g_IO_MouseX;
    g_MouseX       = g_IO_MouseX;
    g_MousePosY[0] = g_IO_MouseY;
    g_MouseY       = g_IO_MouseY;

    // Synthesize combined VK_SHIFT (0x10) from VK_LSHIFT (0xA0) / VK_RSHIFT (0xA1)
    int lshift = IO_Keymap_Get(0xA0);
    int rshift = IO_Keymap_Get(0xA1);
    int shift  = IO_Keymap_Get(0x10);
    l_IO_KeyPressed[shift]  = l_IO_KeyPressed[lshift]  || l_IO_KeyPressed[rshift];
    l_IO_KeyReleased[shift] = l_IO_KeyReleased[lshift] || l_IO_KeyReleased[rshift];
    l_IO_KeyDown[shift]     = l_IO_KeyDown[lshift]     || l_IO_KeyDown[rshift];

    // Synthesize combined VK_CONTROL (0x11) from VK_LCONTROL (0xA2) / VK_RCONTROL (0xA3)
    int lctrl = IO_Keymap_Get(0xA2);
    int rctrl = IO_Keymap_Get(0xA3);
    int ctrl  = IO_Keymap_Get(0x11);
    l_IO_KeyPressed[ctrl]  = l_IO_KeyPressed[lctrl]  || l_IO_KeyPressed[rctrl];
    l_IO_KeyReleased[ctrl] = l_IO_KeyReleased[lctrl] || l_IO_KeyReleased[rctrl];
    l_IO_KeyDown[ctrl]     = l_IO_KeyDown[lctrl]     || l_IO_KeyDown[rctrl];

    // Synthesize combined VK_MENU (0x12) from VK_LMENU (0xA4) / VK_RMENU (0xA5)
    int lalt = IO_Keymap_Get(0xA4);
    int ralt = IO_Keymap_Get(0xA5);
    int alt  = IO_Keymap_Get(0x12);
    l_IO_KeyPressed[alt]  = l_IO_KeyPressed[lalt]  || l_IO_KeyPressed[ralt];
    l_IO_KeyReleased[alt] = l_IO_KeyReleased[lalt] || l_IO_KeyReleased[ralt];
    l_IO_KeyDown[alt]     = l_IO_KeyDown[lalt]     || l_IO_KeyDown[ralt];

    _IO_LastChar = l_IO_LastChar;
    memcpy(_IO_InputString, l_IO_InputString, sizeof(_IO_InputString));
    _IO_LastKey    = l_IO_LastKey;
    _IO_CurrentKey = l_IO_CurrentKey;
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

    _IO_LastButton[0]    = l_IO_LastButton;
    _IO_CurrentButton[0] = l_IO_CurrentButton;
    memcpy(_IO_ButtonDown[0], l_IO_ButtonDown, sizeof(l_IO_ButtonDown));
    _IO_WheelUp[0]   = l_IO_WheelUp;
    _IO_WheelDown[0] = l_IO_WheelDown;

    for (int b = 0; b < 3; ++b)
    {
        if (l_IO_ButtonPressed[b])
        {
            _IO_ButtonPressed[0][b] = true;
        }
        if (l_IO_ButtonReleased[b])
        {
            _IO_ButtonReleased[0][b] = true;
        }
    }

    memset(l_IO_ButtonPressed, 0, sizeof(l_IO_ButtonPressed));
    memset(l_IO_KeyPressed, 0, sizeof(l_IO_KeyPressed));
    memset(l_IO_ButtonReleased, 0, sizeof(l_IO_ButtonReleased));
    memset(l_IO_KeyReleased, 0, sizeof(l_IO_KeyReleased));
    l_IO_WheelUp   = false;
    l_IO_WheelDown = false;
}

void IO_Init_TForm(TForm* wind)
{
    (void)wind;
}

extern "C" int cIO_Keymap_Get(int nKey)
{
    return IO_Keymap_Get(nKey);
}
