// ============================================================================
// Files/Support/Linux/Support_VariousM.cpp
// Linux monotonic microsecond clock, sleep, and environment variable helpers.
// ============================================================================

#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "Platform/common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Support/Support_Various.h"

// ============================================================================
// File-scope globals (Files/Support/Linux/Support_VariousM.cpp:29)
// ============================================================================

static int64 timing_start = 0;

// ============================================================================
// Timing_Init (Files/Support/Linux/Support_VariousM.cpp:30, 0x00672c90)
// ============================================================================

extern "C" void Timing_Init(void)
{
    timing_start = 0;
    timing_start = Timing_Time();
    g_TimingStart = timing_start;
}

// ============================================================================
// Timing_Time (Files/Support/Linux/Support_VariousM.cpp:46, 0x00672d40)
// ============================================================================

extern "C" int64 Timing_Time(void)
{
    struct timespec tp;
    clock_gettime(CLOCK_MONOTONIC, &tp);
    int64 now = (int64)(((double)tp.tv_nsec + (double)tp.tv_sec * 1000000000.0) / 1000.0);
    return now - timing_start;
}

// ============================================================================
// Timing_Sleep (Files/Support/Linux/Support_VariousM.cpp:82, 0x00672dc0)
// ============================================================================

extern "C" void Timing_Sleep(int64 slp)
{
    int64 rem  = slp;
    int64 prev = Timing_Time();

    while (rem > 1000)
    {
        usleep(1000);
        int64 curr = Timing_Time();
        rem -= (curr - prev);
        prev = curr;
    }

    while (rem > 0)
    {
        int64 curr = Timing_Time();
        rem -= (curr - prev);
        prev = curr;
    }
}

// ============================================================================
// EnvironmentGetVariable (Files/Support/Linux/Support_VariousM.cpp:101, 0x00672fc0)
// ============================================================================

char* EnvironmentGetVariable(char* _pEnv)
{
    const char* pVal = getenv(_pEnv);
    if (pVal != NULL)
    {
        return (char*)YYStrDup(pVal);
    }
    return NULL;
}
