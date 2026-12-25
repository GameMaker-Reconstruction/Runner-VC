// ============================================================================
// Files/Support/Support_Timing.cpp
// CTimingSource implementation supporting both fixed-timestep FPS mode and
// wall-clock microsecond timing mode.
// ============================================================================

#include "Files/Support/Support_Timing.h"

// ============================================================================
// CTimingSource::Reset (Files/Support/Support_Timing.h:37, 0x0066e480)
// ============================================================================

void CTimingSource::Reset()
{
    m_elapsed_micros = 0;
    if (m_fps <= 0.0)
    {
        m_last_micros = 0;
    }
    else
    {
        m_last_micros = Timing_Time();
    }
    m_delta_micros = 0;
    m_paused       = false;
}

// ============================================================================
// CTimingSource::Update (Files/Support/Support_Timing.h:38, 0x0066e4e0)
// ============================================================================

void CTimingSource::Update()
{
    int64 curr;
    if (m_fps <= 0.0)
    {
        curr = Timing_Time();
    }
    else
    {
        curr = m_last_micros + (int64)((1.0 / m_fps) * 1000000.0);
    }

    int64 delta = curr - m_last_micros;
    m_delta_micros = delta;
    if (!m_paused)
    {
        m_elapsed_micros += delta;
    }
    m_last_micros = curr;
}

// ============================================================================
// CTimingSource::SetFrameRate (Files/Support/Support_Timing.h:39, 0x0066e590)
// ============================================================================

void CTimingSource::SetFrameRate(double _fps)
{
    m_fps = _fps;
    Reset();
}

// ============================================================================
// CTimingSource::GetFPS (Files/Support/Support_Timing.h:52, 0x0066e5f0)
// ============================================================================

double CTimingSource::GetFPS()
{
    if (m_fps > 0.0)
    {
        return m_fps;
    }

    if (m_delta_micros <= 0)
    {
        return 30.0;
    }

    return 1000000.0 / (double)m_delta_micros;
}
