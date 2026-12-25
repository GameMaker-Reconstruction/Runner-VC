// ============================================================================
// Files/Steam/steam_ugc.cpp
// Steamworks ISteamUGC Workshop item creation, updating, subscribing,
// installation whitelisting, detail queries, and user/global search queries.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/IO/LoadSave.h"
#include "Files/Object/Object_Class.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_File.h"
#include "Files/Steam/Steam_Internal.h"
#include "GameMaker.h"

// ============================================================================
// Forward declarations of free result dispatchers
// ============================================================================

void AddFolderToWhitelistIfRequired(const char* pszFolder, uint32 itemState);
void AddWorkshopItemToWhitelist(PublishedFileId_t _pubFileId);
void AddUGCDetailsToMap(SteamUGCDetails_t* pDetails, int dsMapIndex);

void OnUgcFileSubscribed(RemoteStoragePublishedFileSubscribed_t* pCallback);
void OnUgcFileUnsubscribed(RemoteStoragePublishedFileUnsubscribed_t* pCallback);
void OnUgcItemInstalled(ItemInstalled_t* pCallback);
void OnUgcDownloadResult(RemoteStorageDownloadUGCResult_t* pCallback, bool bIOFailure, int _asyncId, const char* _pszDestFile);
void OnUgcCreateItemResult(CreateItemResult_t* pCallback, bool bIOFailure, int _asyncId);
void OnUgcSubmitItemUpdateResult(SubmitItemUpdateResult_t* pCallback, bool bIOFailure, int _asyncId);
void OnUgcSubscribeItemResult(RemoteStorageSubscribePublishedFileResult_t* pCallback, bool bIOFailure, int asyncId);
void OnUgcUnsubscribeItemResult(RemoteStorageUnsubscribePublishedFileResult_t* pCallback, bool bIOFailure, int asyncId);
void OnUgcRequestDetailsResult(SteamUGCRequestUGCDetailsResult_t* pCallback, bool bIOFailure, int asyncId);
void OnUgcQueryResult(SteamUGCQueryCompleted_t* pCallback, bool bIOFailure, int _asyncId);

// ============================================================================
// Steam UGC callback & call-result handler classes (verified against DWARF)
// ============================================================================

class CUGCCallbacks
{
public:
    CUGCCallbacks();

    STEAM_CALLBACK(CUGCCallbacks, OnFileSubscribed,   RemoteStoragePublishedFileSubscribed_t,   m_CallbackFileSubscribed);
    STEAM_CALLBACK(CUGCCallbacks, OnFileUnsubscribed, RemoteStoragePublishedFileUnsubscribed_t, m_CallbackFileUnsubscribed);
    STEAM_CALLBACK(CUGCCallbacks, OnItemInstalled,    ItemInstalled_t,                          m_CallbackItemInstalled);
};

YY_LAYOUT_ASSERT(sizeof(CUGCCallbacks) == 72, "CUGCCallbacks size mismatch");
YY_LAYOUT_ASSERT(offsetof(CUGCCallbacks, m_CallbackFileSubscribed)   == 0x00, "CUGCCallbacks::m_CallbackFileSubscribed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CUGCCallbacks, m_CallbackFileUnsubscribed) == 0x18, "CUGCCallbacks::m_CallbackFileUnsubscribed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CUGCCallbacks, m_CallbackItemInstalled)    == 0x30, "CUGCCallbacks::m_CallbackItemInstalled offset mismatch");

class CUGCDownloadResultHandler
{
public:
    /* +0x0000 */ CCallResult<CUGCDownloadResultHandler, RemoteStorageDownloadUGCResult_t> m_SteamCallResultUGCDownload;
    /* +0x0020 */ int  m_asyncId;
    /* +0x0024 */ char m_szDestFile[1024];

    void OnDownloadResult(RemoteStorageDownloadUGCResult_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CUGCDownloadResultHandler) == 1060, "CUGCDownloadResultHandler size mismatch");
YY_LAYOUT_ASSERT(offsetof(CUGCDownloadResultHandler, m_asyncId)    == 0x20, "CUGCDownloadResultHandler::m_asyncId offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CUGCDownloadResultHandler, m_szDestFile) == 0x24, "CUGCDownloadResultHandler::m_szDestFile offset mismatch");

class CCreateItemResultHandler
{
public:
    /* +0x0000 */ CCallResult<CCreateItemResultHandler, CreateItemResult_t> m_SteamCallResultCreateItem;
    /* +0x0020 */ int m_asyncId;

    void OnCreateItem(CreateItemResult_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CCreateItemResultHandler) == 36, "CCreateItemResultHandler size mismatch");
YY_LAYOUT_ASSERT(offsetof(CCreateItemResultHandler, m_asyncId) == 0x20, "CCreateItemResultHandler::m_asyncId offset mismatch");

class CSubmitItemUpdateResultHandler
{
public:
    /* +0x0000 */ int m_asyncId;
    /* +0x0004 */ CCallResult<CSubmitItemUpdateResultHandler, SubmitItemUpdateResult_t> m_SteamCallResultSubmitItem;

    void OnSubmitItem(SubmitItemUpdateResult_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CSubmitItemUpdateResultHandler) == 36, "CSubmitItemUpdateResultHandler size mismatch");
YY_LAYOUT_ASSERT(offsetof(CSubmitItemUpdateResultHandler, m_SteamCallResultSubmitItem) == 0x04, "CSubmitItemUpdateResultHandler::m_SteamCallResultSubmitItem offset mismatch");

class CSubscribeItemResultHandler
{
public:
    /* +0x0000 */ int m_asyncId;
    /* +0x0004 */ CCallResult<CSubscribeItemResultHandler, RemoteStorageSubscribePublishedFileResult_t> m_SteamCallResultSubscribeItem;

    void OnSubscribeItem(RemoteStorageSubscribePublishedFileResult_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CSubscribeItemResultHandler) == 36, "CSubscribeItemResultHandler size mismatch");

class CUnsubscribeItemResultHandler
{
public:
    /* +0x0000 */ int m_asyncId;
    /* +0x0004 */ CCallResult<CUnsubscribeItemResultHandler, RemoteStorageUnsubscribePublishedFileResult_t> m_SteamCallResultUnsubscribeItem;

    void OnUnsubscribeItem(RemoteStorageUnsubscribePublishedFileResult_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CUnsubscribeItemResultHandler) == 36, "CUnsubscribeItemResultHandler size mismatch");

class CRequestUGCDetailsResultHandler
{
public:
    /* +0x0000 */ int m_asyncId;
    /* +0x0004 */ CCallResult<CRequestUGCDetailsResultHandler, SteamUGCRequestUGCDetailsResult_t> m_SteamCallResultRequestUGCDetails;

    void OnRequestDetails(SteamUGCRequestUGCDetailsResult_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CRequestUGCDetailsResultHandler) == 36, "CRequestUGCDetailsResultHandler size mismatch");

class CQueryUGCResultHandler
{
public:
    /* +0x0000 */ int m_asyncId;
    /* +0x0004 */ CCallResult<CQueryUGCResultHandler, SteamUGCQueryCompleted_t> m_SteamCallResultUGCQuery;

    void OnQueryResult(SteamUGCQueryCompleted_t* pCallback, bool bIOFailure);
};

YY_LAYOUT_ASSERT(sizeof(CQueryUGCResultHandler) == 36, "CQueryUGCResultHandler size mismatch");

// ============================================================================
// File-scope state
// ============================================================================

static CUGCCallbacks* s_pUgcCallbacks = NULL;

static const char* s_pszItemUpdateStatusNames[6] =
{
    "Invalid",
    "PreparingConfig",
    "PreparingContent",
    "UploadingContent",
    "UploadingPreviewFile",
    "CommittingChanges",
};

// ============================================================================
// Callback & handler member implementations
// ============================================================================

CUGCCallbacks::CUGCCallbacks()
    : m_CallbackFileSubscribed(this, &CUGCCallbacks::OnFileSubscribed)
    , m_CallbackFileUnsubscribed(this, &CUGCCallbacks::OnFileUnsubscribed)
    , m_CallbackItemInstalled(this, &CUGCCallbacks::OnItemInstalled)
{
}

void CUGCCallbacks::OnFileSubscribed(RemoteStoragePublishedFileSubscribed_t* pCallback)
{
    if (pCallback->m_nAppID == SteamUtils()->GetAppID())
    {
        OnUgcFileSubscribed(pCallback);
    }
}

void CUGCCallbacks::OnFileUnsubscribed(RemoteStoragePublishedFileUnsubscribed_t* pCallback)
{
    if (pCallback->m_nAppID == SteamUtils()->GetAppID())
    {
        OnUgcFileUnsubscribed(pCallback);
    }
}

void CUGCCallbacks::OnItemInstalled(ItemInstalled_t* pCallback)
{
    if (pCallback->m_unAppID == SteamUtils()->GetAppID())
    {
        OnUgcItemInstalled(pCallback);
    }
}

void CUGCDownloadResultHandler::OnDownloadResult(RemoteStorageDownloadUGCResult_t* pCallback, bool bIOFailure)
{
    OnUgcDownloadResult(pCallback, bIOFailure, m_asyncId, m_szDestFile);
    delete this;
}

void CCreateItemResultHandler::OnCreateItem(CreateItemResult_t* pCallback, bool bIOFailure)
{
    OnUgcCreateItemResult(pCallback, bIOFailure, m_asyncId);
    delete this;
}

void CSubmitItemUpdateResultHandler::OnSubmitItem(SubmitItemUpdateResult_t* pCallback, bool bIOFailure)
{
    OnUgcSubmitItemUpdateResult(pCallback, bIOFailure, m_asyncId);
    delete this;
}

void CSubscribeItemResultHandler::OnSubscribeItem(RemoteStorageSubscribePublishedFileResult_t* pCallback, bool bIOFailure)
{
    OnUgcSubscribeItemResult(pCallback, bIOFailure, m_asyncId);
    delete this;
}

void CUnsubscribeItemResultHandler::OnUnsubscribeItem(RemoteStorageUnsubscribePublishedFileResult_t* pCallback, bool bIOFailure)
{
    OnUgcUnsubscribeItemResult(pCallback, bIOFailure, m_asyncId);
    delete this;
}

void CRequestUGCDetailsResultHandler::OnRequestDetails(SteamUGCRequestUGCDetailsResult_t* pCallback, bool bIOFailure)
{
    OnUgcRequestDetailsResult(pCallback, bIOFailure, m_asyncId);
    delete this;
}

void CQueryUGCResultHandler::OnQueryResult(SteamUGCQueryCompleted_t* pCallback, bool bIOFailure)
{
    OnUgcQueryResult(pCallback, bIOFailure, m_asyncId);
    delete this;
}

// ============================================================================
// Lifecycle & sandbox whitelisting
// ============================================================================

void Steam_UGC_Init()
{
    s_pUgcCallbacks = new CUGCCallbacks();

    if (SteamUser()->BLoggedOn())
    {
        uint64 steamId = Steam_User_GetSteamID();
        dbg_csol.Output("Logged in steam user id %ld\n", (long)steamId);
    }

    ISteamUGC* pUGC = SteamUGC();
    if (pUGC != NULL)
    {
        uint32 numItems = pUGC->GetNumSubscribedItems();
        dbg_csol.Output("Found %d subscribed items\n", (int)numItems);
        if (numItems != 0)
        {
            PublishedFileId_t* pIds = (PublishedFileId_t*)alloca(numItems * sizeof(PublishedFileId_t));
            uint32 count = SteamUGC()->GetSubscribedItems(pIds, numItems);
            for (uint32 i = 0; i < count; ++i)
            {
                AddWorkshopItemToWhitelist(pIds[i]);
            }
        }
    }
    else
    {
        dbg_csol.Output("SteamUGC is NULL, stopping init\n");
    }
}

void Steam_UGC_Shutdown()
{
    if (s_pUgcCallbacks != NULL)
    {
        delete s_pUgcCallbacks;
    }
    s_pUgcCallbacks = NULL;
}

void OnUgcFileSubscribed(RemoteStoragePublishedFileSubscribed_t* pCallback)
{
    dbg_csol.Output("Steam UGC - an item was subscribed (%ld)\n", (long)pCallback->m_nPublishedFileId);
    int dsMap = CreateDsMap(1, "event_type", 0.0, "ugc_item_subscribed");
    dsMapAddInt64(dsMap, (char*)"published_file_id", (int64)pCallback->m_nPublishedFileId);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

void OnUgcFileUnsubscribed(RemoteStoragePublishedFileUnsubscribed_t* pCallback)
{
    dbg_csol.Output("Steam UGC - an item was unsubscribed (%ld)\n", (long)pCallback->m_nPublishedFileId);
    int dsMap = CreateDsMap(1, "event_type", 0.0, "ugc_item_unsubscribed");
    dsMapAddInt64(dsMap, (char*)"published_file_id", (int64)pCallback->m_nPublishedFileId);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

void OnUgcItemInstalled(ItemInstalled_t* pCallback)
{
    dbg_csol.Output("SteamUGC - an item was installed (%x)\n", (unsigned int)pCallback->m_nPublishedFileId);
    AddWorkshopItemToWhitelist(pCallback->m_nPublishedFileId);
    int dsMap = CreateDsMap(1, "event_type", 0.0, "ugc_item_installed");
    dsMapAddInt64(dsMap, (char*)"published_file_id", (int64)pCallback->m_nPublishedFileId);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

void AddFolderToWhitelistIfRequired(const char* pszFolder, uint32 itemState)
{
    const char* pszDir = pszFolder;
    if ((itemState & k_EItemStateLegacyItem) != 0)
    {
        pszDir = ExtractFilePath((char*)pszFolder);
    }
    if (!IsDirectoryInWhitelist(g_pSaveWhitelist, pszDir))
    {
        dbg_csol.Output("Adding Workshop Item to whitelist: %s\n", pszDir);
        AddToWhiteList(&g_pSaveWhitelist, pszDir, true);
    }
}

void AddWorkshopItemToWhitelist(PublishedFileId_t _pubFileId)
{
    uint64 sizeOnDisk = 0;
    char   folder[1024];
    uint32 timeStamp = 0;

    uint32 itemState = SteamUGC()->GetItemState(_pubFileId);
    if (SteamUGC()->GetItemInstallInfo(_pubFileId, &sizeOnDisk, folder, sizeof(folder), &timeStamp))
    {
        AddFolderToWhitelistIfRequired(folder, itemState);
    }
}

// ============================================================================
// Asynchronous UGC result dispatchers
// ============================================================================

void OnUgcDownloadResult(
    RemoteStorageDownloadUGCResult_t* pCallback,
    bool                              bIOFailure,
    int                               _asyncId,
    const char*                       _pszDestFile)
{
    int result = bIOFailure ? 0 : (int)pCallback->m_eResult;
    int dsMap = CreateDsMap(
        5,
        "id", (double)_asyncId, (const char*)NULL,
        "event_type", 0.0, "ugc_download",
        "result", (double)result, (const char*)NULL,
        "original_filename", 0.0, pCallback->m_pchFileName,
        "dest_filename", 0.0, _pszDestFile);
    dsMapAddInt64(dsMap, (char*)"ugc_handle", (int64)pCallback->m_hFile);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

void OnUgcCreateItemResult(CreateItemResult_t* pCallback, bool bIOFailure, int _asyncId)
{
    int result = bIOFailure ? 0 : (int)pCallback->m_eResult;
    int dsMap = CreateDsMap(
        4,
        "id", (double)_asyncId, (const char*)NULL,
        "event_type", 0.0, "ugc_create_item",
        "result", (double)result, (const char*)NULL,
        "legal_agreement_required", pCallback->m_bUserNeedsToAcceptWorkshopLegalAgreement ? 1.0 : 0.0, (const char*)NULL);
    dsMapAddInt64(dsMap, (char*)"published_file_id", (int64)pCallback->m_nPublishedFileId);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

void OnUgcSubmitItemUpdateResult(SubmitItemUpdateResult_t* pCallback, bool bIOFailure, int _asyncId)
{
    int result = bIOFailure ? 0 : (int)pCallback->m_eResult;
    int dsMap = CreateDsMap(
        4,
        "id", (double)_asyncId, (const char*)NULL,
        "event_type", 0.0, "ugc_update_item",
        "result", (double)result, (const char*)NULL,
        "legal_agreement_required", pCallback->m_bUserNeedsToAcceptWorkshopLegalAgreement ? 1.0 : 0.0, (const char*)NULL);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

void OnUgcSubscribeItemResult(
    RemoteStorageSubscribePublishedFileResult_t* pCallback,
    bool                                         bIOFailure,
    int                                          asyncId)
{
    int result = bIOFailure ? 0 : (int)pCallback->m_eResult;
    int dsMap = CreateDsMap(
        3,
        "id", (double)asyncId, (const char*)NULL,
        "event_type", 0.0, "ugc_subscribe_item",
        "result", (double)result, (const char*)NULL);
    dsMapAddInt64(dsMap, (char*)"published_file_id", (int64)pCallback->m_nPublishedFileId);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

void OnUgcUnsubscribeItemResult(
    RemoteStorageUnsubscribePublishedFileResult_t* pCallback,
    bool                                           bIOFailure,
    int                                            asyncId)
{
    int result = bIOFailure ? 0 : (int)pCallback->m_eResult;
    int dsMap = CreateDsMap(
        3,
        "id", (double)asyncId, (const char*)NULL,
        "event_type", 0.0, "ugc_unsubscribe_item",
        "result", (double)result, (const char*)NULL);
    dsMapAddInt64(dsMap, (char*)"published_file_id", (int64)pCallback->m_nPublishedFileId);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

void OnUgcRequestDetailsResult(
    SteamUGCRequestUGCDetailsResult_t* pCallback,
    bool                               bIOFailure,
    int                                asyncId)
{
    EResult result = bIOFailure ? (EResult)0 : pCallback->m_details.m_eResult;
    int dsMap = CreateDsMap(
        4,
        "id", (double)asyncId, (const char*)NULL,
        "event_type", 0.0, "ugc_item_details",
        "result", (double)(int)result, (const char*)NULL,
        "cached_data", pCallback->m_bCachedData ? 1.0 : 0.0, (const char*)NULL);

    if (result == k_EResultOK)
    {
        AddUGCDetailsToMap(&pCallback->m_details, dsMap);
    }

    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

void AddUGCDetailsToMap(SteamUGCDetails_t* pDetails, int dsMapIndex)
{
    dsMapAddInt64(dsMapIndex,  (char*)"published_file_id",       (int64)pDetails->m_nPublishedFileId);
    dsMapAddInt(dsMapIndex,    (char*)"result",                  (int)pDetails->m_eResult);
    dsMapAddInt(dsMapIndex,    (char*)"file_type",               (int)pDetails->m_eFileType);
    dsMapAddDouble(dsMapIndex, (char*)"creator_app_id",          (double)pDetails->m_nCreatorAppID);
    dsMapAddDouble(dsMapIndex, (char*)"consumer_app_id",         (double)pDetails->m_nConsumerAppID);
    dsMapAddString(dsMapIndex, (char*)"title",                   pDetails->m_rgchTitle);
    dsMapAddString(dsMapIndex, (char*)"description",             pDetails->m_rgchDescription);
    dsMapAddInt64(dsMapIndex,  (char*)"steam_id_owner",          (int64)pDetails->m_ulSteamIDOwner);
    dsMapAddDouble(dsMapIndex, (char*)"time_created",            (double)pDetails->m_rtimeCreated);
    dsMapAddDouble(dsMapIndex, (char*)"time_updated",            (double)pDetails->m_rtimeUpdated);
    dsMapAddDouble(dsMapIndex, (char*)"time_added_to_user_list", (double)pDetails->m_rtimeAddedToUserList);
    dsMapAddInt(dsMapIndex,    (char*)"visibility",              (int)pDetails->m_eVisibility);
    dsMapAddInt(dsMapIndex,    (char*)"banned",                  pDetails->m_bBanned ? 1 : 0);
    dsMapAddInt(dsMapIndex,    (char*)"accepted_for_use",        pDetails->m_bAcceptedForUse ? 1 : 0);
    dsMapAddInt(dsMapIndex,    (char*)"tags_truncated",          pDetails->m_bTagsTruncated ? 1 : 0);
    dsMapAddString(dsMapIndex, (char*)"tags",                    pDetails->m_rgchTags);
    dsMapAddInt64(dsMapIndex,  (char*)"handle_file",             (int64)pDetails->m_hFile);
    dsMapAddInt64(dsMapIndex,  (char*)"handle_preview_file",     (int64)pDetails->m_hPreviewFile);
    dsMapAddString(dsMapIndex, (char*)"filename",                pDetails->m_pchFileName);
    dsMapAddInt(dsMapIndex,    (char*)"file_size",               (int)pDetails->m_nFileSize);
    dsMapAddInt(dsMapIndex,    (char*)"preview_file_size",       (int)pDetails->m_nPreviewFileSize);
    dsMapAddString(dsMapIndex, (char*)"url",                     pDetails->m_rgchURL);
    dsMapAddDouble(dsMapIndex, (char*)"votes_up",                (double)pDetails->m_unVotesUp);
    dsMapAddDouble(dsMapIndex, (char*)"votes_down",              (double)pDetails->m_unVotesDown);
    dsMapAddDouble(dsMapIndex, (char*)"score",                   (double)pDetails->m_flScore);
    dsMapAddDouble(dsMapIndex, (char*)"num_children",            (double)pDetails->m_unNumChildren);
    dsMapAddInt(dsMapIndex,    (char*)"account_id_owner",        (int)(uint32)pDetails->m_ulSteamIDOwner);
}

void OnUgcQueryResult(SteamUGCQueryCompleted_t* pCallback, bool bIOFailure, int _asyncId)
{
    EResult result = bIOFailure ? (EResult)0 : pCallback->m_eResult;
    int dsMap = CreateDsMap(
        5,
        "id", (double)_asyncId, (const char*)NULL,
        "event_type", 0.0, "ugc_query",
        "result", (double)(int)result, (const char*)NULL,
        "num_results", (double)pCallback->m_unNumResultsReturned, (const char*)NULL,
        "total_matching", (double)pCallback->m_unTotalMatchingResults, (const char*)NULL);
    dsMapAddInt64(dsMap, (char*)"ugc_query_handle", (int64)pCallback->m_handle);
    dsMapAddInt(dsMap,   (char*)"cached_data",      pCallback->m_bCachedData ? 1 : 0);

    if (result == k_EResultOK && pCallback->m_unNumResultsReturned != 0)
    {
        int dsList = dsListCreate();
        dsMapAddList(dsMap, (char*)"results_list", dsList);

        SteamUGCDetails_t details;
        for (uint32 i = 0; i < pCallback->m_unNumResultsReturned; ++i)
        {
            if (SteamUGC()->GetQueryUGCResult(pCallback->m_handle, i, &details))
            {
                int itemMap = dsMapCreate();
                AddUGCDetailsToMap(&details, itemMap);
                dsListAddMap(dsList, itemMap);
            }
        }
    }

    SteamUGC()->ReleaseQueryUGCRequest(pCallback->m_handle);
    CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_WEB_STEAM);
}

// ============================================================================
// Steam_Ugc_* public GML runtime wrappers
// ============================================================================

double Steam_Ugc_Download(uint64 _ugcHandle, const char* pszDestFilename)
{
    int asyncId = g_HTTP_ID++;

    char fullPath[2048];
    snprintf(fullPath, sizeof(fullPath), "%s%s", GetSavePrePend(), pszDestFilename);

    CUGCDownloadResultHandler* pHandler = new CUGCDownloadResultHandler();
    pHandler->m_asyncId = asyncId;
    snprintf(pHandler->m_szDestFile, sizeof(pHandler->m_szDestFile), "%s", pszDestFilename);
    pHandler->m_szDestFile[sizeof(pHandler->m_szDestFile) - 1] = '\0';

    SteamAPICall_t hCall = SteamRemoteStorage()->UGCDownloadToLocation(_ugcHandle, fullPath, 0);
    pHandler->m_SteamCallResultUGCDownload.Set(hCall, pHandler, &CUGCDownloadResultHandler::OnDownloadResult);
    return (double)asyncId;
}

int Steam_Ugc_CreateItem(uint32 _consumerAppId, uint32 _fileType)
{
    int asyncId = g_HTTP_ID++;

    CCreateItemResultHandler* pHandler = new CCreateItemResultHandler();
    pHandler->m_asyncId = asyncId;
    SteamAPICall_t hCall = SteamUGC()->CreateItem(_consumerAppId, (EWorkshopFileType)_fileType);
    pHandler->m_SteamCallResultCreateItem.Set(hCall, pHandler, &CCreateItemResultHandler::OnCreateItem);
    return asyncId;
}

uint64 Steam_Ugc_StartItemUpdate(uint32 _consumerAppId, uint64 _publishedFileId)
{
    return SteamUGC()->StartItemUpdate(_consumerAppId, _publishedFileId);
}

double Steam_Ugc_SetItemTitle(uint64 _ugcUpdateHandle, const char* pszTitle)
{
    return SteamUGC()->SetItemTitle(_ugcUpdateHandle, pszTitle) ? 1.0 : 0.0;
}

double Steam_Ugc_SetItemDesc(uint64 _ugcUpdateHandle, const char* pszDesc)
{
    return SteamUGC()->SetItemDescription(_ugcUpdateHandle, pszDesc) ? 1.0 : 0.0;
}

double Steam_Ugc_SetItemVis(uint64 _ugcUpdateHandle, uint32 _visibility)
{
    return SteamUGC()->SetItemVisibility(
        _ugcUpdateHandle,
        (ERemoteStoragePublishedFileVisibility)_visibility) ? 1.0 : 0.0;
}

double Steam_Ugc_SetItemTags(uint64 _ugcUpdateHandle, const char** _ppTags, int _tagCount)
{
    SteamParamStringArray_t tags;
    tags.m_ppStrings   = _ppTags;
    tags.m_nNumStrings = _tagCount;
    return SteamUGC()->SetItemTags(_ugcUpdateHandle, &tags) ? 1.0 : 0.0;
}

double Steam_Ugc_SetItemContent(uint64 _ugcUpdateHandle, const char* _pszContentFolder)
{
    char fullDir[1024];
    LoadSave::_GetSaveFileName(fullDir, sizeof(fullDir), _pszContentFolder);
    if (DirectoryExists(fullDir))
    {
        dbg_csol.Output("Found content directory: %s\n", fullDir);
    }
    else
    {
        LoadSave::_GetBundleFileName(fullDir, sizeof(fullDir), _pszContentFolder);
        if (!DirectoryExists(fullDir))
        {
            dbg_csol.Output("ERROR:failed to find content directory %s\n", _pszContentFolder);
            return 0.0;
        }
        dbg_csol.Output("Found content directory: %s\n", fullDir);
    }

    bool ok = SteamUGC()->SetItemContent(_ugcUpdateHandle, fullDir);
    dbg_csol.Output("SetItemContent result=%d\n", ok ? 1 : 0);
    return ok ? 1.0 : 0.0;
}

double Steam_Ugc_SetItemPreview(uint64 _ugcUpdateHandle, const char* _pszPreviewFile)
{
    char fullPath[1024];
    if (LoadSave::SaveFileExists(_pszPreviewFile))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), _pszPreviewFile);
    }
    else if (LoadSave::BundleFileExists(_pszPreviewFile))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), _pszPreviewFile);
    }
    else
    {
        dbg_csol.Output("ERROR:failed to find preview file %s\n", _pszPreviewFile);
        return 0.0;
    }

    dbg_csol.Output("found preview file: %s\n", fullPath);
    bool ok = SteamUGC()->SetItemPreview(_ugcUpdateHandle, fullPath);
    dbg_csol.Output("SetItemPreview result=%d\n", ok ? 1 : 0);
    return ok ? 1.0 : 0.0;
}

double Steam_Ugc_SubmitItemUpdate(uint64 _ugcUpdateHandle, const char* _pszChangeNote)
{
    int asyncId = g_HTTP_ID++;

    CSubmitItemUpdateResultHandler* pHandler = new CSubmitItemUpdateResultHandler();
    pHandler->m_asyncId = asyncId;
    SteamAPICall_t hCall = SteamUGC()->SubmitItemUpdate(_ugcUpdateHandle, _pszChangeNote);
    pHandler->m_SteamCallResultSubmitItem.Set(hCall, pHandler, &CSubmitItemUpdateResultHandler::OnSubmitItem);
    return (double)asyncId;
}

double Steam_Ugc_GetItemUpdateProgress(uint64 _ugcUpdateHandle, int _resultMap)
{
    uint64 bytesProcessed = 0;
    uint64 bytesTotal     = 0;

    EItemUpdateStatus status = SteamUGC()->GetItemUpdateProgress(_ugcUpdateHandle, &bytesProcessed, &bytesTotal);
    const char* pszStatus = ((unsigned int)status <= 5u) ? s_pszItemUpdateStatusNames[(unsigned int)status] : "unknown";

    if (_resultMap >= 0)
    {
        dsMapClear(_resultMap);
        dsMapAddInt(_resultMap,    (char*)"status_code",     (int)status);
        dsMapAddString(_resultMap, (char*)"status_string",   (char*)pszStatus);
        dsMapAddDouble(_resultMap, (char*)"bytes_processed", (double)bytesProcessed);
        dsMapAddDouble(_resultMap, (char*)"bytes_total",     (double)bytesTotal);
    }

    return 1.0;
}

double Steam_Ugc_SubscribeItem(uint64 _pubFileId)
{
    int asyncId = g_HTTP_ID++;

    CSubscribeItemResultHandler* pHandler = new CSubscribeItemResultHandler();
    pHandler->m_asyncId = asyncId;
    SteamAPICall_t hCall = SteamUGC()->SubscribeItem(_pubFileId);
    pHandler->m_SteamCallResultSubscribeItem.Set(hCall, pHandler, &CSubscribeItemResultHandler::OnSubscribeItem);
    return (double)asyncId;
}

double Steam_Ugc_UnsubscribeItem(uint64 _pubFileId)
{
    int asyncId = g_HTTP_ID++;

    CUnsubscribeItemResultHandler* pHandler = new CUnsubscribeItemResultHandler();
    pHandler->m_asyncId = asyncId;
    SteamAPICall_t hCall = SteamUGC()->UnsubscribeItem(_pubFileId);
    pHandler->m_SteamCallResultUnsubscribeItem.Set(hCall, pHandler, &CUnsubscribeItemResultHandler::OnUnsubscribeItem);
    return (double)asyncId;
}

double Steam_Ugc_NumSubscribedItems()
{
    return (double)SteamUGC()->GetNumSubscribedItems();
}

double Steam_Ugc_GetSubscribedItems(int _resultList)
{
    uint32 numItems = SteamUGC()->GetNumSubscribedItems();
    if (_resultList >= 0)
    {
        dsListClear(_resultList);
        if (numItems != 0)
        {
            PublishedFileId_t* pIds = (PublishedFileId_t*)alloca(numItems * sizeof(PublishedFileId_t));
            uint32 listSize = SteamUGC()->GetSubscribedItems(pIds, numItems);
            for (uint32 i = 0; i < listSize; ++i)
            {
                dsListAddInt64(_resultList, (int64)pIds[i]);
            }
            return (double)listSize;
        }
    }
    return 0.0;
}

double Steam_Ugc_GetItemInstallInfo(uint64 _pubFileId, int _resultMap)
{
    uint64 sizeOnDisk = 0;
    char   folder[512];
    uint32 timeStamp  = 0;

    uint32 itemState = SteamUGC()->GetItemState(_pubFileId);
    bool   ok        = SteamUGC()->GetItemInstallInfo(_pubFileId, &sizeOnDisk, folder, sizeof(folder), &timeStamp);

    if (_resultMap >= 0)
    {
        dsMapClear(_resultMap);
        if (!ok)
        {
            return 0.0;
        }
        dsMapAddDouble(_resultMap, (char*)"size_on_disk", (double)sizeOnDisk);
        dsMapAddInt(_resultMap,    (char*)"legacy_item",  ((itemState & k_EItemStateLegacyItem) != 0) ? 1 : 0);
        dsMapAddString(_resultMap, (char*)"folder",       folder);
    }
    else if (!ok)
    {
        return 0.0;
    }

    AddFolderToWhitelistIfRequired(folder, itemState);
    return 1.0;
}

double Steam_Ugc_GetItemUpdateInfo(uint64 _pubFileId, int _resultMap)
{
    uint64 bytesDownloaded = 0;
    uint64 bytesTotal      = 0;

    bool   ok        = SteamUGC()->GetItemDownloadInfo(_pubFileId, &bytesDownloaded, &bytesTotal);
    uint32 itemState = SteamUGC()->GetItemState(_pubFileId);

    if (_resultMap >= 0)
    {
        dsMapClear(_resultMap);
        if (ok)
        {
            dsMapAddInt(_resultMap,    (char*)"needs_update",        ((itemState & k_EItemStateNeedsUpdate)     != 0) ? 1 : 0);
            dsMapAddInt(_resultMap,    (char*)"is_downloading",      ((itemState & k_EItemStateDownloading)     != 0) ? 1 : 0);
            dsMapAddDouble(_resultMap, (char*)"bytes_downloaded",    (double)bytesDownloaded);
            dsMapAddDouble(_resultMap, (char*)"bytes_total",         (double)bytesTotal);
            dsMapAddInt(_resultMap,    (char*)"is_legacy",           ((itemState & k_EItemStateLegacyItem)      != 0) ? 1 : 0);
            dsMapAddInt(_resultMap,    (char*)"is_download_pending", ((itemState & k_EItemStateDownloadPending) != 0) ? 1 : 0);
            dsMapAddInt(_resultMap,    (char*)"is_installed",        ((itemState & k_EItemStateInstalled)       != 0) ? 1 : 0);
        }
    }

    return ok ? 1.0 : 0.0;
}

double Steam_Ugc_RequestItemDetails(uint64 _pubFileId, int _maxAgeSeconds)
{
    int asyncId = g_HTTP_ID++;

    CRequestUGCDetailsResultHandler* pHandler = new CRequestUGCDetailsResultHandler();
    pHandler->m_asyncId = asyncId;
    SteamAPICall_t hCall = SteamUGC()->RequestUGCDetails(_pubFileId, (uint32)_maxAgeSeconds);
    pHandler->m_SteamCallResultRequestUGCDetails.Set(hCall, pHandler, &CRequestUGCDetailsResultHandler::OnRequestDetails);
    return (double)asyncId;
}

UGCQueryHandle_t CreateQueryUser(
    AccountID_t           unAccountID,
    EUserUGCList          eListType,
    EUGCMatchingUGCType   eMatchingUGCType,
    EUserUGCListSortOrder eSortOrder,
    AppId_t               nCreatorAppID,
    AppId_t               nConsumerAppID,
    uint32                unPage)
{
    return SteamUGC()->CreateQueryUserUGCRequest(
        unAccountID,
        eListType,
        eMatchingUGCType,
        eSortOrder,
        nCreatorAppID,
        nConsumerAppID,
        unPage);
}

uint64 Steam_Ugc_CreateQueryUser(int _listType, int _matchType, int _sortOrder, int _page)
{
    AccountID_t accountId = SteamUser()->GetSteamID().GetAccountID();
    AppId_t     appId     = SteamUtils()->GetAppID();
    return CreateQueryUser(
        accountId,
        (EUserUGCList)_listType,
        (EUGCMatchingUGCType)_matchType,
        (EUserUGCListSortOrder)_sortOrder,
        0,
        appId,
        (uint32)_page);
}

uint64 Steam_Ugc_CreateQueryUserEx(
    int    _listType,
    int    _matchType,
    int    _sortOrder,
    int    _page,
    uint32 _accountId,
    uint32 _creatorAppId,
    uint32 _consumerAppId)
{
    return CreateQueryUser(
        _accountId,
        (EUserUGCList)_listType,
        (EUGCMatchingUGCType)_matchType,
        (EUserUGCListSortOrder)_sortOrder,
        _creatorAppId,
        _consumerAppId,
        (uint32)_page);
}

UGCQueryHandle_t CreateQueryAll(
    EUGCQuery           eQueryType,
    EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType,
    AppId_t             nCreatorAppID,
    AppId_t             nConsumerAppID,
    uint32              unPage)
{
    return SteamUGC()->CreateQueryAllUGCRequest(
        eQueryType,
        eMatchingeMatchingUGCTypeFileType,
        nCreatorAppID,
        nConsumerAppID,
        unPage);
}

uint64 Steam_Ugc_CreateQueryAll(int _queryType, int _matchType, int _page)
{
    AppId_t appId = SteamUtils()->GetAppID();
    return CreateQueryAll((EUGCQuery)_queryType, (EUGCMatchingUGCType)_matchType, 0, appId, (uint32)_page);
}

uint64 Steam_Ugc_CreateQueryAllEx(
    int    _queryType,
    int    _matchType,
    int    _page,
    uint32 _creatorAppId,
    uint32 _consumerAppId)
{
    return CreateQueryAll(
        (EUGCQuery)_queryType,
        (EUGCMatchingUGCType)_matchType,
        _creatorAppId,
        _consumerAppId,
        (uint32)_page);
}

double Steam_Ugc_QuerySetCloudFileFilter(uint64 _ugcQueryHandle, const char* _pszFilename)
{
    return SteamUGC()->SetCloudFileNameFilter(_ugcQueryHandle, _pszFilename) ? 1.0 : 0.0;
}

double Steam_Ugc_QuerySetMatchAnyTag(uint64 _ugcQueryHandle, int _matchAnyTag)
{
    return SteamUGC()->SetMatchAnyTag(_ugcQueryHandle, _matchAnyTag != 0) ? 1.0 : 0.0;
}

double Steam_Ugc_QuerySetSearchText(uint64 _ugcQueryHandle, const char* _pszSearchText)
{
    return SteamUGC()->SetSearchText(_ugcQueryHandle, _pszSearchText) ? 1.0 : 0.0;
}

double Steam_Ugc_QuerySetRankedByTrendDays(uint64 _ugcQueryHandle, int _days)
{
    return SteamUGC()->SetRankedByTrendDays(_ugcQueryHandle, (uint32)_days) ? 1.0 : 0.0;
}

double Steam_Ugc_QueryAddRequiredTag(uint64 _ugcQueryHandle, const char* _pszTag)
{
    return SteamUGC()->AddRequiredTag(_ugcQueryHandle, _pszTag) ? 1.0 : 0.0;
}

double Steam_Ugc_QueryAddExcludedTag(uint64 _ugcQueryHandle, const char* _pszTag)
{
    return SteamUGC()->AddExcludedTag(_ugcQueryHandle, _pszTag) ? 1.0 : 0.0;
}

double Steam_Ugc_QuerySetReturnLongDesc(uint64 _ugcQueryHandle, int _returnLongDesc)
{
    return SteamUGC()->SetReturnLongDescription(_ugcQueryHandle, _returnLongDesc != 0) ? 1.0 : 0.0;
}

double Steam_Ugc_QuerySetReturnTotalOnly(uint64 _ugcQueryHandle, int _returnTotalOnly)
{
    return SteamUGC()->SetReturnTotalOnly(_ugcQueryHandle, _returnTotalOnly != 0) ? 1.0 : 0.0;
}

double Steam_Ugc_QuerySetAllowCachedResponse(uint64 _ugcQueryHandle, int _maxAgeSeconds)
{
    return SteamUGC()->SetAllowCachedResponse(_ugcQueryHandle, (uint32)_maxAgeSeconds) ? 1.0 : 0.0;
}

double Steam_Ugc_SendQuery(uint64 _ugcQueryHandle)
{
    int asyncId = g_HTTP_ID++;

    CQueryUGCResultHandler* pHandler = new CQueryUGCResultHandler();
    pHandler->m_asyncId = asyncId;
    SteamAPICall_t hCall = SteamUGC()->SendQueryUGCRequest(_ugcQueryHandle);
    pHandler->m_SteamCallResultUGCQuery.Set(hCall, pHandler, &CQueryUGCResultHandler::OnQueryResult);
    return (double)asyncId;
}
