// ============================================================================
// Files/Runner/Runner_Splash.cpp
// ============================================================================

#include "Platform/common.h"
#include "Files/Runner/Runner_Splash.h"

// ============================================================================
// Splash screen options & state (Runner_Splash.cpp:21-40)
// ============================================================================

bool   splash_opt_inmain     = true;
double splash_opt_scale      = -1.0;
TColor splash_opt_backcol    = 0;
bool   splash_opt_fullscreen = false;
bool   splash_opt_showborder = true;
String splash_opt_caption    = NULL;
bool   splash_opt_ontop      = true;
bool   splash_opt_modal      = true;
bool   splash_opt_showcursor = true;
int    splash_opt_width      = 640;
int    splash_opt_height     = 480;
bool   splash_opt_adapt      = true;
bool   splash_opt_stop_key   = true;
bool   splash_opt_stop_mouse = true;

bool   looping               = false;
bool   is_shown_in_main      = false;
TColor oldcol                = 0;

// ============================================================================
// Splash screen routines (Linux no-op stubs, 0x00639330 .. 0x00639391)
// ============================================================================

void AdaptWindow()
{
}

void StopShow()
{
}

bool Splash_Show_Movie(String fname, bool loop)
{
    (void)fname;
    (void)loop;
    return true;
}

bool Splash_Show_Image(String fname, int delay)
{
    (void)fname;
    (void)delay;
    return true;
}

bool Splash_Show_Text(String fname, int delay)
{
    (void)fname;
    (void)delay;
    return true;
}

bool Splash_Is_Shown_In_Main()
{
    return is_shown_in_main;
}

void Splash_Close_In_Main(Word Key)
{
    (void)Key;
}
