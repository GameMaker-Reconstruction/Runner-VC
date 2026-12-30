// ============================================================================
// Files/Run/Run_Main.cpp
// Core runner simulation loop, room startup/teardown/switching, persistent
// instance carryover, deferred instance list updates, frame pacing, and
// telemetry/license verification.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <zlib.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/YYStrBuilder.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/VM.h"
#include "Files/Event/Event_Main.h"
#include "Files/IO/Gamepad_Class.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Option/Option_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Room/Room_Layers.h"
#include "Files/Room/Room_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Command.h"
#include "Files/Run/Run_Handle_Collision.h"
#include "Files/Run/Run_Handle_Interaction.h"
#include "Files/Run/Run_Handle_Others.h"
#include "Files/Run/Run_LoadSave.h"
#include "Files/Run/Run_Main.h"


#include "Files/Debug/Debug_Profile.h"
#include "Files/Debug/Profiler.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Physics/PhysicsWorld_Class.h"
#include "Files/Support/Support_MD5.h"


// ============================================================================
// External engine hooks owned by later layers (Graphics, Audio, Platform, Debug)
// ============================================================================

extern "C"
{
    int64 Timing_Time();
    void  Timing_Wait(int64 _microsecs);
}

extern bool        g_fExitAfterFirstRoomCreationCode;
extern uint32      Draw_Color;
extern bool        g_InterpolatePixels;
extern bool        g_bWaitForDebuggerConnect;
extern bool        g_fNoAudio;
extern char*       g_pExecuteGame;
extern char*       g_ProfileDumpFileName;
extern int         g_ProfileDumpInterval;

extern void        Effect_Clear();
extern void        ParticleSystem_AddAllToLayers();
extern void        ParticleSystem_RemoveAllFromLayers();
extern void        ParticleSystem_UpdateAll();

extern bool        Extension_Initialize();
extern bool        Extension_Finalize();

extern void        GR_D3D_Set_Texture_Interpolation(bool _interpolate);
extern void        GR_Text_ResetToDefault();
extern bool        GR_D3D_Reset();
extern void        GR_D3D_PartialReset();
extern bool        GR_D3D_Start_Frame();
extern bool        GR_D3D_Finish_Frame(bool _swap);

extern void        Audio_StopAll(bool _pause);
extern int         Audio_GetRecorderCount();
extern const char* Audio_GetDeviceName();
extern void        Sound_Tick();

extern void        YYUDID(char** _ppUDID);
extern double      YoYo_GetPlatform_DoWork();
extern double      GetVersionM();
extern const char* GetLanguageString();
extern const char* GetRegionString();
extern const char* GetOSSpecificJSON();
extern double      GetBrowserWidthM();
extern double      GetBrowserHeightM();
extern float       GetDPIX();
extern float       GetDPIY();

extern void        UpdateYoYoFunctions();
extern void        ProcessNetworking();
extern void        Steam_Process();
extern void        ProcessMessages();
extern void        DisplayMemoryError(size_t _type, const char* _pMsg);
extern void        TickDebugger();
extern void        Terminate();
extern void        memLogEvent(const char* _pFormat, ...);
extern void        Debug_AddTag(eTagNameType _type, const char* _pFormat, ...);

// ============================================================================
// Globals (Run_Main.cpp:126-1793)
// ============================================================================

char*                             g_DecodeStringBuffer[4][512];
int                               g_DecodeStringIndex = 0;

static const char                 base64_chars[65] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789+/";

List<CInstance*>                  g_InstanceChangeArray;
List<CInstance*>                  g_InstanceChangeDepth;
List<CInstance*>                  g_InstanceActivateDeactive;

bool                              g_GameStarted = false;

int64                             lasttime    = 0;
int64                             curtime     = 0;
int64                             slp         = 0;
int64                             lastfpstime = 0;
int64                             diff        = 0;
int                               newfps      = 0;
int                               g_DoReset   = 0;

int                               persnumb = 0;
cARRAY_CLASS_NO_DELETE<CInstance*> persinst;

bool                              g_pauseExternal = false;
int64                             g_GML_DeltaTime = 0;
int64                             g_GML_LastTime  = 0;

int                               g_NewCanvasSizeW = 0;
int                               g_NewCanvasSizeH = 0;

bool                              g_bRoomSpeedSync  = true;
int64                             g_ProfileCodeTime = 0;

bool                              g_Sync             = true;
bool                              g_ForceSleepTiming = false;

int                               g_DonePingback             = 0;
int64                             g_CurrentDateTime_Security = 0;

static int                        g_DoResizeEvent = 0;

int                               g_RoomSpeed      = 60;
float                             g_DisplayRefresh = 60.0f;
int                               g_SyncInterval   = 0;

// ============================================================================
// StartRoom (Run_Main.cpp:300)
// ============================================================================

void StartRoom(int numb, bool starting)
{
    RValue res;
    res.flags = 0;
    res.kind  = VALUE_REAL;
    res.v64   = 0;

    New_Room = -1;
    if (starting)
    {
        IO_Clear();
    }
    Effect_Clear();

    int oldLen = Run_Room_List.Length;
    if (Run_Room_List.Length <= numb)
    {
        Run_Room_List.setLength(numb + 1);
        for (int i = oldLen; i < Run_Room_List.Length; ++i)
        {
            Run_Room_List.Array[i] = NULL;
        }
    }

    Current_Room = numb;
    Run_Room_Set(Run_Room_List.Get(numb));

    CRoom* pExistingRoom = Run_Room;
    if (Run_Room != NULL)
    {
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            pInst->AddToObjType();
            CInstance::Add(pInst);
            pInst = pNext;
        }
        RebuildTree();
    }
    else
    {
        Run_Room_List.Array[numb] = new CRoom();
        Run_Room_List.Get(numb)->Assign(Room_Data(numb), false, true);
        Run_Room_Set(Run_Room_List.Get(numb));
    }

    if (g_tree == NULL)
    {
        RebuildTree();
    }

    if (g_isZeus)
    {
        g_CM.StartRoom();
    }

    CLayerManager::BuildRoomLayerRuntimeData(Run_Room);
    ParticleSystem_AddAllToLayers();
    Draw_Room_SetSize();

    // Transfer persistent instances from the previous room
    for (int i = 0; i < persnumb; ++i)
    {
        CInstance* pPers = persinst.Get(i);

        bool found = false;
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pCurr = *it;
        while (pCurr != NULL)
        {
            CInstance* pNext = it.Next();
            if (pCurr->GetID() == pPers->GetID())
            {
                if (g_isZeus)
                {
                    pCurr->SetDepth(pPers->GetDepth());
                    CLayerInstanceElement** ppEl = Run_Room->m_LayerInstanceElementLookup.Find(pCurr->GetID());
                    if (ppEl != NULL && *ppEl != NULL && (*ppEl)->m_pInstance != NULL)
                    {
                        CLayerManager::RemoveInstance(Run_Room, (*ppEl)->m_pInstance);
                    }
                }
                pCurr->Assign(pPers, true);
                pCurr->RebuildPhysicsBody(Run_Room);
                pCurr->SetPersistend_Done(true);
                pCurr->SetOnActiveLayer(false);
                pCurr->SetLayerID(-1);
                CLayerManager::AddInstance(Run_Room, pCurr);
                found = true;
                break;
            }
            pCurr = pNext;
        }

        if (!found)
        {
            CInstance* pNew = new CInstance(pPers->GetX(), pPers->GetY(), pPers->GetID(), pPers->GetObjectIndex(), false);
            if (g_isZeus)
            {
                pNew->SetDepth(pPers->GetDepth());
            }
            pNew->Assign(pPers, true);
            pNew->RebuildPhysicsBody(Run_Room);
            Run_Room->m_Active.Add(pNew);
            CInstance::Add(pNew);
            pNew->SetOnActiveLayer(false);
            pNew->SetLayerID(-1);
            CLayerManager::AddInstance(Run_Room, pNew);
            pNew->SetPersistend_Done(true);
        }

        if (pPers != NULL)
        {
            delete pPers;
        }
        persinst.Array[i] = NULL;
    }

    persinst.setLength(0);
    persnumb = 0;

    // Run PreCreate / Create / instance creation code for freshly created rooms
    if (pExistingRoom == NULL)
    {
        for (int i = 0; i < Run_Room->m_CreationOrderListSize; ++i)
        {
            int32 instID = Run_Room->m_pCreationOrderList[i];
            CInstance* pInst = CInstance::Find(instID);
            if (pInst != NULL)
            {
                if (pInst->GetPersistend_Done())
                {
                    pInst->SetPersistend_Done(false);
                }
                else if (!pInst->GetMarked())
                {
                    Perform_Event_Object(pInst, pInst, pInst->GetObjectIndex(), EVENT_PRE_CREATE, 0);
                    if (pInst->GetPreCreateCode() != NULL)
                    {
                        FREE_RValue(&res);
                        Code_Execute(pInst, pInst, pInst->GetPreCreateCode(), &res, 1);
                        FREE_RValue(&res);
                    }

                    Perform_Event_Object(pInst, pInst, pInst->GetObjectIndex(), EVENT_CREATE, 0);
                    if (pInst->GetInitCode() != NULL)
                    {
                        FREE_RValue(&res);
                        Code_Execute(pInst, pInst, pInst->GetInitCode(), &res, 1);
                        FREE_RValue(&res);
                    }

                    pInst->SetCreated(true);
                }
            }
        }

        MemoryManager::Free(Run_Room->m_pCreationOrderList);
        Run_Room->m_pCreationOrderList     = NULL;
        Run_Room->m_CreationOrderListSize  = 0;
    }

    Run_Room->RemoveMarked();
    persnumb = 0;

    if (starting)
    {
        Perform_Event_All(EVENT_OTHER, EVENT_OTHER_STARTGAME);
        Run_Room->RemoveMarked();
    }

    if (pExistingRoom == NULL && Run_Room->r_code != NULL && Run_Room->r_codeCode != NULL)
    {
        if (g_fJSGarbageCollection)
        {
            Code_Execute((CInstance*)g_pGlobal, (CInstance*)g_pGlobal, Run_Room->r_codeCode, &res, 0);
        }
        else
        {
            CInstance* pDummy = new CInstance(0.0f, 0.0f, 0, 0, false);
            FREE_RValue(&res);
            Code_Execute(pDummy, pDummy, Run_Room->r_codeCode, &res, 0);
            FREE_RValue(&res);
            delete pDummy;
        }
        if (g_fExitAfterFirstRoomCreationCode)
        {
            exit(0);
        }
    }

    Perform_Event_All(EVENT_OTHER, EVENT_OTHER_STARTROOM);
    Run_Room->RemoveMarked();

    FREE_RValue(&res);
    g_GameStarted = true;
}

// ============================================================================
// EndRoom (Run_Main.cpp:583)
// ============================================================================

void EndRoom(bool ending)
{
    if (g_isZeus)
    {
        g_CM.EndRoom();
    }

    if (Run_Room == NULL)
    {
        return;
    }

    Run_Room->RemoveMarked();

    int savedNewRoom = New_Room;
    New_Room = -1;
    Perform_Event_All(EVENT_OTHER, EVENT_OTHER_ENDROOM);
    Run_Room->RemoveMarked();

    if (ending)
    {
        Run_Room->CleanPersistent();
        Perform_Event_All(EVENT_OTHER, EVENT_OTHER_ENDGAME);
        Run_Room->RemoveMarked();
    }
    New_Room = savedNewRoom;

    ParticleSystem_RemoveAllFromLayers();
    DeleteAllVirtualKeys();

    persnumb = 0;
    persinst.setLength(10);

    OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
    CInstance* pInst = *it;
    while (pInst != NULL)
    {
        CInstance* pNext = it.Next();
        if (!pInst->GetMarked() && !pInst->GetDeactivated() && pInst->GetPersistent())
        {
            ++persnumb;
            if (persnumb > persinst.Length)
            {
                persinst.setLength(persnumb + 5);
            }

            CInstance* pCopy = new CInstance(pInst->GetX(), pInst->GetY(), pInst->GetID(), pInst->GetObjectIndex(), false);
            persinst.Array[persnumb - 1] = pCopy;
            pCopy->Assign(pInst, false);
            pInst->SetMarked(true);
        }
        pInst = pNext;
    }

    Run_Room->RemoveMarked();

    if (Run_Room->GetPersistent())
    {
        OLinkedList<CInstance>::iterator it2 = Run_Room->m_Active.GetIterator();
        CInstance* pCurr = *it2;
        while (pCurr != NULL)
        {
            CInstance* pNext = it2.Next();
            if (!pCurr->GetMarked() && !pCurr->GetDeactivated() && !pCurr->GetPersistent())
            {
                pCurr->RemoveFromObjType();
                CLayerManager::RemoveInstance(Run_Room, pCurr);
                CInstance::Remove(pCurr);
            }
            pCurr = pNext;
        }
        CLayerManager::CleanRoomLayerRuntimeData(Run_Room);
        CleanCollisions();
    }
    else
    {
        CLayerManager::CleanRoomLayerRuntimeData(Run_Room);
        if (Current_Room < Run_Room_List.Length)
        {
            CRoom* pRoom = Run_Room_List.Array[Current_Room];
            if (pRoom != NULL)
            {
                delete pRoom;
            }
        }
        Run_Room_List.Array[Current_Room] = NULL;
    }

    g_InstanceActivateDeactive.Clear();
}

// ============================================================================
// SwitchRoom (Run_Main.cpp:718)
// ============================================================================

void SwitchRoom(int newroom)
{
    if (g_isZeus && g_DebugBuild == 0)
    {
        Debug_AddTag(eTagGameEvent, "Room switch from %s to %s", Room_Name(Current_Room), Room_Name(newroom));
    }
    memLogEvent("SwitchRoom to %s", Room_Name(newroom));
    EndRoom(false);
    StartRoom(newroom, false);
}

// ============================================================================
// StartGame (Run_Main.cpp:738)
// ============================================================================

void StartGame()
{
    if (g_isZeus)
    {
        Draw_Color = g_InitialDrawColor;
    }

    Create_Object_Lists();
    Score           = 0;
    Lives           = -1;
    Cursor_Sprite   = -1;
    Cursor_Subimage = 0;
    Transition_Kind = 0;

    if (!Extension_Initialize())
    {
        return;
    }

    GR_Window_Set_Cursor(option_showcursor ? crDefault : crNone);
    GR_D3D_Set_Texture_Interpolation(g_InterpolatePixels);

    Run_Room_List.setLength(Room_Number());
    for (int i = 0; i < Room_Number(); ++i)
    {
        Run_Room_List.Array[i] = NULL;
    }

    for (int i = 0; i < persnumb; ++i)
    {
        if (i < persinst.Length && persinst.Array[i] != NULL)
        {
            delete persinst.Array[i];
            persinst.Array[i] = NULL;
        }
    }
    persnumb = 0;

    if (!g_bWaitForDebuggerConnect)
    {
        New_Room = Room_First();
        StartRoom(New_Room, true);
        if (New_Room >= 0)
        {
            SwitchRoom(New_Room);
        }
    }

    MemoryManager::DumpMemory(NULL);
}

// ============================================================================
// Run_EndGame (Run_Main.cpp:837)
// ============================================================================

void Run_EndGame()
{
    EndRoom(true);

    for (int i = 0; i < Run_Room_List.Length; ++i)
    {
        if (Run_Room_List.Array[i] != NULL)
        {
            delete Run_Room_List.Array[i];
        }
        Run_Room_List.Array[i] = NULL;
    }
    Run_Room_List.setLength(0);
    Run_Room = NULL;

    if (Extension_Finalize())
    {
        GR_Window_Set_Cursor(crDefault);
        Audio_StopAll(true);
        GR_Text_ResetToDefault();
        g_States.Reset();
        CleanCollisions();
        MarkAndSweep(NULL);
    }
}

// ============================================================================
// LoadGame (Run_Main.cpp:886)
// ============================================================================

void LoadGame()
{
    New_Room = -1;
    IO_Clear();
    Command_LoadGame(Load_GameName->get());
}

// ============================================================================
// HandleInstanceMovement (Run_Main.cpp:903)
// ============================================================================

bool HandleInstanceMovement(bool UpdatePaths)
{
    CProfiler::ScopeBlock profileBlock(ePRF_HandleInstanceMovement);

    if (Run_Room->GetPhysicsWorld() != NULL)
    {
        int fps = g_isZeus ? (int)g_GameTimer.GetFPS() : Run_Room->GetSpeed();
        Run_Room->GetPhysicsWorld()->Update(fps, UpdatePaths);
        return true;
    }

    int64 createLimit = CInstance::IncCreateCounter();
    OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
    CInstance* pInst = *it;
    while (pInst != NULL)
    {
        CInstance* pNext = it.Next();
        pInst->Adapt_Speed();
        if (pInst->Adapt_Path())
        {
            if (pInst->m_CreateCounter <= createLimit)
            {
                Perform_Event(pInst, pInst, EVENT_OTHER, EVENT_OTHER_ENDOFPATH);
            }
        }
        pInst->SetPosition(pInst->GetX() + pInst->GetHspeed(), pInst->GetY() + pInst->GetVspeed());
        pInst = pNext;
    }

    return false;
}

// ============================================================================
// Base64 / String / URL helpers (Run_Main.cpp:946-1189)
// ============================================================================

static inline bool is_base64(unsigned char c)
{
    return (isalnum(c) != 0 || (c == '+') || (c == '/'));
}

static inline int base64_chars_find(unsigned char c)
{
    for (int i = 64; i >= 0; --i)
    {
        if ((unsigned char)base64_chars[i] == c)
        {
            return i;
        }
    }
    return -1;
}

void base64_encode(const char* bytes_to_encode, unsigned int in_len, char* pBuffer)
{
    int           i = 0;
    unsigned char char_array_3[3];
    unsigned char char_array_4[4];
    char*         pOut = pBuffer;

    while (in_len--)
    {
        char_array_3[i++] = (unsigned char)*(bytes_to_encode++);
        if (i == 3)
        {
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;

            for (i = 0; i < 4; ++i)
            {
                *pOut++ = base64_chars[char_array_4[i]];
            }
            i = 0;
        }
    }

    if (i != 0)
    {
        for (int j = i; j < 3; ++j)
        {
            char_array_3[j] = '\0';
        }

        char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
        char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
        char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
        char_array_4[3] = char_array_3[2] & 0x3f;

        for (int j = 0; j < i + 1; ++j)
        {
            *pOut++ = base64_chars[char_array_4[j]];
        }

        while (i++ < 3)
        {
            *pOut++ = '=';
        }
    }

    *pOut = '\0';
}

void base64_decode(const char* _encoded_string, size_t _out_len, char* _pBuffer, bool _add_null)
{
    size_t        in_len = strlen(_encoded_string);
    int           i      = 0;
    int           in_    = 0;
    unsigned char char_array_4[4];
    unsigned char char_array_3[3];
    char*         pOut = _pBuffer;
    char*         pEnd = &_pBuffer[_out_len - 1];

    while (in_len-- && (_encoded_string[in_] != '=') && is_base64((unsigned char)_encoded_string[in_]))
    {
        char_array_4[i++] = (unsigned char)_encoded_string[in_];
        in_++;
        if (i == 4)
        {
            for (i = 0; i < 4; ++i)
            {
                char_array_4[i] = (unsigned char)base64_chars_find(char_array_4[i]);
            }

            char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
            char_array_3[1] = ((char_array_4[1] & 0x0f) << 4) + ((char_array_4[2] & 0x3c) >> 2);
            char_array_3[2] = ((char_array_4[2] & 0x03) << 6) + char_array_4[3];

            for (i = 0; i < 3; ++i)
            {
                if (pOut < pEnd)
                {
                    *pOut++ = (char)char_array_3[i];
                }
            }
            i = 0;
        }
    }

    if (i != 0)
    {
        for (int j = i; j < 4; ++j)
        {
            char_array_4[j] = 0;
        }

        for (int j = 0; j < 4; ++j)
        {
            char_array_4[j] = (unsigned char)base64_chars_find(char_array_4[j]);
        }

        char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
        char_array_3[1] = ((char_array_4[1] & 0x0f) << 4) + ((char_array_4[2] & 0x3c) >> 2);
        char_array_3[2] = ((char_array_4[2] & 0x03) << 6) + char_array_4[3];

        for (int j = 0; j < i - 1; ++j)
        {
            if (pOut < pEnd)
            {
                *pOut++ = (char)char_array_3[j];
            }
        }
    }

    if (pOut < pEnd && _add_null)
    {
        *pOut = '\0';
    }
}

char* DecodeString(char* _str)
{
    char* pResult = (char*)g_DecodeStringBuffer[g_DecodeStringIndex];
    g_DecodeStringIndex = (g_DecodeStringIndex > 2) ? 0 : (g_DecodeStringIndex + 1);
    pResult[0] = '\0';

    char* pOut = pResult;
    for (char* pIn = _str; *pIn != '\0'; ++pIn)
    {
        *pOut++ = (char)(*pIn ^ 0x1A);
    }
    return pResult;
}

char* RemoveQuotes(char* json)
{
    for (char* p = json; *p != '\0'; ++p)
    {
        if (*p == '"')
        {
            *p = ' ';
        }
    }
    return json;
}

const char* urlEncode(const char* str)
{
    YYStrBuilderYY sb;
    int len = (int)strlen(str);
    for (int i = 0; i < len; ++i)
    {
        unsigned char c = (unsigned char)str[i];
        if (isalnum(c) != 0 || c == '-' || c == '.' || c == '_' || c == '~')
        {
            sb.AddFormat("%c", c);
        }
        else
        {
            sb.AddFormat("%%%02X", c);
        }
    }
    return YYStrDup(sb.answer());
}

// ============================================================================
// CheckLicense (Run_Main.cpp:1190) — C linkage
// ============================================================================

extern "C" void CheckLicense()
{
    if (g_pGMS2Header->AllowStatistics != 0)
    {
        YYStrBuilderYY sb;
        sb.Add("{");

        char* pUDID = NULL;
        YYUDID(&pUDID);

        MD5_CTX mdContext;
        MD5Init(&mdContext);
        MD5Update(&mdContext, (unsigned char*)pUDID, (unsigned int)strlen(pUDID));
        MD5Final(&mdContext);

        char hexBuf[36];
        for (int i = 0; i < 16; ++i)
        {
            sprintf(&hexBuf[i * 2], "%02x", mdContext.digest[i]);
        }
        sb.AddFormat("\"mID\" : \"%s\", ", hexBuf);

        for (int i = 0; i < 16; ++i)
        {
            sprintf(&hexBuf[i * 2], "%02x", g_MD5[i]);
        }
        sb.AddFormat("\"mUS\" : \"%s\", ", hexBuf);

        for (int i = 0; i < 16; ++i)
        {
            sprintf(&hexBuf[i * 2], "%02x", g_pGMS2Header->GameGUID[i]);
        }
        sb.AddFormat("\"mGM\" : \"%s\", ", hexBuf);

        sb.AddFormat("\"gN\" : \"%s\", ", g_pGameProjectName);
        sb.AddFormat("\"gV\" : \"%d.%d.%d.%d\", ",
            g_pYYHeader->MajorVersion,
            g_pYYHeader->MinorVersion,
            g_pYYHeader->BuildVersion,
            g_pYYHeader->ReleaseVersion);

        double plat = YoYo_GetPlatform_DoWork();
        sb.AddFormat("\"osT\" : \"%d\", ", (int)plat);

        double osVer = GetVersionM();
        if (osVer == floor(osVer))
        {
            sb.AddFormat("\"osV\" : \"0x%08x\", ", (unsigned int)osVer);
        }
        else
        {
            sb.AddFormat("\"osV\" : \"%f\", ", osVer);
        }

        sb.AddFormat("\"osL\" : \"%s\", ", GetLanguageString());
        sb.AddFormat("\"osR\" : \"%s\", ", GetRegionString());

        const char* pOSJson = GetOSSpecificJSON();
        if (pOSJson != NULL)
        {
            sb.Add(pOSJson);
            YYFree(pOSJson);
        }

        double winW = GetBrowserWidthM();
        double winH = GetBrowserHeightM();
        sb.AddFormat("\"win\" : \"%d,%d\", ", (int)winW, (int)winH);

        float dpiX = GetDPIX();
        float dpiY = GetDPIY();
        sb.AddFormat("\"dpi\" : \"%.2f,%.2f\", ", (double)dpiX, (double)dpiY);

        int micCount = g_fNoAudio ? 0 : Audio_GetRecorderCount();
        sb.AddFormat("\"micN\" : \"%d\", ", micCount);

        const char* audName = g_fNoAudio ? "unknown" : Audio_GetDeviceName();
        sb.AddFormat("\"aud\" : \"%s\", ", audName);

        int gpCount = GMGamePad::GamePadCount();
        YYStrBuilderYY gp;
        gp.Add("");
        unsigned int gpMask = 0;
        for (int i = 0; i < gpCount; ++i)
        {
            GMGamePad* pPad = GMGamePad::GamePads()[i];
            int connected = pPad->Connected() ? 1 : 0;
            if (connected)
            {
                gp.AddFormat("(%d,%d),", pPad->ButtonCount(), pPad->AxisCount());
            }
            gpMask = (gpMask | (unsigned int)connected) << 1;
        }
        sb.AddFormat("\"gpad\" : \"%d,0x%08x,%s\" ", gpCount, gpMask, gp.answer());
        sb.Add("}");

        int   jsonLen = sb.m_curr;
        char* pJson   = sb.answer();

        int    outSize = 2 * jsonLen + 4;
        Bytef* pDefBuf = (Bytef*)alloca((size_t)outSize);

        z_stream defStream;
        defStream.zalloc    = NULL;
        defStream.zfree     = NULL;
        defStream.opaque    = NULL;
        defStream.avail_in  = (uInt)(jsonLen + 1);
        defStream.next_in   = (Bytef*)pJson;
        defStream.avail_out = (uInt)outSize;
        defStream.next_out  = pDefBuf;

        deflateInit_(&defStream, Z_BEST_COMPRESSION, ZLIB_VERSION, (int)sizeof(z_stream));
        deflate(&defStream, Z_FINISH);
        deflateEnd(&defStream);

        size_t b64Size = ((4 * defStream.total_out + 2) / 3) + 16;
        char*  pB64    = (char*)alloca(b64Size);
        base64_encode((const char*)pDefBuf, (unsigned int)defStream.total_out, pB64);

        MD5_CTX mdVContext;
        MD5Init(&mdVContext);
        MD5Update(&mdVContext, (unsigned char*)"MILES", 5);
        MD5Update(&mdVContext, (unsigned char*)pB64, (unsigned int)strlen(pB64));
        MD5Update(&mdVContext, (unsigned char*)"JAMIE", 5);
        MD5Final(&mdVContext);

        YYStrBuilderYY uri;
        uri.Add("https://ping.yoyogames.com/pingback?data=");
        const char* pEncoded = urlEncode(pB64);
        uri.Add(pEncoded);
        uri.Add("&validate=");

        int start = rand() % 12;
        int end   = (start + 2 > 16) ? 16 : (start + 2);
        for (int i = start; i < end; ++i)
        {
            uri.AddFormat("%02x", mdVContext.digest[i]);
        }

        LoadSave::HTTP_Get(uri.answer(), -1, NULL, NULL, NULL);
        YYStrFree(pEncoded);
    }

    if (g_WadDateTime2 != 0 && (g_WadDateTime2 - g_WadDateTime) != -1000)
    {
        if (g_WadDateTime2 != g_WadDateTime)
        {
            g_WadExpiryStatus = 1;
        }
        else if ((g_CurrentDateTime_Security - g_WadDateTime2) >= 900)
        {
            g_WadExpiryStatus = 2;
        }
        else if (g_CurrentDateTime_Security < g_WadDateTime2)
        {
            g_WadExpiryStatus = 3;
        }
    }

    if (g_WadExpiryStatus != 0)
    {
        exit(0);
    }
}

// ============================================================================
// Deferred active-list maintenance (Run_Main.cpp:1396-1489)
// ============================================================================

void ChangeInstanceTypes()
{
    for (int i = 0; i < g_InstanceChangeArray.Count; ++i)
    {
        g_InstanceChangeArray.m_pArray[i]->RelinkObjectTypes();
    }
    g_InstanceChangeArray.Clear();
}

void ChangeInstanceDepths()
{
    int count = g_InstanceChangeDepth.Count;
    for (int i = 0; i < count; ++i)
    {
        CInstance* pInst = g_InstanceChangeDepth.m_pArray[i];
        if (!pInst->GetDeactivated())
        {
            Run_Room->m_Active.Remove(pInst);
        }
    }

    for (int i = 0; i < count; ++i)
    {
        CInstance* pInst = g_InstanceChangeDepth.m_pArray[i];
        if (!pInst->GetDeactivated())
        {
            Run_Room->m_Active.Add(pInst);
        }
    }

    g_InstanceChangeDepth.Clear();
}

void ProcessActivateDeactveLists()
{
    Run_Room->UpdateActive();
    g_InstanceActivateDeactive.Clear();
}

void UpdateActiveLists()
{
    CProfiler::ScopeBlock profileBlock(ePRF_UpdateActiveLists);

    if (g_InstanceActivateDeactive.Count != 0)
    {
        ProcessActivateDeactveLists();
    }
    if (g_InstanceChangeArray.Count != 0)
    {
        ChangeInstanceTypes();
    }
    if (g_InstanceChangeDepth.Count != 0)
    {
        ChangeInstanceDepths();
    }
}

void RemoveFromActiveLists(CInstance* _pInst)
{
    if (g_InstanceActivateDeactive.Count > 0)
    {
        g_InstanceActivateDeactive.Delete(_pInst);
        Run_Room->RemoveDeadInstance(_pInst);
    }
    if (g_InstanceChangeDepth.Count > 0)
    {
        g_InstanceChangeDepth.Delete(_pInst);
    }
    if (g_InstanceChangeArray.Count > 0)
    {
        g_InstanceChangeArray.Delete(_pInst);
    }
}

// ============================================================================
// Run_ResizeEvent / Instance_Animate (Run_Main.cpp:1490-1552)
// ============================================================================

void Run_ResizeEvent(int _width, int _height)
{
    (void)_width;
    (void)_height;
    g_DoResizeEvent = 1;
}

void Instance_Animate(CInstance* pInstance)
{
    if (g_isZeus)
    {
        CSprite* pSpr = Sprite_Data(pInstance->GetSpriteIndex());
        if (pSpr != NULL)
        {
            if (pSpr->m_playbackSpeedType == ePlaybackSpeedType_FramesPerGameFrame)
            {
                pInstance->i_imageindex += pInstance->i_imagespeed * pSpr->m_playbackSpeed;
            }
            else
            {
                double fps = g_GameTimer.GetFPS();
                if (fps != 0.0)
                {
                    pInstance->i_imageindex += (pSpr->m_playbackSpeed / (float)fps) * pInstance->i_imagespeed;
                }
            }
        }
        else
        {
            pInstance->i_imageindex += pInstance->i_imagespeed;
        }
    }
    else
    {
        pInstance->i_imageindex += pInstance->i_imagespeed;
    }

    int imgNum = pInstance->GetImageNumber();
    if ((int)pInstance->i_imageindex >= imgNum)
    {
        pInstance->i_imageindex -= (float)pInstance->GetImageNumber();
        Perform_Event(pInstance, pInstance, EVENT_OTHER, EVENT_OTHER_ANIMATIONEND);
    }
    else if (pInstance->i_imageindex < 0.0f)
    {
        pInstance->i_imageindex += (float)pInstance->GetImageNumber();
        Perform_Event(pInstance, pInstance, EVENT_OTHER, EVENT_OTHER_ANIMATIONEND);
    }
}

// ============================================================================
// DoAStep (Run_Main.cpp:1553)
// ============================================================================

void DoAStep()
{
    int64 now = Timing_Time();
    g_GML_DeltaTime = now - g_GML_LastTime;
    g_GML_LastTime  = now;

    GraphicsPerf::Push(0xff808080u, "Garbage Collector");
    MarkAndSweep(NULL);
    GraphicsPerf::Pop();

    g_States.Force();
    Check_LoadGameState();

    GraphicsPerf::Push(0xff00ff00u, "IO&YoYo");
    IO_Start_Step();
    UpdateYoYoFunctions();
    GraphicsPerf::Pop();

    GraphicsPerf::Push(0xff0000ffu, "Update");

    if (g_DoResizeEvent == 1)
    {
        g_DoResizeEvent = 0;
        Run_Room->RemoveMarked();
        Perform_Event_All(EVENT_DRAW, EVENT_DRAW_RESIZE);
        Run_Room->RemoveMarked();
    }

    bool hasTimeline = false;
    bool hasPath     = false;
    OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
    CInstance* pInst = *it;
    while (pInst != NULL)
    {
        CInstance* pNext = it.Next();
        pInst->i_xprevious            = pInst->i_x;
        pInst->i_yprevious            = pInst->i_y;
        pInst->i_pathpositionprevious = pInst->i_pathposition;
        Instance_Animate(pInst);
        if (pInst->GetTimelineRunning())
        {
            hasTimeline = true;
        }
        if (pInst->GetPathIndex() >= 0)
        {
            hasPath = true;
        }
        pInst = pNext;
    }

    Run_Room->UpdateLayers();

    HandleStep(EVENT_STEP_BEGIN);
    UpdateActiveLists();
    if (New_Room != -1) return;

    ProcessNetworking();
    Steam_Process();
    UpdateActiveLists();
    if (New_Room != -1) return;

    if (hasTimeline)
    {
        HandleTimeLine();
    }
    UpdateActiveLists();
    if (New_Room != -1) return;

    HandleAlarm();
    UpdateActiveLists();
    if (New_Room != -1) return;

    HandleKeyboard();
    UpdateActiveLists();
    if (New_Room != -1) return;

    HandleJoystick();
    UpdateActiveLists();
    if (New_Room != -1) return;

    HandleMouse();
    UpdateActiveLists();
    if (New_Room != -1) return;

    HandleStep(EVENT_STEP_NORMAL);
    UpdateActiveLists();
    if (New_Room != -1) return;

    bool handledPhysics = HandleInstanceMovement(hasPath);
    UpdateActiveLists();
    if (New_Room != -1) return;

    HandleOther();
    UpdateActiveLists();
    if (New_Room != -1) return;

    HandleAsyncEvents();
    UpdateActiveLists();
    if (New_Room != -1) return;

    if (!handledPhysics)
    {
        HandleCollision();
        UpdateActiveLists();
        if (New_Room != -1) return;
    }

    HandleStep(EVENT_STEP_END);
    UpdateActiveLists();
    if (New_Room != -1) return;

    ParticleSystem_UpdateAll();
    GraphicsPerf::Pop();

    GraphicsPerf::Push(0xff00ffffu, "Draw");
    Run_Room->RemoveMarked();
    if (Draw_Automatic)
    {
        Draw_Room();
        UpdateActiveLists();
    }
    GraphicsPerf::Pop();

    static bool fSentLicense = false;
    if (g_pGMS2Header != NULL && !fSentLicense)
    {
        fSentLicense = true;
        CheckLicense();
    }

    GraphicsPerf::Push(0xff008080u, "Scroll");
    Run_Room->ScrollBackground();
    UpdateActiveLists();
    ++Cursor_Subimage;
    GraphicsPerf::Pop();

    if (g_WadExpiryStatus != 0)
    {
        Command_EndGame();
    }
}

// ============================================================================
// MainLoop_Init / MainLoop_Process / SingleStep (Run_Main.cpp:1769-2145)
// ============================================================================

void MainLoop_Init()
{
    lasttime    = Timing_Time();
    Fps         = 0;
    newfps      = 0;
    lastfpstime = lasttime;
    ProcessMessages();
    init_csol.Output("**********************************.\n");
    init_csol.Output("Entering main loop.\n");
    init_csol.Output("**********************************.\n");
    DisplayMemoryError(0xFFFFFFFFu, "Current Memory Stats");
    g_GML_LastTime = Timing_Time();
}

int64 MainLoop_Process()
{
    g_Profiler.BeginFrame();
    MemoryManager::Memory_Tick();

    curtime = Timing_Time();
    if (curtime < lasttime)
    {
        lasttime = curtime;
    }

    int targetFPS = 60;
    if (g_isZeus)
    {
        g_GameTimer.Update();
        if (g_GameTimer.IsFixedTick())
        {
            targetFPS = (int)g_GameTimer.GetFPS();
        }
    }
    else if (Run_Room != NULL)
    {
        targetFPS = Run_Room->GetSpeed();
        if (targetFPS <= 0)
        {
            Run_Room->SetSpeed(1);
            targetFPS = 1;
        }
    }

    g_RoomSpeed = targetFPS;
    g_CurrentDateTime_Security = (int64)time(NULL);

    diff = curtime - lasttime;
    if (g_bProfile)
    {
        diff -= g_ProfileCodeTime;
    }

    int64 waitTime = 0;
    if (!g_isZeus || g_GameTimer.IsFixedTick())
    {
        float remaining = (1000000.0f / (float)targetFPS) - (float)diff;
        int64 clamped = (remaining >= 0.0f) ? (int64)remaining : 0;
        slp = clamped;
        if ((float)clamped < 1000000.0f)
        {
            waitTime = (int64)(float)clamped;
        }
        else
        {
            waitTime = 1000000;
        }
    }
    slp = waitTime;

    if (g_bRoomSpeedSync)
    {
        GraphicsPerf::Push(0xff804040u, "TimingWait");
        if (g_bProfile)
        {
            g_Profiler.Push(6, ePRF_RoomSpeedSync);
        }
        Timing_Wait(slp);
        if (g_bProfile)
        {
            g_Profiler.Pop();
        }
        GraphicsPerf::Pop();
    }

    lasttime = Timing_Time();
    if (lasttime < lastfpstime)
    {
        lastfpstime = lasttime;
    }
    if ((lasttime / 1000000) > (lastfpstime / 1000000))
    {
        Fps         = newfps;
        newfps      = 1;
        lastfpstime = lasttime;
    }
    else
    {
        ++newfps;
    }

    Sound_Tick();

    if (!Run_Paused)
    {
        if (g_DoReset >= 2)
        {
            GR_D3D_PartialReset();
            --g_DoReset;
        }
        else if (g_DoReset == 1)
        {
            GR_D3D_Reset();
            g_DoReset = 0;
        }

        GR_D3D_Start_Frame();
        if (g_bProfile)
        {
            g_Profiler.BeginStep();
        }
        DoAStep();
        if (g_bProfile)
        {
            g_Profiler.EndStep();
        }

        IO_Render();
        GR_D3D_Finish_Frame((New_Room < 0) && Draw_Automatic);

        if (g_pExecuteGame != NULL)
        {
            New_Room    = ROOM_ABORTGAME;
            Run_Running = false;
            return 60;
        }

        switch (New_Room)
        {
        case -1:
            break;
        case ROOM_ENDOFGAME:
        case ROOM_ABORTGAME:
            Run_Running = false;
            return 60;
        case ROOM_RESTARTGAME:
            Run_EndGame();
            GamePadRestart();
            StartGame();
            break;
        case ROOM_LOADGAME:
            LoadGame();
            break;
        default:
            SwitchRoom(New_Room);
            break;
        }
    }

    g_Profiler.EndFrame();
    TickDebugger();

    if (g_isZeus)
    {
        return (int64)(int)g_GameTimer.GetFPS();
    }
    if (Run_Room != NULL)
    {
        int spd = Run_Room->GetSpeed();
        if (spd <= 0)
        {
            Run_Room->SetSpeed(1);
            spd = 1;
        }
        return (int64)spd;
    }
    return 60;
}

void SingleStep()
{
    ProcessMessages();
    DoAStep();

    if (New_Room == -1 && Draw_Automatic)
    {
        GR_D3D_Finish_Frame(true);
        GR_D3D_Start_Frame();
    }

    switch (New_Room)
    {
    case -1:
        break;
    case ROOM_ENDOFGAME:
    case ROOM_ABORTGAME:
        Run_Running = false;
        return;
    case ROOM_RESTARTGAME:
        Run_EndGame();
        GamePadRestart();
        StartGame();
        break;
    case ROOM_LOADGAME:
        LoadGame();
        break;
    default:
        SwitchRoom(New_Room);
        break;
    }

    ProcessMessages();
}

// ============================================================================
// Run_Start / Run_Stop / Run_Pause / Run_Step / INITIALIZE_Main / FINALIZE_Run_Main
// (Run_Main.cpp:2146-2295)
// ============================================================================

void Run_Start()
{
    if (!Run_Running)
    {
        Run_Running = true;
        StartGame();
    }

    Run_Running = true;
    Run_Paused  = false;
    MainLoop_Init();

    if (g_DebugBuild == 0)
    {
        if (g_ProfileDumpFileName != NULL)
        {
            g_Profiler.Init(g_ProfileDumpFileName, g_ProfileDumpInterval);
        }
        else
        {
            g_Profiler.Init(NULL, 0);
        }
    }

    if (g_bWaitForDebuggerConnect)
    {
        Run_Paused = true;
        rel_csol.Output("...Waiting for debugger to connect...\n");
    }
}

void Run_Stop()
{
    Run_Running = false;
    Run_Paused  = false;
    if (!DebugMode)
    {
        Run_EndGame();
        Terminate();
    }
}

void Run_Pause()
{
    Run_Paused = true;
}

void Run_Step()
{
    if (Run_Running && Run_Paused)
    {
        SingleStep();
    }
}

void INITIALIZE_Main()
{
    g_InstanceChangeArray.Clear();
    g_InstanceChangeDepth.Clear();
}

void FINALIZE_Run_Main()
{
    persnumb = persinst.Length;
    for (int i = 0; i < persnumb; ++i)
    {
        if (i < persinst.Length)
        {
            CInstance* pInst = persinst.Array[i];
            if (pInst != NULL && (!g_fJSGarbageCollection || pInst->m_slot != -1))
            {
                delete pInst;
            }
        }
        persinst.Array[i] = NULL;
    }

    persinst.setLength(0);
    persnumb = 0;
}
