// ============================================================================
// Files/Sound/YYOpenAL/ALbuffer.cpp
// YYOpenAL buffer format helpers, sample format conversion, and OpenAL buffer
// lifecycle & query functions.
// ============================================================================

#include "Platform/MemoryManager.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALbuffer.h"
#include "Files/Sound/YYOpenAL/ALcontext.h"

ALbuffer::~ALbuffer()
{
    if ((flags & eAL_Buffer_DataNeedsFreed) != 0)
    {
        MemoryManager::Free(pData);
        pData = NULL;
    }
}

ALuint channelsFromFormat(ALenum format)
{
    switch (format)
    {
    case AL_FORMAT_MONO8:
    case AL_FORMAT_MONO16:
    case AL_FORMAT_MONO_FLOAT32:
    case AL_FORMAT_MONO_DOUBLE_EXT:
        return 1;
    case AL_FORMAT_STEREO8:
    case AL_FORMAT_STEREO16:
    case AL_FORMAT_STEREO_FLOAT32:
    case AL_FORMAT_STEREO_DOUBLE_EXT:
        return 2;
    case AL_FORMAT_QUAD8_LOKI:
    case AL_FORMAT_QUAD16_LOKI:
    case AL_FORMAT_QUAD8:
    case AL_FORMAT_QUAD16:
    case AL_FORMAT_QUAD32:
        return 4;
    case AL_FORMAT_51CHN8:
    case AL_FORMAT_51CHN16:
    case AL_FORMAT_51CHN32:
        return 6;
    case AL_FORMAT_61CHN8:
    case AL_FORMAT_61CHN16:
    case AL_FORMAT_61CHN32:
        return 7;
    case AL_FORMAT_71CHN8:
    case AL_FORMAT_71CHN16:
    case AL_FORMAT_71CHN32:
        return 8;
    default:
        return 0;
    }
}

ALuint bytesFromFormat(ALenum format)
{
    switch (format)
    {
    case AL_FORMAT_MONO8:
    case AL_FORMAT_STEREO8:
    case AL_FORMAT_QUAD8_LOKI:
    case AL_FORMAT_QUAD8:
    case AL_FORMAT_51CHN8:
    case AL_FORMAT_61CHN8:
    case AL_FORMAT_71CHN8:
        return 1;
    case AL_FORMAT_MONO16:
    case AL_FORMAT_STEREO16:
    case AL_FORMAT_QUAD16_LOKI:
    case AL_FORMAT_QUAD16:
    case AL_FORMAT_51CHN16:
    case AL_FORMAT_61CHN16:
    case AL_FORMAT_71CHN16:
        return 2;
    case AL_FORMAT_MONO_FLOAT32:
    case AL_FORMAT_STEREO_FLOAT32:
    case AL_FORMAT_QUAD32:
    case AL_FORMAT_51CHN32:
    case AL_FORMAT_61CHN32:
    case AL_FORMAT_71CHN32:
        return 4;
    case AL_FORMAT_MONO_DOUBLE_EXT:
    case AL_FORMAT_STEREO_DOUBLE_EXT:
        return 8;
    default:
        return 0;
    }
}

extern "C" void alGetBufferi(ALuint bid, ALenum param, ALint* value)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALbuffer* pBuf = pContext->getBuffer(bid);
    if (value != NULL)
    {
        if (pBuf != NULL)
        {
            switch (param)
            {
            case AL_FREQUENCY:
                *value = pBuf->frequency;
                break;
            case AL_BITS:
                *value = (ALint)(bytesFromFormat(pBuf->format) * 8);
                break;
            case AL_CHANNELS:
                *value = (ALint)channelsFromFormat(pBuf->format);
                break;
            case AL_SIZE:
                *value = pBuf->size;
                break;
            default:
                pContext->setError(AL_INVALID_ENUM);
                break;
            }
        }
        else
        {
            pContext->setError(AL_INVALID_NAME);
        }
    }
    else
    {
        pContext->setError(AL_INVALID_VALUE);
    }

    pContext->Resume();
}

extern "C" ALboolean alIsBuffer(ALuint bid)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();
    ALbuffer* pBuf = pContext->getBuffer(bid);
    pContext->Resume();
    return (pBuf != NULL) ? AL_TRUE : AL_FALSE;
}

void ConvertData(ALfloat* dst, const void* src, ALint origBytes, ALsizei len)
{
    if (src == NULL)
        return;

    switch (origBytes)
    {
    case 1:
    {
        const ALubyte* pSrc = (const ALubyte*)src;
        for (ALsizei i = 0; i < len; ++i)
        {
            ALint val = (ALint)pSrc[i] - 128;
            if (val < 0)
                dst[i] = (ALfloat)val / 128.0f;
            else
                dst[i] = (ALfloat)val / 127.0f;
        }
        break;
    }
    case 2:
    {
        const ALshort* pSrc = (const ALshort*)src;
        for (ALsizei i = 0; i < len; ++i)
        {
            if (pSrc[i] < 0)
                dst[i] = (ALfloat)pSrc[i] / 32768.0f;
            else
                dst[i] = (ALfloat)pSrc[i] / 32767.0f;
        }
        break;
    }
    case 4:
    {
        const ALfloat* pSrc = (const ALfloat*)src;
        for (ALsizei i = 0; i < len; ++i)
        {
            dst[i] = pSrc[i];
        }
        break;
    }
    case 8:
    {
        const ALdouble* pSrc = (const ALdouble*)src;
        for (ALsizei i = 0; i < len; ++i)
        {
            dst[i] = (ALfloat)pSrc[i];
        }
        break;
    }
    default:
        break;
    }
}

ALenum LoadAndConvertData(ALbuffer* ALBuf, const void* data, ALsizei size, ALuint freq, ALenum OrigFormat, ALenum NewFormat)
{
    (void)NewFormat;
    ALuint origBytes    = bytesFromFormat(OrigFormat);
    ALuint origChannels = channelsFromFormat(OrigFormat);
    ALuint origAlign    = origBytes * origChannels;

    if (origAlign == 0 || ((ALuint)size % origAlign) != 0)
        return AL_INVALID_VALUE;

    ALBuf->pData          = (ALfloat*)data;
    ALBuf->format         = OrigFormat;
    ALBuf->size           = size;
    ALBuf->loopEnd        = (ALuint)size / origAlign;
    ALBuf->originalFormat = OrigFormat;
    ALBuf->frequency      = (ALsizei)freq;
    ALBuf->loopStart      = 0;
    ALBuf->originalSize   = size;
    ALBuf->originalAlign  = (ALsizei)origAlign;
    return AL_NO_ERROR;
}

extern "C" void alBufferData(ALuint bid, ALenum format, const ALvoid* data, ALsizei size, ALsizei freq)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALbuffer* pBuf = pContext->getBuffer(bid);
    if (size <= 0 || pBuf->refCount != 0)
    {
        pContext->setError(AL_INVALID_VALUE);
    }
    else
    {
        ALenum err = AL_INVALID_ENUM;
        switch (format)
        {
        case AL_FORMAT_MONO8:
        case AL_FORMAT_MONO16:
        case AL_FORMAT_STEREO8:
        case AL_FORMAT_STEREO16:
        case AL_FORMAT_MONO_FLOAT32:
        case AL_FORMAT_STEREO_FLOAT32:
        case AL_FORMAT_MONO_DOUBLE_EXT:
        case AL_FORMAT_STEREO_DOUBLE_EXT:
            err = LoadAndConvertData(pBuf, data, size, (ALuint)freq, format, format);
            break;
        default:
            err = AL_INVALID_ENUM;
            break;
        }
        if (err != AL_NO_ERROR)
        {
            pContext->setError(err);
        }
    }

    pContext->Resume();
}

extern "C" void alGenBuffers(ALsizei nCount, ALuint* buffers)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    for (ALsizei i = 0; i < nCount; ++i)
    {
        ALbuffer* pBuf = new ALbuffer(pContext->_bufferNumber);
        pBuf->pNext = NULL;
        pBuf->pPrev = pContext->_pLastBuffer;
        if (pContext->_pLastBuffer != NULL)
            pContext->_pLastBuffer->pNext = pBuf;
        else
            pContext->_pFirstBuffer = pBuf;
        pContext->_pLastBuffer = pBuf;

        buffers[i] = pBuf->buffer;
        pContext->_bufferNumber++;
    }

    pContext->Resume();
}

void alBufferMarkNeedsFreed(ALuint buffer)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALbuffer* pBuf = pContext->getBuffer(buffer);
    if (pBuf != NULL)
    {
        pBuf->flags |= eAL_Buffer_DataNeedsFreed;
    }

    pContext->Resume();
}

extern "C" void alDeleteBuffers(ALsizei nCount, const ALuint* buffers)
{
    ALCcontext* pContext = alcGetCurrentContext();
    pContext->Suspend();

    ALbuffer* pBuf = pContext->_pFirstBuffer;
    while (pBuf != NULL)
    {
        bool deleted = false;
        if (pBuf->refCount == 0)
        {
            for (ALsizei i = 0; i < nCount; ++i)
            {
                if (buffers[i] == pBuf->buffer)
                {
                    if (pBuf->pPrev != NULL)
                        pBuf->pPrev->pNext = pBuf->pNext;
                    else
                        pContext->_pFirstBuffer = pBuf->pNext;

                    if (pBuf->pNext != NULL)
                        pBuf->pNext->pPrev = pBuf->pPrev;
                    else
                        pContext->_pLastBuffer = pBuf->pPrev;

                    delete pBuf;
                    pBuf = pContext->_pFirstBuffer;
                    deleted = true;
                    break;
                }
            }
        }
        if (!deleted)
        {
            pBuf = pBuf->pNext;
        }
    }

    pContext->Resume();
}
