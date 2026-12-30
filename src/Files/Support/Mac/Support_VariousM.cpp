// ============================================================================
// Files/Support/Mac/Support_VariousM.cpp
// macOS microsecond clock, sleep, and environment variable helpers.
// ============================================================================

#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

#include "Platform/common.h"
#include "GameMaker.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Support/Support_Various.h"

int64        nano         = 0;
static int64 timing_start = 0;

extern "C" void Timing_Init(void)
{
    timing_start  = 0;
    timing_start  = Timing_Time();
    g_TimingStart = timing_start;
}

extern "C" int64 Timing_Time(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return ((int64)tv.tv_sec * 1000000 + (int64)tv.tv_usec) - timing_start;
}

extern "C" void Timing_Sleep(int64 slp)
{
    if (slp <= 0)
    {
        return;
    }

    if (slp > 3000000)
    {
        slp = 3000000;
    }

    int64 start  = Timing_Time();
    int64 margin = (int64)(g_SleepMargin * 1000u);
    if (slp > margin)
    {
        usleep((useconds_t)(slp - margin));
    }

    int64 end = start + slp;
    int64 now;
    do
    {
        now = Timing_Time();
    }
    while (now >= start && now < end);
}

char* EnvironmentGetVariable(char* _pEnv)
{
    const char* pVal = getenv(_pEnv);
    if (pVal != NULL)
    {
        return (char*)YYStrDup(pVal);
    }
    return NULL;
}
