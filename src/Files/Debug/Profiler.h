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
#endif // __YY_EPROFILETAG_DEFINED__

class Buffer_Standard;

// ============================================================================
// SStackNode (Files/Debug/Profiler.h:14, sizeof == 20 / 0x14)
// ============================================================================

struct SStackNode
{
    int    type;
    int    id;
    int    nodeIndex;
    uint64 startTime;

    SStackNode(int _type, int _id, int _nodeIndex)
        : type(_type)
        , id(_id)
        , nodeIndex(_nodeIndex)
        , startTime(0)
    {
    }
};

// ============================================================================
// SCallNode (Files/Debug/Profiler.h:41, sizeof == 32 / 0x20)
// ============================================================================

struct SCallNode
{
    uint32 id : 28;
    uint32 type : 4;
    uint64 callCount;
    uint64 totalTime;
    int    iFirstChild;
    int    iNext;
    uint32 frameTime;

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

// ============================================================================
// CNodeArray (Files/Debug/Profiler.h:68, sizeof == 12 / 0x0c)
// ============================================================================

class CNodeArray
{
public:
    int        mSize;
    int        mCount;
    SCallNode* mpArray;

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

    uint64                 m_profileCodeTime;

private:
    CopyStack<SStackNode>* m_pCallStack;
    CNodeArray*            m_pNodeArray;

    int  FindOrCreateNode(int _type, int _id);
    void DumpProfileData();

    bool                   m_bInitialised;
    bool                   m_bEnabled;
    bool                   m_bPaused;
    bool                   m_bInFrame;
    bool                   m_bLogGraphData;
    bool                   m_bFileDump;
    const char*            m_pszDumpFile;
    uint64                 m_lastDumpTime;
    const char**           m_pszCodeNames;
    int                    m_dumpInterval;
    int                    m_FrameCount;
    int                    m_funcCount;
    int                    m_scriptCount;
    int                    m_maxRootNodes;
    uint64                 m_frameStartTime;
    uint64                 m_frameTotalTime;
    uint64                 m_roundTripTotalTime;
    uint64                 m_stepStartTime;
    uint64                 m_stepTotalTime;
    uint64                 m_stepTime;
    int                    m_iCurrNode;
    uint32*                m_pGraphDataBuffer;
    int                    m_graphBufferSize;
    int                    m_graphBufferOffset;

    friend struct _CProfilerLayoutCheck;
};

struct _CProfilerLayoutCheck
{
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
