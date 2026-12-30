// ============================================================================
// Files/Platform/Mac/TFormM.cpp
// macOS desktop window state globals and window initialization bridge.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Platform/Mac/TFormM.h"
#include "Mac_Runner/InterfaceFuncs.h"

extern int wind_regionwidth;
extern int wind_regionheight;

// ============================================================================
// Globals
// ============================================================================

void*  g_pMainWindow   = NULL;
bool   g_bFocus        = true;
int    g_ClientWidth   = 640;
int    g_ClientHeight  = 480;
int    g_WindowWidth   = 640;
int    g_WindowHeight  = 480;
int    g_WindowClientX = 0;
int    g_WindowClientY = 0;
uint32 g_Style         = 0;
bool   g_Visible       = true;

// ============================================================================
// Functions
// ============================================================================

bool CreateDesktopWindow(int _width, int _height)
{
    SetWindowSize(_width, _height);
    g_WindowClientX   = 0;
    g_WindowClientY   = 0;
    g_WindowWidth     = _width;
    g_WindowHeight    = _height;
    wind_regionwidth  = _width;
    wind_regionheight = _height;
    g_pMainWindow     = NULL;
    DisplayMainWindow();
    return true;
}

void yyDestroyWindow(void* _handle)
{
    (void)_handle;
}
