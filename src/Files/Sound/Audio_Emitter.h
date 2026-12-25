#ifndef __AUDIO_EMITTER_H__
#define __AUDIO_EMITTER_H__

// ============================================================================
// Files/Sound/Audio_Emitter.h
// 3D positional audio emitter (CEmitter, 60 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Vector3.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Sound/Audio_Noise.h"

// ============================================================================
// CEmitter (Files/Sound/Audio_Emitter.h:15, sizeof == 60)
// ============================================================================

class CEmitter
{
public:
    CEmitter();
    ~CEmitter();

    yyVector3             mPos;
    yyVector3             mVel;
    bool                  mActive;
    float                 mFalloff_ref;
    float                 mFalloff_max;
    float                 mFalloff_fac;
    float                 mGain;
    float                 mPitch;
    uint32                mListenerMask;
    cARRAY_CLASS<CNoise*> attachedsounds;

    void AddNoiseToEmitter(CNoise* argNoise);
    void RemoveNoiseFromEmitter(CNoise* argNoise);
    void Clear();
    void Reset();
};

#endif // __AUDIO_EMITTER_H__
