// ============================================================================
// Files/IO/Mac/IO_MainM.cpp
// macOS per-step keyboard/mouse state synchronization between YYGLView input
// buffers and cross-platform IO_Main arrays.
// ============================================================================

#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/IO/IO_Main.h"

extern bool g_fVMUse;
extern bool g_MouseWheelUp;
extern bool g_MouseWheelDown;

// ============================================================================
// Globals
// ============================================================================

unsigned int g_PrevButtons           = 0;
bool         g_ProfileFrameRequested = false;

int          g_DoMouseButton[10];
int          g_DoMouseButton_Last[10];

int          g_ClickOnTap = 1;
int          lastbut      = 0;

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
    g_MousePosX[0] = g_MouseX;
    g_MousePosY[0] = g_MouseY;

    int currButtons = g_DoMouseButton[0];
    int lastButtons = g_DoMouseButton_Last[0];

    if ((currButtons & 1) != 0)
    {
        _IO_ButtonDown[0][0] = true;
        if (((currButtons ^ lastButtons) & 1) != 0)
        {
            _IO_ButtonPressed[0][0] = true;
        }
    }
    else
    {
        _IO_ButtonDown[0][0] = false;
        if (((currButtons ^ lastButtons) & 1) != 0)
        {
            _IO_ButtonReleased[0][0] = true;
        }
    }

    if ((currButtons & 2) != 0)
    {
        _IO_ButtonDown[0][1] = true;
        if (((currButtons ^ lastButtons) & 2) != 0)
        {
            _IO_ButtonPressed[0][1] = true;
        }
    }
    else
    {
        _IO_ButtonDown[0][1] = false;
        if (((currButtons ^ lastButtons) & 2) != 0)
        {
            _IO_ButtonReleased[0][1] = true;
        }
    }

    _IO_WheelUp[0]   = g_MouseWheelUp;
    _IO_WheelDown[0] = g_MouseWheelDown && !g_MouseWheelUp;
    g_MouseWheelDown = false;
    g_MouseWheelUp   = false;

    memcpy(_IO_InputString, g_mac_IO_String, sizeof(_IO_InputString));
    _IO_LastChar            = (yywchar)g_mac_lastchar;
    g_DoMouseButton_Last[0] = currButtons;
    _IO_CurrentKey          = g_mac_curkey;
    _IO_LastKey             = g_mac_lastkey;

    memcpy(_IO_KeyDown, g_mac_keysDown, 255);
    for (int i = 0; i < 255; ++i)
    {
        _IO_KeyPressed[i]     = g_mac_keysDownEdge[i];
        _IO_KeyReleased[i]    = g_mac_keysUpEdge[i];
        g_mac_keysDownEdge[i] = false;
        g_mac_keysUpEdge[i]   = false;
    }
}

void IO_Init_TForm(TForm* wind)
{
    (void)wind;
}

extern "C" int cIO_Keymap_Get(int nKey)
{
    return IO_Keymap_Get(nKey);
}
