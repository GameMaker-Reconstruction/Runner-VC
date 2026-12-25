// ============================================================================
// Files/Sound/YYOpenAL/ALsource.cpp
// YYOpenAL source lifecycle, state control, buffer queueing, 3D attenuation/
// Doppler/panning parameter calculation, and YoYo Games custom source/buffer
// extensions.
// ============================================================================

#include <math.h>
#include "Files/LLVM/YYStd.h"
#include "Files/Sound/Audio_Main.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALCdevice.h"
#include "Files/Sound/YYOpenAL/ALcontext.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALbuffer.h"

// ============================================================================
// OpenAL Source Control API
// ============================================================================

extern "C" void alSourceStop(ALuint sid)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->getSource(sid);
    pSource->state        = AL_STOPPED;
    pSource->numProcessed = pSource->numQueued;

    pContext->Resume();
}

void alSourceSetListenerMask(ALuint sid, ALuint mask)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->getSource(sid);
    pSource->listenerMask = mask;

    pContext->Resume();
}

extern "C" void alSourcePause(ALuint sid)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->getSource(sid);
    pSource->state = AL_PAUSED;

    pContext->Resume();
}

extern "C" void alSourcePlay(ALuint sid)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->getSource(sid);
    ALenum prevState = pSource->state;
    pSource->state        = AL_PLAYING;
    pSource->listenerMask = pContext->activeListenerMask;
    pSource->start_offset = g_audioTimestamp;
    pSource->firstMix     = true;
    if (prevState != AL_PAUSED)
    {
        pSource->pos_fraction = 0;
        pSource->pos          = 0;
    }
    pSource->advance_bytes = 0;

    pContext->Resume();
}

extern "C" void alSourcePlayv(int nsids, const ALuint* sids)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    for (int i = 0; i < nsids; ++i)
    {
        ALsource* pSource = pContext->getSource(sids[i]);
        ALenum prevState = pSource->state;
        pSource->state        = AL_PLAYING;
        pSource->listenerMask = pContext->activeListenerMask;
        pSource->start_offset = g_audioTimestamp;
        pSource->firstMix     = true;
        if (prevState != AL_PAUSED)
        {
            pSource->pos_fraction = 0;
            pSource->pos          = 0;
        }
        pSource->advance_bytes = 0;
    }

    pContext->Resume();
}

// ============================================================================
// ALsource Offset Helpers
// ============================================================================

float ALsource::GetSecondsOffset()
{
    if (state == AL_PLAYING || state == AL_PAUSED)
    {
        return (float)((double)pos / (double)pBuffer->frequency);
    }
    return 0.0f;
}

int ALsource::GetSampleOffset()
{
    if (state == AL_PLAYING || state == AL_PAUSED)
    {
        return (int)pos;
    }
    return 0;
}

void ALsource::SetOffset(int _param, float _offset)
{
    if (_param == AL_SAMPLE_OFFSET)
    {
        pos = (ALuint)_offset;
    }
    else if (_param == AL_SEC_OFFSET)
    {
        pos = (ALuint)((float)pBuffer->frequency * _offset);
    }
}

// ============================================================================
// OpenAL Source Property Getters / Setters
// ============================================================================

extern "C" void alGetSourcei(ALuint sid, ALenum param, ALint* value)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    if (value != NULL)
    {
        ALsource* pSource = pContext->getSource(sid);
        if (pSource != NULL)
        {
            switch (param)
            {
            case AL_SOURCE_RELATIVE:
                *value = pSource->headRelative;
                break;
            case AL_CONE_INNER_ANGLE:
                *value = (ALint)pSource->innerAngle;
                break;
            case AL_CONE_OUTER_ANGLE:
                *value = (ALint)pSource->outerAngle;
                break;
            case AL_LOOPING:
                *value = pSource->looping;
                break;
            case AL_BUFFER:
                *value = (pSource->pBuffer != NULL) ? 1 : 0;
                break;
            case AL_SOURCE_STATE:
                *value = pSource->state;
                break;
            case AL_BUFFERS_QUEUED:
                *value = pSource->numQueued;
                break;
            case AL_BUFFERS_PROCESSED:
                *value = pSource->numProcessed;
                break;
            case AL_REFERENCE_DISTANCE:
                *value = (ALint)pSource->refDistance;
                break;
            case AL_ROLLOFF_FACTOR:
                *value = (ALint)pSource->rollOffFactor;
                break;
            case AL_MAX_DISTANCE:
                *value = (ALint)pSource->maxDistance;
                break;
            case AL_SEC_OFFSET:
                *value = (ALint)pSource->GetSecondsOffset();
                break;
            case AL_SAMPLE_OFFSET:
                *value = pSource->GetSampleOffset();
                break;
            case AL_BYTE_OFFSET:
                *value = 0;
                break;
            case AL_SOURCE_TYPE:
                *value = pSource->sourceType;
                break;
            case AL_DOPPLER_FACTOR:
                *value = (ALint)pSource->dopplerFactor;
                break;
            case AL_DISTANCE_MODEL:
                *value = pSource->distanceModel;
                break;
            default:
                pContext->setError(AL_INVALID_ENUM);
                break;
            }
        }
        else
        {
            pContext->setError(AL_INVALID_NAME);
        }
    }
    else
    {
        pContext->setError(AL_INVALID_VALUE);
    }

    pContext->Resume();
}

extern "C" void alGetSourcef(ALuint sid, ALenum param, ALfloat* value)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    if (value != NULL)
    {
        ALsource* pSource = pContext->getSource(sid);
        if (pSource != NULL)
        {
            switch (param)
            {
            case AL_CONE_INNER_ANGLE:
                *value = pSource->innerAngle;
                break;
            case AL_CONE_OUTER_ANGLE:
                *value = pSource->outerAngle;
                break;
            case AL_PITCH:
                *value = pSource->pitch;
                break;
            case AL_GAIN:
                *value = pSource->gain;
                break;
            case AL_MIN_GAIN:
                *value = pSource->minGain;
                break;
            case AL_MAX_GAIN:
                *value = pSource->maxGain;
                break;
            case AL_REFERENCE_DISTANCE:
                *value = pSource->refDistance;
                break;
            case AL_ROLLOFF_FACTOR:
                *value = pSource->rollOffFactor;
                break;
            case AL_CONE_OUTER_GAIN:
                *value = pSource->outerGain;
                break;
            case AL_MAX_DISTANCE:
                *value = pSource->maxDistance;
                break;
            case AL_SEC_OFFSET:
                *value = pSource->GetSecondsOffset();
                break;
            case AL_SAMPLE_OFFSET:
                *value = (ALfloat)pSource->GetSampleOffset();
                break;
            case AL_BYTE_OFFSET:
                *value = 0.0f;
                break;
            case AL_DOPPLER_FACTOR:
                *value = pSource->dopplerFactor;
                break;
            default:
                pContext->setError(AL_INVALID_ENUM);
                break;
            }
        }
        else
        {
            pContext->setError(AL_INVALID_NAME);
        }
    }
    else
    {
        pContext->setError(AL_INVALID_VALUE);
    }

    pContext->Resume();
}

extern "C" void alSourcef(ALuint sid, ALenum param, ALfloat value)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->getSource(sid);
    if (pSource != NULL)
    {
        switch (param)
        {
        case AL_CONE_INNER_ANGLE:
            if (value >= 0.0f && value <= 360.0f)
            {
                pSource->innerAngle  = value;
                pSource->needsUpdate = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_CONE_OUTER_ANGLE:
            if (value >= 0.0f && value <= 360.0f)
            {
                pSource->outerAngle  = value;
                pSource->needsUpdate = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_PITCH:
            if (value >= 0.0f)
            {
                pSource->pitch       = fmaxf(0.001f, value);
                pSource->needsUpdate = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_GAIN:
            if (value >= 0.0f)
            {
                pSource->target_gain = value;
                pSource->needsUpdate = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_MIN_GAIN:
            if (value >= 0.0f && value <= 1.0f)
            {
                pSource->minGain     = value;
                pSource->needsUpdate = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_MAX_GAIN:
            if (value >= 0.0f && value <= 1.0f)
            {
                pSource->maxGain     = value;
                pSource->needsUpdate = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_REFERENCE_DISTANCE:
            if (value >= 0.0f)
            {
                pSource->refDistance = value;
                pSource->needsUpdate = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_ROLLOFF_FACTOR:
            if (value >= 0.0f)
            {
                pSource->rollOffFactor = value;
                pSource->needsUpdate   = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_CONE_OUTER_GAIN:
            if (value >= 0.0f && value <= 1.0f)
            {
                pSource->outerGain   = value;
                pSource->needsUpdate = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_MAX_DISTANCE:
            if (value >= 0.0f)
            {
                pSource->maxDistance = value;
                pSource->needsUpdate = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_SEC_OFFSET:
        case AL_SAMPLE_OFFSET:
        case AL_BYTE_OFFSET:
            if (value >= 0.0f)
            {
                pSource->needsUpdate = true;
                pSource->SetOffset(param, value);
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_DOPPLER_FACTOR:
            if (value >= 0.0f && value <= 1.0f)
            {
                pSource->dopplerFactor = value;
                pSource->needsUpdate   = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        default:
            pContext->setError(AL_INVALID_ENUM);
            break;
        }
    }

    pContext->Resume();
}

void alBufferDebugName(ALuint bid, const char* _pszName)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALbuffer* pBuf = pContext->getBuffer(bid);
    if (pBuf != NULL)
    {
        pBuf->name = YYStrDup(_pszName);
    }

    pContext->Resume();
}

extern "C" void alSourcei(ALuint sid, ALenum param, ALint lValue)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->getSource(sid);
    if (pSource != NULL)
    {
        switch (param)
        {
        case AL_SOURCE_RELATIVE:
            if (lValue == AL_FALSE || lValue == AL_TRUE)
            {
                pSource->headRelative = (ALboolean)lValue;
                pSource->needsUpdate  = true;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_LOOPING:
            if (lValue == AL_FALSE || lValue == AL_TRUE)
            {
                pSource->looping = (ALboolean)lValue;
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_BUFFER:
            if (pSource->state == AL_INITIAL || pSource->state == AL_STOPPED)
            {
                ALbuffer* pBuf = pContext->getBuffer((ALuint)lValue);
                if (pBuf != NULL)
                {
                    pSource->pBuffer = pBuf;
                    pSource->pos     = (ALuint)pBuf->loopStart;
                }
                else
                {
                    pSource->pBuffer      = NULL;
                    pSource->numProcessed = 0;
                    pSource->pos          = 0;
                }
            }
            else
            {
                pContext->setError(AL_INVALID_VALUE);
            }
            break;
        case AL_DISTANCE_MODEL:
            pSource->distanceModel = lValue;
            break;
        case AL_YY_SYNC_SOURCE:
            pSource->dryMix = (lValue != 0);
            break;
        default:
            pContext->setError(AL_INVALID_ENUM);
            break;
        }
    }

    pContext->Resume();
}

extern "C" void alSource3f(ALuint sid, ALenum param, ALfloat value1, ALfloat value2, ALfloat value3)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->getSource(sid);
    if (pSource != NULL)
    {
        switch (param)
        {
        case AL_POSITION:
            pSource->position[0] = value1;
            pSource->position[1] = value2;
            pSource->position[2] = value3;
            break;
        case AL_DIRECTION:
            pSource->orientation[0] = value1;
            pSource->orientation[1] = value2;
            pSource->orientation[2] = value3;
            break;
        case AL_VELOCITY:
            pSource->velocity[0] = value1;
            pSource->velocity[1] = value2;
            pSource->velocity[2] = value3;
            break;
        default:
            pContext->setError(AL_INVALID_ENUM);
            break;
        }
    }

    pContext->Resume();
}

// ============================================================================
// Source Generation, Deletion, Distance Model & Queueing
// ============================================================================

extern "C" void alGenSources(ALsizei nCount, ALuint* sources)
{
    ALCcontext* pContext = alcGetCurrentContext();
    if (pContext == NULL)
        return;

    pContext->Suspend();

    for (ALsizei i = 0; i < nCount; ++i)
    {
        ALsource* pSource = pContext->_pFreeSources;
        if (pSource != NULL)
        {
            pContext->_pFreeSources = pSource->pNext;
        }
        else
        {
            pSource = new ALsource(pContext->_sourceNumber);
            pContext->_sourceNumber++;
        }

        pSource->pNext = NULL;
        pSource->pPrev = pContext->_pLastSource;
        if (pContext->_pLastSource != NULL)
            pContext->_pLastSource->pNext = pSource;
        else
            pContext->_pFirstSource = pSource;
        pContext->_pLastSource = pSource;

        sources[i] = pSource->source;
    }

    pContext->Resume();
}

extern "C" void alDeleteSources(ALsizei nCount, const ALuint* sources)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->_pFirstSource;
    while (pSource != NULL)
    {
        bool deleted = false;
        for (ALsizei i = 0; i < nCount; ++i)
        {
            if (sources[i] == pSource->source)
            {
                if (pSource->pPrev != NULL)
                    pSource->pPrev->pNext = pSource->pNext;
                else
                    pContext->_pFirstSource = pSource->pNext;

                if (pSource->pNext != NULL)
                    pSource->pNext->pPrev = pSource->pPrev;
                else
                    pContext->_pLastSource = pSource->pPrev;

                pSource->pNext = pContext->_pFreeSources;
                pSource->pPrev = NULL;
                pContext->_pFreeSources = pSource;

                pSource = pContext->_pFirstSource;
                deleted = true;
                break;
            }
        }
        if (!deleted)
        {
            pSource = pSource->pNext;
        }
    }

    pContext->Resume();
}

extern "C" void alDistanceModel(ALenum distanceModel)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    switch (distanceModel)
    {
    case AL_NONE:
    case AL_INVERSE_DISTANCE:
    case AL_INVERSE_DISTANCE_CLAMPED:
    case AL_LINEAR_DISTANCE:
    case AL_LINEAR_DISTANCE_CLAMPED:
    case AL_EXPONENT_DISTANCE:
    case AL_EXPONENT_DISTANCE_CLAMPED:
        pContext->distanceModel = distanceModel;
        break;
    default:
        pContext->setError(AL_INVALID_VALUE);
        break;
    }

    pContext->Resume();
}

extern "C" void alSourceQueueBuffers(ALuint sid, ALsizei numEntries, const ALuint* bids)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->getSource(sid);
    for (ALsizei i = 0; i < numEntries; ++i)
    {
        ALbuffer* pBuf = pContext->getBuffer(bids[i]);
        if (pBuf != NULL)
        {
            pBuf->pQNext = NULL;
            pBuf->pQPrev = pSource->pQBufferLast;
            if (pSource->pQBufferLast != NULL)
                pSource->pQBufferLast->pQNext = pBuf;
            else
                pSource->pQBufferFirst = pBuf;
            pSource->pQBufferLast = pBuf;
            pSource->numQueued++;
        }
    }
    if (pSource->pBuffer == NULL)
    {
        pSource->pBuffer = pSource->pQBufferFirst;
    }

    pContext->Resume();
}

extern "C" void alSourceUnqueueBuffers(ALuint sid, ALsizei numEntries, ALuint* bids)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALsource* pSource = pContext->getSource(sid);
    if (pSource->numProcessed >= numEntries)
    {
        ALbuffer* pBuf = pSource->pQBufferFirst;
        for (ALsizei i = 0; i < numEntries; ++i)
        {
            bids[i] = pBuf->buffer;
            ALbuffer* pNext = pBuf->pQNext;
            ALbuffer* pPrev = pBuf->pQPrev;
            if (pPrev != NULL)
            {
                pPrev->pQNext = pNext;
            }
            else
            {
                pSource->pQBufferFirst = pNext;
            }
            if (pNext != NULL)
            {
                pNext->pQPrev = pPrev;
            }
            else
            {
                pSource->pQBufferLast = pPrev;
            }

            if (pSource->pBuffer == pBuf)
            {
                pSource->pBuffer = NULL;
            }
            pBuf->pQNext = NULL;
            pBuf->pQPrev = NULL;
            pSource->numQueued--;
            pSource->numProcessed--;

            pBuf = (pPrev != NULL) ? pBuf : pNext;
        }
    }
    else
    {
        pContext->setError(AL_INVALID_VALUE);
    }

    pContext->Resume();
}

// ============================================================================
// 3D Spatialization, Attenuation, Doppler, and Panning
// ============================================================================

void ALsource::calcNonAttnSourceParams(ALCcontext* _pContext, ALCdevice* _pDevice)
{
    ALfloat Position[3];
    Position[0] = position[0];
    Position[1] = position[1];
    Position[2] = position[2];

    ALfloat length = sqrtf(Position[0] * Position[0] + Position[1] * Position[1] + Position[2] * Position[2]);
    params.pitch = pitch;

    ALfloat dryGain = fmaxf(fminf(gain, maxGain), minGain) * _pContext->_listener.gain;

    if (length > 0.0f)
    {
        ALfloat invlen = 1.0f / length;
        Position[0] *= invlen;
        Position[1] *= invlen;
        Position[2] *= invlen;
    }

    ALint   pos        = aluCart2LUTpos(-Position[2], Position[0]);
    ALfloat panning    = sqrtf(Position[0] * Position[0] + Position[2] * Position[2]);
    ALfloat invNumChan = 1.0f / (ALfloat)sqrt((double)_pDevice->numChan);

    for (ALint i = 0; i < _pDevice->numChan; ++i)
    {
        ALfloat speakerGain = _pDevice->panningLUT[pos * OUTPUTCHANNELS + _pDevice->speaker2Chan[i]];
        params.gains[i] = (speakerGain * panning + (1.0f - panning) * invNumChan) * dryGain;
    }
}

void ALsource::calcSourceParams(ALCcontext* _pContext, ALCdevice* _pDevice, float _gain, SMixingParams* _out)
{
    ALfloat Position[3];
    ALfloat Direction[3];
    ALfloat Velocity[3];
    ALfloat ListenerVel[3];

    ALfloat DopplerVelocity = _pContext->dopplerVelocity;
    ALfloat SpeedOfSound    = _pContext->flSpeedOfSound;
    ALfloat ListenerGain    = _pContext->_listener.gain;
    ALfloat MetersPerUnit   = _pContext->_listener.metersPerUnit;

    Position[0]  = position[0];
    Position[1]  = position[1];
    Position[2]  = position[2];
    Direction[0] = orientation[0];
    Direction[1] = orientation[1];
    Direction[2] = orientation[2];
    Velocity[0]  = velocity[0];
    Velocity[1]  = velocity[1];
    Velocity[2]  = velocity[2];

    ALfloat MinVolume     = minGain;
    ALfloat MaxVolume     = maxGain;
    ALfloat MinDist       = refDistance;
    ALfloat MaxDist       = maxDistance;
    ALfloat Rolloff       = rollOffFactor;
    ALfloat InnerAngle    = innerAngle;
    ALfloat OuterAngle    = outerAngle;
    ALfloat DopplerFactor = _pContext->dopplerFactor * dopplerFactor;

    if (headRelative != AL_FALSE)
    {
        ListenerVel[0] = 0.0f;
        ListenerVel[1] = 0.0f;
        ListenerVel[2] = 0.0f;
    }
    else
    {
        ALfloat N[3], V[3], U[3];
        ALfloat Matrix[4][4];

        ListenerVel[0] = _pContext->_listener.velocity[0];
        ListenerVel[1] = _pContext->_listener.velocity[1];
        ListenerVel[2] = _pContext->_listener.velocity[2];

        N[0] = _pContext->_listener.forward[0];
        N[1] = _pContext->_listener.forward[1];
        N[2] = _pContext->_listener.forward[2];
        aluNormalize(N);

        V[0] = _pContext->_listener.up[0];
        V[1] = _pContext->_listener.up[1];
        V[2] = _pContext->_listener.up[2];
        aluNormalize(V);

        aluCrossproduct(N, V, U);
        aluNormalize(U);

        Matrix[0][0] = U[0]; Matrix[0][1] = V[0]; Matrix[0][2] = -N[0]; Matrix[0][3] = 0.0f;
        Matrix[1][0] = U[1]; Matrix[1][1] = V[1]; Matrix[1][2] = -N[1]; Matrix[1][3] = 0.0f;
        Matrix[2][0] = U[2]; Matrix[2][1] = V[2]; Matrix[2][2] = -N[2]; Matrix[2][3] = 0.0f;
        Matrix[3][0] = 0.0f; Matrix[3][1] = 0.0f; Matrix[3][2] =  0.0f; Matrix[3][3] = 1.0f;

        Position[0] -= _pContext->_listener.position[0];
        Position[1] -= _pContext->_listener.position[1];
        Position[2] -= _pContext->_listener.position[2];

        aluMatrixVector(Position,    1.0f, Matrix);
        aluMatrixVector(Direction,   0.0f, Matrix);
        aluMatrixVector(Velocity,    0.0f, Matrix);
        aluMatrixVector(ListenerVel, 0.0f, Matrix);
    }

    ALfloat SourceToListener[3];
    SourceToListener[0] = -Position[0];
    SourceToListener[1] = -Position[1];
    SourceToListener[2] = -Position[2];
    aluNormalize(SourceToListener);
    aluNormalize(Direction);

    ALfloat origDistance = sqrtf(aluDotproduct(Position, Position));
    ALfloat Distance     = origDistance;
    ALfloat Attenuation  = 1.0f;

    switch (distanceModel)
    {
    case AL_INVERSE_DISTANCE_CLAMPED:
        if (MaxDist < MinDist)
            break;
        Distance = fminf(fmaxf(Distance, MinDist), MaxDist);
        // fallthrough
    case AL_INVERSE_DISTANCE:
        if (MinDist > 0.0f)
        {
            ALfloat denom = MinDist + Rolloff * (Distance - MinDist);
            if (denom > 0.0f)
                Attenuation = MinDist / denom;
        }
        break;

    case AL_LINEAR_DISTANCE_CLAMPED:
        if (MaxDist < MinDist)
            break;
        Distance = fminf(fmaxf(Distance, MinDist), MaxDist);
        // fallthrough
    case AL_LINEAR_DISTANCE:
        if (MaxDist != MinDist)
        {
            Attenuation = 1.0f - (Rolloff * (fminf(Distance, MaxDist) - MinDist) / (MaxDist - MinDist));
        }
        break;

    case AL_EXPONENT_DISTANCE_CLAMPED:
        if (MaxDist < MinDist)
            break;
        Distance = fminf(fmaxf(Distance, MinDist), MaxDist);
        // fallthrough
    case AL_EXPONENT_DISTANCE:
        if (Distance > 0.0f && MinDist > 0.0f)
        {
            Attenuation = (ALfloat)pow((double)(Distance / MinDist), (double)(-Rolloff));
        }
        break;

    default:
        break;
    }

    if (MinDist > 0.0f && airAbsorptionFactor > 0.0f)
    {
        ALfloat effDist = MetersPerUnit * (MinDist / Attenuation - MinDist);
        if (effDist > 0.0f)
        {
            volatile double absHF = pow(10.0, (double)((airAbsorptionFactor * -0.05f * effDist) / 20.0f));
            (void)absHF;
        }
    }

    ALfloat DryGain = _gain * Attenuation;

    ALfloat Angle = (ALfloat)(acos((double)aluDotproduct(Direction, SourceToListener)) * 180.0 / (double)3.1415927f);
    ALfloat ConeVolume;
    if (Angle >= InnerAngle && Angle <= OuterAngle)
    {
        ALfloat scale = (Angle - InnerAngle) / (OuterAngle - InnerAngle);
        ConeVolume = 1.0f + (outerGain - 1.0f) * scale;
    }
    else if (Angle > OuterAngle)
    {
        ConeVolume = 1.0f + (outerGain - 1.0f);
    }
    else
    {
        ConeVolume = 1.0f;
    }

    volatile double headAngle = acos((double)SourceToListener[2]);
    (void)headAngle;

    DryGain = fmaxf(fminf(DryGain * ConeVolume, MaxVolume), MinVolume) * ListenerGain;

    if (dryMix)
    {
        _out->pitch = 1.0f;
        for (ALint i = 0; i < _pDevice->numChan; ++i)
        {
            _out->gains[i] = DryGain;
        }
        return;
    }

    ALfloat Pitch;
    if (DopplerFactor != 0.0f)
    {
        ALfloat VSS = aluDotproduct(Velocity, SourceToListener);
        ALfloat VLS = aluDotproduct(ListenerVel, SourceToListener);
        ALfloat MaxVelocity = (DopplerVelocity * SpeedOfSound) / DopplerFactor;

        if (VSS >= MaxVelocity)
            VSS = MaxVelocity - 1.0f;
        else if (VSS <= -MaxVelocity)
            VSS = 1.0f - MaxVelocity;

        if (VLS >= MaxVelocity)
            VLS = MaxVelocity - 1.0f;
        else if (VLS <= -MaxVelocity)
            VLS = 1.0f - MaxVelocity;

        Pitch = pitch * ((DopplerVelocity * SpeedOfSound - DopplerFactor * VLS) /
                         (DopplerVelocity * SpeedOfSound - DopplerFactor * VSS));
    }
    else
    {
        Pitch = pitch;
    }
    _out->pitch = Pitch;

    ALfloat px = Position[0];
    ALfloat pz = Position[2];
    ALfloat panLen = fmaxf(origDistance, MinDist);
    if (panLen > 0.0f)
    {
        ALfloat invLen = 1.0f / panLen;
        px *= invLen;
        pz *= invLen;
    }

    ALint   pos        = aluCart2LUTpos(-pz, px);
    ALfloat panning    = sqrtf(px * px + pz * pz);
    ALfloat invNumChan = 1.0f / (ALfloat)sqrt((double)_pDevice->numChan);

    for (ALint i = 0; i < OUTPUTCHANNELS; ++i)
    {
        _out->gains[i] = 0.0f;
    }
    for (ALint i = 0; i < _pDevice->numChan; ++i)
    {
        ALfloat speakerGain = _pDevice->panningLUT[pos * OUTPUTCHANNELS + _pDevice->speaker2Chan[i]];
        _out->gains[i] = (speakerGain * panning + (1.0f - panning) * invNumChan) * DryGain;
    }
}
