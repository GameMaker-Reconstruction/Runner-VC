// ============================================================================
// Files/Networking/yyServer.cpp
// Multi-client TCP/UDP server implementation supporting raw sockets, GMS
// framed handshakes, and IDE debugger protocol sessions.
// ============================================================================

#include <string.h>
#if defined(_WIN32)
#ifndef FD_SETSIZE
#define FD_SETSIZE 1024
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#endif

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Networking/CFD_Sets.h"
#include "Files/Networking/yySocket.h"
#include "Files/Networking/yyServer.h"
#include "Files/Networking/Networking_Manager.h"


#include "Files/Debug/Debug_NetworkInterface.h"

// ============================================================================
// File-scope globals (Files/Networking/yyServer.cpp:51-53)
// ============================================================================

int       rcode             = 0;
uint16    wVersionRequested = 0x0202;
yySocket* pServerSocket     = NULL;

// ============================================================================
// yyServer::yyServer (0x00678190)
// ============================================================================

yyServer::yyServer(bool raw)
{
    m_bIsRawServer            = raw;
    m_pServerSocket           = NULL;
    m_pMasterSet              = NULL;
    m_pTestSet                = NULL;
    m_pBuffer                 = (unsigned char*)MemoryManager::Alloc(0x10000u, __FILE__, __LINE__, true);
    m_BufferSize              = 0x10000;
    m_DefaultSocketBufferSize = 0x20000;
    m_Debugger                = false;
    m_SocketType              = eSocketType_tcp;
    m_MacClients              = 1014;
    m_ConnectedClients        = 0;

    if (!g_SocketInitDone)
    {
        g_SocketInitDone = (yySocket::Startup() == 0);
    }
}

// ============================================================================
// yyServer::~yyServer (0x00678220)
// ============================================================================

yyServer::~yyServer()
{
    if (m_pServerSocket != NULL)
    {
        delete m_pServerSocket;
    }
    m_pServerSocket = NULL;

    MemoryManager::Free(m_pMasterSet);
    MemoryManager::Free(m_pTestSet);
    MemoryManager::Free(m_pBuffer);

    m_pMasterSet = NULL;
    m_pTestSet   = NULL;
    m_pBuffer    = NULL;
}

// ============================================================================
// yyServer::Render (0x006782a0)
// ============================================================================

void yyServer::Render()
{
}

// ============================================================================
// yyServer::Init (0x006782b0)
// ============================================================================

int yyServer::Init(eSocketType _type, int _port, int _max_clients, bool _debugger)
{
    m_MacClients = _max_clients;
    m_SocketType = _type;

    if ((unsigned int)_type > (unsigned int)eSocketType_udp_psn || _type == eSocketType_Bluetooth)
    {
        return -1;
    }

    pServerSocket = new yySocket(_type);
    pServerSocket->Init();
    if (_debugger)
    {
        pServerSocket->SetDebugger();
    }

    pServerSocket->Create();
    if (pServerSocket->GetSocket() == INVALID_SOCKET)
    {
        dbg_csol.Output("Error: Can't open main server socket\n");
        if (pServerSocket != NULL)
        {
            delete pServerSocket;
        }
        return -1;
    }

    struct sockaddr_in name;
    memset(&name, 0, sizeof(name));
    name.sin_family      = AF_INET;
    name.sin_addr.s_addr = INADDR_ANY;
    name.sin_port        = htons((uint16)_port);

    int res = pServerSocket->Bind((const SOCKADDR*)&name, sizeof(name));
    if (res < 0)
    {
        dbg_csol.Output("cannot bind port ");
        if (pServerSocket != NULL)
        {
            delete pServerSocket;
        }
        return res;
    }

    switch (_type)
    {
    case eSocketType_tcp:
    case eSocketType_tcp_psn:
        res = pServerSocket->Listen(5);
        if (res < 0)
        {
            dbg_csol.Output("cannot listen on selected port");
            if (pServerSocket != NULL)
            {
                delete pServerSocket;
            }
            return res;
        }
        break;

    case eSocketType_udp:
    case eSocketType_udp_psn:
        pServerSocket->SetUserData(new Buffer_Standard(m_DefaultSocketBufferSize, eBuffer_Format_Grow, 1));
        break;

    default:
        return res;
    }

    m_pServerSocket = pServerSocket;
    pServerSocket->SetPort(_port);

    m_pMasterSet = new CFD_Sets();
    m_pMasterSet->FDSet(pServerSocket);
    m_pTestSet = new CFD_Sets();

    return 0;
}

// ============================================================================
// yyServer::Quit (0x006785b0)
// ============================================================================

void yyServer::Quit()
{
}

// ============================================================================
// yyServer::DeleteSocket (0x006785c0)
// ============================================================================

bool yyServer::DeleteSocket(yySocket* _pSocket)
{
    if (m_pMasterSet->FDClr(_pSocket))
    {
        --m_ConnectedClients;
        return true;
    }
    return false;
}

// ============================================================================
// yyServer::SetSocketID (0x00678620)
// ============================================================================

void yyServer::SetSocketID(int _id)
{
    m_SocketID = _id;
    if (m_pServerSocket != NULL)
    {
        m_pServerSocket->SetSocketID(_id);
    }
}

// ============================================================================
// yyServer::SendCommand (0x00678640)
// ============================================================================

void yyServer::SendCommand(yySocket* _pSocket, eNetworkCommand _command)
{
    SNetwork_Packet pkt;
    pkt.SIG     = GMS_DEBUG_PACKET_SIG;
    pkt.Size    = sizeof(SNetwork_Packet);
    pkt.Command = _command;
    _pSocket->Write(&pkt, sizeof(SNetwork_Packet));
}

// ============================================================================
// yyServer::ProcessDataPacket (0x00678680)
// ============================================================================

void yyServer::ProcessDataPacket(yySocket* _pSocket, unsigned char* _pBuffer, int _size)
{
    uint32 state = _pSocket->GetState();
    if (state == eNetwork_Login)
    {
        SNetworkLogin* pLogin = (SNetworkLogin*)_pBuffer;
        if (pLogin->SIG1 == GMS_LOGIN_SIG1 &&
            pLogin->SIG2 == GMS_LOGIN_SIG2 &&
            pLogin->Size == (int)sizeof(SNetworkLogin))
        {
            SLogin_Response resp;
            resp.SIG1 = GMS_LOGIN_RESPONSE_SIG1;
            resp.SIG2 = GMS_LOGIN_RESPONSE_SIG2;
            resp.Size = sizeof(SLogin_Response);
            _pSocket->Write(&resp, sizeof(SLogin_Response));

            if (_pSocket->IsDebugger())
            {
                DebuggerDestroyIPSocket();
                DebuggerSetConnected(true);
            }
            else
            {
                ThrowConnectingSocketNetworkEvent(
                    m_SocketID,
                    _pSocket->GetSocketID(),
                    _pSocket->GetPort(),
                    _pSocket->GetCreatePort(),
                    _pSocket->GetIP(),
                    true);
            }
            _pSocket->SetState(eNetwork_Connected);
        }
        else
        {
            dbg_csol.Output("ERROR: login failed\n");
            DeleteSocket(_pSocket);
            FreeSocket(_pSocket);
        }
        return;
    }

    if (state != eNetwork_Connected)
    {
        if (m_SocketType != eSocketType_udp && m_SocketType != eSocketType_udp_psn)
        {
            return;
        }
    }

    SNetwork_PacketHeader* pHeader = (SNetwork_PacketHeader*)_pBuffer;
    if (pHeader->SIG == GMS_DEBUG_PACKET_SIG &&
        pHeader->Size == (int)sizeof(SNetwork_Packet) &&
        _pSocket->IsDebugger())
    {
        DbgSocket dbgSock;
        dbgSock.m_pSocket    = _pSocket;
        dbgSock.m_fileSocket = false;

        Buffer_Standard* pUserBuf = (Buffer_Standard*)_pSocket->GetUserData();
        pUserBuf->Seek(eBuffer_Start, 0);
        ProcessDebugPacket(&dbgSock, pUserBuf, (SNetwork_Packet*)_pBuffer, _size);
    }
    else
    {
        _pSocket->SendDataToEvent(_size, _pBuffer);
    }
}

// ============================================================================
// yyServer::Process (0x00678840)
// ============================================================================

void yyServer::Process()
{
    if (m_pServerSocket != NULL)
    {
        if (m_SocketType == eSocketType_tcp || m_SocketType == eSocketType_tcp_psn)
        {
            ProcessTCP();
        }
        else
        {
            ProcessUDP();
        }
    }
}

// ============================================================================
// yyServer::ProcessTCP (0x00678860)
// ============================================================================

void yyServer::ProcessTCP()
{
    yySocket* pListenSocket = m_pServerSocket;
    m_pTestSet->CopySet(m_pMasterSet);

    struct timeval timeout;
    timeout.tv_sec  = 0;
    timeout.tv_usec = 0;

    int sel = select(1024, &m_pTestSet->m_FDSet, NULL, NULL, &timeout);
    if (sel == 0)
    {
        return;
    }
    if (sel == -1)
    {
        yySocket::DumpError();
    }

    for (int i = 0; i < 1024; ++i)
    {
        yySocket* pSock = m_pMasterSet->GetyySocket(i);
        if (pSock == NULL)
        {
            continue;
        }

        if (!m_pTestSet->FDIsSet(pSock))
        {
            continue;
        }

        if (pSock == pListenSocket)
        {
            SOCKET newFd = pListenSocket->Accept();
            yySocket* pNewSock = new yySocket(newFd, m_SocketType, true);
            pNewSock->Init();

            if (m_ConnectedClients >= m_MacClients)
            {
                pNewSock->ResolveIP();
                dbg_csol.Output("Client Refused: %s\n", pNewSock->GetIP());
                if (pNewSock->Write((void*)"GM:BYE", 6u) != 6)
                {
                    dbg_csol.Output("send error");
                }
                pNewSock->Close();
                delete pNewSock;
                continue;
            }

            int sockID = -1;
            if (pListenSocket->IsDebugger())
            {
                pNewSock->SetDebugger();
                sockID = -1;
            }
            else
            {
                sockID = AllocSocket();
                if (sockID < 0)
                {
                    pNewSock->ResolveIP();
                    dbg_csol.Output("Client Refused: %s\n", pNewSock->GetIP());
                    if (pNewSock->Write((void*)"GM:BYE", 6u) != 6)
                    {
                        dbg_csol.Output("send error");
                    }
                    pNewSock->Close();
                    delete pNewSock;
                    ++m_ConnectedClients;
                    continue;
                }

                g_SocketPool[sockID].m_ServerOwned = true;
                g_SocketPool[sockID].m_pSocket     = pNewSock;
                g_SocketPool[sockID].m_pServer     = NULL;
            }

            ++m_ConnectedClients;
            if (pNewSock->GetSocket() != INVALID_SOCKET)
            {
                m_pMasterSet->FDSet(pNewSock);
                pNewSock->ResolveIP();
                dbg_csol.Output("Client(%d) Connected: %s\n", sockID, pNewSock->GetIP());
                pNewSock->SetPort(pListenSocket->GetPort());

                if (!m_bIsRawServer)
                {
                    pNewSock->SetState(eNetwork_Login);
                    if (pNewSock->Write((void*)"GM:Studio-Connect", 18u) != 18)
                    {
                        m_pMasterSet->FDClr(pNewSock);
                        dbg_csol.Output("send error");
                    }
                }

                if (pNewSock->IsDebugger())
                {
                    pNewSock->SetUserData(new Buffer_Standard(m_DefaultSocketBufferSize, eBuffer_Format_Grow, 1));
                }

                if (sockID >= 0)
                {
                    pNewSock->SetSocketID(sockID);
                }

                if (m_bIsRawServer)
                {
                    pNewSock->SetState(eNetwork_Connected);
                    ThrowConnectingSocketNetworkEvent(
                        m_SocketID,
                        pNewSock->GetSocketID(),
                        pNewSock->GetPort(),
                        pNewSock->GetCreatePort(),
                        pNewSock->GetIP(),
                        true);
                }
            }
        }
        else
        {
            if (!pSock->ReadAndProcessDataStream(this))
            {
                uint32 prevState = pSock->GetState();
                dbg_csol.Output("Client(%d) Disconnected: %s\n", pSock->GetSocketID(), pSock->GetIP());

                int  port       = pSock->GetPort();
                int  other_port = pSock->GetCreatePort();
                char ip[64];
                strncpy(ip, pSock->GetIP(), sizeof(ip));

                if (pSock->IsDebugger())
                {
                    Debug_DeleteALLBreakPoints();
                    Debug_StartStopTarget(false);
                    DebuggerSetConnected(false);
                }

                --m_ConnectedClients;
                m_pMasterSet->FDClr(pSock);
                pSock->Close();
                pSock->SetState(eNetwork_Closed);

                if (pSock->IsDebugger())
                {
                    delete pSock;
                }
                else
                {
                    int freedID = FreeSocket(pSock);
                    if (prevState >= eNetwork_Connected)
                    {
                        ThrowConnectingSocketNetworkEvent(m_SocketID, freedID, port, other_port, ip, false);
                    }
                }
            }
        }
    }
}

// ============================================================================
// yyServer::ProcessUDP (0x00678e80)
// ============================================================================

void yyServer::ProcessUDP()
{
    pServerSocket = m_pServerSocket;
    m_pTestSet->CopySet(m_pMasterSet);

    struct timeval timeout;
    timeout.tv_sec  = 0;
    timeout.tv_usec = 0;

    if (select(1024, &m_pTestSet->m_FDSet, NULL, NULL, &timeout) <= 0)
    {
        return;
    }

    for (int i = 0; i < 1024; ++i)
    {
        yySocket* pSock = m_pMasterSet->GetyySocket(i);
        if (pSock == NULL)
        {
            continue;
        }

        if (!m_pTestSet->FDIsSet(pSock))
        {
            continue;
        }

        unsigned char* pBuf = m_pBuffer;
        int            bufSize = m_BufferSize;
        char*          fromAddr = NULL;
        int            fromPort = 0;

        for (;;)
        {
            int avail = pSock->Peek();
            if (avail > m_BufferSize)
            {
                m_BufferSize += 0x8000;
                pBuf = (unsigned char*)MemoryManager::ReAlloc(m_pBuffer, (size_t)m_BufferSize, __FILE__, __LINE__, false);
                m_pBuffer = pBuf;
                bufSize   = m_BufferSize;
            }
            if (avail <= 0)
            {
                break;
            }

            int bytesRead = pSock->ReadFrom(pBuf, (uint32)bufSize, 0u, &fromAddr, &fromPort);
            if (bytesRead <= 0)
            {
                break;
            }

            strcpy(pSock->m_pConnectedIP, fromAddr);
            pSock->m_port       = fromPort;
            pSock->m_createport = fromPort;
            ProcessDataPacket(pSock, m_pBuffer, bytesRead);
        }
    }
}
