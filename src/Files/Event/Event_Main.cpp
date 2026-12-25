// ============================================================================
// Files/Event/Event_Main.cpp
// ============================================================================

#include <stdint.h>
#include "Files/Event/Event_Main.h"
#include "Files/Event/Event_Class.h"
#include "Files/LLVM/YYGML.h"
#include "Platform/Hash.h"
#include "Platform/OLinkedList.h"
#include "Platform/LinkedList.h"
#include "Platform/SLinkedList.h"
#include "Files/Platform/cARRAY_STRUCTURE.h"
#include "Files/Platform/cARRAY_CLASS.h"


#include "Files/Object/Object_Class.h"


#include "Files/Object/Object_Main.h"


#include "Files/Instance/Instance_Class.h"


#include "Files/Room/Room_Class.h"


#include "Files/TimeLine/TimeLine_Class.h"


#include "Files/TimeLine/TimeLine_Main.h"


#include "Files/Script/Script_Main.h"


#include "Files/Code/Code_Error.h"


#include "Files/Run/Run_Global.h"


// ============================================================================
// Find_Event (Event_Main.cpp:537-588)
// Walks the object's inheritance chain for (etype, enumb). For collision
// events, if no direct match is found, also walks the target object's parent
// chain and re-checks the receiver's inheritance chain for each ancestor.
// ============================================================================

CEvent* Find_Event(int objind, int etype, int enumb, int& actualobjind)
{
    actualobjind = objind;
    CObjectGM* obj = Object_Data(objind);
    while (obj != NULL)
    {
        CEvent* Result = obj->GetEventDirect(etype, enumb);
        if (Result != NULL)
        {
            return Result;
        }

        if ((obj->GetParent() >= 0) && Object_Exists(obj->GetParent()))
        {
            actualobjind = obj->GetParent();
            obj = Object_Data(obj->GetParent());
        }
        else
        {
            obj = NULL;
        }
    }

    if ((etype == EVENT_COLLISION) && Object_Exists(enumb))
    {
        enumb = Object_Data(enumb)->GetParent();
        while ((enumb >= 0) && Object_Exists(enumb))
        {
            actualobjind = objind;
            obj = Object_Data(objind);
            while (obj != NULL)
            {
                CEvent* Result = obj->GetEventDirect(EVENT_COLLISION, enumb);
                if (Result != NULL)
                {
                    return Result;
                }

                if ((obj->GetParent() >= 0) && Object_Exists(obj->GetParent()))
                {
                    actualobjind = obj->GetParent();
                    obj = Object_Data(obj->GetParent());
                }
                else
                {
                    obj = NULL;
                }
            }
            enumb = Object_Data(enumb)->GetParent();
        }
    }

    return NULL;
}

// ============================================================================
// Perform_Event_TimeLine (Event_Main.cpp:622-667)
// Executes a single timeline moment event or script (encoded as a LSB-tagged
// script index when bit 0 of the CEvent* pointer is set).
// ============================================================================

void Perform_Event_TimeLine(CInstance* self, CInstance* other, int tlind, int evind)
{
    if (New_Room != -1)
    {
        return;
    }

    CTimeLine* tl = TimeLine_Data(tlind);
    if (tl == NULL)
    {
        return;
    }

    CEvent* evnt = tl->GetEvent(evind);
    if (evnt == NULL)
    {
        return;
    }

    int oldobj  = Current_Object;
    int oldtype = Current_Event_Type;
    int oldnumb = Current_Event_Number;

    Current_Object       = tlind;
    Current_Event_Type   = 100000;
    Current_Event_Number = tl->GetStep(evind);

    intptr_t iEvent = (intptr_t)evnt;
    if ((iEvent & 1) != 0)
    {
        RValue res;
        Script_Perform((int)(iEvent >> 1), self, other, 0, &res, NULL);
    }
    else
    {
        evnt->Execute(self, other);
    }

    Current_Object       = oldobj;
    Current_Event_Type   = oldtype;
    Current_Event_Number = oldnumb;
}

// ============================================================================
// Perform_Event_Object_ASync (Event_Main.cpp:684-716)
// Dispatches an event on an explicit object index with recursion depth guard.
// ============================================================================

void Perform_Event_Object_ASync(CInstance* self, CInstance* other, int objind, int etype, int enumb)
{
    int actualobjind = 0;
    CEvent* evnt = Find_Event(objind, etype, enumb, actualobjind);
    if (evnt == NULL)
    {
        return;
    }

    static int count = 0;
    if (count++ < 32)
    {
        int oldobj  = Current_Object;
        int oldtype = Current_Event_Type;
        int oldnumb = Current_Event_Number;

        Current_Object       = actualobjind;
        Current_Event_Type   = etype;
        Current_Event_Number = enumb;

        evnt->Execute(self, other);

        Current_Object       = oldobj;
        Current_Event_Type   = oldtype;
        Current_Event_Number = oldnumb;
    }
    else
    {
        Error_Show_Action(
            "PerformEvent recursion depth failure - check for infinite loops, check objects for parenting",
            true);
    }

    --count;
}

// ============================================================================
// Perform_Event_Object (Event_Main.cpp:717-727)
// Guards dispatch against pending room transitions and fatal code errors
// before delegating to Perform_Event_Object_ASync.
// ============================================================================

void Perform_Event_Object(CInstance* self, CInstance* other, int objind, int etype, int enumb)
{
    if ((New_Room != -1) && (etype != EVENT_CLEAN_UP))
    {
        if (!self->GetPersistent() && !Run_Room->GetPersistent())
        {
            return;
        }
        if ((etype != EVENT_CREATE) &&
            (etype != EVENT_DESTROY) &&
            (etype != EVENT_ALARM) &&
            (etype != EVENT_OTHER) &&
            (etype != EVENT_PRE_CREATE))
        {
            return;
        }
    }

    if ((etype == EVENT_CLEAN_UP) && Code_Error_Occured)
    {
        return;
    }

    Perform_Event_Object_ASync(self, other, objind, etype, enumb);
}

// ============================================================================
// Perform_Event (Event_Main.cpp:743-749)
// ============================================================================

void Perform_Event(CInstance* self, CInstance* other, int etype, int enumb)
{
    if (self == NULL)
    {
        return;
    }

    Perform_Event_Object(self, other, self->GetObjectIndex(), etype, enumb);
}

// ============================================================================
// Perform_Event_All (Event_Main.cpp:762-778)
// ============================================================================

void Perform_Event_All(int etype, int enumb)
{
    if ((New_Room == -1) && (Run_Room != NULL))
    {
        OLinkedList<CInstance>::iterator iter = Run_Room->GetIterator();
        for (CInstance* pInst = *iter; pInst != NULL; )
        {
            CInstance* pNext = iter.Next();
            if (!pInst->GetMarked() && !pInst->GetDeactivated())
            {
                Perform_Event_Object(pInst, pInst, pInst->GetObjectIndex(), etype, enumb);
            }
            pInst = pNext;
        }
    }
}
