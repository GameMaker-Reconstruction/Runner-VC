// ============================================================================
// Files/Run/Run_LoadSave.cpp
// Implements game_save / game_load / game_save_buffer / game_load_buffer
// state serialization, deserialization, and deferred safe-point restoration.
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Linux/ConsoleM.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Manager.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/IO/IO_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Room/Room_Layers.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Variable/Variable_Main.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_LoadSave.h"


#include "Files/Graphics/Graphics_Support.h"
#include "Files/Networking/NetworkStorage.h"


extern void Debug_AddTag(eTagNameType _type, const char* _pFormat, ...);

// ============================================================================
// File-scope save/load state (Run_LoadSave.cpp:16-23)
// ============================================================================

static int      g_saveGameVersion          = 851;
static IBuffer* g_loadGameStateBuffer      = NULL;
static int      g_loadGameStateBufferIndex = -1;

// ============================================================================
// Get_SaveGameVersion (Run_LoadSave.cpp:30)
// ============================================================================

int Get_SaveGameVersion()
{
    return g_saveGameVersion;
}

// ============================================================================
// GlobalState_Serialise (inlined into Command_SaveGame)
// ============================================================================

static void GlobalState_Serialise(IBuffer* _buffer)
{
    _buffer->Write((int32)851);
    _buffer->Write((int32)Game_Id);
    _buffer->Write((int32)Current_Room);
    _buffer->Write((int32)New_Room);
    _buffer->Write((int32)Transition_Kind);
    _buffer->Write((int32)Score);
    _buffer->Write(Score_ShowCaption);
    _buffer->Write(Score_ShowCaptionSet);
    _buffer->Write((Score_Caption != NULL) ? Score_Caption->get() : "");
    _buffer->Write((int32)Lives);
    _buffer->Write(Lives_ShowCaption);
    _buffer->Write((Lives_Caption != NULL) ? Lives_Caption->get() : "");
    _buffer->Write(Health);
    _buffer->Write(Health_ShowCaption);
    _buffer->Write((Health_Caption != NULL) ? Health_Caption->get() : "");
    _buffer->Write((int32)Cursor_Sprite);
    _buffer->Write((int32)Cursor_Subimage);
    _buffer->Write(Draw_Automatic);
}

// ============================================================================
// GlobalState_DeSerialise (Run_LoadSave.cpp:73)
// ============================================================================

bool GlobalState_DeSerialise(IBuffer* _buffer)
{
    g_saveGameVersion = _buffer->ReadS32();
    if (g_saveGameVersion == 851)
    {
        Game_Id              = _buffer->ReadS32();
        Current_Room         = _buffer->ReadS32();
        New_Room             = _buffer->ReadS32();
        Transition_Kind      = _buffer->ReadS32();
        Score                = _buffer->ReadS32();
        Score_ShowCaption    = _buffer->ReadBool();
        Score_ShowCaptionSet = _buffer->ReadBool();
        Score_Caption        = new RefString(_buffer->ReadString());
        Lives                = _buffer->ReadS32();
        Lives_ShowCaption    = _buffer->ReadBool();
        Lives_Caption        = new RefString(_buffer->ReadString());
        Health               = _buffer->ReadD64();
        Health_ShowCaption   = _buffer->ReadBool();
        Health_Caption       = new RefString(_buffer->ReadString());
        Cursor_Sprite        = _buffer->ReadS32();
        Cursor_Subimage      = _buffer->ReadS32();
        Draw_Automatic       = _buffer->ReadBool();
        return true;
    }
    return false;
}

// ============================================================================
// Command_SaveGame(int) (Run_LoadSave.cpp:227)
// ============================================================================

bool Command_SaveGame(int _bufferIndex)
{
    IBuffer* pBuffer = GetIBuffer(_bufferIndex);
    if (pBuffer == NULL)
    {
        return false;
    }

    GlobalState_Serialise(pBuffer);
    Variable_Global_Serialise(pBuffer);
    g_CM.Serialize(pBuffer);

    pBuffer->Write((int32)Run_Room_List.Length);
    pBuffer->Write((int32)room_maxid);
    pBuffer->Write((int32)room_maxtileid);

    for (int i = 0; i < Run_Room_List.Length; ++i)
    {
        bool hasRoom = (Run_Room_List.Array[i] != NULL);
        pBuffer->Write(hasRoom);
        if (i < Run_Room_List.Length && Run_Room_List.Array[i] != NULL)
        {
            Run_Room_List.Array[i]->Serialise(pBuffer);
        }
    }

    VirtualKeys_Serialise(pBuffer);

    if (g_isZeus && g_DebugBuild == 0)
    {
        Debug_AddTag(eTagGameEvent, "Save game");
    }

    return true;
}

// ============================================================================
// Command_LoadGame(int) (Run_LoadSave.cpp:255)
// ============================================================================

bool Command_LoadGame(int _bufferIndex)
{
    if (g_loadGameStateBufferIndex != -1)
    {
        dbg_csol.Output("WARNING: Load game being ignored due to load game already queued\n");
        return false;
    }

    IBuffer* pBuffer = GetIBuffer(_bufferIndex);
    if (pBuffer == NULL)
    {
        dbg_csol.Output("WARNING: No buffer available for %d\n", _bufferIndex);
        return false;
    }

    g_loadGameStateBuffer = pBuffer;

    if (g_isZeus && g_DebugBuild == 0)
    {
        Debug_AddTag(eTagGameEvent, "Load game");
    }

    return true;
}

// ============================================================================
// Check_LoadGameState (Run_LoadSave.cpp:283)
// ============================================================================

bool Check_LoadGameState()
{
    IBuffer* pBuffer = g_loadGameStateBuffer;
    if (pBuffer == NULL)
    {
        return false;
    }

    g_loadGameStateBuffer = NULL;

    bool res = false;
    if (GlobalState_DeSerialise(pBuffer))
    {
        if (Variable_Global_DeSerialise(pBuffer))
        {
            if (g_CM.DeSerialize(pBuffer))
            {
                res = true;

                Run_Room->ClearInstances();
                Run_Room->ClearDeactiveInstances();
                Object_ClearAllInstanceInfo();
                CInstance::ms_ID2Instance.Clear();

                int numRooms   = pBuffer->ReadS32();
                room_maxid     = pBuffer->ReadS32();
                room_maxtileid = pBuffer->ReadS32();

                int prevLength = Run_Room_List.Length;
                Run_Room_List.setLength(numRooms);

                for (int i = 0; i < numRooms; ++i)
                {
                    if (prevLength > 0 && i < Run_Room_List.Length)
                    {
                        CRoom* pOldRoom = Run_Room_List.Array[i];
                        if (pOldRoom != NULL)
                        {
                            if (g_isZeus)
                            {
                                for (int v = 0; v < MAX_VIEW; ++v)
                                {
                                    pOldRoom->GetView(v)->cameraID = -1;
                                }
                            }
                            delete pOldRoom;
                            Run_Room_List.Array[i] = NULL;
                        }
                    }

                    if (pBuffer->ReadBool())
                    {
                        Run_Room_List.Array[i] = new CRoom();
                        CRoom* pRoom = (i < Run_Room_List.Length) ? Run_Room_List.Array[i] : NULL;
                        pRoom->DeSerialise(pBuffer, i == Current_Room);
                    }
                }

                Run_Room = (Current_Room < Run_Room_List.Length) ? Run_Room_List.Array[Current_Room] : NULL;
                Draw_Room_SetSize();

                OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
                CInstance* pInst = *it;
                while (pInst != NULL)
                {
                    CInstance* pNext = it.Next();
                    if (CInstance::Find(pInst->GetID()) == NULL)
                    {
                        CInstance::Add(pInst);
                        CLayerManager::AddInstance(Run_Room, pInst);
                    }
                    pInst = pNext;
                }

                res = VirtualKeys_DeSerialise(pBuffer) && res;
            }
        }
    }

    if (g_loadGameStateBufferIndex != -1)
    {
        FreeIBuffer(g_loadGameStateBufferIndex);
        g_loadGameStateBufferIndex = -1;
    }

    return res;
}

// ============================================================================
// Command_SaveGame(String) (Run_LoadSave.cpp:327)
// ============================================================================

void Command_SaveGame(String fname)
{
    int bufIdx = CreateBuffer(0x20000, eBuffer_Format_Grow, 1);
    Command_SaveGame(bufIdx);

    IBuffer* pBuffer = GetIBuffer(bufIdx);
    char fullName[1024];
    LoadSave::_GetSaveFileName(fullName, sizeof(fullName), fname);
    LoadSave::WriteFile(fullName, (const char*)pBuffer->GetBuffer(), pBuffer->Tell());

    FreeIBuffer(bufIdx);
}

// ============================================================================
// Command_LoadGame(String) (Run_LoadSave.cpp:348)
// ============================================================================

void Command_LoadGame(String fname)
{
    if (fname == NULL)
    {
        dbg_csol.Output("WARNING: Game load failed, null filename passed\n");
        return;
    }

    char fullName[1024];
    fullName[0] = '\0';

    if (LoadSave::SaveFileExists(fname))
    {
        LoadSave::_GetSaveFileName(fullName, sizeof(fullName), fname);
    }
    else if (LoadSave::BundleFileExists(fname))
    {
        LoadSave::_GetBundleFileName(fullName, sizeof(fullName), fname);
    }

    HYYFILE hF = LoadSave::fopen(fullName, "rb");
    if (hF != NULL)
    {
        LoadSave::fseek(hF, 0, SEEK_END);
        int fsize = LoadSave::ftell(hF);
        LoadSave::fseek(hF, 0, SEEK_SET);

        int bufIdx = CreateBuffer(fsize, eBuffer_Format_Grow, 1);
        IBuffer* pBuffer = GetIBuffer(bufIdx);
        LoadSave::fread(pBuffer->GetBuffer(), 1, (size_t)fsize, hF);
        LoadSave::fclose(hF);

        Command_LoadGame(bufIdx);
        g_loadGameStateBufferIndex = bufIdx;
    }
    else
    {
        dbg_csol.Output("WARNING: Game load failed, %s not found\n", fullName);
    }
}
