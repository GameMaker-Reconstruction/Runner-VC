#ifndef __PROFILER_H__
#define __PROFILER_H__

// ============================================================================
// Files/Debug/Profiler.h
// Hierarchical call-tree profiler (CProfiler, CNodeArray, SCallNode,
// SStackNode) used for live debugger profiling and periodic profile dumps.
// ============================================================================

#include <stddef.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"

#include "Files/Physics/PhysicsContactStack.h"

// Engine profile tags (shared with Files/Debug/Debug_Profile.h; defined here
// without pulling Graphics_Perf.h so files that include Profiler.h standalone
// such as Sprite_Class.cpp and GameMaker.cpp remain self-contained).
#ifndef __YY_EPROFILETAG_DEFINED__
#define __YY_EPROFILETAG_DEFINED__
enum eProfileTag
{
    ePRF_HandleCollision          = 0,
    ePRF_Collision_Instance       = 1,
    ePRF_Compute_BoundingBox      = 2,
    ePRF_PreciseCollision         = 3,
    ePRF_HandleStep               = 4,
    ePRF_HandleInstanceMovement   = 5,
    ePRF_PhysicsWorldUpdate       = 6,
    ePRF_UpdateActiveLists        = 7,
    ePRF_HandleAlarm              = 8,
    ePRF_HandleMouse              = 9,
    ePRF_HandleOther              = 10,
    ePRF_ParticleSystem_UpdateAll = 11,
    ePRF_DrawRoom                 = 12,
    ePRF_DrawTheRoom              = 13,
    ePRF_GraphicsFlush            = 14,
    ePRF_SpriteDraw               = 15,
    ePRF_SpriteDrawSimple         = 16,
    ePRF_SoundTick                = 17,
    ePRF_ProcessMessages          = 18,
    ePRF_Mainloop_Process         = 19,
    ePRF_RoomSpeedSync            = 20,
    ePRF_DoAStep                  = 21,
    ePRF_RoundTrip                = 22,
    ePRF_ProfileCode              = 23,
    ePRF_TickDebugger             = 24,
    ePRF_Start_Frame              = 25,
    ePRF_Finish_Frame             = 26,
    ePRF_TagCount                 = 27,
};
YY_LAYOUT_ASSERT(sizeof(eProfileTag) == 4, "eProfileTag size mismatch");
#endif // __YY_EPROFILETAG_DEFINED__


class Buffer_Standard;

// ============================================================================
// SStackNode (Files/Debug/Profiler.h:14, sizeof == 20 / 0x14)
// ============================================================================

struct SStackNode
{
    /* +0x0000 */ int    type;
    /* +0x0004 */ int    id;
    /* +0x0008 */ int    nodeIndex;
    /* +0x000c */ uint64 startTime;

    SStackNode(int _type, int _id, int _nodeIndex)
        : type(_type)
        , id(_id)
        , nodeIndex(_nodeIndex)
        , startTime(0)
    {
    }
};

YY_LAYOUT_ASSERT(sizeof(SStackNode) == 20,                      "SStackNode size mismatch");
YY_LAYOUT_ASSERT(offsetof(SStackNode, type)      == 0x00,       "SStackNode::type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SStackNode, id)        == 0x04,       "SStackNode::id offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SStackNode, nodeIndex) == 0x08,       "SStackNode::nodeIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SStackNode, startTime) == 0x0c,       "SStackNode::startTime offset mismatch");
YY_LAYOUT_ASSERT(sizeof(CopyStack<SStackNode>)   == 12,         "CopyStack<SStackNode> size mismatch");

// ============================================================================
// SCallNode (Files/Debug/Profiler.h:41, sizeof == 32 / 0x20)
// ============================================================================

struct SCallNode
{
    /* +0x0000 */ uint32 id : 28;
    /* +0x0000 */ uint32 type : 4;
    /* +0x0004 */ uint64 callCount;
    /* +0x000c */ uint64 totalTime;
    /* +0x0014 */ int    iFirstChild;
    /* +0x0018 */ int    iNext;
    /* +0x001c */ uint32 frameTime;

    SCallNode(int _type, int _id)
    {
        id          = (uint32)_id;
        type        = (uint32)_type;
        callCount   = 0;
        totalTime   = 0;
        iFirstChild = -1;
        iNext       = -1;
        frameTime   = 0;
    }
};

YY_LAYOUT_ASSERT(sizeof(SCallNode) == 32,                       "SCallNode size mismatch");
YY_LAYOUT_ASSERT(offsetof(SCallNode, callCount)   == 0x04,      "SCallNode::callCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SCallNode, totalTime)   == 0x0c,      "SCallNode::totalTime offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SCallNode, iFirstChild) == 0x14,      "SCallNode::iFirstChild offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SCallNode, iNext)       == 0x18,      "SCallNode::iNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SCallNode, frameTime)   == 0x1c,      "SCallNode::frameTime offset mismatch");

// ============================================================================
// CNodeArray (Files/Debug/Profiler.h:68, sizeof == 12 / 0x0c)
// ============================================================================

class CNodeArray
{
public:
    /* +0x0000 */ int        mSize;
    /* +0x0004 */ int        mCount;
    /* +0x0008 */ SCallNode* mpArray;

    int Length() const
    {
        return mCount;
    }

    CNodeArray(int _initSize)
    {
        mSize   = _initSize;
        mCount  = 0;
        mpArray = (SCallNode*)MemoryManager::Alloc(sizeof(SCallNode) * _initSize, "Files/Debug/Profiler.h", 80, true);
    }

    ~CNodeArray()
    {
        MemoryManager::Free(mpArray);
    }

    SCallNode* Get(int _index)
    {
        return &mpArray[_index];
    }

    int Add(SCallNode& _node)
    {
        if (mCount >= mSize - 1)
        {
            mSize *= 2;
            mpArray = (SCallNode*)MemoryManager::ReAlloc(mpArray, sizeof(SCallNode) * mSize, "Files/Debug/Profiler.h", 102, false);
        }
        mpArray[mCount] = _node;
        ++mCount;
        return mCount - 1;
    }

    int IndexOf(SCallNode* _pNode)
    {
        return (int)(_pNode - mpArray);
    }

    void Reset()
    {
        mCount = 0;
    }
};

YY_LAYOUT_ASSERT(sizeof(CNodeArray) == 12,                      "CNodeArray size mismatch");
YY_LAYOUT_ASSERT(offsetof(CNodeArray, mSize)   == 0x00,         "CNodeArray::mSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNodeArray, mCount)  == 0x04,         "CNodeArray::mCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNodeArray, mpArray) == 0x08,         "CNodeArray::mpArray offset mismatch");

// ============================================================================
// CProfiler (Files/Debug/Profiler.h:132, sizeof == 124 / 0x7c)
// ============================================================================

class CProfiler
{
public:
    struct ScopeBlock
    {
        ScopeBlock(uint32 _tag);
        ~ScopeBlock();
    };

    CProfiler();

    void Init(const char* pszDumpFile, int dumpInterval);
    void Clean();
    void BeginFrame();
    void EndFrame();
    void BeginStep();
    void EndStep();
    void Push(int _type, int _id);
    void Pop();
    void WriteProfileData(Buffer_Standard* _pBuffer);
    void ResetData();
    void Pause(bool bPaused);
    void Enable(bool bEnable);
    void ProfileDump();
    void AddNodeDirect(int _type, int _id, uint32 _time);

    /* +0x0000 */ uint64                 m_profileCodeTime;

private:
    /* +0x0008 */ CopyStack<SStackNode>* m_pCallStack;
    /* +0x000c */ CNodeArray*            m_pNodeArray;

    int  FindOrCreateNode(int _type, int _id);
    void DumpProfileData();

    /* +0x0010 */ bool                   m_bInitialised;
    /* +0x0011 */ bool                   m_bEnabled;
    /* +0x0012 */ bool                   m_bPaused;
    /* +0x0013 */ bool                   m_bInFrame;
    /* +0x0014 */ bool                   m_bLogGraphData;
    /* +0x0015 */ bool                   m_bFileDump;
    /* +0x0018 */ const char*            m_pszDumpFile;
    /* +0x001c */ uint64                 m_lastDumpTime;
    /* +0x0024 */ const char**           m_pszCodeNames;
    /* +0x0028 */ int                    m_dumpInterval;
    /* +0x002c */ int                    m_FrameCount;
    /* +0x0030 */ int                    m_funcCount;
    /* +0x0034 */ int                    m_scriptCount;
    /* +0x0038 */ int                    m_maxRootNodes;
    /* +0x003c */ uint64                 m_frameStartTime;
    /* +0x0044 */ uint64                 m_frameTotalTime;
    /* +0x004c */ uint64                 m_roundTripTotalTime;
    /* +0x0054 */ uint64                 m_stepStartTime;
    /* +0x005c */ uint64                 m_stepTotalTime;
    /* +0x0064 */ uint64                 m_stepTime;
    /* +0x006c */ int                    m_iCurrNode;
    /* +0x0070 */ uint32*                m_pGraphDataBuffer;
    /* +0x0074 */ int                    m_graphBufferSize;
    /* +0x0078 */ int                    m_graphBufferOffset;

    friend struct _CProfilerLayoutCheck;
};

struct _CProfilerLayoutCheck
{
    YY_LAYOUT_ASSERT(sizeof(CProfiler) == 124,                                   "CProfiler size mismatch");
    YY_LAYOUT_ASSERT(sizeof(CProfiler::ScopeBlock) == 1,                         "CProfiler::ScopeBlock size mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_profileCodeTime)    == 0x00,          "CProfiler::m_profileCodeTime offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_pCallStack)         == 0x08,          "CProfiler::m_pCallStack offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_pNodeArray)         == 0x0c,          "CProfiler::m_pNodeArray offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_bInitialised)       == 0x10,          "CProfiler::m_bInitialised offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_bEnabled)           == 0x11,          "CProfiler::m_bEnabled offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_bPaused)            == 0x12,          "CProfiler::m_bPaused offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_bInFrame)           == 0x13,          "CProfiler::m_bInFrame offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_bLogGraphData)      == 0x14,          "CProfiler::m_bLogGraphData offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_bFileDump)          == 0x15,          "CProfiler::m_bFileDump offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_pszDumpFile)        == 0x18,          "CProfiler::m_pszDumpFile offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_lastDumpTime)       == 0x1c,          "CProfiler::m_lastDumpTime offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_pszCodeNames)       == 0x24,          "CProfiler::m_pszCodeNames offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_dumpInterval)       == 0x28,          "CProfiler::m_dumpInterval offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_FrameCount)         == 0x2c,          "CProfiler::m_FrameCount offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_funcCount)          == 0x30,          "CProfiler::m_funcCount offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_scriptCount)        == 0x34,          "CProfiler::m_scriptCount offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_maxRootNodes)       == 0x38,          "CProfiler::m_maxRootNodes offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_frameStartTime)     == 0x3c,          "CProfiler::m_frameStartTime offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_frameTotalTime)     == 0x44,          "CProfiler::m_frameTotalTime offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_roundTripTotalTime) == 0x4c,          "CProfiler::m_roundTripTotalTime offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_stepStartTime)      == 0x54,          "CProfiler::m_stepStartTime offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_stepTotalTime)      == 0x5c,          "CProfiler::m_stepTotalTime offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_stepTime)           == 0x64,          "CProfiler::m_stepTime offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_iCurrNode)          == 0x6c,          "CProfiler::m_iCurrNode offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_pGraphDataBuffer)   == 0x70,          "CProfiler::m_pGraphDataBuffer offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_graphBufferSize)    == 0x74,          "CProfiler::m_graphBufferSize offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CProfiler, m_graphBufferOffset)  == 0x78,          "CProfiler::m_graphBufferOffset offset mismatch");
};

// Global profiler instance and enable flag (owned by Files/Debug/Profiler.cpp)
extern CProfiler g_Profiler;
extern bool      g_bProfile;

inline CProfiler::ScopeBlock::ScopeBlock(uint32 _tag)
{
    if (g_bProfile)
    {
        g_Profiler.Push(6, (int)_tag);
    }
}

inline CProfiler::ScopeBlock::~ScopeBlock()
{
    if (g_bProfile)
    {
        g_Profiler.Pop();
    }
}

// Compatibility RAII helper used by Sprite_Class.cpp
struct CProfilerScopeBlock
{
    CProfilerScopeBlock(int _type, int _id)
    {
        if (g_bProfile)
        {
            g_Profiler.Push(_type, _id);
        }
    }

    ~CProfilerScopeBlock()
    {
        if (g_bProfile)
        {
            g_Profiler.Pop();
        }
    }
};

#endif // __PROFILER_H__
