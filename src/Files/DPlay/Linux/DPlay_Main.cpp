// ============================================================================
// Files/DPlay/Linux/DPlay_Main.cpp
// Legacy DirectPlay multiplayer API stubs for Linux.
// ============================================================================

#include "Platform/common.h"

struct RValue;

// ============================================================================
// File-scope globals (Files/DPlay/Linux/DPlay_Main.cpp:31, 32, 149)
// ============================================================================

int  DPlay_Connect_Status = 0;
int  DPlay_Session_Status = 0;
bool migratehost          = false;

// ============================================================================
// DirectPlay Linux stubs (0x005f6940 .. 0x005f6b20)
// ============================================================================

bool InitDPlay()
{
    return false;
}

bool DPlay_Init_IPX()
{
    return false;
}

bool DPlay_Init_TCPIP(String name)
{
    (void)name;
    return false;
}

bool DPlay_Init_Modem(String InitString, String PhoneNr)
{
    (void)InitString;
    (void)PhoneNr;
    return false;
}

bool DPlay_Init_Serial(int ComPort, int BaudRate, int StopBits, int Parity, int Flow)
{
    (void)ComPort;
    (void)BaudRate;
    (void)StopBits;
    (void)Parity;
    (void)Flow;
    return false;
}

void DPlay_End()
{
}

void DPlay_Session_Mode(bool migrate)
{
    migratehost = migrate;
}

bool DPlay_Session_Create(String name, int maxplay, String playname)
{
    (void)name;
    (void)maxplay;
    (void)playname;
    return false;
}

void DPlay_Session_End()
{
}

int DPlay_Session_Find()
{
    return 0;
}

String DPlay_Session_Name(int ind)
{
    (void)ind;
    return NULL;
}

bool DPlay_Session_Join(int ind, String playname)
{
    (void)ind;
    (void)playname;
    return false;
}

int DPlay_Player_Find()
{
    return 0;
}

String DPlay_Player_Name(int ind)
{
    (void)ind;
    return NULL;
}

int DPlay_Player_Id(int ind)
{
    (void)ind;
    return 0;
}

bool DPlay_Data_Write(int ind, RValue* val)
{
    (void)ind;
    (void)val;
    return false;
}

void DPlay_Data_Read(int ind, RValue* Result)
{
    (void)ind;
    (void)Result;
}

void DPlay_Data_Mode(bool guaranteed)
{
    (void)guaranteed;
}

bool DPlay_Message_Send(uint32 player, int id, RValue* val)
{
    (void)player;
    (void)id;
    (void)val;
    return false;
}

bool DPlay_Message_Send_Guaranteed(int player, int id, RValue* val)
{
    (void)player;
    (void)id;
    (void)val;
    return false;
}

bool DPlay_Message_Send_Name(String player, int id, RValue* val)
{
    (void)player;
    (void)id;
    (void)val;
    return false;
}

bool DPlay_Message_Send_Name_Guaranteed(String player, int id, RValue* val)
{
    (void)player;
    (void)id;
    (void)val;
    return false;
}

bool DPlay_Message_Receive(int player)
{
    (void)player;
    return false;
}

bool DPlay_Message_Receive_Name(String player)
{
    (void)player;
    return false;
}

int DPlay_Message_Id()
{
    return 0;
}

void DPlay_Message_Value(RValue* Result)
{
    (void)Result;
}

int DPlay_Message_Player()
{
    return 0;
}

String DPlay_Message_Name()
{
    return "Unknown";
}

int DPlay_Message_Count(int player)
{
    (void)player;
    return 0;
}

void DPlay_Message_Clear(int player)
{
    (void)player;
}

void DPlay_IPaddress(String& Result)
{
    (void)Result;
}
