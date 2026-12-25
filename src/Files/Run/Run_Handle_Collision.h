#ifndef __RUN_HANDLE_COLLISION_H__
#define __RUN_HANDLE_COLLISION_H__

// ============================================================================
// Files/Run/Run_Handle_Collision.h
// Broadphase R-Tree collision management and per-step collision event dispatch.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "yoyo_types.h"
#include "Files/Support/yoyo_linked_list.h"
#include "Files/Run/RTree.h"

class CInstance;

// ============================================================================
// SCollision (Files/Run/Run_Handle_Collision.cpp:40, sizeof == 8)
// Candidate collision pair collected during R-Tree broadphase queries.
// ============================================================================

struct SCollision
{
    CInstance* self;
    CInstance* other;
};

// ============================================================================
// Broadphase R-Tree typedef & globals
// ============================================================================

typedef RTree<CInstance*, int, float, 6, 2> MyTree;

extern int                   g_callbacks;
extern int                   g_collisions;
extern SLinkList<CInstance*> s_test_list;
extern SLinkList<CInstance*> s_dirty_list;
extern MyTree*               g_tree;

// ============================================================================
// Collision broadphase & event dispatch API (Run_Handle_Collision.cpp)
// ============================================================================

void push_back(SCollision sc);
bool collisionResult(CInstance* other, void* _context);
void processCollision(SCollision* _pair);

void CleanCollisions();
void CollisionMarkDirty(CInstance* ci);
void CollisionMarkTest(CInstance* ci);
void CollisionRemove(CInstance* ci);
bool CollisionIsRemoved(CInstance* ci);
void CollisionUpdate(CInstance* pInstance, YYRECT& bb);
void CollisionInsert(CInstance* pInstance);
void RebuildTree();
void UpdateTree();
void HandleCollision();

#endif // __RUN_HANDLE_COLLISION_H__
