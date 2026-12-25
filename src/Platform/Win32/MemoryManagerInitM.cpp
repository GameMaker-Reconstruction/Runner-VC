// ============================================================================
// Platform/Win32/MemoryManagerInitM.cpp
// Win32 CRT pre-main MemoryManager initialization / shutdown hooks, fatal
// allocation handler, and legacy SMalloc block allocator.
// ============================================================================

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <new.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"

extern bool g_fNoErrorWindow;

// ============================================================================
// Legacy debug malloc block header (sizeof == 16 on x86)
// ============================================================================
struct SMalloc
{
    /* +0x0000 */ SMalloc*     m_pNext;
    /* +0x0004 */ SMalloc*     m_pPrev;
    /* +0x0008 */ unsigned int m_Flags;
    /* +0x000c */ int          m_Size;
};

YY_LAYOUT_ASSERT(sizeof(SMalloc) == 16, "SMalloc size mismatch");
YY_LAYOUT_ASSERT(offsetof(SMalloc, m_pNext) == 0,  "SMalloc::m_pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SMalloc, m_pPrev) == 4,  "SMalloc::m_pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SMalloc, m_Flags) == 8,  "SMalloc::m_Flags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SMalloc, m_Size)  == 12, "SMalloc::m_Size offset mismatch");

// ============================================================================
// Static initializer sentinel referenced by Platform/MemoryManager.cpp
// ============================================================================
class _Init
{
};

YY_LAYOUT_ASSERT(sizeof(_Init) == 1, "_Init size mismatch");

_Init g_init;

int g_DefaultBlockSize = 64 * 1024 * 1024;

// ============================================================================
// Out-of-memory handler registered with CRT new handler
// ============================================================================
int fatal_error_handler(size_t size)
{
    if (!g_fNoErrorWindow)
    {
        MessageBoxW(NULL, L"Out of Memory!", L"Fatal Memory Error", MB_TOPMOST);
    }
    printf("Out of Memory allocating %zu bytes\n", size);
    exit(-1);
}

// ============================================================================
// Pre-main CRT initialization and pre-termination hooks
// ============================================================================
extern "C" int YOYO_PreMain_Init()
{
    _set_new_handler(fatal_error_handler);
    _set_new_mode(1);
    MemoryManager::Init();
    return 0;
}

extern "C" int YOYO_PreMain_Quit()
{
    MemoryManager::Quit();
    return 0;
}

typedef int (__cdecl *_PIFV)(void);

#pragma section(".CRT$XIY", long, read)
__declspec(allocate(".CRT$XIY")) _PIFV pinit = YOYO_PreMain_Init;

#pragma section(".CRT$XPAA", long, read)
__declspec(allocate(".CRT$XPAA")) _PIFV pquit = YOYO_PreMain_Quit;

// ============================================================================
// Legacy large block allocator with halving fallback down to 1 MiB
// ============================================================================
SMalloc* MemoryManager::AllocateMallocBlock()
{
    SMalloc* pMem = (SMalloc*)malloc((size_t)g_DefaultBlockSize);
    if (pMem == NULL)
    {
        while (true)
        {
            g_DefaultBlockSize >>= 1;
            if (g_DefaultBlockSize < 0x100000)
            {
                break;
            }
            pMem = (SMalloc*)malloc((size_t)g_DefaultBlockSize);
            if (pMem != NULL)
            {
                break;
            }
        }
    }

    if (pMem != NULL)
    {
        pMem->m_pNext = NULL;
        pMem->m_pPrev = NULL;
        pMem->m_Flags = 0;
        pMem->m_Size  = g_DefaultBlockSize - (int)sizeof(SMalloc);
    }

    return pMem;
}
