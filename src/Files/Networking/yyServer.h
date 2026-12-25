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

// ============================================================================
// yyServer (Files/Networking/yyServer.h:52, sizeof == 44)
// ============================================================================

class yyServer
{
public:
    yySocket*      m_pServerSocket;
    CFD_Sets*      m_pMasterSet;
    CFD_Sets*      m_pTestSet;
    unsigned char* m_pBuffer;
    int            m_BufferSize;
    int            m_DefaultSocketBufferSize;
    int            m_SocketID;
    bool           m_Debugger;
    bool           m_bIsRawServer;
    eSocketType    m_SocketType;
    int            m_MacClients;
    int            m_ConnectedClients;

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

#endif // __YYSERVER_H__
