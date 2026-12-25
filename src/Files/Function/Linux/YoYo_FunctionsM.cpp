// ============================================================================
// Files/Function/Linux/YoYo_FunctionsM.cpp
// Linux platform implementations and stubs for YoYo runtime functions
// (browser/URL, OpenGL info, locale, DPI, machine-id UDID, multi-device mouse,
// achievements, ads, Facebook, legacy IAP, analytics, and cloud saves).
// ============================================================================

#include <alloca.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <GL/gl.h>

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Platform/Linux/TFormM.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Function/YoYo_Functions.h"

// Platform mouse helpers defined in Files/Function/Linux/Function_InteractionM.cpp
extern void F_CheckMouseButton_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device);
extern void F_CheckMouseButtonPressed_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device);
extern void F_CheckMouseButtonReleased_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device);

// ----------------------------------------------------------------------------
// GetOrientation (0x0073aaa0)
// ----------------------------------------------------------------------------
extern "C" int GetOrientation()
{
    return 0;
}

// ----------------------------------------------------------------------------
// OpenURL (0x0073aab0)
// ----------------------------------------------------------------------------
double OpenURL(const char* _TheURL)
{
    char  file[20];
    char* argv[3];

    strcpy(file, "/usr/bin/xdg-open");
    argv[0] = (char*)_TheURL;
    argv[1] = (char*)_TheURL;
    argv[2] = NULL;
    if (fork() == 0)
    {
        execvp(file, argv);
    }
    return 0.0;
}

// ----------------------------------------------------------------------------
// OpenFeint / legacy social stubs (0x0073ab20 .. 0x0073ab80)
// ----------------------------------------------------------------------------
void YoYo_OF_StartDashboard() {}
void YoYo_OF_AddAchievement(const char* _pId, const char* _pOFId) { (void)_pId; (void)_pOFId; }
void YoYo_OF_AddLeaderboard(const char* _pId, const char* _pOFId, eLeaderboardType _type) { (void)_pId; (void)_pOFId; (void)_type; }
void YoYo_OF_SendChallenge(const char* _pDefinition, const char* _pText, const char* _pData) { (void)_pDefinition; (void)_pText; (void)_pData; }
void YoYo_OF_SendInvite(const char* _pDefinition) { (void)_pDefinition; }
void YoYo_OF_SendSocial(const char* _pText, const char* _pSuggestedMessage, const char* _pImageName) { (void)_pText; (void)_pSuggestedMessage; (void)_pImageName; }
void YoYo_OF_SetURL(const char* _pURL) { (void)_pURL; }

// ----------------------------------------------------------------------------
// Achievement stubs (0x0073ab90 .. 0x0073ac60)
// ----------------------------------------------------------------------------
void Achievement_Show(int type, char* optarg, int numarg) { (void)type; (void)optarg; (void)numarg; }
void Achievement_Show_Achievement() {}
void Achievement_Show_Leaderboard() {}
void Achievement_Show_Challenge_Notifications(int a, int b, int c) { (void)a; (void)b; (void)c; }
void Achievement_Get_Challenges() {}
void Achievement_Send_Challenge(char* to, char* challengeid, int score, int type, char* msg) { (void)to; (void)challengeid; (void)score; (void)type; (void)msg; }
void Achievement_Load_Leaderboard(char* ident, int minindex, int maxindex, int friendfilter) { (void)ident; (void)minindex; (void)maxindex; (void)friendfilter; }
void Achievement_Load_Friends() {}
void Achievement_Load_Pic(char* id) { (void)id; }
void Achievement_Event(char* id) { (void)id; }
void Achievement_Get_Info(char* id) { (void)id; }
void Achievement_Load_Progress() {}
void Achievement_Reset() {}
char* Achievement_PlayerID() { return "player"; }

// ----------------------------------------------------------------------------
// Os_Get_Info (0x0073ac70)
// ----------------------------------------------------------------------------
int Os_Get_Info()
{
    DS_AutoMutex lock;

    int      dsMap = CreateDsMap(0);
    CDS_Map* pMap  = GetDsMap(dsMap);

    char buf[2048];
    sprintf(buf, "%.*s", 2047, (const char*)glGetString(GL_VENDOR));
    pMap->Add("gl_vendor_string", 0.0, buf);

    sprintf(buf, "%.*s", 2047, (const char*)glGetString(GL_RENDERER));
    pMap->Add("gl_renderer_string", 0.0, buf);

    sprintf(buf, "%.*s", 2047, (const char*)glGetString(GL_VERSION));
    pMap->Add("gl_version_string", 0.0, buf);

    return dsMap;
}

// ----------------------------------------------------------------------------
// Achievement / YoYo lifecycle platform hooks (0x0073adc0 .. 0x0073aed0)
// ----------------------------------------------------------------------------
bool AreOnlineAchievementsAvailable() { return false; }
void YoYo_ScoreAchievement(const char* _pDestName, unsigned int* _pValue) { (void)_pDestName; (void)_pValue; }
void YoYo_IncrementAchievement(const char* _pDestName, unsigned int* _pValue) { (void)_pDestName; (void)_pValue; }
void Achievement_Login() {}
int  Achievement_LoginStatus() { return 0; }
void Achievement_Logout() {}
void YoYo_CacheAchievement(const char* _pDestName, unsigned int* _pValue) { (void)_pDestName; (void)_pValue; }

bool Achievement_PostHiScore(eCacheType _type, const char* _pGroup, int _Value)
{
    (void)_type; (void)_Value;
    dbg_csol.Output("Post High Score %s\n", _pGroup);
    return false;
}

bool Achievement_PostAchievement(eCacheType _type, const char* _pAchievementName, float _PercentageDone)
{
    (void)_type; (void)_PercentageDone;
    dbg_csol.Output("Post Achievement %s\n", _pAchievementName);
    return false;
}

void UpdateYoYoFunctionsM() {}
void QuitYoYoFunctionsM() {}

void InitYoYoFunctionsM()
{
    Set_AchievementSystem(false);
}

void InitYoYoConstantsM() {}

// ----------------------------------------------------------------------------
// Advertising & rating stubs (0x0073aee0 .. 0x0073af60)
// ----------------------------------------------------------------------------
void   AdsSetup(char* userid) { (void)userid; }
void   MoveAd(int _x, int _y, int _num) { (void)_x; (void)_y; (void)_num; }
double EnableAdServing(int _x, int _y, int _num) { (void)_x; (void)_y; (void)_num; return 0.0; }
double DisableAdServing(int slot) { (void)slot; return 0.0; }
void   AdsEvent(char* ident) { (void)ident; }
void   AdsPreload(char* ident) { (void)ident; }
double LeaveRating(char* _pTextString, const char* _pYES, const char* _pNO, const char* _pURL) { (void)_pTextString; (void)_pYES; (void)_pNO; (void)_pURL; return 0.0; }
int    AdDisplayWidth(int slot) { (void)slot; return 0; }
int    AdDisplayHeight(int slot) { (void)slot; return 0; }

// ----------------------------------------------------------------------------
// OS version / display / device queries (0x0073af70 .. 0x0073b0a0)
// ----------------------------------------------------------------------------
double GetVersionM()
{
    FILE* stream = popen("lsb_release -r", "r");
    if (stream != NULL)
    {
        char buf[256];
        while (fgets(buf, sizeof(buf), stream) != NULL)
        {
        }
        pclose(stream);

        char* p = buf;
        while (p < buf + sizeof(buf) && *p >= ':')
        {
            ++p;
        }
        return strtod(p, NULL);
    }
    return -1.0;
}

double GetBrowserWidthM()
{
    return (double)g_DeviceWidth;
}

double GetBrowserHeightM()
{
    return (double)g_DeviceHeight;
}

int GetDeviceM()
{
    return -1;
}

int GetCPUDetailsM()
{
    return 0;
}

char* YoYo_OF_AcceptChallenge()
{
    return (char*)YYStrDup("");
}

void YoYo_OF_SendChallengeResult(eChallengeResult _resultEnum, const char* _description)
{
    (void)_resultEnum; (void)_description;
}

// ----------------------------------------------------------------------------
// Multi-device mouse functions (0x0073b0b0 .. 0x0073b210)
// ----------------------------------------------------------------------------
void F_YoYo_MouseCheckButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 1);
    int device = YYGetInt32(arg, 0);
    F_CheckMouseButton_Common(Result, selfinst, otherinst, button, device);
}

void F_YoYo_MouseCheckButtonPressed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 1);
    int device = YYGetInt32(arg, 0);
    F_CheckMouseButtonPressed_Common(Result, selfinst, otherinst, button, device);
}

void F_YoYo_MouseCheckButtonReleased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int button = YYGetInt32(arg, 1);
    int device = YYGetInt32(arg, 0);
    F_CheckMouseButtonReleased_Common(Result, selfinst, otherinst, button, device);
}

void F_YoYo_MouseX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int device  = YYGetInt32(arg, 0);
    Result.val  = (double)GR_Window_Views_Mouse_Get_X(device);
}

void F_YoYo_MouseY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int device  = YYGetInt32(arg, 0);
    Result.val  = (double)GR_Window_Views_Mouse_Get_Y(device);
}

// ----------------------------------------------------------------------------
// Legacy IAP stubs (0x0073b250 .. 0x0073b3b0)
// ----------------------------------------------------------------------------
void F_YoYo_EnableInAppPurchases(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_RestoreInAppPurchases(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_RetrieveInAppPurchases(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

void F_YoYo_AcquireInAppPurchase(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_ConsumeInAppPurchase(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_GetPurchasedDetails(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

void F_YoYo_ProductPurchased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_ProductDownloaded(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_InAppPurchasesStoreStatus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YYCreateString(&Result, "Not Available");
}

void F_YoYo_InAppPurchasesProductStatus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YYCreateString(&Result, "Unavailable");
}

void F_YoYo_InAppPurchasesProductDetails(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_InAppPurchasesProductFiles(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

// ----------------------------------------------------------------------------
// Facebook stubs (0x0073b3d0 .. 0x0073b460)
// ----------------------------------------------------------------------------
int FacebookLoginM(int _dsList, int _loginType) { (void)_dsList; (void)_loginType; return 0; }
int FacebookGraphRequestM(char* _graphPath, char* _httpMethod, int _dsMapParams, int _dsMapResponse) { (void)_graphPath; (void)_httpMethod; (void)_dsMapParams; (void)_dsMapResponse; return 0; }
int FacebookDialogM(char* _graphPath, int _dsMapParams, int _dsMapResponse) { (void)_graphPath; (void)_dsMapParams; (void)_dsMapResponse; return 0; }
int FacebookPostMessageM(char* _title, char* _caption, char* _message, char* _picture_url, char* _redirect_url, char* _actionname, char* _action_url) { (void)_title; (void)_caption; (void)_message; (void)_picture_url; (void)_redirect_url; (void)_actionname; (void)_action_url; return 0; }
int FacebookSendInviteM(char* _title, char* _message, char* _picture_url, char* _redirect_url, int _dsMapResponse) { (void)_title; (void)_message; (void)_picture_url; (void)_redirect_url; (void)_dsMapResponse; return 0; }
int FacebookLogoutM() { return 0; }
int FacebookInitM() { return 0; }
const char* FacebookUserIdM() { return ""; }
const char* FacebookAccessTokenM() { return ""; }
char* FacebookLoginStatusM() { return "IDLE"; }

// ----------------------------------------------------------------------------
// Orientation, locale, DPI, network, analytics, cloud, UDID (0x0073b470 .. 0x0073b670)
// ----------------------------------------------------------------------------
void RestrictOrientation(bool _landscape, bool _portrait, bool _landscapeFlipped, bool _portraitFlipped)
{
    (void)_landscape; (void)_portrait; (void)_landscapeFlipped; (void)_portraitFlipped;
}

const char* GetLanguageString()
{
    static char locale[3] = "en";
    char* pLoc = setlocale(LC_ALL, "");
    if (pLoc != NULL)
    {
        locale[0] = pLoc[0];
        locale[1] = pLoc[1];
    }
    return locale;
}

const char* GetRegionString()
{
    static char region[3] = "us";
    return region;
}

float GetDPIX()
{
    return g_DPIX;
}

float GetDPIY()
{
    return g_DPIY;
}

bool GetIsNetworkConnected()
{
    return true;
}

void YYPowersaveEnable(bool _enable) { (void)_enable; }
void YYLockOrientation(bool _enable) { (void)_enable; }
void YYAnalyticsEvent(const char* _pEvent) { (void)_pEvent; }
void YYAnalyticsEventExt(const char* _pEvent, int _argc, const SKeyValueNumber* _pKV) { (void)_pEvent; (void)_argc; (void)_pKV; }
void Cloud_String_Save(const char* _data, const char* _desc, PFUNC_async _async) { (void)_data; (void)_desc; (void)_async; }
void Cloud_Synchronise(PFUNC_async _async) { (void)_async; }

void YYUDID(char** _ppUDID)
{
    FILE* fp = fopen("/etc/machine-id", "r");
    if (fp == NULL)
    {
        fp = fopen("/var/lib/dbus/machine-id", "r");
    }

    const char* pId = "NOT YET SUPPORTED";
    if (fp != NULL)
    {
        fseek(fp, 0, SEEK_END);
        unsigned int fsize = (unsigned int)ftell(fp);
        fseek(fp, 0, SEEK_SET);
        size_t len = (fsize <= 256u) ? (size_t)fsize : 256u;
        char*  buf = (char*)alloca(len + 1);
        size_t rd  = fread(buf, len, 1, fp);
        (void)rd;
        fclose(fp);
        buf[len] = '\0';
        pId      = buf;
    }

    *_ppUDID = (char*)YYStrDup(pId);
}

const char* GetOSSpecificJSON()
{
    return NULL;
}
