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
YY_LAYOUT_ASSERT(sizeof(eGestureEvent) == 4, "eGestureEvent size mismatch");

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
YY_LAYOUT_ASSERT(sizeof(eGesture) == 4, "eGesture size mismatch");

enum eGestureState
{
    eGestureState_Invalid  = -2,
    eGestureState_Finished = -1,
    eGestureState_First    = 0
};
YY_LAYOUT_ASSERT(sizeof(eGestureState) == 4, "eGestureState size mismatch");

// ============================================================================
// STouchRecord (Files/Run/Run_Handle_Interaction.h:105, sizeof == 32)
// ============================================================================
struct STouchRecord
{
    /* +0x0000 */ int64 m_time;
    /* +0x0008 */ int   m_posX;
    /* +0x000c */ int   m_posY;
    /* +0x0010 */ float m_inchPosX;
    /* +0x0014 */ float m_inchPosY;
    /* +0x0018 */ float m_inchVelX;
    /* +0x001c */ float m_inchVelY;
};

YY_LAYOUT_ASSERT(sizeof(STouchRecord) == 32,                  "STouchRecord size mismatch");
YY_LAYOUT_ASSERT(offsetof(STouchRecord, m_time)     == 0x00,  "STouchRecord::m_time offset mismatch");
YY_LAYOUT_ASSERT(offsetof(STouchRecord, m_posX)     == 0x08,  "STouchRecord::m_posX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(STouchRecord, m_posY)     == 0x0c,  "STouchRecord::m_posY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(STouchRecord, m_inchPosX) == 0x10,  "STouchRecord::m_inchPosX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(STouchRecord, m_inchPosY) == 0x14,  "STouchRecord::m_inchPosY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(STouchRecord, m_inchVelX) == 0x18,  "STouchRecord::m_inchVelX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(STouchRecord, m_inchVelY) == 0x1c,  "STouchRecord::m_inchVelY offset mismatch");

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

    /* +0x0000 */ int          m_touchID;
    /* +0x0004 */ int          m_touchUID;
    /* +0x0008 */ STouchRecord m_startRec;
    /* +0x0028 */ STouchRecord m_recs[64];
    /* +0x0828 */ int          m_recHead;
    /* +0x082c */ int          m_recTail;
    /* +0x0830 */ bool         m_released;
    /* +0x0834 */ int64        m_releaseTime;
};

YY_LAYOUT_ASSERT(sizeof(CTouchAction) == 2108,                    "CTouchAction size mismatch");
YY_LAYOUT_ASSERT(offsetof(CTouchAction, m_touchID)     == 0x0000, "CTouchAction::m_touchID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTouchAction, m_touchUID)    == 0x0004, "CTouchAction::m_touchUID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTouchAction, m_startRec)    == 0x0008, "CTouchAction::m_startRec offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTouchAction, m_recs)        == 0x0028, "CTouchAction::m_recs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTouchAction, m_recHead)     == 0x0828, "CTouchAction::m_recHead offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTouchAction, m_recTail)     == 0x082c, "CTouchAction::m_recTail offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTouchAction, m_released)    == 0x0830, "CTouchAction::m_released offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTouchAction, m_releaseTime) == 0x0834, "CTouchAction::m_releaseTime offset mismatch");

// ============================================================================
// CGesture (Files/Run/Run_Handle_Interaction.h:200, sizeof == 40)
// Abstract base class for active gesture recognizers.
// ============================================================================
class CGesture
{
public:
    CGesture();
    virtual ~CGesture();

    /* +0x0004 */ int   m_gestureID;
    /* +0x0008 */ int   m_type;
    /* +0x000c */ int*  m_instanceIDs;
    /* +0x0010 */ int   m_numInstances;
    /* +0x0014 */ int   m_state;
    /* +0x0018 */ int64 m_stateStartTime;
    /* +0x0020 */ int64 m_lastTime;

    virtual void Update(int64 _currtime) = 0;
    virtual bool IsUsingTouch(int _id) = 0;
    virtual bool IsUsingTouchUID(int _uid) = 0;
    virtual int  NumUsedTouches() = 0;
};

YY_LAYOUT_ASSERT(sizeof(CGesture) == 40,                       "CGesture size mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesture, m_gestureID)      == 0x04, "CGesture::m_gestureID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesture, m_type)           == 0x08, "CGesture::m_type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesture, m_instanceIDs)    == 0x0c, "CGesture::m_instanceIDs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesture, m_numInstances)   == 0x10, "CGesture::m_numInstances offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesture, m_state)          == 0x14, "CGesture::m_state offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesture, m_stateStartTime) == 0x18, "CGesture::m_stateStartTime offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesture, m_lastTime)       == 0x20, "CGesture::m_lastTime offset mismatch");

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

    /* +0x0028 */ int   m_touchID;
    /* +0x002c */ int   m_viewID;
    /* +0x0030 */ int   m_posX;
    /* +0x0034 */ int   m_posY;
    /* +0x0038 */ int   m_lastPosX;
    /* +0x003c */ int   m_lastPosY;
    /* +0x0040 */ int   m_startPosX;
    /* +0x0044 */ int   m_startPosY;
    /* +0x0048 */ int   m_diffX;
    /* +0x004c */ int   m_diffY;
    /* +0x0050 */ float m_velX;
    /* +0x0054 */ float m_velY;
    /* +0x0058 */ float m_speed;

    virtual void Update(int64 _currtime) = 0;
    virtual bool IsUsingTouch(int _id) { return m_touchID == _id; }
    virtual bool IsUsingTouchUID(int _uid) { (void)_uid; return false; }
    virtual int  NumUsedTouches() { return 1; }
    virtual void CommonUpdate(int64 _currtime);
    virtual int  GenerateMap(int _posX, int _posY, int _lastPosX, int _lastPosY, int64 _currtime);
};

YY_LAYOUT_ASSERT(sizeof(CSingleFingerGesture) == 92,                      "CSingleFingerGesture size mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_touchID)    == 0x28,    "CSingleFingerGesture::m_touchID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_viewID)     == 0x2c,    "CSingleFingerGesture::m_viewID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_posX)       == 0x30,    "CSingleFingerGesture::m_posX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_posY)       == 0x34,    "CSingleFingerGesture::m_posY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_lastPosX)   == 0x38,    "CSingleFingerGesture::m_lastPosX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_lastPosY)   == 0x3c,    "CSingleFingerGesture::m_lastPosY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_startPosX)  == 0x40,    "CSingleFingerGesture::m_startPosX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_startPosY)  == 0x44,    "CSingleFingerGesture::m_startPosY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_diffX)      == 0x48,    "CSingleFingerGesture::m_diffX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_diffY)      == 0x4c,    "CSingleFingerGesture::m_diffY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_velX)       == 0x50,    "CSingleFingerGesture::m_velX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_velY)       == 0x54,    "CSingleFingerGesture::m_velY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSingleFingerGesture, m_speed)      == 0x58,    "CSingleFingerGesture::m_speed offset mismatch");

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

YY_LAYOUT_ASSERT(sizeof(CGestureUnknown) == 92, "CGestureUnknown size mismatch");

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

    /* +0x005c */ int m_tapCount;

    virtual void Update(int64 _currtime);
};

YY_LAYOUT_ASSERT(sizeof(CGestureTap) == 96,                  "CGestureTap size mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureTap, m_tapCount) == 0x5c,  "CGestureTap::m_tapCount offset mismatch");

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

YY_LAYOUT_ASSERT(sizeof(CGestureDoubleTap) == 96, "CGestureDoubleTap size mismatch");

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

YY_LAYOUT_ASSERT(sizeof(CGestureDrag) == 92, "CGestureDrag size mismatch");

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

    /* +0x0028 */ int   m_touchUIDs[2];
    /* +0x0030 */ float m_midPointX;
    /* +0x0034 */ float m_midPointY;
    /* +0x0038 */ float m_startInchDist;
    /* +0x003c */ float m_lastInchDist;
    /* +0x0040 */ int   m_viewID;

    virtual void Update(int64 _currtime);
    virtual bool IsUsingTouch(int _id);
    virtual bool IsUsingTouchUID(int _uid);
    virtual int  NumUsedTouches() { return 2; }
};

YY_LAYOUT_ASSERT(sizeof(CGesturePinch) == 68,                        "CGesturePinch size mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesturePinch, m_touchUIDs)     == 0x28,   "CGesturePinch::m_touchUIDs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesturePinch, m_midPointX)     == 0x30,   "CGesturePinch::m_midPointX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesturePinch, m_midPointY)     == 0x34,   "CGesturePinch::m_midPointY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesturePinch, m_startInchDist) == 0x38,   "CGesturePinch::m_startInchDist offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesturePinch, m_lastInchDist)  == 0x3c,   "CGesturePinch::m_lastInchDist offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGesturePinch, m_viewID)        == 0x40,   "CGesturePinch::m_viewID offset mismatch");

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

    /* +0x0028 */ int   m_touchUIDs[2];
    /* +0x0030 */ float m_pivotX;
    /* +0x0034 */ float m_pivotY;
    /* +0x0038 */ float m_startAngle;
    /* +0x003c */ float m_lastAngle;
    /* +0x0040 */ float m_absAngleChange;
    /* +0x0044 */ int   m_viewID;

    virtual void Update(int64 _currtime);
    virtual bool IsUsingTouch(int _id);
    virtual bool IsUsingTouchUID(int _uid);
    virtual int  NumUsedTouches() { return 2; }
};

YY_LAYOUT_ASSERT(sizeof(CGestureRotate) == 72,                         "CGestureRotate size mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureRotate, m_touchUIDs)      == 0x28,   "CGestureRotate::m_touchUIDs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureRotate, m_pivotX)         == 0x30,   "CGestureRotate::m_pivotX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureRotate, m_pivotY)         == 0x34,   "CGestureRotate::m_pivotY offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureRotate, m_startAngle)     == 0x38,   "CGestureRotate::m_startAngle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureRotate, m_lastAngle)      == 0x3c,   "CGestureRotate::m_lastAngle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureRotate, m_absAngleChange) == 0x40,   "CGestureRotate::m_absAngleChange offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureRotate, m_viewID)         == 0x44,   "CGestureRotate::m_viewID offset mismatch");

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

    /* +0x0000 */ int  m_type;
    /* +0x0004 */ int  m_dsmapID;
    /* +0x0008 */ int* m_instanceIDs;
    /* +0x000c */ int  m_numInstances;
};

YY_LAYOUT_ASSERT(sizeof(CGestureEvent) == 16,                       "CGestureEvent size mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureEvent, m_type)         == 0x00,   "CGestureEvent::m_type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureEvent, m_dsmapID)      == 0x04,   "CGestureEvent::m_dsmapID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureEvent, m_instanceIDs)  == 0x08,   "CGestureEvent::m_instanceIDs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGestureEvent, m_numInstances) == 0x0c,   "CGestureEvent::m_numInstances offset mismatch");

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
