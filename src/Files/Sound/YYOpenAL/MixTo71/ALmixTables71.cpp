// ============================================================================
// Files/Sound/YYOpenAL/MixTo71/ALmixTables71.cpp
// Function dispatch tables for mixing into 7.1, 4.0 (quad), and 5.1 float
// output buffers.
// ============================================================================

#include "Files/Sound/YYOpenAL/ALbuffer.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALmix.h"

PFUNC_MixSamples g_mix8BitTo71Funcs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono8BitTo71Float,
    MixStereo8BitTo71Float,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mix16BitTo71Funcs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono16BitTo71Float,
    MixStereo16BitTo71Float,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mixFloatTo71Funcs[OUTPUTCHANNELS] =
{
    NULL,
    MixMonoFloatTo71Float,
    MixStereoFloatTo71Float,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples* g_mixTo71TypeTables[8] =
{
    NULL,
    g_mix8BitTo71Funcs,
    g_mix16BitTo71Funcs,
    NULL,
    g_mixFloatTo71Funcs,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mix8BitTo4Funcs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono8BitTo4Float,
    MixStereo8BitTo4Float,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mix16BitTo4Funcs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono16BitTo4Float,
    MixStereo16BitTo4Float,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mixFloatTo4Funcs[OUTPUTCHANNELS] =
{
    NULL,
    MixMonoFloatTo4Float,
    MixStereoFloatTo4Float,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples* g_mixTo4TypeTables[8] =
{
    NULL,
    g_mix8BitTo4Funcs,
    g_mix16BitTo4Funcs,
    NULL,
    g_mixFloatTo4Funcs,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mix8BitTo51Funcs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono8BitTo51Float,
    MixStereo8BitTo51Float,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mix16BitTo51Funcs[OUTPUTCHANNELS] =
{
    NULL,
    MixMono16BitTo51Float,
    MixStereo16BitTo51Float,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples g_mixFloatTo51Funcs[OUTPUTCHANNELS] =
{
    NULL,
    MixMonoFloatTo51Float,
    MixStereoFloatTo51Float,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

PFUNC_MixSamples* g_mixTo51TypeTables[8] =
{
    NULL,
    g_mix8BitTo51Funcs,
    g_mix16BitTo51Funcs,
    NULL,
    g_mixFloatTo51Funcs,
    NULL,
    NULL,
    NULL
};
