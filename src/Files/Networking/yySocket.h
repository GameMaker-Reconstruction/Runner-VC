#ifndef __YYSOCKET_H__
#define __YYSOCKET_H__

// ============================================================================
// Files/Networking/yySocket.h
// Cross-platform TCP/UDP socket abstraction supporting GMS framed handshakes,
// non-blocking connect/handshake state machines, raw streaming, UDP datagrams,
// broadcast/multicast, and optional reliable UDP filtering.
// ============================================================================

#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#if defined(_WIN32)
#ifndef FD_SETSIZE
#define FD_SETSIZE 1024
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#endif
#include "Platform/common.h"
#include "Files/Networking/NetworkStorage.h"

class CFD_Sets;
class yyServer;
struct tagIConsole;
typedef tagIConsole IConsole;

#if !defined(_WIN32)
#ifndef INVALID_SOCKET
#define INVALID_SOCKET (-1)
#endif

typedef int             SOCKET;
typedef struct sockaddr SOCKADDR;
#endif

// ============================================================================
// yySocket (Files/Networking/yySocket.h:260, sizeof == 200)
// ============================================================================

class yySocket
{
public:
    SOCKET      m_Socket;
    SOCKET      m_BroadcastSocket;
    eSocketType m_Type;
    uint32      m_dFlags;
    socklen_t   m_LastReadSize;
    int         m_LastWriteSize;
    SOCKADDR    m_address;
    uint32      m_State;
    bool        m_DebuggerSocket;
    bool        m_bConnecting;
    bool        m_bNeedsHandshake;
    bool        m_bHandshaking;
    bool        m_reliable;
    int         m_handshakeState;
    int64       m_tHandshakeStartTime;
    int64       m_tConnectStartTime;
    CFD_Sets*   m_pConnectSet;
    void*       m_pUserData;
    uint8*      m_pBuffer;
    int         m_BufferSize;
    uint8*      m_pSendBuffer;
    int         m_SendBufferSize;
    uint8*      m_pSendToEventBuffer;
    int         m_SendToEventBufferSize;
    int         m_SocketID;
    char        m_pConnectedIP[64];
    int         m_port;
    int         m_createport;
    int         m_ReadTimeout;
    int         m_WriteTimeout;
    int         m_messageSize;
    int         m_bufferOffset;
    bool        m_IPv6;

    static int m_LastError;

    // Inline accessors (Files/Networking/yySocket.h:354-365)
    char*       GetIP()                       { return m_pConnectedIP; }
    void        SetIP(char* _pIP)             { strncpy(m_pConnectedIP, _pIP, sizeof(m_pConnectedIP)); }
    int         GetPort()                     { return m_port; }
    void        SetPort(int _port)            { m_port = _port; }
    int         GetCreatePort()               { return m_createport; }
    void        SetCreatePort(int _port)      { m_createport = _port; }
    SOCKET      GetSocket()                   { return m_Socket; }
    uint32      GetState()                    { return m_State; }
    void        SetState(uint32 _state)       { m_State = _state; }
    bool        IsDebugger()                  { return m_DebuggerSocket; }
    void        SetDebugger()                 { m_DebuggerSocket = true; }

    void        ResolveIP();

    // Constructors / destructor (Files/Networking/yySocket.h:372-381)
    yySocket(eSocketType _type);
    yySocket(SOCKET _socket, eSocketType _type, bool _bAllocateBuffer = true);
    ~yySocket();

    void        InitSocket(eSocketType _type);
    int32       Init();
    void        Quit();
    void        Process();
    void        Render() {}
    void        CommonDestructor();

    // Platform socket operations (implemented in Sockets/yySocketM.cpp)
    int32       Bind(const SOCKADDR* name, int32 size);
    int32       Create();
    int32       Listen(int32 Backlog);
    int         SetTimeout(int _readTimeout, int _writeTimeout);
    void        CreateSocket();
    SOCKET      Accept();
    int32       ReadFrom(void* pBuffer, uint32 size, uint32 _flags, char** _out_addr, int* _out_port);
    int32       Read(void* pBuffer, uint32 size, uint32 _flags);
    int32       Peek();
    int32       Write(void* _pBuffer, uint32 _size);
    void        Close();
    int         Connect(char* _pURL, int _port);
    int         Broadcast(int _port, uint8* _pBuffer, int _size);
    int         SendTo(char* _pURL, int _port, uint8* _pBuffer, int _size);

    // Buffer / userdata / metadata accessors (Files/Networking/yySocket.h:410-415)
    uint8*      GetRecvBuffer()               { return m_pBuffer; }
    void        SetUserData(void* _pData)     { m_pUserData = _pData; }
    void*       GetUserData()                 { return m_pUserData; }
    void        SetSocketID(int _id)          { m_SocketID = _id; }
    int         GetSocketID()                 { return m_SocketID; }
    eSocketType GetType()                     { return m_Type; }

    // High-level framing & streaming operations (implemented in yySocket.cpp)
    void        AllocateBuffer(int _size);
    int         ReadDataStream(int maxbytes);
    void        ProcessUDP();
    bool        ReadMessageHeader();
    void        HandleMessage(yyServer* _pServer);
    bool        ReadAndProcessDataStream(yyServer* _pServer);
    int         ConnectGMS(char* _URL, int _port);
    int         ProcessGMSHandshake();
    int         WaitForData(int _milliSecTimeout, int sizeToWaitFor);
    int         SendPacket(uint8* _pBuffer, int _payloadsize);
    int         SendUDPPacket(char* _pURL, int _port, uint8* _pBuffer, int _payloadsize, bool send_header);
    void        SendDataToEvent(int _size, uint8* pBuffer = NULL);

    bool        IsConnecting()                { return m_bConnecting; }
    void        SetReliable(bool _reliable)   { m_reliable = _reliable; }
    bool        GetReliable()                 { return m_reliable; }

    int         AvoidTimeWait();

    // Static socket subsystem utilities (Files/Networking/yySocket.h:480-485)
    static void* Resolve(char* _pURL);
    static char* ResolveToString(char* _pURL);
    static void  ShutDown();
    static int32 Startup();
    static void  DumpError();
    static bool  DetectIPv6();
};

void debug_display_buffer(IConsole& _csol, uint8* _pBuffer, int _size);

#endif // __YYSOCKET_H__
