// ============================================================================
// Files/Run/Run_Handle_Collision.cpp
// Broadphase spatial R-Tree management, incremental dirty bounding-box updates,
// and per-step collision event dispatch (fast R-Tree and legacy object-pair).
// ============================================================================

#include <stddef.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Event/Event_Main.h"
#include "Files/Option/Option_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Handle_Collision.h"


#include "Files/Debug/Debug_Profile.h"
#include "Files/Debug/Profiler.h"
#include "Files/Animation/SkeletonAnimation_Class.h"


// ============================================================================
// Globals and file-scope collision state (Run_Handle_Collision.cpp:32-134)
// ============================================================================

int                   g_callbacks = 0;
int                   g_collisions = 0;
static unsigned int   s_collisionTestNumber = 0;

static SCollision*    s_collisions     = NULL;
static int            s_collisionsLen  = 0;
static int            s_usedCollisions = 0;

SLinkList<CInstance*> s_test_list(offsetof(CInstance, m_collisionLink));
SLinkList<CInstance*> s_dirty_list(offsetof(CInstance, m_dirtyLink));
MyTree*               g_tree = NULL;

// ============================================================================
// push_back (Run_Handle_Collision.cpp:52)
// ============================================================================

void push_back(SCollision sc)
{
    if (s_usedCollisions >= s_collisionsLen)
    {
        int newLen = 64;
        if (s_collisionsLen > 32)
        {
            newLen = 2 * s_collisionsLen;
        }
        s_collisions = (SCollision*)MemoryManager::ReAlloc(s_collisions, sizeof(SCollision) * newLen);
        s_collisionsLen = newLen;
    }
    s_collisions[s_usedCollisions] = sc;
    ++s_usedCollisions;
}

// ============================================================================
// collisionResult (Run_Handle_Collision.cpp:65)
// R-Tree Search callback collecting candidate collision pairs.
// ============================================================================

bool collisionResult(CInstance* other, void* _context)
{
    CInstance* self = (CInstance*)_context;
    ++g_callbacks;

    if (other != self
        && (self->m_pObject->GetEventRecursive(EVENT_COLLISION, other->m_pObject->GetID()) != NULL
         || other->m_pObject->GetEventRecursive(EVENT_COLLISION, self->m_pObject->GetID()) != NULL)
        && other->m_collisionTestNumber != s_collisionTestNumber)
    {
        SCollision sc;
        sc.self  = self;
        sc.other = other;
        push_back(sc);
    }

    return true;
}

// ============================================================================
// processCollision (Run_Handle_Collision.cpp:82)
// Narrow-phase collision test, solid rollback/re-apply, and event dispatch.
// ============================================================================

void processCollision(SCollision* _pair)
{
    CInstance* self  = _pair->self;
    CInstance* other = _pair->other;

    if (self->Collision_Instance(other, true)
        && !self->GetDeactivated()
        && !other->GetDeactivated())
    {
        ++g_collisions;
        if (option_use_fast_collision)
        {
            s_test_list.AddHead(other->m_collisionLink);
        }

        if (self->GetSolid() || other->GetSolid())
        {
            self->SetPosition(self->GetXprevious(), self->GetYprevious());
            self->SetPathPosition(self->GetPathPositionPrevious());
            other->SetPosition(other->GetXprevious(), other->GetYprevious());
            other->SetPathPosition(other->GetPathPositionPrevious());
        }

        Perform_Event(self, other, EVENT_COLLISION, other->GetObjectIndex());
        Perform_Event(other, self, EVENT_COLLISION, self->GetObjectIndex());

        if (self->GetSolid() || other->GetSolid())
        {
            self->Adapt_Path();
            other->Adapt_Path();
            self->SetPosition(self->GetX() + self->GetHspeed(), self->GetY() + self->GetVspeed());
            other->SetPosition(other->GetX() + other->GetHspeed(), other->GetY() + other->GetVspeed());
            if (self->Collision_Instance(other, true))
            {
                self->SetPosition(self->GetXprevious(), self->GetYprevious());
                self->SetPathPosition(self->GetPathPositionPrevious());
                other->SetPosition(other->GetXprevious(), other->GetYprevious());
                other->SetPathPosition(other->GetPathPositionPrevious());
            }
        }
    }
}

// ============================================================================
// CleanCollisions (Run_Handle_Collision.cpp:137)
// ============================================================================

void CleanCollisions()
{
    if (g_tree != NULL)
    {
        delete g_tree;
    }
    g_tree = new MyTree(1024);
    s_dirty_list.Clear();
    s_test_list.Clear();
}

// ============================================================================
// CollisionMarkDirty (Run_Handle_Collision.cpp:148)
// ============================================================================

void CollisionMarkDirty(CInstance* ci)
{
    if (option_use_fast_collision)
    {
        s_dirty_list.AddHead(ci->m_dirtyLink);
        s_test_list.AddHead(ci->m_collisionLink);
    }
}

// ============================================================================
// CollisionMarkTest (Run_Handle_Collision.cpp:158)
// ============================================================================

void CollisionMarkTest(CInstance* ci)
{
    if (option_use_fast_collision)
    {
        s_test_list.AddHead(ci->m_collisionLink);
    }
}

// ============================================================================
// CollisionRemove (Run_Handle_Collision.cpp:166)
// ============================================================================

void CollisionRemove(CInstance* ci)
{
    if (option_use_fast_collision)
    {
        if (g_tree != NULL)
        {
            int rmin[2];
            int rmax[2];
            rmin[0] = yymin(ci->i_bbox.left, ci->i_bbox.right);
            rmin[1] = yymin(ci->i_bbox.top, ci->i_bbox.bottom);
            rmax[0] = yymax(ci->i_bbox.left, ci->i_bbox.right);
            rmax[1] = yymax(ci->i_bbox.top, ci->i_bbox.bottom);
            g_tree->Remove(rmin, rmax, ci, true);
        }
        s_dirty_list.Remove(ci->m_dirtyLink);
        s_test_list.Remove(ci->m_collisionLink);
    }
}

// ============================================================================
// CollisionIsRemoved (Run_Handle_Collision.cpp:183)
// ============================================================================

bool CollisionIsRemoved(CInstance* ci)
{
    (void)ci;
    return false;
}

// ============================================================================
// CollisionUpdate (Run_Handle_Collision.cpp:188)
// ============================================================================

void CollisionUpdate(CInstance* pInstance, YYRECT& bb)
{
    if (option_use_fast_collision
        && !pInstance->GetMarked()
        && !pInstance->GetDeactivated()
        && (pInstance->m_pObject->GetFlags() & 0x10u) != 0)
    {
        if (g_tree == NULL)
        {
            g_tree = new MyTree(1024);
        }

        int oldMin[2];
        int oldMax[2];
        oldMin[0] = yymin(bb.left, bb.right);
        oldMin[1] = yymin(bb.top, bb.bottom);
        oldMax[0] = yymax(bb.left, bb.right);
        oldMax[1] = yymax(bb.top, bb.bottom);
        g_tree->Remove(oldMin, oldMax, pInstance, true);

        int newMin[2];
        int newMax[2];
        newMin[0] = yymin(pInstance->i_bbox.left, pInstance->i_bbox.right);
        newMin[1] = yymin(pInstance->i_bbox.top, pInstance->i_bbox.bottom);
        newMax[0] = yymax(pInstance->i_bbox.left, pInstance->i_bbox.right);
        newMax[1] = yymax(pInstance->i_bbox.top, pInstance->i_bbox.bottom);
        g_tree->Insert(newMin, newMax, pInstance);
    }
}

// ============================================================================
// CollisionInsert (Run_Handle_Collision.cpp:209)
// ============================================================================

void CollisionInsert(CInstance* pInstance)
{
    if (option_use_fast_collision)
    {
        if (g_tree == NULL)
        {
            g_tree = new MyTree(1024);
        }
        pInstance->Compute_BoundingBox(true);
        CollisionMarkTest(pInstance);
    }
}

// ============================================================================
// RebuildTree (Run_Handle_Collision.cpp:221)
// ============================================================================

void RebuildTree()
{
    g_tree = new MyTree(1024);

    OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
    CInstance* pInst = *it;
    while (pInst != NULL)
    {
        CInstance* pNext = it.Next();
        if (!pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if ((pInst->m_pObject->GetFlags() & 0x10u) != 0)
            {
                if (pInst->GetDirtyBBox())
                {
                    pInst->Compute_BoundingBox(true);
                }
                else
                {
                    int rmin[2];
                    int rmax[2];
                    rmin[0] = yymin(pInst->i_bbox.left, pInst->i_bbox.right);
                    rmin[1] = yymin(pInst->i_bbox.top, pInst->i_bbox.bottom);
                    rmax[0] = yymax(pInst->i_bbox.left, pInst->i_bbox.right);
                    rmax[1] = yymax(pInst->i_bbox.top, pInst->i_bbox.bottom);
                    g_tree->Insert(rmin, rmax, pInst);
                }
            }
        }
        pInst = pNext;
    }
}

// ============================================================================
// UpdateTree (Run_Handle_Collision.cpp:249)
// ============================================================================

void UpdateTree()
{
    for (SLink* pLink = s_dirty_list.head; s_dirty_list.NotEnd(pLink); )
    {
        CInstance* pInstance = s_dirty_list.GetData(pLink);
        if (pInstance != NULL && !pInstance->GetMarked() && !pInstance->GetDeactivated())
        {
            if (pInstance->SkeletonAnimation() != NULL)
            {
                YYRECT bb = pInstance->i_bbox;
                CInstance* pOldDraw = CSkeletonSprite::ms_drawInstance;
                CSkeletonSprite::ms_drawInstance = pInstance;
                pInstance->SkeletonAnimation()->ComputeBoundingBox(
                    &pInstance->i_bbox,
                    (int)pInstance->i_imageindex,
                    pInstance->i_x,
                    pInstance->i_y,
                    pInstance->i_imagescalex,
                    pInstance->i_imagescaley,
                    pInstance->i_imageangle);
                CSkeletonSprite::ms_drawInstance = pOldDraw;
                CollisionUpdate(pInstance, bb);
            }
            else
            {
                pInstance->Compute_BoundingBox(true);
            }
        }

        SLink* pNext = pLink->next;
        s_dirty_list.Remove(pInstance->m_dirtyLink);
        pLink = pNext;
    }
    s_dirty_list.Clear();
}

// ============================================================================
// HandleCollision (Run_Handle_Collision.cpp:292)
// ============================================================================

void HandleCollision()
{
    CProfiler::ScopeBlock profileBlock(ePRF_HandleCollision);

    if (option_use_fast_collision)
    {
        s_usedCollisions = 0;
        SLinkList<CInstance*> keep_list(offsetof(CInstance, m_collisionLink));

        if (g_tree != NULL)
        {
            UpdateTree();

            for (SLink* pLink = s_test_list.head; s_test_list.NotEnd(pLink); )
            {
                CInstance* pInst = s_test_list.GetData(pLink);
                if (pInst == NULL || pInst->GetMarked() || pInst->GetDeactivated())
                {
                    SLink* pNext = pLink->next;
                    s_test_list.Remove(pInst->m_collisionLink);
                    pLink = pNext;
                }
                else
                {
                    int rmin[2];
                    int rmax[2];
                    rmin[0] = yymin(pInst->i_bbox.left, pInst->i_bbox.right);
                    rmin[1] = yymin(pInst->i_bbox.top, pInst->i_bbox.bottom);
                    rmax[0] = yymax(pInst->i_bbox.left, pInst->i_bbox.right);
                    rmax[1] = yymax(pInst->i_bbox.top, pInst->i_bbox.bottom);
                    g_tree->Search(rmin, rmax, collisionResult, pInst);

                    SLink* pNext = pLink->next;
                    s_test_list.Remove(pInst->m_collisionLink);

                    if (pInst->GetPrecise())
                    {
                        int sprIdx = (pInst->i_maskindex >= 0) ? pInst->i_maskindex : pInst->i_spriteindex;
                        CSprite* pSpr = Sprite_Data(sprIdx);
                        if (pSpr != NULL && pSpr->GetCount() >= 2)
                        {
                            keep_list.AddHead(pInst->m_collisionLink);
                        }
                    }

                    pInst->m_collisionTestNumber = s_collisionTestNumber;
                    pLink = pNext;
                }
            }
        }

        ++s_collisionTestNumber;
        g_callbacks  = 0;
        g_collisions = 0;
        s_test_list.Clear();

        for (SLink* pLink = keep_list.head; keep_list.NotEnd(pLink); )
        {
            CInstance* pInst = keep_list.GetData(pLink);
            SLink* pNext = pLink->next;
            keep_list.Remove(pInst->m_collisionLink);
            s_test_list.AddHead(pInst->m_collisionLink);
            pLink = pNext;
        }

        for (int i = 0; i < s_usedCollisions; ++i)
        {
            processCollision(&s_collisions[i]);
        }
    }
    else
    {
        for (int i = 0; i < obj_col_numb; ++i)
        {
            if (obj_col_pairs.arr[i].active)
            {
                SLinkedList<CInstance>::iterator it1 = obj_col_pairs.arr[i].pObj1->GetIterator();
                CInstance* inst1 = *it1;
                if (inst1 != NULL)
                {
                    CObjectGM* pObj2 = obj_col_pairs.arr[i].pObj2;
                    int64 createLimit = CInstance::IncCreateCounter();
                    while (inst1 != NULL)
                    {
                        CInstance* next1 = it1.Next();
                        if (!inst1->GetMarked() && !inst1->GetDeactivated() && inst1->m_CreateCounter <= createLimit)
                        {
                            SLinkedList<CInstance>::iterator it2 = pObj2->GetIterator();
                            CInstance* inst2 = *it2;
                            while (inst2 != NULL)
                            {
                                CInstance* next2 = it2.Next();
                                if (!inst2->GetMarked() && !inst2->GetDeactivated() && inst2->m_CreateCounter <= createLimit)
                                {
                                    if (inst1->Collision_Instance(inst2, true))
                                    {
                                        if (inst1->GetSolid() || inst2->GetSolid())
                                        {
                                            inst1->SetPosition(inst1->GetXprevious(), inst1->GetYprevious());
                                            inst1->SetPathPosition(inst1->GetPathPositionPrevious());
                                            inst2->SetPosition(inst2->GetXprevious(), inst2->GetYprevious());
                                            inst2->SetPathPosition(inst2->GetPathPositionPrevious());
                                        }

                                        Perform_Event(inst1, inst2, EVENT_COLLISION, inst2->GetObjectIndex());
                                        Perform_Event(inst2, inst1, EVENT_COLLISION, inst1->GetObjectIndex());

                                        if (inst1->GetSolid() || inst2->GetSolid())
                                        {
                                            inst1->Adapt_Path();
                                            inst2->Adapt_Path();
                                            inst1->SetPosition(inst1->GetX() + inst1->GetHspeed(), inst1->GetY() + inst1->GetVspeed());
                                            inst2->SetPosition(inst2->GetX() + inst2->GetHspeed(), inst2->GetY() + inst2->GetVspeed());
                                            if (inst1->Collision_Instance(inst2, true))
                                            {
                                                inst1->SetPosition(inst1->GetXprevious(), inst1->GetYprevious());
                                                inst1->SetPathPosition(inst1->GetPathPositionPrevious());
                                                inst2->SetPosition(inst2->GetXprevious(), inst2->GetYprevious());
                                                inst2->SetPathPosition(inst2->GetPathPositionPrevious());
                                            }
                                        }
                                    }
                                }
                                inst2 = next2;
                            }
                        }
                        inst1 = next1;
                    }
                }
            }
        }
    }
}
