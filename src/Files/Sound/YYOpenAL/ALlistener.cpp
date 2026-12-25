// ============================================================================
// Files/Sound/YYOpenAL/ALlistener.cpp
// OpenAL listener parameter setters (alListenerf, alListener3f, alListenerfv).
// ============================================================================

#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALcontext.h"

extern "C" void alListenerf(ALenum param, ALfloat value)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();
    switch (param)
    {
    case AL_GAIN:
        if (value >= 0.0f)
            pContext->_listener.gain = value;
        else
            pContext->setError(AL_INVALID_VALUE);
        break;
    default:
        pContext->setError(AL_INVALID_ENUM);
        break;
    }
    pContext->Resume();
}

extern "C" void alListener3f(ALenum param, ALfloat value1, ALfloat value2, ALfloat value3)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();
    switch (param)
    {
    case AL_POSITION:
        pContext->_listener.position[0] = value1;
        pContext->_listener.position[1] = value2;
        pContext->_listener.position[2] = value3;
        break;
    case AL_VELOCITY:
        pContext->_listener.velocity[0] = value1;
        pContext->_listener.velocity[1] = value2;
        pContext->_listener.velocity[2] = value3;
        break;
    default:
        pContext->setError(AL_INVALID_ENUM);
        break;
    }
    pContext->Resume();
}

extern "C" void alListenerfv(ALenum param, const ALfloat* values)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();
    switch (param)
    {
    case AL_GAIN:
        alListenerf(param, values[0]);
        break;
    case AL_POSITION:
    case AL_VELOCITY:
        alListener3f(param, values[0], values[1], values[2]);
        break;
    case AL_ORIENTATION:
        pContext->_listener.forward[0] = values[0];
        pContext->_listener.forward[1] = values[1];
        pContext->_listener.forward[2] = values[2];
        pContext->_listener.up[0]      = values[3];
        pContext->_listener.up[1]      = values[4];
        pContext->_listener.up[2]      = values[5];
        break;
    default:
        pContext->setError(AL_INVALID_ENUM);
        break;
    }
    pContext->Resume();
}
