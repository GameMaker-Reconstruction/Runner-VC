// ============================================================================
// Files/Debug/Profiler.cpp
// ============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Base/Utils.h"
#include "Files/Support/Support_File.h"
#include "Files/Buffer/Buffer_Standard.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/IO/LoadSave.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Debug/Debug_Profile.h"
#include "Files/Debug/Profiler.h"

// External engine symbols referenced by CProfiler
extern "C" int64 Timing_Time();
extern double    YoYo_GetPlatform_DoWork();

extern bool      g_isZeus;
extern uint64    g_ProfileCodeTime;
extern char*     g_pGameName;

// ============================================================================
// Global profiler state (Files/Debug/Profiler.cpp:27-28)
// ============================================================================

CProfiler g_Profiler;
bool      g_bProfile = false;

static FILE* s_pDumpFile = NULL;

// ============================================================================
// Engine tag and platform display tables (Files/Debug/Profiler.cpp:562, 597)
// ============================================================================

static const char* pszEngineTagNames[ePRF_TagCount] = {
    "HandleCollision",
    "Collision_Instance",
    "Compute_BoundingBox",
    "PreciseCollision",
    "HandleStep",
    "HandleInstanceMovement",
    "PhysicsWorldUpdate",
    "UpdateActiveLists",
    "HandleAlarm",
    "HandleMouse",
    "HandleOther",
    "ParticleSystem_UpdateAll",
    "DrawRoom",
    "DrawTheRoom",
    "GraphicsFlush",
    "SpriteDraw",
    "SpriteDrawSimple",
    "SoundTick",
    "ProcessMessages",
    "Mainloop_Process",
    "RoomSpeedSync",
    "DoAStep",
    "RoundTrip",
    "ProfileCode",
    "TickDebugger",
    "Start_Frame",
    "End_Frame",
};

static const char* pszPlatformNames[19] = {
    "Win32",
    "MacOSX",
    "PSP",
    "iOS",
    "Android",
    "Symbian",
    "Linux",
    "WindowsPhone",
    "Tizen",
    "Windows8Native",
    "WiiU",
    "3DS",
    "PSVita",
    "BB10",
    "PS4",
    "XboxOne",
    "PS3",
    "Xbox360",
    "Windows UWP",
};

// ============================================================================
// Internal dump node struct used by CProfiler::DumpProfileData & cmpDumpNode
// (sizeof == 20 / 0x14)
// ============================================================================

struct SDumpNode
{
    /* +0x0000 */ uint32 id : 28;
    /* +0x0000 */ uint32 type : 4;
    /* +0x0004 */ uint64 callCount;
    /* +0x000c */ uint64 totalTime;
};

YY_LAYOUT_ASSERT(sizeof(SDumpNode) == 20, "SDumpNode size mismatch");
YY_LAYOUT_ASSERT(offsetof(SDumpNode, callCount) == 4, "SDumpNode::callCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SDumpNode, totalTime) == 12, "SDumpNode::totalTime offset mismatch");

// ----------------------------------------------------------------------------
// WriteLine (0x00698fd0, file-local helper)
// ----------------------------------------------------------------------------
static void WriteLine(const char* format, ...)
{
    char ptr[1024];
    va_list args;

    va_start(args, format);
    vsnprintf(ptr, sizeof(ptr) - 2, format, args);
    va_end(args);

    size_t len = strlen(ptr);
    ptr[len]     = '\n';
    ptr[len + 1] = '\0';
    fwrite(ptr, 1, len + 1, s_pDumpFile);
}

// ----------------------------------------------------------------------------
// cmpDumpNode (0x00698f80, qsort comparator: descending by totalTime)
// ----------------------------------------------------------------------------
int cmpDumpNode(const void* _pA, const void* _pB)
{
    const SDumpNode* pA = (const SDumpNode*)_pA;
    const SDumpNode* pB = (const SDumpNode*)_pB;

    if (pA->totalTime < pB->totalTime)
    {
        return 1;
    }
    if (pA->totalTime > pB->totalTime)
    {
        return -1;
    }
    return 0;
}

// ----------------------------------------------------------------------------
// CProfiler::CProfiler (0x00697a20)
// ----------------------------------------------------------------------------
CProfiler::CProfiler()
{
    m_bInitialised = false;
}

// ----------------------------------------------------------------------------
// CProfiler::Init (0x00697a30)
// ----------------------------------------------------------------------------
void CProfiler::Init(const char* pszDumpFile, int dumpInterval)
{
    m_bInitialised = true;
    m_bEnabled     = false;
    m_bPaused      = false;
    m_bInFrame     = false;
    m_bFileDump    = (pszDumpFile != NULL);
    m_bLogGraphData = (pszDumpFile == NULL) && !g_isZeus;

    m_lastDumpTime   = 0;
    m_pszDumpFile    = NULL;
    m_pszCodeNames   = NULL;
    m_dumpInterval   = dumpInterval;
    m_FrameCount     = 0;
    m_frameStartTime = 0;
    m_frameTotalTime = 0;
    m_stepStartTime  = 0;
    m_stepTotalTime  = 0;

    m_pCallStack  = new CopyStack<SStackNode>();
    m_funcCount   = the_numb;
    m_scriptCount = g_TotalCodeBlocks;

    m_pNodeArray = new CNodeArray(128);
    g_bProfile   = false;

    SCallNode rootNode(0, 0);
    m_iCurrNode = m_pNodeArray->Add(rootNode);

    if (m_bLogGraphData)
    {
        m_graphBufferSize   = 0x8000;
        m_graphBufferOffset = 0;
        m_pGraphDataBuffer  = (uint32*)MemoryManager::Alloc(0x20000, "Files/Debug/Profiler.cpp", 76, false);
    }
    else
    {
        m_pGraphDataBuffer = NULL;
        m_graphBufferSize  = 0;
    }

    if (m_bFileDump)
    {
        m_bEnabled = true;
        if (*ExtractFilePath(pszDumpFile) != '\0')
        {
            m_pszDumpFile = YYStrDup(pszDumpFile);
        }
        else
        {
            char fullPath[1024];
            LoadSave::_GetSaveFileName(fullPath, sizeof(fullPath), pszDumpFile);
            m_pszDumpFile = YYStrDup(fullPath);
        }
    }
}

// ----------------------------------------------------------------------------
// CProfiler::Clean (0x00698270)
// ----------------------------------------------------------------------------
void CProfiler::Clean()
{
    if (m_bInitialised)
    {
        m_bInitialised = false;
        m_bEnabled     = false;

        if (m_pCallStack != NULL)
        {
            delete m_pCallStack;
            m_pCallStack = NULL;
        }

        if (m_pNodeArray != NULL)
        {
            delete m_pNodeArray;
            m_pNodeArray = NULL;
        }

        MemoryManager::Free(m_pGraphDataBuffer);
        m_pGraphDataBuffer = NULL;

        MemoryManager::Free(m_pszCodeNames);
        m_pszCodeNames = NULL;

        MemoryManager::Free(m_pszDumpFile);
        m_pszDumpFile = NULL;
    }
}

// ----------------------------------------------------------------------------
// CProfiler::BeginFrame (0x00698740)
// ----------------------------------------------------------------------------
void CProfiler::BeginFrame()
{
    if (!m_bEnabled)
    {
        g_bProfile       = false;
        m_frameStartTime = 0;
        return;
    }

    g_bProfile = !m_bPaused;
    if (m_bPaused)
    {
        m_frameStartTime = 0;
        return;
    }

    m_bInFrame        = true;
    g_ProfileCodeTime = m_profileCodeTime;
    m_profileCodeTime = 0;

    m_pCallStack->Clear();
    m_iCurrNode = 0;

    uint64 now = (uint64)Timing_Time();
    if (m_frameStartTime != 0)
    {
        m_roundTripTotalTime += (now - m_frameStartTime);
    }
    m_frameStartTime = now;
}

// ----------------------------------------------------------------------------
// CProfiler::EndFrame (0x006987e0)
// ----------------------------------------------------------------------------
void CProfiler::EndFrame()
{
    m_bInFrame = false;

    if (!g_bProfile)
    {
        return;
    }

    ++m_FrameCount;

    uint64 now       = (uint64)Timing_Time();
    uint64 frameTime = now - m_frameStartTime - m_profileCodeTime;
    m_frameTotalTime += frameTime;

    if (m_bLogGraphData)
    {
        int nodeCount = m_pNodeArray->Length();
        if (m_graphBufferOffset + (nodeCount * 3) + 3 > m_graphBufferSize)
        {
            m_graphBufferSize *= 2;
            m_pGraphDataBuffer = (uint32*)MemoryManager::ReAlloc(
                m_pGraphDataBuffer,
                (uint32)(sizeof(uint32) * m_graphBufferSize),
                "Files/Debug/Profiler.cpp",
                237,
                false);
        }

        m_pGraphDataBuffer[m_graphBufferOffset++] = (uint32)frameTime;
        m_pGraphDataBuffer[m_graphBufferOffset++] = (uint32)m_stepTime;
        m_pGraphDataBuffer[m_graphBufferOffset++] = (uint32)nodeCount;

        if (nodeCount > 1)
        {
            for (int i = 0; i < nodeCount; ++i)
            {
                SCallNode* pNode = m_pNodeArray->Get(i);
                uint32 ft        = pNode->frameTime;
                uint32 encodedId = pNode->id + (100000U * pNode->type);
                pNode->frameTime = 0;

                m_pGraphDataBuffer[m_graphBufferOffset++] = encodedId;
                m_pGraphDataBuffer[m_graphBufferOffset++] = ft;
                uint32 links = ((uint32)(uint16)pNode->iFirstChild) | (((uint32)pNode->iNext) << 16);
                m_pGraphDataBuffer[m_graphBufferOffset++] = links;
            }
        }
    }

    if (m_bFileDump && (m_dumpInterval > 0))
    {
        if (m_lastDumpTime == 0)
        {
            m_lastDumpTime = now;
        }
        if ((int64)(now - m_lastDumpTime) > (int64)(m_dumpInterval * 1000000))
        {
            DumpProfileData();
            m_lastDumpTime = now;
        }
    }
}

// ----------------------------------------------------------------------------
// CProfiler::BeginStep (0x00698320)
// ----------------------------------------------------------------------------
void CProfiler::BeginStep()
{
    m_stepStartTime = (uint64)Timing_Time() - m_profileCodeTime;
    m_stepTime      = 0;
    Push(6, ePRF_DoAStep);
}

// ----------------------------------------------------------------------------
// CProfiler::EndStep (0x00698470)
// ----------------------------------------------------------------------------
void CProfiler::EndStep()
{
    Pop();
    m_stepTime = ((uint64)Timing_Time() - m_profileCodeTime) - m_stepStartTime;
    m_stepTotalTime += m_stepTime;
}

// ----------------------------------------------------------------------------
// CProfiler::Push (0x00698370)
// ----------------------------------------------------------------------------
void CProfiler::Push(int _type, int _id)
{
    uint64 tStart = (uint64)Timing_Time();

    int nodeIdx = FindOrCreateNode(_type, _id);
    m_iCurrNode = nodeIdx;

    SStackNode stackNode(_type, _id, nodeIdx);
    m_pCallStack->Push(&stackNode);

    SStackNode* pTop = m_pCallStack->GetTop();
    uint64 tEnd      = (uint64)Timing_Time();
    m_profileCodeTime += (tEnd - tStart);
    pTop->startTime = tEnd - m_profileCodeTime;
}

// ----------------------------------------------------------------------------
// CProfiler::Pop (0x00698520)
// ----------------------------------------------------------------------------
void CProfiler::Pop()
{
    uint32 now         = (uint32)((uint64)Timing_Time() - m_profileCodeTime);
    SStackNode* pFrame = m_pCallStack->Pop();
    uint32 elapsed     = now - (uint32)pFrame->startTime;

    SCallNode* pNode = m_pNodeArray->Get(pFrame->nodeIndex);
    pNode->callCount += 1;
    pNode->totalTime += elapsed;
    pNode->frameTime += elapsed;

    SStackNode* pParent = m_pCallStack->GetTop();
    if (pParent != NULL)
    {
        m_iCurrNode = pParent->nodeIndex;
    }
    else
    {
        m_iCurrNode = 0;
    }
}

// ----------------------------------------------------------------------------
// CProfiler::FindOrCreateNode (0x00698610)
// ----------------------------------------------------------------------------
int CProfiler::FindOrCreateNode(int _type, int _id)
{
    SCallNode* pCurr = m_pNodeArray->Get(m_iCurrNode);
    int childIdx     = pCurr->iFirstChild;
    int lastIdx      = -1;

    while (childIdx != -1)
    {
        SCallNode* pChild = m_pNodeArray->Get(childIdx);
        if (((int)pChild->id == _id) && ((int)pChild->type == _type))
        {
            return childIdx;
        }
        lastIdx  = childIdx;
        childIdx = pChild->iNext;
    }

    SCallNode newNode(_type, _id);
    int newIdx = m_pNodeArray->Add(newNode);

    pCurr = m_pNodeArray->Get(m_iCurrNode);
    if (pCurr->iFirstChild < 0)
    {
        pCurr->iFirstChild = newIdx;
    }
    else
    {
        m_pNodeArray->Get(lastIdx)->iNext = newIdx;
    }

    return newIdx;
}

// ----------------------------------------------------------------------------
// CProfiler::AddNodeDirect (0x006985a0)
// ----------------------------------------------------------------------------
void CProfiler::AddNodeDirect(int _type, int _id, uint32 _time)
{
    if (g_bProfile)
    {
        int nodeIdx      = FindOrCreateNode(_type, _id);
        SCallNode* pNode = m_pNodeArray->Get(nodeIdx);
        pNode->callCount += 1;
        pNode->totalTime += _time;
        pNode->frameTime += _time;
    }
}

// ----------------------------------------------------------------------------
// CProfiler::ResetData (0x006989d0)
// ----------------------------------------------------------------------------
void CProfiler::ResetData()
{
    m_FrameCount         = 0;
    m_stepTotalTime      = 0;
    m_frameTotalTime     = 0;
    m_roundTripTotalTime = 0;

    m_pCallStack->Clear();
    m_pNodeArray->Reset();

    SCallNode rootNode(0, 0);
    m_iCurrNode = m_pNodeArray->Add(rootNode);
}

// ----------------------------------------------------------------------------
// CProfiler::Pause (0x00698990)
// ----------------------------------------------------------------------------
void CProfiler::Pause(bool bPaused)
{
    m_bPaused = bPaused;
    if (bPaused)
    {
        g_bProfile = false;
    }
}

// ----------------------------------------------------------------------------
// CProfiler::Enable (0x006989b0)
// ----------------------------------------------------------------------------
void CProfiler::Enable(bool bEnable)
{
    m_bEnabled = bEnable;
    if (!bEnable)
    {
        g_bProfile = false;
    }
}

// ----------------------------------------------------------------------------
// CProfiler::ProfileDump (0x00697c70)
// ----------------------------------------------------------------------------
void CProfiler::ProfileDump()
{
    if (m_bInitialised && m_bFileDump && (m_pszDumpFile != NULL))
    {
        DumpProfileData();
    }
}

// ----------------------------------------------------------------------------
// CProfiler::WriteProfileData (0x00698ac0)
// ----------------------------------------------------------------------------
void CProfiler::WriteProfileData(Buffer_Standard* _pBuffer)
{
    if (m_bInFrame || (m_FrameCount == 0))
    {
        _pBuffer->Write((int32)0);
        return;
    }

    _pBuffer->Write((int32)m_FrameCount);
    _pBuffer->Write((float)((double)m_frameTotalTime / 1000.0));
    _pBuffer->Write((float)((double)m_stepTotalTime / 1000.0));
    _pBuffer->Write((float)((double)m_roundTripTotalTime / 1000.0));

    int nodeCount = m_pNodeArray->Length();
    _pBuffer->Write((int32)nodeCount);

    if (nodeCount > 1)
    {
        for (int i = 0; i < nodeCount; ++i)
        {
            SCallNode* pNode = m_pNodeArray->Get(i);
            uint32 encodedId = pNode->id + (100000U * pNode->type);
            _pBuffer->Write(encodedId);
            _pBuffer->Write((uint32)pNode->callCount);
            _pBuffer->Write((uint32)pNode->totalTime);
            _pBuffer->Write((int32)pNode->iFirstChild);
            _pBuffer->Write((int32)pNode->iNext);
        }
    }

    if (m_bLogGraphData)
    {
        _pBuffer->Write((uint32)1);
        int destOffset = _pBuffer->Tell();
        int copied     = IBuffer::CopyMemoryToBuffer(
            _pBuffer,
            (unsigned char*)m_pGraphDataBuffer,
            m_graphBufferOffset * (int)sizeof(uint32),
            0,
            -1,
            destOffset,
            true,
            false,
            false);
        _pBuffer->Seek(eBuffer_Start, destOffset + copied);
        m_graphBufferOffset = 0;
    }
    else
    {
        _pBuffer->Write((uint32)0);
    }

    _pBuffer->Seek(eBuffer_Start, _pBuffer->Tell());
    ResetData();
}

// ----------------------------------------------------------------------------
// CProfiler::DumpProfileData (0x00697c90)
// ----------------------------------------------------------------------------
void CProfiler::DumpProfileData()
{
    FILE* pFile = fopen(m_pszDumpFile, "w");
    dbg_csol.Output("Dumping profile data to %s\n", m_pszDumpFile);

    if (pFile == NULL)
    {
        dbg_csol.Output("...FAILED to open file\n");
        return;
    }

    s_pDumpFile = pFile;

    if (m_pszCodeNames == NULL)
    {
        m_pszCodeNames = (const char**)MemoryManager::Alloc(
            sizeof(const char*) * g_TotalCodeBlocks,
            "Files/Debug/Profiler.cpp",
            635,
            true);

        CCode* pCode = g_pFirstCode;
        while (pCode != NULL)
        {
            if ((pCode->i_CodeIndex >= 0) && (pCode->i_CodeIndex < g_TotalCodeBlocks))
            {
                m_pszCodeNames[pCode->i_CodeIndex] = pCode->i_pName;
            }
            pCode = pCode->m_pNext;
        }
    }

    int nodeCount         = m_pNodeArray->Length();
    SDumpNode* pDumpNodes = (SDumpNode*)MemoryManager::Alloc(
        sizeof(SDumpNode) * nodeCount,
        "Files/Debug/Profiler.cpp",
        656,
        true);

    int dumpCount = 0;
    for (int i = 1; i < nodeCount; ++i)
    {
        SCallNode* pSrc = m_pNodeArray->Get(i);
        bool bFound     = false;

        for (int j = 0; j < dumpCount; ++j)
        {
            if ((pDumpNodes[j].id == pSrc->id) && (pDumpNodes[j].type == pSrc->type))
            {
                pDumpNodes[j].callCount += pSrc->callCount;
                pDumpNodes[j].totalTime += pSrc->totalTime;
                bFound = true;
                break;
            }
        }

        if (!bFound)
        {
            pDumpNodes[dumpCount].id        = pSrc->id;
            pDumpNodes[dumpCount].type      = pSrc->type;
            pDumpNodes[dumpCount].callCount = pSrc->callCount;
            pDumpNodes[dumpCount].totalTime = pSrc->totalTime;
            ++dumpCount;
        }
    }

    float frameTotalMs = (float)((double)m_frameTotalTime / 1000.0);
    float stepTotalMs  = (float)((double)m_stepTotalTime / 1000.0);
    float avgFrameMs   = frameTotalMs / (float)m_FrameCount;
    float avgStepMs    = stepTotalMs / (float)m_FrameCount;

    qsort(pDumpNodes, dumpCount, sizeof(SDumpNode), cmpDumpNode);

    uint32 platformIdx      = (uint32)YoYo_GetPlatform_DoWork();
    const char* pszPlatform = (platformIdx <= 18U) ? pszPlatformNames[platformIdx] : "?";

    WriteLine("%s (%s)\n", g_pGameName, pszPlatform);
    WriteLine("%-30s %d", "Frame Count:", m_FrameCount);
    WriteLine("%-30s %d", "Frame total ms:", (int)frameTotalMs);
    WriteLine("%-30s %.2f", "Average frame time(ms):", (double)avgFrameMs);
    WriteLine("%-30s %.2f", "Average step time(ms):", (double)avgStepMs);
    WriteLine("");
    WriteLine("%-50s %-12s %-12s %s", "CALL", "MS/FRAME", "MS/CALL", "CALLS/FRAME");

    char tagBuf[256];
    for (int i = 0; i < dumpCount; ++i)
    {
        const char* pszName = "<?>";
        int id              = (int)pDumpNodes[i].id;
        int type            = (int)pDumpNodes[i].type;

        if (type == 0)
        {
            if (id < the_numb)
            {
                pszName = the_functions[id].f_name;
            }
        }
        else if (type == 1)
        {
            if ((id < g_TotalCodeBlocks) && (m_pszCodeNames[id] != NULL))
            {
                pszName = m_pszCodeNames[id];
            }
        }
        else if (type == 6)
        {
            snprintf(tagBuf, sizeof(tagBuf), "[%s]", pszEngineTagNames[id]);
            pszName = tagBuf;
        }

        float msPerFrame    = (float)(((double)pDumpNodes[i].totalTime / (double)m_FrameCount) * 0.001f);
        float msPerCall     = (float)(((double)pDumpNodes[i].totalTime / (double)pDumpNodes[i].callCount) * 0.001f);
        float callsPerFrame = (float)((double)pDumpNodes[i].callCount / (double)m_FrameCount);

        WriteLine("%-50s %-12.3f %-12.3f %.3f", pszName, (double)msPerFrame, (double)msPerCall, (double)callsPerFrame);
    }

    fclose(pFile);
    MemoryManager::Free(pDumpNodes);
}
