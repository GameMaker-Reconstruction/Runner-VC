#ifndef __GAMEMAKER_H__
#define __GAMEMAKER_H__

// ============================================================================
// GameMaker.h
// Shared top-level runner entry points, command-line configuration flags,
// and platform hooks shared between GameMaker.cpp and Linux/GameMakerM.cpp.
// ============================================================================

#include "Platform/common.h"

// ============================================================================
// Globals owned by GameMaker.cpp
// ============================================================================

extern bool         g_ReStart;
extern bool         g_FirstRun;
extern bool         g_bLaunchedFromPlayer;
extern bool         g_fDoFirstShow;
extern bool         g_SteamWorkshop;
extern bool         g_ConsoleOutput;
extern char*        g_ConsoleOutputFileName;
extern bool         g_DebugConsoleOutput;
extern char*        g_DebugConsoleOutputFileName;
extern bool         g_DebugNetworkOutput;
extern bool         g_SoftwareVertexProcessing;
extern bool         g_IntelHWMode;
extern bool         g_bManualClear;
extern bool         g_bVanillaGFX;
extern char*        g_ProfileDumpFileName;
extern int          g_ProfileDumpInterval;
extern bool         g_fExitAfterFirstRoomCreationCode;
extern bool         g_fInhibitDefaultOutput;
extern bool         g_fNoErrorWindow;
extern bool         g_fDisableWindow;
extern bool         g_OverrideVBmethod;
extern bool         g_UseSingleDynamicVB;
extern bool         g_UseDrawPrimitiveUP;
extern bool         g_CompressTextures;
extern bool         g_ManualVSync;
extern bool         g_NoDirectInput;
extern bool         g_fHeadless;
extern bool         g_fDoSteamRestart;

extern int          g_nArgC;
extern char*        g_pArgV[100];
extern char         g_CmdBuffer[4096];
extern bool         g_fInAWindow;
extern bool         g_EXE_Mode;
extern char*        g_pExitGame_CMD;
extern char*        g_pExitDir_CMD;
extern char*        g_pPlayerLaunchArg;

extern bool         g_OverrideSleepMargin;
extern unsigned int g_SleepMargin;
extern bool         g_DebugMode;
extern int          g_isMainThread_TLS_slot;

// ============================================================================
// Embedded ROM disk buffer (iPad_RomFileData.cpp on Linux, RomFileData.cpp on Win32)
// ============================================================================

extern unsigned char g_RomDisk[];

// ============================================================================
// Top-level lifecycle functions implemented in GameMaker.cpp
// ============================================================================

void EndOfGame();
bool DoTheWork();
void DrawSplash();
#if defined(__APPLE__)
bool BeginToEnd();
#else
void BeginToEnd();
#endif
int  GetNextCmd(int _index, char* _pCmd);
void ProcessCommandLine(char* _pCmd);
void Quit();
void SetDebugMode(bool _debug);
void RunGame();
bool Init();
void InitGMLFunctions();
void SetLaunchedFromPlayer(const char* _pGameFile, bool _fromPlayer);

// ============================================================================
// Platform entry hooks implemented in Linux/GameMakerM.cpp
// ============================================================================

extern "C" const char* GetExeName();
const char* GetFilePrePend();
const char* GetSavePrePend();
void        DrawLogo(int _n);
bool        ShouldDisplaySplash();
void        Terminate();
void        ProcessMessages();
void        FINALIZE_PlatformSpecific();
void        INITIALIZE_PlatformSpecific();
void        SleepLoop();
int         remapMouseButton(unsigned int button);

#endif // __GAMEMAKER_H__
