#ifndef __YYOPENAL_ALBUFFER_H__
#define __YYOPENAL_ALBUFFER_H__

// ============================================================================
// Files/Sound/YYOpenAL/ALbuffer.h
// YYOpenAL audio sample buffer object (ALbuffer, 68 bytes).
// ============================================================================

#include <stddef.h>
#include "Files/Sound/YYOpenAL/ALinternal.h"

enum eAL_Buffer_Flags
{
    eAL_Buffer_DataNeedsFreed = 1,
};

struct ALbuffer
{
    ALbuffer*   pNext;
    ALbuffer*   pPrev;

    ALbuffer*   pQNext;
    ALbuffer*   pQPrev;

    ALfloat*    pData;
    ALsizei     size;

    ALenum      format;
    ALsizei     frequency;

    ALenum      originalFormat;
    ALsizei     originalSize;
    ALsizei     originalAlign;

    ALsizei     loopStart;
    ALuint      loopEnd;

    ALuint      refCount;
    ALuint      flags;

    ALuint      buffer;
    const char* name;

    ALbuffer(ALuint _buffer)
    {
        pNext          = NULL;
        pPrev          = NULL;
        pQNext         = NULL;
        pQPrev         = NULL;
        pData          = NULL;
        size           = 0;
        format         = 0;
        frequency      = 0;
        originalFormat = 0;
        originalSize   = 0;
        originalAlign  = 0;
        loopStart      = 0;
        loopEnd        = 0;
        refCount       = 0;
        flags          = 0;
        buffer         = _buffer;
        name           = "test";
    }

    ~ALbuffer();
};

#endif // __YYOPENAL_ALBUFFER_H__
