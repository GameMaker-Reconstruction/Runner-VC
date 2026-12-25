#include <time.h>
#include "Platform/Thread.h"

// ============================================================================
// POSIX pthread implementation of CThread (Platform/Thread_pthread.cpp)
// Included directly by Linux/ThreadM.cpp, matching original VC_Runner layout.
// ============================================================================

static void* thread_func_wrapper(void* pParam)
{
    CThread* pThread = (CThread*)pParam;
    void* ret = pThread->m_pThreadFunc(pParam);
    pThread->m_bRunning = false;
    return ret;
}

bool CThread::Start(PThreadFunc pFunc, void* pArg, ePriority priority)
{
    (void)priority;
    m_pFunctionArg = pArg;
    m_pThreadFunc  = pFunc;
    m_bRunning     = true;
    m_errorCode    = pthread_create(&m_hThread, NULL, thread_func_wrapper, this);
    if (m_errorCode != 0)
    {
        m_bRunning = false;
        return false;
    }
    return true;
}

int CThread::WaitForExit()
{
    int ret = pthread_join(m_hThread, NULL);
    return ret;
}

void CThread::Sleep(int sleepMilli)
{
    struct timespec ts;
    ts.tv_sec  = 0;
    ts.tv_nsec = sleepMilli * 1000000;
    nanosleep(&ts, NULL);
}
