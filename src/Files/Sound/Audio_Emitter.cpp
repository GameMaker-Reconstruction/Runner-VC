// ============================================================================
// Files/Sound/Audio_Emitter.cpp
// Implementation of 3D positional audio emitter (CEmitter).
// ============================================================================

#include "Files/Sound/Audio_Emitter.h"
#include "Files/Sound/Audio_Main.h"

CEmitter::CEmitter()
{
    Reset();
}

CEmitter::~CEmitter()
{
    attachedsounds.setLength(0);
}

void CEmitter::Reset()
{
    mPos.x        = 0.0f;
    mPos.y        = 0.0f;
    mPos.z        = 0.0f;
    mVel.x        = 0.0f;
    mVel.y        = 0.0f;
    mVel.z        = 0.0f;
    mActive       = false;
    mFalloff_ref  = 0.0f;
    mFalloff_max  = 0.0f;
    mFalloff_fac  = 0.0f;
    mGain         = 0.0f;
    mPitch        = 0.0f;
    mListenerMask = 0;

    attachedsounds.Init();
    attachedsounds.setLength(0);

    mFalloff_ref  = 100.0f;
    mFalloff_max  = 100000.0f;
    mFalloff_fac  = 1.0f;
    mGain         = 1.0f;
    mPitch        = 1.0f;
    mListenerMask = g_GlobalListenerMask;
}

void CEmitter::Clear()
{
}

void CEmitter::RemoveNoiseFromEmitter(CNoise* argNoise)
{
    int len = attachedsounds.Length;
    for (int i = 0; i < len; ++i)
    {
        CNoise* pNoise = attachedsounds.Get(i);
        if (pNoise == argNoise)
        {
            argNoise->mEmitter = NULL;
            attachedsounds.Array[i] = NULL;
            return;
        }
    }
}

void CEmitter::AddNoiseToEmitter(CNoise* argNoise)
{
    int len = attachedsounds.Length;
    argNoise->mEmitter      = this;
    argNoise->mListenerMask = mListenerMask;

    for (int i = 0; i < len; ++i)
    {
        CNoise* pNoise = attachedsounds.Get(i);
        if (pNoise == NULL || !pNoise->mActive)
        {
            attachedsounds.Array[i] = argNoise;
            return;
        }
    }

    attachedsounds.Insert(len, argNoise);
}
