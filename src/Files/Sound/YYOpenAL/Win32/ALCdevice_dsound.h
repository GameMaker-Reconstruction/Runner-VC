#ifndef __YYOPENAL_ALCDEVICE_DSOUND_H__
#define __YYOPENAL_ALCDEVICE_DSOUND_H__

// ============================================================================
// Files/Sound/YYOpenAL/Win32/ALCdevice_dsound.h
// Win32 dynamically-loaded DirectSound playback device backend for YYOpenAL
// (ALCdevice_dsound, 18896 bytes).
// ============================================================================

#include <stddef.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

#include "Platform/Thread.h"
#include "Files/Sound/YYOpenAL/ALCdevice.h"

struct ALCdevice_dsound : public ALCdevice_struct
{
    CThread*            m_pThread;
    uint8*              m_data;
    const char*         m_pDeviceName;
    const GUID*         m_pGuid;
    IDirectSound*       m_lpDS;
    IDirectSoundBuffer* m_DSpbuffer;
    IDirectSoundBuffer* m_DSsbuffer;

    static HMODULE ms_hLibrary;
    static HRESULT (WINAPI *ms_pDirectSoundCreate)(LPCGUID pcGuidDevice, LPDIRECTSOUND* ppDS, LPUNKNOWN pUnkOuter);
    static HRESULT (WINAPI *ms_pDirectSoundEnumerateA)(LPDSENUMCALLBACKA pDSEnumCallback, LPVOID pContext);

    ALCdevice_dsound();
    virtual ~ALCdevice_dsound();

    virtual void openPlayback(char* _pDeviceName);
    virtual void closePlayback();
    virtual void resetPlayback();
    virtual void startPlayback();
    virtual void stopPlayback();

    static void* ThreadFunc(CThread* pThread);
};

#endif // __YYOPENAL_ALCDEVICE_DSOUND_H__
