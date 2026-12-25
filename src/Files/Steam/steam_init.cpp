// ============================================================================
// Files/Steam/steam_init.cpp
// Steamworks initialization, steam_appid.txt handling, callback pumping,
// shutdown, restart detection, and debug warning hook.
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Support/Support_File.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Steam/Steam_Internal.h"
#include "GameMaker.h"

// ============================================================================
// Global & file-scope Steam lifecycle state (Files/Steam/steam_init.cpp:30-35)
// ============================================================================

const char* g_pSteamErrorMsg    = NULL;
bool        g_bUseSteam         = false;
bool        g_bSteamReleaseMode = false;
bool        g_bSteamExit        = false;

static bool g_bSteamInitialised = false;
static bool g_bSteamInitFailed  = false;

// ============================================================================
// Steam_IsInitialised (0x006b9450)
// ============================================================================

bool Steam_IsInitialised()
{
    return g_bSteamInitialised;
}

// ============================================================================
// SteamAPIDebugTextHook (0x006b9460, extern "C")
// ============================================================================

extern "C" void SteamAPIDebugTextHook(int nSeverity, const char* pchDebugText)
{
    (void)nSeverity;
    dbg_csol.Output(pchDebugText);
}

// ============================================================================
// Steam_Init (0x006b9480)
// ============================================================================

void Steam_Init()
{
    if (g_bSteamInitialised || g_bSteamInitFailed)
    {
        dbg_csol.Output("Steam already initialised\n");
        return;
    }

    uint32 appId = 0;
    if (g_SteamAppId != 0)
    {
        char filename[1040];
        const char* exeName = GetExeName();
        const char* exePath = ExtractFilePath(exeName);
        snprintf(filename, 1024, "%s/steam_appid.txt", exePath);
        dbg_csol.Output("steamfile:%s\n", filename);

        g_bUseSteam = true;
        if (g_SteamAppId < 0)
        {
            appId = (uint32)(-g_SteamAppId);
            g_bSteamReleaseMode = true;
            dbg_csol.Output("Steam being initialised with appId %d\n", (int)appId);
        }
        else
        {
            g_bSteamReleaseMode = false;
            FILE* fp = fopen(filename, "wb");
            char appIdStr[32];
            snprintf(appIdStr, sizeof(appIdStr), "%d", g_SteamAppId);
            if (fp != NULL)
            {
                fwrite(appIdStr, 1u, strlen(appIdStr), fp);
                fclose(fp);
            }
            else
            {
                dbg_csol.Output("Failed to open %s\n", filename);
            }
            appId = 0;
        }
    }

    if (!g_bUseSteam)
    {
        return;
    }

    dbg_csol.Output("Steam_Init\n");

    if (!LoadSteamLib())
    {
        dbg_csol.Output("Failed LoadSteamLib() call: %s\n", g_pSteamErrorMsg);
    }
    else
    {
        dbg_csol.Output("Steam - SteamAPI_RestartAppIfNecessary\n");
        if (g_fDoSteamRestart && g_pSteamAPI_RestartAppIfNecessary(appId))
        {
            dbg_csol.Output("Steam - Restart required\n");
            if (g_bSteamReleaseMode)
            {
                g_bSteamExit = true;
            }
        }
        else
        {
            dbg_csol.Output("Steam - Steamworks_InitCEGLibrary\n");
            dbg_csol.Output("Steam - SteamAPI_InitSafe\n");
            if (g_pSteamAPI_InitSafe())
            {
                g_SteamContext = new CSteamAPIContext();
                g_SteamContext->Init();

                dbg_csol.Output("Steam - SteamApps()->BIsSubscribed()\n");
                if (SteamApps()->BIsSubscribed())
                {
                    dbg_csol.Output("Steam - SteamClient()->SetWarningMessageHook()\n");
                    SteamClient()->SetWarningMessageHook(&SteamAPIDebugTextHook);

                    dbg_csol.Output("Steam - Steamworks_SelfCheck()\n");
                    dbg_csol.Output("Steam - Steam_UserStats_Init()\n");
                    Steam_UserStats_Init();

                    dbg_csol.Output("Steam - Steam_RemoteStorage_Init()\n");
                    Steam_RemoteStorage_Init();

                    dbg_csol.Output("Steam - Steam_Screenshots_Init()\n");
                    Steam_Screenshots_Init();

                    dbg_csol.Output("Steam - Steam_Friends_Init()\n");
                    Steam_Friends_Init();

                    dbg_csol.Output("Steam - Steam_UGC_Init()\n");
                    Steam_UGC_Init();

                    g_bSteamInitialised = true;
                    dbg_csol.Output("g_bSteamInitialised being set to true");
                    dbg_csol.Output("Steam_Init\n");
                    dbg_csol.Output("LoadSteamLib and _steamInit both ok\n");
                    return;
                }

                dbg_csol.Output("SteamApps()->BIsSubscribed() failed\n");
                g_pSteamErrorMsg = "Steam must be running to play this game (user not subscribed)";
                g_pSteamAPI_Shutdown();
            }
            else
            {
                dbg_csol.Output("SteamAPI_InitSafe() failed\n");
                g_pSteamErrorMsg = "Steam must be running to play this game (SteamAPI_InitSafe() failed)";
            }
        }
        dbg_csol.Output("Steam_Init\n");
    }

    g_bSteamInitFailed = true;
    if (g_pSteamErrorMsg != NULL)
    {
        dbg_csol.Output("SteamInit failed: %s\n", g_pSteamErrorMsg);
    }
    else
    {
        dbg_csol.Output("SteamInit failed with no msg\n");
    }

    UnloadSteamLib();
    if (g_bSteamReleaseMode)
    {
        g_bSteamExit = true;
    }
}

// ============================================================================
// Steam_Process (0x006b98d0)
// ============================================================================

void Steam_Process()
{
    if (g_bSteamInitialised)
    {
        g_pSteamAPI_RunCallbacks();
        Steam_UserStats_Process();
    }
}

// ============================================================================
// Steam_Shutdown (0x006b98f0)
// ============================================================================

void Steam_Shutdown()
{
    if (g_bSteamInitialised)
    {
        dbg_csol.Output("Steam_Shutdown\n");
        Steam_UserStats_Shutdown();
        Steam_RemoteStorage_Shutdown();
        Steam_Screenshots_Shutdown();
        Steam_Friends_Shutdown();
        Steam_UGC_Shutdown();
        g_pSteamAPI_Shutdown();
        g_bSteamInitialised = false;
        UnloadSteamLib();
    }
}

// ============================================================================
// Check_Steam_Restart (0x006b9950)
// ============================================================================

bool Check_Steam_Restart()
{
    if (g_bUseSteam && g_bSteamExit)
    {
        dbg_csol.Output("Steam restarting via client\n");
        return true;
    }
    return false;
}

// ============================================================================
// MacAppSteamInit (0x006b9990)
// ============================================================================

void MacAppSteamInit(const char* pSteamId)
{
    int appId = (int)strtol(pSteamId, NULL, 10);
    dbg_csol.Output("MacAppSteamInit %d\n", appId);
    if (appId != 0)
    {
        g_SteamAppId = (appId > 0) ? -appId : appId;
        Steam_Init();
    }
}
