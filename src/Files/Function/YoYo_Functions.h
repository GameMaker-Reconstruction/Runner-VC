#ifndef __YOYO_FUNCTIONS_H__
#define __YOYO_FUNCTIONS_H__

// ============================================================================
// Files/Function/YoYo_Functions.h
// Platform identifiers, achievement/leaderboard/analytics/cloud structures
// and enumerations, IAP dynamic arrays, and YoYo runtime function prototypes.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

class CIAPProduct;
class CIAPPurchase;
class CInstance;
struct RValue;
struct HTTP_REQ_CONTEXT;
typedef int (*PFUNC_async)(HTTP_REQ_CONTEXT* _pContext, void* _pPayload, int* _pMap);

// ============================================================================
// Enumerations (Files/Function/YoYo_Functions.h:41-150, all 4 bytes)
// ============================================================================

enum eCacheType
{
    eCacheType_Score                 = 1,
    eCacheType_Achievement           = 2,
    eCacheType_Achievement_Increment = 3,
    eCacheType_Max                   = 2147483647,
};

enum eComsState
{
    eComsState_Ready   = 0,
    eComsState_Sending = 1,
    eComsState_Done    = 2,
    eComsState_Error   = 3,
    eComsState_Sleep   = 4,
};

enum ePlatform
{
    ePlatform_Win32          = 0,
    ePlatform_MacOSX         = 1,
    ePlatform_PSP            = 2,
    ePlatform_iOS            = 3,
    ePlatform_Andriod        = 4,
    ePlatform_Symbian        = 5,
    ePlatform_Linux          = 6,
    ePlatform_WindowsPhone   = 7,
    ePlatform_Tizen          = 8,
    ePlatform_Windows8Native = 9,
    ePlatform_WiiU           = 10,
    ePlatform_3DS            = 11,
    ePlatform_PSVita         = 12,
    ePlatform_BB10           = 13,
    ePlatform_PS4            = 14,
    ePlatform_XboxOne        = 15,
    ePlatform_PS3            = 16,
    ePlatform_Xbox360        = 17,
    ePlatform_WindowsUAP     = 18,
    ePlatform_HTML5          = 19,
    ePlatform_tvOS           = 20,
    ePlatform_Switch         = 21,
};

enum eChallengeResult
{
    eCR_Win  = 0,
    eCR_Lose = 1,
    eCR_Tie  = 2,
};

enum eLeaderboardType
{
    eLT_Number       = 0,
    eLT_TimeMinsSecs = 1,
};

enum eAchievementMessages
{
    e_achievement_our_info                     = 1002,
    e_achievement_friends_info                 = 1003,
    e_achievement_leaderboard_info             = 1004,
    e_achievement_achievement_info             = 1005,
    e_achievement_pic_loaded                   = 1006,
    e_achievement_challenge_completed          = 1007,
    e_achievement_challenge_completed_by_remote = 1008,
    e_achievement_challenge_received           = 1009,
    e_achievement_challenge_list_received      = 1010,
    e_achievement_challenge_launched           = 1011,
    e_achievement_player_info                  = 1012,
    e_achievement_purchase_info                = 1013,
    e_achievement_msg_result                   = 1014,
    e_achievement_stat_event                   = 1015,
};

enum eAchievementFilter
{
    e_achievement_filter_all_players    = 0,
    e_achievement_filter_friends_only   = 1,
    e_achievement_filter_favorites_only = 2,
    e_achievement_filter_friends_alt    = 3,
    e_achievement_filter_favorites_alt  = 4,
};

enum eAchievementChallengeType
{
    e_achievement_type_achievement_challenge = 0,
    e_achievement_type_score_challenge       = 1,
};

YY_LAYOUT_ASSERT(sizeof(eCacheType)                == 4, "eCacheType size mismatch");
YY_LAYOUT_ASSERT(sizeof(eComsState)                == 4, "eComsState size mismatch");
YY_LAYOUT_ASSERT(sizeof(ePlatform)                 == 4, "ePlatform size mismatch");
YY_LAYOUT_ASSERT(sizeof(eChallengeResult)          == 4, "eChallengeResult size mismatch");
YY_LAYOUT_ASSERT(sizeof(eLeaderboardType)          == 4, "eLeaderboardType size mismatch");
YY_LAYOUT_ASSERT(sizeof(eAchievementMessages)      == 4, "eAchievementMessages size mismatch");
YY_LAYOUT_ASSERT(sizeof(eAchievementFilter)        == 4, "eAchievementFilter size mismatch");
YY_LAYOUT_ASSERT(sizeof(eAchievementChallengeType) == 4, "eAchievementChallengeType size mismatch");

// ============================================================================
// Data Structures (Files/Function/YoYo_Functions.h:83, 157, 207, 216)
// ============================================================================

struct SAchivementCache
{
    /* +0x0000 */ SAchivementCache* pNext;
    /* +0x0004 */ SAchivementCache* pPrev;
    /* +0x0008 */ eCacheType        type;
    /* +0x000c */ char*             pDestname;
    /* +0x0010 */ union
    {
        unsigned int reserved32;
        int          Score;
        float        Percentage;
    };
};

YY_LAYOUT_ASSERT(sizeof(SAchivementCache) == 20,                  "SAchivementCache size mismatch");
YY_LAYOUT_ASSERT(offsetof(SAchivementCache, pNext)      == 0x00,  "SAchivementCache::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAchivementCache, pPrev)      == 0x04,  "SAchivementCache::pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAchivementCache, type)       == 0x08,  "SAchivementCache::type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAchivementCache, pDestname)  == 0x0c,  "SAchivementCache::pDestname offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAchivementCache, reserved32) == 0x10,  "SAchivementCache::reserved32 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAchivementCache, Score)      == 0x10,  "SAchivementCache::Score offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAchivementCache, Percentage) == 0x10,  "SAchivementCache::Percentage offset mismatch");

struct SKeyValueNumber
{
    /* +0x0000 */ const char* pKey;
    /* +0x0004 */ double      dbValue;
};

YY_LAYOUT_ASSERT(sizeof(SKeyValueNumber) == 12,               "SKeyValueNumber size mismatch");
YY_LAYOUT_ASSERT(offsetof(SKeyValueNumber, pKey)    == 0x00,  "SKeyValueNumber::pKey offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SKeyValueNumber, dbValue) == 0x04,  "SKeyValueNumber::dbValue offset mismatch");

struct DynamicArrayOfCIAPProduct
{
    /* +0x0000 */ int           length;
    /* +0x0004 */ CIAPProduct** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCIAPProduct) == 8,               "DynamicArrayOfCIAPProduct size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCIAPProduct, length) == 0x00,  "DynamicArrayOfCIAPProduct::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCIAPProduct, arr)    == 0x04,  "DynamicArrayOfCIAPProduct::arr offset mismatch");

struct DynamicArrayOfCIAPPurchase
{
    /* +0x0000 */ int            length;
    /* +0x0004 */ CIAPPurchase** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCIAPPurchase) == 8,               "DynamicArrayOfCIAPPurchase size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCIAPPurchase, length) == 0x00,  "DynamicArrayOfCIAPPurchase::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCIAPPurchase, arr)    == 0x04,  "DynamicArrayOfCIAPPurchase::arr offset mismatch");

// ============================================================================
// Global sensor / OS / achievement cache state (defined in YoYo_Functions.cpp)
// ============================================================================

extern float             g_AccelX;
extern float             g_AccelY;
extern float             g_AccelZ;
extern int               g_SocialActive;
extern bool              g_fKeypadOpen;
extern bool              g_OSPauseEvent;
extern bool              g_OSPauseEventRaised;
extern int               g_CacheFileIndex;
extern SAchivementCache* g_pAchievementCache_First;
extern SAchivementCache* g_pAchievementCache_Last;
extern bool              g_OnlineSystemAvailable;
extern bool              g_CacheDirty;
extern int               g_CacheCount;
extern eComsState        g_ComsState;
extern SAchivementCache* g_pComsAchievement;
extern int               g_SleepCount;
extern char*             g_pExecuteGame;
extern char*             g_pExecuteGameDir;
extern char*             g_pExitGame;
extern char*             g_pExitDir;
extern char*             g_pOrigName;

// ============================================================================
// Cross-platform YoYo_Functions.cpp exports
// ============================================================================

extern "C" void RaiseOSPauseEvent();
void   RaiseOSPauseEvent_Metro(bool _pause);
void   UpdateOSEvents();
double YoYo_GetPlatform_DoWork();
void   UpdateAchievementCache();
void   FlushAchievementCache();
void   Set_AchievementSystem(bool _available);
bool   Get_AchievementSystem();
void   Threaded_UpdateComsState(eComsState _state);
void   CacheAchievement(eCacheType _type, const char* _pDestName, unsigned int* _pValue);
void   GMLCallback(int _gmlScript, int _argc, RValue* _argv);
void   ProcessGMLCallbacks();
void   InitYoYoFunctions();
void   InitYoYoFunctionConstants();
void   InitYoYoBuiltInVariables();
void   UpdateYoYoFunctions();
void   QuitYoYoFunctions();

// ============================================================================
// Platform-specific YoYo_FunctionsM.cpp exports (Linux)
// ============================================================================

extern "C" int GetOrientation();
double      OpenURL(const char* _TheURL);
void        YoYo_OF_StartDashboard();
void        YoYo_OF_AddAchievement(const char* _pId, const char* _pOFId);
void        YoYo_OF_AddLeaderboard(const char* _pId, const char* _pOFId, eLeaderboardType _type);
void        YoYo_OF_SendChallenge(const char* _pDefinition, const char* _pText, const char* _pData);
void        YoYo_OF_SendInvite(const char* _pDefinition);
void        YoYo_OF_SendSocial(const char* _pText, const char* _pSuggestedMessage, const char* _pImageName);
void        YoYo_OF_SetURL(const char* _pURL);
char*       YoYo_OF_AcceptChallenge();
void        YoYo_OF_SendChallengeResult(eChallengeResult _result, const char* _pDesc);
void        Achievement_Show(int type, char* optarg, int numarg);
void        Achievement_Show_Achievement();
void        Achievement_Show_Leaderboard();
void        Achievement_Show_Challenge_Notifications(int a, int b, int c);
void        Achievement_Get_Challenges();
void        Achievement_Send_Challenge(char* to, char* challengeid, int score, int type, char* msg);
void        Achievement_Load_Leaderboard(char* ident, int minindex, int maxindex, int friendfilter);
void        Achievement_Load_Friends();
void        Achievement_Load_Pic(char* id);
void        Achievement_Event(char* id);
void        Achievement_Get_Info(char* id);
void        Achievement_Load_Progress();
void        Achievement_Reset();
char*       Achievement_PlayerID();
int         Os_Get_Info();
bool        AreOnlineAchievementsAvailable();
void        YoYo_ScoreAchievement(const char* _pDestName, unsigned int* _pValue);
void        YoYo_IncrementAchievement(const char* _pDestName, unsigned int* _pValue);
void        Achievement_Login();
int         Achievement_LoginStatus();
void        Achievement_Logout();
void        YoYo_CacheAchievement(const char* _pDestName, unsigned int* _pValue);
bool        Achievement_PostHiScore(eCacheType _type, const char* _pGroup, int _Value);
bool        Achievement_PostAchievement(eCacheType _type, const char* _pAchievementName, float _PercentageDone);
void        UpdateYoYoFunctionsM();
void        QuitYoYoFunctionsM();
void        InitYoYoFunctionsM();
void        InitYoYoConstantsM();
void        AdsSetup(char* userid);
void        MoveAd(int _x, int _y, int _num);
double      EnableAdServing(int _x, int _y, int _num);
double      DisableAdServing(int slot);
void        AdsEvent(char* ident);
void        AdsPreload(char* ident);
double      LeaveRating(char* _pTextString, const char* _pYES, const char* _pNO, const char* _pURL);
int         AdDisplayWidth(int slot);
int         AdDisplayHeight(int slot);
double      GetVersionM();
double      GetBrowserWidthM();
double      GetBrowserHeightM();
int         GetDeviceM();
int         GetCPUDetailsM();
int         FacebookLoginM(int _dsList, int _loginType);
int         FacebookGraphRequestM(char* _graphPath, char* _httpMethod, int _dsMapParams, int _dsMapResponse);
int         FacebookDialogM(char* _graphPath, int _dsMapParams, int _dsMapResponse);
int         FacebookPostMessageM(char* _title, char* _caption, char* _message, char* _picture_url, char* _redirect_url, char* _actionname, char* _action_url);
int         FacebookSendInviteM(char* _title, char* _message, char* _picture_url, char* _redirect_url, int _dsMapResponse);
int         FacebookLogoutM();
int         FacebookInitM();
const char* FacebookUserIdM();
const char* FacebookAccessTokenM();
char*       FacebookLoginStatusM();
void        RestrictOrientation(bool _landscape, bool _portrait, bool _landscapeFlipped, bool _portraitFlipped);
const char* GetLanguageString();
const char* GetRegionString();
float       GetDPIX();
float       GetDPIY();
bool        GetIsNetworkConnected();
void        YYPowersaveEnable(bool _enable);
void        YYLockOrientation(bool _enable);
void        YYAnalyticsEvent(const char* _pEvent);
void        YYAnalyticsEventExt(const char* _pEvent, int _argc, const SKeyValueNumber* _pKV);
void        Cloud_String_Save(const char* _data, const char* _desc, PFUNC_async _async);
void        Cloud_Synchronise(PFUNC_async _async);
void        YYUDID(char** _ppUDID);
const char* GetOSSpecificJSON();

// Device mouse & legacy IAP GML routines implemented in Linux/YoYo_FunctionsM.cpp
void F_YoYo_MouseCheckButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_MouseCheckButtonPressed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_MouseCheckButtonReleased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_MouseX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_MouseY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

void F_YoYo_EnableInAppPurchases(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_RestoreInAppPurchases(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_RetrieveInAppPurchases(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_AcquireInAppPurchase(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_ConsumeInAppPurchase(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_GetPurchasedDetails(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_ProductPurchased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_ProductDownloaded(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_InAppPurchasesStoreStatus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_InAppPurchasesProductStatus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_InAppPurchasesProductDetails(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_YoYo_InAppPurchasesProductFiles(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

#endif // __YOYO_FUNCTIONS_H__
