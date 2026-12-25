#ifndef __RUN_HANDLE_INTERACTION_H__
#define __RUN_HANDLE_INTERACTION_H__

// ============================================================================
// Files/Run/Run_Handle_Interaction.h
// Keyboard, mouse, joystick, and multi-touch gesture recognition subsystem.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/SLinkedList.h"

// ============================================================================
// Gesture enumerations (Files/Run/Run_Handle_Interaction.h:54-103)
// ============================================================================

enum eGestureEvent
{
    eGestureEvent_Tap         = 0,
    eGestureEvent_DoubleTap   = 1,
    eGestureEvent_DragStart   = 2,
    eGestureEvent_DragMove    = 3,
    eGestureEvent_DragEnd     = 4,
    eGestureEvent_Flick       = 5,
    eGestureEvent_PinchStart  = 6,
    eGestureEvent_PinchIn     = 7,
    eGestureEvent_PinchOut    = 8,
    eGestureEvent_PinchEnd    = 9,
    eGestureEvent_RotateStart = 10,
    eGestureEvent_Rotating    = 11,
    eGestureEvent_RotateEnd   = 12,
    eGestureEvent_Num         = 13
};

enum eGesture
{
    eGesture_Invalid   = -1,
    eGesture_Unknown   = 0,
    eGesture_Tap       = 1,
    eGesture_DoubleTap = 2,
    eGesture_Drag      = 3,
    eGesture_Pinch     = 4,
    eGesture_Rotate    = 5
};

enum eGestureState
{
    eGestureState_Invalid  = -2,
    eGestureState_Finished = -1,
    eGestureState_First    = 0
};

// ============================================================================
// STouchRecord (Files/Run/Run_Handle_Interaction.h:105, sizeof == 32)
// ============================================================================
struct STouchRecord
{
    int64 m_time;
    int   m_posX;
    int   m_posY;
    float m_inchPosX;
    float m_inchPosY;
    float m_inchVelX;
    float m_inchVelY;
};

// ============================================================================
// CTouchAction (Files/Run/Run_Handle_Interaction.h:118, sizeof == 2108)
// Ring buffer of up to 64 historical touch samples for a single active touch.
// ============================================================================
class CTouchAction
{
public:
    CTouchAction();

    void AddRecord(int64 _time, int _x, int _y);

    STouchRecord* GetLatest()
    {
        if (m_recHead == m_recTail)
        {
            return NULL;
        }
        int idx = (m_recHead + 63) & 63;
        return &m_recs[idx];
    }

    STouchRecord* GetPrevious(STouchRecord* _pRec)
    {
        if (_pRec == NULL || m_recHead == m_recTail)
        {
            return NULL;
        }
        unsigned int byteOff = (unsigned int)((char*)_pRec - (char*)m_recs);
        if (byteOff >= sizeof(m_recs))
        {
            return NULL;
        }
        int idx = ((int)(byteOff / sizeof(STouchRecord)) + 63) & 63;
        if (m_recHead >= m_recTail)
        {
            if (idx >= m_recTail && idx < m_recHead)
            {
                return &m_recs[idx];
            }
        }
        else
        {
            if (idx < m_recHead || idx >= m_recTail)
            {
                return &m_recs[idx];
            }
        }
        return NULL;
    }

    void GetStartToLatestDiffInches(float& _outX, float& _outY)
    {
        STouchRecord* pLatest = GetLatest();
        if (pLatest != NULL)
        {
            _outX = pLatest->m_inchPosX - m_startRec.m_inchPosX;
            _outY = pLatest->m_inchPosY - m_startRec.m_inchPosY;
        }
        else
        {
            _outX = 0.0f;
            _outY = 0.0f;
        }
    }

    int          m_touchID;
    int          m_touchUID;
    STouchRecord m_startRec;
    STouchRecord m_recs[64];
    int          m_recHead;
    int          m_recTail;
    bool         m_released;
    int64        m_releaseTime;
};

// ============================================================================
// CGesture (Files/Run/Run_Handle_Interaction.h:200, sizeof == 40)
// Abstract base class for active gesture recognizers.
// ============================================================================
class CGesture
{
public:
    CGesture();
    virtual ~CGesture();

    int   m_gestureID;
    int   m_type;
    int*  m_instanceIDs;
    int   m_numInstances;
    int   m_state;
    int64 m_stateStartTime;
    int64 m_lastTime;

    virtual void Update(int64 _currtime) = 0;
    virtual bool IsUsingTouch(int _id) = 0;
    virtual bool IsUsingTouchUID(int _uid) = 0;
    virtual int  NumUsedTouches() = 0;
};

// ============================================================================
// CSingleFingerGesture (Files/Run/Run_Handle_Interaction.h:221, sizeof == 92)
// ============================================================================
class CSingleFingerGesture : public CGesture
{
public:
    CSingleFingerGesture()
        : CGesture()
    {
        m_touchID   = -1;
        m_viewID    = -1;
        m_posX      = 0;
        m_posY      = 0;
        m_lastPosX  = 0;
        m_lastPosY  = 0;
        m_startPosX = 0;
        m_startPosY = 0;
        m_diffX     = 0;
        m_diffY     = 0;
        m_velX      = 0.0f;
        m_velY      = 0.0f;
        m_speed     = 0.0f;
    }

    virtual ~CSingleFingerGesture() {}

    int   m_touchID;
    int   m_viewID;
    int   m_posX;
    int   m_posY;
    int   m_lastPosX;
    int   m_lastPosY;
    int   m_startPosX;
    int   m_startPosY;
    int   m_diffX;
    int   m_diffY;
    float m_velX;
    float m_velY;
    float m_speed;

    virtual void Update(int64 _currtime) = 0;
    virtual bool IsUsingTouch(int _id) { return m_touchID == _id; }
    virtual bool IsUsingTouchUID(int _uid) { (void)_uid; return false; }
    virtual int  NumUsedTouches() { return 1; }
    virtual void CommonUpdate(int64 _currtime);
    virtual int  GenerateMap(int _posX, int _posY, int _lastPosX, int _lastPosY, int64 _currtime);
};

// ============================================================================
// CGestureUnknown (Files/Run/Run_Handle_Interaction.h:267, sizeof == 92)
// ============================================================================
class CGestureUnknown : public CSingleFingerGesture
{
public:
    CGestureUnknown()
        : CSingleFingerGesture()
    {
        m_type = eGesture_Unknown;
    }

    virtual ~CGestureUnknown() {}

    virtual void Update(int64 _currtime);
};

// ============================================================================
// CGestureTap (Files/Run/Run_Handle_Interaction.h:286, sizeof == 96)
// ============================================================================
class CGestureTap : public CSingleFingerGesture
{
public:
    CGestureTap()
        : CSingleFingerGesture()
    {
        m_type     = eGesture_Tap;
        m_tapCount = 0;
    }

    virtual ~CGestureTap() {}

    int m_tapCount;

    virtual void Update(int64 _currtime);
};

// ============================================================================
// CGestureDoubleTap (Files/Run/Run_Handle_Interaction.h:310, sizeof == 96)
// ============================================================================
class CGestureDoubleTap : public CGestureTap
{
public:
    CGestureDoubleTap()
        : CGestureTap()
    {
        m_type = eGesture_DoubleTap;
    }

    virtual ~CGestureDoubleTap() {}

    virtual void Update(int64 _currtime);
};

// ============================================================================
// CGestureDrag (Files/Run/Run_Handle_Interaction.h:328, sizeof == 92)
// ============================================================================
class CGestureDrag : public CSingleFingerGesture
{
public:
    CGestureDrag()
        : CSingleFingerGesture()
    {
        m_type = eGesture_Drag;
    }

    virtual ~CGestureDrag() {}

    virtual void Update(int64 _currtime);
};

// ============================================================================
// CGesturePinch (Files/Run/Run_Handle_Interaction.h:348, sizeof == 68)
// ============================================================================
class CGesturePinch : public CGesture
{
public:
    CGesturePinch()
        : CGesture()
    {
        m_type          = eGesture_Pinch;
        m_touchUIDs[0]  = -1;
        m_touchUIDs[1]  = -1;
        m_midPointX     = 0.0f;
        m_midPointY     = 0.0f;
        m_startInchDist = 0.0f;
        m_lastInchDist  = 0.0f;
        m_viewID        = -1;
    }

    virtual ~CGesturePinch() {}

    int   m_touchUIDs[2];
    float m_midPointX;
    float m_midPointY;
    float m_startInchDist;
    float m_lastInchDist;
    int   m_viewID;

    virtual void Update(int64 _currtime);
    virtual bool IsUsingTouch(int _id);
    virtual bool IsUsingTouchUID(int _uid);
    virtual int  NumUsedTouches() { return 2; }
};

// ============================================================================
// CGestureRotate (Files/Run/Run_Handle_Interaction.h:384, sizeof == 72)
// ============================================================================
class CGestureRotate : public CGesture
{
public:
    CGestureRotate()
        : CGesture()
    {
        m_type           = eGesture_Rotate;
        m_touchUIDs[0]   = -1;
        m_touchUIDs[1]   = -1;
        m_pivotX         = 0.0f;
        m_pivotY         = 0.0f;
        m_startAngle     = 0.0f;
        m_lastAngle      = 0.0f;
        m_absAngleChange = 0.0f;
        m_viewID         = -1;
    }

    virtual ~CGestureRotate() {}

    int   m_touchUIDs[2];
    float m_pivotX;
    float m_pivotY;
    float m_startAngle;
    float m_lastAngle;
    float m_absAngleChange;
    int   m_viewID;

    virtual void Update(int64 _currtime);
    virtual bool IsUsingTouch(int _id);
    virtual bool IsUsingTouchUID(int _uid);
    virtual int  NumUsedTouches() { return 2; }
};

// ============================================================================
// CGestureEvent (Files/Run/Run_Handle_Interaction.h:423, sizeof == 16)
// Queued gesture event with owned DS map ID and borrowed instance ID array.
// ============================================================================
class CGestureEvent
{
public:
    CGestureEvent()
    {
        m_type         = -1;
        m_dsmapID      = -1;
        m_instanceIDs  = NULL;
        m_numInstances = 0;
    }

    ~CGestureEvent();

    int  m_type;
    int  m_dsmapID;
    int* m_instanceIDs;
    int  m_numInstances;
};

// ============================================================================
// Interaction & gesture globals (defined in Run_Handle_Interaction.cpp)
// ============================================================================
extern SLinkedList<CGesture>      g_Gestures;
extern SLinkedList<CGestureEvent> g_Gesture_Events;
extern SLinkedList<CTouchAction>  g_TouchActions;

extern int   g_GestureID;
extern int   g_TouchUID;

extern int64 g_GestureDragTriggerTime;
extern float g_GestureDragTriggerDistance;
extern float g_GestureFlickTriggerSpeed;

extern int64 g_GestureDoubleTapTriggerTime;
extern float g_GestureDoubleTapTriggerDistance;

extern float g_GesturePinchTriggerDistance;
extern float g_GesturePinchPointAngleTowardsThreshold;
extern float g_GesturePinchPointAngleAwayThreshold;
extern float g_GesturePinchVelAngleAwayThreshold;

extern int64 g_GestureRotateTriggerTime;
extern float g_GestureRotateTriggerAngle;

extern bool  g_GestureUseTapCount;

// ============================================================================
// Interaction & gesture functions
// ============================================================================
void HandleKey(int key);
void HandleKeyPress(int key);
void HandleKeyRelease(int key);
void HandleKeyboard();

void HandleMouseGlobal(int ind);
void HandleButton(int ind);
void HandleEnter();
void HandleMouse();

void HandleJoy(int ind);
void HandleJoystick();

void  CleanGestures();
float ConvertXDPI(float _x);
float ConvertYDPI(float _y);
float CalcDistInches(int _x, int _y);
void  CalcVelocity(float _x0, float _y0, float _x1, float _y1, float _time, float& _out_x, float& _out_y);
void  GetInstanceListWithEventType(int _event_type, int _event_subtype, float _rawx, float _rawy,
                                   int** _out_instanceIDs, int* _out_numInstances, bool _composite);
int   ConvertGestureEventToGMEvent(int _event, bool _global);
void  ProcessGestureEvents();
void  UpdateTouchActions(int64 _time);
bool  IsTouchDown(int _touchID, int _touchUID = -1);
CTouchAction* GetTouchAction(int _touchID, int _touchUID = -1);
CTouchAction* GetTouchActionFromUID(int _touchUID);
void  AddSingleFingerGestures(int64 _time);
void  TestForNewPinches(int64 _time);
void  TestForNewRotates(int64 _time);
void  AddMultiFingerGestures(int64 _time);
void  HandleGestures();
void  ConvertRawPos(float _rawX, float _rawY, int _viewID,
                    float& _outViewX, float& _outViewY, float& _outGUIX, float& _outGUIY);

void AddGestureFunctions();

#endif // __RUN_HANDLE_INTERACTION_H__
