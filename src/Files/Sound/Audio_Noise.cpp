// ============================================================================
// Files/Sound/Audio_Noise.cpp
// Implementation of playing sound instance descriptor (CNoise).
// ============================================================================

#include "Files/Sound/Audio_Noise.h"
#include "Files/Sound/Audio_Main.h"

CNoise::CNoise()
{
    mStartedAtTime = 0.0f;
    mLoops         = false;
    mActive        = false;
    mTerminated    = 0;
    mbOggSound     = false;
    mbStopped      = false;
    mSource        = 0;
    mHandle        = 0;
    mSoundId       = 0;
    mPriority      = 0.0f;
    mPitch         = 0.0f;
    mGain          = 0.0f;
    mGainStep      = 0.0f;
    mNumGainSteps  = 0;
    m_SyncGroupId  = 0;
    mListenerMask  = 0;
    mEmitter       = NULL;

    mSource        = -1;
    mPriority      = 1.0f;
    mGain          = 1.0f;
    mPitch         = 1.0f;
    m_SyncGroupId  = -1;
    mListenerMask  = g_GlobalListenerMask;
}

CNoise::~CNoise()
{
}

void CNoise::Clear()
{
}
