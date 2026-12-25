// ============================================================================
// Files/Sound/Audio_Main.cpp
// Core OpenAL / Ogg Vorbis audio engine implementation: sound asset loading
// and preparation, source/channel management, 3D listener and emitter control,
// gain/pitch fading, buffer sounds, play queues, capture/recording, sync
// groups, and external Ogg streams.
// ============================================================================

#include <math.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Platform/cARRAY_MEMORY.h"
#include "Files/Platform/cARRAY_STRUCTURE.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Buffer/Buffer_Manager.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/IO/LoadSave.h"
#include "Files/Code/Code_Error.h"
#include "Files/Run/Run_Global.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Sound/Audio_Main.h"
#include "Files/Sound/Audio_Ogg.h"
#include "Files/Sound/OggChannel.h"
#include "Files/Sound/Audio_Group.h"

// ============================================================================
// Exported globals
// ============================================================================

int64                           g_audioTimestamp      = 0;
CListener*                      g_pAudioListener      = NULL;
uint32                          g_GlobalListenerMask  = 1;
uint32*                         g_pAudioSources       = NULL;
uint32                          BASE_SOUND_INDEX      = 400000;
uint32                          g_NoiseHandleIndex    = BASE_SOUND_INDEX + 1;
bool                            g_UseNewAudio         = false;
float                           g_Audio_Max_Distance  = 100000.0f;
int                             g_NumSources          = 128;
int                             g_MaxNumPlayingSounds = 127;
SoundHardware*                  g_pSoundHardware      = NULL;
bool                            g_bAudioInterupt      = false;
cARRAY_CLASS<cAudio_Sound*>     mStreamSounds;
int                             g_falloffmodel        = 0;
char*                           g_ListenerInfo[1]     = { "default" };
cARRAY_CLASS<SRecordingDevice*> g_recordingDevices;

// ============================================================================
// File-scope static storage & constants
// ============================================================================

static cARRAY_CLASS<CNoise*>         playingsounds;
static cARRAY_CLASS<CEmitter*>       emitters;
static cARRAY_CLASS<cAudio_Sound*>   items;
static cARRAY_MEMORY<const char*>    names;
static cARRAY_STRUCTURE<int>         nonlocsounds;
static cARRAY_CLASS<cAudio_Sound*>   mBufferSounds;
static cARRAY_CLASS<cAudio_Sound*>   mQueueSounds;
static COggAudio                     g_OggAudio;
static cARRAY_CLASS<SRecordingInfo*> g_recorders;

static const uint32 BASE_BUFFER_SOUND_INDEX     = 100000;
static const uint32 BASE_QUEUE_SOUND_INDEX      = 200000;
static const uint32 BASE_STREAM_SOUND_INDEX     = 300000;
static const int    kTerminateTicks             = 3;

// ============================================================================
// cAudio_Sound methods
// ============================================================================

cAudio_Sound::cAudio_Sound()
{
    m_pFilename         = NULL;
    m_Gain              = 1.0f;
    m_Pitch             = 1.0f;
    m_pBuffer           = NULL;
    m_WAVindex          = 0;
    m_HWBuffer          = (uint32)-1;
    m_numSteps          = 0;
    m_volumeStep        = 0.0f;
    m_pOggData          = NULL;
    m_bStreamed         = false;
    m_bCompressed       = false;
    m_bDecompressOnLoad = false;
    m_bOggDeleteMe      = false;
    m_pszFilePath       = NULL;
    m_dataSize          = 0;
    m_Rate              = 0;
    m_fLengthInSeconds  = 0.0f;
    m_Channels          = 1;
    m_queuedSound       = false;
    m_DecodedSize       = 0;
    m_GroupId           = 0;
    m_fTrackPos         = 0.0f;
}

cAudio_Sound::~cAudio_Sound()
{
    MemoryManager::Free(m_pFilename);
    m_pFilename = NULL;

    MemoryManager::Free(m_pszFilePath);
    m_pszFilePath = NULL;

    FreeALBuffer();
    m_queueNoise = NULL;
}

void cAudio_Sound::FreeALBuffer()
{
    if (alIsBuffer(m_HWBuffer))
    {
        alDeleteBuffers(1, &m_HWBuffer);
        m_HWBuffer = (uint32)-1;
    }
}

bool cAudio_Sound::LoadFromChunk(YYSound* _pSound, uint8* _pBase)
{
    (void)_pBase;

    m_pFilename = NULL;
    const char* pOrigName = (_pSound->pOrigName != 0)
        ? (const char*)(g_pWADBaseAddress + _pSound->pOrigName)
        : NULL;
    m_pFilename = (char*)YYStrDup(pOrigName);

    m_Gain              = _pSound->volume;
    m_Pitch             = 1.0f;
    m_WAVindex          = _pSound->SampleIndex;
    m_volumeStep        = 0.0f;
    m_numSteps          = 0;
    m_pBuffer           = NULL;
    m_HWBuffer          = 0;
    m_fLengthInSeconds  = -1.0f;
    m_Rate              = 0;
    m_DecodedSize       = 0;
    m_Channels          = 1;
    m_fTrackPos         = 0.0f;
    m_bDecompressOnLoad = false;
    m_GroupId           = _pSound->preload;

    int kind = _pSound->kind;
    if (kind < 100)
    {
        m_bCompressed = (kind > 0);
        m_bStreamed   = (kind > 0);
    }
    else
    {
        switch (kind)
        {
        case 100: // Streamed & compressed
            m_bStreamed   = true;
            m_bCompressed = true;
            break;
        case 101: // Uncompressed in-memory WAV
            m_bStreamed   = false;
            m_bCompressed = false;
            break;
        case 102: // Compressed in-memory Ogg
            m_bStreamed   = false;
            m_bCompressed = true;
            break;
        case 103: // Compressed on disk, decompress on load
            m_bStreamed         = false;
            m_bCompressed       = false;
            m_bDecompressOnLoad = true;
            break;
        default:
            break;
        }
    }

    m_pOggData    = NULL;
    m_dataSize    = 0;
    m_pszFilePath = NULL;
    return true;
}

void cAudio_Sound::Prepare(int _groupId)
{
    if (g_fNoAudio)
        return;

    if (m_pBuffer == NULL)
        return;

    if (g_AudioGroups.m_groupCount > 0)
    {
        if (m_GroupId != _groupId)
            return;
    }
    else
    {
        m_GroupId = 0;
    }

    if (m_bStreamed)
    {
        m_pszFilePath = NULL;
        return;
    }

    uint32 dataSize = *(uint32*)m_pBuffer;
    char*  pData    = (char*)m_pBuffer + 4;

    if (m_bDecompressOnLoad)
    {
        m_pOggData = pData;
        m_dataSize = dataSize;
        m_HWBuffer = g_OggAudio.DecompressOgg(this);
        alBufferMarkNeedsFreed(m_HWBuffer);
        return;
    }

    if (m_bCompressed)
    {
        m_pOggData = pData;
        m_dataSize = dataSize;
        return;
    }

    ALuint buf = alutCreateBufferFromFileImage(pData, (ALsizei)dataSize);
    if (alGetError() == AL_NO_ERROR && buf != 0)
    {
        m_HWBuffer = buf;
    }
}

// ============================================================================
// Internal helper: frame step count for gain interpolation
// ============================================================================

static int calcGainSteps(int timeMs)
{
    int fps = 30;
    if (g_isZeus)
    {
        fps = (int)g_GameTimer.GetFPS();
    }
    else if (Run_Room != NULL)
    {
        fps = Run_Room->r_speed;
    }

    int msPerFrame = 1000 / fps;
    if (msPerFrame <= 0)
        msPerFrame = 1;

    int steps = timeMs / msPerFrame;
    if (steps <= 0)
        steps = 1;

    return steps;
}

// ============================================================================
// Core debug / OpenAL / lifecycle functions
// ============================================================================

void OggAudioSyncDrawDebug()
{
    g_OggAudio.SyncDrawDebug();
}

void checkAL(const char* pszMsg)
{
    ALenum err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("OpenAL error: %d (%s)\n", err, pszMsg);
    }
}

void Audio_CreateSources(int numSources)
{
    g_NumSources          = numSources;
    g_MaxNumPlayingSounds = numSources - 1;
    g_pAudioSources       = new uint32[numSources];

    alGenSources(numSources, g_pAudioSources);
    ALenum err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error creating audio sources %d\n", err);
    }

    g_OggAudio.Init(4, numSources);
    g_MaxNumPlayingSounds = numSources;
    checkAL("Audio_CreateSources");
}

void Audio_Init(SoundHardware* pSndHardware)
{
    g_pSoundHardware = pSndHardware;

    if (g_fNoAudio)
    {
        g_UseNewAudio = false;
        return;
    }

    if (!g_UseNewAudio)
        return;

    if (g_pAudioListener == NULL)
    {
        g_pAudioListener = new CListener();
    }

    Audio_CreateSources(g_MaxNumPlayingSounds + 1);
    alDistanceModel(AL_INVERSE_DISTANCE);

    Audio_SetListenerPosition(0, 0.0, 0.0, 0.0);
    Audio_SetListenerOrientation(0, 0.0, 0.0, 1.0, 0.0, 1.0, 0.0);
    checkAL("Audio_Init");
}

void Audio_SetNumChannels(int _numChannels)
{
    if (!g_UseNewAudio)
        return;

    int n = (_numChannels >= 2) ? _numChannels : 2;
    n += (n % 4);

    if (n == g_NumSources)
        return;

    dbg_csol.Output("Audio setting channel count to %d\n", n);

    Audio_StopAll(true);
    g_OggAudio.Quit();

    if (g_pAudioSources != NULL)
    {
        for (int i = 0; i < g_NumSources; ++i)
        {
            alSourcei(g_pAudioSources[i], AL_BUFFER, 0);
        }
        alDeleteSources(g_NumSources, g_pAudioSources);
        delete[] g_pAudioSources;
        g_pAudioSources = NULL;
    }

    playingsounds.setLength(0);
    Audio_CreateSources(n);
}

void Audio_Clean()
{
}

// ============================================================================
// Sound & Noise lookup and state queries
// ============================================================================

cAudio_Sound* Audio_GetSound(int soundid)
{
    if (soundid >= 0 && soundid <= items.Length)
    {
        return items.Get(soundid);
    }

    int bufIdx = soundid - (int)BASE_BUFFER_SOUND_INDEX;
    if (bufIdx >= 0 && bufIdx < mBufferSounds.Length)
    {
        return mBufferSounds.Array[bufIdx];
    }

    int queueIdx = soundid - (int)BASE_QUEUE_SOUND_INDEX;
    if (queueIdx >= 0 && queueIdx < mQueueSounds.Length)
    {
        return mQueueSounds.Array[queueIdx];
    }

    int streamIdx = soundid - (int)BASE_STREAM_SOUND_INDEX;
    if (streamIdx >= 0 && streamIdx < mStreamSounds.Length)
    {
        cAudio_Sound* pSound = mStreamSounds.Array[streamIdx];
        if (pSound != NULL && !pSound->m_bOggDeleteMe)
        {
            return pSound;
        }
    }

    return NULL;
}

CNoise* Audio_GetNoiseFromID(int soundid)
{
    for (int i = 0; i < playingsounds.Length; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise->mActive && pNoise->mTerminated == 0 && pNoise->mHandle == soundid)
        {
            return pNoise;
        }
    }
    return NULL;
}

void Audio_SetNoiseInactive(CNoise* pNoise)
{
    pNoise->mActive     = false;
    pNoise->mTerminated = 0;
    pNoise->mbStopped   = false;

    if (pNoise->mEmitter != NULL)
    {
        pNoise->mEmitter->RemoveNoiseFromEmitter(pNoise);
        pNoise->mEmitter = NULL;
    }

    Audio_Unqueue_Processed_Buffers(pNoise, pNoise->mSoundId, true);
    alSourcei(g_pAudioSources[pNoise->mSource], AL_BUFFER, 0);
}

bool Audio_NoiseIsPaused(CNoise* pNoise)
{
    if (pNoise == NULL || !pNoise->mActive)
        return false;

    ALint state = 0;
    alGetSourcei(g_pAudioSources[pNoise->mSource], AL_SOURCE_STATE, &state);
    return (state == AL_PAUSED);
}

bool Audio_NoiseIsPlaying(CNoise* pNoise)
{
    if (pNoise == NULL || !pNoise->mActive)
        return false;

    cAudio_Sound* pSound = Audio_GetSound(pNoise->mSoundId);
    if (pSound == NULL)
        return false;

    if (!pSound->IsOgg())
    {
        ALint state = 0;
        alGetSourcei(g_pAudioSources[pNoise->mSource], AL_SOURCE_STATE, &state);
        if (state != AL_PLAYING && state != AL_PAUSED)
            return false;
    }

    return true;
}

CNoise* Audio_GetNoiseFromQueuedSoundID(int soundid)
{
    for (int i = 0; i < playingsounds.Length; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise->mTerminated == 0 && pNoise->mSoundId == soundid)
        {
            return pNoise;
        }
    }
    return NULL;
}

void Audio_Unqueue_Processed_Buffers(CNoise* pNoise, int queue_index, bool shutdown)
{
    if (pNoise == NULL)
        return;

    ALint processed = -1;
    alGetSourcei(g_pAudioSources[pNoise->mSource], AL_BUFFERS_PROCESSED, &processed);

    ALint queued = -1;
    alGetSourcei(g_pAudioSources[pNoise->mSource], AL_BUFFERS_QUEUED, &queued);

    for (int i = 0; i < processed; ++i)
    {
        ALuint unqueuedBuf = 0;
        alSourceUnqueueBuffers(g_pAudioSources[pNoise->mSource], 1, &unqueuedBuf);

        double refBufId = -1.0;
        for (int j = 0; j < mBufferSounds.Length; ++j)
        {
            cAudio_Sound* pBufSound = Audio_GetSound((int)BASE_BUFFER_SOUND_INDEX + j);
            if (pBufSound != NULL && pBufSound->m_HWBuffer == unqueuedBuf)
            {
                refBufId = (double)pBufSound->m_refCountBufferIndex;
                Audio_FreeBufferSound((int)BASE_BUFFER_SOUND_INDEX + j);
                break;
            }
        }

        if (pNoise->mSoundId >= (int)BASE_QUEUE_SOUND_INDEX &&
            pNoise->mSoundId < (int)BASE_STREAM_SOUND_INDEX)
        {
            int dsMap = CreateDsMap(
                3,
                "queue_id",       (double)queue_index,           NULL,
                "buffer_id",      refBufId,                      NULL,
                "queue_shutdown", (double)(shutdown ? 1 : 0),    NULL);
            CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_AUDIO_PLAYBACK);
        }
    }
}

// ============================================================================
// Per-frame audio update
// ============================================================================

void Audio_Tick()
{
    if (!g_UseNewAudio || g_bAudioInterupt)
        return;

    if (g_mixerTimestamp == 0)
    {
        g_mixerTimestamp = Timing_Time();
    }
    g_audioTimestamp = Timing_Time();

    g_AudioGroups.Update();

    if (g_pAudioListener != NULL)
    {
        g_pAudioListener->Update();
    }

    checkAL("Audio_Tick Start");
    g_OggAudio.Tick(&playingsounds);

    // Update sound-level gain fades on asset sounds
    for (int i = 0; i < items.Length; ++i)
    {
        cAudio_Sound* pSound = items.Array[i];
        if (pSound != NULL && pSound->m_numSteps > 0)
        {
            pSound->m_Gain = fminf(1.0f, fmaxf(0.0f, pSound->m_Gain + pSound->m_volumeStep));
            --pSound->m_numSteps;
        }
    }

    // Update sound-level gain fades on buffer sounds
    for (int i = 0; i < mBufferSounds.Length; ++i)
    {
        cAudio_Sound* pSound = mBufferSounds.Array[i];
        if (pSound != NULL && pSound->m_numSteps > 0)
        {
            pSound->m_Gain = fminf(1.0f, fmaxf(0.0f, pSound->m_Gain + pSound->m_volumeStep));
            --pSound->m_numSteps;
        }
    }

    // Update sound-level gain fades on queue sounds
    for (int i = 0; i < mQueueSounds.Length; ++i)
    {
        cAudio_Sound* pSound = mQueueSounds.Array[i];
        if (pSound != NULL && pSound->m_numSteps > 0)
        {
            pSound->m_Gain = fminf(1.0f, fmaxf(0.0f, pSound->m_Gain + pSound->m_volumeStep));
            --pSound->m_numSteps;
        }
    }

    // Update active playing noises (termination delay, gain fade, final AL gain)
    for (int i = 0; i < playingsounds.Length; ++i)
    {
        CNoise* pNoise = playingsounds.Array[i];
        if (!pNoise->mActive)
            continue;

        if (pNoise->mTerminated != 0)
        {
            int t = pNoise->mTerminated;
            pNoise->mTerminated = t + 1;
            if (t < kTerminateTicks)
            {
                if (pNoise->mTerminated == kTerminateTicks)
                {
                    Audio_StopSoundNoise(pNoise, true);
                }
            }
            else
            {
                pNoise->mTerminated = 0;
            }
            continue;
        }

        if (pNoise->mNumGainSteps > 0)
        {
            float g = pNoise->mGain + pNoise->mGainStep;
            pNoise->mGain = g;
            if (g < 0.0f)
                pNoise->mGain = 0.0f;
            else if (g > 1.0f)
                pNoise->mGain = 1.0f;
            --pNoise->mNumGainSteps;
        }

        if (pNoise->mSource >= 0)
        {
            float gain = Audio_GetGainFromSoundID(pNoise->mSoundId) * pNoise->mGain;
            if (pNoise->mEmitter != NULL)
            {
                gain *= pNoise->mEmitter->mGain;
            }
            alSourcef(g_pAudioSources[pNoise->mSource], AL_GAIN, gain);
        }
    }

    // Update emitter positions/velocities on attached noises
    int numEmitters = emitters.Length;
    for (int i = 0; i < numEmitters; ++i)
    {
        CEmitter* pEmitter = emitters.Get(i);
        if (pEmitter != NULL && pEmitter->mActive)
        {
            int numAttached = pEmitter->attachedsounds.Length;
            for (int j = 0; j < numAttached; ++j)
            {
                CNoise* pNoise = pEmitter->attachedsounds.Get(j);
                if (pNoise != NULL)
                {
                    if (Audio_NoiseIsPlaying(pNoise))
                    {
                        ALuint src = g_pAudioSources[pNoise->mSource];
                        alSource3f(src, AL_POSITION, pEmitter->mPos.x, pEmitter->mPos.y, pEmitter->mPos.z);
                        alSource3f(src, AL_VELOCITY, pEmitter->mVel.x, pEmitter->mVel.y, pEmitter->mVel.z);
                        ALenum err = alGetError();
                        if (err != AL_NO_ERROR)
                        {
                            dbg_csol.Output("Error updating emitter\n", err);
                        }
                    }
                    else
                    {
                        pNoise->mActive     = false;
                        pNoise->mTerminated = 0;
                        pNoise->mbStopped   = false;
                        pNoise->mEmitter    = NULL;
                        pEmitter->attachedsounds.Array[j] = NULL;
                    }
                }
            }
        }
    }

    // Poll active recording devices
    for (int i = 0; i < g_recorders.Length; ++i)
    {
        SRecordingInfo* pRec = g_recorders.Array[i];
        if (pRec != NULL && pRec->mbRecording)
        {
            ALCint samples = -1;
            alcGetIntegerv(pRec->mpDevice, ALC_CAPTURE_SAMPLES, 1, &samples);
            if ((float)samples / (float)pRec->mSampleRate > 0.1f)
            {
                int dataLen = samples * 2;
                int bufId   = CreateBuffer(dataLen, eBuffer_Format_Fast, 0);
                IBuffer* pBuf = GetIBuffer(bufId);
                alcCaptureSamples(pRec->mpDevice, pBuf->m_pMemory, samples);
                int usedSize = (dataLen > pBuf->m_Size) ? pBuf->m_Size : dataLen;
                pBuf->m_UsedSize = usedSize;

                int dsMap = CreateDsMap(
                    3,
                    "buffer_id",     (double)bufId,   NULL,
                    "channel_index", (double)i,       NULL,
                    "data_len",      (double)dataLen, NULL);
                CreateAsynEventWithDSMapAndBuffer(dsMap, bufId, EVENT_OTHER_AUDIO_RECORDING);
            }
        }
    }

    // Unqueue processed buffers for play queues
    for (int i = 0; i < mQueueSounds.Length; ++i)
    {
        if (mQueueSounds.Array[i] != NULL)
        {
            CNoise* pNoise = Audio_GetNoiseFromQueuedSoundID((int)BASE_QUEUE_SOUND_INDEX + i);
            Audio_Unqueue_Processed_Buffers(pNoise, i, false);
        }
    }

    checkAL("Audio_Tick End");
}

// ============================================================================
// Listener control
// ============================================================================

void Audio_SetListenerPosition(int listenerId, double x, double y, double z)
{
    if (listenerId == 0 && g_pAudioListener != NULL)
    {
        g_pAudioListener->mPos.x = (float)x;
        g_pAudioListener->mPos.y = (float)y;
        g_pAudioListener->mPos.z = (float)z;
    }
}

void Audio_SetListenerVelocity(int listenerId, double x, double y, double z)
{
    if (listenerId == 0 && g_pAudioListener != NULL)
    {
        g_pAudioListener->mVel.x = (float)x;
        g_pAudioListener->mVel.y = (float)y;
        g_pAudioListener->mVel.z = (float)z;
    }
}

void Audio_SetListenerOrientation(
    int listenerId,
    double lookat_x, double lookat_y, double lookat_z,
    double up_x, double up_y, double up_z)
{
    if (listenerId == 0 && g_pAudioListener != NULL)
    {
        g_pAudioListener->mOrientation[0] = (float)lookat_x;
        g_pAudioListener->mOrientation[1] = (float)lookat_y;
        g_pAudioListener->mOrientation[2] = (float)lookat_z;
        g_pAudioListener->mOrientation[3] = (float)up_x;
        g_pAudioListener->mOrientation[4] = (float)up_y;
        g_pAudioListener->mOrientation[5] = (float)up_z;
    }
}

int Audio_GetListenerData(int listenerId)
{
    if (listenerId != 0 || g_pAudioListener == NULL)
        return -1;

    return CreateDsMap(
        12,
        "x",        (double)g_pAudioListener->mPos.x,          NULL,
        "y",        (double)g_pAudioListener->mPos.y,          NULL,
        "z",        (double)g_pAudioListener->mPos.z,          NULL,
        "vx",       (double)g_pAudioListener->mVel.x,          NULL,
        "vy",       (double)g_pAudioListener->mVel.y,          NULL,
        "vz",       (double)g_pAudioListener->mVel.z,          NULL,
        "lookat_x", (double)g_pAudioListener->mOrientation[0], NULL,
        "lookat_y", (double)g_pAudioListener->mOrientation[1], NULL,
        "lookat_z", (double)g_pAudioListener->mOrientation[2], NULL,
        "up_x",     (double)g_pAudioListener->mOrientation[3], NULL,
        "up_y",     (double)g_pAudioListener->mOrientation[4], NULL,
        "up_z",     (double)g_pAudioListener->mOrientation[5], NULL);
}

int Audio_Model()
{
    return g_UseNewAudio ? 1 : 0;
}

// ============================================================================
// Emitter management & engine shutdown
// ============================================================================

int Audio_CreateEmitter()
{
    if (!g_UseNewAudio)
        return -1;

    int numEmitters = emitters.Length;
    int idx = -1;
    CEmitter* pEmitter = NULL;

    for (int i = 0; i < numEmitters; ++i)
    {
        pEmitter = emitters.Get(i);
        if (pEmitter == NULL)
        {
            pEmitter = new CEmitter();
            emitters.Array[i] = pEmitter;
        }
        if (!pEmitter->mActive)
        {
            idx = i;
            break;
        }
    }

    if (idx == -1)
    {
        emitters.setLength(numEmitters + 8);
        pEmitter = emitters.Get(numEmitters);
        if (pEmitter == NULL)
        {
            pEmitter = new CEmitter();
            emitters.Array[numEmitters] = pEmitter;
        }
        idx = numEmitters;
    }

    pEmitter->Reset();
    pEmitter->mActive = true;
    return idx;
}

void Audio_Quit()
{
    if (!g_UseNewAudio)
        return;

    for (int i = 0; i < g_recorders.Length; ++i)
    {
        Audio_StopRecording(i);
    }

    Audio_StopAll(true);
    g_OggAudio.Quit();
    g_AudioGroups.Finalise();

    for (int i = 0; i < emitters.Length; ++i)
    {
        CEmitter* pEmitter = emitters.Get(i);
        if (pEmitter != NULL)
        {
            for (int j = 0; j < pEmitter->attachedsounds.Length; ++j)
            {
                pEmitter->attachedsounds.Array[j] = NULL;
            }
        }
    }

    if (g_pAudioSources != NULL)
    {
        for (int i = 0; i < g_NumSources; ++i)
        {
            alSourcei(g_pAudioSources[i], AL_BUFFER, 0);
        }
        alDeleteSources(g_NumSources, g_pAudioSources);
        delete[] g_pAudioSources;
        g_pAudioSources = NULL;
    }

    items.setLength(0);
    playingsounds.setLength(0);
    names.setLength(0);
    mBufferSounds.setLength(0);
    mQueueSounds.setLength(0);
    mStreamSounds.setLength(0);
}

void Audio_ReleaseEmitter(int id)
{
    if (!g_UseNewAudio || id < 0 || id >= emitters.Length)
        return;

    CEmitter* pEmitter = emitters.Array[id];
    if (pEmitter == NULL)
        return;

    int numAttached = pEmitter->attachedsounds.Length;
    for (int i = 0; i < numAttached; ++i)
    {
        CNoise* pNoise = pEmitter->attachedsounds.Get(i);
        if (pNoise != NULL && pNoise->mActive && pNoise->mTerminated == 0 && pNoise->mSource >= 0)
        {
            Audio_StopSound(pNoise->mHandle);
        }
    }
    pEmitter->mActive = false;
}

void Audio_SetEmitterFalloff(int id, double falloff_ref, double falloff_max, double falloff_fac)
{
    if (!g_UseNewAudio || id < 0 || id >= emitters.Length)
        return;

    CEmitter* pEmitter = emitters.Array[id];
    if (pEmitter == NULL)
        return;

    pEmitter->mFalloff_ref = (float)falloff_ref;
    pEmitter->mFalloff_max = (float)falloff_max;
    pEmitter->mFalloff_fac = (float)falloff_fac;

    int numAttached = pEmitter->attachedsounds.Length;
    for (int i = 0; i < numAttached; ++i)
    {
        CNoise* pNoise = pEmitter->attachedsounds.Get(i);
        if (pNoise != NULL && Audio_NoiseIsPlaying(pNoise))
        {
            ALuint src = g_pAudioSources[pNoise->mSource];
            alSourcef(src, AL_MAX_DISTANCE,       pEmitter->mFalloff_max);
            alSourcef(src, AL_REFERENCE_DISTANCE, pEmitter->mFalloff_ref);
            alSourcef(src, AL_ROLLOFF_FACTOR,     pEmitter->mFalloff_fac);
            ALenum err = alGetError();
            if (err != AL_NO_ERROR)
            {
                dbg_csol.Output("Error updating emitter\n", err);
            }
        }
    }
}

void Audio_SetEmitterPosition(int id, double x, double y, double z)
{
    if (!g_UseNewAudio || id < 0 || id >= emitters.Length)
        return;

    CEmitter* pEmitter = emitters.Array[id];
    if (pEmitter != NULL)
    {
        pEmitter->mPos.x = (float)x;
        pEmitter->mPos.y = (float)y;
        pEmitter->mPos.z = (float)z;
    }
}

yyVector3 Audio_GetEmitterPosition(int id)
{
    if (g_UseNewAudio && id >= 0 && id < emitters.Length)
    {
        return emitters.Array[id]->mPos;
    }
    yyVector3 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    return zero;
}

void Audio_SetEmitterVelocity(int id, double x, double y, double z)
{
    if (!g_UseNewAudio || id < 0 || id >= emitters.Length)
        return;

    CEmitter* pEmitter = emitters.Array[id];
    if (pEmitter != NULL)
    {
        pEmitter->mVel.x = (float)x;
        pEmitter->mVel.y = (float)y;
        pEmitter->mVel.z = (float)z;
    }
}

yyVector3 Audio_GetEmitterVelocity(int id)
{
    if (g_UseNewAudio && id >= 0 && id < emitters.Length)
    {
        return emitters.Array[id]->mVel;
    }
    yyVector3 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    return zero;
}

// ============================================================================
// Source allocation & sound queries
// ============================================================================

CNoise* Audio_GetSoundSourceToPlay(int soundId, float priority)
{
    if (g_fNoAudio)
        return NULL;

    int numPlaying = playingsounds.Length;
    cAudio_Sound* pSound = Audio_GetSound(soundId);
    bool bIsOgg = pSound->IsOgg();

    if (pSound->m_queuedSound)
    {
        CNoise* pQueued = Audio_GetNoiseFromQueuedSoundID(soundId);
        if (pQueued != NULL)
            return pQueued;
    }

    // Search for an idle / finished playing slot
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);

        // Do not steal a queue sound that still has queued OpenAL buffers
        if (pNoise->mSoundId >= (int)BASE_QUEUE_SOUND_INDEX &&
            pNoise->mSoundId < (int)BASE_STREAM_SOUND_INDEX)
        {
            ALint queued = -1;
            alGetSourcei(g_pAudioSources[pNoise->mSource], AL_BUFFERS_QUEUED, &queued);
            if (queued > 0)
                continue;
        }

        if (!pNoise->mActive)
            return pNoise;

        if (!pNoise->mbOggSound)
        {
            ALint state = 0;
            alGetSourcei(g_pAudioSources[pNoise->mSource], AL_SOURCE_STATE, &state);
            if (state == AL_INITIAL || state == AL_STOPPED)
            {
                Audio_SetNoiseInactive(pNoise);
                return pNoise;
            }
        }
        else if (bIsOgg)
        {
            if (pNoise->mbStopped && pNoise->mTerminated == 0)
            {
                if (pNoise->mEmitter != NULL)
                {
                    pNoise->mEmitter->RemoveNoiseFromEmitter(pNoise);
                    pNoise->mEmitter = NULL;
                }
                return pNoise;
            }
        }
    }

    // Allocate a new CNoise slot if under channel limit
    if (numPlaying < g_MaxNumPlayingSounds)
    {
        CNoise* pNoise = new CNoise();
        pNoise->mSource = numPlaying;
        playingsounds.Insert(numPlaying, pNoise);
        return pNoise;
    }

    // Evict lowest-priority active sound if lower than requested priority
    if (numPlaying > 0)
    {
        CNoise* pVictim = NULL;
        float lowestPriority = priority;
        for (int i = 0; i < numPlaying; ++i)
        {
            CNoise* pNoise = playingsounds.Get(i);
            if (pNoise->mPriority < lowestPriority)
            {
                if (bIsOgg || !pNoise->mbOggSound)
                {
                    lowestPriority = pNoise->mPriority;
                    pVictim = pNoise;
                }
            }
        }

        if (pVictim != NULL)
        {
            Audio_StopSoundNoise(pVictim, true);
            return pVictim;
        }
    }

    return NULL;
}

int Audio_GetSoundType(int soundid)
{
    if (g_fNoAudio)
        return -1;

    cAudio_Sound* pSound = Audio_GetSound(soundid);
    if (pSound == NULL)
        return -1;

    return pSound->m_bStreamed ? 1 : 0;
}

float Audio_GetGainFromSoundID(int soundid)
{
    if (g_fNoAudio)
        return 1.0f;

    cAudio_Sound* pSound = Audio_GetSound(soundid);
    if (pSound != NULL)
        return pSound->m_Gain;

    return 1.0f;
}

bool Audio_SoundIsPaused(int soundid)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return false;

    if (soundid >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(soundid);
        return Audio_NoiseIsPaused(pNoise);
    }

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise != NULL && pNoise->mSoundId == soundid && Audio_NoiseIsPaused(pNoise))
        {
            return true;
        }
    }

    return false;
}

bool Audio_SoundIsPlaying(int soundid)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return false;

    if (soundid >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(soundid);
        return Audio_NoiseIsPlaying(pNoise);
    }

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise != NULL && pNoise->mSoundId == soundid && pNoise->mTerminated == 0)
        {
            if (Audio_NoiseIsPlaying(pNoise))
                return true;
        }
    }

    return false;
}

bool Audio_Exists(int id)
{
    if (g_fNoAudio)
        return false;

    if (id >= (int)BASE_SOUND_INDEX)
    {
        if (Audio_NoiseIsPlaying(Audio_GetNoiseFromID(id)))
            return true;
    }

    if (id >= (int)BASE_STREAM_SOUND_INDEX && id < (int)BASE_SOUND_INDEX)
        return true;

    if (id >= (int)BASE_QUEUE_SOUND_INDEX && id < (int)BASE_STREAM_SOUND_INDEX)
        return true;

    if (id >= 0 && id < items.Length)
        return (items.Array[id] != NULL);

    return false;
}

int Audio_Number()
{
    return names.Length;
}

String Audio_Name(int i)
{
    return names.Array[i];
}

String Audio_GetName(int index)
{
    if (!g_UseNewAudio)
        return "<undefined>";

    int soundId = index;
    if (index >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(index);
        if (pNoise == NULL)
            return "<undefined>";
        soundId = pNoise->mSoundId;
    }

    if (soundId >= 0 && soundId < items.Length)
    {
        return names.Array[soundId];
    }

    return "<undefined>";
}

bool Audio_EmitterExists(int id)
{
    if (g_fNoAudio)
        return false;

    if (id >= 0 && id < emitters.Length)
    {
        CEmitter* pEmitter = emitters.Array[id];
        if (pEmitter != NULL && pEmitter->mActive)
            return true;
    }

    return false;
}

void Audio_ResumeAll()
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise != NULL && pNoise->mActive)
        {
            Audio_ResumeSoundNoise(pNoise);
        }
    }
}

void Audio_PauseAll()
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise != NULL && pNoise->mActive)
        {
            Audio_PauseSoundNoise(pNoise);
        }
    }
}

bool Audio_NoiseIsPlayingOgg(CNoise* pNoise)
{
    if (g_fNoAudio)
        return false;

    cAudio_Sound* pSound = Audio_GetSound(pNoise->mSoundId);
    if (pSound != NULL && pSound->IsOgg())
        return true;

    return false;
}

// ============================================================================
// Playback initiation
// ============================================================================

bool Audio_StartSoundNoise(cAudio_Sound* pSound, CNoise* pNoise)
{
    if (g_fNoAudio)
        return false;

    int sourceIdx = pNoise->mSource;

    if (pSound->m_queuedSound)
    {
        alSourcePlay(g_pAudioSources[sourceIdx]);
    }
    else if (pSound->IsOgg())
    {
        if (pSound->m_bStreamed && pSound->m_pszFilePath == NULL)
        {
            char fullPath[1024];
            LoadSave::_GetBundleFileName(fullPath, 1024, pSound->m_pFilename);
            if (LoadSave::BundleFileExists(fullPath))
            {
                if (pSound->m_pszFilePath != NULL)
                    YYFree(pSound->m_pszFilePath);
                pSound->m_pszFilePath = (char*)YYStrDup(fullPath);
            }
        }

        if (g_OggAudio.Play_Sound(sourceIdx, pSound, pNoise->mLoops, pSound->m_fTrackPos, (int)pNoise->mListenerMask, -1) == -1)
        {
            if (pNoise->mEmitter != NULL)
            {
                pNoise->mEmitter->RemoveNoiseFromEmitter(pNoise);
                pNoise->mEmitter = NULL;
            }
            return false;
        }
    }
    else
    {
        if ((int)pSound->m_HWBuffer <= 0)
        {
            if (pNoise->mEmitter != NULL)
            {
                pNoise->mEmitter->RemoveNoiseFromEmitter(pNoise);
                pNoise->mEmitter = NULL;
            }
            return false;
        }

        ALuint src = g_pAudioSources[sourceIdx];
        alSourcei(src, AL_BUFFER, (ALint)pSound->m_HWBuffer);
        alBufferDebugName(pSound->m_HWBuffer, pSound->m_pFilename);

        ALenum err = alGetError();
        if (err != AL_NO_ERROR)
        {
            dbg_csol.Output("Error setting sample buffer\n", err);
        }

        alSourcei(src, AL_LOOPING, pNoise->mLoops ? AL_TRUE : AL_FALSE);

        if (pSound->m_fTrackPos > 0.0f)
        {
            alSourcef(src, AL_SEC_OFFSET, pSound->m_fTrackPos);
            checkAL("set track position offset failed");
        }

        alcSetListenerMask(pNoise->mListenerMask);
        alSourcePlay(src);
    }

    pNoise->mbStopped  = false;
    pNoise->mbOggSound = pSound->IsOgg();
    pNoise->mActive    = true;
    return true;
}

int Audio_PlaySoundAt(
    int soundid,
    double x, double y, double z,
    double falloff_ref, double falloff_max, double falloff_fac,
    int loops, double priority)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return -1;

    cAudio_Sound* pSound = Audio_GetSound(soundid);
    if (pSound == NULL)
    {
        dbg_csol.Output("Error: no sound exists for soundid %d\n", soundid);
        return 0;
    }

    if (!g_AudioGroups.IsGroupLoaded(pSound->m_GroupId))
    {
        dbg_csol.Output("%s: Audio Group %d is not loaded\n", Audio_GetName(soundid), pSound->m_GroupId);
        return 0;
    }

    CNoise* pNoise = Audio_GetSoundSourceToPlay(soundid, (float)priority);
    if (pNoise == NULL)
        return -1;

    float soundGain = pSound->m_Gain;
    pNoise->mHandle       = (int)(g_NoiseHandleIndex++);
    pNoise->mSoundId      = soundid;
    pNoise->mLoops        = (loops > 0);
    pNoise->mPriority     = (float)priority;
    pNoise->mGain         = 1.0f;
    pNoise->mNumGainSteps = 0;

    int sourceIdx = pNoise->mSource;

    ALenum err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error prior to playing sample\n", err);
    }

    ALuint src = g_pAudioSources[sourceIdx];
    alSourcei(src, AL_SOURCE_RELATIVE, AL_FALSE);
    alSourcef(src, AL_GAIN,  soundGain);
    alSourcef(src, AL_PITCH, pSound->m_Pitch);

    err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error setting sample buffer\n", err);
    }

    alSourcef(src, AL_MAX_DISTANCE, (float)falloff_max);
    alSourcei(src, AL_DISTANCE_MODEL, Audio_GetFallOffModel());

    err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error playing sample\n", err);
    }

    alSourcef(src, AL_REFERENCE_DISTANCE, (float)falloff_ref);
    alSourcef(src, AL_ROLLOFF_FACTOR,     (float)falloff_fac);
    alSource3f(src, AL_POSITION, (float)x, (float)y, (float)z);
    alSource3f(src, AL_VELOCITY, 0.0f, 0.0f, 0.0f);

    err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error updating sample position\n", err);
    }

    Audio_StartSoundNoise(pSound, pNoise);
    return pNoise->mHandle;
}

int Audio_PlaySound(int soundid, double priority, int loops)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return -1;

    cAudio_Sound* pSound = Audio_GetSound(soundid);
    if (pSound == NULL)
    {
        dbg_csol.Output("Error: no sound exists for soundid %d\n", soundid);
        return 0;
    }

    if (!g_AudioGroups.IsGroupLoaded(pSound->m_GroupId))
    {
        dbg_csol.Output("%s: Audio Group %d is not loaded\n", Audio_GetName(soundid), pSound->m_GroupId);
        return -1;
    }

    CNoise* pNoise = Audio_GetSoundSourceToPlay(soundid, (float)priority);
    if (pNoise == NULL)
        return -1;

    if (soundid >= (int)BASE_QUEUE_SOUND_INDEX && soundid < (int)BASE_STREAM_SOUND_INDEX)
    {
        ALint state = AL_INITIAL;
        alGetSourcei(g_pAudioSources[pNoise->mSource], AL_SOURCE_STATE, &state);
        if (state == AL_PLAYING)
            return -1;
    }

    ALenum err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error before playing sample %d\n", err);
    }

    pNoise->mHandle       = (int)(g_NoiseHandleIndex++);
    pNoise->mSoundId      = soundid;
    pNoise->mGain         = 1.0f;
    pNoise->mNumGainSteps = 0;
    pNoise->mListenerMask = g_GlobalListenerMask;
    pNoise->mLoops        = (loops > 0);
    pNoise->mPriority     = (float)priority;

    ALuint src = g_pAudioSources[pNoise->mSource];
    alSourcef(src, AL_MAX_DISTANCE, g_Audio_Max_Distance);
    alSourcef(src, AL_GAIN,  pSound->m_Gain);
    alSourcef(src, AL_PITCH, pSound->m_Pitch);
    alSourcei(src, AL_SOURCE_RELATIVE, AL_TRUE);
    alSource3f(src, AL_POSITION, 0.0f, 0.0f, 0.0f);
    alSource3f(src, AL_VELOCITY, 0.0f, 0.0f, 0.0f);

    Audio_StartSoundNoise(pSound, pNoise);

    err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error playing simple sound %d\n", err);
    }

    return pNoise->mHandle;
}

int Audio_PlaySoundOn(int emitterid, int soundid, int loops, double priority)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return -1;

    ALenum err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error prior to playing sample 2 %d\n", err);
    }

    if (emitterid < 0 || emitterid >= emitters.Length)
        return -1;

    CEmitter* pEmitter = emitters.Array[emitterid];
    if (pEmitter == NULL || !pEmitter->mActive)
    {
        dbg_csol.Output("Audio_PlaySound Attempting to play sound on inactive emitter %d\n", emitterid);
        return -1;
    }

    cAudio_Sound* pSound = Audio_GetSound(soundid);
    if (pSound == NULL)
    {
        dbg_csol.Output("Error: no sound exists for soundid %d\n", soundid);
        return 0;
    }

    if (!g_AudioGroups.IsGroupLoaded(pSound->m_GroupId))
    {
        dbg_csol.Output("%s: Audio Group %d is not loaded\n", Audio_GetName(soundid), pSound->m_GroupId);
        return 0;
    }

    CNoise* pNoise = Audio_GetSoundSourceToPlay(soundid, (float)priority);
    if (pNoise == NULL)
        return -1;

    float soundGain = pSound->m_Gain;
    pNoise->mHandle       = (int)(g_NoiseHandleIndex++);
    pNoise->mSoundId      = soundid;
    pNoise->mLoops        = (loops > 0);
    pNoise->mPriority     = (float)priority;
    pNoise->mGain         = 1.0f;
    pNoise->mNumGainSteps = 0;

    pEmitter->AddNoiseToEmitter(pNoise);

    err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error prior to playing sample %d\n", err);
    }

    ALuint src = g_pAudioSources[pNoise->mSource];
    alSourcei(src, AL_SOURCE_RELATIVE,    AL_FALSE);
    alSourcef(src, AL_MAX_DISTANCE,       pEmitter->mFalloff_max);
    alSourcei(src, AL_DISTANCE_MODEL,     Audio_GetFallOffModel());
    alSourcef(src, AL_GAIN,               soundGain * pEmitter->mGain);
    alSourcef(src, AL_PITCH,              pSound->m_Pitch * pEmitter->mPitch);
    alSourcef(src, AL_REFERENCE_DISTANCE, pEmitter->mFalloff_ref);
    alSourcef(src, AL_ROLLOFF_FACTOR,     pEmitter->mFalloff_fac);
    alSource3f(src, AL_POSITION, pEmitter->mPos.x, pEmitter->mPos.y, pEmitter->mPos.z);
    alSource3f(src, AL_VELOCITY, pEmitter->mVel.x, pEmitter->mVel.y, pEmitter->mVel.z);

    Audio_StartSoundNoise(pSound, pNoise);

    err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("Error playing sample %d\n", err);
    }

    return pNoise->mHandle;
}

// ============================================================================
// Pitch & gain control
// ============================================================================

float Audio_GetSoundPitch(int index)
{
    if (!g_UseNewAudio)
        return 1.0f;

    if (index >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(index);
        if (pNoise != NULL)
            return pNoise->mPitch;
        return 1.0f;
    }

    cAudio_Sound* pSound = Audio_GetSound(index);
    if (pSound != NULL)
        return pSound->m_Pitch;

    return 1.0f;
}

void Audio_SoundPitch(int index, float pitch)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    float clamped = pitch;
    if (clamped < 0.0039f)
        clamped = 0.0039f;
    else if (clamped > 256.0f)
        clamped = 256.0f;

    if (index >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(index);
        if (pNoise != NULL)
        {
            pNoise->mPitch = clamped;
            if (pNoise->mSource >= 0)
            {
                alSourcef(g_pAudioSources[pNoise->mSource], AL_PITCH, clamped);
            }
        }
        return;
    }

    cAudio_Sound* pSound = Audio_GetSound(index);
    if (pSound != NULL)
    {
        pSound->m_Pitch = clamped;
    }

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise->mSoundId == index && pNoise->mActive && pNoise->mTerminated == 0)
        {
            float finalPitch = (pNoise->mEmitter != NULL) ? (pNoise->mEmitter->mPitch * clamped) : clamped;
            alSourcef(g_pAudioSources[pNoise->mSource], AL_PITCH, finalPitch);
        }
    }
}

void setGainForNoiseImmediate(CNoise* pNoise, float _gain)
{
    (void)_gain;

    if (!pNoise->mActive || pNoise->mTerminated != 0 || pNoise->mSource < 0)
        return;

    float gain = Audio_GetGainFromSoundID(pNoise->mSoundId) * pNoise->mGain;
    if (pNoise->mEmitter != NULL)
    {
        gain *= pNoise->mEmitter->mGain;
    }
    alSourcef(g_pAudioSources[pNoise->mSource], AL_GAIN, gain);
}

void setGainForSoundImmediate(int _soundIndex, float _gain)
{
    (void)_gain;

    float soundGain = Audio_GetGainFromSoundID(_soundIndex);
    int numPlaying  = playingsounds.Length;

    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise->mSoundId == _soundIndex && pNoise->mActive && pNoise->mTerminated == 0 && pNoise->mSource >= 0)
        {
            float finalGain = soundGain * pNoise->mGain;
            if (pNoise->mEmitter != NULL)
            {
                finalGain *= pNoise->mEmitter->mGain;
            }
            alSourcef(g_pAudioSources[pNoise->mSource], AL_GAIN, finalGain);
        }
    }
}

void Audio_SetGainForNoise(CNoise* pNoise, float gain, int time)
{
    if (g_fNoAudio)
        return;

    float clamped = fmaxf(0.0f, gain);
    if (time != 0)
    {
        int steps = calcGainSteps(time);
        pNoise->mGainStep     = (clamped - pNoise->mGain) / (float)steps;
        pNoise->mNumGainSteps = steps;
    }
    else if (pNoise->mGain != clamped || pNoise->mNumGainSteps != 0)
    {
        pNoise->mGain         = clamped;
        pNoise->mNumGainSteps = 0;
        setGainForNoiseImmediate(pNoise, clamped);
    }
}

float Audio_GetSoundGain(int index)
{
    if (!g_UseNewAudio)
        return 0.0f;

    if (index >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(index);
        if (pNoise != NULL)
            return pNoise->mGain;
        return 0.0f;
    }

    cAudio_Sound* pSound = Audio_GetSound(index);
    if (pSound != NULL)
        return pSound->m_Gain;

    return 0.0f;
}

void Audio_SoundGain(int index, float gain, int time)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    int steps     = calcGainSteps(time);
    float clamped = fmaxf(0.0f, gain);

    if (index >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(index);
        if (pNoise != NULL)
        {
            Audio_SetGainForNoise(pNoise, clamped, time);
        }
        return;
    }

    cAudio_Sound* pSound = Audio_GetSound(index);
    if (pSound == NULL)
        return;

    if (time != 0)
    {
        pSound->m_volumeStep = (clamped - pSound->m_Gain) / (float)steps;
        pSound->m_numSteps   = steps;
    }
    else if (pSound->m_Gain != clamped || pSound->m_numSteps != 0)
    {
        pSound->m_Gain     = clamped;
        pSound->m_numSteps = 0;
        setGainForSoundImmediate(index, clamped);
    }
}

// ============================================================================
// Distance / falloff model
// ============================================================================

int Audio_GetFallOffModel()
{
    switch (g_falloffmodel)
    {
    case 0: return AL_NONE;
    case 1: return AL_INVERSE_DISTANCE;
    case 2: return AL_INVERSE_DISTANCE_CLAMPED;
    case 3: return AL_LINEAR_DISTANCE;
    case 4: return AL_LINEAR_DISTANCE_CLAMPED;
    case 5: return AL_EXPONENT_DISTANCE;
    case 6: return AL_EXPONENT_DISTANCE_CLAMPED;
    default:
        dbg_csol.Output("Audio falloff is an unknown model\n");
        return -1;
    }
}

void Audio_FalloffSet(int falloffmodel)
{
    if (g_fNoAudio)
        return;

    g_falloffmodel = falloffmodel;
    switch (falloffmodel)
    {
    case 0: alDistanceModel(AL_NONE);                      break;
    case 1: alDistanceModel(AL_INVERSE_DISTANCE);          break;
    case 2: alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);  break;
    case 3: alDistanceModel(AL_LINEAR_DISTANCE);           break;
    case 4: alDistanceModel(AL_LINEAR_DISTANCE_CLAMPED);   break;
    case 5: alDistanceModel(AL_EXPONENT_DISTANCE);         break;
    case 6: alDistanceModel(AL_EXPONENT_DISTANCE_CLAMPED); break;
    default:
        dbg_csol.Output("Attempting to set audio falloff to unknown model\n");
        break;
    }
}

// ============================================================================
// Stop / Pause / Resume control
// ============================================================================

void Audio_StopSoundNoise(CNoise* pNoise, bool bForceStop)
{
    if (g_fNoAudio || pNoise == NULL)
        return;

    if (!pNoise->mActive &&
        (pNoise->mSoundId < (int)BASE_QUEUE_SOUND_INDEX || pNoise->mSoundId >= (int)BASE_STREAM_SOUND_INDEX))
    {
        return;
    }

    if (bForceStop)
    {
        pNoise->mbStopped = true;
        cAudio_Sound* pSound = Audio_GetSound(pNoise->mSoundId);
        if (pSound != NULL && pSound->IsOgg())
        {
            g_OggAudio.Stop_Sound(pNoise->mSource);
            return;
        }

        alSourceStop(g_pAudioSources[pNoise->mSource]);
        ALenum err = alGetError();
        if (err != AL_NO_ERROR)
        {
            dbg_csol.Output("Error stopping sound %d error code %d\n", pNoise->mSoundId, err);
        }

        Audio_SetNoiseInactive(pNoise);
    }
    else if (pNoise->mTerminated == 0)
    {
        pNoise->mTerminated = 1;
        pNoise->mGain       = 0.0f;
        pNoise->mPriority   = -1000000000.0f;
        alSourcef(g_pAudioSources[pNoise->mSource], AL_GAIN, 0.0f);
    }
}

void Audio_StopSound(int soundid)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    if (soundid >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(soundid);
        if (pNoise != NULL)
        {
            pNoise->mTerminated = 1;
            pNoise->mGain       = 0.0f;
            pNoise->mPriority   = -1000000000.0f;
            alSourcef(g_pAudioSources[pNoise->mSource], AL_GAIN, 0.0f);
        }
        return;
    }

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise != NULL && pNoise->mSoundId == soundid && !pNoise->mbStopped)
        {
            Audio_StopSoundNoise(pNoise, false);
        }
    }
}

void Audio_PauseSoundNoise(CNoise* pNoise)
{
    if (g_fNoAudio || pNoise == NULL || !pNoise->mActive)
        return;

    cAudio_Sound* pSound = Audio_GetSound(pNoise->mSoundId);
    if (pSound == NULL)
        return;

    if (pSound->IsOgg())
    {
        g_OggAudio.Pause_Sound(pNoise->mSource);
        return;
    }

    ALint state = 0;
    alGetSourcei(g_pAudioSources[pNoise->mSource], AL_SOURCE_STATE, &state);
    if (state == AL_PLAYING)
    {
        alSourcePause(g_pAudioSources[pNoise->mSource]);
        ALenum err = alGetError();
        if (err != AL_NO_ERROR)
        {
            dbg_csol.Output("Error pausing sound %d error code %d\n", pNoise->mSoundId, err);
        }
    }
}

void Audio_ResumeSoundNoise(CNoise* pNoise)
{
    if (g_fNoAudio || pNoise == NULL || !pNoise->mActive)
        return;

    cAudio_Sound* pSound = Audio_GetSound(pNoise->mSoundId);
    if (pSound == NULL)
        return;

    if (pSound->IsOgg())
    {
        g_OggAudio.Resume_Sound(pNoise->mSource);
        return;
    }

    ALint state = 0;
    alGetSourcei(g_pAudioSources[pNoise->mSource], AL_SOURCE_STATE, &state);
    if (state == AL_PAUSED)
    {
        alcSetListenerMask(pNoise->mListenerMask);
        alSourcePlay(g_pAudioSources[pNoise->mSource]);
        ALenum err = alGetError();
        if (err != AL_NO_ERROR)
        {
            dbg_csol.Output("Error resuming sound %d error code %d\n", pNoise->mSoundId, err);
        }
    }
}

void Audio_ResumeSound(int soundid)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    if (soundid >= (int)BASE_SOUND_INDEX)
    {
        Audio_ResumeSoundNoise(Audio_GetNoiseFromID(soundid));
        return;
    }

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise != NULL && pNoise->mSoundId == soundid)
        {
            Audio_ResumeSoundNoise(pNoise);
        }
    }
}

void Audio_PauseSound(int soundid)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    if (soundid >= (int)BASE_SOUND_INDEX)
    {
        Audio_PauseSoundNoise(Audio_GetNoiseFromID(soundid));
        return;
    }

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise != NULL && pNoise->mSoundId == soundid)
        {
            Audio_PauseSoundNoise(pNoise);
        }
    }
}

// ============================================================================
// Emitter gain / pitch & master gain
// ============================================================================

void Audio_SetEmitterGain(int emitterid, double gain)
{
    if (g_fNoAudio || !g_UseNewAudio || gain < 0.0)
        return;

    if (emitterid >= 0 && emitterid < emitters.Length)
    {
        emitters.Array[emitterid]->mGain = (float)gain;
    }
}

float Audio_GetEmitterGain(int emitterid)
{
    if (!g_fNoAudio && g_UseNewAudio && emitterid >= 0 && emitterid < emitters.Length)
    {
        return emitters.Array[emitterid]->mGain;
    }
    return 0.0f;
}

void Audio_SetMasterGain(int listenerId, double gain)
{
    if (!g_UseNewAudio || g_fNoAudio || listenerId != 0)
        return;

    float g = (gain >= 0.0) ? (float)gain : 0.0f;
    g_pAudioListener->SetGain(g);
}

float Audio_GetMasterGain(int listenerId)
{
    if (listenerId != 0 || g_pAudioListener == NULL)
        return 0.0f;

    return g_pAudioListener->GetGain();
}

void Audio_SetEmitterPitch(int emitterid, double pitch)
{
    if (g_fNoAudio || !g_UseNewAudio || pitch < 0.0)
        return;

    if (emitterid < 0 || emitterid >= emitters.Length)
        return;

    CEmitter* pEmitter = emitters.Array[emitterid];
    pEmitter->mPitch = (float)pitch;

    int numAttached = pEmitter->attachedsounds.Length;
    for (int i = 0; i < numAttached; ++i)
    {
        CNoise* pNoise = pEmitter->attachedsounds.Get(i);
        if (pNoise != NULL && pNoise->mActive && pNoise->mTerminated == 0 && pNoise->mSource >= 0)
        {
            if (Audio_GetSound(pNoise->mSoundId) != NULL)
            {
                alSourcef(g_pAudioSources[pNoise->mSource], AL_PITCH, (float)((double)pEmitter->mPitch * pitch));
            }
        }
    }
}

float Audio_GetEmitterPitch(int emitterid)
{
    if (!g_fNoAudio && g_UseNewAudio && emitterid >= 0 && emitterid < emitters.Length)
    {
        return emitters.Array[emitterid]->mPitch;
    }
    return 1.0f;
}

// ============================================================================
// Listener masks & info
// ============================================================================

uint32 Audio_SoundGetListenerMask(int _soundid)
{
    if (!g_fNoAudio && g_UseNewAudio && _soundid >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(_soundid);
        if (pNoise != NULL)
            return pNoise->mListenerMask;
    }
    return 1;
}

void Audio_SoundSetListenerMask(int _soundid, uint32 _mask)
{
    if (!g_fNoAudio && g_UseNewAudio && _soundid >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(_soundid);
        if (pNoise != NULL)
        {
            pNoise->mListenerMask = _mask;
            alSourceSetListenerMask(g_pAudioSources[pNoise->mSource], _mask);
        }
    }
}

uint32 Audio_EmitterGetListenerMask(int _emitterid)
{
    if (!g_fNoAudio && g_UseNewAudio && _emitterid >= 0 && _emitterid < emitters.Length)
    {
        return emitters.Array[_emitterid]->mListenerMask;
    }
    return 1;
}

void Audio_EmitterSetListenerMask(int _emitterid, uint32 _mask)
{
    if (!g_fNoAudio && g_UseNewAudio && _emitterid >= 0 && _emitterid < emitters.Length)
    {
        emitters.Array[_emitterid]->mListenerMask = _mask;
    }
}

uint32 Audio_GetListenerMask()
{
    return g_GlobalListenerMask;
}

void Audio_SetListenerMask(uint32 _mask)
{
    g_GlobalListenerMask = _mask;
}

int Audio_GetListenerInfo(int _listenerid)
{
    if (_listenerid != 0)
        return -1;

    return CreateDsMap(
        3,
        "name",  0.0, g_ListenerInfo[0],
        "mask",  1.0, NULL,
        "index", 0.0, NULL);
}

int Audio_GetListenerCount()
{
    return 1;
}

// ============================================================================
// Sound length & track position
// ============================================================================

float Audio_SoundLength(int soundid)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return -1.0f;

    int assetId = soundid;
    if (soundid >= (int)BASE_SOUND_INDEX)
    {
        CNoise* pNoise = Audio_GetNoiseFromID(soundid);
        if (pNoise == NULL)
            return -1.0f;
        assetId = pNoise->mSoundId;
    }

    cAudio_Sound* pSound = Audio_GetSound(assetId);
    if (pSound == NULL)
        return -1.0f;

    if (pSound->m_fLengthInSeconds >= 0.0f)
        return pSound->m_fLengthInSeconds;

    if (pSound->IsOgg())
    {
        g_OggAudio.CalcSoundInfo(pSound);
        return pSound->m_fLengthInSeconds;
    }

    ALuint buf = pSound->m_HWBuffer;
    if ((int)buf <= 0)
        return pSound->m_fLengthInSeconds;

    ALint sizeInBytes = 0;
    ALint bits        = 0;
    ALint channels    = 0;
    ALint freq        = 0;
    alGetBufferi(buf, AL_SIZE,      &sizeInBytes);
    alGetBufferi(buf, AL_BITS,      &bits);
    alGetBufferi(buf, AL_CHANNELS,  &channels);
    alGetBufferi(buf, AL_FREQUENCY, &freq);

    if (alGetError() != AL_NO_ERROR)
        return -1.0f;

    uint32 lengthInSamples = (uint32)sizeInBytes / (uint32)channels / (uint32)(bits / 8);
    pSound->m_fLengthInSeconds = (float)lengthInSamples / (float)freq;
    return pSound->m_fLengthInSeconds;
}

void Audio_SetTrackPos(int soundid, float time)
{
    float seekTime = (time > 0.0f) ? time : 0.0f;

    if (soundid < (int)BASE_SOUND_INDEX)
    {
        if (soundid >= (int)BASE_QUEUE_SOUND_INDEX && soundid < (int)BASE_STREAM_SOUND_INDEX)
        {
            dbg_csol.Output("Error: audio_sound_set_track_position not supported on sound queues.\n");
            return;
        }

        cAudio_Sound* pSound = Audio_GetSound(soundid);
        if (pSound != NULL)
        {
            float len = Audio_SoundLength(soundid);
            if (seekTime >= 0.0f && seekTime < len)
            {
                pSound->m_fTrackPos = seekTime;
            }
        }
        return;
    }

    CNoise* pNoise = Audio_GetNoiseFromID(soundid);
    if (pNoise == NULL)
        return;

    cAudio_Sound* pSound = Audio_GetSound(pNoise->mSoundId);
    if (pSound->IsOgg())
    {
        g_OggAudio.Seek_Sound(pNoise->mSource, seekTime);
        return;
    }

    if (Audio_NoiseIsPlaying(pNoise))
    {
        alSourcef(g_pAudioSources[pNoise->mSource], AL_SEC_OFFSET, seekTime);
        checkAL("Set track position failed");
    }
}

float Audio_GetTrackPos(int soundid)
{
    CNoise* pNoise = NULL;

    if (soundid < (int)BASE_SOUND_INDEX)
    {
        if (soundid >= (int)BASE_QUEUE_SOUND_INDEX && soundid < (int)BASE_STREAM_SOUND_INDEX)
        {
            pNoise = Audio_GetNoiseFromQueuedSoundID(soundid);
        }
        else
        {
            cAudio_Sound* pSound = Audio_GetSound(soundid);
            if (pSound != NULL)
                return pSound->m_fTrackPos;
            return 0.0f;
        }
    }
    else
    {
        pNoise = Audio_GetNoiseFromID(soundid);
    }

    if (pNoise == NULL)
        return 0.0f;

    cAudio_Sound* pSound = Audio_GetSound(pNoise->mSoundId);
    if (pSound == NULL)
        return 0.0f;

    ALuint src = g_pAudioSources[pNoise->mSource];

    if (!pSound->IsOgg())
    {
        float pos = 0.0f;
        alGetSourcef(src, AL_SEC_OFFSET, &pos);
        return pos;
    }

    if (pNoise->mbStopped)
        return 0.0f;

    if (pSound->m_Rate <= 0)
    {
        g_OggAudio.CalcSoundInfo(pSound);
    }

    ALint sampleOffset = 0;
    alGetSourcei(src, AL_SAMPLE_OFFSET, &sampleOffset);
    checkAL("Audio_GetTrackPos");

    SOggChannel* pOC = g_OggAudio.GetOggChannel(pNoise->mSource, pNoise->m_SyncGroupId);
    if (pOC == NULL || pSound->m_Rate <= 0)
        return 0.0f;

    ALint processed = 0;
    alGetSourcei(pOC->mSource, AL_BUFFERS_PROCESSED, &processed);

    int totalQueued    = pOC->mQueueCount + processed;
    int samplesPerBuf  = (int)(0x4000 / (2 * pSound->m_Channels));
    int totalSamples   = totalQueued * samplesPerBuf + sampleOffset;

    float pos = (float)totalSamples / (float)pSound->m_Rate;
    pos += pOC->mfSeekRequestTime;

    if (pos > pSound->m_fLengthInSeconds)
    {
        if (pNoise->mLoops)
            pos = fmodf(pos, pSound->m_fLengthInSeconds);
        else
            pos = pSound->m_fLengthInSeconds;
    }

    return pos;
}

// ============================================================================
// Bulk stop, audio groups, and legacy music pause/resume
// ============================================================================

void Audio_StopAll(bool bForceStop)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        Audio_StopSoundNoise(playingsounds.Get(i), bForceStop);
    }
}

void Audio_StopAllGroup(int _groupId)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise != NULL && pNoise->mActive)
        {
            cAudio_Sound* pSound = Audio_GetSound(pNoise->mSoundId);
            if (pSound != NULL && pSound->m_GroupId == _groupId)
            {
                Audio_StopSoundNoise(pNoise, false);
            }
        }
    }
}

bool Audio_AllGroupSoundsStopped(int _groupId)
{
    for (int i = 0; i < playingsounds.Length; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise != NULL && pNoise->mActive)
        {
            cAudio_Sound* pSound = Audio_GetSound(pNoise->mSoundId);
            if (pSound != NULL && pSound->m_GroupId == _groupId)
                return false;
        }
    }
    return true;
}

void Audio_SetGainGroup(int _groupId, float gain, int timeMs)
{
    int numItems = items.Length;
    for (int i = 0; i < numItems; ++i)
    {
        cAudio_Sound* pSound = Audio_GetSound(i);
        if (pSound != NULL && pSound->m_GroupId == _groupId)
        {
            Audio_SoundGain(i, gain, timeMs);
        }
    }
}

void Audio_PauseMusic()
{
    if (!g_fNoAudio && !g_UseNewAudio && g_pSoundHardware != NULL)
    {
        g_pSoundHardware->PauseMusic();
    }
}

void Audio_ResumeMusic()
{
    if (!g_fNoAudio && !g_UseNewAudio && g_pSoundHardware != NULL)
    {
        g_pSoundHardware->ResumeMusic();
    }
}

// ============================================================================
// WAD loading, preparation, lookup, and suspend/unsuspend
// ============================================================================

bool AudioGroup_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;
    (void)_pBase;

    init_csol.Output("AudioGroup_Load()\n");

    uint32 count = *(uint32*)_pChunk;
    if (count != 0)
    {
        g_AudioGroups.CreateGroups((int)count);
        for (uint32 i = 0; i < count; ++i)
        {
            uint32 grpOffset = *(uint32*)(&_pChunk[4 * i + 4]);
            YYAudioGroup* pGrp = (YYAudioGroup*)(g_pWADBaseAddress + grpOffset);
            const char* pName = (pGrp->pName != 0)
                ? (const char*)(g_pWADBaseAddress + pGrp->pName)
                : NULL;
            CAudioGroup* pAudioGrp = g_AudioGroups.GetGroup((int)i);
            pAudioGrp->SetName(pName);
        }
    }

    return true;
}

bool Audio_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase)
{
    (void)_sz;

    init_csol.Output("Audio_Load()\n");

    uint32 count = *(uint32*)_pChunk;
    items.setLength((int)count);
    names.setLength((int)count);

    for (uint32 i = 0; i < count; ++i)
    {
        uint32 offset = *(uint32*)(&_pChunk[4 * i + 4]);
        cAudio_Sound* pSound = NULL;
        char* pNameCopy      = NULL;

        if (offset != 0)
        {
            YYSound* pYYSound = (YYSound*)(g_pWADBaseAddress + offset);
            if (pYYSound != NULL)
            {
                pSound = new cAudio_Sound();
                pSound->LoadFromChunk(pYYSound, _pBase);

                const char* pName = (pYYSound->pName != 0)
                    ? (const char*)(g_pWADBaseAddress + pYYSound->pName)
                    : NULL;
                size_t len = strlen(pName);
                pNameCopy = (char*)MemoryManager::Alloc(len + 1, "Files/Sound/Audio_Main.cpp", 2944, true);
                strcpy(pNameCopy, pName);
            }
        }

        items.Array[i] = pSound;
        if (names.Array[i] != NULL)
        {
            MemoryManager::Free(names.Array[i]);
        }
        names.Array[i] = pNameCopy;
    }

    return true;
}

void Audio_Prepare()
{
    if (g_fNoAudio || !g_UseNewAudio)
        return;

    g_AudioGroups.InitSoundLists(items);

    int numItems = items.Length;
    for (int i = 0; i < numItems; ++i)
    {
        cAudio_Sound* pSound = items.Get(i);
        if (pSound != NULL)
        {
            pSound->Prepare(kAudioGroupDefault);
        }
    }
}

void Audio_PrepareGroup(int _groupId)
{
    int numItems = items.Length;
    CAudioGroup* pGroup = g_AudioGroups.GetGroup(_groupId);

    for (int i = 0; i < numItems; ++i)
    {
        cAudio_Sound* pSound = items.Get(i);
        if (pSound != NULL && pSound->m_GroupId == _groupId)
        {
            pSound->Prepare(_groupId);
            if (pGroup != NULL)
            {
                pGroup->IncLoadCount();
            }
        }
    }
}

bool Audio_WAVs(uint8* _pChunk, uint32 _sz, uint8* _pBase, int _groupId)
{
    (void)_sz;

    init_csol.Output("Audio_WAVs()\n");

    for (int i = 0; i < items.Length; ++i)
    {
        cAudio_Sound* pSound = items.Array[i];
        if (g_AudioGroups.m_groupCount <= 0)
        {
            pSound->m_GroupId = 0;
        }
        if (pSound != NULL && pSound->m_GroupId == _groupId)
        {
            uint32 offset = *(uint32*)(&_pChunk[4 * pSound->m_WAVindex + 4]);
            pSound->m_pBuffer = (offset != 0) ? (void*)(_pBase + offset) : NULL;
        }
    }

    return true;
}

int Audio_Find(const char* _name)
{
    int found = -1;
    for (int i = 0; i < names.Length; ++i)
    {
        if (names.Array[i] != NULL && strcmp(names.Array[i], _name) == 0)
        {
            found = i;
        }
    }
    return found;
}

void Audio_Suspend()
{
    dbg_csol.Output("Suspending Audio...\n");
    g_bAudioInterupt = true;
    g_OggAudio.Suspend();
    dbg_csol.Output("Audio Suspended\n");
}

void Audio_Unsuspend()
{
    if (g_bAudioInterupt)
    {
        g_bAudioInterupt = false;
        g_OggAudio.Unsuspend();
    }
}

// ============================================================================
// Buffer sounds
// ============================================================================

int Audio_CreateBufferSound(int _bufferId, int _format, int _rate, int _offset, int _length, int _channels)
{
    if (_format != eBuffer_U8 && _format != eBuffer_S16)
    {
        Error_Show("audio_create_buffer_sound: unsupported format (use buffer_u8,buffer_s16)", false);
        return -1;
    }

    IBuffer* pBuf = GetIBuffer(_bufferId);
    if (pBuf == NULL)
    {
        dbg_csol.Output("audio_create_buffer_sound: Invalid buffer id: %d\n", _bufferId);
        return -1;
    }

    int usedSize = pBuf->m_UsedSize;
    if (usedSize == 0)
    {
        dbg_csol.Output("audio_create_buffer_sound: not queueing data, buffer %d is empty\n", _bufferId);
        return -1;
    }

    int rate = _rate;
    if (rate < 1000)
        rate = 1000;
    if (rate > 48000)
        rate = 48000;

    if ((uint32)_channels >= 3u)
    {
        Error_Show("audio_create_buffer_sound: channels should be audio_mono, audio_stereo, or audio_3d", false);
        return -1;
    }

    int offset = (_offset >= 0) ? _offset : 0;
    if (offset + _length > usedSize)
    {
        dbg_csol.Output("audio_create_buffer_sound: not enough data in buffer to create sound with offset %d length %d", offset, _length);
        return -1;
    }

    int dataLen = (_length != 0) ? _length : (usedSize - offset);

    int slot = -1;
    for (int i = 0; i < mBufferSounds.Length; ++i)
    {
        if (mBufferSounds.Array[i] == NULL)
        {
            slot = i;
            break;
        }
    }

    cAudio_Sound* pSound = new cAudio_Sound();
    if (slot == -1)
    {
        slot = mBufferSounds.Length;
        mBufferSounds.setLength(slot + 16);
    }
    mBufferSounds.Array[slot] = pSound;

    ALuint alBuf = 0;
    alGenBuffers(1, &alBuf);
    checkAL("Audio_CreateBufferSound(1)");

    ALenum alFormat;
    if (_channels == 1)
    {
        alFormat = (_format == eBuffer_U8) ? AL_FORMAT_STEREO8 : AL_FORMAT_STEREO16;
    }
    else
    {
        alFormat = (_format == eBuffer_U8) ? AL_FORMAT_MONO8 : AL_FORMAT_MONO16;
    }

    alBufferData(alBuf, alFormat, pBuf->m_pMemory + offset, dataLen, rate);
    checkAL("Audio_CreateBufferSound(2)");

    pSound->m_HWBuffer = alBuf;
    pSound->m_Channels = (_channels == 1) ? 2 : 1;

    float lenSec = (float)usedSize / (float)rate;
    if (alFormat == AL_FORMAT_MONO16)
    {
        lenSec *= 0.5f;
    }
    pSound->m_fLengthInSeconds    = lenSec;
    pSound->m_refCountBufferIndex = _bufferId;
    ++pBuf->m_RefCount;

    return (int)BASE_BUFFER_SOUND_INDEX + slot;
}

int Audio_FreeBufferSound(int _bufferSndId)
{
    int idx = _bufferSndId - (int)BASE_BUFFER_SOUND_INDEX;
    if (idx < 0 || idx >= mBufferSounds.Length)
        return 0;

    cAudio_Sound* pSound = mBufferSounds.Array[idx];
    if (pSound == NULL)
        return 0;

    int numPlaying = playingsounds.Length;
    for (int i = 0; i < numPlaying; ++i)
    {
        CNoise* pNoise = playingsounds.Get(i);
        if (pNoise->mSoundId == _bufferSndId)
        {
            Audio_StopSoundNoise(pNoise, true);
        }
    }

    IBuffer* pBuf = GetIBuffer(pSound->m_refCountBufferIndex);
    if (pBuf != NULL)
    {
        --pBuf->m_RefCount;
    }

    delete pSound;
    mBufferSounds.Array[idx] = NULL;
    return 1;
}

// ============================================================================
// Audio capture / recording
// ============================================================================

SRecordingInfo* GetRecorder(int num)
{
    if (num >= 0 && num < g_recorders.Length)
        return g_recorders.Array[num];
    return NULL;
}

SRecordingInfo* GetRecorderFromDevice(int device_num)
{
    if (device_num < g_recordingDevices.Length)
    {
        SRecordingDevice* pDev = g_recordingDevices.Array[device_num];
        if (pDev != NULL)
        {
            for (int i = 0; i < g_recorders.Length; ++i)
            {
                SRecordingInfo* pRec = g_recorders.Array[i];
                if (pRec != NULL && strcmp(pDev->m_name, pRec->mName) == 0)
                    return pRec;
            }
        }
    }
    return NULL;
}

void deviceListAdd(const char* device)
{
    SRecordingDevice* pDev = new SRecordingDevice();
    pDev->m_name = NULL;

    size_t len = strlen(device);
    char* pCopy = (char*)MemoryManager::Alloc(len + 1, "Files/Sound/Audio_Main.cpp", 3396, true);
    if (pCopy != NULL)
    {
        g_recordingDevices.setLength(g_recordingDevices.Length + 1);
        g_recordingDevices.Array[g_recordingDevices.Length - 1] = pDev;
        strcpy(pCopy, device);
        pDev->m_name = pCopy;
    }
    else
    {
        delete pDev;
    }
}

void deviceListClear()
{
    g_recordingDevices.setLength(0);
}

int enumerateCaptureDevices()
{
    deviceListClear();

    const char* pDevList = alcGetString(NULL, ALC_CAPTURE_DEVICE_SPECIFIER);
    int count = 0;
    if (pDevList != NULL)
    {
        while (*pDevList != '\0')
        {
            deviceListAdd(pDevList);
            pDevList += strlen(pDevList) + 1;
            ++count;
        }
    }
    return count;
}

int Audio_GetRecorderCount()
{
    return enumerateCaptureDevices();
}

int Audio_GetRecorderInfo(int recorder_num)
{
    if (recorder_num < 0 || recorder_num > g_recordingDevices.Length)
    {
        dbg_csol.Output("audio_get_recorder_info: device %d not available\n", recorder_num);
        return -1;
    }

    SRecordingDevice* pDev = g_recordingDevices.Get(recorder_num);
    if (pDev == NULL)
    {
        dbg_csol.Output("audio_get_recorder_info: device %d no longer attached\n", recorder_num);
        return -1;
    }

    return CreateDsMap(
        5,
        "name",        0.0,                 pDev->m_name,
        "index",       (double)recorder_num, NULL,
        "data_format", (double)eBuffer_S16,  NULL,
        "sample_rate", 16000.0,              NULL,
        "channels",    0.0,                  NULL);
}

int Audio_StartRecording(int device_num)
{
    if (device_num < 0 || device_num > g_recordingDevices.Length)
    {
        dbg_csol.Output("audio_start_recording: device %d out of range\n", device_num);
        return -1;
    }

    SRecordingDevice* pDev = g_recordingDevices.Get(device_num);
    if (pDev == NULL)
    {
        dbg_csol.Output("audio_start_recording: device %d not available\n", device_num);
        return -1;
    }

    SRecordingInfo* pRec = NULL;
    for (int i = 0; i < g_recorders.Length; ++i)
    {
        SRecordingInfo* pExisting = g_recorders.Array[i];
        if (pExisting != NULL && strcmp(pDev->m_name, pExisting->mName) == 0)
        {
            pRec = pExisting;
            break;
        }
    }

    if (pRec != NULL)
    {
        if (pRec->mbRecording)
        {
            dbg_csol.Output("audio_start_recording: device %d already recording\n", device_num);
            return -1;
        }
    }
    else
    {
        int slot = -1;
        for (int i = 0; i < g_recorders.Length; ++i)
        {
            if (g_recorders.Array[i] == NULL)
            {
                slot = i;
                break;
            }
        }

        pRec = new SRecordingInfo();
        pRec->mSampleRate = 0;
        pRec->mFormat     = 0;
        pRec->mName       = NULL;
        pRec->mbRecording = false;
        pRec->mpDevice    = NULL;

        if (slot == -1)
        {
            g_recorders.setLength(g_recorders.Length + 1);
            slot = g_recorders.Length - 1;
        }
        g_recorders.Array[slot] = pRec;

        pRec->mpDevice = alcCaptureOpenDevice(pDev->m_name, 16000, AL_FORMAT_MONO16, 32000);
        checkAL("alcCaptureOpenDevice");

        if (pRec->mpDevice == NULL)
        {
            g_recorders.Array[slot] = NULL;
            dbg_csol.Output("audio_start_recording : Unable to open recording device '%s'\n", pDev->m_name);
            return -1;
        }

        pRec->mSampleRate = 16000;
        pRec->mFormat     = AL_FORMAT_MONO16;
        pRec->mName       = (char*)YYStrDup(pDev->m_name);
    }

    alcCaptureStart(pRec->mpDevice);
    checkAL("alcCaptureStart");
    pRec->mbRecording = true;

    for (int i = 0; i < g_recorders.Length; ++i)
    {
        if (g_recorders.Array[i] == pRec)
            return i;
    }

    dbg_csol.Output("audio_start_recording: error finding recording device\n");
    return -1;
}

int Audio_StopRecording(int recorder_num)
{
    SRecordingInfo* pRec = GetRecorder(recorder_num);
    if (pRec == NULL || !pRec->mbRecording)
    {
        dbg_csol.Output("audio_stop_recording : recorder %d is not currently recording\n", recorder_num);
        return -1;
    }

    alcCaptureStop(pRec->mpDevice);
    alcCaptureCloseDevice(pRec->mpDevice);
    MemoryManager::Free(pRec->mName);
    delete pRec;
    g_recorders.Array[recorder_num] = NULL;
    return 0;
}

// ============================================================================
// Play queues
// ============================================================================

int Audio_CreatePlayQueue(int format, int sample_rate, int channels)
{
    if ((uint32)channels >= 3u)
    {
        Error_Show("audio_create_play_queue: channels should be audio_mono, audio_stereo, or audio_3d", false);
        return -1;
    }

    int rate = sample_rate;
    if (rate < 1000)
        rate = 1000;
    if (rate > 48000)
        rate = 48000;

    if (format != eBuffer_U8 && format != eBuffer_S16)
    {
        Error_Show("audio_create_play_queue: unsupported format (use buffer_u8,buffer_s16)", false);
        return -1;
    }

    int slot = -1;
    for (int i = 0; i < mQueueSounds.Length; ++i)
    {
        if (mQueueSounds.Array[i] == NULL)
        {
            slot = i;
            break;
        }
    }

    cAudio_Sound* pSound = new cAudio_Sound();
    if (slot == -1)
    {
        slot = mQueueSounds.Length;
        mQueueSounds.setLength(slot + 1);
    }
    mQueueSounds.Array[slot] = pSound;

    int queueId = (int)BASE_QUEUE_SOUND_INDEX + slot;
    pSound->m_HWBuffer         = (uint32)-1;
    pSound->m_Channels         = 1;
    pSound->m_fLengthInSeconds = 0.0f;
    pSound->m_Rate             = rate;
    pSound->m_queueFormat      = format;
    pSound->m_queueChannels    = channels;
    pSound->m_queueNoise       = NULL;
    pSound->m_queuedSound      = true;

    dbg_csol.Output("create queue %d\n", queueId);
    return queueId;
}

int Audio_FreePlayQueue(int queue_id)
{
    int idx = queue_id - (int)BASE_QUEUE_SOUND_INDEX;
    if (idx < 0 || idx >= mQueueSounds.Length)
        return 0;

    cAudio_Sound* pSound = mQueueSounds.Array[idx];
    if (pSound == NULL)
        return 0;

    CNoise* pNoise = pSound->m_queueNoise;
    if (pNoise != NULL)
    {
        ALuint src = g_pAudioSources[pNoise->mSource];
        alSourcePlay(src);
        alSourceStop(src);

        ALint processed = -1;
        alGetSourcei(src, AL_BUFFERS_PROCESSED, &processed);

        for (int i = 0; i < processed; ++i)
        {
            ALuint unqueuedBuf = 0;
            alSourceUnqueueBuffers(g_pAudioSources[pNoise->mSource], 1, &unqueuedBuf);

            double refBufId = -1.0;
            for (int j = 0; j < mBufferSounds.Length; ++j)
            {
                cAudio_Sound* pBufSound = Audio_GetSound((int)BASE_BUFFER_SOUND_INDEX + j);
                if (pBufSound != NULL && pBufSound->m_HWBuffer == unqueuedBuf)
                {
                    refBufId = (double)pBufSound->m_refCountBufferIndex;
                    Audio_FreeBufferSound((int)BASE_BUFFER_SOUND_INDEX + j);
                    break;
                }
            }

            if (pNoise->mSoundId >= (int)BASE_QUEUE_SOUND_INDEX &&
                pNoise->mSoundId < (int)BASE_STREAM_SOUND_INDEX)
            {
                int dsMap = CreateDsMap(
                    3,
                    "queue_id",       (double)idx, NULL,
                    "buffer_id",      refBufId,    NULL,
                    "queue_shutdown", 1.0,         NULL);
                CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_AUDIO_PLAYBACK);
            }
        }

        Audio_StopSoundNoise(pNoise, true);
    }

    delete pSound;
    mQueueSounds.Array[idx] = NULL;
    return 1;
}

int Audio_QueueBufferSound(int queue_id, int buffer_id, int offset, int len)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return -1;

    int idx = queue_id - (int)BASE_QUEUE_SOUND_INDEX;
    if (idx < 0 || idx >= mQueueSounds.Length || mQueueSounds.Array[idx] == NULL)
    {
        dbg_csol.Output("audio_queue_buffer_sound : Invalid queue id: %d\n", queue_id);
        return -1;
    }

    cAudio_Sound* pQueueSound = mQueueSounds.Array[idx];
    int bufSoundId = Audio_CreateBufferSound(
        buffer_id,
        pQueueSound->m_queueFormat,
        pQueueSound->m_Rate,
        offset,
        len,
        pQueueSound->m_queueChannels);

    cAudio_Sound* pBufSound = Audio_GetSound(bufSoundId);
    if (pBufSound == NULL)
    {
        dbg_csol.Output("audio_queue_buffer_sound : Invalid buffer sound id: %d\n", bufSoundId);
        return -1;
    }

    CNoise* pNoise = pQueueSound->m_queueNoise;
    if (pNoise == NULL)
    {
        pNoise = Audio_GetSoundSourceToPlay(queue_id, 10.0f);
        pNoise->mHandle       = (int)(g_NoiseHandleIndex++);
        pNoise->mSoundId      = queue_id;
        pNoise->mGain         = 1.0f;
        pNoise->mNumGainSteps = 0;
        pNoise->mListenerMask = g_GlobalListenerMask;
        pNoise->mLoops        = false;
        pNoise->mPriority     = 10.0f;

        ALuint src = g_pAudioSources[pNoise->mSource];
        alSourcef(src, AL_MAX_DISTANCE,   g_Audio_Max_Distance);
        alSourcef(src, AL_GAIN,           pQueueSound->m_Gain);
        alSourcef(src, AL_PITCH,          pQueueSound->m_Pitch);
        alSourcei(src, AL_SOURCE_RELATIVE, AL_TRUE);
        alSource3f(src, AL_POSITION, 0.0f, 0.0f, 0.0f);
        alSource3f(src, AL_VELOCITY, 0.0f, 0.0f, 0.0f);
        alSourcei(src, AL_DISTANCE_MODEL, AL_NONE);

        pQueueSound->m_queueNoise = pNoise;
    }

    ALuint buf = pBufSound->m_HWBuffer;
    if (buf != 0)
    {
        ALuint src = g_pAudioSources[pNoise->mSource];
        alSourceQueueBuffers(src, 1, &buf);
        ALenum err = alGetError();
        if (err != AL_NO_ERROR)
        {
            dbg_csol.Output("audio_queue_buffer_sound : OpenAL Error queueing buffer\n", err);
        }
        alSourcei(src, AL_LOOPING, AL_FALSE);
    }

    ALenum err = alGetError();
    if (err != AL_NO_ERROR)
    {
        dbg_csol.Output("audio_queue_buffer_sound : OpenAL Error playing queued sound\n", err);
    }

    return pNoise->mHandle;
}

// ============================================================================
// Sync groups & debug overlays
// ============================================================================

int Audio_CreateSyncGroup(bool looping)
{
    int syncId = g_OggAudio.Create_SyncThread(looping);
    checkAL("Audio_CreateSyncGroup");
    return syncId;
}

void Audio_DestroySyncGroup(int sync_group_id)
{
    g_OggAudio.Delete_SyncThread(sync_group_id);
}

void Audio_StartSyncGroup(int sync_group_id)
{
    g_OggAudio.StartSyncGroup(sync_group_id);
}

void Audio_StopSyncGroup(int sync_group_id)
{
    g_OggAudio.StopSyncGroup(sync_group_id);
}

int Audio_PlayInSyncGroup(int sync_group_id, int soundid)
{
    if (g_fNoAudio || !g_UseNewAudio)
        return -1;

    cAudio_Sound* pSound = Audio_GetSound(soundid);
    if (pSound == NULL)
    {
        dbg_csol.Output("Error: no sound exists for soundid %d\n", soundid);
        return -1;
    }

    if (!pSound->IsOgg())
    {
        dbg_csol.Output("Error: cannot play uncompressed sounds in a sync group\n");
        return -1;
    }

    if (!g_AudioGroups.IsGroupLoaded(pSound->m_GroupId))
    {
        dbg_csol.Output("%s: Audio Group %d is not loaded\n", Audio_GetName(soundid), pSound->m_GroupId);
        return -1;
    }

    if (pSound->m_pszFilePath == NULL)
    {
        char fullPath[1024];
        LoadSave::_GetBundleFileName(fullPath, 1024, pSound->m_pFilename);
        if (LoadSave::BundleFileExists(fullPath))
        {
            if (pSound->m_pszFilePath != NULL)
                YYFree(pSound->m_pszFilePath);
            pSound->m_pszFilePath = (char*)YYStrDup(fullPath);
        }
    }

    return g_OggAudio.Play_Sound(-1, pSound, false, 0.0f, 1, sync_group_id);
}

void Audio_PauseSyncGroup(int sync_group_id)
{
    g_OggAudio.PauseSyncGroup(sync_group_id);
}

void Audio_ResumeSyncGroup(int sync_group_id)
{
    g_OggAudio.ResumeSyncGroup(sync_group_id);
}

float Audio_SyncGroupGetTrackPos(int sync_group_id)
{
    return g_OggAudio.GetSyncGroupTrackPos(sync_group_id);
}

bool Audio_SyncGroupIsPlaying(int sync_group_id)
{
    if (!g_fNoAudio && g_UseNewAudio)
        return g_OggAudio.IsSyncGroupPlaying(sync_group_id);
    return false;
}

void Audio_SyncGroupDebug(int sync_group_id)
{
    GraphicsPerf::ms_DisplayFlags = (sync_group_id != -1) ? 32 : 0;
    g_OggAudio.DebugSyncGroup(sync_group_id);
}

void Audio_Debug(bool enable)
{
    GraphicsPerf::ms_DisplayFlags = enable ? 16 : 0;
}

// ============================================================================
// External Ogg streams & device query
// ============================================================================

int Audio_CreateStream(const char* filename)
{
    char fullPath[2048];
    if (LoadSave::SaveFileExists(filename))
    {
        LoadSave::_GetSaveFileName(fullPath, 2048, filename);
    }
    else if (LoadSave::BundleFileExists(filename))
    {
        LoadSave::_GetBundleFileName(fullPath, 2048, filename);
    }
    else
    {
        dbg_csol.Output("audio_create_stream : could not file file '%s'\n", filename);
        return -1;
    }

    int slot = -1;
    for (int i = 0; i < mStreamSounds.Length; ++i)
    {
        if (mStreamSounds.Array[i] == NULL)
        {
            slot = i;
            break;
        }
    }

    cAudio_Sound* pSound = new cAudio_Sound();
    if (slot == -1)
    {
        slot = mStreamSounds.Length;
        mStreamSounds.setLength(slot + 1);
    }
    mStreamSounds.Array[slot] = pSound;

    int streamId = (int)BASE_STREAM_SOUND_INDEX + slot;
    pSound->m_HWBuffer         = 0;
    pSound->m_Channels         = 1;
    pSound->m_fLengthInSeconds = 0.0f;
    pSound->m_bStreamed        = true;
    pSound->m_bCompressed      = true;
    pSound->m_pFilename        = (char*)YYStrDup(fullPath);
    pSound->m_pszFilePath      = (char*)YYStrDup(pSound->m_pFilename);

    dbg_csol.Output("create stream %d\n", streamId);
    return streamId;
}

int Audio_DestroyStream(int sound_id)
{
    if (sound_id < (int)BASE_STREAM_SOUND_INDEX || sound_id >= (int)BASE_SOUND_INDEX)
    {
        dbg_csol.Output("audio_destroy_stream : Invalid stream id: %d\n", sound_id);
        return -1;
    }

    int idx = sound_id - (int)BASE_STREAM_SOUND_INDEX;
    if (idx < mStreamSounds.Length)
    {
        cAudio_Sound* pSound = mStreamSounds.Array[idx];
        if (pSound != NULL)
        {
            int numPlaying = playingsounds.Length;
            for (int i = 0; i < numPlaying; ++i)
            {
                CNoise* pNoise = playingsounds.Get(i);
                if (pNoise->mSoundId == sound_id)
                {
                    Audio_StopSoundNoise(pNoise, true);
                }
            }
            pSound->m_bOggDeleteMe = true;
            return 1;
        }
    }

    return -1;
}

const char* Audio_GetDeviceName()
{
    ALCcontext* pContext = alcGetCurrentContext();
    ALCdevice*  pDevice  = alcGetContextsDevice(pContext);
    return alcGetString(pDevice, ALC_DEVICE_SPECIFIER);
}
