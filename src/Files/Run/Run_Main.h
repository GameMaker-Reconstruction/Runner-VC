#ifndef __RUN_MAIN_H__
#define __RUN_MAIN_H__

// ============================================================================
// Files/Run/Run_Main.h
// Core game/room lifecycle, main simulation loop, deferred instance list
// processing, timing/FPS synchronization, and base64/URL/license utilities.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/List.h"
#include "Files/Platform/cARRAY_CLASS_NO_DELETE.h"

class CInstance;

// ============================================================================
// Runtime main-loop globals (defined in Files/Run/Run_Main.cpp)
// ============================================================================

extern char*                             g_DecodeStringBuffer[4][512];
extern int                               g_DecodeStringIndex;

extern List<CInstance*>                  g_InstanceChangeArray;
extern List<CInstance*>                  g_InstanceChangeDepth;
extern List<CInstance*>                  g_InstanceActivateDeactive;

extern bool                              g_GameStarted;

extern int64                             lasttime;
extern int64                             curtime;
extern int64                             slp;
extern int64                             lastfpstime;
extern int64                             diff;
extern int                               newfps;
extern int                               g_DoReset;

extern int                               persnumb;
extern cARRAY_CLASS_NO_DELETE<CInstance*> persinst;

extern bool                              g_pauseExternal;
extern int64                             g_GML_DeltaTime;
extern int64                             g_GML_LastTime;

extern int                               g_NewCanvasSizeW;
extern int                               g_NewCanvasSizeH;

extern bool                              g_bRoomSpeedSync;
extern int64                             g_ProfileCodeTime;

extern bool                              g_Sync;
extern bool                              g_ForceSleepTiming;

extern int                               g_DonePingback;
extern int64                             g_CurrentDateTime_Security;

extern int                               g_RoomSpeed;
extern float                             g_DisplayRefresh;
extern int                               g_SyncInterval;

// ============================================================================
// Room / Game lifecycle & main-loop functions (Files/Run/Run_Main.cpp)
// ============================================================================

void        StartRoom(int numb, bool starting);
void        EndRoom(bool ending);
void        SwitchRoom(int newroom);
void        StartGame();
void        Run_EndGame();
void        LoadGame();

bool        HandleInstanceMovement(bool UpdatePaths);

void        base64_encode(const char* bytes_to_encode, unsigned int in_len, char* pBuffer);
void        base64_decode(const char* _encoded_string, size_t _out_len, char* _pBuffer, bool _add_null = true);
char*       DecodeString(char* _str);
char*       RemoveQuotes(char* json);
const char* urlEncode(const char* str);

extern "C" void CheckLicense();

void        ChangeInstanceTypes();
void        ChangeInstanceDepths();
void        ProcessActivateDeactveLists();
void        UpdateActiveLists();
void        RemoveFromActiveLists(CInstance* _pInst);

void        Run_ResizeEvent(int _width, int _height);
void        Instance_Animate(CInstance* pInstance);

void        DoAStep();
void        MainLoop_Init();
int64       MainLoop_Process();
void        SingleStep();

void        Run_Start();
void        Run_Stop();
void        Run_Pause();
void        Run_Step();

void        INITIALIZE_Main();
void        FINALIZE_Run_Main();

#endif // __RUN_MAIN_H__
