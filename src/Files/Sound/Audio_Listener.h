#ifndef __AUDIO_LISTENER_H__
#define __AUDIO_LISTENER_H__

// ============================================================================
// Files/Sound/Audio_Listener.h
// 3D OpenAL audio listener state (CListener, 52 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Vector3.h"

// ============================================================================
// CListener (Files/Sound/Audio_Listener.h:8, sizeof == 52)
// ============================================================================

class CListener
{
public:
    CListener();
    ~CListener();

    yyVector3 mPos;
    yyVector3 mVel;
    float     mOrientation[6];
    float     mGain;

    void  SetGain(float gain);
    float GetGain();

    void  Clear();
    void  Update();
    void  Reset();
};

#endif // __AUDIO_LISTENER_H__
