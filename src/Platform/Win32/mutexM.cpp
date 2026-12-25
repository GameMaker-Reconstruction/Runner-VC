// ============================================================================
// Platform/Win32/mutexM.cpp
// Win32 CRITICAL_SECTION recursive mutex implementation.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <stdlib.h>

#include "Platform/mutex.h"

Mutex::Mutex(const char* _pName)
{
    Init(_pName);
}

Mutex::~Mutex()
{
    DeleteCriticalSection((LPCRITICAL_SECTION)m_pMutex);
    free(m_pMutex);
}

void Mutex::Init(const char* _pName)
{
    (void)_pName;
    LPCRITICAL_SECTION pCS = (LPCRITICAL_SECTION)malloc(sizeof(CRITICAL_SECTION));
    m_pMutex = (void*)pCS;
    InitializeCriticalSectionAndSpinCount(pCS, 0x80000400u);
}

bool Mutex::Lock()
{
    EnterCriticalSection((LPCRITICAL_SECTION)m_pMutex);
    return true;
}

void Mutex::Unlock()
{
    LeaveCriticalSection((LPCRITICAL_SECTION)m_pMutex);
}
