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
    /* +0x0000 */ void*           m_pMutex;
#if defined(__LINUX__) || defined(__YYLINUX__) || defined(__APPLE__) || defined(__unix__)
    /* +0x0004 */ pthread_mutex_t m_hMutex;
#else
    /* +0x0004 */ unsigned char   m_hMutex[24];
#endif

public:
    Mutex(const char* _pName = NULL);
    ~Mutex();

    void Init(const char* _pName = NULL);
    bool Lock();
    void Unlock();
};

YY_LAYOUT_ASSERT(sizeof(Mutex) == 28, "Mutex size mismatch");
#if defined(__LINUX__) || defined(__YYLINUX__)
YY_LAYOUT_ASSERT(sizeof(pthread_mutex_t) == 24, "pthread_mutex_t size mismatch");
#endif

#endif // __PLATFORM_MUTEX_H__
