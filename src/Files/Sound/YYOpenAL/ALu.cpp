// ============================================================================
// Files/Sound/YYOpenAL/ALu.cpp
// Core software mixer pipeline: linear-interpolating sample resamplers,
// channel gain matrix mixing with per-sample gain ramping, aluMixData,
// and aluAdvanceSource.
// ============================================================================
#if !defined(_WIN32)

#include <alloca.h>
#endif
#include <float.h>
#include <math.h>
#include <string.h>
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALCdevice.h"
#include "Files/Sound/YYOpenAL/ALcontext.h"
#include "Files/Sound/YYOpenAL/ALbuffer.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALmix.h"

// ============================================================================
// Resampling kernels (linear interpolation, fixed-point 18.14 phase)
// ============================================================================

int ResampleMono8BitToFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return size;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    ALubyte* pS = ((ALubyte*)_pBuffer->pData) + _pSource->pos;

    for (int i = 0; i < size; ++i)
    {
        float frac = (float)pos_fraction * (1.0f / (float)FRACTIONONE);
        float sample = (float)((int)(*pS) - 128) * (1.0f / 128.0f);
        ibuffer[i] = sample * frac + sample * (1.0f - frac);

        if (AdvanceToNext<ALubyte>(&_pBuffer, _pSource, pos_fraction, increment, &pS, 1))
            return i;
    }
    return size;
}

int ResampleMono16BitToFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return size;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    ALshort* pS  = ((ALshort*)_pBuffer->pData) + _pSource->pos;
    ALshort* pS2 = pS + 1;
    if ((char*)pS2 >= ((char*)_pBuffer->pData) + _pBuffer->size)
        pS2 = pS;

    for (int i = 0; i < size; ++i)
    {
        float frac = (float)pos_fraction * (1.0f / (float)FRACTIONONE);
        ibuffer[i] = ((float)(*pS2) * (1.0f / 32768.0f)) * frac +
                     ((float)(*pS)  * (1.0f / 32768.0f)) * (1.0f - frac);

        if (AdvanceToNext<ALshort>(&_pBuffer, _pSource, pos_fraction, increment, &pS, &pS2, 1))
            return i;
    }
    return size;
}

int ResampleMonoFloatToFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return size;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    float* pS  = _pBuffer->pData + _pSource->pos;
    float* pS2 = pS + 1;
    if ((char*)pS2 >= ((char*)_pBuffer->pData) + _pBuffer->size)
        pS2 = pS;

    for (int i = 0; i < size; ++i)
    {
        float frac = (float)pos_fraction * (1.0f / (float)FRACTIONONE);
        ibuffer[i] = (*pS2) * frac + (*pS) * (1.0f - frac);

        if (AdvanceToNext<float>(&_pBuffer, _pSource, pos_fraction, increment, &pS, &pS2, 1))
            return i;
    }
    return size;
}

int ResampleStereo8BitToFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return size;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    ALubyte* pS  = ((ALubyte*)_pBuffer->pData) + 2 * _pSource->pos;
    ALubyte* pS2 = pS + 2;
    if ((char*)pS2 >= ((char*)_pBuffer->pData) + _pBuffer->size)
        pS2 = pS;

    for (int i = 0; i < size; ++i)
    {
        float frac = (float)pos_fraction * (1.0f / (float)FRACTIONONE);
        float invFrac = 1.0f - frac;
        ibuffer[2 * i]     = ((float)((int)pS2[0] - 128) * (1.0f / 128.0f)) * frac +
                             ((float)((int)pS[0]  - 128) * (1.0f / 128.0f)) * invFrac;
        ibuffer[2 * i + 1] = ((float)((int)pS2[1] - 128) * (1.0f / 128.0f)) * frac +
                             ((float)((int)pS[1]  - 128) * (1.0f / 128.0f)) * invFrac;

        if (AdvanceToNext<ALubyte>(&_pBuffer, _pSource, pos_fraction, increment, &pS, &pS2, 2))
            return i;
    }
    return size;
}

int ResampleStereo16BitToFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return size;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    ALshort* pS  = ((ALshort*)_pBuffer->pData) + 2 * _pSource->pos;
    ALshort* pS2 = pS + 2;
    if ((char*)pS2 >= ((char*)_pBuffer->pData) + _pBuffer->size)
        pS2 = pS;

    for (int i = 0; i < size; ++i)
    {
        float frac = (float)pos_fraction * (1.0f / (float)FRACTIONONE);
        float invFrac = 1.0f - frac;
        ibuffer[2 * i]     = ((float)pS2[0] * (1.0f / 32768.0f)) * frac +
                             ((float)pS[0]  * (1.0f / 32768.0f)) * invFrac;
        ibuffer[2 * i + 1] = ((float)pS2[1] * (1.0f / 32768.0f)) * frac +
                             ((float)pS[1]  * (1.0f / 32768.0f)) * invFrac;

        if (AdvanceToNext<ALshort>(&_pBuffer, _pSource, pos_fraction, increment, &pS, &pS2, 2))
            return i;
    }
    return size;
}

int ResampleStereoFloatToFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return size;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    float* pS  = _pBuffer->pData + 2 * _pSource->pos;
    float* pS2 = pS + 2;
    if ((char*)pS2 >= ((char*)_pBuffer->pData) + _pBuffer->size)
        pS2 = pS;

    for (int i = 0; i < size; ++i)
    {
        float frac = (float)pos_fraction * (1.0f / (float)FRACTIONONE);
        float invFrac = 1.0f - frac;
        ibuffer[2 * i]     = pS2[0] * frac + pS[0] * invFrac;
        ibuffer[2 * i + 1] = pS2[1] * frac + pS[1] * invFrac;

        if (AdvanceToNext<float>(&_pBuffer, _pSource, pos_fraction, increment, &pS, &pS2, 2))
            return i;
    }
    return size;
}

// ============================================================================
// Resampler dispatch table & global mixing buffers
// ============================================================================

PFUNC_ResampleSamples g_convertResampleFunct[3][5] =
{
    { NULL, NULL, NULL, NULL, NULL },
    { NULL, ResampleMono8BitToFloat, ResampleMono16BitToFloat, NULL, ResampleMonoFloatToFloat },
    { NULL, ResampleStereo8BitToFloat, ResampleStereo16BitToFloat, NULL, ResampleStereoFloatToFloat }
};

float* g_pMixingBuffer        = NULL;
float* g_pTempMixingBuffer    = NULL;
int    g_sizeMixingBuffer     = 0;
int    g_sizeTempMixingBuffer = 0;
int64  g_mixerTimestamp       = 0;

// ============================================================================
// Channel mixing gains & ramp mixer
// ============================================================================

float get_stereo_mix_gain(int outchans, int in_chan, int out_chan)
{
    switch (outchans)
    {
    case 1:
        return 0.5f;

    case 2:
        return (in_chan == out_chan) ? 1.0f : 0.0f;

    case 4:
        if (in_chan == 0)
            return (out_chan == 0 || out_chan == 2) ? 1.0f : 0.0f;
        else
            return (out_chan == 1 || out_chan == 3) ? 1.0f : 0.0f;

    case 6:
        if (in_chan == 0)
        {
            if (out_chan == 0 || out_chan == 4)
                return 1.0f;
        }
        else
        {
            if (out_chan == 1 || out_chan == 5)
                return 1.0f;
        }
        return (out_chan == 2 || out_chan == 3) ? 0.5f : 0.0f;

    case 8:
        if (in_chan == 0)
        {
            if (out_chan == 0 || out_chan == 4 || out_chan == 6)
                return 1.0f;
        }
        else
        {
            if (out_chan == 1 || out_chan == 5 || out_chan == 7)
                return 1.0f;
        }
        return (out_chan == 2 || out_chan == 3) ? 0.5f : 0.0f;

    default:
        return 0.0f;
    }
}

float get_mix_gain(int inchans, int outchans, int in_chan, int out_chan)
{
    if (inchans == 1)
        return 1.0f;
    if (inchans == 2)
        return get_stereo_mix_gain(outchans, in_chan, out_chan);
    return 0.0f;
}

void Mix(
    ALsizei        InChans,
    const ALfloat* data,
    ALsizei        OutChans,
    ALfloat*       OutBuffer,
    ALfloat*       CurrentGains,
    const ALfloat* TargetGains,
    ALsizei        Counter,
    ALsizei        OutPos,
    ALsizei        BufferSize)
{
    ALfloat step = (Counter > 0) ? (1.0f / (ALfloat)Counter) : 0.0f;

    for (ALsizei i = 0; i < InChans; ++i)
    {
        for (ALsizei c = 0; c < OutChans; ++c)
        {
            ALfloat gain  = CurrentGains[c] * get_mix_gain(InChans, OutChans, i, c);
            ALfloat delta = (TargetGains[c] * get_mix_gain(InChans, OutChans, i, c) - gain) * step;

            ALsizei pos = 0;
            if (fabsf(delta) > FLT_EPSILON)
            {
                ALsizei minsize = (BufferSize < Counter) ? BufferSize : Counter;
                for (; pos < minsize; ++pos)
                {
                    OutBuffer[(OutPos + pos) * OutChans + c] += data[pos * InChans + i] * gain;
                    gain += delta;
                }
                if (pos == Counter)
                    gain = TargetGains[c];
                CurrentGains[c] = gain;
            }

            if (fabsf(gain) > 0.001f)
            {
                for (; pos < BufferSize; ++pos)
                {
                    OutBuffer[(OutPos + pos) * OutChans + c] += data[pos * InChans + i] * gain;
                }
            }
        }
    }
}

// ============================================================================
// Main mixing & source advancement entry points
// ============================================================================

void aluMixData(ALCdevice* pDevice, void* buffer, ALsizei size)
{
    ALCcontext* pContext = alcGetCurrentContext();
    if (pContext == NULL)
        return;

    pContext->Suspend();

    int numActive = 0;
    for (ALsource* p = pContext->_pFirstSource; p != NULL; p = p->pNext)
    {
        if (p->state == AL_PLAYING && p->pBuffer != NULL)
        {
            if ((p->listenerMask & pDevice->activeListenerMask) != 0)
            {
                ++numActive;
            }
        }
    }

    ALsource** pSources = NULL;
    int maxSourceChans = 0;
    if (numActive > 0)
    {
        pSources = (ALsource**)alloca(sizeof(ALsource*) * (size_t)numActive);
        int idx = 0;
        for (ALsource* p = pContext->_pFirstSource; p != NULL; p = p->pNext)
        {
            if (p->state == AL_PLAYING && p->pBuffer != NULL)
            {
                if ((p->listenerMask & pDevice->activeListenerMask) != 0)
                {
                    int chans = (int)channelsFromFormat(p->pBuffer->format);
                    if (chans > maxSourceChans)
                        maxSourceChans = chans;
                    pSources[idx++] = p;
                }
            }
        }
    }

    int destChannels = (int)channelsFromFormat(pDevice->format);
    int destBytes    = (int)bytesFromFormat(pDevice->format);

    int sizeBuffer = size * destChannels * (int)sizeof(float);
    if (g_pMixingBuffer == NULL || sizeBuffer > g_sizeMixingBuffer)
    {
        MemoryManager::Free(g_pMixingBuffer);
        g_pMixingBuffer = (float*)MemoryManager::Alloc((size_t)sizeBuffer, "Files/Sound/YYOpenAL/ALu.cpp", 401, true);
        g_sizeMixingBuffer = sizeBuffer;
    }

    int sizeTempBuffer = size * maxSourceChans * (int)sizeof(float);
    if (g_pTempMixingBuffer == NULL || sizeTempBuffer > g_sizeTempMixingBuffer)
    {
        MemoryManager::Free(g_pTempMixingBuffer);
        g_pTempMixingBuffer = (float*)MemoryManager::Alloc((size_t)sizeTempBuffer, "Files/Sound/YYOpenAL/ALu.cpp", 407, true);
        g_sizeTempMixingBuffer = sizeTempBuffer;
    }

    float* ibuffer = g_pMixingBuffer;
    memset(ibuffer, 0, (size_t)sizeBuffer);

    for (int i = 0; i < numActive; ++i)
    {
        ALsource* pSource = pSources[i];
        ALbuffer* pBuffer = pSource->pBuffer;
        if (pBuffer == NULL)
            continue;

        int sourceChannels = (int)channelsFromFormat(pBuffer->format);
        int sourceBytes    = (int)bytesFromFormat(pBuffer->format);

        float* mybuffer = ibuffer;
        int mixSize = size;
        pSource->advance_bytes = 0;

        if (pSource->pos == 0 && g_mixerTimestamp > 0)
        {
            int64 diffUs = pSource->start_offset - g_mixerTimestamp;
            int64 offsetSamples = (diffUs * (int64)pBuffer->frequency) / 1000000;
            if (offsetSamples > 0 && offsetSamples < (int64)size)
            {
                mybuffer = &ibuffer[destChannels * (int)offsetSamples];
                mixSize  = size - (int)offsetSamples;
                pSource->advance_bytes = mixSize;
            }
        }

        bool isFirstMix = pSource->firstMix;
        if (isFirstMix)
        {
            pSource->gain = pSource->target_gain;
            pSource->calcSourceParams(pContext, pDevice, pSource->gain, &pSource->params);
            pSource->firstMix = false;
        }

        SMixingParams target;
        pSource->calcSourceParams(pContext, pDevice, pSource->target_gain, &target);

        PFUNC_ResampleSamples pResample = NULL;
        if (sourceChannels <= 2 && sourceBytes <= 4)
            pResample = g_convertResampleFunct[sourceChannels][sourceBytes];

        if (pResample != NULL)
        {
            int resampled = pResample(g_pTempMixingBuffer, mixSize, pBuffer, pSource, pDevice);
            ALsizei counter = isFirstMix ? 0 : mixSize;
            ALsizei mixLen  = (resampled < mixSize) ? resampled : mixSize;
            Mix(sourceChannels, g_pTempMixingBuffer, destChannels, mybuffer, pSource->params.gains, target.gains, counter, 0, mixLen);
            pSource->params = target;
            pSource->gain   = pSource->target_gain;
        }
        else
        {
            dbg_csol.Output("no mixing function for %d source channels %d source bytes\n", sourceChannels, sourceBytes);
        }
    }

    if (destBytes == 4)
    {
        memcpy(buffer, ibuffer, (size_t)sizeBuffer);
    }
    else if (destBytes == 2)
    {
        int totalSamples = size * destChannels;
        int16* pOut = (int16*)buffer;
        for (int i = 0; i < totalSamples; ++i)
        {
            float scaled = fminf(32767.0f, ibuffer[i] * 32768.0f);
            pOut[i] = (scaled < -32768.0f) ? (int16)-32768 : (int16)scaled;
        }
    }

    g_mixerTimestamp = Timing_Time();
    pContext->Resume();
}

void aluAdvanceSource(ALCdevice* pDevice, ALsizei size)
{
    ALCcontext* pContext = alcGetCurrentContext();
    if (pContext == NULL)
        return;

    pContext->Suspend();

    for (ALsource* pSource = pContext->_pFirstSource; pSource != NULL; pSource = pSource->pNext)
    {
        if (pSource->state == AL_PLAYING)
        {
            ALbuffer* pBuffer = pSource->pBuffer;
            if (pBuffer != NULL)
            {
                int advance = (pSource->advance_bytes > 0) ? pSource->advance_bytes : size;
                int increment = (int)((((float)pBuffer->frequency * pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
                ALuint frac = pSource->pos_fraction + (ALuint)(advance * increment);
                pSource->pos         += (frac >> FRACTIONBITS);
                pSource->pos_fraction = (frac & FRACTIONMASK);

                while (pSource->pos >= pBuffer->loopEnd)
                {
                    ALuint overshoot = pSource->pos - pBuffer->loopEnd;
                    if (pSource->looping)
                    {
                        pSource->pos = (ALuint)pBuffer->loopStart + overshoot;
                    }
                    else if (pSource->pQBufferFirst != NULL)
                    {
                        pSource->pos = overshoot;
                        pBuffer = pBuffer->pQNext;
                        pSource->pBuffer = pBuffer;
                        pSource->numProcessed++;
                        if (pBuffer == NULL)
                        {
                            pSource->state = AL_STOPPED;
                            pSource->pos   = 0;
                            break;
                        }
                    }
                    else
                    {
                        pSource->state = AL_STOPPED;
                        pSource->pos   = 0;
                        break;
                    }
                }
            }
        }
    }

    pContext->Resume();
}
