#ifndef __FUNCTION_PUSH_H__
#define __FUNCTION_PUSH_H__

// ============================================================================
// Files/Function/Function_Push.h
// Push notification event type enumeration, queued notification event node,
// and push notification subsystem interface.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Push notification event types (Files/Function/Function_Push.h:4, size == 4)
// ============================================================================

enum ePushEventType
{
    ePush_Register      = 0,
    ePush_Remote        = 1,
    ePush_Local         = 2,
    ePush_NumEventTypes = 3,
};

YY_LAYOUT_ASSERT(sizeof(ePushEventType) == 4, "ePushEventType size mismatch");

// ============================================================================
// Queued push notification event (Files/Function/Function_Push.h:14, sizeof == 16)
// ============================================================================

struct SPushNotificationEvent
{
    /* +0x0000 */ SPushNotificationEvent* m_pNext;
    /* +0x0004 */ int                     mStatus;
    /* +0x0008 */ ePushEventType          mType;
    /* +0x000c */ char*                   m_pPayload;

    SPushNotificationEvent(int _status, ePushEventType _type, const char* pszData);
    ~SPushNotificationEvent();
};

YY_LAYOUT_ASSERT(sizeof(SPushNotificationEvent) == 16,                  "SPushNotificationEvent size mismatch");
YY_LAYOUT_ASSERT(offsetof(SPushNotificationEvent, m_pNext)    == 0x00,  "SPushNotificationEvent::m_pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SPushNotificationEvent, mStatus)    == 0x04,  "SPushNotificationEvent::mStatus offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SPushNotificationEvent, mType)      == 0x08,  "SPushNotificationEvent::mType offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SPushNotificationEvent, m_pPayload) == 0x0c,  "SPushNotificationEvent::m_pPayload offset mismatch");

// ============================================================================
// Push notification queue & GML registration API (Function_Push.cpp)
// ============================================================================

void Push_InitQueue();
void Push_DispatchEvents();
void Push_SendEvent(bool _bSuccess, ePushEventType _type, const char* _pszData);
void InitPushFunctions();

#endif // __FUNCTION_PUSH_H__
