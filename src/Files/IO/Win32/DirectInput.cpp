// ============================================================================
// Files/IO/Win32/DirectInput.cpp
// Win32 DirectInput 8 dynamic loader, Raw Input XInput-filtering, device and
// axis enumeration, polling, hat decoding, and SDL2 database mapping updates.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif

#include <windows.h>
#include <dinput.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/Gamepad_Class.h"
#include "Files/IO/Win32/DirectInput.h"

// External globals owned by GameMaker / Win32 platform layer
extern bool      g_NoDirectInput;
extern void*     g_pMainWindow;
extern HINSTANCE g_hInstance;

// ============================================================================
// DirectInput object descriptor & device structures (sizeof(DIDevice) == 3464)
// ============================================================================

enum eDevObjectType
{
    eDevObj_Button = 0,
    eDevObj_Axis   = 1,
    eDevObj_Hat    = 2,
};

struct DevObject
{
    /* +0x0000 */ DWORD          ofs;
    /* +0x0004 */ eDevObjectType type;
    /* +0x0008 */ uint8          num;
};

YY_LAYOUT_ASSERT(sizeof(DevObject) == 12, "DevObject size mismatch");

struct DIDevice
{
    /* +0x0000 */ DIDevice*             pNext;
    /* +0x0004 */ GUID                  guid;
    /* +0x0014 */ GUID                  guidProduct;
    /* +0x0024 */ IDirectInputDevice8W* pDevice;
    /* +0x0028 */ DIDEVCAPS             capabilities;
    /* +0x0054 */ DIJOYSTATE2           joystate;
    /* +0x0164 */ const char*           pszInstanceName;
    /* +0x0168 */ const char*           pszProductName;
    /* +0x016c */ GMGamePad*            pGMDevice;
    /* +0x0170 */ SGamepadMapping*      pMapping;
    /* +0x0174 */ int                   nButtons;
    /* +0x0178 */ int                   nHats;
    /* +0x017c */ int                   nAxes;
    /* +0x0180 */ DevObject             devObjects[256];
    /* +0x0d80 */ int                   numDevObjects;
    /* +0x0d84 */ int                   numSliders;

    DIDevice();
};

YY_LAYOUT_ASSERT(sizeof(DIDevice) == 0xd88,                           "DIDevice size mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, pNext)           == 0x0000,       "DIDevice::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, guid)            == 0x0004,       "DIDevice::guid offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, guidProduct)     == 0x0014,       "DIDevice::guidProduct offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, pDevice)         == 0x0024,       "DIDevice::pDevice offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, capabilities)    == 0x0028,       "DIDevice::capabilities offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, joystate)        == 0x0054,       "DIDevice::joystate offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, pszInstanceName) == 0x0164,       "DIDevice::pszInstanceName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, pszProductName)  == 0x0168,       "DIDevice::pszProductName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, pGMDevice)       == 0x016c,       "DIDevice::pGMDevice offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, pMapping)        == 0x0170,       "DIDevice::pMapping offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, nButtons)        == 0x0174,       "DIDevice::nButtons offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, nHats)           == 0x0178,       "DIDevice::nHats offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, nAxes)           == 0x017c,       "DIDevice::nAxes offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, devObjects)      == 0x0180,       "DIDevice::devObjects offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, numDevObjects)   == 0x0d80,       "DIDevice::numDevObjects offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DIDevice, numSliders)      == 0x0d84,       "DIDevice::numSliders offset mismatch");

// ============================================================================
// Built-in DIJOYSTATE2 data format (avoids static link dependency on dinput8.lib)
// ============================================================================

#define YY_DI_AXIS_FMT   (DIDFT_OPTIONAL | DIDFT_AXIS   | DIDFT_ANYINSTANCE)
#define YY_DI_POV_FMT    (DIDFT_OPTIONAL | DIDFT_POV    | DIDFT_ANYINSTANCE)
#define YY_DI_BUTTON_FMT (DIDFT_OPTIONAL | DIDFT_BUTTON | DIDFT_ANYINSTANCE)

#define YY_DI_BTN_ENTRY(n) { NULL, (DWORD)(offsetof(DIJOYSTATE2, rgbButtons) + (n)), YY_DI_BUTTON_FMT, 0 }
#define YY_DI_BTN_ROW(b) \
    YY_DI_BTN_ENTRY((b) + 0), YY_DI_BTN_ENTRY((b) + 1), YY_DI_BTN_ENTRY((b) + 2), YY_DI_BTN_ENTRY((b) + 3), \
    YY_DI_BTN_ENTRY((b) + 4), YY_DI_BTN_ENTRY((b) + 5), YY_DI_BTN_ENTRY((b) + 6), YY_DI_BTN_ENTRY((b) + 7)

static DIOBJECTDATAFORMAT dfDIJoystick2[] =
{
    { &GUID_XAxis,  (DWORD)offsetof(DIJOYSTATE2, lX),            YY_DI_AXIS_FMT, 0 },
    { &GUID_YAxis,  (DWORD)offsetof(DIJOYSTATE2, lY),            YY_DI_AXIS_FMT, 0 },
    { &GUID_ZAxis,  (DWORD)offsetof(DIJOYSTATE2, lZ),            YY_DI_AXIS_FMT, 0 },
    { &GUID_RxAxis, (DWORD)offsetof(DIJOYSTATE2, lRx),           YY_DI_AXIS_FMT, 0 },
    { &GUID_RyAxis, (DWORD)offsetof(DIJOYSTATE2, lRy),           YY_DI_AXIS_FMT, 0 },
    { &GUID_RzAxis, (DWORD)offsetof(DIJOYSTATE2, lRz),           YY_DI_AXIS_FMT, 0 },
    { &GUID_Slider, (DWORD)offsetof(DIJOYSTATE2, rglSlider[0]),  YY_DI_AXIS_FMT, 0 },
    { &GUID_Slider, (DWORD)offsetof(DIJOYSTATE2, rglSlider[1]),  YY_DI_AXIS_FMT, 0 },
    { &GUID_POV,    (DWORD)offsetof(DIJOYSTATE2, rgdwPOV[0]),    YY_DI_POV_FMT,  0 },
    { &GUID_POV,    (DWORD)offsetof(DIJOYSTATE2, rgdwPOV[1]),    YY_DI_POV_FMT,  0 },
    { &GUID_POV,    (DWORD)offsetof(DIJOYSTATE2, rgdwPOV[2]),    YY_DI_POV_FMT,  0 },
    { &GUID_POV,    (DWORD)offsetof(DIJOYSTATE2, rgdwPOV[3]),    YY_DI_POV_FMT,  0 },
    YY_DI_BTN_ROW(0),   YY_DI_BTN_ROW(8),   YY_DI_BTN_ROW(16),  YY_DI_BTN_ROW(24),
    YY_DI_BTN_ROW(32),  YY_DI_BTN_ROW(40),  YY_DI_BTN_ROW(48),  YY_DI_BTN_ROW(56),
    YY_DI_BTN_ROW(64),  YY_DI_BTN_ROW(72),  YY_DI_BTN_ROW(80),  YY_DI_BTN_ROW(88),
    YY_DI_BTN_ROW(96),  YY_DI_BTN_ROW(104), YY_DI_BTN_ROW(112), YY_DI_BTN_ROW(120),
    { &GUID_XAxis,  (DWORD)offsetof(DIJOYSTATE2, lVX),           YY_DI_AXIS_FMT, 0 },
    { &GUID_YAxis,  (DWORD)offsetof(DIJOYSTATE2, lVY),           YY_DI_AXIS_FMT, 0 },
    { &GUID_ZAxis,  (DWORD)offsetof(DIJOYSTATE2, lVZ),           YY_DI_AXIS_FMT, 0 },
    { &GUID_RxAxis, (DWORD)offsetof(DIJOYSTATE2, lVRx),          YY_DI_AXIS_FMT, 0 },
    { &GUID_RyAxis, (DWORD)offsetof(DIJOYSTATE2, lVRy),          YY_DI_AXIS_FMT, 0 },
    { &GUID_RzAxis, (DWORD)offsetof(DIJOYSTATE2, lVRz),          YY_DI_AXIS_FMT, 0 },
    { &GUID_Slider, (DWORD)offsetof(DIJOYSTATE2, rglVSlider[0]), YY_DI_AXIS_FMT, 0 },
    { &GUID_Slider, (DWORD)offsetof(DIJOYSTATE2, rglVSlider[1]), YY_DI_AXIS_FMT, 0 },
    { &GUID_XAxis,  (DWORD)offsetof(DIJOYSTATE2, lAX),           YY_DI_AXIS_FMT, 0 },
    { &GUID_YAxis,  (DWORD)offsetof(DIJOYSTATE2, lAY),           YY_DI_AXIS_FMT, 0 },
    { &GUID_ZAxis,  (DWORD)offsetof(DIJOYSTATE2, lAZ),           YY_DI_AXIS_FMT, 0 },
    { &GUID_RxAxis, (DWORD)offsetof(DIJOYSTATE2, lARx),          YY_DI_AXIS_FMT, 0 },
    { &GUID_RyAxis, (DWORD)offsetof(DIJOYSTATE2, lARy),          YY_DI_AXIS_FMT, 0 },
    { &GUID_RzAxis, (DWORD)offsetof(DIJOYSTATE2, lARz),          YY_DI_AXIS_FMT, 0 },
    { &GUID_Slider, (DWORD)offsetof(DIJOYSTATE2, rglASlider[0]), YY_DI_AXIS_FMT, 0 },
    { &GUID_Slider, (DWORD)offsetof(DIJOYSTATE2, rglASlider[1]), YY_DI_AXIS_FMT, 0 },
    { &GUID_XAxis,  (DWORD)offsetof(DIJOYSTATE2, lFX),           YY_DI_AXIS_FMT, 0 },
    { &GUID_YAxis,  (DWORD)offsetof(DIJOYSTATE2, lFY),           YY_DI_AXIS_FMT, 0 },
    { &GUID_ZAxis,  (DWORD)offsetof(DIJOYSTATE2, lFZ),           YY_DI_AXIS_FMT, 0 },
    { &GUID_RxAxis, (DWORD)offsetof(DIJOYSTATE2, lFRx),          YY_DI_AXIS_FMT, 0 },
    { &GUID_RyAxis, (DWORD)offsetof(DIJOYSTATE2, lFRy),          YY_DI_AXIS_FMT, 0 },
    { &GUID_RzAxis, (DWORD)offsetof(DIJOYSTATE2, lFRz),          YY_DI_AXIS_FMT, 0 },
    { &GUID_Slider, (DWORD)offsetof(DIJOYSTATE2, rglFSlider[0]), YY_DI_AXIS_FMT, 0 },
    { &GUID_Slider, (DWORD)offsetof(DIJOYSTATE2, rglFSlider[1]), YY_DI_AXIS_FMT, 0 },
};

extern "C" const DIDATAFORMAT c_dfDIJoystick2 =
{
    sizeof(DIDATAFORMAT),
    sizeof(DIOBJECTDATAFORMAT),
    DIDF_ABSAXIS,
    sizeof(DIJOYSTATE2),
    sizeof(dfDIJoystick2) / sizeof(dfDIJoystick2[0]),
    dfDIJoystick2
};

// ============================================================================
// Globals
// ============================================================================

typedef HRESULT (WINAPI *PFN_DirectInput8Create)(
    HINSTANCE hinst,
    DWORD     dwVersion,
    REFIID    riidltf,
    LPVOID*   ppvOut,
    LPUNKNOWN punkOuter);

GMGamePad*             g_ppGMGPFreeList[8];
GMGamePad*             g_ppGMGamePads[8];
int                    g_nGMGPFree               = -1;
IDirectInput8W*        g_pDirectInput            = NULL;
DIDevice*              g_pDIDevices              = NULL;
PFN_DirectInput8Create g_pFuncDirectInput8Create = NULL;
HMODULE                s_hDInput                 = NULL;
PRAWINPUTDEVICELIST    g_DIRawDevList            = NULL;
UINT                   g_DIRawDevListCount       = 0;

// Hat octant bitmasks: 1=UP, 2=RIGHT, 4=DOWN, 8=LEFT, 0=CENTERED
unsigned int g_masks[9] =
{
    1, 3, 2, 6, 4, 12, 8, 9, 0
};

// ============================================================================
// DIDevice constructor
// ============================================================================

DIDevice::DIDevice()
{
    nButtons = 0;
    nHats    = 0;
    nAxes    = 0;
    memset(devObjects, 0, sizeof(devObjects));
    numDevObjects = 0;
    numSliders    = 0;
    pDevice       = NULL;
    memset(&guid, 0, sizeof(guid));
    memset(&guidProduct, 0, sizeof(guidProduct));
    memset(&joystate, 0, sizeof(joystate));
    memset(&capabilities, 0, sizeof(capabilities));
    pGMDevice       = NULL;
    pMapping        = NULL;
    pNext           = NULL;
    pszInstanceName = NULL;
    pszProductName  = NULL;
}

// ============================================================================
// XInput device detection via known product GUIDs & Raw Input HID query
// ============================================================================

BOOL IsXInputDevice(const GUID* pGuidProductFromDirectInput)
{
    static const GUID IID_ValveStreamingGamepad =
        { 0x11FF28DE, 0x0000, 0x0000, { 0x00, 0x00, 'P', 'I', 'D', 'V', 'I', 'D' } };
    static const GUID IID_X360WiredGamepad =
        { 0x02A1045E, 0x0000, 0x0000, { 0x00, 0x00, 'P', 'I', 'D', 'V', 'I', 'D' } };
    static const GUID IID_X360WirelessGamepad =
        { 0x028E045E, 0x0000, 0x0000, { 0x00, 0x00, 'P', 'I', 'D', 'V', 'I', 'D' } };

    static const GUID* s_XInputProductGUID[3] =
    {
        &IID_ValveStreamingGamepad,
        &IID_X360WiredGamepad,
        &IID_X360WirelessGamepad
    };

    for (size_t i = 0; i < 3; ++i)
    {
        if (IsEqualGUID(*pGuidProductFromDirectInput, *s_XInputProductGUID[i]))
        {
            return TRUE;
        }
    }

    if (g_DIRawDevList != NULL)
    {
        MemoryManager::Free(g_DIRawDevList);
        g_DIRawDevList      = NULL;
        g_DIRawDevListCount = 0;
    }

    if (GetRawInputDeviceList(NULL, &g_DIRawDevListCount, sizeof(RAWINPUTDEVICELIST)) != (UINT)-1 &&
        g_DIRawDevListCount != 0)
    {
        g_DIRawDevList = (PRAWINPUTDEVICELIST)MemoryManager::Alloc(
            g_DIRawDevListCount * sizeof(RAWINPUTDEVICELIST),
            __FILE__,
            __LINE__,
            true);

        if (g_DIRawDevList != NULL)
        {
            if (GetRawInputDeviceList(g_DIRawDevList, &g_DIRawDevListCount, sizeof(RAWINPUTDEVICELIST)) == (UINT)-1)
            {
                YYFree(g_DIRawDevList);
                g_DIRawDevList      = NULL;
                g_DIRawDevListCount = 0;
            }
            else
            {
                for (UINT i = 0; i < g_DIRawDevListCount; ++i)
                {
                    RID_DEVICE_INFO rdi;
                    UINT            rdiSize  = sizeof(rdi);
                    char            devName[128];
                    UINT            nameSize = sizeof(devName);

                    rdi.cbSize = sizeof(rdi);

                    if (g_DIRawDevList[i].dwType == RIM_TYPEHID)
                    {
                        if (GetRawInputDeviceInfoA(g_DIRawDevList[i].hDevice, RIDI_DEVICEINFO, &rdi, &rdiSize) != (UINT)-1 &&
                            MAKELONG(rdi.hid.dwVendorId, rdi.hid.dwProductId) == pGuidProductFromDirectInput->Data1 &&
                            GetRawInputDeviceInfoA(g_DIRawDevList[i].hDevice, RIDI_DEVICENAME, devName, &nameSize) != (UINT)-1 &&
                            strstr(devName, "IG_") != NULL)
                        {
                            return TRUE;
                        }
                    }
                }
            }
        }
    }

    return FALSE;
}

// ============================================================================
// DirectInput device & object enumeration callbacks
// ============================================================================

BOOL CALLBACK enumCallback(const DIDEVICEINSTANCEW* instance, void* context)
{
    if (instance != NULL && !IsXInputDevice(&instance->guidProduct))
    {
        IDirectInputDevice8W* pDevice = NULL;
        if (SUCCEEDED(g_pDirectInput->CreateDevice(instance->guidInstance, &pDevice, NULL)))
        {
            DIDevice** ppHead = (DIDevice**)context;
            DIDevice*  pNew   = new DIDevice();
            pNew->pNext       = *ppHead;
            pNew->pDevice     = pDevice;
            pNew->guid        = instance->guidInstance;
            pNew->guidProduct = instance->guidProduct;
            pNew->pMapping    = SGamepadMapping::FindFromGUID((const uint8*)&pNew->guidProduct);

            if (pNew->pMapping != NULL)
            {
                pNew->pszProductName  = YYStrDup(pNew->pMapping->pDescription);
                pNew->pszInstanceName = YYStrDup(pNew->pMapping->pDescription);
            }
            else
            {
                int   len     = WideCharToMultiByte(CP_UTF8, 0, instance->tszProductName, -1, NULL, 0, NULL, NULL);
                char* pBuffer = (char*)alloca((size_t)(2 * len + 2));
                WideCharToMultiByte(CP_UTF8, 0, instance->tszProductName, -1, pBuffer, len, NULL, NULL);
                pNew->pszProductName = YYStrDup(pBuffer);

                len     = WideCharToMultiByte(CP_UTF8, 0, instance->tszInstanceName, -1, NULL, 0, NULL, NULL);
                pBuffer = (char*)alloca((size_t)(2 * len + 2));
                WideCharToMultiByte(CP_UTF8, 0, instance->tszInstanceName, -1, pBuffer, len, NULL, NULL);
                pNew->pszInstanceName = YYStrDup(pBuffer);
            }

            *ppHead = pNew;
        }
    }

    return DIENUM_CONTINUE;
}

BOOL CALLBACK enumAxesCallback(const DIDEVICEOBJECTINSTANCEW* instance, void* context)
{
    DIDevice*             pDI      = (DIDevice*)context;
    IDirectInputDevice8W* joystick = pDI->pDevice;
    DevObject*            pObj     = &pDI->devObjects[pDI->numDevObjects];

    if ((instance->dwType & DIDFT_BUTTON) != 0)
    {
        pObj->type = eDevObj_Button;
        pObj->num  = (uint8)pDI->nButtons;
        pObj->ofs  = DIJOFS_BUTTON(pDI->nButtons);
        ++pDI->nButtons;
        return (++pDI->numDevObjects != 256) ? DIENUM_CONTINUE : DIENUM_STOP;
    }

    if ((instance->dwType & DIDFT_POV) != 0)
    {
        pObj->type = eDevObj_Hat;
        pObj->num  = (uint8)pDI->nHats;
        pObj->ofs  = DIJOFS_POV(pDI->nHats);
        ++pDI->nHats;
        return (++pDI->numDevObjects != 256) ? DIENUM_CONTINUE : DIENUM_STOP;
    }

    if ((instance->dwType & DIDFT_AXIS) != 0)
    {
        pObj->type = eDevObj_Axis;
        pObj->num  = (uint8)pDI->nAxes;

        if (IsEqualGUID(instance->guidType, GUID_XAxis))
        {
            pObj->ofs = DIJOFS_X;
        }
        else if (IsEqualGUID(instance->guidType, GUID_YAxis))
        {
            pObj->ofs = DIJOFS_Y;
        }
        else if (IsEqualGUID(instance->guidType, GUID_ZAxis))
        {
            pObj->ofs = DIJOFS_Z;
        }
        else if (IsEqualGUID(instance->guidType, GUID_RxAxis))
        {
            pObj->ofs = DIJOFS_RX;
        }
        else if (IsEqualGUID(instance->guidType, GUID_RyAxis))
        {
            pObj->ofs = DIJOFS_RY;
        }
        else if (IsEqualGUID(instance->guidType, GUID_RzAxis))
        {
            pObj->ofs = DIJOFS_RZ;
        }
        else if (IsEqualGUID(instance->guidType, GUID_Slider))
        {
            pObj->ofs = DIJOFS_SLIDER(pDI->numSliders++);
        }
        else
        {
            return DIENUM_CONTINUE;
        }

        DIPROPRANGE diprg;
        diprg.diph.dwSize       = sizeof(DIPROPRANGE);
        diprg.diph.dwHeaderSize = sizeof(DIPROPHEADER);
        diprg.diph.dwObj        = instance->dwType;
        diprg.diph.dwHow        = DIPH_BYID;
        diprg.lMin              = -1000;
        diprg.lMax              = 1000;

        if (SUCCEEDED(joystick->SetProperty(DIPROP_RANGE, &diprg.diph)))
        {
            DIPROPDWORD dilong;
            dilong.diph.dwSize       = sizeof(DIPROPDWORD);
            dilong.diph.dwHeaderSize = sizeof(DIPROPHEADER);
            dilong.diph.dwObj        = instance->dwType;
            dilong.diph.dwHow        = DIPH_BYID;
            dilong.dwData            = 0;

            if (SUCCEEDED(joystick->SetProperty(DIPROP_DEADZONE, &dilong.diph)))
            {
                ++pDI->nAxes;
                return (++pDI->numDevObjects != 256) ? DIENUM_CONTINUE : DIENUM_STOP;
            }
        }
    }

    return DIENUM_CONTINUE;
}

static int __cdecl SortDevFunc(const void* a, const void* b)
{
    const DevObject* pA = (const DevObject*)a;
    const DevObject* pB = (const DevObject*)b;
    if (pA->ofs < pB->ofs)
        return -1;
    if (pA->ofs > pB->ofs)
        return 1;
    return 0;
}

static void SortDevObjects(DIDevice* pDI)
{
    qsort(pDI->devObjects, (size_t)pDI->numDevObjects, sizeof(DevObject), SortDevFunc);

    int nButtons = 0;
    int nHats    = 0;
    int nAxis    = 0;
    for (int i = 0; i < pDI->numDevObjects; ++i)
    {
        switch (pDI->devObjects[i].type)
        {
            case eDevObj_Button:
                pDI->devObjects[i].num = (uint8)nButtons++;
                break;
            case eDevObj_Axis:
                pDI->devObjects[i].num = (uint8)nAxis++;
                break;
            case eDevObj_Hat:
                pDI->devObjects[i].num = (uint8)nHats++;
                break;
            default:
                break;
        }
    }
}

bool SetupDIDevice(DIDevice* pDI)
{
    if (FAILED(pDI->pDevice->SetDataFormat(&c_dfDIJoystick2)))
    {
        return false;
    }

    if (FAILED(pDI->pDevice->SetCooperativeLevel((HWND)g_pMainWindow, DISCL_EXCLUSIVE | DISCL_FOREGROUND)))
    {
        return false;
    }

    pDI->capabilities.dwSize = sizeof(DIDEVCAPS);
    if (FAILED(pDI->pDevice->GetCapabilities(&pDI->capabilities)))
    {
        return false;
    }

    if (FAILED(pDI->pDevice->SetDataFormat(&c_dfDIJoystick2)))
    {
        return false;
    }

    if (FAILED(pDI->pDevice->EnumObjects(enumAxesCallback, pDI, DIDFT_AXIS | DIDFT_BUTTON | DIDFT_POV)))
    {
        return false;
    }

    SortDevObjects(pDI);
    return true;
}

// ============================================================================
// DirectInput lifecycle & hotplug management
// ============================================================================

void SetupGamepadStructures()
{
    for (int i = 0; i < 8; ++i)
    {
        GMGamePad* pPad = new GMGamePad(128, 40);
        g_ppGMGPFreeList[7 - i] = pPad;
        g_ppGMGamePads[i]       = pPad;
    }
    g_nGMGPFree = 8;
}

int SetupDirectInput()
{
    int numDevices = -1;
    if (g_NoDirectInput)
    {
        GamepadInit_Finalize(0);
        return -1;
    }

    s_hDInput = LoadLibraryW(L"dinput8.dll");
    if (s_hDInput != NULL)
    {
        g_pFuncDirectInput8Create = (PFN_DirectInput8Create)GetProcAddress(s_hDInput, "DirectInput8Create");
        if (g_pDirectInput == NULL)
        {
            if (g_pFuncDirectInput8Create == NULL ||
                FAILED(g_pFuncDirectInput8Create(
                    g_hInstance,
                    DIRECTINPUT_VERSION,
                    IID_IDirectInput8W,
                    (LPVOID*)&g_pDirectInput,
                    NULL)))
            {
                return -1;
            }
        }

        if (FAILED(g_pDirectInput->EnumDevices(
                DI8DEVCLASS_GAMECTRL,
                enumCallback,
                &g_pDIDevices,
                DIEDFL_ATTACHEDONLY)))
        {
            g_pDirectInput->Release();
            g_pDirectInput = NULL;
            return -1;
        }

        numDevices      = 0;
        DIDevice* pPrev = NULL;
        DIDevice* pCurr = g_pDIDevices;
        while (pCurr != NULL)
        {
            DIDevice* pNext = pCurr->pNext;
            if (SetupDIDevice(pCurr))
            {
                ++numDevices;
                pPrev = pCurr;
            }
            else
            {
                pCurr->pDevice->Release();
                if (pPrev != NULL)
                {
                    pPrev->pNext = pNext;
                }
                else
                {
                    g_pDIDevices = pNext;
                }
                YYFree(pCurr->pszInstanceName);
                YYFree(pCurr->pszProductName);
                delete pCurr;
            }
            pCurr = pNext;
        }
    }

    GamepadInit_Finalize(8);
    return numDevices;
}

void InitDirectInputDevices(GMGamePad** _ppDevices, int _numDIDevices)
{
    DIDevice* pDev = g_pDIDevices;
    for (int i = 0; pDev != NULL && i < _numDIDevices; ++i)
    {
        GMGamePad* pPad = (g_nGMGPFree > 0) ? g_ppGMGPFreeList[--g_nGMGPFree] : NULL;
        pDev->pGMDevice = pPad;
        if (pPad != NULL)
        {
            pPad->SetDeviceId(pDev->pszProductName);
        }
        pDev = pDev->pNext;
    }

    for (int j = 0; j < _numDIDevices; ++j)
    {
        _ppDevices[j] = g_ppGMGamePads[j];
    }
}

void PollDirectInputConnections()
{
    if (g_pDirectInput == NULL)
    {
        return;
    }

    DIDevice* pLatestDevices = NULL;
    if (FAILED(g_pDirectInput->EnumDevices(
            DI8DEVCLASS_GAMECTRL,
            enumCallback,
            &pLatestDevices,
            DIEDFL_ATTACHEDONLY)))
    {
        return;
    }

    DIDevice* pCurrentDevices = g_pDIDevices;
    g_pDIDevices = NULL;

    DIDevice* pLatest = pLatestDevices;
    while (pLatest != NULL)
    {
        DIDevice* pLatestNext = pLatest->pNext;
        DIDevice* pPrev       = NULL;
        DIDevice* pCurr       = pCurrentDevices;

        while (pCurr != NULL && !IsEqualGUID(pCurr->guid, pLatest->guid))
        {
            pPrev = pCurr;
            pCurr = pCurr->pNext;
        }

        if (pCurr != NULL)
        {
            if (pPrev != NULL)
            {
                pPrev->pNext = pCurr->pNext;
            }
            else
            {
                pCurrentDevices = pCurr->pNext;
            }
            pCurr->pNext = g_pDIDevices;
            g_pDIDevices = pCurr;

            // Release the newly enumerated duplicate wrapper
            pLatest->pDevice->Release();
            YYFree(pLatest->pszInstanceName);
            YYFree(pLatest->pszProductName);
            delete pLatest;
        }
        else if (SetupDIDevice(pLatest))
        {
            pLatest->pNext = g_pDIDevices;
            g_pDIDevices   = pLatest;

            GMGamePad* pPad = (g_nGMGPFree > 0) ? g_ppGMGPFreeList[--g_nGMGPFree] : NULL;
            pLatest->pGMDevice = pPad;
            if (pPad != NULL)
            {
                pPad->SetDeviceId(pLatest->pszProductName);
                pPad->SetConnected(true);
            }
        }
        else
        {
            pLatest->pDevice->Release();
            YYFree(pLatest->pszInstanceName);
            YYFree(pLatest->pszProductName);
            delete pLatest;
        }

        pLatest = pLatestNext;
    }

    // Disconnect and free any previously attached devices that disappeared
    DIDevice* pCurr = pCurrentDevices;
    while (pCurr != NULL)
    {
        DIDevice* pNext = pCurr->pNext;
        if (pCurr->pGMDevice != NULL)
        {
            pCurr->pGMDevice->SetConnected(false);
            pCurr->pGMDevice->SetDeviceId("");
            g_ppGMGPFreeList[g_nGMGPFree++] = pCurr->pGMDevice;
        }
        pCurr->pDevice->Release();
        YYFree(pCurr->pszInstanceName);
        YYFree(pCurr->pszProductName);
        delete pCurr;
        pCurr = pNext;
    }
}

// ============================================================================
// Joystick value setters & SDL2 controller database mapping
// ============================================================================

void SetJoystickAxis(DIDevice* _pDevice, float* _axisValues, int _num, short _val)
{
    if (_num >= 0 && _num < _pDevice->nAxes)
    {
        _axisValues[_num] = (float)_val / 1000.0f;
    }
}

void SetJoystickHat(DIDevice* _pDevice, unsigned long* _hatValues, int _num, unsigned long _val)
{
    if (_num >= 0 && _num < _pDevice->nHats)
    {
        unsigned long mask = 0;
        if (LOWORD(_val) != 0xFFFF)
        {
            unsigned long idx = ((_val + 2250) % 36000) / 4500;
            if (idx >= 8)
            {
                idx = 8;
            }
            mask = g_masks[idx];
        }
        _hatValues[_num] = mask;
    }
}

void SetJoystickButton(DIDevice* _pDevice, float* _buttonValues, int _num, float _val)
{
    if (_num >= 0 && _num < _pDevice->nButtons)
    {
        _buttonValues[_num] = _val;
    }
}

static float getButtonEntryFromSource(
    const DIDevice*      _source,
    int                  _entry,
    bool*                pButtons,
    bool*                pAxis,
    const float*         _axes,
    const float*         _buttons,
    const unsigned long* _hats)
{
    (void)pAxis;
    const SGamepadEntry* pEntry = &_source->pMapping->entries[_entry];
    float ret = 0.0f;

    switch (pEntry->type)
    {
        case eGPT_Axis:
            ret = (float)(((double)_axes[pEntry->number] + 1.0) * 0.5);
            break;
        case eGPT_Button:
            ret = _buttons[pEntry->number];
            pButtons[pEntry->number] = true;
            break;
        case eGPT_Hat:
            ret = ((_hats[pEntry->number] & pEntry->mask) != 0) ? 1.0f : 0.0f;
            break;
        default:
            break;
    }

    return ret;
}

static float getAxisEntryFromSource(
    const DIDevice*      _source,
    int                  _entry,
    bool*                pButtons,
    bool*                pAxis,
    const float*         _axes,
    const float*         _buttons,
    const unsigned long* _hats)
{
    (void)pButtons;
    const SGamepadEntry* pEntry = &_source->pMapping->entries[_entry];
    float ret = 0.0f;

    switch (pEntry->type)
    {
        case eGPT_Axis:
            ret = _axes[pEntry->number];
            pAxis[pEntry->number] = true;
            break;
        case eGPT_Button:
            ret = _buttons[pEntry->number];
            break;
        case eGPT_Hat:
            ret = ((_hats[pEntry->number] & pEntry->mask) != 0) ? 1.0f : 0.0f;
            break;
        default:
            break;
    }

    return ret;
}

static void updateFromDBcontroler(
    DIDevice*            _target,
    const float*         _axes,
    const float*         _buttons,
    const unsigned long* _hats)
{
    int numButtons = _target->nButtons + 17;
    int numAxes    = _target->nAxes + 4;

    float* buttons      = (float*)alloca((size_t)numButtons * sizeof(float));
    float* axes         = (float*)alloca((size_t)numAxes * sizeof(float));
    bool*  pButtonsUsed = (bool*)alloca((size_t)numButtons * sizeof(bool));
    bool*  pAxesUsed    = (bool*)alloca((size_t)numAxes * sizeof(bool));

    memset(pButtonsUsed, 0, (size_t)numButtons * sizeof(bool));
    memset(pAxesUsed, 0, (size_t)numAxes * sizeof(bool));
    memset(buttons, 0, (size_t)numButtons * sizeof(float));
    memset(axes, 0, (size_t)numAxes * sizeof(float));

    buttons[0]  = getButtonEntryFromSource(_target, eGPUID_A,             pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[1]  = getButtonEntryFromSource(_target, eGPUID_B,             pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[2]  = getButtonEntryFromSource(_target, eGPUID_X,             pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[3]  = getButtonEntryFromSource(_target, eGPUID_Y,             pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[4]  = getButtonEntryFromSource(_target, eGPUID_LEFTSHOULDER,  pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[5]  = getButtonEntryFromSource(_target, eGPUID_RIGHTSHOULDER, pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[6]  = getButtonEntryFromSource(_target, eGPUID_LEFTTRIGGER,   pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[7]  = getButtonEntryFromSource(_target, eGPUID_RIGHTTRIGGER,  pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[8]  = getButtonEntryFromSource(_target, eGPUID_GUIDE,         pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[9]  = getButtonEntryFromSource(_target, eGPUID_START,         pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[10] = getButtonEntryFromSource(_target, eGPUID_LEFTSTICK,     pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[11] = getButtonEntryFromSource(_target, eGPUID_RIGHTSTICK,    pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[12] = getButtonEntryFromSource(_target, eGPUID_DPUP,          pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[13] = getButtonEntryFromSource(_target, eGPUID_DPDOWN,        pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[14] = getButtonEntryFromSource(_target, eGPUID_DPLEFT,        pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[15] = getButtonEntryFromSource(_target, eGPUID_DPRIGHT,       pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    buttons[16] = getButtonEntryFromSource(_target, eGPUID_BACK,          pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);

    axes[0] = getAxisEntryFromSource(_target, eGPUID_LEFTX,  pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    axes[1] = getAxisEntryFromSource(_target, eGPUID_LEFTY,  pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    axes[2] = getAxisEntryFromSource(_target, eGPUID_RIGHTX, pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);
    axes[3] = getAxisEntryFromSource(_target, eGPUID_RIGHTY, pButtonsUsed, pAxesUsed, _axes, _buttons, _hats);

    float* pB           = &buttons[17];
    float* pE           = &buttons[numButtons];
    int    nButtonsUsed = 0;
    for (int n = 0; n < _target->nButtons; ++n)
    {
        if (!pButtonsUsed[n])
        {
            if (pB < pE)
            {
                *pB++ = _buttons[n];
            }
        }
        else
        {
            ++nButtonsUsed;
        }
    }

    float* pA        = &axes[4];
    float* pAE       = &axes[numAxes];
    int    nAxesUsed = 0;
    for (int n = 0; n < _target->nAxes; ++n)
    {
        if (!pAxesUsed[n])
        {
            if (pA < pAE)
            {
                *pA++ = _axes[n];
            }
        }
        else
        {
            ++nAxesUsed;
        }
    }

    _target->pGMDevice->UpdateCounts(_target->nButtons + 17 - nButtonsUsed, _target->nAxes + 4 - nAxesUsed);
    _target->pGMDevice->Update(buttons, axes);
}

// ============================================================================
// Per-frame DirectInput polling & teardown
// ============================================================================

void UpdateDirectInput()
{
    for (DIDevice* pDev = g_pDIDevices; pDev != NULL; pDev = pDev->pNext)
    {
        HRESULT hr = pDev->pDevice->Poll();
        if (FAILED(hr))
        {
            hr = pDev->pDevice->Acquire();
            while (hr == DIERR_INPUTLOST)
            {
                hr = pDev->pDevice->Acquire();
            }

            if (FAILED(hr))
            {
                memset(&pDev->joystate, 0, sizeof(DIJOYSTATE2));
                if (pDev->pGMDevice != NULL)
                {
                    pDev->pGMDevice->SetConnected(false);
                }
                continue;
            }
        }

        pDev->pDevice->GetDeviceState(sizeof(DIJOYSTATE2), &pDev->joystate);

        if (pDev->pGMDevice == NULL)
        {
            continue;
        }

        size_t buttonBytes = (pDev->nButtons > 0) ? (size_t)pDev->nButtons * sizeof(float) : sizeof(float);
        size_t axisBytes   = (pDev->nAxes > 0) ? (size_t)pDev->nAxes * sizeof(float) : sizeof(float);
        size_t hatBytes    = (pDev->nHats > 0) ? (size_t)pDev->nHats * sizeof(unsigned long) : sizeof(unsigned long);

        float*         buttonValues = (float*)alloca(buttonBytes);
        float*         axisValues   = (float*)alloca(axisBytes);
        unsigned long* hatValues    = (unsigned long*)alloca(hatBytes);

        memset(buttonValues, 0, buttonBytes);
        memset(axisValues, 0, axisBytes);
        memset(hatValues, 0, hatBytes);

        for (int n = 0; n < pDev->numDevObjects; ++n)
        {
            const DevObject* pObj = &pDev->devObjects[n];
            switch (pObj->type)
            {
                case eDevObj_Button:
                {
                    float val = (pDev->joystate.rgbButtons[pObj->ofs - DIJOFS_BUTTON0] != 0) ? 1.0f : 0.0f;
                    SetJoystickButton(pDev, buttonValues, (int)pObj->num, val);
                    break;
                }
                case eDevObj_Axis:
                {
                    switch (pObj->ofs)
                    {
                        case offsetof(DIJOYSTATE2, lX):
                            SetJoystickAxis(pDev, axisValues, (int)pObj->num, (short)pDev->joystate.lX);
                            break;
                        case offsetof(DIJOYSTATE2, lY):
                            SetJoystickAxis(pDev, axisValues, (int)pObj->num, (short)pDev->joystate.lY);
                            break;
                        case offsetof(DIJOYSTATE2, lZ):
                            SetJoystickAxis(pDev, axisValues, (int)pObj->num, (short)pDev->joystate.lZ);
                            break;
                        case offsetof(DIJOYSTATE2, lRx):
                            SetJoystickAxis(pDev, axisValues, (int)pObj->num, (short)pDev->joystate.lRx);
                            break;
                        case offsetof(DIJOYSTATE2, lRy):
                            SetJoystickAxis(pDev, axisValues, (int)pObj->num, (short)pDev->joystate.lRy);
                            break;
                        case offsetof(DIJOYSTATE2, lRz):
                            SetJoystickAxis(pDev, axisValues, (int)pObj->num, (short)pDev->joystate.lRz);
                            break;
                        case offsetof(DIJOYSTATE2, rglSlider[0]):
                            SetJoystickAxis(pDev, axisValues, (int)pObj->num, (short)pDev->joystate.rglSlider[0]);
                            break;
                        case offsetof(DIJOYSTATE2, rglSlider[1]):
                            SetJoystickAxis(pDev, axisValues, (int)pObj->num, (short)pDev->joystate.rglSlider[1]);
                            break;
                        default:
                            break;
                    }
                    break;
                }
                case eDevObj_Hat:
                {
                    unsigned long povIdx = (pObj->ofs - DIJOFS_POV(0)) / sizeof(DWORD);
                    SetJoystickHat(pDev, hatValues, (int)pObj->num, pDev->joystate.rgdwPOV[povIdx]);
                    break;
                }
                default:
                    break;
            }
        }

        if (pDev->pMapping != NULL)
        {
            updateFromDBcontroler(pDev, axisValues, buttonValues, hatValues);
            pDev->pGMDevice->SetConnected(true);
        }
        else
        {
            int totalButtons = pDev->nButtons + 4 * pDev->nHats;
            pDev->pGMDevice->UpdateCounts(totalButtons, pDev->nAxes);

            size_t totalBytes = (totalButtons > 0) ? (size_t)totalButtons * sizeof(float) : sizeof(float);
            float* pCombined  = (float*)alloca(totalBytes);
            if (pDev->nButtons > 0)
            {
                memcpy(pCombined, buttonValues, (size_t)pDev->nButtons * sizeof(float));
            }

            float* pHatBtn = &pCombined[pDev->nButtons];
            for (int h = 0; h < pDev->nHats; ++h)
            {
                unsigned long mask = hatValues[h];
                *pHatBtn++ = ((mask & 1) != 0) ? 1.0f : 0.0f;
                *pHatBtn++ = ((mask & 2) != 0) ? 1.0f : 0.0f;
                *pHatBtn++ = ((mask & 4) != 0) ? 1.0f : 0.0f;
                *pHatBtn++ = ((mask & 8) != 0) ? 1.0f : 0.0f;
            }

            pDev->pGMDevice->Update(pCombined, axisValues);
            pDev->pGMDevice->SetConnected(true);
        }
    }
}

void QuitDirectInput()
{
    DIDevice* pDev = g_pDIDevices;
    while (pDev != NULL)
    {
        DIDevice* pNext = pDev->pNext;
        pDev->pDevice->Unacquire();
        pDev->pDevice->Release();
        YYFree(pDev->pszInstanceName);
        YYFree(pDev->pszProductName);
        delete pDev;
        pDev = pNext;
    }
    g_pDIDevices = NULL;

    if (g_pDirectInput != NULL)
    {
        g_pDirectInput->Release();
        g_pDirectInput = NULL;
    }
}

// ============================================================================
// DirectInput GML button / axis constant translation
// ============================================================================

int TranslateDirectInputGamepadButtonM(int _deviceIndex, int _buttonIndex)
{
    (void)_deviceIndex;
    switch (_buttonIndex)
    {
        case gp_face1:      return 0;
        case gp_face2:      return 1;
        case gp_face3:      return 2;
        case gp_face4:      return 3;
        case gp_shoulderl:  return 4;
        case gp_shoulderr:  return 5;
        case gp_shoulderlb: return 6;
        case gp_shoulderrb: return 7;
        case gp_select:     return 8;
        case gp_start:      return 9;
        case gp_stickl:     return 10;
        case gp_stickr:     return 11;
        case gp_padu:       return 12;
        case gp_padd:       return 13;
        case gp_padl:       return 14;
        case gp_padr:       return 15;
        default:            return _buttonIndex;
    }
}

int TranslateDirectInputGamepadAxisM(int _deviceIndex, int _axisIndex)
{
    (void)_deviceIndex;
    switch (_axisIndex)
    {
        case gp_axislh: return 0;
        case gp_axislv: return 1;
        case gp_axisrh: return 2;
        case gp_axisrv: return 3;
        default:        return _axisIndex;
    }
}
