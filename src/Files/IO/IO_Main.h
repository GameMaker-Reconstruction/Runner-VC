#ifndef __IO_MAIN_H__
#define __IO_MAIN_H__

// ============================================================================
// Files/IO/IO_Main.h
// Keyboard, mouse, keymap, input recording/playback, and virtual key API.
// ============================================================================

#include <stddef.h>
#include <stdio.h>
#include "Platform/common.h"
#include "Files/IO/IO_InputEvents.h"

// Forward declarations
class IniFile;
class IBuffer;
class TForm;

typedef int TShiftState;

// Virtual key flags
static const short VKEY_ACTIVE = 1;
static const short VKEY_SHOWN  = 2;

// On-screen virtual key definition (Files/IO/IO_Main.h:72, sizeof == 44)
struct SVirtualKeyDef
{
    /* +0x0000 */ short flags;
    /* +0x0002 */ short index;
    /* +0x0004 */ int   x;
    /* +0x0008 */ int   y;
    /* +0x000c */ int   x2;
    /* +0x0010 */ int   y2;
    /* +0x0014 */ int   w;
    /* +0x0018 */ int   h;
    /* +0x001c */ int   u;
    /* +0x0020 */ int   v;
    /* +0x0024 */ int   key;
    /* +0x0028 */ int   button;
};

YY_LAYOUT_ASSERT(sizeof(SVirtualKeyDef) == 44,              "SVirtualKeyDef size mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, flags) == 0,      "SVirtualKeyDef::flags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, index) == 2,      "SVirtualKeyDef::index offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, x) == 4,          "SVirtualKeyDef::x offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, y) == 8,          "SVirtualKeyDef::y offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, x2) == 12,        "SVirtualKeyDef::x2 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, y2) == 16,        "SVirtualKeyDef::y2 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, w) == 20,         "SVirtualKeyDef::w offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, h) == 24,         "SVirtualKeyDef::h offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, u) == 28,         "SVirtualKeyDef::u offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, v) == 32,         "SVirtualKeyDef::v offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, key) == 36,       "SVirtualKeyDef::key offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SVirtualKeyDef, button) == 40,    "SVirtualKeyDef::button offset mismatch");

// ============================================================================
// Globals owned by Files/IO/IO_Main.cpp
// ============================================================================
extern bool            g_fDoubleClickAsMbRight;
extern int             g_Login_Async;
extern yywchar         _IO_LastChar;
extern yywchar         _IO_InputString[1025];
extern int             _IO_LastKey;
extern int             _IO_CurrentKey;
extern bool            _IO_KeyDown[256];
extern bool            _IO_KeyReleased[256];
extern bool            _IO_KeyPressed[256];
extern bool            _IO_AnySpecialKeysPressed;
extern bool            _IO_AnySpecialKeysReleased;
extern bool            _IO_AnySpecialKeysDown;
extern int             _IO_LastButton[10];
extern int             _IO_CurrentButton[10];
extern bool            _IO_ButtonDown[10][3];
extern bool            _IO_ButtonReleased[10][3];
extern bool            _IO_ButtonPressed[10][3];
extern bool            _IO_WheelUp[10];
extern bool            _IO_WheelDown[10];
extern int             _IO_KeyMap[256];

extern int             g_IO_String_Curr;
extern char*           g_pIO_RecordFileName;
extern bool            g_IO_Record;
extern bool            g_IO_Playback;
extern FILE*           g_hIOFile;
extern YYPOINT         g_IO_MousePos;
extern int             g_IOFrameCount;
extern int             g_MouseX;
extern int             g_MouseY;
extern int             g_MousePosX[10];
extern int             g_MousePosY[10];

extern int             g_NumSoftwareKeys;
extern char*           g_VirtualKeyTexture;
extern SVirtualKeyDef* g_pVirtualKeys;
extern bool            g_fHttpOutput;
extern unsigned int    g_LastVirtualKeys;

// ============================================================================
// Globals owned by Files/IO/Linux/IO_MainM.cpp
// ============================================================================
extern char         g_mac_IO_String[1025];
extern int          g_mac_lastchar;
extern int          g_mac_curkey;
extern int          g_mac_lastkey;
extern bool         g_mac_keysDown[256];
extern bool         g_mac_keysDownEdge[256];
extern bool         g_mac_keysUpEdge[256];

extern yywchar      l_IO_LastChar;
extern yywchar      l_IO_InputString[1025];
extern int          l_IO_LastUniqueKey;
extern int          l_IO_LastKey;
extern int          l_IO_CurrentKey;
extern bool         l_IO_KeyDown[256];
extern bool         l_IO_KeyReleased[256];
extern bool         l_IO_KeyPressed[256];
extern int          l_IO_LastButton;
extern int          l_IO_CurrentButton;
extern bool         l_IO_ButtonDown[3];
extern bool         l_IO_ButtonReleased[3];
extern bool         l_IO_ButtonPressed[3];
extern bool         l_IO_WheelUp;
extern bool         l_IO_WheelDown;
extern int          g_IO_MouseX;
extern int          g_IO_MouseY;
extern unsigned int g_PrevButtons;
extern bool         g_ProfileFrameRequested;
extern int          g_DoMouseButton[10];
extern int          g_DoMouseButton_Last[10];
extern int          g_ClickOnTap;
extern int          lastbut;

// ============================================================================
// Cross-platform IO functions (Files/IO/IO_Main.cpp)
// ============================================================================
void            IO_Init();
void            IO_Quit();
void            IO_Clear();
void            IO_Playback_Update();
void            IO_Record();
void            IO_Start_Step();
void            IO_Update();
void            IO_Render();
void            IO_Setup(IniFile* _pIni);

yywchar         IO_Char_Last_Get();
void            IO_Char_Last_Set(char ch);
String          IO_String_Get();
void            IO_String_Set(const char* str);
void            IO_String_Clear();

int             IO_Key_Last_Get();
int             IO_Key_Current_Get();
void            IO_Key_Last_Set(int key);
void            IO_Key_Current_Set(int key);
bool            IO_Key_Down(int key);
bool            IO_Key_Pressed(int key);
bool            IO_Key_Released(int key);
void            IO_Key_Clear(int key);
void            IO_Key_Clear_All();

int             IO_Button_Last_Get(int mouseDevice = 0);
int             IO_Button_Current_Get(int mouseDevice = 0);
void            IO_Button_Last_Set(int button, int mouseDevice = 0);
void            IO_Button_Current_Set(int button, int mouseDevice = 0);
bool            IO_Button_Down(int button, int mouseDevice = 0);
bool            IO_Button_Pressed(int button, int mouseDevice = 0);
bool            IO_Button_Released(int button, int mouseDevice = 0);
bool            IO_Wheel_Up(int mouseDevice = 0);
bool            IO_Wheel_Down(int mouseDevice = 0);
void            IO_Button_Clear(int button, int mouseDevice = 0);
void            IO_Button_Clear_All(int mouseDevice = 0);

int             IO_Keymap_Get(int key);
void            IO_Keymap_Set(int oldkey, int newkey);
void            IO_Keymap_Clear();

uint8           ValueToKey(const char* _pValue);
uint8           ValueToButton(const char* _pValue);

SVirtualKeyDef* AllocateVirtualKey();
void            FreeVirtualKey(SVirtualKeyDef* _pVKey);
void            FreeVirtualKey(int _handle);
void            DeleteAllVirtualKeys();
void            VirtualKeys_Serialise(IBuffer* _buffer);
bool            VirtualKeys_DeSerialise(IBuffer* _buffer);
void            ProcessVirtualKeys();

// ============================================================================
// Platform-specific IO functions (Linux/IO_MainM.cpp or Win32/IO_MainM.cpp)
// ============================================================================
#if defined(_WIN32)
void            TCallback_FormKeyPress(unsigned int* Key);
void            TCallback_FormKeyDown(unsigned int* Key, TShiftState Shift, bool Repeating);
void            TCallback_FormKeyUp(unsigned int* Key, TShiftState Shift);
void            TCallback_FormMouseDown(int _button, int _x, int _y);
void            TCallback_FormMouseUp(int _button, int _x, int _y);
void            TCallback_FormMouseWheelUp(TShiftState Shift, YYPOINT MousePos, bool* Handled);
void            TCallback_FormMouseWheelDown(TShiftState Shift, YYPOINT MousePos, bool* Handled);
#else
uint32          ConvertKey(uint32 Key, char cKey);
void            FormKeyPress(uint32 Key, char cKey);
void            TCallback_FormKeyPress(uint32 Key, char cKey);
void            FormKeyDown(uint32 Key);
void            TCallback_FormKeyDown(uint32 Key, TShiftState Shift, char cKey);
void            FormKeyUp(uint32 Key);
void            TCallback_FormKeyUp(uint32 Key, TShiftState Shift, char cKey);
void            TCallback_FormMouseDown(int _button, int _x, int _y);
void            TCallback_FormMouseUp(int _button, int _x, int _y);
#endif
void            ProfileFrameRequest(uint32 _curr, uint32 _diff);
void            VMFlipRequest(uint32 _curr, uint32 _diff);
void            IO_SetupM(IniFile* _pIni);
void            IO_UpdateM();
void            IO_Init_TForm(TForm* wind);

extern "C" int  cIO_Keymap_Get(int nKey);

#endif // __IO_MAIN_H__
