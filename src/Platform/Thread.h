#ifndef __PLATFORM_THREAD_H__
#define __PLATFORM_THREAD_H__

#include <stddef.h>
#if defined(__LINUX__) || defined(__YYLINUX__) || defined(__APPLE__) || defined(__unix__)
#include <pthread.h>
#endif
#include "Platform/common.h"
#include "Platform/mutex.h"

// ============================================================================
// Platform thread abstraction (Platform/Thread.h:33)
// ============================================================================

typedef void* (*PThreadFunc)(void*);

#if defined(__LINUX__) || defined(__YYLINUX__) || defined(__APPLE__) || defined(__unix__)
typedef pthread_t YYHTHREAD;
#else
typedef unsigned long YYHTHREAD;
#endif

class CThread
{
public:
    enum ePriority
    {
        ePriority_Low    = 0,
        ePriority_Normal = 1,
        ePriority_High   = 2,
    };

    /* +0x0000 */ YYHTHREAD     m_hThread;
    /* +0x0004 */ int           m_errorCode;
    /* +0x0008 */ volatile bool m_bTerminate;
    /* +0x0009 */ volatile bool m_bRunning;
    /* +0x000a */ volatile bool m_bPaused;
    /* +0x000c */ void*         m_pFunctionArg;
    /* +0x0010 */ PThreadFunc   m_pThreadFunc;
    /* +0x0014 */ Mutex*        m_pTermMutex;

    CThread()
    {
        m_hThread      = 0;
        m_errorCode    = 0;
        m_bTerminate   = false;
        m_bRunning     = false;
        m_bPaused      = false;
        m_pFunctionArg = NULL;
        m_pThreadFunc  = NULL;
        m_pTermMutex   = new Mutex("TermMutex");
    }

    ~CThread()
    {
        if (m_pTermMutex != NULL)
        {
            delete m_pTermMutex;
        }
    }

    bool Start(PThreadFunc pFunc, void* pArg, ePriority priority = ePriority_Normal);
    int  WaitForExit();
    int  GetErrorCode() { return m_errorCode; }

    void RequestTerminate()
    {
        m_pTermMutex->Lock();
        m_bTerminate = true;
        m_pTermMutex->Unlock();
    }

    bool TerminateRequested()
    {
        m_pTermMutex->Lock();
        bool ret = m_bTerminate;
        m_pTermMutex->Unlock();
        return ret;
    }

    static void Sleep(int sleepMilli);
};

#ifndef __CTHREADLOCALSTORAGE_DEFINED__
#define __CTHREADLOCALSTORAGE_DEFINED__
class CThreadLocalStorage
{
public:
    static int   Alloc();
    static void  Store(int key, void* value);
    static void* Fetch(int key);
    static void  Free(int key);
};
#endif

YY_LAYOUT_ASSERT(sizeof(CThread) == 24, "CThread size mismatch");
YY_LAYOUT_ASSERT(offsetof(CThread, m_hThread) == 0, "CThread::m_hThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CThread, m_errorCode) == 4, "CThread::m_errorCode offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CThread, m_bTerminate) == 8, "CThread::m_bTerminate offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CThread, m_bRunning) == 9, "CThread::m_bRunning offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CThread, m_bPaused) == 10, "CThread::m_bPaused offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CThread, m_pFunctionArg) == 12, "CThread::m_pFunctionArg offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CThread, m_pThreadFunc) == 16, "CThread::m_pThreadFunc offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CThread, m_pTermMutex) == 20, "CThread::m_pTermMutex offset mismatch");

#endif // __PLATFORM_THREAD_H__
