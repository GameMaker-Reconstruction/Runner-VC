#ifndef __YYSERVER_H__
#define __YYSERVER_H__

// ============================================================================
// Files/Networking/yyServer.h
// TCP/UDP multi-client server managing listening sockets, select() descriptor
// sets, GMS handshake state machine, raw servers, and debugger connections.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Networking/yySocket.h"
#include "Files/Networking/CFD_Sets.h"

// ============================================================================
// Server client connection state (Files/Networking/yyServer.h:28)
// ============================================================================

enum eNETWORK_STATES
{
    eNetwork_NONE      = 0,
    eNetwork_Login     = 1,
    eNetwork_Connected = 2,
    eNetwork_Closed    = 3,
};

YY_LAYOUT_ASSERT(sizeof(eNETWORK_STATES) == 4, "eNETWORK_STATES size mismatch");

// ============================================================================
// yyServer (Files/Networking/yyServer.h:52, sizeof == 44)
// ============================================================================

class yyServer
{
public:
    /* +0x0000 */ yySocket*      m_pServerSocket;
    /* +0x0004 */ CFD_Sets*      m_pMasterSet;
    /* +0x0008 */ CFD_Sets*      m_pTestSet;
    /* +0x000c */ unsigned char* m_pBuffer;
    /* +0x0010 */ int            m_BufferSize;
    /* +0x0014 */ int            m_DefaultSocketBufferSize;
    /* +0x0018 */ int            m_SocketID;
    /* +0x001c */ bool           m_Debugger;
    /* +0x001d */ bool           m_bIsRawServer;
    /* +0x0020 */ eSocketType    m_SocketType;
    /* +0x0024 */ int            m_MacClients;
    /* +0x0028 */ int            m_ConnectedClients;

    yyServer(bool raw = false);
    ~yyServer();

    int  Init(eSocketType _type, int _port, int _max_clients, bool _debugger);
    void Quit();
    void Process();
    void Render();

    void SendCommand(yySocket* _pSocket, eNetworkCommand _command);
    void ProcessDataPacket(yySocket* _pSocket, unsigned char* _pBuffer, int _size);
    bool DeleteSocket(yySocket* _pSocket);
    void SetSocketID(int _id);

    void ProcessTCP();
    void ProcessUDP();
};

YY_LAYOUT_ASSERT(sizeof(yyServer) == 44,                                    "yyServer size mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_pServerSocket)           == 0x0000,   "yyServer::m_pServerSocket offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_pMasterSet)              == 0x0004,   "yyServer::m_pMasterSet offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_pTestSet)                == 0x0008,   "yyServer::m_pTestSet offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_pBuffer)                 == 0x000c,   "yyServer::m_pBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_BufferSize)              == 0x0010,   "yyServer::m_BufferSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_DefaultSocketBufferSize) == 0x0014,   "yyServer::m_DefaultSocketBufferSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_SocketID)                == 0x0018,   "yyServer::m_SocketID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_Debugger)                == 0x001c,   "yyServer::m_Debugger offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_bIsRawServer)            == 0x001d,   "yyServer::m_bIsRawServer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_SocketType)              == 0x0020,   "yyServer::m_SocketType offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_MacClients)              == 0x0024,   "yyServer::m_MacClients offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yyServer, m_ConnectedClients)        == 0x0028,   "yyServer::m_ConnectedClients offset mismatch");

#endif // __YYSERVER_H__
