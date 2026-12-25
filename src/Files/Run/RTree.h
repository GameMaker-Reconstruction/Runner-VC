#ifndef __RTREE_H__
#define __RTREE_H__

// ============================================================================
// Files/Run/RTree.h
// 2D spatial R-Tree implementation (adapted by YoYo Games from Greg Douglas's
// public-domain RTree template) backed by a batched intrusive-freelist CPool.
// Used by Run_Handle_Collision and Run_Command for fast collision broadphase.
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"

#define RTREE_TEMPLATE template<class DATATYPE, class ELEMTYPE, class ELEMTYPEREAL, int TMAXNODES, int TMINNODES>
#define RTREE_QUAL RTree<DATATYPE, ELEMTYPE, ELEMTYPEREAL, TMAXNODES, TMINNODES>

#ifndef Min
template <typename T>
inline T RTreeMin(T a, T b) { return (a < b) ? a : b; }
#endif

#ifndef Max
template <typename T>
inline T RTreeMax(T a, T b) { return (a > b) ? a : b; }
#endif

// ============================================================================
// CPool<T> (Files/Run/RTree.h:49, sizeof == 20)
// Fixed-size batched slab allocator with intrusive single-linked freelist.
// ============================================================================

template <typename T>
struct CPool
{
    /* +0x0000 */ int m_batchsize;
    /* +0x0004 */ T** batches;
    /* +0x0008 */ int m_numBatches;
    /* +0x000c */ int m_batchUsed;
    /* +0x0010 */ T*  m_freelist;

    CPool(int _batchsize)
    {
        m_batchsize  = _batchsize;
        batches      = NULL;
        m_numBatches = 0;
        m_batchUsed  = 0;
        m_freelist   = NULL;
        AllocBatch();
    }

    ~CPool()
    {
        for (int i = 0; i < m_numBatches; ++i)
        {
            MemoryManager::Free(batches[i]);
        }
        MemoryManager::Free(batches);
    }

    void AllocBatch()
    {
        m_numBatches++;
        batches = (T**)MemoryManager::ReAlloc(batches, sizeof(T*) * m_numBatches);
        batches[m_numBatches - 1] = (T*)MemoryManager::Alloc(
            sizeof(T) * m_batchsize, __FILE__, __LINE__, true);
    }

    T* AllocSlot()
    {
        if (m_freelist != NULL)
        {
            T* pRet = m_freelist;
            m_freelist = *(T**)pRet;
            return pRet;
        }

        if (m_batchUsed >= m_batchsize)
        {
            m_batchUsed = 0;
            AllocBatch();
        }

        T* pRet = &batches[m_numBatches - 1][m_batchUsed];
        m_batchUsed++;
        return pRet;
    }

    void FreeSlot(T* _pNode)
    {
        *(T**)_pNode = m_freelist;
        m_freelist = _pNode;
    }
};

// ============================================================================
// RTree<DATATYPE, ELEMTYPE, ELEMTYPEREAL, TMAXNODES, TMINNODES>
// (Files/Run/RTree.h:136, sizeof == 24 for RTree<CInstance*, int, float, 6, 2>)
// ============================================================================

template <class DATATYPE, class ELEMTYPE,
          class ELEMTYPEREAL = ELEMTYPE, int TMAXNODES = 8, int TMINNODES = TMAXNODES / 2>
class RTree
{
public:
    struct Node; // Forward declaration for Iterator

    enum
    {
        MAXNODES = TMAXNODES,
        MINNODES = TMINNODES,
    };

    typedef bool (*t_resultCallback)(DATATYPE a_data, void* a_context);

public:
    RTree(int num_nodes = 1024);
    virtual ~RTree();

    /// Insert entry
    void Insert(const ELEMTYPE a_min[2], const ELEMTYPE a_max[2], const DATATYPE& a_dataId);

    /// Remove entry
    bool Remove(const ELEMTYPE a_min[2], const ELEMTYPE a_max[2], const DATATYPE& a_dataId, bool try_whole_tree_on_fail = false);
    bool Remove(const DATATYPE& a_dataId);

    /// Find all within search rectangle
    int Search(const ELEMTYPE a_min[2], const ELEMTYPE a_max[2], t_resultCallback a_resultCallback, void* a_context);

    /// Find all intersecting line segment
    int SearchLine(const int x1, const int y1, const int x2, const int y2, t_resultCallback a_resultCallback, void* a_context);

    /// Remove all entries from tree
    void RemoveAll();

    /// Return depth of the tree root
    int Depth() { return m_root->m_level; }

    /// Count the data elements in this container
    int Count();

    // ------------------------------------------------------------------------
    // Iterator
    // ------------------------------------------------------------------------
    class Iterator
    {
    private:
        enum { MAX_STACK = 32 };

        struct StackElement
        {
            Node* m_node;
            int   m_branchIndex;
        };

    public:
        Iterator() { Init(); }
        ~Iterator() {}

        bool IsNull()    { return (m_tos <= 0); }
        bool IsNotNull() { return (m_tos > 0); }

        DATATYPE& operator*()
        {
            StackElement& curTos = m_stack[m_tos - 1];
            return curTos.m_node->m_branch[curTos.m_branchIndex].m_data;
        }

        const DATATYPE& operator*() const
        {
            const StackElement& curTos = m_stack[m_tos - 1];
            return curTos.m_node->m_branch[curTos.m_branchIndex].m_data;
        }

        bool operator++() { return FindNextData(); }

        void GetBounds(ELEMTYPE a_min[2], ELEMTYPE a_max[2])
        {
            StackElement& curTos = m_stack[m_tos - 1];
            Branch& curBranch = curTos.m_node->m_branch[curTos.m_branchIndex];
            a_min[0] = curBranch.m_rect.m_min[0];
            a_max[0] = curBranch.m_rect.m_max[0];
            a_min[1] = curBranch.m_rect.m_min[1];
            a_max[1] = curBranch.m_rect.m_max[1];
        }

    private:
        void Init() { m_tos = 0; }

        bool FindNextData()
        {
            for (;;)
            {
                if (m_tos <= 0)
                {
                    return false;
                }
                StackElement curTos = Pop();

                if (curTos.m_node->IsLeaf())
                {
                    if (curTos.m_branchIndex + 1 < curTos.m_node->m_count)
                    {
                        Push(curTos.m_node, curTos.m_branchIndex + 1);
                        return true;
                    }
                }
                else
                {
                    if (curTos.m_branchIndex + 1 < curTos.m_node->m_count)
                    {
                        Push(curTos.m_node, curTos.m_branchIndex + 1);
                    }
                    Node* nextLevelnode = curTos.m_node->m_branch[curTos.m_branchIndex].m_child;
                    Push(nextLevelnode, 0);

                    if (nextLevelnode->IsLeaf())
                    {
                        return true;
                    }
                }
            }
        }

        void Push(Node* a_node, int a_branchIndex)
        {
            m_stack[m_tos].m_node = a_node;
            m_stack[m_tos].m_branchIndex = a_branchIndex;
            ++m_tos;
        }

        StackElement& Pop()
        {
            --m_tos;
            return m_stack[m_tos];
        }

        StackElement m_stack[MAX_STACK];
        int          m_tos;

        friend class RTree;
    };

    void GetFirst(Iterator& a_it)
    {
        a_it.Init();
        Node* first = m_root;
        while (first)
        {
            if (first->IsInternalNode() && first->m_count > 1)
            {
                a_it.Push(first, 1);
            }
            else if (first->IsLeaf())
            {
                if (first->m_count)
                {
                    a_it.Push(first, 0);
                }
                break;
            }
            first = first->m_branch[0].m_child;
        }
    }

    void GetNext(Iterator& a_it)    { ++a_it; }
    bool IsNull(Iterator& a_it)     { return a_it.IsNull(); }
    DATATYPE& GetAt(Iterator& a_it) { return *a_it; }

public:
    // ------------------------------------------------------------------------
    // Internal geometry and tree node structures (exact DWARF layouts)
    // ------------------------------------------------------------------------

    /// Minimal 2D bounding rectangle (sizeof == 16 for int)
    struct Rect
    {
        /* +0x0000 */ ELEMTYPE m_min[2];
        /* +0x0008 */ ELEMTYPE m_max[2];
    };

    /// 2D line segment in parametric form (sizeof == 16)
    struct Line
    {
        /* +0x0000 */ float x;
        /* +0x0004 */ float y;
        /* +0x0008 */ float vx;
        /* +0x000c */ float vy;
    };

    /// Branch entry inside a tree node (sizeof == 24 for CInstance*, int)
    struct Branch
    {
        /* +0x0000 */ Rect     m_rect;
        /* +0x0010 */ Node*    m_child;
        /* +0x0014 */ DATATYPE m_data;
    };

    /// Tree node (sizeof == 152 for MAXNODES == 6)
    struct Node
    {
        bool IsInternalNode() { return (m_level > 0); }
        bool IsLeaf()         { return (m_level == 0); }

        /* +0x0000 */ int    m_count;
        /* +0x0004 */ int    m_level;
        /* +0x0008 */ Branch m_branch[MAXNODES];
    };

    /* +0x0004 */ CPool<Node>* s_nodePool;
    /* +0x0008 */ int          m_total;
    /* +0x000c */ int          m_count;

    /// Singly-linked list of nodes requiring re-insertion after removal (sizeof == 8)
    struct ListNode
    {
        /* +0x0000 */ ListNode* m_next;
        /* +0x0004 */ Node*     m_node;
    };

    /// Scratch variables for quadratic node-splitting (sizeof == 276 for MAXNODES == 6)
    struct PartitionVars
    {
        /* +0x0000 */ int          m_partition[MAXNODES + 1];
        /* +0x001c */ int          m_total;
        /* +0x0020 */ int          m_minFill;
        /* +0x0024 */ int          m_count[2];
        /* +0x002c */ Rect         m_cover[2];
        /* +0x004c */ ELEMTYPEREAL m_area[2];

        /* +0x0054 */ Branch       m_branchBuf[MAXNODES + 1];
        /* +0x00fc */ int          m_branchCount;
        /* +0x0100 */ Rect         m_coverSplit;
        /* +0x0110 */ ELEMTYPEREAL m_coverSplitArea;
    };

protected:
    Node* AllocNode();
    void FreeNode(Node* a_node);
    void InitNode(Node* a_node);
    void InitRect(Rect* a_rect);
    bool InsertRectRec(const Branch& a_branch, Node* a_node, Node** a_newNode, int a_level);
    bool InsertRect(const Branch& a_branch, Node** a_root, int a_level);
    Rect NodeCover(Node* a_node);
    bool AddBranch(const Branch* a_branch, Node* a_node, Node** a_newNode);
    void DisconnectBranch(Node* a_node, int a_index);
    int PickBranch(const Rect* a_rect, Node* a_node);
    Rect CombineRect(const Rect* a_rectA, const Rect* a_rectB);
    void SplitNode(Node* a_node, const Branch* a_branch, Node** a_newNode);
    ELEMTYPEREAL RectSphericalVolume(Rect* a_rect);
    ELEMTYPEREAL RectVolume(Rect* a_rect);
    ELEMTYPEREAL CalcRectVolume(Rect* a_rect);
    void GetBranches(Node* a_node, const Branch* a_branch, PartitionVars* a_parVars);
    void ChoosePartition(PartitionVars* a_parVars, int a_minFill);
    void LoadNodes(Node* a_nodeA, Node* a_nodeB, PartitionVars* a_parVars);
    void InitParVars(PartitionVars* a_parVars, int a_maxRects, int a_minFill);
    void PickSeeds(PartitionVars* a_parVars);
    void Classify(int a_index, int a_group, PartitionVars* a_parVars);
    bool RemoveRect(Rect* a_rect, const DATATYPE& a_id, Node** a_root);
    bool RemoveRectRec(Rect* a_rect, const DATATYPE& a_id, Node* a_node, ListNode** a_listNode);
    ListNode* AllocListNode();
    void FreeListNode(ListNode* a_listNode);
    bool Overlap(Rect* a_rectA, Rect* a_rectB);
    bool Overlap(Line* a_line, Rect* a_rect);
    void ReInsert(Node* a_node, ListNode** a_listNode);
    bool Search(Node* a_node, Rect* a_rect, int& a_foundCount, t_resultCallback a_resultCallback, void* a_context);
    bool SearchLine(Node* a_node, Line* a_line, int& a_foundCount, t_resultCallback a_resultCallback, void* a_context);
    void RemoveAllRec(Node* a_node);
    void Reset();
    void CountRec(Node* a_node, int& a_count);

    /* +0x0010 */ Node*        m_root;
    /* +0x0014 */ ELEMTYPEREAL m_unitSphereVolume;
};

// ============================================================================
// Method definitions
// ============================================================================

RTREE_TEMPLATE
RTREE_QUAL::RTree(int num_nodes)
{
    s_nodePool = new CPool<Node>(num_nodes);
    m_count = 0;
    m_root = AllocNode();
    m_root->m_level = 0;
    m_unitSphereVolume = (ELEMTYPEREAL)3.141593f;
}

RTREE_TEMPLATE
RTREE_QUAL::~RTree()
{
    delete s_nodePool;
}

RTREE_TEMPLATE
void RTREE_QUAL::Insert(const ELEMTYPE a_min[2], const ELEMTYPE a_max[2], const DATATYPE& a_dataId)
{
    Branch branch;
    branch.m_data = a_dataId;
    branch.m_child = NULL;

    branch.m_rect.m_min[0] = a_min[0];
    branch.m_rect.m_max[0] = a_max[0];
    branch.m_rect.m_min[1] = a_min[1];
    branch.m_rect.m_max[1] = a_max[1];

    InsertRect(branch, &m_root, 0);
}

RTREE_TEMPLATE
bool RTREE_QUAL::Remove(const ELEMTYPE a_min[2], const ELEMTYPE a_max[2], const DATATYPE& a_dataId, bool try_whole_tree_on_fail)
{
    Rect rect;
    rect.m_min[0] = a_min[0];
    rect.m_max[0] = a_max[0];
    rect.m_min[1] = a_min[1];
    rect.m_max[1] = a_max[1];

    bool ret = RemoveRect(&rect, a_dataId, &m_root);
    if (ret && try_whole_tree_on_fail)
    {
        Rect whole = NodeCover(m_root);
        ret = RemoveRect(&whole, a_dataId, &m_root);
    }
    return ret;
}

RTREE_TEMPLATE
bool RTREE_QUAL::Remove(const DATATYPE& a_dataId)
{
    Rect whole = NodeCover(m_root);
    return RemoveRect(&whole, a_dataId, &m_root);
}

RTREE_TEMPLATE
int RTREE_QUAL::Search(const ELEMTYPE a_min[2], const ELEMTYPE a_max[2], t_resultCallback a_resultCallback, void* a_context)
{
    Rect rect;
    rect.m_min[0] = a_min[0];
    rect.m_max[0] = a_max[0];
    rect.m_min[1] = a_min[1];
    rect.m_max[1] = a_max[1];

    int foundCount = 0;
    Search(m_root, &rect, foundCount, a_resultCallback, a_context);
    return foundCount;
}

RTREE_TEMPLATE
int RTREE_QUAL::SearchLine(const int x1, const int y1, const int x2, const int y2, t_resultCallback a_resultCallback, void* a_context)
{
    Line line;
    if (x1 < x2)
    {
        line.x  = (float)x1;
        line.y  = (float)y1;
        line.vx = (float)(x2 - x1);
        line.vy = (float)(y2 - y1);
    }
    else
    {
        line.x  = (float)x2;
        line.y  = (float)y2;
        line.vx = (float)(x1 - x2);
        line.vy = (float)(y1 - y2);
    }

    int foundCount = 0;
    SearchLine(m_root, &line, foundCount, a_resultCallback, a_context);
    return foundCount;
}

RTREE_TEMPLATE
int RTREE_QUAL::Count()
{
    int count = 0;
    CountRec(m_root, count);
    return count;
}

RTREE_TEMPLATE
void RTREE_QUAL::CountRec(Node* a_node, int& a_count)
{
    if (a_node->IsInternalNode())
    {
        for (int index = 0; index < a_node->m_count; ++index)
        {
            CountRec(a_node->m_branch[index].m_child, a_count);
        }
    }
    else
    {
        a_count += a_node->m_count;
    }
}

RTREE_TEMPLATE
void RTREE_QUAL::RemoveAll()
{
    Reset();
    m_root = AllocNode();
    m_root->m_level = 0;
}

RTREE_TEMPLATE
void RTREE_QUAL::Reset()
{
    RemoveAllRec(m_root);
}

RTREE_TEMPLATE
void RTREE_QUAL::RemoveAllRec(Node* a_node)
{
    if (a_node->IsInternalNode())
    {
        for (int index = 0; index < a_node->m_count; ++index)
        {
            RemoveAllRec(a_node->m_branch[index].m_child);
        }
    }
    FreeNode(a_node);
}

RTREE_TEMPLATE
typename RTREE_QUAL::Node* RTREE_QUAL::AllocNode()
{
    Node* newNode = s_nodePool->AllocSlot();
    InitNode(newNode);
    return newNode;
}

RTREE_TEMPLATE
void RTREE_QUAL::FreeNode(Node* a_node)
{
    s_nodePool->FreeSlot(a_node);
}

RTREE_TEMPLATE
typename RTREE_QUAL::ListNode* RTREE_QUAL::AllocListNode()
{
    return new ListNode;
}

RTREE_TEMPLATE
void RTREE_QUAL::FreeListNode(ListNode* a_listNode)
{
    delete a_listNode;
}

RTREE_TEMPLATE
void RTREE_QUAL::InitNode(Node* a_node)
{
    a_node->m_count = 0;
    a_node->m_level = -1;
}

RTREE_TEMPLATE
void RTREE_QUAL::InitRect(Rect* a_rect)
{
    a_rect->m_min[0] = (ELEMTYPE)0;
    a_rect->m_max[0] = (ELEMTYPE)0;
    a_rect->m_min[1] = (ELEMTYPE)0;
    a_rect->m_max[1] = (ELEMTYPE)0;
}

RTREE_TEMPLATE
bool RTREE_QUAL::InsertRectRec(const Branch& a_branch, Node* a_node, Node** a_newNode, int a_level)
{
    if (a_node->m_level > a_level)
    {
        Node* otherNode = NULL;
        int index = PickBranch(&a_branch.m_rect, a_node);
        bool childWasSplit = InsertRectRec(a_branch, a_node->m_branch[index].m_child, &otherNode, a_level);

        if (!childWasSplit)
        {
            a_node->m_branch[index].m_rect = CombineRect(&a_branch.m_rect, &(a_node->m_branch[index].m_rect));
            return false;
        }
        else
        {
            a_node->m_branch[index].m_rect = NodeCover(a_node->m_branch[index].m_child);
            Branch branch;
            branch.m_child = otherNode;
            branch.m_rect  = NodeCover(otherNode);
            return AddBranch(&branch, a_node, a_newNode);
        }
    }
    else if (a_node->m_level == a_level)
    {
        return AddBranch(&a_branch, a_node, a_newNode);
    }
    else
    {
        return false;
    }
}

RTREE_TEMPLATE
bool RTREE_QUAL::InsertRect(const Branch& a_branch, Node** a_root, int a_level)
{
    Node* newNode = NULL;
    if (InsertRectRec(a_branch, *a_root, &newNode, a_level))
    {
        Node* newRoot = AllocNode();
        newRoot->m_level = (*a_root)->m_level + 1;

        Branch branch;
        branch.m_rect  = NodeCover(*a_root);
        branch.m_child = *a_root;
        AddBranch(&branch, newRoot, NULL);

        branch.m_rect  = NodeCover(newNode);
        branch.m_child = newNode;
        AddBranch(&branch, newRoot, NULL);

        *a_root = newRoot;
        return true;
    }
    return false;
}

RTREE_TEMPLATE
typename RTREE_QUAL::Rect RTREE_QUAL::NodeCover(Node* a_node)
{
    Rect rect = a_node->m_branch[0].m_rect;
    for (int index = 1; index < a_node->m_count; ++index)
    {
        rect = CombineRect(&rect, &(a_node->m_branch[index].m_rect));
    }
    return rect;
}

RTREE_TEMPLATE
bool RTREE_QUAL::AddBranch(const Branch* a_branch, Node* a_node, Node** a_newNode)
{
    if (a_node->m_count < MAXNODES)
    {
        a_node->m_branch[a_node->m_count] = *a_branch;
        ++a_node->m_count;
        return false;
    }
    else
    {
        SplitNode(a_node, a_branch, a_newNode);
        return true;
    }
}

RTREE_TEMPLATE
void RTREE_QUAL::DisconnectBranch(Node* a_node, int a_index)
{
    a_node->m_branch[a_index] = a_node->m_branch[a_node->m_count - 1];
    --a_node->m_count;
}

RTREE_TEMPLATE
int RTREE_QUAL::PickBranch(const Rect* a_rect, Node* a_node)
{
    bool firstTime = true;
    ELEMTYPEREAL increase;
    ELEMTYPEREAL bestIncr = (ELEMTYPEREAL)-1;
    ELEMTYPEREAL area;
    ELEMTYPEREAL bestArea = (ELEMTYPEREAL)0;
    int best = 0;
    Rect tempRect;

    for (int index = 0; index < a_node->m_count; ++index)
    {
        Rect* curRect = &a_node->m_branch[index].m_rect;
        area = CalcRectVolume(curRect);
        tempRect = CombineRect(a_rect, curRect);
        increase = CalcRectVolume(&tempRect) - area;
        if ((increase < bestIncr) || firstTime)
        {
            best = index;
            bestArea = area;
            bestIncr = increase;
            firstTime = false;
        }
        else if ((increase == bestIncr) && (area < bestArea))
        {
            best = index;
            bestArea = area;
            bestIncr = increase;
        }
    }
    return best;
}

RTREE_TEMPLATE
typename RTREE_QUAL::Rect RTREE_QUAL::CombineRect(const Rect* a_rectA, const Rect* a_rectB)
{
    Rect newRect;
    newRect.m_min[0] = RTreeMin(a_rectA->m_min[0], a_rectB->m_min[0]);
    newRect.m_max[0] = RTreeMax(a_rectA->m_max[0], a_rectB->m_max[0]);
    newRect.m_min[1] = RTreeMin(a_rectA->m_min[1], a_rectB->m_min[1]);
    newRect.m_max[1] = RTreeMax(a_rectA->m_max[1], a_rectB->m_max[1]);
    return newRect;
}

RTREE_TEMPLATE
void RTREE_QUAL::SplitNode(Node* a_node, const Branch* a_branch, Node** a_newNode)
{
    PartitionVars localVars;
    PartitionVars* parVars = &localVars;

    GetBranches(a_node, a_branch, parVars);
    ChoosePartition(parVars, MINNODES);

    *a_newNode = AllocNode();
    (*a_newNode)->m_level = a_node->m_level;

    a_node->m_count = 0;
    LoadNodes(a_node, *a_newNode, parVars);
}

RTREE_TEMPLATE
ELEMTYPEREAL RTREE_QUAL::RectVolume(Rect* a_rect)
{
    return (ELEMTYPEREAL)(a_rect->m_max[1] - a_rect->m_min[1])
         * (ELEMTYPEREAL)(a_rect->m_max[0] - a_rect->m_min[0]);
}

RTREE_TEMPLATE
ELEMTYPEREAL RTREE_QUAL::RectSphericalVolume(Rect* a_rect)
{
    ELEMTYPEREAL sumOfSquares = (ELEMTYPEREAL)0;
    ELEMTYPEREAL halfExtent0 = ((ELEMTYPEREAL)a_rect->m_max[0] - (ELEMTYPEREAL)a_rect->m_min[0]) * (ELEMTYPEREAL)0.5;
    ELEMTYPEREAL halfExtent1 = ((ELEMTYPEREAL)a_rect->m_max[1] - (ELEMTYPEREAL)a_rect->m_min[1]) * (ELEMTYPEREAL)0.5;
    sumOfSquares = halfExtent0 * halfExtent0 + halfExtent1 * halfExtent1;
    ELEMTYPEREAL radius = (ELEMTYPEREAL)sqrt((double)sumOfSquares);
    return radius * radius * m_unitSphereVolume;
}

RTREE_TEMPLATE
ELEMTYPEREAL RTREE_QUAL::CalcRectVolume(Rect* a_rect)
{
    return RectVolume(a_rect);
}

RTREE_TEMPLATE
void RTREE_QUAL::GetBranches(Node* a_node, const Branch* a_branch, PartitionVars* a_parVars)
{
    for (int index = 0; index < MAXNODES; ++index)
    {
        a_parVars->m_branchBuf[index] = a_node->m_branch[index];
    }
    a_parVars->m_branchBuf[MAXNODES] = *a_branch;
    a_parVars->m_branchCount = MAXNODES + 1;

    a_parVars->m_coverSplit = a_parVars->m_branchBuf[0].m_rect;
    for (int index = 1; index < MAXNODES + 1; ++index)
    {
        a_parVars->m_coverSplit = CombineRect(&a_parVars->m_coverSplit, &a_parVars->m_branchBuf[index].m_rect);
    }
    a_parVars->m_coverSplitArea = CalcRectVolume(&a_parVars->m_coverSplit);
}

RTREE_TEMPLATE
void RTREE_QUAL::ChoosePartition(PartitionVars* a_parVars, int a_minFill)
{
    ELEMTYPEREAL biggestDiff;
    int group, chosen = 0, betterGroup = 0;

    InitParVars(a_parVars, a_parVars->m_branchCount, a_minFill);
    PickSeeds(a_parVars);

    while (((a_parVars->m_count[0] + a_parVars->m_count[1]) < a_parVars->m_total)
        && (a_parVars->m_count[0] < (a_parVars->m_total - a_parVars->m_minFill))
        && (a_parVars->m_count[1] < (a_parVars->m_total - a_parVars->m_minFill)))
    {
        biggestDiff = (ELEMTYPEREAL)-1;
        for (int index = 0; index < a_parVars->m_total; ++index)
        {
            if (a_parVars->m_partition[index] == -1)
            {
                Rect* curRect = &a_parVars->m_branchBuf[index].m_rect;
                Rect rect0 = CombineRect(curRect, &a_parVars->m_cover[0]);
                Rect rect1 = CombineRect(curRect, &a_parVars->m_cover[1]);
                ELEMTYPEREAL growth0 = CalcRectVolume(&rect0) - a_parVars->m_area[0];
                ELEMTYPEREAL growth1 = CalcRectVolume(&rect1) - a_parVars->m_area[1];
                ELEMTYPEREAL diff = growth1 - growth0;
                if (diff >= 0)
                {
                    group = 0;
                }
                else
                {
                    group = 1;
                    diff = -diff;
                }

                if (diff > biggestDiff)
                {
                    biggestDiff = diff;
                    chosen = index;
                    betterGroup = group;
                }
                else if ((diff == biggestDiff) && (a_parVars->m_count[group] < a_parVars->m_count[betterGroup]))
                {
                    chosen = index;
                    betterGroup = group;
                }
            }
        }
        Classify(chosen, betterGroup, a_parVars);
    }

    // If one group too full, put remaining rects in the other
    if ((a_parVars->m_count[0] + a_parVars->m_count[1]) < a_parVars->m_total)
    {
        if (a_parVars->m_count[0] >= a_parVars->m_total - a_parVars->m_minFill)
        {
            group = 1;
        }
        else
        {
            group = 0;
        }
        for (int index = 0; index < a_parVars->m_total; ++index)
        {
            if (a_parVars->m_partition[index] == -1)
            {
                Classify(index, group, a_parVars);
            }
        }
    }
}

RTREE_TEMPLATE
void RTREE_QUAL::LoadNodes(Node* a_nodeA, Node* a_nodeB, PartitionVars* a_parVars)
{
    Node* targetNodes[] = { a_nodeA, a_nodeB };
    for (int index = 0; index < a_parVars->m_total; ++index)
    {
        int targetNodeIndex = a_parVars->m_partition[index];
        AddBranch(&a_parVars->m_branchBuf[index], targetNodes[targetNodeIndex], NULL);
    }
}

RTREE_TEMPLATE
void RTREE_QUAL::InitParVars(PartitionVars* a_parVars, int a_maxRects, int a_minFill)
{
    a_parVars->m_count[0] = a_parVars->m_count[1] = 0;
    a_parVars->m_area[0] = a_parVars->m_area[1] = (ELEMTYPEREAL)0;
    a_parVars->m_total = a_maxRects;
    a_parVars->m_minFill = a_minFill;
    for (int index = 0; index < a_maxRects; ++index)
    {
        a_parVars->m_partition[index] = -1;
    }
}

RTREE_TEMPLATE
void RTREE_QUAL::PickSeeds(PartitionVars* a_parVars)
{
    int seed0 = -1, seed1 = -1;
    ELEMTYPEREAL worst, waste;
    ELEMTYPEREAL area[MAXNODES + 1];

    for (int index = 0; index < a_parVars->m_total; ++index)
    {
        area[index] = CalcRectVolume(&a_parVars->m_branchBuf[index].m_rect);
    }

    worst = -a_parVars->m_coverSplitArea - (ELEMTYPEREAL)1;
    bool firstTime = true;
    for (int indexA = 0; indexA < a_parVars->m_total - 1; ++indexA)
    {
        for (int indexB = indexA + 1; indexB < a_parVars->m_total; ++indexB)
        {
            Rect oneRect = CombineRect(&a_parVars->m_branchBuf[indexA].m_rect, &a_parVars->m_branchBuf[indexB].m_rect);
            waste = CalcRectVolume(&oneRect) - area[indexA] - area[indexB];
            if ((waste > worst) || ((waste == worst) && firstTime))
            {
                firstTime = false;
                worst = waste;
                seed0 = indexA;
                seed1 = indexB;
            }
        }
    }

    Classify(seed0, 0, a_parVars);
    Classify(seed1, 1, a_parVars);
}

RTREE_TEMPLATE
void RTREE_QUAL::Classify(int a_index, int a_group, PartitionVars* a_parVars)
{
    a_parVars->m_partition[a_index] = a_group;

    if (a_parVars->m_count[a_group] == 0)
    {
        a_parVars->m_cover[a_group] = a_parVars->m_branchBuf[a_index].m_rect;
    }
    else
    {
        a_parVars->m_cover[a_group] = CombineRect(&a_parVars->m_branchBuf[a_index].m_rect, &a_parVars->m_cover[a_group]);
    }

    a_parVars->m_area[a_group] = CalcRectVolume(&a_parVars->m_cover[a_group]);
    ++a_parVars->m_count[a_group];
}

RTREE_TEMPLATE
bool RTREE_QUAL::RemoveRect(Rect* a_rect, const DATATYPE& a_id, Node** a_root)
{
    ListNode* reInsertList = NULL;

    if (!RemoveRectRec(a_rect, a_id, *a_root, &reInsertList))
    {
        // Found and deleted a data item; reinsert branches from eliminated nodes
        while (reInsertList)
        {
            Node* tempNode = reInsertList->m_node;
            for (int index = 0; index < tempNode->m_count; ++index)
            {
                InsertRect(tempNode->m_branch[index], a_root, tempNode->m_level);
            }

            ListNode* remLNode = reInsertList;
            reInsertList = reInsertList->m_next;

            FreeNode(remLNode->m_node);
            FreeListNode(remLNode);
        }

        // Check for redundant root (not leaf, 1 child) and eliminate
        if ((*a_root)->m_count == 1 && (*a_root)->IsInternalNode())
        {
            Node* tempNode = (*a_root)->m_branch[0].m_child;
            FreeNode(*a_root);
            *a_root = tempNode;
        }
        return false;
    }
    else
    {
        return true;
    }
}

RTREE_TEMPLATE
bool RTREE_QUAL::RemoveRectRec(Rect* a_rect, const DATATYPE& a_id, Node* a_node, ListNode** a_listNode)
{
    if (a_node->IsInternalNode())
    {
        for (int index = 0; index < a_node->m_count; ++index)
        {
            if (Overlap(a_rect, &(a_node->m_branch[index].m_rect)))
            {
                if (!RemoveRectRec(a_rect, a_id, a_node->m_branch[index].m_child, a_listNode))
                {
                    if (a_node->m_branch[index].m_child->m_count >= MINNODES)
                    {
                        a_node->m_branch[index].m_rect = NodeCover(a_node->m_branch[index].m_child);
                    }
                    else
                    {
                        ReInsert(a_node->m_branch[index].m_child, a_listNode);
                        DisconnectBranch(a_node, index);
                    }
                    return false;
                }
            }
        }
        return true;
    }
    else
    {
        for (int index = 0; index < a_node->m_count; ++index)
        {
            if (a_node->m_branch[index].m_data == a_id)
            {
                DisconnectBranch(a_node, index);
                return false;
            }
        }
        return true;
    }
}

RTREE_TEMPLATE
bool RTREE_QUAL::Overlap(Rect* a_rectA, Rect* a_rectB)
{
    if (a_rectA->m_min[0] > a_rectB->m_max[0] || a_rectB->m_min[0] > a_rectA->m_max[0])
    {
        return false;
    }
    if (a_rectA->m_min[1] > a_rectB->m_max[1] || a_rectB->m_min[1] > a_rectA->m_max[1])
    {
        return false;
    }
    return true;
}

RTREE_TEMPLATE
bool RTREE_QUAL::Overlap(Line* a_line, Rect* a_rect)
{
    float x1 = a_line->x;
    if (x1 >= (float)(a_rect->m_max[0] + 1))
    {
        return false;
    }

    float x2 = x1 + a_line->vx;
    if (x2 < (float)a_rect->m_min[0])
    {
        return false;
    }

    float y1 = a_line->y;
    float y2 = y1 + a_line->vy;
    if (fminf(y1, y2) >= (float)(a_rect->m_max[1] + 1))
    {
        return false;
    }
    if (fmaxf(y1, y2) < (float)a_rect->m_min[1])
    {
        return false;
    }

    if (x1 < (float)a_rect->m_min[0])
    {
        y1 = (float)((double)y1 + (double)(((y2 - y1) + 1.0f) / ((x2 - x1) + 1.0f)) * ((double)((float)a_rect->m_min[0] - x1) * 0.5));
        x1 = (float)a_rect->m_min[0];
    }
    if (x2 > (float)a_rect->m_max[0])
    {
        y2 = (float)((double)y2 + (double)(((y2 - y1) + 1.0f) / ((x2 - x1) + 1.0f)) * ((double)((float)a_rect->m_max[0] - x2) * 0.5));
    }

    if (y1 >= (float)a_rect->m_min[1] || y2 >= (float)a_rect->m_min[1])
    {
        if (y1 < (float)(a_rect->m_max[1] + 1) || y2 < (float)(a_rect->m_max[1] + 1))
        {
            return true;
        }
    }
    return false;
}

RTREE_TEMPLATE
void RTREE_QUAL::ReInsert(Node* a_node, ListNode** a_listNode)
{
    ListNode* newListNode = AllocListNode();
    newListNode->m_node = a_node;
    newListNode->m_next = *a_listNode;
    *a_listNode = newListNode;
}

RTREE_TEMPLATE
bool RTREE_QUAL::Search(Node* a_node, Rect* a_rect, int& a_foundCount, t_resultCallback a_resultCallback, void* a_context)
{
    if (a_node->IsInternalNode())
    {
        for (int index = 0; index < a_node->m_count; ++index)
        {
            if (Overlap(a_rect, &a_node->m_branch[index].m_rect))
            {
                if (!Search(a_node->m_branch[index].m_child, a_rect, a_foundCount, a_resultCallback, a_context))
                {
                    return false;
                }
            }
        }
    }
    else
    {
        for (int index = 0; index < a_node->m_count; ++index)
        {
            if (Overlap(a_rect, &a_node->m_branch[index].m_rect))
            {
                DATATYPE& id = a_node->m_branch[index].m_data;
                ++a_foundCount;
                if (a_resultCallback)
                {
                    if (!a_resultCallback(id, a_context))
                    {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

RTREE_TEMPLATE
bool RTREE_QUAL::SearchLine(Node* a_node, Line* a_line, int& a_foundCount, t_resultCallback a_resultCallback, void* a_context)
{
    if (a_node->IsInternalNode())
    {
        for (int index = 0; index < a_node->m_count; ++index)
        {
            if (Overlap(a_line, &a_node->m_branch[index].m_rect))
            {
                if (!SearchLine(a_node->m_branch[index].m_child, a_line, a_foundCount, a_resultCallback, a_context))
                {
                    return false;
                }
            }
        }
    }
    else
    {
        for (int index = 0; index < a_node->m_count; ++index)
        {
            if (Overlap(a_line, &a_node->m_branch[index].m_rect))
            {
                DATATYPE& id = a_node->m_branch[index].m_data;
                ++a_foundCount;
                if (a_resultCallback)
                {
                    if (!a_resultCallback(id, a_context))
                    {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

#undef RTREE_TEMPLATE
#undef RTREE_QUAL

// ============================================================================
// 32-bit i386 DWARF layout verification for canonical runner instantiation
// ============================================================================

class CInstance;
typedef RTree<CInstance*, int, float, 6, 2> RTree_CInstance_LayoutCheck;

YY_LAYOUT_ASSERT(sizeof(CPool<RTree_CInstance_LayoutCheck::Node>) == 20, "CPool<RTree::Node> size mismatch");
YY_LAYOUT_ASSERT(offsetof(CPool<RTree_CInstance_LayoutCheck::Node>, m_batchsize)  == 0x00, "CPool::m_batchsize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPool<RTree_CInstance_LayoutCheck::Node>, batches)      == 0x04, "CPool::batches offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPool<RTree_CInstance_LayoutCheck::Node>, m_numBatches) == 0x08, "CPool::m_numBatches offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPool<RTree_CInstance_LayoutCheck::Node>, m_batchUsed)  == 0x0c, "CPool::m_batchUsed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CPool<RTree_CInstance_LayoutCheck::Node>, m_freelist)   == 0x10, "CPool::m_freelist offset mismatch");

YY_LAYOUT_ASSERT(sizeof(RTree_CInstance_LayoutCheck) == 24, "RTree<CInstance*, int, float, 6, 2> size mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck, s_nodePool) == 0x04, "RTree::s_nodePool offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck, m_total)    == 0x08, "RTree::m_total offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck, m_count)    == 0x0c, "RTree::m_count offset mismatch");

YY_LAYOUT_ASSERT(sizeof(RTree_CInstance_LayoutCheck::Rect)          == 16,  "RTree::Rect size mismatch");
YY_LAYOUT_ASSERT(sizeof(RTree_CInstance_LayoutCheck::Line)          == 16,  "RTree::Line size mismatch");
YY_LAYOUT_ASSERT(sizeof(RTree_CInstance_LayoutCheck::Branch)        == 24,  "RTree::Branch size mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::Branch, m_child) == 0x10, "RTree::Branch::m_child offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::Branch, m_data)  == 0x14, "RTree::Branch::m_data offset mismatch");
YY_LAYOUT_ASSERT(sizeof(RTree_CInstance_LayoutCheck::Node)          == 152, "RTree::Node size mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::Node, m_branch)  == 0x08, "RTree::Node::m_branch offset mismatch");
YY_LAYOUT_ASSERT(sizeof(RTree_CInstance_LayoutCheck::ListNode)      == 8,   "RTree::ListNode size mismatch");
YY_LAYOUT_ASSERT(sizeof(RTree_CInstance_LayoutCheck::PartitionVars) == 276, "RTree::PartitionVars size mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::PartitionVars, m_total)          == 0x1c,  "RTree::PartitionVars::m_total offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::PartitionVars, m_cover)          == 0x2c,  "RTree::PartitionVars::m_cover offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::PartitionVars, m_area)           == 0x4c,  "RTree::PartitionVars::m_area offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::PartitionVars, m_branchBuf)      == 0x54,  "RTree::PartitionVars::m_branchBuf offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::PartitionVars, m_branchCount)    == 0xfc,  "RTree::PartitionVars::m_branchCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::PartitionVars, m_coverSplit)     == 0x100, "RTree::PartitionVars::m_coverSplit offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTree_CInstance_LayoutCheck::PartitionVars, m_coverSplitArea) == 0x110, "RTree::PartitionVars::m_coverSplitArea offset mismatch");

#endif // __RTREE_H__
