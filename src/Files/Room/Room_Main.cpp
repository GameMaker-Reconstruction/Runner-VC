// ============================================================================
// Files/Room/Room_Main.cpp
// Global room list/name registry, room WAD chunk loading, room ordering,
// room duplication/assignment, and room max instance/tile ID counters.
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Platform/cARRAY_MEMORY.h"
#include "Files/Platform/cARRAY_STRUCTURE.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Draw.h"
#include "Files/Room/Room_Main.h"

#include "Files/Runner/YYFile.h"

// External Runner globals referenced by Room_Main.cpp
extern CRoom* Run_Room;
extern uint8* g_pWADBaseAddress;
extern int    Cursor_Subimage;

// File-scope room registries (STB_LOCAL in ELF)
static cARRAY_CLASS<CRoom*>        g_RoomItems;
static cARRAY_MEMORY<const char*>  g_RoomNames;
static cARRAY_STRUCTURE<int>       g_RoomList;

// ----------------------------------------------------------------------------
// Room_Init
// ----------------------------------------------------------------------------
void Room_Init()
{
    g_RoomItems.Init();
    g_RoomNames.Init();
    g_RoomList.Init();

    g_DisplayScaleX  = 1.0f;
    g_DisplayScaleY  = 1.0f;
    g_DisplayOffsetX = 0;
    g_DisplayOffsetY = 0;

    g_GUI_Width    = -1;
    g_GUI_Height   = -1;
    g_GUI_Maximise = false;
    g_GUI_Xoffset  = 2147483648.0f;
    g_GUI_Yoffset  = 2147483648.0f;
    g_GUI_X_Scale  = 1.0f;
    g_GUI_Y_Scale  = 1.0f;
    g_InGUI_Zone   = false;
}

// ----------------------------------------------------------------------------
// Room_Prepare
// ----------------------------------------------------------------------------
bool Room_Prepare()
{
    return true;
}

// ----------------------------------------------------------------------------
// Room_Load
// ----------------------------------------------------------------------------
bool Room_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    uint32 count = *(uint32*)_pChunk;
    g_RoomItems.setLength((int)count);
    g_RoomNames.setLength((int)count);

    for (uint32 i = 0; i < count; ++i)
    {
        uint32  offset = *(uint32*)(&_pChunk[4 * i + 4]);
        CRoom*  pRoom  = NULL;
        char*   pName  = NULL;

        if (offset != 0)
        {
            YYRoom* pYYRoom = (YYRoom*)(g_pWADBaseAddress + offset);
            if (pYYRoom != NULL)
            {
                pRoom = new CRoom();
                pRoom->LoadFromChunk(pYYRoom, _pBase);

                const char* pSrcName = (pYYRoom->pName != 0)
                    ? (const char*)(g_pWADBaseAddress + pYYRoom->pName)
                    : NULL;
                size_t len = strlen(pSrcName);
                pName = (char*)MemoryManager::Alloc(len + 1, __FILE__, __LINE__, true);
                strcpy(pName, pSrcName);
            }
        }

        if (g_RoomNames.Array[i] != NULL)
        {
            MemoryManager::Free((void*)g_RoomNames.Array[i]);
        }
        g_RoomItems.Array[i] = pRoom;
        g_RoomNames.Array[i] = pName;
    }

    return true;
}

// ----------------------------------------------------------------------------
// Room_Free
// ----------------------------------------------------------------------------
void Room_Free()
{
    Run_Room = NULL;
    g_RoomItems.setLength(0);
    g_RoomList.setLength(0);
    g_RoomNames.setLength(0);
}

// ----------------------------------------------------------------------------
// Room_Number
// ----------------------------------------------------------------------------
int Room_Number()
{
    return g_RoomItems.GetLength();
}

// ----------------------------------------------------------------------------
// Room_Exists
// ----------------------------------------------------------------------------
bool Room_Exists(int index)
{
    if (index >= 0 && index < g_RoomItems.GetLength())
    {
        return g_RoomItems.Get(index) != NULL;
    }
    return false;
}

// ----------------------------------------------------------------------------
// Room_Data
// ----------------------------------------------------------------------------
CRoom* Room_Data(int index)
{
    if (index >= 0 && index < g_RoomItems.GetLength())
    {
        return g_RoomItems.Get(index);
    }
    return NULL;
}

// ----------------------------------------------------------------------------
// Room_Name
// ----------------------------------------------------------------------------
String Room_Name(int index)
{
    if (index >= 0 && index < g_RoomItems.GetLength() && g_RoomItems.Get(index) != NULL)
    {
        return g_RoomNames.Get(index);
    }
    return "<undefined>";
}

// ----------------------------------------------------------------------------
// Room_Find
// ----------------------------------------------------------------------------
int Room_Find(String name)
{
    int count = g_RoomItems.GetLength();
    for (int i = 0; i < count; ++i)
    {
        if (g_RoomItems.Array[i] != NULL)
        {
            const char* pRoomName = g_RoomNames.Array[i];
            if (pRoomName != NULL && strcmp(pRoomName, name) == 0)
            {
                return i;
            }
        }
    }
    return -1;
}

// ----------------------------------------------------------------------------
// Room_Add
// ----------------------------------------------------------------------------
int Room_Add()
{
    int  idx = g_RoomNames.GetLength();
    char nameBuf[128];
    snprintf(nameBuf, sizeof(nameBuf), "__newroom%d", idx);

    const char* pName = YYStrDup(nameBuf);
    g_RoomNames.Insert(idx, pName);

    CRoom* pRoom = new CRoom();
    pRoom->CreateWADStorage();
    g_RoomItems.Insert(idx, pRoom);

    return idx;
}

// ----------------------------------------------------------------------------
// Room_Duplicate
// ----------------------------------------------------------------------------
int Room_Duplicate(int index)
{
    if (index < 0 || index >= g_RoomItems.GetLength() || g_RoomItems.Get(index) == NULL)
    {
        return -1;
    }

    int  newIdx = g_RoomItems.GetLength();
    char nameBuf[128];
    snprintf(nameBuf, sizeof(nameBuf), "__newroom%d", newIdx);

    const char* pName = YYStrDup(nameBuf);
    g_RoomNames.Insert(newIdx, pName);

    CRoom* pNewRoom = new CRoom();
    g_RoomItems.Insert(newIdx, pNewRoom);

    CRoom* pDst = g_RoomItems.Get(newIdx);
    pDst->m_isDuplicate = true;
    CRoom* pSrc = g_RoomItems.Get(index);
    pDst->Assign(pSrc, false, false);

    return newIdx;
}

// ----------------------------------------------------------------------------
// Room_Assign
// ----------------------------------------------------------------------------
bool Room_Assign(int index, int source)
{
    if (index < 0 || index >= g_RoomItems.GetLength() || g_RoomItems.Get(index) == NULL)
    {
        return false;
    }
    if (source < 0 || source >= g_RoomItems.GetLength() || g_RoomItems.Get(source) == NULL)
    {
        return false;
    }

    CRoom* pNewRoom = new CRoom();
    g_RoomItems.Set(index, pNewRoom);

    CRoom* pDst = g_RoomItems.Get(index);
    CRoom* pSrc = g_RoomItems.Get(source);
    pDst->Assign(pSrc, false, true);

    return true;
}

// ----------------------------------------------------------------------------
// Room_LoadOrder
// ----------------------------------------------------------------------------
bool Room_LoadOrder(YYHeader* _pHeader, int WAD_VERSION_NUMBER)
{
    (void)WAD_VERSION_NUMBER;
    uint8  wadVer = (uint8)((_pHeader->debug >> 8) & 0xFF);
    int32* pCount = NULL;
    int32* pList  = NULL;

    if (wadVer > 7)
    {
        switch (wadVer)
        {
        case 10:
            pCount = (int32*)((char*)_pHeader + 104);
            pList  = (int32*)((char*)_pHeader + 108);
            break;
        case 11:
            pCount = (int32*)((char*)_pHeader + 112);
            pList  = (int32*)((char*)_pHeader + 116);
            break;
        case 12:
            pCount = (int32*)((char*)_pHeader + 120);
            pList  = (int32*)((char*)_pHeader + 124);
            break;
        case 13:
            pCount = (int32*)((char*)_pHeader + 124);
            pList  = (int32*)((char*)_pHeader + 128);
            break;
        default:
            if (wadVer < 14)
            {
                pCount = &_pHeader->count;
                pList  = (int32*)(_pHeader + 1);
            }
            else
            {
                pCount = (int32*)((char*)_pHeader + 128);
                pList  = (int32*)((char*)_pHeader + 132);
            }
            break;
        }
    }
    else
    {
        pCount = &_pHeader->guid4;
        pList  = (int32*)&_pHeader->pGameName;
    }

    int count = *pCount;
    g_RoomList.setLength(count);
    for (int i = 0; i < count; ++i)
    {
        g_RoomList.Array[i] = pList[i];
    }

    return true;
}

// ----------------------------------------------------------------------------
// Room_First / Room_Last / Room_Previous / Room_Next
// ----------------------------------------------------------------------------
int Room_First()
{
    return g_RoomList.Array[0];
}

int Room_Last()
{
    return g_RoomList.Array[g_RoomList.Length - 1];
}

int Room_Previous(int current)
{
    int result = -1;
    for (int i = 0; i < g_RoomList.Length - 1; ++i)
    {
        result = g_RoomList.Array[i];
        if (g_RoomList.Array[i + 1] == current)
        {
            break;
        }
    }
    return result;
}

int Room_Next(int current)
{
    int result = -1;
    for (int i = g_RoomList.Length - 2; i >= 0; --i)
    {
        result = g_RoomList.Array[i + 1];
        if (g_RoomList.Array[i] == current)
        {
            break;
        }
    }
    return result;
}

// ----------------------------------------------------------------------------
// Room maxid / maxtileid accessors
// ----------------------------------------------------------------------------
int Room_Get_maxid()
{
    return room_maxid;
}

void Room_Set_maxid(int value)
{
    room_maxid = value;
}

int Room_Get_maxtileid()
{
    return room_maxtileid;
}

void Room_Set_maxtileid(int value)
{
    room_maxtileid = value;
}

// ----------------------------------------------------------------------------
// FINALIZE_Room_Main
// ----------------------------------------------------------------------------
void FINALIZE_Room_Main()
{
    Room_Free();
    Cursor_Subimage = 0;
}
