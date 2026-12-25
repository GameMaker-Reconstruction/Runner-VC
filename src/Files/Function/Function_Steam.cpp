// ============================================================================
// Files/Function/Function_Steam.cpp
// GML runtime wrapper functions for Steamworks overlay, cloud storage,
// screenshots, user/DLC info, achievements/stats, leaderboards, and UGC.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <stdarg.h>

#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Steam/Steam_Internal.h"

// ============================================================================
// Steam subsystem implementation functions (Files/Steam/*.cpp)
// ============================================================================

extern double      Steam_Friends_ActivateGameOverlay(int iOverlay);
extern double      Steam_Utils_IsOverlayEnabled();
extern double      Steam_Friends_IsOverlayActive();
extern const char* Steam_Friends_GetPersonaName();
extern double      Steam_Friends_ActivateOverlayBrowser(const char* pszUrl);
extern double      Steam_Friends_ActivateOverlayUser(const char* pszDialog, int64 _steamId);
extern double      Steam_Friends_ActivateOverlayStore(double _appId);
extern double      Steam_Friends_GetUserPersonaName(int64 _steamId);

extern double      Steam_RemoteStorage_IsCloudEnabledForApp();
extern double      Steam_RemoteStorage_IsCloudEnabledForAccount();
extern double      Steam_RemoteStorage_FilePersisted(const char* pFilename);
extern double      Steam_RemoteStorage_GetQuotaTotal();
extern double      Steam_RemoteStorage_GetQuotaFree();
extern double      Steam_RemoteStorage_FileWrite(const char* filename, const char* pData, double size);
extern double      Steam_RemoteStorage_FileWriteFile(const char* pszSteamFilename, const char* pszLocalFilename);
extern const char* Steam_RemoteStorage_FileRead(const char* filename);
extern double      Steam_RemoteStorage_FileDelete(const char* pFilename);
extern double      Steam_RemoteStorage_FileExists(const char* pFilename);
extern double      Steam_RemoteStorage_FileSize(const char* pFilename);
extern double      Steam_RemoteStorage_FileShare(const char* pFilename);
extern double      Steam_RemoteStorage_PublishWorkshopFile(const char* pFilename, const char* pPreviewImg, const char* pTitle, const char* pDesc);

extern double      Steam_Screenshots_IsScreenshotRequested();
extern double      Steam_Screenshots_SendScreenshotToSteam(const char* pFilePathName, double width, double height);

extern double      Steam_User_IsLoggedOn();
extern double      Steam_User_GetAccountID();
extern double      Steam_Utils_GetAppId();

extern double      Steam_Apps_DoesUserOwnDLC(double dlcAppId);
extern double      Steam_Apps_HasUserInstalledDLC(double dlcAppId);
extern const char* Steam_Apps_CurrentGameLanguage();
extern const char* Steam_Apps_AvailableGameLanguages();

extern double      Steam_UserStats_SetAchievement(const char* pAchievementID);
extern double      Steam_UserStats_GetAchievement(const char* pAchievementID);
extern double      Steam_UserStats_ClearAchievement(const char* pAchievementID);
extern double      Steam_UserStats_SetStatInt(const char* pStatName, double val);
extern double      Steam_UserStats_SetStatFloat(const char* pStatName, double val);
extern double      Steam_UserStats_SetStatAvgRate(const char* pStatName, double dCountThisSession, double dSessionLength);
extern double      Steam_UserStats_GetStatInt(const char* pStatName);
extern double      Steam_UserStats_GetStatFloat(const char* pStatName);
extern double      Steam_UserStats_GetStatAvgRate(const char* pStatName);
extern double      Steam_UserStats_ResetAllStats();
extern double      Steam_UserStats_ResetAllStatsAndAchievements();
extern double      Steam_UserStats_CreateLeaderboard(const char* pLeaderboardName, double sortMethod, double displayType);
extern double      Steam_UserStats_UploadScore(const char* pszLeaderboardName, double score, int _bufferId, bool _forceupdate);
extern double      Steam_UserStats_DownloadScoresAroundUser(const char* pszLeaderboardName, double rangeStart, double rangeEnd);
extern double      Steam_UserStats_DownloadScores(const char* pszLeaderboardName, double startidx, double endidx);
extern double      Steam_UserStats_DownloadFriendsScores(const char* pszLeaderboardName);
extern double      Steam_UserStats_StatsReady();

extern double      Steam_Ugc_Download(uint64 _ugcHandle, const char* pszDestFilename);
extern int         Steam_Ugc_CreateItem(uint32 _consumerAppId, uint32 _fileType);
extern uint64      Steam_Ugc_StartItemUpdate(uint32 _consumerAppId, uint64 _publishedFileId);
extern double      Steam_Ugc_SetItemTitle(uint64 _ugcUpdateHandle, const char* pszTitle);
extern double      Steam_Ugc_SetItemDesc(uint64 _ugcUpdateHandle, const char* pszDesc);
extern double      Steam_Ugc_SetItemVis(uint64 _ugcUpdateHandle, uint32 _visibility);
extern double      Steam_Ugc_SetItemTags(uint64 _ugcUpdateHandle, const char** _ppTags, int _tagCount);
extern double      Steam_Ugc_SetItemContent(uint64 _ugcUpdateHandle, const char* _pszContentFolder);
extern double      Steam_Ugc_SetItemPreview(uint64 _ugcUpdateHandle, const char* _pszPreviewFile);
extern double      Steam_Ugc_SubmitItemUpdate(uint64 _ugcUpdateHandle, const char* _pszChangeNote);
extern double      Steam_Ugc_GetItemUpdateProgress(uint64 _ugcUpdateHandle, int _resultMap);
extern double      Steam_Ugc_SubscribeItem(uint64 _pubFileId);
extern double      Steam_Ugc_UnsubscribeItem(uint64 _pubFileId);
extern double      Steam_Ugc_NumSubscribedItems();
extern double      Steam_Ugc_GetSubscribedItems(int _resultList);
extern double      Steam_Ugc_GetItemInstallInfo(uint64 _pubFileId, int _resultMap);
extern double      Steam_Ugc_GetItemUpdateInfo(uint64 _pubFileId, int _resultMap);
extern double      Steam_Ugc_RequestItemDetails(uint64 _pubFileId, int _maxAgeSeconds);
extern uint64      Steam_Ugc_CreateQueryUser(int _listType, int _matchType, int _sortOrder, int _page);
extern uint64      Steam_Ugc_CreateQueryUserEx(int _listType, int _matchType, int _sortOrder, int _page, uint32 _accountId, uint32 _creatorAppId, uint32 _consumerAppId);
extern uint64      Steam_Ugc_CreateQueryAll(int _queryType, int _matchType, int _page);
extern uint64      Steam_Ugc_CreateQueryAllEx(int _queryType, int _matchType, int _page, uint32 _creatorAppId, uint32 _consumerAppId);
extern double      Steam_Ugc_QuerySetCloudFileFilter(uint64 _ugcQueryHandle, const char* _pszFilename);
extern double      Steam_Ugc_QuerySetMatchAnyTag(uint64 _ugcQueryHandle, int _matchAnyTag);
extern double      Steam_Ugc_QuerySetSearchText(uint64 _ugcQueryHandle, const char* _pszSearchText);
extern double      Steam_Ugc_QuerySetRankedByTrendDays(uint64 _ugcQueryHandle, int _days);
extern double      Steam_Ugc_QueryAddRequiredTag(uint64 _ugcQueryHandle, const char* _pszTag);
extern double      Steam_Ugc_QueryAddExcludedTag(uint64 _ugcQueryHandle, const char* _pszTag);
extern double      Steam_Ugc_QuerySetReturnLongDesc(uint64 _ugcQueryHandle, int _returnLongDesc);
extern double      Steam_Ugc_QuerySetReturnTotalOnly(uint64 _ugcQueryHandle, int _returnTotalOnly);
extern double      Steam_Ugc_QuerySetAllowCachedResponse(uint64 _ugcQueryHandle, int _maxAgeSeconds);
extern double      Steam_Ugc_SendQuery(uint64 _ugcQueryHandle);

// ============================================================================
// Helpers
// ============================================================================

uint64 GetSteamHandle(RValue* _args, int _argNum)
{
    return (uint64)YYGetInt64(_args, _argNum);
}

void SetSteamHandle(RValue& _rval, uint64 _handle)
{
    _rval.kind = VALUE_INT64;
    _rval.v64  = (int64)_handle;
}

bool ValidateArgs(int argc, RValue* arg, int numArgs, ...)
{
    if (argc != numArgs)
    {
        Error_Show_Action("Illegal argument count", false);
        return false;
    }

    va_list ap;
    va_start(ap, numArgs);
    for (int i = 0; i < argc; ++i)
    {
        int expectedKind = va_arg(ap, int);
        if ((int)arg[i].kind != expectedKind)
        {
            va_end(ap);
            Error_Show_Action("Illegal argument type", false);
            return false;
        }
    }
    va_end(ap);
    return true;
}

// ============================================================================
// Friends / Overlay
// ============================================================================

void F_Steam_ActivateOverlay(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int iOverlay = YYGetInt32(arg, 0);
    Result.kind  = VALUE_REAL;
    Result.val   = Steam_IsInitialised() ? Steam_Friends_ActivateGameOverlay(iOverlay) : -1.0;
}

void F_Steam_OverlayEnabled(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Utils_IsOverlayEnabled() : -1.0;
}

void F_Steam_OverlayActive(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Friends_IsOverlayActive() : -1.0;
}

void F_Steam_GetPersonalName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    const char* pName = Steam_IsInitialised() ? Steam_Friends_GetPersonaName() : NULL;
    YYCreateString(&Result, pName);
}

void F_Steam_ActivateOverlayBrowser(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (Steam_IsInitialised())
    {
        Result.val = Steam_Friends_ActivateOverlayBrowser(YYGetString(arg, 0));
    }
}

void F_Steam_ActivateOverlayUser(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (Steam_IsInitialised())
    {
        const char* pDialog = YYGetString(arg, 0);
        int64       steamId = YYGetInt64(arg, 1);
        Result.val          = Steam_Friends_ActivateOverlayUser(pDialog, steamId);
    }
}

void F_Steam_ActivateOverlayStore(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (Steam_IsInitialised())
    {
        Result.val = Steam_Friends_ActivateOverlayStore((double)YYGetInt32(arg, 0));
    }
}

void F_Steam_GetUserPersonaName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (Steam_IsInitialised())
    {
        Result.val = Steam_Friends_GetUserPersonaName(YYGetInt64(arg, 0));
    }
}

void F_Steam_Initialised(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? 1.0 : 0.0;
}

// ============================================================================
// Remote Storage / Cloud
// ============================================================================

void F_Steam_IsCloudEnabledForApp(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_RemoteStorage_IsCloudEnabledForApp() : -1.0;
}

void F_Steam_IsCloudEnabledForAccount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_RemoteStorage_IsCloudEnabledForAccount() : -1.0;
}

void F_Steam_FilePersisted(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_RemoteStorage_FilePersisted(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_GetQuotaTotal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_RemoteStorage_GetQuotaTotal() : -1.0;
}

void F_Steam_GetQuotaFree(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_RemoteStorage_GetQuotaFree() : -1.0;
}

void F_Steam_FileWrite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pFile = YYGetString(arg, 0);
        const char* pData = YYGetString(arg, 1);
        int         size  = YYGetInt32(arg, 2);
        ret               = Steam_RemoteStorage_FileWrite(pFile, pData, (double)size);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_FileWriteFile(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pSteamFile = YYGetString(arg, 0);
        const char* pLocalFile = YYGetString(arg, 1);
        ret                    = Steam_RemoteStorage_FileWriteFile(pSteamFile, pLocalFile);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_FileRead(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    const char* pRes = Steam_IsInitialised() ? Steam_RemoteStorage_FileRead(YYGetString(arg, 0)) : NULL;
    YYCreateString(&Result, pRes);
}

void F_Steam_FileDelete(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_RemoteStorage_FileDelete(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_FileExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_RemoteStorage_FileExists(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_FileSize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_RemoteStorage_FileSize(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_FileShare(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_RemoteStorage_FileShare(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_PublishWorkshopFile(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pFile    = YYGetString(arg, 0);
        const char* pPreview = YYGetString(arg, 1);
        const char* pTitle   = YYGetString(arg, 2);
        const char* pDesc    = YYGetString(arg, 3);
        ret                  = Steam_RemoteStorage_PublishWorkshopFile(pFile, pPreview, pTitle, pDesc);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

// ============================================================================
// Screenshots
// ============================================================================

void F_Steam_IsScreenshotRequested(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Screenshots_IsScreenshotRequested() : -1.0;
}

void F_Steam_SendScreenshotToSteam(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pPath  = YYGetString(arg, 0);
        int         width  = YYGetInt32(arg, 1);
        int         height = YYGetInt32(arg, 2);
        ret                = Steam_Screenshots_SendScreenshotToSteam(pPath, (double)width, (double)height);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

// ============================================================================
// User / Apps / DLC
// ============================================================================

void F_Steam_IsLoggedOn(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_User_IsLoggedOn() : -1.0;
}

void F_Steam_GetSteamID(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    uint64 id = (uint64)-1;
    if (Steam_IsInitialised())
    {
        id = Steam_User_GetSteamID();
    }
    SetSteamHandle(Result, id);
}

void F_Steam_DoesUserOwnDLC(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Apps_DoesUserOwnDLC((double)YYGetInt32(arg, 0)) : -1.0;
}

void F_Steam_HasUserInstalledDLC(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Apps_HasUserInstalledDLC((double)YYGetInt32(arg, 0)) : -1.0;
}

void F_SteamCurrentGameLanguage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    const char* pLang = Steam_IsInitialised() ? Steam_Apps_CurrentGameLanguage() : NULL;
    YYCreateString(&Result, pLang);
}

void F_SteamAvailableGameLanguages(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    const char* pLangs = Steam_IsInitialised() ? Steam_Apps_AvailableGameLanguages() : NULL;
    YYCreateString(&Result, pLangs);
}

// ============================================================================
// Achievements / Stats / Leaderboards
// ============================================================================

void F_Steam_SetAchievement(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_UserStats_SetAchievement(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_GetAchievement(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_UserStats_GetAchievement(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_ClearAchievement(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_UserStats_ClearAchievement(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_SetStatInt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pStat = YYGetString(arg, 0);
        int         val   = YYGetInt32(arg, 1);
        ret               = Steam_UserStats_SetStatInt(pStat, (double)val);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_SetStatFloat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pStat = YYGetString(arg, 0);
        double      val   = YYGetReal(arg, 1);
        ret               = Steam_UserStats_SetStatFloat(pStat, val);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_SetStatAvgRate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pStat = YYGetString(arg, 0);
        double      count = YYGetReal(arg, 1);
        double      len   = YYGetReal(arg, 2);
        ret               = Steam_UserStats_SetStatAvgRate(pStat, count, len);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_GetStatInt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_UserStats_GetStatInt(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_GetStatFloat(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_UserStats_GetStatFloat(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_GetStatAvgRate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_UserStats_GetStatAvgRate(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_ResetAllStats(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (Steam_IsInitialised())
    {
        Steam_UserStats_ResetAllStats();
    }
}

void F_Steam_ResetAllStatsAchievements(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (Steam_IsInitialised())
    {
        Steam_UserStats_ResetAllStatsAndAchievements();
    }
}

void F_Steam_CreateLeaderboard(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pName = YYGetString(arg, 0);
        int         sort  = YYGetInt32(arg, 1);
        int         disp  = YYGetInt32(arg, 2);
        ret               = Steam_UserStats_CreateLeaderboard(pName, (double)sort, (double)disp);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_UploadScore(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pName = YYGetString(arg, 0);
        int         score = YYGetInt32(arg, 1);
        ret               = Steam_UserStats_UploadScore(pName, (double)score, -1, false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_UploadScoreExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pName = YYGetString(arg, 0);
        int         score = YYGetInt32(arg, 1);
        bool        force = YYGetBool(arg, 2);
        ret               = Steam_UserStats_UploadScore(pName, (double)score, -1, force);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_UploadScoreBuffer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pName = YYGetString(arg, 0);
        int         score = YYGetInt32(arg, 1);
        int         bufId = YYGetInt32(arg, 2);
        ret               = Steam_UserStats_UploadScore(pName, (double)score, bufId, false);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_UploadScoreBufferExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pName = YYGetString(arg, 0);
        int         score = YYGetInt32(arg, 1);
        int         bufId = YYGetInt32(arg, 2);
        bool        force = YYGetBool(arg, 3);
        ret               = Steam_UserStats_UploadScore(pName, (double)score, bufId, force);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_DownloadScoresUserRange(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pName = YYGetString(arg, 0);
        int         start = YYGetInt32(arg, 1);
        int         end   = YYGetInt32(arg, 2);
        ret               = Steam_UserStats_DownloadScoresAroundUser(pName, (double)start, (double)end);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_DownloadScores(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        const char* pName = YYGetString(arg, 0);
        int         start = YYGetInt32(arg, 1);
        int         end   = YYGetInt32(arg, 2);
        ret               = Steam_UserStats_DownloadScores(pName, (double)start, (double)end);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_Steam_DownloadFriendsScores(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_UserStats_DownloadFriendsScores(YYGetString(arg, 0)) : -1.0;
}

void F_Steam_StatsReady(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_UserStats_StatsReady() : -1.0;
}

void F_Steam_GetAppId(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Utils_GetAppId() : -1.0;
}

void F_Steam_GetUserAccountId(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_User_GetAccountID() : -1.0;
}

// ============================================================================
// Steam Workshop / UGC
// ============================================================================

void F_Steam_UGCDownload(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle = GetSteamHandle(arg, 0);
        const char* pDest  = YYGetString(arg, 1);
        ret                = Steam_Ugc_Download(handle, pDest);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_CreateItem(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint32 appId    = (uint32)YYGetInt32(arg, 0);
        uint32 fileType = (uint32)YYGetInt32(arg, 1);
        ret             = (double)Steam_Ugc_CreateItem(appId, fileType);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_StartItemUpdate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (Steam_IsInitialised())
    {
        uint64 pubId  = GetSteamHandle(arg, 1);
        uint32 appId  = (uint32)YYGetInt32(arg, 0);
        uint64 handle = Steam_Ugc_StartItemUpdate(appId, pubId);
        SetSteamHandle(Result, handle);
    }
}

void F_SteamUGC_SetItemTitle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle = GetSteamHandle(arg, 0);
        const char* pTitle = YYGetString(arg, 1);
        ret                = Steam_Ugc_SetItemTitle(handle, pTitle);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_SetItemDesc(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle = GetSteamHandle(arg, 0);
        const char* pDesc  = YYGetString(arg, 1);
        ret                = Steam_Ugc_SetItemDesc(handle, pDesc);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_SetItemVis(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 handle = GetSteamHandle(arg, 0);
        uint32 vis    = (uint32)YYGetInt32(arg, 1);
        ret           = Steam_Ugc_SetItemVis(handle, vis);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_SetItemTags(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        DynamicArrayOfRValue* pRow = &arg[1].pRefArray->pArray[0];
        int len = pRow->length;
        ret     = 0.0;
        if (len > 0)
        {
            const char** ppTags   = (const char**)alloca((size_t)len * sizeof(const char*));
            int          tagCount = 0;
            for (int i = 0; i < len; ++i)
            {
                if (pRow->arr[i].kind == VALUE_STRING)
                {
                    const char* pStr = (pRow->arr[i].pRefString != NULL) ? pRow->arr[i].pRefString->m_thing : NULL;
                    ppTags[tagCount++] = pStr;
                }
            }
            if (tagCount > 0)
            {
                uint64 handle = GetSteamHandle(arg, 0);
                ret           = Steam_Ugc_SetItemTags(handle, ppTags, tagCount);
            }
        }
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_SetItemContent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle  = GetSteamHandle(arg, 0);
        const char* pFolder = YYGetString(arg, 1);
        ret                 = Steam_Ugc_SetItemContent(handle, pFolder);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_SetItemPreview(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle   = GetSteamHandle(arg, 0);
        const char* pPreview = YYGetString(arg, 1);
        ret                  = Steam_Ugc_SetItemPreview(handle, pPreview);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_SubmitItemUpdate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle = GetSteamHandle(arg, 0);
        const char* pNote  = YYGetString(arg, 1);
        ret                = Steam_Ugc_SubmitItemUpdate(handle, pNote);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_GetItemUpdateProgress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 handle = GetSteamHandle(arg, 0);
        int    resMap = YYGetInt32(arg, 1);
        ret           = Steam_Ugc_GetItemUpdateProgress(handle, resMap);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_SubscribeItem(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Ugc_SubscribeItem(GetSteamHandle(arg, 0)) : -1.0;
}

void F_SteamUGC_UnsubscribeItem(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Ugc_UnsubscribeItem(GetSteamHandle(arg, 0)) : -1.0;
}

void F_SteamUGC_GetNumSubscribedItems(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Ugc_NumSubscribedItems() : -1.0;
}

void F_SteamUGC_GetSubscribedItems(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Ugc_GetSubscribedItems(YYGetInt32(arg, 0)) : -1.0;
}

void F_SteamUGC_GetItemInstallInfo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 pubId  = GetSteamHandle(arg, 0);
        int    resMap = YYGetInt32(arg, 1);
        ret           = Steam_Ugc_GetItemInstallInfo(pubId, resMap);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_GetItemUpdateInfo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 pubId  = GetSteamHandle(arg, 0);
        int    resMap = YYGetInt32(arg, 1);
        ret           = Steam_Ugc_GetItemUpdateInfo(pubId, resMap);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_RequestItemDetails(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 pubId  = GetSteamHandle(arg, 0);
        int    maxAge = YYGetInt32(arg, 1);
        ret           = Steam_Ugc_RequestItemDetails(pubId, maxAge);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_CreateQueryUser(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    uint64 handle = (uint64)-1;
    if (Steam_IsInitialised())
    {
        int listType  = YYGetInt32(arg, 0);
        int matchType = YYGetInt32(arg, 1);
        int sortOrder = YYGetInt32(arg, 2);
        int page      = YYGetInt32(arg, 3);
        handle        = Steam_Ugc_CreateQueryUser(listType, matchType, sortOrder, page);
    }
    SetSteamHandle(Result, handle);
}

void F_SteamUGC_CreateQueryUserEx(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    uint64 handle = (uint64)-1;
    // Preserves the inverted Steam_IsInitialised() check present in the 1.4.9999 binary (0x0070b35c).
    if (!Steam_IsInitialised())
    {
        int    listType      = YYGetInt32(arg, 0);
        int    matchType     = YYGetInt32(arg, 1);
        int    sortOrder     = YYGetInt32(arg, 2);
        int    page          = YYGetInt32(arg, 3);
        uint32 accountId     = (uint32)YYGetInt32(arg, 4);
        uint32 creatorAppId  = (uint32)YYGetInt32(arg, 5);
        uint32 consumerAppId = (uint32)YYGetInt32(arg, 6);
        handle               = Steam_Ugc_CreateQueryUserEx(listType, matchType, sortOrder, page, accountId, creatorAppId, consumerAppId);
    }
    SetSteamHandle(Result, handle);
}

void F_SteamUGC_CreateQueryAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    uint64 handle = (uint64)-1;
    if (Steam_IsInitialised())
    {
        int queryType = YYGetInt32(arg, 0);
        int matchType = YYGetInt32(arg, 1);
        int page      = YYGetInt32(arg, 2);
        handle        = Steam_Ugc_CreateQueryAll(queryType, matchType, page);
    }
    SetSteamHandle(Result, handle);
}

void F_SteamUGC_CreateQueryAllEx(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    uint64 handle = (uint64)-1;
    if (Steam_IsInitialised())
    {
        int    queryType     = YYGetInt32(arg, 0);
        int    matchType     = YYGetInt32(arg, 1);
        int    page          = YYGetInt32(arg, 2);
        uint32 creatorAppId  = (uint32)YYGetInt32(arg, 3);
        uint32 consumerAppId = (uint32)YYGetInt32(arg, 4);
        handle               = Steam_Ugc_CreateQueryAllEx(queryType, matchType, page, creatorAppId, consumerAppId);
    }
    SetSteamHandle(Result, handle);
}

void F_SteamUGC_QuerySetCloudFilenameFilter(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle = GetSteamHandle(arg, 0);
        const char* pFile  = YYGetString(arg, 1);
        ret                = Steam_Ugc_QuerySetCloudFileFilter(handle, pFile);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_QuerySetMatchAnyTag(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 handle = GetSteamHandle(arg, 0);
        int    match  = YYGetInt32(arg, 1);
        ret           = Steam_Ugc_QuerySetMatchAnyTag(handle, match);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_QuerySetSearchText(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle = GetSteamHandle(arg, 0);
        const char* pText  = YYGetString(arg, 1);
        ret                = Steam_Ugc_QuerySetSearchText(handle, pText);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_QuerySetRankedByTrendDays(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 handle = GetSteamHandle(arg, 0);
        int    days   = YYGetInt32(arg, 1);
        ret           = Steam_Ugc_QuerySetRankedByTrendDays(handle, days);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_QueryAddRequiredTag(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle = GetSteamHandle(arg, 0);
        const char* pTag   = YYGetString(arg, 1);
        ret                = Steam_Ugc_QueryAddRequiredTag(handle, pTag);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_QueryAddExcludedTag(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64      handle = GetSteamHandle(arg, 0);
        const char* pTag   = YYGetString(arg, 1);
        ret                = Steam_Ugc_QueryAddExcludedTag(handle, pTag);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_SetReturnLongDesc(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 handle   = GetSteamHandle(arg, 0);
        int    longDesc = YYGetInt32(arg, 1);
        ret             = Steam_Ugc_QuerySetReturnLongDesc(handle, longDesc);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_QuerySetReturnTotalOnly(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 handle    = GetSteamHandle(arg, 0);
        int    totalOnly = YYGetInt32(arg, 1);
        ret              = Steam_Ugc_QuerySetReturnTotalOnly(handle, totalOnly);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_QuerySetAllowCachedResponse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    double ret = -1.0;
    if (Steam_IsInitialised())
    {
        uint64 handle = GetSteamHandle(arg, 0);
        int    maxAge = YYGetInt32(arg, 1);
        ret           = Steam_Ugc_QuerySetAllowCachedResponse(handle, maxAge);
    }
    Result.kind = VALUE_REAL;
    Result.val  = ret;
}

void F_SteamUGC_SendQuery(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = Steam_IsInitialised() ? Steam_Ugc_SendQuery(GetSteamHandle(arg, 0)) : -1.0;
}

// ----------------------------------------------------------------------------
// InitSteamFunctions (0x0070ba60)
// ----------------------------------------------------------------------------
void InitSteamFunctions()
{
    Steam_Init();

    Function_Add("steam_activate_overlay",                   F_Steam_ActivateOverlay,                  1, false);
    Function_Add("steam_is_overlay_enabled",                 F_Steam_OverlayEnabled,                   0, false);
    Function_Add("steam_is_overlay_activated",               F_Steam_OverlayActive,                    0, false);
    Function_Add("steam_get_persona_name",                   F_Steam_GetPersonalName,                  0, false);
    Function_Add("steam_initialised",                        F_Steam_Initialised,                      0, false);

    Function_Add("steam_is_cloud_enabled_for_app",           F_Steam_IsCloudEnabledForApp,             0, false);
    Function_Add("steam_is_cloud_enabled_for_account",       F_Steam_IsCloudEnabledForAccount,         0, false);
    Function_Add("steam_file_persisted",                     F_Steam_FilePersisted,                    1, false);
    Function_Add("steam_get_quota_total",                    F_Steam_GetQuotaTotal,                    0, false);
    Function_Add("steam_get_quota_free",                     F_Steam_GetQuotaFree,                     0, false);
    Function_Add("steam_file_write",                         F_Steam_FileWrite,                        3, false);
    Function_Add("steam_file_write_file",                    F_Steam_FileWriteFile,                    2, false);
    Function_Add("steam_file_read",                          F_Steam_FileRead,                         1, false);
    Function_Add("steam_file_delete",                        F_Steam_FileDelete,                       1, false);
    Function_Add("steam_file_exists",                        F_Steam_FileExists,                       1, false);
    Function_Add("steam_file_size",                          F_Steam_FileSize,                         1, false);
    Function_Add("steam_file_share",                         F_Steam_FileShare,                        1, false);
    Function_Add("steam_publish_workshop_file",              F_Steam_PublishWorkshopFile,              4, false);

    Function_Add("steam_is_screenshot_requested",            F_Steam_IsScreenshotRequested,            0, false);
    Function_Add("steam_send_screenshot",                    F_Steam_SendScreenshotToSteam,            3, false);

    Function_Add("steam_is_user_logged_on",                  F_Steam_IsLoggedOn,                       0, false);
    Function_Add("steam_get_user_steam_id",                  F_Steam_GetSteamID,                       0, false);
    Function_Add("steam_user_owns_dlc",                      F_Steam_DoesUserOwnDLC,                   1, false);
    Function_Add("steam_user_installed_dlc",                 F_Steam_HasUserInstalledDLC,              1, false);
    Function_Add("steam_current_game_language",              F_SteamCurrentGameLanguage,               1, false);
    Function_Add("steam_available_languages",                F_SteamAvailableGameLanguages,            1, false);

    Function_Add("steam_activate_overlay_browser",           F_Steam_ActivateOverlayBrowser,           1, false);
    Function_Add("steam_activate_overlay_user",              F_Steam_ActivateOverlayUser,              2, false);
    Function_Add("steam_activate_overlay_store",             F_Steam_ActivateOverlayStore,             1, false);
    Function_Add("steam_get_user_persona_name",              F_Steam_GetUserPersonaName,               1, false);

    Function_Add("steam_set_achievement",                    F_Steam_SetAchievement,                   1, false);
    Function_Add("steam_get_achievement",                    F_Steam_GetAchievement,                   1, false);
    Function_Add("steam_clear_achievement",                  F_Steam_ClearAchievement,                 1, false);
    Function_Add("steam_set_stat_int",                       F_Steam_SetStatInt,                       2, false);
    Function_Add("steam_set_stat_float",                     F_Steam_SetStatFloat,                     2, false);
    Function_Add("steam_set_stat_avg_rate",                  F_Steam_SetStatAvgRate,                   3, false);
    Function_Add("steam_get_stat_int",                       F_Steam_GetStatInt,                       1, false);
    Function_Add("steam_get_stat_float",                     F_Steam_GetStatFloat,                     1, false);
    Function_Add("steam_get_stat_avg_rate",                  F_Steam_GetStatAvgRate,                   1, false);
    Function_Add("steam_reset_all_stats",                    F_Steam_ResetAllStats,                    0, false);
    Function_Add("steam_reset_all_stats_achievements",       F_Steam_ResetAllStatsAchievements,        0, false);
    Function_Add("steam_stats_ready",                        F_Steam_StatsReady,                       0, false);

    Function_Add("steam_create_leaderboard",                 F_Steam_CreateLeaderboard,                3, false);
    Function_Add("steam_upload_score",                       F_Steam_UploadScore,                      2, false);
    Function_Add("steam_download_scores_around_user",        F_Steam_DownloadScoresUserRange,          3, false);
    Function_Add("steam_download_scores",                    F_Steam_DownloadScores,                   3, false);
    Function_Add("steam_download_friends_scores",            F_Steam_DownloadFriendsScores,            1, false);
    Function_Add("steam_upload_score_buffer",                F_Steam_UploadScoreBuffer,                3, false);
    Function_Add("steam_upload_score_ext",                   F_Steam_UploadScoreExt,                   3, false);
    Function_Add("steam_upload_score_buffer_ext",            F_Steam_UploadScoreBufferExt,             4, false);

    Function_Add("steam_get_app_id",                         F_Steam_GetAppId,                         0, false);
    Function_Add("steam_get_user_account_id",                F_Steam_GetUserAccountId,                 0, false);

    Function_Add("steam_ugc_download",                       F_Steam_UGCDownload,                      2, false);
    Function_Add("steam_ugc_create_item",                    F_SteamUGC_CreateItem,                    2, false);
    Function_Add("steam_ugc_start_item_update",              F_SteamUGC_StartItemUpdate,               2, false);
    Function_Add("steam_ugc_set_item_title",                 F_SteamUGC_SetItemTitle,                  2, false);
    Function_Add("steam_ugc_set_item_description",           F_SteamUGC_SetItemDesc,                   2, false);
    Function_Add("steam_ugc_set_item_visibility",            F_SteamUGC_SetItemVis,                    2, false);
    Function_Add("steam_ugc_set_item_tags",                  F_SteamUGC_SetItemTags,                   2, false);
    Function_Add("steam_ugc_set_item_content",               F_SteamUGC_SetItemContent,                2, false);
    Function_Add("steam_ugc_set_item_preview",               F_SteamUGC_SetItemPreview,                2, false);
    Function_Add("steam_ugc_submit_item_update",             F_SteamUGC_SubmitItemUpdate,              2, false);
    Function_Add("steam_ugc_get_item_update_progress",       F_SteamUGC_GetItemUpdateProgress,         1, false);
    Function_Add("steam_ugc_subscribe_item",                 F_SteamUGC_SubscribeItem,                 1, false);
    Function_Add("steam_ugc_unsubscribe_item",               F_SteamUGC_UnsubscribeItem,               1, false);
    Function_Add("steam_ugc_num_subscribed_items",           F_SteamUGC_GetNumSubscribedItems,         0, false);
    Function_Add("steam_ugc_get_subscribed_items",           F_SteamUGC_GetSubscribedItems,            1, false);
    Function_Add("steam_ugc_get_item_install_info",          F_SteamUGC_GetItemInstallInfo,            2, false);
    Function_Add("steam_ugc_get_item_update_info",           F_SteamUGC_GetItemUpdateInfo,             2, false);
    Function_Add("steam_ugc_request_item_details",           F_SteamUGC_RequestItemDetails,            2, false);
    Function_Add("steam_ugc_create_query_user",              F_SteamUGC_CreateQueryUser,               4, false);
    Function_Add("steam_ugc_create_query_user_ex",           F_SteamUGC_CreateQueryUserEx,             7, false);
    Function_Add("steam_ugc_create_query_all",               F_SteamUGC_CreateQueryAll,                3, false);
    Function_Add("steam_ugc_create_query_all_ex",            F_SteamUGC_CreateQueryAllEx,              5, false);
    Function_Add("steam_ugc_query_set_cloud_filename_filter",F_SteamUGC_QuerySetCloudFilenameFilter,   2, false);
    Function_Add("steam_ugc_query_set_match_any_tag",        F_SteamUGC_QuerySetMatchAnyTag,           2, false);
    Function_Add("steam_ugc_query_set_search_text",          F_SteamUGC_QuerySetSearchText,            2, false);
    Function_Add("steam_ugc_query_set_ranked_by_trend_days", F_SteamUGC_QuerySetRankedByTrendDays,     2, false);
    Function_Add("steam_ugc_query_add_required_tag",         F_SteamUGC_QueryAddRequiredTag,           2, false);
    Function_Add("steam_ugc_query_add_excluded_tag",         F_SteamUGC_QueryAddExcludedTag,           2, false);
    Function_Add("steam_ugc_query_set_return_long_description", F_SteamUGC_SetReturnLongDesc,          2, false);
    Function_Add("steam_ugc_query_set_return_total_only",    F_SteamUGC_QuerySetReturnTotalOnly,       2, false);
    Function_Add("steam_ugc_query_set_allow_cached_response",F_SteamUGC_QuerySetAllowCachedResponse,   2, false);
    Function_Add("steam_ugc_send_query",                     F_SteamUGC_SendQuery,                     1, false);
}
