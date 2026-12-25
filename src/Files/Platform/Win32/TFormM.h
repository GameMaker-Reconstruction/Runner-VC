#ifndef __TFORMM_H__
#define __TFORMM_H__

// ============================================================================
// Files/Platform/Win32/TFormM.h
// Win32 desktop window state, cursor table, keyboard hook, and window
// procedure declarations.
// ============================================================================

#include "Win32/yoyo_typesM.h"
#include "Platform/common.h"

// Globals defined in Files/Platform/Win32/TFormM.cpp
extern void*   g_pMainWindow;
extern bool    g_bFocus;
extern int     g_ClientWidth;
extern int     g_ClientHeight;
extern int     g_WindowWidth;
extern int     g_WindowHeight;
extern int     g_WindowClientX;
extern int     g_WindowClientY;
extern int     g_LastResizeWidth;
extern int     g_LastResizeHeight;
extern uint32  g_Style;
extern uint32  g_WindowedStyle;
extern bool    g_Visible;
extern bool    g_SizingStart;
extern bool    g_FirstWMSize;
extern bool    g_DisableWindowsKey;
extern int     keycode;
extern int     mouseDownCount;
extern HHOOK   hook_keys;
extern HICON   g_WindowIcon;
extern HICON   g_WindowSmallIcon;
extern HCURSOR g_ActualCursor;
extern HCURSOR g_Cursors[16];

// Functions defined in Files/Platform/Win32/TFormM.cpp
LRESULT CALLBACK LLKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
int              CalcShiftState(unsigned int& nChar);
void             OnKeyDown(unsigned int nChar, bool _repeating);
void             OnKeyUp(unsigned int nChar);
void             OnMouseDown(HWND hWnd, unsigned int _message, unsigned int _wParam, long _lParam);
void             OnMouseUp(unsigned int _message, unsigned int _wParam, long _lParam);
bool             OnMouseWheel(unsigned int nFlags, short zDelta, unsigned int point);
LRESULT CALLBACK WindowFunc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
void             CreateDesktopWindow(int _width, int _height);
void             BringWindowToFront();
void             yyDestroyWindow(void* _handle);

#endif // __TFORMM_H__
