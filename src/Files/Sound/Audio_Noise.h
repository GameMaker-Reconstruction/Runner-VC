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

    /* +0x0000 */ float     mStartedAtTime;
    /* +0x0004 */ bool      mLoops;
    /* +0x0005 */ bool      mActive;
    /* +0x0008 */ int       mTerminated;
    /* +0x000c */ bool      mbOggSound;
    /* +0x000d */ bool      mbStopped;
    /* +0x0010 */ int       mSource;
    /* +0x0014 */ int       mHandle;
    /* +0x0018 */ int       mSoundId;
    /* +0x001c */ float     mPriority;
    /* +0x0020 */ float     mPitch;
    /* +0x0024 */ float     mGain;
    /* +0x0028 */ float     mGainStep;
    /* +0x002c */ int       mNumGainSteps;
    /* +0x0030 */ int       m_SyncGroupId;
    /* +0x0034 */ uint32    mListenerMask;
    /* +0x0038 */ CEmitter* mEmitter;

    void Clear();
};

YY_LAYOUT_ASSERT(sizeof(CNoise) == 60,                           "CNoise size mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mStartedAtTime) == 0x00,       "CNoise::mStartedAtTime offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mLoops)         == 0x04,       "CNoise::mLoops offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mActive)        == 0x05,       "CNoise::mActive offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mTerminated)    == 0x08,       "CNoise::mTerminated offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mbOggSound)     == 0x0c,       "CNoise::mbOggSound offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mbStopped)      == 0x0d,       "CNoise::mbStopped offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mSource)        == 0x10,       "CNoise::mSource offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mHandle)        == 0x14,       "CNoise::mHandle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mSoundId)       == 0x18,       "CNoise::mSoundId offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mPriority)      == 0x1c,       "CNoise::mPriority offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mPitch)         == 0x20,       "CNoise::mPitch offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mGain)          == 0x24,       "CNoise::mGain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mGainStep)      == 0x28,       "CNoise::mGainStep offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mNumGainSteps)  == 0x2c,       "CNoise::mNumGainSteps offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, m_SyncGroupId)  == 0x30,       "CNoise::m_SyncGroupId offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mListenerMask)  == 0x34,       "CNoise::mListenerMask offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CNoise, mEmitter)       == 0x38,       "CNoise::mEmitter offset mismatch");

#endif // __AUDIO_NOISE_H__
