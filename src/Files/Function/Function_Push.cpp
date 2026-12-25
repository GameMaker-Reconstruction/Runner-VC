// ============================================================================
// Files/Function/Function_Push.cpp
// Push notification event queue and Linux GML function stubs.
// ============================================================================

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Function.h"
#include "Files/Function/Function_Push.h"

// ============================================================================
// File-scope globals
// ============================================================================

SPushNotificationEvent* g_pPushHead         = NULL;
static bool             g_bQueueInitialised = false;
static Mutex*           g_pPushMutex        = NULL;

// ----------------------------------------------------------------------------
// SPushNotificationEvent::SPushNotificationEvent (0x007303c0)
// ----------------------------------------------------------------------------
SPushNotificationEvent::SPushNotificationEvent(int _status, ePushEventType _type, const char* pszData)
    : m_pNext(NULL)
    , mStatus(_status)
    , mType(_type)
    , m_pPayload(NULL)
{
    m_pPayload = (char*)YYStrDup(pszData);
}

// ----------------------------------------------------------------------------
// SPushNotificationEvent::~SPushNotificationEvent (0x00730400)
// ----------------------------------------------------------------------------
SPushNotificationEvent::~SPushNotificationEvent()
{
    MemoryManager::Free(m_pPayload);
    m_pPayload = NULL;
}

// ----------------------------------------------------------------------------
// Push_InitQueue (0x00730420)
// ----------------------------------------------------------------------------
void Push_InitQueue()
{
    if (!g_bQueueInitialised)
    {
        g_pPushMutex        = new Mutex();
        g_pPushHead         = NULL;
        g_bQueueInitialised = true;
    }
}

// ----------------------------------------------------------------------------
// Push_DispatchEvents (0x00730480)
// ----------------------------------------------------------------------------
void Push_DispatchEvents()
{
}

// ----------------------------------------------------------------------------
// F_Push_LocalNotification (0x00730490)
// ----------------------------------------------------------------------------
void F_Push_LocalNotification(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;
    dbg_csol.Output("Push notification functionality not supported on this platform\n");
}

// ----------------------------------------------------------------------------
// F_Push_GetFirstLocalNotification (0x007304d0)
// ----------------------------------------------------------------------------
void F_Push_GetFirstLocalNotification(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

// ----------------------------------------------------------------------------
// F_Push_GetNextLocalNotification (0x007304f0)
// ----------------------------------------------------------------------------
void F_Push_GetNextLocalNotification(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

// ----------------------------------------------------------------------------
// F_Push_CancelLocalNotification (0x00730510)
// ----------------------------------------------------------------------------
void F_Push_CancelLocalNotification(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;
}

// ----------------------------------------------------------------------------
// InitPushFunctions (0x00730530)
// ----------------------------------------------------------------------------
void InitPushFunctions()
{
    init_csol.Output("InitPushFunctions...");
    Function_Add("push_local_notification",           F_Push_LocalNotification,         4, false);
    Function_Add("push_get_first_local_notification", F_Push_GetFirstLocalNotification, 1, false);
    Function_Add("push_get_next_local_notification",  F_Push_GetNextLocalNotification,  1, false);
    Function_Add("push_cancel_local_notification",    F_Push_CancelLocalNotification,   1, false);
}

// ----------------------------------------------------------------------------
// Push_SendEvent (0x007305e0)
// ----------------------------------------------------------------------------
void Push_SendEvent(bool _bSuccess, ePushEventType _type, const char* _pszData)
{
    SPushNotificationEvent* pEvent = new SPushNotificationEvent(_bSuccess ? 1 : 0, _type, _pszData);
    dbg_csol.Output("Queue PushEvent: type=%d\n", pEvent->mType);

    if (!g_bQueueInitialised)
    {
        Push_InitQueue();
    }

    g_pPushMutex->Lock();
    pEvent->m_pNext = g_pPushHead;
    g_pPushHead     = pEvent;
    g_pPushMutex->Unlock();
}
