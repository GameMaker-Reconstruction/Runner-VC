#ifndef __SUPPORT_TIMING_H__
#define __SUPPORT_TIMING_H__

// ============================================================================
// Files/Support/Support_Timing.h
// Low-level microsecond timing C routines and CTimingSource frame timer.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

#ifdef __cplusplus
extern "C" {
#endif

void  Timing_Init(void);
int64 Timing_Time(void);
void  Timing_Wait(int64 slp);
void  Timing_Sleep(int64 slp);

#ifdef __cplusplus
}
#endif

// ============================================================================
// Frame/wall-clock timing source (Files/Support/Support_Timing.h:19, sizeof == 36)
// ============================================================================

class CTimingSource
{
public:
    /* +0x0000 */ int64  m_elapsed_micros;
    /* +0x0008 */ int64  m_last_micros;
    /* +0x0010 */ bool   m_paused;
    /* +0x0014 */ double m_fps;
    /* +0x001c */ int64  m_delta_micros;

    CTimingSource()
    {
        m_elapsed_micros = 0;
        m_last_micros    = 0;
        m_paused         = false;
        m_fps            = 0.0;
        m_delta_micros   = 0;
    }

    void   Reset();
    void   Update();
    void   SetFrameRate(double _fps);

    void   Pause(bool _pause) { m_paused = _pause; }
    int64  ElapsedMicroSeconds() { return m_elapsed_micros; }
    double ElapsedSeconds() { return (double)m_elapsed_micros / 1000000.0; }
    int64  ElapsedFrames(int64 _frameLenMicros) { return (_frameLenMicros > 0) ? (m_elapsed_micros / _frameLenMicros) : 0; }
    bool   IsFixedTick() { return m_fps > 0.0; }
    double GetFPS();
};

YY_LAYOUT_ASSERT(sizeof(CTimingSource) == 36,                         "CTimingSource size mismatch");
YY_LAYOUT_ASSERT(offsetof(CTimingSource, m_elapsed_micros) == 0x00,   "CTimingSource::m_elapsed_micros offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTimingSource, m_last_micros) == 0x08,      "CTimingSource::m_last_micros offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTimingSource, m_paused) == 0x10,           "CTimingSource::m_paused offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTimingSource, m_fps) == 0x14,              "CTimingSource::m_fps offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTimingSource, m_delta_micros) == 0x1c,     "CTimingSource::m_delta_micros offset mismatch");

#endif // __SUPPORT_TIMING_H__
