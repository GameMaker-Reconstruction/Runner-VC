// ============================================================================
// Files/Function/Win32/YoYo_FunctionsM.cpp
// Win32 platform implementations for YoYo runtime functions: default browser
// URL launch, OS version / locale / region / DPI / network status, D3D9
// adapter info (os_get_info), machine GUID UDID, CPU/RAM/GPU telemetry JSON,
// multi-device mouse input, and achievement/ads/Facebook/cloud stubs.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#include <wininet.h>
#include <winver.h>
#include <d3d9.h>
#include <intrin.h>

#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/YYStrBuilder.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Main.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/Graphics_API/D3D.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_File.h"
#include "Files/Function/YoYo_Functions.h"

// Platform mouse helpers defined in Files/Function/Win32/Function_InteractionM.cpp
extern void F_CheckMouseButton_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device);
extern void F_CheckMouseButtonPressed_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device);
extern void F_CheckMouseButtonReleased_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device);

// ============================================================================
// Primary language ID to ISO-639 lookup table
// ============================================================================

struct id2Language
{
    int         id;
    const char* pLang;
};

id2Language g_lang[120] = {
    { 0x36, "af" },
    { 0x1C, "sq" },
    { 0x84, "gsw" },
    { 0x5E, "am" },
    { 0x01, "ar" },
    { 0x2B, "hy" },
    { 0x4D, "as" },
    { 0x2C, "az" },
    { 0x6D, "ba" },
    { 0x2D, "eu" },
    { 0x23, "be" },
    { 0x45, "bn" },
    { 0x7E, "br" },
    { 0x02, "bg" },
    { 0x92, "ku" },
    { 0x5C, "chr" },
    { 0x03, "ca" },
    { 0x04, "zh" },
    { 0x83, "co" },
    { 0x1A, "hr" },
    { 0x05, "cs" },
    { 0x05, "da" },
    { 0x8C, "prs" },
    { 0x65, "dv" },
    { 0x13, "nl" },
    { 0x09, "en" },
    { 0x25, "et" },
    { 0x38, "fo" },
    { 0x64, "fil" },
    { 0x0B, "fi" },
    { 0x0C, "fr" },
    { 0x62, "fy" },
    { 0x56, "gl" },
    { 0x37, "ka" },
    { 0x07, "de" },
    { 0x08, "el" },
    { 0x6F, "kl" },
    { 0x47, "gu" },
    { 0x68, "ha" },
    { 0x75, "haw" },
    { 0x0D, "he" },
    { 0x39, "hi" },
    { 0x0E, "hu" },
    { 0x0F, "is" },
    { 0x70, "ig" },
    { 0x21, "id" },
    { 0x5D, "iu" },
    { 0x3C, "ga" },
    { 0x34, "xh" },
    { 0x35, "zu" },
    { 0x10, "it" },
    { 0x11, "ja" },
    { 0x4B, "kn" },
    { 0x3F, "kk" },
    { 0x53, "kh" },
    { 0x86, "qut" },
    { 0x87, "rw" },
    { 0x57, "kok" },
    { 0x12, "ko" },
    { 0x40, "ky" },
    { 0x54, "lo" },
    { 0x26, "lv" },
    { 0x27, "lt" },
    { 0x2E, "dsb" },
    { 0x6E, "lb" },
    { 0x2F, "mk" },
    { 0x3E, "ms" },
    { 0x4C, "ml" },
    { 0x3A, "mt" },
    { 0x81, "mi" },
    { 0x7A, "arn" },
    { 0x4E, "mr" },
    { 0x7C, "moh" },
    { 0x50, "mn" },
    { 0x61, "ne" },
    { 0x14, "no" },
    { 0x82, "oc" },
    { 0x48, "or" },
    { 0x63, "ps" },
    { 0x15, "pl" },
    { 0x16, "pt" },
    { 0x67, "ff" },
    { 0x46, "pa" },
    { 0x6B, "quz" },
    { 0x18, "ro" },
    { 0x17, "rm" },
    { 0x19, "ru" },
    { 0x85, "sah" },
    { 0x3B, "smn" },
    { 0x4F, "sa" },
    { 0x6C, "nso" },
    { 0x32, "tn" },
    { 0x5B, "si" },
    { 0x1B, "sk" },
    { 0x24, "sl" },
    { 0x0A, "es" },
    { 0x41, "sw" },
    { 0x1D, "sv" },
    { 0x5A, "syr" },
    { 0x28, "tg" },
    { 0x5F, "tzm" },
    { 0x49, "ta" },
    { 0x44, "tt" },
    { 0x4A, "te" },
    { 0x1E, "th" },
    { 0x51, "bo" },
    { 0x73, "ti" },
    { 0x1F, "tr" },
    { 0x42, "tk" },
    { 0x22, "uk" },
    { 0x2E, "hsb" },
    { 0x20, "ur" },
    { 0x80, "ug" },
    { 0x43, "uz" },
    { 0x03, "ca" },
    { 0x2A, "vi" },
    { 0x52, "cy" },
    { 0x88, "wo" },
    { 0x78, "ii" },
    { 0x6A, "yo" },
};

typedef BOOL (WINAPI* LPFN_ISWOW64PROCESS)(HANDLE, PBOOL);
LPFN_ISWOW64PROCESS fnIsWow64Process = NULL;

// ============================================================================
// Orientation & URL launch
// ============================================================================

extern "C" int GetOrientation()
{
    return 0;
}

double OpenURL(const char* _TheURL)
{
    DWORD dwType       = REG_SZ;
    DWORD value_length = 1024;
    HKEY  hKey         = NULL;

    int wLen = MultiByteToWideChar(CP_UTF8, 0, _TheURL, -1, NULL, 0);
    wchar_t* wideURL = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)wLen + 2);
    MultiByteToWideChar(CP_UTF8, 0, _TheURL, -1, wideURL, wLen);

    for (wchar_t* p = wcschr(wideURL, L'\\'); p != NULL; p = wcschr(p, L'\\'))
    {
        *p = L'/';
    }

    for (wchar_t* p = wcsstr(wideURL, L"//"); p != NULL; p = wcsstr(p, L"//"))
    {
        if (p == wideURL || p[-1] != L':')
        {
            wchar_t* q = p;
            do
            {
                *q = q[1];
                ++q;
            }
            while (*q != L'\0');
        }
        else
        {
            ++p;
        }
    }

    wchar_t value[1024];
    wchar_t rpath[1024];
    bool    openedKey = false;

    if (RegOpenKeyExW(
            HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\FileExts\\.html\\UserChoice",
            0,
            KEY_READ | KEY_WOW64_64KEY,
            &hKey) == ERROR_SUCCESS)
    {
        LSTATUS qres = RegQueryValueExW(hKey, L"Progid", NULL, &dwType, (LPBYTE)value, &value_length);
        RegCloseKey(hKey);
        hKey = NULL;
        if (qres == ERROR_SUCCESS)
        {
            swprintf_s(rpath, 1024, L"%s\\shell\\open\\command", value);
            if (RegOpenKeyExW(HKEY_CLASSES_ROOT, rpath, 0, KEY_READ | KEY_WOW64_64KEY, &hKey) == ERROR_SUCCESS)
            {
                openedKey = true;
            }
        }
    }

    if (!openedKey)
    {
        if (RegOpenKeyExW(HKEY_CLASSES_ROOT, L"http\\shell\\open\\command", 0, KEY_READ | KEY_WOW64_64KEY, &hKey) != ERROR_SUCCESS &&
            RegOpenKeyExW(HKEY_CLASSES_ROOT, L"htmlfile\\shell\\open\\command", 0, KEY_READ | KEY_WOW64_64KEY, &hKey) != ERROR_SUCCESS)
        {
            dbg_csol.Output("OpenURL: Failed to identify registry key.");
            Error_Show_Action("Could not launch openUrl", false);
            return 1.0;
        }
    }

    value_length = 1024;
    LSTATUS qres = RegQueryValueExW(hKey, NULL, NULL, &dwType, (LPBYTE)value, &value_length);
    RegCloseKey(hKey);
    if (qres != ERROR_SUCCESS)
    {
        dbg_csol.Output("OpenURL: Failed to get command line from registry key.");
        Error_Show_Action("Could not launch openUrl", false);
        return 1.0;
    }

    wchar_t fullCommandLine[1024];
    memset(fullCommandLine, 0, sizeof(fullCommandLine));

    wchar_t* argumentPtr = wcsstr(value, L"%1");
    if (argumentPtr != NULL)
    {
        const wchar_t* quote = (argumentPtr > value && argumentPtr[-1] == L'"' && argumentPtr[2] == L'"') ? L"" : L"\"";
        wcsncpy(fullCommandLine, value, (size_t)(argumentPtr - value));
        wcscat(fullCommandLine, quote);
        wcscat(fullCommandLine, wideURL);
        wcscat(fullCommandLine, quote);
        wcscat(fullCommandLine, argumentPtr + 2);
    }
    else
    {
        wcscpy(fullCommandLine, value);
        wcscat(fullCommandLine, L" \"");
        wcscat(fullCommandLine, wideURL);
        wcscat(fullCommandLine, L"\"");
    }

    wchar_t workingdir[1024];
    memset(workingdir, 0, sizeof(workingdir));
    String pCurDir = GetCurrentDir();
    mbstowcs(workingdir, pCurDir, 1024);
    MemoryManager::Free(pCurDir);

    wchar_t cmdExe[256];
    memset(cmdExe, 0, sizeof(cmdExe));
    if (GetEnvironmentVariableW(L"ComSpec", cmdExe, 256) == 0)
    {
        dbg_csol.Output("OpenURL: Failed to get ComSpec variable.");
        Error_Show_Action("Could not launch openUrl", false);
        return 1.0;
    }

    wchar_t xpCommand[1024];
    memset(xpCommand, 0, sizeof(xpCommand));
    wcscpy(xpCommand, L"/C \"start \"\" ");
    wcscat(xpCommand, fullCommandLine);

    if ((int)(intptr_t)ShellExecuteW(NULL, L"open", cmdExe, xpCommand, workingdir, SW_HIDE) <= 32)
    {
        dbg_csol.Output("OpenURL: ShellExecute failed.");
        Error_Show_Action("Could not launch openUrl", false);
        return 1.0;
    }

    return 0.0;
}

// ============================================================================
// Rating, achievements, ads, and lifecycle hooks
// ============================================================================

double LeaveRating(char* _pTextString, const char* _pYES, const char* _pNO, const char* _pURL)
{
    (void)_pTextString;
    (void)_pYES;
    (void)_pNO;
    (void)_pURL;
    return 0.0;
}

void Achievement_Login() {}
void Achievement_Logout() {}
int  Achievement_LoginStatus() { return 0; }

void F_YoYoNullFunction(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void UpdateYoYoFunctionsM() {}
void QuitYoYoFunctionsM() {}
void InitYoYoConstantsM() {}

void InitYoYoFunctionsM()
{
    Set_AchievementSystem(false);
}

void   AdsSetup(char* userid) { (void)userid; }
void   MoveAd(int _x, int _y, int _num) { (void)_x; (void)_y; (void)_num; }
double EnableAdServing(int _x, int _y, int _num) { (void)_x; (void)_y; (void)_num; return 0.0; }
double DisableAdServing(int slot) { (void)slot; return 0.0; }
void   AdsEvent(char* ident) { (void)ident; }
void   AdsPreload(char* ident) { (void)ident; }
int    AdDisplayWidth(int slot) { (void)slot; return 0; }
int    AdDisplayHeight(int slot) { (void)slot; return 0; }

// ============================================================================
// OS version, display dimensions, and device queries
// ============================================================================

double GetVersionM()
{
    double ret      = -1.0;
    DWORD  dwHandle = 0;

    DWORD len = GetFileVersionInfoSizeW(L"kernel32.dll", &dwHandle);
    if (len > 0)
    {
        void* pVerData = _alloca(len);
        if (GetFileVersionInfoW(L"kernel32.dll", dwHandle, len, pVerData))
        {
            LPVOID pFileInfo = NULL;
            UINT   puLen     = 0;
            if (VerQueryValueW(pVerData, L"\\", &pFileInfo, &puLen) && pFileInfo != NULL)
            {
                const VS_FIXEDFILEINFO* pFixed = (const VS_FIXEDFILEINFO*)pFileInfo;
                ret = (double)HIWORD(pFixed->dwFileVersionMS) * 65536.0 + (double)LOWORD(pFixed->dwFileVersionMS);
                if (ret != -1.0)
                {
                    return ret;
                }
            }
        }
    }

#pragma warning(push)
#pragma warning(disable: 4996)
    OSVERSIONINFOW osVerInfo;
    osVerInfo.dwOSVersionInfoSize = sizeof(OSVERSIONINFOW);
    if (GetVersionExW(&osVerInfo))
    {
        return (double)osVerInfo.dwMajorVersion * 65536.0 + (double)osVerInfo.dwMinorVersion;
    }
#pragma warning(pop)

    return ret;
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

// ============================================================================
// Achievement & OpenFeint stubs
// ============================================================================

bool Achievement_PostHiScore(eCacheType _type, const char* _pGroup, int _Value)
{
    (void)_type;
    (void)_pGroup;
    (void)_Value;
    return false;
}

bool Achievement_PostAchievement(eCacheType _type, const char* _pAchievementName, float _PercentageDone)
{
    (void)_type;
    (void)_pAchievementName;
    (void)_PercentageDone;
    return false;
}

void YoYo_CacheAchievement(const char* _pDestName, unsigned int* _pValue) { (void)_pDestName; (void)_pValue; }
void YoYo_ScoreAchievement(const char* _pDestName, unsigned int* _pValue) { (void)_pDestName; (void)_pValue; }
void YoYo_IncrementAchievement(const char* _pDestName, unsigned int* _pValue) { (void)_pDestName; (void)_pValue; }

void YoYo_OF_StartDashboard() {}
void YoYo_OF_AddAchievement(const char* _pId, const char* _pOFId) { (void)_pId; (void)_pOFId; }
void YoYo_OF_AddLeaderboard(const char* _pId, const char* _pOFId, eLeaderboardType _type) { (void)_pId; (void)_pOFId; (void)_type; }
void YoYo_OF_SendChallenge(const char* _pDefinition, const char* _pText, const char* _pData) { (void)_pDefinition; (void)_pText; (void)_pData; }
void YoYo_OF_SendInvite(const char* _pDefinition) { (void)_pDefinition; }
void YoYo_OF_SendSocial(const char* _pText, const char* _pSuggestedMessage, const char* _pImageName) { (void)_pText; (void)_pSuggestedMessage; (void)_pImageName; }
void YoYo_OF_SetURL(const char* _pURL) { (void)_pURL; }

char* YoYo_OF_AcceptChallenge()
{
    return (char*)YYStrDup("");
}

void YoYo_OF_SendChallengeResult(eChallengeResult _resultEnum, const char* _description)
{
    (void)_resultEnum;
    (void)_description;
}

// ============================================================================
// Multi-device mouse functions
// ============================================================================

void F_YoYo_MouseCheckButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int device = YYGetInt32(arg, 0);
    int button = YYGetInt32(arg, 1);
    F_CheckMouseButton_Common(Result, selfinst, otherinst, button, device);
}

void F_YoYo_MouseCheckButtonPressed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int device = YYGetInt32(arg, 0);
    int button = YYGetInt32(arg, 1);
    F_CheckMouseButtonPressed_Common(Result, selfinst, otherinst, button, device);
}

void F_YoYo_MouseCheckButtonReleased(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    int device = YYGetInt32(arg, 0);
    int button = YYGetInt32(arg, 1);
    F_CheckMouseButtonReleased_Common(Result, selfinst, otherinst, button, device);
}

void F_YoYo_MouseX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int device  = YYGetInt32(arg, 0);
    Result.val  = (double)GR_Window_Views_Mouse_Get_X(device);
}

void F_YoYo_MouseY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    int device  = YYGetInt32(arg, 0);
    Result.val  = (double)GR_Window_Views_Mouse_Get_Y(device);
}

// ============================================================================
// Facebook stubs
// ============================================================================

int FacebookLoginM(int _dsList, int _loginType) { (void)_dsList; (void)_loginType; return 0; }
int FacebookGraphRequestM(char* _graphPath, char* _httpMethod, int _dsMapParams, int _dsMapResponse) { (void)_graphPath; (void)_httpMethod; (void)_dsMapParams; (void)_dsMapResponse; return 0; }
int FacebookDialogM(char* _graphPath, int _dsMapParams, int _dsMapResponse) { (void)_graphPath; (void)_dsMapParams; (void)_dsMapResponse; return 0; }
int FacebookPostMessageM(char* _title, char* _caption, char* _message, char* _picture_url, char* _redirect_url, char* _actionname, char* _action_url) { (void)_title; (void)_caption; (void)_message; (void)_picture_url; (void)_redirect_url; (void)_actionname; (void)_action_url; return 0; }
int FacebookSendInviteM(char* _title, char* _message, char* _picture_url, char* _redirect_url, int _dsMapResponse) { (void)_title; (void)_message; (void)_picture_url; (void)_redirect_url; (void)_dsMapResponse; return 0; }
const char* FacebookUserIdM() { return ""; }
const char* FacebookAccessTokenM() { return ""; }
int FacebookLogoutM() { return 0; }
int FacebookInitM() { return 0; }
char* FacebookLoginStatusM() { return (char*)"IDLE"; }

// ============================================================================
// Locale, region, DPI, network, powersave, analytics, and social stubs
// ============================================================================

void RestrictOrientation(bool _landscape, bool _portrait, bool _landscapeFlipped, bool _portraitFlipped)
{
    (void)_landscape;
    (void)_portrait;
    (void)_landscapeFlipped;
    (void)_portraitFlipped;
}

const char* GetLanguageString()
{
    int primaryLang = (int)(GetUserDefaultLCID() & 0x3FFu);
    for (int i = 0; i < 120; ++i)
    {
        if (g_lang[i].id == primaryLang)
        {
            return g_lang[i].pLang;
        }
    }
    return "--";
}

const char* GetRegionString()
{
    wchar_t locale[20];
    memset(locale, 0, sizeof(locale));
    GetLocaleInfoW(LOCALE_USER_DEFAULT, LOCALE_SISO3166CTRYNAME, locale, 20);

    int utf8Len = WideCharToMultiByte(CP_UTF8, 0, locale, -1, NULL, 0, NULL, NULL);
    char* pOut = (char*)MemoryManager::Alloc((size_t)(2 * utf8Len + 2), __FILE__, __LINE__, true);
    WideCharToMultiByte(CP_UTF8, 0, locale, -1, pOut, utf8Len, NULL, NULL);
    return pOut;
}

float GetDPIX()
{
    float ret = 96.0f;
    HDC   hdc = GetDC(NULL);
    if (hdc != NULL)
    {
        ret = (float)GetDeviceCaps(hdc, LOGPIXELSX);
        ReleaseDC(NULL, hdc);
    }
    return ret;
}

float GetDPIY()
{
    float ret = 96.0f;
    HDC   hdc = GetDC(NULL);
    if (hdc != NULL)
    {
        ret = (float)GetDeviceCaps(hdc, LOGPIXELSY);
        ReleaseDC(NULL, hdc);
    }
    return ret;
}

bool GetIsNetworkConnected()
{
    DWORD dwFlags = 0;
    return InternetGetConnectedState(&dwFlags, 0) != FALSE;
}

void YYPowersaveEnable(bool _enable) { (void)_enable; }
void YYLockOrientation(bool _enable) { (void)_enable; }
void YYAnalyticsEvent(const char* _pEvent) { (void)_pEvent; }
void YYAnalyticsEventExt(const char* _pEvent, int _argc, const SKeyValueNumber* _pKV) { (void)_pEvent; (void)_argc; (void)_pKV; }

void  Achievement_Show(int type, char* optarg, int numarg) { (void)type; (void)optarg; (void)numarg; }
void  Achievement_Show_Achievement() {}
void  Achievement_Show_Challenge_Notifications(int a, int b, int c) { (void)a; (void)b; (void)c; }
void  Achievement_Get_Challenges() {}
void  Achievement_Send_Challenge(char* to, char* challengeid, int score, int type, char* msg) { (void)to; (void)challengeid; (void)score; (void)type; (void)msg; }
void  Achievement_Load_Leaderboard(char* ident, int minindex, int maxindex, int friendfilter) { (void)ident; (void)minindex; (void)maxindex; (void)friendfilter; }
void  Achievement_Load_Friends() {}
void  Achievement_Load_Pic(char* id) { (void)id; }
void  Achievement_Event(char* id) { (void)id; }
void  Achievement_Get_Info(char* id) { (void)id; }
void  Achievement_Load_Progress() {}
void  Achievement_Reset() {}
char* Achievement_PlayerID() { return (char*)"player"; }
void  Achievement_Show_Leaderboard() {}

// ============================================================================
// Os_Get_Info (Direct3D 9 video adapter enumeration into a DS Map)
// ============================================================================

int Os_Get_Info()
{
    DS_AutoMutex lock;

    int      dsmap        = CreateDsMap(0);
    CDS_Map* pMap         = GetDsMap(dsmap);
    int      adapterCount = Graphics::m_AdapterCount;

    for (int i = 0; i < adapterCount; ++i)
    {
        char keystr[256];
        char valuestr[260];

        _snprintf(keystr, 255, "video_adapter_%d_name", i);
        pMap->Add(YYStrDup(keystr), 0.0, Graphics::m_pAdapters[i].m_Description);

        _snprintf(keystr, 255, "video_adapter_%d_device_name", i);
        pMap->Add(YYStrDup(keystr), 0.0, Graphics::m_pAdapters[i].m_DeviceName);

        D3DADAPTER_IDENTIFIER9 Identifier;
        memset(&Identifier, 0, sizeof(Identifier));
        if (GR_D3D_Interface != NULL)
        {
            GR_D3D_Interface->GetAdapterIdentifier((UINT)i, 0, &Identifier);
        }

        _snprintf(keystr, 255, "video_adapter_%d_driver_version_high", i);
        pMap->Add(YYStrDup(keystr), (double)Identifier.DriverVersion.HighPart, NULL);

        _snprintf(keystr, 255, "video_adapter_%d_driver_version_low", i);
        pMap->Add(YYStrDup(keystr), (double)Identifier.DriverVersion.LowPart, NULL);

        _snprintf(keystr, 255, "video_adapter_%d_device_identifier", i);
        const GUID& g = Identifier.DeviceIdentifier;
        _snprintf(
            valuestr,
            255,
            "{%08lX-%04hX-%04hX-%02X%02X-%02X%02X%02X%02X%02X%02X}",
            g.Data1,
            g.Data2,
            g.Data3,
            (unsigned int)g.Data4[0],
            (unsigned int)g.Data4[1],
            (unsigned int)g.Data4[2],
            (unsigned int)g.Data4[3],
            (unsigned int)g.Data4[4],
            (unsigned int)g.Data4[5],
            (unsigned int)g.Data4[6],
            (unsigned int)g.Data4[7]);
        pMap->Add(YYStrDup(keystr), 0.0, YYStrDup(valuestr));
    }

    return dsmap;
}

// ============================================================================
// Cloud stubs & Win32 MachineGuid UDID
// ============================================================================

void Cloud_String_Save(const char* _data, const char* _desc, PFUNC_async _async)
{
    (void)_data;
    (void)_desc;
    (void)_async;
}

void Cloud_Synchronise(PFUNC_async _async)
{
    (void)_async;
}

void YYUDID(char** _ppUDID)
{
    HKEY    hKey         = NULL;
    DWORD   dwType       = REG_SZ;
    DWORD   value_length = 1024;
    wchar_t rpath[1024];
    wchar_t rkey[1024];
    wchar_t value[1024];

    swprintf_s(rpath, 1024, L"SOFTWARE\\Microsoft\\Cryptography");
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, rpath, 0, KEY_READ | KEY_WOW64_64KEY, &hKey) == ERROR_SUCCESS)
    {
        value_length = 1024;
        swprintf_s(rkey, 1024, L"MachineGuid");
        LSTATUS qres = RegQueryValueExW(hKey, rkey, NULL, &dwType, (LPBYTE)value, &value_length);
        if (qres == ERROR_SUCCESS)
        {
            size_t len = wcslen(value);
            char* pOut = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
            *_ppUDID = pOut;
            wcstombs(pOut, value, len);
            pOut[len] = '\0';
        }
        RegCloseKey(hKey);
        if (qres == ERROR_SUCCESS)
        {
            return;
        }
    }

    *_ppUDID = (char*)YYStrDup("NOT SUPPORTED");
}

// ============================================================================
// Hardware telemetry helpers (Is64Bit, CountSetBits, GetCPUCount, JSON)
// ============================================================================

BOOL Is64Bit()
{
#if defined(_WIN64)
    return TRUE;
#else
    BOOL bIsWow64 = FALSE;
    fnIsWow64Process = (LPFN_ISWOW64PROCESS)GetProcAddress(GetModuleHandleW(L"kernel32"), "IsWow64Process");
    if (fnIsWow64Process != NULL)
    {
        fnIsWow64Process(GetCurrentProcess(), &bIsWow64);
    }
    return bIsWow64;
#endif
}

DWORD CountSetBits(ULONG_PTR bitMask)
{
    DWORD     count = 0;
    const int bits  = (int)(sizeof(ULONG_PTR) * 8);
    ULONG_PTR bit   = (ULONG_PTR)1 << (bits - 1);
    for (int i = 0; i < bits; ++i)
    {
        if ((bitMask & bit) != 0)
        {
            ++count;
        }
        bit >>= 1;
    }
    return count;
}

void GetCPUCount(int* _pNumProc, int* _pNumLogical)
{
    typedef BOOL (WINAPI* LPFN_GLPI)(PSYSTEM_LOGICAL_PROCESSOR_INFORMATION, PDWORD);
    LPFN_GLPI glpi = (LPFN_GLPI)GetProcAddress(GetModuleHandleW(L"kernel32"), "GetLogicalProcessorInformation");

    if (glpi == NULL)
    {
        SYSTEM_INFO sysinfo;
        GetSystemInfo(&sysinfo);
        *_pNumProc    = (int)sysinfo.dwNumberOfProcessors;
        *_pNumLogical = (int)sysinfo.dwNumberOfProcessors;
        return;
    }

    PSYSTEM_LOGICAL_PROCESSOR_INFORMATION buffer = NULL;
    DWORD returnLength = 0;
    while (!glpi(buffer, &returnLength))
    {
        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER)
        {
            printf("\nError %lu\n", GetLastError());
            if (buffer != NULL)
            {
                free(buffer);
            }
            return;
        }

        if (buffer != NULL)
        {
            free(buffer);
        }

        buffer = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION)malloc(returnLength);
        if (buffer == NULL)
        {
            printf("\nError: Allocation failure\n");
            return;
        }
    }

    int   processorCoreCount    = 0;
    DWORD logicalProcessorCount = 0;
    DWORD byteOffset            = 0;
    PSYSTEM_LOGICAL_PROCESSOR_INFORMATION ptr = buffer;

    while (byteOffset + sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION) <= returnLength)
    {
        switch (ptr->Relationship)
        {
            case RelationProcessorCore:
                ++processorCoreCount;
                logicalProcessorCount += CountSetBits(ptr->ProcessorMask);
                break;

            case RelationNumaNode:
            case RelationCache:
            case RelationProcessorPackage:
                break;

            default:
                printf("\nError: Unsupported LOGICAL_PROCESSOR_RELATIONSHIP value.\n");
                break;
        }
        byteOffset += sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION);
        ++ptr;
    }

    free(buffer);
    *_pNumProc    = processorCoreCount;
    *_pNumLogical = (int)logicalProcessorCount;
}

const char* GetOSSpecificJSON()
{
    YYStrBuilderYY sb;
    sb.Add("");

    int  CPUInfo[4] = { 0, 0, 0, 0 };
    char CPUBrandString[64];
    memset(CPUBrandString, 0, sizeof(CPUBrandString));

    __cpuid(CPUInfo, (int)0x80000000u);
    unsigned int nExIds = (unsigned int)CPUInfo[0];
    for (unsigned int i = 0x80000000u; i <= nExIds; ++i)
    {
        __cpuid(CPUInfo, (int)i);
        if (i == 0x80000002u)
        {
            memcpy(CPUBrandString, CPUInfo, sizeof(CPUInfo));
        }
        else if (i == 0x80000003u)
        {
            memcpy(CPUBrandString + 16, CPUInfo, sizeof(CPUInfo));
        }
        else if (i == 0x80000004u)
        {
            memcpy(CPUBrandString + 32, CPUInfo, sizeof(CPUInfo));
        }
    }

    sb.AddFormat("\"cpu\" : \"%s\",", CPUBrandString);

    int numProc    = 0;
    int numLogical = 0;
    GetCPUCount(&numProc, &numLogical);
    sb.AddFormat("\"cpuN\" : \"%d,%d\",", numProc, numLogical);

    sb.AddFormat("\"w64\" : \"%s\",", Is64Bit() ? "64" : "32");

    MEMORYSTATUSEX mem;
    memset(&mem, 0, sizeof(mem));
    mem.dwLength = sizeof(mem);
    GlobalMemoryStatusEx(&mem);
    sb.AddFormat("\"phyM\" : \"0x%016llx\",", (unsigned long long)mem.ullAvailPhys);
    sb.AddFormat("\"ldM\" : \"%lu\",", mem.dwMemoryLoad);

    YYStrBuilderYY adap;
    adap.Add("");
    for (int n = Graphics::m_AdapterCount - 1; n >= 0; --n)
    {
        const cAdapter& a = Graphics::m_pAdapters[n];
        adap.Add("(");
        adap.AddFormat("%d,%d,", (int)a.m_Width, (int)a.m_Height);
        adap.AddFormat("%d,%d,", (int)a.m_Frequency, (int)a.m_BPP);
        adap.AddFormat("'%s',", a.m_Description);
        DWORD dwRam = 0;
        GetVideoMemoryViaWMI(a.m_hMonitor, &dwRam);
        adap.AddFormat("0x%08x,", dwRam);
        adap.Add(")");
    }

    sb.AddFormat("\"mon\" : \"%d,%s\",", Graphics::m_AdapterCount, adap.answer());
    return _strdup(sb.answer());
}
