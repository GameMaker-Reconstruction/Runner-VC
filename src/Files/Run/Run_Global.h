#ifndef __RUN_GLOBAL_H__
#define __RUN_GLOBAL_H__

// ============================================================================
// Files/Run/Run_Global.h
// Core runtime state globals, room transition sentinel constants, and global
// initialization / shutdown routines.
// ============================================================================

#include "Platform/common.h"
#include "yoyo_types.h"
#include "Files/LLVM/Ref.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Room/Room_Class.h"

// ============================================================================
// Special room transition target constants (Files/Run/Run_Global.h:31-34)
// ============================================================================

const int ROOM_ENDOFGAME   = -100;
const int ROOM_RESTARTGAME = -200;
const int ROOM_LOADGAME    = -300;
const int ROOM_ABORTGAME   = -400;

// ============================================================================
// Core runtime globals (defined in Files/Run/Run_Global.cpp)
// ============================================================================

extern cARRAY_CLASS<CRoom*> Run_Room_List;
extern CRoom*               Run_Room;

extern char*                g_pCommandLine;
extern char*                g_pGameName;
extern char*                g_pWorkingDirectory;
extern char*                g_pNextSaveDirectory;
extern char*                g_pPrevSaveDirectory;

extern bool                 Run_Running;
extern bool                 Run_Paused;
extern bool                 Run_Exit;

extern int                  Game_Id;
extern YYGUID               Game_GUID;

extern bool                 Registered_Mode;

extern RefString*           Load_GameName;

extern int                  Current_Room;
extern int                  New_Room;
extern int                  Transition_Kind;

extern int                  Score;
extern bool                 Score_ShowCaption;
extern bool                 Score_ShowCaptionSet;
extern RefString*           Score_Caption;

extern int                  Lives;
extern bool                 Lives_ShowCaption;
extern RefString*           Lives_Caption;

extern double               Health;
extern bool                 Health_ShowCaption;
extern RefString*           Health_Caption;

extern int                  Current_View;
extern bool                 Secure_Mode;

extern int                  Cursor_Sprite;
extern int                  Cursor_Subimage;

extern bool                 Draw_Automatic;

extern bool                 DebugMode;
extern int                  Current_Object;
extern int                  Current_Event_Type;
extern int                  Current_Event_Number;
extern int                  Current_Action_Index;
extern char*                g_ShaderErrorName;
extern bool                 g_ShaderVorP;
extern int                  Fps;

extern int                  g_ApplicationSurface;
extern int                  g_ApplicationWidth;
extern int                  g_ApplicationHeight;
extern int                  g_OldApplicationWidth;
extern int                  g_OldApplicationHeight;
extern bool                 g_Application_Surface_Autodraw;
extern int                  g_NewApplicationWidth;
extern int                  g_NewApplicationHeight;
extern bool                 g_NewApplicationSize;
extern bool                 g_AppSurfaceEnabled;
extern bool                 g_bUsingAppSurface;

extern void*                g_CurrViewSurfaceTexture;
extern int                  g_MouseTimer;

extern bool                 g_isZeus;
extern CTimingSource        g_GameTimer;

// ============================================================================
// Runtime global lifecycle API (Files/Run/Run_Global.cpp)
// ============================================================================

void INITIALIZE_Run_Global();
void Run_Room_Set(CRoom* Room);
void FINALIZE_Run_Global();

#endif // __RUN_GLOBAL_H__
