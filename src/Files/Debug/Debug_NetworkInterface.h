#ifndef __DEBUG_NETWORKINTERFACE_H__
#define __DEBUG_NETWORKINTERFACE_H__

// ============================================================================
// Files/Debug/Debug_NetworkInterface.h
// Remote IDE debugger protocol types (eDebugStepType, DbgSocket, DbgServer),
// runtime state globals, game-structure serialization helpers, and packet
// dispatch / message-loop APIs.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/LLVM/YYGML.h"

#include "Files/Networking/NetworkStorage.h"

class yySocket;
class yyServer;
class Buffer_Standard;
class VMBuffer;
class CInstance;

// ============================================================================
// Debugger single-step mode (Files/Debug/Debug_NetworkInterface.h:79)
// ============================================================================

enum eDebugStepType
{
    eStepNone = -1,
    eStepIn   = 0,
    eStepOver = 1,
    eStepOut  = 2,
};

YY_LAYOUT_ASSERT(sizeof(eDebugStepType) == 4, "eDebugStepType size mismatch");

// ============================================================================
// DbgSocket (Files/Debug/Debug_NetworkInterface.h:88, sizeof == 8)
// Thin transport wrapper over yySocket for debugger packet I/O.
// ============================================================================

struct DbgSocket
{
    /* +0x0000 */ yySocket* m_pSocket;
    /* +0x0004 */ bool      m_fileSocket;

    DbgSocket(yySocket* _pSocket = NULL)
        : m_pSocket(_pSocket)
        , m_fileSocket(false)
    {
    }

    int32 Write(void* pBuffer, uint32 size);
    void* GetUserData();
};

YY_LAYOUT_ASSERT(sizeof(DbgSocket) == 8, "DbgSocket size mismatch");
YY_LAYOUT_ASSERT(offsetof(DbgSocket, m_pSocket)    == 0x0000, "DbgSocket::m_pSocket offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DbgSocket, m_fileSocket) == 0x0004, "DbgSocket::m_fileSocket offset mismatch");

// ============================================================================
// DbgServer (Files/Debug/Debug_NetworkInterface.h:105, sizeof == 8)
// Debugger TCP listener wrapper owning the underlying yyServer instance.
// ============================================================================

struct DbgServer
{
    /* +0x0000 */ yyServer* m_pServer;
    /* +0x0004 */ bool      m_Debugger;
    /* +0x0005 */ bool      m_FileProtocol;

    DbgServer(bool _fileProtocol = false);
    ~DbgServer();

    bool Init();
    void Process();
    int  GetBufferSize();
};

YY_LAYOUT_ASSERT(sizeof(DbgServer) == 8, "DbgServer size mismatch");
YY_LAYOUT_ASSERT(offsetof(DbgServer, m_pServer)      == 0x0000, "DbgServer::m_pServer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DbgServer, m_Debugger)     == 0x0004, "DbgServer::m_Debugger offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DbgServer, m_FileProtocol) == 0x0005, "DbgServer::m_FileProtocol offset mismatch");

// ============================================================================
// Global debugger state (defined in Files/Debug/Debug_NetworkInterface.cpp)
// ============================================================================

extern CInstance* m_pDummyInstance;
extern bool       g_bSendDebuggerOutput;
extern bool       g_bWaitForDebuggerConnect;
extern bool       g_bNewDebugger;
extern bool       g_bDebuggerFileProtocol;
extern char*      g_pszDebuggerIP;
extern int        g_DebuggerIPPort;
extern char*      g_pszDebuggerErrorMsg;
extern int        g_DebuggerOutputBufferSize;
extern uint64     g_DbgLastTickTime;
extern char**     g_ppDebugPatchStrings;
extern DbgServer* g_pServer;
extern bool       g_bKillDebugServer;
extern bool       bDebug_GotBreakpoints;

// ============================================================================
// Game-data serialization helpers (Files/Debug/Debug_GameData.cpp)
// ============================================================================

void  WriteString(Buffer_Standard* _pBuffer, const char* _str);
char* ReadString(Buffer_Standard* _pBuffer);
void  WriteData(Buffer_Standard* _pBuffer, const unsigned char* _pData, int _size);
void  TraverseObjects(Buffer_Standard* _pBuffer);
void  AddScripts(Buffer_Standard* _pBuffer);
void  AddCreationCode(Buffer_Standard* _pBuffer);
void  AddTimelineCode(Buffer_Standard* _pBuffer);
void  AddVMCodeBuffers(Buffer_Standard* _pBuffer);
bool  DebuggerNeedsGlobalName(int _varind);
void  AddFunctionNames(Buffer_Standard* _pBuffer);
void  Debug_SendGameStructure(DbgSocket* _pSocket, Buffer_Standard* _pBuffer);
void  Debug_SendYYDebug(DbgSocket* _pSocket, Buffer_Standard* _pBuffer);

// ============================================================================
// Remote debugger command & runtime interface (Files/Debug/Debug_NetworkInterface.cpp)
// ============================================================================

void   ExecuteDebugScript(char* _pScript, VMBuffer* _pVMB, RValue* _pResult);
void   Debug_GetJSInstances(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_GetInstances(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_GetTextures(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_GetBuffers(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_GetArrays(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_GetWatches(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
RValue Debug_ExecuteBreakCondition(Buffer_Standard* pSrcBuffer);
void   Debug_PokeStructure(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_GetStructures(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_SetBreakpoints(unsigned char* _pBuffer, int _size);
void   Debug_SetBreakPoint(unsigned int* _pAddress, bool _on_off, uint32 _vmBufSize, uint8* _vmBuffer);
void   Debug_ReadCommand(eNetworkCommand _eCommand, Buffer_Standard* pDestBuffer, Buffer_Standard* pSrcBuffer);
void   Debug_GetUpdate(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_GetPing(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_GetSelectedInstance(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer);
void   Debug_GetSelectedInstance(DbgSocket* _pSocket);
void   Debug_GetData(eNetworkCommand _eCommand, DbgSocket* _pSocket, unsigned char* _pBuffer, int _size);
void   Debug_InitRemoteInterface();
void   Debug_BufferOutput(const char* pszString);
void   Debug_WriteOutput(Buffer_Standard* _pBuffer);
void   Debug_WriteErrorMessage(Buffer_Standard* _pBuffer);
void   Debug_WriteProfileData(Buffer_Standard* _pBuffer);
void   Debug_WriteSurfaceIds(Buffer_Standard* _pBuffer, bool _bWrite);
uint32 endian_swap(uint32 n);
void   ProcessDebugPacket(DbgSocket* _pSocket, Buffer_Standard* pIBuffer, SNetwork_Packet* pData, int _messageSize);
void   Debug_StartStopTarget(bool _stop);
void   Debug_RestartTarget();
void   Debug_DoSingleStep(int _stepType);
void   Debug_QuitDebugger();
void   Debug_QueryHeapMem(uint32& used, uint64& free);
void   Debug_FreeTags();
void   Debug_AddTag(const eTagNameType type, const char* name, ...);
void   Debug_SetRoomSpeedWait(int wait);
void   Debug_GetGameStructure(bool _stop);
void   Debug_DeleteALLBreakPoints();
void   DebuggerSetConnected(bool bConnected);
bool   DebuggerIsConnected();
int    DebuggerMessageLoop();
void   DebuggerMessageLoopTick();
void   DebuggerRunBackgroundMessageLoop();
void   DebuggerStopBackgroundMessageLoop();
void   DebuggerCreateIPSocket();
void   DebuggerDestroyIPSocket();
void   DebuggerPingIP();
void   TickDebugger();

#endif // __DEBUG_NETWORKINTERFACE_H__
