// ============================================================================
// Files/Run/Run_Handle_Interaction.cpp
// Keyboard, mouse, joystick, and multi-touch gesture event dispatch, state
// machines (Tap, DoubleTap, Drag, Flick, Pinch, Rotate), and GML gesture API.
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/SLinkedList.h"
#include "Platform/Hash.h"
#include "Files/IO/IO_Main.h"
#include "Files/Event/Event_Class.h"
#include "Files/Event/Event_Main.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Object/Object_Lists.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Run/Run_Handle_Interaction.h"

#include "Files/Debug/Profiler.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Run/Run_Global.h"
#include "Files/Code/Code_Function.h"
#include "Files/Graphics/Graphics_Window.h"


extern int g_Generic_EventData;


extern bool g_Visible;


extern "C" int64 Timing_Time(void);

// ============================================================================
// Constants & file-scope globals (Run_Handle_Interaction.cpp:35, 514-537)
// ============================================================================

static const float GESTURE_PI         = 3.1415927f;
static const float GESTURE_TWO_PI     = 6.2831855f;
static const float GESTURE_DEG_TO_RAD = 0.017453292f;
static const float GESTURE_RAD_TO_DEG = 57.2957763671875f;

static int mousex = 0;
static int mousey = 0;

SLinkedList<CGesture>      g_Gestures;
SLinkedList<CGestureEvent> g_Gesture_Events;
SLinkedList<CTouchAction>  g_TouchActions;

int   g_GestureID = 0;
int   g_TouchUID  = 0;

int64 g_GestureDragTriggerTime                 = 160000;
float g_GestureDragTriggerDistance             = 0.1f;
float g_GestureFlickTriggerSpeed               = 2.0f;

int64 g_GestureDoubleTapTriggerTime            = 100000;
float g_GestureDoubleTapTriggerDistance        = 0.1f;

float g_GesturePinchTriggerDistance            = 0.1f;
float g_GesturePinchPointAngleTowardsThreshold = 45.0f;
float g_GesturePinchPointAngleAwayThreshold    = 45.0f;
float g_GesturePinchVelAngleAwayThreshold      = 45.0f;

int64 g_GestureRotateTriggerTime               = 160000;
float g_GestureRotateTriggerAngle              = 5.0f;

bool  g_GestureUseTapCount                     = true;

// Local and global GM gesture sub-event lookup tables
static const int s_LocalGestureEventMap[eGestureEvent_Num] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12
};

static const int s_GlobalGestureEventMap[eGestureEvent_Num] = {
    64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76
};

// ============================================================================
// Keyboard event handling (Run_Handle_Interaction.cpp:47-197)
// ============================================================================

void HandleKey(int key)
{
    int64 counter = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_KEYBOARD][key]; ++i)
    {
        int objId = obj_has_event[EVENT_KEYBOARD][key].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= counter)
                {
                    Perform_Event(pInst, pInst, EVENT_KEYBOARD, key);
                }
            }
        }
    }
}

void HandleKeyPress(int key)
{
    int64 counter = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_KEYPRESS][key]; ++i)
    {
        int objId = obj_has_event[EVENT_KEYPRESS][key].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= counter)
                {
                    Perform_Event(pInst, pInst, EVENT_KEYPRESS, key);
                }
            }
        }
    }
}

void HandleKeyRelease(int key)
{
    int64 counter = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_KEYRELEASE][key]; ++i)
    {
        int objId = obj_has_event[EVENT_KEYRELEASE][key].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= counter)
                {
                    Perform_Event(pInst, pInst, EVENT_KEYRELEASE, key);
                }
            }
        }
    }
}

void HandleKeyboard()
{
    bool anyPress   = _IO_AnySpecialKeysPressed;
    bool anyDown    = _IO_AnySpecialKeysPressed || _IO_AnySpecialKeysDown;
    bool anyRelease = _IO_AnySpecialKeysReleased;

    for (int i = 8; i < 256; ++i)
    {
        if (_IO_KeyDown[i] || _IO_KeyPressed[i])
        {
            HandleKey(i);
            anyDown = true;
            if (_IO_KeyPressed[i])
            {
                HandleKeyPress(i);
                anyDown  = true;
                anyPress = true;
            }
        }
        if (_IO_KeyReleased[i])
        {
            HandleKeyRelease(i);
            anyRelease = true;
        }
    }

    HandleKey(anyDown ? 1 : 0);
    HandleKeyPress(anyPress ? 1 : 0);
    HandleKeyRelease(anyRelease ? 1 : 0);
}

// ============================================================================
// Mouse & joystick event handling (Run_Handle_Interaction.cpp:198-510)
// ============================================================================

void HandleMouseGlobal(int ind)
{
    int64 counter = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_MOUSE][ind]; ++i)
    {
        int objId = obj_has_event[EVENT_MOUSE][ind].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= counter)
                {
                    Perform_Event(pInst, pInst, EVENT_MOUSE, ind);
                }
            }
        }
    }
}

void HandleButton(int ind)
{
    int64 counter = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_MOUSE][ind]; ++i)
    {
        int objId = obj_has_event[EVENT_MOUSE][ind].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= counter)
                {
                    if (pInst->Collision_Point((float)mousex, (float)mousey, true))
                    {
                        Perform_Event(pInst, pInst, EVENT_MOUSE, ind);
                    }
                }
            }
        }
    }
}

void HandleEnter()
{
    int64 markCounter = CInstance::IncCreateCounter();

    // Update hover state for instances with Mouse Enter (10)
    for (int i = 0; i < obj_numb_event[EVENT_MOUSE][10]; ++i)
    {
        int objId = obj_has_event[EVENT_MOUSE][10].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter < markCounter)
                {
                    pInst->m_CreateCounter = markCounter;
                    int prevState = pInst->m_nMouseOver & 3;
                    bool hit = pInst->Collision_Point((float)mousex, (float)mousey, true);
                    int currState = hit ? 1 : 2;
                    pInst->m_nMouseOver = currState | ((currState ^ prevState) << 2);
                }
            }
        }
    }

    // Update hover state for instances with Mouse Leave (11)
    for (int i = 0; i < obj_numb_event[EVENT_MOUSE][11]; ++i)
    {
        int objId = obj_has_event[EVENT_MOUSE][11].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter < markCounter)
                {
                    pInst->m_CreateCounter = markCounter;
                    int prevState = pInst->m_nMouseOver & 3;
                    bool hit = pInst->Collision_Point((float)mousex, (float)mousey, true);
                    int currState = hit ? 1 : 2;
                    pInst->m_nMouseOver = currState | ((currState ^ prevState) << 2);
                }
            }
        }
    }

    // Dispatch Mouse Enter (10) where newly entered (bits 0 and 2 set: 0x5)
    int64 enterCounter = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_MOUSE][10]; ++i)
    {
        int objId = obj_has_event[EVENT_MOUSE][10].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= enterCounter)
                {
                    if ((pInst->m_nMouseOver & 5) == 5)
                    {
                        Perform_Event(pInst, pInst, EVENT_MOUSE, 10);
                    }
                }
            }
        }
    }

    // Dispatch Mouse Leave (11) where newly left (bits 1 and 3 set: 0xA)
    int64 leaveCounter = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_MOUSE][11]; ++i)
    {
        int objId = obj_has_event[EVENT_MOUSE][11].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= leaveCounter)
                {
                    if ((pInst->m_nMouseOver & 0xA) == 0xA)
                    {
                        Perform_Event(pInst, pInst, EVENT_MOUSE, 11);
                    }
                }
            }
        }
    }
}

void HandleMouse()
{
    CProfiler::ScopeBlock profileBlock(9);

    if (!g_Visible)
    {
        return;
    }

    HandleGestures();
    mousex = GR_Window_Views_Mouse_Get_X(0);
    mousey = GR_Window_Views_Mouse_Get_Y(0);

    if (!g_isZeus)
    {
        bool noButton = true;
        for (int b = 1; b < 4; ++b)
        {
            if (IO_Button_Down(b, 0) || IO_Button_Pressed(b, 0))
            {
                HandleButton(b - 1);
                HandleMouseGlobal(b + 49);
                noButton = false;
            }
        }
        if (noButton)
        {
            HandleButton(3);
        }
    }

    for (int b = 1; b < 4; ++b)
    {
        if (IO_Button_Pressed(b, 0))
        {
            HandleButton(b + 3);
            HandleMouseGlobal(12);
            HandleMouseGlobal(b + 52);
        }
    }

    if (g_isZeus)
    {
        bool noButton = true;
        for (int b = 1; b < 4; ++b)
        {
            if (IO_Button_Down(b, 0) || IO_Button_Pressed(b, 0))
            {
                HandleButton(b - 1);
                HandleMouseGlobal(b + 49);
                noButton = false;
            }
        }
        if (noButton)
        {
            HandleButton(3);
        }
    }

    for (int b = 1; b < 4; ++b)
    {
        if (IO_Button_Released(b, 0))
        {
            HandleButton(b + 6);
            HandleMouseGlobal(13);
            HandleMouseGlobal(b + 55);
        }
    }

    HandleEnter();

    if (IO_Wheel_Up(0))
    {
        HandleMouseGlobal(60);
    }
    if (IO_Wheel_Down(0))
    {
        HandleMouseGlobal(61);
    }
}

void HandleJoy(int ind)
{
    int64 counter = CInstance::IncCreateCounter();
    for (int i = 0; i < obj_numb_event[EVENT_MOUSE][ind]; ++i)
    {
        int objId = obj_has_event[EVENT_MOUSE][ind].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= counter)
                {
                    Perform_Event(pInst, pInst, EVENT_MOUSE, ind);
                }
            }
        }
    }
}

// ============================================================================
// Gesture utility helpers (Run_Handle_Interaction.cpp:539-968)
// ============================================================================

void CleanGestures()
{
    g_Gestures.Clear(eDelete_delete);
    g_Gesture_Events.Clear(eDelete_delete);
}

float ConvertXDPI(float _x)
{
    return _x / GetDPIX();
}

float ConvertYDPI(float _y)
{
    return _y / GetDPIY();
}

float CalcDistInches(int _x, int _y)
{
    float dx = (float)_x / GetDPIX();
    float dy = (float)_y / GetDPIY();
    return sqrtf(dx * dx + dy * dy);
}

void CalcVelocity(float _x0, float _y0, float _x1, float _y1, float _time, float& _out_x, float& _out_y)
{
    if (_time == 0.0f)
    {
        _out_x = 0.0f;
        _out_y = 0.0f;
    }
    else
    {
        _out_x = (_x1 - _x0) / _time;
        _out_y = (_y1 - _y0) / _time;
    }
}

void GetInstanceListWithEventType(int _event_type, int _event_subtype, float _rawx, float _rawy,
                                  int** _out_instanceIDs, int* _out_numInstances, bool _composite)
{
    if (_out_instanceIDs == NULL || _out_numInstances == NULL)
    {
        return;
    }

    int* pIDs = NULL;
    int existingCount = 0;
    if (_composite)
    {
        pIDs = *_out_instanceIDs;
        existingCount = *_out_numInstances;
    }
    else
    {
        if (*_out_instanceIDs != NULL)
        {
            MemoryManager::Free(*_out_instanceIDs);
            *_out_instanceIDs = NULL;
            *_out_numInstances = 0;
        }
    }

    int xx = 0;
    int yy = 0;
    GR_Window_Views_Convert((int)_rawx, (int)_rawy, xx, yy);

    int64 counter = CInstance::IncCreateCounter();
    int totalCount = existingCount;

    for (int i = 0; i < obj_numb_event[_event_type][_event_subtype]; ++i)
    {
        int objId = obj_has_event[_event_type][_event_subtype].arr[i];
        CObjectGM* pObj = Object_Data(objId);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::SLinkedListNode* pNode = pObj->GetIterator().m_pCurrent;
            while (pNode != NULL)
            {
                CInstance* pInst = pNode->m_pObj;
                if (pInst == NULL)
                {
                    break;
                }
                pNode = pNode->m_pNext;
                if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= counter)
                {
                    if (pInst->Collision_Point((float)xx, (float)yy, true))
                    {
                        bool alreadyPresent = false;
                        if (_composite && existingCount > 0)
                        {
                            for (int j = 0; j < existingCount; ++j)
                            {
                                if (pIDs[j] == pInst->i_id)
                                {
                                    alreadyPresent = true;
                                    break;
                                }
                            }
                        }
                        if (!alreadyPresent)
                        {
                            pIDs = (int*)MemoryManager::ReAlloc(pIDs, (size_t)(totalCount + 1) * sizeof(int), __FILE__, __LINE__, true);
                            pIDs[totalCount++] = pInst->i_id;
                        }
                    }
                }
            }
        }
    }

    *_out_numInstances = totalCount;
    *_out_instanceIDs  = pIDs;
}

int ConvertGestureEventToGMEvent(int _event, bool _global)
{
    if ((unsigned int)_event < (unsigned int)eGestureEvent_Num)
    {
        return _global ? s_GlobalGestureEventMap[_event] : s_LocalGestureEventMap[_event];
    }
    return -1;
}

void ProcessGestureEvents()
{
    for (SLinkedList<CGestureEvent>::SLinkedListNode* pNode = g_Gesture_Events.m_pFirst;
         pNode != NULL;
         pNode = pNode->m_pNext)
    {
        CGestureEvent* pEvent = pNode->m_pObj;
        if (pEvent == NULL)
        {
            break;
        }

        int localSubEvent = ConvertGestureEventToGMEvent(pEvent->m_type, false);
        int64 counter = CInstance::IncCreateCounter();
        g_Generic_EventData = pEvent->m_dsmapID;

        for (int i = 0; i < pEvent->m_numInstances; ++i)
        {
            int instID = pEvent->m_instanceIDs[i];
            if (instID >= 0)
            {
                CInstance* pInst = CInstance::ms_ID2Instance.Find((unsigned int)instID);
                if (pInst != NULL && !pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= counter)
                {
                    if (pInst->m_pObject->HasEventRecursive(EVENT_GESTURE, localSubEvent))
                    {
                        Perform_Event(pInst, pInst, EVENT_GESTURE, localSubEvent);
                    }
                }
            }
        }

        int globalSubEvent = ConvertGestureEventToGMEvent(pEvent->m_type, true);
        for (int i = 0; i < obj_numb_event[EVENT_GESTURE][globalSubEvent]; ++i)
        {
            int objId = obj_has_event[EVENT_GESTURE][globalSubEvent].arr[i];
            CObjectGM* pObj = Object_Data(objId);
            if (pObj != NULL)
            {
                SLinkedList<CInstance>::SLinkedListNode* pInstNode = pObj->GetIterator().m_pCurrent;
                while (pInstNode != NULL)
                {
                    CInstance* pInst = pInstNode->m_pObj;
                    if (pInst == NULL)
                    {
                        break;
                    }
                    pInstNode = pInstNode->m_pNext;
                    if (!pInst->i_marked && !pInst->i_deactivated && pInst->m_CreateCounter <= counter)
                    {
                        Perform_Event(pInst, pInst, EVENT_GESTURE, globalSubEvent);
                    }
                }
            }
        }

        g_Generic_EventData = -1;
    }
}

void UpdateTouchActions(int64 _time)
{
    SLinkedList<CTouchAction> toRemove;

    for (SLinkedList<CTouchAction>::SLinkedListNode* pNode = g_TouchActions.m_pFirst;
         pNode != NULL;
         pNode = pNode->m_pNext)
    {
        CTouchAction* pAction = pNode->m_pObj;
        if (pAction == NULL)
        {
            break;
        }
        if (pAction->m_released)
        {
            toRemove.AddLast(pAction);
        }
        else if (IO_Button_Down(1, pAction->m_touchID))
        {
            int rx = GetRawMouseX(pAction->m_touchID);
            int ry = GetRawMouseY(pAction->m_touchID);
            pAction->AddRecord(_time, rx, ry);
        }
        else
        {
            pAction->m_released    = true;
            pAction->m_releaseTime = _time;
        }
    }

    for (SLinkedList<CTouchAction>::SLinkedListNode* pNode = toRemove.m_pFirst;
         pNode != NULL;
         pNode = pNode->m_pNext)
    {
        CTouchAction* pAction = pNode->m_pObj;
        if (pAction == NULL)
        {
            break;
        }
        g_TouchActions.Delete(pAction, eDelete_delete);
    }
    toRemove.Clear(eDelete_none);

    for (int touchID = 0; touchID < 10; ++touchID)
    {
        if (IO_Button_Down(1, touchID))
        {
            bool found = false;
            for (SLinkedList<CTouchAction>::SLinkedListNode* pNode = g_TouchActions.m_pFirst;
                 pNode != NULL;
                 pNode = pNode->m_pNext)
            {
                CTouchAction* pAction = pNode->m_pObj;
                if (pAction == NULL)
                {
                    break;
                }
                if (pAction->m_touchID == touchID)
                {
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                CTouchAction* pNew = new CTouchAction();
                pNew->m_touchID = touchID;
                int rx = GetRawMouseX(touchID);
                int ry = GetRawMouseY(touchID);
                pNew->AddRecord(_time, rx, ry);
                STouchRecord* pLatest = pNew->GetLatest();
                if (pLatest != NULL)
                {
                    pNew->m_startRec = *pLatest;
                }
                g_TouchActions.AddLast(pNew);
            }
        }
    }
}

bool IsTouchDown(int _touchID, int _touchUID)
{
    for (SLinkedList<CTouchAction>::SLinkedListNode* pNode = g_TouchActions.m_pFirst;
         pNode != NULL;
         pNode = pNode->m_pNext)
    {
        CTouchAction* pAction = pNode->m_pObj;
        if (pAction == NULL)
        {
            break;
        }
        if (!pAction->m_released && pAction->m_touchID == _touchID)
        {
            if (_touchUID == -1 || pAction->m_touchUID == _touchUID)
            {
                return true;
            }
        }
    }
    return false;
}

CTouchAction* GetTouchAction(int _touchID, int _touchUID)
{
    for (SLinkedList<CTouchAction>::SLinkedListNode* pNode = g_TouchActions.m_pFirst;
         pNode != NULL;
         pNode = pNode->m_pNext)
    {
        CTouchAction* pAction = pNode->m_pObj;
        if (pAction == NULL)
        {
            break;
        }
        if (pAction->m_touchID == _touchID && (_touchUID == -1 || pAction->m_touchUID == _touchUID))
        {
            return pAction;
        }
    }
    return NULL;
}

CTouchAction* GetTouchActionFromUID(int _touchUID)
{
    for (SLinkedList<CTouchAction>::SLinkedListNode* pNode = g_TouchActions.m_pFirst;
         pNode != NULL;
         pNode = pNode->m_pNext)
    {
        CTouchAction* pAction = pNode->m_pObj;
        if (pAction == NULL)
        {
            break;
        }
        if (pAction->m_touchUID == _touchUID)
        {
            return pAction;
        }
    }
    return NULL;
}

void AddSingleFingerGestures(int64 _time)
{
    for (int touchID = 0; touchID < 10; ++touchID)
    {
        if (IO_Button_Down(1, touchID))
        {
            bool inUse = false;
            for (SLinkedList<CGesture>::SLinkedListNode* pNode = g_Gestures.m_pFirst;
                 pNode != NULL;
                 pNode = pNode->m_pNext)
            {
                CGesture* pGesture = pNode->m_pObj;
                if (pGesture == NULL)
                {
                    break;
                }
                if (pGesture->IsUsingTouch(touchID))
                {
                    inUse = true;
                    break;
                }
            }
            if (!inUse)
            {
                CGestureUnknown* pNew = new CGestureUnknown();
                pNew->m_touchID        = touchID;
                pNew->m_state          = eGestureState_First;
                pNew->m_stateStartTime = _time;
                pNew->m_lastTime       = _time;
                pNew->m_startPosX      = GetRawMouseX(touchID);
                pNew->m_startPosY      = GetRawMouseY(touchID);
                pNew->m_posX           = pNew->m_startPosX;
                pNew->m_posY           = pNew->m_startPosY;
                g_Gestures.AddLast(pNew);
            }
        }
    }
}

void TestForNewPinches(int64 _time)
{
    float cosTowards = cosf(g_GesturePinchPointAngleTowardsThreshold * GESTURE_DEG_TO_RAD);
    float cosAway    = cosf(g_GesturePinchPointAngleAwayThreshold * GESTURE_DEG_TO_RAD);
    float cosVelAway = cosf(g_GesturePinchVelAngleAwayThreshold * GESTURE_DEG_TO_RAD);
    float trigDistSq = g_GesturePinchTriggerDistance * g_GesturePinchTriggerDistance;

    for (SLinkedList<CTouchAction>::SLinkedListNode* pNode1 = g_TouchActions.m_pFirst;
         pNode1 != NULL;
         pNode1 = pNode1->m_pNext)
    {
        CTouchAction* pAct1 = pNode1->m_pObj;
        if (pAct1 == NULL)
        {
            break;
        }
        if (pAct1->m_released)
        {
            continue;
        }

        for (SLinkedList<CTouchAction>::SLinkedListNode* pNode2 = pNode1->m_pNext;
             pNode2 != NULL;
             pNode2 = pNode2->m_pNext)
        {
            CTouchAction* pAct2 = pNode2->m_pObj;
            if (pAct2 == NULL)
            {
                break;
            }
            if (pAct2->m_released)
            {
                continue;
            }

            bool skipPair = false;
            for (SLinkedList<CGesture>::SLinkedListNode* pGNode = g_Gestures.m_pFirst;
                 pGNode != NULL;
                 pGNode = pGNode->m_pNext)
            {
                CGesture* pG = pGNode->m_pObj;
                if (pG == NULL)
                {
                    break;
                }
                if (pG->m_type == eGesture_Pinch &&
                    pG->IsUsingTouchUID(pAct1->m_touchUID) &&
                    pG->IsUsingTouchUID(pAct2->m_touchUID))
                {
                    skipPair = true;
                    break;
                }
                if (pG->NumUsedTouches() >= 2)
                {
                    bool u1 = pG->IsUsingTouchUID(pAct1->m_touchUID);
                    bool u2 = pG->IsUsingTouchUID(pAct2->m_touchUID);
                    if (u1 != u2)
                    {
                        skipPair = true;
                        break;
                    }
                }
            }
            if (skipPair)
            {
                continue;
            }

            float diff1X = 0.0f, diff1Y = 0.0f;
            float diff2X = 0.0f, diff2Y = 0.0f;
            pAct1->GetStartToLatestDiffInches(diff1X, diff1Y);
            pAct2->GetStartToLatestDiffInches(diff2X, diff2Y);

            float len1Sq = diff1X * diff1X + diff1Y * diff1Y;
            float len2Sq = diff2X * diff2X + diff2Y * diff2Y;

            if (len1Sq > trigDistSq || len2Sq > trigDistSq)
            {
                float len1 = sqrtf(len1Sq);
                float len2 = sqrtf(len2Sq);

                STouchRecord* pLatest1 = pAct1->GetLatest();
                STouchRecord* pLatest2 = pAct2->GetLatest();
                float dirX = pLatest2->m_inchPosX - pLatest1->m_inchPosX;
                float dirY = pLatest2->m_inchPosY - pLatest1->m_inchPosY;
                float dirLen = sqrtf(dirX * dirX + dirY * dirY);
                float nDirX = 0.0f;
                float nDirY = 0.0f;
                if (dirLen > 0.0f)
                {
                    nDirX = dirX / dirLen;
                    nDirY = dirY / dirLen;
                }

                float nDiff1X = diff1X / len1;
                float nDiff1Y = diff1Y / len1;
                float dot1 = nDirX * nDiff1X + nDirY * nDiff1Y;

                float nDiff2X = diff2X / len2;
                float nDiff2Y = diff2Y / len2;
                float dot2 = -(nDirX * nDiff2X) - (nDirY * nDiff2Y);

                bool triggerPinch = false;
                if (len1 >= 0.001f && len2 >= 0.001f)
                {
                    float velDot = nDiff1X * nDiff2X + nDiff1Y * nDiff2Y;
                    if (velDot < -cosVelAway)
                    {
                        bool ok2 = (dot2 > cosTowards || dot2 < -cosAway);
                        bool ok1 = (dot1 > cosTowards || dot1 < -cosAway);
                        triggerPinch = (ok2 || ok1);
                    }
                }
                else
                {
                    float dot = (len2 >= 0.001f) ? dot2 : dot1;
                    triggerPinch = (dot > cosTowards || dot < -cosAway);
                }

                if (triggerPinch)
                {
                    CGesturePinch* pNew = new CGesturePinch();
                    pNew->m_touchUIDs[0]   = pAct1->m_touchUID;
                    pNew->m_touchUIDs[1]   = pAct2->m_touchUID;
                    pNew->m_state          = eGestureState_First;
                    pNew->m_stateStartTime = _time;
                    pNew->m_lastTime       = _time;
                    g_Gestures.AddLast(pNew);
                }
            }
        }
    }
}

void TestForNewRotates(int64 _time)
{
    float triggerAngleRad = g_GestureRotateTriggerAngle * GESTURE_DEG_TO_RAD;

    for (SLinkedList<CTouchAction>::SLinkedListNode* pNode1 = g_TouchActions.m_pFirst;
         pNode1 != NULL;
         pNode1 = pNode1->m_pNext)
    {
        CTouchAction* pAct1 = pNode1->m_pObj;
        if (pAct1 == NULL)
        {
            break;
        }
        if (pAct1->m_released)
        {
            continue;
        }

        for (SLinkedList<CTouchAction>::SLinkedListNode* pNode2 = pNode1->m_pNext;
             pNode2 != NULL;
             pNode2 = pNode2->m_pNext)
        {
            CTouchAction* pAct2 = pNode2->m_pObj;
            if (pAct2 == NULL)
            {
                break;
            }
            if (pAct2->m_released)
            {
                continue;
            }

            bool skipPair = false;
            for (SLinkedList<CGesture>::SLinkedListNode* pGNode = g_Gestures.m_pFirst;
                 pGNode != NULL;
                 pGNode = pGNode->m_pNext)
            {
                CGesture* pG = pGNode->m_pObj;
                if (pG == NULL)
                {
                    break;
                }
                if (pG->m_type == eGesture_Rotate &&
                    pG->IsUsingTouchUID(pAct1->m_touchUID) &&
                    pG->IsUsingTouchUID(pAct2->m_touchUID))
                {
                    skipPair = true;
                    break;
                }
                if (pG->NumUsedTouches() >= 2)
                {
                    bool u1 = pG->IsUsingTouchUID(pAct1->m_touchUID);
                    bool u2 = pG->IsUsingTouchUID(pAct2->m_touchUID);
                    if (u1 != u2)
                    {
                        skipPair = true;
                        break;
                    }
                }
            }
            if (skipPair)
            {
                continue;
            }

            STouchRecord* pRec1 = pAct1->GetLatest();
            STouchRecord* pRec2 = pAct2->GetLatest();
            int64 cutoffTime   = _time - g_GestureRotateTriggerTime;
            int64 oldestTime   = _time;
            float totalAngle   = 0.0f;
            float prevAngle    = 0.0f;
            bool  firstSample  = true;

            while (pRec1 != NULL && pRec2 != NULL)
            {
                oldestTime = (pRec1->m_time <= pRec2->m_time) ? pRec1->m_time : pRec2->m_time;
                if (pRec1->m_time < cutoffTime && pRec2->m_time < cutoffTime)
                {
                    break;
                }

                float dx = pRec2->m_inchPosX - pRec1->m_inchPosX;
                float dy = pRec2->m_inchPosY - pRec1->m_inchPosY;
                float lenSq = dx * dx + dy * dy;
                if (lenSq > 0.0f)
                {
                    float len = sqrtf(lenSq);
                    float angle = acosf(dy / len);
                    if ((dx / len) < 0.0f)
                    {
                        angle = (GESTURE_PI - angle) + GESTURE_PI;
                    }

                    if (firstSample)
                    {
                        firstSample = false;
                        totalAngle  = 0.0f;
                    }
                    else
                    {
                        float delta = angle - prevAngle;
                        if (delta > GESTURE_PI)
                        {
                            delta = -(GESTURE_TWO_PI - delta);
                        }
                        float newTotal = totalAngle + delta;
                        if ((totalAngle * newTotal) < 0.0f)
                        {
                            break;
                        }
                        totalAngle = newTotal;
                    }
                    prevAngle = angle;
                }

                STouchRecord* pPrev1 = pAct1->GetPrevious(pRec1);
                STouchRecord* pPrev2 = pAct2->GetPrevious(pRec2);
                if (pRec1->m_time == pRec2->m_time)
                {
                    pRec1 = pPrev1;
                    pRec2 = pPrev2;
                }
                else if (pRec1->m_time > pRec2->m_time)
                {
                    pRec1 = pPrev1;
                }
                else
                {
                    pRec2 = pPrev2;
                }
            }

            if (oldestTime <= cutoffTime && fabsf(totalAngle) > triggerAngleRad)
            {
                CGestureRotate* pNew = new CGestureRotate();
                pNew->m_touchUIDs[0]   = pAct1->m_touchUID;
                pNew->m_touchUIDs[1]   = pAct2->m_touchUID;
                pNew->m_state          = eGestureState_First;
                pNew->m_stateStartTime = _time;
                pNew->m_lastTime       = _time;
                g_Gestures.AddLast(pNew);
            }
        }
    }
}

void AddMultiFingerGestures(int64 _time)
{
    TestForNewPinches(_time);
    TestForNewRotates(_time);
}

void HandleGestures()
{
    if (!g_isZeus)
    {
        return;
    }

    g_Gesture_Events.Clear(eDelete_delete);

    int64 currTime = Timing_Time();
    UpdateTouchActions(currTime);

    SLinkedList<CGesture> finished;
    for (SLinkedList<CGesture>::SLinkedListNode* pNode = g_Gestures.m_pFirst;
         pNode != NULL;
         pNode = pNode->m_pNext)
    {
        CGesture* pGesture = pNode->m_pObj;
        if (pGesture == NULL)
        {
            break;
        }
        pGesture->Update(currTime);
        pGesture->m_lastTime = currTime;
        if (pGesture->m_state == eGestureState_Finished)
        {
            finished.AddLast(pGesture);
        }
    }

    ProcessGestureEvents();

    for (SLinkedList<CGesture>::SLinkedListNode* pNode = finished.m_pFirst;
         pNode != NULL;
         pNode = pNode->m_pNext)
    {
        CGesture* pGesture = pNode->m_pObj;
        if (pGesture == NULL)
        {
            break;
        }
        g_Gestures.Delete(pGesture, eDelete_delete);
    }
    finished.Clear(eDelete_none);

    AddSingleFingerGestures(currTime);
    AddMultiFingerGestures(currTime);
}

// ============================================================================
// CTouchAction & CGesture method implementations
// ============================================================================

CTouchAction::CTouchAction()
{
    m_touchID             = -1;
    m_touchUID            = g_TouchUID++;
    m_startRec.m_time     = -1;
    m_startRec.m_posX     = -1;
    m_startRec.m_inchPosX = -1.0f;
    m_startRec.m_inchVelX = 0.0f;
    m_startRec.m_inchVelY = 0.0f;
    m_recHead             = 0;
    m_recTail             = 0;
    m_released            = false;
    m_releaseTime         = -1;
}

void CTouchAction::AddRecord(int64 _time, int _x, int _y)
{
    int idx = m_recHead;
    STouchRecord* pRec = &m_recs[idx];
    pRec->m_time     = _time;
    pRec->m_posX     = _x;
    pRec->m_posY     = _y;
    pRec->m_inchPosX = (float)_x / GetDPIX();
    pRec->m_inchPosY = (float)_y / GetDPIY();

    m_recHead = (m_recHead + 1) % 64;
    if (m_recHead == m_recTail)
    {
        m_recTail = (m_recTail + 1) % 64;
    }

    STouchRecord* pPrev = GetPrevious(pRec);
    if (pPrev != NULL)
    {
        float dt = (float)(_time - pPrev->m_time) / 1000000.0f;
        CalcVelocity(pPrev->m_inchPosX, pPrev->m_inchPosY,
                     pRec->m_inchPosX, pRec->m_inchPosY,
                     dt, pRec->m_inchVelX, pRec->m_inchVelY);
    }
    else
    {
        pRec->m_inchVelX = 0.0f;
        pRec->m_inchVelY = 0.0f;
    }
}

CGesture::CGesture()
{
    m_type           = eGesture_Invalid;
    m_instanceIDs    = NULL;
    m_numInstances   = 0;
    m_state          = eGestureState_Invalid;
    m_stateStartTime = -1;
    m_gestureID      = g_GestureID++;
}

CGesture::~CGesture()
{
    if (m_instanceIDs != NULL)
    {
        MemoryManager::Free(m_instanceIDs);
    }
}

void ConvertRawPos(float _rawX, float _rawY, int _viewID,
                   float& _outViewX, float& _outViewY, float& _outGUIX, float& _outGUIY)
{
    int xx = 0;
    int yy = 0;
    if (_viewID == -1)
    {
        GR_Window_Views_Convert((int)_rawX, (int)_rawY, xx, yy);
    }
    else
    {
        GR_Window_View_Convert(_viewID, (int)_rawX, (int)_rawY, xx, yy);
    }
    _outViewX = (float)xx;
    _outViewY = (float)yy;
    ConvertRawToGUI(_rawX, _rawY, _outGUIX, _outGUIY);
}

void CSingleFingerGesture::CommonUpdate(int64 _currtime)
{
    if (IO_Button_Down(1, m_touchID))
    {
        m_lastPosX = m_posX;
        m_lastPosY = m_posY;
        m_posX = GetRawMouseX(m_touchID);
        m_posY = GetRawMouseY(m_touchID);
        m_diffX = m_posX - m_lastPosX;
        m_diffY = m_posY - m_lastPosY;

        int64 dtUs = _currtime - m_lastTime;
        if (dtUs > 0)
        {
            float dtSec = (float)dtUs / 1000000.0f;
            float dist  = CalcDistInches(m_diffX, m_diffY);
            m_speed = dist / dtSec;
        }

        if (m_viewID == -1)
        {
            m_viewID = GR_Window_Views_Get_ID(m_posX, m_posY);
        }
    }
}

int CSingleFingerGesture::GenerateMap(int _posX, int _posY, int _lastPosX, int _lastPosY, int64 _currtime)
{
    (void)_currtime;

    float viewPosX = 0.0f, viewPosY = 0.0f;
    float guiPosX  = 0.0f, guiPosY  = 0.0f;
    ConvertRawPos((float)_posX, (float)_posY, m_viewID, viewPosX, viewPosY, guiPosX, guiPosY);

    float viewLastX = 0.0f, viewLastY = 0.0f;
    float guiLastX  = 0.0f, guiLastY  = 0.0f;
    ConvertRawPos((float)_lastPosX, (float)_lastPosY, m_viewID, viewLastX, viewLastY, guiLastX, guiLastY);

    float viewStartX = 0.0f, viewStartY = 0.0f;
    float guiStartX  = 0.0f, guiStartY  = 0.0f;
    ConvertRawPos((float)m_startPosX, (float)m_startPosY, m_viewID, viewStartX, viewStartY, guiStartX, guiStartY);

    return CreateDsMap(
        20,
        "gesture",       (double)m_gestureID,              (const char*)NULL,
        "touch",         (double)m_touchID,                (const char*)NULL,
        "posX",          (double)viewPosX,                 (const char*)NULL,
        "posY",          (double)viewPosY,                 (const char*)NULL,
        "rawposX",       (double)_posX,                    (const char*)NULL,
        "rawposY",       (double)_posY,                    (const char*)NULL,
        "guiposX",       (double)guiPosX,                  (const char*)NULL,
        "guiposY",       (double)guiPosY,                  (const char*)NULL,
        "diffX",         (double)(viewPosX - viewLastX),   (const char*)NULL,
        "diffY",         (double)(viewPosY - viewLastY),   (const char*)NULL,
        "rawdiffX",      (double)(_posX - _lastPosX),      (const char*)NULL,
        "rawdiffY",      (double)(_posY - _lastPosY),      (const char*)NULL,
        "guidiffX",      (double)(guiPosX - guiLastX),     (const char*)NULL,
        "guidiffY",      (double)(guiPosY - guiLastY),     (const char*)NULL,
        "rawstartposX",  (double)m_startPosX,              (const char*)NULL,
        "rawstartposY",  (double)m_startPosY,              (const char*)NULL,
        "guistartposX",  (double)guiStartX,                (const char*)NULL,
        "guistartposY",  (double)guiStartY,                (const char*)NULL,
        "viewstartposX", (double)viewStartX,               (const char*)NULL,
        "viewstartposY", (double)viewStartY,               (const char*)NULL
    );
}

void CGestureUnknown::Update(int64 _currtime)
{
    CommonUpdate(_currtime);

    if (!IO_Button_Down(1, m_touchID))
    {
        CGestureTap* pTap = new CGestureTap();
        pTap->m_touchID        = m_touchID;
        pTap->m_state          = eGestureState_First;
        pTap->m_stateStartTime = _currtime;
        pTap->m_lastTime       = _currtime;
        pTap->m_posX           = m_posX;
        pTap->m_posY           = m_posY;
        pTap->m_startPosX      = m_startPosX;
        pTap->m_startPosY      = m_startPosY;
        g_Gestures.AddLast(pTap);
        m_state = eGestureState_Finished;
        return;
    }

    float dist = CalcDistInches(m_diffX, m_diffY);
    if ((_currtime - m_stateStartTime) > g_GestureDragTriggerTime || dist > g_GestureDragTriggerDistance)
    {
        CGestureDrag* pDrag = new CGestureDrag();
        pDrag->m_touchID        = m_touchID;
        pDrag->m_state          = eGestureState_First;
        pDrag->m_stateStartTime = _currtime;
        pDrag->m_lastTime       = _currtime;
        pDrag->m_posX           = m_startPosX;
        pDrag->m_posY           = m_startPosY;
        pDrag->m_startPosX      = m_startPosX;
        pDrag->m_startPosY      = m_startPosY;
        g_Gestures.AddLast(pDrag);
        m_state = eGestureState_Finished;
    }
}

void CGestureTap::Update(int64 _currtime)
{
    CommonUpdate(_currtime);

    if (!g_GestureUseTapCount)
    {
        if ((_currtime - m_stateStartTime) <= g_GestureDoubleTapTriggerTime)
        {
            if (!IO_Button_Down(1, m_touchID))
            {
                return;
            }
            float dist = CalcDistInches(m_posX - m_startPosX, m_posY - m_startPosY);
            if (dist < g_GestureDoubleTapTriggerDistance)
            {
                CGestureDoubleTap* pDbl = new CGestureDoubleTap();
                pDbl->m_touchID        = m_touchID;
                pDbl->m_state          = eGestureState_First;
                pDbl->m_stateStartTime = _currtime;
                pDbl->m_lastTime       = _currtime;
                pDbl->m_posX           = m_posX;
                pDbl->m_posY           = m_posY;
                pDbl->m_startPosX      = m_posX;
                pDbl->m_startPosY      = m_posY;
                g_Gestures.AddLast(pDbl);
                m_state = eGestureState_Finished;
                return;
            }
        }

        CGestureEvent* pEv = new CGestureEvent();
        pEv->m_type    = eGestureEvent_Tap;
        pEv->m_dsmapID = GenerateMap(m_posX, m_posY, m_lastPosX, m_lastPosY, _currtime);
        AddToDsMap(pEv->m_dsmapID, "tapcount", 1.0);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_Tap,
                                     (float)m_posX, (float)m_posY,
                                     &m_instanceIDs, &m_numInstances, false);
        pEv->m_instanceIDs  = m_instanceIDs;
        pEv->m_numInstances = m_numInstances;
        g_Gesture_Events.AddLast(pEv);
        m_state = eGestureState_Finished;
        return;
    }

    switch (m_state)
    {
    case 0:
    {
        m_tapCount = 1;
        CGestureEvent* pEv = new CGestureEvent();
        pEv->m_type    = eGestureEvent_Tap;
        pEv->m_dsmapID = GenerateMap(m_posX, m_posY, m_lastPosX, m_lastPosY, _currtime);
        AddToDsMap(pEv->m_dsmapID, "tapcount", (double)m_tapCount);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_Tap,
                                     (float)m_posX, (float)m_posY,
                                     &m_instanceIDs, &m_numInstances, false);
        pEv->m_instanceIDs  = m_instanceIDs;
        pEv->m_numInstances = m_numInstances;
        g_Gesture_Events.AddLast(pEv);
        m_stateStartTime = _currtime;
        m_state = 1;
        break;
    }

    case 1:
    {
        if ((_currtime - m_stateStartTime) <= g_GestureDoubleTapTriggerTime)
        {
            if (IO_Button_Down(1, m_touchID))
            {
                float dist = CalcDistInches(m_posX - m_startPosX, m_posY - m_startPosY);
                if (dist >= g_GestureDoubleTapTriggerDistance)
                {
                    m_state = eGestureState_Finished;
                }
                else
                {
                    m_stateStartTime = _currtime;
                    m_state = 2;
                    if (m_tapCount == 1)
                    {
                        CGestureDoubleTap* pDbl = new CGestureDoubleTap();
                        pDbl->m_touchID        = m_touchID;
                        pDbl->m_state          = eGestureState_First;
                        pDbl->m_stateStartTime = _currtime;
                        pDbl->m_lastTime       = _currtime;
                        pDbl->m_posX           = m_posX;
                        pDbl->m_posY           = m_posY;
                        pDbl->m_startPosX      = m_posX;
                        pDbl->m_startPosY      = m_posY;
                        g_Gestures.AddLast(pDbl);
                    }
                }
            }
        }
        else
        {
            m_state = eGestureState_Finished;
        }
        break;
    }

    case 2:
    {
        if (!IO_Button_Down(1, m_touchID))
        {
            ++m_tapCount;
            CGestureEvent* pEv = new CGestureEvent();
            pEv->m_type    = eGestureEvent_Tap;
            pEv->m_dsmapID = GenerateMap(m_posX, m_posY, m_lastPosX, m_lastPosY, _currtime);
            AddToDsMap(pEv->m_dsmapID, "tapcount", (double)m_tapCount);
            GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_Tap,
                                         (float)m_posX, (float)m_posY,
                                         &m_instanceIDs, &m_numInstances, false);
            pEv->m_instanceIDs  = m_instanceIDs;
            pEv->m_numInstances = m_numInstances;
            g_Gesture_Events.AddLast(pEv);
            m_stateStartTime = _currtime;
            m_state = 1;
            return;
        }

        float dist = CalcDistInches(m_diffX, m_diffY);
        if ((_currtime - m_stateStartTime) > g_GestureDragTriggerTime || dist > g_GestureDragTriggerDistance)
        {
            CGestureDrag* pDrag = new CGestureDrag();
            pDrag->m_touchID        = m_touchID;
            pDrag->m_state          = eGestureState_First;
            pDrag->m_stateStartTime = _currtime;
            pDrag->m_lastTime       = _currtime;
            pDrag->m_posX           = m_startPosX;
            pDrag->m_posY           = m_startPosY;
            pDrag->m_startPosX      = m_startPosX;
            pDrag->m_startPosY      = m_startPosY;
            g_Gestures.AddLast(pDrag);
            m_state = eGestureState_Finished;
        }
        break;
    }

    default:
        break;
    }
}

void CGestureDoubleTap::Update(int64 _currtime)
{
    CommonUpdate(_currtime);

    if (!IO_Button_Down(1, m_touchID))
    {
        CGestureEvent* pEv = new CGestureEvent();
        pEv->m_type    = eGestureEvent_DoubleTap;
        pEv->m_dsmapID = GenerateMap(m_posX, m_posY, m_lastPosX, m_lastPosY, _currtime);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_DoubleTap,
                                     (float)m_posX, (float)m_posY,
                                     &m_instanceIDs, &m_numInstances, false);
        pEv->m_instanceIDs  = m_instanceIDs;
        pEv->m_numInstances = m_numInstances;
        g_Gesture_Events.AddLast(pEv);
        m_state = eGestureState_Finished;
        return;
    }

    float dist = CalcDistInches(m_diffX, m_diffY);
    if ((_currtime - m_stateStartTime) > g_GestureDragTriggerTime || dist > g_GestureDragTriggerDistance)
    {
        if (!g_GestureUseTapCount)
        {
            CGestureDrag* pDrag = new CGestureDrag();
            pDrag->m_touchID        = m_touchID;
            pDrag->m_state          = eGestureState_First;
            pDrag->m_stateStartTime = _currtime;
            pDrag->m_lastTime       = _currtime;
            pDrag->m_posX           = m_startPosX;
            pDrag->m_posY           = m_startPosY;
            pDrag->m_startPosX      = m_startPosX;
            pDrag->m_startPosY      = m_startPosY;
            g_Gestures.AddLast(pDrag);

            CGestureEvent* pEv = new CGestureEvent();
            pEv->m_type    = eGestureEvent_Tap;
            pEv->m_dsmapID = GenerateMap(m_startPosX, m_startPosY, m_lastPosX, m_lastPosY, _currtime);
            AddToDsMap(pEv->m_dsmapID, "tapcount", 1.0);
            GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_Tap,
                                         (float)m_startPosX, (float)m_startPosY,
                                         &m_instanceIDs, &m_numInstances, false);
            pEv->m_instanceIDs  = m_instanceIDs;
            pEv->m_numInstances = m_numInstances;
            g_Gesture_Events.AddLast(pEv);
        }
        m_state = eGestureState_Finished;
    }
}

void CGestureDrag::Update(int64 _currtime)
{
    CommonUpdate(_currtime);

    if (m_state == 0)
    {
        CGestureEvent* pEv = new CGestureEvent();
        pEv->m_type    = eGestureEvent_DragStart;
        pEv->m_dsmapID = GenerateMap(m_startPosX, m_startPosY, m_startPosX, m_startPosY, _currtime);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_DragStart,
                                     (float)m_startPosX, (float)m_startPosY,
                                     &m_instanceIDs, &m_numInstances, false);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_DragMove,
                                     (float)m_startPosX, (float)m_startPosY,
                                     &m_instanceIDs, &m_numInstances, true);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_DragEnd,
                                     (float)m_startPosX, (float)m_startPosY,
                                     &m_instanceIDs, &m_numInstances, true);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_Flick,
                                     (float)m_startPosX, (float)m_startPosY,
                                     &m_instanceIDs, &m_numInstances, true);
        pEv->m_instanceIDs  = m_instanceIDs;
        pEv->m_numInstances = m_numInstances;
        g_Gesture_Events.AddLast(pEv);
        m_state = 1;
    }
    else if (m_state == 1)
    {
        if (IO_Button_Down(1, m_touchID))
        {
            if (m_posX != m_lastPosX || m_posY != m_lastPosY)
            {
                CGestureEvent* pEv = new CGestureEvent();
                pEv->m_type         = eGestureEvent_DragMove;
                pEv->m_dsmapID      = GenerateMap(m_posX, m_posY, m_lastPosX, m_lastPosY, _currtime);
                pEv->m_instanceIDs  = m_instanceIDs;
                pEv->m_numInstances = m_numInstances;
                g_Gesture_Events.AddLast(pEv);
            }
        }
        else
        {
            CGestureEvent* pEv = new CGestureEvent();
            pEv->m_type    = eGestureEvent_DragEnd;
            pEv->m_dsmapID = GenerateMap(m_posX, m_posY, m_lastPosX, m_lastPosY, _currtime);

            float dtSec = (float)(_currtime - m_lastTime) / 1000000.0f;
            float vx = 0.0f;
            float vy = 0.0f;
            CalcVelocity((float)m_lastPosX, (float)m_lastPosY, (float)m_posX, (float)m_posY, dtSec, vx, vy);
            float flickSpeed = CalcDistInches((int)vx, (int)vy);

            bool isFlick = (flickSpeed > g_GestureFlickTriggerSpeed);
            AddToDsMap(pEv->m_dsmapID, "isflick", isFlick ? 1.0 : 0.0);

            pEv->m_instanceIDs  = m_instanceIDs;
            pEv->m_numInstances = m_numInstances;
            g_Gesture_Events.AddLast(pEv);

            if (isFlick)
            {
                CGestureEvent* pFlick = new CGestureEvent();
                pFlick->m_type    = eGestureEvent_Flick;
                pFlick->m_dsmapID = GenerateMap(m_posX, m_posY, m_lastPosX, m_lastPosY, _currtime);
                GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_Flick,
                                             (float)m_posX, (float)m_posY,
                                             &m_instanceIDs, &m_numInstances, true);
                pFlick->m_instanceIDs  = m_instanceIDs;
                pFlick->m_numInstances = m_numInstances;
                g_Gesture_Events.AddLast(pFlick);
            }

            m_state = eGestureState_Finished;
        }
    }
}

void CGesturePinch::Update(int64 _currtime)
{
    (void)_currtime;

    CTouchAction* pAct1 = GetTouchActionFromUID(m_touchUIDs[0]);
    CTouchAction* pAct2 = GetTouchActionFromUID(m_touchUIDs[1]);

    STouchRecord* pRec1 = NULL;
    STouchRecord* pRec2 = NULL;
    int pos1X = 0, pos1Y = 0;
    int pos2X = 0, pos2Y = 0;
    int touchID1 = -1;
    int touchID2 = -1;
    bool released = false;

    if (pAct1 != NULL)
    {
        touchID1 = pAct1->m_touchID;
        pRec1    = pAct1->GetLatest();
        if (pRec1 != NULL)
        {
            pos1X = pRec1->m_posX;
            pos1Y = pRec1->m_posY;
        }
        if (pAct1->m_released)
        {
            released = true;
        }
    }
    else
    {
        released = true;
    }

    if (pAct2 != NULL)
    {
        touchID2 = pAct2->m_touchID;
        pRec2    = pAct2->GetLatest();
        if (pRec2 != NULL)
        {
            pos2X = pRec2->m_posX;
            pos2Y = pRec2->m_posY;
        }
        if (pAct2->m_released)
        {
            released = true;
        }
    }
    else
    {
        released = true;
    }

    if (m_state == 0)
    {
        m_midPointX = (float)(pos1X + pos2X) * 0.5f;
        m_midPointY = (float)(pos1Y + pos2Y) * 0.5f;

        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_PinchIn,
                                     m_midPointX, m_midPointY,
                                     &m_instanceIDs, &m_numInstances, false);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_PinchOut,
                                     m_midPointX, m_midPointY,
                                     &m_instanceIDs, &m_numInstances, true);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_PinchStart,
                                     m_midPointX, m_midPointY,
                                     &m_instanceIDs, &m_numInstances, true);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_PinchEnd,
                                     m_midPointX, m_midPointY,
                                     &m_instanceIDs, &m_numInstances, true);

        float dist = CalcDistInches(pos2X - pos1X, pos2Y - pos1Y);
        m_startInchDist = dist;
        m_lastInchDist  = dist;

        m_viewID = GR_Window_Views_Get_ID((int)m_midPointX, (int)m_midPointY);

        float view1X = 0.0f, view1Y = 0.0f, gui1X = 0.0f, gui1Y = 0.0f;
        float view2X = 0.0f, view2Y = 0.0f, gui2X = 0.0f, gui2Y = 0.0f;
        float viewMidX = 0.0f, viewMidY = 0.0f, guiMidX = 0.0f, guiMidY = 0.0f;
        ConvertRawPos((float)pos1X, (float)pos1Y, m_viewID, view1X, view1Y, gui1X, gui1Y);
        ConvertRawPos((float)pos2X, (float)pos2Y, m_viewID, view2X, view2Y, gui2X, gui2Y);
        ConvertRawPos(m_midPointX, m_midPointY, m_viewID, viewMidX, viewMidY, guiMidX, guiMidY);

        CGestureEvent* pEv = new CGestureEvent();
        pEv->m_type    = eGestureEvent_PinchStart;
        pEv->m_dsmapID = CreateDsMap(
            23,
            "gesture",       (double)m_gestureID, (const char*)NULL,
            "touch1",        (double)touchID1,    (const char*)NULL,
            "touch2",        (double)touchID2,    (const char*)NULL,
            "posX1",         (double)view1X,      (const char*)NULL,
            "posY1",         (double)view1Y,      (const char*)NULL,
            "rawposX1",      (double)pos1X,       (const char*)NULL,
            "rawposY1",      (double)pos1Y,       (const char*)NULL,
            "guiposX1",      (double)gui1X,       (const char*)NULL,
            "guiposY1",      (double)gui1Y,       (const char*)NULL,
            "posX2",         (double)view2X,      (const char*)NULL,
            "posY2",         (double)view2Y,      (const char*)NULL,
            "rawposX2",      (double)pos2X,       (const char*)NULL,
            "rawposY2",      (double)pos2Y,       (const char*)NULL,
            "guiposX2",      (double)gui2X,       (const char*)NULL,
            "guiposY2",      (double)gui2Y,       (const char*)NULL,
            "midpointX",     (double)viewMidX,    (const char*)NULL,
            "midpointY",     (double)viewMidY,    (const char*)NULL,
            "rawmidpointX",  (double)m_midPointX, (const char*)NULL,
            "rawmidpointY",  (double)m_midPointY, (const char*)NULL,
            "guimidpointX",  (double)guiMidX,     (const char*)NULL,
            "guimidpointY",  (double)guiMidY,     (const char*)NULL,
            "relativescale", 1.0,                 (const char*)NULL,
            "absolutescale", 1.0,                 (const char*)NULL
        );
        pEv->m_instanceIDs  = m_instanceIDs;
        pEv->m_numInstances = m_numInstances;
        g_Gesture_Events.AddLast(pEv);
        m_state = 1;
        return;
    }

    if (m_state == 1)
    {
        float view1X = 0.0f, view1Y = 0.0f, gui1X = 0.0f, gui1Y = 0.0f;
        float view2X = 0.0f, view2Y = 0.0f, gui2X = 0.0f, gui2Y = 0.0f;
        float viewMidX = 0.0f, viewMidY = 0.0f, guiMidX = 0.0f, guiMidY = 0.0f;
        ConvertRawPos((float)pos1X, (float)pos1Y, m_viewID, view1X, view1Y, gui1X, gui1Y);
        ConvertRawPos((float)pos2X, (float)pos2Y, m_viewID, view2X, view2Y, gui2X, gui2Y);
        ConvertRawPos(m_midPointX, m_midPointY, m_viewID, viewMidX, viewMidY, guiMidX, guiMidY);

        int   eventType = -1;
        float relScale  = 1.0f;
        float absScale  = 1.0f;

        if (released)
        {
            eventType = eGestureEvent_PinchEnd;
            m_state   = eGestureState_Finished;
        }
        else
        {
            STouchRecord* pPrev1 = (pAct1 != NULL && pRec1 != NULL) ? pAct1->GetPrevious(pRec1) : NULL;
            STouchRecord* pPrev2 = (pAct2 != NULL && pRec2 != NULL) ? pAct2->GetPrevious(pRec2) : NULL;

            bool moved1 = (pPrev1 != NULL) && (pPrev1->m_posX != pos1X || pPrev1->m_posY != pos1Y);
            bool moved2 = (pPrev2 != NULL) && (pPrev2->m_posX != pos2X || pPrev2->m_posY != pos2Y);
            if (!moved1 && !moved2)
            {
                return;
            }

            float currDist = CalcDistInches(pos2X - pos1X, pos2Y - pos1Y);
            absScale = (m_startInchDist > 0.0f) ? (currDist / m_startInchDist) : 1.0f;
            if (m_lastInchDist <= 0.0f)
            {
                return;
            }

            relScale = currDist / m_lastInchDist;
            m_lastInchDist = currDist;
            if (relScale > 1.0f)
            {
                eventType = eGestureEvent_PinchOut;
            }
            else if (relScale < 1.0f)
            {
                eventType = eGestureEvent_PinchIn;
            }
            else
            {
                return;
            }
        }

        CGestureEvent* pEv = new CGestureEvent();
        pEv->m_type    = eventType;
        pEv->m_dsmapID = CreateDsMap(
            23,
            "gesture",       (double)m_gestureID, (const char*)NULL,
            "touch1",        (double)touchID1,    (const char*)NULL,
            "touch2",        (double)touchID2,    (const char*)NULL,
            "posX1",         (double)view1X,      (const char*)NULL,
            "posY1",         (double)view1Y,      (const char*)NULL,
            "rawposX1",      (double)pos1X,       (const char*)NULL,
            "rawposY1",      (double)pos1Y,       (const char*)NULL,
            "guiposX1",      (double)gui1X,       (const char*)NULL,
            "guiposY1",      (double)gui1Y,       (const char*)NULL,
            "posX2",         (double)view2X,      (const char*)NULL,
            "posY2",         (double)view2Y,      (const char*)NULL,
            "rawposX2",      (double)pos2X,       (const char*)NULL,
            "rawposY2",      (double)pos2Y,       (const char*)NULL,
            "guiposX2",      (double)gui2X,       (const char*)NULL,
            "guiposY2",      (double)gui2Y,       (const char*)NULL,
            "midpointX",     (double)viewMidX,    (const char*)NULL,
            "midpointY",     (double)viewMidY,    (const char*)NULL,
            "rawmidpointX",  (double)m_midPointX, (const char*)NULL,
            "rawmidpointY",  (double)m_midPointY, (const char*)NULL,
            "guimidpointX",  (double)guiMidX,     (const char*)NULL,
            "guimidpointY",  (double)guiMidY,     (const char*)NULL,
            "relativescale", (double)relScale,    (const char*)NULL,
            "absolutescale", (double)absScale,    (const char*)NULL
        );
        pEv->m_instanceIDs  = m_instanceIDs;
        pEv->m_numInstances = m_numInstances;
        g_Gesture_Events.AddLast(pEv);
    }
}

bool CGesturePinch::IsUsingTouch(int _id)
{
    CTouchAction* pAct1 = GetTouchActionFromUID(m_touchUIDs[0]);
    CTouchAction* pAct2 = GetTouchActionFromUID(m_touchUIDs[1]);
    if (pAct1 != NULL && pAct1->m_touchID == _id)
    {
        return true;
    }
    if (pAct2 != NULL && pAct2->m_touchID == _id)
    {
        return true;
    }
    return false;
}

bool CGesturePinch::IsUsingTouchUID(int _uid)
{
    return (m_touchUIDs[0] == _uid || m_touchUIDs[1] == _uid);
}

void CGestureRotate::Update(int64 _currtime)
{
    (void)_currtime;

    CTouchAction* pAct1 = GetTouchActionFromUID(m_touchUIDs[0]);
    CTouchAction* pAct2 = GetTouchActionFromUID(m_touchUIDs[1]);

    int   pos1X = 0, pos1Y = 0;
    int   pos2X = 0, pos2Y = 0;
    float inch1X = 0.0f, inch1Y = 0.0f;
    float inch2X = 0.0f, inch2Y = 0.0f;
    int   touchID1 = -1;
    int   touchID2 = -1;
    bool  released = false;

    if (pAct1 != NULL)
    {
        touchID1 = pAct1->m_touchID;
        STouchRecord* pRec1 = pAct1->GetLatest();
        if (pRec1 != NULL)
        {
            pos1X  = pRec1->m_posX;
            pos1Y  = pRec1->m_posY;
            inch1X = pRec1->m_inchPosX;
            inch1Y = pRec1->m_inchPosY;
        }
        if (pAct1->m_released)
        {
            released = true;
        }
    }
    else
    {
        released = true;
    }

    if (pAct2 != NULL)
    {
        touchID2 = pAct2->m_touchID;
        STouchRecord* pRec2 = pAct2->GetLatest();
        if (pRec2 != NULL)
        {
            pos2X  = pRec2->m_posX;
            pos2Y  = pRec2->m_posY;
            inch2X = pRec2->m_inchPosX;
            inch2Y = pRec2->m_inchPosY;
        }
        if (pAct2->m_released)
        {
            released = true;
        }
    }
    else
    {
        released = true;
    }

    if (m_state == 0)
    {
        m_pivotX = (float)(pos1X + pos2X) * 0.5f;
        m_pivotY = (float)(pos1Y + pos2Y) * 0.5f;

        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_Rotating,
                                     m_pivotX, m_pivotY,
                                     &m_instanceIDs, &m_numInstances, false);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_RotateStart,
                                     m_pivotX, m_pivotY,
                                     &m_instanceIDs, &m_numInstances, true);
        GetInstanceListWithEventType(EVENT_GESTURE, eGestureEvent_RotateEnd,
                                     m_pivotX, m_pivotY,
                                     &m_instanceIDs, &m_numInstances, true);

        float dx = inch2X - inch1X;
        float dy = inch2Y - inch1Y;
        float len = sqrtf(dx * dx + dy * dy);
        if (len > 0.0f)
        {
            float angle = acosf(dy / len);
            if ((dx / len) < 0.0f)
            {
                angle = (GESTURE_PI - angle) + GESTURE_PI;
            }
            m_startAngle = angle;
            m_lastAngle  = angle;
        }

        m_viewID = GR_Window_Views_Get_ID((int)m_pivotX, (int)m_pivotY);

        float view1X = 0.0f, view1Y = 0.0f, gui1X = 0.0f, gui1Y = 0.0f;
        float view2X = 0.0f, view2Y = 0.0f, gui2X = 0.0f, gui2Y = 0.0f;
        float viewPivX = 0.0f, viewPivY = 0.0f, guiPivX = 0.0f, guiPivY = 0.0f;
        ConvertRawPos((float)pos1X, (float)pos1Y, m_viewID, view1X, view1Y, gui1X, gui1Y);
        ConvertRawPos((float)pos2X, (float)pos2Y, m_viewID, view2X, view2Y, gui2X, gui2Y);
        ConvertRawPos(m_pivotX, m_pivotY, m_viewID, viewPivX, viewPivY, guiPivX, guiPivY);

        CGestureEvent* pEv = new CGestureEvent();
        pEv->m_type    = eGestureEvent_RotateStart;
        pEv->m_dsmapID = CreateDsMap(
            23,
            "gesture",       (double)m_gestureID, (const char*)NULL,
            "touch1",        (double)touchID1,    (const char*)NULL,
            "touch2",        (double)touchID2,    (const char*)NULL,
            "posX1",         (double)view1X,      (const char*)NULL,
            "posY1",         (double)view1Y,      (const char*)NULL,
            "rawposX1",      (double)pos1X,       (const char*)NULL,
            "rawposY1",      (double)pos1Y,       (const char*)NULL,
            "guiposX1",      (double)gui1X,       (const char*)NULL,
            "guiposY1",      (double)gui1Y,       (const char*)NULL,
            "posX2",         (double)view2X,      (const char*)NULL,
            "posY2",         (double)view2Y,      (const char*)NULL,
            "rawposX2",      (double)pos2X,       (const char*)NULL,
            "rawposY2",      (double)pos2Y,       (const char*)NULL,
            "guiposX2",      (double)gui2X,       (const char*)NULL,
            "guiposY2",      (double)gui2Y,       (const char*)NULL,
            "pivotX",        (double)viewPivX,    (const char*)NULL,
            "pivotY",        (double)viewPivY,    (const char*)NULL,
            "rawpivotX",     (double)m_pivotX,    (const char*)NULL,
            "rawpivotY",     (double)m_pivotY,    (const char*)NULL,
            "guipivotX",     (double)guiPivX,     (const char*)NULL,
            "guipivotY",     (double)guiPivY,     (const char*)NULL,
            "relativeangle", 0.0,                 (const char*)NULL,
            "absoluteangle", 0.0,                 (const char*)NULL
        );
        pEv->m_instanceIDs  = m_instanceIDs;
        pEv->m_numInstances = m_numInstances;
        g_Gesture_Events.AddLast(pEv);
        m_state = 1;
        return;
    }

    if (m_state == 1)
    {
        float view1X = 0.0f, view1Y = 0.0f, gui1X = 0.0f, gui1Y = 0.0f;
        float view2X = 0.0f, view2Y = 0.0f, gui2X = 0.0f, gui2Y = 0.0f;
        float viewPivX = 0.0f, viewPivY = 0.0f, guiPivX = 0.0f, guiPivY = 0.0f;
        ConvertRawPos((float)pos1X, (float)pos1Y, m_viewID, view1X, view1Y, gui1X, gui1Y);
        ConvertRawPos((float)pos2X, (float)pos2Y, m_viewID, view2X, view2Y, gui2X, gui2Y);
        ConvertRawPos(m_pivotX, m_pivotY, m_viewID, viewPivX, viewPivY, guiPivX, guiPivY);

        int   eventType = -1;
        float relAngle  = 0.0f;

        if (released)
        {
            eventType = eGestureEvent_RotateEnd;
            m_state   = eGestureState_Finished;
        }
        else
        {
            float dx = inch2X - inch1X;
            float dy = inch2Y - inch1Y;
            float len = sqrtf(dx * dx + dy * dy);
            if (len <= 0.0f)
            {
                return;
            }
            float angle = acosf(dy / len);
            if ((dx / len) < 0.0f)
            {
                angle = (GESTURE_PI - angle) + GESTURE_PI;
            }
            if (angle == m_lastAngle)
            {
                return;
            }

            relAngle = angle - m_lastAngle;
            if (relAngle > GESTURE_PI)
            {
                relAngle = -(GESTURE_TWO_PI - relAngle);
            }
            m_absAngleChange += relAngle;
            m_lastAngle = angle;
            eventType   = eGestureEvent_Rotating;
        }

        CGestureEvent* pEv = new CGestureEvent();
        pEv->m_type    = eventType;
        pEv->m_dsmapID = CreateDsMap(
            23,
            "gesture",       (double)m_gestureID,                           (const char*)NULL,
            "touch1",        (double)touchID1,                              (const char*)NULL,
            "touch2",        (double)touchID2,                              (const char*)NULL,
            "posX1",         (double)view1X,                                (const char*)NULL,
            "posY1",         (double)view1Y,                                (const char*)NULL,
            "rawposX1",      (double)pos1X,                                 (const char*)NULL,
            "rawposY1",      (double)pos1Y,                                 (const char*)NULL,
            "guiposX1",      (double)gui1X,                                 (const char*)NULL,
            "guiposY1",      (double)gui1Y,                                 (const char*)NULL,
            "posX2",         (double)view2X,                                (const char*)NULL,
            "posY2",         (double)view2Y,                                (const char*)NULL,
            "rawposX2",      (double)pos2X,                                 (const char*)NULL,
            "rawposY2",      (double)pos2Y,                                 (const char*)NULL,
            "guiposX2",      (double)gui2X,                                 (const char*)NULL,
            "guiposY2",      (double)gui2Y,                                 (const char*)NULL,
            "pivotX",        (double)viewPivX,                              (const char*)NULL,
            "pivotY",        (double)viewPivY,                              (const char*)NULL,
            "rawpivotX",     (double)m_pivotX,                              (const char*)NULL,
            "rawpivotY",     (double)m_pivotY,                              (const char*)NULL,
            "guipivotX",     (double)guiPivX,                               (const char*)NULL,
            "guipivotY",     (double)guiPivY,                               (const char*)NULL,
            "relativeangle", (double)(relAngle * GESTURE_RAD_TO_DEG),       (const char*)NULL,
            "absoluteangle", (double)(m_absAngleChange * GESTURE_RAD_TO_DEG),(const char*)NULL
        );
        pEv->m_instanceIDs  = m_instanceIDs;
        pEv->m_numInstances = m_numInstances;
        g_Gesture_Events.AddLast(pEv);
    }
}

bool CGestureRotate::IsUsingTouch(int _id)
{
    CTouchAction* pAct1 = GetTouchActionFromUID(m_touchUIDs[0]);
    CTouchAction* pAct2 = GetTouchActionFromUID(m_touchUIDs[1]);
    if (pAct1 != NULL && pAct1->m_touchID == _id)
    {
        return true;
    }
    if (pAct2 != NULL && pAct2->m_touchID == _id)
    {
        return true;
    }
    return false;
}

bool CGestureRotate::IsUsingTouchUID(int _uid)
{
    return (m_touchUIDs[0] == _uid || m_touchUIDs[1] == _uid);
}

CGestureEvent::~CGestureEvent()
{
    if (m_dsmapID != -1)
    {
        DS_AutoMutex lock;
        if (themaps.arr[m_dsmapID] != NULL)
        {
            delete themaps.arr[m_dsmapID];
        }
        themaps.arr[m_dsmapID] = NULL;
    }
}

// ============================================================================
// GML gesture configuration bindings (Run_Handle_Interaction.cpp:2630-2776)
// ============================================================================

void F_GestureDragTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GestureDragTriggerTime = (int64)(YYGetReal(arg, 0) * 1000000.0);
}

void F_GestureDragDistance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GestureDragTriggerDistance = YYGetFloat(arg, 0);
}

void F_GestureFlickSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GestureFlickTriggerSpeed = YYGetFloat(arg, 0);
}

void F_GestureDoubleTapTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    // Preserves the original 1e7 multiplier from GameMaker Studio 1.4.9999
    g_GestureDoubleTapTriggerTime = (int64)(YYGetReal(arg, 0) * 10000000.0);
}

void F_GestureDoubleTapDistance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GestureDoubleTapTriggerDistance = YYGetFloat(arg, 0);
}

void F_GesturePinchDistance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GesturePinchTriggerDistance = YYGetFloat(arg, 0);
}

void F_GesturePinchAngleTowards(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GesturePinchPointAngleTowardsThreshold = YYGetFloat(arg, 0);
}

void F_GesturePinchAngleAway(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GesturePinchPointAngleAwayThreshold = YYGetFloat(arg, 0);
}

void F_GestureRotateTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GestureRotateTriggerTime = (int64)(YYGetReal(arg, 0) * 1000000.0);
}

void F_GestureRotateAngle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GestureRotateTriggerAngle = YYGetFloat(arg, 0);
}

void F_GestureTapCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    g_GestureUseTapCount = YYGetBool(arg, 0);
}

void F_GestureGetDragTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GestureDragTriggerTime / 1000000.0;
}

void F_GestureGetDragDistance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GestureDragTriggerDistance;
}

void F_GestureGetFlickSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GestureFlickTriggerSpeed;
}

void F_GestureGetDoubleTapTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GestureDoubleTapTriggerTime / 1000000.0;
}

void F_GestureGetDoubleTapDistance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GestureDoubleTapTriggerDistance;
}

void F_GestureGetPinchDistance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GesturePinchTriggerDistance;
}

void F_GestureGetPinchAngleTowards(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GesturePinchPointAngleTowardsThreshold;
}

void F_GestureGetPinchAngleAway(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GesturePinchPointAngleAwayThreshold;
}

void F_GestureGetRotateTime(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GestureRotateTriggerTime / 1000000.0;
}

void F_GestureGetRotateAngle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = (double)g_GestureRotateTriggerAngle;
}

void F_GestureGetTapCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val  = g_GestureUseTapCount ? 1.0 : 0.0;
}

void AddGestureFunctions()
{
    Function_Add("gesture_drag_time",              F_GestureDragTime,             1, false);
    Function_Add("gesture_drag_distance",          F_GestureDragDistance,         1, false);
    Function_Add("gesture_flick_speed",            F_GestureFlickSpeed,           1, false);
    Function_Add("gesture_double_tap_time",        F_GestureDoubleTapTime,        1, false);
    Function_Add("gesture_double_tap_distance",    F_GestureDoubleTapDistance,    1, false);
    Function_Add("gesture_pinch_distance",         F_GesturePinchDistance,        1, false);
    Function_Add("gesture_pinch_angle_towards",    F_GesturePinchAngleTowards,    1, false);
    Function_Add("gesture_pinch_angle_away",       F_GesturePinchAngleAway,       1, false);
    Function_Add("gesture_rotate_time",            F_GestureRotateTime,           1, false);
    Function_Add("gesture_rotate_angle",           F_GestureRotateAngle,          1, false);
    Function_Add("gesture_tap_count",              F_GestureTapCount,             1, false);
    Function_Add("gesture_get_drag_time",          F_GestureGetDragTime,          0, false);
    Function_Add("gesture_get_drag_distance",      F_GestureGetDragDistance,      0, false);
    Function_Add("gesture_get_flick_speed",        F_GestureGetFlickSpeed,        0, false);
    Function_Add("gesture_get_double_tap_time",    F_GestureGetDoubleTapTime,     0, false);
    Function_Add("gesture_get_double_tap_distance",F_GestureGetDoubleTapDistance, 0, false);
    Function_Add("gesture_get_pinch_distance",     F_GestureGetPinchDistance,     0, false);
    Function_Add("gesture_get_pinch_angle_towards",F_GestureGetPinchAngleTowards, 0, false);
    Function_Add("gesture_get_pinch_angle_away",   F_GestureGetPinchAngleAway,    0, false);
    Function_Add("gesture_get_rotate_time",        F_GestureGetRotateTime,        0, false);
    Function_Add("gesture_get_rotate_angle",       F_GestureGetRotateAngle,       0, false);
    Function_Add("gesture_get_tap_count",          F_GestureGetTapCount,          0, false);
}
