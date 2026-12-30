#ifndef __PLATFORM_THREAD_H__
#define __PLATFORM_THREAD_H__

#include <stddef.h>
#include <stdint.h>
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
typedef uintptr_t YYHTHREAD;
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

    YYHTHREAD     m_hThread;
    int           m_errorCode;
    volatile bool m_bTerminate;
    volatile bool m_bRunning;
    volatile bool m_bPaused;
    void*         m_pFunctionArg;
    PThreadFunc   m_pThreadFunc;
    Mutex*        m_pTermMutex;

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

#endif // __PLATFORM_THREAD_H__
