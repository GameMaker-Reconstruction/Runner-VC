// ============================================================================
// Files/Platform/Win32/TFormM.cpp
// Win32 desktop window creation, window procedure, keyboard/mouse input
// forwarding, low-level keyboard hook, cursor table, and focus helpers.
// ============================================================================

#include "Files/Platform/Win32/TFormM.h"

#include "GameMaker.h"
#include "resource.h"
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Function/YoYo_Functions.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/IO/IO_Main.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Option/Option_Main.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Main.h"
#include "Files/Runner/Runner_Form.h"

// Win32 input callbacks implemented in Files/IO/Win32/IO_MainM.cpp
extern void TCallback_FormKeyDown(unsigned int* Key, int Shift, bool Repeating);
extern void TCallback_FormKeyUp(unsigned int* Key, int Shift);
extern void TCallback_FormKeyPress(unsigned int* Key);
extern void TCallback_FormMouseWheelUp(int Shift, YYPOINT MousePos, bool* Handled);
extern void TCallback_FormMouseWheelDown(int Shift, YYPOINT MousePos, bool* Handled);

// DirectInput / Gamepad / Joystick hooks
extern void SetupGamepadStructures();
extern int  SetupDirectInput();
extern void PollDirectInputConnections();
extern void PollGamepadConnections();
extern void PollJoystickConnections();

// Window dimension cache owned by Files/Graphics/Win32/Graphics_WindowM.cpp
extern int g_LastWindowWidth;
extern int g_LastWindowHeight;

// ============================================================================
// Globals
// ============================================================================

void*   g_pMainWindow       = NULL;
uint32  g_Style             = 0;
uint32  g_WindowedStyle     = 0;
int     g_ClientWidth       = 640;
int     g_ClientHeight      = 480;
int     g_WindowWidth       = 640;
int     g_WindowHeight      = 480;
int     g_WindowClientX     = 0;
int     g_WindowClientY     = 0;
int     g_LastResizeWidth   = 0;
int     g_LastResizeHeight  = 0;
bool    g_Visible           = true;
bool    g_SizingStart       = false;
bool    g_FirstWMSize       = true;
bool    g_DisableWindowsKey = false;
bool    g_bFocus            = true;
int     keycode             = 0;
int     mouseDownCount      = 0;
HHOOK   hook_keys           = NULL;
HICON   g_WindowIcon        = NULL;
HICON   g_WindowSmallIcon   = NULL;
HCURSOR g_ActualCursor      = NULL;
HCURSOR g_Cursors[16]       = { 0 };

// ============================================================================
// Low-level keyboard hook & input helpers
// ============================================================================

LRESULT CALLBACK LLKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION)
    {
        switch (wParam)
        {
            case WM_KEYDOWN:
            case WM_KEYUP:
            case WM_SYSKEYDOWN:
            case WM_SYSKEYUP:
            {
                if (g_bFocus)
                {
                    KBDLLHOOKSTRUCT* pHook = (KBDLLHOOKSTRUCT*)lParam;
                    if ((pHook->vkCode == VK_LWIN || pHook->vkCode == VK_RWIN) && g_DisableWindowsKey)
                    {
                        return 1;
                    }
                    if ((pHook->flags & LLKHF_ALTDOWN) != 0 && pHook->vkCode == VK_F4)
                    {
                        Run_Running = false;
                        Run_Exit    = true;
                        return 1;
                    }
                }
                break;
            }
            default:
                break;
        }
    }

    return CallNextHookEx(hook_keys, nCode, wParam, lParam);
}

int CalcShiftState(unsigned int& nChar)
{
    (void)nChar;
    int st = 0;
    if ((GetKeyState(VK_SHIFT) & 0x80) != 0)
    {
        st |= 1;
    }
    if ((GetKeyState(VK_MENU) & 0x80) != 0)
    {
        st |= 2;
    }
    if ((GetKeyState(VK_CONTROL) & 0x80) != 0)
    {
        st |= 4;
    }
    return st;
}

void OnKeyDown(unsigned int nChar, bool _repeating)
{
    int st = CalcShiftState(nChar);
    TCallback_FormKeyDown(&nChar, st, _repeating);
}

void OnKeyUp(unsigned int nChar)
{
    int st = CalcShiftState(nChar);
    TCallback_FormKeyUp(&nChar, st);
}

void OnMouseDown(HWND hWnd, unsigned int _message, unsigned int _wParam, long _lParam)
{
    (void)_wParam;
    int button = 1;
    if (_message == WM_RBUTTONDOWN)
    {
        button = 2;
    }
    else if (_message == WM_MBUTTONDOWN)
    {
        button = 3;
    }

    if (++mouseDownCount == 1)
    {
        SetCapture(hWnd);
    }

    TCallback_FormMouseDown(button, (int)(unsigned short)LOWORD(_lParam), (int)(short)HIWORD(_lParam));
}

void OnMouseUp(unsigned int _message, unsigned int _wParam, long _lParam)
{
    (void)_wParam;
    int button = 1;
    if (_message == WM_RBUTTONUP || _message == WM_NCRBUTTONUP)
    {
        button = 2;
    }
    else if (_message == WM_MBUTTONUP || _message == WM_NCMBUTTONUP)
    {
        button = 3;
    }

    if (--mouseDownCount <= 0)
    {
        mouseDownCount = 0;
        ReleaseCapture();
    }

    TCallback_FormMouseUp(button, (int)(unsigned short)LOWORD(_lParam), (int)(short)HIWORD(_lParam));
}

bool OnMouseWheel(unsigned int nFlags, short zDelta, unsigned int point)
{
    bool Handled = false;
    int st = 0;

    if ((nFlags & MK_SHIFT) != 0)
    {
        st |= 0x01;
    }
    if ((GetKeyState(VK_MENU) & 0x80) != 0)
    {
        st |= 0x02;
    }
    if ((nFlags & MK_CONTROL) != 0)
    {
        st |= 0x04;
    }
    if ((nFlags & MK_LBUTTON) != 0)
    {
        st |= 0x08;
    }
    if ((nFlags & MK_RBUTTON) != 0)
    {
        st |= 0x10;
    }
    if ((nFlags & MK_MBUTTON) != 0)
    {
        st |= 0x20;
    }

    YYPOINT pt;
    pt.x = (int32)(uint16)LOWORD(point);
    pt.y = (int32)(uint16)HIWORD(point);

    if (zDelta > 0)
    {
        TCallback_FormMouseWheelUp(st, pt, &Handled);
    }
    else if (zDelta < 0)
    {
        TCallback_FormMouseWheelDown(st, pt, &Handled);
    }

    return !Handled;
}

// ============================================================================
// Main Win32 window procedure
// ============================================================================

LRESULT CALLBACK WindowFunc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_DESTROY:
            hook_keys = NULL;
            PostMessageW(hWnd, WM_QUIT, 0, 0);
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_SIZE:
            if (!g_SizingStart && !GR_Window_Get_FullScreen() &&
                (wParam == SIZE_MAXIMIZED || wParam == SIZE_RESTORED))
            {
                if (g_FirstWMSize)
                {
                    g_FirstWMSize = false;
                }
                else
                {
                    g_DontMoveWindow = true;
                    if (GR_Window_Get_Width() != 0 && GR_Window_Get_Height() != 0)
                    {
                        g_NewCanvasSizeW = GR_Window_Get_Width();
                        g_NewCanvasSizeH = GR_Window_Get_Height();
                        g_DoReset = 10;
                    }
                    else
                    {
                        g_NewCanvasSizeW = -1;
                        g_NewCanvasSizeH = -1;
                        g_DoReset = 10;
                    }
                }
            }
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_ACTIVATE:
            if (LOWORD(wParam) == WA_INACTIVE && lParam == 0)
            {
                RaiseOSPauseEvent();
            }
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_SETFOCUS:
            g_bFocus = true;
            return 0;

        case WM_KILLFOCUS:
            g_bFocus = false;
            return 0;

        case WM_CLOSE:
            PostMessageW(hWnd, WM_QUIT, 0, 0);
            return 0;

        case WM_ACTIVATEAPP:
            IO_Clear();
            g_bFocus = (wParam != 0);
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_SETCURSOR:
            if (LOWORD(lParam) != HTCLIENT)
            {
                return DefWindowProcW(hWnd, message, wParam, lParam);
            }
            if (option_showcursor)
            {
                SetCursor(g_ActualCursor);
            }
            else
            {
                SetCursor(NULL);
            }
            return TRUE;

        case WM_GETMINMAXINFO:
        {
            RECT rcClient;
            GetClientRect(hWnd, &rcClient);
            if (rcClient.right - rcClient.left > 0)
            {
                RECT rcWind;
                GetWindowRect(hWnd, &rcWind);
                int borderW = (rcWind.right - rcWind.left) - rcClient.right;
                int borderH = (rcWind.bottom - rcWind.top) - rcClient.bottom;
                MINMAXINFO* pMMI = (MINMAXINFO*)lParam;
                if (g_WindowMinWidth > 0)
                {
                    pMMI->ptMinTrackSize.x = g_WindowMinWidth + borderW;
                }
                if (g_WindowMinHeight > 0)
                {
                    pMMI->ptMinTrackSize.y = g_WindowMinHeight + borderH;
                }
                if (g_WindowMaxHeight > 0)
                {
                    pMMI->ptMaxTrackSize.y = g_WindowMaxHeight + borderH;
                }
                if (g_WindowMaxWidth > 0)
                {
                    pMMI->ptMaxTrackSize.x = g_WindowMaxWidth + borderW;
                }
            }
            return DefWindowProcW(hWnd, message, wParam, lParam);
        }

        case WM_NCACTIVATE:
            if (!g_bFocus && wParam == TRUE)
            {
                g_bFocus = true;
                SetFocus(hWnd);
            }
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_NCLBUTTONUP:
        case WM_NCRBUTTONUP:
        case WM_NCMBUTTONUP:
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
            OnMouseUp(message, (unsigned int)wParam, (long)lParam);
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        {
            bool keyRepeating = ((lParam & (1 << 30)) != 0);
            switch (wParam)
            {
                case VK_MENU:
                    OnKeyDown(VK_MENU, keyRepeating);
                    if ((lParam & (1 << 24)) != 0)
                    {
                        OnKeyDown(VK_RMENU, keyRepeating);
                    }
                    else
                    {
                        OnKeyDown(VK_LMENU, keyRepeating);
                    }
                    return 0;

                case VK_CONTROL:
                    OnKeyDown(VK_CONTROL, keyRepeating);
                    if ((lParam & (1 << 24)) != 0)
                    {
                        OnKeyDown(VK_RCONTROL, keyRepeating);
                    }
                    else
                    {
                        OnKeyDown(VK_LCONTROL, keyRepeating);
                    }
                    return 0;

                case VK_SHIFT:
                    OnKeyDown(VK_SHIFT, keyRepeating);
                    return 0;

                default:
                    if (message == WM_SYSKEYDOWN && wParam == VK_F4)
                    {
                        if (!g_bLaunchedFromPlayer)
                        {
                            return DefWindowProcW(hWnd, message, wParam, lParam);
                        }
                        YYGML_game_end();
                    }
                    OnKeyDown((unsigned int)wParam, keyRepeating);
                    return 0;
            }
        }

        case WM_KEYUP:
        case WM_SYSKEYUP:
            if (wParam == VK_MENU)
            {
                OnKeyUp(VK_MENU);
                if ((lParam & (1 << 24)) != 0)
                {
                    OnKeyUp(VK_RMENU);
                }
                else
                {
                    OnKeyUp(VK_LMENU);
                }
            }
            else if (wParam == VK_CONTROL)
            {
                OnKeyUp(VK_CONTROL);
                if ((lParam & (1 << 24)) != 0)
                {
                    OnKeyUp(VK_RCONTROL);
                }
                else
                {
                    OnKeyUp(VK_LCONTROL);
                }
            }
            else if (wParam == VK_SHIFT)
            {
                OnKeyUp(VK_SHIFT);
            }
            else
            {
                OnKeyUp((unsigned int)wParam);
            }
            return 0;

        case WM_CHAR:
        {
            unsigned int key = (unsigned int)wParam;
            TCallback_FormKeyPress(&key);
            return 0;
        }

        case WM_SYSCOMMAND:
            if (wParam == SC_KEYMENU && lParam == VK_RETURN && option_screenkey)
            {
                GR_Window_Set_FullScreen(!GR_Window_Get_FullScreen());
            }
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_MOUSEMOVE:
            g_IO_MouseX = (int)(short)LOWORD(lParam);
            g_IO_MouseY = (int)(short)HIWORD(lParam);
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            OnMouseDown(hWnd, message, (unsigned int)wParam, (long)lParam);
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_MOUSEWHEEL:
            return OnMouseWheel((unsigned int)LOWORD(wParam), (short)HIWORD(wParam), (unsigned int)lParam) ? 1 : 0;

        case WM_SIZING:
            g_SizingStart = true;
            return 0;

        case WM_DEVICECHANGE:
            PollJoystickConnections();
            PollGamepadConnections();
            if (!g_NoDirectInput)
            {
                PollDirectInputConnections();
            }
            return DefWindowProcW(hWnd, message, wParam, lParam);

        case WM_EXITSIZEMOVE:
            if (g_SizingStart)
            {
                g_SizingStart    = false;
                g_DontMoveWindow = true;
                g_NewCanvasSizeW = GR_Window_Get_Width();
                g_NewCanvasSizeH = GR_Window_Get_Height();
                if (g_NewCanvasSizeW < 1)
                {
                    g_NewCanvasSizeW = 1;
                }
                if (g_NewCanvasSizeH < 1)
                {
                    g_NewCanvasSizeH = 1;
                }
                g_DoReset = 10;
            }
            return 0;

        default:
            return DefWindowProcW(hWnd, message, wParam, lParam);
    }
}

// ============================================================================
// Desktop window creation, activation, and destruction
// ============================================================================

void CreateDesktopWindow(int _width, int _height)
{
    SetupGamepadStructures();

    int xMax = GetSystemMetrics(SM_CXSCREEN);
    int yMax = GetSystemMetrics(SM_CYSCREEN);

    int w = _width;
    int h = _height;
    if (w > xMax)
    {
        if ((g_InitialScreenFlags & 0x10) != 0)
        {
            float scale = (float)xMax / (float)w;
            h = (int)((double)scale * (float)h);
        }
        w = xMax;
    }

    int border_thickness = 0;
    if ((g_InitialScreenFlags & 0x4000) == 0)
    {
        border_thickness = GetSystemMetrics(SM_CYCAPTION) + 2 * GetSystemMetrics(SM_CYSIZEFRAME);
    }

    if (h > yMax - border_thickness)
    {
        if ((g_InitialScreenFlags & 0x10) != 0)
        {
            float scale = (float)(yMax - border_thickness) / (float)h;
            w = (int)((double)scale * (float)w);
        }
        h = yMax - border_thickness;
    }

    g_WindowClientX = 0;
    g_WindowClientY = 0;
    g_pMainWindow   = NULL;
    g_ClientWidth   = w;
    g_WindowWidth   = w;
    g_ClientHeight  = h;
    g_WindowHeight  = h;
    g_Style         = WS_POPUP;

    if ((g_InitialScreenFlags & 0x4000) != 0)
    {
        g_WindowedStyle = WS_POPUP;
    }
    else if ((g_InitialScreenFlags & 0x40) != 0)
    {
        g_WindowedStyle = WS_OVERLAPPEDWINDOW;
    }
    else
    {
        g_WindowedStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    }

    DWORD ourStyle;
    if ((g_InitialScreenFlags & 0x01) != 0)
    {
        g_LastWindowWidth  = g_InitialScreenSizeX;
        g_LastWindowHeight = g_InitialScreenSizeY;
        ourStyle = WS_POPUP;
    }
    else
    {
        ourStyle = g_WindowedStyle;
    }

    wind_regionwidth  = g_InitialScreenSizeX;
    wind_regionheight = g_InitialScreenSizeY;

    RECT rcClient;
    rcClient.left   = (xMax - w) / 2;
    rcClient.top    = (yMax - h) / 2;
    rcClient.right  = rcClient.left + w;
    rcClient.bottom = rcClient.top + h;

    init_csol.Output("AdjustWindowRectEx\n");
    AdjustWindowRectEx(&rcClient, ourStyle, FALSE, 0);

    g_WindowWidth  = rcClient.right - rcClient.left;
    g_WindowHeight = rcClient.bottom - rcClient.top;
    int winX = (xMax - g_WindowWidth) / 2;
    int winY = (yMax - g_WindowHeight) / 2;

    WNDCLASSEXW wcex;
    wcex.cbSize        = sizeof(WNDCLASSEXW);
    wcex.style         = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc   = WindowFunc;
    wcex.cbClsExtra    = 0;
    wcex.cbWndExtra    = 0;
    wcex.hInstance     = g_hInstance;
    wcex.hIcon         = (HICON)LoadImageW(
        g_hInstance,
        MAKEINTRESOURCEW(IDR_MAINFRAME),
        IMAGE_ICON,
        GetSystemMetrics(SM_CXICON),
        GetSystemMetrics(SM_CYICON),
        0);
    wcex.hIconSm       = (HICON)LoadImageW(
        g_hInstance,
        MAKEINTRESOURCEW(IDR_MAINFRAME),
        IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON),
        GetSystemMetrics(SM_CYSMICON),
        0);

    if (wcex.hIcon == NULL)
    {
        rel_csol.Output("Unable to load icon\n");
    }
    if (wcex.hIconSm == NULL)
    {
        rel_csol.Output("Unable to load small icon\n");
    }

    g_WindowIcon      = wcex.hIcon;
    g_WindowSmallIcon = wcex.hIconSm;

    wcex.hCursor       = LoadCursorW(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName  = NULL;
    wcex.lpszClassName = L"YYGameMakerYY";

    init_csol.Output("RegisterClassEx\n");
    if (RegisterClassExW(&wcex) == 0)
    {
        rel_csol.Output("RegisterClassEx failed\n");
    }

    init_csol.Output("CreateWindowEx\n");
    HWND hWnd = CreateWindowExW(
        0,
        L"YYGameMakerYY",
        L"",
        ourStyle,
        winX,
        winY,
        g_WindowWidth,
        g_WindowHeight,
        NULL,
        NULL,
        g_hInstance,
        NULL);

    if (hWnd != NULL)
    {
        g_pMainWindow = (void*)hWnd;
        GR_Window_Set_Caption(g_pGameDisplayName, true);

        HWND hConsole = GetConsoleWindow();
        SendMessageW(hConsole, WM_SETICON, ICON_BIG, (LPARAM)g_WindowIcon);
        SendMessageW(hWnd, WM_SETICON, ICON_BIG, (LPARAM)g_WindowIcon);
        SendMessageW(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)g_WindowSmallIcon);

        if ((g_InitialScreenFlags & 0x20) != 0 && option_showcursor)
        {
            g_ActualCursor    = LoadCursorW(NULL, IDC_ARROW);
            SetCursor(g_ActualCursor);
            gMainWindowCursor = 0;
        }
        else
        {
            g_ActualCursor    = NULL;
            SetCursor(NULL);
            gMainWindowCursor = -1;
        }

        g_Cursors[0]  = LoadCursorW(NULL, IDC_ARROW);
        g_Cursors[1]  = NULL;
        g_Cursors[2]  = LoadCursorW(NULL, IDC_CROSS);
        g_Cursors[3]  = LoadCursorW(NULL, IDC_IBEAM);
        g_Cursors[4]  = LoadCursorW(NULL, IDC_SIZENESW);
        g_Cursors[5]  = LoadCursorW(NULL, IDC_SIZENS);
        g_Cursors[6]  = LoadCursorW(NULL, IDC_SIZENWSE);
        g_Cursors[7]  = LoadCursorW(NULL, IDC_SIZEWE);
        g_Cursors[8]  = LoadCursorW(NULL, IDC_UPARROW);
        g_Cursors[9]  = LoadCursorW(NULL, IDC_WAIT);
        g_Cursors[10] = LoadCursorW(NULL, IDC_HAND);
        g_Cursors[11] = LoadCursorW(NULL, IDC_NO);
        g_Cursors[12] = LoadCursorW(NULL, IDC_APPSTARTING);
        g_Cursors[13] = LoadCursorW(NULL, IDC_HELP);
        g_Cursors[14] = LoadCursorW(NULL, IDC_SIZEALL);

        SetupDirectInput();
    }
    else
    {
        rel_csol.Output("Failed to create mainwindow\n");
    }
}

void BringWindowToFront()
{
    HWND hWnd = (HWND)g_pMainWindow;
    if (hWnd != NULL)
    {
        ShowWindow(hWnd, SW_SHOWDEFAULT);
        BringWindowToTop(hWnd);
        SetForegroundWindow(hWnd);
        SetWindowPos(hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
        SetWindowPos(hWnd, HWND_TOPMOST,   0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
        SetWindowPos(hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_SHOWWINDOW);
    }
}

void yyDestroyWindow(void* _handle)
{
    DestroyWindow((HWND)_handle);
}
