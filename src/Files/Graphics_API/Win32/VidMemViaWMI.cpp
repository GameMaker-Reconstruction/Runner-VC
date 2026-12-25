// ============================================================================
// Files/Graphics_API/Win32/VidMemViaWMI.cpp
// Win32 COM / WMI video memory query: maps an HMONITOR to its PnP DeviceID
// via DirectDraw enumeration and EnumDisplayDevicesA, then queries
// Win32_VideoController::AdapterRAM through IWbemLocator / IWbemServices.
// ============================================================================

#ifndef _WIN32_DCOM
#define _WIN32_DCOM
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <wbemidl.h>
#include <ddraw.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

// ============================================================================
// DirectDraw Monitor Match Context (sizeof == 0x218 / 536)
// ============================================================================

struct DDRAW_MATCH
{
    GUID     guid;
    HMONITOR hMonitor;
    CHAR     strDriverName[512];
    bool     bFound;
};

typedef HRESULT (WINAPI *LPDIRECTDRAWENUMERATEEXA)(LPDDENUMCALLBACKEXA, LPVOID, DWORD);

typedef HRESULT (WINAPI *PFN_CoSetProxyBlanket)(
    IUnknown*                pProxy,
    DWORD                    dwAuthnSvc,
    DWORD                    dwAuthzSvc,
    OLECHAR*                 pServerPrincName,
    DWORD                    dwAuthnLevel,
    DWORD                    dwImpLevel,
    RPC_AUTH_IDENTITY_HANDLE pAuthInfo,
    DWORD                    dwCapabilities);

// ============================================================================
// Monitor-to-DeviceID Mapping via DirectDraw & Display Devices
// ============================================================================

BOOL WINAPI DDEnumCallbackEx(
    GUID FAR* lpGUID,
    LPSTR     lpDriverDescription,
    LPSTR     lpDriverName,
    LPVOID    lpContext,
    HMONITOR  hm)
{
    (void)lpDriverDescription;

    DDRAW_MATCH* pDDMatch = (DDRAW_MATCH*)lpContext;
    if (pDDMatch->hMonitor == hm)
    {
        pDDMatch->bFound = true;
        strcpy_s(pDDMatch->strDriverName, 512, lpDriverName);
        if (lpGUID != NULL)
        {
            memcpy(&pDDMatch->guid, lpGUID, sizeof(GUID));
        }
    }

    return TRUE;
}

HRESULT GetDeviceIDFromHMonitor(HMONITOR hm, WCHAR* strDeviceID, int cchDeviceID)
{
    HINSTANCE hInstDDraw = LoadLibraryW(L"ddraw.dll");
    if (hInstDDraw == NULL)
    {
        return E_FAIL;
    }

    DDRAW_MATCH match;
    memset(&match, 0, sizeof(match));
    match.hMonitor = hm;

    LPDIRECTDRAWENUMERATEEXA pDirectDrawEnumerateEx =
        (LPDIRECTDRAWENUMERATEEXA)GetProcAddress(hInstDDraw, "DirectDrawEnumerateExA");
    if (pDirectDrawEnumerateEx != NULL)
    {
        pDirectDrawEnumerateEx(DDEnumCallbackEx, &match, DDENUM_ATTACHEDSECONDARYDEVICES);
    }

    if (match.bFound)
    {
        DWORD           iDevice = 0;
        DISPLAY_DEVICEA dispdev;
        memset(&dispdev, 0, sizeof(dispdev));
        dispdev.cb = sizeof(dispdev);

        while (EnumDisplayDevicesA(NULL, iDevice, &dispdev, 0))
        {
            if (((dispdev.StateFlags & DISPLAY_DEVICE_MIRRORING_DRIVER) == 0)
                && ((dispdev.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP) != 0)
                && (_stricmp(match.strDriverName, dispdev.DeviceName) == 0))
            {
                MultiByteToWideChar(CP_ACP, 0, dispdev.DeviceID, -1, strDeviceID, cchDeviceID);
                FreeLibrary(hInstDDraw);
                return S_OK;
            }
            ++iDevice;
        }
    }

    FreeLibrary(hInstDDraw);
    return E_FAIL;
}

// ============================================================================
// WMI Win32_VideoController AdapterRAM Query
// ============================================================================

HRESULT GetVideoMemoryViaWMI(HMONITOR hMonitor, DWORD* pdwAdapterRam)
{
    WCHAR strInputDeviceID[512];
    strInputDeviceID[0] = L'\0';
    GetDeviceIDFromHMonitor(hMonitor, strInputDeviceID, 512);

    bool           bGotMemory    = false;
    IWbemLocator*  pIWbemLocator = NULL;
    IWbemServices* pIWbemServices = NULL;
    *pdwAdapterRam = 0;

    HRESULT hrCoInitialize = CoInitialize(NULL);

    HRESULT hr = CoCreateInstance(
        CLSID_WbemLocator,
        NULL,
        CLSCTX_INPROC_SERVER,
        IID_IWbemLocator,
        (LPVOID*)&pIWbemLocator);

    if (SUCCEEDED(hr) && (pIWbemLocator != NULL))
    {
        BSTR pNamespace = SysAllocString(L"\\\\.\\root\\cimv2");

        hr = pIWbemLocator->ConnectServer(
            pNamespace,
            NULL,
            NULL,
            NULL,
            0L,
            NULL,
            NULL,
            &pIWbemServices);

        if (SUCCEEDED(hr) && (pIWbemServices != NULL))
        {
            HINSTANCE hinstOle32 = LoadLibraryW(L"ole32.dll");
            if (hinstOle32 != NULL)
            {
                PFN_CoSetProxyBlanket pfnCoSetProxyBlanket =
                    (PFN_CoSetProxyBlanket)GetProcAddress(hinstOle32, "CoSetProxyBlanket");
                if (pfnCoSetProxyBlanket != NULL)
                {
                    pfnCoSetProxyBlanket(
                        pIWbemServices,
                        RPC_C_AUTHN_WINNT,
                        RPC_C_AUTHZ_NONE,
                        NULL,
                        RPC_C_AUTHN_LEVEL_CALL,
                        RPC_C_IMP_LEVEL_IMPERSONATE,
                        NULL,
                        EOAC_NONE);
                }
                FreeLibrary(hinstOle32);
            }

            IEnumWbemClassObject* pEnumVideoControllers = NULL;
            BSTR pClassName = SysAllocString(L"Win32_VideoController");

            hr = pIWbemServices->CreateInstanceEnum(
                pClassName,
                0,
                NULL,
                &pEnumVideoControllers);

            if (SUCCEEDED(hr) && (pEnumVideoControllers != NULL))
            {
                IWbemClassObject* pVideoControllers[10];
                memset(pVideoControllers, 0, sizeof(pVideoControllers));
                DWORD uReturned = 0;

                pEnumVideoControllers->Reset();
                hr = pEnumVideoControllers->Next(5000, 10, pVideoControllers, &uReturned);
                if (FAILED(hr))
                {
                    wprintf(L"WMI: pEnumVideoControllers->Next failed: 0x%0.8x\n", hr);
                }
                if (uReturned == 0)
                {
                    wprintf(L"WMI: pEnumVideoControllers uReturned == 0\n");
                }

                if (SUCCEEDED(hr))
                {
                    bool bFound = false;
                    for (UINT iController = 0; iController < uReturned; ++iController)
                    {
                        if (pVideoControllers[iController] == NULL)
                        {
                            continue;
                        }

                        VARIANT var;
                        VariantInit(&var);

                        BSTR pPropName = SysAllocString(L"PNPDeviceID");
                        hr = pVideoControllers[iController]->Get(pPropName, 0L, &var, NULL, NULL);
                        if (SUCCEEDED(hr))
                        {
                            if ((var.vt == VT_BSTR) && (var.bstrVal != NULL)
                                && (wcsstr(var.bstrVal, strInputDeviceID) != NULL))
                            {
                                bFound = true;
                            }
                        }
                        else
                        {
                            wprintf(
                                L"WMI: pVideoControllers[iController]->Get PNPDeviceID failed: 0x%0.8x\n",
                                hr);
                        }
                        VariantClear(&var);
                        if (pPropName != NULL)
                        {
                            SysFreeString(pPropName);
                        }

                        if (bFound)
                        {
                            VariantInit(&var);
                            BSTR pRamPropName = SysAllocString(L"AdapterRAM");
                            hr = pVideoControllers[iController]->Get(pRamPropName, 0L, &var, NULL, NULL);
                            if (SUCCEEDED(hr))
                            {
                                bGotMemory     = true;
                                *pdwAdapterRam = var.ulVal;
                            }
                            else
                            {
                                wprintf(
                                    L"WMI: pVideoControllers[iController]->Get AdapterRAM failed: 0x%0.8x\n",
                                    hr);
                            }
                            VariantClear(&var);
                            if (pRamPropName != NULL)
                            {
                                SysFreeString(pRamPropName);
                            }

                            for (UINT j = iController; j < uReturned; ++j)
                            {
                                if (pVideoControllers[j] != NULL)
                                {
                                    pVideoControllers[j]->Release();
                                    pVideoControllers[j] = NULL;
                                }
                            }
                            break;
                        }

                        pVideoControllers[iController]->Release();
                        pVideoControllers[iController] = NULL;
                    }
                }
            }
            else if (FAILED(hr))
            {
                wprintf(L"WMI: pIWbemServices->CreateInstanceEnum failed: 0x%0.8x\n", hr);
            }

            if (pClassName != NULL)
            {
                SysFreeString(pClassName);
            }
            if (pEnumVideoControllers != NULL)
            {
                pEnumVideoControllers->Release();
            }
        }
        else if (FAILED(hr))
        {
            wprintf(L"WMI: pIWbemLocator->ConnectServer failed: 0x%0.8x\n", hr);
        }

        if (pNamespace != NULL)
        {
            SysFreeString(pNamespace);
        }
        if (pIWbemServices != NULL)
        {
            pIWbemServices->Release();
            pIWbemServices = NULL;
        }
    }
    else if (FAILED(hr))
    {
        wprintf(L"WMI: CoCreateInstance failed: 0x%0.8x\n", hr);
    }

    if (pIWbemLocator != NULL)
    {
        pIWbemLocator->Release();
        pIWbemLocator = NULL;
    }

    if (SUCCEEDED(hrCoInitialize))
    {
        CoUninitialize();
    }

    return bGotMemory ? S_OK : E_FAIL;
}
