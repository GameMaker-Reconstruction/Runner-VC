#ifndef __NETWORKING_MANAGER_H__
#define __NETWORKING_MANAGER_H__

// ============================================================================
// Files/Networking/Networking_Manager.h
// Global socket pool, GML asynchronous networking event dispatch, GML network_*
// function registration, and reliable UDP packet queue management.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Networking/NetworkStorage.h"

class yySocket;
class yyServer;
class CInstance;
struct RValue;

// ============================================================================
// Asynchronous networking event type IDs (Files/Networking/Networking_Manager.h:10)
// ============================================================================

enum eNetworkingEventType
{
    eNetworkingEventType_None               = 0,
    eNetworkingEventType_Connecting         = 1,
    eNetworkingEventType_Disconnecting      = 2,
    eNetworkingEventType_IncomingData       = 3,
    eNetworkingEventType_NonBlockingConnect = 4,
};

// ============================================================================
// Socket pool slot (Files/Networking/Networking_Manager.h:30, sizeof == 12)
// ============================================================================

struct SSocket
{
    bool      m_InUse;
    bool      m_ServerOwned;
    yySocket* m_pSocket;
    yyServer* m_pServer;
};

static const int MAX_SOCKETS = 64;

// ============================================================================
// Globals owned by Files/Networking/Networking_Manager.cpp
// ============================================================================

extern SSocket g_SocketPool[MAX_SOCKETS];
extern int     g_Network_DSMAP;
extern bool    g_SocketInitDone;
extern int     g_network_connect_timeout;
extern bool    g_network_async_connect;

// ============================================================================
// Networking manager API
// ============================================================================

void   InitNetworkEvent();
void   ThrowConnectingSocketNetworkEvent(int _ServerID, int _SocketID, int _port, int _other_port, char* _ip, bool connecting);
void   ThrowNonBlockingConnectSocketNetworkEvent(int _SocketID, bool success);
void   ThrowNetworkEvent(int SocketID, int BufferIndex, int _size);
void   PollServersOnly();
void   ProcessNetworking();
void   InitNetworking();
int    AllocSocket();
void   FreeSocket(int i);
int    FreeSocket(yySocket* _pSocket);
int    GetSocketIndex(yySocket* _pSocket);
void   InitNetworkingFunctions();
void   QuitNetworkingFunctions();

// Reliable UDP layer API
uint8* RelyFilterIncomingPacket(int socket_id, unsigned char* buff, int size, char* from_addr, int from_port);
void   RelyConfig(char* key, char* value);
void   RelyTick();
int    RelySendUnreliable(int socket_id, const char* to_addr, int to_port, int buffer_id);
int    RelySendReliable(int socket_id, const char* to_addr, int to_port, int buffer_id, int size);
int    RelySendAckPacket(int socket_id, const char* to_addr, int to_port, int buffer_id);

#endif // __NETWORKING_MANAGER_H__
