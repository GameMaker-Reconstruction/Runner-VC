// ============================================================================
// Files/Networking/Sockets/yySocketM.cpp
// Linux POSIX socket backend for yySocket: socket creation, bind/listen/accept,
// non-blocking connect, UDP broadcast/multicast, DNS resolution (IPv4/IPv6),
// and select()-based asynchronous connect/handshake polling.
// ============================================================================

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <net/if.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Networking/yySocket.h"
#include "Files/Networking/Networking_Manager.h"

extern "C" int64 Timing_Time();

// ============================================================================
// File-scope static IPv6 address formatting buffer (yySocketM.cpp:38)
// ============================================================================

static char gs_AddressBuffer[256];

// ============================================================================
// yySocket::~yySocket (0x00679070)
// ============================================================================

yySocket::~yySocket()
{
    CommonDestructor();

    if (m_Socket != INVALID_SOCKET)
    {
        shutdown(m_Socket, SHUT_RDWR);
        close(m_Socket);
        m_Socket = INVALID_SOCKET;
    }

    if (m_BroadcastSocket != INVALID_SOCKET)
    {
        shutdown(m_BroadcastSocket, SHUT_RDWR);
        close(m_BroadcastSocket);
        m_BroadcastSocket = INVALID_SOCKET;
    }
}

// ============================================================================
// yySocket::Startup / ShutDown / DumpError (0x006790e0 .. 0x00679100)
// ============================================================================

int32 yySocket::Startup()
{
    return 0;
}

void yySocket::ShutDown()
{
}

void yySocket::DumpError()
{
}

// ============================================================================
// yySocket::Process (0x00679110)
// ============================================================================

void yySocket::Process()
{
    if (m_bConnecting)
    {
        fd_set writefds;
        FD_ZERO(&writefds);
        FD_SET(m_Socket, &writefds);

        struct timeval timeout;
        timeout.tv_sec  = 0;
        timeout.tv_usec = 0;

        if (select(m_Socket + 1, NULL, &writefds, NULL, &timeout) == 1)
        {
            char      optval = 0;
            socklen_t optlen = sizeof(optval);
            getsockopt(m_Socket, SOL_SOCKET, SO_ERROR, &optval, &optlen);
            if (optval == 0)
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
        else
        {
            int64 elapsed   = Timing_Time() - m_tConnectStartTime;
            int64 timeoutUs = (int64)(1000 * g_network_connect_timeout);
            if (elapsed > timeoutUs)
            {
                m_tConnectStartTime = 0;
                m_bConnecting       = false;
                close(m_Socket);
                m_Socket = INVALID_SOCKET;
                ThrowNonBlockingConnectSocketNetworkEvent(m_SocketID, false);
            }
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
            ThrowNonBlockingConnectSocketNetworkEvent(m_SocketID, false);
        }
    }
}

// ============================================================================
// yySocket::Init / Quit (0x006792b0 .. 0x006792c0)
// ============================================================================

int32 yySocket::Init()
{
    return 0;
}

void yySocket::Quit()
{
}

// ============================================================================
// yySocket::SetTimeout (0x006792d0)
// ============================================================================

int yySocket::SetTimeout(int _readTimeout, int _writeTimeout)
{
    m_ReadTimeout  = _readTimeout;
    m_WriteTimeout = _writeTimeout;

    int res = setsockopt(m_Socket, SOL_SOCKET, SO_RCVTIMEO, &m_ReadTimeout, sizeof(m_ReadTimeout));
    if (res == 0)
    {
        return setsockopt(m_Socket, SOL_SOCKET, SO_SNDTIMEO, &m_ReadTimeout, sizeof(m_ReadTimeout));
    }
    return res;
}

// ============================================================================
// yySocket::AvoidTimeWait (0x00679350)
// ============================================================================

int yySocket::AvoidTimeWait()
{
    struct linger ling;
    ling.l_onoff  = 0;
    ling.l_linger = 0;
    return setsockopt(m_Socket, SOL_SOCKET, SO_LINGER, &ling, sizeof(ling));
}

// ============================================================================
// yySocket::Create (0x006793a0)
// ============================================================================

int32 yySocket::Create()
{
    int type     = 0;
    int protocol = 0;

    if (m_Type == eSocketType_tcp)
    {
        type     = SOCK_STREAM;
        protocol = 0;
    }
    else if (m_Type == eSocketType_udp)
    {
        type     = SOCK_DGRAM;
        protocol = IPPROTO_UDP;
    }
    else
    {
        return -1;
    }

    if (m_Socket == INVALID_SOCKET)
    {
        int domain = m_IPv6 ? AF_INET6 : AF_INET;
        m_Socket = socket(domain, type, protocol);
        if (m_Socket == INVALID_SOCKET)
        {
            dbg_csol.Output("Error: Can't create socket\n");
            return -1;
        }
    }

    int optval = 1;
    int res    = -1;

    if (m_Type != eSocketType_udp)
    {
        res = setsockopt(m_Socket, IPPROTO_TCP, TCP_NODELAY, &optval, sizeof(optval));
        if (res < 0)
        {
            return res;
        }

        struct linger ling;
        ling.l_onoff  = m_DebuggerSocket ? 1 : 0;
        ling.l_linger = 0;
        res = setsockopt(m_Socket, SOL_SOCKET, SO_LINGER, &ling, sizeof(ling));
        if (res < 0)
        {
            return res;
        }
    }

    if (m_IPv6)
    {
        int v6only = 0;
        res = setsockopt(m_Socket, IPPROTO_IPV6, IPV6_V6ONLY, &v6only, sizeof(v6only));
        if (res < 0)
        {
            return res;
        }

        if (m_Type == eSocketType_udp)
        {
            struct ipv6_mreq mreq;
            memset(&mreq, 0, sizeof(mreq));
            inet_pton(AF_INET6, "FF02::1", &mreq.ipv6mr_multiaddr);
            res = setsockopt(m_Socket, IPPROTO_IPV6, IPV6_JOIN_GROUP, &mreq, sizeof(mreq));
            if (res < 0)
            {
                dbg_csol.Output("Error: Could not set socket option f\n");
                return res;
            }
        }
    }

    int asyncOn = 1;
    if (ioctl(m_Socket, FIOASYNC, &asyncOn) != 0)
    {
        dbg_csol.Output("Error: Can't put socket into ASYNC mode\n");
    }

    res = setsockopt(m_Socket, SOL_SOCKET, SO_RCVTIMEO, &m_ReadTimeout, sizeof(m_ReadTimeout));
    if (res == 0)
    {
        return setsockopt(m_Socket, SOL_SOCKET, SO_SNDTIMEO, &m_ReadTimeout, sizeof(m_ReadTimeout));
    }
    return res;
}

// ============================================================================
// yySocket::Bind (0x00679610)
// ============================================================================

int32 yySocket::Bind(const SOCKADDR* name, int32 size)
{
    int res = bind(m_Socket, name, (socklen_t)size);
    if (res < 0)
    {
        dbg_csol.Output("Error: Socket %d Can't bind port %d -- %d\n", m_Socket, res, errno);
    }
    return res;
}

// ============================================================================
// yySocket::Listen (0x00679680)
// ============================================================================

int32 yySocket::Listen(int32 Backlog)
{
    int res = listen(m_Socket, Backlog);
    if (res < 0)
    {
        dbg_csol.Output("Error: Can't listen to socket\n");
    }
    return res;
}

// ============================================================================
// yySocket::Accept (0x006796c0)
// ============================================================================

SOCKET yySocket::Accept()
{
    m_LastReadSize = m_IPv6 ? sizeof(struct sockaddr_in6) : sizeof(struct sockaddr_in);
    return accept(m_Socket, &m_address, &m_LastReadSize);
}

// ============================================================================
// yySocket::Read (0x00679700)
// ============================================================================

int32 yySocket::Read(void* pBuffer, uint32 size, uint32 _flags)
{
    return (int32)recv(m_Socket, pBuffer, size, (int)(_flags | m_dFlags));
}

// ============================================================================
// yySocket::ReadFrom (0x00679740)
// ============================================================================

int32 yySocket::ReadFrom(void* pBuffer, uint32 size, uint32 _flags, char** _out_addr, int* _out_port)
{
    ssize_t bytesRead = 0;

    if (m_IPv6)
    {
        struct sockaddr_in6 addr6;
        socklen_t           addrLen = sizeof(addr6);
        bytesRead = recvfrom(m_Socket, pBuffer, size, (int)(m_dFlags | _flags), (struct sockaddr*)&addr6, &addrLen);

        if (inet_ntop(AF_INET6, &addr6.sin6_addr, gs_AddressBuffer, sizeof(gs_AddressBuffer)) != NULL &&
            _out_addr != NULL)
        {
            *_out_addr = gs_AddressBuffer;
        }

        if (_out_port != NULL)
        {
            *_out_port = 0;
            if (addr6.sin6_family == AF_INET6 || addr6.sin6_family == AF_INET)
            {
                *_out_port = (int)ntohs(addr6.sin6_port);
            }
        }
    }
    else
    {
        struct sockaddr_in addr4;
        socklen_t          addrLen = sizeof(addr4);
        bytesRead = recvfrom(m_Socket, pBuffer, size, (int)(m_dFlags | _flags), (struct sockaddr*)&addr4, &addrLen);

        if (_out_addr != NULL)
        {
            *_out_addr = inet_ntoa(addr4.sin_addr);
        }

        if (_out_port != NULL)
        {
            *_out_port = (int)ntohs(addr4.sin_port);
        }
    }

    return (int32)bytesRead;
}

// ============================================================================
// yySocket::Peek (0x00679870)
// ============================================================================

int32 yySocket::Peek()
{
    int avail = 0;
    ioctl(m_Socket, FIONREAD, &avail);
    return avail;
}

// ============================================================================
// yySocket::Write (0x006798b0)
// ============================================================================

int32 yySocket::Write(void* _pBuffer, uint32 _size)
{
    return (int32)send(m_Socket, _pBuffer, _size, (int)m_dFlags);
}

// ============================================================================
// yySocket::Close (0x006798e0)
// ============================================================================

void yySocket::Close()
{
    if (m_Socket != INVALID_SOCKET)
    {
        // Preserved verbatim from original binary (0x006798ed passes m_BroadcastSocket to shutdown)
        shutdown(m_BroadcastSocket, SHUT_RDWR);
        close(m_Socket);
    }
    m_Socket = INVALID_SOCKET;
}

// ============================================================================
// yySocket::Resolve (0x00679920)
// ============================================================================

void* yySocket::Resolve(char* _pURL)
{
    if (DetectIPv6())
    {
        struct sockaddr_in6* pAddr6 = (struct sockaddr_in6*)MemoryManager::Alloc(
            sizeof(struct sockaddr_in6), __FILE__, __LINE__, true);
        pAddr6->sin6_family = AF_INET;

        const char* host = (strcmp(_pURL, "localhost") == 0) ? "127.0.0.1" : _pURL;

        struct addrinfo  hints;
        struct addrinfo* pRes = NULL;
        memset(&hints, 0, sizeof(hints));
        if (strstr(host, "://") == NULL)
        {
            hints.ai_flags = AI_NUMERICHOST;
        }
        hints.ai_family = AF_UNSPEC;

        m_LastError = getaddrinfo(host, NULL, &hints, &pRes);
        if (m_LastError == 0)
        {
            struct addrinfo* pV4 = NULL;
            struct addrinfo* pV6 = NULL;
            for (struct addrinfo* cur = pRes; cur != NULL; cur = cur->ai_next)
            {
                if (cur->ai_family == AF_INET6)
                {
                    pV6 = cur;
                }
                if (cur->ai_family == AF_INET)
                {
                    pV4 = cur;
                }
            }

            if (pV6 != NULL)
            {
                memcpy(pAddr6, pV6->ai_addr, pV6->ai_addrlen);
                freeaddrinfo(pRes);
                return pAddr6;
            }

            if (pV4 != NULL)
            {
                const unsigned char* bytes = (const unsigned char*)&((struct sockaddr_in*)pV4->ai_addr)->sin_addr.s_addr;
                char mapped[64];
                sprintf(
                    mapped,
                    "0000:0000:0000:0000:0000:FFFF:%04x:%04x",
                    ((unsigned int)bytes[0] << 8) | (unsigned int)bytes[1],
                    ((unsigned int)bytes[2] << 8) | (unsigned int)bytes[3]);
                hints.ai_family = AF_INET6;
                m_LastError = getaddrinfo(mapped, NULL, &hints, &pRes);
                if (m_LastError == 0)
                {
                    memcpy(pAddr6, pRes->ai_addr, pRes->ai_addrlen);
                    freeaddrinfo(pRes);
                    return pAddr6;
                }
            }
            else
            {
                freeaddrinfo(pRes);
                return pAddr6;
            }
        }

        MemoryManager::Free(pAddr6);
        if (pRes != NULL)
        {
            freeaddrinfo(pRes);
        }
        return NULL;
    }
    else
    {
        struct sockaddr_in* pAddr4 = (struct sockaddr_in*)MemoryManager::Alloc(
            sizeof(struct sockaddr_in), __FILE__, __LINE__, true);
        pAddr4->sin_family = AF_INET;

        const char* host = (strcmp(_pURL, "localhost") == 0) ? "127.0.0.1" : _pURL;
        in_addr_t ip = inet_addr(host);
        pAddr4->sin_addr.s_addr = ip;

        if (ip == INADDR_NONE)
        {
            struct addrinfo* pRes = NULL;
            m_LastError = getaddrinfo(host, NULL, NULL, &pRes);
            if (m_LastError != 0)
            {
                MemoryManager::Free(pAddr4);
                return NULL;
            }
            memcpy(pAddr4, pRes->ai_addr, pRes->ai_addrlen);
        }

        return pAddr4;
    }
}

// ============================================================================
// yySocket::ResolveToString (0x00679bb0)
// ============================================================================

char* yySocket::ResolveToString(char* _pURL)
{
    bool  ipv6  = DetectIPv6();
    void* pAddr = Resolve(_pURL);
    if (pAddr == NULL)
    {
        return NULL;
    }

    if (ipv6)
    {
        struct sockaddr_in6* pAddr6 = (struct sockaddr_in6*)pAddr;
        char* pBuf = (char*)MemoryManager::Alloc(64u, __FILE__, __LINE__, true);
        if (inet_ntop(AF_INET6, &pAddr6->sin6_addr, pBuf, 64u) != NULL)
        {
            return pBuf;
        }
        MemoryManager::Free(pBuf);
        return NULL;
    }
    else
    {
        struct sockaddr_in* pAddr4 = (struct sockaddr_in*)pAddr;
        return (char*)YYStrDup(inet_ntoa(pAddr4->sin_addr));
    }
}

// ============================================================================
// yySocket::Connect (0x00679c60)
// ============================================================================

int yySocket::Connect(char* _pURL, int _port)
{
    m_port = _port;
    void* pResolved = Resolve(_pURL);
    if (pResolved == NULL)
    {
        return m_LastError;
    }

    socklen_t addrLen = 0;
    if (m_IPv6)
    {
        struct sockaddr_in6* pAddr6 = (struct sockaddr_in6*)pResolved;
        pAddr6->sin6_port     = htons((uint16)_port);
        pAddr6->sin6_scope_id = if_nametoindex("en0");
        addrLen               = sizeof(struct sockaddr_in6);
        if (inet_ntop(AF_INET6, &pAddr6->sin6_addr, m_pConnectedIP, sizeof(m_pConnectedIP)) != NULL)
        {
            printf("Client address is %s\n", m_pConnectedIP);
        }
    }
    else
    {
        struct sockaddr_in* pAddr4 = (struct sockaddr_in*)pResolved;
        pAddr4->sin_port = htons((uint16)_port);
        strcpy(m_pConnectedIP, inet_ntoa(pAddr4->sin_addr));
        m_port  = _port;
        addrLen = sizeof(struct sockaddr_in);
    }

    if (m_Socket == INVALID_SOCKET)
    {
        int domain = m_IPv6 ? AF_INET6 : AF_INET;
        m_Socket = socket(domain, SOCK_STREAM, IPPROTO_TCP);
    }

    int origFlags = fcntl(m_Socket, F_GETFL, 0);
    fcntl(m_Socket, F_SETFL, origFlags | O_NONBLOCK);

    m_LastError = connect(m_Socket, (const struct sockaddr*)pResolved, addrLen);
    if (m_LastError == -1)
    {
        int err = errno;
        if (err != EINPROGRESS)
        {
            dbg_csol.Output("socket error connecting %d\n", err);
            close(m_Socket);
            m_Socket = INVALID_SOCKET;
            MemoryManager::Free(pResolved);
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
        fd_set writefds;
        FD_ZERO(&writefds);
        FD_SET(m_Socket, &writefds);

        struct timeval timeout;
        timeout.tv_sec  = g_network_connect_timeout / 1000;
        timeout.tv_usec = 1000 * (g_network_connect_timeout % 1000);

        int sel = select(m_Socket + 1, NULL, &writefds, NULL, &timeout);
        if (sel == 1)
        {
            char      optval = 0;
            socklen_t optlen = sizeof(optval);
            getsockopt(m_Socket, SOL_SOCKET, SO_ERROR, &optval, &optlen);
            if (optval == 0)
            {
                fcntl(m_Socket, F_SETFL, origFlags);
            }
        }
        else if (sel != 0)
        {
            dbg_csol.Output("Socket error selecting %d\n", errno);
            close(m_Socket);
            m_Socket    = INVALID_SOCKET;
            m_LastError = -6;
        }
        else
        {
            dbg_csol.Output("Socket timeout connecting\n");
            close(m_Socket);
            m_Socket    = INVALID_SOCKET;
            m_LastError = -5;
        }
    }

    MemoryManager::Free(pResolved);
    return m_LastError;
}

// ============================================================================
// yySocket::Broadcast (0x00679fa0)
// ============================================================================

int yySocket::Broadcast(int _port, uint8* _pBuffer, int _size)
{
    ssize_t sent = 0;

    if (m_IPv6)
    {
        unsigned int ifIdx = if_nametoindex("en0");
        if (m_BroadcastSocket == INVALID_SOCKET)
        {
            m_BroadcastSocket = socket(AF_INET6, SOCK_DGRAM, 0);
            if (m_BroadcastSocket == INVALID_SOCKET)
            {
                return -1;
            }

            int v6only = 0;
            if (setsockopt(m_BroadcastSocket, IPPROTO_IPV6, IPV6_V6ONLY, &v6only, sizeof(v6only)) < 0)
            {
                dbg_csol.Output("Error setting IPV6_V6ONLY - %d\n", errno);
            }

            struct ipv6_mreq mreq;
            memset(&mreq, 0, sizeof(mreq));
            inet_pton(AF_INET6, "FF02::1", &mreq.ipv6mr_multiaddr);
            if (setsockopt(m_BroadcastSocket, IPPROTO_IPV6, IPV6_JOIN_GROUP, &mreq, sizeof(mreq)) < 0)
            {
                dbg_csol.Output("Error setting IPV6_JOIN_GROUP - %d\n", errno);
            }

            if (setsockopt(m_BroadcastSocket, IPPROTO_IPV6, IPV6_MULTICAST_IF, &ifIdx, sizeof(ifIdx)) < 0)
            {
                dbg_csol.Output("Error setting IPV6_MULTICAST_IF - %d\n", errno);
            }
        }

        struct sockaddr_in6 dst6;
        memset(&dst6, 0, sizeof(dst6));
        dst6.sin6_family   = AF_INET6;
        dst6.sin6_port     = htons((uint16)_port);
        dst6.sin6_scope_id = ifIdx;
        inet_pton(AF_INET6, "FF02::1", &dst6.sin6_addr);

        sent = sendto(m_BroadcastSocket, _pBuffer, (size_t)_size, 0, (const struct sockaddr*)&dst6, sizeof(dst6));
    }
    else
    {
        if (m_BroadcastSocket == INVALID_SOCKET)
        {
            m_BroadcastSocket = socket(AF_INET, SOCK_DGRAM, 0);
            if (m_BroadcastSocket == INVALID_SOCKET)
            {
                return -1;
            }

            int broadcast = 1;
            if (setsockopt(m_BroadcastSocket, SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast)) < 0)
            {
                dbg_csol.Output("Error setting SO_BROADCAST\n");
            }
        }

        struct sockaddr_in dst4;
        memset(&dst4, 0, sizeof(dst4));
        dst4.sin_family      = AF_INET;
        dst4.sin_port        = htons((uint16)_port);
        dst4.sin_addr.s_addr = INADDR_BROADCAST;

        sent = sendto(m_BroadcastSocket, _pBuffer, (size_t)_size, 0, (const struct sockaddr*)&dst4, sizeof(dst4));
    }

    if (sent < 0)
    {
        return -2;
    }
    if (sent < _size)
    {
        return -3;
    }
    return 0;
}

// ============================================================================
// yySocket::SendTo (0x0067a2c0)
// ============================================================================

int yySocket::SendTo(char* _pURL, int _port, uint8* _pBuffer, int _size)
{
    void* pResolved = Resolve(_pURL);
    if (pResolved == NULL)
    {
        return m_LastError;
    }

    socklen_t addrLen = 0;
    if (m_IPv6)
    {
        struct sockaddr_in6* pAddr6 = (struct sockaddr_in6*)pResolved;
        pAddr6->sin6_port = htons((uint16)_port);
        addrLen           = sizeof(struct sockaddr_in6);
    }
    else
    {
        struct sockaddr_in* pAddr4 = (struct sockaddr_in*)pResolved;
        pAddr4->sin_port = htons((uint16)_port);
        addrLen          = sizeof(struct sockaddr_in);
    }

    ssize_t sent = sendto(m_Socket, _pBuffer, (size_t)_size, 0, (const struct sockaddr*)pResolved, addrLen);
    if (sent < 0)
    {
        return -2;
    }
    if (sent < _size)
    {
        return -3;
    }
    return 0;
}

// ============================================================================
// yySocket::CreateSocket (0x0067a360)
// ============================================================================

void yySocket::CreateSocket()
{
    int domain = m_IPv6 ? AF_INET6 : AF_INET;
    if (m_Type == eSocketType_udp)
    {
        m_Socket = socket(domain, SOCK_DGRAM, IPPROTO_UDP);
    }
    else
    {
        m_Socket = socket(domain, SOCK_STREAM, IPPROTO_TCP);
    }
}
