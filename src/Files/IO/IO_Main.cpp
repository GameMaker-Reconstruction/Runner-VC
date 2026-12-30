// ============================================================================
// Files/IO/IO_Main.cpp
// Core keyboard, mouse, keymap, input record/playback, and on-screen virtual
// key management and debug rendering.
// ============================================================================

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Matrix.h"
#include "Files/Base/IniFile.h"
#include "Files/LLVM/YYGML.h"
#include "Files/IO/IO_InputEvents.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/Gamepad_Class.h"

#include "Files/Buffer/IBuffer.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Graphics_API/VertexFormats.h"

// ============================================================================
// External dependencies owned by later layers
// ============================================================================

extern int32   YYGetInt32(const RValue* _pV, int _argNum);
extern size_t  yywcslen(const yywchar* _pStr);
extern RValue* Code_Constant_Find_IgnoreCase(const char* pName);
extern void    Get_FullScreenOffset(int& _left, int& _top, int& _right, int& _bottom);

extern yyMatrix g_ScreenToGUITransform;
extern int      g_GUI_Width;
extern int      g_GUI_Height;
extern int      g_DeviceWidth;
extern int      g_DeviceHeight;

extern "C" {
yywchar utf8_extract_char(const char** _ppStr);
void    utf8_add_char(char** str, yywchar i);
int     utf8_strlen(const char* pStr);
}


// 24-byte debug overlay vertex used by IO_Render
struct SIOVirtualKeyVert
{
#if defined(_WIN32)
    float  x;
    float  y;
    float  z;
    uint32 col;
    float  u;
    float  v;
#else
    float  u;
    float  v;
    uint32 col;
    float  x;
    float  y;
    float  z;
#endif
};

static_assert(sizeof(SIOVirtualKeyVert) == 24, "SIOVirtualKeyVert size mismatch");

// ============================================================================
// Globals (Files/IO/IO_Main.cpp:67-116, 1155)
// ============================================================================

bool            g_fDoubleClickAsMbRight = true;
int             g_Login_Async           = 0;
yywchar         _IO_LastChar            = 0;
yywchar         _IO_InputString[1025];

int             _IO_LastKey             = 0;
int             _IO_CurrentKey          = 0;
bool            _IO_KeyDown[256];
bool            _IO_KeyReleased[256];
bool            _IO_KeyPressed[256];

bool            _IO_AnySpecialKeysPressed  = false;
bool            _IO_AnySpecialKeysReleased = false;
bool            _IO_AnySpecialKeysDown     = false;

int             _IO_LastButton[10];
int             _IO_CurrentButton[10];
bool            _IO_ButtonDown[10][3];
bool            _IO_ButtonReleased[10][3];
bool            _IO_ButtonPressed[10][3];
bool            _IO_WheelUp[10];
bool            _IO_WheelDown[10];

int             _IO_KeyMap[256];

int             g_IO_String_Curr     = 0;
char*           g_pIO_RecordFileName = NULL;
bool            g_IO_Record          = false;
bool            g_IO_Playback        = false;
FILE*           g_hIOFile            = NULL;
YYPOINT         g_IO_MousePos        = { 0, 0 };
int             g_IOFrameCount       = 0;
int             g_MouseX             = 0;
int             g_MouseY             = 0;

int             g_MousePosX[10];
int             g_MousePosY[10];

int             g_NumSoftwareKeys   = 0;
char*           g_VirtualKeyTexture = NULL;
SVirtualKeyDef* g_pVirtualKeys      = NULL;
SInputEventList g_InputEvents[MAX_INPUT_EVENTS];
bool            g_fHttpOutput       = false;

unsigned int    g_LastVirtualKeys   = 0;

#if defined(__APPLE__)
bool            g_MouseWheelUp      = false;
bool            g_MouseWheelDown    = false;
#endif

// ============================================================================
// Lifecycle & step update
// ============================================================================

void IO_Init()
{
    memset(g_InputEvents, 0, sizeof(g_InputEvents));
    IO_Clear();
    IO_Keymap_Clear();

    if ((g_IO_Record || g_IO_Playback) && (g_pIO_RecordFileName != NULL))
    {
        const char* pMode = "w+b";
        if (g_IO_Playback)
        {
            g_IO_Record = false;
            pMode = "rb";
        }
        if (g_hIOFile != NULL)
        {
            fclose(g_hIOFile);
        }
        g_hIOFile = fopen(g_pIO_RecordFileName, pMode);
        if (g_hIOFile != NULL)
        {
            setvbuf(g_hIOFile, NULL, _IONBF, 0);
        }
    }

    g_NumSoftwareKeys = 128;
    g_pVirtualKeys = (SVirtualKeyDef*)MemoryManager::Alloc(
        (size_t)g_NumSoftwareKeys * sizeof(SVirtualKeyDef),
        __FILE__,
        __LINE__,
        true);

    for (int i = 0; i < g_NumSoftwareKeys; ++i)
    {
        g_pVirtualKeys[i].index = (short)i;
    }
}

void IO_Quit()
{
    GamepadQuitM();
    if (g_hIOFile != NULL)
    {
        fclose(g_hIOFile);
    }
    if (g_pVirtualKeys != NULL)
    {
        MemoryManager::Free(g_pVirtualKeys);
        g_pVirtualKeys = NULL;
    }
}

void IO_Clear()
{
    IO_String_Clear();
    IO_Key_Clear_All();
    IO_Button_Clear_All(0);
}

void IO_Playback_Update()
{
    if ((g_hIOFile != NULL) && !feof(g_hIOFile))
    {
        (void)fread(&_IO_LastChar, sizeof(_IO_LastChar), 1, g_hIOFile);
        (void)fread(_IO_InputString, sizeof(_IO_InputString), 1, g_hIOFile);
        (void)fread(&_IO_LastKey, sizeof(_IO_LastKey), 1, g_hIOFile);
        (void)fread(&_IO_CurrentKey, sizeof(_IO_CurrentKey), 1, g_hIOFile);
        (void)fread(_IO_KeyDown, sizeof(_IO_KeyDown), 1, g_hIOFile);
        (void)fread(_IO_KeyReleased, sizeof(_IO_KeyReleased), 1, g_hIOFile);
        (void)fread(_IO_KeyPressed, sizeof(_IO_KeyPressed), 1, g_hIOFile);
        (void)fread(_IO_LastButton, sizeof(_IO_LastButton), 1, g_hIOFile);
        (void)fread(_IO_CurrentButton, sizeof(_IO_CurrentButton), 1, g_hIOFile);
        (void)fread(_IO_ButtonDown, sizeof(_IO_ButtonDown), 1, g_hIOFile);
        (void)fread(_IO_ButtonReleased, sizeof(_IO_ButtonReleased), 1, g_hIOFile);
        (void)fread(_IO_ButtonPressed, sizeof(_IO_ButtonPressed), 1, g_hIOFile);
        (void)fread(_IO_WheelUp, sizeof(_IO_WheelUp), 1, g_hIOFile);
        (void)fread(_IO_WheelDown, sizeof(_IO_WheelDown), 1, g_hIOFile);
        (void)fread(&g_IO_MousePos, sizeof(g_IO_MousePos), 1, g_hIOFile);
        (void)fread(&g_MouseX, sizeof(g_MouseX), 1, g_hIOFile);
        (void)fread(&g_MouseY, sizeof(g_MouseY), 1, g_hIOFile);
    }
}

void IO_Record()
{
    if (g_hIOFile != NULL)
    {
        fwrite(&_IO_LastChar, sizeof(_IO_LastChar), 1, g_hIOFile);
        fwrite(_IO_InputString, sizeof(_IO_InputString), 1, g_hIOFile);
        fwrite(&_IO_LastKey, sizeof(_IO_LastKey), 1, g_hIOFile);
        fwrite(&_IO_CurrentKey, sizeof(_IO_CurrentKey), 1, g_hIOFile);
        fwrite(_IO_KeyDown, sizeof(_IO_KeyDown), 1, g_hIOFile);
        fwrite(_IO_KeyReleased, sizeof(_IO_KeyReleased), 1, g_hIOFile);
        fwrite(_IO_KeyPressed, sizeof(_IO_KeyPressed), 1, g_hIOFile);
        fwrite(_IO_LastButton, sizeof(_IO_LastButton), 1, g_hIOFile);
        fwrite(_IO_CurrentButton, sizeof(_IO_CurrentButton), 1, g_hIOFile);
        fwrite(_IO_ButtonDown, sizeof(_IO_ButtonDown), 1, g_hIOFile);
        fwrite(_IO_ButtonReleased, sizeof(_IO_ButtonReleased), 1, g_hIOFile);
        fwrite(_IO_ButtonPressed, sizeof(_IO_ButtonPressed), 1, g_hIOFile);
        fwrite(_IO_WheelUp, sizeof(_IO_WheelUp), 1, g_hIOFile);
        fwrite(_IO_WheelDown, sizeof(_IO_WheelDown), 1, g_hIOFile);
        fwrite(&g_IO_MousePos, sizeof(g_IO_MousePos), 1, g_hIOFile);
        fwrite(&g_MouseX, sizeof(g_MouseX), 1, g_hIOFile);
        fwrite(&g_MouseY, sizeof(g_MouseY), 1, g_hIOFile);
        fflush(g_hIOFile);
    }
}

void IO_Start_Step()
{
    ++g_IOFrameCount;

    memset(_IO_KeyPressed, 0, sizeof(_IO_KeyPressed));
    memset(_IO_KeyReleased, 0, sizeof(_IO_KeyReleased));
    memset(_IO_ButtonPressed, 0, sizeof(_IO_ButtonPressed));
    memset(_IO_ButtonReleased, 0, sizeof(_IO_ButtonReleased));
    memset(_IO_WheelUp, 0, sizeof(_IO_WheelUp));
    memset(_IO_WheelDown, 0, sizeof(_IO_WheelDown));

    if (g_IO_Playback)
    {
        IO_Playback_Update();
    }
    else
    {
        IO_Update();
    }

    if (g_IO_Record)
    {
        IO_Record();
    }
}

void IO_Update()
{
    IO_UpdateM();
    GamepadUpdateM();
    ProcessVirtualKeys();
}

// ============================================================================
// Character & keyboard string functions
// ============================================================================

yywchar IO_Char_Last_Get()
{
    return _IO_LastChar;
}

void IO_Char_Last_Set(char ch)
{
    _IO_LastChar   = (yywchar)ch;
#if defined(__APPLE__)
    g_mac_lastchar = (int)ch;
#else
    l_IO_LastChar  = (yywchar)ch;
#endif
}

String IO_String_Get()
{
    static char utf8_inputstring[3073];
    size_t len = yywcslen(_IO_InputString);
    char* pOut = utf8_inputstring;
    for (size_t i = 0; i < len; ++i)
    {
        utf8_add_char(&pOut, _IO_InputString[i]);
    }
    utf8_add_char(&pOut, 0);
    return utf8_inputstring;
}

void IO_String_Set(const char* str)
{
    int len = 0;
    if (str != NULL)
    {
        len = utf8_strlen(str);
        if (len > 1024)
        {
            len = 1024;
        }
        const char* pSrc = str;
        for (int i = 0; i < len; ++i)
        {
            _IO_InputString[i] = utf8_extract_char(&pSrc);
        }
        _IO_InputString[len] = 0;
    }
    else
    {
        _IO_InputString[0] = 0;
    }

    g_IO_String_Curr = len;
#if defined(__APPLE__)
    memcpy(g_mac_IO_String, _IO_InputString, sizeof(g_mac_IO_String));
#else
    memcpy(l_IO_InputString, _IO_InputString, sizeof(l_IO_InputString));
#endif
}

void IO_String_Clear()
{
    // Original binary zeroes 0x401 (1025) bytes (matching character count rather than sizeof)
    memset(_IO_InputString, 0, 1025);
    g_IO_String_Curr = 0;
#if defined(__APPLE__)
    memcpy(g_mac_IO_String, _IO_InputString, sizeof(g_mac_IO_String));
#else
    memcpy(l_IO_InputString, _IO_InputString, sizeof(l_IO_InputString));
#endif
}

// ============================================================================
// Keyboard state accessors
// ============================================================================

int IO_Key_Last_Get()
{
    return _IO_LastKey;
}

int IO_Key_Current_Get()
{
    return _IO_CurrentKey;
}

void IO_Key_Last_Set(int key)
{
    _IO_LastKey     = key;
#if defined(__APPLE__)
    g_mac_lastkey   = key;
    g_mac_curkey    = 0;
#else
    l_IO_LastKey    = key;
    l_IO_CurrentKey = 0;
#endif
}

void IO_Key_Current_Set(int key)
{
    if ((key >= 0) && (key <= 255))
    {
        _IO_CurrentKey = key;
    }
}

bool IO_Key_Down(int key)
{
    if ((key < 0) || (key > 255))
    {
        return false;
    }
    return _IO_KeyDown[key];
}

bool IO_Key_Pressed(int key)
{
    if ((key < 0) || (key > 255))
    {
        return false;
    }
    return _IO_KeyPressed[key];
}

bool IO_Key_Released(int key)
{
    if ((key < 0) || (key > 255))
    {
        return false;
    }
    return _IO_KeyReleased[key];
}

void IO_Key_Clear(int key)
{
    if ((key >= 0) && (key <= 255))
    {
        _IO_KeyDown[key]     = false;
        _IO_KeyPressed[key]  = false;
        _IO_KeyReleased[key] = false;
#if !defined(__APPLE__)
        l_IO_KeyDown[key]     = false;
        l_IO_KeyPressed[key]  = false;
        l_IO_KeyReleased[key] = false;
#endif
    }
}

void IO_Key_Clear_All()
{
    _IO_LastKey                = 0;
    _IO_CurrentKey             = 0;
    _IO_LastChar               = 0;
    _IO_AnySpecialKeysPressed  = false;
    _IO_AnySpecialKeysReleased = false;
    _IO_AnySpecialKeysDown     = false;
#if defined(__APPLE__)
    g_mac_lastkey              = 0;
    g_mac_curkey               = 0;
#else
    l_IO_LastKey               = 0;
    l_IO_CurrentKey            = 0;
    l_IO_LastChar              = 0;
#endif

    memset(_IO_KeyDown, 0, sizeof(_IO_KeyDown));
    memset(_IO_KeyPressed, 0, sizeof(_IO_KeyPressed));
    memset(_IO_KeyReleased, 0, sizeof(_IO_KeyReleased));
#if !defined(__APPLE__)
    memset(l_IO_KeyDown, 0, sizeof(l_IO_KeyDown));
    memset(l_IO_KeyPressed, 0, sizeof(l_IO_KeyPressed));
    memset(l_IO_KeyReleased, 0, sizeof(l_IO_KeyReleased));
#endif
}

// ============================================================================
// Mouse button & wheel accessors
// ============================================================================

int IO_Button_Last_Get(int mouseDevice)
{
    if ((mouseDevice < 0) || (mouseDevice >= 10))
    {
        return 0;
    }
    return _IO_LastButton[mouseDevice];
}

int IO_Button_Current_Get(int mouseDevice)
{
    if ((mouseDevice < 0) || (mouseDevice >= 10))
    {
        return 0;
    }
    return _IO_CurrentButton[mouseDevice];
}

void IO_Button_Last_Set(int button, int mouseDevice)
{
    if ((button >= 1) && (button <= 3) && (mouseDevice >= 0) && (mouseDevice < 10))
    {
        _IO_LastButton[mouseDevice] = button;
    }
}

void IO_Button_Current_Set(int button, int mouseDevice)
{
    if ((button >= 1) && (button <= 3) && (mouseDevice >= 0) && (mouseDevice < 10))
    {
        _IO_CurrentButton[mouseDevice] = button;
    }
}

bool IO_Button_Down(int button, int mouseDevice)
{
    if ((button >= 1) && (button <= 3) && (mouseDevice >= 0) && (mouseDevice < 10))
    {
        return _IO_ButtonDown[mouseDevice][button - 1];
    }
    return false;
}

bool IO_Button_Pressed(int button, int mouseDevice)
{
    if ((button >= 1) && (button <= 3) && (mouseDevice >= 0) && (mouseDevice < 10))
    {
        return _IO_ButtonPressed[mouseDevice][button - 1];
    }
    return false;
}

bool IO_Button_Released(int button, int mouseDevice)
{
    if ((button >= 1) && (button <= 3) && (mouseDevice >= 0) && (mouseDevice < 10))
    {
        return _IO_ButtonReleased[mouseDevice][button - 1];
    }
    return false;
}

bool IO_Wheel_Up(int mouseDevice)
{
    if ((mouseDevice < 0) || (mouseDevice >= 10))
    {
        return false;
    }
    return _IO_WheelUp[mouseDevice];
}

bool IO_Wheel_Down(int mouseDevice)
{
    if ((mouseDevice < 0) || (mouseDevice >= 10))
    {
        return false;
    }
    return _IO_WheelDown[mouseDevice];
}

void IO_Button_Clear(int button, int mouseDevice)
{
    if ((button >= 1) && (button <= 3) && (mouseDevice >= 0) && (mouseDevice < 10))
    {
        int idx = button - 1;
        _IO_ButtonDown[mouseDevice][idx]     = false;
        _IO_ButtonPressed[mouseDevice][idx]  = false;
        _IO_ButtonReleased[mouseDevice][idx] = false;
#if !defined(__APPLE__)
        if (mouseDevice == 0)
        {
            l_IO_ButtonDown[idx]     = false;
            l_IO_ButtonPressed[idx]  = false;
            l_IO_ButtonReleased[idx] = false;
        }
#endif
    }
}

void IO_Button_Clear_All(int mouseDevice)
{
    if ((mouseDevice < 0) || (mouseDevice >= 10))
    {
        return;
    }

    _IO_LastButton[mouseDevice]    = 0;
    _IO_CurrentButton[mouseDevice] = 0;

#if !defined(__APPLE__)
    if (mouseDevice == 0)
    {
        l_IO_LastButton    = 0;
        l_IO_CurrentButton = 0;
    }
#endif

    for (int b = 0; b < 3; ++b)
    {
        _IO_ButtonDown[mouseDevice][b]     = false;
        _IO_ButtonPressed[mouseDevice][b]  = false;
        _IO_ButtonReleased[mouseDevice][b] = false;
#if !defined(__APPLE__)
        if (mouseDevice == 0)
        {
            l_IO_ButtonDown[b]     = false;
            l_IO_ButtonPressed[b]  = false;
            l_IO_ButtonReleased[b] = false;
        }
#endif
    }

    _IO_WheelUp[mouseDevice]   = false;
    _IO_WheelDown[mouseDevice] = false;
#if !defined(__APPLE__)
    if (mouseDevice == 0)
    {
        l_IO_WheelUp   = false;
        l_IO_WheelDown = false;
    }
#endif
}

// ============================================================================
// Key remapping
// ============================================================================

int IO_Keymap_Get(int key)
{
    if ((key >= 0) && (key <= 255))
    {
        return _IO_KeyMap[key];
    }
    return key;
}

void IO_Keymap_Set(int oldkey, int newkey)
{
    if ((oldkey >= 0) && (oldkey <= 255))
    {
        _IO_KeyMap[oldkey] = newkey;
    }
}

void IO_Keymap_Clear()
{
    for (int i = 0; i < 256; ++i)
    {
        _IO_KeyMap[i] = i;
    }
}

// ============================================================================
// INI key/button parsing & virtual key management
// ============================================================================

uint8 ValueToKey(const char* _pValue)
{
    if ((_pValue[0] == 'M') && (_pValue[1] == 'B') && (_pValue[2] == '_'))
    {
        return 0;
    }
    if ((_pValue[0] == 'V') && (_pValue[1] == 'K') && (_pValue[2] == '_'))
    {
        RValue* pConst = Code_Constant_Find_IgnoreCase(_pValue);
        if (pConst != NULL)
        {
            return (uint8)(int)pConst->val;
        }
        return 0;
    }
    if (isspace((int)_pValue[0]))
    {
        return 0;
    }
    return (uint8)_pValue[0];
}

uint8 ValueToButton(const char* _pValue)
{
    if ((_pValue[0] == 'M') && (_pValue[1] == 'B') && (_pValue[2] == '_'))
    {
        RValue* pConst = Code_Constant_Find_IgnoreCase(_pValue);
        if (pConst != NULL)
        {
            return (uint8)(int)pConst->val;
        }
    }
    return 0;
}

SVirtualKeyDef* AllocateVirtualKey()
{
    for (int i = 0; i < g_NumSoftwareKeys; ++i)
    {
        if (g_pVirtualKeys[i].flags == 0)
        {
            return &g_pVirtualKeys[i];
        }
    }
    return NULL;
}

void FreeVirtualKey(SVirtualKeyDef* _pVKey)
{
    _pVKey->flags = 0;
}

void FreeVirtualKey(int _handle)
{
    if ((_handle >= 0) && (_handle < g_NumSoftwareKeys))
    {
        g_pVirtualKeys[_handle].flags = 0;
    }
}

void DeleteAllVirtualKeys()
{
    for (int i = 0; i < g_NumSoftwareKeys; ++i)
    {
        g_pVirtualKeys[i].flags = 0;
    }
}

void VirtualKeys_Serialise(IBuffer* _buffer)
{
    _buffer->Write((int32)851);
    _buffer->Write((int32)g_NumSoftwareKeys);
    for (int i = 0; i < g_NumSoftwareKeys; ++i)
    {
        _buffer->Write((int16)g_pVirtualKeys[i].flags);
        _buffer->Write((int16)g_pVirtualKeys[i].index);
        _buffer->Write((int32)g_pVirtualKeys[i].x);
        _buffer->Write((int32)g_pVirtualKeys[i].y);
        _buffer->Write((int32)g_pVirtualKeys[i].x2);
        _buffer->Write((int32)g_pVirtualKeys[i].y2);
        _buffer->Write((int32)g_pVirtualKeys[i].w);
        _buffer->Write((int32)g_pVirtualKeys[i].h);
        _buffer->Write((int32)g_pVirtualKeys[i].u);
        _buffer->Write((int32)g_pVirtualKeys[i].v);
        _buffer->Write((int32)g_pVirtualKeys[i].key);
        _buffer->Write((int32)g_pVirtualKeys[i].button);
    }
}

bool VirtualKeys_DeSerialise(IBuffer* _buffer)
{
    int version = _buffer->ReadS32();
    if (version != 851)
    {
        return false;
    }

    g_NumSoftwareKeys = _buffer->ReadS32();
    for (int i = 0; i < g_NumSoftwareKeys; ++i)
    {
        g_pVirtualKeys[i].flags  = _buffer->ReadS16();
        g_pVirtualKeys[i].index  = _buffer->ReadS16();
        g_pVirtualKeys[i].x      = _buffer->ReadS32();
        g_pVirtualKeys[i].y      = _buffer->ReadS32();
        g_pVirtualKeys[i].x2     = _buffer->ReadS32();
        g_pVirtualKeys[i].y2     = _buffer->ReadS32();
        g_pVirtualKeys[i].w      = _buffer->ReadS32();
        g_pVirtualKeys[i].h      = _buffer->ReadS32();
        g_pVirtualKeys[i].u      = _buffer->ReadS32();
        g_pVirtualKeys[i].v      = _buffer->ReadS32();
        g_pVirtualKeys[i].key    = _buffer->ReadS32();
        g_pVirtualKeys[i].button = _buffer->ReadS32();
    }
    return true;
}

void IO_Setup(IniFile* _pIni)
{
    int numButtons = _pIni->ReadInt("IO_VIRTUAL_BUTTONS", "NUM_BUTTONS", 0);
    const char* pTex = _pIni->ReadString("IO_VIRTUAL_BUTTONS", "TEXTURE", NULL);
    g_VirtualKeyTexture = NULL;
    if (pTex != NULL)
    {
        // Note: Original binary allocates strlen(pTex) bytes before strcpy
        size_t len = strlen(pTex);
        g_VirtualKeyTexture = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
        strcpy(g_VirtualKeyTexture, pTex);
    }

    char sectionName[144];
    for (int i = 0; i < numButtons; ++i)
    {
        sprintf(sectionName, "IO_BUTTON_%d", i);
        SVirtualKeyDef* pVKey = AllocateVirtualKey();
        if (pVKey == NULL)
        {
            continue;
        }

        pVKey->x  = _pIni->ReadInt(sectionName, "X", 0);
        pVKey->y  = _pIni->ReadInt(sectionName, "Y", 0);
        pVKey->w  = _pIni->ReadInt(sectionName, "W", 0);
        pVKey->h  = _pIni->ReadInt(sectionName, "H", 0);
        pVKey->u  = _pIni->ReadInt(sectionName, "U", 0);
        pVKey->v  = _pIni->ReadInt(sectionName, "V", 0);
        pVKey->x2 = pVKey->x + pVKey->w;
        pVKey->y2 = pVKey->y + pVKey->h;

        pVKey->key = 0;
        const char* pKeyStr = _pIni->ReadString(sectionName, "KEY", NULL);
        if (pKeyStr != NULL)
        {
            pVKey->key = ValueToKey(pKeyStr);
        }

        pVKey->button = 0;
        const char* pBtnStr = _pIni->ReadString(sectionName, "BUTTON", NULL);
        if (pBtnStr != NULL)
        {
            pVKey->button = ValueToButton(pBtnStr);
        }

        pVKey->flags = VKEY_ACTIVE;
    }

    IO_SetupM(_pIni);
}

void ProcessVirtualKeys()
{
    if (g_pVirtualKeys == NULL)
    {
        return;
    }

    int left = 0, top = 0, right = 0, bottom = 0;
    Get_FullScreenOffset(left, top, right, bottom);

    float m00 = g_ScreenToGUITransform.m[0];
    float m10 = g_ScreenToGUITransform.m[4];
    float m30 = g_ScreenToGUITransform.m[12];
    float m01 = g_ScreenToGUITransform.m[1];
    float m11 = g_ScreenToGUITransform.m[5];
    float m31 = g_ScreenToGUITransform.m[13];

    unsigned int currKeys = 0;
    for (int i = 0; i < MAX_INPUT_EVENTS; ++i)
    {
        SInputEventList* pEvt = &g_InputEvents[i];
        if (pEvt->Flags < 0)
        {
            unsigned int bit = 1;
            for (int k = 0; k < g_NumSoftwareKeys; ++k)
            {
                SVirtualKeyDef* pVKey = &g_pVirtualKeys[k];
                if ((pVKey->flags & VKEY_ACTIVE) != 0)
                {
                    float fx = (float)pEvt->x;
                    float fy = (float)pEvt->y;
                    int gx = (int)((fx * m00) + (fy * m10) + m30);
                    if ((gx >= pVKey->x) && (gx < pVKey->x2))
                    {
                        int gy = (int)((fx * m01) + (fy * m11) + m31);
                        if ((gy >= pVKey->y) && (gy < pVKey->y2))
                        {
                            currKeys |= bit;
                        }
                    }
                }
                bit <<= 1;
            }
            pEvt->Flags = 0;
        }
    }

    unsigned int diff = currKeys ^ g_LastVirtualKeys;
    unsigned int bit  = 1;
    for (int k = 0; k < g_NumSoftwareKeys; ++k)
    {
        SVirtualKeyDef* pVKey = &g_pVirtualKeys[k];
        if ((pVKey->flags & VKEY_ACTIVE) != 0)
        {
            bool isDown  = (currKeys & bit) != 0;
            bool changed = (diff & bit) != 0;

            bool pressed  = isDown && changed;
            bool held     = isDown && !changed;
            bool released = !isDown && changed;

            if (pVKey->key != 0)
            {
                _IO_KeyPressed[pVKey->key]  |= pressed;
                _IO_KeyDown[pVKey->key]     |= held;
                _IO_KeyReleased[pVKey->key] |= released;
            }
            else
            {
                int btnIdx = pVKey->button - 1;
                _IO_ButtonPressed[0][btnIdx]  |= pressed;
                _IO_ButtonDown[0][btnIdx]     |= held;
                _IO_ButtonReleased[0][btnIdx] |= released;
            }
        }
        bit <<= 1;
    }

    g_LastVirtualKeys = currKeys;
}

void IO_Render()
{
    if (g_NumSoftwareKeys <= 0)
    {
        return;
    }

    int visibleCount = 0;
    for (int i = 0; i < g_NumSoftwareKeys; ++i)
    {
        if ((g_pVirtualKeys[i].flags & VKEY_SHOWN) != 0)
        {
            ++visibleCount;
        }
    }

    if (visibleCount == 0)
    {
        return;
    }

    int guiW = (g_GUI_Width != -1) ? g_GUI_Width : g_DeviceWidth;
    int guiH = (g_GUI_Height != -1) ? g_GUI_Height : g_DeviceHeight;

    GraphicsPerf::BeginDebugDraw();
    SIOVirtualKeyVert* pVert = (SIOVirtualKeyVert*)Graphics::AllocVerts(
        ePrimType_TRILIST,
        NULL,
        sizeof(SIOVirtualKeyVert),
        visibleCount * 6);

    int left = 0, top = 0, right = 0, bottom = 0;
    Get_FullScreenOffset(left, top, right, bottom);

    float fGuiW = (float)guiW;
    float fGuiH = (float)guiH;

    for (int i = 0; i < g_NumSoftwareKeys; ++i)
    {
        SVirtualKeyDef* pVKey = &g_pVirtualKeys[i];
        if ((pVKey->flags & VKEY_SHOWN) != 0)
        {
            float spanX = (float)(g_DeviceWidth - (2 * left));
            float spanY = (float)(g_DeviceHeight - (2 * top));

            float x1 = (((float)pVKey->x / fGuiW) * spanX) + (float)left;
            float x2 = (((float)pVKey->x2 / fGuiW) * spanX) + (float)left;
            float y1 = (((float)pVKey->y / fGuiH) * spanY) + (float)top;
            float y2 = (((float)pVKey->y2 / fGuiH) * spanY) + (float)top;

            pVert[0].u = 0.0f; pVert[0].v = 0.0f; pVert[0].col = 0xFFFFFFFFu; pVert[0].x = x1; pVert[0].y = y1; pVert[0].z = 0.5f;
            pVert[1].u = 0.0f; pVert[1].v = 0.0f; pVert[1].col = 0xFFFFFFFFu; pVert[1].x = x2; pVert[1].y = y1; pVert[1].z = 0.5f;
            pVert[2].u = 0.0f; pVert[2].v = 0.0f; pVert[2].col = 0xFFFFFFFFu; pVert[2].x = x2; pVert[2].y = y2; pVert[2].z = 0.5f;

            pVert[3].u = 0.0f; pVert[3].v = 0.0f; pVert[3].col = 0xFFFFFFFFu; pVert[3].x = x2; pVert[3].y = y2; pVert[3].z = 0.5f;
            pVert[4].u = 0.0f; pVert[4].v = 0.0f; pVert[4].col = 0xFFFFFFFFu; pVert[4].x = x1; pVert[4].y = y2; pVert[4].z = 0.5f;
            pVert[5].u = 0.0f; pVert[5].v = 0.0f; pVert[5].col = 0xFFFFFFFFu; pVert[5].x = x1; pVert[5].y = y1; pVert[5].z = 0.5f;

            pVert += 6;
        }
    }

    GraphicsPerf::EndDebugDraw();
}
