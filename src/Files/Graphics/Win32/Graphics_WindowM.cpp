// ============================================================================
// Files/Graphics/Win32/Graphics_WindowM.cpp
// Win32 desktop window management: fullscreen state, UTF-8 caption updates,
// centering, client/window positioning and sizing, multi-monitor visible work
// area rects, pointer warping, paint refresh, and Win32 cursor selection.
// ============================================================================

#include <stdlib.h>
#include <malloc.h>

#include "Files/Graphics_API/D3D.h"
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Option/Option_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Run/Run_Main.h"
#include "Files/Graphics/Graphics_D3D.h"
#include "Files/Graphics/Graphics_Window.h"

class TForm;

// ============================================================================
// External Peer-Module Globals
// ============================================================================

extern char* g_pWindowCaption;

// ============================================================================
// File-Scope Globals
// ============================================================================

TForm* wind_window             = NULL;
bool   wind_fullscreen         = false;
bool   wind_actuallyfullscreen = false;
bool   wind_sizeable           = true;
int    g_LastWindowWidth       = -1;
int    g_LastWindowHeight      = -1;

// ============================================================================
// Window Fullscreen, Limits, Caption, and Geometry
// ============================================================================

void GR_Window_Set_FullScreen(bool full)
{
    if (wind_fullscreen != full)
    {
        if (!wind_fullscreen)
        {
            g_LastWindowWidth  = g_DeviceWidth;
            g_LastWindowHeight = g_DeviceHeight;
        }
        wind_fullscreen         = full;
        wind_actuallyfullscreen = full;
        g_DoReset               = 1;
    }
}

void GR_Window_Set_Min_WidthM(int width)
{
    (void)width;
}

void GR_Window_Set_Max_WidthM(int width)
{
    (void)width;
}

void GR_Window_Set_Min_HeightM(int ht)
{
    (void)ht;
}

void GR_Window_Set_Max_HeightM(int ht)
{
    (void)ht;
}

bool GR_Window_Get_FullScreen()
{
    return wind_fullscreen;
}

void GR_Window_Set_CaptionM(String cap, bool _force)
{
    (void)cap;
    if (((g_IDE_Version > 1) && (g_IDE_Version <= 3)) || _force)
    {
        const char* pCaption = (g_pWindowCaption != NULL) ? g_pWindowCaption : "";
        int wideLen = MultiByteToWideChar(CP_UTF8, 0, pCaption, -1, NULL, 0);
        if (wideLen > 0)
        {
            wchar_t* pWide = (wchar_t*)_alloca((size_t)(wideLen * 2 + 2));
            MultiByteToWideChar(CP_UTF8, 0, pCaption, -1, pWide, wideLen);
            SetWindowTextW((HWND)g_pMainWindow, pWide);
        }
    }
}

void GR_Window_Center()
{
    int screenW = (int)Graphics::m_pAdapters[0].m_Width;
    int screenH = (int)Graphics::m_pAdapters[0].m_Height;

    RECT cr;
    GetWindowRect((HWND)g_pMainWindow, &cr);

    int winW = cr.right - cr.left;
    int winH = cr.bottom - cr.top;
    MoveWindow(
        (HWND)g_pMainWindow,
        (screenW - winW) / 2,
        (screenH - winH) / 2,
        winW,
        winH,
        FALSE);
}

void GR_Window_Set_Position(int x, int y)
{
    int captionHeight = GetSystemMetrics(SM_CYCAPTION);
    if ((g_InitialScreenFlags & 0x4000) != 0)
    {
        captionHeight = 0;
    }

    RECT rcClient;
    RECT rcWind;
    GetClientRect((HWND)g_pMainWindow, &rcClient);
    GetWindowRect((HWND)g_pMainWindow, &rcWind);

    int borderX = ((rcWind.right - rcWind.left) - rcClient.right) / 2;
    MoveWindow(
        (HWND)g_pMainWindow,
        x - borderX,
        y - borderX - captionHeight,
        rcWind.right - rcWind.left,
        rcWind.bottom - rcWind.top,
        FALSE);
}

int GR_Window_Get_X()
{
    RECT cr;
    POINT cp;
    GetClientRect((HWND)g_pMainWindow, &cr);
    cp.x = cr.left;
    cp.y = cr.top;
    ClientToScreen((HWND)g_pMainWindow, &cp);
    return (int)cp.x;
}

int GR_Window_Get_Y()
{
    RECT cr;
    POINT cp;
    GetClientRect((HWND)g_pMainWindow, &cr);
    cp.x = cr.left;
    cp.y = cr.top;
    ClientToScreen((HWND)g_pMainWindow, &cp);
    return (int)cp.y;
}

int GR_Window_Get_Width()
{
    RECT rc;
    if (GetClientRect((HWND)g_pMainWindow, &rc))
    {
        return (int)(rc.right - rc.left);
    }

    dbg_csol.Output("GetClientRect failed (%d)\n", GetLastError());
    return 0;
}

int GR_Window_Get_Height()
{
    RECT rc;
    GetClientRect((HWND)g_pMainWindow, &rc);
    return (int)(rc.bottom - rc.top);
}

int GR_Display_Get_Visible_Rects(double x1, double y1, double x2, double y2, double** res)
{
    int ret = Graphics::m_AdapterCount;
    if (ret <= 0)
    {
        *res = NULL;
        return ret;
    }

    double* pOut = (double*)MemoryManager::Alloc(
        (size_t)ret * 8 * sizeof(double),
        __FILE__,
        __LINE__,
        true);
    *res = pOut;

    for (int i = 0; i < ret; ++i)
    {
        double* pEntry = pOut + i * 8;
        pEntry[0] = 0.0;
        pEntry[1] = 0.0;
        pEntry[2] = 0.0;
        pEntry[3] = 0.0;
        pEntry[4] = 0.0;
        pEntry[5] = 0.0;
        pEntry[6] = 0.0;
        pEntry[7] = 0.0;

        MONITORINFO moninf;
        moninf.cbSize = sizeof(MONITORINFO);
        if (GetMonitorInfoW(Graphics::m_pAdapters[i].m_hMonitor, &moninf))
        {
            double left   = (double)moninf.rcWork.left;
            double top    = (double)moninf.rcWork.top;
            double right  = (double)moninf.rcWork.right;
            double bottom = (double)moninf.rcWork.bottom;

            pEntry[4] = left;
            pEntry[5] = top;
            pEntry[6] = right;
            pEntry[7] = bottom;

            if ((x2 > left) && (right > x1) && (y2 > top) && (bottom > y1))
            {
                pEntry[0] = (x1 > left)   ? x1 : left;
                pEntry[1] = (y1 > top)    ? y1 : top;
                pEntry[2] = (x2 < right)  ? x2 : right;
                pEntry[3] = (y2 < bottom) ? y2 : bottom;
            }
        }
    }

    return ret;
}

void GR_Window_Mouse_Set(int _x, int _y)
{
    if (g_bFocus)
    {
        RECT rc;
        rc.left   = _x;
        rc.top    = _y;
        rc.right  = 0;
        rc.bottom = 0;
        if (MapWindowPoints((HWND)g_pMainWindow, NULL, (LPPOINT)&rc, 2) != 0)
        {
            SetCursorPos(rc.left, rc.top);
        }
        else
        {
            GetWindowRect((HWND)g_pMainWindow, &rc);
            SetCursorPos(_x + rc.left, _y + rc.top);
        }
    }
}

void GameMaker_PaintEvent(void* _hwnd)
{
    (void)_hwnd;
    GR_D3D_Refresh();
}

// ============================================================================
// Cursor Selection & Window Sizing
// ============================================================================

int GR_Window_Get_Cursor()
{
    return gMainWindowCursor;
}

void GR_Window_Set_Cursor(int curs)
{
    gMainWindowCursor = curs;
    if ((curs < -22) || (curs > 0))
    {
        return;
    }

    int idx = 0;
    switch (curs)
    {
        case 0:    // crDefault
        case -2:   // crArrow
            idx = 0;
            break;
        case -1:   // crNone
        case -5:   // crSize
            idx = 1;
            break;
        case -3:   // crCross
            idx = 2;
            break;
        case -4:   // crBeam
            idx = 3;
            break;
        case -6:   // crSizeNESW
            idx = 4;
            break;
        case -7:   // crSizeNS
            idx = 5;
            break;
        case -8:   // crSizeNWSE
            idx = 6;
            break;
        case -9:   // crSizeWE
            idx = 7;
            break;
        case -10:  // crUpArrow
            idx = 8;
            break;
        case -11:  // crHourGlass
            idx = 9;
            break;
        case -12:  // crDrag
        case -21:  // crHandPoint
            idx = 10;
            break;
        case -13:  // crNoDrop
        case -14:  // crHSplit
        case -15:  // crVSplit
        case -16:  // crMultiDrag
        case -17:  // crSQLWait
        case -18:  // crNo
            idx = 11;
            break;
        case -19:  // crAppStart
            idx = 12;
            break;
        case -20:  // crHelp
            idx = 13;
            break;
        case -22:  // crSizeAll
            idx = 14;
            break;
        default:
            return;
    }

    if (option_showcursor)
    {
        g_ActualCursor = g_Cursors[idx];
        SetCursor(g_ActualCursor);
    }
}

void GR_Window_Set_Size(int w, int h)
{
    if ((w > 0) && (h > 0))
    {
        int curW = GR_Window_Get_Width();
        RECT rc;
        GetClientRect((HWND)g_pMainWindow, &rc);
        int curH = (int)(rc.bottom - rc.top);

        g_NewCanvasSizeW = w;
        g_NewCanvasSizeH = h;
        if (((w != curW) || (h != curH)) && !wind_fullscreen && (g_DoReset <= 10) && (g_DoReset != 1))
        {
            g_DoReset = 10;
        }
    }
}
