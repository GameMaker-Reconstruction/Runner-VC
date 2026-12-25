// ============================================================================
// Files/Object/Object_Lists.cpp
// ============================================================================

#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Object/Object_Lists.h"

// ----------------------------------------------------------------------------
// External runtime globals
// ----------------------------------------------------------------------------
extern uint64 g_FunctionClassifications;
extern bool   option_use_fast_collision;

// ----------------------------------------------------------------------------
// Module globals (Files/Object/Object_Lists.cpp:23-26)
// ----------------------------------------------------------------------------
DynamicArrayOfInteger  obj_has_event[MAX_EVENT_TYPE + 1][OBJL_MAXITEM + 1];
int                    obj_numb_event[MAX_EVENT_TYPE + 1][OBJL_MAXITEM + 1];
DynamicArrayOfTColPair obj_col_pairs;
int                    obj_col_numb;

// ============================================================================
// Collision pair and per-event object dispatch list builders
// ============================================================================

void CreateColPairs()
{
    obj_col_numb         = 0;
    obj_col_pairs.length = 0;
    obj_col_pairs.arr    = NULL;

    int  numObjects    = Object_Number();
    bool hasPhysicsObj = false;

    for (int i = 0; i < numObjects; ++i)
    {
        if (Object_Exists(i))
        {
            if (Object_Data(i)->GetPhysicsData()->m_physicsObject)
            {
                hasPhysicsObj = true;
                break;
            }
        }
    }

    // Build explicit collision pairs if any physics object exists, if physics
    // function classification bit 57 (0x0200000000000000ULL) is active, or if
    // fast collision mode is disabled.
    if (hasPhysicsObj || ((g_FunctionClassifications & 0x0200000000000000ULL) != 0) || !option_use_fast_collision)
    {
        for (int i = 0; i < numObjects; ++i)
        {
            if (!Object_Exists(i))
            {
                continue;
            }

            CObjectGM* pObjI = Object_Data(i);
            for (int j = 0; j < numObjects; ++j)
            {
                if (pObjI->GetEventRecursive(EVENT_COLLISION, j) != NULL)
                {
                    int  minObj = (i <= j) ? i : j;
                    int  maxObj = (i < j) ? j : i;
                    bool found  = false;

                    for (int k = 0; k < obj_col_pairs.length; ++k)
                    {
                        if ((obj_col_pairs.arr[k].obj1 == minObj) && (obj_col_pairs.arr[k].obj2 == maxObj))
                        {
                            found = true;
                            break;
                        }
                    }

                    if (!found)
                    {
                        if (obj_col_numb >= obj_col_pairs.length)
                        {
                            obj_col_pairs.length = obj_col_numb + 5;
                            MemoryManager::SetLength(
                                (void**)&obj_col_pairs.arr,
                                (size_t)obj_col_pairs.length * sizeof(TColPair),
                                __FILE__,
                                __LINE__);
                        }

                        Object_Data(i)->SetCollision();
                        Object_Data(j)->SetCollision();

                        obj_col_pairs.arr[obj_col_numb].obj1   = i;
                        obj_col_pairs.arr[obj_col_numb].obj2   = j;
                        obj_col_pairs.arr[obj_col_numb].pObj1  = Object_Data(i);
                        obj_col_pairs.arr[obj_col_numb].pObj2  = Object_Data(j);
                        obj_col_pairs.arr[obj_col_numb].active = true;
                        ++obj_col_numb;
                    }
                }
            }
        }
    }
    else
    {
        for (int i = 0; i < numObjects; ++i)
        {
            if (!Object_Exists(i))
            {
                continue;
            }

            CObjectGM* pObjI = Object_Data(i);
            for (int j = 0; j < numObjects; ++j)
            {
                if (pObjI->GetEventRecursive(EVENT_COLLISION, j) != NULL)
                {
                    Object_Data(i)->SetCollision();
                    Object_Data(j)->SetCollision();
                }
            }
        }
    }
}

void CreateList(int etype, int maxev)
{
    memset(obj_numb_event[etype], 0, sizeof(obj_numb_event[etype]));

    for (int enumb = 0; enumb <= maxev; ++enumb)
    {
        for (int i = 0; i < Object_Number(); ++i)
        {
            CObjectGM* pObj = Object_Data(i);
            if ((pObj != NULL) && (pObj->GetEventRecursive(etype, enumb) != NULL))
            {
                if (obj_numb_event[etype][enumb] >= obj_has_event[etype][enumb].length)
                {
                    MemoryManager::SetLength(
                        (void**)&obj_has_event[etype][enumb].arr,
                        (size_t)(obj_numb_event[etype][enumb] + 5) * sizeof(int),
                        __FILE__,
                        __LINE__);
                    obj_has_event[etype][enumb].length += 5;
                }

                obj_has_event[etype][enumb].arr[obj_numb_event[etype][enumb]] = i;
                ++obj_numb_event[etype][enumb];
            }
        }
    }
}

void Create_Object_Lists()
{
    CreateList(EVENT_CREATE, 0);
    CreateList(EVENT_DESTROY, 0);
    CreateList(EVENT_ALARM, 12);
    CreateList(EVENT_STEP, 16);
    memset(obj_numb_event[EVENT_COLLISION], 0, sizeof(obj_numb_event[EVENT_COLLISION]));
    CreateList(EVENT_KEYBOARD, 128);
    CreateList(EVENT_MOUSE, 128);
    CreateList(EVENT_OTHER, 128);
    CreateList(EVENT_DRAW, EVENT_DRAW_POST);
    CreateList(EVENT_KEYPRESS, 128);
    CreateList(EVENT_KEYRELEASE, 128);
    CreateList(EVENT_GESTURE, 128);
    CreateList(EVENT_PRE_CREATE, 0);
    CreateColPairs();
}

void FINALIZE_Object_Lists()
{
    for (int i = 0; i <= MAX_EVENT_TYPE; ++i)
    {
        for (int j = 0; j <= OBJL_MAXITEM; ++j)
        {
            if ((obj_has_event[i][j].arr != NULL) && (obj_has_event[i][j].length > 0))
            {
                MemoryManager::Free(obj_has_event[i][j].arr);
                obj_has_event[i][j].arr    = NULL;
                obj_has_event[i][j].length = 0;
            }
        }
    }

    if (obj_col_pairs.arr != NULL)
    {
        MemoryManager::Free(obj_col_pairs.arr);
        obj_col_pairs.arr = NULL;
    }
}
