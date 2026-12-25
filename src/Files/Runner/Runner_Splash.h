#ifndef __RUNNER_SPLASH_H__
#define __RUNNER_SPLASH_H__

// ============================================================================
// Files/Runner/Runner_Splash.h
// Legacy GameMaker splash screen options and platform stubs.
// ============================================================================

#include "Platform/common.h"

typedef unsigned int TColor;
typedef short        Word;

// ============================================================================
// Splash screen options & state (defined in Files/Runner/Runner_Splash.cpp)
// ============================================================================

extern bool   splash_opt_inmain;
extern double splash_opt_scale;
extern TColor splash_opt_backcol;
extern bool   splash_opt_fullscreen;
extern bool   splash_opt_showborder;
extern String splash_opt_caption;
extern bool   splash_opt_ontop;
extern bool   splash_opt_modal;
extern bool   splash_opt_showcursor;
extern int    splash_opt_width;
extern int    splash_opt_height;
extern bool   splash_opt_adapt;
extern bool   splash_opt_stop_key;
extern bool   splash_opt_stop_mouse;

extern bool   looping;
extern bool   is_shown_in_main;
extern TColor oldcol;

// ============================================================================
// Splash screen functions
// ============================================================================

void AdaptWindow();
void StopShow();
bool Splash_Show_Movie(String fname, bool loop);
bool Splash_Show_Image(String fname, int delay);
bool Splash_Show_Text(String fname, int delay);
bool Splash_Is_Shown_In_Main();
void Splash_Close_In_Main(Word Key);

#endif // __RUNNER_SPLASH_H__
