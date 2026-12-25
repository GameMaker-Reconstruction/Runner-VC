// ============================================================================
// Files/Option/Option_Main.cpp
// ============================================================================

#include <stdlib.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Platform/IBitmap.h"
#include "Files/Runner/YYFile.h"
#include "Files/Option/Option_Main.h"

typedef unsigned int TColor;

// External runtime globals & graphics helpers
extern bool         g_fInAWindow;
extern bool         g_UseNewAudio;
extern bool         g_isZeus;
extern int          g_wadVersion;
extern uint8*       g_pWADBaseAddress;
extern unsigned int g_SleepMargin;
extern TColor       Draw_Color;

extern void GR_Window_Set_Color(TColor col);

// ============================================================================
// Global option variables (Option_Main.cpp:41-100)
// ============================================================================

int           g_GameVersionMajor                  = 0;
int           g_GameVersionMinor                  = 0;

bool          option_fullscreen                   = false;
bool          option_interpolate                  = false;
bool          option_noborder                     = false;
bool          option_showcursor                   = true;
int           option_scale                        = 100;
bool          option_sizeable                     = false;
bool          option_stayontop                    = false;
int           option_windowcolor                  = 0;
bool          option_changeresolution             = false;
int           option_colordepth                   = 0;
int           option_resolution                   = 0;
int           option_frequency                    = 0;
bool          option_nobuttons                    = false;
bool          option_freeze                       = false;
int           option_sync_vertex                  = 0;
bool          option_noscreensaver                = false;
bool          option_use_front_touch              = false;
bool          option_use_rear_touch               = false;

bool          option_screenkey                    = true;
bool          option_helpkey                      = true;
bool          option_quitkey                      = true;
bool          option_savekey                      = true;
bool          option_screenshotkey                = true;
bool          option_closeesc                     = true;
int           option_priority                     = 0;

bool          option_showprogress                 = true;
IBitmap*      option_frontimage                   = NULL;
YYTPageEntry* option_WADloadimage                 = NULL;
bool          option_loadtransparent              = false;
int           option_loadalpha                    = 255;
bool          option_scaleprogress                = true;

bool          option_displayerrors                = true;
bool          option_writeerrors                  = false;
bool          option_aborterrors                  = false;
bool          option_variableerrors               = false;
bool          option_CreationEventOrder           = false;

int           option_const_numb                   = 0;
String*       option_const_name                   = NULL;
String*       option_const_val                    = NULL;

bool          option_fast_collision_compatibility = false;
bool          option_use_fast_collision           = false;
bool          option_test_fast_collision          = false;

unsigned int  g_InitialDrawColor                  = 0xFFFFFFFFu;

// ============================================================================
// Option_Init / Option_Quit / Option_Load (0x0068b470 .. 0x0068bc1c)
// ============================================================================

void Option_Init()
{
    option_fullscreen       = false;
    option_interpolate      = false;
    option_noborder         = false;
    option_showcursor       = true;
    option_scale            = 100;
    option_sizeable         = false;
    option_stayontop        = false;
    option_windowcolor      = clWhite;
    option_changeresolution = false;
    option_colordepth       = 0;
    option_resolution       = 0;
    option_frequency        = 0;
    option_nobuttons        = false;
    option_freeze           = false;
    option_sync_vertex      = 0;

    option_screenkey        = true;
    option_helpkey          = true;
    option_quitkey          = true;
    option_savekey          = true;
    option_screenshotkey    = true;
    option_closeesc         = true;
    option_priority         = 0;

    option_showprogress     = true;
    option_loadtransparent  = false;
    option_loadalpha        = 255;
    option_scaleprogress    = true;

    option_displayerrors    = true;
    option_writeerrors      = false;
    option_aborterrors      = false;
    option_variableerrors   = false;

    option_const_numb       = 0;
    option_const_name       = NULL;
    option_const_val        = NULL;
}

void Option_Quit()
{
    option_const_name = NULL;
    option_const_val  = NULL;
}

bool Option_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    int          origConstCount = 0;
    YYOptionKVP* pKVP           = NULL;

    if (*(int*)_pChunk < 0)
    {
        // Versioned OPTN header: [marker (< 0), version (== 2), YYOptions2, YYOptionKVP[]]
        int version = *((int*)_pChunk + 1);
        if (version != 2)
        {
            return false;
        }

        YYOptions2* pOpt2 = (YYOptions2*)(_pChunk + 8);
        int64 flags       = pOpt2->optionsFlags;

        option_fullscreen  = g_fInAWindow ? false : ((flags & YYOPTION_fullscreen) != 0);
        option_interpolate = (flags & YYOPTION_interpolatePixels) != 0;
        g_UseNewAudio      = (flags & YYOPTION_useNewAudio) != 0;
        option_noborder    = (flags & YYOPTION_noBorder) != 0;
        option_showcursor  = (flags & YYOPTION_showCursor) != 0;
        option_scale       = pOpt2->scale;
        option_sizeable    = (flags & YYOPTION_sizeable) != 0;
        option_stayontop   = (flags & YYOPTION_stayOnTop) != 0;
        option_windowcolor = pOpt2->windowColour;
        GR_Window_Set_Color((TColor)option_windowcolor);

        flags                   = pOpt2->optionsFlags;
        option_changeresolution = (flags & YYOPTION_changeResolution) != 0;
        option_colordepth       = pOpt2->colorDepth;
        option_resolution       = pOpt2->resolution;
        option_frequency        = pOpt2->frequency;
        option_nobuttons        = (flags & YYOPTION_noButtons) != 0;
        option_sync_vertex      = pOpt2->sync;
        option_screenkey        = (flags & YYOPTION_screenKey) != 0;
        option_helpkey          = (flags & YYOPTION_helpKey) != 0;
        option_quitkey          = (flags & YYOPTION_quitKey) != 0;
        option_savekey          = (flags & YYOPTION_saveKey) != 0;
        option_screenshotkey    = (flags & YYOPTION_screenshotKey) != 0;
        option_closeesc         = (flags & YYOPTION_closeSec) != 0;
        option_priority         = pOpt2->priority;
        option_freeze           = (flags & YYOPTION_freeze) != 0;
        option_use_front_touch  = (flags & YYOPTION_useFrontTouch) != 0;
        option_use_rear_touch   = (flags & YYOPTION_useRearTouch) != 0;

        option_use_fast_collision           = ((flags & YYOPTION_useFastCollision) != 0) ? true : g_isZeus;
        option_fast_collision_compatibility = ((flags & YYOPTION_fastCollisionCompatibility) != 0) ? true : g_isZeus;

        option_showprogress    = (flags & YYOPTION_showProgress) != 0;
        option_WADloadimage    = (YYTPageEntry*)(g_pWADBaseAddress + pOpt2->tpeLoadImage);
        option_loadtransparent = (flags & YYOPTION_loadTransparent) != 0;
        option_loadalpha       = (pOpt2->loadAlpha != 0) ? 1 : 0;
        option_scaleprogress   = (flags & YYOPTION_scaleProgress) != 0;
        option_writeerrors     = (flags & YYOPTION_writeErrors) != 0;
        option_aborterrors     = (flags & YYOPTION_abortErrors) != 0;
        option_variableerrors  = (flags & YYOPTION_variableErrors) != 0;

        if (g_wadVersion >= 5)
        {
            option_CreationEventOrder = (flags & YYOPTION_ChangeEventOrder) != 0;
        }

        origConstCount    = pOpt2->count;
        option_const_numb = origConstCount;
        pKVP              = (YYOptionKVP*)(pOpt2 + 1);
    }
    else
    {
        // Legacy OPTN layout: [YYOptions, YYOptionKVP[]]
        YYOptions* pOpt = (YYOptions*)_pChunk;

        option_fullscreen  = g_fInAWindow ? false : (pOpt->fullScreen != 0);
        option_interpolate = (pOpt->interpolatePixels != 0);
        g_UseNewAudio      = (pOpt->useNewAudio != 0);
        option_noborder    = (pOpt->noBorder != 0);
        option_showcursor  = (pOpt->showCursor != 0);
        option_scale       = pOpt->scale;
        option_sizeable    = (pOpt->sizeable != 0);
        option_stayontop   = (pOpt->stayOnTop != 0);
        option_windowcolor = pOpt->windowColour;
        GR_Window_Set_Color((TColor)option_windowcolor);

        option_changeresolution = (pOpt->changeResolution != 0);
        option_colordepth       = pOpt->colorDepth;
        option_resolution       = pOpt->resolution;
        option_frequency        = pOpt->frequency;
        option_nobuttons        = (pOpt->noButtons != 0);
        option_sync_vertex      = pOpt->sync;
        option_screenkey        = (pOpt->screenKey != 0);
        option_helpkey          = (pOpt->helpKey != 0);
        option_quitkey          = (pOpt->quitKey != 0);
        option_savekey          = (pOpt->saveKey != 0);
        option_screenshotkey    = (pOpt->screenshotKey != 0);
        option_closeesc         = (pOpt->closeSec != 0);
        option_priority         = pOpt->priority;
        option_freeze           = (pOpt->freeze != 0);
        option_use_front_touch  = false;
        option_use_rear_touch   = false;

        option_showprogress    = (pOpt->showProgress != 0);
        option_WADloadimage    = (YYTPageEntry*)(g_pWADBaseAddress + pOpt->tpeLoadImage);
        option_loadtransparent = (pOpt->loadTransparent != 0);
        option_loadalpha       = (pOpt->loadAlpha != 0) ? 1 : 0;
        option_scaleprogress   = (pOpt->scaleProgress != 0);
        option_writeerrors     = (pOpt->writeErrors != 0);
        option_aborterrors     = (pOpt->abortErrors != 0);
        option_variableerrors  = (pOpt->variableErrors != 0);

        if (g_wadVersion >= 5)
        {
            option_CreationEventOrder = (pOpt->ChangeEventOrder != 0);
        }

        origConstCount    = pOpt->count;
        option_const_numb = origConstCount;
        pKVP              = (YYOptionKVP*)(pOpt + 1);
    }

    // Pass 1: extract internal runner overrides (@@SleepMargin, @@DrawColour)
    if (origConstCount > 0)
    {
        for (int i = 0; i < origConstCount; ++i)
        {
            const char* pKey = (pKVP[i].key != 0) ? (const char*)(g_pWADBaseAddress + pKVP[i].key) : NULL;
            const char* pVal = (pKVP[i].value != 0) ? (const char*)(g_pWADBaseAddress + pKVP[i].value) : NULL;

            if (strcmp(pKey, "@@SleepMargin") == 0)
            {
                g_SleepMargin = (unsigned int)strtol(pVal, NULL, 10);
                --option_const_numb;
            }
            else if (strcmp(pKey, "@@DrawColour") == 0)
            {
                Draw_Color         = (TColor)strtoul(pVal, NULL, 0);
                g_InitialDrawColor = Draw_Color;
                --option_const_numb;
            }
        }
    }

    MemoryManager::SetLength((void**)&option_const_name, sizeof(String) * (size_t)option_const_numb, __FILE__, __LINE__);
    MemoryManager::SetLength((void**)&option_const_val, sizeof(String) * (size_t)option_const_numb, __FILE__, __LINE__);

    // Pass 2: duplicate user-defined constants and capture VersionMajor / VersionMinor
    if (origConstCount > 0)
    {
        int outIdx = 0;
        for (int i = 0; i < origConstCount; ++i)
        {
            const char* pKey = (pKVP[i].key != 0) ? (const char*)(g_pWADBaseAddress + pKVP[i].key) : NULL;
            const char* pVal = (pKVP[i].value != 0) ? (const char*)(g_pWADBaseAddress + pKVP[i].value) : NULL;

            if (strcmp(pKey, "@@SleepMargin") != 0 && strcmp(pKey, "@@DrawColour") != 0)
            {
                option_const_name[outIdx] = YYStrDup(pKey);
                option_const_val[outIdx]  = YYStrDup(pVal);

                if (strcmp(option_const_name[outIdx], "VersionMajor") == 0)
                {
                    g_GameVersionMajor = (int)strtol(option_const_val[outIdx], NULL, 10);
                }
                if (strcmp(option_const_name[outIdx], "VersionMinor") == 0)
                {
                    g_GameVersionMinor = (int)strtol(option_const_val[outIdx], NULL, 10);
                }

                ++outIdx;
            }
        }
    }

    return true;
}
