// ============================================================================
// Files/Support/Win32/Support_VariousM.cpp
// Win32 high-resolution microsecond timing, sleep, and environment variable
// helpers.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <malloc.h>
#include <stdlib.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "GameMaker.h"
#include "Files/Support/Support_Various.h"

// ============================================================================
// File-scope & exported timing state
// ============================================================================

LARGE_INTEGER        timing_start;
static LARGE_INTEGER perfFreq;
bool                 g_BusyWaitOnly = false;

// ============================================================================
// Timing_Init
// ============================================================================

extern "C" void Timing_Init(void)
{
    if (QueryPerformanceFrequency(&perfFreq))
    {
        QueryPerformanceCounter(&timing_start);
        g_TimingStart = timing_start.QuadPart;
    }
    else
    {
        timing_start.QuadPart = (LONGLONG)(1000u * GetTickCount());
        perfFreq.QuadPart     = 0;
        g_TimingStart         = timing_start.QuadPart;
    }
}

// ============================================================================
// Timing_Time
// ============================================================================

extern "C" int64 Timing_Time(void)
{
    LARGE_INTEGER count;
    count.QuadPart = 0;

    if (perfFreq.QuadPart == 0)
    {
        return (int64)(1000u * GetTickCount()) - timing_start.QuadPart;
    }

    QueryPerformanceCounter(&count);
    return (1000000LL * (count.QuadPart - timing_start.QuadPart)) / perfFreq.QuadPart;
}

// ============================================================================
// Timing_Sleep
// ============================================================================

extern "C" void Timing_Sleep(int64 slp)
{
    if (slp > 0)
    {
        if (slp >= 3000000LL)
        {
            slp = 3000000LL;
        }

        int64 starttime = Timing_Time();
        int64 endtime   = starttime + slp;

        if (!g_BusyWaitOnly)
        {
            int64 waitMs = (slp - (int64)(1000u * g_SleepMargin)) / 1000LL;
            if (waitMs < 0)
            {
                waitMs = 0;
            }
            if (waitMs != 0)
            {
                LARGE_INTEGER ft;
                ft.QuadPart = -10000LL * waitMs;
                HANDLE hTimer = CreateWaitableTimerW(NULL, TRUE, NULL);
                if (hTimer != NULL)
                {
                    SetWaitableTimer(hTimer, &ft, 0, NULL, NULL, FALSE);
                    WaitForSingleObject(hTimer, INFINITE);
                    CloseHandle(hTimer);
                }
            }
        }

        int64 curr;
        do
        {
            ProcessMessages();
            curr = Timing_Time();
        }
        while (curr >= starttime && curr < endtime);
    }
}

// ============================================================================
// EnvironmentGetVariable
// ============================================================================

char* EnvironmentGetVariable(char* _pEnv)
{
    int wLen = MultiByteToWideChar(CP_UTF8, 0, _pEnv, -1, NULL, 0);
    wchar_t* pWEnv = (wchar_t*)_alloca(sizeof(wchar_t) * (size_t)wLen + 2);
    MultiByteToWideChar(CP_UTF8, 0, _pEnv, -1, pWEnv, wLen);

    wchar_t* pVal = _wgetenv(pWEnv);
    if (pVal != NULL)
    {
        int utf8Len = WideCharToMultiByte(CP_UTF8, 0, pVal, -1, NULL, 0, NULL, NULL);
        char* pOut = (char*)MemoryManager::Alloc((size_t)(utf8Len + 1), __FILE__, __LINE__, true);
        WideCharToMultiByte(CP_UTF8, 0, pVal, -1, pOut, utf8Len, NULL, NULL);
        return pOut;
    }

    return NULL;
}
