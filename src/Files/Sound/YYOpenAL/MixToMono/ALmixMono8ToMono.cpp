// ============================================================================
// Files/Sound/YYOpenAL/MixToMono/ALmixMono8ToMono.cpp
// ============================================================================

#include "Files/Sound/YYOpenAL/ALbuffer.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALmix.h"

extern "C" void MixMono8BitToMonoFloat(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->params.pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    ALfloat gain0 = _pSource->params.gains[0];
    ALubyte* pS = ((ALubyte*)_pBuffer->pData) + _pSource->pos;

    for (int i = 0; i < size; ++i)
    {
        float sample = (float)((int)(*pS) - 128) * (1.0f / 128.0f);
        ibuffer[i] += sample * gain0;

        if (AdvanceToNext<ALubyte>(&_pBuffer, _pSource, pos_fraction, increment, &pS, 1))
            return;
    }
}
