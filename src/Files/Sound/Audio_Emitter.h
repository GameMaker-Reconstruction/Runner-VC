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

    /* +0x0000 */ yyVector3             mPos;
    /* +0x000c */ yyVector3             mVel;
    /* +0x0018 */ bool                  mActive;
    /* +0x001c */ float                 mFalloff_ref;
    /* +0x0020 */ float                 mFalloff_max;
    /* +0x0024 */ float                 mFalloff_fac;
    /* +0x0028 */ float                 mGain;
    /* +0x002c */ float                 mPitch;
    /* +0x0030 */ uint32                mListenerMask;
    /* +0x0034 */ cARRAY_CLASS<CNoise*> attachedsounds;

    void AddNoiseToEmitter(CNoise* argNoise);
    void RemoveNoiseFromEmitter(CNoise* argNoise);
    void Clear();
    void Reset();
};

YY_LAYOUT_ASSERT(sizeof(CEmitter) == 60,                           "CEmitter size mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, mPos)           == 0x00,       "CEmitter::mPos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, mVel)           == 0x0c,       "CEmitter::mVel offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, mActive)        == 0x18,       "CEmitter::mActive offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, mFalloff_ref)   == 0x1c,       "CEmitter::mFalloff_ref offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, mFalloff_max)   == 0x20,       "CEmitter::mFalloff_max offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, mFalloff_fac)   == 0x24,       "CEmitter::mFalloff_fac offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, mGain)          == 0x28,       "CEmitter::mGain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, mPitch)         == 0x2c,       "CEmitter::mPitch offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, mListenerMask)  == 0x30,       "CEmitter::mListenerMask offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CEmitter, attachedsounds) == 0x34,       "CEmitter::attachedsounds offset mismatch");

#endif // __AUDIO_EMITTER_H__
