// ============================================================================
// Files/Function/Win32/Function_InteractionM.cpp
// Win32 keyboard, mouse button, legacy joystick, wait, and common file dialog
// (GetOpenFileNameW / GetSaveFileNameW) GML platform implementations.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <commdlg.h>

#ifdef GetCurrentDirectory
#undef GetCurrentDirectory
#endif
#ifdef SetCurrentDirectory
#undef SetCurrentDirectory
#endif
#ifdef GetOpenFileName
#undef GetOpenFileName
#endif
#ifdef GetSaveFileName
#undef GetSaveFileName
#endif

#include <malloc.h>
#include <string.h>

#include "Platform/common.h"
#include "GameMaker.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/IO/IO_Main.h"

extern HINSTANCE g_hInstance;

// ============================================================================
// File dialog buffers
// ============================================================================

char    g_filenameOpenSave[MAX_PATH];
wchar_t g_filenameCustomFilterW[520];
wchar_t g_filenameOpenSaveW[MAX_PATH];

// ============================================================================
// Keyboard functions
// ============================================================================

void F_KeyboardGetNumlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (GetKeyState(VK_NUMLOCK) > 0) ? 1.0 : 0.0;
}

void F_KeyboardSetNumlock(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    bool wantOn = YYGetBool(arg, 0);
    bool isOn   = (GetKeyState(VK_NUMLOCK) > 0);
    if (isOn != wantOn)
    {
        keybd_event(VK_NUMLOCK, 0, 0, 0);
        keybd_event(VK_NUMLOCK, 0, KEYEVENTF_KEYUP, 0);
    }
}

void F_KeyboardKeyPress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    BYTE key = (BYTE)YYGetInt32(arg, 0);
    keybd_event(key, 0, 0, 0);
}

void F_KeyboardKeyRelease(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    BYTE key = (BYTE)YYGetInt32(arg, 0);
    keybd_event(key, 0, KEYEVENTF_KEYUP, 0);
}

void F_CheckKeyDirect(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int key     = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = (GetAsyncKeyState(key) < 0) ? 1.0 : 0.0;
}

void F_KeyboardVirtualShow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_KeyboardVirtualHide(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_KeyboardVirtualGetStatus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

void F_KeyboardVirtualGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
}

// ============================================================================
// Mouse button checks
// ============================================================================

void F_CheckMouseButton_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (button == -1)
    {
        Result.val = 0.0;
        for (int i = 1; i <= 3; ++i)
        {
            if (IO_Button_Down(i, device))
            {
                Result.val = 1.0;
            }
        }
    }
    else if (button == 0)
    {
        Result.val = 1.0;
        for (int i = 1; i <= 3; ++i)
        {
            if (IO_Button_Down(i, device))
            {
                Result.val = 0.0;
            }
        }
    }
    else
    {
        switch (button)
        {
            case 1:
                Result.val = IO_Button_Down(1, device) ? 1.0 : 0.0;
                break;
            case 2:
                Result.val = IO_Button_Down(2, device) ? 1.0 : 0.0;
                break;
            case 3:
                Result.val = IO_Button_Down(3, device) ? 1.0 : 0.0;
                break;
            default:
                break;
        }
    }
}

void F_CheckMouseButtonPressed_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (button == -1)
    {
        Result.val = 0.0;
        for (int i = 1; i <= 3; ++i)
        {
            if (IO_Button_Pressed(i, device))
            {
                Result.val = 1.0;
            }
        }
    }
    else if (button == 0)
    {
        Result.val = 1.0;
        for (int i = 1; i <= 3; ++i)
        {
            if (IO_Button_Pressed(i, device))
            {
                Result.val = 0.0;
            }
        }
    }
    else
    {
        switch (button)
        {
            case 1:
                Result.val = IO_Button_Pressed(1, device) ? 1.0 : 0.0;
                break;
            case 2:
                Result.val = IO_Button_Pressed(2, device) ? 1.0 : 0.0;
                break;
            case 3:
                Result.val = IO_Button_Pressed(3, device) ? 1.0 : 0.0;
                break;
            default:
                break;
        }
    }
}

void F_CheckMouseButtonReleased_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (button == -1)
    {
        Result.val = 0.0;
        for (int i = 1; i <= 3; ++i)
        {
            if (IO_Button_Released(i, device))
            {
                Result.val = 1.0;
            }
        }
    }
    else if (button == 0)
    {
        Result.val = 1.0;
        for (int i = 1; i <= 3; ++i)
        {
            if (IO_Button_Released(i, device))
            {
                Result.val = 0.0;
            }
        }
    }
    else
    {
        switch (button)
        {
            case 1:
                Result.val = IO_Button_Released(1, device) ? 1.0 : 0.0;
                break;
            case 2:
                Result.val = IO_Button_Released(2, device) ? 1.0 : 0.0;
                break;
            case 3:
                Result.val = IO_Button_Released(3, device) ? 1.0 : 0.0;
                break;
            default:
                break;
        }
    }
}

void F_CheckMouseButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 0);
    F_CheckMouseButton_Common(Result, selfinst, otherinst, button, 0);
}

void F_CheckMouseButtonPressed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 0);
    F_CheckMouseButtonPressed_Common(Result, selfinst, otherinst, button, 0);
}

void F_CheckMouseButtonReleased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 0);
    F_CheckMouseButtonReleased_Common(Result, selfinst, otherinst, button, 0);
}

// ============================================================================
// Legacy Win32 multimedia joystick functions
// ============================================================================

void F_JoystickExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYINFO joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    int joyId   = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = (joyGetPos((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) == JOYERR_NOERROR) ? 1.0 : 0.0;
}

int YYGML_joystick_direction(int _joystick)
{
    JOYINFO joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    if (joyGetPos((_joystick == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) != JOYERR_NOERROR)
    {
        return VK_NUMPAD5;
    }

    int dir = 0;
    if (joyinfo.wYpos < 20000)
    {
        dir = 6;
    }
    else if (joyinfo.wYpos > 44000)
    {
        dir = 0;
    }
    else
    {
        dir = 3;
    }

    if (joyinfo.wXpos < 20000)
    {
        return dir + 97;
    }
    else if (joyinfo.wXpos <= 44000)
    {
        return dir + 98;
    }
    else
    {
        return dir + 99;
    }
}

void F_JoystickDirection(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int joyId   = YYGetInt32(arg, 0);
    Result.val  = (double)YYGML_joystick_direction(joyId);
}

void F_JoystickName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYCAPSA joycaps;
    memset(&joycaps, 0, sizeof(joycaps));
    int joyId         = YYGetInt32(arg, 0);
    Result.kind       = VALUE_STRING;
    Result.pRefString = NULL;
    if (joyGetDevCapsA((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joycaps, sizeof(joycaps)) == JOYERR_NOERROR)
    {
        YYCreateString(&Result, joycaps.szPname);
    }
}

void F_JoystickAxes(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYCAPSA joycaps;
    memset(&joycaps, 0, sizeof(joycaps));
    int joyId   = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (joyGetDevCapsA((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joycaps, sizeof(joycaps)) == JOYERR_NOERROR)
    {
        Result.val = (double)joycaps.wNumAxes;
    }
}

void F_JoystickButtons(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYCAPSA joycaps;
    memset(&joycaps, 0, sizeof(joycaps));
    int joyId   = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (joyGetDevCapsA((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joycaps, sizeof(joycaps)) == JOYERR_NOERROR)
    {
        Result.val = (double)joycaps.wNumButtons;
    }
}

void F_JoystickHasPov(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYCAPSA joycaps;
    memset(&joycaps, 0, sizeof(joycaps));
    int joyId   = YYGetInt32(arg, 0);
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (joyGetDevCapsA((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joycaps, sizeof(joycaps)) == JOYERR_NOERROR)
    {
        Result.val = (joycaps.wCaps != 0) ? 1.0 : 0.0;
    }
}

void F_JoystickCheckButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYINFOEX joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    int joyId       = YYGetInt32(arg, 0);
    Result.kind     = VALUE_REAL;
    Result.val      = 0.0;
    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNBUTTONS;

    if (joyGetPosEx((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
    {
        int button = YYGetInt32(arg, 1);
        if (button >= 1 && button <= 32)
        {
            Result.val = ((joyinfo.dwButtons & (1u << (button - 1))) != 0) ? 1.0 : 0.0;
        }
    }
}

bool YYGML_joystick_check_button(int _joystick, int _button)
{
    JOYINFOEX joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNBUTTONS;

    if (joyGetPosEx((_joystick == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) != JOYERR_NOERROR)
    {
        return false;
    }

    if (_button >= 1 && _button <= 32)
    {
        return (joyinfo.dwButtons & (1u << (_button - 1))) != 0;
    }

    return false;
}

void F_JoystickXpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYINFOEX joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    int joyId       = YYGetInt32(arg, 0);
    Result.kind     = VALUE_REAL;
    Result.val      = 0.0;
    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNX;
    if (joyGetPosEx((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
    {
        Result.val = ((float)(int)joyinfo.dwXpos / 32767.0) - 1.0;
    }
}

void F_JoystickYpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYINFOEX joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    int joyId       = YYGetInt32(arg, 0);
    Result.kind     = VALUE_REAL;
    Result.val      = 0.0;
    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNY;
    if (joyGetPosEx((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
    {
        Result.val = ((float)(int)joyinfo.dwYpos / 32767.0) - 1.0;
    }
}

void F_JoystickZpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYINFOEX joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    int joyId       = YYGetInt32(arg, 0);
    Result.kind     = VALUE_REAL;
    Result.val      = 0.0;
    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNZ;
    if (joyGetPosEx((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
    {
        Result.val = ((float)(int)joyinfo.dwZpos / 32767.0) - 1.0;
    }
}

void F_JoystickRpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYINFOEX joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    int joyId       = YYGetInt32(arg, 0);
    Result.kind     = VALUE_REAL;
    Result.val      = 0.0;
    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNR;
    if (joyGetPosEx((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
    {
        Result.val = ((float)(int)joyinfo.dwRpos / 32767.0) - 1.0;
    }
}

void F_JoystickUpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYINFOEX joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    int joyId       = YYGetInt32(arg, 0);
    Result.kind     = VALUE_REAL;
    Result.val      = 0.0;
    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNU;
    if (joyGetPosEx((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
    {
        Result.val = ((float)(int)joyinfo.dwUpos / 32767.0) - 1.0;
    }
}

void F_JoystickVpos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYINFOEX joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    int joyId       = YYGetInt32(arg, 0);
    Result.kind     = VALUE_REAL;
    Result.val      = 0.0;
    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNV;
    if (joyGetPosEx((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
    {
        Result.val = ((float)(int)joyinfo.dwVpos / 32767.0) - 1.0;
    }
}

void F_JoystickPov(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    JOYINFOEX joyinfo;
    memset(&joyinfo, 0, sizeof(joyinfo));
    int joyId       = YYGetInt32(arg, 0);
    Result.kind     = VALUE_REAL;
    Result.val      = -1.0;
    joyinfo.dwSize  = sizeof(JOYINFOEX);
    joyinfo.dwFlags = JOY_RETURNV;
    if (joyGetPosEx((joyId == 2) ? JOYSTICKID2 : JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
    {
        double pov = (double)joyinfo.dwPOV / 100.0;
        Result.val = pov;
        if (pov > 360.0)
        {
            Result.val = -1.0;
        }
    }
}

// ============================================================================
// Wait helpers
// ============================================================================

void F_KeyboardWait(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    IO_Key_Last_Set(0);
    ProcessMessages();
    while (IO_Key_Last_Get() == 0)
    {
        Sleep(50);
        ProcessMessages();
    }
}

void F_MouseWait(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    IO_Button_Last_Set(0, 0);
    ProcessMessages();
    while (IO_Button_Last_Get(0) == 0)
    {
        Sleep(50);
        ProcessMessages();
    }
}

// ============================================================================
// Native Win32 common file open / save dialogs
// ============================================================================

char* YYGetOpenFileName(char* _filter, char* _filename, char* _directory, char* _title)
{
    memset(g_filenameOpenSave, 0, sizeof(g_filenameOpenSave));
    if (_filename != NULL)
    {
        size_t copyLen = strlen(_filename) + 1;
        if (copyLen > sizeof(g_filenameOpenSave))
        {
            copyLen = sizeof(g_filenameOpenSave);
        }
        strncpy(g_filenameOpenSave, _filename, copyLen);
    }

    DWORD curDirLen = GetCurrentDirectoryA(0, NULL);
    char* currDir = (char*)_alloca((size_t)curDirLen + 1);
    GetCurrentDirectoryA(curDirLen, currDir);

    static const char kEmptyFilter[] = "\0|";
    const char* pFilterSrc = (_filter != NULL) ? _filter : kEmptyFilter;
    wchar_t* pFilterW = (wchar_t*)_alloca(sizeof(wchar_t) * strlen(pFilterSrc) + 8);
    if (pFilterW != NULL)
    {
        int len = MultiByteToWideChar(CP_UTF8, 0, pFilterSrc, -1, NULL, 0);
        MultiByteToWideChar(CP_UTF8, 0, pFilterSrc, -1, pFilterW, len);
        wchar_t* p = pFilterW;
        for (; *p != L'\0'; ++p)
        {
            if (*p == L'|')
            {
                *p = L'\0';
            }
        }
        p[1] = L'\0';
        p[2] = L'\0';
    }

    wchar_t* pTitle = NULL;
    if (_title != NULL)
    {
        int len = MultiByteToWideChar(CP_UTF8, 0, _title, -1, NULL, 0);
        pTitle = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)len + 2);
        MultiByteToWideChar(CP_UTF8, 0, _title, -1, pTitle, len);
    }

    wchar_t* pDir = NULL;
    if (_directory != NULL)
    {
        int len = MultiByteToWideChar(CP_UTF8, 0, _directory, -1, NULL, 0);
        pDir = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)len + 2);
        MultiByteToWideChar(CP_UTF8, 0, _directory, -1, pDir, len);
    }

    MultiByteToWideChar(CP_UTF8, 0, g_filenameOpenSave, -1, g_filenameOpenSaveW, (int)strlen(g_filenameOpenSave) + 1);

    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize     = sizeof(OPENFILENAMEW);
    ofn.hwndOwner       = NULL;
    ofn.hInstance       = g_hInstance;
    ofn.lpstrFilter     = pFilterW;
    ofn.lpstrFile       = g_filenameOpenSaveW;
    ofn.nMaxFile        = MAX_PATH;
    ofn.lpstrInitialDir = pDir;
    ofn.lpstrTitle      = pTitle;
    ofn.Flags           = OFN_FILEMUSTEXIST;

    char* pResult = NULL;
    if (GetOpenFileNameW(&ofn))
    {
        int utf8Len = WideCharToMultiByte(CP_UTF8, 0, g_filenameOpenSaveW, -1, NULL, 0, NULL, NULL);
        WideCharToMultiByte(CP_UTF8, 0, g_filenameOpenSaveW, -1, g_filenameOpenSave, utf8Len, NULL, NULL);
        pResult = g_filenameOpenSave;
    }

    SetCurrentDirectoryA(currDir);
    return pResult;
}

char* YYGetSaveFileName(char* _filter, char* _filename, char* _directory, char* _title)
{
    memset(g_filenameOpenSave, 0, sizeof(g_filenameOpenSave));
    if (_filename != NULL)
    {
        size_t copyLen = strlen(_filename) + 1;
        if (copyLen > sizeof(g_filenameOpenSave))
        {
            copyLen = sizeof(g_filenameOpenSave);
        }
        strncpy(g_filenameOpenSave, _filename, copyLen);
    }

    DWORD curDirLen = GetCurrentDirectoryA(0, NULL);
    char* currDir = (char*)_alloca((size_t)curDirLen + 1);
    GetCurrentDirectoryA(curDirLen, currDir);

    wchar_t* filter = NULL;
    if (_filter != NULL)
    {
        filter = (wchar_t*)_alloca(sizeof(wchar_t) * strlen(_filter) + 8);
    }

    const wchar_t* pDefExt = NULL;
    if (filter != NULL)
    {
        int len = MultiByteToWideChar(CP_UTF8, 0, _filter, -1, NULL, 0);
        MultiByteToWideChar(CP_UTF8, 0, _filter, -1, filter, len);

        bool afterPipe = false;
        wchar_t* p = filter;
        while (*p != L'\0')
        {
            if (*p == L'|')
            {
                afterPipe = true;
                *p = L'\0';
            }
            if (afterPipe && pDefExt == NULL && *p == L'.')
            {
                pDefExt = p + 1;
            }
            ++p;
        }
        p[1] = L'\0';
        p[2] = L'\0';
    }

    wchar_t* pTitle = NULL;
    if (_title != NULL)
    {
        int len = MultiByteToWideChar(CP_UTF8, 0, _title, -1, NULL, 0);
        pTitle = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)len + 2);
        MultiByteToWideChar(CP_UTF8, 0, _title, -1, pTitle, len);
    }

    wchar_t* pDir = NULL;
    if (_directory != NULL)
    {
        int len = MultiByteToWideChar(CP_UTF8, 0, _directory, -1, NULL, 0);
        pDir = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)len + 2);
        MultiByteToWideChar(CP_UTF8, 0, _directory, -1, pDir, len);
    }

    MultiByteToWideChar(CP_UTF8, 0, g_filenameOpenSave, -1, g_filenameOpenSaveW, (int)strlen(g_filenameOpenSave) + 1);

    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize       = sizeof(OPENFILENAMEW);
    ofn.hwndOwner         = NULL;
    ofn.hInstance         = g_hInstance;
    ofn.lpstrFilter       = filter;
    ofn.lpstrCustomFilter = g_filenameCustomFilterW;
    ofn.nMaxCustFilter    = 520;
    ofn.nFilterIndex      = 0;
    ofn.lpstrFile         = g_filenameOpenSaveW;
    ofn.nMaxFile          = MAX_PATH;
    ofn.lpstrInitialDir   = pDir;
    ofn.lpstrTitle        = pTitle;
    ofn.lpstrDefExt       = pDefExt;
    ofn.Flags             = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_PATHMUSTEXIST | OFN_EXPLORER;

    char* pResult = NULL;
    if (GetSaveFileNameW(&ofn))
    {
        int utf8Len = WideCharToMultiByte(CP_UTF8, 0, g_filenameOpenSaveW, -1, NULL, 0, NULL, NULL);
        WideCharToMultiByte(CP_UTF8, 0, g_filenameOpenSaveW, -1, g_filenameOpenSave, utf8Len, NULL, NULL);
        pResult = g_filenameOpenSave;
    }

    SetCurrentDirectoryA(currDir);
    return pResult;
}
