// ============================================================================
// Files/IO/Mac/GamepadM.cpp
// macOS gamepad driver loader (libYoYoGamepad.dylib) with fallback to
// Apple GameController.framework MFi gamepad support (IOSGamepad).
// ============================================================================

#include <alloca.h>
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <stdint.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/IO/Gamepad_Class.h"
#include "Files/IO/Mac/IOSGamepad.h"

// ============================================================================
// Dynamic library function pointers and module state
// ============================================================================

typedef void TVoidFuncNoArgs();
typedef int  TIntFuncTwoIntArgs(int, int);

TVoidFuncNoArgs*    YoYoGamepadInitM            = NULL;
TVoidFuncNoArgs*    YoYoGamepadQuitM            = NULL;
TVoidFuncNoArgs*    YoYoGamepadUpdateM          = NULL;
TIntFuncTwoIntArgs* YoYoTranslateGamepadButtonM = NULL;
TIntFuncTwoIntArgs* YoYoTranslateGamepadAxisM   = NULL;

static bool s_usingDylibForPads = false;

// ============================================================================
// Platform gamepad entry points
// ============================================================================

void GamepadInitM()
{
    uint32_t bufSize = 0;
    _NSGetExecutablePath(NULL, &bufSize);

    char* pPath = (char*)alloca(bufSize + 128);
    _NSGetExecutablePath(pPath, &bufSize);

    char* pSlash = strrchr(pPath, '/');
    if (pSlash != NULL)
    {
        *pSlash = '\0';
    }
    strcat(pPath, "/../Frameworks/libYoYoGamepad.dylib");

    void* handle = dlopen(pPath, RTLD_LAZY);
    if (handle != NULL)
    {
        TVoidFuncNoArgs* pEnumerate = (TVoidFuncNoArgs*)dlsym(handle, "EnumerateGamepads");
        if (pEnumerate != NULL)
        {
            pEnumerate();
        }

        YoYoGamepadInitM            = (TVoidFuncNoArgs*)dlsym(handle, "YoYoGamepadInitM");
        YoYoGamepadQuitM            = (TVoidFuncNoArgs*)dlsym(handle, "YoYoGamepadQuitM");
        YoYoGamepadUpdateM          = (TVoidFuncNoArgs*)dlsym(handle, "YoYoGamepadUpdateM");
        YoYoTranslateGamepadButtonM = (TIntFuncTwoIntArgs*)dlsym(handle, "YoYoTranslateGamepadButtonM");
        YoYoTranslateGamepadAxisM   = (TIntFuncTwoIntArgs*)dlsym(handle, "YoYoTranslateGamepadAxisM");

        if (YoYoGamepadInitM != NULL)
        {
            YoYoGamepadInitM();
        }
        rel_csol.Output("libYoYoGamepad.dylib found at path %s\n", pPath);
    }
    else
    {
        char* pErr = dlerror();
        if (pErr != NULL)
        {
            rel_csol.Output("Unable to find libYoYoGamepad.dylib at path %s. Error %s\n", pPath, pErr);
        }
        else
        {
            rel_csol.Output("Unable to find libYoYoGamepad.dylib at path %s. No dlerror \n", pPath);
        }

        s_usingDylibForPads = true;
        GMGamePad::SetGamePadCount(4);
        rel_csol.Output("GamepadInitM");

        GMGamePad** ppPads = GMGamePad::GamePads();
        for (int i = 0; i < 4; ++i)
        {
            ppPads[i] = new GMGamePad(eButton_Max, eAxis_Max);
            ppPads[i]->SetConnected(false);
        }
    }
}

void GamepadReportFailureM()
{
}

void GamepadQuitM()
{
    if (YoYoGamepadQuitM != NULL && !s_usingDylibForPads)
    {
        YoYoGamepadQuitM();
        return;
    }

    int count = GMGamePad::GamePadCount();
    for (int i = 0; i < count; ++i)
    {
        GMGamePad* pPad = GMGamePad::GamePads()[i];
        if (pPad != NULL)
        {
            delete pPad;
        }
    }
    GMGamePad::SetGamePadCount(0);
    rel_csol.Output("GamepadQuitM\n");
}

void GamepadUpdateM()
{
    if (s_usingDylibForPads)
    {
        UpdateIOSControllers();
    }
    else if (YoYoGamepadUpdateM != NULL)
    {
        YoYoGamepadUpdateM();
    }
}

bool GamepadSupportedM()
{
    return true;
}

int TranslateGamepadButtonM(int _deviceIndex, int _buttonIndex)
{
    if (!s_usingDylibForPads)
    {
        return YoYoTranslateGamepadButtonM(_deviceIndex, _buttonIndex);
    }

    if (_buttonIndex >= 0x8000)
    {
        return TranslateIOSGamepadButton(_deviceIndex, _buttonIndex);
    }
    return _buttonIndex;
}

int TranslateGamepadAxisM(int _deviceIndex, int _axisIndex)
{
    if (!s_usingDylibForPads)
    {
        return YoYoTranslateGamepadAxisM(_deviceIndex, _axisIndex);
    }

    if (_axisIndex >= 0x8000)
    {
        return TranslateIOSGamepadAxis(_deviceIndex, _axisIndex);
    }
    return _axisIndex;
}
