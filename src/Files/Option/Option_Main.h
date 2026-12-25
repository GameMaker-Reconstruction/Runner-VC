#ifndef __OPTION_MAIN_H__
#define __OPTION_MAIN_H__

// ============================================================================
// Files/Option/Option_Main.h
// Global game options, user-defined constant arrays, and WAD OPTN chunk loader.
// ============================================================================

#include "Platform/common.h"

struct IBitmap;
struct YYTPageEntry;

// ============================================================================
// Global option variables (defined in Files/Option/Option_Main.cpp)
// ============================================================================

extern int           g_GameVersionMajor;
extern int           g_GameVersionMinor;

extern bool          option_fullscreen;
extern bool          option_interpolate;
extern bool          option_noborder;
extern bool          option_showcursor;
extern int           option_scale;
extern bool          option_sizeable;
extern bool          option_stayontop;
extern int           option_windowcolor;
extern bool          option_changeresolution;
extern int           option_colordepth;
extern int           option_resolution;
extern int           option_frequency;
extern bool          option_nobuttons;
extern bool          option_freeze;
extern int           option_sync_vertex;
extern bool          option_noscreensaver;
extern bool          option_use_front_touch;
extern bool          option_use_rear_touch;

extern bool          option_screenkey;
extern bool          option_helpkey;
extern bool          option_quitkey;
extern bool          option_savekey;
extern bool          option_screenshotkey;
extern bool          option_closeesc;
extern int           option_priority;

extern bool          option_showprogress;
extern IBitmap*      option_frontimage;
extern YYTPageEntry* option_WADloadimage;
extern bool          option_loadtransparent;
extern int           option_loadalpha;
extern bool          option_scaleprogress;

extern bool          option_displayerrors;
extern bool          option_writeerrors;
extern bool          option_aborterrors;
extern bool          option_variableerrors;
extern bool          option_CreationEventOrder;

extern int           option_const_numb;
extern String*       option_const_name;
extern String*       option_const_val;

extern bool          option_fast_collision_compatibility;
extern bool          option_use_fast_collision;
extern bool          option_test_fast_collision;

extern unsigned int  g_InitialDrawColor;

// ============================================================================
// Option lifecycle and WAD loader functions
// ============================================================================

void Option_Init();
void Option_Quit();
bool Option_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);

#endif // __OPTION_MAIN_H__
