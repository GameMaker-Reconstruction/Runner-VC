#ifndef __YYOPENAL_ALCONTEXT_H__
#define __YYOPENAL_ALCONTEXT_H__

// ============================================================================
// Files/Sound/YYOpenAL/ALcontext.h
// YYOpenAL audio context managing listener, sources, buffers, and device
// (ALCcontext_struct, 120 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/mutex.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALlistener.h"
#include "Files/Sound/YYOpenAL/ALsource.h"
#include "Files/Sound/YYOpenAL/ALbuffer.h"

struct ALCcontext_struct
{
    /* +0x0000 */ ALCcontext_struct* pNext;
    /* +0x0004 */ ALenum             lastError;
    /* +0x0008 */ ALenum             distanceModel;
    /* +0x000c */ ALlistener         _listener;
    /* +0x0044 */ ALfloat            dopplerFactor;
    /* +0x0048 */ ALfloat            dopplerVelocity;
    /* +0x004c */ ALfloat            flSpeedOfSound;
    /* +0x0050 */ ALuint             activeListenerMask;

    /* +0x0054 */ Mutex*             _mutex;

    /* +0x0058 */ ALsource*          _pFirstSource;
    /* +0x005c */ ALsource*          _pLastSource;
    /* +0x0060 */ ALuint             _sourceNumber;

    /* +0x0064 */ ALsource*          _pFreeSources;

    /* +0x0068 */ ALbuffer*          _pFirstBuffer;
    /* +0x006c */ ALbuffer*          _pLastBuffer;
    /* +0x0070 */ ALuint             _bufferNumber;

    /* +0x0074 */ ALCdevice*         _pDevice;

    void Suspend() { _mutex->Lock(); }
    void Resume() { _mutex->Unlock(); }
    void setError(ALenum _error) { lastError = _error; }

    ALCcontext_struct()
    {
        pNext              = NULL;
        lastError          = AL_NO_ERROR;
        _mutex             = new Mutex("ALC");
        _pFirstSource      = NULL;
        _pLastSource       = NULL;
        _sourceNumber      = 1;
        _pFreeSources      = NULL;
        _pFirstBuffer      = NULL;
        _pLastBuffer       = NULL;
        _bufferNumber      = 1;
        dopplerFactor      = 1.0f;
        dopplerVelocity    = 1.0f;
        flSpeedOfSound     = 343.3f;
        activeListenerMask = 1;
    }

    ALsource* getSource(ALuint _sid)
    {
        for (ALsource* p = _pFirstSource; p != NULL; p = p->pNext)
        {
            if (p->source == _sid)
                return p;
        }
        return NULL;
    }

    ALbuffer* getBuffer(ALuint _bid)
    {
        if (_bid != 0)
        {
            for (ALbuffer* p = _pFirstBuffer; p != NULL; p = p->pNext)
            {
                if (p->buffer == _bid)
                    return p;
            }
        }
        return NULL;
    }
};

YY_LAYOUT_ASSERT(sizeof(ALCcontext_struct) == 0x78,                                "ALCcontext_struct size mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, pNext)              == 0x0000,        "ALCcontext_struct::pNext offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, lastError)          == 0x0004,        "ALCcontext_struct::lastError offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, distanceModel)      == 0x0008,        "ALCcontext_struct::distanceModel offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _listener)          == 0x000c,        "ALCcontext_struct::_listener offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, dopplerFactor)      == 0x0044,        "ALCcontext_struct::dopplerFactor offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, dopplerVelocity)    == 0x0048,        "ALCcontext_struct::dopplerVelocity offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, flSpeedOfSound)     == 0x004c,        "ALCcontext_struct::flSpeedOfSound offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, activeListenerMask) == 0x0050,        "ALCcontext_struct::activeListenerMask offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _mutex)             == 0x0054,        "ALCcontext_struct::_mutex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _pFirstSource)      == 0x0058,        "ALCcontext_struct::_pFirstSource offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _pLastSource)       == 0x005c,        "ALCcontext_struct::_pLastSource offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _sourceNumber)      == 0x0060,        "ALCcontext_struct::_sourceNumber offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _pFreeSources)      == 0x0064,        "ALCcontext_struct::_pFreeSources offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _pFirstBuffer)      == 0x0068,        "ALCcontext_struct::_pFirstBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _pLastBuffer)       == 0x006c,        "ALCcontext_struct::_pLastBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _bufferNumber)      == 0x0070,        "ALCcontext_struct::_bufferNumber offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCcontext_struct, _pDevice)           == 0x0074,        "ALCcontext_struct::_pDevice offset mismatch");

#endif // __YYOPENAL_ALCONTEXT_H__
