// ============================================================================
// Files/Steam/steam_apps.cpp
// Steamworks ISteamApps wrappers (DLC ownership/installation & game languages).
// ============================================================================

#include "Platform/common.h"
#include "Files/Steam/Steam_Internal.h"

double Steam_Apps_DoesUserOwnDLC(double dlcAppId)
{
    AppId_t appId = (AppId_t)dlcAppId;
    return SteamApps()->BIsSubscribedApp(appId) ? 1.0 : 0.0;
}

double Steam_Apps_HasUserInstalledDLC(double dlcAppId)
{
    AppId_t appId = (AppId_t)dlcAppId;
    return SteamApps()->BIsDlcInstalled(appId) ? 1.0 : 0.0;
}

const char* Steam_Apps_CurrentGameLanguage()
{
    return SteamApps()->GetCurrentGameLanguage();
}

const char* Steam_Apps_AvailableGameLanguages()
{
    return SteamApps()->GetAvailableGameLanguages();
}
