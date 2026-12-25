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
    ALCcontext_struct* pNext;
    ALenum             lastError;
    ALenum             distanceModel;
    ALlistener         _listener;
    ALfloat            dopplerFactor;
    ALfloat            dopplerVelocity;
    ALfloat            flSpeedOfSound;
    ALuint             activeListenerMask;

    Mutex*             _mutex;

    ALsource*          _pFirstSource;
    ALsource*          _pLastSource;
    ALuint             _sourceNumber;

    ALsource*          _pFreeSources;

    ALbuffer*          _pFirstBuffer;
    ALbuffer*          _pLastBuffer;
    ALuint             _bufferNumber;

    ALCdevice*         _pDevice;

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

#endif // __YYOPENAL_ALCONTEXT_H__
