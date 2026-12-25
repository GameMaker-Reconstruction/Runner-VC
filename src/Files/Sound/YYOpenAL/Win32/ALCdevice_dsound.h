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
    /* +0x49b4 */ CThread*            m_pThread;
    /* +0x49b8 */ uint8*              m_data;
    /* +0x49bc */ const char*         m_pDeviceName;
    /* +0x49c0 */ const GUID*         m_pGuid;
    /* +0x49c4 */ IDirectSound*       m_lpDS;
    /* +0x49c8 */ IDirectSoundBuffer* m_DSpbuffer;
    /* +0x49cc */ IDirectSoundBuffer* m_DSsbuffer;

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

YY_LAYOUT_ASSERT(sizeof(ALCdevice_dsound) == 0x49d0,                          "ALCdevice_dsound size mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_dsound, m_pThread)     == 0x49b4,         "ALCdevice_dsound::m_pThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_dsound, m_data)        == 0x49b8,         "ALCdevice_dsound::m_data offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_dsound, m_pDeviceName) == 0x49bc,         "ALCdevice_dsound::m_pDeviceName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_dsound, m_pGuid)       == 0x49c0,         "ALCdevice_dsound::m_pGuid offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_dsound, m_lpDS)        == 0x49c4,         "ALCdevice_dsound::m_lpDS offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_dsound, m_DSpbuffer)   == 0x49c8,         "ALCdevice_dsound::m_DSpbuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_dsound, m_DSsbuffer)   == 0x49cc,         "ALCdevice_dsound::m_DSsbuffer offset mismatch");

#endif // __YYOPENAL_ALCDEVICE_DSOUND_H__
