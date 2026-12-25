// ============================================================================
// Files/Networking/Winsock/yySocketM.cpp
// Win32 WinSock2 socket backend for yySocket: WSAStartup/WSACleanup,
// non-blocking TCP/UDP sockets, select()-based async connect/handshake
// polling, UDP broadcast/SendTo, DNS resolution, and WSA error diagnostics.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>

#ifdef SetPort
#undef SetPort
#endif

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Networking/yySocket.h"
#include "Files/Networking/Networking_Manager.h"

extern "C" int64 Timing_Time();

// ============================================================================
// WinSock2 subsystem globals
// ============================================================================

WSADATA ms_wsaData;
WORD    ms_wVersionRequested = MAKEWORD(2, 2);

// ============================================================================
// Local host IP diagnostic dump
// ============================================================================

void DBG_GetHostIPs()
{
    char ac[80];
    if (gethostname(ac, sizeof(ac)) == SOCKET_ERROR)
    {
        dbg_csol.Output("Error %d when getting local host name.\n", WSAGetLastError());
        return;
    }

    dbg_csol.Output("Local addresses --------------------------------------------------------------\n");
    dbg_csol.Output("Host name is %s.\n", ac);

    struct addrinfo* pResult = NULL;
    if (getaddrinfo(ac, NULL, NULL, &pResult) == 0)
    {
        int idx = 0;
        for (struct addrinfo* pCur = pResult; pCur != NULL; pCur = pCur->ai_next, ++idx)
        {
            char  addrbuff[128];
            DWORD buffsize = sizeof(addrbuff);

            if (WSAAddressToStringA(pCur->ai_addr, (DWORD)pCur->ai_addrlen, NULL, addrbuff, &buffsize) != 0)
            {
                dbg_csol.Output("Address %d: Error retrieving: %d\n", idx, WSAGetLastError());
            }
            else
            {
                dbg_csol.Output("Address %d: %s\n", idx, addrbuff);
            }
        }

        freeaddrinfo(pResult);
        dbg_csol.Output("---------------------------------------------------------------------------------\n");
    }
}

// ============================================================================
// yySocket destructor & WinSock2 startup/shutdown/error dump
// ============================================================================

yySocket::~yySocket()
{
    CommonDestructor();

    if (m_Socket != INVALID_SOCKET)
    {
        shutdown(m_Socket, SD_BOTH);
        closesocket(m_Socket);
        m_Socket = INVALID_SOCKET;
    }

    if (m_BroadcastSocket != INVALID_SOCKET)
    {
        shutdown(m_BroadcastSocket, SD_BOTH);
        closesocket(m_BroadcastSocket);
        m_BroadcastSocket = INVALID_SOCKET;
    }
}

int32 yySocket::Startup()
{
    if (WSAStartup(ms_wVersionRequested, &ms_wsaData) != 0 ||
        ms_wVersionRequested != ms_wsaData.wVersion)
    {
        dbg_csol.Output("Error: Cant init winsock\n");
    }
    return 0;
}

void yySocket::ShutDown()
{
    WSACleanup();
}

void yySocket::DumpError()
{
    switch (WSAGetLastError())
    {
        case WSAEINTR:
            dbg_csol.Output("Error (WSAEINTR): interrupted system call\n");
            break;
        case WSAEBADF:
            dbg_csol.Output("Error (WSAEBADF): bad file number\n");
            break;
        case WSAEACCES:
            dbg_csol.Output("Error (WSAEACCES): permission denied\n");
            break;
        case WSAEFAULT:
            dbg_csol.Output("Error (WSAEFAULT): bad address\n");
            break;
        case WSAEINVAL:
            dbg_csol.Output("Error (WSAEINVAL): invalid argument\n");
            break;
        case WSAEMFILE:
            dbg_csol.Output("Error (WSAEMFILE): too many open files\n");
            break;
        case WSAEWOULDBLOCK:
            dbg_csol.Output("Error (WSAEWOULDBLOCK): operation would block\n");
            break;
        case WSAEINPROGRESS:
            dbg_csol.Output("Error (WSAEINPROGRESS): operation now in progress\n");
            break;
        case WSAEALREADY:
            dbg_csol.Output("Error (WSAEALREADY): operation already in progress\n");
            break;
        case WSAENOTSOCK:
            dbg_csol.Output("Error (WSAENOTSOCK): socket operation on non-socket\n");
            break;
        case WSAEDESTADDRREQ:
            dbg_csol.Output("Error (WSAEDESTADDRREQ): destination address required\n");
            break;
        case WSAEMSGSIZE:
            dbg_csol.Output("Error (WSAEDESTADDRREQ): message too long\n");
            break;
        case WSAEPROTOTYPE:
            dbg_csol.Output("Error (WSAEPROTOTYPE): protocol wrong type for socket\n");
            break;
        case WSAENOPROTOOPT:
            dbg_csol.Output("Error (WSAEPROTOTYPE): bad protocol option / protocol not available\n");
            break;
        case WSAEPROTONOSUPPORT:
            dbg_csol.Output("Error (WSAEPROTONOSUPPORT): protocol not suppported\n");
            break;
        case WSAEOPNOTSUPP:
            dbg_csol.Output("Error (WSAEOPNOTSUPP): operation not supported on socket\n");
            break;
        case WSAETIMEDOUT:
            dbg_csol.Output("Error (WSAETIMEDOUT): Connection timed out.\n");
            break;
        case WSAECONNREFUSED:
            dbg_csol.Output("Error (WSAECONNREFUSED): Connection refused.\n");
            break;
        case WSASERVICE_NOT_FOUND:
            dbg_csol.Output("Error (WSASERVICE_NOT_FOUND): (Winsock2)\n");
            break;
        default:
            break;
    }
}

// ============================================================================
// Asynchronous non-blocking connect & GMS handshake state machine
// ============================================================================

void yySocket::Process()
{
    if (m_bConnecting)
    {
        fd_set fdset;
        FD_ZERO(&fdset);
        FD_SET(m_Socket, &fdset);

        struct timeval tv;
        tv.tv_sec  = 0;
        tv.tv_usec = 0;

        if (select(1, NULL, &fdset, NULL, &tv) == 1)
        {
            char so_error = 0;
            int  len      = sizeof(so_error);
            getsockopt(m_Socket, SOL_SOCKET, SO_ERROR, &so_error, &len);
            if (so_error == 0)
            {
                m_tConnectStartTime = 0;
                m_bConnecting       = false;
                if (m_bNeedsHandshake)
                {
                    m_handshakeState = 0;
                    m_bHandshaking   = true;
                }
                else
                {
                    ThrowNonBlockingConnectSocketNetworkEvent(m_SocketID, true);
                }
            }
        }
        else if ((uint64)(Timing_Time() - m_tConnectStartTime) > (uint64)(1000 * g_network_connect_timeout))
        {
            m_tConnectStartTime = 0;
            m_bConnecting       = false;
            closesocket(m_Socket);
            m_Socket = 0;
            ThrowNonBlockingConnectSocketNetworkEvent(m_SocketID, false);
        }
    }

    if (m_bHandshaking)
    {
        int hs = ProcessGMSHandshake();
        if (hs == 2)
        {
            ThrowNonBlockingConnectSocketNetworkEvent(m_SocketID, true);
            m_bHandshaking = false;
        }
        else if (hs == 0)
        {
            m_tConnectStartTime = 0;
            m_bConnecting       = false;
            closesocket(m_Socket);
            m_Socket       = 0;
            m_bHandshaking = false;
            ThrowNonBlockingConnectSocketNetworkEvent(m_SocketID, false);
        }
    }
}

// ============================================================================
// Socket creation, options, bind, listen, accept, I/O
// ============================================================================

int32 yySocket::Init()
{
    return 0;
}

void yySocket::Quit()
{
}

int yySocket::SetTimeout(int _ReadTimeout, int _WriteTimeout)
{
    m_ReadTimeout  = _ReadTimeout;
    m_WriteTimeout = _WriteTimeout;

    int res = setsockopt(m_Socket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&m_ReadTimeout, sizeof(m_ReadTimeout));
    if (res == 0)
    {
        return setsockopt(m_Socket, SOL_SOCKET, SO_SNDTIMEO, (const char*)&m_WriteTimeout, sizeof(m_WriteTimeout));
    }
    return res;
}

int yySocket::AvoidTimeWait()
{
    struct linger lin;
    lin.l_onoff  = 1;
    lin.l_linger = 0;

    int res = setsockopt(m_Socket, SOL_SOCKET, SO_LINGER, (const char*)&lin, sizeof(lin));
    if (res < 0)
    {
        dbg_csol.Output("Error (0x%08x): Could not set socket option\n", WSAGetLastError());
        return res;
    }
    return 0;
}

int32 yySocket::Create()
{
    int type  = 0;
    int proto = 0;

    if (m_Type == eSocketType_tcp)
    {
        type  = SOCK_STREAM;
        proto = 0;
    }
    else if (m_Type == eSocketType_udp)
    {
        type  = SOCK_DGRAM;
        proto = IPPROTO_UDP;
    }
    else
    {
        return -1;
    }

    if (m_Socket == INVALID_SOCKET)
    {
        m_Socket = socket(AF_INET, type, proto);
        if (m_Socket == INVALID_SOCKET)
        {
            dbg_csol.Output("Error: Can't create socket\n");
            return -1;
        }
    }

    if (m_Type != eSocketType_udp)
    {
        int flag = 1;
        int res  = setsockopt(m_Socket, IPPROTO_TCP, TCP_NODELAY, (const char*)&flag, sizeof(flag));
        if (res < 0)
        {
            dbg_csol.Output("Error (0x%8x): Could not set socket option\n", WSAGetLastError());
            return res;
        }

        struct linger lin;
        lin.l_onoff  = m_DebuggerSocket ? 1 : 0;
        lin.l_linger = 0;
        res = setsockopt(m_Socket, SOL_SOCKET, SO_LINGER, (const char*)&lin, sizeof(lin));
        if (res < 0)
        {
            dbg_csol.Output("Error (0x%08x): Could not set socket option\n", WSAGetLastError());
            return res;
        }
    }

    u_long iMode = 1;
    if (ioctlsocket(m_Socket, FIONBIO, &iMode) != 0)
    {
        dbg_csol.Output("Error: Can't put socket into ASYNC mode\n");
    }

    return SetTimeout(m_ReadTimeout, m_WriteTimeout);
}

int32 yySocket::Bind(const SOCKADDR* _sockadd, int32 _size)
{
    int res = bind(m_Socket, _sockadd, _size);
    if (res < 0)
    {
        dbg_csol.Output("Error (0x%8x): Can't bind port\n", WSAGetLastError());
        dbg_csol.Output("Setting SO_REUSEADDR and retrying...");

        int flag = 1;
        setsockopt(m_Socket, SOL_SOCKET, SO_REUSEADDR, (const char*)&flag, sizeof(flag));
        res = bind(m_Socket, _sockadd, _size);
        if (res < 0)
        {
            dbg_csol.Output("Error (0x%8x): Can't bind port even with SO_REUSEADDR\n", WSAGetLastError());
            return res;
        }
    }
    return res;
}

int32 yySocket::Listen(int32 Backlog)
{
    int res = listen(m_Socket, Backlog);
    if (res < 0)
    {
        dbg_csol.Output("Error: Can't listen to socket\n");
        return res;
    }
    return res;
}

SOCKET yySocket::Accept()
{
    m_LastReadSize = sizeof(SOCKADDR);
    SOCKET s = accept(m_Socket, &m_address, (int*)&m_LastReadSize);
    if (s == INVALID_SOCKET)
    {
        DumpError();
        return INVALID_SOCKET;
    }
    return s;
}

int32 yySocket::Read(void* pBuffer, uint32 size, uint32 _flags)
{
    return recv(m_Socket, (char*)pBuffer, (int)size, (int)(_flags | m_dFlags));
}

int32 yySocket::ReadFrom(void* pBuffer, uint32 size, uint32 _flags, char** _out_addr, int* _out_port)
{
    struct sockaddr_in clientaddr;
    int                len = sizeof(clientaddr);

    int res = recvfrom(
        m_Socket,
        (char*)pBuffer,
        (int)size,
        (int)(_flags | m_dFlags),
        (struct sockaddr*)&clientaddr,
        &len);

    *_out_addr = inet_ntoa(clientaddr.sin_addr);
    *_out_port = (int)ntohs(clientaddr.sin_port);
    return res;
}

int32 yySocket::Peek()
{
    u_long iMode = 0;
    ioctlsocket(m_Socket, FIONREAD, &iMode);
    return (int32)iMode;
}

int32 yySocket::Write(void* _pBuffer, uint32 _size)
{
    return send(m_Socket, (const char*)_pBuffer, (int)_size, (int)m_dFlags);
}

void yySocket::Close()
{
    if (m_Socket != INVALID_SOCKET)
    {
        shutdown(m_Socket, SD_BOTH);
        closesocket(m_Socket);
        m_Socket = INVALID_SOCKET;
    }
}

// ============================================================================
// DNS resolution, TCP connect, UDP Broadcast & SendTo
// ============================================================================

void* yySocket::Resolve(char* _pURL)
{
    struct sockaddr_in* pAddr = (struct sockaddr_in*)MemoryManager::Alloc(
        sizeof(struct sockaddr_in),
        __FILE__,
        __LINE__,
        true);

    pAddr->sin_family = AF_INET;

    const char* host = (strcmp(_pURL, "localhost") == 0) ? "127.0.0.1" : _pURL;
    unsigned long ip = inet_addr(host);
    pAddr->sin_addr.s_addr = ip;

    if (ip == INADDR_NONE)
    {
        struct addrinfo* result = NULL;
        m_LastError = getaddrinfo(host, NULL, NULL, &result);
        if (m_LastError != 0)
        {
            MemoryManager::Free(pAddr);
            return NULL;
        }

        const unsigned char* src = (const unsigned char*)&((const struct sockaddr_in*)result->ai_addr)->sin_addr;
        unsigned char*       dst = (unsigned char*)&pAddr->sin_addr;
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];

        freeaddrinfo(result);
    }

    return pAddr;
}

char* yySocket::ResolveToString(char* _pURL)
{
    struct sockaddr_in* pAddr = (struct sockaddr_in*)Resolve(_pURL);
    if (pAddr == NULL)
    {
        return NULL;
    }

    char* pStr = (char*)MemoryManager::Alloc(16, __FILE__, __LINE__, true);
    const unsigned char* b = (const unsigned char*)&pAddr->sin_addr.s_addr;
    _snprintf(pStr, 15, "%d.%d.%d.%d", b[0], b[1], b[2], b[3]);

    MemoryManager::Free(pAddr);
    return pStr;
}

int yySocket::Connect(char* _pURL, int _port)
{
    struct sockaddr_in* pAddr = (struct sockaddr_in*)Resolve(_pURL);
    if (pAddr == NULL)
    {
        return -1;
    }

    pAddr->sin_port = htons((u_short)_port);

    const unsigned char* b = (const unsigned char*)&pAddr->sin_addr.s_addr;
    _snprintf(m_pConnectedIP, 15, "%d.%d.%d.%d", b[0], b[1], b[2], b[3]);
    m_port = _port;

    if (m_Socket == INVALID_SOCKET)
    {
        m_Socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    }

    int flag = 1;
    setsockopt(m_Socket, IPPROTO_TCP, TCP_NODELAY, (const char*)&flag, sizeof(flag));

    u_long val  = 1;
    int    ires = ioctlsocket(m_Socket, FIONBIO, &val);
    if (ires != 0)
    {
        dbg_csol.Output("ioctlsocket failed with error: %ld\n", ires);
    }

    m_LastError = connect(m_Socket, (const struct sockaddr*)pAddr, sizeof(struct sockaddr_in));
    if (m_LastError < 0)
    {
        if (WSAGetLastError() != WSAEWOULDBLOCK)
        {
            dbg_csol.Output("Error (0x%8x): Could not set socket option\n", WSAGetLastError());
            closesocket(m_Socket);
            m_Socket = 0;
            MemoryManager::Free(pAddr);
            return m_LastError;
        }
        m_LastError = 0;
    }

    if (g_network_async_connect)
    {
        m_bConnecting       = true;
        m_tConnectStartTime = Timing_Time();
    }
    else
    {
        fd_set fdset;
        FD_ZERO(&fdset);
        FD_SET(m_Socket, &fdset);

        struct timeval tv;
        tv.tv_sec  = 0;
        tv.tv_usec = 1000 * g_network_connect_timeout;

        if (select(1, &fdset, &fdset, NULL, &tv) == 1)
        {
            char so_error = 0;
            int  len      = sizeof(so_error);
            getsockopt(m_Socket, SOL_SOCKET, SO_ERROR, &so_error, &len);
            if (so_error == 0)
            {
                val = 0;
                ioctlsocket(m_Socket, FIONBIO, &val);
            }
        }
        else
        {
            dbg_csol.Output("Socket timeout connecting\n");
            closesocket(m_Socket);
            m_Socket    = 0;
            m_LastError = -1;
        }
    }

    MemoryManager::Free(pAddr);
    return m_LastError;
}

int yySocket::Broadcast(int _port, uint8* _pBuffer, int _size)
{
    if (m_BroadcastSocket == INVALID_SOCKET)
    {
        m_BroadcastSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (m_BroadcastSocket == INVALID_SOCKET)
        {
            return -1;
        }

        int opt = 1;
        setsockopt(m_BroadcastSocket, SOL_SOCKET, SO_BROADCAST, (const char*)&opt, sizeof(opt));
    }

    struct sockaddr_in brdcastaddr;
    memset(&brdcastaddr, 0, sizeof(brdcastaddr));
    brdcastaddr.sin_family      = AF_INET;
    brdcastaddr.sin_port        = htons((u_short)_port);
    brdcastaddr.sin_addr.s_addr = INADDR_BROADCAST;

    int res = sendto(
        m_BroadcastSocket,
        (const char*)_pBuffer,
        _size,
        0,
        (const struct sockaddr*)&brdcastaddr,
        sizeof(brdcastaddr));

    if (res < 0)
    {
        return -2;
    }
    if (res < _size)
    {
        return -3;
    }
    return 0;
}

int yySocket::SendTo(char* _pURL, int _port, uint8* _pBuffer, int _size)
{
    struct sockaddr_in* pAddr = (struct sockaddr_in*)Resolve(_pURL);
    if (pAddr == NULL)
    {
        return m_LastError;
    }

    pAddr->sin_port = htons((u_short)_port);

    int res = sendto(
        m_Socket,
        (const char*)_pBuffer,
        _size,
        0,
        (const struct sockaddr*)pAddr,
        sizeof(struct sockaddr_in));

    MemoryManager::Free(pAddr);

    if (res < 0)
    {
        return -2;
    }
    if (res < _size)
    {
        return -3;
    }
    return 0;
}

void yySocket::CreateSocket()
{
    if (m_Type == eSocketType_udp)
    {
        m_Socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    }
    else
    {
        m_Socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    }
}
