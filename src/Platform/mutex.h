#ifndef __PLATFORM_MUTEX_H__
#define __PLATFORM_MUTEX_H__

#include <stddef.h>
#if defined(__LINUX__) || defined(__YYLINUX__) || defined(__APPLE__) || defined(__unix__)
#include <pthread.h>
#endif
#include "Platform/common.h"

// ============================================================================
// Platform recursive mutex primitive (Platform/mutex.h:33)
// ============================================================================

class Mutex
{
private:
    void*           m_pMutex;
#if defined(__LINUX__) || defined(__YYLINUX__) || defined(__APPLE__) || defined(__unix__)
    pthread_mutex_t m_hMutex;
#else
    unsigned char   m_hMutex[24];
#endif

public:
    Mutex(const char* _pName = NULL);
    ~Mutex();

    void Init(const char* _pName = NULL);
    bool Lock();
    void Unlock();
};

#endif // __PLATFORM_MUTEX_H__
