// ============================================================================
// Files/Steam/steam_friends.cpp
// Steamworks ISteamFriends overlay activation, overlay state callbacks, and
// persona name queries.
// ============================================================================

#include <stddef.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/IO/LoadSave.h"
#include "Files/Object/Object_Class.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Steam/Steam_Internal.h"

// ============================================================================
// Overlay dialog name lookup table & callback handler
// ============================================================================

static const char* s_pszOverlayNames[6] =
{
    "Friends",
    "Community",
    "Players",
    "Settings",
    "OfficialGameGroup",
    "Achievements",
};

class CSteamFriendsCallbacks
{
public:
    CSteamFriendsCallbacks()
        : m_CallbackOverlayActivated(this, &CSteamFriendsCallbacks::OnGameOverlayActivated)
        , m_bOverlayActivated(false)
    {
    }

    STEAM_CALLBACK(CSteamFriendsCallbacks, OnGameOverlayActivated, GameOverlayActivated_t, m_CallbackOverlayActivated);

    /* +0x0018 */ bool m_bOverlayActivated;
};

YY_LAYOUT_ASSERT(sizeof(CSteamFriendsCallbacks) == 28, "CSteamFriendsCallbacks size mismatch");
YY_LAYOUT_ASSERT(offsetof(CSteamFriendsCallbacks, m_bOverlayActivated) == 0x18, "CSteamFriendsCallbacks::m_bOverlayActivated offset mismatch");

void CSteamFriendsCallbacks::OnGameOverlayActivated(GameOverlayActivated_t* callback)
{
    if (callback->m_bActive != 0)
    {
        m_bOverlayActivated = true;
        dbg_csol.Output("Steam overlay now active\n");
    }
    else
    {
        m_bOverlayActivated = false;
        dbg_csol.Output("Steam overlay now inactive\n");
    }
}

static const char              gUnknownString[8]  = "Unknown";
static CSteamFriendsCallbacks* m_pFriendsCallback = NULL;

// ============================================================================
// Steam_Friends_* & Steam_Utils_IsOverlayEnabled API
// ============================================================================

double Steam_Friends_ActivateGameOverlay(int iOverlay)
{
    ISteamFriends* pFriends = SteamFriends();
    if (pFriends != NULL && (unsigned int)iOverlay < 6u)
    {
        pFriends->ActivateGameOverlay(s_pszOverlayNames[iOverlay]);
        return 1.0;
    }
    return 0.0;
}

const char* Steam_Friends_GetPersonaName()
{
    ISteamFriends* pFriends = SteamFriends();
    if (pFriends != NULL)
    {
        return pFriends->GetPersonaName();
    }
    return gUnknownString;
}

double Steam_Utils_IsOverlayEnabled()
{
    ISteamUtils* pUtils = SteamUtils();
    if (pUtils != NULL && pUtils->IsOverlayEnabled())
    {
        return 1.0;
    }
    return 0.0;
}

double Steam_Friends_IsOverlayActive()
{
    if (m_pFriendsCallback != NULL && m_pFriendsCallback->m_bOverlayActivated)
    {
        return 1.0;
    }
    return 0.0;
}

double Steam_Friends_ActivateOverlayBrowser(const char* pszUrl)
{
    SteamFriends()->ActivateGameOverlayToWebPage(pszUrl);
    return 1.0;
}

double Steam_Friends_ActivateOverlayUser(const char* pszDialog, int64 _steamId)
{
    SteamFriends()->ActivateGameOverlayToUser(pszDialog, CSteamID((uint64)_steamId));
    return 1.0;
}

double Steam_Friends_ActivateOverlayStore(double _appId)
{
    SteamFriends()->ActivateGameOverlayToStore((AppId_t)_appId, k_EOverlayToStoreFlag_None);
    return 1.0;
}

double Steam_Friends_GetUserPersonaName(int64 _steamId)
{
    CSteamID steamId((uint64)_steamId);
    if (SteamFriends()->RequestUserInformation(steamId, true))
    {
        int id = g_HTTP_ID++;
        return (double)id;
    }

    const char* pszName = SteamFriends()->GetFriendPersonaName(steamId);
    int id = g_HTTP_ID + 1;
    int dsMap = CreateDsMap(
        3,
        "id", (double)id, (const char*)NULL,
        "event_type", 0.0, "user_persona_name",
        "persona_name", 0.0, pszName);
    dsMapAddInt64(dsMap, (char*)"steamid", _steamId);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
    return (double)id;
}

void Steam_Friends_Init()
{
    m_pFriendsCallback = new CSteamFriendsCallbacks();
}

void Steam_Friends_Shutdown()
{
    if (m_pFriendsCallback != NULL)
    {
        delete m_pFriendsCallback;
    }
    m_pFriendsCallback = NULL;
}
