// ============================================================================
// Files/Networking/yySocket.cpp
// Platform-independent yySocket framing, GMS handshake state machine, UDP
// receive processing, buffer management, and network hex-dump helper.
// ============================================================================

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#if defined(_WIN32)
#ifndef FD_SETSIZE
#define FD_SETSIZE 1024
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <netinet/in.h>
#include <arpa/inet.h>
#endif

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Manager.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Networking/yyServer.h"
#include "Files/Networking/yySocket.h"
#include "Files/Networking/Networking_Manager.h"
#include "GameMaker.h"

extern "C" int64 Timing_Time();

// ============================================================================
// Static member definition
// ============================================================================

int yySocket::m_LastError = 0;

// ============================================================================
// yySocket::yySocket (0x0067d290)
// ============================================================================

yySocket::yySocket(eSocketType _type)
{
    InitSocket(_type);
}

// ============================================================================
// yySocket::InitSocket (0x0067d3e0)
// ============================================================================

void yySocket::InitSocket(eSocketType _type)
{
    m_Socket                = INVALID_SOCKET;
    m_BroadcastSocket       = INVALID_SOCKET;
    m_dFlags                = 0;
    m_LastReadSize          = 0;
    m_LastWriteSize         = 0;
    m_State                 = 0;
    m_DebuggerSocket        = false;
    m_pBuffer               = NULL;
    m_pUserData             = NULL;
    m_pSendBuffer           = NULL;
    m_BufferSize            = 0;
    m_SendBufferSize        = 0;
    m_LastError             = 0;
    m_Type                  = _type;
    m_ReadTimeout           = 120;
    m_WriteTimeout          = 120;
    m_pSendToEventBuffer    = NULL;
    m_SendToEventBufferSize = 0;
    m_messageSize           = 0;
    m_bufferOffset          = 0;
    m_bConnecting           = false;
    m_tConnectStartTime     = 0;
    m_bHandshaking          = false;
    m_reliable              = false;
    m_IPv6                  = false;
    memset(m_pConnectedIP, 0, sizeof(m_pConnectedIP));
}

// ============================================================================
// yySocket::CommonDestructor (0x0067d530)
// ============================================================================

void yySocket::CommonDestructor()
{
    if (m_pBuffer != NULL)
    {
        MemoryManager::Free(m_pBuffer);
        m_pBuffer = NULL;
    }
    if (m_pSendToEventBuffer != NULL)
    {
        MemoryManager::Free(m_pSendToEventBuffer);
        m_pSendToEventBuffer = NULL;
    }
}

// ============================================================================
// yySocket::yySocket (0x0067d570)
// ============================================================================

yySocket::yySocket(SOCKET _socket, eSocketType _type, bool _bAllocateBuffer)
{
    InitSocket(_type);
    m_Socket = _socket;
    if (_bAllocateBuffer)
    {
        AllocateBuffer(0x1000);
    }
}

// ============================================================================
// yySocket::AllocateBuffer (0x0067d700)
// ============================================================================

void yySocket::AllocateBuffer(int _size)
{
    m_pBuffer    = (uint8*)MemoryManager::Alloc((size_t)_size, __FILE__, __LINE__, true);
    m_BufferSize = _size;
}

// ============================================================================
// yySocket::DetectIPv6 (0x0067d740)
// ============================================================================

bool yySocket::DetectIPv6()
{
    return false;
}

// ============================================================================
// yySocket::ProcessUDP (0x0067d750)
// ============================================================================

void yySocket::ProcessUDP()
{
    uint8* pBuf    = m_pBuffer;
    int    bufSize = m_BufferSize;
    char*  fromAddr = NULL;
    int    fromPort = 0;

    for (;;)
    {
        int avail = Peek();
        if (avail > m_BufferSize)
        {
            m_BufferSize += 0x8000;
            pBuf = (uint8*)MemoryManager::ReAlloc(m_pBuffer, (size_t)m_BufferSize, __FILE__, __LINE__, false);
            m_pBuffer = pBuf;
            bufSize   = m_BufferSize;
        }
        if (avail <= 0)
        {
            break;
        }

        int bytesRead = ReadFrom(pBuf, (uint32)bufSize, 0u, &fromAddr, &fromPort);
        if (bytesRead <= 0)
        {
            break;
        }

        strcpy(m_pConnectedIP, fromAddr);
        m_port = fromPort;

        uint8* pPayload = pBuf;
        if (m_reliable)
        {
            pPayload = RelyFilterIncomingPacket(m_SocketID, m_pBuffer, bytesRead, fromAddr, fromPort);
            if (pPayload == NULL)
            {
                continue;
            }
            bytesRead -= (int)(pPayload - m_pBuffer);
        }

        SendDataToEvent(bytesRead, pPayload);
    }
}

// ============================================================================
// yySocket::SendDataToEvent (0x0067d870)
// ============================================================================

void yySocket::SendDataToEvent(int _size, uint8* pBuffer)
{
    RValue args[3];
    args[0].kind = VALUE_REAL;
    args[0].val  = (double)_size;
    args[1].kind = VALUE_REAL;
    args[1].val  = 0.0;
    args[2].kind = VALUE_REAL;
    args[2].val  = 1.0;

    uint8* src = (pBuffer != NULL) ? pBuffer : m_pBuffer;
    if (g_DebugNetworkOutput)
    {
        dbg_csol.Output("RCV : ");
        debug_display_buffer(dbg_csol, src, _size);
    }

    if (m_SendToEventBufferSize < _size)
    {
        m_SendToEventBufferSize = _size;
        m_pSendToEventBuffer    = (uint8*)MemoryManager::ReAlloc(m_pSendToEventBuffer, (size_t)_size, __FILE__, __LINE__, false);
    }
    memcpy(m_pSendToEventBuffer, src, (size_t)_size);

    uint8* pPayload    = m_pSendToEventBuffer;
    int    payloadSize = _size;
    SGMLNetwork_Packet* pHeader = (SGMLNetwork_Packet*)pPayload;
    if (pHeader->SIG == GMS_GML_PACKET_SIG && pHeader->Size == (int)sizeof(SGMLNetwork_Packet))
    {
        payloadSize = pHeader->PayloadSize;
        pPayload   += sizeof(SGMLNetwork_Packet);
    }

    RValue result;
    args[0].val = (double)payloadSize;
    F_BUFFER_Create(result, NULL, NULL, 3, args);
    int bufIdx = (int)result.val;

    IBuffer* pBuf = GetIBuffer(bufIdx);
    memcpy(pBuf->m_pMemory, pPayload, (size_t)payloadSize);

    ThrowNetworkEvent(m_SocketID, bufIdx, payloadSize);

    args[0].val = (double)bufIdx;
    F_BUFFER_Delete(result, NULL, NULL, 1, args);
}

// ============================================================================
// yySocket::ReadDataStream (0x0067da10)
// ============================================================================

int yySocket::ReadDataStream(int maxbytes)
{
    uint8* pCurr = m_pBuffer;
    if (pCurr == NULL)
    {
        return 0;
    }

    int remaining = m_BufferSize;
    for (;;)
    {
        int avail = Peek();
        if (avail <= 0)
        {
            break;
        }

        if (avail > remaining)
        {
            int newSize = m_BufferSize + avail + 0x4000 - remaining;
            m_BufferSize = newSize;
            ptrdiff_t offset = pCurr - m_pBuffer;
            m_pBuffer = (uint8*)MemoryManager::ReAlloc(m_pBuffer, (size_t)newSize, __FILE__, __LINE__, false);
            remaining = m_BufferSize - (int)offset;
            pCurr     = m_pBuffer + offset;
        }

        uint32 toRead = (uint32)((remaining > maxbytes) ? maxbytes : remaining);
        int    got    = Read(pCurr, toRead, 0u);
        if (got <= 0)
        {
            break;
        }

        pCurr     += got;
        remaining -= got;
        if (got == maxbytes)
        {
            break;
        }
    }

    return (int)(pCurr - m_pBuffer);
}

// ============================================================================
// yySocket::ReadMessageHeader (0x0067dac0)
// ============================================================================

bool yySocket::ReadMessageHeader()
{
    if (Peek() <= 0)
    {
        return false;
    }

    int got = Read(m_pBuffer, sizeof(SGMLNetwork_Packet), 0u);
    if (got < 0)
    {
        return false;
    }

    if (got < (int)sizeof(SGMLNetwork_Packet))
    {
        m_bufferOffset = got;
        m_messageSize  = -1;
        return true;
    }

    int baseOffset = m_bufferOffset;
    m_bufferOffset = got;

    SNetwork_PacketHeader* pHdr = (SNetwork_PacketHeader*)(m_pBuffer + baseOffset);
    if ((pHdr->SIG != GMS_GML_PACKET_SIG || pHdr->Size != (int)sizeof(SGMLNetwork_Packet)) &&
        (pHdr->SIG != GMS_DEBUG_PACKET_SIG || pHdr->Size != (int)sizeof(SNetwork_Packet)))
    {
        m_messageSize = -1;
        return true;
    }

    int msgLen = *(int*)(m_pBuffer + baseOffset + 8);
    if (pHdr->SIG == GMS_GML_PACKET_SIG)
    {
        msgLen += (int)sizeof(SGMLNetwork_Packet);
    }

    m_messageSize = msgLen;
    if (msgLen > m_BufferSize)
    {
        m_BufferSize = msgLen;
        m_pBuffer    = (uint8*)MemoryManager::ReAlloc(m_pBuffer, (size_t)msgLen, __FILE__, __LINE__, false);
    }

    return true;
}

// ============================================================================
// yySocket::HandleMessage (0x0067dbb0)
// ============================================================================

void yySocket::HandleMessage(yyServer* _pServer)
{
    if (_pServer != NULL)
    {
        _pServer->ProcessDataPacket(this, m_pBuffer, m_bufferOffset);
    }
    else
    {
        SendDataToEvent(m_bufferOffset, m_pBuffer);
    }
    m_messageSize  = 0;
    m_bufferOffset = 0;
}

// ============================================================================
// yySocket::ReadAndProcessDataStream (0x0067dc10)
// ============================================================================

bool yySocket::ReadAndProcessDataStream(yyServer* _pServer)
{
    bool gotData = false;

    for (;;)
    {
        if (m_messageSize == 0)
        {
            if (!ReadMessageHeader())
            {
                break;
            }
            gotData = true;
        }

        int targetSize = (m_messageSize > 0) ? m_messageSize : m_BufferSize;
        uint32 toRead  = (uint32)(targetSize - m_bufferOffset);

        if (Peek() <= 0)
        {
            if (m_messageSize > 0)
            {
                if (m_bufferOffset < m_messageSize)
                {
                    break;
                }
                HandleMessage(_pServer);
                continue;
            }
            break;
        }

        int got = Read(m_pBuffer + m_bufferOffset, toRead, 0u);
        if (got <= 0)
        {
            break;
        }

        m_bufferOffset += got;
        gotData = true;

        if (m_messageSize > 0 && m_bufferOffset >= m_messageSize)
        {
            HandleMessage(_pServer);
        }

        if (m_bufferOffset >= m_BufferSize)
        {
            m_BufferSize *= 2;
            m_pBuffer = (uint8*)MemoryManager::ReAlloc(m_pBuffer, (size_t)m_BufferSize, __FILE__, __LINE__, false);
        }
    }

    if (m_messageSize <= 0 && m_bufferOffset > 0)
    {
        HandleMessage(_pServer);
    }

    return gotData;
}

// ============================================================================
// yySocket::WaitForData (0x0067ded0)
// ============================================================================

int yySocket::WaitForData(int _milliSecTimeout, int sizeToWaitFor)
{
    int64 startTime = Timing_Time();
    int64 timeoutUs = (int64)(1000 * _milliSecTimeout);
    int   got       = 0;

    do
    {
        got = ReadDataStream(sizeToWaitFor);
        if (got == 0)
        {
            PollServersOnly();
        }
    }
    while ((Timing_Time() - startTime) <= timeoutUs && got == 0);

    return got;
}

// ============================================================================
// yySocket::ProcessGMSHandshake (0x0067df40)
// ============================================================================

int yySocket::ProcessGMSHandshake()
{
    switch (m_handshakeState)
    {
    case 0:
    {
        m_tHandshakeStartTime = Timing_Time();
        dbg_csol.Output("handshake start %lld\n", (long long)m_tHandshakeStartTime);
        m_handshakeState = 1;
        return 1;
    }

    case 1:
    {
        int64 elapsed   = Timing_Time() - m_tHandshakeStartTime;
        int64 timeoutUs = (int64)(1000 * g_network_connect_timeout);
        int   avail     = Peek();
        dbg_csol.Output("handshake wait1 peek %d\n", avail);

        if (elapsed > timeoutUs && avail == 0)
        {
            dbg_csol.Output(
                "handshake wait1 time_expired %lld %lld\n",
                (long long)m_tHandshakeStartTime,
                (long long)Timing_Time());
            Close();
            return 0;
        }

        if (avail < 18 && elapsed <= timeoutUs)
        {
            dbg_csol.Output("handshake wait1 %d < %d\n", avail, 18);
            return 1;
        }

        if (avail == 18)
        {
            char banner[48];
            int  got = Read(banner, 18u, 0u);
            dbg_csol.Output("handshake wait1 read %d\n", got);
            if (got < 18)
            {
                Close();
                return 0;
            }

            if (strcmp("GM:Studio-Connect", banner) == 0)
            {
                SNetworkLogin login;
                login.SIG1 = GMS_LOGIN_SIG1;
                login.SIG2 = GMS_LOGIN_SIG2;
                login.Size = sizeof(SNetworkLogin);
                Write(&login, sizeof(SNetworkLogin));
                m_tHandshakeStartTime = Timing_Time();
                m_handshakeState      = 3;
                return 1;
            }
        }

        Close();
        return 0;
    }

    case 3:
    {
        int64 elapsed   = Timing_Time() - m_tHandshakeStartTime;
        int64 timeoutUs = (int64)(1000 * g_network_connect_timeout);
        int   avail     = Peek();
        dbg_csol.Output("handshake wait2 peek %d\n", avail);

        if (elapsed > timeoutUs && avail == 0)
        {
            Close();
            return 0;
        }

        if ((elapsed > timeoutUs || avail >= 12) && avail == 12)
        {
            SLogin_Response resp;
            int got = Read(&resp, sizeof(SLogin_Response), 0u);
            if (got < (int)sizeof(SLogin_Response) ||
                resp.SIG1 != GMS_LOGIN_RESPONSE_SIG1 ||
                resp.SIG2 != GMS_LOGIN_RESPONSE_SIG2 ||
                resp.Size != (int)sizeof(SLogin_Response))
            {
                Close();
                return 0;
            }

            dbg_csol.Output("Socket Connected.\n");
            return 2;
        }

        return 1;
    }

    default:
        return 1;
    }
}

// ============================================================================
// yySocket::ConnectGMS (0x0067e280)
// ============================================================================

int yySocket::ConnectGMS(char* _URL, int _port)
{
    int res = Connect(_URL, _port);
    if (res != 0)
    {
        return res;
    }

    if (g_network_async_connect)
    {
        m_bNeedsHandshake = true;
        return 0;
    }

    int64 startTime = Timing_Time();
    int   got       = 0;
    do
    {
        got = ReadDataStream(18);
        if (got == 0)
        {
            PollServersOnly();
        }
    }
    while ((Timing_Time() - startTime) <= 5000000LL && got == 0);

    if (got == 18 && strcmp("GM:Studio-Connect", (const char*)m_pBuffer) == 0)
    {
        SNetworkLogin login;
        login.SIG1 = GMS_LOGIN_SIG1;
        login.SIG2 = GMS_LOGIN_SIG2;
        login.Size = sizeof(SNetworkLogin);
        Write(&login, sizeof(SNetworkLogin));

        startTime = Timing_Time();
        do
        {
            got = ReadDataStream(12);
            if (got == 0)
            {
                PollServersOnly();
            }
        }
        while ((Timing_Time() - startTime) <= 5000000LL && got == 0);

        SLogin_Response* pResp = (SLogin_Response*)m_pBuffer;
        if (pResp->SIG1 == GMS_LOGIN_RESPONSE_SIG1 &&
            pResp->SIG2 == GMS_LOGIN_RESPONSE_SIG2 &&
            pResp->Size == (int)sizeof(SLogin_Response))
        {
            dbg_csol.Output("Socket Connected.\n");
            return 0;
        }
    }

    Close();
    return -1;
}

// ============================================================================
// debug_display_buffer (0x0067e3f0)
// ============================================================================

void debug_display_buffer(IConsole& _csol, uint8* _pBuffer, int _size)
{
    if (_size <= 0)
    {
        return;
    }

    uint8* pEnd  = _pBuffer + _size;
    uint8* pLine = _pBuffer;

    while (pLine < pEnd)
    {
        _csol.Output("%08x :: ", (int)(pLine - _pBuffer));
        for (int i = 0; i < 16; ++i)
        {
            if (pLine + i >= pEnd)
            {
                break;
            }
            _csol.Output(" %02x", pLine[i]);
        }

        _csol.Output("\t");
        for (int j = 0; j < 16; ++j)
        {
            if (pLine + j >= pEnd)
            {
                break;
            }
            int ch = pLine[j];
            if (!isalnum(ch))
            {
                ch = '.';
            }
            _csol.Output(" %c", ch);
        }

        _csol.Output("\n");
        pLine += 16;
    }
}

// ============================================================================
// yySocket::SendPacket (0x0067e500)
// ============================================================================

int yySocket::SendPacket(uint8* _pBuffer, int _payloadsize)
{
    if (g_DebugNetworkOutput)
    {
        dbg_csol.Output("WRI : ");
        debug_display_buffer(dbg_csol, _pBuffer, _payloadsize);
    }

    int totalSize = _payloadsize + (int)sizeof(SGMLNetwork_Packet);
    if (m_SendBufferSize < totalSize)
    {
        m_pSendBuffer = (uint8*)MemoryManager::ReAlloc(m_pSendBuffer, (size_t)totalSize, __FILE__, __LINE__, false);
    }

    memcpy(m_pSendBuffer + sizeof(SGMLNetwork_Packet), _pBuffer, (size_t)_payloadsize);

    SGMLNetwork_Packet* pHdr = (SGMLNetwork_Packet*)m_pSendBuffer;
    pHdr->SIG         = GMS_GML_PACKET_SIG;
    pHdr->Size        = sizeof(SGMLNetwork_Packet);
    pHdr->PayloadSize = _payloadsize;

    return Write(m_pSendBuffer, (uint32)totalSize);
}

// ============================================================================
// yySocket::SendUDPPacket (0x0067e5c0)
// ============================================================================

int yySocket::SendUDPPacket(char* _pURL, int _port, uint8* _pBuffer, int _payloadsize, bool send_header)
{
    int headerSize = send_header ? (int)sizeof(SGMLNetwork_Packet) : 0;
    int totalSize  = headerSize + _payloadsize;

    if (m_SendBufferSize < totalSize)
    {
        m_pSendBuffer = (uint8*)MemoryManager::ReAlloc(m_pSendBuffer, (size_t)totalSize, __FILE__, __LINE__, false);
    }

    memcpy(m_pSendBuffer + headerSize, _pBuffer, (size_t)_payloadsize);

    if (send_header)
    {
        SGMLNetwork_Packet* pHdr = (SGMLNetwork_Packet*)m_pSendBuffer;
        pHdr->SIG         = GMS_GML_PACKET_SIG;
        pHdr->Size        = sizeof(SGMLNetwork_Packet);
        pHdr->PayloadSize = _payloadsize;
    }

    int res = SendTo(_pURL, _port, m_pSendBuffer, totalSize);
    return (res < 0) ? res : totalSize;
}

// ============================================================================
// yySocket::ResolveIP (0x0067e680)
// ============================================================================

void yySocket::ResolveIP()
{
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    getpeername(m_Socket, (struct sockaddr*)&addr, &len);

    const unsigned char* bytes = (const unsigned char*)&addr.sin_addr.s_addr;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-truncation"
#endif
    snprintf(m_pConnectedIP, 15u, "%d.%d.%d.%d", bytes[0], bytes[1], bytes[2], bytes[3]);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
    m_createport = (int)ntohs(addr.sin_port);
}
