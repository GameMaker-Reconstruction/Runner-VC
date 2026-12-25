#include "Platform/mutex.h"

// ============================================================================
// Linux POSIX recursive mutex implementation (Linux/mutexM.cpp)
// ============================================================================

Mutex::Mutex(const char* _pName)
{
    Init(_pName);
}

Mutex::~Mutex()
{
    pthread_mutex_destroy(&m_hMutex);
}

void Mutex::Init(const char* _pName)
{
    YY_LAYOUT_ASSERT(offsetof(Mutex, m_pMutex) == 0, "Mutex::m_pMutex offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(Mutex, m_hMutex) == 4, "Mutex::m_hMutex offset mismatch");
    (void)_pName;
    pthread_mutexattr_t Attr;
    pthread_mutexattr_init(&Attr);
    pthread_mutexattr_settype(&Attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&m_hMutex, &Attr);
}

bool Mutex::Lock()
{
    int ret = pthread_mutex_lock(&m_hMutex);
    return (ret == 0);
}

void Mutex::Unlock()
{
    pthread_mutex_unlock(&m_hMutex);
}
