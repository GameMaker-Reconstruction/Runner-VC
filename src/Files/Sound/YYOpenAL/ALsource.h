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
    /* +0x0000 */ ALfloat gains[OUTPUTCHANNELS];
    /* +0x0024 */ ALfloat pitch;
} SMixingParams;

YY_LAYOUT_ASSERT(sizeof(SMixingParams) == 0x28,                     "SMixingParams size mismatch");
YY_LAYOUT_ASSERT(offsetof(SMixingParams, gains) == 0x0000,          "SMixingParams::gains offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SMixingParams, pitch) == 0x0024,          "SMixingParams::pitch offset mismatch");

struct ALsource
{
    /* +0x0000 */ ALsource*     pNext;
    /* +0x0004 */ ALsource*     pPrev;

    /* +0x0008 */ ALbuffer*     pQBufferFirst;
    /* +0x000c */ ALbuffer*     pQBufferLast;
    /* +0x0010 */ int           numQueued;
    /* +0x0014 */ int           numProcessed;
    /* +0x0018 */ ALuint        listenerMask;

    /* +0x001c */ ALuint        source;
    /* +0x0020 */ ALenum        state;
    /* +0x0024 */ bool          needsUpdate;
    /* +0x0025 */ bool          firstMix;
    /* +0x0026 */ bool          dryMix;

    /* +0x0028 */ SMixingParams params;

    /* +0x0050 */ int64         start_offset;
    /* +0x0058 */ int           advance_bytes;
    /* +0x005c */ ALfloat       pitch;
    /* +0x0060 */ ALfloat       gain;
    /* +0x0064 */ ALfloat       target_gain;
    /* +0x0068 */ ALfloat       outerGain;
    /* +0x006c */ ALfloat       minGain;
    /* +0x0070 */ ALfloat       maxGain;
    /* +0x0074 */ ALfloat       innerAngle;
    /* +0x0078 */ ALfloat       outerAngle;
    /* +0x007c */ ALfloat       refDistance;
    /* +0x0080 */ ALfloat       maxDistance;
    /* +0x0084 */ ALfloat       rollOffFactor;
    /* +0x0088 */ ALfloat       position[3];
    /* +0x0094 */ ALfloat       velocity[3];
    /* +0x00a0 */ ALfloat       orientation[3];
    /* +0x00ac */ ALboolean     headRelative;
    /* +0x00ad */ ALboolean     looping;
    /* +0x00b0 */ ALenum        distanceModel;
    /* +0x00b4 */ ALuint        pos;
    /* +0x00b8 */ ALuint        pos_fraction;
    /* +0x00bc */ ALfloat       dopplerFactor;
    /* +0x00c0 */ ALbuffer*     pBuffer;
    /* +0x00c4 */ ALint         sourceType;
    /* +0x00c8 */ ALfloat       airAbsorptionFactor;
    /* +0x00cc */ ALfloat       outerGainHF;
    /* +0x00d0 */ ALboolean     dryGainHFAuto;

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

YY_LAYOUT_ASSERT(sizeof(ALsource) == 0xd4,                                      "ALsource size mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, pNext)               == 0x0000,             "ALsource::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, pPrev)               == 0x0004,             "ALsource::pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, pQBufferFirst)       == 0x0008,             "ALsource::pQBufferFirst offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, pQBufferLast)        == 0x000c,             "ALsource::pQBufferLast offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, numQueued)           == 0x0010,             "ALsource::numQueued offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, numProcessed)        == 0x0014,             "ALsource::numProcessed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, listenerMask)        == 0x0018,             "ALsource::listenerMask offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, source)              == 0x001c,             "ALsource::source offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, state)               == 0x0020,             "ALsource::state offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, needsUpdate)         == 0x0024,             "ALsource::needsUpdate offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, firstMix)            == 0x0025,             "ALsource::firstMix offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, dryMix)              == 0x0026,             "ALsource::dryMix offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, params)              == 0x0028,             "ALsource::params offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, start_offset)        == 0x0050,             "ALsource::start_offset offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, advance_bytes)       == 0x0058,             "ALsource::advance_bytes offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, pitch)               == 0x005c,             "ALsource::pitch offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, gain)                == 0x0060,             "ALsource::gain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, target_gain)         == 0x0064,             "ALsource::target_gain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, outerGain)           == 0x0068,             "ALsource::outerGain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, minGain)             == 0x006c,             "ALsource::minGain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, maxGain)             == 0x0070,             "ALsource::maxGain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, innerAngle)          == 0x0074,             "ALsource::innerAngle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, outerAngle)          == 0x0078,             "ALsource::outerAngle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, refDistance)         == 0x007c,             "ALsource::refDistance offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, maxDistance)         == 0x0080,             "ALsource::maxDistance offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, rollOffFactor)       == 0x0084,             "ALsource::rollOffFactor offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, position)            == 0x0088,             "ALsource::position offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, velocity)            == 0x0094,             "ALsource::velocity offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, orientation)         == 0x00a0,             "ALsource::orientation offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, headRelative)        == 0x00ac,             "ALsource::headRelative offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, looping)             == 0x00ad,             "ALsource::looping offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, distanceModel)       == 0x00b0,             "ALsource::distanceModel offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, pos)                 == 0x00b4,             "ALsource::pos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, pos_fraction)        == 0x00b8,             "ALsource::pos_fraction offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, dopplerFactor)       == 0x00bc,             "ALsource::dopplerFactor offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, pBuffer)             == 0x00c0,             "ALsource::pBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, sourceType)          == 0x00c4,             "ALsource::sourceType offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, airAbsorptionFactor) == 0x00c8,             "ALsource::airAbsorptionFactor offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, outerGainHF)         == 0x00cc,             "ALsource::outerGainHF offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALsource, dryGainHFAuto)       == 0x00d0,             "ALsource::dryGainHFAuto offset mismatch");

#endif // __YYOPENAL_ALSOURCE_H__
