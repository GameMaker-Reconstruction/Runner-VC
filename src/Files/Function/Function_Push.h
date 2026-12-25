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

// ============================================================================
// Queued push notification event (Files/Function/Function_Push.h:14, sizeof == 16)
// ============================================================================

struct SPushNotificationEvent
{
    SPushNotificationEvent* m_pNext;
    int                     mStatus;
    ePushEventType          mType;
    char*                   m_pPayload;

    SPushNotificationEvent(int _status, ePushEventType _type, const char* pszData);
    ~SPushNotificationEvent();
};

// ============================================================================
// Push notification queue & GML registration API (Function_Push.cpp)
// ============================================================================

void Push_InitQueue();
void Push_DispatchEvents();
void Push_SendEvent(bool _bSuccess, ePushEventType _type, const char* _pszData);
void InitPushFunctions();

#endif // __FUNCTION_PUSH_H__
