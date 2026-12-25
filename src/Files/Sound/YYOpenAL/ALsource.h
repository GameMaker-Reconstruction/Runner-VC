#ifndef __YYOPENAL_ALSOURCE_H__
#define __YYOPENAL_ALSOURCE_H__

// ============================================================================
// Files/Sound/YYOpenAL/ALsource.h
// YYOpenAL audio source and mixing parameter state (SMixingParams, 40 bytes;
// ALsource, 212 bytes).
// ============================================================================

#include <float.h>
#include <stddef.h>
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALbuffer.h"

typedef struct
{
    ALfloat gains[OUTPUTCHANNELS];
    ALfloat pitch;
} SMixingParams;

struct ALsource
{
    ALsource*     pNext;
    ALsource*     pPrev;

    ALbuffer*     pQBufferFirst;
    ALbuffer*     pQBufferLast;
    int           numQueued;
    int           numProcessed;
    ALuint        listenerMask;

    ALuint        source;
    ALenum        state;
    bool          needsUpdate;
    bool          firstMix;
    bool          dryMix;

    SMixingParams params;

    int64         start_offset;
    int           advance_bytes;
    ALfloat       pitch;
    ALfloat       gain;
    ALfloat       target_gain;
    ALfloat       outerGain;
    ALfloat       minGain;
    ALfloat       maxGain;
    ALfloat       innerAngle;
    ALfloat       outerAngle;
    ALfloat       refDistance;
    ALfloat       maxDistance;
    ALfloat       rollOffFactor;
    ALfloat       position[3];
    ALfloat       velocity[3];
    ALfloat       orientation[3];
    ALboolean     headRelative;
    ALboolean     looping;
    ALenum        distanceModel;
    ALuint        pos;
    ALuint        pos_fraction;
    ALfloat       dopplerFactor;
    ALbuffer*     pBuffer;
    ALint         sourceType;
    ALfloat       airAbsorptionFactor;
    ALfloat       outerGainHF;
    ALboolean     dryGainHFAuto;

    ALsource(ALuint _source)
    {
        pNext               = NULL;
        pPrev               = NULL;
        pQBufferFirst       = NULL;
        pQBufferLast        = NULL;
        numQueued           = 0;
        numProcessed        = 0;
        source              = _source;
        state               = AL_INITIAL;
        needsUpdate         = false;
        dryMix              = false;
        pitch               = 1.0f;
        gain                = 1.0f;
        target_gain         = 1.0f;
        outerGain           = 0.0f;
        minGain             = 0.0f;
        maxGain             = 1.0f;
        innerAngle          = 360.0f;
        outerAngle          = 360.0f;
        refDistance         = 1.0f;
        maxDistance         = FLT_MAX;
        rollOffFactor       = 1.0f;
        position[0]         = 0.0f;
        position[1]         = 0.0f;
        position[2]         = 0.0f;
        velocity[0]         = 0.0f;
        velocity[1]         = 0.0f;
        velocity[2]         = 0.0f;
        orientation[0]      = 0.0f;
        orientation[1]      = 0.0f;
        orientation[2]      = 0.0f;
        headRelative        = AL_FALSE;
        looping             = AL_FALSE;
        distanceModel       = AL_INVERSE_DISTANCE_CLAMPED;
        pos                 = 0;
        pos_fraction        = 0;
        dopplerFactor       = 1.0f;
        pBuffer             = NULL;
        sourceType          = AL_UNDETERMINED;
        airAbsorptionFactor = 0.0f;
        outerGainHF         = 1.0f;
        dryGainHFAuto       = AL_TRUE;
        listenerMask        = 1;
    }

    void  calcNonAttnSourceParams(ALCcontext* _pContext, ALCdevice* _pDevice);
    void  calcSourceParams(ALCcontext* _pContext, ALCdevice* _pDevice, float _gain, SMixingParams* _out);
    float GetSecondsOffset();
    int   GetSampleOffset();
    void  SetOffset(int _param, float _offset);
};

#endif // __YYOPENAL_ALSOURCE_H__
