// ============================================================================
// Files/Function/Mac/YoYo_FunctionsM.cpp
// macOS platform implementations and stubs for YoYo runtime functions
// (orientation, display metrics, multi-device mouse, ads, Facebook, UDID,
// and macOS hardware/OpenGL JSON reporting).
// ============================================================================

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysctl.h>

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#endif

#include "Platform/common.h"
#include "Platform/YYStrBuilder.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Function/YoYo_Functions.h"
#include "Mac_Runner/UDID/UDID.h"

extern const char* g_pBundleID;
extern const char* g_pBundleVersion;
extern int         g_DeviceWidth;
extern int         g_DeviceHeight;

extern void F_CheckMouseButton_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device);
extern void F_CheckMouseButtonPressed_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device);
extern void F_CheckMouseButtonReleased_Common(RValue& Result, CInstance* selfinst, CInstance* otherinst, int button, int device);

extern "C" int GetOrientation()
{
    return 0;
}

void UpdateYoYoFunctionsM()
{
}

void QuitYoYoFunctionsM()
{
}

void InitYoYoFunctionsM()
{
    Set_AchievementSystem(AreOnlineAchievementsAvailable());
}

void InitYoYoConstantsM()
{
}

void AdsSetup(char* userid)
{
    (void)userid;
}

void MoveAd(int _x, int _y, int _num)
{
    (void)_x; (void)_y; (void)_num;
}

double EnableAdServing(int _x, int _y, int _num)
{
    (void)_x; (void)_y; (void)_num;
    return 0.0;
}

double DisableAdServing(int slot)
{
    (void)slot;
    return 0.0;
}

void AdsEvent(char* ident)
{
    (void)ident;
}

void AdsPreload(char* ident)
{
    (void)ident;
}

double LeaveRating(char* _pTextString, const char* _pYES, const char* _pNO, const char* _pURL)
{
    (void)_pTextString; (void)_pYES; (void)_pNO; (void)_pURL;
    return 0.0;
}

int AdDisplayWidth(int slot)
{
    (void)slot;
    return 0;
}

int AdDisplayHeight(int slot)
{
    (void)slot;
    return 0;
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

int FacebookLoginM(int _dsList, int _loginType)
{
    (void)_dsList; (void)_loginType;
    return 0;
}

int FacebookGraphRequestM(char* _graphPath, char* _httpMethod, int _dsMapParams, int _dsMapResponse)
{
    (void)_graphPath; (void)_httpMethod; (void)_dsMapParams; (void)_dsMapResponse;
    return 0;
}

int FacebookDialogM(char* _graphPath, int _dsMapParams, int _dsMapResponse)
{
    (void)_graphPath; (void)_dsMapParams; (void)_dsMapResponse;
    return 0;
}

int FacebookPostMessageM(char* _title, char* _caption, char* _message, char* _picture_url, char* _redirect_url, char* _actionname, char* _action_url)
{
    (void)_title; (void)_caption; (void)_message; (void)_picture_url;
    (void)_redirect_url; (void)_actionname; (void)_action_url;
    return 0;
}

int FacebookSendInviteM(char* _title, char* _message, char* _picture_url, char* _redirect_url, int _dsMapResponse)
{
    (void)_title; (void)_message; (void)_picture_url; (void)_redirect_url; (void)_dsMapResponse;
    return 0;
}

int FacebookLogoutM()
{
    return 0;
}

const char* FacebookUserIdM()
{
    return "";
}

const char* FacebookAccessTokenM()
{
    return "";
}

int FacebookInitM()
{
    return 0;
}

char* FacebookLoginStatusM()
{
    return (char*)"IDLE";
}

void RestrictOrientation(bool _landscape, bool _portrait, bool _landscapeFlipped, bool _portraitFlipped)
{
    (void)_landscape; (void)_portrait; (void)_landscapeFlipped; (void)_portraitFlipped;
}

void YYUDID(char** _ppUDID)
{
    char* udid = GetUDID();
    *_ppUDID   = (char*)YYStrDup(udid);
    free(udid);
}

const char* GetOSSpecificJSON()
{
    YYStrBuilderYY sb;
    sb.Add("");

    sb.AddFormat("\"bID\":\"%s\",", g_pBundleID);
    sb.AddFormat("\"bVer\":\"%s\",", g_pBundleVersion);

    char   buf[256];
    size_t len = sizeof(buf);
    buf[0] = '\0';
    if (sysctlbyname("machdep.cpu.brand_string", buf, &len, NULL, 0) != 0)
    {
        perror("GetOSSpecificJSON:: machdep.cpu.brand_string");
    }
    sb.AddFormat("\"cpu\":\"%s\",", buf);

    int    physCpu = 0;
    int    logCpu  = 0;
    size_t intLen  = sizeof(int);
    if (sysctlbyname("hw.physicalcpu", &physCpu, &intLen, NULL, 0) != 0)
    {
        perror("GetOSSpecificJSON:: hw.physicalcpu");
    }
    if (sysctlbyname("hw.logicalcpu", &logCpu, &intLen, NULL, 0) != 0)
    {
        perror("GetOSSpecificJSON:: hw.logicalcpu");
    }
    sb.AddFormat("\"cpuN\":\"%d,%d\",", physCpu, logCpu);

    uint64_t memSize = 0;
    size_t   memLen  = sizeof(memSize);
    if (sysctlbyname("hw.memsize", &memSize, &memLen, NULL, 0) != 0)
    {
        perror("GetOSSpecificJSON:: hw.memsize");
    }
    sb.AddFormat("\"phyM\":\"0x%016llx\",", (unsigned long long)memSize);

    len = sizeof(buf);
    buf[0] = '\0';
    if (sysctlbyname("hw.machine", buf, &len, NULL, 0) != 0)
    {
        perror("GetOSSpecificJSON:: hw.machine");
    }
    sb.AddFormat("\"w64\":\"%s\",", buf);

    char* pMonInfo = GetMonitorInfo();
    if (pMonInfo != NULL)
    {
        sb.AddFormat("\"mon\":\"%s\",", pMonInfo);
        free(pMonInfo);
    }

    const char* pGLVendor = (const char*)glGetString(GL_VENDOR);
    if (pGLVendor != NULL)
    {
        sb.AddFormat("\"glV\":\"%s\",", pGLVendor);
    }

    const char* pGLRenderer = (const char*)glGetString(GL_RENDERER);
    if (pGLRenderer != NULL)
    {
        sb.AddFormat("\"glR\":\"%s\",", pGLRenderer);
    }

    const char* pGLVersion = (const char*)glGetString(GL_VERSION);
    if (pGLVersion != NULL)
    {
        sb.AddFormat("\"glVer\":\"%s\",", pGLVersion);
    }

    return strdup(sb.answer());
}
