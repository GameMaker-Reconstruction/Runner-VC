#ifndef __CFD_SETS_H__
#define __CFD_SETS_H__

// ============================================================================
// Files/Networking/CFD_Sets.h
// Wrapper around POSIX fd_set paired with a fixed-size table of yySocket*
// entries for select()-based server socket multiplexing.
// ============================================================================

#include <stddef.h>
#include <string.h>
#if !defined(_WIN32)
#include <sys/select.h>
#endif
#include "Platform/common.h"
#include "Files/Networking/yySocket.h"

// ============================================================================
// CFD_Sets (Files/Networking/CFD_Sets.h:288, sizeof == 4232)
// ============================================================================

class CFD_Sets
{
public:
    /* +0x0000 */ int32     m_FDSetSize;
    /* +0x0004 */ int32     SocketCount;
    /* +0x0008 */ fd_set    m_FDSet;
    /* +0x0088 */ yySocket* m_pSockArray[1024];

    CFD_Sets()
    {
        m_FDSetSize = 1024;
        Init();
    }

    void Init()
    {
        SocketCount = 0;
        FD_ZERO(&m_FDSet);
        memset(m_pSockArray, 0, sizeof(m_pSockArray));
    }

    int32 FDSet(yySocket* _pSocket)
    {
        if (SocketCount < 1024)
        {
            for (int i = 0; i < 1024; ++i)
            {
                if (m_pSockArray[i] == NULL)
                {
                    m_pSockArray[i] = _pSocket;
                    break;
                }
            }
            FD_SET(_pSocket->GetSocket(), &m_FDSet);
            return 0;
        }
        return -1;
    }

    bool FDClr(yySocket* _pSocket)
    {
        for (int i = 0; i < 1024; ++i)
        {
            if (m_pSockArray[i] == _pSocket)
            {
                m_pSockArray[i] = NULL;
                FD_CLR(_pSocket->GetSocket(), &m_FDSet);
                return true;
            }
        }
        return false;
    }

    bool FDClr(SOCKET _socket)
    {
        for (int i = 0; i < 1024; ++i)
        {
            if (m_pSockArray[i] != NULL && m_pSockArray[i]->GetSocket() == _socket)
            {
                m_pSockArray[i] = NULL;
                FD_CLR(_socket, &m_FDSet);
                return true;
            }
        }
        return false;
    }

    int32 FDIsSet(yySocket* _pSocket)
    {
        return FD_ISSET(_pSocket->GetSocket(), &m_FDSet);
    }

    int32 FDIsSet(SOCKET _socket)
    {
        return FD_ISSET(_socket, &m_FDSet);
    }

    void CopySet(CFD_Sets* _pOther)
    {
        memcpy(&m_FDSet, &_pOther->m_FDSet, sizeof(m_FDSet));
        memcpy(m_pSockArray, _pOther->m_pSockArray, sizeof(m_pSockArray));
    }

    SOCKET GetSocket(int32 _index)
    {
        return (m_pSockArray[_index] != NULL) ? m_pSockArray[_index]->GetSocket() : INVALID_SOCKET;
    }

    yySocket* GetyySocket(int32 _index)
    {
        return m_pSockArray[_index];
    }
};

#if !defined(_WIN32)
YY_LAYOUT_ASSERT(sizeof(CFD_Sets) == 4232,                          "CFD_Sets size mismatch");
YY_LAYOUT_ASSERT(offsetof(CFD_Sets, m_FDSetSize)  == 0x0000,        "CFD_Sets::m_FDSetSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFD_Sets, SocketCount)  == 0x0004,        "CFD_Sets::SocketCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFD_Sets, m_FDSet)      == 0x0008,        "CFD_Sets::m_FDSet offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CFD_Sets, m_pSockArray) == 0x0088,        "CFD_Sets::m_pSockArray offset mismatch");
#endif

#endif // __CFD_SETS_H__
