// ============================================================================
// Files/Sound/YYOpenAL/MixTo71/ALmixStereo8To71.cpp
// ============================================================================

#include "Files/Sound/YYOpenAL/ALbuffer.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALmix.h"

extern "C" void MixStereo8BitTo71Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    ALubyte* pS = ((ALubyte*)_pBuffer->pData) + 2 * _pSource->pos;

    for (int i = 0; i < size; ++i)
    {
        float sampleL = (float)((int)pS[0] - 128) * (1.0f / 128.0f);
        float sampleR = (float)((int)pS[1] - 128) * (1.0f / 128.0f);
        float sampleC = (sampleL + sampleR) * 0.5f;
        ibuffer[0] += sampleL * _pSource->params.gains[0];
        ibuffer[1] += sampleR * _pSource->params.gains[1];
        ibuffer[2] += sampleC * _pSource->params.gains[2];
        ibuffer[3] += sampleC * _pSource->params.gains[3];
        ibuffer[4] += sampleL * _pSource->params.gains[4];
        ibuffer[5] += sampleR * _pSource->params.gains[5];
        ibuffer[6] += sampleL * _pSource->params.gains[6];
        ibuffer[7] += sampleR * _pSource->params.gains[7];
        ibuffer += 8;

        if (AdvanceToNext<ALubyte>(&_pBuffer, _pSource, pos_fraction, increment, &pS, 2))
            return;
    }
}

extern "C" void MixStereo8BitTo4Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    ALubyte* pS = ((ALubyte*)_pBuffer->pData) + 2 * _pSource->pos;

    for (int i = 0; i < size; ++i)
    {
        float sampleL = (float)((int)pS[0] - 128) * (1.0f / 128.0f);
        float sampleR = (float)((int)pS[1] - 128) * (1.0f / 128.0f);
        ibuffer[0] += sampleL * _pSource->params.gains[0];
        ibuffer[1] += sampleR * _pSource->params.gains[1];
        ibuffer[2] += sampleL * _pSource->params.gains[2];
        ibuffer[3] += sampleR * _pSource->params.gains[3];
        ibuffer += 4;

        if (AdvanceToNext<ALubyte>(&_pBuffer, _pSource, pos_fraction, increment, &pS, 2))
            return;
    }
}

extern "C" void MixStereo8BitTo51Float(float* ibuffer, int size, ALbuffer* _pBuffer, ALsource* _pSource, ALCdevice* pDevice)
{
    if (size <= 0)
        return;

    int increment = (int)((((float)_pBuffer->frequency * _pSource->pitch) / (float)pDevice->frequency) * (float)FRACTIONONE);
    ALuint pos_fraction = _pSource->pos_fraction;
    ALubyte* pS = ((ALubyte*)_pBuffer->pData) + 2 * _pSource->pos;

    for (int i = 0; i < size; ++i)
    {
        float sampleL = (float)((int)pS[0] - 128) * (1.0f / 128.0f);
        float sampleR = (float)((int)pS[1] - 128) * (1.0f / 128.0f);
        float sampleC = (sampleL + sampleR) * 0.5f;
        ibuffer[0] += sampleL * _pSource->params.gains[0];
        ibuffer[1] += sampleR * _pSource->params.gains[1];
        ibuffer[2] += sampleC * _pSource->params.gains[2];
        ibuffer[3] += sampleC * _pSource->params.gains[3];
        ibuffer[4] += sampleL * _pSource->params.gains[4];
        ibuffer[5] += sampleR * _pSource->params.gains[5];
        ibuffer += 6;

        if (AdvanceToNext<ALubyte>(&_pBuffer, _pSource, pos_fraction, increment, &pS, 2))
            return;
    }
}
