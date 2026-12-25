// ============================================================================
// Files/Run/Run_Command.cpp
// Runtime collision query commands, instance movement/bouncing/creation/
// destruction helpers, room navigation commands, screenshot, and zip
// extraction.
// ============================================================================

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>

#include "Platform/common.h"
#include "Platform/List.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Base/Linux/ConsoleM.h"
#include "Files/Code/Code_Error.h"
#include "Files/Code/Code_Main.h"
#include "Files/Event/Event_Main.h"
#include "Files/IO/LoadSave.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Option/Option_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Layers.h"
#include "Files/Room/Room_Main.h"
#include "Files/Runner/Runner_Form.h"
#include "Files/Sprite/Sprite_Class.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Run/RTree.h"
#include "Files/Run/Run_Global.h"
#include "Files/Run/Run_Handle_Collision.h"
#include "Files/Run/Run_Command.h"

// ============================================================================
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Networking/NetworkStorage.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/Graphics_API/Graphics.h"
#include <zip.h>

// External declarations owned by Run_Main / Debug / PNG writer / Code
extern List<CInstance*> g_InstanceChangeArray;
extern void             Debug_AddTag(eTagNameType _type, const char* _pFormat, ...);
extern void             YYError(const char* _pFormat, ...);
extern bool             WritePNG32(char* _pFilename, void* _pBuffer, int _width, int _height);

// ============================================================================
// File-scope structs & state (Run_Command.cpp:62-210)
// ============================================================================

struct SCollisionRect
{
    /* +0x0000 */ double     x1;
    /* +0x0008 */ double     y1;
    /* +0x0010 */ double     x2;
    /* +0x0018 */ double     y2;
    /* +0x0020 */ bool       prec;
    /* +0x0021 */ bool       notme;
    /* +0x0024 */ CInstance* orig_inst;
};
YY_LAYOUT_ASSERT(sizeof(SCollisionRect) == 40, "SCollisionRect size mismatch");
YY_LAYOUT_ASSERT(offsetof(SCollisionRect, prec)      == 0x20, "SCollisionRect::prec offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SCollisionRect, notme)     == 0x21, "SCollisionRect::notme offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SCollisionRect, orig_inst) == 0x24, "SCollisionRect::orig_inst offset mismatch");

struct SCollisionLine
{
    /* +0x0000 */ double     x1;
    /* +0x0008 */ double     y1;
    /* +0x0010 */ double     x2;
    /* +0x0018 */ double     y2;
    /* +0x0020 */ bool       prec;
    /* +0x0021 */ bool       notme;
    /* +0x0024 */ CInstance* orig_inst;
};
YY_LAYOUT_ASSERT(sizeof(SCollisionLine) == 40, "SCollisionLine size mismatch");
YY_LAYOUT_ASSERT(offsetof(SCollisionLine, prec)      == 0x20, "SCollisionLine::prec offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SCollisionLine, notme)     == 0x21, "SCollisionLine::notme offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SCollisionLine, orig_inst) == 0x24, "SCollisionLine::orig_inst offset mismatch");

static char tempString[512];

CInstance*  s_instancePtr        = NULL;
static int  s_isMeetingObjectInd = -1;
CDS_List*   s_instanceList       = NULL;
static bool s_result             = false;

static char* StringAndNumber(const char* _str, int _num)
{
    strcpy(tempString, _str);
    _itoa(_num, &tempString[strlen(tempString)], 10);
    return tempString;
}

// ============================================================================
// Command_CollisionPoint (Run_Command.cpp:103)
// ============================================================================

CInstance* Command_CollisionPoint(CInstance* inst, float x, float y, int objectind, bool prec, bool notme, CDS_List* list)
{
    if (objectind == OBJECT_ALL)
    {
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if ((!notme || pInst != inst) && !pInst->GetMarked() && !pInst->GetDeactivated())
            {
                if (pInst->Collision_Point(x, y, prec))
                {
                    if (list == NULL)
                    {
                        return pInst;
                    }
                    RValue val;
                    val.flags = 0;
                    val.kind  = VALUE_PTR;
                    val.ptr   = pInst;
                    list->Add(&val);
                }
            }
            pInst = pNext;
        }
        return NULL;
    }
    else if (objectind > 99999)
    {
        if (notme && inst->GetID() == objectind)
        {
            return NULL;
        }
        CInstance* pInst = CInstance::Find(objectind);
        if (pInst != NULL && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if (pInst->Collision_Point(x, y, prec))
            {
                if (list == NULL)
                {
                    return pInst;
                }
                RValue val;
                val.flags = 0;
                val.kind  = VALUE_PTR;
                val.ptr   = pInst;
                list->Add(&val);
            }
        }
        return NULL;
    }
    else
    {
        CObjectGM* pObj = Object_Data(objectind);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            CInstance* pInst = *it;
            while (pInst != NULL)
            {
                CInstance* pNext = it.Next();
                if ((!notme || pInst != inst) && !pInst->GetMarked() && !pInst->GetDeactivated())
                {
                    if (pInst->Collision_Point(x, y, prec))
                    {
                        if (list == NULL)
                        {
                            return pInst;
                        }
                        RValue val;
                        val.flags = 0;
                        val.kind  = VALUE_PTR;
                        val.ptr   = pInst;
                        list->Add(&val);
                    }
                }
                pInst = pNext;
            }
        }
        return NULL;
    }
}

// ============================================================================
// collisionResultCollisionRect (Run_Command.cpp:213)
// ============================================================================

static bool collisionResultCollisionRect(CInstance* inst2, void* _context)
{
    if (inst2->GetMarked() || inst2->GetDeactivated() || inst2->m_kind != 1)
    {
        return true;
    }

    if (s_isMeetingObjectInd != OBJECT_ALL)
    {
        if (s_isMeetingObjectInd > 99999)
        {
            if (inst2->GetID() != s_isMeetingObjectInd)
            {
                return true;
            }
        }
        else
        {
            if (s_isMeetingObjectInd < 0)
            {
                dbg_csol.Output("not sure if this should happen");
            }
            if (inst2->m_pObject->GetID() != s_isMeetingObjectInd && !inst2->m_pObject->IsDecendentOf(s_isMeetingObjectInd))
            {
                return true;
            }
        }
    }

    SCollisionRect* pRect = (SCollisionRect*)_context;
    if (!pRect->notme || pRect->orig_inst != inst2)
    {
        if (inst2->Collision_Rectangle((float)pRect->x1, (float)pRect->y1, (float)pRect->x2, (float)pRect->y2, pRect->prec))
        {
            if (s_instanceList != NULL)
            {
                RValue val;
                val.flags = 0;
                val.kind  = VALUE_PTR;
                val.ptr   = inst2;
                s_instanceList->Add(&val);
            }
            else
            {
                s_instancePtr = inst2;
                return false;
            }
        }
    }
    return true;
}

// ============================================================================
// ShouldUseFastCollision (Run_Command.cpp:601)
// ============================================================================

int ShouldUseFastCollision(int objectind, CObjectGM** pObj)
{
    if (objectind <= 99999 && option_use_fast_collision)
    {
        if (objectind == OBJECT_ALL)
        {
            return COLLISION_USE_TREE_COLLISION;
        }
        CObjectGM* obj = Object_Data(objectind);
        *pObj = obj;
        if (obj == NULL)
        {
            return COLLISION_NONE_POSSIBLE;
        }
        if (obj->GetRecursiveInstanceCount() >= g_tree->Depth())
        {
            return COLLISION_USE_TREE_COLLISION;
        }
    }
    return COLLISION_USE_ORIGINAL_COLLISION;
}

// ============================================================================
// Command_CollisionRectangle (Run_Command.cpp:264)
// ============================================================================

CInstance* Command_CollisionRectangle(CInstance* inst, float x1, float y1, float x2, float y2, int objectind, bool prec, bool notme, CDS_List* list)
{
    CObjectGM* pObj = NULL;
    int colMode = ShouldUseFastCollision(objectind, &pObj);
    if (colMode == COLLISION_NONE_POSSIBLE)
    {
        return NULL;
    }

    if (colMode == COLLISION_USE_TREE_COLLISION)
    {
        UpdateTree();
        s_instancePtr  = NULL;
        s_instanceList = list;
        if (notme && inst->GetID() == objectind)
        {
            return NULL;
        }
        s_isMeetingObjectInd = objectind;

        SCollisionRect ctx;
        ctx.x1        = (double)x1;
        ctx.y1        = (double)y1;
        ctx.x2        = (double)x2;
        ctx.y2        = (double)y2;
        ctx.prec      = prec;
        ctx.notme     = notme;
        ctx.orig_inst = inst;

        int rmin[2];
        int rmax[2];
        rmin[0] = (int)fminf(x1, x2);
        rmax[0] = (int)fmaxf(x1, x2);
        rmin[1] = (int)fminf(y1, y2);
        rmax[1] = (int)fmaxf(y1, y2);

        g_tree->Search(rmin, rmax, collisionResultCollisionRect, &ctx);
        return s_instancePtr;
    }

    if (objectind == OBJECT_ALL)
    {
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if ((!notme || pInst != inst) && !pInst->GetMarked() && !pInst->GetDeactivated())
            {
                if (pInst->Collision_Rectangle(x1, y1, x2, y2, prec))
                {
                    if (list == NULL)
                    {
                        return pInst;
                    }
                    RValue val;
                    val.flags = 0;
                    val.kind  = VALUE_PTR;
                    val.ptr   = pInst;
                    list->Add(&val);
                }
            }
            pInst = pNext;
        }
        return NULL;
    }
    else if (objectind > 99999)
    {
        if (notme && inst->GetID() == objectind)
        {
            return NULL;
        }
        CInstance* pInst = CInstance::Find(objectind);
        if (pInst != NULL && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if (pInst->Collision_Rectangle(x1, y1, x2, y2, prec))
            {
                if (list == NULL)
                {
                    return pInst;
                }
                RValue val;
                val.flags = 0;
                val.kind  = VALUE_PTR;
                val.ptr   = pInst;
                list->Add(&val);
            }
        }
        return NULL;
    }
    else
    {
        if (pObj == NULL)
        {
            pObj = Object_Data(objectind);
        }
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            CInstance* pInst = *it;
            while (pInst != NULL)
            {
                CInstance* pNext = it.Next();
                if ((!notme || pInst != inst) && !pInst->GetMarked() && !pInst->GetDeactivated())
                {
                    if (pInst->Collision_Rectangle(x1, y1, x2, y2, prec))
                    {
                        if (list == NULL)
                        {
                            return pInst;
                        }
                        RValue val;
                        val.flags = 0;
                        val.kind  = VALUE_PTR;
                        val.ptr   = pInst;
                        list->Add(&val);
                    }
                }
                pInst = pNext;
            }
        }
        return NULL;
    }
}

// ============================================================================
// Command_CollisionEllipse (Run_Command.cpp:447)
// ============================================================================

CInstance* Command_CollisionEllipse(CInstance* inst, float x1, float y1, float x2, float y2, int objectind, bool prec, bool notme, CDS_List* list)
{
    if (objectind == OBJECT_ALL)
    {
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if ((!notme || pInst != inst) && !pInst->GetMarked() && !pInst->GetDeactivated())
            {
                if (pInst->Collision_Ellipse(x1, y1, x2, y2, prec))
                {
                    if (list == NULL)
                    {
                        return pInst;
                    }
                    RValue val;
                    val.flags = 0;
                    val.kind  = VALUE_PTR;
                    val.ptr   = pInst;
                    list->Add(&val);
                }
            }
            pInst = pNext;
        }
        return NULL;
    }
    else if (objectind > 99999)
    {
        if (notme && inst->GetID() == objectind)
        {
            return NULL;
        }
        CInstance* pInst = CInstance::Find(objectind);
        if (pInst != NULL && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if (pInst->Collision_Ellipse(x1, y1, x2, y2, prec))
            {
                if (list == NULL)
                {
                    return pInst;
                }
                RValue val;
                val.flags = 0;
                val.kind  = VALUE_PTR;
                val.ptr   = pInst;
                list->Add(&val);
            }
        }
        return NULL;
    }
    else
    {
        CObjectGM* pObj = Object_Data(objectind);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            CInstance* pInst = *it;
            while (pInst != NULL)
            {
                CInstance* pNext = it.Next();
                if ((!notme || pInst != inst) && !pInst->GetMarked() && !pInst->GetDeactivated())
                {
                    if (pInst->Collision_Ellipse(x1, y1, x2, y2, prec))
                    {
                        if (list == NULL)
                        {
                            return pInst;
                        }
                        RValue val;
                        val.flags = 0;
                        val.kind  = VALUE_PTR;
                        val.ptr   = pInst;
                        list->Add(&val);
                    }
                }
                pInst = pNext;
            }
        }
        return NULL;
    }
}

// ============================================================================
// collisionResultCollisionLine (Run_Command.cpp:547)
// ============================================================================

static bool collisionResultCollisionLine(CInstance* inst2, void* _context)
{
    if (inst2->GetMarked() || inst2->GetDeactivated() || inst2->m_kind != 1)
    {
        return true;
    }

    if (s_isMeetingObjectInd != OBJECT_ALL)
    {
        if (s_isMeetingObjectInd > 99999)
        {
            if (inst2->GetID() != s_isMeetingObjectInd)
            {
                return true;
            }
        }
        else
        {
            if (s_isMeetingObjectInd < 0)
            {
                dbg_csol.Output("not sure if this should happen");
            }
            if (inst2->m_pObject->GetID() != s_isMeetingObjectInd && !inst2->m_pObject->IsDecendentOf(s_isMeetingObjectInd))
            {
                return true;
            }
        }
    }

    SCollisionLine* pLine = (SCollisionLine*)_context;
    if (!pLine->notme || pLine->orig_inst != inst2)
    {
        if (inst2->Collision_Line((float)pLine->x1, (float)pLine->y1, (float)pLine->x2, (float)pLine->y2, pLine->prec))
        {
            if (s_instanceList != NULL)
            {
                RValue val;
                val.flags = 0;
                val.kind  = VALUE_PTR;
                val.ptr   = inst2;
                s_instanceList->Add(&val);
            }
            else
            {
                s_instancePtr = inst2;
                return false;
            }
        }
    }
    return true;
}

// ============================================================================
// Command_CollisionLine (Run_Command.cpp:626)
// ============================================================================

CInstance* Command_CollisionLine(CInstance* inst, float x1, float y1, float x2, float y2, int objectind, bool prec, bool notme, CDS_List* list)
{
    CObjectGM* pObj = NULL;
    int colMode = ShouldUseFastCollision(objectind, &pObj);
    if (colMode == COLLISION_NONE_POSSIBLE)
    {
        return NULL;
    }

    if (colMode == COLLISION_USE_TREE_COLLISION)
    {
        UpdateTree();
        s_instancePtr        = NULL;
        s_instanceList       = list;
        s_isMeetingObjectInd = objectind;

        SCollisionLine ctx;
        ctx.x1        = (double)x1;
        ctx.y1        = (double)y1;
        ctx.x2        = (double)x2;
        ctx.y2        = (double)y2;
        ctx.prec      = prec;
        ctx.notme     = notme;
        ctx.orig_inst = inst;

        g_tree->SearchLine((int)x1, (int)y1, (int)x2, (int)y2, collisionResultCollisionLine, &ctx);
        return s_instancePtr;
    }

    if (objectind == OBJECT_ALL)
    {
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if ((!notme || pInst != inst) && !pInst->GetMarked() && !pInst->GetDeactivated())
            {
                if (pInst->Collision_Line(x1, y1, x2, y2, prec))
                {
                    if (list == NULL)
                    {
                        return pInst;
                    }
                    RValue val;
                    val.flags = 0;
                    val.kind  = VALUE_PTR;
                    val.ptr   = pInst;
                    list->Add(&val);
                }
            }
            pInst = pNext;
        }
        return NULL;
    }
    else if (objectind > 99999)
    {
        if (notme && inst->GetID() == objectind)
        {
            return NULL;
        }
        CInstance* pInst = CInstance::Find(objectind);
        if (pInst != NULL && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if (pInst->Collision_Line(x1, y1, x2, y2, prec))
            {
                if (list == NULL)
                {
                    return pInst;
                }
                RValue val;
                val.flags = 0;
                val.kind  = VALUE_PTR;
                val.ptr   = pInst;
                list->Add(&val);
            }
        }
        return NULL;
    }
    else
    {
        if (pObj == NULL)
        {
            pObj = Object_Data(objectind);
        }
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            CInstance* pInst = *it;
            while (pInst != NULL)
            {
                CInstance* pNext = it.Next();
                if ((!notme || pInst != inst) && !pInst->GetMarked() && !pInst->GetDeactivated())
                {
                    if (pInst->Collision_Line(x1, y1, x2, y2, prec))
                    {
                        if (list == NULL)
                        {
                            return pInst;
                        }
                        RValue val;
                        val.flags = 0;
                        val.kind  = VALUE_PTR;
                        val.ptr   = pInst;
                        list->Add(&val);
                    }
                }
                pInst = pNext;
            }
        }
        return NULL;
    }
}

// ============================================================================
// Command_InstanceNumber (Run_Command.cpp:800)
// ============================================================================

int Command_InstanceNumber(int objectind)
{
    int count = 0;
    if (objectind == OBJECT_ALL)
    {
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                ++count;
            }
            pInst = pNext;
        }
    }
    else if (objectind > 99999)
    {
        CInstance* pInst = CInstance::Find(objectind);
        if (pInst != NULL && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            return 1;
        }
    }
    else
    {
        CObjectGM* pObj = Object_Data(objectind);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            CInstance* pInst = *it;
            while (pInst != NULL)
            {
                CInstance* pNext = it.Next();
                if (!pInst->GetMarked() && !pInst->GetDeactivated())
                {
                    ++count;
                }
                pInst = pNext;
            }

            for (int i = 0; i < g_InstanceChangeArray.Count; ++i)
            {
                CInstance* pChanged = g_InstanceChangeArray.m_pArray[i];
                if (pChanged->GetObjectIndex() == objectind && !pChanged->GetMarked() && !pChanged->GetDeactivated())
                {
                    ++count;
                }
            }
        }
    }
    return count;
}

// ============================================================================
// Command_InstancePosition (Run_Command.cpp:869)
// ============================================================================

CInstance* Command_InstancePosition(float x, float y, int objectind, CDS_List* list)
{
    if (objectind == OBJECT_ALL)
    {
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                if (pInst->Collision_Point(x, y, true))
                {
                    if (list == NULL)
                    {
                        return pInst;
                    }
                    RValue val;
                    val.flags = 0;
                    val.kind  = VALUE_PTR;
                    val.ptr   = pInst;
                    list->Add(&val);
                }
            }
            pInst = pNext;
        }
        return NULL;
    }
    else if (objectind > 99999)
    {
        CInstance* pInst = CInstance::Find(objectind);
        if (pInst != NULL && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if (pInst->Collision_Point(x, y, true))
            {
                if (list == NULL)
                {
                    return pInst;
                }
                RValue val;
                val.flags = 0;
                val.kind  = VALUE_PTR;
                val.ptr   = pInst;
                list->Add(&val);
            }
        }
        return NULL;
    }
    else
    {
        CObjectGM* pObj = Object_Data(objectind);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            CInstance* pInst = *it;
            while (pInst != NULL)
            {
                CInstance* pNext = it.Next();
                if (!pInst->GetMarked() && !pInst->GetDeactivated())
                {
                    if (pInst->Collision_Point(x, y, true))
                    {
                        if (list == NULL)
                        {
                            return pInst;
                        }
                        RValue val;
                        val.flags = 0;
                        val.kind  = VALUE_PTR;
                        val.ptr   = pInst;
                        list->Add(&val);
                    }
                }
                pInst = pNext;
            }
        }
        return NULL;
    }
}

// ============================================================================
// Command_InstanceNearest (Run_Command.cpp:948)
// ============================================================================

CInstance* Command_InstanceNearest(float x, float y, int objectind)
{
    CInstance* pBest = NULL;
    if (objectind == OBJECT_ALL)
    {
        float bestDistSq = FLT_MAX;
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                float dx = pInst->GetX() - x;
                float dy = pInst->GetY() - y;
                float distSq = dx * dx + dy * dy;
                if (distSq < bestDistSq)
                {
                    bestDistSq = distSq;
                    pBest = pInst;
                }
            }
            pInst = pNext;
        }
    }
    else if (objectind <= 99999)
    {
        CObjectGM* pObj = Object_Data(objectind);
        if (pObj != NULL)
        {
            float bestDistSq = FLT_MAX;
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            CInstance* pInst = *it;
            while (pInst != NULL)
            {
                CInstance* pNext = it.Next();
                if (!pInst->GetMarked() && !pInst->GetDeactivated())
                {
                    float dx = pInst->GetX() - x;
                    float dy = pInst->GetY() - y;
                    float distSq = dx * dx + dy * dy;
                    if (distSq < bestDistSq)
                    {
                        bestDistSq = distSq;
                        pBest = pInst;
                    }
                }
                pInst = pNext;
            }
        }
    }
    return pBest;
}

// ============================================================================
// Command_InstanceFurthest (Run_Command.cpp:1007)
// ============================================================================

CInstance* Command_InstanceFurthest(float x, float y, int objectind)
{
    CInstance* pBest = NULL;
    if (objectind == OBJECT_ALL)
    {
        float bestDistSq = -1.0f;
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                float dx = pInst->GetX() - x;
                float dy = pInst->GetY() - y;
                float distSq = dx * dx + dy * dy;
                if (distSq > bestDistSq)
                {
                    bestDistSq = distSq;
                    pBest = pInst;
                }
            }
            pInst = pNext;
        }
    }
    else if (objectind <= 99999)
    {
        CObjectGM* pObj = Object_Data(objectind);
        if (pObj != NULL)
        {
            float bestDistSq = -1.0f;
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            CInstance* pInst = *it;
            while (pInst != NULL)
            {
                CInstance* pNext = it.Next();
                if (!pInst->GetMarked() && !pInst->GetDeactivated())
                {
                    float dx = pInst->GetX() - x;
                    float dy = pInst->GetY() - y;
                    float distSq = dx * dx + dy * dy;
                    if (distSq > bestDistSq)
                    {
                        bestDistSq = distSq;
                        pBest = pInst;
                    }
                }
                pInst = pNext;
            }
        }
    }
    return pBest;
}

// ============================================================================
// collisionResultInstancePlace (Run_Command.cpp:1059)
// ============================================================================

static bool collisionResultInstancePlace(CInstance* inst2, void* _context)
{
    CInstance* inst = (CInstance*)_context;
    if (inst2 == inst || inst2->GetMarked() || inst2->GetDeactivated() || inst2->m_kind != 1)
    {
        return true;
    }

    if (s_isMeetingObjectInd != OBJECT_ALL)
    {
        if (s_isMeetingObjectInd > 99999)
        {
            if (inst2->GetID() != s_isMeetingObjectInd)
            {
                return true;
            }
        }
        else
        {
            if (s_isMeetingObjectInd < 0)
            {
                dbg_csol.Output("Not sure if this should happen");
            }
            if (inst2->m_pObject->GetID() != s_isMeetingObjectInd && !inst2->m_pObject->IsDecendentOf(s_isMeetingObjectInd))
            {
                return true;
            }
        }
    }

    if (inst2->Collision_Instance(inst, true))
    {
        if (s_instanceList != NULL)
        {
            RValue val;
            val.flags = 0;
            val.kind  = VALUE_PTR;
            val.ptr   = inst2;
            s_instanceList->Add(&val);
        }
        else
        {
            s_instancePtr = inst2;
            return false;
        }
    }
    return true;
}

// ============================================================================
// Command_InstancePlace (Run_Command.cpp:1113)
// ============================================================================

CInstance* Command_InstancePlace(CInstance* inst, float x, float y, int objectind, CDS_List* list)
{
    CObjectGM* pObj = NULL;
    int colMode = ShouldUseFastCollision(objectind, &pObj);
    if (colMode == COLLISION_NONE_POSSIBLE)
    {
        return NULL;
    }

    if (colMode == COLLISION_USE_TREE_COLLISION)
    {
        UpdateTree();

        float oldx = inst->GetX();
        float oldy = inst->GetY();
        inst->SetPosition(x, y);
        if (inst->GetDirtyBBox())
        {
            inst->Compute_BoundingBox(false);
        }

        int rmin[2];
        int rmax[2];
        rmin[0] = yymin(inst->i_bbox.left, inst->i_bbox.right);
        rmin[1] = yymin(inst->i_bbox.top, inst->i_bbox.bottom);
        rmax[0] = yymax(inst->i_bbox.left, inst->i_bbox.right);
        rmax[1] = yymax(inst->i_bbox.top, inst->i_bbox.bottom);

        s_instancePtr        = NULL;
        s_instanceList       = list;
        s_isMeetingObjectInd = objectind;

        g_tree->Search(rmin, rmax, collisionResultInstancePlace, inst);
        inst->SetPosition(oldx, oldy);
        return s_instancePtr;
    }

    CInstance* pResult = NULL;
    float oldx = inst->GetX();
    float oldy = inst->GetY();
    inst->SetPosition(x, y);

    if (objectind == OBJECT_ALL)
    {
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                if (pInst->Collision_Instance(inst, true))
                {
                    pResult = pInst;
                    break;
                }
            }
            pInst = pNext;
        }
    }
    else if (objectind > 99999)
    {
        CInstance* pInst = CInstance::Find(objectind);
        if (pInst != NULL && !pInst->GetMarked() && !pInst->GetDeactivated())
        {
            if (pInst->Collision_Instance(inst, true))
            {
                if (list != NULL)
                {
                    RValue val;
                    val.flags = 0;
                    val.kind  = VALUE_PTR;
                    val.ptr   = pInst;
                    list->Add(&val);
                }
                else
                {
                    pResult = pInst;
                }
            }
        }
    }
    else
    {
        if (pObj == NULL)
        {
            pObj = Object_Data(objectind);
        }
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            CInstance* pInst = *it;
            while (pInst != NULL)
            {
                CInstance* pNext = it.Next();
                if (!pInst->GetMarked() && !pInst->GetDeactivated())
                {
                    if (pInst->Collision_Instance(inst, true))
                    {
                        if (list != NULL)
                        {
                            RValue val;
                            val.flags = 0;
                            val.kind  = VALUE_PTR;
                            val.ptr   = pInst;
                            list->Add(&val);
                        }
                        else
                        {
                            pResult = pInst;
                            break;
                        }
                    }
                }
                pInst = pNext;
            }
        }
    }

    inst->SetPosition(oldx, oldy);
    return pResult;
}

// ============================================================================
// collisionResultIsEmpty / Command_IsEmpty (Run_Command.cpp:1239-1340)
// ============================================================================

static bool collisionResultIsEmpty(CInstance* inst2, void* _context)
{
    CInstance* inst = (CInstance*)_context;
    if (!CollisionIsRemoved(inst2)
        && !inst2->GetMarked()
        && !inst2->GetDeactivated()
        && inst2->m_kind == 1
        && inst2->GetID() != inst->GetID()
        && inst2->Collision_Instance(inst, true))
    {
        s_result = false;
        return false;
    }
    return true;
}

bool Command_IsEmpty(CInstance* inst, float x, float y)
{
    if (option_use_fast_collision)
    {
        UpdateTree();
        float oldx = inst->GetX();
        float oldy = inst->GetY();
        inst->SetPosition(x, y);
        if (inst->GetDirtyBBox())
        {
            inst->Compute_BoundingBox(true);
        }

        int rmin[2];
        int rmax[2];
        rmin[0] = yymin(inst->i_bbox.left, inst->i_bbox.right);
        rmin[1] = yymin(inst->i_bbox.top, inst->i_bbox.bottom);
        rmax[0] = yymax(inst->i_bbox.left, inst->i_bbox.right);
        rmax[1] = yymax(inst->i_bbox.top, inst->i_bbox.bottom);

        s_result = true;
        g_tree->Search(rmin, rmax, collisionResultIsEmpty, inst);
        inst->SetPosition(oldx, oldy);
        return s_result;
    }
    else
    {
        float oldx = inst->GetX();
        float oldy = inst->GetY();
        inst->SetPosition(x, y);

        bool result = true;
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (pInst->Collision_Instance(inst, true))
            {
                result = false;
                break;
            }
            pInst = pNext;
        }
        inst->SetPosition(oldx, oldy);
        return result;
    }
}

// ============================================================================
// collisionResultIsFree / Command_IsFree (Run_Command.cpp:1344-1450)
// ============================================================================

static bool collisionResultIsFree(CInstance* inst2, void* _context)
{
    CInstance* inst = (CInstance*)_context;
    if (!CollisionIsRemoved(inst2)
        && !inst2->GetMarked()
        && !inst2->GetDeactivated()
        && inst2->m_kind == 1
        && inst2->GetID() != inst->GetID()
        && inst2->GetSolid()
        && inst2->Collision_Instance(inst, true))
    {
        s_result = false;
        return false;
    }
    return true;
}

bool Command_IsFree(CInstance* inst, float x, float y)
{
    if (option_use_fast_collision)
    {
        UpdateTree();
        float oldx = inst->GetX();
        float oldy = inst->GetY();
        inst->SetPosition(x, y);
        if (inst->GetDirtyBBox())
        {
            inst->Compute_BoundingBox(true);
        }

        int rmin[2];
        int rmax[2];
        rmin[0] = yymin(inst->i_bbox.left, inst->i_bbox.right);
        rmin[1] = yymin(inst->i_bbox.top, inst->i_bbox.bottom);
        rmax[0] = yymax(inst->i_bbox.left, inst->i_bbox.right);
        rmax[1] = yymax(inst->i_bbox.top, inst->i_bbox.bottom);

        s_result = true;
        g_tree->Search(rmin, rmax, collisionResultIsFree, inst);
        inst->SetPosition(oldx, oldy);
        return s_result;
    }
    else
    {
        float oldx = inst->GetX();
        float oldy = inst->GetY();
        inst->SetPosition(x, y);

        bool result = true;
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (pInst->GetSolid() && pInst->Collision_Instance(inst, true))
            {
                result = false;
                break;
            }
            pInst = pNext;
        }
        inst->SetPosition(oldx, oldy);
        return result;
    }
}

// ============================================================================
// Command_IsMeeting (Run_Command.cpp:1453)
// ============================================================================

bool Command_IsMeeting(CInstance* inst, int objectind, float x, float y)
{
    return Command_InstancePlace(inst, x, y, objectind, NULL) != NULL;
}

// ============================================================================
// Command_Snap / Command_Wrap / Command_MoveTowards (Run_Command.cpp:1459-1518)
// ============================================================================

void Command_Snap(CInstance* inst, float hsnap, float vsnap)
{
    float nx = inst->GetX();
    float ny = inst->GetY();
    if (hsnap > 0.0f)
    {
        nx = (float)lrint((double)(nx / hsnap)) * hsnap;
    }
    if (vsnap > 0.0f)
    {
        ny = (float)lrint((double)(inst->GetY() / vsnap)) * vsnap;
    }
    inst->SetPosition(nx, ny);
}

void Command_Wrap(CInstance* inst, bool hor, bool vert)
{
    float sprW = 0.0f;
    float sprH = 0.0f;
    if (Sprite_Exists(inst->GetSpriteIndex()))
    {
        sprW = (float)Sprite_Data(inst->GetSpriteIndex())->GetWidth()  * inst->GetImageScaleX();
        sprH = (float)Sprite_Data(inst->GetSpriteIndex())->GetHeight() * inst->GetImageScaleY();
    }

    if (hor)
    {
        if (inst->GetHspeed() < 0.0f && inst->GetX() < 0.0f)
        {
            inst->SetPosition(inst->GetX() + (float)Run_Room->GetWidth() + sprW, inst->GetY());
        }
        if (inst->GetHspeed() > 0.0f && inst->GetX() >= (float)Run_Room->GetWidth())
        {
            inst->SetPosition(inst->GetX() - (float)Run_Room->GetWidth() - sprW, inst->GetY());
        }
    }

    if (vert)
    {
        if (inst->GetVspeed() < 0.0f && inst->GetY() < 0.0f)
        {
            inst->SetPosition(inst->GetX(), inst->GetY() + (float)Run_Room->GetHeight() + sprH);
        }
        if (inst->GetVspeed() > 0.0f && inst->GetY() >= (float)Run_Room->GetHeight())
        {
            inst->SetPosition(inst->GetX(), inst->GetY() - (float)Run_Room->GetHeight() - sprH);
        }
    }
}

void Command_MoveTowards(CInstance* inst, float x, float y, float speed)
{
    inst->SetHspeed(x - inst->GetX());
    inst->SetVspeed(y - inst->GetY());
    inst->SetSpeed(speed);
}

// ============================================================================
// Contact_TestFree / Command_MoveContact / Command_MoveOutside
// (Run_Command.cpp:1519-1572)
// ============================================================================

bool Contact_TestFree(CInstance* inst, float x, float y, bool useall)
{
    if (useall)
    {
        return Command_IsEmpty(inst, x, y);
    }
    return Command_IsFree(inst, x, y);
}

void Command_MoveContact(CInstance* inst, float dir, float maxdist, bool useall)
{
    int steps = 1000;
    if (maxdist > 0.0f)
    {
        steps = (int)lrint((double)maxdist);
    }

    float dx = cosf((dir * 3.1415927f) / 180.0f);
    float dy = sinf((dir * 3.1415927f) / 180.0f);

    if (Contact_TestFree(inst, inst->GetX(), inst->GetY(), useall))
    {
        for (int i = 0; i < steps; ++i)
        {
            if (!Contact_TestFree(inst, inst->GetX() + dx, inst->GetY() - dy, useall))
            {
                break;
            }
            inst->SetPosition(inst->GetX() + dx, inst->GetY() - dy);
        }
    }
}

void Command_MoveOutside(CInstance* inst, float dir, float maxdist, bool useall)
{
    int steps = 1000;
    if (maxdist > 0.0f)
    {
        steps = (int)lrint((double)maxdist);
    }

    float dx = (float)cos((double)((dir * 3.1415927f) / 180.0f));
    float dy = (float)sin((double)((dir * 3.1415927f) / 180.0f));

    if (!Contact_TestFree(inst, inst->GetX(), inst->GetY(), useall))
    {
        for (int i = 0; i < steps; ++i)
        {
            inst->SetPosition(inst->GetX() + dx, inst->GetY() - dy);
            if (Contact_TestFree(inst, inst->GetX(), inst->GetY(), useall))
            {
                break;
            }
        }
    }
}

// ============================================================================
// Bounce_Test / Command_Bounce (Run_Command.cpp:1573-1665)
// ============================================================================

bool Bounce_Test(CInstance* inst, float x, float y, bool useall)
{
    if (useall)
    {
        return Command_IsEmpty(inst, x, y);
    }
    return Command_IsFree(inst, x, y);
}

void Command_Bounce(CInstance* inst, bool advanced, bool useall)
{
    bool collided = false;
    if (!Bounce_Test(inst, inst->GetX(), inst->GetY(), useall))
    {
        inst->SetPosition(inst->GetXprevious(), inst->GetYprevious());
        collided = true;
    }

    if (!advanced)
    {
        bool freeH  = Bounce_Test(inst, inst->GetX() + inst->GetHspeed(), inst->GetY(), useall);
        bool freeV  = Bounce_Test(inst, inst->GetX(), inst->GetY() + inst->GetVspeed(), useall);
        bool freeHV = Bounce_Test(inst, inst->GetX() + inst->GetHspeed(), inst->GetY() + inst->GetVspeed(), useall);

        if (freeH && freeV)
        {
            if (!freeHV)
            {
                inst->SetHspeed(-inst->GetHspeed());
                inst->SetVspeed(-inst->GetVspeed());
            }
        }
        else if (!freeH && !freeV)
        {
            inst->SetHspeed(-inst->GetHspeed());
            inst->SetVspeed(-inst->GetVspeed());
        }
        else if (!freeH)
        {
            inst->SetHspeed(-inst->GetHspeed());
        }
        else if (!freeV)
        {
            inst->SetVspeed(-inst->GetVspeed());
        }
    }
    else
    {
        float  dir0 = (float)lrint((double)(inst->GetDirection() / 10.0f)) * 10.0f;
        double oldx = (double)inst->GetX();
        double oldy = (double)inst->GetY();

        float dir1 = dir0;
        for (int i = 1; i < 36; ++i)
        {
            dir1 -= 10.0f;
            float nx = (float)(oldx + (double)inst->GetSpeed() * cos((double)((dir1 * 3.1415927f) / 180.0f)));
            float ny = (float)(oldy - (double)inst->GetSpeed() * sin((double)((dir1 * 3.1415927f) / 180.0f)));
            if (Bounce_Test(inst, nx, ny, useall))
            {
                break;
            }
            collided = true;
        }

        float dir2 = dir0;
        for (int i = 1; i < 36; ++i)
        {
            dir2 += 10.0f;
            float nx = (float)(oldx + (double)inst->GetSpeed() * cos((double)((dir2 * 3.1415927f) / 180.0f)));
            float ny = (float)(oldy - (double)inst->GetSpeed() * sin((double)((dir2 * 3.1415927f) / 180.0f)));
            if (Bounce_Test(inst, nx, ny, useall))
            {
                break;
            }
            collided = true;
        }

        if (collided)
        {
            inst->SetDirection(((dir1 + dir2) + 180.0f) - dir0);
        }
    }
}

// ============================================================================
// Instance creation / destruction / change commands (Run_Command.cpp:1666-1865)
// ============================================================================

CInstance* Command_Create(int objectind, float x, float y)
{
    if (Object_Exists(objectind))
    {
        CInstance* pInst = Run_Room->AddInstance(x, y, objectind);
        Perform_Event(pInst, pInst, EVENT_PRE_CREATE, 0);
        Perform_Event(pInst, pInst, EVENT_CREATE, 0);
        pInst->SetCreated(true);
        return pInst;
    }
    Error_Show_Action(StringAndNumber("Creating instance for non-existing object: ", objectind), false);
    return NULL;
}

CInstance* Command_Create_Depth(int objectind, float x, float y, int depth)
{
    if (Object_Exists(objectind))
    {
        CInstance* pInst = Run_Room->AddInstance(x, y, depth, objectind);
        Perform_Event(pInst, pInst, EVENT_PRE_CREATE, 0);
        Perform_Event(pInst, pInst, EVENT_CREATE, 0);
        pInst->SetCreated(true);
        return pInst;
    }
    Error_Show_Action(StringAndNumber("Creating instance for non-existing object: ", objectind), false);
    return NULL;
}

CInstance* Command_Create_Layer(int objectind, float x, float y, int _layerID)
{
    if (Object_Exists(objectind))
    {
        CLayer* pLayer = CLayerManager::GetLayerFromID(Run_Room, _layerID);
        if (pLayer != NULL)
        {
            CInstance* pInst = Run_Room->AddInstance(x, y, pLayer, objectind);
            Perform_Event(pInst, pInst, EVENT_PRE_CREATE, 0);
            Perform_Event(pInst, pInst, EVENT_CREATE, 0);
            pInst->SetCreated(true);
            return pInst;
        }
        dbg_csol.Output("Specified layer does not exist");
        return NULL;
    }
    Error_Show_Action(StringAndNumber("Creating instance for non-existing object: ", objectind), false);
    return NULL;
}

CInstance* Command_Create_Layer(int objectind, float x, float y, const char* _layerName)
{
    if (Object_Exists(objectind))
    {
        CLayer* pLayer = CLayerManager::GetLayerFromName(Run_Room, _layerName);
        if (pLayer != NULL)
        {
            CInstance* pInst = Run_Room->AddInstance(x, y, pLayer, objectind);
            Perform_Event(pInst, pInst, EVENT_PRE_CREATE, 0);
            Perform_Event(pInst, pInst, EVENT_CREATE, 0);
            pInst->SetCreated(true);
            return pInst;
        }
        YYError("instance_create_layer :: specified layer \"%s\" does not exist", _layerName);
        return NULL;
    }
    Error_Show_Action(StringAndNumber("Creating instance for non-existing object: ", objectind), false);
    return NULL;
}

void Command_Destroy(CInstance* inst)
{
    if (!inst->i_beingDestroyed)
    {
        inst->i_beingDestroyed = true;
        Perform_Event(inst, inst, EVENT_DESTROY, 0);
        Perform_Event(inst, inst, EVENT_CLEAN_UP, 0);
        inst->SetMarked(true);
    }
}

void Command_Change(CInstance* inst, int objectind, bool performevents)
{
    if (Object_Exists(objectind))
    {
        if (inst->GetObjectIndex() != objectind)
        {
            if (performevents)
            {
                if (!inst->i_beingDestroyed)
                {
                    Perform_Event(inst, inst, EVENT_DESTROY, 0);
                    Perform_Event(inst, inst, EVENT_CLEAN_UP, 0);
                }
                inst->ChangeObjectIndex(objectind);
                Perform_Event(inst, inst, EVENT_PRE_CREATE, 0);
                Perform_Event(inst, inst, EVENT_CREATE, 0);
            }
            else
            {
                inst->ChangeObjectIndex(objectind);
            }
        }
    }
    else
    {
        Error_Show_Action(StringAndNumber("Asking to change into non-existing object: ", objectind), false);
    }
}

void Command_DestroyAt(float x, float y)
{
    OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
    CInstance* pInst = *it;
    while (pInst != NULL)
    {
        CInstance* pNext = it.Next();
        if (pInst->Collision_Point(x, y, true))
        {
            Command_Destroy(pInst);
        }
        pInst = pNext;
    }
}

void Command_ChangeAt(float x, float y, int objectind, bool performevents)
{
    if (Object_Exists(objectind))
    {
        OLinkedList<CInstance>::iterator it = Run_Room->m_Active.GetIterator();
        CInstance* pInst = *it;
        while (pInst != NULL)
        {
            CInstance* pNext = it.Next();
            if (pInst->Collision_Point(x, y, true))
            {
                Command_Change(pInst, objectind, performevents);
            }
            pInst = pNext;
        }
    }
    else
    {
        Error_Show_Action(StringAndNumber("Asking to change into non-existing object: ", objectind), false);
    }
}

bool Command_ObjectAt(float x, float y, int objectind)
{
    return Command_InstancePosition(x, y, objectind, NULL) != NULL;
}

void Command_SetSprite(CInstance* inst, int spriteind)
{
    if (Sprite_Exists(spriteind))
    {
        inst->SetSpriteIndex(spriteind);
    }
    else
    {
        Error_Show_Action(StringAndNumber("Setting instance to non-existing sprite: ", spriteind), false);
    }
}

// ============================================================================
// Room transition & game control commands (Run_Command.cpp:1866-1966)
// ============================================================================

void Command_GotoRoom(int room, int trans)
{
    (void)trans;
    New_Room        = room;
    Transition_Kind = 0;
    if (!Room_Exists(New_Room))
    {
        Error_Show_Action(StringAndNumber("Unexisting room number: ", New_Room), true);
        New_Room = ROOM_ABORTGAME;
    }
}

void Command_PreviousRoom(int trans)
{
    (void)trans;
    if (Current_Room == Room_First())
    {
        Error_Show_Action("Moving to previous room before the first room.", true);
        New_Room = ROOM_ABORTGAME;
        return;
    }
    New_Room        = Room_Previous(Current_Room);
    Transition_Kind = 0;
    if (!Room_Exists(New_Room))
    {
        Error_Show_Action(StringAndNumber("Unexisting room number: ", New_Room), true);
        New_Room = ROOM_ABORTGAME;
    }
}

void Command_NextRoom(int trans)
{
    (void)trans;
    if (Current_Room == Room_Last())
    {
        Error_Show_Action("Moving to next room after the last room.", true);
        New_Room = ROOM_ABORTGAME;
        return;
    }
    New_Room        = Room_Next(Current_Room);
    Transition_Kind = 0;
    if (!Room_Exists(New_Room))
    {
        Error_Show_Action(StringAndNumber("Unexisting room number: ", New_Room), true);
        New_Room = ROOM_ABORTGAME;
    }
}

void Command_CurrentRoom(int trans)
{
    (void)trans;
    New_Room        = Current_Room;
    Transition_Kind = 0;
    if (!Room_Exists(New_Room))
    {
        Error_Show_Action(StringAndNumber("Unexisting room number: ", New_Room), true);
        New_Room = ROOM_ABORTGAME;
    }
}

void Command_EndGame()
{
    New_Room = ROOM_ENDOFGAME;
}

void Command_RestartGame()
{
    New_Room = ROOM_RESTARTGAME;
    if (g_isZeus && g_DebugBuild == 0)
    {
        Debug_AddTag(eTagGameEvent, "Game restarted");
    }
}

// ============================================================================
// Command_ScreenShot / Command_Unzip (Run_Command.cpp:1967-2090)
// ============================================================================

void Command_ScreenShot(String fname)
{
    if (fname != NULL && fname[0] != '\0')
    {
        int width  = GR_Window_Get_Region_Width();
        int height = GR_Window_Get_Region_Height();
        uint8* pBuffer = Graphics::GrabScreenRect(width, height, 0, 0, &width, &height);
        if (pBuffer != NULL)
        {
            WritePNG32((char*)fname, pBuffer, width, height);
            MemoryManager::Free(pBuffer);
        }
    }
    else
    {
        Error_Show_Action("Trying to save screen to empty image file name.", false);
    }
}

int Command_Unzip(String _fname, String _targetDir, int _maxFileNames, int _fileNameStrLen, char* _fileNamesExtracted)
{
    struct zip* pZip = zip_open(_fname, 0, NULL);
    if (pZip == NULL)
    {
        dbg_csol.Output("Unable to open %s for decompression\n", _fname);
        return 0;
    }

    int numFiles = zip_get_num_files(pZip);
    for (int i = 0; i < numFiles; ++i)
    {
        const char* pName = zip_get_name(pZip, i, 8);
        if (i < _maxFileNames)
        {
            snprintf(&_fileNamesExtracted[_fileNameStrLen * i], (size_t)(_fileNameStrLen - 1), "%s/%s", _targetDir, pName);
        }

        struct zip_file* pFile = zip_fopen(pZip, pName, 1);
        struct zip_stat st;
        memset(&st, 0, sizeof(st));
        zip_stat(pZip, pName, 1, &st);

        if (st.size != 0)
        {
            char* pMem = (char*)MemoryManager::Alloc((size_t)st.size, __FILE__, __LINE__, true);
            size_t remaining = (size_t)st.size;
            char* pCursor = pMem;
            while (remaining != 0)
            {
                ssize_t nRead = zip_fread(pFile, pCursor, remaining);
                if (nRead != (ssize_t)remaining)
                {
                    printf("read underflow detected");
                }
                if (nRead == 0)
                {
                    break;
                }
                pCursor   += nRead;
                remaining -= (size_t)nRead;
            }
            zip_fclose(pFile);

            char outPath[1024];
            snprintf(outPath, sizeof(outPath) - 1, "%s/%s", _targetDir, pName);
            if (!LoadSave::WriteFile(outPath, pMem, (int)st.size))
            {
                dbg_csol.Output("UNZIP: Failed to write compressed file entry :o");
            }
            MemoryManager::Free(pMem);
        }
    }

    zip_close(pZip);
    return numFiles;
}
