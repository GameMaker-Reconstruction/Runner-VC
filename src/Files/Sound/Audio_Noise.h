#ifndef __AUDIO_NOISE_H__
#define __AUDIO_NOISE_H__

// ============================================================================
// Files/Sound/Audio_Noise.h
// Playing sound instance descriptor (CNoise, 60 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

class CEmitter;

// ============================================================================
// CNoise (Files/Sound/Audio_Noise.h:12, sizeof == 60)
// ============================================================================

class CNoise
{
public:
    CNoise();
    ~CNoise();

    float     mStartedAtTime;
    bool      mLoops;
    bool      mActive;
    int       mTerminated;
    bool      mbOggSound;
    bool      mbStopped;
    int       mSource;
    int       mHandle;
    int       mSoundId;
    float     mPriority;
    float     mPitch;
    float     mGain;
    float     mGainStep;
    int       mNumGainSteps;
    int       m_SyncGroupId;
    uint32    mListenerMask;
    CEmitter* mEmitter;

    void Clear();
};

#endif // __AUDIO_NOISE_H__
