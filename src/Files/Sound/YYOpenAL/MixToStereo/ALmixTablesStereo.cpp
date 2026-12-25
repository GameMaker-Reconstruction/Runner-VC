// ============================================================================
// Files/Sound/YYOpenAL/MixToStereo/ALmixTablesStereo.cpp
// Function dispatch tables for mixing into a stereo float buffer.
// ============================================================================

#include "Files/Sound/YYOpenAL/ALbuffer.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALmix.h"

PFUNC_MixSamples g_mixFloatToStereoFuncs[OUTPUTCHANNELS] =
{
    NULL,
    MixMonoFloatToStereoFloat,
    MixStereoFloatToStereoFloat,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mix8BitToStereoFuncs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono8BitToStereoFloat,
    MixStereo8BitToStereoFloat,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mix16BitToStereoFuncs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono16BitToStereoFloat,
    MixStereo16BitToStereoFloat,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples* g_mixToStereoTypeTables[8] =
{
    NULL,
    g_mix8BitToStereoFuncs,
    g_mix16BitToStereoFuncs,
    NULL,
    g_mixFloatToStereoFuncs,
    NULL,
    NULL,
    NULL
};
