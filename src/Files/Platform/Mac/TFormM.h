#ifndef __TFORMM_H__
#define __TFORMM_H__

// ============================================================================
// Files/Platform/Mac/TFormM.h
// macOS desktop window state and lifecycle declarations.
// ============================================================================

#include "Platform/common.h"

// Globals defined in Files/Platform/Mac/TFormM.cpp
extern void*  g_pMainWindow;
extern bool   g_bFocus;
extern int    g_ClientWidth;
extern int    g_ClientHeight;
extern int    g_WindowWidth;
extern int    g_WindowHeight;
extern int    g_WindowClientX;
extern int    g_WindowClientY;
extern uint32 g_Style;
extern bool   g_Visible;

// Functions defined in Files/Platform/Mac/TFormM.cpp
bool CreateDesktopWindow(int _width, int _height);
void yyDestroyWindow(void* _handle);

#endif // __TFORMM_H__
