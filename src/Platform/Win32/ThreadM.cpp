// ============================================================================
// Platform/Win32/ThreadM.cpp
// Win32 CThread and CThreadLocalStorage implementation.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <stdint.h>

#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"
#include "Platform/Thread.h"

extern int g_isMainThread_TLS_slot;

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

static DWORD WINAPI thread_func_wrapper(LPVOID pParam)
{
    TlsSetValue((DWORD)g_isMainThread_TLS_slot, NULL);
    CThread* pThread = (CThread*)pParam;
    void* ret = pThread->m_pThreadFunc(pParam);
    pThread->m_bRunning = false;
    return (DWORD)(uintptr_t)ret;
}

bool CThread::Start(PThreadFunc pFunc, void* pArg, ePriority priority)
{
    m_pFunctionArg = pArg;
    m_pThreadFunc  = pFunc;
    m_bRunning     = true;

    HANDLE hThread = CreateThread(NULL, 0, thread_func_wrapper, this, 0, NULL);
    m_hThread = (YYHTHREAD)(uintptr_t)hThread;
    if (hThread == NULL)
    {
        m_errorCode = (int)GetLastError();
        m_bRunning  = false;
        return false;
    }

    switch (priority)
    {
        case ePriority_Low:
            SetThreadPriority(hThread, THREAD_PRIORITY_BELOW_NORMAL);
            break;
        case ePriority_Normal:
            SetThreadPriority(hThread, THREAD_PRIORITY_NORMAL);
            break;
        case ePriority_High:
            SetThreadPriority(hThread, THREAD_PRIORITY_TIME_CRITICAL);
            break;
        default:
            break;
    }

    return true;
}

int CThread::WaitForExit()
{
    return (int)WaitForSingleObject((HANDLE)(uintptr_t)m_hThread, INFINITE);
}

void CThread::Sleep(int sleepMilli)
{
    ::Sleep((DWORD)sleepMilli);
}

int CThreadLocalStorage::Alloc()
{
    return (int)TlsAlloc();
}

void CThreadLocalStorage::Store(int key, void* value)
{
    TlsSetValue((DWORD)key, value);
}

void* CThreadLocalStorage::Fetch(int key)
{
    return TlsGetValue((DWORD)key);
}

void CThreadLocalStorage::Free(int key)
{
    TlsFree((DWORD)key);
}
