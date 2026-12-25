#ifndef __AUDIO_MAIN_H__
#define __AUDIO_MAIN_H__

// ============================================================================
// Files/Sound/Audio_Main.h
// Core OpenAL / Ogg Vorbis audio engine: sound asset representation
// (cAudio_Sound, 96 bytes), recording structs, global audio state, and
// complete Audio_* C++ API.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Vector3.h"
#include "Files/Runner/YYFile.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Sound/SoundHardware.h"
#include "Files/Sound/Audio_Noise.h"
#include "Files/Sound/Audio_Emitter.h"
#include "Files/Sound/Audio_Listener.h"
#include "Files/Sound/Audio_Group.h"

// ============================================================================
// cAudio_Sound (Files/Sound/Audio_Main.h:158, sizeof == 96)
// ============================================================================

class cAudio_Sound
{
public:
    /* +0x0000 */ char*   m_pFilename;
    /* +0x0004 */ float   m_Gain;
    /* +0x0008 */ float   m_Pitch;
    /* +0x000c */ void*   m_pBuffer;
    /* +0x0010 */ int     m_refCountBufferIndex;
    /* +0x0014 */ int     m_WAVindex;
    /* +0x0018 */ uint32  m_HWBuffer;
    /* +0x001c */ float   m_volumeStep;
    /* +0x0020 */ int     m_numSteps;
    /* +0x0024 */ bool    m_bStreamed;
    /* +0x0025 */ bool    m_bCompressed;
    /* +0x0026 */ bool    m_bDecompressOnLoad;
    /* +0x0027 */ bool    m_bOggDeleteMe;
    /* +0x0028 */ char*   m_pOggData;
    /* +0x002c */ uint32  m_dataSize;
    /* +0x0030 */ char*   m_pszFilePath;
    /* +0x0034 */ float   m_fLengthInSeconds;
    /* +0x0038 */ int     m_Rate;
    /* +0x003c */ int     m_Channels;
    /* +0x0040 */ int64   m_DecodedSize;
    /* +0x0048 */ float   m_fTrackPos;
    /* +0x004c */ int     m_GroupId;
    /* +0x0050 */ int     m_queueFormat;
    /* +0x0054 */ int     m_queueChannels;
    /* +0x0058 */ CNoise* m_queueNoise;
    /* +0x005c */ bool    m_queuedSound;

    cAudio_Sound();
    ~cAudio_Sound();

    void FreeALBuffer();
    bool LoadFromChunk(YYSound* _pSound, uint8* _pBase);
    void Prepare(int _groupId);
    bool IsOgg() { return m_bStreamed || m_bCompressed; }
};

YY_LAYOUT_ASSERT(sizeof(cAudio_Sound) == 96,                                  "cAudio_Sound size mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_pFilename)           == 0x00,       "cAudio_Sound::m_pFilename offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_Gain)                == 0x04,       "cAudio_Sound::m_Gain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_Pitch)               == 0x08,       "cAudio_Sound::m_Pitch offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_pBuffer)             == 0x0c,       "cAudio_Sound::m_pBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_refCountBufferIndex) == 0x10,       "cAudio_Sound::m_refCountBufferIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_WAVindex)            == 0x14,       "cAudio_Sound::m_WAVindex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_HWBuffer)            == 0x18,       "cAudio_Sound::m_HWBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_volumeStep)          == 0x1c,       "cAudio_Sound::m_volumeStep offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_numSteps)            == 0x20,       "cAudio_Sound::m_numSteps offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_bStreamed)           == 0x24,       "cAudio_Sound::m_bStreamed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_bCompressed)         == 0x25,       "cAudio_Sound::m_bCompressed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_bDecompressOnLoad)   == 0x26,       "cAudio_Sound::m_bDecompressOnLoad offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_bOggDeleteMe)        == 0x27,       "cAudio_Sound::m_bOggDeleteMe offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_pOggData)            == 0x28,       "cAudio_Sound::m_pOggData offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_dataSize)            == 0x2c,       "cAudio_Sound::m_dataSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_pszFilePath)         == 0x30,       "cAudio_Sound::m_pszFilePath offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_fLengthInSeconds)    == 0x34,       "cAudio_Sound::m_fLengthInSeconds offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_Rate)                == 0x38,       "cAudio_Sound::m_Rate offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_Channels)            == 0x3c,       "cAudio_Sound::m_Channels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_DecodedSize)         == 0x40,       "cAudio_Sound::m_DecodedSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_fTrackPos)           == 0x48,       "cAudio_Sound::m_fTrackPos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_GroupId)             == 0x4c,       "cAudio_Sound::m_GroupId offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_queueFormat)         == 0x50,       "cAudio_Sound::m_queueFormat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_queueChannels)       == 0x54,       "cAudio_Sound::m_queueChannels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_queueNoise)          == 0x58,       "cAudio_Sound::m_queueNoise offset mismatch");
YY_LAYOUT_ASSERT(offsetof(cAudio_Sound, m_queuedSound)         == 0x5c,       "cAudio_Sound::m_queuedSound offset mismatch");

// ============================================================================
// Audio capture device & recorder structures (Audio_Main.cpp)
// ============================================================================

struct SRecordingInfo
{
    /* +0x0000 */ int        mSampleRate;
    /* +0x0004 */ int        mFormat;
    /* +0x0008 */ char*      mName;
    /* +0x000c */ bool       mbRecording;
    /* +0x0010 */ ALCdevice* mpDevice;
};

YY_LAYOUT_ASSERT(sizeof(SRecordingInfo) == 20,                                "SRecordingInfo size mismatch");
YY_LAYOUT_ASSERT(offsetof(SRecordingInfo, mSampleRate) == 0x00,               "SRecordingInfo::mSampleRate offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRecordingInfo, mFormat)     == 0x04,               "SRecordingInfo::mFormat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRecordingInfo, mName)       == 0x08,               "SRecordingInfo::mName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRecordingInfo, mbRecording) == 0x0c,               "SRecordingInfo::mbRecording offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SRecordingInfo, mpDevice)    == 0x10,               "SRecordingInfo::mpDevice offset mismatch");

struct SRecordingDevice
{
    /* +0x0000 */ char* m_name;

    ~SRecordingDevice()
    {
        if (m_name != NULL)
        {
            MemoryManager::Free(m_name);
            m_name = NULL;
        }
    }
};

YY_LAYOUT_ASSERT(sizeof(SRecordingDevice) == 4,                               "SRecordingDevice size mismatch");
YY_LAYOUT_ASSERT(offsetof(SRecordingDevice, m_name) == 0x00,                  "SRecordingDevice::m_name offset mismatch");

// ============================================================================
// Exported globals (defined in Files/Sound/Audio_Main.cpp)
// ============================================================================

extern int64                           g_audioTimestamp;
extern CListener*                      g_pAudioListener;
extern uint32                          g_GlobalListenerMask;
extern uint32*                         g_pAudioSources;
extern uint32                          BASE_SOUND_INDEX;
extern uint32                          g_NoiseHandleIndex;
extern bool                            g_UseNewAudio;
extern float                           g_Audio_Max_Distance;
extern int                             g_NumSources;
extern int                             g_MaxNumPlayingSounds;
extern SoundHardware*                  g_pSoundHardware;
extern bool                            g_bAudioInterupt;
extern cARRAY_CLASS<cAudio_Sound*>     mStreamSounds;
extern int                             g_falloffmodel;
extern char*                           g_ListenerInfo[1];
extern cARRAY_CLASS<SRecordingDevice*> g_recordingDevices;

// ============================================================================
// Exported Audio Engine API (Files/Sound/Audio_Main.cpp)
// ============================================================================

void            OggAudioSyncDrawDebug();
void            checkAL(const char* pszMsg);
void            Audio_CreateSources(int numSources);
void            Audio_Init(SoundHardware* pSndHardware);
void            Audio_SetNumChannels(int _numChannels);
void            Audio_Clean();
cAudio_Sound*   Audio_GetSound(int soundid);
CNoise*         Audio_GetNoiseFromID(int soundid);
void            Audio_SetNoiseInactive(CNoise* pNoise);
bool            Audio_NoiseIsPaused(CNoise* pNoise);
bool            Audio_NoiseIsPlaying(CNoise* pNoise);
CNoise*         Audio_GetNoiseFromQueuedSoundID(int soundid);
void            Audio_Unqueue_Processed_Buffers(CNoise* pNoise, int queue_index, bool shutdown);
void            Audio_Tick();

void            Audio_SetListenerPosition(int listenerId, double x, double y, double z);
void            Audio_SetListenerVelocity(int listenerId, double x, double y, double z);
void            Audio_SetListenerOrientation(int listenerId, double lookat_x, double lookat_y, double lookat_z, double up_x, double up_y, double up_z);
int             Audio_GetListenerData(int listenerId);
int             Audio_Model();
int             Audio_GetFallOffModel();

int             Audio_CreateEmitter();
void            Audio_Quit();
void            Audio_ReleaseEmitter(int id);
void            Audio_SetEmitterFalloff(int id, double falloff_ref, double falloff_max, double falloff_fac);
void            Audio_SetEmitterPosition(int id, double x, double y, double z);
yyVector3       Audio_GetEmitterPosition(int id);
void            Audio_SetEmitterVelocity(int id, double x, double y, double z);
yyVector3       Audio_GetEmitterVelocity(int id);

CNoise*         Audio_GetSoundSourceToPlay(int soundId, float priority);
int             Audio_GetSoundType(int soundid);
bool            Audio_SoundIsPaused(int soundid);
bool            Audio_SoundIsPlaying(int soundid);
bool            Audio_Exists(int id);
int             Audio_Number();
String          Audio_Name(int i);
String          Audio_GetName(int index);
bool            Audio_EmitterExists(int id);
void            Audio_ResumeAll();
void            Audio_PauseAll();
void            Audio_StopAll(bool bForceStop = false);

bool            Audio_NoiseIsPlayingOgg(CNoise* pNoise);
bool            Audio_StartSoundNoise(cAudio_Sound* pSound, CNoise* pNoise);
int             Audio_PlaySoundAt(int soundid, double x, double y, double z, double falloff_ref, double falloff_max, double falloff_fac, int loops, double priority);
float           Audio_GetSoundPitch(int index);
void            Audio_SoundPitch(int index, float pitch);
void            setGainForNoiseImmediate(CNoise* pNoise, float _gain);
void            setGainForSoundImmediate(int _soundIndex, float _gain);
void            Audio_SetGainForNoise(CNoise* pNoise, float gain, int time);
float           Audio_GetGainFromSoundID(int soundid);
float           Audio_GetSoundGain(int index);
void            Audio_SoundGain(int index, float gain, int time);
int             Audio_PlaySound(int soundid, double priority, int loops);
int             Audio_PlaySoundOn(int emitterid, int soundid, int loops, double priority);
void            Audio_FalloffSet(int falloffmodel);
void            Audio_StopSoundNoise(CNoise* pNoise, bool bForceStop);
void            Audio_StopSound(int soundid);
void            Audio_PauseSoundNoise(CNoise* pNoise);
void            Audio_ResumeSoundNoise(CNoise* pNoise);
void            Audio_ResumeSound(int soundid);
void            Audio_PauseSound(int soundid);

void            Audio_SetEmitterGain(int emitterid, double gain);
float           Audio_GetEmitterGain(int emitterid);
void            Audio_SetMasterGain(int listenerId, double gain);
float           Audio_GetMasterGain(int listenerId);
void            Audio_SetEmitterPitch(int emitterid, double pitch);
float           Audio_GetEmitterPitch(int emitterid);

uint32          Audio_SoundGetListenerMask(int _soundid);
void            Audio_SoundSetListenerMask(int _soundid, uint32 _mask);
uint32          Audio_EmitterGetListenerMask(int _emitterid);
void            Audio_EmitterSetListenerMask(int _emitterid, uint32 _mask);
uint32          Audio_GetListenerMask();
void            Audio_SetListenerMask(uint32 _mask);
int             Audio_GetListenerInfo(int _listenerid);
int             Audio_GetListenerCount();

float           Audio_SoundLength(int soundid);
void            Audio_SetTrackPos(int soundid, float time);
float           Audio_GetTrackPos(int soundid);

void            Audio_StopAllGroup(int _groupId);
bool            Audio_AllGroupSoundsStopped(int _groupId);
void            Audio_SetGainGroup(int _groupId, float gain, int timeMs);
void            Audio_PauseMusic();
void            Audio_ResumeMusic();

bool            AudioGroup_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
bool            Audio_Load(uint8* _pChunk, uint32 _sz, uint8* _pBase);
void            Audio_Prepare();
void            Audio_PrepareGroup(int _groupId);
bool            Audio_WAVs(uint8* _pChunk, uint32 _sz, uint8* _pBase, int _groupId = 0);
int             Audio_Find(const char* _name);
void            Audio_Suspend();
void            Audio_Unsuspend();

int             Audio_CreateBufferSound(int _bufferId, int _format, int _rate, int _offset, int _length, int _channels);
int             Audio_FreeBufferSound(int _bufferSndId);

SRecordingInfo* GetRecorder(int num);
SRecordingInfo* GetRecorderFromDevice(int device_num);
void            deviceListAdd(const char* device);
void            deviceListClear();
int             enumerateCaptureDevices();
int             Audio_GetRecorderCount();
int             Audio_GetRecorderInfo(int recorder_num);
int             Audio_StartRecording(int device_num);
int             Audio_StopRecording(int recorder_num);

int             Audio_CreatePlayQueue(int format, int sample_rate, int channels);
int             Audio_FreePlayQueue(int queue_id);
int             Audio_QueueBufferSound(int queue_id, int buffer_id, int offset, int len);

int             Audio_CreateSyncGroup(bool looping);
void            Audio_DestroySyncGroup(int sync_group_id);
void            Audio_StartSyncGroup(int sync_group_id);
void            Audio_StopSyncGroup(int sync_group_id);
int             Audio_PlayInSyncGroup(int sync_group_id, int soundid);
void            Audio_PauseSyncGroup(int sync_group_id);
void            Audio_ResumeSyncGroup(int sync_group_id);
float           Audio_SyncGroupGetTrackPos(int sync_group_id);
bool            Audio_SyncGroupIsPlaying(int sync_group_id);
void            Audio_SyncGroupDebug(int sync_group_id);
void            Audio_Debug(bool enable);

int             Audio_CreateStream(const char* filename);
int             Audio_DestroyStream(int sound_id);
const char*     Audio_GetDeviceName();

#endif // __AUDIO_MAIN_H__
