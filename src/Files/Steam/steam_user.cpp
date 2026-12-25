// ============================================================================
// Files/Steam/steam_user.cpp
// Steamworks ISteamUser & ISteamUtils identity wrappers.
// ============================================================================

#include "Platform/common.h"
#include "Files/Steam/Steam_Internal.h"

double Steam_User_IsLoggedOn()
{
    return SteamUser()->BLoggedOn() ? 1.0 : 0.0;
}

uint64 Steam_User_GetSteamID()
{
    CSteamID steamID = SteamUser()->GetSteamID();
    return steamID.ConvertToUint64();
}

double Steam_User_GetAccountID()
{
    CSteamID steamID = SteamUser()->GetSteamID();
    return (double)steamID.GetAccountID();
}

double Steam_Utils_GetAppId()
{
    return (double)SteamUtils()->GetAppID();
}
