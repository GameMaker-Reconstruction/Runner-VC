// ============================================================================
// Files/Sound/YYOpenAL/Win32/ALCdevice_dsound.cpp
// Win32 DirectSound playback backend for YYOpenAL: dynamic dsound.dll loader,
// device enumeration, speaker configuration, streaming ring buffer mixer thread.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <dsound.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/mutex.h"
#include "Platform/Thread.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALcontext.h"
#include "Files/Sound/YYOpenAL/Win32/ALCdevice_dsound.h"

// ============================================================================
// Speaker channel mask & KSDATAFORMAT sub-type constants
// ============================================================================

#ifndef SPEAKER_FRONT_LEFT
#define SPEAKER_FRONT_LEFT            0x00000001
#define SPEAKER_FRONT_RIGHT           0x00000002
#define SPEAKER_FRONT_CENTER          0x00000004
#define SPEAKER_LOW_FREQUENCY         0x00000008
#define SPEAKER_BACK_LEFT             0x00000010
#define SPEAKER_BACK_RIGHT            0x00000020
#define SPEAKER_SIDE_LEFT             0x00000200
#define SPEAKER_SIDE_RIGHT            0x00000400
#endif

static const GUID s_KSDATAFORMAT_SUBTYPE_PCM =
    { 0x00000001, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };

static const GUID s_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT =
    { 0x00000003, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };

// ============================================================================
// DirectSound device enumeration table & static members
// ============================================================================

struct DevMap
{
    char* name;
    GUID  guid;
};

YY_LAYOUT_ASSERT(sizeof(DevMap) == 20, "DevMap size mismatch");

static DevMap* DeviceList = NULL;
static int     NumDevices = 0;

HMODULE ALCdevice_dsound::ms_hLibrary = NULL;

HRESULT (WINAPI *ALCdevice_dsound::ms_pDirectSoundCreate)(
    LPCGUID        pcGuidDevice,
    LPDIRECTSOUND* ppDS,
    LPUNKNOWN      pUnkOuter) = NULL;

HRESULT (WINAPI *ALCdevice_dsound::ms_pDirectSoundEnumerateA)(
    LPDSENUMCALLBACKA pDSEnumCallback,
    LPVOID            pContext) = NULL;

static BOOL CALLBACK DSoundEnumDevices(LPGUID guid, LPCSTR desc, LPCSTR drvname, LPVOID data)
{
    (void)drvname;
    (void)data;

    if (guid == NULL)
    {
        return TRUE;
    }

    void* temp = realloc(DeviceList, sizeof(DevMap) * (size_t)(NumDevices + 1));
    if (temp == NULL)
    {
        return TRUE;
    }

    DeviceList = (DevMap*)temp;

    char str[1024];
    _snprintf(str, sizeof(str), "%s via DirectSound", desc);
    str[sizeof(str) - 1] = '\0';

    DeviceList[NumDevices].name = _strdup(str);
    DeviceList[NumDevices].guid = *guid;
    ++NumDevices;

    return TRUE;
}

// ============================================================================
// ALCdevice_dsound lifecycle
// ============================================================================

ALCdevice_dsound::ALCdevice_dsound()
{
    m_pThread     = new CThread();
    m_data        = NULL;
    m_pDeviceName = NULL;
    m_pGuid       = NULL;
    m_lpDS        = NULL;
    m_DSpbuffer   = NULL;
    m_DSsbuffer   = NULL;
    numUpdates    = 4;

    if (ms_hLibrary == NULL)
    {
        ms_hLibrary = LoadLibraryW(L"dsound.dll");
        if (ms_hLibrary == NULL)
        {
            dbg_csol.Output("ERROR! - Unable to load dsound.dll\n");
        }

        ms_pDirectSoundCreate = (HRESULT (WINAPI *)(LPCGUID, LPDIRECTSOUND*, LPUNKNOWN))
            GetProcAddress(ms_hLibrary, "DirectSoundCreate");
        if (ms_pDirectSoundCreate == NULL)
        {
            dbg_csol.Output("ERROR! - Unable to find DirectSoundCreate in dsound.dll\n");
        }

        ms_pDirectSoundEnumerateA = (HRESULT (WINAPI *)(LPDSENUMCALLBACKA, LPVOID))
            GetProcAddress(ms_hLibrary, "DirectSoundEnumerateA");
        if (ms_pDirectSoundEnumerateA == NULL)
        {
            dbg_csol.Output("ERROR! - Unable to find DirectSoundEnumerateA in dsound.dll\n");
        }
    }

    if (ms_pDirectSoundEnumerateA != NULL)
    {
        HRESULT hr = ms_pDirectSoundEnumerateA(DSoundEnumDevices, NULL);
        if (FAILED(hr))
        {
            dbg_csol.Output("Error enumerating DirectSound devices (%#x)!\n", hr);
        }
    }
}

ALCdevice_dsound::~ALCdevice_dsound()
{
    if (m_pThread != NULL)
    {
        m_pThread->WaitForExit();
        delete m_pThread;
        m_pThread = NULL;
    }

    if (m_data != NULL)
    {
        MemoryManager::Free(m_data);
        m_data = NULL;
    }

    if (ms_hLibrary != NULL)
    {
        FreeLibrary(ms_hLibrary);
        ms_hLibrary = NULL;
    }
}

// ============================================================================
// Playback open / close / reset / start / stop
// ============================================================================

void ALCdevice_dsound::openPlayback(char* _pDeviceName)
{
    const char* pName = _pDeviceName;
    const GUID* pGuid = NULL;

    if (_pDeviceName == NULL)
    {
        if (DeviceList != NULL)
        {
            pGuid = &DeviceList[0].guid;
            pName = DeviceList[0].name;
        }
    }
    else
    {
        for (int i = 0; i < NumDevices; ++i)
        {
            if (strcmp(_pDeviceName, DeviceList[i].name) == 0)
            {
                pGuid = &DeviceList[i].guid;
                break;
            }
        }
    }

    if (pGuid == NULL)
    {
        if (DeviceList == NULL)
        {
            dbg_csol.Output("No audio output devices found.  Will fallback to use dummy output.\n");
            g_ALError = AL_INVALID_VALUE;
            return;
        }

        dbg_csol.Output("Unable to find output device \"%s\" defaulting to \"%s\"\n", _pDeviceName, DeviceList[0].name);
        pName = DeviceList[0].name;
        pGuid = &DeviceList[0].guid;
    }

    HWND hWnd = GetForegroundWindow();
    if (hWnd == NULL)
    {
        hWnd = GetDesktopWindow();
    }

    if (ms_pDirectSoundCreate == NULL ||
        FAILED(ms_pDirectSoundCreate(pGuid, &m_lpDS, NULL)) ||
        FAILED(m_lpDS->SetCooperativeLevel(hWnd, DSSCL_PRIORITY)))
    {
        dbg_csol.Output("Unable to create DirectSound device for device \"%s\"\n", pName);
        if (m_lpDS != NULL)
        {
            m_lpDS->Release();
            m_lpDS = NULL;
        }
    }

    m_pGuid       = pGuid;
    m_pDeviceName = YYStrDup(pName);
}

void ALCdevice_dsound::closePlayback()
{
    if (m_lpDS != NULL)
    {
        m_lpDS->Release();
        m_lpDS = NULL;
    }
}

void ALCdevice_dsound::resetPlayback()
{
    if (m_lpDS == NULL)
    {
        return;
    }

    WAVEFORMATEXTENSIBLE OutputType;
    memset(&OutputType, 0, sizeof(OutputType));

    DSBUFFERDESC DSBDescription;
    memset(&DSBDescription, 0, sizeof(DSBDescription));

    DWORD  speakers  = 0;
    ALuint frameSize = 0;

    HRESULT hr = m_lpDS->GetSpeakerConfig(&speakers);
    if (SUCCEEDED(hr))
    {
        speakers = DSSPEAKER_CONFIG(speakers);
        ALuint origBytes = bytesFromFormat(format);
        (void)channelsFromFormat(format);

        switch (speakers)
        {
            case DSSPEAKER_MONO:
                if (origBytes == 1)
                    format = AL_FORMAT_MONO8;
                else if (origBytes == 2)
                    format = AL_FORMAT_MONO16;
                else if (origBytes == 4)
                    format = AL_FORMAT_MONO_FLOAT32;
                OutputType.dwChannelMask = SPEAKER_FRONT_CENTER;
                break;

            case DSSPEAKER_STEREO:
                if (origBytes == 1)
                    format = AL_FORMAT_STEREO8;
                else if (origBytes == 2)
                    format = AL_FORMAT_STEREO16;
                else if (origBytes == 4)
                    format = AL_FORMAT_STEREO_FLOAT32;
                OutputType.dwChannelMask = SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
                break;

            case DSSPEAKER_QUAD:
                if (origBytes == 1)
                    format = AL_FORMAT_QUAD8;
                else if (origBytes == 2)
                    format = AL_FORMAT_QUAD16;
                else if (origBytes == 4)
                    format = AL_FORMAT_QUAD32;
                OutputType.dwChannelMask =
                    SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT |
                    SPEAKER_BACK_LEFT  | SPEAKER_BACK_RIGHT;
                break;

            case DSSPEAKER_5POINT1:
                if (origBytes == 1)
                    format = AL_FORMAT_51CHN8;
                else if (origBytes == 2)
                    format = AL_FORMAT_51CHN16;
                else if (origBytes == 4)
                    format = AL_FORMAT_51CHN32;
                OutputType.dwChannelMask =
                    SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT | SPEAKER_FRONT_CENTER |
                    SPEAKER_LOW_FREQUENCY | SPEAKER_BACK_LEFT | SPEAKER_BACK_RIGHT;
                break;

            case DSSPEAKER_7POINT1:
                if (origBytes == 1)
                    format = AL_FORMAT_71CHN8;
                else if (origBytes == 2)
                    format = AL_FORMAT_71CHN16;
                else if (origBytes == 4)
                    format = AL_FORMAT_71CHN32;
                OutputType.dwChannelMask =
                    SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT | SPEAKER_FRONT_CENTER |
                    SPEAKER_LOW_FREQUENCY | SPEAKER_BACK_LEFT | SPEAKER_BACK_RIGHT |
                    SPEAKER_SIDE_LEFT | SPEAKER_SIDE_RIGHT;
                break;

            default:
                break;
        }

        ALuint bytes    = bytesFromFormat(format);
        ALuint channels = channelsFromFormat(format);
        frameSize       = bytes * channels;

        OutputType.Format.wFormatTag      = WAVE_FORMAT_PCM;
        OutputType.Format.nChannels       = (WORD)channels;
        OutputType.Format.wBitsPerSample  = (WORD)(bytes * 8);
        OutputType.Format.nBlockAlign     = (WORD)(OutputType.Format.nChannels * OutputType.Format.wBitsPerSample / 8);
        OutputType.Format.nSamplesPerSec  = frequency;
        OutputType.Format.nAvgBytesPerSec = OutputType.Format.nSamplesPerSec * OutputType.Format.nBlockAlign;
        OutputType.Format.cbSize          = 0;
    }

    if (OutputType.Format.nChannels > 2 || OutputType.Format.wBitsPerSample > 16)
    {
        OutputType.Format.wFormatTag           = WAVE_FORMAT_EXTENSIBLE;
        OutputType.Samples.wValidBitsPerSample = OutputType.Format.wBitsPerSample;
        OutputType.Format.cbSize               = 22;
        if (OutputType.Format.wBitsPerSample == 32)
        {
            OutputType.SubFormat = s_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;
        }
        else
        {
            OutputType.SubFormat = s_KSDATAFORMAT_SUBTYPE_PCM;
        }
    }
    else if (SUCCEEDED(hr))
    {
        memset(&DSBDescription, 0, sizeof(DSBDescription));
        DSBDescription.dwSize  = sizeof(DSBUFFERDESC);
        DSBDescription.dwFlags = DSBCAPS_PRIMARYBUFFER;

        hr = m_lpDS->CreateSoundBuffer(&DSBDescription, &m_DSpbuffer, NULL);
        if (SUCCEEDED(hr))
        {
            hr = m_DSpbuffer->SetFormat(&OutputType.Format);
        }
    }

    if (SUCCEEDED(hr))
    {
        memset(&DSBDescription, 0, sizeof(DSBDescription));
        DSBDescription.dwSize        = sizeof(DSBUFFERDESC);
        DSBDescription.dwFlags       = DSBCAPS_GLOBALFOCUS | DSBCAPS_GETCURRENTPOSITION2;
        DSBDescription.dwBufferBytes = frameSize * updateSize * numUpdates;
        DSBDescription.lpwfxFormat   = &OutputType.Format;

        hr = m_lpDS->CreateSoundBuffer(&DSBDescription, &m_DSsbuffer, NULL);
        if (SUCCEEDED(hr))
        {
            hr = m_DSsbuffer->Play(0, 0, DSBPLAY_LOOPING);
        }
    }

    if (FAILED(hr))
    {
        if (m_DSsbuffer != NULL)
        {
            m_DSsbuffer->Release();
            m_DSsbuffer = NULL;
        }
        if (m_DSpbuffer != NULL)
        {
            m_DSpbuffer->Release();
            m_DSpbuffer = NULL;
        }
    }
}

void ALCdevice_dsound::stopPlayback()
{
    if (m_pThread != NULL)
    {
        m_pThread->RequestTerminate();
    }

    if (m_DSsbuffer != NULL)
    {
        m_DSsbuffer->Release();
        m_DSsbuffer = NULL;
    }

    if (m_DSpbuffer != NULL)
    {
        m_DSpbuffer->Release();
        m_DSpbuffer = NULL;
    }
}

void ALCdevice_dsound::startPlayback()
{
    if (m_pThread != NULL)
    {
        m_pThread->Start((PThreadFunc)ALCdevice_dsound::ThreadFunc, this, CThread::ePriority_High);
    }
}

// ============================================================================
// DirectSound streaming mixer worker thread
// ============================================================================

void* ALCdevice_dsound::ThreadFunc(CThread* pThread)
{
    ALCdevice_dsound* pDevice = (ALCdevice_dsound*)pThread->m_pFunctionArg;
    if (pDevice == NULL || pDevice->m_DSsbuffer == NULL)
    {
        return NULL;
    }

    ALuint frameSize = bytesFromFormat(pDevice->format) * channelsFromFormat(pDevice->format);

    DSBCAPS DSBCaps;
    memset(&DSBCaps, 0, sizeof(DSBCaps));
    DSBCaps.dwSize = sizeof(DSBCAPS);

    HRESULT err = pDevice->m_DSsbuffer->GetCaps(&DSBCaps);
    if (FAILED(err))
    {
        dbg_csol.Output("Failed to get buffer caps: 0x%lx\n", err);
        return NULL;
    }

    DWORD FragSize   = pDevice->updateSize * frameSize;
    DWORD LastCursor = 0;
    pDevice->m_DSsbuffer->GetCurrentPosition(&LastCursor, NULL);

    while (!pThread->m_bTerminate)
    {
        DWORD PlayCursor = 0;
        pDevice->m_DSsbuffer->GetCurrentPosition(&PlayCursor, NULL);

        DWORD avail = (PlayCursor + DSBCaps.dwBufferBytes - LastCursor) % DSBCaps.dwBufferBytes;
        if (avail < FragSize)
        {
            CThread::Sleep(1);
            continue;
        }

        avail -= avail % FragSize;

        void* WritePtr1 = NULL;
        void* WritePtr2 = NULL;
        DWORD WriteCnt1 = 0;
        DWORD WriteCnt2 = 0;

        err = pDevice->m_DSsbuffer->Lock(LastCursor, avail, &WritePtr1, &WriteCnt1, &WritePtr2, &WriteCnt2, 0);
        if (err == DSERR_BUFFERLOST)
        {
            err = pDevice->m_DSsbuffer->Restore();
            if (SUCCEEDED(err))
            {
                err = pDevice->m_DSsbuffer->Play(0, 0, DSBPLAY_LOOPING);
            }
            if (SUCCEEDED(err))
            {
                err = pDevice->m_DSsbuffer->Lock(LastCursor, avail, &WritePtr1, &WriteCnt1, &WritePtr2, &WriteCnt2, 0);
            }
        }

        if (SUCCEEDED(err))
        {
            ALCcontext* pContext = alcGetCurrentContext();
            if (pContext == NULL)
            {
                continue;
            }

            pContext->_mutex->Lock();
            aluMixData(pDevice, WritePtr1, (ALsizei)(WriteCnt1 / frameSize));
            aluAdvanceSource(pDevice, (ALsizei)(WriteCnt1 / frameSize));

            if (WriteCnt2 != 0)
            {
                aluMixData(pDevice, WritePtr2, (ALsizei)(WriteCnt2 / frameSize));
                aluAdvanceSource(pDevice, (ALsizei)(WriteCnt2 / frameSize));
            }
            pContext->_mutex->Unlock();

            pDevice->m_DSsbuffer->Unlock(WritePtr1, WriteCnt1, WritePtr2, WriteCnt2);
        }
        else
        {
            dbg_csol.Output("Buffer lock error: %#lx\n", err);
        }

        LastCursor = (LastCursor + WriteCnt1 + WriteCnt2) % DSBCaps.dwBufferBytes;
    }

    return NULL;
}
