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
    /* +0x0000 */ SOCKET      m_Socket;
    /* +0x0004 */ SOCKET      m_BroadcastSocket;
    /* +0x0008 */ eSocketType m_Type;
    /* +0x000c */ uint32      m_dFlags;
    /* +0x0010 */ socklen_t   m_LastReadSize;
    /* +0x0014 */ int         m_LastWriteSize;
    /* +0x0018 */ SOCKADDR    m_address;
    /* +0x0028 */ uint32      m_State;
    /* +0x002c */ bool        m_DebuggerSocket;
    /* +0x002d */ bool        m_bConnecting;
    /* +0x002e */ bool        m_bNeedsHandshake;
    /* +0x002f */ bool        m_bHandshaking;
    /* +0x0030 */ bool        m_reliable;
    /* +0x0034 */ int         m_handshakeState;
    /* +0x0038 */ int64       m_tHandshakeStartTime;
    /* +0x0040 */ int64       m_tConnectStartTime;
    /* +0x0048 */ CFD_Sets*   m_pConnectSet;
    /* +0x004c */ void*       m_pUserData;
    /* +0x0050 */ uint8*      m_pBuffer;
    /* +0x0054 */ int         m_BufferSize;
    /* +0x0058 */ uint8*      m_pSendBuffer;
    /* +0x005c */ int         m_SendBufferSize;
    /* +0x0060 */ uint8*      m_pSendToEventBuffer;
    /* +0x0064 */ int         m_SendToEventBufferSize;
    /* +0x0068 */ int         m_SocketID;
    /* +0x006c */ char        m_pConnectedIP[64];
    /* +0x00ac */ int         m_port;
    /* +0x00b0 */ int         m_createport;
    /* +0x00b4 */ int         m_ReadTimeout;
    /* +0x00b8 */ int         m_WriteTimeout;
    /* +0x00bc */ int         m_messageSize;
    /* +0x00c0 */ int         m_bufferOffset;
    /* +0x00c4 */ bool        m_IPv6;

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

YY_LAYOUT_ASSERT(sizeof(yySocket) == 200,                                  "yySocket size mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_Socket)                == 0x0000,    "yySocket::m_Socket offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_BroadcastSocket)       == 0x0004,    "yySocket::m_BroadcastSocket offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_Type)                  == 0x0008,    "yySocket::m_Type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_address)               == 0x0018,    "yySocket::m_address offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_State)                 == 0x0028,    "yySocket::m_State offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_DebuggerSocket)        == 0x002c,    "yySocket::m_DebuggerSocket offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_bConnecting)           == 0x002d,    "yySocket::m_bConnecting offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_bNeedsHandshake)       == 0x002e,    "yySocket::m_bNeedsHandshake offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_bHandshaking)          == 0x002f,    "yySocket::m_bHandshaking offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_reliable)              == 0x0030,    "yySocket::m_reliable offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_handshakeState)        == 0x0034,    "yySocket::m_handshakeState offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_tHandshakeStartTime)   == 0x0038,    "yySocket::m_tHandshakeStartTime offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_tConnectStartTime)     == 0x0040,    "yySocket::m_tConnectStartTime offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_pConnectSet)           == 0x0048,    "yySocket::m_pConnectSet offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_pUserData)             == 0x004c,    "yySocket::m_pUserData offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_pBuffer)               == 0x0050,    "yySocket::m_pBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_pSendBuffer)           == 0x0058,    "yySocket::m_pSendBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_pSendToEventBuffer)    == 0x0060,    "yySocket::m_pSendToEventBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_SocketID)              == 0x0068,    "yySocket::m_SocketID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_pConnectedIP)          == 0x006c,    "yySocket::m_pConnectedIP offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_port)                  == 0x00ac,    "yySocket::m_port offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_createport)            == 0x00b0,    "yySocket::m_createport offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_ReadTimeout)           == 0x00b4,    "yySocket::m_ReadTimeout offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_messageSize)           == 0x00bc,    "yySocket::m_messageSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_bufferOffset)          == 0x00c0,    "yySocket::m_bufferOffset offset mismatch");
YY_LAYOUT_ASSERT(offsetof(yySocket, m_IPv6)                  == 0x00c4,    "yySocket::m_IPv6 offset mismatch");

void debug_display_buffer(IConsole& _csol, uint8* _pBuffer, int _size);

#endif // __YYSOCKET_H__
