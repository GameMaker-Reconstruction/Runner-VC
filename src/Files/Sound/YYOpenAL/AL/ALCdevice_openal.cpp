// ============================================================================
// Files/Sound/YYOpenAL/AL/ALCdevice_openal.cpp
// Linux libopenal.so dynamic loader, AL::* trampoline wrappers, streaming
// OpenAL playback device (ALCdevice_openal), and OpenAL microphone capture
// device (ALCdevice_capture_openal).
// ============================================================================

#include <dlfcn.h>
#include <stdint.h>
#include <string.h>
#include "Platform/MemoryManager.h"
#include "Platform/RingBuffer.h"
#include "Platform/Thread.h"
#include "Files/Base/Common.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/AL/ALCdevice_openal.h"

struct AL_DEVICE;
struct AL_CONTEXT;

// ============================================================================
// Exported & module-local globals
// ============================================================================

bool                      g_fAudioInitDone   = false;
void*                     openal_so_handle   = NULL;
AL_DEVICE*                g_device           = NULL;
AL_CONTEXT*               g_context          = NULL;
AL_DEVICE*                g_capture_device   = NULL;
ALCdevice_capture_openal* g_YYcapture_device = NULL;
const ALCchar*            capture_devices    = NULL;

enum
{
    F_alcCreateContext       = 0,
    F_alcOpenDevice          = 1,
    F_alcMakeContextCurrent  = 2,
    F_alGenBuffers           = 3,
    F_alGenSources           = 4,
    F_alGetError             = 5,
    F_alBufferData           = 6,
    F_alSourceQueueBuffers   = 7,
    F_alSourcePlay           = 8,
    F_alSourceStop           = 9,
    F_alGetSourcei           = 10,
    F_alSourceUnqueueBuffers = 11,
    F_alDeleteSources        = 12,
    F_alDeleteBuffers        = 13,
    F_alcDestroyContext      = 14,
    F_alcCloseDevice         = 15,
    F_alcGetString           = 16,
    F_alcGetIntegerv         = 17,
    F_alcCaptureOpenDevice   = 18,
    F_alcCaptureCloseDevice  = 19,
    F_alcCaptureStart        = 20,
    F_alcCaptureStop         = 21,
    F_alcCaptureSamples      = 22,
    AL_FUNCTION_MAX          = 23
};

static const char* strAlFunctions[AL_FUNCTION_MAX] =
{
    "alcCreateContext",
    "alcOpenDevice",
    "alcMakeContextCurrent",
    "alGenBuffers",
    "alGenSources",
    "alGetError",
    "alBufferData",
    "alSourceQueueBuffers",
    "alSourcePlay",
    "alSourceStop",
    "alGetSourcei",
    "alSourceUnqueueBuffers",
    "alDeleteSources",
    "alDeleteBuffers",
    "alcDestroyContext",
    "alcCloseDevice",
    "alcGetString",
    "alcGetIntegerv",
    "alcCaptureOpenDevice",
    "alcCaptureCloseDevice",
    "alcCaptureStart",
    "alcCaptureStop",
    "alcCaptureSamples"
};

typedef AL_DEVICE* (*FAlOpenDevice)(const ALCchar*);
typedef AL_CONTEXT* (*FAlCreateContext)(AL_DEVICE*, const ALCint*);
typedef ALCboolean (*FAlMakeContextCurrent)(AL_CONTEXT*);
typedef void       (*FAlGenBuffers)(ALsizei, ALuint*);
typedef void       (*FAlGenSources)(ALsizei, ALuint*);
typedef void       (*FAlDeleteBuffers)(ALsizei, const ALuint*);
typedef void       (*FAlDeleteSources)(ALsizei, const ALuint*);
typedef ALCboolean (*FAlCloseDevice)(AL_DEVICE*);
typedef void       (*FAlDestroyContext)(AL_CONTEXT*);
typedef ALenum     (*FAlGetError)(void);
typedef void       (*FAlBufferData)(ALuint, ALenum, const void*, ALsizei, ALsizei);
typedef void       (*FAlSourceQueueBuffers)(ALuint, ALsizei, const ALuint*);
typedef void       (*FAlSourcePlay)(ALuint);
typedef void       (*FAlSourceStop)(ALuint);
typedef void       (*FAlSourceUnqueueBuffers)(ALuint, ALsizei, ALuint*);
typedef void       (*FAlGetSourcei)(ALuint, ALenum, ALint*);
typedef ALCchar*   (*FAlcGetString)(AL_DEVICE*, ALenum);
typedef AL_DEVICE* (*FAlcCaptureOpenDevice)(const ALCchar*, ALCuint, ALCenum, ALCsizei);
typedef ALCboolean (*FAlcCaptureCloseDevice)(AL_DEVICE*);
typedef void       (*FAlcCaptureStart)(AL_DEVICE*);
typedef void       (*FAlcCaptureStop)(AL_DEVICE*);
typedef void       (*FAlcCaptureSamples)(AL_DEVICE*, void*, ALCsizei);
typedef void       (*FAlcGetIntegerv)(AL_DEVICE*, ALCenum, ALCsizei, ALCint*);

static void*   AlFunctions[AL_FUNCTION_MAX];
static ALuint  s_buffers[4];
static uint8_t s_bufferData[4][3200];
static ALuint  s_source;

// ============================================================================
// Dynamic libopenal.so dispatch wrappers (namespace AL)
// ============================================================================

namespace AL
{
    AL_DEVICE* OpenDevice(char* name)
    {
        if (openal_so_handle != NULL)
            return ((FAlOpenDevice)AlFunctions[F_alcOpenDevice])(name);
        return NULL;
    }

    ALCboolean CloseDevice(AL_DEVICE* device)
    {
        if (openal_so_handle != NULL)
            return ((FAlCloseDevice)AlFunctions[F_alcCloseDevice])(device);
        return ALC_FALSE;
    }

    AL_CONTEXT* CreateContext(AL_DEVICE* dev, ALCint* attrlist)
    {
        if (openal_so_handle != NULL)
            return ((FAlCreateContext)AlFunctions[F_alcCreateContext])(dev, attrlist);
        return NULL;
    }

    void DestroyContext(AL_CONTEXT* context)
    {
        if (openal_so_handle != NULL)
            ((FAlDestroyContext)AlFunctions[F_alcDestroyContext])(context);
    }

    ALCboolean MakeContextCurrent(AL_CONTEXT* context)
    {
        if (openal_so_handle != NULL)
            return ((FAlMakeContextCurrent)AlFunctions[F_alcMakeContextCurrent])(context);
        return ALC_FALSE;
    }

    void GenSources(ALsizei n, ALuint* sources)
    {
        if (openal_so_handle != NULL)
            ((FAlGenSources)AlFunctions[F_alGenSources])(n, sources);
    }

    void DeleteSources(ALsizei n, ALuint* sources)
    {
        if (openal_so_handle != NULL)
            ((FAlDeleteSources)AlFunctions[F_alDeleteSources])(n, sources);
    }

    void GenBuffers(ALsizei n, ALuint* buffers)
    {
        if (openal_so_handle != NULL)
            ((FAlGenBuffers)AlFunctions[F_alGenBuffers])(n, buffers);
    }

    void DeleteBuffers(ALsizei n, ALuint* buffers)
    {
        if (openal_so_handle != NULL)
            ((FAlDeleteBuffers)AlFunctions[F_alDeleteBuffers])(n, buffers);
    }

    ALenum GetError()
    {
        if (openal_so_handle != NULL)
            return ((FAlGetError)AlFunctions[F_alGetError])();
        return AL_NO_ERROR;
    }

    void BufferData(ALuint buffer, ALenum format, const void* data, ALsizei size, ALsizei freq)
    {
        if (openal_so_handle != NULL)
            ((FAlBufferData)AlFunctions[F_alBufferData])(buffer, format, data, size, freq);
    }

    void SourceQueueBuffers(ALuint source, ALsizei n, ALuint* buffers)
    {
        if (openal_so_handle != NULL)
            ((FAlSourceQueueBuffers)AlFunctions[F_alSourceQueueBuffers])(source, n, buffers);
    }

    void SourcePlay(ALuint source)
    {
        if (openal_so_handle != NULL)
            ((FAlSourcePlay)AlFunctions[F_alSourcePlay])(source);
    }

    void SourceStop(ALuint source)
    {
        if (openal_so_handle != NULL)
            ((FAlSourceStop)AlFunctions[F_alSourceStop])(source);
    }

    void SourceUnqueueBuffers(ALuint source, ALsizei n, ALuint* buffers)
    {
        if (openal_so_handle != NULL)
            ((FAlSourceUnqueueBuffers)AlFunctions[F_alSourceUnqueueBuffers])(source, n, buffers);
    }

    void GetSourceI(ALuint source, ALenum pname, ALint* value)
    {
        if (openal_so_handle != NULL)
            ((FAlGetSourcei)AlFunctions[F_alGetSourcei])(source, pname, value);
    }

    ALCchar* GetString(AL_DEVICE* device, ALenum param)
    {
        if (openal_so_handle != NULL)
            return ((FAlcGetString)AlFunctions[F_alcGetString])(device, param);
        return NULL;
    }

    AL_DEVICE* CaptureOpenDevice(const ALCchar* devicename, ALCuint frequency, ALCenum format, ALCsizei buffersize)
    {
        if (openal_so_handle != NULL)
            return ((FAlcCaptureOpenDevice)AlFunctions[F_alcCaptureOpenDevice])(devicename, frequency, format, buffersize);
        return NULL;
    }

    ALCboolean CaptureCloseDevice(AL_DEVICE* device)
    {
        if (openal_so_handle != NULL)
            return ((FAlcCaptureCloseDevice)AlFunctions[F_alcCaptureCloseDevice])(device);
        return ALC_FALSE;
    }

    void CaptureStart(AL_DEVICE* device)
    {
        if (openal_so_handle != NULL)
            ((FAlcCaptureStart)AlFunctions[F_alcCaptureStart])(device);
    }

    void CaptureStop(AL_DEVICE* device)
    {
        if (openal_so_handle != NULL)
            ((FAlcCaptureStop)AlFunctions[F_alcCaptureStop])(device);
    }

    void CaptureSamples(AL_DEVICE* device, void* buffer, ALCsizei samples)
    {
        if (openal_so_handle != NULL)
            ((FAlcCaptureSamples)AlFunctions[F_alcCaptureSamples])(device, buffer, samples);
    }

    void GetIntegerV(AL_DEVICE* device, ALCenum param, ALCsizei size, ALCint* data)
    {
        if (openal_so_handle != NULL)
            ((FAlcGetIntegerv)AlFunctions[F_alcGetIntegerv])(device, param, size, data);
    }
}

// ============================================================================
// ALCdevice_openal playback backend
// ============================================================================

ALCdevice_openal::ALCdevice_openal()
{
    openal_so_handle = dlopen("libopenal.so", RTLD_NOW);
    if (openal_so_handle == NULL)
    {
        openal_so_handle = dlopen("libopenal.so.1", RTLD_NOW);
    }

    if (openal_so_handle != NULL)
    {
        dbg_csol.Output("Opened libopenal.so...\n");
        m_pThread = new CThread();
        for (int i = 0; i < AL_FUNCTION_MAX; ++i)
        {
            const char* name = strAlFunctions[i];
            void* fn = dlsym(openal_so_handle, name);
            AlFunctions[i] = fn;
            dbg_csol.Output("%s : %p\n", name, fn);
        }
        m_data = NULL;
    }
    else
    {
        dbg_csol.Output("dlopen failed to open libopenal.so, there will be no sound!\n");
    }
}

ALCdevice_openal::~ALCdevice_openal()
{
    if (m_pThread != NULL)
    {
        m_pThread->WaitForExit();
        delete m_pThread;
    }
    if (m_data != NULL)
    {
        MemoryManager::Free(m_data);
        m_data = NULL;
    }
    if (openal_so_handle != NULL)
    {
        dlclose(openal_so_handle);
    }
}

void ALCdevice_openal::openPlayback(char* _pDeviceName)
{
    (void)_pDeviceName;
    g_device = AL::OpenDevice(NULL);
    dbg_csol.Output("g_device is %p\n", g_device);
    if (g_device != NULL)
    {
        g_context = AL::CreateContext(g_device, NULL);
        dbg_csol.Output("g_context is %p\n", g_context);
        if (g_context != NULL)
        {
            if (AL::MakeContextCurrent(g_context) != ALC_FALSE)
            {
                dbg_csol.Output("g_context is set as current\n");
                return;
            }
            AL::DestroyContext(g_context);
            g_context = NULL;
            AL::CloseDevice(g_device);
            g_device = NULL;
        }
    }
}

void ALCdevice_openal::closePlayback()
{
    AL::MakeContextCurrent(NULL);
    if (g_context != NULL)
    {
        AL::DestroyContext(g_context);
        g_context = NULL;
    }
    if (g_device != NULL)
    {
        AL::CloseDevice(g_device);
        g_device = NULL;
    }
}

void ALCdevice_openal::resetPlayback()
{
}

void ALCdevice_openal::startPlayback()
{
    AL::GenBuffers(4, s_buffers);
    AL::GenSources(1, &s_source);
    if (AL::GetError() != AL_NO_ERROR)
    {
        dbg_csol.Output("Error generating sources + buffers\n");
        return;
    }

    for (int i = 0; i < 4; ++i)
    {
        memset(s_bufferData[i], 0, sizeof(s_bufferData[i]));
        AL::BufferData(s_buffers[i], AL_FORMAT_STEREO16, s_bufferData[i], 3200, 48000);
    }

    if (AL::GetError() != AL_NO_ERROR)
    {
        dbg_csol.Output("Error buffering data\n");
        return;
    }

    AL::SourceQueueBuffers(s_source, 4, s_buffers);
    if (AL::GetError() != AL_NO_ERROR)
    {
        dbg_csol.Output("Error queueing data\n");
        return;
    }

    AL::SourcePlay(s_source);
    if (AL::GetError() != AL_NO_ERROR)
    {
        dbg_csol.Output("Error playing data\n");
        return;
    }

    if (m_pThread != NULL)
    {
        m_pThread->Start((PThreadFunc)ALCdevice_openal::ThreadFunc, this);
    }
}

void ALCdevice_openal::stopPlayback()
{
    AL::SourceStop(s_source);
    if (m_pThread != NULL)
    {
        m_pThread->RequestTerminate();
    }

    int retries = 5;
    do
    {
        CThread::Sleep(500);
        if (!m_pThread->m_bRunning)
            break;
    } while (retries-- > 0);

    AL::DeleteSources(1, &s_source);
    AL::DeleteBuffers(4, s_buffers);
    if (AL::GetError() != AL_NO_ERROR)
    {
        dbg_csol.Output("Error deleting sources + buffers\n");
    }
}

void* ALCdevice_openal::ThreadFunc(CThread* pThread)
{
    ALCdevice* pDevice = (ALCdevice*)pThread->m_pFunctionArg;
    while (!pThread->m_bTerminate)
    {
        ALint processed = 0;
        AL::GetSourceI(s_source, AL_BUFFERS_PROCESSED, &processed);
        if (processed > 0)
        {
            ALuint buffer = 0;
            AL::SourceUnqueueBuffers(s_source, 1, &buffer);

            int bufIdx = (buffer == s_buffers[1]) ? 1 : 0;
            pDevice->frequency          = 48000;
            pDevice->format             = AL_FORMAT_STEREO16;
            pDevice->activeListenerMask = 1;

            aluMixData(pDevice, s_bufferData[bufIdx], 800);

            AL::BufferData(buffer, AL_FORMAT_STEREO16, s_bufferData[bufIdx], 3200, 48000);
            AL::SourceQueueBuffers(s_source, 1, &buffer);
            if (AL::GetError() != AL_NO_ERROR)
            {
                rel_csol.Output("Error buffering data in mixing loop\n");
                continue;
            }

            ALint state = 0;
            AL::GetSourceI(s_source, AL_SOURCE_STATE, &state);
            if (state != AL_PLAYING)
            {
                AL::SourcePlay(s_source);
            }

            aluAdvanceSource(pDevice, 800);
        }
    }
    return NULL;
}

// ============================================================================
// ALCdevice_capture_openal recording backend
// ============================================================================

ALCdevice_capture_openal::ALCdevice_capture_openal()
{
    m_pRingBuffer  = NULL;
    m_pFetchBuffer = NULL;
    m_port         = 0;
    m_bRecording   = false;
    m_bNeedsClose  = false;
    m_pThread      = new CThread();
}

ALCdevice_capture_openal::~ALCdevice_capture_openal()
{
    if (m_bNeedsClose)
    {
        closeRecording();
    }
    m_pThread->WaitForExit();
    delete m_pThread;
}

void* ALCdevice_capture_openal::ThreadFunc(CThread* pThread)
{
    ALCdevice_capture_openal* pDevice = (ALCdevice_capture_openal*)pThread->m_pFunctionArg;
    int16 data[1024];

    while (!pThread->m_bTerminate)
    {
        CThread::Sleep(10);
        if (pDevice->m_bRecording)
        {
            ALCint samples = 0;
            AL::GetIntegerV(g_capture_device, ALC_CAPTURE_SAMPLES, (ALCsizei)sizeof(ALCint), &samples);
            if (samples >= 1024)
            {
                AL::CaptureSamples(g_capture_device, data, 1024);
                pDevice->m_pRingBuffer->Write(data, sizeof(data));
            }
        }
    }
    return NULL;
}

void ALCdevice_capture_openal::openRecording(int freq, int bufferSizeInSamples)
{
    (void)freq;
    m_bNeedsClose = true;
    m_pRingBuffer = new YYRingBuffer((size_t)(2 * bufferSizeInSamples));
    m_pThread->Start((PThreadFunc)ALCdevice_capture_openal::ThreadFunc, this);
}

void ALCdevice_capture_openal::closeRecording()
{
    stopRecording();
    m_pThread->RequestTerminate();
    m_pThread->WaitForExit();

    if (m_pRingBuffer != NULL)
    {
        delete m_pRingBuffer;
        m_pRingBuffer = NULL;
    }
    if (m_pFetchBuffer != NULL)
    {
        delete[] m_pFetchBuffer;
        m_pFetchBuffer = NULL;
    }
    m_bNeedsClose = false;
}

void ALCdevice_capture_openal::startRecording()
{
    AL::CaptureStart(g_capture_device);
    m_bRecording = true;
}

void ALCdevice_capture_openal::stopRecording()
{
    AL::CaptureStop(g_capture_device);
    m_bRecording = false;
}

void ALCdevice_capture_openal::getRecordingData(void* outputData, int numSamples)
{
    m_pRingBuffer->Read(outputData, (size_t)(2 * numSamples));
}

int ALCdevice_capture_openal::getRecordingDataLen()
{
    return (int)(m_pRingBuffer->LengthUsed() >> 1);
}

char* ALCdevice_capture_openal::GetDeviceString()
{
    char* pStr = AL::GetString(NULL, ALC_CAPTURE_DEVICE_SPECIFIER);
    capture_devices = pStr;
    return pStr;
}

ALCdevice* ALCdevice_capture_openal::GetCaptureDevice(const char* devicename)
{
    g_capture_device = AL::CaptureOpenDevice(devicename, 16000, AL_FORMAT_MONO16, 0x10000);
    ALCdevice_capture_openal* pDevice = new ALCdevice_capture_openal();
    pDevice->openRecording(16000, 32000);
    return pDevice;
}
