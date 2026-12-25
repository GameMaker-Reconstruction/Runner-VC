// ============================================================================
// Files/Sound/YYOpenAL/MixToStereo/ALmixStereo16ToStereo.cpp
// ============================================================================

#include "Files/Sound/YYOpenAL/ALbuffer.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALmix.h"

extern "C" void MixStereo16BitToStereoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->params.pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    ALfloat gain0 = _pSource->params.gains[0];
    ALfloat gain1 = _pSource->params.gains[1];
    ALshort* pS = ((ALshort*)_pBuffer->pData) + 2 * _pSource->pos;

    for (int i = 0; i < size; ++i)
    {
        ibuffer[2 * i]     += ((float)pS[0] * (1.0f / 32768.0f)) * gain0;
        ibuffer[2 * i + 1] += ((float)pS[1] * (1.0f / 32768.0f)) * gain1;

        if (AdvanceToNext<ALshort>(&_pBuffer, _pSource, pos_fraction, increment, &pS, 2))
            return;
    }
}
