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
    /* +0x0000 */ ALbuffer*   pNext;
    /* +0x0004 */ ALbuffer*   pPrev;

    /* +0x0008 */ ALbuffer*   pQNext;
    /* +0x000c */ ALbuffer*   pQPrev;

    /* +0x0010 */ ALfloat*    pData;
    /* +0x0014 */ ALsizei     size;

    /* +0x0018 */ ALenum      format;
    /* +0x001c */ ALsizei     frequency;

    /* +0x0020 */ ALenum      originalFormat;
    /* +0x0024 */ ALsizei     originalSize;
    /* +0x0028 */ ALsizei     originalAlign;

    /* +0x002c */ ALsizei     loopStart;
    /* +0x0030 */ ALuint      loopEnd;

    /* +0x0034 */ ALuint      refCount;
    /* +0x0038 */ ALuint      flags;

    /* +0x003c */ ALuint      buffer;
    /* +0x0040 */ const char* name;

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

YY_LAYOUT_ASSERT(sizeof(ALbuffer) == 0x44,                              "ALbuffer size mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, pNext)          == 0x0000,          "ALbuffer::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, pPrev)          == 0x0004,          "ALbuffer::pPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, pQNext)         == 0x0008,          "ALbuffer::pQNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, pQPrev)         == 0x000c,          "ALbuffer::pQPrev offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, pData)          == 0x0010,          "ALbuffer::pData offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, size)           == 0x0014,          "ALbuffer::size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, format)         == 0x0018,          "ALbuffer::format offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, frequency)      == 0x001c,          "ALbuffer::frequency offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, originalFormat) == 0x0020,          "ALbuffer::originalFormat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, originalSize)   == 0x0024,          "ALbuffer::originalSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, originalAlign)  == 0x0028,          "ALbuffer::originalAlign offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, loopStart)      == 0x002c,          "ALbuffer::loopStart offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, loopEnd)        == 0x0030,          "ALbuffer::loopEnd offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, refCount)       == 0x0034,          "ALbuffer::refCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, flags)          == 0x0038,          "ALbuffer::flags offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, buffer)         == 0x003c,          "ALbuffer::buffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALbuffer, name)           == 0x0040,          "ALbuffer::name offset mismatch");

#endif // __YYOPENAL_ALBUFFER_H__
