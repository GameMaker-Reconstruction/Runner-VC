// ============================================================================
// Files/Networking/Networking_Manager.cpp
// Global socket pool management, asynchronous GML network event dispatch,
// GML network_* built-in function registration, and reliable UDP delivery
// queue (CRC-checked reliable/unreliable/ACK packet protocol).
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#ifndef FD_SETSIZE
#define FD_SETSIZE 1024
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#if !defined(_WIN32)
#include <strings.h>
#endif
#include <netinet/in.h>
#endif

#include "Platform/common.h"
#include "Platform/CRC.h"
#include "Platform/Hash.h"
#include "Platform/SLinkedList.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Manager.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Function.h"
#include "Files/Event/Event_Class.h"
#include "Files/Event/Event_Main.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Variable/Variable_BuiltIn.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Networking/yySocket.h"
#include "Files/Networking/yyServer.h"
#include "Files/Networking/Networking_Manager.h"

// ============================================================================
// External declarations for peer-module functions
// ============================================================================

extern "C" int64 Timing_Time();

extern void F_DsMapCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern void F_DsMapClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
extern bool F_DsMapAdd_Internal(int _index, char* _key, double _val);
extern bool F_DsMapAdd_Internal(int _index, char* _key, char* _val);

// ============================================================================
// Reliable UDP internal types (Networking_Manager.cpp, verified against DWARF)
// ============================================================================

typedef int TRelyPacketId;

struct SRelyAck
{
    /* +0x0000 */ const char*   from_addr;
    /* +0x0004 */ int           from_port;
    /* +0x0008 */ int           socket_id;
    /* +0x000c */ TRelyPacketId packet_ids[255];
    /* +0x0408 */ uint8         first_packet;
    /* +0x0409 */ uint8         next_packet;
    /* +0x040c */ SRelyAck*     next;
    /* +0x0410 */ SRelyAck*     prev;
    /* +0x0414 */ int64         last_ack_send_time;
};

YY_LAYOUT_ASSERT(sizeof(SRelyAck) == 0x41c,                            "SRelyAck size mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyAck, packet_ids)         == 0x000c,     "SRelyAck::packet_ids offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyAck, first_packet)       == 0x0408,     "SRelyAck::first_packet offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyAck, next_packet)        == 0x0409,     "SRelyAck::next_packet offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyAck, next)               == 0x040c,     "SRelyAck::next offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyAck, prev)               == 0x0410,     "SRelyAck::prev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyAck, last_ack_send_time) == 0x0414,     "SRelyAck::last_ack_send_time offset mismatch");

struct SRelyEntry
{
    /* +0x0000 */ TRelyPacketId packetId;
    /* +0x0004 */ uint32        bufferId;
    /* +0x0008 */ char*         send_addr;
    /* +0x000c */ int           send_port;
    /* +0x0010 */ int           socket_id;
    /* +0x0014 */ int64         lastSendTime;
    /* +0x001c */ SRelyEntry*   next;
    /* +0x0020 */ SRelyEntry*   prev;
};

YY_LAYOUT_ASSERT(sizeof(SRelyEntry) == 0x24,                           "SRelyEntry size mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyEntry, bufferId)     == 0x0004,         "SRelyEntry::bufferId offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyEntry, send_addr)    == 0x0008,         "SRelyEntry::send_addr offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyEntry, lastSendTime) == 0x0014,         "SRelyEntry::lastSendTime offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyEntry, next)         == 0x001c,         "SRelyEntry::next offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRelyEntry, prev)         == 0x0020,         "SRelyEntry::prev offset mismatch");

struct SRelyHeaderUnreliable
{
    /* +0x0000 */ uint32        crc;
    /* +0x0004 */ unsigned char type;
};

YY_LAYOUT_ASSERT(sizeof(SRelyHeaderUnreliable) == 8, "SRelyHeaderUnreliable size mismatch");

struct SRelyHeaderReliable
{
    /* +0x0000 */ uint32        crc;
    /* +0x0004 */ unsigned char type;
    /* +0x0008 */ uint32        packet_id;
};

YY_LAYOUT_ASSERT(sizeof(SRelyHeaderReliable) == 12, "SRelyHeaderReliable size mismatch");

// ============================================================================
// File-scope globals (Files/Networking/Networking_Manager.cpp:38-1253)
// ============================================================================

SSocket       g_SocketPool[MAX_SOCKETS];
int           g_Network_DSMAP           = -1;
RValue        g_NetworkArgs[2];
bool          g_SocketInitDone          = false;
int           g_network_connect_timeout = 50000;
bool          g_network_async_connect   = false;

SRelyAck*     g_ack_head                = NULL;
SRelyAck*     g_ack_tail                = NULL;
SRelyEntry*   g_reliableHead            = NULL;
SRelyEntry*   g_reliableTail            = NULL;
TRelyPacketId g_nextPacketId            = 1;
int64         g_lastAckSendTime         = 0;
float         g_rely_resend_time        = 3.0f;
float         g_ack_send_time           = 1.0f;

// ============================================================================
// Forward declarations of GML networking built-in functions
// ============================================================================

void F_NETWORK_Destroy_Socket(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Create_Socket(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Create_Socket_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Create_Server(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Create_Server_Raw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Connect(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Connect_ex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Send_Packet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Send_Raw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Send_UDP(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Send_UDP_Raw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Resolve(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Send_Broadcast(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Set_Timeout(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);
void F_NETWORK_Set_Config(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// Forward declarations of reliable UDP helpers
SRelyAck*   RelyAckFindClient(const char* from_addr, int from_port, int socket_id);
int         RelyAckNumPackets(SRelyAck* sra);
void        RelyAckClearPackets(SRelyAck* sra);
int         RelyAckBuildPacket(SRelyAck* sra);
bool        RelyAckAdd(int socket_id, const char* from_addr, int from_port, uint32 packet_id);
void        RelyAckSendToClient(SRelyAck* ptr);
void        RelyAddPacket(SRelyEntry* sre);
void        RelyAddPacket(int socket_id, const char* send_addr, int send_port, uint32 bufferId, TRelyPacketId packetId);
SRelyEntry* RelyFindPacket(TRelyPacketId packetId);
void        RelyRemovePacket(SRelyEntry* sre);
void        RelyDeletePacket(SRelyEntry* sre);
bool        RelyDeletePacket(TRelyPacketId packetId);
void        RelyClearList();
int         RelySendData(int socket_id, const char* send_addr, int port, int buffer_id, int size);

// ============================================================================
// InitNetworkEvent (0x0067a3c0)
// ============================================================================

void InitNetworkEvent()
{
    RValue result;
    g_NetworkArgs[0].kind = VALUE_REAL;
    g_NetworkArgs[0].v64  = 0;
    g_NetworkArgs[1].kind = VALUE_REAL;
    g_NetworkArgs[1].v64  = 0;

    if (g_Network_DSMAP < 0)
    {
        g_NetworkArgs[0].val = 8.0;
        F_DsMapCreate(result, NULL, NULL, 1, g_NetworkArgs);
        g_Network_DSMAP = (int)result.val;
    }
    else
    {
        g_NetworkArgs[0].kind = VALUE_REAL;
        g_NetworkArgs[0].val  = (double)g_Network_DSMAP;
        F_DsMapClear(result, NULL, NULL, 1, g_NetworkArgs);
    }
}

// ============================================================================
// ThrowConnectingSocketNetworkEvent (0x0067a4a0)
// ============================================================================

void ThrowConnectingSocketNetworkEvent(
    int   _ServerID,
    int   _SocketID,
    int   _port,
    int   _other_port,
    char* _ip,
    bool  connecting)
{
    InitNetworkEvent();

    double evType = connecting
        ? (double)eNetworkingEventType_Connecting
        : (double)eNetworkingEventType_Disconnecting;
    F_DsMapAdd_Internal(g_Network_DSMAP, "type",       evType);
    F_DsMapAdd_Internal(g_Network_DSMAP, "id",         (double)_ServerID);
    F_DsMapAdd_Internal(g_Network_DSMAP, "socket",     (double)_SocketID);
    F_DsMapAdd_Internal(g_Network_DSMAP, "port",       (double)_port);
    F_DsMapAdd_Internal(g_Network_DSMAP, "other_port", (double)_other_port);
    F_DsMapAdd_Internal(g_Network_DSMAP, "ip",         _ip);

    g_HTTP_AsyncLoad = g_Network_DSMAP;

    for (int i = 0; i < obj_numb_event[EVENT_OTHER][68]; ++i)
    {
        int        objIdx = obj_has_event[EVENT_OTHER][68].arr[i];
        CObjectGM* pObj   = Object_Data(objIdx);
        SLinkedList<CInstance>::iterator it = pObj->GetIterator();
        for (CInstance* pInst = *it; pInst != NULL; pInst = it.Next())
        {
            Perform_Event(pInst, pInst, EVENT_OTHER, 68);
        }
    }

    g_HTTP_AsyncLoad = -1;
}

// ============================================================================
// ThrowNonBlockingConnectSocketNetworkEvent (0x0067a710)
// ============================================================================

void ThrowNonBlockingConnectSocketNetworkEvent(int _SocketID, bool success)
{
    InitNetworkEvent();

    F_DsMapAdd_Internal(g_Network_DSMAP, "type",      (double)eNetworkingEventType_NonBlockingConnect);
    F_DsMapAdd_Internal(g_Network_DSMAP, "socket",    (double)_SocketID);
    F_DsMapAdd_Internal(g_Network_DSMAP, "id",        (double)_SocketID);
    F_DsMapAdd_Internal(g_Network_DSMAP, "succeeded", (double)(success ? 1 : 0));

    yySocket* pSock = (g_SocketPool[_SocketID].m_pServer != NULL)
        ? g_SocketPool[_SocketID].m_pServer->m_pServerSocket
        : g_SocketPool[_SocketID].m_pSocket;
    F_DsMapAdd_Internal(g_Network_DSMAP, "ip",   pSock->GetIP());
    F_DsMapAdd_Internal(g_Network_DSMAP, "port", (double)pSock->GetPort());

    g_HTTP_AsyncLoad = g_Network_DSMAP;

    for (int i = 0; i < obj_numb_event[EVENT_OTHER][68]; ++i)
    {
        int        objIdx = obj_has_event[EVENT_OTHER][68].arr[i];
        CObjectGM* pObj   = Object_Data(objIdx);
        SLinkedList<CInstance>::iterator it = pObj->GetIterator();
        for (CInstance* pInst = *it; pInst != NULL; pInst = it.Next())
        {
            Perform_Event(pInst, pInst, EVENT_OTHER, 68);
        }
    }

    g_HTTP_AsyncLoad = -1;
}

// ============================================================================
// ThrowNetworkEvent (0x0067a980)
// ============================================================================

void ThrowNetworkEvent(int SocketID, int BufferIndex, int _size)
{
    InitNetworkEvent();

    F_DsMapAdd_Internal(g_Network_DSMAP, "type",   (double)eNetworkingEventType_IncomingData);
    F_DsMapAdd_Internal(g_Network_DSMAP, "id",     (double)SocketID);
    F_DsMapAdd_Internal(g_Network_DSMAP, "buffer", (double)BufferIndex);
    F_DsMapAdd_Internal(g_Network_DSMAP, "size",   (double)_size);

    yySocket* pSock = (g_SocketPool[SocketID].m_pServer != NULL)
        ? g_SocketPool[SocketID].m_pServer->m_pServerSocket
        : g_SocketPool[SocketID].m_pSocket;
    F_DsMapAdd_Internal(g_Network_DSMAP, "ip",   pSock->GetIP());
    F_DsMapAdd_Internal(g_Network_DSMAP, "port", (double)pSock->GetPort());

    g_HTTP_AsyncLoad = g_Network_DSMAP;

    for (int i = 0; i < obj_numb_event[EVENT_OTHER][68]; ++i)
    {
        int        objIdx = obj_has_event[EVENT_OTHER][68].arr[i];
        CObjectGM* pObj   = Object_Data(objIdx);
        SLinkedList<CInstance>::iterator it = pObj->GetIterator();
        for (CInstance* pInst = *it; pInst != NULL; pInst = it.Next())
        {
            Perform_Event_Object_ASync(pInst, pInst, pInst->i_objectindex, EVENT_OTHER, 68);
        }
    }

    g_HTTP_AsyncLoad = -1;
}

// ============================================================================
// PollServersOnly (0x0067abf0)
// ============================================================================

void PollServersOnly()
{
    for (int i = 0; i < MAX_SOCKETS; ++i)
    {
        if (g_SocketPool[i].m_InUse && g_SocketPool[i].m_pServer != NULL)
        {
            g_SocketPool[i].m_pServer->Process();
        }
    }
}

// ============================================================================
// ProcessNetworking (0x0067ac30)
// ============================================================================

void ProcessNetworking()
{
    for (int i = 0; i < MAX_SOCKETS; ++i)
    {
        if (!g_SocketPool[i].m_InUse)
        {
            continue;
        }

        if (g_SocketPool[i].m_pSocket != NULL)
        {
            g_SocketPool[i].m_pSocket->Process();
        }

        if (g_SocketPool[i].m_pServer != NULL)
        {
            g_SocketPool[i].m_pServer->Process();
        }
        else
        {
            yySocket* pSock = g_SocketPool[i].m_pSocket;
            if (pSock != NULL &&
                pSock->GetRecvBuffer() != NULL &&
                !g_SocketPool[i].m_ServerOwned &&
                !pSock->m_bConnecting &&
                !pSock->m_bHandshaking)
            {
                switch (pSock->GetType())
                {
                case eSocketType_tcp:
                case eSocketType_tcp_psn:
                    pSock->ReadAndProcessDataStream(NULL);
                    break;
                case eSocketType_udp:
                case eSocketType_udp_psn:
                    pSock->ProcessUDP();
                    break;
                default:
                    break;
                }
            }
        }
    }

    RelyTick();
}

// ============================================================================
// InitNetworking (0x0067af90)
// ============================================================================

void InitNetworking()
{
    for (int i = 0; i < MAX_SOCKETS; ++i)
    {
        g_SocketPool[i].m_InUse       = false;
        g_SocketPool[i].m_ServerOwned = false;
        g_SocketPool[i].m_pSocket     = NULL;
        g_SocketPool[i].m_pServer     = NULL;
    }
}

// ============================================================================
// AllocSocket (0x0067afd0)
// ============================================================================

int AllocSocket()
{
    for (int i = 0; i < MAX_SOCKETS; ++i)
    {
        if (!g_SocketPool[i].m_InUse)
        {
            g_SocketPool[i].m_InUse       = true;
            g_SocketPool[i].m_ServerOwned = false;
            g_SocketPool[i].m_pSocket     = NULL;
            g_SocketPool[i].m_pServer     = NULL;
            return i;
        }
    }
    return -1;
}

// ============================================================================
// FreeSocket(int) (0x0067b010)
// ============================================================================

void FreeSocket(int i)
{
    if (!g_SocketPool[i].m_InUse)
    {
        return;
    }

    g_SocketPool[i].m_InUse       = false;
    g_SocketPool[i].m_ServerOwned = false;

    if (g_SocketPool[i].m_pServer != NULL)
    {
        for (int j = 0; j < MAX_SOCKETS; ++j)
        {
            if (g_SocketPool[j].m_ServerOwned &&
                g_SocketPool[i].m_pServer->DeleteSocket(g_SocketPool[j].m_pSocket))
            {
                g_SocketPool[j].m_ServerOwned = false;
            }
        }

        delete g_SocketPool[i].m_pServer;
    }

    if (g_SocketPool[i].m_pSocket != NULL)
    {
        for (int k = 0; k < MAX_SOCKETS; ++k)
        {
            if (g_SocketPool[k].m_InUse && g_SocketPool[k].m_pServer != NULL)
            {
                g_SocketPool[k].m_pServer->DeleteSocket(g_SocketPool[i].m_pSocket);
            }
        }

        g_SocketPool[i].m_pSocket->Close();
        g_SocketPool[i].m_pSocket->SetState(eNetwork_Closed);
        delete g_SocketPool[i].m_pSocket;
    }

    g_SocketPool[i].m_pSocket = NULL;
    g_SocketPool[i].m_pServer = NULL;
}

// ============================================================================
// FreeSocket(yySocket*) (0x0067b140)
// ============================================================================

int FreeSocket(yySocket* _pSocket)
{
    for (int i = 0; i < MAX_SOCKETS; ++i)
    {
        if (g_SocketPool[i].m_InUse && g_SocketPool[i].m_pSocket == _pSocket)
        {
            g_SocketPool[i].m_InUse       = false;
            g_SocketPool[i].m_ServerOwned = false;

            if (_pSocket != NULL)
            {
                delete _pSocket;
            }
            if (g_SocketPool[i].m_pServer != NULL)
            {
                delete g_SocketPool[i].m_pServer;
            }

            g_SocketPool[i].m_pSocket = NULL;
            g_SocketPool[i].m_pServer = NULL;
            return i;
        }
    }
    return -1;
}

// ============================================================================
// GetSocketIndex (0x0067b1e0)
// ============================================================================

int GetSocketIndex(yySocket* _pSocket)
{
    for (int i = 0; i < MAX_SOCKETS; ++i)
    {
        if (g_SocketPool[i].m_InUse && g_SocketPool[i].m_pSocket == _pSocket)
        {
            return i;
        }
    }
    return -1;
}

// ============================================================================
// GML Built-in Functions: network_*
// ============================================================================

void F_NETWORK_Destroy_Socket(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    int sockID = YYGetInt32(arg, 0);
    FreeSocket(sockID);
}

void F_NETWORK_Create_Socket(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (!g_SocketInitDone)
    {
        yySocket::Startup();
        g_SocketInitDone = true;
    }

    eSocketType type = (eSocketType)YYGetInt32(arg, 0);
    if ((unsigned int)(g_IDE_Version - 2) >= 3u && type != eSocketType_tcp)
    {
        return;
    }

    if (type == eSocketType_Bluetooth)
    {
        Error_Show_Action("Error: Bluetooth not yet implemented", false);
    }

    int slot = AllocSocket();
    if (slot < 0)
    {
        Error_Show_Action("Cannot allocate any more sockets", false);
        return;
    }

    yySocket* pSock = new yySocket(type);
    g_SocketPool[slot].m_pSocket = pSock;
    pSock->Init();
    pSock->SetSocketID(slot);
    pSock->AllocateBuffer(0x10000);

    if (type == eSocketType_udp || type == eSocketType_udp_psn)
    {
        pSock->CreateSocket();
    }

    Result.val = (double)slot;
}

void F_NETWORK_Create_Socket_Ext(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (!g_SocketInitDone)
    {
        yySocket::Startup();
        g_SocketInitDone = true;
    }

    eSocketType type = (eSocketType)YYGetInt32(arg, 0);
    if ((unsigned int)(g_IDE_Version - 2) >= 3u && type != eSocketType_tcp)
    {
        return;
    }

    if (type == eSocketType_Bluetooth)
    {
        Error_Show_Action("Error: Bluetooth not yet implemented", false);
    }

    int slot = AllocSocket();
    if (slot < 0)
    {
        Error_Show_Action("Cannot allocate any more sockets", false);
        return;
    }

    yySocket* pSock = new yySocket(type);
    g_SocketPool[slot].m_pSocket = pSock;
    pSock->Init();
    pSock->SetSocketID(slot);
    pSock->AllocateBuffer(0x10000);
    pSock->CreateSocket();

    struct sockaddr_in name;
    memset(&name, 0, sizeof(name));
    name.sin_family      = AF_INET;
    name.sin_addr.s_addr = INADDR_ANY;
    name.sin_port        = htons((uint16)YYGetInt32(arg, 1));

    if (type == eSocketType_tcp_psn || pSock->Bind((const SOCKADDR*)&name, sizeof(name)) >= 0)
    {
        Result.val = (double)slot;
    }
    else
    {
        FreeSocket(slot);
    }
}

static void createServerHelper(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg, bool isRaw)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (!g_SocketInitDone)
    {
        yySocket::Startup();
        g_SocketInitDone = true;
    }

    int maxClients = YYGetInt32(arg, 2);
    if (maxClients >= 1015)
    {
        char errBuf[256];
        sprintf(errBuf, "Maximum number of clients for server must be less than %d on this platform", 1014);
        Error_Show_Action(errBuf, false);
        return;
    }

    if (maxClients <= 0)
    {
        Error_Show_Action("Maximum number of clients for server cannot be less than 1", false);
        return;
    }

    eSocketType type = (eSocketType)YYGetInt32(arg, 0);
    if ((unsigned int)(g_IDE_Version - 2) >= 3u && type != eSocketType_tcp)
    {
        return;
    }

    if (type == eSocketType_Bluetooth)
    {
        Error_Show_Action("Error: Bluetooth not yet implemented", false);
    }

    int slot = AllocSocket();
    if (slot < 0)
    {
        Error_Show_Action("Cannot allocate anymore sockets", false);
        return;
    }

    yyServer* pServer = new yyServer(isRaw);
    int effectiveMax  = ((unsigned int)(g_IDE_Version - 2) < 3u) ? maxClients : 1;
    g_SocketPool[slot].m_pServer = pServer;

    int port = YYGetInt32(arg, 1);
    if (pServer->Init(type, port, effectiveMax, false) < 0)
    {
        if (g_SocketPool[slot].m_pServer != NULL)
        {
            delete g_SocketPool[slot].m_pServer;
        }
        g_SocketPool[slot].m_pServer     = NULL;
        g_SocketPool[slot].m_InUse       = false;
        g_SocketPool[slot].m_ServerOwned = false;
        Result.val                       = -1.0;
    }
    else
    {
        g_SocketPool[slot].m_pServer->SetSocketID(slot);
        Result.val = (double)slot;
    }
}

void F_NETWORK_Create_Server(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    createServerHelper(Result, selfinst, otherinst, argc, arg, false);
}

void F_NETWORK_Create_Server_Raw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    createServerHelper(Result, selfinst, otherinst, argc, arg, true);
}

void F_NETWORK_Connect(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (!g_SocketInitDone)
    {
        yySocket::Startup();
        g_SocketInitDone = true;
    }

    if (argc != 3)
    {
        Error_Show_Action("Illegal argument count", false);
        return;
    }

    int sockID = YYGetInt32(arg, 0);
    if (sockID < 0)
    {
        Error_Show_Action("Illegal socket index", false);
        return;
    }

    yySocket*   pSock = g_SocketPool[sockID].m_pSocket;
    const char* pURL  = YYGetString(arg, 1);
    int         port  = YYGetInt32(arg, 2);
    Result.val = (double)pSock->ConnectGMS((char*)pURL, port);
}

void F_NETWORK_Connect_ex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (!g_SocketInitDone)
    {
        yySocket::Startup();
        g_SocketInitDone = true;
    }

    if ((unsigned int)(g_IDE_Version - 2) <= 2u)
    {
        int sockID = YYGetInt32(arg, 0);
        if (sockID < 0)
        {
            Error_Show_Action("Illegal socket index", false);
            return;
        }

        yySocket*   pSock = g_SocketPool[sockID].m_pSocket;
        const char* pURL  = YYGetString(arg, 1);
        int         port  = YYGetInt32(arg, 2);
        Result.val = (double)pSock->Connect((char*)pURL, port);
    }
}

void F_NETWORK_Send_Packet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    unsigned int sockID = (unsigned int)YYGetInt32(arg, 0);
    int          bufID  = YYGetInt32(arg, 1);
    int          size   = YYGetInt32(arg, 2);

    if (sockID < (unsigned int)MAX_SOCKETS && g_SocketPool[sockID].m_InUse)
    {
        IBuffer* pBuf = GetIBuffer(bufID);
        if (pBuf != NULL)
        {
            yySocket* pSock = g_SocketPool[sockID].m_pSocket;
            if (pSock == NULL)
            {
                pSock = g_SocketPool[sockID].m_pServer->m_pServerSocket;
            }
            Result.val = (double)pSock->SendPacket(pBuf->m_pMemory, size);
        }
    }
}

void F_NETWORK_Send_Raw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if ((unsigned int)(g_IDE_Version - 2) <= 2u)
    {
        unsigned int sockID = (unsigned int)YYGetInt32(arg, 0);
        int          bufID  = YYGetInt32(arg, 1);
        uint32       size   = (uint32)YYGetInt32(arg, 2);

        if (sockID < (unsigned int)MAX_SOCKETS && g_SocketPool[sockID].m_InUse)
        {
            IBuffer* pBuf = GetIBuffer(bufID);
            if (pBuf != NULL)
            {
                yySocket* pSock = g_SocketPool[sockID].m_pSocket;
                if (pSock == NULL)
                {
                    pSock = g_SocketPool[sockID].m_pServer->m_pServerSocket;
                }
                Result.val = (double)pSock->Write(pBuf->m_pMemory, size);
            }
        }
    }
}

void F_NETWORK_Send_UDP(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if ((unsigned int)(g_IDE_Version - 2) <= 2u)
    {
        unsigned int sockID = (unsigned int)YYGetInt32(arg, 0);
        const char*  pURL   = YYGetString(arg, 1);
        int          port   = YYGetInt32(arg, 2);
        int          bufID  = YYGetInt32(arg, 3);
        int          size   = YYGetInt32(arg, 4);

        double ret = -1.0;
        if (sockID < (unsigned int)MAX_SOCKETS && g_SocketPool[sockID].m_InUse)
        {
            IBuffer* pBuf = GetIBuffer(bufID);
            if (pBuf != NULL)
            {
                yySocket* pSock = g_SocketPool[sockID].m_pSocket;
                if (pSock != NULL && pSock->GetReliable())
                {
                    ret = (double)RelySendReliable((int)sockID, pURL, port, bufID, size);
                }
                else
                {
                    if (pSock == NULL)
                    {
                        pSock = g_SocketPool[sockID].m_pServer->m_pServerSocket;
                    }
                    ret = (double)pSock->SendUDPPacket((char*)pURL, port, pBuf->m_pMemory, size, true);
                }
            }
        }
        Result.val = ret;
    }
}

void F_NETWORK_Send_UDP_Raw(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if ((unsigned int)(g_IDE_Version - 2) <= 2u)
    {
        unsigned int sockID = (unsigned int)YYGetInt32(arg, 0);
        const char*  pURL   = YYGetString(arg, 1);
        int          port   = YYGetInt32(arg, 2);
        int          bufID  = YYGetInt32(arg, 3);
        int          size   = YYGetInt32(arg, 4);

        double ret = -1.0;
        if (sockID < (unsigned int)MAX_SOCKETS && g_SocketPool[sockID].m_InUse)
        {
            IBuffer* pBuf = GetIBuffer(bufID);
            if (pBuf != NULL)
            {
                yySocket* pSock = g_SocketPool[sockID].m_pSocket;
                if (pSock == NULL)
                {
                    pSock = g_SocketPool[sockID].m_pServer->m_pServerSocket;
                }
                ret = (double)pSock->SendUDPPacket((char*)pURL, port, pBuf->m_pMemory, size, false);
            }
        }
        Result.val = ret;
    }
}

void F_NETWORK_Resolve(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    if (!g_SocketInitDone)
    {
        yySocket::Startup();
        g_SocketInitDone = true;
    }

    const char* pURL      = YYGetString(arg, 0);
    char*       pResolved = yySocket::ResolveToString((char*)pURL);
    YYCreateString(&Result, pResolved);
}

void F_NETWORK_Send_Broadcast(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (!g_SocketInitDone)
    {
        yySocket::Startup();
        g_SocketInitDone = true;
    }

    if ((unsigned int)(g_IDE_Version - 2) <= 2u)
    {
        int checkBuf = YYGetInt32(arg, 2);
        if (GetIBuffer(checkBuf) == NULL)
        {
            Error_Show_Action("Illegal Buffer ID", false);
            return;
        }

        unsigned int sockID = (unsigned int)YYGetInt32(arg, 0);
        int          port   = YYGetInt32(arg, 1);
        int          bufID  = YYGetInt32(arg, 2);
        int          size   = YYGetInt32(arg, 3);

        if (sockID < (unsigned int)MAX_SOCKETS && g_SocketPool[sockID].m_InUse)
        {
            IBuffer* pBuf = GetIBuffer(bufID);
            if (pBuf != NULL)
            {
                yySocket* pSock = g_SocketPool[sockID].m_pSocket;
                if (pSock == NULL)
                {
                    pSock = g_SocketPool[sockID].m_pServer->m_pServerSocket;
                }
                int res = pSock->Broadcast(port, pBuf->m_pMemory, size);
                Result.val = (double)((res < 0) ? res : size);
            }
        }
    }
}

void F_NETWORK_Set_Timeout(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    unsigned int sockID       = (unsigned int)YYGetInt32(arg, 0);
    int          readTimeout  = YYGetInt32(arg, 1);
    int          writeTimeout = YYGetInt32(arg, 2);

    if (sockID < (unsigned int)MAX_SOCKETS && g_SocketPool[sockID].m_InUse)
    {
        yySocket* pSock = g_SocketPool[sockID].m_pSocket;
        if (pSock == NULL)
        {
            pSock = g_SocketPool[sockID].m_pServer->m_pServerSocket;
        }
        Result.val = (double)pSock->SetTimeout(readTimeout, writeTimeout);
    }
}

void F_NETWORK_Set_Config(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    switch (YYGetInt32(arg, 0))
    {
    case 0:
        g_network_connect_timeout = YYGetInt32(arg, 1);
        break;
    case 1:
        g_network_async_connect = YYGetBool(arg, 1);
        break;
    case 2:
    {
        unsigned int sockID = (unsigned int)YYGetInt32(arg, 1);
        if (sockID < (unsigned int)MAX_SOCKETS && g_SocketPool[sockID].m_InUse)
        {
            g_SocketPool[sockID].m_pSocket->SetReliable(true);
        }
        break;
    }
    case 3:
    {
        unsigned int sockID = (unsigned int)YYGetInt32(arg, 1);
        if (sockID < (unsigned int)MAX_SOCKETS && g_SocketPool[sockID].m_InUse)
        {
            g_SocketPool[sockID].m_pSocket->SetReliable(false);
        }
        break;
    }
    case 4:
    {
        unsigned int sockID = (unsigned int)YYGetInt32(arg, 1);
        if (sockID < (unsigned int)MAX_SOCKETS && g_SocketPool[sockID].m_InUse)
        {
            Result.val = (double)g_SocketPool[sockID].m_pSocket->AvoidTimeWait();
        }
        break;
    }
    default:
        Error_Show_Action("network_set_config : unknown parameter", false);
        Result.val = -1.0;
        break;
    }
}

// ============================================================================
// InitNetworkingFunctions / QuitNetworkingFunctions (0x0067c040 .. 0x0067c2a0)
// ============================================================================

void InitNetworkingFunctions()
{
    InitNetworking();

    Function_Add("network_create_socket",     F_NETWORK_Create_Socket,     1, false);
    Function_Add("network_create_socket_ext", F_NETWORK_Create_Socket_Ext, 2, false);
    Function_Add("network_create_server",     F_NETWORK_Create_Server,     3, false);
    Function_Add("network_create_server_raw", F_NETWORK_Create_Server_Raw, 3, false);
    Function_Add("network_connect",           F_NETWORK_Connect,           3, false);
    Function_Add("network_connect_raw",       F_NETWORK_Connect_ex,        3, false);
    Function_Add("network_send_packet",       F_NETWORK_Send_Packet,       3, false);
    Function_Add("network_send_raw",          F_NETWORK_Send_Raw,          3, false);
    Function_Add("network_send_broadcast",    F_NETWORK_Send_Broadcast,    3, false);
    Function_Add("network_send_udp",          F_NETWORK_Send_UDP,          5, false);
    Function_Add("network_send_udp_raw",      F_NETWORK_Send_UDP_Raw,      5, false);
    Function_Add("network_resolve",           F_NETWORK_Resolve,           1, false);
    Function_Add("network_destroy",           F_NETWORK_Destroy_Socket,    1, false);
    Function_Add("network_set_timeout",       F_NETWORK_Set_Timeout,       3, false);
    Function_Add("network_set_config",        F_NETWORK_Set_Config,        2, false);
}

void QuitNetworkingFunctions()
{
    for (int i = 0; i < MAX_SOCKETS; ++i)
    {
        FreeSocket(i);
    }
}

// ============================================================================
// Reliable UDP Layer (0x0067c2d0 .. 0x0067d282)
// ============================================================================

SRelyAck* RelyAckFindClient(const char* from_addr, int from_port, int socket_id)
{
    for (SRelyAck* pCur = g_ack_head; pCur != NULL; pCur = pCur->next)
    {
        if (strcmp(pCur->from_addr, from_addr) == 0 &&
            pCur->from_port == from_port &&
            pCur->socket_id == socket_id)
        {
            return pCur;
        }
    }
    return NULL;
}

int RelyAckNumPackets(SRelyAck* sra)
{
    if (sra->next_packet >= sra->first_packet)
    {
        return (int)sra->next_packet - (int)sra->first_packet;
    }
    return (int)sra->next_packet + (255 - (int)sra->first_packet);
}

void RelyAckClearPackets(SRelyAck* sra)
{
    sra->first_packet = sra->next_packet;
}

int RelyAckBuildPacket(SRelyAck* sra)
{
    int count = RelyAckNumPackets(sra);
    if (count <= 0)
    {
        return -1;
    }

    int      bufID = CreateBuffer(count * 4, eBuffer_Format_Fast, 1);
    IBuffer* pBuf  = GetIBuffer(bufID);

    if (sra->next_packet >= sra->first_packet)
    {
        pBuf->Write(&sra->packet_ids[sra->first_packet], 4u, (uint32)(sra->next_packet - sra->first_packet));
    }
    else
    {
        pBuf->Write(&sra->packet_ids[sra->first_packet], 4u, (uint32)(255 - sra->first_packet));
        pBuf->Write(&sra->packet_ids[0],                 4u, (uint32)sra->next_packet);
    }

    return bufID;
}

bool RelyAckAdd(int socket_id, const char* from_addr, int from_port, uint32 packet_id)
{
    SRelyAck* pAck = RelyAckFindClient(from_addr, from_port, socket_id);
    if (pAck != NULL)
    {
        for (int i = 0; i < 255; ++i)
        {
            if ((uint32)pAck->packet_ids[i] == packet_id)
            {
                dbg_csol.Output("Already received packet %d from %s:%d\n", packet_id, from_addr, from_port);
                return false;
            }
        }
    }
    else
    {
        pAck = (SRelyAck*)calloc(1u, sizeof(SRelyAck));
        pAck->from_addr          = YYStrDup(from_addr);
        pAck->from_port          = from_port;
        pAck->socket_id          = socket_id;
        pAck->last_ack_send_time = Timing_Time();
        pAck->first_packet       = 0;
        pAck->next_packet        = 0;
        pAck->next               = NULL;

        if (g_ack_head == NULL)
        {
            pAck->prev = NULL;
            g_ack_head = pAck;
            g_ack_tail = pAck;
        }
        else
        {
            pAck->prev       = g_ack_tail;
            g_ack_tail->next = pAck;
            g_ack_tail       = pAck;
        }
    }

    pAck->packet_ids[pAck->next_packet] = (TRelyPacketId)packet_id;
    pAck->next_packet = (uint8)(((unsigned int)pAck->next_packet + 1u) % 255u);

    if (RelyAckNumPackets(pAck) == 255)
    {
        RelyAckSendToClient(pAck);
    }

    return true;
}

void RelyAckSendToClient(SRelyAck* ptr)
{
    if (RelyAckNumPackets(ptr) > 0)
    {
        int bufID = RelyAckBuildPacket(ptr);
        RelySendAckPacket(ptr->socket_id, ptr->from_addr, ptr->from_port, bufID);
        FreeIBuffer(bufID);
        RelyAckClearPackets(ptr);
        ptr->last_ack_send_time = Timing_Time();
    }
}

void RelyConfig(char* key, char* value)
{
    if (strcasecmp(key, "resend_time") == 0)
    {
        float v = (float)strtod(value, NULL);
        if (v <= 30.0f)
        {
            g_rely_resend_time = v;
        }
    }

    if (strcasecmp(key, "ack_send_time") == 0)
    {
        float v = (float)strtod(value, NULL);
        if (v <= 10.0f)
        {
            g_ack_send_time = v;
        }
    }
}

void RelyAddPacket(SRelyEntry* sre)
{
    if (g_reliableHead != NULL)
    {
        g_reliableTail->next = sre;
        sre->prev            = g_reliableTail;
        sre->next            = NULL;
    }
    else
    {
        g_reliableHead = sre;
    }
    g_reliableTail = sre;
}

void RelyAddPacket(int socket_id, const char* send_addr, int send_port, uint32 bufferId, TRelyPacketId packetId)
{
    SRelyEntry* pEntry = (SRelyEntry*)calloc(1u, sizeof(SRelyEntry));
    pEntry->packetId     = packetId;
    pEntry->lastSendTime = Timing_Time();
    pEntry->bufferId     = bufferId;
    pEntry->send_addr    = (char*)YYStrDup(send_addr);
    pEntry->send_port    = send_port;
    pEntry->socket_id    = socket_id;
    pEntry->prev         = NULL;
    pEntry->next         = NULL;
    RelyAddPacket(pEntry);
}

SRelyEntry* RelyFindPacket(TRelyPacketId packetId)
{
    for (SRelyEntry* pCur = g_reliableHead; pCur != NULL; pCur = pCur->next)
    {
        if (pCur->packetId == packetId)
        {
            return pCur;
        }
    }
    return NULL;
}

void RelyRemovePacket(SRelyEntry* sre)
{
    if (sre->prev != NULL)
    {
        sre->prev->next = sre->next;
    }
    if (sre->next != NULL)
    {
        sre->next->prev = sre->prev;
    }
    if (g_reliableHead == sre)
    {
        g_reliableHead = sre->next;
    }
    if (g_reliableTail == sre)
    {
        g_reliableTail = sre->prev;
    }
}

void RelyDeletePacket(SRelyEntry* sre)
{
    RelyRemovePacket(sre);
    FreeIBuffer((int)sre->bufferId);
    MemoryManager::Free(sre->send_addr);
    free(sre);
}

bool RelyDeletePacket(TRelyPacketId packetId)
{
    SRelyEntry* pEntry = RelyFindPacket(packetId);
    if (pEntry == NULL)
    {
        return false;
    }
    RelyDeletePacket(pEntry);
    return true;
}

void RelyClearList()
{
    SRelyEntry* pCur = g_reliableHead;
    while (pCur != NULL)
    {
        SRelyEntry* pNext = pCur->next;
        RelyDeletePacket(pCur);
        pCur = pNext;
    }
}

int RelySendData(int socket_id, const char* send_addr, int port, int buffer_id, int size)
{
    RValue args[5];
    RValue result;

    args[0].kind = VALUE_REAL;
    args[0].val  = (double)socket_id;
    YYSetString(&args[1], send_addr);
    args[2].kind = VALUE_REAL;
    args[2].val  = (double)port;
    args[3].kind = VALUE_REAL;
    args[3].val  = (double)buffer_id;

    IBuffer* pBuf = GetIBuffer(buffer_id);
    if (pBuf == NULL)
    {
        return -1;
    }

    args[4].kind = VALUE_REAL;
    args[4].val  = (double)((size == -1) ? pBuf->m_UsedSize : size);

    F_NETWORK_Send_UDP_Raw(result, NULL, NULL, 5, args);
    return YYGetInt32(&result, 0);
}

void RelyTick()
{
    int64 now = Timing_Time();
    for (SRelyAck* pAck = g_ack_head; pAck != NULL; pAck = pAck->next)
    {
        float elapsedSec = (float)(now - pAck->last_ack_send_time) / 1000000.0f;
        if (elapsedSec > g_ack_send_time)
        {
            RelyAckSendToClient(pAck);
        }
    }

    now = Timing_Time();
    SRelyEntry* pCur = g_reliableHead;
    while (pCur != NULL)
    {
        float elapsedSec = (float)(now - pCur->lastSendTime) / 1000000.0f;
        if (elapsedSec <= g_rely_resend_time)
        {
            break;
        }

        SRelyEntry* pNext = pCur->next;
        RelyRemovePacket(pCur);

        int sent = RelySendData(pCur->socket_id, pCur->send_addr, pCur->send_port, (int)pCur->bufferId, -1);
        if (sent >= 0)
        {
            pCur->lastSendTime = now;
            RelyAddPacket(pCur);
        }
        else
        {
            pCur->next = NULL;
            pCur->prev = NULL;
            if (g_reliableHead == pCur)
            {
                g_reliableHead = NULL;
            }
            if (g_reliableTail == pCur)
            {
                g_reliableTail = NULL;
            }
            FreeIBuffer((int)pCur->bufferId);
            MemoryManager::Free(pCur->send_addr);
            free(pCur);
        }

        pCur = pNext;
    }
}

uint8* RelyFilterIncomingPacket(int socket_id, unsigned char* buff, int size, char* from_addr, int from_port)
{
    uint32 expectedCrc = *(uint32*)buff;
    uint32 actualCrc   = CalcCRC((const char*)(buff + 4), size - 4);
    if (actualCrc != expectedCrc)
    {
        dbg_csol.Output(
            "RELY: crc on incoming packet from %s:%d does not match, discarding!\n",
            from_addr,
            from_port);
        return NULL;
    }

    unsigned char pktType = buff[4];
    if (pktType == 0)
    {
        return buff + sizeof(SRelyHeaderUnreliable);
    }
    else if (pktType == 1)
    {
        uint32 pktId = *(uint32*)(buff + 8);
        if (RelyAckAdd(socket_id, from_addr, from_port, pktId))
        {
            return buff + sizeof(SRelyHeaderReliable);
        }
        return NULL;
    }
    else if (pktType == 2)
    {
        uint32 pktId = *(uint32*)(buff + 8);
        if (RelyAckAdd(socket_id, from_addr, from_port, pktId))
        {
            int count = (size - (int)sizeof(SRelyHeaderReliable)) / 4;
            for (int i = 0; i < count; ++i)
            {
                TRelyPacketId ackedId = *(TRelyPacketId*)(buff + sizeof(SRelyHeaderReliable) + i * 4);
                RelyDeletePacket(ackedId);
            }
        }
        return NULL;
    }
    else
    {
        dbg_csol.Output(
            "RELY: malformed packet from %s:%d (unknown type).  discarding!\n",
            from_addr,
            from_port);
        return NULL;
    }
}

int RelySendUnreliable(int socket_id, const char* to_addr, int to_port, int buffer_id)
{
    IBuffer* pSrcBuf = GetIBuffer(buffer_id);
    int      outID   = CreateBuffer(pSrcBuf->m_Size + 1, eBuffer_Format_Fast, 1);
    IBuffer* pOutBuf = GetIBuffer(outID);

    SRelyHeaderUnreliable hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.type = 0;

    pOutBuf->Write(&hdr, 1u, sizeof(hdr));
    pOutBuf->Write(pSrcBuf->m_pMemory, 1u, (uint32)pSrcBuf->m_Size);

    hdr.crc = CalcCRC((const char*)(pOutBuf->m_pMemory + 4), pOutBuf->m_Size - 4);
    pOutBuf->Seek(eBuffer_Start, 0);
    pOutBuf->Write(&hdr, 1u, sizeof(hdr));

    int sent = RelySendData(socket_id, to_addr, to_port, outID, -1);
    FreeIBuffer(outID);
    return sent;
}

int RelySendReliable(int socket_id, const char* to_addr, int to_port, int buffer_id, int size)
{
    SRelyHeaderReliable hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.type      = 1;
    hdr.packet_id = (uint32)(g_nextPacketId++);

    IBuffer* pSrcBuf = GetIBuffer(buffer_id);
    int      outSize = size + (int)sizeof(SRelyHeaderReliable);
    int      outID   = CreateBuffer(outSize, eBuffer_Format_Fast, 1);
    IBuffer* pOutBuf = GetIBuffer(outID);

    pOutBuf->Write(&hdr, 1u, sizeof(hdr));
    pOutBuf->Write(pSrcBuf->m_pMemory, 1u, (uint32)size);

    hdr.crc = CalcCRC((const char*)(pOutBuf->m_pMemory + 4), pOutBuf->m_Size - 4);
    pOutBuf->Seek(eBuffer_Start, 0);
    pOutBuf->Write(&hdr, 1u, sizeof(hdr));

    int sent = RelySendData(socket_id, to_addr, to_port, outID, outSize);
    RelyAddPacket(socket_id, to_addr, to_port, (uint32)outID, (TRelyPacketId)hdr.packet_id);

    if ((unsigned int)sent > (unsigned int)sizeof(SRelyHeaderReliable))
    {
        return sent - (int)sizeof(SRelyHeaderReliable);
    }
    return -4;
}

int RelySendAckPacket(int socket_id, const char* to_addr, int to_port, int buffer_id)
{
    SRelyHeaderReliable hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.type      = 2;
    hdr.packet_id = (uint32)(g_nextPacketId++);

    IBuffer* pSrcBuf = GetIBuffer(buffer_id);
    int      outID   = CreateBuffer(pSrcBuf->m_Size + (int)sizeof(SRelyHeaderReliable), eBuffer_Format_Fast, 1);
    IBuffer* pOutBuf = GetIBuffer(outID);

    pOutBuf->Write(&hdr, 1u, sizeof(hdr));
    pOutBuf->Write(pSrcBuf->m_pMemory, 1u, (uint32)pSrcBuf->m_Size);

    hdr.crc = CalcCRC((const char*)(pOutBuf->m_pMemory + 4), pOutBuf->m_Size - 4);
    pOutBuf->Seek(eBuffer_Start, 0);
    pOutBuf->Write(&hdr, 1u, sizeof(hdr));

    int sent = RelySendData(socket_id, to_addr, to_port, outID, -1);
    RelyAddPacket(socket_id, to_addr, to_port, (uint32)outID, (TRelyPacketId)hdr.packet_id);
    return sent;
}
