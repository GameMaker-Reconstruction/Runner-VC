// ============================================================================
// Files/Function/Mac/YoYo_GameCenter.mm
// macOS GameCenter/achievement/OpenFeint/cloud/analytics stubs and Cocoa
// system utilities (OpenURL, Os_Get_Info, locale, DPI, network reachability,
// OS version, DirectoryExists, and native NSOpenPanel / NSSavePanel dialogs).
// ============================================================================

#import <Cocoa/Cocoa.h>
#import <CoreServices/CoreServices.h>
#import <SystemConfiguration/SCNetworkReachability.h>

#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#endif

#include "Platform/common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_File.h"
#include "Files/Function/YoYo_Functions.h"

bool        g_GameCenterAuthenticated = false;
bool        g_LoggedIn                = false;
const char* g_pCurrentLanguageName    = NULL;
const char* g_pCurrentRegionName      = NULL;

void Achievement_Show(int type, char* optarg, int numarg)
{
    (void)type; (void)optarg; (void)numarg;
}

void Achievement_Show_Achievement()
{
}

void Achievement_Show_Leaderboard()
{
}

void Achievement_Show_Challenge_Notifications(int a, int b, int c)
{
    (void)a; (void)b; (void)c;
}

void Achievement_Get_Challenges()
{
}

void Achievement_Send_Challenge(char* to, char* challengeid, int score, int type, char* msg)
{
    (void)to; (void)challengeid; (void)score; (void)type; (void)msg;
}

void Achievement_Load_Leaderboard(char* ident, int minindex, int maxindex, int friendfilter)
{
    (void)ident; (void)minindex; (void)maxindex; (void)friendfilter;
}

void Achievement_Load_Friends()
{
}

void Achievement_Load_Pic(char* id)
{
    (void)id;
}

void Achievement_Event(char* id)
{
    (void)id;
}

void Achievement_Get_Info(char* id)
{
    (void)id;
}

void Achievement_Load_Progress()
{
}

void Achievement_Reset()
{
}

char* Achievement_PlayerID()
{
    return (char*)"player";
}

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

void Cloud_String_Save(const char* _data, const char* _desc, PFUNC_async _async)
{
    (void)_data; (void)_desc; (void)_async;
}

void Cloud_Synchronise(PFUNC_async _async)
{
    (void)_async;
}

double OpenURL(const char* _TheURL)
{
    NSString* urlString = [NSString stringWithUTF8String:_TheURL];
    NSURL*    url       = [NSURL URLWithString:urlString];
    [[NSWorkspace sharedWorkspace] openURL:url];
    return 0.0;
}

bool AreOnlineAchievementsAvailable()
{
    return false;
}

int Achievement_LoginStatus()
{
    return 0;
}

void Achievement_Login()
{
}

void Achievement_Logout()
{
    g_GameCenterAuthenticated = false;
}

bool Achievement_PostHiScore(eCacheType _type, const char* _pGroup, int _Value)
{
    (void)_type; (void)_pGroup; (void)_Value;
    return false;
}

bool Achievement_PostAchievement(eCacheType _type, const char* _pAchievementName, float _PercentageDone)
{
    (void)_type; (void)_pAchievementName; (void)_PercentageDone;
    return false;
}

void YoYo_CacheAchievement(const char* _pDestName, unsigned int* _pValue)
{
    (void)_pDestName; (void)_pValue;
}

void YoYo_ScoreAchievement(const char* _pDestName, unsigned int* _pValue)
{
    (void)_pDestName; (void)_pValue;
}

void YoYo_IncrementAchievement(const char* _pDestName, unsigned int* _pValue)
{
    (void)_pDestName; (void)_pValue;
}

void YoYo_OF_StartDashboard()
{
}

void YoYo_OF_AddAchievement(const char* _pId, const char* _pOFId)
{
    (void)_pId; (void)_pOFId;
}

void YoYo_OF_AddLeaderboard(const char* _pId, const char* _pOFId, eLeaderboardType _type)
{
    (void)_pId; (void)_pOFId; (void)_type;
}

void YoYo_OF_SendChallenge(const char* _pDefinition, const char* _pText, const char* _pData)
{
    (void)_pDefinition; (void)_pText; (void)_pData;
}

void YoYo_OF_SendInvite(const char* _pDefinition)
{
    (void)_pDefinition;
}

void YoYo_OF_SendSocial(const char* _pText, const char* _pSuggestedMessage, const char* _pImageName)
{
    (void)_pText; (void)_pSuggestedMessage; (void)_pImageName;
}

void YoYo_OF_SetURL(const char* _pURL)
{
    (void)_pURL;
}

const char* GetLanguageString()
{
    if (g_pCurrentLanguageName == NULL)
    {
        NSString* language  = [[NSLocale preferredLanguages] objectAtIndex:0];
        NSString* shortLang = [language substringWithRange:NSMakeRange(0, 2)];
        g_pCurrentLanguageName = strdup([shortLang UTF8String]);
    }
    return g_pCurrentLanguageName;
}

const char* GetRegionString()
{
    if (g_pCurrentRegionName == NULL)
    {
        NSLocale* locale      = [NSLocale currentLocale];
        NSString* countryCode = [locale objectForKey:NSLocaleCountryCode];
        g_pCurrentRegionName  = strdup([countryCode UTF8String]);
    }
    return g_pCurrentRegionName;
}

float GetDPIX()
{
    NSDictionary* description = [[[NSApplication sharedApplication] mainWindow] deviceDescription];
    NSSize        displayRes  = [[description objectForKey:NSDeviceResolution] sizeValue];
    return (float)displayRes.width;
}

float GetDPIY()
{
    NSDictionary* description = [[[NSApplication sharedApplication] mainWindow] deviceDescription];
    NSSize        displayRes  = [[description objectForKey:NSDeviceResolution] sizeValue];
    return (float)displayRes.height;
}

bool GetIsNetworkConnected()
{
    struct sockaddr_in zeroAddress;
    memset(&zeroAddress, 0, sizeof(zeroAddress));
    zeroAddress.sin_len    = sizeof(zeroAddress);
    zeroAddress.sin_family = AF_INET;

    SCNetworkReachabilityRef   reachability = SCNetworkReachabilityCreateWithAddress(NULL, (const struct sockaddr*)&zeroAddress);
    SCNetworkReachabilityFlags flags        = 0;
    if (reachability != NULL)
    {
        SCNetworkReachabilityGetFlags(reachability, &flags);
        CFRelease(reachability);
    }

    return (flags & (kSCNetworkReachabilityFlagsReachable | kSCNetworkReachabilityFlagsIsDirect)) != 0;
}

void YYPowersaveEnable(bool _enable)
{
    (void)_enable;
}

void YYLockOrientation(bool _enable)
{
    (void)_enable;
}

void YYAnalyticsEvent(const char* _pEvent)
{
    (void)_pEvent;
}

void YYAnalyticsEventExt(const char* _pEvent, int _argc, const SKeyValueNumber* _pKV)
{
    (void)_pEvent; (void)_argc; (void)_pKV;
}

double GetVersionM()
{
    SInt32 major  = 0;
    SInt32 minor  = 0;
    SInt32 bugfix = 0;

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    Gestalt(gestaltSystemVersionMajor, &major);
    Gestalt(gestaltSystemVersionMinor, &minor);
    Gestalt(gestaltSystemVersionBugFix, &bugfix);
#pragma clang diagnostic pop

    return (double)((major << 24) | ((minor & 0xFFF) << 12) | (bugfix & 0xFFF));
}

bool DirectoryExists(const String directory)
{
    BOOL           isDir       = NO;
    NSFileManager* fileManager = [[NSFileManager alloc] init];
    BOOL           exists      = [fileManager fileExistsAtPath:[NSString stringWithUTF8String:directory] isDirectory:&isDir];
    [fileManager release];
    return (exists != NO) && (isDir == YES);
}

static void parseFileFilter(NSString* ff, NSMutableArray* allowedFileTypes)
{
    NSString* stripped = [ff stringByReplacingOccurrencesOfString:@"*." withString:@""];
    if ([stripped containsString:@";"])
    {
        NSArray* exts = [stripped componentsSeparatedByString:@";"];
        for (NSUInteger i = 0; i < [exts count]; ++i)
        {
            [allowedFileTypes addObject:exts[i]];
            NSLog(@"filter extension=%@", exts[i]);
        }
    }
    else
    {
        [allowedFileTypes addObject:stripped];
        NSLog(@"filter extension=%@", stripped);
    }
}

NSMutableArray* parseFilterString(char* _filter)
{
    NSMutableArray* allowedFileTypes = [NSMutableArray array];

    NSLog(@"-------------------------------");
    NSLog(@"filters - original %s", _filter);

    NSString*  filterStr  = [NSString stringWithUTF8String:_filter];
    NSArray*   components = [filterStr componentsSeparatedByString:@"|"];
    NSUInteger count      = [components count];
    if (count == 0)
    {
        NSLog(@"WARNING: No file filters found '%s'\n", _filter);
        return nil;
    }

    if (count == 1)
    {
        NSString* first = components[0];
        if ([first isEqualToString:@"*"] ||
            [first isEqualToString:@"*."] ||
            [first isEqualToString:@"*.*"] ||
            [first isEqualToString:@".*"])
        {
            return nil;
        }
        parseFileFilter(first, allowedFileTypes);
    }
    else
    {
        for (NSUInteger i = 1; i < [components count]; i += 2)
        {
            parseFileFilter(components[i], allowedFileTypes);
        }
    }

    NSLog(@"-------------------------------");
    return allowedFileTypes;
}

char* YYGetOpenFileName(char* _filter, char* _filename, char* _directory, char* _title)
{
    NSOpenPanel* openDlg = [NSOpenPanel openPanel];

    if (_filename != NULL)
    {
        [openDlg setNameFieldStringValue:[NSString stringWithUTF8String:_filename]];
    }
    if (_title != NULL)
    {
        [openDlg setMessage:[NSString stringWithUTF8String:_title]];
    }
    if (_directory != NULL)
    {
        [openDlg setDirectoryURL:[NSURL fileURLWithPath:[NSString stringWithUTF8String:_directory] isDirectory:YES]];
    }
    if (_filter != NULL)
    {
        NSMutableArray* allowedFileTypes = parseFilterString(_filter);
        if ([allowedFileTypes count] > 0)
        {
            [openDlg setAllowedFileTypes:allowedFileTypes];
        }
    }

    [openDlg setCanChooseFiles:YES];

    char* result = NULL;
    if ([openDlg runModal] == NSModalResponseOK)
    {
        NSURL* url = [[openDlg URLs] firstObject];
        result = (char*)YYStrDup([[url path] UTF8String]);
    }

    NSLog(@"YYGetOpenFileName return = %s", result);
    return result;
}

char* YYGetSaveFileName(char* _filter, char* _filename, char* _directory, char* _title)
{
    NSSavePanel* saveDlg = [NSSavePanel savePanel];

    if (_filename != NULL)
    {
        [saveDlg setNameFieldStringValue:[NSString stringWithUTF8String:_filename]];
    }
    if (_title != NULL)
    {
        [saveDlg setMessage:[NSString stringWithUTF8String:_title]];
    }
    if (_directory != NULL)
    {
        [saveDlg setDirectoryURL:[NSURL fileURLWithPath:[NSString stringWithUTF8String:_directory] isDirectory:YES]];
    }
    if (_filter != NULL)
    {
        NSMutableArray* allowedFileTypes = parseFilterString(_filter);
        if ([allowedFileTypes count] > 0)
        {
            [saveDlg setAllowedFileTypes:allowedFileTypes];
        }
    }

    char* result = NULL;
    if ([saveDlg runModal] == NSModalResponseOK)
    {
        NSURL* url = [saveDlg URL];
        result = (char*)YYStrDup([[url path] UTF8String]);
    }

    NSLog(@"YYGetSaveFileName return = %s", result);
    return result;
}
