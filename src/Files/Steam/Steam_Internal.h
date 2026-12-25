#ifndef __STEAM_INTERNAL_H__
#define __STEAM_INTERNAL_H__

// ============================================================================
// Files/Steam/Steam_Internal.h
// Provides the Steamworks SDK v1.35a Linux i386 ABI definitions (guarded with
// __has_include so upstream Steamworks SDK headers drop right in), YoYo Games'
// dynamic libsteam_api.so loader function pointers, internal subsystem hooks,
// and DS map/list C interop helpers.
// ============================================================================

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "Platform/common.h"

// ============================================================================
// Forward declarations & YoYo dynamic Steamworks loader pointers
// (defined in Files/Steam/steam_funcs.cpp)
// ============================================================================

class ISteamClient;
class CCallbackBase;
class CSteamAPIContext;

#ifndef __YY_STEAM_BASE_TYPEDEFS__
#define __YY_STEAM_BASE_TYPEDEFS__
typedef int32  HSteamPipe;
typedef int32  HSteamUser;
typedef uint64 SteamAPICall_t;
#endif

extern bool          (*g_pSteamAPI_InitSafe)();
extern bool          (*g_pSteamAPI_Init)();
extern void          (*g_pSteamAPI_RunCallbacks)();
extern bool          (*g_pSteamAPI_RestartAppIfNecessary)(uint32 unOwnAppID);
extern void          (*g_pSteamAPI_Shutdown)();
extern ISteamClient* (*g_pSteamClient)();
extern void          (*g_pSteamAPI_RegisterCallback)(CCallbackBase* pCallback, int iCallback);
extern void          (*g_pSteamAPI_UnregisterCallback)(CCallbackBase* pCallback);
extern void          (*g_pSteamAPI_RegisterCallResult)(CCallbackBase* pCallback, SteamAPICall_t hAPICall);
extern void          (*g_pSteamAPI_UnregisterCallResult)(CCallbackBase* pCallback, SteamAPICall_t hAPICall);
extern HSteamUser    (*g_pSteamAPI_GetHSteamUser)();
extern HSteamPipe    (*g_pSteamAPI_GetHSteamPipe)();
extern CSteamAPIContext* g_SteamContext;

#if defined(__has_include) && __has_include("Steamworks/public/steam/steam_api.h")
#include "Steamworks/public/steam/steam_api.h"
#else

// ============================================================================
// Steamworks SDK v1.35a Linux i386 ABI fallback
// ============================================================================

typedef uint32 AppId_t;
typedef uint32 AccountID_t;
typedef uint64 UGCHandle_t;
typedef uint64 PublishedFileId_t;
typedef uint64 UGCQueryHandle_t;
typedef uint64 UGCUpdateHandle_t;
typedef uint64 SteamLeaderboard_t;
typedef uint64 SteamLeaderboardEntries_t;
typedef uint32 ScreenshotHandle;

static const SteamAPICall_t k_uAPICallInvalid = 0;

extern "C" typedef void (*SteamAPIWarningMessageHook_t)(int nSeverity, const char* pchDebugText);

// ============================================================================
// Core Steamworks enumerations (verified from DWARF)
// ============================================================================

enum EUniverse
{
    k_EUniverseInvalid  = 0,
    k_EUniversePublic   = 1,
    k_EUniverseBeta     = 2,
    k_EUniverseInternal = 3,
    k_EUniverseDev      = 4,
    k_EUniverseMax      = 5,
};

enum EAccountType
{
    k_EAccountTypeInvalid        = 0,
    k_EAccountTypeIndividual     = 1,
    k_EAccountTypeMultiseat      = 2,
    k_EAccountTypeGameServer     = 3,
    k_EAccountTypeAnonGameServer = 4,
    k_EAccountTypePending        = 5,
    k_EAccountTypeContentServer  = 6,
    k_EAccountTypeClan           = 7,
    k_EAccountTypeChat           = 8,
    k_EAccountTypeConsoleUser    = 9,
    k_EAccountTypeAnonUser       = 10,
    k_EAccountTypeMax            = 11,
};

enum EResult
{
    k_EResultOK                                      = 1,
    k_EResultFail                                    = 2,
    k_EResultNoConnection                            = 3,
    k_EResultInvalidPassword                         = 5,
    k_EResultLoggedInElsewhere                       = 6,
    k_EResultInvalidProtocolVer                      = 7,
    k_EResultInvalidParam                            = 8,
    k_EResultFileNotFound                            = 9,
    k_EResultBusy                                    = 10,
    k_EResultInvalidState                            = 11,
    k_EResultInvalidName                             = 12,
    k_EResultInvalidEmail                            = 13,
    k_EResultDuplicateName                           = 14,
    k_EResultAccessDenied                            = 15,
    k_EResultTimeout                                 = 16,
    k_EResultBanned                                  = 17,
    k_EResultAccountNotFound                         = 18,
    k_EResultInvalidSteamID                          = 19,
    k_EResultServiceUnavailable                      = 20,
    k_EResultNotLoggedOn                             = 21,
    k_EResultPending                                 = 22,
    k_EResultEncryptionFailure                       = 23,
    k_EResultInsufficientPrivilege                   = 24,
    k_EResultLimitExceeded                           = 25,
    k_EResultRevoked                                 = 26,
    k_EResultExpired                                 = 27,
    k_EResultAlreadyRedeemed                         = 28,
    k_EResultDuplicateRequest                        = 29,
    k_EResultAlreadyOwned                            = 30,
    k_EResultIPNotFound                              = 31,
    k_EResultPersistFailed                           = 32,
    k_EResultLockingFailed                           = 33,
    k_EResultLogonSessionReplaced                    = 34,
    k_EResultConnectFailed                           = 35,
    k_EResultHandshakeFailed                         = 36,
    k_EResultIOFailure                               = 37,
    k_EResultRemoteDisconnect                        = 38,
    k_EResultShoppingCartNotFound                    = 39,
    k_EResultBlocked                                 = 40,
    k_EResultIgnored                                 = 41,
    k_EResultNoMatch                                 = 42,
    k_EResultAccountDisabled                         = 43,
    k_EResultServiceReadOnly                         = 44,
    k_EResultAccountNotFeatured                      = 45,
    k_EResultAdministratorOK                         = 46,
    k_EResultContentVersion                          = 47,
    k_EResultTryAnotherCM                            = 48,
    k_EResultPasswordRequiredToKickSession           = 49,
    k_EResultAlreadyLoggedInElsewhere                = 50,
    k_EResultSuspended                               = 51,
    k_EResultCancelled                               = 52,
    k_EResultDataCorruption                          = 53,
    k_EResultDiskFull                                = 54,
    k_EResultRemoteCallFailed                        = 55,
    k_EResultPasswordUnset                           = 56,
    k_EResultExternalAccountUnlinked                 = 57,
    k_EResultPSNTicketInvalid                        = 58,
    k_EResultExternalAccountAlreadyLinked            = 59,
    k_EResultRemoteFileConflict                      = 60,
    k_EResultIllegalPassword                         = 61,
    k_EResultSameAsPreviousValue                     = 62,
    k_EResultAccountLogonDenied                      = 63,
    k_EResultCannotUseOldPassword                    = 64,
    k_EResultInvalidLoginAuthCode                    = 65,
    k_EResultAccountLogonDeniedNoMail                = 66,
    k_EResultHardwareNotCapableOfIPT                 = 67,
    k_EResultIPTInitError                            = 68,
    k_EResultParentalControlRestricted               = 69,
    k_EResultFacebookQueryError                      = 70,
    k_EResultExpiredLoginAuthCode                    = 71,
    k_EResultIPLoginRestrictionFailed                = 72,
    k_EResultAccountLockedDown                       = 73,
    k_EResultAccountLogonDeniedVerifiedEmailRequired = 74,
    k_EResultNoMatchingURL                           = 75,
    k_EResultBadResponse                             = 76,
    k_EResultRequirePasswordReEntry                  = 77,
    k_EResultValueOutOfRange                         = 78,
    k_EResultUnexpectedError                         = 79,
    k_EResultDisabled                                = 80,
    k_EResultInvalidCEGSubmission                    = 81,
    k_EResultRestrictedDevice                        = 82,
    k_EResultRegionLocked                            = 83,
    k_EResultRateLimitExceeded                       = 84,
    k_EResultAccountLoginDeniedNeedTwoFactor         = 85,
    k_EResultItemDeleted                             = 86,
    k_EResultAccountLoginDeniedThrottle              = 87,
    k_EResultTwoFactorCodeMismatch                   = 88,
    k_EResultTwoFactorActivationCodeMismatch         = 89,
    k_EResultAccountAssociatedToMultiplePartners     = 90,
    k_EResultNotModified                             = 91,
    k_EResultNoMobileDevice                          = 92,
    k_EResultTimeNotSynced                           = 93,
    k_EResultSmsCodeFailed                           = 94,
    k_EResultAccountLimitExceeded                    = 95,
    k_EResultAccountActivityLimitExceeded            = 96,
    k_EResultPhoneActivityLimitExceeded              = 97,
    k_EResultRefundToWallet                          = 98,
    k_EResultEmailSendFailure                        = 99,
    k_EResultNotSettled                              = 100,
    k_EResultNeedCaptcha                             = 101,
};

enum EOverlayToStoreFlag
{
    k_EOverlayToStoreFlag_None              = 0,
    k_EOverlayToStoreFlag_AddToCart         = 1,
    k_EOverlayToStoreFlag_AddToCartAndShow  = 2,
};

enum ERemoteStoragePlatform
{
    k_ERemoteStoragePlatformNone      = 0,
    k_ERemoteStoragePlatformWindows   = 1,
    k_ERemoteStoragePlatformOSX       = 2,
    k_ERemoteStoragePlatformPS3       = 4,
    k_ERemoteStoragePlatformLinux     = 8,
    k_ERemoteStoragePlatformReserved2 = 16,
    k_ERemoteStoragePlatformAll       = -1,
};

enum ERemoteStoragePublishedFileVisibility
{
    k_ERemoteStoragePublishedFileVisibilityPublic      = 0,
    k_ERemoteStoragePublishedFileVisibilityFriendsOnly = 1,
    k_ERemoteStoragePublishedFileVisibilityPrivate     = 2,
};

enum EWorkshopFileType
{
    k_EWorkshopFileTypeFirst                 = 0,
    k_EWorkshopFileTypeCommunity             = 0,
    k_EWorkshopFileTypeMicrotransaction      = 1,
    k_EWorkshopFileTypeCollection            = 2,
    k_EWorkshopFileTypeArt                   = 3,
    k_EWorkshopFileTypeVideo                 = 4,
    k_EWorkshopFileTypeScreenshot            = 5,
    k_EWorkshopFileTypeGame                  = 6,
    k_EWorkshopFileTypeSoftware              = 7,
    k_EWorkshopFileTypeConcept               = 8,
    k_EWorkshopFileTypeWebGuide              = 9,
    k_EWorkshopFileTypeIntegratedGuide       = 10,
    k_EWorkshopFileTypeMerch                 = 11,
    k_EWorkshopFileTypeControllerBinding     = 12,
    k_EWorkshopFileTypeSteamworksAccessInvite = 13,
    k_EWorkshopFileTypeSteamVideo            = 14,
    k_EWorkshopFileTypeGameManagedItem       = 15,
    k_EWorkshopFileTypeMax                   = 16,
};

enum EUGCMatchingUGCType
{
    k_EUGCMatchingUGCType_Items              = 0,
    k_EUGCMatchingUGCType_Items_Mtx          = 1,
    k_EUGCMatchingUGCType_Items_ReadyToUse   = 2,
    k_EUGCMatchingUGCType_Collections        = 3,
    k_EUGCMatchingUGCType_Artwork            = 4,
    k_EUGCMatchingUGCType_Videos             = 5,
    k_EUGCMatchingUGCType_Screenshots        = 6,
    k_EUGCMatchingUGCType_AllGuides          = 7,
    k_EUGCMatchingUGCType_WebGuides          = 8,
    k_EUGCMatchingUGCType_IntegratedGuides   = 9,
    k_EUGCMatchingUGCType_UsableInGame       = 10,
    k_EUGCMatchingUGCType_ControllerBindings = 11,
    k_EUGCMatchingUGCType_GameManagedItems   = 12,
    k_EUGCMatchingUGCType_All                = -1,
};

enum EUserUGCList
{
    k_EUserUGCList_Published     = 0,
    k_EUserUGCList_VotedOn       = 1,
    k_EUserUGCList_VotedUp       = 2,
    k_EUserUGCList_VotedDown     = 3,
    k_EUserUGCList_WillVoteLater = 4,
    k_EUserUGCList_Favorited     = 5,
    k_EUserUGCList_Subscribed    = 6,
    k_EUserUGCList_UsedOrPlayed  = 7,
    k_EUserUGCList_Followed      = 8,
};

enum EUserUGCListSortOrder
{
    k_EUserUGCListSortOrder_CreationOrderDesc    = 0,
    k_EUserUGCListSortOrder_CreationOrderAsc     = 1,
    k_EUserUGCListSortOrder_TitleAsc             = 2,
    k_EUserUGCListSortOrder_LastUpdatedDesc      = 3,
    k_EUserUGCListSortOrder_SubscriptionDateDesc = 4,
    k_EUserUGCListSortOrder_VoteScoreDesc        = 5,
    k_EUserUGCListSortOrder_ForModeration        = 6,
};

enum EUGCQuery
{
    k_EUGCQuery_RankedByVote                                  = 0,
    k_EUGCQuery_RankedByPublicationDate                       = 1,
    k_EUGCQuery_AcceptedForGameRankedByAcceptanceDate         = 2,
    k_EUGCQuery_RankedByTrend                                 = 3,
    k_EUGCQuery_FavoritedByFriendsRankedByPublicationDate     = 4,
    k_EUGCQuery_CreatedByFriendsRankedByPublicationDate       = 5,
    k_EUGCQuery_RankedByNumTimesReported                      = 6,
    k_EUGCQuery_CreatedByFollowedUsersRankedByPublicationDate = 7,
    k_EUGCQuery_NotYetRated                                   = 8,
    k_EUGCQuery_RankedByTotalVotesAsc                         = 9,
    k_EUGCQuery_RankedByVotesUp                               = 10,
    k_EUGCQuery_RankedByTextSearch                            = 11,
    k_EUGCQuery_RankedByTotalUniqueSubscriptions              = 12,
};

enum EItemUpdateStatus
{
    k_EItemUpdateStatusInvalid              = 0,
    k_EItemUpdateStatusPreparingConfig      = 1,
    k_EItemUpdateStatusPreparingContent     = 2,
    k_EItemUpdateStatusUploadingContent     = 3,
    k_EItemUpdateStatusUploadingPreviewFile = 4,
    k_EItemUpdateStatusCommittingChanges    = 5,
};

enum EItemState
{
    k_EItemStateNone            = 0,
    k_EItemStateSubscribed      = 1,
    k_EItemStateLegacyItem      = 2,
    k_EItemStateInstalled       = 4,
    k_EItemStateNeedsUpdate     = 8,
    k_EItemStateDownloading     = 16,
    k_EItemStateDownloadPending = 32,
};

enum ELeaderboardDataRequest
{
    k_ELeaderboardDataRequestGlobal           = 0,
    k_ELeaderboardDataRequestGlobalAroundUser = 1,
    k_ELeaderboardDataRequestFriends          = 2,
    k_ELeaderboardDataRequestUsers            = 3,
};

enum ELeaderboardSortMethod
{
    k_ELeaderboardSortMethodNone       = 0,
    k_ELeaderboardSortMethodAscending  = 1,
    k_ELeaderboardSortMethodDescending = 2,
};

enum ELeaderboardDisplayType
{
    k_ELeaderboardDisplayTypeNone             = 0,
    k_ELeaderboardDisplayTypeNumeric          = 1,
    k_ELeaderboardDisplayTypeTimeSeconds      = 2,
    k_ELeaderboardDisplayTypeTimeMilliSeconds = 3,
};

enum ELeaderboardUploadScoreMethod
{
    k_ELeaderboardUploadScoreMethodNone        = 0,
    k_ELeaderboardUploadScoreMethodKeepBest    = 1,
    k_ELeaderboardUploadScoreMethodForceUpdate = 2,
};

// ============================================================================
// CSteamID (steamclientpublic.h:465, sizeof == 8)
// ============================================================================

#pragma pack(push, 1)
class CSteamID
{
public:
    CSteamID()
    {
        m_steamid.m_comp.m_unAccountID       = 0;
        m_steamid.m_comp.m_EAccountType      = k_EAccountTypeInvalid;
        m_steamid.m_comp.m_EUniverse         = k_EUniverseInvalid;
        m_steamid.m_comp.m_unAccountInstance = 0;
    }

    CSteamID(uint64 ulSteamID)
    {
        SetFromUint64(ulSteamID);
    }

    void SetFromUint64(uint64 ulSteamID)
    {
        m_steamid.m_unAll64Bits = ulSteamID;
    }

    uint64 ConvertToUint64() const
    {
        return m_steamid.m_unAll64Bits;
    }

    AccountID_t GetAccountID() const
    {
        return m_steamid.m_comp.m_unAccountID;
    }

    uint32 GetUnAccountInstance() const
    {
        return m_steamid.m_comp.m_unAccountInstance;
    }

    EAccountType GetEAccountType() const
    {
        return (EAccountType)m_steamid.m_comp.m_EAccountType;
    }

    EUniverse GetEUniverse() const
    {
        return m_steamid.m_comp.m_EUniverse;
    }

private:
    union SteamID_t
    {
        struct SteamIDComponent_t
        {
            uint32       m_unAccountID       : 32;
            unsigned int m_unAccountInstance : 20;
            unsigned int m_EAccountType      : 4;
            EUniverse    m_EUniverse         : 8;
        } m_comp;

        uint64 m_unAll64Bits;
    } m_steamid;
};
#pragma pack(pop)

// ============================================================================
// Steamworks callback & call-result payload structs (4-byte packed on Linux)
// ============================================================================

#pragma pack(push, 4)

struct GameOverlayActivated_t
{
    enum { k_iCallback = 331 };
    uint8 m_bActive;
};

struct ScreenshotRequested_t
{
    enum { k_iCallback = 2302 };
};

struct SteamParamStringArray_t
{
    const char** m_ppStrings;
    int32        m_nNumStrings;
};

struct RemoteStorageFileShareResult_t
{
    enum { k_iCallback = 1307 };
    EResult     m_eResult;
    UGCHandle_t m_hFile;
    char        m_rgchFilename[260];
};

struct RemoteStoragePublishFileResult_t
{
    enum { k_iCallback = 1309 };
    EResult           m_eResult;
    PublishedFileId_t m_nPublishedFileId;
    bool              m_bUserNeedsToAcceptWorkshopLegalAgreement;
};

struct RemoteStorageSubscribePublishedFileResult_t
{
    enum { k_iCallback = 1313 };
    EResult           m_eResult;
    PublishedFileId_t m_nPublishedFileId;
};

struct RemoteStorageUnsubscribePublishedFileResult_t
{
    enum { k_iCallback = 1315 };
    EResult           m_eResult;
    PublishedFileId_t m_nPublishedFileId;
};

struct RemoteStorageDownloadUGCResult_t
{
    enum { k_iCallback = 1317 };
    EResult     m_eResult;
    UGCHandle_t m_hFile;
    AppId_t     m_nAppID;
    int32       m_nSizeInBytes;
    char        m_pchFileName[260];
    uint64      m_ulSteamIDOwner;
};

struct RemoteStoragePublishedFileSubscribed_t
{
    enum { k_iCallback = 1321 };
    PublishedFileId_t m_nPublishedFileId;
    AppId_t           m_nAppID;
};

struct RemoteStoragePublishedFileUnsubscribed_t
{
    enum { k_iCallback = 1322 };
    PublishedFileId_t m_nPublishedFileId;
    AppId_t           m_nAppID;
};

struct SteamUGCDetails_t
{
    PublishedFileId_t                     m_nPublishedFileId;
    EResult                               m_eResult;
    EWorkshopFileType                     m_eFileType;
    AppId_t                               m_nCreatorAppID;
    AppId_t                               m_nConsumerAppID;
    char                                  m_rgchTitle[129];
    char                                  m_rgchDescription[8000];
    uint64                                m_ulSteamIDOwner;
    uint32                                m_rtimeCreated;
    uint32                                m_rtimeUpdated;
    uint32                                m_rtimeAddedToUserList;
    ERemoteStoragePublishedFileVisibility m_eVisibility;
    bool                                  m_bBanned;
    bool                                  m_bAcceptedForUse;
    bool                                  m_bTagsTruncated;
    char                                  m_rgchTags[1025];
    UGCHandle_t                           m_hFile;
    UGCHandle_t                           m_hPreviewFile;
    char                                  m_pchFileName[260];
    int32                                 m_nFileSize;
    int32                                 m_nPreviewFileSize;
    char                                  m_rgchURL[256];
    uint32                                m_unVotesUp;
    uint32                                m_unVotesDown;
    float                                 m_flScore;
    uint32                                m_unNumChildren;
};

struct SteamUGCQueryCompleted_t
{
    enum { k_iCallback = 3401 };
    UGCQueryHandle_t m_handle;
    EResult          m_eResult;
    uint32           m_unNumResultsReturned;
    uint32           m_unTotalMatchingResults;
    bool             m_bCachedData;
};

struct SteamUGCRequestUGCDetailsResult_t
{
    enum { k_iCallback = 3402 };
    SteamUGCDetails_t m_details;
    bool              m_bCachedData;
};

struct CreateItemResult_t
{
    enum { k_iCallback = 3403 };
    EResult           m_eResult;
    PublishedFileId_t m_nPublishedFileId;
    bool              m_bUserNeedsToAcceptWorkshopLegalAgreement;
};

struct SubmitItemUpdateResult_t
{
    enum { k_iCallback = 3404 };
    EResult m_eResult;
    bool    m_bUserNeedsToAcceptWorkshopLegalAgreement;
};

struct ItemInstalled_t
{
    enum { k_iCallback = 3405 };
    AppId_t           m_unAppID;
    PublishedFileId_t m_nPublishedFileId;
};

struct LeaderboardEntry_t
{
    CSteamID    m_steamIDUser;
    int32       m_nGlobalRank;
    int32       m_nScore;
    int32       m_cDetails;
    UGCHandle_t m_hUGC;
};

struct UserStatsReceived_t
{
    enum { k_iCallback = 1101 };
    uint64   m_nGameID;
    EResult  m_eResult;
    CSteamID m_steamIDUser;
};

struct UserStatsStored_t
{
    enum { k_iCallback = 1102 };
    uint64  m_nGameID;
    EResult m_eResult;
};

struct UserAchievementStored_t
{
    enum { k_iCallback = 1103 };
    uint64 m_nGameID;
    bool   m_bGroupAchievement;
    char   m_rgchAchievementName[128];
    uint32 m_nCurProgress;
    uint32 m_nMaxProgress;
};

struct LeaderboardFindResult_t
{
    enum { k_iCallback = 1104 };
    SteamLeaderboard_t m_hSteamLeaderboard;
    uint8              m_bLeaderboardFound;
};

struct LeaderboardScoresDownloaded_t
{
    enum { k_iCallback = 1105 };
    SteamLeaderboard_t        m_hSteamLeaderboard;
    SteamLeaderboardEntries_t m_hSteamLeaderboardEntries;
    int                       m_cEntryCount;
};

struct LeaderboardScoreUploaded_t
{
    enum { k_iCallback = 1106 };
    uint8              m_bSuccess;
    SteamLeaderboard_t m_hSteamLeaderboard;
    int32              m_nScore;
    uint8              m_bScoreChanged;
    int32              m_nGlobalRankNew;
    int32              m_nGlobalRankPrevious;
};

#pragma pack(pop)

// ============================================================================
// Callback & CallResult dispatch infrastructure (steam_api.h:192-360)
// Dispatches through YoYo's dynamically loaded g_pSteamAPI_* function pointers.
// ============================================================================

class CCallbackBase
{
public:
    CCallbackBase()
    {
        m_nCallbackFlags = 0;
        m_iCallback      = 0;
    }

    virtual void Run(void* pvParam) = 0;
    virtual void Run(void* pvParam, bool bIOFailure, SteamAPICall_t hSteamAPICall) = 0;
    int GetICallback() { return m_iCallback; }
    virtual int GetCallbackSizeBytes() = 0;

protected:
    enum { k_ECallbackFlagsRegistered = 0x01, k_ECallbackFlagsGameServer = 0x02 };

    uint8 m_nCallbackFlags;
    int   m_iCallback;

    friend class CCallbackMgr;

private:
    CCallbackBase(const CCallbackBase&);
    CCallbackBase& operator=(const CCallbackBase&);
};

template<int sizeof_P>
class CCallbackImpl : protected CCallbackBase
{
public:
    ~CCallbackImpl()
    {
        if (m_nCallbackFlags & k_ECallbackFlagsRegistered)
        {
            g_pSteamAPI_UnregisterCallback(this);
        }
    }

    void SetGameserverFlag() { m_nCallbackFlags |= k_ECallbackFlagsGameServer; }

protected:
    virtual void Run(void* pvParam) = 0;
    virtual void Run(void* pvParam, bool /*bIOFailure*/, SteamAPICall_t /*hSteamAPICall*/) { Run(pvParam); }
    virtual int  GetCallbackSizeBytes() { return sizeof_P; }
};

template<class T, class P>
class CCallResult : private CCallbackBase
{
public:
    typedef void (T::*func_t)(P*, bool);

    CCallResult()
    {
        m_hAPICall  = k_uAPICallInvalid;
        m_pObj      = NULL;
        m_Func      = NULL;
        m_iCallback = P::k_iCallback;
    }

    void Set(SteamAPICall_t hAPICall, T* p, func_t func)
    {
        if (m_hAPICall)
        {
            g_pSteamAPI_UnregisterCallResult(this, m_hAPICall);
        }

        m_hAPICall = hAPICall;
        m_pObj     = p;
        m_Func     = func;

        if (hAPICall)
        {
            g_pSteamAPI_RegisterCallResult(this, hAPICall);
        }
    }

    bool IsActive() const
    {
        return (m_hAPICall != k_uAPICallInvalid);
    }

    void Cancel()
    {
        if (m_hAPICall != k_uAPICallInvalid)
        {
            g_pSteamAPI_UnregisterCallResult(this, m_hAPICall);
            m_hAPICall = k_uAPICallInvalid;
        }
    }

    ~CCallResult()
    {
        Cancel();
    }

    void SetGameserverFlag() { m_nCallbackFlags |= k_ECallbackFlagsGameServer; }

private:
    virtual void Run(void* pvParam)
    {
        m_hAPICall = k_uAPICallInvalid;
        (m_pObj->*m_Func)((P*)pvParam, false);
    }

    virtual void Run(void* pvParam, bool bIOFailure, SteamAPICall_t hSteamAPICall)
    {
        if (hSteamAPICall == m_hAPICall)
        {
            m_hAPICall = k_uAPICallInvalid;
            (m_pObj->*m_Func)((P*)pvParam, bIOFailure);
        }
    }

    virtual int GetCallbackSizeBytes()
    {
        return sizeof(P);
    }

    SteamAPICall_t m_hAPICall;
    T*             m_pObj;
    func_t         m_Func;
};

template<class T, class P, bool bGameserver = false>
class CCallback : public CCallbackImpl<sizeof(P)>
{
public:
    typedef void (T::*func_t)(P*);

    CCallback(T* pObj, func_t func)
        : m_pObj(NULL)
        , m_Func(NULL)
    {
        if (bGameserver)
        {
            this->SetGameserverFlag();
        }
        Register(pObj, func);
    }

    void Register(T* pObj, func_t func)
    {
        if (!pObj || !func)
        {
            return;
        }

        if (this->m_nCallbackFlags & CCallbackBase::k_ECallbackFlagsRegistered)
        {
            Unregister();
        }

        m_pObj = pObj;
        m_Func = func;
        g_pSteamAPI_RegisterCallback(this, P::k_iCallback);
    }

    void Unregister()
    {
        g_pSteamAPI_UnregisterCallback(this);
    }

protected:
    virtual void Run(void* pvParam)
    {
        (m_pObj->*m_Func)((P*)pvParam);
    }

    T*     m_pObj;
    func_t m_Func;
};

#define STEAM_CALLBACK(thisclass, func, paramtype, var) \
    CCallback<thisclass, paramtype, false> var; \
    void func(paramtype* pParam)

// ============================================================================
// Abstract Steamworks v1.35a interface vtables
// Every virtual method slot index is verified against ELF indirect call offsets.
// ============================================================================

class ISteamUser;
class ISteamFriends;
class ISteamUtils;
class ISteamMatchmaking;
class ISteamMatchmakingServers;
class ISteamUserStats;
class ISteamApps;
class ISteamNetworking;
class ISteamRemoteStorage;
class ISteamScreenshots;
class ISteamHTTP;
class ISteamUnifiedMessages;
class ISteamController;
class ISteamUGC;
class ISteamAppList;
class ISteamMusic;
class ISteamMusicRemote;
class ISteamHTMLSurface;
class ISteamInventory;
class ISteamVideo;
class ISteamGameServer;
class ISteamGameServerStats;

class ISteamClient
{
public:
    virtual HSteamPipe                CreateSteamPipe() = 0;
    virtual bool                      BReleaseSteamPipe(HSteamPipe hSteamPipe) = 0;
    virtual HSteamUser                ConnectToGlobalUser(HSteamPipe hSteamPipe) = 0;
    virtual HSteamUser                CreateLocalUser(HSteamPipe* phSteamPipe, EAccountType eAccountType) = 0;
    virtual void                      ReleaseUser(HSteamPipe hSteamPipe, HSteamUser hUser) = 0;
    virtual ISteamUser*               GetISteamUser(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamGameServer*         GetISteamGameServer(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual void                      SetLocalIPBinding(uint32 unIP, uint16 usPort) = 0;
    virtual ISteamFriends*            GetISteamFriends(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamUtils*              GetISteamUtils(HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamMatchmaking*        GetISteamMatchmaking(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamMatchmakingServers* GetISteamMatchmakingServers(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual void*                     GetISteamGenericInterface(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamUserStats*          GetISteamUserStats(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamGameServerStats*    GetISteamGameServerStats(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamApps*               GetISteamApps(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamNetworking*         GetISteamNetworking(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamRemoteStorage*      GetISteamRemoteStorage(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamScreenshots*        GetISteamScreenshots(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual void                      RunFrame() = 0;
    virtual uint32                    GetIPCCallCount() = 0;
    virtual void                      SetWarningMessageHook(SteamAPIWarningMessageHook_t pFunction) = 0;
    virtual bool                      BShutdownIfAllPipesClosed() = 0;
    virtual ISteamHTTP*               GetISteamHTTP(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamUnifiedMessages*    GetISteamUnifiedMessages(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamController*         GetISteamController(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamUGC*                GetISteamUGC(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamAppList*            GetISteamAppList(HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamMusic*              GetISteamMusic(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamMusicRemote*        GetISteamMusicRemote(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamHTMLSurface*        GetISteamHTMLSurface(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual void                      _Reserved_31() = 0;
    virtual void                      _Reserved_32() = 0;
    virtual void                      _Reserved_33() = 0;
    virtual ISteamInventory*          GetISteamInventory(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
    virtual ISteamVideo*              GetISteamVideo(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char* pchVersion) = 0;
};

class ISteamUser
{
public:
    virtual HSteamUser GetHSteamUser() = 0;
    virtual bool       BLoggedOn() = 0;
    virtual CSteamID   GetSteamID() = 0;
};

class ISteamApps
{
public:
    virtual bool        BIsSubscribed() = 0;
    virtual bool        BIsLowViolence() = 0;
    virtual bool        BIsCybercafe() = 0;
    virtual bool        BIsVACBanned() = 0;
    virtual const char* GetCurrentGameLanguage() = 0;
    virtual const char* GetAvailableGameLanguages() = 0;
    virtual bool        BIsSubscribedApp(AppId_t appID) = 0;
    virtual bool        BIsDlcInstalled(AppId_t appID) = 0;
};

class ISteamUtils
{
public:
    virtual void   _Slot0() = 0;
    virtual void   _Slot1() = 0;
    virtual void   _Slot2() = 0;
    virtual void   _Slot3() = 0;
    virtual void   _Slot4() = 0;
    virtual void   _Slot5() = 0;
    virtual void   _Slot6() = 0;
    virtual void   _Slot7() = 0;
    virtual void   _Slot8() = 0;
    virtual uint32 GetAppID() = 0;
    virtual void   _Slot10() = 0;
    virtual void   _Slot11() = 0;
    virtual void   _Slot12() = 0;
    virtual void   _Slot13() = 0;
    virtual void   _Slot14() = 0;
    virtual void   _Slot15() = 0;
    virtual void   _Slot16() = 0;
    virtual bool   IsOverlayEnabled() = 0;
};

class ISteamFriends
{
public:
    virtual const char* GetPersonaName() = 0;
    virtual void        _Slot1() = 0;
    virtual void        _Slot2() = 0;
    virtual void        _Slot3() = 0;
    virtual void        _Slot4() = 0;
    virtual void        _Slot5() = 0;
    virtual void        _Slot6() = 0;
    virtual const char* GetFriendPersonaName(CSteamID steamIDFriend) = 0;
    virtual void        _Slot8() = 0;
    virtual void        _Slot9() = 0;
    virtual void        _Slot10() = 0;
    virtual void        _Slot11() = 0;
    virtual void        _Slot12() = 0;
    virtual void        _Slot13() = 0;
    virtual void        _Slot14() = 0;
    virtual void        _Slot15() = 0;
    virtual void        _Slot16() = 0;
    virtual void        _Slot17() = 0;
    virtual void        _Slot18() = 0;
    virtual void        _Slot19() = 0;
    virtual void        _Slot20() = 0;
    virtual void        _Slot21() = 0;
    virtual void        _Slot22() = 0;
    virtual void        _Slot23() = 0;
    virtual void        _Slot24() = 0;
    virtual void        _Slot25() = 0;
    virtual void        _Slot26() = 0;
    virtual void        _Slot27() = 0;
    virtual void        ActivateGameOverlay(const char* pchDialog) = 0;
    virtual void        ActivateGameOverlayToUser(const char* pchDialog, CSteamID steamID) = 0;
    virtual void        ActivateGameOverlayToWebPage(const char* pchURL) = 0;
    virtual void        ActivateGameOverlayToStore(AppId_t nAppID, EOverlayToStoreFlag eFlag) = 0;
    virtual void        _Slot32() = 0;
    virtual void        _Slot33() = 0;
    virtual void        _Slot34() = 0;
    virtual void        _Slot35() = 0;
    virtual void        _Slot36() = 0;
    virtual bool        RequestUserInformation(CSteamID steamIDUser, bool bRequireNameOnly) = 0;
};

class ISteamScreenshots
{
public:
    virtual void             _Slot0() = 0;
    virtual ScreenshotHandle AddScreenshotToLibrary(const char* pchFilename, const char* pchThumbnailFilename, int nWidth, int nHeight) = 0;
    virtual void             _Slot2() = 0;
    virtual void             HookScreenshots(bool bHook) = 0;
};

class ISteamRemoteStorage
{
public:
    virtual bool           FileWrite(const char* pchFile, const void* pvData, int32 cubData) = 0;
    virtual int32          FileRead(const char* pchFile, void* pvData, int32 cubDataToRead) = 0;
    virtual void           _Slot2() = 0;
    virtual void           _Slot3() = 0;
    virtual void           _Slot4() = 0;
    virtual bool           FileForget(const char* pchFile) = 0;
    virtual bool           FileDelete(const char* pchFile) = 0;
    virtual SteamAPICall_t FileShare(const char* pchFile) = 0;
    virtual bool           SetSyncPlatforms(const char* pchFile, ERemoteStoragePlatform eRemoteStoragePlatform) = 0;
    virtual void           _Slot9() = 0;
    virtual void           _Slot10() = 0;
    virtual void           _Slot11() = 0;
    virtual void           _Slot12() = 0;
    virtual bool           FileExists(const char* pchFile) = 0;
    virtual bool           FilePersisted(const char* pchFile) = 0;
    virtual int32          GetFileSize(const char* pchFile) = 0;
    virtual void           _Slot16() = 0;
    virtual void           _Slot17() = 0;
    virtual void           _Slot18() = 0;
    virtual void           _Slot19() = 0;
    virtual bool           GetQuota(int32* pnTotalBytes, int32* pnAvailableBytes) = 0;
    virtual bool           IsCloudEnabledForAccount() = 0;
    virtual bool           IsCloudEnabledForApp() = 0;
    virtual void           _Slot23() = 0;
    virtual void           _Slot24() = 0;
    virtual void           _Slot25() = 0;
    virtual void           _Slot26() = 0;
    virtual void           _Slot27() = 0;
    virtual void           _Slot28() = 0;
    virtual void           _Slot29() = 0;
    virtual SteamAPICall_t PublishWorkshopFile(const char* pchFile, const char* pchPreviewFile, AppId_t nConsumerAppId, const char* pchTitle, const char* pchDescription, ERemoteStoragePublishedFileVisibility eVisibility, SteamParamStringArray_t* pTags, EWorkshopFileType eWorkshopFileType) = 0;
    virtual void           _Slot31() = 0;
    virtual void           _Slot32() = 0;
    virtual void           _Slot33() = 0;
    virtual void           _Slot34() = 0;
    virtual void           _Slot35() = 0;
    virtual void           _Slot36() = 0;
    virtual void           _Slot37() = 0;
    virtual void           _Slot38() = 0;
    virtual void           _Slot39() = 0;
    virtual void           _Slot40() = 0;
    virtual void           _Slot41() = 0;
    virtual void           _Slot42() = 0;
    virtual void           _Slot43() = 0;
    virtual void           _Slot44() = 0;
    virtual void           _Slot45() = 0;
    virtual void           _Slot46() = 0;
    virtual void           _Slot47() = 0;
    virtual void           _Slot48() = 0;
    virtual void           _Slot49() = 0;
    virtual void           _Slot50() = 0;
    virtual void           _Slot51() = 0;
    virtual void           _Slot52() = 0;
    virtual void           _Slot53() = 0;
    virtual SteamAPICall_t UGCDownloadToLocation(UGCHandle_t hContent, const char* pchLocation, uint32 unPriority) = 0;
};

class ISteamUserStats
{
public:
    virtual bool           RequestCurrentStats() = 0;
    virtual bool           GetStat(const char* pchName, int32* pData) = 0;
    virtual bool           GetStat(const char* pchName, float* pData) = 0;
    virtual bool           SetStat(const char* pchName, int32 nData) = 0;
    virtual bool           SetStat(const char* pchName, float fData) = 0;
    virtual bool           UpdateAvgRateStat(const char* pchName, float flCountThisSession, double dSessionLength) = 0;
    virtual bool           GetAchievement(const char* pchName, bool* pbAchieved) = 0;
    virtual bool           SetAchievement(const char* pchName) = 0;
    virtual bool           ClearAchievement(const char* pchName) = 0;
    virtual void           _Slot9() = 0;
    virtual bool           StoreStats() = 0;
    virtual void           _Slot11() = 0;
    virtual void           _Slot12() = 0;
    virtual void           _Slot13() = 0;
    virtual void           _Slot14() = 0;
    virtual void           _Slot15() = 0;
    virtual void           _Slot16() = 0;
    virtual void           _Slot17() = 0;
    virtual void           _Slot18() = 0;
    virtual void           _Slot19() = 0;
    virtual void           _Slot20() = 0;
    virtual bool           ResetAllStats(bool bAchievementsToo) = 0;
    virtual SteamAPICall_t FindOrCreateLeaderboard(const char* pchLeaderboardName, ELeaderboardSortMethod eLeaderboardSortMethod, ELeaderboardDisplayType eLeaderboardDisplayType) = 0;
    virtual SteamAPICall_t FindLeaderboard(const char* pchLeaderboardName) = 0;
    virtual const char*    GetLeaderboardName(SteamLeaderboard_t hSteamLeaderboard) = 0;
    virtual void           _Slot25() = 0;
    virtual void           _Slot26() = 0;
    virtual void           _Slot27() = 0;
    virtual SteamAPICall_t DownloadLeaderboardEntries(SteamLeaderboard_t hSteamLeaderboard, ELeaderboardDataRequest eLeaderboardDataRequest, int nRangeStart, int nRangeEnd) = 0;
    virtual void           _Slot29() = 0;
    virtual bool           GetDownloadedLeaderboardEntry(SteamLeaderboardEntries_t hSteamLeaderboardEntries, int index, LeaderboardEntry_t* pLeaderboardEntry, int32* pDetails, int cDetailsMax) = 0;
    virtual SteamAPICall_t UploadLeaderboardScore(SteamLeaderboard_t hSteamLeaderboard, ELeaderboardUploadScoreMethod eLeaderboardUploadScoreMethod, int32 nScore, const int32* pScoreDetails, int cScoreDetailsCount) = 0;
};

class ISteamUGC
{
public:
    virtual UGCQueryHandle_t  CreateQueryUserUGCRequest(AccountID_t unAccountID, EUserUGCList eListType, EUGCMatchingUGCType eMatchingUGCType, EUserUGCListSortOrder eSortOrder, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage) = 0;
    virtual UGCQueryHandle_t  CreateQueryAllUGCRequest(EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage) = 0;
    virtual void              _Slot2() = 0;
    virtual SteamAPICall_t    SendQueryUGCRequest(UGCQueryHandle_t handle) = 0;
    virtual bool              GetQueryUGCResult(UGCQueryHandle_t handle, uint32 index, SteamUGCDetails_t* pDetails) = 0;
    virtual void              _Slot5() = 0;
    virtual void              _Slot6() = 0;
    virtual void              _Slot7() = 0;
    virtual void              _Slot8() = 0;
    virtual void              _Slot9() = 0;
    virtual void              _Slot10() = 0;
    virtual void              _Slot11() = 0;
    virtual void              _Slot12() = 0;
    virtual bool              ReleaseQueryUGCRequest(UGCQueryHandle_t handle) = 0;
    virtual bool              AddRequiredTag(UGCQueryHandle_t handle, const char* pTagName) = 0;
    virtual bool              AddExcludedTag(UGCQueryHandle_t handle, const char* pTagName) = 0;
    virtual void              _Slot16() = 0;
    virtual bool              SetReturnLongDescription(UGCQueryHandle_t handle, bool bReturnLongDescription) = 0;
    virtual void              _Slot18() = 0;
    virtual void              _Slot19() = 0;
    virtual void              _Slot20() = 0;
    virtual bool              SetReturnTotalOnly(UGCQueryHandle_t handle, bool bReturnTotalOnly) = 0;
    virtual void              _Slot22() = 0;
    virtual bool              SetAllowCachedResponse(UGCQueryHandle_t handle, uint32 unMaxAgeSeconds) = 0;
    virtual bool              SetCloudFileNameFilter(UGCQueryHandle_t handle, const char* pMatchCloudFileName) = 0;
    virtual bool              SetMatchAnyTag(UGCQueryHandle_t handle, bool bMatchAnyTag) = 0;
    virtual bool              SetSearchText(UGCQueryHandle_t handle, const char* pSearchText) = 0;
    virtual bool              SetRankedByTrendDays(UGCQueryHandle_t handle, uint32 unDays) = 0;
    virtual void              _Slot28() = 0;
    virtual SteamAPICall_t    RequestUGCDetails(PublishedFileId_t nPublishedFileID, uint32 unMaxAgeSeconds) = 0;
    virtual SteamAPICall_t    CreateItem(AppId_t nConsumerAppId, EWorkshopFileType eFileType) = 0;
    virtual UGCUpdateHandle_t StartItemUpdate(AppId_t nConsumerAppId, PublishedFileId_t nPublishedFileID) = 0;
    virtual bool              SetItemTitle(UGCUpdateHandle_t handle, const char* pchTitle) = 0;
    virtual bool              SetItemDescription(UGCUpdateHandle_t handle, const char* pchDescription) = 0;
    virtual void              _Slot34() = 0;
    virtual void              _Slot35() = 0;
    virtual bool              SetItemVisibility(UGCUpdateHandle_t handle, ERemoteStoragePublishedFileVisibility eVisibility) = 0;
    virtual bool              SetItemTags(UGCUpdateHandle_t updateHandle, const SteamParamStringArray_t* pTags) = 0;
    virtual bool              SetItemContent(UGCUpdateHandle_t handle, const char* pszContentFolder) = 0;
    virtual bool              SetItemPreview(UGCUpdateHandle_t handle, const char* pszPreviewFile) = 0;
    virtual void              _Slot40() = 0;
    virtual void              _Slot41() = 0;
    virtual SteamAPICall_t    SubmitItemUpdate(UGCUpdateHandle_t handle, const char* pchChangeNote) = 0;
    virtual EItemUpdateStatus GetItemUpdateProgress(UGCUpdateHandle_t handle, uint64* punBytesProcessed, uint64* punBytesTotal) = 0;
    virtual void              _Slot44() = 0;
    virtual void              _Slot45() = 0;
    virtual void              _Slot46() = 0;
    virtual void              _Slot47() = 0;
    virtual SteamAPICall_t    SubscribeItem(PublishedFileId_t nPublishedFileID) = 0;
    virtual SteamAPICall_t    UnsubscribeItem(PublishedFileId_t nPublishedFileID) = 0;
    virtual uint32            GetNumSubscribedItems() = 0;
    virtual uint32            GetSubscribedItems(PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries) = 0;
    virtual uint32            GetItemState(PublishedFileId_t nPublishedFileID) = 0;
    virtual bool              GetItemInstallInfo(PublishedFileId_t nPublishedFileID, uint64* punSizeOnDisk, char* pchFolder, uint32 cchFolderSize, uint32* punTimeStamp) = 0;
    virtual bool              GetItemDownloadInfo(PublishedFileId_t nPublishedFileID, uint64* punBytesDownloaded, uint64* punBytesTotal) = 0;
};

// ============================================================================
// CSteamAPIContext (steam_api.h:442, sizeof == 80 / 0x50)
// ============================================================================

class CSteamAPIContext
{
public:
    CSteamAPIContext() { Clear(); }

    void Clear()
    {
        memset(this, 0, sizeof(*this));
    }

    inline bool Init();

    ISteamUser*               SteamUser()               { return m_pSteamUser; }
    ISteamFriends*            SteamFriends()            { return m_pSteamFriends; }
    ISteamUtils*              SteamUtils()              { return m_pSteamUtils; }
    ISteamMatchmaking*        SteamMatchmaking()        { return m_pSteamMatchmaking; }
    ISteamUserStats*          SteamUserStats()          { return m_pSteamUserStats; }
    ISteamApps*               SteamApps()               { return m_pSteamApps; }
    ISteamMatchmakingServers* SteamMatchmakingServers() { return m_pSteamMatchmakingServers; }
    ISteamNetworking*         SteamNetworking()         { return m_pSteamNetworking; }
    ISteamRemoteStorage*      SteamRemoteStorage()      { return m_pSteamRemoteStorage; }
    ISteamScreenshots*        SteamScreenshots()        { return m_pSteamScreenshots; }
    ISteamHTTP*               SteamHTTP()               { return m_pSteamHTTP; }
    ISteamUnifiedMessages*    SteamUnifiedMessages()    { return m_pSteamUnifiedMessages; }
    ISteamController*         SteamController()         { return m_pController; }
    ISteamUGC*                SteamUGC()                { return m_pSteamUGC; }
    ISteamAppList*            SteamAppList()            { return m_pSteamAppList; }
    ISteamMusic*              SteamMusic()              { return m_pSteamMusic; }
    ISteamMusicRemote*        SteamMusicRemote()        { return m_pSteamMusicRemote; }
    ISteamHTMLSurface*        SteamHTMLSurface()        { return m_pSteamHTMLSurface; }
    ISteamInventory*          SteamInventory()          { return m_pSteamInventory; }
    ISteamVideo*              SteamVideo()              { return m_pSteamVideo; }

    ISteamUser*               m_pSteamUser;
    ISteamFriends*            m_pSteamFriends;
    ISteamUtils*              m_pSteamUtils;
    ISteamMatchmaking*        m_pSteamMatchmaking;
    ISteamUserStats*          m_pSteamUserStats;
    ISteamApps*               m_pSteamApps;
    ISteamMatchmakingServers* m_pSteamMatchmakingServers;
    ISteamNetworking*         m_pSteamNetworking;
    ISteamRemoteStorage*      m_pSteamRemoteStorage;
    ISteamScreenshots*        m_pSteamScreenshots;
    ISteamHTTP*               m_pSteamHTTP;
    ISteamUnifiedMessages*    m_pSteamUnifiedMessages;
    ISteamController*         m_pController;
    ISteamUGC*                m_pSteamUGC;
    ISteamAppList*            m_pSteamAppList;
    ISteamMusic*              m_pSteamMusic;
    ISteamMusicRemote*        m_pSteamMusicRemote;
    ISteamHTMLSurface*        m_pSteamHTMLSurface;
    ISteamInventory*          m_pSteamInventory;
    ISteamVideo*              m_pSteamVideo;
};

inline bool CSteamAPIContext::Init()
{
    if (!g_pSteamClient())
        return false;

    HSteamUser hSteamUser = g_pSteamAPI_GetHSteamUser();
    HSteamPipe hSteamPipe = g_pSteamAPI_GetHSteamPipe();

    m_pSteamUser = g_pSteamClient()->GetISteamUser(hSteamUser, hSteamPipe, "SteamUser018");
    if (!m_pSteamUser)
        return false;

    m_pSteamFriends = g_pSteamClient()->GetISteamFriends(hSteamUser, hSteamPipe, "SteamFriends015");
    if (!m_pSteamFriends)
        return false;

    m_pSteamUtils = g_pSteamClient()->GetISteamUtils(hSteamPipe, "SteamUtils007");
    if (!m_pSteamUtils)
        return false;

    m_pSteamMatchmaking = g_pSteamClient()->GetISteamMatchmaking(hSteamUser, hSteamPipe, "SteamMatchMaking009");
    if (!m_pSteamMatchmaking)
        return false;

    m_pSteamMatchmakingServers = g_pSteamClient()->GetISteamMatchmakingServers(hSteamUser, hSteamPipe, "SteamMatchMakingServers002");
    if (!m_pSteamMatchmakingServers)
        return false;

    m_pSteamUserStats = g_pSteamClient()->GetISteamUserStats(hSteamUser, hSteamPipe, "STEAMUSERSTATS_INTERFACE_VERSION011");
    if (!m_pSteamUserStats)
        return false;

    m_pSteamApps = g_pSteamClient()->GetISteamApps(hSteamUser, hSteamPipe, "STEAMAPPS_INTERFACE_VERSION007");
    if (!m_pSteamApps)
        return false;

    m_pSteamNetworking = g_pSteamClient()->GetISteamNetworking(hSteamUser, hSteamPipe, "SteamNetworking005");
    if (!m_pSteamNetworking)
        return false;

    m_pSteamRemoteStorage = g_pSteamClient()->GetISteamRemoteStorage(hSteamUser, hSteamPipe, "STEAMREMOTESTORAGE_INTERFACE_VERSION013");
    if (!m_pSteamRemoteStorage)
        return false;

    m_pSteamScreenshots = g_pSteamClient()->GetISteamScreenshots(hSteamUser, hSteamPipe, "STEAMSCREENSHOTS_INTERFACE_VERSION002");
    if (!m_pSteamScreenshots)
        return false;

    m_pSteamHTTP = g_pSteamClient()->GetISteamHTTP(hSteamUser, hSteamPipe, "STEAMHTTP_INTERFACE_VERSION002");
    if (!m_pSteamHTTP)
        return false;

    m_pSteamUnifiedMessages = g_pSteamClient()->GetISteamUnifiedMessages(hSteamUser, hSteamPipe, "STEAMUNIFIEDMESSAGES_INTERFACE_VERSION001");
    if (!m_pSteamUnifiedMessages)
        return false;

    m_pController = g_pSteamClient()->GetISteamController(hSteamUser, hSteamPipe, "SteamController003");
    if (!m_pController)
        return false;

    m_pSteamUGC = g_pSteamClient()->GetISteamUGC(hSteamUser, hSteamPipe, "STEAMUGC_INTERFACE_VERSION007");
    if (!m_pSteamUGC)
        return false;

    m_pSteamAppList = g_pSteamClient()->GetISteamAppList(hSteamUser, hSteamPipe, "STEAMAPPLIST_INTERFACE_VERSION001");
    if (!m_pSteamAppList)
        return false;

    m_pSteamMusic = g_pSteamClient()->GetISteamMusic(hSteamUser, hSteamPipe, "STEAMMUSIC_INTERFACE_VERSION001");
    if (!m_pSteamMusic)
        return false;

    m_pSteamMusicRemote = g_pSteamClient()->GetISteamMusicRemote(hSteamUser, hSteamPipe, "STEAMMUSICREMOTE_INTERFACE_VERSION001");
    if (!m_pSteamMusicRemote)
        return false;

    m_pSteamHTMLSurface = g_pSteamClient()->GetISteamHTMLSurface(hSteamUser, hSteamPipe, "STEAMHTMLSURFACE_INTERFACE_VERSION_003");
    if (!m_pSteamHTMLSurface)
        return false;

    m_pSteamInventory = g_pSteamClient()->GetISteamInventory(hSteamUser, hSteamPipe, "STEAMINVENTORY_INTERFACE_V001");
    if (!m_pSteamInventory)
        return false;

    m_pSteamVideo = g_pSteamClient()->GetISteamVideo(hSteamUser, hSteamPipe, "STEAMVIDEO_INTERFACE_V001");
    if (!m_pSteamVideo)
        return false;

    return true;
}

inline ISteamUser*          SteamUser()          { return g_SteamContext->SteamUser(); }
inline ISteamFriends*       SteamFriends()       { return g_SteamContext->SteamFriends(); }
inline ISteamUtils*         SteamUtils()         { return g_SteamContext->SteamUtils(); }
inline ISteamApps*          SteamApps()          { return g_SteamContext->SteamApps(); }
inline ISteamUserStats*     SteamUserStats()     { return g_SteamContext->SteamUserStats(); }
inline ISteamRemoteStorage* SteamRemoteStorage() { return g_SteamContext->SteamRemoteStorage(); }
inline ISteamScreenshots*   SteamScreenshots()   { return g_SteamContext->SteamScreenshots(); }
inline ISteamUGC*           SteamUGC()           { return g_SteamContext->SteamUGC(); }
inline ISteamClient*        SteamClient()        { return g_pSteamClient(); }

#endif // __has_include("Steamworks/public/steam/steam_api.h")

// ============================================================================
// Cross-TU Runner Steam globals & lifecycle hooks
// ============================================================================

extern const char* g_pSteamErrorMsg;
extern bool        g_bUseSteam;
extern bool        g_bSteamReleaseMode;
extern bool        g_bSteamExit;

bool   LoadSteamLib();
void   UnloadSteamLib();

bool   Steam_IsInitialised();
void   Steam_Init();
void   Steam_Process();
void   Steam_Shutdown();
bool   Check_Steam_Restart();
void   MacAppSteamInit(const char* pSteamId);

void   Steam_UserStats_Init();
void   Steam_UserStats_Process();
void   Steam_UserStats_Shutdown();

void   Steam_RemoteStorage_Init();
void   Steam_RemoteStorage_Shutdown();

void   Steam_Screenshots_Init();
void   Steam_Screenshots_Shutdown();

void   Steam_Friends_Init();
void   Steam_Friends_Shutdown();

void   Steam_UGC_Init();
void   Steam_UGC_Shutdown();

uint64 Steam_User_GetSteamID();

// ============================================================================
// C-linkage DS map/list helper API (defined in Function_Data_Structures.cpp)
// ============================================================================

extern "C"
{
    void dsMapClear(int _dsMap);
    int  dsMapCreate();
    void dsMapAddInt(int _dsMap, char* _key, int _value);
    void dsMapAddDouble(int _dsMap, char* _key, double _value);
    void dsMapAddInt64(int _dsMap, char* _key, int64 _value);
    void dsMapAddString(int _dsMap, char* _key, char* _value);
    void dsMapAddList(int _dsMap, char* _key, int _listIndex);
    int  dsListCreate();
    void dsListClear(int _dsList);
    void dsListAddInt64(int _dsList, int64 _value);
    void dsListAddMap(int _dsList, int _mapIndex);
}

#endif // __STEAM_INTERNAL_H__
