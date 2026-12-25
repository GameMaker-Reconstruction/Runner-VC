// ============================================================================
// Files/Sound/YYOpenAL/MixToMono/ALmixTablesMono.cpp
// Function dispatch tables for mixing into a mono float buffer.
// ============================================================================

#include "Files/Sound/YYOpenAL/ALbuffer.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALmix.h"

PFUNC_MixSamples g_mixFloatToMonoFuncs[OUTPUTCHANNELS] =
{
    NULL,
    MixMonoFloatToMonoFloat,
    MixStereoFloatToMonoFloat,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mix8BitToMonoFuncs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono8BitToMonoFloat,
    MixStereo8BitToMonoFloat,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mix16BitToMonoFuncs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono16BitToMonoFloat,
    MixStereo16BitToMonoFloat,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples* g_mixToMonoTypeTables[8] =
{
    NULL,
    g_mix8BitToMonoFuncs,
    g_mix16BitToMonoFuncs,
    NULL,
    g_mixFloatToMonoFuncs,
    NULL,
    NULL,
    NULL
};
