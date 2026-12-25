// ============================================================================
// Files/Function/YoYo_Functions.cpp
// Cross-platform YoYo runtime GML built-in functions: achievement cache and
// async queue, virtual keys, cloud save, URL opening, ads, OpenFeint / social,
// Facebook, OS/device/GUI metrics, Base64/MD5/SHA1, analytics, Windows Phone
// stubs, GML callback queue, platform stubs, constants, and OS built-in vars.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <strings.h>

#endif
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"
#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/Code/Code_Constant.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/VM.h"
#include "Files/Debug/Debug_NetworkInterface.h"
#include "Files/Function/YoYo_Functions.h"
#include "Files/Function/YoYo_InAppPurchases.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Script/Script_Main.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Support/Support_MD5.h"
#include "Files/Support/Support_SHA1.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Variable/Variable_Main.h"

// ============================================================================
// External declarations for peer / later-layer runtime helpers
// ============================================================================

extern "C" unsigned short utf8_extract_char(const char** _ppStr);
extern void CreateArray(RValue* _pVal, int _count, ...);
extern void InitJavaScriptFunctions();

// ============================================================================
// File-scope globals (22 external + 2 static)
// ============================================================================

float             g_AccelX                  = 0.0f;
float             g_AccelY                  = 0.0f;
float             g_AccelZ                  = 0.0f;

int               g_SocialActive            = 0;
bool              g_fKeypadOpen             = false;
bool              g_OSPauseEvent            = false;
bool              g_OSPauseEventRaised      = false;

static Mutex*     g_pGMPCallbackMutex       = NULL;
static int        g_GMLCallbackQueue        = -1;

int               g_CacheFileIndex          = 0;
SAchivementCache* g_pAchievementCache_First = NULL;
SAchivementCache* g_pAchievementCache_Last  = NULL;

bool              g_OnlineSystemAvailable   = false;
bool              g_CacheDirty              = false;
int               g_CacheCount              = 0;

Mutex*            g_pComsMutex              = NULL;
eComsState        g_ComsState               = eComsState_Ready;
SAchivementCache* g_pComsAchievement        = NULL;
int               g_SleepCount              = 0;

char*             g_pExecuteGame            = NULL;
char*             g_pExecuteGameDir         = NULL;
char*             g_pExitGame               = NULL;
char*             g_pExitDir                = NULL;
char*             g_pOrigName               = NULL;

// ============================================================================
// Achievement cache serialization & state machine
// ============================================================================

// ----------------------------------------------------------------------------
// WriteInt32 (0x007306d0)
// ----------------------------------------------------------------------------
void WriteInt32(unsigned int _val, unsigned char* _pFile, int* _pFileIndex)
{
    int idx = *_pFileIndex;
    _pFile[idx + 0] = (unsigned char)(_val & 0xFF);
    _pFile[idx + 1] = (unsigned char)((_val >> 8) & 0xFF);
    _pFile[idx + 2] = (unsigned char)((_val >> 16) & 0xFF);
    _pFile[idx + 3] = (unsigned char)((_val >> 24) & 0xFF);
    *_pFileIndex = idx + 4;
}

// ----------------------------------------------------------------------------
// WriteString (0x00730710)
// ----------------------------------------------------------------------------
void WriteString(const char* _pStr, unsigned char* _pFile, int* _pFileIndex)
{
    size_t len = strlen(_pStr) + 1;
    memcpy(&_pFile[*_pFileIndex], _pStr, len);
    *_pFileIndex += (int)len;
}

// ----------------------------------------------------------------------------
// FlushAchievementCache (0x00730750)
// ----------------------------------------------------------------------------
void FlushAchievementCache()
{
    int totalSize = 0;
    for (SAchivementCache* pCur = g_pAchievementCache_First; pCur != NULL; pCur = pCur->pNext)
    {
        totalSize += (int)strlen(pCur->pDestname) + 9;
    }

    if (Achievement_PlayerID() != NULL)
    {
        char filename[256];
        sprintf(filename, "%s%s", Achievement_PlayerID(), "achievementcache.dat");
        if (totalSize > 0)
        {
            unsigned char* pBuf = (unsigned char*)MemoryManager::Alloc(totalSize, "Files/Function/YoYo_Functions.cpp", 292, true);
            int fileIdx = 0;
            for (SAchivementCache* pCur = g_pAchievementCache_First; pCur != NULL; pCur = pCur->pNext)
            {
                WriteInt32((unsigned int)pCur->type, pBuf, &fileIdx);
                WriteString(pCur->pDestname, pBuf, &fileIdx);
                WriteInt32(pCur->reserved32, pBuf, &fileIdx);
            }
            LoadSave::WriteFile(filename, (const char*)pBuf, totalSize);
        }
    }

    g_CacheDirty = false;
}

// ----------------------------------------------------------------------------
// UnLinkCacheAchievement (0x007308b0)
// ----------------------------------------------------------------------------
void UnLinkCacheAchievement(SAchivementCache* _pAchievement)
{
    if (_pAchievement->pPrev != NULL)
    {
        _pAchievement->pPrev->pNext = _pAchievement->pNext;
    }
    else
    {
        g_pAchievementCache_First = _pAchievement->pNext;
    }

    if (_pAchievement->pNext != NULL)
    {
        _pAchievement->pNext->pPrev = _pAchievement->pPrev;
    }
    else
    {
        g_pAchievementCache_Last = _pAchievement->pPrev;
    }

    --g_CacheCount;
    g_CacheDirty = true;
}

// ----------------------------------------------------------------------------
// LinkCacheAchievementToEnd (0x007308f0)
// ----------------------------------------------------------------------------
void LinkCacheAchievementToEnd(SAchivementCache* _pAchievement)
{
    _pAchievement->pNext = NULL;
    _pAchievement->pPrev = NULL;
    if (g_pAchievementCache_Last != NULL)
    {
        g_pAchievementCache_Last->pNext = _pAchievement;
        _pAchievement->pPrev            = g_pAchievementCache_Last;
    }
    else
    {
        g_pAchievementCache_First = _pAchievement;
    }
    g_pAchievementCache_Last = _pAchievement;
    ++g_CacheCount;
    g_CacheDirty = true;
}

// ----------------------------------------------------------------------------
// DeleteCachedAchievement (0x00730930)
// ----------------------------------------------------------------------------
void DeleteCachedAchievement(SAchivementCache* _pAchievement)
{
    UnLinkCacheAchievement(_pAchievement);
    MemoryManager::Free(_pAchievement);
    FlushAchievementCache();
}

// ----------------------------------------------------------------------------
// UpdateAchievementCache (0x00730980)
// ----------------------------------------------------------------------------
void UpdateAchievementCache()
{
    if (!g_OnlineSystemAvailable || g_CacheCount == 0)
    {
        return;
    }

    g_pComsMutex->Lock();
    switch (g_ComsState)
    {
    case eComsState_Ready:
        if (g_pAchievementCache_First != NULL)
        {
            g_pComsAchievement = g_pAchievementCache_First;
            g_ComsState        = eComsState_Sending;
            switch (g_pAchievementCache_First->type)
            {
            case eCacheType_Score:
                Achievement_PostHiScore(eCacheType_Score, g_pAchievementCache_First->pDestname, g_pAchievementCache_First->Score);
                break;

            case eCacheType_Achievement:
            case eCacheType_Achievement_Increment:
                Achievement_PostAchievement(g_pAchievementCache_First->type, g_pAchievementCache_First->pDestname, g_pAchievementCache_First->Percentage);
                break;

            default:
                DeleteCachedAchievement(g_pAchievementCache_First);
                g_SleepCount = 600;
                g_ComsState  = eComsState_Sleep;
                break;
            }
        }
        break;

    case eComsState_Done:
        DeleteCachedAchievement(g_pComsAchievement);
        g_ComsState = eComsState_Ready;
        break;

    case eComsState_Error:
        g_SleepCount = 600;
        g_ComsState  = eComsState_Sleep;
        UnLinkCacheAchievement(g_pComsAchievement);
        LinkCacheAchievementToEnd(g_pComsAchievement);
        FlushAchievementCache();
        g_pComsAchievement = NULL;
        break;

    case eComsState_Sleep:
        if (g_SleepCount <= 0)
        {
            g_ComsState = eComsState_Ready;
        }
        else
        {
            --g_SleepCount;
        }
        break;

    default:
        break;
    }
    g_pComsMutex->Unlock();
}

// ----------------------------------------------------------------------------
// Set_AchievementSystem (0x00730bb0)
// ----------------------------------------------------------------------------
void Set_AchievementSystem(bool _enable)
{
    g_OnlineSystemAvailable = _enable;
}

// ----------------------------------------------------------------------------
// Get_AchievementSystem (0x00730bc0)
// ----------------------------------------------------------------------------
bool Get_AchievementSystem()
{
    return g_OnlineSystemAvailable;
}

// ----------------------------------------------------------------------------
// Threaded_UpdateComsState (0x00730bd0)
// ----------------------------------------------------------------------------
void Threaded_UpdateComsState(eComsState _state)
{
    g_ComsState = _state;
}

// ----------------------------------------------------------------------------
// AddAchievementCacheBlock (0x00730be0)
// ----------------------------------------------------------------------------
void AddAchievementCacheBlock(eCacheType _type, const char* _pDestName, unsigned int* _pValue)
{
    if (g_CacheCount > 2048)
    {
        return;
    }

    size_t len = strlen(_pDestName) + 1;
    SAchivementCache* pNode = (SAchivementCache*)MemoryManager::Alloc(sizeof(SAchivementCache) + len, "Files/Function/YoYo_Functions.cpp", 497, true);
    pNode->pNext     = NULL;
    pNode->pDestname = (char*)(pNode + 1);
    memcpy(pNode->pDestname, _pDestName, len);
    pNode->reserved32 = *_pValue;
    pNode->type       = _type;
    LinkCacheAchievementToEnd(pNode);
    FlushAchievementCache();
}

// ----------------------------------------------------------------------------
// Cache_ReadInt32 (0x00730cb0)
// ----------------------------------------------------------------------------
unsigned int Cache_ReadInt32(unsigned char* _pFile, int* _pFileIndex)
{
    int idx = *_pFileIndex;
    unsigned int val = ((unsigned int)_pFile[idx + 0])
                     | ((unsigned int)_pFile[idx + 1] << 8)
                     | ((unsigned int)_pFile[idx + 2] << 16)
                     | ((unsigned int)_pFile[idx + 3] << 24);
    *_pFileIndex = idx + 4;
    return val;
}

// ----------------------------------------------------------------------------
// Cache_ReadString (0x00730cf0)
// ----------------------------------------------------------------------------
const char* Cache_ReadString(unsigned char* _pFile, int* _pFileIndex)
{
    const char* pStr = (const char*)&_pFile[*_pFileIndex];
    *_pFileIndex += (int)strlen(pStr) + 1;
    return pStr;
}

// ----------------------------------------------------------------------------
// UpdateCache (0x00730d20)
// ----------------------------------------------------------------------------
bool UpdateCache(eCacheType _type, const char* _pDestName, unsigned int _pValue)
{
    (void)_type;
    (void)_pDestName;
    (void)_pValue;

    if (g_pAchievementCache_First == NULL && Achievement_PlayerID() != NULL)
    {
        char filename[256];
        sprintf(filename, "%s%s", Achievement_PlayerID(), "achievementcache.dat");
        int fileSize = 0;
        unsigned char* pData = (unsigned char*)LoadSave::ReadSaveFile(filename, &fileSize);
        if (pData != NULL)
        {
            g_CacheFileIndex = 0;
            while (g_CacheFileIndex < fileSize)
            {
                eCacheType type  = (eCacheType)Cache_ReadInt32(pData, &g_CacheFileIndex);
                const char* name = Cache_ReadString(pData, &g_CacheFileIndex);
                unsigned int val = Cache_ReadInt32(pData, &g_CacheFileIndex);
                AddAchievementCacheBlock(type, name, &val);
            }
            MemoryManager::Free(pData);
        }
    }
    return false;
}

// ----------------------------------------------------------------------------
// CacheAchievement (0x00730f20)
// ----------------------------------------------------------------------------
void CacheAchievement(eCacheType _type, const char* _pDestName, unsigned int* _pValue)
{
    UpdateCache(_type, _pDestName, *_pValue);
    AddAchievementCacheBlock(_type, _pDestName, _pValue);
}

// ============================================================================
// Virtual keyboard / on-screen key functions
// ============================================================================

// ----------------------------------------------------------------------------
// F_IO_AddVirtualKey (0x00730ff0)
// ----------------------------------------------------------------------------
void F_IO_AddVirtualKey(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    SVirtualKeyDef* pKey = AllocateVirtualKey();
    if (pKey != NULL)
    {
        pKey->x      = YYGetInt32(arg, 0);
        pKey->y      = YYGetInt32(arg, 1);
        pKey->w      = YYGetInt32(arg, 2);
        pKey->h      = YYGetInt32(arg, 3);
        pKey->key    = YYGetInt32(arg, 4);
        pKey->x2     = pKey->x + pKey->w;
        pKey->y2     = pKey->y + pKey->h;
        pKey->u      = 0;
        pKey->v      = 0;
        pKey->button = 0;
        pKey->flags  = VKEY_ACTIVE;
        Result.val   = (double)(pKey->index + 1);
    }
}

// ----------------------------------------------------------------------------
// F_IO_DeleteVirtualKey (0x007310c0)
// ----------------------------------------------------------------------------
void F_IO_DeleteVirtualKey(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int handle = YYGetInt32(arg, 0);
    int idx    = handle - 1;
    if (handle <= 0 || handle > g_NumSoftwareKeys)
    {
        Error_Show_Action("Illegal virtual key handle", false);
    }
    FreeVirtualKey(idx);
}

// ----------------------------------------------------------------------------
// F_IO_ShowVirtualKey (0x00731110)
// ----------------------------------------------------------------------------
void F_IO_ShowVirtualKey(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int handle = YYGetInt32(arg, 0);
    int idx    = handle - 1;
    if (handle <= 0 || handle > g_NumSoftwareKeys)
    {
        Error_Show_Action("Illegal virtual key handle", false);
    }
    g_pVirtualKeys[idx].flags |= VKEY_SHOWN;
}

// ----------------------------------------------------------------------------
// F_IO_HideVirtualKey (0x00731160)
// ----------------------------------------------------------------------------
void F_IO_HideVirtualKey(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int handle = YYGetInt32(arg, 0);
    int idx    = handle - 1;
    if (handle <= 0 || handle > g_NumSoftwareKeys)
    {
        Error_Show_Action("Illegal virtual key handle", false);
    }
    g_pVirtualKeys[idx].flags &= ~VKEY_SHOWN;
}

// ============================================================================
// Achievements & Cloud save functions
// ============================================================================

// ----------------------------------------------------------------------------
// F_YoYo_LoginAchievements (0x007311b0)
// ----------------------------------------------------------------------------
void F_YoYo_LoginAchievements(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Achievement_Login();
}

// ----------------------------------------------------------------------------
// F_YoYo_LogoutAchievements (0x007311c0)
// ----------------------------------------------------------------------------
void F_YoYo_LogoutAchievements(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Achievement_Logout();
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementsAvailable (0x007311d0)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementsAvailable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = g_OnlineSystemAvailable ? 1.0 : 0.0;
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementsShowAchievements (0x00731200)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementsShowAchievements(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Achievement_Show_Achievement();
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementsShow (0x00731210)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementsShow(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int type     = YYGetInt32(arg, 0);
    char* optarg = (char*)YYGetString(arg, 1);
    int numarg   = YYGetInt32(arg, 2);
    Achievement_Show(type, optarg, numarg);
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementsShowLeaderboards (0x00731270)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementsShowLeaderboards(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Achievement_Show_Leaderboard();
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementsLoadFriends (0x00731280)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementsLoadFriends(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Achievement_Load_Friends();
}

// ----------------------------------------------------------------------------
// F_YoYo_Achievement_GetPic (0x00731290)
// ----------------------------------------------------------------------------
void F_YoYo_Achievement_GetPic(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    char* id = (char*)YYGetString(arg, 0);
    Achievement_Load_Pic(id);
}

// ----------------------------------------------------------------------------
// F_YoYo_Achievement_GetInfo (0x007312c0)
// ----------------------------------------------------------------------------
void F_YoYo_Achievement_GetInfo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    char* id = (char*)YYGetString(arg, 0);
    Achievement_Get_Info(id);
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementLoadLeaderboard (0x00731300)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementLoadLeaderboard(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    char* ident      = (char*)YYGetString(arg, 0);
    int minindex     = YYGetInt32(arg, 1);
    int maxindex     = YYGetInt32(arg, 2);
    int friendfilter = YYGetInt32(arg, 3);
    Achievement_Load_Leaderboard(ident, minindex, maxindex, friendfilter);
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementLoadProgress (0x00731390)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementLoadProgress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    Achievement_Load_Progress();
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementSendChallenge (0x007313b0)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementSendChallenge(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    char* to          = (char*)YYGetString(arg, 0);
    char* challengeid = (char*)YYGetString(arg, 1);
    int score         = YYGetInt32(arg, 2);
    int type          = YYGetInt32(arg, 3);
    char* msg         = (char*)YYGetString(arg, 4);
    Achievement_Send_Challenge(to, challengeid, score, type, msg);
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementGetChallenges (0x00731460)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementGetChallenges(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Achievement_Get_Challenges();
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementShowChallengeNotifications (0x00731470)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementShowChallengeNotifications(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    // Preserved verbatim from original binary: arg index 0 is read for both a and b.
    int a = YYGetInt32(arg, 0);
    int b = YYGetInt32(arg, 0);
    int c = YYGetInt32(arg, 2);
    Achievement_Show_Challenge_Notifications(a, b, c);
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementReset (0x007314d0)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementReset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Achievement_Reset();
}

// ----------------------------------------------------------------------------
// CloudFuncAsync (0x007314e0)
// ----------------------------------------------------------------------------
int CloudFuncAsync(HTTP_REQ_CONTEXT* _pContext, void* _p, int* _pMap)
{
    (void)_p;

    char* pBuf = (char*)MemoryManager::Alloc(_pContext->nDownloadOffset + 2, "Files/Function/YoYo_Functions.cpp", 913, true);
    memcpy(pBuf, _pContext->pDownloadBuffer, _pContext->nDownloadOffset);
    pBuf[_pContext->nDownloadOffset]     = '\0';
    pBuf[_pContext->nDownloadOffset + 1] = '\0';

    const char* pError  = NULL;
    const char* pResult = NULL;
    const char* pDesc   = NULL;

    if (_pContext->httpStatus < 0)
    {
        pError = pBuf;
    }
    else if (_pContext->httpStatus == 0)
    {
        pDesc   = pBuf;
        pResult = pBuf + strlen(pBuf) + 1;
    }
    else
    {
        pResult = pBuf;
    }

    *_pMap = CreateDsMap(
        5,
        "id",           (double)_pContext->ID,         (const char*)NULL,
        "errorString",  0.0,                           pError,
        "resultString", 0.0,                           pResult,
        "status",       (double)_pContext->httpStatus, (const char*)NULL,
        "description",  0.0,                           pDesc
    );

    MemoryManager::Free(pBuf);
    return 67;
}

// ----------------------------------------------------------------------------
// F_YoYo_CloudFileSave (0x00731620)
// ----------------------------------------------------------------------------
void F_YoYo_CloudFileSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 2)
    {
        Error_Show_Action("Illegal argument count", false);
        return;
    }
    if (arg[0].kind != VALUE_STRING && arg[1].kind != VALUE_STRING)
    {
        Error_Show_Action("Illegal argument type", false);
        return;
    }

    const char* pName = YYGetString(arg, 0);
    char fullPath[1024];
    if (LoadSave::SaveFileExists(pName))
    {
        LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), pName);
    }
    else if (LoadSave::BundleFileExists(pName))
    {
        LoadSave::_GetBundleFileName(fullPath, sizeof(fullPath), pName);
    }
    else
    {
        dbg_csol.Output("ERROR!!! :: Failed to open file: %s\n", pName);
        return;
    }

    FILE* fp = fopen(fullPath, "rb");
    if (fp != NULL)
    {
        fseek(fp, 0, SEEK_END);
        size_t sz = (size_t)ftell(fp);
        fseek(fp, 0, SEEK_SET);
        char* pBuf = (char*)MemoryManager::Alloc(sz + 1, "Files/Function/YoYo_Functions.cpp", 1018, true);
        fread(pBuf, 1, sz, fp);
        pBuf[sz] = '\0';
        fclose(fp);

        double reqId = (double)g_HTTP_ID;
        const char* desc = YYGetString(arg, 1);
        Cloud_String_Save(pBuf, desc, CloudFuncAsync);
        Result.val = reqId;
        MemoryManager::Free(pBuf);
    }
    else
    {
        dbg_csol.Output("ERROR!!! :: Failed to open file: %s\n", fullPath);
    }
}

// ----------------------------------------------------------------------------
// F_YoYo_CloudStringSave (0x00731820)
// ----------------------------------------------------------------------------
void F_YoYo_CloudStringSave(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 2)
    {
        Error_Show_Action("Illegal argument count", false);
        return;
    }
    if (arg[0].kind != VALUE_STRING && arg[1].kind != VALUE_STRING)
    {
        Error_Show_Action("Illegal argument type", false);
        return;
    }

    double reqId     = (double)g_HTTP_ID;
    const char* data = YYGetString(arg, 0);
    const char* desc = YYGetString(arg, 1);
    Cloud_String_Save(data, desc, CloudFuncAsync);
    Result.val = reqId;
}

// ----------------------------------------------------------------------------
// F_YoYo_CloudSynchronise (0x007318e0)
// ----------------------------------------------------------------------------
void F_YoYo_CloudSynchronise(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    double reqId = (double)g_HTTP_ID;
    Cloud_Synchronise(CloudFuncAsync);
    Result.val = reqId;
}

// ----------------------------------------------------------------------------
// F_YoYo_AchievementEvent (0x00731930)
// ----------------------------------------------------------------------------
void F_YoYo_AchievementEvent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    dbg_csol.Output("Calling F_YoYo_AchievementEvent\n");
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    char* id = (char*)YYGetString(arg, 0);
    Achievement_Event(id);
}

// ----------------------------------------------------------------------------
// F_YoYo_PostAchievement (0x00731990)
// ----------------------------------------------------------------------------
void F_YoYo_PostAchievement(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 2)
    {
        Error_Show_Action("Illegal argument count", false);
        return;
    }
    if (arg[0].kind != VALUE_STRING || arg[1].kind != VALUE_REAL)
    {
        Error_Show_Action("Illegal argument type", false);
        return;
    }

    if (g_OnlineSystemAvailable)
    {
        union
        {
            float        f;
            unsigned int u;
        } val;
        val.f = YYGetFloat(arg, 1);
        const char* pName = YYGetString(arg, 0);
        YoYo_CacheAchievement(pName, &val.u);
    }
}

// ----------------------------------------------------------------------------
// F_YoYo_IncrementAchievement (0x00731a40)
// ----------------------------------------------------------------------------
void F_YoYo_IncrementAchievement(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 2)
    {
        Error_Show_Action("Illegal argument count", false);
        return;
    }
    if (arg[0].kind != VALUE_STRING || arg[1].kind != VALUE_REAL)
    {
        Error_Show_Action("Illegal argument type", false);
        return;
    }

    if (g_OnlineSystemAvailable)
    {
        union
        {
            float        f;
            unsigned int u;
        } val;
        val.f = YYGetFloat(arg, 1);
        const char* pName = YYGetString(arg, 0);
        YoYo_IncrementAchievement(pName, &val.u);
    }
}

// ----------------------------------------------------------------------------
// F_YoYo_PostScore (0x00731af0)
// ----------------------------------------------------------------------------
void F_YoYo_PostScore(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 2)
    {
        Error_Show_Action("Illegal argument count", false);
        return;
    }
    if (arg[0].kind != VALUE_STRING || arg[1].kind != VALUE_REAL)
    {
        Error_Show_Action("Illegal argument type", false);
        return;
    }

    if (g_OnlineSystemAvailable)
    {
        unsigned int score = (unsigned int)YYGetInt32(arg, 1);
        const char* pName  = YYGetString(arg, 0);
        YoYo_ScoreAchievement(pName, &score);
    }
}

// ============================================================================
// URL opening, advertising, clickable stubs, and ratings
// ============================================================================

// ----------------------------------------------------------------------------
// F_YoYo_GetDomain (0x00731ba0)
// ----------------------------------------------------------------------------
void F_YoYo_GetDomain(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    YYCreateString(&Result, "localhost");
}

// ----------------------------------------------------------------------------
// F_YoYo_OpenURL (0x00731bc0)
// ----------------------------------------------------------------------------
void F_YoYo_OpenURL(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1)
    {
        Error_Show_Action("Illegal argument count", false);
        return;
    }
    if (arg[0].kind != VALUE_STRING)
    {
        Error_Show_Action("Illegal argument type", false);
        return;
    }

    const char* pUrl = YYGetString(arg, 0);
    const char* pColon = strchr(pUrl, ':');
    if (pColon == NULL || (pColon - pUrl) == 1)
    {
        char fileUrl[1024];
        memset(fileUrl, 0, sizeof(fileUrl));
        strcpy(fileUrl, "file:/");
        size_t prefixLen = strlen(fileUrl);

        if (LoadSave::SaveFileExists(pUrl))
        {
            LoadSave::_GetSaveFileName(fileUrl + prefixLen, (int)(sizeof(fileUrl) - prefixLen), pUrl);
        }
        else if (LoadSave::BundleFileExists(pUrl))
        {
            LoadSave::_GetBundleFileName(fileUrl + prefixLen, (int)(sizeof(fileUrl) - prefixLen), pUrl);
        }
        else
        {
            Error_Show_Action("Protocol missing from URL. Should start with http, https, mailto etc or reference a saved or included file.", false);
            return;
        }

        if (fileUrl[prefixLen] != '\0')
        {
            Result.val = OpenURL(fileUrl);
            return;
        }
    }

    char schemeBuf[8];
    memcpy(schemeBuf, pUrl, 7);
    schemeBuf[7] = '\0';
    if (strcasecmp("file:/", schemeBuf) != 0)
    {
        Result.val = OpenURL(pUrl);
    }
    else
    {
        Error_Show_Action("file URI protocol not support.", false);
    }
}

// ----------------------------------------------------------------------------
// F_YoYo_OpenURL_full (0x00731d60)
// ----------------------------------------------------------------------------
void F_YoYo_OpenURL_full(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    F_YoYo_OpenURL(Result, selfinst, otherinst, (argc < 2) ? argc : 1, arg);
}

// ----------------------------------------------------------------------------
// F_YoYo_OpenURL_ext (0x00731d90)
// ----------------------------------------------------------------------------
void F_YoYo_OpenURL_ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    F_YoYo_OpenURL(Result, selfinst, otherinst, (argc < 2) ? argc : 1, arg);
}

// ----------------------------------------------------------------------------
// F_YoYo_EnableAds (0x00731dc0)
// ----------------------------------------------------------------------------
void F_YoYo_EnableAds(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    int x = YYGetInt32(arg, 0);
    int y = YYGetInt32(arg, 1);
    EnableAdServing(x, y, 0);
}

// ----------------------------------------------------------------------------
// Clickable button stubs (HTML5-only)
// ----------------------------------------------------------------------------
void F_BE_AddButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_BE_AddButtonExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_BE_ChangeImage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_BE_Change(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_BE_DeleteButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_BE_ExistsButton(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_BE_SetStyle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

// ----------------------------------------------------------------------------
// Advertising engagement, setup, interstitial, and banner controls
// ----------------------------------------------------------------------------
void F_YoYo_AdsEngagementAvailable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYoAdsEngagementActive(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYoAdsEngagementLaunch(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_YoYoAdsSetup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    char* userid = (char*)YYGetString(arg, 0);
    AdsSetup(userid);
}

void F_YoYoAdsRewardCallback(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
}

void F_YoYo_EnableAdsEx(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int x   = YYGetInt32(arg, 0);
    int y   = YYGetInt32(arg, 1);
    int num = YYGetInt32(arg, 2);
    EnableAdServing(x, y, num);
}

void F_YoYo_Ads_Interstitial_Available(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_Ads_Interstitial_Display(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_MoveAdsEx(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int num = YYGetInt32(arg, 2);
    if (num < 0 || num > 4)
    {
        Error_Show_Action("Illegal advertising slot number", false);
    }
    else
    {
        int x = YYGetInt32(arg, 0);
        int y = YYGetInt32(arg, 1);
        MoveAd(x, y, num);
    }
}

void F_YoYo_DisableAds(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int slot = YYGetInt32(arg, 0);
    if (slot < 0 || slot > 4)
    {
        Error_Show_Action("Illegal advertising slot number", false);
    }
    else
    {
        DisableAdServing(slot);
    }
}

void F_YoYo_AdsPreload(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    char* ident = (char*)YYGetString(arg, 0);
    AdsPreload(ident);
}

void F_YoYo_AdsEvent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    char* ident = (char*)YYGetString(arg, 0);
    AdsEvent(ident);
}

void F_YoYo_GetAdsWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int slot = YYGetInt32(arg, 0);
    if (slot < 0 || slot >= 5)
    {
        Error_Show_Action("Illegal advertising slot number", false);
    }
    else
    {
        Result.val = (double)AdDisplayWidth(slot);
    }
}

void F_YoYo_GetAdsHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int slot = YYGetInt32(arg, 0);
    if (slot < 0 || slot >= 5)
    {
        Error_Show_Action("Illegal advertising slot number", false);
    }
    else
    {
        Result.val = (double)AdDisplayHeight(slot);
    }
}

void F_YoYo_LeaveRating(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    char* pText      = (char*)YYGetString(arg, 0);
    const char* pYes = YYGetString(arg, 1);
    const char* pNo  = YYGetString(arg, 2);
    const char* pUrl = YYGetString(arg, 3);
    LeaveRating(pText, pYes, pNo, pUrl);
}

// ============================================================================
// Platform, device, timer, sensors, OS info, and config functions
// ============================================================================

double YoYo_GetPlatform_DoWork()
{
    return (double)ePlatform_Linux;
}

void F_YoYo_GetPlatform(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = YoYo_GetPlatform_DoWork();
}

void F_YoYo_GetDevice(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GetDeviceM();
}

void F_YoYo_GetCPUDetails(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GetCPUDetailsM();
}

void F_YoYo_GetTimer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Timing_Time();
}

void F_YoYo_GetTiltX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_AccelX;
}

void F_YoYo_GetTiltY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_AccelY;
}

void F_YoYo_GetTiltZ(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_AccelZ;
}

void F_YoYo_OsGetInfo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    int mapId = Os_Get_Info();
    CDS_Map* pMap = GetDsMap(mapId);

    char* pUdid = NULL;
    YYUDID(&pUdid);
    if (strcmp(pUdid, "NOT YET SUPPORTED") != 0)
    {
        char buf[2048];
        sprintf(buf, "%.*s", 2047, pUdid);
        pMap->Add("udid", 0.0, buf);
    }

    Result.kind = VALUE_REAL;
    Result.val  = (double)mapId;
}

void F_YoYo_GetConfig(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YYCreateString(&Result, g_pYoYoConfig);
}

// ============================================================================
// OpenFeint / social integration functions
// ============================================================================

void F_YoYo_OF_StartDashboard(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YoYo_OF_StartDashboard();
}

void F_YoYo_OF_AddAchievement(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* pId   = YYGetString(arg, 0);
    const char* pOFId = YYGetString(arg, 1);
    YoYo_OF_AddAchievement(pId, pOFId);
}

void F_YoYo_OF_AddLeaderboard(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst;
    const char* pId   = YYGetString(arg, 0);
    const char* pOFId = YYGetString(arg, 1);
    if (argc == 3)
    {
        eLeaderboardType type = (eLeaderboardType)YYGetInt32(arg, 2);
        YoYo_OF_AddLeaderboard(pId, pOFId, type);
    }
    else
    {
        YoYo_OF_AddLeaderboard(pId, pOFId, eLT_TimeMinsSecs);
    }
}

void F_YoYo_OF_SendChallenge(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* pDef  = YYGetString(arg, 0);
    const char* pText = YYGetString(arg, 1);
    const char* pData = YYGetString(arg, 2);
    YoYo_OF_SendChallenge(pDef, pText, pData);
}

void F_YoYo_OF_SendInvite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* pDef = YYGetString(arg, 0);
    YoYo_OF_SendInvite(pDef);
}

void F_YoYo_OF_SendSocial(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* pText = YYGetString(arg, 0);
    const char* pMsg  = YYGetString(arg, 1);
    const char* pImg  = YYGetString(arg, 2);
    YoYo_OF_SendSocial(pText, pMsg, pImg);
}

void F_YoYo_OF_SetURL(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    const char* pUrl = YYGetString(arg, 0);
    YoYo_OF_SetURL(pUrl);
}

void F_YoYo_OF_AcceptChallenge(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    char* pStr = YoYo_OF_AcceptChallenge();
    YYCreateString(&Result, pStr);
}

void F_YoYo_Achievement_IsOnline(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)Achievement_LoginStatus();
}

void F_YoYo_OF_SendChallengeResult(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    eChallengeResult res = (eChallengeResult)YYGetInt32(arg, 0);
    const char* desc     = YYGetString(arg, 1);
    YoYo_OF_SendChallengeResult(res, desc);
}

void F_YoYo_IsKeypadOpen(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = g_fKeypadOpen ? 1.0 : 0.0;
}

void F_YoYo_GetSessionKey(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_CheckSecurity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

// ============================================================================
// Facebook integration functions
// ============================================================================

void F_YoYo_FacebookInit(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)FacebookInitM();
}

void F_YoYo_FacebookLogin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int dsList    = YYGetInt32(arg, 0);
    int loginType = YYGetInt32(arg, 1);
    Result.val    = (double)FacebookLoginM(dsList, loginType);
}

void F_YoYo_FacebookLoginStatus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    char* pStatus = FacebookLoginStatusM();
    YYCreateString(&Result, pStatus);
}

void F_YoYo_FacebookGraphRequest(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    char* graphPath  = (char*)YYGetString(arg, 0);
    char* httpMethod = (char*)YYGetString(arg, 1);
    int dsMapParams  = YYGetInt32(arg, 2);
    int dsMapResp    = YYGetInt32(arg, 3);
    Result.val       = (double)FacebookGraphRequestM(graphPath, httpMethod, dsMapParams, dsMapResp);
}

void F_YoYo_FacebookDialog(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    char* graphPath = (char*)YYGetString(arg, 0);
    int dsMapParams = YYGetInt32(arg, 1);
    int dsMapResp   = YYGetInt32(arg, 2);
    Result.val      = (double)FacebookDialogM(graphPath, dsMapParams, dsMapResp);
}

void F_YoYo_FacebookNull(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_FacebookPostMessage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    char* title       = (char*)YYGetString(arg, 0);
    char* caption     = (char*)YYGetString(arg, 1);
    char* message     = (char*)YYGetString(arg, 2);
    char* pictureUrl  = (char*)YYGetString(arg, 3);
    char* redirectUrl = (char*)YYGetString(arg, 4);
    char* actionName  = (char*)YYGetString(arg, 5);
    char* actionUrl   = (char*)YYGetString(arg, 6);
    Result.val        = (double)FacebookPostMessageM(title, caption, message, pictureUrl, redirectUrl, actionName, actionUrl);
}

void F_YoYo_FacebookSendInvite(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    char* title       = (char*)YYGetString(arg, 0);
    char* message     = (char*)YYGetString(arg, 1);
    char* pictureUrl  = (char*)YYGetString(arg, 2);
    char* redirectUrl = (char*)YYGetString(arg, 3);
    int dsMapResp     = YYGetInt32(arg, 4);
    Result.val        = (double)FacebookSendInviteM(title, message, pictureUrl, redirectUrl, dsMapResp);
}

void F_YoYo_FacebookUserId(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YYCreateString(&Result, FacebookUserIdM());
}

void F_YoYo_FacebookAccessToken(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YYCreateString(&Result, FacebookAccessTokenM());
}

void F_YoYo_FacebookLogout(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)FacebookLogoutM();
}

void F_YoYo_FacebookCheckPermission(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
}

void F_YoYo_FacebookRequestReadPermissions(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
}

void F_YoYo_FacebookRequestPublishPermissions(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
}

// ============================================================================
// OS pause, focus, raw mouse, locale, permissions, DPI, and GUI layer sizing
// ============================================================================

void F_YoYo_OSPauseEvent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = g_OSPauseEvent ? 1.0 : 0.0;
}

void F_YoYo_OSHasFocus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 1.0;
}

void F_CodeIsCompiled(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 1.0;
}

extern "C" void RaiseOSPauseEvent()
{
    g_OSPauseEventRaised = true;
}

void RaiseOSPauseEvent_Metro(bool bPause)
{
    if (bPause)
    {
        g_OSPauseEventRaised = true;
    }
    else
    {
        g_OSPauseEvent       = false;
        g_OSPauseEventRaised = false;
        if (!g_bWaitForDebuggerConnect && !DebuggerIsConnected())
        {
            Run_Paused = false;
        }
    }
}

void UpdateOSEvents()
{
    if (g_OSPauseEventRaised)
    {
        dbg_csol.Output("Pause event has been registered for this frame\n");
        g_OSPauseEvent       = true;
        g_OSPauseEventRaised = false;
    }
    else if (g_OSPauseEvent)
    {
        dbg_csol.Output("Pause event has been unregistered\n");
        g_OSPauseEvent = false;
    }
}

int GetRawMouseX(int _mouseDevice)
{
    if (_mouseDevice >= 0 && _mouseDevice <= 10)
    {
        return g_MousePosX[_mouseDevice];
    }
    return 0;
}

int GetRawMouseY(int _mouseDevice)
{
    if (_mouseDevice >= 0 && _mouseDevice <= 10)
    {
        return g_MousePosY[_mouseDevice];
    }
    return 0;
}

void F_YoYo_MouseXRaw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GetRawMouseX(YYGetInt32(arg, 0));
}

void F_YoYo_MouseYRaw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GetRawMouseY(YYGetInt32(arg, 0));
}

void F_YoYo_GetLanguage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YYCreateString(&Result, GetLanguageString());
}

void F_YoYo_GetRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YYCreateString(&Result, GetRegionString());
}

void F_YoYo_RequestPermission(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_CheckPermission(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_GetDPIX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GetDPIX();
}

void F_YoYo_GetDPIY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)GetDPIY();
}

void F_YoYo_SetGUISize(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    g_GUI_Width    = YYGetInt32(arg, 0);
    g_GUI_Height   = YYGetInt32(arg, 1);
    g_GUI_Maximise = false;
    g_GUI_Xoffset  = 2147483648.0f;
    g_GUI_Yoffset  = 2147483648.0f;
    g_GUI_X_Scale  = 1.0f;
    g_GUI_Y_Scale  = 1.0f;
    if (g_InGUI_Zone)
    {
        Calc_GUI_Scale();
    }

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_YoYo_SetGUIMaximise(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst;

    g_GUI_Maximise = true;
    g_GUI_Xoffset  = 2147483648.0f;
    g_GUI_Yoffset  = 2147483648.0f;
    g_GUI_X_Scale  = 1.0f;
    g_GUI_Y_Scale  = 1.0f;
    g_GUI_Width    = -1;
    g_GUI_Height   = -1;

    if (argc > 0)
    {
        g_GUI_X_Scale = YYGetFloat(arg, 0);
        if (argc >= 2)
        {
            g_GUI_Y_Scale = YYGetFloat(arg, 1);
            if (argc >= 3)
            {
                g_GUI_Xoffset = YYGetFloat(arg, 2);
                if (argc >= 4)
                {
                    g_GUI_Yoffset = YYGetFloat(arg, 3);
                }
            }
        }
    }

    if (g_InGUI_Zone)
    {
        Calc_GUI_Scale();
    }
}

void F_YoYo_GetGUIWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (g_GUI_Width < 0) ? GetBrowserWidthM() : (double)g_GUI_Width;
}

void F_YoYo_GetGUIHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (g_GUI_Height < 0) ? GetBrowserHeightM() : (double)g_GUI_Height;
}

// ============================================================================
// Base64, MD5, SHA1, network status, power/orientation, and analytics
// ============================================================================

void F_YoYo_Base64Encode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* pStr = YYGetString(arg, 0);
    size_t len       = strlen(pStr);
    size_t outLen    = (size_t)((int)(4 * len) / 3 + 4);
    char* pOut       = (char*)alloca(outLen);
    memset(pOut, 0, outLen);
    base64_encode(pStr, (unsigned int)len, pOut);
    YYCreateString(&Result, pOut);
}

void F_YoYo_Base64Decode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* pStr = YYGetString(arg, 0);
    size_t outLen    = (size_t)((int)(3 * strlen(pStr)) / 4 + 4);
    char* pOut       = (char*)alloca(outLen);
    base64_decode(pStr, outLen, pOut, true);
    YYCreateString(&Result, pOut);
}

void F_YoYo_MD5Unicode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* pStr = YYGetString(arg, 0);
    int len = (int)strlen(pStr);
    unsigned short* pWide = (unsigned short*)alloca((size_t)(len + 1) * sizeof(unsigned short));

    const char* pC = pStr;
    for (int i = 0; i < len; ++i)
    {
        pWide[i] = utf8_extract_char(&pC);
    }
    pWide[len] = 0;

    MD5_CTX mdContext;
    MD5Init(&mdContext);
    MD5Update(&mdContext, (unsigned char*)pWide, (unsigned int)(2 * len));
    MD5Final(&mdContext);

    char* pHex = (char*)MemoryManager::Alloc(33, "Files/Function/YoYo_Functions.cpp", 2440, true);
    for (int i = 0; i < 16; ++i)
    {
        sprintf(&pHex[i * 2], "%02x", mdContext.digest[i]);
    }
    YYCreateString(&Result, pHex);
    MemoryManager::Free(pHex);
}

void F_YoYo_MD5Utf8(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* pStr = YYGetString(arg, 0);
    MD5_CTX mdContext;
    MD5Init(&mdContext);
    MD5Update(&mdContext, (unsigned char*)pStr, (unsigned int)strlen(pStr));
    MD5Final(&mdContext);

    char* pHex = (char*)MemoryManager::Alloc(33, "Files/Function/YoYo_Functions.cpp", 2458, true);
    for (int i = 0; i < 16; ++i)
    {
        sprintf(&pHex[i * 2], "%02x", mdContext.digest[i]);
    }
    YYCreateString(&Result, pHex);
    MemoryManager::Free(pHex);
}

void F_YoYo_MD5File(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* pName = YYGetString(arg, 0);
    bool inBundle = LoadSave::BundleFileExists(pName);
    bool inSave   = LoadSave::SaveFileExists(pName);

    char* pHex = NULL;
    if (inBundle || inSave)
    {
        MD5_CTX mdContext;
        MD5Init(&mdContext);

        char buf[2048];
        if (inSave)
        {
            LoadSave::_GetSaveFileName(buf, sizeof(buf), pName);
            FILE* fp = fopen(buf, "rb");
            fseek(fp, 0, SEEK_END);
            unsigned int remaining = (unsigned int)ftell(fp);
            fseek(fp, 0, SEEK_SET);
            while (remaining != 0)
            {
                size_t toRead = (remaining > sizeof(buf)) ? sizeof(buf) : remaining;
                size_t got    = fread(buf, 1, toRead, fp);
                if (got == 0)
                {
                    break;
                }
                MD5Update(&mdContext, (unsigned char*)buf, (unsigned int)got);
                remaining -= (unsigned int)got;
            }
            fclose(fp);
        }
        else
        {
            LoadSave::_GetBundleFileName(buf, sizeof(buf), pName);
            HYYFILE hFile = LoadSave::fopen(buf, "rb");
            MD5Update(&mdContext, hFile->pBuff->GetBuffer(), (unsigned int)hFile->pBuff->GetSize());
            LoadSave::fclose(hFile);
        }

        MD5Final(&mdContext);
        pHex = (char*)MemoryManager::Alloc(33, "Files/Function/YoYo_Functions.cpp", 2536, true);
        for (int i = 0; i < 16; ++i)
        {
            sprintf(&pHex[i * 2], "%02x", mdContext.digest[i]);
        }
    }

    YYCreateString(&Result, pHex);
}

void F_YoYo_IsNetworkConnected(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = GetIsNetworkConnected() ? 1.0 : 0.0;
}

void F_YoYo_SHA1Unicode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* pStr = YYGetString(arg, 0);
    int len = (int)strlen(pStr);
    unsigned short* pWide = (unsigned short*)alloca((size_t)(len + 1) * sizeof(unsigned short));

    const char* pC = pStr;
    for (int i = 0; i < len; ++i)
    {
        pWide[i] = utf8_extract_char(&pC);
    }
    pWide[len] = 0;

    SHA1Context context;
    SHA1Reset(&context);
    SHA1Input(&context, (const unsigned char*)pWide, (unsigned int)(2 * len));
    SHA1Result(&context);

    char* pHex = (char*)MemoryManager::Alloc(45, "Files/Function/YoYo_Functions.cpp", 2571, true);
    sprintf(pHex + 0,  "%08x", context.Message_Digest[0]);
    sprintf(pHex + 8,  "%08x", context.Message_Digest[1]);
    sprintf(pHex + 16, "%08x", context.Message_Digest[2]);
    sprintf(pHex + 24, "%08x", context.Message_Digest[3]);
    sprintf(pHex + 32, "%08x", context.Message_Digest[4]);
    YYCreateString(&Result, pHex);
    MemoryManager::Free(pHex);
}

void F_YoYo_SHA1Utf8(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* pStr = YYGetString(arg, 0);
    SHA1Context context;
    SHA1Reset(&context);
    SHA1Input(&context, (const unsigned char*)pStr, (unsigned int)strlen(pStr));
    SHA1Result(&context);

    char* pHex = (char*)MemoryManager::Alloc(45, "Files/Function/YoYo_Functions.cpp", 2589, true);
    sprintf(pHex + 0,  "%08x", context.Message_Digest[0]);
    sprintf(pHex + 8,  "%08x", context.Message_Digest[1]);
    sprintf(pHex + 16, "%08x", context.Message_Digest[2]);
    sprintf(pHex + 24, "%08x", context.Message_Digest[3]);
    sprintf(pHex + 32, "%08x", context.Message_Digest[4]);
    YYCreateString(&Result, pHex);
    MemoryManager::Free(pHex);
}

void F_YoYo_SHA1File(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    const char* pName = YYGetString(arg, 0);
    bool inBundle = LoadSave::BundleFileExists(pName);
    bool inSave   = LoadSave::SaveFileExists(pName);

    char* pHex = NULL;
    if (inBundle || inSave)
    {
        SHA1Context context;
        SHA1Reset(&context);

        char buf[2048];
        if (inSave)
        {
            LoadSave::_GetSaveFileName(buf, sizeof(buf), pName);
            FILE* fp = fopen(buf, "rb");
            fseek(fp, 0, SEEK_END);
            unsigned int remaining = (unsigned int)ftell(fp);
            fseek(fp, 0, SEEK_SET);
            while (remaining != 0)
            {
                size_t toRead = (remaining > sizeof(buf)) ? sizeof(buf) : remaining;
                size_t got    = fread(buf, 1, toRead, fp);
                if (got == 0)
                {
                    break;
                }
                SHA1Input(&context, (const unsigned char*)buf, (unsigned int)got);
                remaining -= (unsigned int)got;
            }
            fclose(fp);
        }
        else
        {
            LoadSave::_GetBundleFileName(buf, sizeof(buf), pName);
            HYYFILE hFile = LoadSave::fopen(buf, "rb");
            SHA1Input(&context, hFile->pBuff->GetBuffer(), (unsigned int)hFile->pBuff->GetSize());
            LoadSave::fclose(hFile);
        }

        SHA1Result(&context);
        pHex = (char*)MemoryManager::Alloc(45, "Files/Function/YoYo_Functions.cpp", 2667, true);
        sprintf(pHex + 0,  "%08x", context.Message_Digest[0]);
        sprintf(pHex + 8,  "%08x", context.Message_Digest[1]);
        sprintf(pHex + 16, "%08x", context.Message_Digest[2]);
        sprintf(pHex + 24, "%08x", context.Message_Digest[3]);
        sprintf(pHex + 32, "%08x", context.Message_Digest[4]);
    }

    YYCreateString(&Result, pHex);
}

void F_YoYo_PowersaveEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    YYPowersaveEnable(YYGetBool(arg, 0));
}

void F_YoYo_LockOrientation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (YYGetInt32(arg, 0) <= 0)
    {
        RestrictOrientation(
            g_DefaultOrient_landscape != 0,
            g_DefaultOrient_portrait != 0,
            g_DefaultOrient_landscapeFlipped != 0,
            g_DefaultOrient_portraitFlipped != 0
        );
    }
    else
    {
        int orient = GetOrientation();
        RestrictOrientation(orient == 0, orient == 1, orient == 2, orient == 3);
    }
}

void F_YoYo_AnalyticsEvent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    YYAnalyticsEvent(YYGetString(arg, 0));
}

void F_YoYo_AnalyticsEventExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst;

    const char* pEvent = YYGetString(arg, 0);
    int rem = argc - 1;
    int maxPairs = rem / 2;
    SKeyValueNumber* pBase = (SKeyValueNumber*)alloca((size_t)(maxPairs > 0 ? maxPairs : 1) * sizeof(SKeyValueNumber));
    SKeyValueNumber* pCur  = pBase;

    bool malformed = false;
    int idx = 1;
    while (rem > 1)
    {
        if (arg[idx].kind == VALUE_STRING && arg[idx + 1].kind == VALUE_REAL)
        {
            pCur->pKey    = YYGetString(arg, idx);
            pCur->dbValue = YYGetReal(arg, idx + 1);
            ++pCur;
        }
        else
        {
            malformed = true;
        }
        idx += 2;
        rem -= 2;
    }

    if (malformed)
    {
        Error_Show("malformed analytics parameter must be string, number pair", false);
        return;
    }

    if (pCur == pBase)
    {
        YYAnalyticsEvent(pEvent);
    }
    else
    {
        YYAnalyticsEventExt(pEvent, (int)(pCur - pBase), pBase);
    }
}

// ============================================================================
// Windows Phone tile & license stubs
// ============================================================================

void F_YoYo_WinPhone_License_Trial(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
}

void F_YoYo_WinPhone_SetTile_Common_Title(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_title( title )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Common_Count(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
}

void F_YoYo_WinPhone_SetTile_Flip_BackTitle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_back_title( title )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Flip_BackContent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_back_content( content )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Flip_BackContentWide(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_back_content_wide( content )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Flip_FrontImage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_front_image( filename )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Flip_FrontImageSmall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_front_image_small( filename )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Flip_FrontImageWide(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_front_image_wide( filename )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Flip_BackImage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_back_image( filename )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Flip_BackImageWide(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_back_image_wide( filename )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Iconic_BackgroundColour(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
}

void F_YoYo_WinPhone_SetTile_Iconic_IconImage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_icon_image( filename )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Iconic_SmallIconImage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_small_icon_image( filename )\n");
    }
}

void F_YoYo_WinPhone_SetTile_Iconic_WideContent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
}

void F_YoYo_WinPhone_SetTile_Cycle_CycleImages(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc >= 1 && argc <= 9 && arg[0].kind == VALUE_STRING)
    {
        for (int i = 0; i < argc; ++i)
        {
            if (arg[i].kind == VALUE_STRING)
            {
                const char* pName = YYGetString(arg, i);
                char* pCopy = (char*)alloca(strlen(pName) + 1);
                strcpy(pCopy, pName);
            }
        }
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_cycle_images( filename1, filename2, ... up to filename9 )\n");
        Error_Show_Action("Illegal argument count", false);
    }
}

void F_YoYo_WinPhone_SetTile_Cycle_SmallBackgroundImage(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    if (argc == 1 && arg[0].kind == VALUE_STRING)
    {
        dbg_csol.Output("Windows Phone functionality not supported on this platform\n");
    }
    else
    {
        dbg_csol.Output("incorrect arguments to winphone_tile_small_background_image( filename )\n");
    }
}

// ============================================================================
// Application surface, GUI mouse conversion, YoYo Player, and extension stubs
// ============================================================================

void F_GMLReleaseMode(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    SetDebugMode(YYGetReal(arg, 0) < 0.5);
}

void F_GMLApplicationSurfaceDrawEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_Application_Surface_Autodraw = (YYGetReal(arg, 0) > 0.5);
}

void F_AppSurfaceEnable(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (g_AppSurfaceEnabled)
    {
        g_OldApplicationWidth  = g_ApplicationWidth;
        g_OldApplicationHeight = g_ApplicationHeight;
    }
    g_AppSurfaceEnabled = (YYGetReal(arg, 0) > 0.5);
}

void F_AppSurfaceIsEnabled(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_AppSurfaceEnabled;
}

void ConvertRawToGUI(float _x, float _y, float& _outX, float& _outY)
{
    _outX = (_y * g_ScreenToGUITransform.m[4]) + (_x * g_ScreenToGUITransform.m[0]) + g_ScreenToGUITransform.m[12];
    _outY = (_y * g_ScreenToGUITransform.m[5]) + (_x * g_ScreenToGUITransform.m[1]) + g_ScreenToGUITransform.m[13];
}

void F_MouseXToGUI(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int dev = YYGetInt32(arg, 0);
    if (dev >= 0 && dev <= 9)
    {
        float outX = 0.0f;
        float outY = 0.0f;
        ConvertRawToGUI((float)g_MousePosX[dev], (float)g_MousePosY[dev], outX, outY);
        Result.kind = VALUE_REAL;
        Result.val  = (double)floorf(outX);
    }
}

void F_MouseYToGUI(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    int dev = YYGetInt32(arg, 0);
    if (dev >= 0 && dev <= 9)
    {
        float outX = 0.0f;
        float outY = 0.0f;
        ConvertRawToGUI((float)g_MousePosX[dev], (float)g_MousePosY[dev], outX, outY);
        Result.kind = VALUE_REAL;
        Result.val  = (double)floorf(outY);
    }
}

void F_PlayerGetLaunchArgs(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YYCreateString(&Result, g_pPlayerLaunchArg);
}

void F_PlayerRestarted(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = g_FirstRun ? 0.0 : 1.0;
}

void F_PlayerRun(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;

    const char* pGame = YYGetString(arg, 0);
    const char* pDir  = YYGetString(arg, 1);

    char gamePath[1024];
    if (LoadSave::SaveFileExists(pGame) || !LoadSave::BundleFileExists(pGame))
    {
        LoadSave::_GetSaveFileName(gamePath, sizeof(gamePath), pGame);
    }
    else
    {
        LoadSave::_GetBundleFileName(gamePath, sizeof(gamePath), pGame);
    }

    char nextSaveDir[1024];
    LoadSave::_GetSaveFileName(nextSaveDir, sizeof(nextSaveDir), pDir);
    g_pNextSaveDirectory = (char*)YYStrDup(nextSaveDir);

    char prevSaveDir[1024];
    LoadSave::_GetSaveFileName(prevSaveDir, sizeof(prevSaveDir), GetSavePrePend());
    g_pPrevSaveDirectory = (char*)YYStrDup(prevSaveDir);

    g_pExecuteGame = (char*)YYStrDup(gamePath);
    g_pExitGame    = (char*)YYStrDup(g_pOrigName);

    dbg_csol.Output("Launching game from yyg_player_run..\n");
}

void F_ApplicationGetPos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;

    int left = 0, top = 0, right = 0, bottom = 0;
    Get_FullScreenOffset(left, top, right, bottom);
    CreateArray(&Result, 4, (double)left, (double)top, (double)right, (double)bottom);
}

void F_ExtensionStubFuncReal(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
}

void F_ExtensionStubFuncString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    YYCreateString(&Result, (const char*)NULL);
}

// ============================================================================
// Built-in OS & browser read-only variable getters
// ============================================================================

bool GET_YoYo_GetDevice(CInstance* inst, int ind, RValue* Result)
{
    (void)inst; (void)ind;
    Result->kind = VALUE_REAL;
    Result->val  = (double)GetDeviceM();
    return true;
}

bool GET_YoYo_GetOSVersion(CInstance* inst, int ind, RValue* Result)
{
    (void)inst; (void)ind;
    Result->kind = VALUE_REAL;
    Result->val  = GetVersionM();
    return true;
}

bool GET_YoYo_GetOSBrowser(CInstance* inst, int ind, RValue* Result)
{
    (void)inst; (void)ind;
    Result->kind = VALUE_REAL;
    Result->val  = -1.0;
    return true;
}

bool GET_YoYo_GetBrowserWidth(CInstance* inst, int ind, RValue* Result)
{
    (void)inst; (void)ind;
    Result->kind = VALUE_REAL;
    Result->val  = GetBrowserWidthM();
    return true;
}

bool GET_YoYo_GetBrowserHeight(CInstance* inst, int ind, RValue* Result)
{
    (void)inst; (void)ind;
    Result->kind = VALUE_REAL;
    Result->val  = GetBrowserHeightM();
    return true;
}

bool GET_YoYo_GetPlatform(CInstance* inst, int ind, RValue* Result)
{
    (void)inst; (void)ind;
    Result->kind = VALUE_REAL;
    Result->val  = YoYo_GetPlatform_DoWork();
    return true;
}

// ============================================================================
// Thread-safe GML script callback queue
// ============================================================================

void GMLCallback(int _gmlScript, int _argc, RValue* _argv)
{
    g_pGMPCallbackMutex->Lock();
    if (g_GMLCallbackQueue == -1)
    {
        g_GMLCallbackQueue = DsQueueCreate();
    }

    DsQueueEnqueue(g_GMLCallbackQueue, 1, (double)_gmlScript, (const char*)NULL);
    DsQueueEnqueue(g_GMLCallbackQueue, 1, (double)_argc, (const char*)NULL);

    for (int i = 0; i < _argc; ++i)
    {
        const char* pStr = NULL;
        if ((_argv[i].kind & MASK_KIND_RVALUE) == VALUE_STRING && _argv[i].pRefString != NULL)
        {
            pStr = _argv[i].pRefString->get();
        }
        DsQueueEnqueue(g_GMLCallbackQueue, 1, _argv[i].val, pStr);
    }

    g_pGMPCallbackMutex->Unlock();
}

void ProcessGMLCallbacks()
{
    g_pGMPCallbackMutex->Lock();
    if (g_GMLCallbackQueue != -1 && DsQueueSize(g_GMLCallbackQueue) > 0)
    {
        do
        {
            RValue res;
            memset(&res, 0, sizeof(res));
            DsQueueDequeue(g_GMLCallbackQueue, res);
            if (res.kind == VALUE_REAL && res.val >= 0.0)
            {
                int scriptId = (int)res.val;
                res.ptr = NULL;
                DsQueueDequeue(g_GMLCallbackQueue, res);
                int argc = (int)res.val;

                RValue* pArgs = (argc > 0) ? (RValue*)alloca((size_t)argc * sizeof(RValue)) : NULL;
                DynamicArrayOfRValue darr;
                darr.length = argc;
                darr.arr    = pArgs;

                for (int i = 0; i < argc; ++i)
                {
                    res.ptr = NULL;
                    DsQueueDequeue(g_GMLCallbackQueue, res);
                    COPY_RValue(&pArgs[i], &res);
                }

                Script_Perform(scriptId, NULL, NULL, argc, &res, &darr);
                if (Code_Error_Occured)
                {
                    Error_Show_Action(Code_Error_String->get(), false);
                }
            }
        }
        while (DsQueueSize(g_GMLCallbackQueue) > 0);
    }
    g_pGMPCallbackMutex->Unlock();
}

// ============================================================================
// Unsupported platform function stub & lifecycle routines
// ============================================================================

void F_Platform_Function_Not_Supported(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

void UpdateYoYoFunctions()
{
    UpdateYoYoFunctionsM();
    UpdateAchievementCache();
    UpdateOSEvents();
}

void QuitYoYoFunctions()
{
    FlushAchievementCache();
    QuitYoYoFunctionsM();
}

// ============================================================================
// InitYoYoFunctions (0x00734c90)
// ============================================================================
void InitYoYoFunctions()
{
    g_pComsMutex              = new Mutex();
    g_pAchievementCache_First = NULL;
    g_pGMPCallbackMutex       = new Mutex();

    UpdateCache((eCacheType)0, NULL, 0);
    InitIAPFunctions();
    InitYoYoFunctionsM();

    Function_Add("YoYo_AddVirtualKey",                      F_IO_AddVirtualKey,                             5,  false);
    Function_Add("YoYo_DeleteVirtualKey",                   F_IO_DeleteVirtualKey,                          1,  false);
    Function_Add("YoYo_ShowVirtualKey",                     F_IO_ShowVirtualKey,                            1,  false);
    Function_Add("YoYo_HideVirtualKey",                     F_IO_HideVirtualKey,                            1,  false);
    Function_Add("virtual_key_add",                         F_IO_AddVirtualKey,                             5,  false);
    Function_Add("virtual_key_delete",                      F_IO_DeleteVirtualKey,                          1,  false);
    Function_Add("virtual_key_show",                        F_IO_ShowVirtualKey,                            1,  false);
    Function_Add("virtual_key_hide",                        F_IO_HideVirtualKey,                            1,  false);

    Function_Add("YoYo_LoginAchievements",                  F_YoYo_LoginAchievements,                       0,  false);
    Function_Add("YoYo_LogoutAchievements",                 F_YoYo_LogoutAchievements,                      0,  false);
    Function_Add("YoYo_PostAchievement",                    F_YoYo_PostAchievement,                         2,  false);
    Function_Add("YoYo_PostScore",                          F_YoYo_PostScore,                               2,  false);
    Function_Add("YoYo_AchievementsAvailable",              F_YoYo_AchievementsAvailable,                   0,  false);
    Function_Add("achievement_available",                   F_YoYo_AchievementsAvailable,                   0,  false);
    Function_Add("achievement_post_score",                  F_YoYo_PostScore,                               2,  false);
    Function_Add("achievement_post",                        F_YoYo_PostAchievement,                         2,  false);
    Function_Add("achievement_increment",                   F_YoYo_IncrementAchievement,                    2,  false);
    Function_Add("achievement_event",                       F_YoYo_AchievementEvent,                        1,  false);
    Function_Add("achievement_login",                       F_YoYo_LoginAchievements,                       0,  false);
    Function_Add("achievement_logout",                      F_YoYo_LogoutAchievements,                      0,  false);
    Function_Add("achievement_reset",                       F_YoYo_AchievementReset,                        0,  false);
    Function_Add("achievement_show_achievements",           F_YoYo_AchievementsShowAchievements,            0,  false);
    Function_Add("achievement_show",                        F_YoYo_AchievementsShow,                        2,  false);
    Function_Add("achievement_show_leaderboards",           F_YoYo_AchievementsShowLeaderboards,            0,  false);
    Function_Add("achievement_load_friends",                F_YoYo_AchievementsLoadFriends,                 0,  false);
    Function_Add("achievement_load_leaderboard",            F_YoYo_AchievementLoadLeaderboard,              4,  false);
    Function_Add("achievement_get_pic",                     F_YoYo_Achievement_GetPic,                      1,  false);
    Function_Add("achievement_get_info",                    F_YoYo_Achievement_GetInfo,                     1,  false);
    Function_Add("achievement_load_progress",               F_YoYo_AchievementLoadProgress,                 0,  false);
    Function_Add("achievement_send_challenge",              F_YoYo_AchievementSendChallenge,                5,  false);
    Function_Add("achievement_get_challenges",              F_YoYo_AchievementGetChallenges,                0,  false);
    Function_Add("achievement_show_challenge_notifications",F_YoYo_AchievementShowChallengeNotifications,   3,  false);

    Function_Add("cloud_file_save",                         F_YoYo_CloudFileSave,                           2,  true);
    Function_Add("cloud_string_save",                       F_YoYo_CloudStringSave,                         2,  true);
    Function_Add("cloud_synchronise",                       F_YoYo_CloudSynchronise,                        0,  true);

    Function_Add("YoYo_OpenURL",                            F_YoYo_OpenURL,                                 1,  false);
    Function_Add("YoYo_OpenURL_ext",                        F_YoYo_OpenURL_ext,                             2,  false);
    Function_Add("YoYo_OpenURL_full",                       F_YoYo_OpenURL_full,                            3,  false);
    Function_Add("url_open",                                F_YoYo_OpenURL,                                 1,  false);
    Function_Add("url_open_ext",                            F_YoYo_OpenURL_ext,                             2,  false);
    Function_Add("url_open_full",                           F_YoYo_OpenURL_full,                            3,  false);
    Function_Add("url_get_domain",                          F_YoYo_GetDomain,                               1,  false);

    Function_Add("YoYo_EnableAds",                          F_YoYo_EnableAds,                               5,  false);
    Function_Add("YoYo_DisableAds",                         F_YoYo_DisableAds,                              0,  false);
    Function_Add("YoYo_LeaveRating",                        F_YoYo_LeaveRating,                             4,  false);
    Function_Add("ads_enable",                              F_YoYo_EnableAdsEx,                             3,  false);
    Function_Add("ads_disable",                             F_YoYo_DisableAds,                              1,  false);
    Function_Add("ads_event",                               F_YoYo_AdsEvent,                                1,  false);
    Function_Add("ads_event_preload",                       F_YoYo_AdsPreload,                              1,  false);
    Function_Add("ads_get_display_width",                   F_YoYo_GetAdsWidth,                             1,  false);
    Function_Add("ads_get_display_height",                  F_YoYo_GetAdsHeight,                            1,  false);
    Function_Add("ads_move",                                F_YoYo_MoveAdsEx,                               3,  false);
    Function_Add("ads_interstitial_available",              F_YoYo_Ads_Interstitial_Available,              0,  false);
    Function_Add("ads_interstitial_display",                F_YoYo_Ads_Interstitial_Display,                0,  false);
    Function_Add("ads_engagement_available",                F_YoYo_AdsEngagementAvailable,                  1,  false);
    Function_Add("ads_engagement_launch",                   F_YoYoAdsEngagementLaunch,                      1,  false);
    Function_Add("ads_engagement_active",                   F_YoYoAdsEngagementActive,                      1,  false);
    Function_Add("ads_setup",                               F_YoYoAdsSetup,                                 2,  false);
    Function_Add("ads_set_reward_callback",                 F_YoYoAdsRewardCallback,                        1,  false);

    Function_Add("clickable_add",                           F_BE_AddButton,                                 6,  false);
    Function_Add("clickable_add_ext",                       F_BE_AddButtonExt,                              8,  false);
    Function_Add("clickable_change",                        F_BE_ChangeImage,                               4,  false);
    Function_Add("clickable_change_ext",                    F_BE_Change,                                    5,  false);
    Function_Add("clickable_delete",                        F_BE_DeleteButton,                              1,  false);
    Function_Add("clickable_exists",                        F_BE_ExistsButton,                              1,  false);
    Function_Add("clickable_set_style",                     F_BE_SetStyle,                                  2,  false);
    Function_Add("shop_leave_rating",                       F_YoYo_LeaveRating,                             4,  false);

    Function_Add("YoYo_GetTimer",                           F_YoYo_GetTimer,                                0,  false);
    Function_Add("YoYo_GetPlatform",                        F_YoYo_GetPlatform,                             0,  false);
    Function_Add("YoYo_GetDevice",                          F_YoYo_GetDevice,                               0,  false);
    Function_Add("YoYo_GetCPUDetails",                      F_YoYo_GetCPUDetails,                           0,  false);
    Function_Add("YoYo_GetConfig",                          F_YoYo_GetConfig,                               0,  false);
    Function_Add("YoYo_GetSessionKey",                      F_YoYo_GetSessionKey,                           0,  false);
    Function_Add("YoYo_CheckSecurity",                      F_YoYo_CheckSecurity,                           1,  false);
    Function_Add("get_timer",                               F_YoYo_GetTimer,                                0,  false);
    Function_Add("os_get_config",                           F_YoYo_GetConfig,                               0,  false);
    Function_Add("os_get_info",                             F_YoYo_OsGetInfo,                               0,  false);
    Function_Add("os_get_language",                         F_YoYo_GetLanguage,                             0,  false);
    Function_Add("os_get_region",                           F_YoYo_GetRegion,                               0,  false);
    Function_Add("os_request_permission",                   F_YoYo_RequestPermission,                       1,  false);
    Function_Add("os_check_permission",                     F_YoYo_CheckPermission,                         1,  false);
    Function_Add("code_is_compiled",                        F_CodeIsCompiled,                               0,  false);
    Function_Add("display_get_dpi_x",                       F_YoYo_GetDPIX,                                 0,  false);
    Function_Add("display_get_dpi_y",                       F_YoYo_GetDPIY,                                 0,  false);
    Function_Add("display_set_gui_size",                    F_YoYo_SetGUISize,                              2,  false);
    Function_Add("display_get_gui_width",                   F_YoYo_GetGUIWidth,                             0,  false);
    Function_Add("display_get_gui_height",                  F_YoYo_GetGUIHeight,                            0,  false);
    Function_Add("display_set_gui_maximise",                F_YoYo_SetGUIMaximise,                          2,  false);
    Function_Add("display_set_gui_maximize",                F_YoYo_SetGUIMaximise,                          2,  false);

    Function_Add("YoYo_OF_StartDashboard",                  F_YoYo_OF_StartDashboard,                       0,  false);
    Function_Add("YoYo_OF_AddAchievement",                  F_YoYo_OF_AddAchievement,                       2,  false);
    Function_Add("YoYo_OF_AddLeaderboard",                  F_YoYo_OF_AddLeaderboard,                       3,  false);
    Function_Add("YoYo_OF_SendChallenge",                   F_YoYo_OF_SendChallenge,                        3,  false);
    Function_Add("YoYo_OF_SendInvite",                      F_YoYo_OF_SendInvite,                           1,  false);
    Function_Add("YoYo_OF_SendSocial",                      F_YoYo_OF_SendSocial,                           3,  false);
    Function_Add("YoYo_OF_SetURL",                          F_YoYo_OF_SetURL,                               1,  false);
    Function_Add("YoYo_OF_AcceptChallenge",                 F_YoYo_OF_AcceptChallenge,                      0,  false);
    Function_Add("YoYo_OF_IsOnline",                        F_YoYo_Achievement_IsOnline,                    0,  false);
    Function_Add("YoYo_OF_SendChallengeResult",             F_YoYo_OF_SendChallengeResult,                  2,  false);
    Function_Add("openfeint_start",                         F_YoYo_OF_StartDashboard,                       0,  false);
    Function_Add("achievement_map_achievement",             F_YoYo_OF_AddAchievement,                       2,  false);
    Function_Add("achievement_map_leaderboard",             F_YoYo_OF_AddLeaderboard,                       3,  false);
    Function_Add("openfeint_send_challenge",                F_YoYo_OF_SendChallenge,                        3,  false);
    Function_Add("openfeint_send_invite",                   F_YoYo_OF_SendInvite,                           1,  false);
    Function_Add("openfeint_send_social",                   F_YoYo_OF_SendSocial,                           3,  false);
    Function_Add("openfeint_set_url",                       F_YoYo_OF_SetURL,                               1,  false);
    Function_Add("openfeint_accept_challenge",              F_YoYo_OF_AcceptChallenge,                      0,  false);
    Function_Add("achievement_login_status",                F_YoYo_Achievement_IsOnline,                    0,  false);
    Function_Add("openfeint_send_result",                   F_YoYo_OF_SendChallengeResult,                  2,  false);

    Function_Add("YoYo_MouseCheckButton",                   F_YoYo_MouseCheckButton,                        2,  false);
    Function_Add("YoYo_MouseCheckButtonPressed",            F_YoYo_MouseCheckButtonPressed,                 2,  false);
    Function_Add("YoYo_MouseCheckButtonReleased",           F_YoYo_MouseCheckButtonReleased,                2,  false);
    Function_Add("YoYo_MouseX",                             F_YoYo_MouseX,                                  1,  false);
    Function_Add("YoYo_MouseY",                             F_YoYo_MouseY,                                  1,  false);
    Function_Add("YoYo_MouseXRaw",                          F_YoYo_MouseXRaw,                               1,  false);
    Function_Add("YoYo_MouseYRaw",                          F_YoYo_MouseYRaw,                               1,  false);
    Function_Add("YoYo_GetTiltX",                           F_YoYo_GetTiltX,                                0,  false);
    Function_Add("YoYo_GetTiltY",                           F_YoYo_GetTiltY,                                0,  false);
    Function_Add("YoYo_GetTiltZ",                           F_YoYo_GetTiltZ,                                0,  false);
    Function_Add("YoYo_IsKeypadOpen",                       F_YoYo_IsKeypadOpen,                            0,  false);
    Function_Add("device_mouse_check_button",               F_YoYo_MouseCheckButton,                        2,  false);
    Function_Add("device_mouse_check_button_pressed",       F_YoYo_MouseCheckButtonPressed,                 2,  false);
    Function_Add("device_mouse_check_button_released",      F_YoYo_MouseCheckButtonReleased,                2,  false);
    Function_Add("device_mouse_x",                          F_YoYo_MouseX,                                  1,  false);
    Function_Add("device_mouse_y",                          F_YoYo_MouseY,                                  1,  false);
    Function_Add("device_mouse_raw_x",                      F_YoYo_MouseXRaw,                               1,  false);
    Function_Add("device_mouse_raw_y",                      F_YoYo_MouseYRaw,                               1,  false);
    Function_Add("device_mouse_x_to_gui",                   F_MouseXToGUI,                                  1,  false);
    Function_Add("device_mouse_y_to_gui",                   F_MouseYToGUI,                                  1,  false);
    Function_Add("device_get_tilt_x",                       F_YoYo_GetTiltX,                                0,  false);
    Function_Add("device_get_tilt_y",                       F_YoYo_GetTiltY,                                0,  false);
    Function_Add("device_get_tilt_z",                       F_YoYo_GetTiltZ,                                0,  false);
    Function_Add("device_is_keypad_open",                   F_YoYo_IsKeypadOpen,                            0,  false);

    Function_Add("facebook_init",                           F_YoYo_FacebookInit,                            0,  false);
    Function_Add("facebook_login",                          F_YoYo_FacebookLogin,                           2,  false);
    Function_Add("facebook_status",                         F_YoYo_FacebookLoginStatus,                     0,  false);
    Function_Add("facebook_graph_request",                  F_YoYo_FacebookGraphRequest,                    4,  false);
    Function_Add("facebook_dialog",                         F_YoYo_FacebookDialog,                          3,  false);
    Function_Add("facebook_logout",                         F_YoYo_FacebookLogout,                          0,  false);
    Function_Add("facebook_user_id",                        F_YoYo_FacebookUserId,                          0,  false);
    Function_Add("facebook_accesstoken",                    F_YoYo_FacebookAccessToken,                     0,  false);
    Function_Add("facebook_launch_offerwall",               F_YoYo_FacebookNull,                            1,  false);
    Function_Add("facebook_post_message",                   F_YoYo_FacebookPostMessage,                     7,  false);
    Function_Add("facebook_send_invite",                    F_YoYo_FacebookSendInvite,                      5,  false);
    Function_Add("facebook_check_permission",               F_YoYo_FacebookCheckPermission,                 1,  false);
    Function_Add("facebook_request_read_permissions",       F_YoYo_FacebookRequestReadPermissions,          1,  false);
    Function_Add("facebook_request_publish_permissions",    F_YoYo_FacebookRequestPublishPermissions,       1,  false);

    Function_Add("YoYo_OSPauseEvent",                       F_YoYo_OSPauseEvent,                            0,  false);
    Function_Add("os_is_paused",                            F_YoYo_OSPauseEvent,                            0,  false);
    Function_Add("window_has_focus",                        F_YoYo_OSHasFocus,                              0,  false);

    Function_Add("base64_encode",                           F_YoYo_Base64Encode,                            1,  false);
    Function_Add("base64_decode",                           F_YoYo_Base64Decode,                            1,  false);
    Function_Add("md5_string_unicode",                      F_YoYo_MD5Unicode,                              1,  false);
    Function_Add("md5_string_utf8",                         F_YoYo_MD5Utf8,                                 1,  false);
    Function_Add("md5_file",                                F_YoYo_MD5File,                                 1,  false);
    Function_Add("sha1_string_unicode",                     F_YoYo_SHA1Unicode,                             1,  false);
    Function_Add("sha1_string_utf8",                        F_YoYo_SHA1Utf8,                                1,  false);
    Function_Add("sha1_file",                               F_YoYo_SHA1File,                                1,  false);

    Function_Add("os_is_network_connected",                 F_YoYo_IsNetworkConnected,                      0,  false);
    Function_Add("os_powersave_enable",                     F_YoYo_PowersaveEnable,                         1,  false);
    Function_Add("os_lock_orientation",                     F_YoYo_LockOrientation,                         1,  false);
    Function_Add("analytics_event",                         F_YoYo_AnalyticsEvent,                          1,  false);
    Function_Add("analytics_event_ext",                     F_YoYo_AnalyticsEventExt,                      -1,  false);

    Function_Add("winphone_license_trial_version",          F_YoYo_WinPhone_License_Trial,                  0,  false);
    Function_Add("winphone_tile_title",                     F_YoYo_WinPhone_SetTile_Common_Title,           1,  false);
    Function_Add("winphone_tile_count",                     F_YoYo_WinPhone_SetTile_Common_Count,           1,  false);
    Function_Add("winphone_tile_back_title",                F_YoYo_WinPhone_SetTile_Flip_BackTitle,         1,  false);
    Function_Add("winphone_tile_back_content",              F_YoYo_WinPhone_SetTile_Flip_BackContent,       1,  false);
    Function_Add("winphone_tile_back_content_wide",         F_YoYo_WinPhone_SetTile_Flip_BackContentWide,   1,  false);
    Function_Add("winphone_tile_front_image",               F_YoYo_WinPhone_SetTile_Flip_FrontImage,        1,  false);
    Function_Add("winphone_tile_front_image_small",         F_YoYo_WinPhone_SetTile_Flip_FrontImageSmall,   1,  false);
    Function_Add("winphone_tile_front_image_wide",          F_YoYo_WinPhone_SetTile_Flip_FrontImageWide,    1,  false);
    Function_Add("winphone_tile_back_image",                F_YoYo_WinPhone_SetTile_Flip_BackImage,         1,  false);
    Function_Add("winphone_tile_back_image_wide",           F_YoYo_WinPhone_SetTile_Flip_BackImageWide,     1,  false);
    Function_Add("winphone_tile_background_color",          F_YoYo_WinPhone_SetTile_Iconic_BackgroundColour,1,  false);
    Function_Add("winphone_tile_background_colour",         F_YoYo_WinPhone_SetTile_Iconic_BackgroundColour,1,  false);
    Function_Add("winphone_tile_icon_image",                F_YoYo_WinPhone_SetTile_Iconic_IconImage,       1,  false);
    Function_Add("winphone_tile_small_icon_image",          F_YoYo_WinPhone_SetTile_Iconic_SmallIconImage,  1,  false);
    Function_Add("winphone_tile_wide_content",              F_YoYo_WinPhone_SetTile_Iconic_WideContent,     2,  false);
    Function_Add("winphone_tile_cycle_images",              F_YoYo_WinPhone_SetTile_Cycle_CycleImages,     -1,  false);
    Function_Add("winphone_tile_small_background_image",    F_YoYo_WinPhone_SetTile_Cycle_SmallBackgroundImage, 1, false);

    Function_Add("gml_release_mode",                        F_GMLReleaseMode,                               1,  true);
    Function_Add("application_surface_draw_enable",         F_GMLApplicationSurfaceDrawEnable,              1,  true);
    Function_Add("application_get_position",                F_ApplicationGetPos,                            0,  false);
    Function_Add("application_surface_enable",              F_AppSurfaceEnable,                             1,  true);
    Function_Add("application_surface_is_enabled",          F_AppSurfaceIsEnabled,                          0,  true);
    Function_Add("yyg_player_run",                          F_PlayerRun,                                    4,  false);
    Function_Add("yyg_player_restarted",                    F_PlayerRestarted,                              0,  false);
    Function_Add("yyg_player_launch_args",                  F_PlayerGetLaunchArgs,                          0,  false);
    Function_Add("extension_stubfunc_real",                 F_ExtensionStubFuncReal,                        0,  false);
    Function_Add("extension_stubfunc_string",               F_ExtensionStubFuncString,                      0,  false);

    // Console / platform-specific stub registrations
    Function_Add("ps4_share_screenshot_enable",                             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("ps4_share_video_enable",                                  F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_package_check_license",                           F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_get_user_count",                                  F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_get_user",                                        F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_get_activating_user",                             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_user_is_active",                                  F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_user_is_guest",                                   F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_user_is_signed_in",                               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_user_is_remote",                                  F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_gamedisplayname_for_user",                        F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_appdisplayname_for_user",                         F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_user_id_for_user",                                F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_agegroup_for_user",                               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_gamerscore_for_user",                             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_reputation_for_user",                             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_user_for_pad",                                    F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_pad_count_for_user",                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_pad_for_user",                                    F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_sponsor_for_user",                                F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_show_account_picker",                             F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_sprite_add_from_gamerpicture",                    F_Platform_Function_Not_Supported,  4, true);
    Function_Add("xboxone_show_profile_card_for_user",                      F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_generate_player_session_id",                      F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_set_savedata_user",                               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_get_savedata_user",                               F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_get_file_error",                                  F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_was_terminated",                                  F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_is_suspending",                                   F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_is_constrained",                                  F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_suspend",                                         F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_show_help",                                       F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_license_trial_version",                           F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_license_trial_user",                              F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_license_trial_time_remaining",                    F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxone_check_privilege",                                 F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxone_fire_event",                                      F_Platform_Function_Not_Supported, -1, true);
    Function_Add("xboxone_get_stats_for_user",                              F_Platform_Function_Not_Supported, -1, true);
    Function_Add("xboxone_stats_setup",                                     F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_stats_set_stat_real",                             F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxone_stats_set_stat_int",                              F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxone_stats_set_stat_string",                           F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxone_stats_delete_stat",                               F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_stats_get_stat",                                  F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_stats_get_stat_names",                            F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_stats_add_user",                                  F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_stats_remove_user",                               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_stats_flush_user",                                F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_stats_get_leaderboard",                           F_Platform_Function_Not_Supported,  6, true);
    Function_Add("xboxone_stats_get_social_leaderboard",                    F_Platform_Function_Not_Supported,  7, true);
    Function_Add("xboxone_achievements_set_progress",                       F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxone_set_rich_presence",                               F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxone_matchmaking_create",                              F_Platform_Function_Not_Supported,  4, true);
    Function_Add("xboxone_matchmaking_find",                                F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxone_matchmaking_start",                               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_matchmaking_stop",                                F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_matchmaking_session_get_users",                   F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_matchmaking_session_leave",                       F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_matchmaking_send_invites",                        F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxone_matchmaking_set_joinable_session",                F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_matchmaking_join_invite",                         F_Platform_Function_Not_Supported,  4, true);
    Function_Add("xboxone_matchmaking_join_session",                        F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxone_matchmaking_set_find_timeout",                    F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_chat_add_user_to_channel",                        F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_chat_remove_user_from_channel",                   F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxone_chat_set_muted",                                  F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_set_service_configuration_id",                    F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxone_read_player_leaderboard",                         F_Platform_Function_Not_Supported,  4, true);

    Function_Add("xboxlive_get_user_count",                                 F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxlive_get_user",                                       F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_get_activating_user",                            F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_user_is_active",                                 F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_user_is_guest",                                  F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_user_is_signed_in",                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_user_is_signing_in",                             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_user_is_remote",                                 F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_gamedisplayname_for_user",                       F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_appdisplayname_for_user",                        F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_gamertag_for_user",                              F_Platform_Function_Not_Supported, -1, true);
    Function_Add("xboxlive_user_id_for_user",                               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_agegroup_for_user",                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_gamerscore_for_user",                            F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_reputation_for_user",                            F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_user_for_pad",                                   F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_pad_count_for_user",                             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_pad_for_user",                                   F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_sponsor_for_user",                               F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_show_account_picker",                            F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_sprite_add_from_gamerpicture",                   F_Platform_Function_Not_Supported,  4, true);
    Function_Add("xboxlive_show_profile_card_for_user",                     F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_generate_player_session_id",                     F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxlive_read_player_leaderboard",                        F_Platform_Function_Not_Supported,  4, true);
    Function_Add("xboxlive_set_savedata_user",                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_get_savedata_user",                              F_Platform_Function_Not_Supported,  0, true);
    Function_Add("xboxlive_get_file_error",                                 F_Platform_Function_Not_Supported,  0, true);

    Function_Add("uwp_was_terminated",                                      F_Platform_Function_Not_Supported,  0, true);
    Function_Add("uwp_is_suspending",                                       F_Platform_Function_Not_Supported,  0, true);
    Function_Add("uwp_is_constrained",                                      F_Platform_Function_Not_Supported,  0, true);
    Function_Add("uwp_suspend",                                             F_Platform_Function_Not_Supported,  0, true);
    Function_Add("uwp_show_help",                                           F_Platform_Function_Not_Supported,  1, true);
    Function_Add("uwp_license_trial_version",                               F_Platform_Function_Not_Supported,  0, true);
    Function_Add("uwp_license_trial_user",                                  F_Platform_Function_Not_Supported,  0, true);
    Function_Add("uwp_license_trial_time_remaining",                        F_Platform_Function_Not_Supported,  0, true);
    Function_Add("uwp_check_privilege",                                     F_Platform_Function_Not_Supported,  3, true);

    Function_Add("xboxlive_fire_event",                                     F_Platform_Function_Not_Supported, -1, true);
    Function_Add("xboxlive_get_stats_for_user",                             F_Platform_Function_Not_Supported, -1, true);
    Function_Add("xboxlive_stats_setup",                                    F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_stats_set_stat_real",                            F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxlive_stats_set_stat_int",                             F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxlive_stats_set_stat_string",                          F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxlive_stats_delete_stat",                              F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_stats_get_stat",                                 F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_stats_get_stat_names",                           F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_stats_add_user",                                 F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_stats_remove_user",                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_stats_flush_user",                               F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_stats_get_leaderboard",                          F_Platform_Function_Not_Supported,  6, true);
    Function_Add("xboxlive_stats_get_social_leaderboard",                   F_Platform_Function_Not_Supported,  7, true);
    Function_Add("xboxlive_achievements_set_progress",                      F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxlive_set_rich_presence",                              F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxlive_matchmaking_create",                             F_Platform_Function_Not_Supported, -1, true);
    Function_Add("xboxlive_matchmaking_find",                               F_Platform_Function_Not_Supported, -1, true);
    Function_Add("xboxlive_matchmaking_start",                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_matchmaking_stop",                               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_matchmaking_session_get_users",                  F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_matchmaking_session_leave",                      F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_matchmaking_send_invites",                       F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxlive_matchmaking_set_joinable_session",               F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_matchmaking_join_invite",                        F_Platform_Function_Not_Supported,  4, true);
    Function_Add("xboxlive_matchmaking_join_session",                       F_Platform_Function_Not_Supported,  3, true);
    Function_Add("xboxlive_matchmaking_set_find_timeout",                   F_Platform_Function_Not_Supported,  1, true);
    Function_Add("xboxlive_chat_add_user_to_channel",                       F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_chat_remove_user_from_channel",                  F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_chat_set_muted",                                 F_Platform_Function_Not_Supported,  2, true);
    Function_Add("xboxlive_set_service_configuration_id",                   F_Platform_Function_Not_Supported,  1, true);

    Function_Add("psn_get_leaderboard_score_range",                         F_Platform_Function_Not_Supported,  4, true);
    Function_Add("psn_default_user_name",                                   F_Platform_Function_Not_Supported,  0, true);
    Function_Add("psn_name_for_pad",                                        F_Platform_Function_Not_Supported,  1, true);
    Function_Add("psn_unlock_trophy",                                       F_Platform_Function_Not_Supported,  2, true);
    Function_Add("psn_get_trophy_unlock_state",                             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("psn_init_np_libs",                                        F_Platform_Function_Not_Supported,  3, true);
    Function_Add("psn_exit_np_libs",                                        F_Platform_Function_Not_Supported,  0, true);
    Function_Add("psn_get_leaderboard_score",                               F_Platform_Function_Not_Supported,  2, true);
    Function_Add("psn_post_leaderboard_score",                              F_Platform_Function_Not_Supported,  3, true);
    Function_Add("psn_post_leaderboard_score_comment",                      F_Platform_Function_Not_Supported,  4, true);
    Function_Add("psn_check_np_availability",                               F_Platform_Function_Not_Supported,  2, true);
    Function_Add("psn_tick_error_dialog",                                   F_Platform_Function_Not_Supported,  0, true);
    Function_Add("psn_get_friends_scores",                                  F_Platform_Function_Not_Supported,  4, true);
    Function_Add("psn_name_for_user",                                       F_Platform_Function_Not_Supported,  1, true);
    Function_Add("psn_default_user",                                        F_Platform_Function_Not_Supported,  0, true);
    Function_Add("psn_user_for_pad",                                        F_Platform_Function_Not_Supported,  1, true);

    Function_Add("matchmaking_reset_create_params",                         F_Platform_Function_Not_Supported,  0, true);
    Function_Add("matchmaking_add_create_param",                            F_Platform_Function_Not_Supported,  2, true);
    Function_Add("matchmaking_session_create",                              F_Platform_Function_Not_Supported,  2, true);
    Function_Add("matchmaking_session_get_users",                           F_Platform_Function_Not_Supported,  1, true);
    Function_Add("matchmaking_session_get_owner",                           F_Platform_Function_Not_Supported,  1, true);
    Function_Add("matchmaking_session_set_closed",                          F_Platform_Function_Not_Supported,  1, true);
    Function_Add("matchmaking_session_set_open",                            F_Platform_Function_Not_Supported,  1, true);
    Function_Add("matchmaking_session_set_hidden",                          F_Platform_Function_Not_Supported,  1, true);
    Function_Add("matchmaking_reset_find_params",                           F_Platform_Function_Not_Supported,  0, true);
    Function_Add("matchmaking_add_find_param",                              F_Platform_Function_Not_Supported,  3, true);
    Function_Add("matchmaking_session_find",                                F_Platform_Function_Not_Supported,  0, true);
    Function_Add("matchmaking_session_join",                                F_Platform_Function_Not_Supported,  1, true);
    Function_Add("matchmaking_session_leave",                               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("matchmaking_session_update",                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("matchmaking_start",                                       F_Platform_Function_Not_Supported,  2, true);
    Function_Add("matchmaking_stop",                                        F_Platform_Function_Not_Supported,  0, true);
    Function_Add("matchmaking_session_invite_start",                        F_Platform_Function_Not_Supported,  1, true);
    Function_Add("matchmaking_send_invites_no_ui",                          F_Platform_Function_Not_Supported,  4, true);
    Function_Add("matchmaking_send_invites",                                F_Platform_Function_Not_Supported,  3, true);
    Function_Add("matchmaking_tick_invites",                                F_Platform_Function_Not_Supported,  0, true);
    Function_Add("matchmaking_join_invite",                                 F_Platform_Function_Not_Supported,  1, true);

    Function_Add("psn_np_check_plus",                                       F_Platform_Function_Not_Supported,  3, true);
    Function_Add("psn_np_commerce_dialog_open",                             F_Platform_Function_Not_Supported,  3, true);
    Function_Add("psn_np_commerce_dialog_tick",                             F_Platform_Function_Not_Supported,  0, true);
    Function_Add("psn_np_notify_plus_feature",                              F_Platform_Function_Not_Supported,  3, true);
    Function_Add("psn_set_content_restriction",                             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("psn_load_modules",                                        F_Platform_Function_Not_Supported,  0, true);
    Function_Add("psn_get_avatar_url",                                      F_Platform_Function_Not_Supported,  1, true);
    Function_Add("psn_get_tus_data",                                        F_Platform_Function_Not_Supported,  2, true);
    Function_Add("psn_set_tus_data",                                        F_Platform_Function_Not_Supported,  4, true);
    Function_Add("psn_get_tus_variable",                                    F_Platform_Function_Not_Supported,  2, true);
    Function_Add("psn_set_tus_variable",                                    F_Platform_Function_Not_Supported,  3, true);
    Function_Add("psn_delete_tus_data",                                     F_Platform_Function_Not_Supported,  2, true);
    Function_Add("psn_content_restriction_add",                             F_Platform_Function_Not_Supported,  2, true);
    Function_Add("psn_net_check",                                           F_Platform_Function_Not_Supported,  1, true);
    Function_Add("psn_setup_trophies",                                      F_Platform_Function_Not_Supported,  0, true);
    Function_Add("psn_tick",                                                F_Platform_Function_Not_Supported,  0, true);
    Function_Add("psn_init_trophy",                                         F_Platform_Function_Not_Supported,  1, true);
    Function_Add("psn_np_status",                                           F_Platform_Function_Not_Supported,  1, true);
    Function_Add("psn_show_error_dialog",                                   F_Platform_Function_Not_Supported,  1, true);
    Function_Add("psn_check_free_space",                                    F_Platform_Function_Not_Supported,  2, true);
    Function_Add("psn_get_entitlement_list",                                F_Platform_Function_Not_Supported,  0, true);

    Function_Add("video_open",                                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("video_close",                                             F_Platform_Function_Not_Supported,  0, true);
    Function_Add("video_draw",                                              F_Platform_Function_Not_Supported,  0, true);
    Function_Add("video_set_volume",                                        F_Platform_Function_Not_Supported,  1, true);

    Function_Add("switch_get_operation_mode",                               F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_get_performance_mode",                             F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_set_performance_config",                           F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_get_performance_config",                           F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_language_get_desired_language",                    F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_set_local_network_mode",                           F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_vibration_permitted",                   F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_controller_show_strap_guide",                      F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_controller_support_show",                          F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_controller_support_set_defaults",                  F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_controller_support_set_all",                       F_Platform_Function_Not_Supported,  8, true);
    Function_Add("switch_controller_support_set_show_explain_text",         F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_support_set_show_identification_colors",F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_support_set_show_identification_colours",F_Platform_Function_Not_Supported, 1, true);
    Function_Add("switch_controller_support_set_left_justify",              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_support_set_permit_joycon_dual",        F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_support_set_singleplayer_only",         F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_support_set_maintain_connections",      F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_support_set_player_min",                F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_support_set_player_max",                F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_support_set_explain_text",              F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_controller_support_get_player_count",              F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_controller_support_get_selected_id",               F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_controller_joycon_set_holdtype",                   F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_joycon_get_holdtype",                   F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_controller_joycon_left_connected",                 F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_joycon_right_connected",                F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_set_supported_styles",                  F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_get_supported_styles",                  F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_controller_vibrate_hd",                            F_Platform_Function_Not_Supported,  6, true);
    Function_Add("switch_controller_acceleration",                          F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_controller_angular_velocity",                      F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_controller_direction",                             F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_controller_angle",                                 F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_controller_set_handheld_activation_mode",          F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_controller_get_handheld_activation_mode",          F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_controller_is_at_rest",                            F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_screenshot_disable",                               F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_screenshot_enable",                                F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_screenshot_set_orientation",                       F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_recording_enable",                                 F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_recording_disable",                                F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_save_data_mount",                                  F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_save_data_commit",                                 F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_save_data_unmount",                                F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_theme_set",                                        F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_add_ssl_certificate",                              F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_accounts_get_accounts",                            F_Platform_Function_Not_Supported,  0, true);
    Function_Add("switch_accounts_get_nickname",                            F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_accounts_open_user",                               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_accounts_close_user",                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_accounts_login_user",                              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_accounts_is_user_open",                            F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_accounts_select_account",                          F_Platform_Function_Not_Supported,  3, true);
    Function_Add("switch_irsensor_set_mode",                                F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_get_ambient_noise_level",                 F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_irsensor_common_config_set_all",                   F_Platform_Function_Not_Supported,  5, true);
    Function_Add("switch_irsensor_common_config_set_exposure_time",         F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_common_config_set_light_target",          F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_common_config_set_gain",                  F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_common_config_is_negative_image_used",    F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_cluster_config_set_defaults",             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_irsensor_cluster_config_set_window_of_interest",   F_Platform_Function_Not_Supported,  5, true);
    Function_Add("switch_irsensor_cluster_config_set_object_pixel_count_min",F_Platform_Function_Not_Supported, 2, true);
    Function_Add("switch_irsensor_cluster_config_set_object_pixel_count_max",F_Platform_Function_Not_Supported, 2, true);
    Function_Add("switch_irsensor_cluster_config_set_object_intensity_min", F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_cluster_config_set_external_light_filtering", F_Platform_Function_Not_Supported, 2, true);
    Function_Add("switch_irsensor_cluster_create_state_buffer",             F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_irsensor_moment_config_set_defaults",              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_irsensor_moment_config_set_window_of_interest",    F_Platform_Function_Not_Supported,  5, true);
    Function_Add("switch_irsensor_moment_config_set_preprocess",            F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_moment_config_set_preprocess_intensity_threshold", F_Platform_Function_Not_Supported, 2, true);
    Function_Add("switch_irsensor_moment_create_state_buffer",              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_irsensor_image_config_set_defaults",               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_irsensor_image_config_set_format",                 F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_image_config_set_orig_format",            F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_image_config_set_trimming_format",        F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_image_config_set_trimming_start",         F_Platform_Function_Not_Supported,  3, true);
    Function_Add("switch_irsensor_image_config_set_external_light_filtering",F_Platform_Function_Not_Supported, 2, true);
    Function_Add("switch_irsensor_image_create_state_buffers",              F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_irsensor_hand_config_set_mode",                    F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_irsensor_hand_create_state_buffers",               F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_bnvib_load",                                       F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_bnvib_unload",                                     F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_bnvib_get_value",                                  F_Platform_Function_Not_Supported,  2, true);
    Function_Add("switch_bnvib_is_looping",                                 F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_bnvib_get_loop_end_position",                      F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_bnvib_get_loop_interval",                          F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_bnvib_get_loop_start_position",                    F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_bnvib_get_length",                                 F_Platform_Function_Not_Supported,  1, true);
    Function_Add("switch_bnvib_get_sampling_rate",                          F_Platform_Function_Not_Supported,  1, true);

    InitJavaScriptFunctions();
}

// ============================================================================
// InitYoYoFunctionConstants (0x00739070)
// ============================================================================
void InitYoYoFunctionConstants()
{
    InitYoYoConstantsM();

    AddRealConstant("os_unknown",         -1.0);
    AddRealConstant("os_win32",            0.0);
    AddRealConstant("os_windows",          0.0);
    AddRealConstant("os_macosx",           1.0);
    if (!g_isZeus)
    {
        AddRealConstant("os_psp",          2.0);
    }
    AddRealConstant("os_ios",              3.0);
    AddRealConstant("os_android",          4.0);
    AddRealConstant("os_symbian",          5.0);
    AddRealConstant("os_linux",            6.0);
    AddRealConstant("os_winphone",         7.0);
    AddRealConstant("os_tizen",            8.0);
    AddRealConstant("os_win8native",       9.0);
    AddRealConstant("os_wiiu",            10.0);
    AddRealConstant("os_3ds",             11.0);
    AddRealConstant("os_psvita",          12.0);
    AddRealConstant("os_bb10",            13.0);
    AddRealConstant("os_ps4",             14.0);
    AddRealConstant("os_xboxone",         15.0);
    AddRealConstant("os_ps3",             16.0);
    AddRealConstant("os_xbox360",         17.0);
    AddRealConstant("os_uwp",             18.0);
    AddRealConstant("os_amazon",          19.0);

    AddRealConstant("os_llvm_win32",   65536.0);
    AddRealConstant("os_llvm_macosx",  65537.0);
    AddRealConstant("os_llvm_psp",     65538.0);
    AddRealConstant("os_llvm_ios",     65539.0);
    AddRealConstant("os_llvm_android", 65540.0);
    AddRealConstant("os_llvm_symbian", 65541.0);
    AddRealConstant("os_llvm_linux",   65542.0);
    AddRealConstant("os_llvm_winphone",65543.0);

    AddRealConstant("device_ios_unknown",       -1.0);
    AddRealConstant("device_ios_iphone",         0.0);
    AddRealConstant("device_ios_iphone_retina",  1.0);
    AddRealConstant("device_ios_ipad",           2.0);
    AddRealConstant("device_ios_ipad_retina",    3.0);
    AddRealConstant("device_ios_iphone5",        4.0);
    AddRealConstant("device_emulator",         256.0);
    AddRealConstant("device_tablet",             2.0);

    AddRealConstant("browser_not_a_browser",    -1.0);
    AddRealConstant("browser_unknown",           0.0);
    AddRealConstant("browser_ie",                1.0);
    AddRealConstant("browser_firefox",           2.0);
    AddRealConstant("browser_chrome",            3.0);
    AddRealConstant("browser_safari",            4.0);
    AddRealConstant("browser_safari_mobile",     5.0);
    AddRealConstant("browser_opera",             6.0);
    AddRealConstant("browser_android_default",   7.0);
    AddRealConstant("browser_windows_store",     8.0);
    AddRealConstant("browser_tizen",             9.0);
    AddRealConstant("browser_ie_mobile",        10.0);

    AddRealConstant("of_challenge_win",          0.0);
    AddRealConstant("of_challenge_lose",         1.0);
    AddRealConstant("of_challenge_tie",          2.0);

    AddRealConstant("leaderboard_type_number",         0.0);
    AddRealConstant("leaderboard_type_time_mins_secs", 1.0);

    AddRealConstant("achievement_our_info",                      1002.0);
    AddRealConstant("achievement_friends_info",                  1003.0);
    AddRealConstant("achievement_leaderboard_info",              1004.0);
    AddRealConstant("achievement_achievement_info",              1005.0);
    AddRealConstant("achievement_pic_loaded",                    1006.0);
    AddRealConstant("achievement_challenge_completed",           1007.0);
    AddRealConstant("achievement_challenge_completed_by_remote", 1008.0);
    AddRealConstant("achievement_challenge_received",            1009.0);
    AddRealConstant("achievement_challenge_list_received",       1010.0);
    AddRealConstant("achievement_challenge_launched",            1011.0);
    AddRealConstant("achievement_stat_event",                    1015.0);

    AddRealConstant("achievement_filter_all_players",    0.0);
    AddRealConstant("achievement_filter_friends_only",   1.0);
    AddRealConstant("achievement_filter_favorites_only", 2.0);
    AddRealConstant("achievement_filter_friends_alt",    3.0);

    AddRealConstant("achievement_type_achievement_challenge", 0.0);
    AddRealConstant("achievement_type_achievement_score",     1.0);

    AddRealConstant("asset_unknown",    -1.0);
    AddRealConstant("asset_object",      0.0);
    AddRealConstant("asset_sprite",      1.0);
    AddRealConstant("asset_sound",       2.0);
    AddRealConstant("asset_room",        3.0);
    AddRealConstant("asset_background",  4.0);
    AddRealConstant("asset_path",        5.0);
    AddRealConstant("asset_script",      6.0);
    AddRealConstant("asset_font",        7.0);
    AddRealConstant("asset_timeline",    8.0);

    AddRealConstant("ds_type_map",      1.0);
    AddRealConstant("ds_type_list",     2.0);
    AddRealConstant("ds_type_stack",    3.0);
    AddRealConstant("ds_type_queue",    4.0);
    AddRealConstant("ds_type_grid",     5.0);
    AddRealConstant("ds_type_priority", 6.0);

    AddRealConstant("fb_login_default",                0.0);
    AddRealConstant("fb_login_fallback_to_webview",    1.0);
    AddRealConstant("fb_login_no_fallback_to_webview", 2.0);
    AddRealConstant("fb_login_forcing_webview",        3.0);
    AddRealConstant("fb_login_use_system_account",     4.0);
    AddRealConstant("fb_login_forcing_safari",         5.0);

    if (g_isZeus)
    {
        AddRealConstant("kbv_type_default",               0.0);
        AddRealConstant("kbv_type_ascii",                 1.0);
        AddRealConstant("kbv_type_url",                   2.0);
        AddRealConstant("kbv_type_email",                 3.0);
        AddRealConstant("kbv_type_numbers",               4.0);
        AddRealConstant("kbv_type_phone",                 5.0);
        AddRealConstant("kbv_type_phone_name",            6.0);

        AddRealConstant("kbv_returnkey_default",          0.0);
        AddRealConstant("kbv_returnkey_go",               1.0);
        AddRealConstant("kbv_returnkey_google",           2.0);
        AddRealConstant("kbv_returnkey_join",             3.0);
        AddRealConstant("kbv_returnkey_next",             4.0);
        AddRealConstant("kbv_returnkey_route",            5.0);
        AddRealConstant("kbv_returnkey_search",           6.0);
        AddRealConstant("kbv_returnkey_send",             7.0);
        AddRealConstant("kbv_returnkey_yahoo",            8.0);
        AddRealConstant("kbv_returnkey_done",             9.0);
        AddRealConstant("kbv_returnkey_continue",        10.0);
        AddRealConstant("kbv_returnkey_emergency",       11.0);

        AddRealConstant("kbv_autocapitalize_none",        0.0);
        AddRealConstant("kbv_autocapitalize_words",       1.0);
        AddRealConstant("kbv_autocapitalize_sentences",   2.0);
        AddRealConstant("kbv_autocapitalize_characters",  3.0);
    }
}

// ============================================================================
// InitYoYoBuiltInVariables (0x00739d60)
// ============================================================================
void InitYoYoBuiltInVariables()
{
    Variable_BuiltIn_Add("os_type",        GET_YoYo_GetPlatform,      NULL, false);
    Variable_BuiltIn_Add("os_device",      GET_YoYo_GetDevice,        NULL, false);
    Variable_BuiltIn_Add("os_version",     GET_YoYo_GetOSVersion,     NULL, false);
    Variable_BuiltIn_Add("os_browser",     GET_YoYo_GetOSBrowser,     NULL, false);
    Variable_BuiltIn_Add("browser_width",  GET_YoYo_GetBrowserWidth,  NULL, false);
    Variable_BuiltIn_Add("browser_height", GET_YoYo_GetBrowserHeight, NULL, false);
}
