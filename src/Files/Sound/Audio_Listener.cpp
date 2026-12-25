// ============================================================================
// Files/Sound/Audio_Listener.cpp
// Implementation of 3D OpenAL audio listener (CListener).
// ============================================================================

#include "Files/Sound/Audio_Listener.h"
#include "Files/Sound/SoundHardware.h"
#include "Files/Base/Common.h"

CListener::CListener()
{
    Reset();
}

CListener::~CListener()
{
}

void CListener::Reset()
{
    mPos.x = 0.0f;
    mPos.y = 0.0f;
    mPos.z = 0.0f;

    mVel.x = 0.0f;
    mVel.y = 0.0f;
    mVel.z = 0.0f;

    mOrientation[0] = 0.0f;
    mOrientation[1] = 0.0f;
    mOrientation[2] = -1.0f;
    mOrientation[3] = 0.0f;
    mOrientation[4] = 0.0f;
    mOrientation[5] = 1.0f;

    mGain = 1.0f;
}

void CListener::Clear()
{
}

void CListener::SetGain(float gain)
{
    mGain = gain;
    alListenerf(AL_GAIN, gain);
}

float CListener::GetGain()
{
    return mGain;
}

void CListener::Update()
{
    if (alcGetCurrentContext() == NULL)
    {
        return;
    }

    ALenum error;

    alListener3f(AL_POSITION, mPos.x, mPos.y, mPos.z);
    error = alGetError();
    if (error != AL_NO_ERROR)
    {
        dbg_csol.Output("Error setting listener position %d\n", error);
    }

    alListener3f(AL_VELOCITY, mVel.x, mVel.y, mVel.z);
    error = alGetError();
    if (error != AL_NO_ERROR)
    {
        dbg_csol.Output("Error setting listener velocity %d\n", error);
    }

    alListenerfv(AL_ORIENTATION, mOrientation);
    error = alGetError();
    if (error != AL_NO_ERROR)
    {
        dbg_csol.Output("Error setting listener orientation %d\n", error);
    }
}
