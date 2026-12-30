// ============================================================================
// GameMaker.cpp
// Top-level Runner initialization, command-line parsing, splash rendering,
// game bootstrap, GML function registration, restart, and shutdown sequences.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "GameMaker.h"
#include "Platform/common.h"
#include "Platform/CRC.h"
#include "Platform/MemoryManager.h"
#include "Platform/Thread.h"
#include "Files/Base/Common.h"
#include "Files/Base/VCL.h"
#include "Files/Buffer/Buffer_Manager.h"
#include "Files/Event/Event_Action.h"
#include "Files/Font/Font_Main.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/IO/IO_Main.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Object/Object_Main.h"
#include "Files/Option/Option_Main.h"
#include "Files/Path/Path_Main.h"
#include "Files/Platform/RomDisk.h"
#if defined(_WIN32)
#include "Files/Platform/Win32/TFormM.h"
#elif defined(__APPLE__)
#include "Files/Platform/Mac/TFormM.h"
#else
#include "Files/Platform/Linux/TFormM.h"
#endif
#include "Files/Room/Room_Layers.h"
#include "Files/Room/Room_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Script/Script_Main.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/TimeLine/TimeLine_Main.h"
#include "Files/Variable/Variable_BuiltIn.h"
#include "Files/Variable/Variable_Main.h"
#include "Files/Background/Background_Main.h"
#include "Files/Run/Run_Handle_Interaction.h"
#include "Files/Run/Run_Score.h"

#include "Files/Debug/Profiler.h"
#include "Files/Debug/Debug_NetworkInterface.h"
#include "Files/Function/YoYo_Functions.h"
#include "Files/Code/Code_Error.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Physics/PhysicsWorld_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Main.h"
#include "Files/Code/VM.h"


// Additional Layer 4+ cross-module externs verified against ELF symtab
extern bool  ExtDisabled;
extern bool  g_fNoAudio;
extern bool  g_fVMDebug;
extern bool  g_fVMTrace;
extern bool  g_fVMUse;
extern bool  bucketsShouldInit;
extern char* g_pExecuteGame;
extern char* g_pExitGame;

extern "C" void Timing_Init(void);
extern "C" void InitPhysicsFunctions(void);

extern bool SND_End();
extern bool Check_Steam_Restart();
extern void Steam_Shutdown();
extern void Debug_InitRemoteInterface();
extern void Part_CreateTextures();

extern bool GR_D3D_Get_Texture_Interpolation();
extern void GR_D3D_Set_Texture_Interpolation(bool _enable);
extern bool GR_D3D_Start_Frame();
extern bool GR_D3D_Finish_Frame(bool _flip);
extern void GR_Draw_Clear(TColor _col);
extern void GR_D3D_End();

extern void FreeAllObjects();
extern void FreeAllDataStructures();
extern void ResetGC();
extern void QuitYoYoFunctions();
extern void QuitNetworkingFunctions();

extern void INITIALIZE_Support_File();
extern void INITIALIZE_Graphics_Draw();
extern void INITIALIZE_Code_Constant();
extern void INITIALIZE_Graphics_Window();
extern void INITIALIZE_Particle_Main();
extern void INITIALIZE_Sound_DirectX();

extern void FINALIZE_Code_Constant();
extern void FINALIZE_Code_Function();
extern void FINALIZE_Code_Main();
extern void FINALIZE_Code_Variable();
extern void FINALIZE_Motion_Grid();
extern void FINALIZE_Particle_Main();
extern void FINALIZE_Support_File();
extern void FINALIZE_VertexFormats();
extern void FINALIZE_Graphics_Display();
extern void FINALIZE_Graphics_Texture();
extern void FINALIZE_Graphics_Text();
extern void FINALIZE_Function_File();
extern void FINALIZE_Sound();

extern void Setup_SetupDataStructureFunctions(bool _debug);
extern void Setup_VertexBufferFunctions(bool _debug);

extern void InitGameFunctions();
extern void InitMathFunctions();
extern void InitGraphicFunctions();
extern void InitActionFunctions();
extern void InitFileFunctions();
extern void InitResourceFunctions();
extern void InitInteractionFunctions();
extern void Init3DFunctions();
extern void InitParticlesFunctions();
extern void InitMiscFunctions();
extern void InitDataStructuresFunctions();
extern void InitSoundFunctions();
extern void InitGamepadFunctions();
extern void InitBufferFunctions();
extern void InitBufferVertexFunctions();
extern void InitNetworkingFunctions();
extern void InitShaderFunctions();
extern void InitVertexFormats();
extern void InitSteamFunctions();
extern void InitPushFunctions();
extern void InitYoYoFunctions();
extern void InitMetroFunctions();

// ============================================================================
// Runner globals (GameMaker.cpp:192-308)
// ============================================================================

bool         g_ReStart                        = true;
bool         g_FirstRun                       = true;
bool         g_bLaunchedFromPlayer            = false;

bool         g_fDoFirstShow                   = true;
bool         g_SteamWorkshop                  = false;
bool         g_ConsoleOutput                  = false;
char*        g_ConsoleOutputFileName          = NULL;
bool         g_DebugConsoleOutput             = false;
char*        g_DebugConsoleOutputFileName     = NULL;
bool         g_DebugNetworkOutput             = false;
bool         g_SoftwareVertexProcessing       = false;
bool         g_IntelHWMode                    = false;
bool         g_bManualClear                   = false;
bool         g_bVanillaGFX                    = false;
char*        g_ProfileDumpFileName            = NULL;
int          g_ProfileDumpInterval            = 0;
bool         g_fExitAfterFirstRoomCreationCode = false;
bool         g_fInhibitDefaultOutput          = false;
bool         g_fNoErrorWindow                 = false;
bool         g_fDisableWindow                 = false;
bool         g_OverrideVBmethod               = false;
bool         g_UseSingleDynamicVB             = true;
bool         g_UseDrawPrimitiveUP             = false;
bool         g_CompressTextures               = false;
bool         g_ManualVSync                    = false;
bool         g_NoDirectInput                  = false;
bool         g_fHeadless                      = false;
bool         g_fDoSteamRestart                = true;

int          g_nArgC                          = 0;
char*        g_pArgV[100];
char         g_CmdBuffer[4096];
bool         g_fInAWindow                     = false;
bool         g_EXE_Mode                       = true;
char*        g_pExitGame_CMD                  = NULL;
char*        g_pExitDir_CMD                   = NULL;
char*        g_pPlayerLaunchArg               = NULL;

bool         g_OverrideSleepMargin            = false;
unsigned int g_SleepMargin                    = 10;
bool         g_DebugMode                      = true;
int          g_isMainThread_TLS_slot          = -1;

// ============================================================================
// EndOfGame (GameMaker.cpp:247)
// ============================================================================
void EndOfGame()
{
    IO_Quit();
    SND_End();
    g_Profiler.ProfileDump();
}

// ============================================================================
// DoTheWork (GameMaker.cpp:273)
// ============================================================================
bool DoTheWork()
{
    srand((unsigned int)time(NULL));
    if (RunnerLoadWad())
    {
        Variable_Global_Init();
        init_csol.Output("PrepareGame()\n");
        if (PrepareGame())
        {
            init_csol.Output("Run_Start\n");
            Run_Start();
            return true;
        }
        return false;
    }

    dbg_csol.Output("Failed to load the game\n");
    return false;
}

// ============================================================================
// DrawSplash (GameMaker.cpp:316)
// ============================================================================
void DrawSplash()
{
    if (!g_fDisableWindow && ShouldDisplaySplash())
    {
        bool prevInterp = GR_D3D_Get_Texture_Interpolation();
        GR_D3D_Set_Texture_Interpolation(true);

        for (int i = 0; i < 5; ++i)
        {
            GR_D3D_Start_Frame();
            GR_Draw_Clear(0xFF000000u);
            DrawLogo(i);
            GR_D3D_Finish_Frame(true);
            ProcessMessages();
        }

        GR_D3D_Set_Texture_Interpolation(prevInterp);
        DrawLogo(-1);
    }
}

// ============================================================================
// BeginToEnd (GameMaker.cpp:347)
// ============================================================================
#if defined(__APPLE__)
extern bool g_bGetResolution;
extern void DebuggerCreateIPSocket();

bool BeginToEnd()
{
    init_csol.Output("Create Error Form\n");
    ErrorForm = new Code_Error();
    ErrorForm->Create();

    bucketsShouldInit = true;

    if (g_bGetResolution)
    {
        init_csol.Output(
            "\n"
            "***************************************\n"
            "*     YoYo Games Runner v%d.%d(%d)[r%d]    *\n"
            "***************************************\t \n",
            1, 0, 9999, 45043);

        RunnerLoadGame();
        g_StartTime = (int64)time(NULL);

        init_csol.Output("Get Resolution\n");
        GetResolution((uint8*)g_pGameFileBuffer, g_GameFileLength);

        if (Check_Steam_Restart())
        {
            return false;
        }

        init_csol.Output("Create Window\n");
        bool created = CreateDesktopWindow(g_InitialScreenSizeX, g_InitialScreenSizeY);
        g_bGetResolution = false;
        return created;
    }

    init_csol.Output("Init Graphics\n");
    if (!InitGraphics())
    {
        return false;
    }

    init_csol.Output("IO Init\n");
    IO_Init();

    init_csol.Output("Process Messages\n");
    ProcessMessages();

    init_csol.Output("Splash!\n");
    DrawSplash();

    init_csol.Output("Start Frame\n");
    GR_D3D_Start_Frame();

    init_csol.Output("Part Create Textures\n");
    Part_CreateTextures();

    init_csol.Output("Debug Init Remote Interface\n");
    Debug_InitRemoteInterface();

    init_csol.Output("VM Init\n");
    VM::Init();

    if (!g_DebugBuild && ((g_bNewDebugger && g_pServer == NULL) || (g_isZeus && g_pServer == NULL)))
    {
        rel_csol.Output("Start Debug Server\n");
        g_pServer = new DbgServer(g_bDebuggerFileProtocol);
        if (g_pServer->Init())
        {
            g_bSendDebuggerOutput = !g_isZeus;
            DebuggerCreateIPSocket();
            g_bWaitForDebuggerConnect = true;
            YYPowersaveEnable(false);
        }
        else
        {
            rel_csol.Output("DbgServer failed to initialise\n");
            delete g_pServer;
            g_pServer = NULL;
        }
    }

    init_csol.Output("Create Score Form\n");
    ScoreForm = new Run_Score();
    ScoreForm->Create();

    init_csol.Output("Create Load Form\n");
    init_csol.Output("Do The Work\n");
    return DoTheWork();
}
#else
void BeginToEnd()
{
    init_csol.Output("Create Error Form\n");
    ErrorForm = new Code_Error();
    ErrorForm->Create();

    bucketsShouldInit = true;
    init_csol.Output(
        "\n"
        "***************************************\n"
        "*     YoYo Games Runner v%d.%d(%d)[r%d]    *\n"
        "***************************************\t \n",
        1, 0, 999, 32908);

#if defined(_WIN32)
    g_isMainThread_TLS_slot = CThreadLocalStorage::Alloc();
    CThreadLocalStorage::Store(g_isMainThread_TLS_slot, (void*)1);
#endif

    RunnerLoadGame();
    g_StartTime = (int64)time(NULL);

    init_csol.Output("Get Resolution\n");
    GetResolution((uint8*)g_pGameFileBuffer, g_GameFileLength);

    if (!Check_Steam_Restart())
    {
        init_csol.Output("Create Window\n");
        CreateDesktopWindow(g_InitialScreenSizeX, g_InitialScreenSizeY);

        init_csol.Output("Init Graphics\n");
        if (InitGraphics())
        {
            init_csol.Output("IO Init\n");
            IO_Init();

            init_csol.Output("Process Messages\n");
            ProcessMessages();

            init_csol.Output("Splash!\n");
            DrawSplash();

            init_csol.Output("Start Frame\n");
            GR_D3D_Start_Frame();

            init_csol.Output("Part Create Textures\n");
            Part_CreateTextures();

            init_csol.Output("Debug Init Remote Interface\n");
            Debug_InitRemoteInterface();

            init_csol.Output("VM Init\n");
            VM::Init();

            init_csol.Output("Create Score Form\n");
            ScoreForm = new Run_Score();
            ScoreForm->Create();

            init_csol.Output("Create Load Form\n");
            init_csol.Output("Do The Work\n");
            DoTheWork();
        }
    }
}
#endif

// ============================================================================
// GetNextCmd (GameMaker.cpp:502)
// Tokenizes the next whitespace-delimited (or double-quoted) argument into
// g_CmdBuffer and records a duplicate in g_pArgV[g_nArgC++].
// ============================================================================
int GetNextCmd(int _index, char* _pCmd)
{
    int idx = _index;
    g_CmdBuffer[0] = '\0';

    if (_pCmd != NULL)
    {
        char ch = _pCmd[idx];
        if (ch != '\0')
        {
            while (ch <= ' ')
            {
                if (ch == '\0')
                {
                    return idx;
                }
                ch = _pCmd[++idx];
            }

            bool inQuote = false;
            int  outPos  = 0;
            while (ch > ' ' || inQuote)
            {
                if (ch == '"')
                {
                    inQuote = !inQuote;
                    ch = _pCmd[++idx];
                    if (ch == '\0')
                    {
                        break;
                    }
                }
                else
                {
                    g_CmdBuffer[outPos++] = ch;
                    ch = _pCmd[++idx];
                    if (ch == '\0')
                    {
                        break;
                    }
                }
            }

            g_CmdBuffer[outPos] = '\0';
            g_pArgV[g_nArgC++] = (char*)YYStrDup(g_CmdBuffer);
        }
    }

    return idx;
}

// ============================================================================
// ProcessCommandLine (GameMaker.cpp:567)
// ============================================================================
void ProcessCommandLine(char* _pCmd)
{
    DebugMode                    = false;
    ExtDisabled                  = false;
    g_IO_Record                  = false;
    g_IO_Playback                = false;
    g_fVMUse                     = true;
    g_fNoAudio                   = false;
    g_fInAWindow                 = false;
    GraphicsPerf::ms_DisplayFlags = 0;

    if (_pCmd == NULL)
    {
        return;
    }

    g_nArgC = 0;
    int idx = 0;
    while (_pCmd[idx] != '\0')
    {
        idx = GetNextCmd(idx, _pCmd);

        if (strcmp(g_CmdBuffer, "-debug") == 0)
        {
            if (g_pGameName == NULL)
            {
                DebugMode = true;
                GraphicsPerf::ms_DisplayFlags = 2;
                CPhysicsWorld::SetDebugMode();
            }
        }
        else if (strcmp(g_CmdBuffer, "-trace") == 0)
        {
            g_fVMTrace = true;
        }
        else if (strcmp(g_CmdBuffer, "-vmtrace") == 0)
        {
            g_fVMDebug = true;
        }
        else if (strcmp(g_CmdBuffer, "-ext") == 0)
        {
            ExtDisabled = true;
        }
        else if (strcmp(g_CmdBuffer, "-noerrors") == 0)
        {
            option_displayerrors = false;
        }
        else if (strcmp(g_CmdBuffer, "-oldexec") == 0)
        {
            g_fVMUse = false;
        }
        else if (strcmp(g_CmdBuffer, "-noaudio") == 0)
        {
            g_fNoAudio = true;
        }
        else if (strcmp(g_CmdBuffer, "-inawindow") == 0)
        {
            g_fInAWindow = true;
        }
        else if (strcmp(g_CmdBuffer, "-game") == 0)
        {
            idx = GetNextCmd(idx, _pCmd);
            if (g_pGameName != NULL)
            {
                MemoryManager::Free(g_pGameName);
                g_pGameName = NULL;
            }
            size_t len = strlen(g_CmdBuffer);
            g_pGameName = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
            strcpy(g_pGameName, g_CmdBuffer);
        }
        else if (strcmp(g_CmdBuffer, "-exit") == 0)
        {
            idx = GetNextCmd(idx, _pCmd);
            if (g_pExitGame_CMD != NULL)
            {
                MemoryManager::Free(g_pExitGame_CMD);
                g_pExitGame_CMD = NULL;
            }
            size_t len = strlen(g_CmdBuffer);
            g_pExitGame_CMD = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
            strcpy(g_pExitGame_CMD, g_CmdBuffer);
        }
        else if (strcmp(g_CmdBuffer, "-dir") == 0)
        {
            idx = GetNextCmd(idx, _pCmd);
            if (g_pExitDir_CMD != NULL)
            {
                MemoryManager::Free(g_pExitDir_CMD);
                g_pExitDir_CMD = NULL;
            }
            size_t len = strlen(g_CmdBuffer);
            g_pExitDir_CMD = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
            strcpy(g_pExitDir_CMD, g_CmdBuffer);
        }
        else if (strcmp(g_CmdBuffer, "-record") == 0)
        {
            g_IO_Record = true;
            idx = GetNextCmd(idx, _pCmd);
            size_t len = strlen(g_CmdBuffer);
            g_pIO_RecordFileName = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
            strcpy(g_pIO_RecordFileName, g_CmdBuffer);
        }
        else if (strcmp(g_CmdBuffer, "-steam") == 0)
        {
            g_SteamWorkshop = true;
        }
        else if (strcmp(g_CmdBuffer, "-software") == 0)
        {
            g_SoftwareVertexProcessing = true;
        }
        else if (strcmp(g_CmdBuffer, "-intel") == 0)
        {
            g_bManualClear = true;
            g_IntelHWMode  = true;
        }
        else if (strcmp(g_CmdBuffer, "-audiodebug") == 0)
        {
            GraphicsPerf::ms_DisplayFlags |= 0x10u;
        }
        else if (strcmp(g_CmdBuffer, "-networkdebug") == 0)
        {
            g_DebugNetworkOutput = true;
        }
        else if (strcmp(g_CmdBuffer, "-vanillaGFX") == 0)
        {
            g_bVanillaGFX = true;
        }
        else if (strcmp(g_CmdBuffer, "-playback") == 0)
        {
            g_IO_Playback = true;
            idx = GetNextCmd(idx, _pCmd);
            size_t len = strlen(g_CmdBuffer);
            g_pIO_RecordFileName = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
            strcpy(g_pIO_RecordFileName, g_CmdBuffer);
        }
        else if (strcmp(g_CmdBuffer, "-output") == 0)
        {
            g_ConsoleOutput = true;
            idx = GetNextCmd(idx, _pCmd);
            size_t len = strlen(g_CmdBuffer);
            g_ConsoleOutputFileName = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
            strcpy(g_ConsoleOutputFileName, g_CmdBuffer);
        }
        else if (strcmp(g_CmdBuffer, "-debugoutput") == 0)
        {
            // Redirect init_csol output to dbg_csol by copying its IConsole vtable pointer
            memcpy((void*)&init_csol, (const void*)&dbg_csol, sizeof(IConsole));
            g_DebugConsoleOutput = true;
            idx = GetNextCmd(idx, _pCmd);
            size_t len = strlen(g_CmdBuffer);
            g_DebugConsoleOutputFileName = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
            strcpy(g_DebugConsoleOutputFileName, g_CmdBuffer);
        }
        else if (strcmp(g_CmdBuffer, "-headless") == 0)
        {
            g_fHeadless                        = true;
            g_fExitAfterFirstRoomCreationCode  = true;
            g_fInhibitDefaultOutput            = true;
            g_fNoErrorWindow                   = true;
            g_fDisableWindow                   = true;
        }
        else if (strcmp(g_CmdBuffer, "-profiledump") == 0)
        {
            idx = GetNextCmd(idx, _pCmd);
            size_t len = strlen(g_CmdBuffer);
            g_ProfileDumpFileName = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
            strcpy(g_ProfileDumpFileName, g_CmdBuffer);

            idx = GetNextCmd(idx, _pCmd);
            g_ProfileDumpInterval = (int)strtol(g_CmdBuffer, NULL, 10);
        }
        else if (strncmp(g_CmdBuffer, "gmplayer:", 9) == 0)
        {
            if (g_pPlayerLaunchArg != NULL)
            {
                MemoryManager::Free(g_pPlayerLaunchArg);
                g_pPlayerLaunchArg = NULL;
            }
            int prefixLen = (strncmp(g_CmdBuffer, "gmplayer://", 11) == 0) ? 11 : 9;
            size_t len = strlen(g_CmdBuffer);
            if (len > 0 && g_CmdBuffer[len - 1] == '/')
            {
                g_CmdBuffer[len - 1] = '\0';
            }
            size_t copyLen = strlen(g_CmdBuffer);
            g_pPlayerLaunchArg = (char*)MemoryManager::Alloc(copyLen + 1, __FILE__, __LINE__, true);
            strcpy(g_pPlayerLaunchArg, &g_CmdBuffer[prefixLen]);
        }
        else if (strcmp(g_CmdBuffer, "-sleepmargin") == 0)
        {
            idx = GetNextCmd(idx, _pCmd);
            g_SleepMargin         = (unsigned int)strtol(g_CmdBuffer, NULL, 10);
            g_OverrideSleepMargin = true;
        }
        else if (strcmp(g_CmdBuffer, "-multivb") == 0)
        {
            g_OverrideVBmethod   = true;
            g_UseSingleDynamicVB = false;
        }
        else if (strcmp(g_CmdBuffer, "-novb") == 0)
        {
            g_OverrideVBmethod   = true;
            g_UseDrawPrimitiveUP = true;
        }
        else if (strcmp(g_CmdBuffer, "-compresstextures") == 0)
        {
            g_CompressTextures = true;
        }
        else if (strcmp(g_CmdBuffer, "-manualvsync") == 0)
        {
            g_ManualVSync = true;
        }
        else if (strcmp(g_CmdBuffer, "-nodirectinput") == 0)
        {
            g_NoDirectInput = true;
        }
        else if (strcmp(g_CmdBuffer, "-nosteamrestart") == 0)
        {
            g_fDoSteamRestart = false;
        }
    }
}

// ============================================================================
// Quit (GameMaker.cpp:796)
// ============================================================================
void Quit()
{
    CleanGestures();
    FreeAllObjects();
    FreeAllDataStructures();
    ResetGC();
    QuitYoYoFunctions();
    QuitNetworkingFunctions();
    Steam_Shutdown();
    FINALIZE_Score();
    FINALIZE_Code_Constant();
    FINALIZE_Code_Function();
    FINALIZE_Code_Main();
    FINALIZE_Code_Variable();
    FINALIZE_Motion_Grid();
    FINALIZE_Room_Main();
    FINALIZE_Instance_Class();
    FINALIZE_Run_Main();
    FINALIZE_Object_Lists();
    FINALIZE_Object_Main();
    FINALIZE_Object_Class();
    FINALIZE_Particle_Main();
    FINALIZE_Sprite_Class();
    FINALIZE_Sprite_Main();
    FINALIZE_Support_File();
    FINALIZE_VertexFormats();
    FINALIZE_Graphics_Display();
    FINALIZE_Background();
    FINALIZE_Graphics_Texture();
    FINALIZE_Script_Main();
    FINALIZE_Variable_Main();
    FINALIZE_Font_Main();
    FINALIZE_Graphics_Text();
    FINALIZE_Event_Action();
    FINALIZE_Function_File();
    FINALIZE_Timeline_Main();
    FINALIZE_Runner_Form();
    FINALIZE_Sound();
    FINALIZE_All();
    g_Profiler.Clean();
    GR_D3D_End();

    if (g_pMainWindow != NULL)
    {
        yyDestroyWindow(g_pMainWindow);
        g_pMainWindow  = NULL;
        g_fDoFirstShow = true;
    }

    FINALIZE_PlatformSpecific();
    VM::Quit();
    FreeAllBuffers();
}

// ============================================================================
// SetDebugMode (GameMaker.cpp:875)
// ============================================================================
void SetDebugMode(bool _debug)
{
    g_DebugMode = _debug;
    Setup_SetupDataStructureFunctions(_debug);
    Setup_VertexBufferFunctions(_debug);
}

// ============================================================================
// RunGame (GameMaker.cpp:895)
// ============================================================================
void RunGame()
{
    if (g_pExecuteGame != NULL)
    {
        MemoryManager::Free(g_pCommandLine);
        g_pCommandLine = (char*)MemoryManager::Alloc(4096, __FILE__, __LINE__, true);
        if (g_pExitGame != NULL)
        {
            snprintf(g_pCommandLine, 4096, "-game \"%s\" -exit \"%s\"", g_pExecuteGame, g_pExitGame);
            printf("-game \"%s\" -exit \"%s\"", g_pExecuteGame, g_pExitGame);
        }
        else
        {
            snprintf(g_pCommandLine, 4096, "-game \"%s\"", g_pExecuteGame);
        }

        g_bLaunchedFromPlayer = true;
        g_ReStart             = true;

        MemoryManager::Free(g_pExecuteGame);
        if (g_pExitGame != NULL)
        {
            MemoryManager::Free(g_pExitGame);
        }
        g_pExecuteGame = NULL;
        g_pExitGame    = NULL;
    }
    else if (g_pExitGame_CMD != NULL)
    {
        aborterror = false;
        MemoryManager::Free(g_pCommandLine);
        g_pCommandLine = (char*)MemoryManager::Alloc(4096, __FILE__, __LINE__, true);
        snprintf(g_pCommandLine, 4096, "-game \"%s\"", g_pExitGame_CMD);

        g_bLaunchedFromPlayer = false;
        g_pPrevSaveDirectory  = NULL;
        g_ReStart             = true;

        MemoryManager::Free(g_pExitGame_CMD);
        g_pExitGame_CMD = NULL;
    }
}

// ============================================================================
// Init (GameMaker.cpp:988)
// ============================================================================
bool Init()
{
    RomDisk::Init(g_RomDisk);
    Timing_Init();
    InitFastCRC();
    INITIALIZE_PlatformSpecific();
    INITIALIZE_Support_File();
    INITIALIZE_Graphics_Draw();
    INITIALIZE_Code_Constant();
    INITIALIZE_Graphics_Window();
    INITIALIZE_Particle_Main();
    INITIALIZE_Run_Global();
    INITIALIZE_Sound_DirectX();
    INITIALIZE_Variable_BuiltIn();
    INITIALIZE_Path();
    INITIALIZE_Score();
    INITIALIZE_Main();
    g_CM.SetupGMLFunctions();
    ProcessMessages();
    return true;
}

// ============================================================================
// InitGMLFunctions (GameMaker.cpp:1021)
// ============================================================================
void InitGMLFunctions()
{
    init_csol.Output("HighScore..");
    HighScore_InitLoad();
    init_csol.Output("Game..");
    InitGameFunctions();
    init_csol.Output("Math..");
    InitMathFunctions();
    init_csol.Output("Graphic..");
    InitGraphicFunctions();
    init_csol.Output("Action..");
    InitActionFunctions();
    init_csol.Output("File..");
    InitFileFunctions();
    init_csol.Output("Resource..");
    InitResourceFunctions();
    init_csol.Output("Interaction..");
    InitInteractionFunctions();
    init_csol.Output("3D..");
    Init3DFunctions();
    init_csol.Output("Particle..");
    InitParticlesFunctions();
    init_csol.Output("Misc..");
    InitMiscFunctions();
    init_csol.Output("DS..");
    InitDataStructuresFunctions();
    init_csol.Output("Sound..");
    InitSoundFunctions();
    init_csol.Output("Physics..");
    InitPhysicsFunctions();
    init_csol.Output("Gamepad..");
    InitGamepadFunctions();
    init_csol.Output("Buffers..");
    InitBufferFunctions();
    InitBufferVertexFunctions();
    init_csol.Output("Networking..");
    InitNetworkingFunctions();
    init_csol.Output("Shaders..");
    InitShaderFunctions();
    InitVertexFormats();
    InitSteamFunctions();
    InitPushFunctions();
    init_csol.Output("YoYo..");
    InitYoYoFunctions();
    InitMetroFunctions();
    CLayerManager::InitLayerFunctions();
    init_csol.Output("Fini\n");
}

// ============================================================================
// SetLaunchedFromPlayer (GameMaker.cpp:1072)
// ============================================================================
void SetLaunchedFromPlayer(const char* _pGameFile, bool _fromPlayer)
{
    (void)_pGameFile;
    g_bLaunchedFromPlayer = _fromPlayer;
}
