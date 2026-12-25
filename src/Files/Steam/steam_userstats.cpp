// ============================================================================
// Files/Steam/steam_userstats.cpp
// Steamworks ISteamUserStats integration: achievements, int/float/avgrate
// stats, leaderboard creation/lookup/caching, queued score uploads with
// optional buffer payload, and asynchronous leaderboard score downloads with
// base64-encoded extra data JSON events.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/IO/LoadSave.h"
#include "Files/Object/Object_Class.h"
#include "Files/Run/Run_Main.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Steam/Steam_Internal.h"

// ============================================================================
// Internal leaderboard & callback structures (verified against DWARF)
// ============================================================================

class CLeaderboardUploadHandler;
class CLeaderboardDownloadHandler;
class CLeaderboardFindHandler;

bool OnUploadScoreResult(LeaderboardScoreUploaded_t* pCallback, bool bIOFailure, CLeaderboardUploadHandler* pHandler);
void OnDownloadScoreResult(LeaderboardScoresDownloaded_t* pCallback, bool bIOFailure, int callId);
bool OnFindLeaderboardResult(LeaderboardFindResult_t* pCallback, bool bIOFailure, CLeaderboardFindHandler* pHandler);
int  LeaderboardDownloadAsync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap);

class UserStatCallbacks
{
public:
    UserStatCallbacks();

    STEAM_CALLBACK(UserStatCallbacks, OnUserStatsStored,   UserStatsStored_t,       m_CallbackUserStatsStored);
    STEAM_CALLBACK(UserStatCallbacks, OnAchievementStored, UserAchievementStored_t, m_CallbackAchievementStored);
    STEAM_CALLBACK(UserStatCallbacks, OnUserStatsReceived, UserStatsReceived_t,     m_CallbackUserStatsReceived);
};

YY_LAYOUT_ASSERT(sizeof(UserStatCallbacks) == 72, "UserStatCallbacks size mismatch");
YY_LAYOUT_ASSERT(offsetof(UserStatCallbacks, m_CallbackUserStatsStored)   == 0x00, "UserStatCallbacks::m_CallbackUserStatsStored offset mismatch");
YY_LAYOUT_ASSERT(offsetof(UserStatCallbacks, m_CallbackAchievementStored) == 0x18, "UserStatCallbacks::m_CallbackAchievementStored offset mismatch");
YY_LAYOUT_ASSERT(offsetof(UserStatCallbacks, m_CallbackUserStatsReceived) == 0x30, "UserStatCallbacks::m_CallbackUserStatsReceived offset mismatch");

class CLeaderboardUploadHandler
{
public:
    /* +0x0000 */ int m_postId;
    /* +0x0004 */ CCallResult<CLeaderboardUploadHandler, LeaderboardScoreUploaded_t> m_SteamCallResultUploadScore;

    void OnUploadResult(LeaderboardScoreUploaded_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CLeaderboardUploadHandler) == 36, "CLeaderboardUploadHandler size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLeaderboardUploadHandler, m_postId) == 0x00, "CLeaderboardUploadHandler::m_postId offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLeaderboardUploadHandler, m_SteamCallResultUploadScore) == 0x04, "CLeaderboardUploadHandler::m_SteamCallResultUploadScore offset mismatch");

class CLeaderboardDownloadHandler
{
public:
    /* +0x0000 */ int m_callID;
    /* +0x0004 */ CCallResult<CLeaderboardDownloadHandler, LeaderboardScoresDownloaded_t> m_SteamCallResultDownloadScore;

    void OnDownloadResult(LeaderboardScoresDownloaded_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CLeaderboardDownloadHandler) == 36, "CLeaderboardDownloadHandler size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLeaderboardDownloadHandler, m_callID) == 0x00, "CLeaderboardDownloadHandler::m_callID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLeaderboardDownloadHandler, m_SteamCallResultDownloadScore) == 0x04, "CLeaderboardDownloadHandler::m_SteamCallResultDownloadScore offset mismatch");

class CLeaderboardFindHandler
{
public:
    /* +0x0000 */ char                                                             m_pszName[128];
    /* +0x0080 */ CCallResult<CLeaderboardFindHandler, LeaderboardFindResult_t>    m_SteamCallResultFindLeaderboard;
    /* +0x00a0 */ bool                                                             m_bCreate;
    /* +0x00a4 */ ELeaderboardSortMethod                                           m_sortMethod;
    /* +0x00a8 */ ELeaderboardDisplayType                                          m_displayType;

    void OnFindLeaderboard(LeaderboardFindResult_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CLeaderboardFindHandler) == 172, "CLeaderboardFindHandler size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLeaderboardFindHandler, m_SteamCallResultFindLeaderboard) == 0x80, "CLeaderboardFindHandler::m_SteamCallResultFindLeaderboard offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLeaderboardFindHandler, m_bCreate) == 0xa0, "CLeaderboardFindHandler::m_bCreate offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLeaderboardFindHandler, m_sortMethod) == 0xa4, "CLeaderboardFindHandler::m_sortMethod offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLeaderboardFindHandler, m_displayType) == 0xa8, "CLeaderboardFindHandler::m_displayType offset mismatch");

struct SLBRequest
{
    /* +0x0000 */ char              m_pszName[128];
    /* +0x0080 */ bool              m_bPost;
    /* +0x0084 */ int               m_method;
    /* +0x0088 */ int               m_score;
    /* +0x008c */ int               m_rangeStart;
    /* +0x0090 */ int               m_rangeEnd;
    /* +0x0094 */ HTTP_REQ_CONTEXT* m_pContext;
    /* +0x0098 */ SLBRequest*       m_pNext;
    /* +0x009c */ int               m_postId;
    /* +0x00a0 */ int32*            m_pExtraData;
    /* +0x00a4 */ int               m_extraDataCount;
};

YY_LAYOUT_ASSERT(sizeof(SLBRequest) == 168, "SLBRequest size mismatch");
YY_LAYOUT_ASSERT(offsetof(SLBRequest, m_bPost) == 0x80, "SLBRequest::m_bPost offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SLBRequest, m_pContext) == 0x94, "SLBRequest::m_pContext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SLBRequest, m_extraDataCount) == 0xa4, "SLBRequest::m_extraDataCount offset mismatch");

struct SLeaderboardInfo
{
    /* +0x0000 */ SteamLeaderboard_t m_hSteamLeaderboard;
    /* +0x0008 */ char               m_pszName[128];
    /* +0x0088 */ bool               m_bLeaderboardFound;
    /* +0x0089 */ bool               m_bRequestedCreate;
};

YY_LAYOUT_ASSERT(sizeof(SLeaderboardInfo) == 140, "SLeaderboardInfo size mismatch");
YY_LAYOUT_ASSERT(offsetof(SLeaderboardInfo, m_pszName) == 0x08, "SLeaderboardInfo::m_pszName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SLeaderboardInfo, m_bLeaderboardFound) == 0x88, "SLeaderboardInfo::m_bLeaderboardFound offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SLeaderboardInfo, m_bRequestedCreate) == 0x89, "SLeaderboardInfo::m_bRequestedCreate offset mismatch");

struct SLeaderboardEntryDetails
{
    /* +0x0000 */ int   count;
    /* +0x0004 */ int32 data[64];
};
YY_LAYOUT_ASSERT(sizeof(SLeaderboardEntryDetails) == 260, "SLeaderboardEntryDetails size mismatch");

struct SLeaderboardDownloadData
{
    /* +0x0000 */ SteamLeaderboard_t       hLeaderboard;
    /* +0x0008 */ char                     szName[128];
    /* +0x0088 */ int                      numEntries;
    /* +0x008c */ LeaderboardEntry_t       entries[100];
    /* +0x0b7c */ SLeaderboardEntryDetails details[100];
};
YY_LAYOUT_ASSERT(sizeof(SLeaderboardDownloadData) == 28940, "SLeaderboardDownloadData size mismatch");

// ============================================================================
// File-scope state (Files/Steam/steam_userstats.cpp)
// ============================================================================

static UserStatCallbacks* m_pUserStatCallback  = NULL;
static SLBRequest*        g_pLBQueue           = NULL;
static int                m_MaxLeaderboards    = 64;
static SLeaderboardInfo*  m_aLeaderboardInfo   = NULL;
static int                m_numLeaderboardInfo = 0;
static bool               m_bStatsReady        = false;
static bool               m_bStoreStats        = false;
static int                s_postId             = 1;

// ============================================================================
// Callback & handler member methods
// ============================================================================

UserStatCallbacks::UserStatCallbacks()
    : m_CallbackUserStatsStored(this, &UserStatCallbacks::OnUserStatsStored)
    , m_CallbackAchievementStored(this, &UserStatCallbacks::OnAchievementStored)
    , m_CallbackUserStatsReceived(this, &UserStatCallbacks::OnUserStatsReceived)
{
}

void UserStatCallbacks::OnUserStatsReceived(UserStatsReceived_t* pCallback)
{
    if (pCallback->m_nGameID == SteamUtils()->GetAppID())
    {
        if (pCallback->m_eResult == k_EResultOK)
        {
            dbg_csol.Output("Received stats and achievements from Steam\n");
            m_bStatsReady = true;
        }
        else
        {
            dbg_csol.Output("RequestStats - failed: %d\n", pCallback->m_eResult);
        }
    }
}

void UserStatCallbacks::OnUserStatsStored(UserStatsStored_t* pCallback)
{
    if (pCallback->m_nGameID == SteamUtils()->GetAppID())
    {
        if (pCallback->m_eResult == k_EResultOK)
        {
            dbg_csol.Output("StoreStats - success\n");
        }
        else if (pCallback->m_eResult == k_EResultInvalidParam)
        {
            dbg_csol.Output("StoreStats - some failed to validate\n");
        }
        else
        {
            dbg_csol.Output("Error storing stats\n");
        }
    }
}

void UserStatCallbacks::OnAchievementStored(UserAchievementStored_t* pCallback)
{
    if (pCallback->m_nGameID == SteamUtils()->GetAppID())
    {
        dbg_csol.Output("achievement store SUCCESS\n");
    }
}

void CLeaderboardUploadHandler::OnUploadResult(LeaderboardScoreUploaded_t* pCallback, bool bIOFailure)
{
    OnUploadScoreResult(pCallback, bIOFailure, this);
    delete this;
}

void CLeaderboardDownloadHandler::OnDownloadResult(LeaderboardScoresDownloaded_t* pCallback, bool bIOFailure)
{
    OnDownloadScoreResult(pCallback, bIOFailure, m_callID);
    delete this;
}

void CLeaderboardFindHandler::OnFindLeaderboard(LeaderboardFindResult_t* pCallback, bool bIOFailure)
{
    if (OnFindLeaderboardResult(pCallback, bIOFailure, this))
    {
        delete this;
    }
}

// ============================================================================
// Leaderboard queue & cache helpers
// ============================================================================

void QueueLBRequest(SLBRequest* pRequest)
{
    if (g_pLBQueue != NULL)
    {
        pRequest->m_pNext = g_pLBQueue;
    }
    g_pLBQueue = pRequest;
}

void DoLBRequest(SLBRequest* pRequest, SteamLeaderboard_t hLeaderboard)
{
    const char* pszLBName = SteamUserStats()->GetLeaderboardName(hLeaderboard);
    if (pRequest->m_bPost)
    {
        dbg_csol.Output("Sending queued LB post: %s, %d \n", pszLBName, pRequest->m_score);
        SteamAPICall_t hCall = SteamUserStats()->UploadLeaderboardScore(
            hLeaderboard,
            k_ELeaderboardUploadScoreMethodKeepBest,
            pRequest->m_score,
            pRequest->m_pExtraData,
            pRequest->m_extraDataCount);

        CLeaderboardUploadHandler* pHandler = new CLeaderboardUploadHandler();
        pHandler->m_postId = pRequest->m_postId;
        pHandler->m_SteamCallResultUploadScore.Set(hCall, pHandler, &CLeaderboardUploadHandler::OnUploadResult);
    }
    else
    {
        dbg_csol.Output(
            "Sending queued LB get: %s, %d, %d, %d, %d \n",
            pszLBName,
            pRequest->m_pContext->ID,
            pRequest->m_method,
            pRequest->m_rangeStart,
            pRequest->m_rangeEnd);

        SteamAPICall_t hCall = SteamUserStats()->DownloadLeaderboardEntries(
            hLeaderboard,
            (ELeaderboardDataRequest)pRequest->m_method,
            pRequest->m_rangeStart,
            pRequest->m_rangeEnd);

        CLeaderboardDownloadHandler* pHandler = new CLeaderboardDownloadHandler();
        pHandler->m_callID = pRequest->m_pContext->ID;
        pHandler->m_SteamCallResultDownloadScore.Set(hCall, pHandler, &CLeaderboardDownloadHandler::OnDownloadResult);
    }
}

bool LookupLeaderboardHandle(const char* pszName, SteamLeaderboard_t& handle)
{
    for (int i = 0; i < m_numLeaderboardInfo; ++i)
    {
        if (strncmp(pszName, m_aLeaderboardInfo[i].m_pszName, 128) == 0 &&
            m_aLeaderboardInfo[i].m_bLeaderboardFound)
        {
            handle = m_aLeaderboardInfo[i].m_hSteamLeaderboard;
            return true;
        }
    }
    return false;
}

void SendLBRequests()
{
    SLBRequest* pPrev = NULL;
    SLBRequest* pCurr = g_pLBQueue;

    while (pCurr != NULL)
    {
        SLBRequest* pNext = pCurr->m_pNext;
        SteamLeaderboard_t hLeaderboard = 0;
        if (LookupLeaderboardHandle(pCurr->m_pszName, hLeaderboard))
        {
            DoLBRequest(pCurr, hLeaderboard);
            if (pPrev != NULL)
            {
                pPrev->m_pNext = pNext;
            }
            else
            {
                g_pLBQueue = pNext;
            }
            if (pCurr->m_pExtraData != NULL)
            {
                MemoryManager::Free(pCurr->m_pExtraData);
            }
            delete pCurr;
        }
        else
        {
            pPrev = pCurr;
        }
        pCurr = pNext;
    }
}

void RemoveLBRequests(const char* pszLBName)
{
    SLBRequest* pPrev = NULL;
    SLBRequest* pCurr = g_pLBQueue;

    while (pCurr != NULL)
    {
        SLBRequest* pNext = pCurr->m_pNext;
        if (strncmp(pszLBName, pCurr->m_pszName, 128) == 0)
        {
            if (pCurr->m_pContext != NULL)
            {
                pCurr->m_pContext->State      = HTTP_STATE_COMPLETE;
                pCurr->m_pContext->httpStatus = -1;
            }
            if (pPrev != NULL)
            {
                pPrev->m_pNext = pNext;
            }
            else
            {
                g_pLBQueue = pNext;
            }
            if (pCurr->m_pExtraData != NULL)
            {
                MemoryManager::Free(pCurr->m_pExtraData);
            }
            delete pCurr;
        }
        else
        {
            pPrev = pCurr;
        }
        pCurr = pNext;
    }
}

void AddLeaderboardInfo(const char* pszName, bool bRequestCreate)
{
    SLeaderboardInfo& info = m_aLeaderboardInfo[m_numLeaderboardInfo];
    strncpy(info.m_pszName, pszName, 128);
    info.m_bRequestedCreate  = bRequestCreate;
    info.m_bLeaderboardFound = false;
    ++m_numLeaderboardInfo;

    if (m_numLeaderboardInfo >= m_MaxLeaderboards)
    {
        m_MaxLeaderboards += 64;
        m_aLeaderboardInfo = (SLeaderboardInfo*)MemoryManager::ReAlloc(
            m_aLeaderboardInfo,
            sizeof(SLeaderboardInfo) * (size_t)m_MaxLeaderboards);
    }
}

bool GetLeaderboardHandle(const char* pszName, SteamLeaderboard_t& handle)
{
    for (int i = 0; i < m_numLeaderboardInfo; ++i)
    {
        if (strncmp(pszName, m_aLeaderboardInfo[i].m_pszName, 128) == 0)
        {
            if (m_aLeaderboardInfo[i].m_bLeaderboardFound)
            {
                handle = m_aLeaderboardInfo[i].m_hSteamLeaderboard;
                return true;
            }
            return false;
        }
    }

    AddLeaderboardInfo(pszName, false);
    SteamAPICall_t hCall = SteamUserStats()->FindLeaderboard(pszName);

    CLeaderboardFindHandler* pHandler = new CLeaderboardFindHandler();
    strncpy(pHandler->m_pszName, pszName, 128);
    pHandler->m_bCreate = false;
    pHandler->m_SteamCallResultFindLeaderboard.Set(hCall, pHandler, &CLeaderboardFindHandler::OnFindLeaderboard);
    return false;
}

bool GetLeaderboardHandleCreate(const char* pszName, SteamLeaderboard_t& handle, int sortMethod, int displayType)
{
    bool bFoundEntry = false;
    for (int i = 0; i < m_numLeaderboardInfo; ++i)
    {
        if (strncmp(pszName, m_aLeaderboardInfo[i].m_pszName, 128) == 0)
        {
            if (m_aLeaderboardInfo[i].m_bLeaderboardFound)
            {
                handle = m_aLeaderboardInfo[i].m_hSteamLeaderboard;
                return true;
            }
            if (m_aLeaderboardInfo[i].m_bRequestedCreate)
            {
                return false;
            }
            m_aLeaderboardInfo[i].m_bRequestedCreate = true;
            bFoundEntry = true;
            break;
        }
    }

    if (!bFoundEntry)
    {
        AddLeaderboardInfo(pszName, true);
    }

    SteamAPICall_t hCall = SteamUserStats()->FindOrCreateLeaderboard(
        pszName,
        (ELeaderboardSortMethod)sortMethod,
        (ELeaderboardDisplayType)displayType);

    CLeaderboardFindHandler* pHandler = new CLeaderboardFindHandler();
    strncpy(pHandler->m_pszName, pszName, 128);
    pHandler->m_bCreate     = true;
    pHandler->m_sortMethod  = (ELeaderboardSortMethod)sortMethod;
    pHandler->m_displayType = (ELeaderboardDisplayType)displayType;
    pHandler->m_SteamCallResultFindLeaderboard.Set(hCall, pHandler, &CLeaderboardFindHandler::OnFindLeaderboard);
    return false;
}

bool OnFindLeaderboardResult(LeaderboardFindResult_t* pCallback, bool bIOFailure, CLeaderboardFindHandler* pHandler)
{
    int idx = -1;
    for (int i = 0; i < m_numLeaderboardInfo; ++i)
    {
        if (strncmp(pHandler->m_pszName, m_aLeaderboardInfo[i].m_pszName, 128) == 0)
        {
            idx = i;
            break;
        }
    }

    if (idx < 0)
    {
        dbg_csol.Output("ERROR: failed to find entry for leaderboard: %s\n", pHandler->m_pszName);
        return true;
    }

    if (bIOFailure)
    {
        dbg_csol.Output("IO Error finding leaderboard \"%s\" - retrying\n", pHandler->m_pszName);
        SteamAPICall_t hCall;
        if (pHandler->m_bCreate)
        {
            hCall = SteamUserStats()->FindOrCreateLeaderboard(
                pHandler->m_pszName,
                pHandler->m_sortMethod,
                pHandler->m_displayType);
        }
        else
        {
            hCall = SteamUserStats()->FindLeaderboard(pHandler->m_pszName);
        }
        pHandler->m_SteamCallResultFindLeaderboard.Set(hCall, pHandler, &CLeaderboardFindHandler::OnFindLeaderboard);
        return false;
    }

    if (pCallback->m_bLeaderboardFound != 0)
    {
        dbg_csol.Output("found leaderboard: %s\n", pHandler->m_pszName);
        m_aLeaderboardInfo[idx].m_bLeaderboardFound = true;
        m_aLeaderboardInfo[idx].m_hSteamLeaderboard = pCallback->m_hSteamLeaderboard;
        SendLBRequests();
    }
    else
    {
        dbg_csol.Output("Failed to find leaderboard \"%s\"\n", pHandler->m_pszName);
        RemoveLBRequests(pHandler->m_pszName);
        int lastIdx = m_numLeaderboardInfo - 1;
        if (m_numLeaderboardInfo >= 2)
        {
            memcpy(&m_aLeaderboardInfo[idx], &m_aLeaderboardInfo[lastIdx], sizeof(SLeaderboardInfo));
        }
        m_numLeaderboardInfo = lastIdx;
    }

    return true;
}

// ============================================================================
// Achievements & Stats API
// ============================================================================

double Steam_UserStats_SetAchievement(const char* pAchievementID)
{
    if (m_bStatsReady && SteamUserStats()->SetAchievement(pAchievementID))
    {
        m_bStoreStats = true;
        return 1.0;
    }
    return 0.0;
}

double Steam_UserStats_GetAchievement(const char* pAchievementID)
{
    if (m_bStatsReady)
    {
        bool bAchieved = false;
        if (SteamUserStats()->GetAchievement(pAchievementID, &bAchieved))
        {
            return bAchieved ? 1.0 : 0.0;
        }
    }
    return 0.0;
}

double Steam_UserStats_ClearAchievement(const char* pAchievementID)
{
    if (m_bStatsReady && SteamUserStats()->ClearAchievement(pAchievementID))
    {
        m_bStoreStats = true;
        return 1.0;
    }
    return 0.0;
}

double Steam_UserStats_SetStatInt(const char* pStatName, double val)
{
    if (m_bStatsReady && SteamUserStats()->SetStat(pStatName, (int32)val))
    {
        m_bStoreStats = true;
        return 1.0;
    }
    return 0.0;
}

double Steam_UserStats_SetStatFloat(const char* pStatName, double val)
{
    if (m_bStatsReady && SteamUserStats()->SetStat(pStatName, (float)val))
    {
        m_bStoreStats = true;
        return 1.0;
    }
    return 0.0;
}

double Steam_UserStats_SetStatAvgRate(const char* pStatName, double dCountThisSession, double dSessionLength)
{
    if (m_bStatsReady && SteamUserStats()->UpdateAvgRateStat(pStatName, (float)dCountThisSession, dSessionLength))
    {
        m_bStoreStats = true;
        return 1.0;
    }
    return 0.0;
}

double Steam_UserStats_GetStatInt(const char* pStatName)
{
    if (m_bStatsReady)
    {
        int32 val = 0;
        if (SteamUserStats()->GetStat(pStatName, &val))
        {
            return (double)val;
        }
    }
    return 0.0;
}

double Steam_UserStats_GetStatFloat(const char* pStatName)
{
    if (m_bStatsReady)
    {
        float val = 0.0f;
        if (SteamUserStats()->GetStat(pStatName, &val))
        {
            return (double)val;
        }
    }
    return 0.0;
}

double Steam_UserStats_GetStatAvgRate(const char* pStatName)
{
    if (m_bStatsReady)
    {
        float val = 0.0f;
        if (SteamUserStats()->GetStat(pStatName, &val))
        {
            return (double)val;
        }
    }
    return 0.0;
}

double Steam_UserStats_ResetAllStats()
{
    if (m_bStatsReady && SteamUserStats() != NULL)
    {
        SteamUserStats()->ResetAllStats(false);
        m_bStoreStats = true;
        return 1.0;
    }
    return 0.0;
}

double Steam_UserStats_ResetAllStatsAndAchievements()
{
    if (m_bStatsReady && SteamUserStats() != NULL)
    {
        SteamUserStats()->ResetAllStats(true);
        m_bStoreStats = true;
        return 1.0;
    }
    return 0.0;
}

// ============================================================================
// Leaderboards API
// ============================================================================

double Steam_UserStats_CreateLeaderboard(const char* pLeaderboardName, double sortMethod, double displayType)
{
    if (!SteamUser()->BLoggedOn())
    {
        dbg_csol.Output("Create leaderboard failed: must be logged on\n");
        return 0.0;
    }

    SteamLeaderboard_t handle = 0;
    GetLeaderboardHandleCreate(pLeaderboardName, handle, (int)sortMethod, (int)displayType);
    return 1.0;
}

double Steam_UserStats_UploadScore(const char* pszLeaderboardName, double score, int _bufferId, bool _forceupdate)
{
    if (!SteamUser()->BLoggedOn())
    {
        dbg_csol.Output("Upload score failed: must be logged on\n");
        return -1.0;
    }

    int32  extraDataBuf[64];
    int32* pExtraData     = NULL;
    int    extraDataCount = 0;

    if (_bufferId >= 0)
    {
        IBuffer* pBuf = GetIBuffer(_bufferId);
        if (pBuf != NULL)
        {
            int byteSize = pBuf->Tell();
            if (byteSize > 0)
            {
                if (byteSize > 256)
                {
                    dbg_csol.Output(
                        "steam_upload_score_buffer: requested upload of %d bytes was truncated to max of 256 bytes\n",
                        byteSize);
                    byteSize = 256;
                }
                extraDataCount = (byteSize + 3) / 4;
                memset(extraDataBuf, 0, sizeof(extraDataBuf));
                memcpy(extraDataBuf, pBuf->GetBuffer(), (size_t)byteSize);
                pExtraData = extraDataBuf;
            }
        }
        else
        {
            dbg_csol.Output("buffer index %d does not exist - no data will be uploaded\n", _bufferId);
        }
    }

    SteamLeaderboard_t handle = 0;
    if (GetLeaderboardHandle(pszLeaderboardName, handle))
    {
        ELeaderboardUploadScoreMethod method = _forceupdate
            ? k_ELeaderboardUploadScoreMethodForceUpdate
            : k_ELeaderboardUploadScoreMethodKeepBest;

        SteamAPICall_t hCall = SteamUserStats()->UploadLeaderboardScore(
            handle,
            method,
            (int32)score,
            pExtraData,
            extraDataCount);

        CLeaderboardUploadHandler* pHandler = new CLeaderboardUploadHandler();
        pHandler->m_postId = s_postId;
        pHandler->m_SteamCallResultUploadScore.Set(hCall, pHandler, &CLeaderboardUploadHandler::OnUploadResult);
    }
    else
    {
        SLBRequest* pReq = new SLBRequest();
        pReq->m_pContext = NULL;
        pReq->m_pNext    = NULL;
        pReq->m_bPost    = true;
        strncpy(pReq->m_pszName, pszLeaderboardName, 128);
        pReq->m_score  = (int)score;
        pReq->m_postId = s_postId;

        if (pExtraData != NULL && extraDataCount > 0)
        {
            pReq->m_pExtraData = (int32*)MemoryManager::Alloc(
                4u * (size_t)extraDataCount,
                "Files/Steam/steam_userstats.cpp",
                246,
                true);
            memcpy(pReq->m_pExtraData, pExtraData, 4u * (size_t)extraDataCount);
            pReq->m_extraDataCount = extraDataCount;
        }
        else
        {
            pReq->m_pExtraData     = NULL;
            pReq->m_extraDataCount = 0;
        }

        QueueLBRequest(pReq);
    }

    return (double)(s_postId++);
}

double Steam_UserStats_DownloadScoresAroundUser(const char* pszLeaderboardName, double rangeStart, double rangeEnd)
{
    if (!SteamUser()->BLoggedOn())
    {
        dbg_csol.Output("Download scores failed: must be logged on\n");
        return -1.0;
    }

    int asyncId = g_HTTP_ID;
    HTTP_REQ_CONTEXT* pContext = new HTTP_REQ_CONTEXT(
        NULL,
        sizeof(SLeaderboardDownloadData),
        LeaderboardDownloadAsync,
        NULL,
        NULL,
        false);

    SteamLeaderboard_t handle = 0;
    if (GetLeaderboardHandle(pszLeaderboardName, handle))
    {
        CLeaderboardDownloadHandler* pHandler = new CLeaderboardDownloadHandler();
        pHandler->m_callID = asyncId;
        SteamAPICall_t hCall = SteamUserStats()->DownloadLeaderboardEntries(
            handle,
            k_ELeaderboardDataRequestGlobalAroundUser,
            (int)rangeStart,
            (int)rangeEnd);
        pHandler->m_SteamCallResultDownloadScore.Set(hCall, pHandler, &CLeaderboardDownloadHandler::OnDownloadResult);
    }
    else
    {
        SLBRequest* pReq = new SLBRequest();
        pReq->m_pContext       = pContext;
        pReq->m_bPost          = false;
        pReq->m_pNext          = NULL;
        strncpy(pReq->m_pszName, pszLeaderboardName, 128);
        pReq->m_method         = k_ELeaderboardDataRequestGlobalAroundUser;
        pReq->m_rangeStart     = (int)rangeStart;
        pReq->m_rangeEnd       = (int)rangeEnd;
        pReq->m_pExtraData     = NULL;
        pReq->m_extraDataCount = 0;
        QueueLBRequest(pReq);
    }

    return (double)asyncId;
}

double Steam_UserStats_DownloadScores(const char* pszLeaderboardName, double startidx, double endidx)
{
    if (!SteamUser()->BLoggedOn())
    {
        dbg_csol.Output("Download scores failed: must be logged on\n");
        return -1.0;
    }

    int asyncId = g_HTTP_ID;
    HTTP_REQ_CONTEXT* pContext = new HTTP_REQ_CONTEXT(
        NULL,
        sizeof(SLeaderboardDownloadData),
        LeaderboardDownloadAsync,
        NULL,
        NULL,
        false);

    SteamLeaderboard_t handle = 0;
    if (GetLeaderboardHandle(pszLeaderboardName, handle))
    {
        CLeaderboardDownloadHandler* pHandler = new CLeaderboardDownloadHandler();
        pHandler->m_callID = asyncId;
        SteamAPICall_t hCall = SteamUserStats()->DownloadLeaderboardEntries(
            handle,
            k_ELeaderboardDataRequestGlobal,
            (int)startidx,
            (int)endidx);
        pHandler->m_SteamCallResultDownloadScore.Set(hCall, pHandler, &CLeaderboardDownloadHandler::OnDownloadResult);
    }
    else
    {
        SLBRequest* pReq = new SLBRequest();
        pReq->m_pContext       = pContext;
        pReq->m_bPost          = false;
        pReq->m_pNext          = NULL;
        strncpy(pReq->m_pszName, pszLeaderboardName, 128);
        pReq->m_method         = k_ELeaderboardDataRequestGlobal;
        pReq->m_rangeStart     = (int)startidx;
        pReq->m_rangeEnd       = (int)endidx;
        pReq->m_pExtraData     = NULL;
        pReq->m_extraDataCount = 0;
        QueueLBRequest(pReq);
    }

    return (double)asyncId;
}

double Steam_UserStats_DownloadFriendsScores(const char* pszLeaderboardName)
{
    if (!SteamUser()->BLoggedOn())
    {
        dbg_csol.Output("Download scores failed: must be logged on\n");
        return -1.0;
    }

    int asyncId = g_HTTP_ID;
    HTTP_REQ_CONTEXT* pContext = new HTTP_REQ_CONTEXT(
        NULL,
        sizeof(SLeaderboardDownloadData),
        LeaderboardDownloadAsync,
        NULL,
        NULL,
        false);

    SteamLeaderboard_t handle = 0;
    if (GetLeaderboardHandle(pszLeaderboardName, handle))
    {
        CLeaderboardDownloadHandler* pHandler = new CLeaderboardDownloadHandler();
        pHandler->m_callID = asyncId;
        SteamAPICall_t hCall = SteamUserStats()->DownloadLeaderboardEntries(
            handle,
            k_ELeaderboardDataRequestFriends,
            0,
            0);
        pHandler->m_SteamCallResultDownloadScore.Set(hCall, pHandler, &CLeaderboardDownloadHandler::OnDownloadResult);
    }
    else
    {
        SLBRequest* pReq = new SLBRequest();
        pReq->m_pContext       = pContext;
        pReq->m_bPost          = false;
        pReq->m_pNext          = NULL;
        strncpy(pReq->m_pszName, pszLeaderboardName, 128);
        pReq->m_method         = k_ELeaderboardDataRequestFriends;
        pReq->m_rangeStart     = 0;
        pReq->m_rangeEnd       = 0;
        pReq->m_pExtraData     = NULL;
        pReq->m_extraDataCount = 0;
        QueueLBRequest(pReq);
    }

    return (double)asyncId;
}

HTTP_REQ_CONTEXT* findHttpContext(int _asyncId)
{
    HTTP_REQ_CONTEXT* pCurr = g_pHttpHead;
    while (pCurr != NULL)
    {
        if (pCurr->ID == _asyncId)
        {
            pCurr->State      = HTTP_STATE_COMPLETE;
            pCurr->httpStatus = 1;
            return pCurr;
        }
        pCurr = pCurr->pNext;
    }
    return NULL;
}

void OnDownloadScoreResult(LeaderboardScoresDownloaded_t* pCallback, bool bIOFailure, int callId)
{
    HTTP_REQ_CONTEXT* pContext = findHttpContext(callId);
    if (pContext == NULL)
    {
        dbg_csol.Output("ERROR: failed to identify context for leaderboard download result\n");
        return;
    }

    if (bIOFailure)
    {
        pContext->httpStatus = -1;
        dbg_csol.Output("Download leaderboard scores: IO Failure\n");
    }
    else
    {
        SLeaderboardDownloadData* pData = (SLeaderboardDownloadData*)pContext->pDownloadBuffer;
        pContext->httpStatus = 1;

        int numEntries = pCallback->m_cEntryCount;
        if (numEntries > 100)
        {
            numEntries = 100;
        }

        pData->numEntries   = numEntries;
        pData->hLeaderboard = pCallback->m_hSteamLeaderboard;

        const char* pszName = SteamUserStats()->GetLeaderboardName(pCallback->m_hSteamLeaderboard);
        strncpy(pData->szName, pszName, 128);
        dbg_csol.Output("got scores for lb:%s %d entries\n", pData->szName, pData->numEntries);

        for (int i = 0; i < numEntries; ++i)
        {
            SteamUserStats()->GetDownloadedLeaderboardEntry(
                pCallback->m_hSteamLeaderboardEntries,
                i,
                &pData->entries[i],
                pData->details[i].data,
                64);
            int cDetails = pData->entries[i].m_cDetails;
            if (cDetails > 64)
            {
                cDetails = 64;
            }
            pData->details[i].count = cDetails;
        }
    }

    pContext->State = HTTP_STATE_COMPLETE;
}

bool OnUploadScoreResult(LeaderboardScoreUploaded_t* pCallback, bool bIOFailure, CLeaderboardUploadHandler* pHandler)
{
    const char* pszLBName = SteamUserStats()->GetLeaderboardName(pCallback->m_hSteamLeaderboard);
    bool bSuccess = false;
    bool bUpdated = false;

    if (bIOFailure)
    {
        dbg_csol.Output("IO Error uploading score %d to \"%s\"\n", pCallback->m_nScore, pszLBName);
    }
    else if (pCallback->m_bSuccess != 0)
    {
        bSuccess = true;
        if (pCallback->m_bScoreChanged != 0)
        {
            bUpdated = true;
            dbg_csol.Output("uploaded score %d to lb %s - score was updated\n", pCallback->m_nScore, pszLBName);
        }
        else
        {
            dbg_csol.Output("uploaded score %d to lb %s - score was not updated\n", pCallback->m_nScore, pszLBName);
        }
    }
    else
    {
        dbg_csol.Output("Failed to upload score %d to \"%s\"\n", pCallback->m_nScore, pszLBName);
    }

    int dsMap = CreateDsMap(
        6,
        "event_type", 0.0, "leaderboard_upload",
        "lb_name", 0.0, pszLBName,
        "success", bSuccess ? 1.0 : 0.0, (const char*)NULL,
        "updated", bUpdated ? 1.0 : 0.0, (const char*)NULL,
        "post_id", (double)pHandler->m_postId, (const char*)NULL,
        "score", (double)pCallback->m_nScore, (const char*)NULL);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
    return true;
}

void expand_escapes(char* dest, const char* src)
{
    while (*src != '\0')
    {
        char ch = *src++;
        if (ch == '"')
        {
            *dest++ = '\\';
            *dest++ = '"';
        }
        else if (ch == '\\')
        {
            *dest++ = '\\';
            *dest++ = '\\';
        }
        else
        {
            *dest++ = ch;
        }
    }
    *dest = '\0';
}

int LeaderboardDownloadAsync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;
    static char nameBuff[256];
    static char buff[1024];

    char*       pJson      = NULL;
    const char* pszLBName  = NULL;
    int         numEntries = 0;
    double      status     = -1.0;

    if (_pContext->httpStatus >= 0)
    {
        SLeaderboardDownloadData* pData = (SLeaderboardDownloadData*)_pContext->pDownloadBuffer;
        numEntries = pData->numEntries;
        pszLBName  = pData->szName;
        status     = 0.0;

        pJson = (char*)MemoryManager::Alloc(
            (size_t)(384 * numEntries + 256),
            "Files/Steam/steam_userstats.cpp",
            1142,
            true);
        strcpy(pJson, "{\n\"entries\": [\n");

        for (int i = 0; i < numEntries; ++i)
        {
            const char* pszPersona = SteamFriends()->GetFriendPersonaName(pData->entries[i].m_steamIDUser);
            expand_escapes(nameBuff, pszPersona);

            int rank  = pData->entries[i].m_nGlobalRank;
            int score = pData->entries[i].m_nScore;
            int detailCount = pData->details[i].count;

            if (detailCount <= 0)
            {
                sprintf(buff, "{ \"name\":\"%s\" , \"score\":%d , \"rank\":%d }", nameBuff, score, rank);
            }
            else
            {
                int numBytes = 4 * detailCount;
                size_t b64Size = (size_t)((16 * detailCount) / 3 + 4);
                char* pB64 = (char*)alloca(b64Size);
                memset(pB64, 0, b64Size);
                base64_encode((const char*)pData->details[i].data, (unsigned int)numBytes, pB64);
                sprintf(
                    buff,
                    "{ \"name\":\"%s\" , \"score\":%d , \"rank\":%d, \"data\":\"%s\" }",
                    nameBuff,
                    score,
                    rank,
                    pB64);
            }

            if (i < numEntries - 1)
            {
                strcat(buff, ",\n");
            }
            else
            {
                strcat(buff, "\n");
            }
            strcat(pJson, buff);
        }

        strcat(pJson, "]}");
    }

    *_pMap = CreateDsMap(
        6,
        "event_type", 0.0, "leaderboard_download",
        "id", (double)_pContext->ID, (const char*)NULL,
        "status", status, (const char*)NULL,
        "lb_name", 0.0, pszLBName,
        "num_entries", (double)numEntries, (const char*)NULL,
        "entries", 0.0, pJson);

    MemoryManager::Free(pJson);
    return EVENT_OTHER_WEB_STEAM;
}

// ============================================================================
// Lifecycle & standalone callback helpers
// ============================================================================

void Steam_UserStats_Init()
{
    m_pUserStatCallback = new UserStatCallbacks();
    m_aLeaderboardInfo  = (SLeaderboardInfo*)MemoryManager::Alloc(
        sizeof(SLeaderboardInfo) * (size_t)m_MaxLeaderboards,
        "Files/Steam/steam_userstats.cpp",
        1199,
        true);
    m_bStatsReady = false;
    m_bStoreStats = false;
    SteamUserStats()->RequestCurrentStats();
}

double Steam_UserStats_StatsReady()
{
    return m_bStatsReady ? 1.0 : 0.0;
}

void OnUserStatsReceivedCallback(UserStatsReceived_t* pCallback)
{
    if (pCallback->m_eResult == k_EResultOK)
    {
        dbg_csol.Output("Received stats and achievements from Steam\n");
        m_bStatsReady = true;
    }
    else
    {
        dbg_csol.Output("RequestStats - failed: %d\n", pCallback->m_eResult);
    }
}

void Steam_UserStats_Process()
{
    if (m_bStoreStats && m_bStatsReady)
    {
        dbg_csol.Output("StoreStats called\n");
        m_bStoreStats = !SteamUserStats()->StoreStats();
    }
}

void OnUserStatsStoredCallback(UserStatsStored_t* pCallback)
{
    if (pCallback->m_eResult == k_EResultOK)
    {
        dbg_csol.Output("StoreStats - success\n");
    }
    else if (pCallback->m_eResult == k_EResultInvalidParam)
    {
        dbg_csol.Output("StoreStats - some failed to validate\n");
    }
    else
    {
        dbg_csol.Output("Error storing stats\n");
    }
}

void Steam_UserStats_Shutdown()
{
    if (m_pUserStatCallback != NULL)
    {
        delete m_pUserStatCallback;
    }
    MemoryManager::Free(m_aLeaderboardInfo);
    m_aLeaderboardInfo = NULL;

    SLBRequest* pCurr = g_pLBQueue;
    while (pCurr != NULL)
    {
        SLBRequest* pNext = pCurr->m_pNext;
        if (pCurr->m_pExtraData != NULL)
        {
            MemoryManager::Free(pCurr->m_pExtraData);
        }
        delete pCurr;
        pCurr = pNext;
    }
}
