// ============================================================================
// Files/Graphics_API/Win32/Graphics_DisplayM.cpp
// Win32 Direct3D 9 / Direct3D 9Ex display initialization, adapter enumeration,
// resolution selection, device reset, VSync / manual frame timing, MSAA,
// fullscreen/windowed transitions, and Win32 display mode queries.
// ============================================================================

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

#include "Files/Graphics_API/D3D.h"
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Run/Run_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Support/Support_Timing.h"
#include "GameMaker.h"

// ============================================================================
// External Peer-Module Globals
// ============================================================================

extern char* g_pWindowCaption;

// ============================================================================
// Class Static & Global Definitions
// ============================================================================

int                   Graphics::m_AdapterCount    = 0;
cAdapter*             Graphics::m_pAdapters       = NULL;
int                   Graphics::m_MultisampleAvail = 0;

IDirect3D9*           GR_D3D_Interface            = NULL;
IDirect3D9Ex*         GR_D3D_InterfaceEx          = NULL;
IDirect3DDevice9*     GR_D3D_Device               = NULL;
D3DCAPS9              GR_D3D_Caps;
D3DPRESENT_PARAMETERS g_D3D_Present;
D3DPOOL               g_DefaultPool               = D3DPOOL_DEFAULT;
D3DMULTISAMPLE_TYPE   g_Multisample               = D3DMULTISAMPLE_NONE;
D3DSWAPEFFECT         g_SwapMethod                = (D3DSWAPEFFECT)0;
HWND                  g_hWindow                   = NULL;
int                   g_SceneBegin                = 0;
int                   g_MaxSupportedRTs           = 1;
bool                  g_isXP                      = true;

IDirect3DQuery9*      g_FrameFences[NUM_FRAME_FENCES]      = { NULL };
bool                  g_FrameFenceIssued[NUM_FRAME_FENCES] = { false };
int                   g_CurrFrameFence                     = 0;
bool                  g_bUseFrameFences                    = true;

int64                 avgtime                     = 0;
int64                 mintime                     = 0;
int64                 maxtime                     = 0;
bool                  firsttime                   = true;
int                   numtimes                    = 0;
int64                 prepresenttime              = -1;
int64                 lastprepresenttime          = -1;
int64                 frametimeerror              = 0;

// ============================================================================
// cAdapter Constructor
// ============================================================================

cAdapter::cAdapter()
{
    memset(this, 0, sizeof(cAdapter));
}

// ============================================================================
// Win32 Display Queries, Mode Switching, and Mouse Control
// ============================================================================

void GraphicsMessage(const char* msg)
{
    const char* pCaption = (g_pWindowCaption != NULL) ? g_pWindowCaption : "";
    const char* pMsg     = (msg != NULL) ? msg : "";

    int capLen = MultiByteToWideChar(CP_UTF8, 0, pCaption, -1, NULL, 0);
    wchar_t* pWideCap = (wchar_t*)_alloca((size_t)(capLen * 2 + 2));
    MultiByteToWideChar(CP_UTF8, 0, pCaption, -1, pWideCap, capLen);

    int msgLen = MultiByteToWideChar(CP_UTF8, 0, pMsg, -1, NULL, 0);
    wchar_t* pWideMsg = (wchar_t*)_alloca((size_t)(msgLen * 2 + 2));
    MultiByteToWideChar(CP_UTF8, 0, pMsg, -1, pWideMsg, msgLen);

    MessageBoxW(NULL, pWideMsg, pWideCap, MB_OK | MB_ICONINFORMATION);
}

int Graphics_DisplayWidth()
{
    return GetSystemMetrics(SM_CXSCREEN);
}

int Graphics_DisplayHeight()
{
    return GetSystemMetrics(SM_CYSCREEN);
}

int DisplayFrequency()
{
    DEVMODEW dm;
    memset(&dm, 0, sizeof(dm));
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm))
    {
        return (int)dm.dmDisplayFrequency;
    }
    return -1;
}

int DisplayColorDepth()
{
    DEVMODEW dm;
    memset(&dm, 0, sizeof(dm));
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm))
    {
        return (int)dm.dmBitsPerPel;
    }
    return -1;
}

bool DisplayTest(int w, int h, int freq, int coldepth)
{
    DEVMODEW dm;
    memset(&dm, 0, sizeof(dm));
    dm.dmSize = sizeof(dm);

    if (w > 0)
    {
        dm.dmFields   |= DM_PELSWIDTH;
        dm.dmPelsWidth = (DWORD)w;
    }
    if (h > 0)
    {
        dm.dmFields    |= DM_PELSHEIGHT;
        dm.dmPelsHeight = (DWORD)h;
    }
    if (coldepth > 0)
    {
        dm.dmFields    |= DM_BITSPERPEL;
        dm.dmBitsPerPel = (DWORD)coldepth;
    }
    if (freq > 0)
    {
        dm.dmFields          |= DM_DISPLAYFREQUENCY;
        dm.dmDisplayFrequency = (DWORD)freq;
    }

    return (ChangeDisplaySettingsW(&dm, CDS_TEST) == DISP_CHANGE_SUCCESSFUL);
}

bool DisplaySet(int w, int h, int freq, int coldepth)
{
    DEVMODEW dm;
    memset(&dm, 0, sizeof(dm));
    dm.dmSize = sizeof(dm);

    if (w > 0)
    {
        dm.dmFields   |= DM_PELSWIDTH;
        dm.dmPelsWidth = (DWORD)w;
    }
    if (h > 0)
    {
        dm.dmFields    |= DM_PELSHEIGHT;
        dm.dmPelsHeight = (DWORD)h;
    }
    if (coldepth > 0)
    {
        dm.dmFields    |= DM_BITSPERPEL;
        dm.dmBitsPerPel = (DWORD)coldepth;
    }
    if (freq > 0)
    {
        dm.dmFields          |= DM_DISPLAYFREQUENCY;
        dm.dmDisplayFrequency = (DWORD)freq;
    }

    return (ChangeDisplaySettingsW(&dm, 0) == DISP_CHANGE_SUCCESSFUL);
}

bool DisplaySetSize(int _w, int _h)
{
    DEVMODEW dm;
    memset(&dm, 0, sizeof(dm));
    dm.dmSize = sizeof(dm);

    if (_w > 0)
    {
        dm.dmFields   |= DM_PELSWIDTH;
        dm.dmPelsWidth = (DWORD)_w;
    }
    if (_h > 0)
    {
        dm.dmFields    |= DM_PELSHEIGHT;
        dm.dmPelsHeight = (DWORD)_h;
    }

    return (ChangeDisplaySettingsW(&dm, 0) == DISP_CHANGE_SUCCESSFUL);
}

bool DisplaySetFrequency(int _freq)
{
    DEVMODEW dm;
    memset(&dm, 0, sizeof(dm));
    dm.dmSize = sizeof(dm);

    if (_freq > 0)
    {
        dm.dmFields          |= DM_DISPLAYFREQUENCY;
        dm.dmDisplayFrequency = (DWORD)_freq;
    }

    return (ChangeDisplaySettingsW(&dm, 0) == DISP_CHANGE_SUCCESSFUL);
}

bool DisplaySetColorDepth(int coldepth)
{
    DEVMODEW dm;
    memset(&dm, 0, sizeof(dm));
    dm.dmSize = sizeof(dm);

    if (coldepth > 0)
    {
        dm.dmFields    |= DM_BITSPERPEL;
        dm.dmBitsPerPel = (DWORD)coldepth;
    }

    return (ChangeDisplaySettingsW(&dm, 0) == DISP_CHANGE_SUCCESSFUL);
}

void DisplayReset()
{
}

int DisplayGetMouseX()
{
    POINT pos;
    GetCursorPos(&pos);
    return (int)pos.x;
}

int DisplayGetMouseY()
{
    POINT pos;
    GetCursorPos(&pos);
    return (int)pos.y;
}

void DisplaySetMouse(int _x, int _y)
{
    if (g_bFocus)
    {
        SetCursorPos(_x, _y);
    }
}

void FINALIZE_Graphics_Display()
{
    GraphicsPerf::Quit();
}

// ============================================================================
// Adapter Selection, Multisampling, VSync, and Frame Fences
// ============================================================================

int Graphics::FindCard(char* _str)
{
    (void)_str;
    return 0;
}

void* Graphics::PickResolution(int _width, int _height)
{
    int          count   = Graphics::m_pAdapters[0].m_ResolutionCount;
    sResolution* pList   = Graphics::m_pAdapters[0].m_pResolutions;
    int          deltax  = 999999999;
    int          deltay  = 999999999;
    sResolution* pBest   = NULL;

    for (int i = 0; i < count; ++i)
    {
        int dy = (int)pList[i].height - _height;
        if ((dy >= 0) && (dy < deltay))
        {
            int dx = (int)pList[i].width - _width;
            if ((dx >= 0) && (dx < deltax))
            {
                deltay = dy;
                deltax = dx;
            }
            pBest = &pList[i];
        }
    }

    if (pBest != NULL)
    {
        return pBest;
    }

    double       bestDiff   = 99999999.0;
    sResolution* pFallback  = NULL;
    double       targetArea = (double)(_width * _height);

    for (int i = 0; i < count; ++i)
    {
        double area     = (double)((int)pList[i].width * (int)pList[i].height);
        double areaDiff = fabs(1.0 - area / targetArea);
        if (areaDiff < bestDiff)
        {
            bestDiff  = areaDiff;
            pFallback = &pList[i];
        }
        else if ((areaDiff == bestDiff) && (pList[i].bpp == 32))
        {
            if ((pFallback == NULL) || (pFallback->bpp != 32)
                || (abs(60 - (int)pList[i].freq) < abs(60 - (int)pFallback->freq)))
            {
                pFallback = &pList[i];
            }
        }
    }

    return pFallback;
}

void Graphics::Bail()
{
    Graphics::ReleaseTargetStacks();
    GR_D3D_Device->Release();
    GR_D3D_Interface->Release();
    exit(0);
}

void Graphics::SetMultiSample(int _samples)
{
    switch (_samples)
    {
        case 2:
            g_Multisample = D3DMULTISAMPLE_2_SAMPLES;
            g_SwapMethod  = D3DSWAPEFFECT_DISCARD;
            break;
        case 4:
            g_Multisample = D3DMULTISAMPLE_4_SAMPLES;
            g_SwapMethod  = D3DSWAPEFFECT_DISCARD;
            break;
        case 8:
            g_Multisample = D3DMULTISAMPLE_8_SAMPLES;
            g_SwapMethod  = D3DSWAPEFFECT_DISCARD;
            break;
        case 16:
            g_Multisample = D3DMULTISAMPLE_16_SAMPLES;
            g_SwapMethod  = D3DSWAPEFFECT_DISCARD;
            break;
        default:
            g_Multisample = D3DMULTISAMPLE_NONE;
            g_SwapMethod  = D3DSWAPEFFECT_COPY;
            break;
    }
}

void Graphics::SetVSync(bool _on_off)
{
    g_Sync = _on_off;
}

void InitFrameFences()
{
    if (SUCCEEDED(GR_D3D_Device->CreateQuery(D3DQUERYTYPE_EVENT, NULL)))
    {
        for (int i = 0; i < NUM_FRAME_FENCES; ++i)
        {
            g_FrameFenceIssued[i] = false;
            if (GR_D3D_Device->CreateQuery(D3DQUERYTYPE_EVENT, &g_FrameFences[i]) != D3D_OK)
            {
                g_FrameFences[i]  = NULL;
                g_bUseFrameFences = false;
                return;
            }
        }
    }
    else
    {
        g_bUseFrameFences = false;
    }
}

void FreeFrameFences()
{
    for (int i = 0; i < NUM_FRAME_FENCES; ++i)
    {
        if (g_FrameFences[i] != NULL)
        {
            g_FrameFences[i]->Release();
            g_FrameFences[i] = NULL;
        }
    }
}

void _HandleGraphicsCardSpecificFeatures()
{
    if (g_bVanillaGFX)
    {
        return;
    }

    char pLowerDeviceName[512];
    strcpy(pLowerDeviceName, Graphics::m_pAdapters[0].m_Description);

    int len = (int)strlen(pLowerDeviceName);
    for (int i = 0; i < len; ++i)
    {
        pLowerDeviceName[i] = (char)tolower((unsigned char)pLowerDeviceName[i]);
    }

    if (strstr(pLowerDeviceName, "intel") != NULL)
    {
        g_bManualClear = true;
        g_IntelHWMode  = true;
        init_csol.Output("Switching to manual clears\n");
    }
}

void Graphics::EndInit()
{
}

// ============================================================================
// Window Resizing, Device Reset, Frame Timing, and Scene Lifecycle
// ============================================================================

void Graphics::UpdateWindowSize()
{
    if (!wind_fullscreen && (g_NewCanvasSizeW != -1) && (g_NewCanvasSizeH != -1))
    {
        RECT rcOrig;
        if (GetWindowRect(g_hWindow, &rcOrig))
        {
            RECT rcClient;
            rcClient.left   = rcOrig.left;
            rcClient.top    = rcOrig.top;
            rcClient.right  = rcOrig.left + g_NewCanvasSizeW;
            rcClient.bottom = rcOrig.top + g_NewCanvasSizeH;
            AdjustWindowRectEx(&rcClient, g_WindowedStyle, FALSE, 0);
            SetWindowPos(
                g_hWindow,
                HWND_NOTOPMOST,
                rcOrig.left,
                rcOrig.top,
                rcClient.right - rcClient.left,
                rcClient.bottom - rcClient.top,
                0);
            GR_D3D_Set_Region(g_NewCanvasSizeW, g_NewCanvasSizeH);
        }
    }
}

bool Graphics::GraphicsReset()
{
    bool returningFromFullscreen = false;
    if (!wind_fullscreen && (g_LastWindowWidth != -1))
    {
        returningFromFullscreen = true;
        if (g_NewCanvasSizeW == -1)
        {
            g_NewCanvasSizeW = g_LastWindowWidth;
            g_NewCanvasSizeH = g_LastWindowHeight;
        }
        g_LastWindowWidth  = -1;
        g_LastWindowHeight = -1;
    }

    Graphics::ReleaseTargetStacks();

    D3DDISPLAYMODE d3ddm;
    if ((GR_D3D_Device == NULL)
        || FAILED(GR_D3D_Interface->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &d3ddm)))
    {
        return false;
    }

    DWORD out = 0;
    if (GR_D3D_Interface->CheckDeviceMultiSampleType(
            D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            d3ddm.Format,
            TRUE,
            g_Multisample,
            &out) != D3D_OK)
    {
        g_Multisample = D3DMULTISAMPLE_NONE;
        g_SwapMethod  = D3DSWAPEFFECT_COPY;
    }

    if (g_ManualVSync || g_Sync)
    {
        g_D3D_Present.PresentationInterval = D3DPRESENT_INTERVAL_DEFAULT;
    }
    else
    {
        g_D3D_Present.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    }

    int w = g_DeviceWidth;
    int h = g_DeviceHeight;
    if (g_NewCanvasSizeW != -1)
    {
        w = g_NewCanvasSizeW;
        h = g_NewCanvasSizeH;
    }

    if (wind_fullscreen)
    {
        g_DisableWindowsKey    = true;
        g_D3D_Present.Windowed = FALSE;
        SetWindowLongW(g_hWindow, GWL_STYLE, (LONG)(g_Style | WS_VISIBLE));
        w = (int)Graphics::m_pAdapters[0].m_Width;
        h = (int)Graphics::m_pAdapters[0].m_Height;
        g_DeviceWidth  = w;
        g_DeviceHeight = h;
    }
    else
    {
        g_D3D_Present.Windowed = TRUE;
        if (returningFromFullscreen)
        {
            SetWindowLongW(g_hWindow, GWL_STYLE, (LONG)(g_WindowedStyle | WS_VISIBLE));
        }
        g_DisableWindowsKey = false;
        if (g_NewCanvasSizeW == -1)
        {
            w              = wind_regionwidth;
            h              = wind_regionheight;
            g_ClientWidth  = wind_regionwidth;
            g_ClientHeight = wind_regionheight;
        }
        SendMessageW(g_hWindow, WM_SETICON, ICON_BIG, (LPARAM)g_WindowIcon);
        SendMessageW(g_hWindow, WM_SETICON, ICON_SMALL, (LPARAM)g_WindowSmallIcon);
    }

    g_D3D_Present.BackBufferWidth  = (UINT)w;
    g_D3D_Present.BackBufferHeight = (UINT)h;

    if (g_D3D_Present.SwapEffect != D3DSWAPEFFECT_FLIPEX)
    {
        g_D3D_Present.BackBufferCount = g_ManualVSync ? 2u : 1u;
        g_D3D_Present.SwapEffect      = g_ManualVSync ? D3DSWAPEFFECT_FLIPEX : g_SwapMethod;
    }

    g_D3D_Present.MultiSampleType = g_Multisample;

    HRESULT hr = GR_D3D_Device->Reset(&g_D3D_Present);
    if (FAILED(hr))
    {
        dbg_csol.Output("Reset() Failed: %X\n", hr);
        if (g_ManualVSync)
        {
            g_ManualVSync = false;
            g_D3D_Present.PresentationInterval = g_Sync ? D3DPRESENT_INTERVAL_DEFAULT : D3DPRESENT_INTERVAL_IMMEDIATE;
            g_D3D_Present.SwapEffect           = g_SwapMethod;
            g_D3D_Present.BackBufferCount      = 1;
            hr = GR_D3D_Device->Reset(&g_D3D_Present);
        }

        if (FAILED(hr))
        {
            g_SwapMethod                  = D3DSWAPEFFECT_DISCARD;
            g_D3D_Present.SwapEffect      = D3DSWAPEFFECT_DISCARD;
            g_Multisample                 = D3DMULTISAMPLE_NONE;
            g_D3D_Present.MultiSampleType = D3DMULTISAMPLE_NONE;
            dbg_csol.Output("Change SWAP+Multisample type effect, try Reset() again\n");
            if (FAILED(GR_D3D_Device->Reset(&g_D3D_Present)))
            {
                return false;
            }
        }
    }

    if (g_NewCanvasSizeW != -1)
    {
        if (!wind_fullscreen)
        {
            g_DeviceWidth  = g_NewCanvasSizeW;
            g_DeviceHeight = g_NewCanvasSizeH;
        }
        GR_D3D_Set_Region(g_DeviceWidth, g_DeviceHeight);
    }

    if (wind_fullscreen)
    {
        if (g_NewCanvasSizeW != -1)
        {
            wind_regionwidth  = g_NewCanvasSizeW;
            wind_regionheight = g_NewCanvasSizeH;
        }
    }
    else
    {
        if (g_NewCanvasSizeW != -1)
        {
            wind_regionwidth  = g_NewCanvasSizeW;
            wind_regionheight = g_NewCanvasSizeH;
        }

        g_ClientWidth  = wind_regionwidth;
        g_ClientHeight = wind_regionheight;
        g_DeviceWidth  = wind_regionwidth;
        g_DeviceHeight = wind_regionheight;

        if (!g_DontMoveWindow)
        {
            int screenW = GetSystemMetrics(SM_CXSCREEN);
            int screenH = GetSystemMetrics(SM_CYSCREEN);
            int x       = (screenW - g_DeviceWidth) / 2;
            int y       = (screenH - g_DeviceHeight) / 2;

            RECT rcClient;
            rcClient.left   = x;
            rcClient.top    = y;
            rcClient.right  = x + g_DeviceWidth;
            rcClient.bottom = y + g_DeviceHeight;
            AdjustWindowRectEx(&rcClient, g_WindowedStyle, FALSE, 0);
            SetWindowPos(
                g_hWindow,
                HWND_NOTOPMOST,
                x,
                y,
                rcClient.right - rcClient.left,
                rcClient.bottom - rcClient.top,
                0);
            GR_D3D_Set_Region(g_DeviceWidth, g_DeviceHeight);
        }
    }

    g_DontMoveWindow = false;
    Graphics::Clear(
        0,
        1.0f,
        0,
        (eClearFlags)(eClearFlags_ClearColour | eClearFlags_ClearZBuffer | eClearFlags_ClearStencil));
    g_NewCanvasSizeW = -1;
    g_NewCanvasSizeH = -1;
    GR_D3D_Settings_Init();
    return true;
}

bool Graphics::CheckDoFrameFirst()
{
    if (g_fDoFirstShow)
    {
        int count = ((g_InitialScreenFlags & 0x4000) != 0) ? 1 : 10;
        for (int i = 0; i < count; ++i)
        {
            ShowWindow((HWND)g_pMainWindow, SW_SHOW);
            UpdateWindow((HWND)g_pMainWindow);
            ProcessMessages();
        }
        g_fDoFirstShow = false;
        return true;
    }
    return false;
}

void DoFrameTiming()
{
    if (!g_ManualVSync || !g_Sync || (g_DoReset == 1))
    {
        return;
    }

    lastprepresenttime = prepresenttime;

    float vsynctime = 16666.666f;
    if ((Graphics::m_AdapterCount > 0) && (Graphics::m_pAdapters[0].m_Frequency > 0))
    {
        vsynctime = (float)(1000000.0 / (double)Graphics::m_pAdapters[0].m_Frequency);
        if (Graphics::m_pAdapters[0].m_bInterlaced)
        {
            vsynctime = (float)((double)vsynctime * 0.5);
        }
    }

    int64 now = Timing_Time();
    if (prepresenttime == -1)
    {
        prepresenttime = now;
    }

    int64 frameDiff      = now - prepresenttime;
    int64 idealframetime = (int64)(1000000.0 / (double)g_RoomSpeed);

    if ((frameDiff - frametimeerror) < idealframetime)
    {
        int64 sleepTime = (int64)((double)idealframetime - ((double)vsynctime * 0.9) - (double)frameDiff + (double)frametimeerror);
        float slpF = (float)sleepTime;
        if (slpF < 0.0f)
        {
            slpF = 0.0f;
        }
        sleepTime = (int64)slpF;
        slpF = (float)sleepTime;
        if (slpF > 1000000.0f)
        {
            slpF = 1000000.0f;
        }
        Timing_Wait((int64)slpF);

        D3DRASTER_STATUS ras;
        memset(&ras, 0, sizeof(ras));
        if (GR_D3D_Device->GetRasterStatus(0, &ras) == D3D_OK)
        {
            while (!ras.InVBlank && (GR_D3D_Device->GetRasterStatus(0, &ras) == D3D_OK))
            {
            }
        }
    }

    int64 after = Timing_Time();
    prepresenttime = after;

    if (lastprepresenttime != -1)
    {
        int64 frameDelta = after - lastprepresenttime;
        frametimeerror += (idealframetime - frameDelta);

        int64 maxErr = (int64)vsynctime;
        if (frametimeerror >= maxErr)
        {
            frametimeerror = maxErr;
        }
        if (frametimeerror <= -maxErr)
        {
            frametimeerror = -maxErr;
        }
    }
}

bool Graphics::Flip()
{
    Graphics::CheckDoFrameFirst();
    return SUCCEEDED(GR_D3D_Device->Present(NULL, NULL, NULL, NULL));
}

void Graphics::SceneBegin()
{
    if ((GR_D3D_Device != NULL) && (g_SceneBegin == 0))
    {
        HRESULT hr = GR_D3D_Device->TestCooperativeLevel();
        if ((!g_isXP && (hr == D3DERR_DEVICELOST)) || (hr == D3DERR_DEVICENOTRESET))
        {
            GR_D3D_Reset();
        }

        GR_D3D_Device->BeginScene();
        Graphics::ReleaseTargetStacks();

        RECT rcClient;
        GetClientRect(g_hWindow, &rcClient);
        g_ClientWidth  = (int)(rcClient.right - rcClient.left);
        g_ClientHeight = (int)(rcClient.bottom - rcClient.top);

        GraphicsPerf::BeginFrame();
        ++g_SceneBegin;
    }
}

void Graphics::SceneEnd()
{
    if ((GR_D3D_Device != NULL) && (g_SceneBegin == 1))
    {
        Graphics::Flush();
        GraphicsPerf::EndFrame();
        Graphics::GetTiming();
        --g_SceneBegin;

        Graphics::Flush();
        if (targetSP != 1)
        {
            targetSP = 0;
        }
        Graphics::RestoreRenderTarget();
        Graphics::Flush();
        Graphics::ResetVBuffers();

        GR_D3D_Device->EndScene();
        Graphics::ReleaseTargetStacks();
    }
}

bool Graphics::ShadersSupported()
{
    return (((uint16)GR_D3D_Caps.VertexShaderVersion >= 0x0200u)
         && ((uint16)GR_D3D_Caps.PixelShaderVersion >= 0x0200u));
}

void ExitFullScreen()
{
    Graphics::CheckDoFrameFirst();
    if (wind_fullscreen)
    {
        bool wasInScene = false;
        wind_fullscreen = false;
        if (g_SceneBegin > 0)
        {
            GR_D3D_Finish_Frame(false);
            wasInScene = true;
        }
        Graphics::GraphicsReset();
        if (wasInScene)
        {
            GR_D3D_Start_Frame();
        }
    }
}

// ============================================================================
// Direct3D 9 Adapter Enumeration & Device Creation
// ============================================================================

void Graphics::EnumerateAdapters()
{
    int outcounter = 0;
    Graphics::m_AdapterCount = (int)GR_D3D_Interface->GetAdapterCount();
    Graphics::m_pAdapters    = new cAdapter[Graphics::m_AdapterCount];

    for (int uAdapterIndex = 0; uAdapterIndex < Graphics::m_AdapterCount; ++uAdapterIndex)
    {
        cAdapter* pAdapter = &Graphics::m_pAdapters[outcounter];
        memset(pAdapter, 0, sizeof(cAdapter));

        GR_D3D_Interface->GetDeviceCaps((UINT)uAdapterIndex, D3DDEVTYPE_HAL, &pAdapter->m_Caps);
        if (pAdapter->m_Caps.DeviceType != D3DDEVTYPE_HAL)
        {
            continue;
        }

        D3DADAPTER_IDENTIFIER9 Identifier;
        GR_D3D_Interface->GetAdapterIdentifier((UINT)uAdapterIndex, 0, &Identifier);

        strcpy_s(pAdapter->m_Description, sizeof(pAdapter->m_Description), Identifier.Description);
        strcpy_s(pAdapter->m_DeviceName, sizeof(pAdapter->m_DeviceName), Identifier.DeviceName);

        size_t numConverted = 0;
        mbstowcs_s(
            &numConverted,
            pAdapter->m_DeviceNameW,
            512,
            Identifier.DeviceName,
            strlen(Identifier.DeviceName));

        pAdapter->m_NumHeads     = pAdapter->m_Caps.NumberOfAdaptersInGroup;
        pAdapter->m_AdapterIndex = (unsigned int)uAdapterIndex;

        DEVMODEW DeviceInfo;
        memset(&DeviceInfo, 0, sizeof(DeviceInfo));
        DeviceInfo.dmSize        = sizeof(DeviceInfo);
        DeviceInfo.dmDriverExtra = 0;

        if (EnumDisplaySettingsExW(pAdapter->m_DeviceNameW, ENUM_CURRENT_SETTINGS, &DeviceInfo, 0))
        {
            pAdapter->m_PosX        = (int)DeviceInfo.dmPosition.x;
            pAdapter->m_PosY        = (int)DeviceInfo.dmPosition.y;
            pAdapter->m_Width       = (unsigned int)DeviceInfo.dmPelsWidth;
            pAdapter->m_Height      = (unsigned int)DeviceInfo.dmPelsHeight;
            pAdapter->m_BPP         = (unsigned int)DeviceInfo.dmBitsPerPel;
            pAdapter->m_Frequency   = (unsigned int)DeviceInfo.dmDisplayFrequency;
            pAdapter->m_hMonitor    = GR_D3D_Interface->GetAdapterMonitor((UINT)uAdapterIndex);
            pAdapter->m_bInterlaced = ((DeviceInfo.dmFields & DM_DISPLAYFLAGS) != 0)
                                   && ((DeviceInfo.dmDisplayFlags & DM_INTERLACED) != 0);
        }
        else
        {
            pAdapter->m_PosX        = 0;
            pAdapter->m_PosY        = 0;
            pAdapter->m_Width       = 640;
            pAdapter->m_Height      = 480;
            pAdapter->m_BPP         = 8;
            pAdapter->m_Frequency   = 60;
            pAdapter->m_hMonitor    = GR_D3D_Interface->GetAdapterMonitor((UINT)uAdapterIndex);
            pAdapter->m_bInterlaced = false;
        }

        // First pass: count 16-bit and 32-bit modes.
        int   modeCount = 0;
        DWORD modeIdx   = 0;
        memset(&DeviceInfo, 0, sizeof(DeviceInfo));
        DeviceInfo.dmSize        = sizeof(DeviceInfo);
        DeviceInfo.dmDriverExtra = 0;

        while (EnumDisplaySettingsExW(pAdapter->m_DeviceNameW, modeIdx, &DeviceInfo, 0))
        {
            if ((DeviceInfo.dmBitsPerPel == 32) || (DeviceInfo.dmBitsPerPel == 16))
            {
                ++modeCount;
            }
            ++modeIdx;
            memset(&DeviceInfo, 0, sizeof(DeviceInfo));
            DeviceInfo.dmSize        = sizeof(DeviceInfo);
            DeviceInfo.dmDriverExtra = 0;
        }

        pAdapter->m_ResolutionCount = modeCount;
        pAdapter->m_pResolutions    = (sResolution*)MemoryManager::Alloc(
            (size_t)modeCount * sizeof(sResolution),
            __FILE__,
            __LINE__,
            true);

        // Second pass: populate resolution table.
        sResolution* pRes = pAdapter->m_pResolutions;
        modeIdx = 0;
        memset(&DeviceInfo, 0, sizeof(DeviceInfo));
        DeviceInfo.dmSize        = sizeof(DeviceInfo);
        DeviceInfo.dmDriverExtra = 0;

        while (EnumDisplaySettingsExW(pAdapter->m_DeviceNameW, modeIdx, &DeviceInfo, 0))
        {
            if ((DeviceInfo.dmBitsPerPel == 32) || (DeviceInfo.dmBitsPerPel == 16))
            {
                pRes->width        = (short)DeviceInfo.dmPelsWidth;
                pRes->height       = (short)DeviceInfo.dmPelsHeight;
                pRes->bpp          = (unsigned char)DeviceInfo.dmBitsPerPel;
                pRes->freq         = (unsigned char)DeviceInfo.dmDisplayFrequency;
                pRes->modeIndex    = (unsigned short)modeIdx;
                pRes->adapterIndex = pAdapter->m_AdapterIndex;
                ++pRes;
            }
            ++modeIdx;
            memset(&DeviceInfo, 0, sizeof(DeviceInfo));
            DeviceInfo.dmSize        = sizeof(DeviceInfo);
            DeviceInfo.dmDriverExtra = 0;
        }

        if (pAdapter->m_Width < pAdapter->m_Height)
        {
            pAdapter->m_Flags |= eAdapterFlags_Portrait;
        }

        pAdapter->m_pMasterAdapter = NULL;
        pAdapter->m_pNextHead      = NULL;
        if (pAdapter->m_Caps.NumberOfAdaptersInGroup == 0)
        {
            pAdapter->m_Flags         |= eAdapterFlags_SlaveHead;
            pAdapter->m_MasterOrdinal  = pAdapter->m_Caps.MasterAdapterOrdinal;
        }

        ++outcounter;
    }

    Graphics::m_AdapterCount = outcounter;

    // Link slave heads to their master adapter head list.
    for (int i = 0; i < Graphics::m_AdapterCount; ++i)
    {
        cAdapter* pSlave = &Graphics::m_pAdapters[i];
        if ((pSlave->m_Flags & eAdapterFlags_SlaveHead) != 0)
        {
            for (int j = 0; j < outcounter; ++j)
            {
                if ((j != i) && (Graphics::m_pAdapters[j].m_AdapterIndex == pSlave->m_MasterOrdinal))
                {
                    cAdapter* pMaster      = &Graphics::m_pAdapters[j];
                    pSlave->m_pMasterAdapter = pMaster;
                    pSlave->m_pNextHead      = pMaster->m_pNextHead;
                    pMaster->m_pNextHead     = pSlave;
                }
            }
        }
    }
}

bool Graphics::OpenWindow(void* _window, int _width, int _height, int _screen_flags)
{
    g_hWindow = (HWND)_window;

    HMODULE hDwm = LoadLibraryW(L"dwmapi.dll");
    if (hDwm != NULL)
    {
        init_csol.Output("Enable DwmEnableMMCSS\n");
        typedef HRESULT (WINAPI *PFN_DwmEnableMMCSS)(BOOL);
        PFN_DwmEnableMMCSS pfnDwmEnableMMCSS = (PFN_DwmEnableMMCSS)GetProcAddress(hDwm, "DwmEnableMMCSS");
        if (pfnDwmEnableMMCSS != NULL)
        {
            pfnDwmEnableMMCSS(TRUE);
        }
        g_isXP = false;
    }
    else if (g_isXP)
    {
        g_ManualVSync = false;
    }

    g_Sync = false;
    bool   bVSyncRequested = ((_screen_flags & 2) != 0);
    UINT   present_speed   = D3DPRESENT_INTERVAL_IMMEDIATE;

    if (g_ManualVSync)
    {
        present_speed = D3DPRESENT_INTERVAL_DEFAULT;
        if (bVSyncRequested)
        {
            g_Sync = true;
        }
    }
    else if (bVSyncRequested)
    {
        present_speed = D3DPRESENT_INTERVAL_DEFAULT;
        g_Sync        = true;
    }

    g_InterpolatePixels = ((_screen_flags & 8) != 0);
    for (int i = 0; i < 8; ++i)
    {
        set_texlinear[i] = g_InterpolatePixels;
    }

    DWORD option_flags = D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE;
    if (((_screen_flags & 4) != 0) || g_SoftwareVertexProcessing)
    {
        option_flags = D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE;
    }

    g_KeepAspectRatio = ((_screen_flags & 0x10) != 0);

    if (g_isXP)
    {
        init_csol.Output("Create D3D9 interface\n");
        GR_D3D_Interface = Direct3DCreate9(D3D_SDK_VERSION);
        if (GR_D3D_Interface == NULL)
        {
            GraphicsMessage("Failed to create Direct3D 9 device");
            return false;
        }
        GR_D3D_InterfaceEx = NULL;
        g_DefaultPool      = D3DPOOL_MANAGED;
    }
    else
    {
        init_csol.Output("Create D3D9Ex interface\n");
        Direct3DCreate9Ex(D3D_SDK_VERSION, &GR_D3D_InterfaceEx);
        if (GR_D3D_InterfaceEx == NULL)
        {
            GraphicsMessage("Failed to create Direct3D 9ex device");
            return false;
        }
        GR_D3D_Interface = (IDirect3D9*)GR_D3D_InterfaceEx;
        g_DefaultPool    = D3DPOOL_DEFAULT;
    }

    init_csol.Output("Enumerate Adapters\n");
    Graphics::EnumerateAdapters();
    _HandleGraphicsCardSpecificFeatures();

    sResolution* pRes         = (sResolution*)Graphics::PickResolution(_width, _height);
    UINT         adapterIndex = (pRes != NULL) ? pRes->adapterIndex : D3DADAPTER_DEFAULT;

    UINT width  = (UINT)_width;
    UINT height = (UINT)_height;
    bool bFullscreen = ((_screen_flags & 1) != 0);
    if (bFullscreen)
    {
        width  = Graphics::m_pAdapters[0].m_Width;
        height = Graphics::m_pAdapters[0].m_Height;
    }

    init_csol.Output("Selected Resolution: %dx%d\n", width, height);
    init_csol.Output("Prepare to create device\n");

    memset(&g_D3D_Present, 0, sizeof(g_D3D_Present));
    if (g_ManualVSync)
    {
        g_D3D_Present.BackBufferCount = 2;
        g_D3D_Present.SwapEffect      = D3DSWAPEFFECT_FLIPEX;
    }
    else
    {
        g_D3D_Present.BackBufferCount = 1;
        g_D3D_Present.SwapEffect      = D3DSWAPEFFECT_COPY;
    }

    g_D3D_Present.PresentationInterval   = present_speed;
    g_D3D_Present.BackBufferFormat       = D3DFMT_A8R8G8B8;
    g_D3D_Present.BackBufferWidth        = width;
    g_D3D_Present.BackBufferHeight       = height;
    g_D3D_Present.EnableAutoDepthStencil = TRUE;
    g_D3D_Present.AutoDepthStencilFormat = D3DFMT_D24S8;
    g_D3D_Present.MultiSampleType        = D3DMULTISAMPLE_NONE;

    g_Multisample = D3DMULTISAMPLE_NONE;
    g_SwapMethod  = g_D3D_Present.SwapEffect;

    if (bFullscreen)
    {
        g_D3D_Present.Windowed = FALSE;
        wind_fullscreen        = true;
        g_DisableWindowsKey    = true;
    }
    else
    {
        g_D3D_Present.Windowed = TRUE;
        wind_fullscreen        = false;
        g_DisableWindowsKey    = false;
    }

    init_csol.Output(
        "Creating D3D device - ARGB=32bit, D24S8, SwapEffect=Copy, %s\n",
        ((option_flags & D3DCREATE_SOFTWARE_VERTEXPROCESSING) != 0)
            ? "Software vertex processing"
            : "Hardware vertex processing");

    HRESULT hr = GR_D3D_Interface->CreateDevice(
        adapterIndex,
        D3DDEVTYPE_HAL,
        g_hWindow,
        option_flags,
        &g_D3D_Present,
        &GR_D3D_Device);

    if (FAILED(hr))
    {
        if (g_ManualVSync)
        {
            g_ManualVSync                      = false;
            g_D3D_Present.PresentationInterval = bVSyncRequested ? D3DPRESENT_INTERVAL_DEFAULT : D3DPRESENT_INTERVAL_IMMEDIATE;
            g_D3D_Present.BackBufferCount      = 1;
            g_D3D_Present.SwapEffect           = D3DSWAPEFFECT_COPY;

            hr = GR_D3D_Interface->CreateDevice(
                adapterIndex,
                D3DDEVTYPE_HAL,
                g_hWindow,
                option_flags,
                &g_D3D_Present,
                &GR_D3D_Device);
        }

        if (FAILED(hr))
        {
            g_D3D_Present.AutoDepthStencilFormat = D3DFMT_D16;
            g_D3D_Present.SwapEffect             = D3DSWAPEFFECT_DISCARD;
            init_csol.Output("Creating D3D device - ARGB=32bit, D16, SwapEffect=Discard, Software Vertex Processing\n");

            if (FAILED(GR_D3D_Interface->CreateDevice(
                    adapterIndex,
                    D3DDEVTYPE_HAL,
                    g_hWindow,
                    D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE,
                    &g_D3D_Present,
                    &GR_D3D_Device)))
            {
                GraphicsMessage(
                    "Failed to create Direct3D Device. Please check that your drivers are up-to-date. "
                    "Alternatively try switching your computer to a lower resolution to reduce graphics memory requirements.");
                exit(-1);
            }
        }
    }

    g_GraphicsInitialised = true;

    init_csol.Output("Creating screen render target\n");
    g_DeviceWidth  = (int)width;
    g_DeviceHeight = (int)height;

    init_csol.Output("Get Device Caps\n");
    GR_D3D_Device->GetDeviceCaps(&GR_D3D_Caps);

    Graphics::m_MultisampleAvail = 0;
    DWORD out = 0;
    if (GR_D3D_Interface->CheckDeviceMultiSampleType(
            D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            g_D3D_Present.BackBufferFormat,
            TRUE,
            D3DMULTISAMPLE_2_SAMPLES,
            &out) == D3D_OK)
    {
        Graphics::m_MultisampleAvail |= 2;
    }
    if (GR_D3D_Interface->CheckDeviceMultiSampleType(
            D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            g_D3D_Present.BackBufferFormat,
            TRUE,
            D3DMULTISAMPLE_4_SAMPLES,
            &out) == D3D_OK)
    {
        Graphics::m_MultisampleAvail |= 4;
    }
    if (GR_D3D_Interface->CheckDeviceMultiSampleType(
            D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            g_D3D_Present.BackBufferFormat,
            TRUE,
            D3DMULTISAMPLE_8_SAMPLES,
            &out) == D3D_OK)
    {
        Graphics::m_MultisampleAvail |= 8;
    }
    if (GR_D3D_Interface->CheckDeviceMultiSampleType(
            D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            g_D3D_Present.BackBufferFormat,
            TRUE,
            D3DMULTISAMPLE_16_SAMPLES,
            &out) == D3D_OK)
    {
        Graphics::m_MultisampleAvail |= 16;
    }

    g_MaxSupportedRTs = 4;
    if (GR_D3D_Caps.NumSimultaneousRTs <= 4)
    {
        g_MaxSupportedRTs = (int)GR_D3D_Caps.NumSimultaneousRTs;
    }

    g_NewCanvasSizeW = -1;
    g_NewCanvasSizeH = -1;
    init_csol.Output("Graphics initialisation end...\n");
    return true;
}
