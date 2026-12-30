// ============================================================================
// Files/Debug/Debug_NetworkInterface.cpp
// Implements the remote IDE debugger server/socket wrappers, packet dispatch,
// live watch / breakpoint condition evaluation, instance / array / buffer /
// texture / data-structure inspection & poking, heap telemetry, profiler
// integration, UDP discovery pinging, and debugger message loops.
// ============================================================================
#if defined(_WIN32)
#include <malloc.h>
#elif defined(__APPLE__)
#include <alloca.h>
#include <malloc/malloc.h>
#include <stdlib.h>
#else
#include <alloca.h>
#include <malloc.h>
#include <stdlib.h>
#endif
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Hash.h"
#include "Platform/Thread.h"
#include "Platform/mutex.h"
#include "Files/Base/Common.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/Buffer/Buffer_Manager.h"
#include "Files/Code/VM.h"
#include "Files/Code/VMBuffer.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Variable.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Error.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Graphics/Graphics_Surface.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Networking/yyServer.h"
#include "Files/Networking/yySocket.h"
#include "Files/Networking/Networking_Manager.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Main.h"
#include "Files/Run/Run_Main.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Command.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Option/Option_Main.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Debug/Profiler.h"
#include "Files/Debug/Debug_NetworkInterface.h"
#include "GameMaker.h"

extern bool          g_GraphicsInitialised;
extern YYObjectBase* YYAllocLocalStackNew(int _size);
extern void          F_NETWORK_Create_Socket(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

// ============================================================================
// Global state (Files/Debug/Debug_NetworkInterface.cpp)
// ============================================================================

CInstance* m_pDummyInstance           = NULL;
bool       g_bSendDebuggerOutput      = false;
bool       g_bWaitForDebuggerConnect  = false;
bool       g_bNewDebugger             = false;
bool       g_bDebuggerFileProtocol    = false;
char*      g_pszDebuggerIP            = NULL;
int        g_DebuggerIPPort           = 0;
char*      g_pszDebuggerErrorMsg      = NULL;
int        g_DebuggerOutputBufferSize = 0;
uint64     g_DbgLastTickTime          = 0;
char**     g_ppDebugPatchStrings      = NULL;
DbgServer* g_pServer                  = NULL;
bool       g_bKillDebugServer         = false;
bool       bDebug_GotBreakpoints      = false;

static bool       s_bConnected           = false;
static float      s_fpsSum               = 0.0f;
static int        s_fpsCount             = 0;
static float*     s_pFPSBuffer           = NULL;
static uint8      s_FPSBufferSize        = 0;
static DebugTag** s_tagNames             = NULL;
static uint16     s_tagBufferSize        = 64;
static uint16     s_tagCount             = 0;
static bool       s_bHasOutputTagWarning = false;
static char       __tagName[512];
static char*      g_pszDebugOutput       = NULL;
static uint32     g_OutputPos            = 0;
static CThread*   s_pThread              = NULL;
static int        g_IPSocket             = -1;
static bool       g_bDoPing              = false;
static int64      g_lastPingTime         = 0;

// ============================================================================
// DbgSocket methods
// ============================================================================

void* DbgSocket::GetUserData()
{
    return m_pSocket->GetUserData();
}

int32 DbgSocket::Write(void* pBuffer, uint32 size)
{
    return m_pSocket->Write(pBuffer, size);
}

// ============================================================================
// DbgServer methods
// ============================================================================

DbgServer::DbgServer(bool _fileProtocol)
{
    m_pServer = NULL;
    m_pServer = new yyServer(false);
    if (g_SocketInitDone || _fileProtocol)
    {
        m_Debugger     = true;
        m_FileProtocol = _fileProtocol;
    }
}

DbgServer::~DbgServer()
{
    if (m_pServer != NULL)
    {
        delete m_pServer;
    }
    m_pServer = NULL;
}

bool DbgServer::Init()
{
    if (!m_Debugger)
    {
        return false;
    }

    int port = g_DebuggerServerPort;
    int retries = 5;
    while (true)
    {
        dbg_csol.Output("Creating Debugger server port:%d\n", port);
        if (m_pServer->Init(eSocketType_tcp, port, 1, true) == 0)
        {
            break;
        }
        if (--retries <= 0)
        {
            return false;
        }
        port = ++g_DebuggerServerPort;
    }

    dbg_csol.Output("[DbgServer]%d\n", port);
    return true;
}

void DbgServer::Process()
{
    m_pServer->Process();
}

int DbgServer::GetBufferSize()
{
    return m_pServer->m_BufferSize;
}

// ============================================================================
// ExecuteDebugScript (0x00699040)
// ============================================================================

void ExecuteDebugScript(char* _pScript, VMBuffer* _pVMB, RValue* _pResult)
{
    (void)_pScript;

    if (m_pDummyInstance == NULL)
    {
        m_pDummyInstance = new CInstance(0.0f, 0.0f, 0, 0, false);
    }

    _pResult->kind = VALUE_UNSET;
    _pResult->v64  = 0;

    bool oldSuppressErrors = g_fSuppressErrors;
    bool oldDisplayErrors  = option_displayerrors;
    g_fSuppressErrors      = true;
    option_displayerrors   = false;

    YYObjectBase* pSelf  = m_pDummyInstance;
    YYObjectBase* pOther = m_pDummyInstance;
    if (g_pCurrentExec != NULL)
    {
        pSelf  = g_pCurrentExec->pSelf;
        pOther = g_pCurrentExec->pOther;
    }

    Code_Error_Occured = false;

    VMExec exec;
    exec.pSelf      = pSelf;
    exec.pOther     = pOther;
    exec.stackSize  = 0x4000;
    exec.pStack     = (uint8*)MemoryManager::Alloc(0x4000u, "Files/Debug/Debug_NetworkInterface.cpp", 207, true);
    exec.pCode      = _pVMB->m_pBuffer;
    exec.pBuffer    = _pVMB;
    exec.bufferSize = _pVMB->m_size;
    exec.pDebugInfo = NULL;
    exec.pScript    = NULL;
    exec.pName      = "watch";
    exec.pBP        = exec.pStack + (0x4000 - 16);
    exec.offs       = 0;
    exec.retCount   = 0;
    exec.jt         = NULL;
    exec.pNext      = NULL;
    exec.pPrev      = NULL;

    VMExec* pOldExec     = g_pCurrentExec;
    int     oldStepType  = g_DebugStepType;
    g_DebugStepType      = eStepNone;

    if (g_pCurrentExec != NULL)
    {
        exec.pLocals   = g_pCurrentExec->pLocals;
        g_pCurrentExec = &exec;
        VM::ExecDebug(exec, _pResult, false);
    }
    else
    {
        exec.pLocals    = YYAllocLocalStackNew(g_nLocalVariables);
        exec.localCount = 0;
        g_pCurrentExec  = &exec;
        VM::ExecDebug(exec, _pResult, true);
    }

    g_pCurrentExec  = pOldExec;
    g_DebugStepType = oldStepType;

    if (Code_Error_Occured)
    {
        YYCreateString(_pResult, "Unable to evaluate");
    }

    g_fSuppressErrors    = oldSuppressErrors;
    option_displayerrors = oldDisplayErrors;
}

// ============================================================================
// Debug_GetJSInstances (0x00699240)
// ============================================================================

void Debug_GetJSInstances(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    int count = (int)pSrcBuffer->ReadU32();
    pDestBuffer->Write((uint32)count);

    for (int i = 0; i < count; ++i)
    {
        uint64 ptrVal = pSrcBuffer->ReadPtr();
        YYObjectBase* pObj = (YYObjectBase*)(uintptr_t)ptrVal;
        pDestBuffer->WritePtr(ptrVal);

        if (pObj != NULL)
        {
            pDestBuffer->Write((uint32)1);
            VM::GetObjectBaseVariables(pDestBuffer, pObj, true);
        }
        else
        {
            pDestBuffer->Write((uint32)0);
        }
    }
}

// ============================================================================
// Debug_GetInstances (0x00699390)
// ============================================================================

void Debug_GetInstances(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    int count = (int)pSrcBuffer->ReadU32();
    pDestBuffer->Write((uint32)count);

    for (int i = 0; i < count; ++i)
    {
        int instId = (int)pSrcBuffer->ReadU32();
        pDestBuffer->Write((uint32)instId);

        CInstance* pInst = NULL;
        if (instId >= 0)
        {
            pInst = CInstance::ms_ID2Instance.Find((unsigned int)instId);
        }

        if (pInst != NULL)
        {
            pDestBuffer->Write((uint32)1);
            VM::WriteInstanceBuiltInVariables(pDestBuffer, pInst);
        }
        else
        {
            pDestBuffer->Write((uint32)0);
        }
    }
}

// ============================================================================
// Debug_GetTextures (0x00699530)
// ============================================================================

void Debug_GetTextures(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    int count = pSrcBuffer->ReadS32();
    pDestBuffer->Write((uint32)count);

    for (int i = 0; i < count; ++i)
    {
        uint32 id        = pSrcBuffer->ReadU32();
        uint32 isTexture = pSrcBuffer->ReadU32();

        unsigned char* pPixels = NULL;
        int texId   = -1;
        int surfId  = -1;
        int width   = 0;
        int height  = 0;

        if (isTexture != 0)
        {
            if (g_GraphicsInitialised)
            {
                Graphics::Flush();
                Texture* pTex = (Texture*)GR_Texture_Get_Surface((int)id);
                if (pTex != NULL)
                {
                    width   = pTex->width;
                    height  = pTex->height;
                    pPixels = Graphics::Texture_GrabRect(pTex, 0, 0, width, height);
                    texId   = (int)id;
                    surfId  = -1;
                }
            }
        }
        else
        {
            RSurface* pSurf = GR_Surface_Get((int)id);
            if (pSurf != NULL && g_GraphicsInitialised)
            {
                texId = pSurf->tex;
                Graphics::Flush();
                Texture* pTex = (Texture*)GR_Texture_Get_Surface(texId);
                if (pTex != NULL)
                {
                    width   = pTex->width;
                    height  = pTex->height;
                    pPixels = Graphics::Surface_GrabRect(pTex, 0, 0, width, height);
                    surfId  = (int)id;
                }
            }
        }

        if (pPixels == NULL)
        {
            pDestBuffer->Write((int32)-1);
            continue;
        }

        uint32 byteSize = (uint32)(4 * height * width);
        pDestBuffer->Write((int32)texId);
        pDestBuffer->Write((int32)surfId);
        pDestBuffer->Write((uint32)width);
        pDestBuffer->Write((uint32)height);
        pDestBuffer->Write(byteSize);

        int newPos = IBuffer::CopyMemoryToBuffer(
            pDestBuffer,
            pPixels,
            (int)byteSize,
            0,
            -1,
            pDestBuffer->Tell(),
            true,
            false,
            false);
        pDestBuffer->Seek(eBuffer_Start, newPos);
    }
}

// ============================================================================
// Debug_GetBuffers (0x006998b0)
// ============================================================================

void Debug_GetBuffers(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    int count = pSrcBuffer->ReadS32();
    pDestBuffer->Write((uint32)count);

    for (int i = 0; i < count; ++i)
    {
        int    bufId = pSrcBuffer->ReadS32();
        uint32 page  = pSrcBuffer->ReadU32();

        IBuffer* pBuf = GetIBuffer(bufId);
        pDestBuffer->Write((uint32)bufId);

        if (pBuf != NULL && pBuf != pSrcBuffer)
        {
            int bufSize = pBuf->GetSize();
            pDestBuffer->Write((uint32)bufSize);
            pDestBuffer->Write((uint32)pBuf->m_Type);
            pDestBuffer->Write((uint32)pBuf->m_Alignment);
            pDestBuffer->Write((uint32)pBuf->Tell());

            int offset = (int)(page << 10);
            if (offset >= bufSize)
            {
                offset = ((bufSize - 1) / 1024) * 1024;
            }

            int chunkLen = bufSize - offset;
            if (chunkLen > 1024)
            {
                chunkLen = 1024;
            }
            if (chunkLen < 0)
            {
                chunkLen = 0;
            }

            pDestBuffer->Write((uint32)offset);
            pDestBuffer->Write((uint32)chunkLen);

            int startPos = pDestBuffer->Tell();
            pBuf->Copy(offset, chunkLen, pDestBuffer, pDestBuffer->Tell());
            pDestBuffer->Seek(eBuffer_Start, startPos + chunkLen);
        }
        else
        {
            pDestBuffer->Write((uint32)0xFFFFFFFFu);
        }
    }
}

// ============================================================================
// Debug_GetArrays (0x00699be0)
// ============================================================================

void Debug_GetArrays(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    int count = (int)pSrcBuffer->ReadU32();
    pDestBuffer->Write((uint32)count);

    for (int i = 0; i < count; ++i)
    {
        uint64 ptrVal = pSrcBuffer->ReadPtr();
        RefDynamicArrayOfRValue* pRefArr = (RefDynamicArrayOfRValue*)(uintptr_t)ptrVal;
        int startIndex = pSrcBuffer->ReadS32();

        int len = (pRefArr->pArray != NULL) ? pRefArr->length : 0;

        pDestBuffer->WritePtr(ptrVal);
        pDestBuffer->Write((uint32)len);

        int numToSend = len;
        if (startIndex < 0)
        {
            startIndex = 0;
            if (len > 10)
            {
                numToSend = 0;
            }
        }
        else
        {
            numToSend = len - startIndex;
            if (numToSend > 10)
            {
                numToSend = 10;
            }
            if (numToSend < 0)
            {
                numToSend = 0;
            }
        }

        pDestBuffer->Write((uint32)startIndex);
        pDestBuffer->Write((uint32)numToSend);

        for (int r = 0; r < numToSend; ++r)
        {
            DynamicArrayOfRValue& row = pRefArr->pArray[startIndex + r];
            pDestBuffer->Write((uint32)row.length);
            for (int c = 0; c < row.length; ++c)
            {
                VM::WriteRValueToBuffer(&row.arr[c], pDestBuffer);
            }
        }
    }
}

// ============================================================================
// Debug_GetWatches (0x00699e80)
// ============================================================================

void Debug_GetWatches(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    int watchCount = (int)pSrcBuffer->ReadU32();
    pDestBuffer->Write((uint32)watchCount);

    VMExec* pCurrentExec = g_pCurrentExec;

    for (int i = 0; i < watchCount; ++i)
    {
        uint32 id     = pSrcBuffer->ReadU32();
        char*  pWatch = ReadString(pSrcBuffer);

        uint32 lengthCode = pSrcBuffer->ReadU32();
        VMBuffer vmb;
        vmb.m_size = (int)lengthCode;
        uint8* pCode = new uint8[lengthCode];
        vmb.m_pBuffer = pCode;

        for (uint32 b = 0; b < lengthCode; ++b)
        {
            pCode[b] = pSrcBuffer->ReadU8();
        }

        // Patch variable references
        uint32 numVars = pSrcBuffer->ReadU32();
        for (uint32 v = 0; v < numVars; ++v)
        {
            char*  pVarName  = ReadString(pSrcBuffer);
            uint32 numRefs   = pSrcBuffer->ReadU32();
            for (uint32 r = 0; r < numRefs; ++r)
            {
                EVariableType varType = (EVariableType)pSrcBuffer->ReadU32();
                uint32        patchOff = pSrcBuffer->ReadU32();
                int           varSlot  = New_Code_Variable_Find(pVarName, varType);
                uint32*       pSlot    = (uint32*)(&pCode[patchOff + 4]);
                *pSlot = (*pSlot & 0xF0000000u) | ((uint32)varSlot & 0x0FFFFFFFu);
            }
            MemoryManager::Free(pVarName);
        }

        // Patch function references
        uint32 numFuncs = pSrcBuffer->ReadU32();
        for (uint32 f = 0; f < numFuncs; ++f)
        {
            char* pFuncName = ReadString(pSrcBuffer);
            int   nFuncIndex = 0;
            Code_Function_Find(pFuncName, &nFuncIndex);
            uint32 numRefs = pSrcBuffer->ReadU32();
            for (uint32 r = 0; r < numRefs; ++r)
            {
                uint32 patchOff = pSrcBuffer->ReadU32();
                *(int*)(&pCode[patchOff + 4]) = nFuncIndex;
            }
            MemoryManager::Free(pFuncName);
        }

        // Patch string literals
        uint32 numStrings = pSrcBuffer->ReadU32();
        char** ppStrings = (char**)alloca(numStrings * sizeof(char*));
        g_ppDebugPatchStrings = ppStrings;
        for (uint32 s = 0; s < numStrings; ++s)
        {
            ppStrings[s] = ReadString(pSrcBuffer);
        }

        uint32 numStringPatches = pSrcBuffer->ReadU32();
        for (uint32 s = 0; s < numStringPatches; ++s)
        {
            uint32 patchOff = pSrcBuffer->ReadU32();
            *(uint32*)(&pCode[patchOff - 4]) = 0xC0070000u;
        }

        g_pCurrentExec = pCurrentExec;

        RValue res;
        ExecuteDebugScript(pWatch, &vmb, &res);

        pDestBuffer->Write(id);
        VM::WriteRValueToBuffer(&res, pDestBuffer);

        MemoryManager::Free(pWatch);
        FREE_RValue(&res);

        for (uint32 s = 0; s < numStrings; ++s)
        {
            MemoryManager::Free(ppStrings[s]);
        }
        g_ppDebugPatchStrings = NULL;
    }

    g_pCurrentExec = pCurrentExec;
}

// ============================================================================
// Debug_ExecuteBreakCondition (0x0069a630)
// ============================================================================

RValue Debug_ExecuteBreakCondition(Buffer_Standard* pSrcBuffer)
{
    VMExec* pCurrentExec = g_pCurrentExec;

    char*  pCondition = ReadString(pSrcBuffer);
    uint32 lengthCode = pSrcBuffer->ReadU32();

    VMBuffer vmb;
    vmb.m_size = (int)lengthCode;
    uint8* pCode = new uint8[lengthCode];
    vmb.m_pBuffer = pCode;

    for (uint32 b = 0; b < lengthCode; ++b)
    {
        pCode[b] = pSrcBuffer->ReadU8();
    }

    // Patch variable references
    uint32 numVars = pSrcBuffer->ReadU32();
    for (uint32 v = 0; v < numVars; ++v)
    {
        char*  pVarName = ReadString(pSrcBuffer);
        uint32 numRefs  = pSrcBuffer->ReadU32();
        for (uint32 r = 0; r < numRefs; ++r)
        {
            EVariableType varType  = (EVariableType)pSrcBuffer->ReadU32();
            uint32        patchOff = pSrcBuffer->ReadU32();
            int           varSlot  = New_Code_Variable_Find(pVarName, varType);
            uint32*       pSlot    = (uint32*)(&pCode[patchOff + 4]);
            *pSlot = (*pSlot & 0xF0000000u) | ((uint32)varSlot & 0x0FFFFFFFu);
        }
        MemoryManager::Free(pVarName);
    }

    // Patch function references
    uint32 numFuncs = pSrcBuffer->ReadU32();
    for (uint32 f = 0; f < numFuncs; ++f)
    {
        char* pFuncName  = ReadString(pSrcBuffer);
        int   nFuncIndex = 0;
        Code_Function_Find(pFuncName, &nFuncIndex);
        uint32 numRefs = pSrcBuffer->ReadU32();
        for (uint32 r = 0; r < numRefs; ++r)
        {
            uint32 patchOff = pSrcBuffer->ReadU32();
            *(int*)(&pCode[patchOff + 4]) = nFuncIndex;
        }
        MemoryManager::Free(pFuncName);
    }

    // Patch string literals
    uint32 numStrings = pSrcBuffer->ReadU32();
    char** ppStrings = (char**)alloca(numStrings * sizeof(char*));
    g_ppDebugPatchStrings = ppStrings;
    for (uint32 s = 0; s < numStrings; ++s)
    {
        ppStrings[s] = ReadString(pSrcBuffer);
    }

    uint32 numStringPatches = pSrcBuffer->ReadU32();
    for (uint32 s = 0; s < numStringPatches; ++s)
    {
        uint32 patchOff = pSrcBuffer->ReadU32();
        *(uint32*)(&pCode[patchOff - 4]) = 0xC0070000u;
    }

    g_pCurrentExec = pCurrentExec;

    RValue result;
    ExecuteDebugScript(pCondition, &vmb, &result);

    for (uint32 s = 0; s < numStrings; ++s)
    {
        MemoryManager::Free(ppStrings[s]);
    }
    g_ppDebugPatchStrings = NULL;
    g_pCurrentExec        = pCurrentExec;

    return result;
}

// ============================================================================
// Debug_PokeStructure (0x0069ac50)
// ============================================================================

void Debug_PokeStructure(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    uint32 dsType   = pSrcBuffer->ReadU32();
    int    dsIndex  = (int)pSrcBuffer->ReadU32();
    int    dsPos    = (int)pSrcBuffer->ReadU32();
    int    ypos     = (int)pSrcBuffer->ReadU32();
    uint32 valKind  = pSrcBuffer->ReadU32();

    RValue rval;
    if (valKind == 1u)
    {
        char* pStr = ReadString(pSrcBuffer);
        YYSetString(&rval, pStr);
    }
    else
    {
        rval.kind = VALUE_REAL;
        rval.val  = pSrcBuffer->ReadD64();
    }

    bool ok = false;
    switch (dsType)
    {
        case 0u:
            ok = VM::PokeDSList(dsIndex, dsPos, rval);
            break;
        case 1u:
            ok = VM::PokeDSMap(dsIndex, dsPos, rval);
            break;
        case 2u:
            ok = VM::PokeDSStack(dsIndex, dsPos, rval);
            break;
        case 3u:
            ok = VM::PokeDSQueue(dsIndex, dsPos, rval);
            break;
        case 4u:
            ok = VM::PokeDSPriority(dsIndex, dsPos, rval);
            break;
        case 5u:
            ok = VM::PokeDSGrid(dsIndex, dsPos, ypos, rval);
            break;
        default:
            break;
    }

    pDestBuffer->Write((uint32)(ok ? 1 : 0));
}

// ============================================================================
// Debug_GetStructures (0x0069ae70)
// ============================================================================

void Debug_GetStructures(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    int count = (int)pSrcBuffer->ReadU32();
    pDestBuffer->Write((uint32)count);

    for (int i = 0; i < count; ++i)
    {
        uint32 dsType     = pSrcBuffer->ReadU32();
        int    dsIndex    = (int)pSrcBuffer->ReadU32();
        int    startIndex = (int)pSrcBuffer->ReadU32();

        pDestBuffer->Write(dsType);
        pDestBuffer->Write((uint32)dsIndex);
        pDestBuffer->Write((uint32)((startIndex >= 0) ? startIndex : 0));

        switch (dsType)
        {
            case 0u:
                VM::GetDSList(pDestBuffer, dsIndex, startIndex);
                break;
            case 1u:
                VM::GetDSMap(pDestBuffer, dsIndex, startIndex);
                break;
            case 2u:
                VM::GetDSStack(pDestBuffer, dsIndex, startIndex);
                break;
            case 3u:
                VM::GetDSQueue(pDestBuffer, dsIndex, startIndex);
                break;
            case 4u:
                VM::GetDSPriority(pDestBuffer, dsIndex, startIndex);
                break;
            case 5u:
                VM::GetDSGrid(pDestBuffer, dsIndex, startIndex);
                break;
            default:
                break;
        }
    }
}

// ============================================================================
// Debug_SetBreakpoints (0x0069b0c0)
// ============================================================================

void Debug_SetBreakpoints(unsigned char* _pBuffer, int _size)
{
    int bufIndex = AllocateIBuffer(_pBuffer, _size, false);
    IBuffer* pBuf = GetIBuffer(bufIndex);

    // Skip 4-word packet header (SIG, Size, PacketSize, Command)
    pBuf->ReadU32();
    pBuf->ReadU32();
    pBuf->ReadU32();
    pBuf->ReadU32();

    int count = (int)pBuf->ReadU32();
    bDebug_GotBreakpoints = true;

    for (int i = 0; i < count; ++i)
    {
        unsigned int* pAddress = (unsigned int*)(uintptr_t)pBuf->ReadPtr();
        uint32 enabled = pBuf->ReadU32();

        if (g_isZeus)
        {
            uint32 vmBufSize = pBuf->ReadU32();
            uint8* vmBuffer = (uint8*)MemoryManager::Alloc(
                (size_t)vmBufSize,
                "Files/Debug/Debug_NetworkInterface.cpp",
                814,
                true);
            for (uint32 b = 0; b < vmBufSize; ++b)
            {
                vmBuffer[b] = pBuf->ReadU8();
            }

            if (enabled != 0)
            {
                VM::SetBreakpoint(pAddress, vmBufSize, vmBuffer);
            }
            else
            {
                VM::ClearBreakpoint(pAddress);
            }
        }
        else
        {
            if (enabled != 0)
            {
                VM::SetBreakpoint(pAddress, 0, NULL);
            }
            else
            {
                VM::ClearBreakpoint(pAddress);
            }
        }
    }

    FreeIBuffer(bufIndex);
}

// ============================================================================
// Debug_SetBreakPoint (0x0069b320)
// ============================================================================

void Debug_SetBreakPoint(unsigned int* _pAddress, bool _on_off, uint32 _vmBufSize, uint8* _vmBuffer)
{
    if (_on_off)
    {
        VM::SetBreakpoint(_pAddress, _vmBufSize, _vmBuffer);
    }
    else
    {
        VM::ClearBreakpoint(_pAddress);
    }
}

// ============================================================================
// Debug_ReadCommand (0x0069b360)
// ============================================================================

void Debug_ReadCommand(eNetworkCommand _eCommand, Buffer_Standard* pDestBuffer, Buffer_Standard* pSrcBuffer)
{
    switch (_eCommand)
    {
        case ePing:
            Debug_GetPing(pSrcBuffer, pDestBuffer);
            break;
        case eGetInstanceData:
            Debug_GetInstances(pSrcBuffer, pDestBuffer);
            break;
        case eGetJSInstanceData:
            Debug_GetJSInstances(pSrcBuffer, pDestBuffer);
            break;
        case eGetWatches:
            Debug_GetWatches(pSrcBuffer, pDestBuffer);
            break;
        case eGetUpdate:
            Debug_GetUpdate(pSrcBuffer, pDestBuffer);
            break;
        case eGetArrays:
            Debug_GetArrays(pSrcBuffer, pDestBuffer);
            break;
        case eGetStructures:
            Debug_GetStructures(pSrcBuffer, pDestBuffer);
            break;
        case eGetSelectedInstance:
            Debug_GetSelectedInstance(pSrcBuffer, pDestBuffer);
            break;
        case eGetBuffers:
            Debug_GetBuffers(pSrcBuffer, pDestBuffer);
            break;
        case ePokeStructure:
            Debug_PokeStructure(pSrcBuffer, pDestBuffer);
            break;
        case eGetTextures:
            Debug_GetTextures(pSrcBuffer, pDestBuffer);
            break;
        default:
            dbg_csol.Output("Debug_ReadCommand: unknown command %d\n", _eCommand);
            break;
    }
}

// ============================================================================
// Debug_GetData (0x0069ba30)
// ============================================================================

void Debug_GetData(eNetworkCommand _eCommand, DbgSocket* _pSocket, unsigned char* _pBuffer, int _size)
{
    Buffer_Standard* pDestBuffer = (Buffer_Standard*)_pSocket->GetUserData();
    int bufIndex = AllocateIBuffer(_pBuffer, _size, false);
    Buffer_Standard* pSrcBuffer = (Buffer_Standard*)GetIBuffer(bufIndex);

    pDestBuffer->Write((uint32)GMS_DEBUG_PACKET_SIG);
    pDestBuffer->Write((uint32)0);
    pDestBuffer->Write((uint32)_eCommand);

    // Skip 4-word packet header (SIG, Size, PacketSize, Command)
    pSrcBuffer->ReadU32();
    pSrcBuffer->ReadU32();
    pSrcBuffer->ReadU32();
    pSrcBuffer->ReadU32();

    if (_eCommand == eBatchCommand)
    {
        int cmdCount = pSrcBuffer->ReadS32();
        pDestBuffer->Write((uint32)cmdCount);
        for (int i = 0; i < cmdCount; ++i)
        {
            eNetworkCommand subCmd = (eNetworkCommand)pSrcBuffer->ReadS32();
            pDestBuffer->Write((uint32)subCmd);
            Debug_ReadCommand(subCmd, pDestBuffer, pSrcBuffer);
        }
    }
    else
    {
        Debug_ReadCommand(_eCommand, pDestBuffer, pSrcBuffer);
    }

    uint32 totalSize = (uint32)pDestBuffer->Tell();
    pDestBuffer->Seek(eBuffer_Start, 4);
    pDestBuffer->Write(totalSize);
    pDestBuffer->Seek(eBuffer_Start, (int)totalSize);

    _pSocket->Write(pDestBuffer->GetBuffer(), totalSize);
    FreeIBuffer(bufIndex);
}

// ============================================================================
// Debug_InitRemoteInterface (0x0069bd80)
// ============================================================================

void Debug_InitRemoteInterface()
{
}

// ============================================================================
// Debug_BufferOutput (0x0069bd90)
// ============================================================================

void Debug_BufferOutput(const char* pszString)
{
    if (g_pszDebugOutput == NULL)
    {
        g_pszDebugOutput = (char*)MemoryManager::Alloc(0x8000u, "Files/Debug/Debug_NetworkInterface.cpp", 938, true);
        g_OutputPos = 0;
        g_DebuggerOutputBufferSize = 0x8000;
    }

    size_t len = strlen(pszString);
    if (g_OutputPos + len <= 0x7FFEu)
    {
        char* pDest = &g_pszDebugOutput[g_OutputPos];
        memcpy(pDest, pszString, len);
        pDest[len] = '\0';
        g_OutputPos += (uint32)len;
    }
}

// ============================================================================
// Debug_WriteOutput (0x0069be30)
// ============================================================================

void Debug_WriteOutput(Buffer_Standard* _pBuffer)
{
    if (g_pszDebugOutput != NULL)
    {
        _pBuffer->Write((uint32)(g_OutputPos + 1));
        _pBuffer->Write(g_pszDebugOutput);
        g_OutputPos = 0;
        *g_pszDebugOutput = '\0';
    }
    else
    {
        WriteString(_pBuffer, "");
    }
}

// ============================================================================
// Debug_WriteErrorMessage (0x0069bec0)
// ============================================================================

void Debug_WriteErrorMessage(Buffer_Standard* _pBuffer)
{
    if (g_pszDebuggerErrorMsg != NULL)
    {
        WriteString(_pBuffer, g_pszDebuggerErrorMsg);
        g_pszDebuggerErrorMsg = NULL;
    }
    else
    {
        WriteString(_pBuffer, "");
    }
}

// ============================================================================
// Debug_WriteProfileData (0x0069bf00)
// ============================================================================

void Debug_WriteProfileData(Buffer_Standard* _pBuffer)
{
    g_Profiler.WriteProfileData(_pBuffer);
}

// ============================================================================
// Debug_WriteSurfaceIds (0x0069bf20)
// ============================================================================

void Debug_WriteSurfaceIds(Buffer_Standard* _pBuffer, bool _bWrite)
{
    if (!_bWrite)
    {
        _pBuffer->Write((uint32)0);
        return;
    }

    _pBuffer->Write((int32)tex_numb);
    if (tex_numb > 0)
    {
        _pBuffer->Write((int32)g_ApplicationSurface);

        int countPos = _pBuffer->Tell();
        _pBuffer->Write((uint32)0);

        uint32 surfCount = 0;
        for (int bucket = 0; bucket <= g_surfaces.m_HashingMask; ++bucket)
        {
            HashNode<RSurface>* pNode = g_surfaces.m_pHashingTable[bucket].m_pFirst;
            while (pNode != NULL)
            {
                RSurface* pSurf = pNode->m_pObj;
                if (pSurf == NULL)
                {
                    goto done_surfaces;
                }
                ++surfCount;
                _pBuffer->Write((uint32)pSurf->surf_id);
                pNode = pNode->m_pNext;
            }
        }

    done_surfaces:
        int endPos = _pBuffer->Tell();
        _pBuffer->Seek(eBuffer_Start, countPos);
        _pBuffer->Write(surfCount);
        _pBuffer->Seek(eBuffer_Start, endPos);
    }
}

// ============================================================================
// endian_swap (0x0069c130)
// ============================================================================

uint32 endian_swap(uint32 n)
{
    return n;
}

// ============================================================================
// ProcessDebugPacket (0x0069c140)
// ============================================================================

void ProcessDebugPacket(DbgSocket* _pSocket, Buffer_Standard* pIBuffer, SNetwork_Packet* pData, int _messageSize)
{
    eNetworkCommand cmd = pData->Command;
    switch (cmd)
    {
        case ePing:
        case eGetInstanceData:
        case eGetJSInstanceData:
        case eGetWatches:
        case eGetUpdate:
        case eGetArrays:
        case eGetStructures:
        case eGetBuffers:
        case ePokeStructure:
        case eGetTextures:
        case eBatchCommand:
            Debug_GetData(cmd, _pSocket, (unsigned char*)pData, _messageSize);
            break;

        case eGetGameData:
            Debug_SendGameStructure(_pSocket, pIBuffer);
            break;

        case eStopTarget:
            Debug_StartStopTarget(true);
            break;

        case eStartTarget:
            Debug_StartStopTarget(false);
            break;

        case eSingleStepLine:
            Debug_DoSingleStep(pData->arg1);
            break;

        case eStartBreakpoint:
            Debug_SetBreakpoints((unsigned char*)pData, _messageSize);
            break;

        case eRestartTarget:
            Debug_RestartTarget();
            break;

        case eGetSelectedInstance:
            Debug_GetSelectedInstance(_pSocket);
            break;

        case eQuitDebugger:
            Debug_QuitDebugger();
            break;

        case eGetYYDebug:
            Debug_SendYYDebug(_pSocket, pIBuffer);
            break;

        default:
            dbg_csol.Output("ProcessDebugPacket called with unknown command %d\n", pData->Command);
            break;
    }
}

// ============================================================================
// Debug_QueryHeapMem (0x0069c690)
// ============================================================================

void Debug_QueryHeapMem(uint32& used, uint64& free)
{
    used = 0;
    free = 0;
#if defined(_WIN32)
    _HEAPINFO hinfo;
    hinfo._pentry = NULL;
    while (_heapwalk(&hinfo) == _HEAPOK)
    {
        if (hinfo._useflag == _USEDENTRY)
        {
            used += (uint32)hinfo._size;
        }
    }
#elif defined(__APPLE__)
    malloc_statistics_t stats;
    malloc_zone_statistics(NULL, &stats);
    used = (uint32)stats.size_in_use;
#else
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    struct mallinfo mi = mallinfo();
#pragma GCC diagnostic pop
    used = (uint32)(mi.hblkhd + mi.uordblks);
    free = (uint64)(int64)mi.fordblks;
#endif
}

// ============================================================================
// Debug_GetPing (0x0069b5a0)
// ============================================================================

void Debug_GetPing(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    uint32 pingId = pSrcBuffer->ReadU32();
    int    flags  = pSrcBuffer->ReadS32();

    pDestBuffer->Write((uint32)(Run_Paused ? 1 : 0));
    pDestBuffer->Write(pingId);

    uint32 usedMem = 0;
    uint64 freeMem = 0;
    Debug_QueryHeapMem(usedMem, freeMem);
    usedMem -= (uint32)pDestBuffer->GetSize();
    usedMem -= (uint32)g_pServer->GetBufferSize();
    usedMem -= (uint32)g_DebuggerOutputBufferSize;

    if (g_isZeus)
    {
        pDestBuffer->Write((uint32)s_fpsCount);
        for (int i = 0; i < s_fpsCount; ++i)
        {
            pDestBuffer->Write(s_pFPSBuffer[i]);
        }
        pDestBuffer->Write((int32)Fps);
        s_fpsCount = 0;
    }
    else
    {
        int avgFps = (int)(s_fpsSum / (float)s_fpsCount);
        s_fpsSum   = 0.0f;
        s_fpsCount = 0;
        pDestBuffer->Write((int32)avgFps);
    }

    pDestBuffer->Write(usedMem);
    pDestBuffer->Write(freeMem);

    if (g_isZeus)
    {
        pDestBuffer->Write((uint16)s_tagCount);
        if (s_tagCount != 0)
        {
            for (int i = 0; i < s_tagCount; ++i)
            {
                DebugTag* pTag = s_tagNames[i];
                pDestBuffer->Write((uint16)pTag->Type);
                pDestBuffer->Write((uint32)(strlen(pTag->TagName) + 1));
                pDestBuffer->Write(pTag->TagName);
            }
            Debug_FreeTags();
        }
        s_tagCount             = 0;
        s_bHasOutputTagWarning = false;
    }

    Debug_WriteOutput(pDestBuffer);

    g_Profiler.Enable((flags & 1) != 0);
    g_bRoomSpeedSync = ((flags & 2) == 0);
    g_Profiler.WriteProfileData(pDestBuffer);
}

// ============================================================================
// Debug_AddTag (0x0069c740)
// ============================================================================

void Debug_AddTag(const eTagNameType type, const char* name, ...)
{
    va_list args;
    va_start(args, name);

    if (s_tagCount < 4096u)
    {
        if (s_tagNames == NULL)
        {
            s_tagNames = (DebugTag**)MemoryManager::Alloc(
                4u * (size_t)s_tagBufferSize,
                "Files/Debug/Debug_NetworkInterface.cpp",
                1222,
                true);
        }
        else if ((uint32)s_tagCount + 1u >= (uint32)s_tagBufferSize)
        {
            s_tagBufferSize = (uint16)(s_tagBufferSize * 2);
            DebugTag** pNew = (DebugTag**)MemoryManager::Alloc(
                4u * (size_t)s_tagBufferSize,
                "Files/Debug/Debug_NetworkInterface.cpp",
                1226,
                true);
            memcpy(pNew, s_tagNames, 4u * (size_t)s_tagCount);
            MemoryManager::Free(s_tagNames);
            s_tagNames = pNew;
        }

        vsnprintf(__tagName, sizeof(__tagName), name, args);
        __tagName[sizeof(__tagName) - 1] = '\0';

        char* pCopy = (char*)MemoryManager::Alloc(
            strlen(__tagName) + 1,
            "Files/Debug/Debug_NetworkInterface.cpp",
            1238,
            true);
        strcpy(pCopy, __tagName);

        DebugTag* pTag = (DebugTag*)MemoryManager::Alloc(
            sizeof(DebugTag),
            "Files/Debug/Debug_NetworkInterface.cpp",
            1241,
            true);
        pTag->Type    = type;
        pTag->TagName = pCopy;

        s_tagNames[s_tagCount++] = pTag;
    }
    else if (!s_bHasOutputTagWarning)
    {
        dbg_csol.Output("Tag name array exceeds max length of %i per frame (reduce calls to debug_event)\n", 4096);
        s_bHasOutputTagWarning = true;
    }

    va_end(args);
}

// ============================================================================
// Debug_FreeTags (0x0069c6f0)
// ============================================================================

void Debug_FreeTags()
{
    for (int i = 0; i < s_tagCount; ++i)
    {
        MemoryManager::Free(s_tagNames[i]);
    }
}

// ============================================================================
// Debug_GetSelectedInstance (0x0069b9f0 & 0x0069c550)
// ============================================================================

void Debug_GetSelectedInstance(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    (void)pSrcBuffer;
    pDestBuffer->Write((uint32)0xFFFFFFFFu);
}

void Debug_GetSelectedInstance(DbgSocket* _pSocket)
{
    Buffer_Standard* pDestBuffer = (Buffer_Standard*)_pSocket->GetUserData();
    pDestBuffer->Write((uint32)GMS_DEBUG_PACKET_SIG);
    pDestBuffer->Write((uint32)0);
    pDestBuffer->Write((uint32)eGetSelectedInstance);
    pDestBuffer->Write((uint32)0xFFFFFFFFu);

    uint32 totalSize = (uint32)pDestBuffer->Tell();
    pDestBuffer->Seek(eBuffer_Start, 4);
    pDestBuffer->Write(totalSize);
    pDestBuffer->Seek(eBuffer_Start, (int)totalSize);

    _pSocket->Write(pDestBuffer->GetBuffer(), totalSize);
}

// ============================================================================
// Debug_GetUpdate (0x0069b470)
// ============================================================================

void Debug_GetUpdate(Buffer_Standard* pSrcBuffer, Buffer_Standard* pDestBuffer)
{
    int flags = pSrcBuffer->ReadS32();
    pDestBuffer->Write((uint32)(Run_Paused ? 1 : 0));

    if (Run_Paused)
    {
        uint32 usedMem = 0;
        uint64 freeMem = 0;
        Debug_QueryHeapMem(usedMem, freeMem);
        usedMem -= (uint32)pDestBuffer->GetSize();
        usedMem -= (uint32)g_pServer->GetBufferSize();
        usedMem -= (uint32)g_DebuggerOutputBufferSize;

        pDestBuffer->Write(usedMem);
        pDestBuffer->Write(freeMem);

        VM::GetRuntimeState(pDestBuffer, flags);
    }
    else
    {
        VM::GetRuntimeStateRealtime(pDestBuffer, flags);
    }
}

// ============================================================================
// Debug_StartStopTarget / Restart / RoomSpeedWait / Quit / GetGameStructure
// ============================================================================

void Debug_StartStopTarget(bool _stop)
{
    g_Profiler.Pause(_stop);
    Run_Paused                = _stop;
    g_SingleStepCurrentLine   = -1;
    g_SingleStepCurrentScript = NULL;
    g_DoLineSingleStep        = false;
}

void Debug_RestartTarget()
{
    Command_RestartGame();
}

void Debug_SetRoomSpeedWait(int wait)
{
    g_bRoomSpeedSync = (wait != 0);
}

void Debug_QuitDebugger()
{
    g_bKillDebugServer = true;
    dbg_csol.Output("Got Debugger quit command\n");
}

void Debug_GetGameStructure(bool _stop)
{
    Run_Paused                = _stop;
    g_SingleStepCurrentLine   = -1;
    g_SingleStepCurrentScript = NULL;
    g_DoLineSingleStep        = false;
}

// ============================================================================
// Debug_DoSingleStep (0x0069c480)
// ============================================================================

void Debug_DoSingleStep(int _stepType)
{
    int totalRetCount = 0;
    if (g_pCurrentExec != NULL)
    {
        VMDebugInfo* pInfo = VM::DebugInfo(g_pCurrentExec->pDebugInfo, g_pCurrentExec->offs);
        g_SingleStepCurrentLine   = VM::DebugLineNumber(pInfo, g_pCurrentExec->pScript, NULL);
        g_SingleStepCurrentScript = g_pCurrentExec->pScript;

        for (VMExec* pExec = g_pCurrentExec; pExec != NULL; pExec = pExec->pNext)
        {
            totalRetCount += pExec->retCount + 1;
        }
    }
    else
    {
        g_SingleStepCurrentLine   = -1;
        g_SingleStepCurrentScript = NULL;
    }

    g_SingleStepRetCount = totalRetCount;
    Run_Paused           = false;
    g_DebugStepType      = _stepType;
}

// ============================================================================
// Debug_DeleteALLBreakPoints (0x0069c940)
// ============================================================================

void Debug_DeleteALLBreakPoints()
{
    VM::ResetBreakpoints();
}

// ============================================================================
// DebuggerSetConnected / DebuggerIsConnected (0x0069c950 / 0x0069c9b0)
// ============================================================================

void DebuggerSetConnected(bool bConnected)
{
    s_bConnected = bConnected;
    if (bConnected)
    {
        dbg_csol.Output("Debugger connected\n");
    }
    else
    {
        dbg_csol.Output("Debugger disconnected\n");
        g_bRoomSpeedSync = true;
        g_Profiler.Enable(false);
    }
}

bool DebuggerIsConnected()
{
    return s_bConnected;
}

// ============================================================================
// DebuggerMessageLoop / DebuggerMessageLoopTick (0x0069c9c0 / 0x0069ca40)
// ============================================================================

int DebuggerMessageLoop()
{
    g_DoSingleStep = false;
    Run_Paused     = true;

    while (true)
    {
        g_DbgLastTickTime = (uint64)Timing_Time();
        ProcessMessages();
        g_pServer->Process();

        if (g_DebugStepType >= 0)
        {
            return 1;
        }
        if (!Run_Paused || Run_Exit)
        {
            return 0;
        }
    }
}

void DebuggerMessageLoopTick()
{
    if (g_pServer != NULL && g_pServer->m_Debugger)
    {
        ProcessMessages();
        g_pServer->Process();
    }
}

// ============================================================================
// Background message loop thread (0x0069cb50 / 0x0069ca70 / 0x0069cbb0)
// ============================================================================

static void* thread_tick_func(void* pArg)
{
    CThread* pThread = (CThread*)pArg;
    while (true)
    {
        g_pServer->Process();
        if (pThread->TerminateRequested())
        {
            break;
        }
        CThread::Sleep(16);
    }
    return NULL;
}

void DebuggerRunBackgroundMessageLoop()
{
    g_Profiler.Pause(true);
    if (s_pThread == NULL)
    {
        g_DoSingleStep = false;
        s_pThread = new CThread();
        s_pThread->Start(thread_tick_func, NULL);
    }
}

void DebuggerStopBackgroundMessageLoop()
{
    g_Profiler.Pause(false);
    if (s_pThread != NULL)
    {
        s_pThread->RequestTerminate();
        s_pThread->WaitForExit();
        delete s_pThread;
        s_pThread = NULL;
    }
}

// ============================================================================
// UDP debugger discovery socket (0x0069cc50 / 0x0069cce0 / 0x0069cd30)
// ============================================================================

void DebuggerCreateIPSocket()
{
    if (g_pszDebuggerIP != NULL)
    {
        dbg_csol.Output("DebuggerCreateIPSocket\n");
        RValue Result;
        RValue arg;
        arg.kind = VALUE_REAL;
        arg.val  = 1.0; // eSocketType_udp
        F_NETWORK_Create_Socket(Result, NULL, NULL, 1, &arg);
        g_IPSocket = (int)Result.val;
        g_bDoPing  = (g_IPSocket >= 0);
    }
}

void DebuggerDestroyIPSocket()
{
    if (g_IPSocket >= 0)
    {
        dbg_csol.Output("DebuggerDestroyIPSocket %d\n", g_IPSocket);
        FreeSocket(g_IPSocket);
        g_IPSocket = -1;
    }
    g_bDoPing = false;
}

void DebuggerPingIP()
{
    int64 now = Timing_Time();
    if (now > g_lastPingTime + 500000)
    {
        g_lastPingTime = now;
        dbg_csol.Output("PingIP %s Port:%d\n", g_pszDebuggerIP, g_DebuggerIPPort);
        if ((unsigned int)g_IPSocket < (unsigned int)MAX_SOCKETS && g_SocketPool[g_IPSocket].m_InUse)
        {
            int sent = g_SocketPool[g_IPSocket].m_pSocket->SendUDPPacket(
                g_pszDebuggerIP,
                g_DebuggerIPPort,
                (uint8*)"GMS:Ping",
                8,
                true);
            dbg_csol.Output("---sent= %d\n", sent);
        }
    }
}

// ============================================================================
// TickDebugger (0x0069ce10)
// ============================================================================

void TickDebugger()
{
    if (g_pServer == NULL)
    {
        return;
    }

    g_DbgLastTickTime = (uint64)Timing_Time();
    VM::ClearBreakpointsFromMemory();
    g_pServer->Process();
    VM::WriteBreakpointsToMemory();

    if (g_bWaitForDebuggerConnect && !Run_Paused)
    {
        g_bWaitForDebuggerConnect = false;
        if (!g_fJSGarbageCollection)
        {
            StartRoom(Room_First(), true);
        }
        Run_Paused = false;
    }

    if (g_bDoPing)
    {
        DebuggerPingIP();
    }

    if (!Run_Paused)
    {
        if (g_isZeus)
        {
            if (s_pFPSBuffer == NULL)
            {
                s_FPSBufferSize = 1;
                s_pFPSBuffer = (float*)MemoryManager::Alloc(
                    0x200u,
                    "Files/Debug/Debug_NetworkInterface.cpp",
                    1740,
                    true);
                s_fpsCount = 0;
            }
            if (s_fpsCount < ((int)s_FPSBufferSize << 7))
            {
                s_pFPSBuffer[s_fpsCount++] = g_curRoomFPS;
            }
        }
        else
        {
            s_fpsSum += g_curRoomFPS;
            ++s_fpsCount;
        }
    }

    if (!s_bConnected && g_bKillDebugServer)
    {
        dbg_csol.Output("Killing debug server\n");
        g_bKillDebugServer = false;
        delete g_pServer;
        g_pServer = NULL;
    }
}
