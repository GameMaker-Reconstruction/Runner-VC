#ifndef __YYOPENAL_ALMIX_H__
#define __YYOPENAL_ALMIX_H__

// ============================================================================
// Files/Sound/YYOpenAL/ALmix.h
// Sample advancement templates, mixer/resampler function pointer types,
// mixing function declarations, and dispatch table declarations.
// ============================================================================

#include "Files/Sound/YYOpenAL/ALbuffer.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALCdevice.h"

typedef void (*PFUNC_MixSamples)(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
typedef int  (*PFUNC_ResampleSamples)(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);

// ============================================================================
// AdvanceToNext (single-sample pointer, nearest-neighbor / mixing loops)
// ============================================================================

template <typename T>
inline bool AdvanceToNext(
    ALbuffer** _ppBuffer,
    ALsource*  _pSource,
    ALuint&    _pos_fraction,
    int        increment,
    T**        ppS,
    int        _numChannels)
{
    _pos_fraction += (ALuint)increment;
    *ppS += (_pos_fraction >> FRACTIONBITS) * _numChannels;
    _pos_fraction &= FRACTIONMASK;

    ALbuffer* pBuffer = *_ppBuffer;
    ALuint pos = (ALuint)((*ppS - (T*)pBuffer->pData) / _numChannels);
    if (pos >= pBuffer->loopEnd)
    {
        ALuint diff = pos - pBuffer->loopEnd;
        if (_pSource->looping)
        {
            *ppS = ((T*)pBuffer->pData) + (pBuffer->loopStart + diff) * _numChannels;
        }
        else
        {
            pBuffer = pBuffer->pQNext;
            *_ppBuffer = pBuffer;
            if (pBuffer == NULL)
                return true;
            *ppS = ((T*)pBuffer->pData) + (pBuffer->loopStart + diff) * _numChannels;
        }
    }
    return false;
}

// ============================================================================
// AdvanceToNext (dual-sample pointers, linear-interpolation resamplers)
// ============================================================================

template <typename T>
inline bool AdvanceToNext(
    ALbuffer** _ppBuffer,
    ALsource*  _pSource,
    ALuint&    _pos_fraction,
    int        increment,
    T**        ppS,
    T**        ppS2,
    int        _numChannels)
{
    _pos_fraction += (ALuint)increment;
    *ppS += (_pos_fraction >> FRACTIONBITS) * _numChannels;
    _pos_fraction &= FRACTIONMASK;

    ALbuffer* pBuffer = *_ppBuffer;
    ALuint pos = (ALuint)((*ppS - (T*)pBuffer->pData) / _numChannels);
    if (pos >= pBuffer->loopEnd)
    {
        ALuint diff = pos - pBuffer->loopEnd;
        if (_pSource->looping)
        {
            *ppS = ((T*)pBuffer->pData) + (pBuffer->loopStart + diff) * _numChannels;
        }
        else
        {
            pBuffer = pBuffer->pQNext;
            *_ppBuffer = pBuffer;
            if (pBuffer == NULL)
                return true;
            *ppS = ((T*)pBuffer->pData) + (pBuffer->loopStart + diff) * _numChannels;
        }
    }

    *ppS2 = *ppS + _numChannels;
    ALuint pos2 = (ALuint)((*ppS2 - (T*)pBuffer->pData) / _numChannels);
    if (pos2 >= pBuffer->loopEnd)
    {
        ALuint diff = pos2 - pBuffer->loopEnd;
        if (_pSource->looping)
            *ppS2 = ((T*)pBuffer->pData) + (pBuffer->loopStart + diff) * _numChannels;
        else
            *ppS2 = *ppS;
    }
    return false;
}

// ============================================================================
// C-linkage mixing kernels (MixToMono, MixToStereo, MixTo71)
// ============================================================================

#ifdef __cplusplus
extern "C" {
#endif

// MixToMono
void MixMono8BitToMonoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMono16BitToMonoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMonoFloatToMonoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereo8BitToMonoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereo16BitToMonoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereoFloatToMonoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);

// MixToStereo
void MixMono8BitToStereoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMono16BitToStereoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMonoFloatToStereoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereo8BitToStereoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereo16BitToStereoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereoFloatToStereoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);

// MixTo71 (7.1, 4.0/Quad, 5.1)
void MixMono8BitTo71Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMono8BitTo4Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMono8BitTo51Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);

void MixMono16BitTo71Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMono16BitTo4Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMono16BitTo51Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);

void MixMonoFloatTo71Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMonoFloatTo4Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixMonoFloatTo51Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);

void MixStereo8BitTo71Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereo8BitTo4Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereo8BitTo51Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);

void MixStereo16BitTo71Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereo16BitTo4Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereo16BitTo51Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);

void MixStereoFloatTo71Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereoFloatTo4Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);
void MixStereoFloatTo51Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice);

#ifdef __cplusplus
}
#endif

// ============================================================================
// Mixing dispatch tables
// ============================================================================

extern PFUNC_MixSamples  g_mixFloatToMonoFuncs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mix8BitToMonoFuncs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mix16BitToMonoFuncs[OUTPUTCHANNELS];
extern PFUNC_MixSamples* g_mixToMonoTypeTables[8];

extern PFUNC_MixSamples  g_mixFloatToStereoFuncs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mix8BitToStereoFuncs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mix16BitToStereoFuncs[OUTPUTCHANNELS];
extern PFUNC_MixSamples* g_mixToStereoTypeTables[8];

extern PFUNC_MixSamples  g_mix8BitTo71Funcs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mix16BitTo71Funcs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mixFloatTo71Funcs[OUTPUTCHANNELS];
extern PFUNC_MixSamples* g_mixTo71TypeTables[8];

extern PFUNC_MixSamples  g_mix8BitTo4Funcs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mix16BitTo4Funcs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mixFloatTo4Funcs[OUTPUTCHANNELS];
extern PFUNC_MixSamples* g_mixTo4TypeTables[8];

extern PFUNC_MixSamples  g_mix8BitTo51Funcs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mix16BitTo51Funcs[OUTPUTCHANNELS];
extern PFUNC_MixSamples  g_mixFloatTo51Funcs[OUTPUTCHANNELS];
extern PFUNC_MixSamples* g_mixTo51TypeTables[8];

#endif // __YYOPENAL_ALMIX_H__
