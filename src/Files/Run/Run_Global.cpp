// ============================================================================
// Files/Run/Run_Global.cpp
// Core runtime state variable definitions, initialization, and teardown.
// ============================================================================

#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Run/Run_Global.h"

// ============================================================================
// Core runtime globals (Run_Global.cpp:25-98)
// ============================================================================

cARRAY_CLASS<CRoom*> Run_Room_List;
CRoom*               Run_Room = NULL;

char*                g_pCommandLine       = NULL;
char*                g_pGameName          = NULL;
char*                g_pWorkingDirectory  = NULL;
char*                g_pNextSaveDirectory = NULL;
char*                g_pPrevSaveDirectory = NULL;

bool                 Run_Running = false;
bool                 Run_Paused  = false;
bool                 Run_Exit    = false;

int                  Game_Id = 0;
YYGUID               Game_GUID;

bool                 Registered_Mode = false;

RefString*           Load_GameName = NULL;

int                  Current_Room    = 0;
int                  New_Room        = 0;
int                  Transition_Kind = 0;

int                  Score                = 0;
bool                 Score_ShowCaption    = false;
bool                 Score_ShowCaptionSet = false;
RefString*           Score_Caption        = NULL;

int                  Lives             = 0;
bool                 Lives_ShowCaption = false;
RefString*           Lives_Caption     = NULL;

double               Health             = 0.0;
bool                 Health_ShowCaption = false;
RefString*           Health_Caption     = NULL;

int                  Current_View = 0;
bool                 Secure_Mode  = false;

int                  Cursor_Sprite   = 0;
int                  Cursor_Subimage = 0;

bool                 Draw_Automatic = false;

bool                 DebugMode            = true;
int                  Current_Object       = 0;
int                  Current_Event_Type   = 0;
int                  Current_Event_Number = 0;
int                  Current_Action_Index = 0;
char*                g_ShaderErrorName    = NULL;
bool                 g_ShaderVorP         = false;
int                  Fps                  = 0;

int                  g_ApplicationSurface           = (int)0xfeeedead;
int                  g_ApplicationWidth             = -1;
int                  g_ApplicationHeight            = -1;
int                  g_OldApplicationWidth          = -1;
int                  g_OldApplicationHeight         = -1;
bool                 g_Application_Surface_Autodraw = true;
int                  g_NewApplicationWidth          = -1;
int                  g_NewApplicationHeight         = -1;
bool                 g_NewApplicationSize           = false;
bool                 g_AppSurfaceEnabled            = true;
bool                 g_bUsingAppSurface             = true;

void*                g_CurrViewSurfaceTexture = NULL;
int                  g_MouseTimer             = -1;

bool                 g_isZeus = false;
CTimingSource        g_GameTimer;

// ============================================================================
// INITIALIZE_Run_Global (Run_Global.cpp:101)
// ============================================================================

void INITIALIZE_Run_Global()
{
    Score_Caption  = NULL;
    Lives_Caption  = NULL;
    Health_Caption = NULL;

    // Preserve exact original binary literals (including the trailing apostrophe in "Score: '")
    // and the original subsequent NULL reset of Score_Caption and Lives_Caption.
    Score_Caption  = new RefString("Score: '");
    Lives_Caption  = new RefString("Lives: ");
    Health_Caption = new RefString("Health: ");

    Run_Running          = false;
    Run_Paused           = false;
    Run_Exit             = false;
    Transition_Kind      = 0;
    Score                = 0;
    Score_ShowCaption    = true;
    Score_ShowCaptionSet = false;
    Score_Caption        = NULL;
    Lives                = -1;
    Lives_ShowCaption    = false;
    Lives_Caption        = NULL;
    Health               = 100.0;
    Health_ShowCaption   = false;
    Current_View         = 0;
    Secure_Mode          = false;
    Cursor_Sprite        = -1;
    Cursor_Subimage      = 0;
    Draw_Automatic       = true;
    Game_Id              = 0;

    g_ApplicationSurface           = (int)0xfeeedead;
    g_ApplicationWidth             = -1;
    g_ApplicationHeight            = -1;
    g_Application_Surface_Autodraw = true;
    g_NewApplicationWidth          = -1;
    g_NewApplicationHeight         = -1;
    g_NewApplicationSize           = false;
    g_CurrViewSurfaceTexture       = NULL;
    g_MouseTimer                   = -1;
}

// ============================================================================
// Run_Room_Set (Run_Global.cpp:144)
// ============================================================================

void Run_Room_Set(CRoom* Room)
{
    Run_Room = Room;
}

// ============================================================================
// FINALIZE_Run_Global (Run_Global.cpp:151)
// ============================================================================

void FINALIZE_Run_Global()
{
    MemoryManager::Free(Score_Caption);
    Score_Caption = NULL;
    MemoryManager::Free(Lives_Caption);
    Lives_Caption = NULL;
    MemoryManager::Free(Health_Caption);
    Health_Caption = NULL;
    MemoryManager::Free(Load_GameName);
    Load_GameName = NULL;
    MemoryManager::Free(g_pGameName);
    g_pGameName = NULL;
    MemoryManager::Free(g_pWorkingDirectory);
    g_pWorkingDirectory = NULL;

    Game_Id = 0;
    memset(&Game_GUID, 0, sizeof(Game_GUID));

    g_ApplicationSurface           = (int)0xfeeedead;
    g_ApplicationWidth             = -1;
    g_ApplicationHeight            = -1;
    g_Application_Surface_Autodraw = true;
    g_NewApplicationWidth          = -1;
    g_NewApplicationHeight         = -1;
    g_NewApplicationSize           = false;
    g_CurrViewSurfaceTexture       = NULL;
    g_MouseTimer                   = -1;

    if (g_pGlobal != NULL)
    {
        YYObjectBase::Free(g_pGlobal);
    }
    g_pGlobal = NULL;

    YYObjectBase::FreeAll();
}
