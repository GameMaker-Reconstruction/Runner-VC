// ============================================================================
// Files/Sound/YYOpenAL/ALcontext.cpp
// YYOpenAL context lifecycle (alcCreateContext, alcMakeContextCurrent,
// alcProcessContext, alcSuspendContext, alcDestroyContext,
// alcGetContextsDevice, alcGetCurrentContext) and YoYo extensions
// (alcPauseCurrentDevice, alcResumeCurrentDevice, alcSetListenerMask).
// ============================================================================

#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALCdevice.h"
#include "Files/Sound/YYOpenAL/ALcontext.h"

void alcPauseCurrentDevice()
{
    if (g_pCurrentContext != NULL)
    {
        if (g_pCurrentContext->_pDevice != NULL)
        {
            g_pCurrentContext->_pDevice->pausePlayback();
        }
    }
}

void alcResumeCurrentDevice()
{
    if (g_pCurrentContext != NULL)
    {
        if (g_pCurrentContext->_pDevice != NULL)
        {
            g_pCurrentContext->_pDevice->resumePlayback();
        }
    }
}

extern "C" ALCcontext* alcGetCurrentContext(void)
{
    return g_pCurrentContext;
}

void alcSetListenerMask(uint32 _mask)
{
    if (g_pCurrentContext != NULL)
    {
        g_pCurrentContext->activeListenerMask = _mask;
    }
}

extern "C" ALCcontext* alcCreateContext(ALCdevice* device, const ALCint* attrlist)
{
    (void)attrlist;
    ALCcontext* pContext = new ALCcontext();
    pContext->_pDevice = device;
    return pContext;
}

extern "C" ALCboolean alcMakeContextCurrent(ALCcontext* context)
{
    g_pCurrentContext = context;
    return ALC_TRUE;
}

extern "C" void alcProcessContext(ALCcontext* context)
{
    context->Resume();
}

extern "C" void alcSuspendContext(ALCcontext* context)
{
    context->Suspend();
}

extern "C" void alcDestroyContext(ALCcontext* context)
{
    delete context;
}

extern "C" ALCdevice* alcGetContextsDevice(ALCcontext* context)
{
    return context->_pDevice;
}

ALenum alSetError(ALCcontext* context, ALenum _enum)
{
    ALenum old = context->lastError;
    context->lastError = _enum;
    return old;
}
