#ifndef __YOYO_TYPES_M_H__
#define __YOYO_TYPES_M_H__

// ============================================================================
// Win32/yoyo_typesM.h
// Win32 platform header wrapper, macro collision guards, and shared Win32
// instance / window handle declarations.
// ============================================================================

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

// Undefine Win32 macros that collide with cross-platform Runner identifiers
#ifdef DrawText
#undef DrawText
#endif
#ifdef CreateWindow
#undef CreateWindow
#endif
#ifdef LoadImage
#undef LoadImage
#endif
#ifdef PlaySound
#undef PlaySound
#endif
#ifdef Yield
#undef Yield
#endif
#ifdef CopyFile
#undef CopyFile
#endif
#ifdef DeleteFile
#undef DeleteFile
#endif
#ifdef MoveFile
#undef MoveFile
#endif
#ifdef GetMessage
#undef GetMessage
#endif
#ifdef FindResource
#undef FindResource
#endif
#ifdef CreateDirectory
#undef CreateDirectory
#endif
#ifdef RemoveDirectory
#undef RemoveDirectory
#endif
#ifdef GetCurrentDirectory
#undef GetCurrentDirectory
#endif
#ifdef SetCurrentDirectory
#undef SetCurrentDirectory
#endif
#ifdef GetTempPath
#undef GetTempPath
#endif
#ifdef GetObject
#undef GetObject
#endif
#ifdef Polygon
#undef Polygon
#endif
#ifdef Rectangle
#undef Rectangle
#endif
#ifdef Ellipse
#undef Ellipse
#endif
#ifdef PolyBezier
#undef PolyBezier
#endif
#ifdef RGB
#undef RGB
#endif
#ifdef GetRValue
#undef GetRValue
#endif
#ifdef GetGValue
#undef GetGValue
#endif
#ifdef GetBValue
#undef GetBValue
#endif
#ifdef MessageBox
#undef MessageBox
#endif
#ifdef SetPort
#undef SetPort
#endif

typedef HWND YYHWND;

// Global Win32 module instance and graphics window handles
extern HINSTANCE g_hInstance;
extern HWND      g_hWindow;

#endif // __YOYO_TYPES_M_H__
