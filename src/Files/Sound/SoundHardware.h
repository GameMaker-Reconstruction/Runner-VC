#ifndef __SOUNDHARDWARE_H__
#define __SOUNDHARDWARE_H__

// ============================================================================
// Files/Sound/SoundHardware.h
// Low-level audio hardware facade (SoundHardware, 4 bytes), OpenAL / ALUT
// C ABI declarations (with __has_include fallback), YYOpenAL C++ extensions,
// and Linux OpenAL MP3/Ogg music bridge entry points.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

class IniFile;

// ============================================================================
// OpenAL 1.1 / ALC / ALUT ABI declarations (implemented by Files/Sound/YYOpenAL)
// ============================================================================

#ifndef __YY_OPENAL_DECLS_DEFINED__
#define __YY_OPENAL_DECLS_DEFINED__

typedef char           ALboolean;
typedef char           ALchar;
typedef signed char    ALbyte;
typedef unsigned char  ALubyte;
typedef short          ALshort;
typedef unsigned short ALushort;
typedef int            ALint;
typedef unsigned int   ALuint;
typedef int            ALsizei;
typedef int            ALenum;
typedef float          ALfloat;
typedef double         ALdouble;
typedef void           ALvoid;

typedef struct ALCdevice_struct  ALCdevice;
typedef struct ALCcontext_struct ALCcontext;
typedef char           ALCboolean;
typedef char           ALCchar;
typedef signed char    ALCbyte;
typedef unsigned char  ALCubyte;
typedef short          ALCshort;
typedef unsigned short ALCushort;
typedef int            ALCint;
typedef unsigned int   ALCuint;
typedef int            ALCsizei;
typedef int            ALCenum;
typedef void           ALCvoid;

#ifndef AL_NONE
#define AL_NONE                         0
#define AL_FALSE                        0
#define AL_TRUE                         1
#define AL_NO_ERROR                     0

#define AL_SOURCE_RELATIVE              0x202

#define AL_PITCH                        0x1003
#define AL_POSITION                     0x1004
#define AL_DIRECTION                    0x1005
#define AL_VELOCITY                     0x1006
#define AL_LOOPING                      0x1007
#define AL_BUFFER                       0x1009
#define AL_GAIN                         0x100A
#define AL_MIN_GAIN                     0x100D
#define AL_MAX_GAIN                     0x100E
#define AL_ORIENTATION                  0x100F
#define AL_SOURCE_STATE                 0x1010
#define AL_INITIAL                      0x1011
#define AL_PLAYING                      0x1012
#define AL_PAUSED                       0x1013
#define AL_STOPPED                      0x1014
#define AL_BUFFERS_QUEUED               0x1015
#define AL_BUFFERS_PROCESSED            0x1016
#define AL_REFERENCE_DISTANCE           0x1020
#define AL_ROLLOFF_FACTOR               0x1021
#define AL_MAX_DISTANCE                 0x1023
#define AL_SEC_OFFSET                   0x1024
#define AL_SAMPLE_OFFSET                0x1025
#define AL_BYTE_OFFSET                  0x1026

#define AL_FORMAT_MONO8                 0x1100
#define AL_FORMAT_MONO16                0x1101
#define AL_FORMAT_STEREO8               0x1102
#define AL_FORMAT_STEREO16              0x1103

#define AL_FREQUENCY                    0x2001
#define AL_BITS                         0x2002
#define AL_CHANNELS                     0x2003
#define AL_SIZE                         0x2004

#define AL_DISTANCE_MODEL               0xD000
#define AL_INVERSE_DISTANCE             0xD001
#define AL_INVERSE_DISTANCE_CLAMPED     0xD002
#define AL_LINEAR_DISTANCE              0xD003
#define AL_LINEAR_DISTANCE_CLAMPED      0xD004
#define AL_EXPONENT_DISTANCE            0xD005
#define AL_EXPONENT_DISTANCE_CLAMPED    0xD006
#endif

#ifndef ALC_CAPTURE_DEVICE_SPECIFIER
#define ALC_CAPTURE_DEVICE_SPECIFIER    0x310
#define ALC_CAPTURE_DEFAULT_DEVICE_SPECIFIER 0x311
#define ALC_CAPTURE_SAMPLES             0x312
#define ALC_DEFAULT_DEVICE_SPECIFIER    0x1004
#define ALC_DEVICE_SPECIFIER            0x1005
#endif

#ifdef __cplusplus
extern "C" {
#endif

ALenum         alGetError(void);
void           alDistanceModel(ALenum distanceModel);

void           alListenerf(ALenum param, ALfloat value);
void           alListener3f(ALenum param, ALfloat value1, ALfloat value2, ALfloat value3);
void           alListenerfv(ALenum param, const ALfloat* values);

void           alGenSources(ALsizei n, ALuint* sources);
void           alDeleteSources(ALsizei n, const ALuint* sources);
void           alSourcef(ALuint sid, ALenum param, ALfloat value);
void           alSource3f(ALuint sid, ALenum param, ALfloat value1, ALfloat value2, ALfloat value3);
void           alSourcei(ALuint sid, ALenum param, ALint value);
void           alGetSourcef(ALuint sid, ALenum param, ALfloat* value);
void           alGetSourcei(ALuint sid, ALenum param, ALint* value);
void           alSourcePlay(ALuint sid);
void           alSourceStop(ALuint sid);
void           alSourcePause(ALuint sid);
void           alSourceQueueBuffers(ALuint sid, ALsizei numEntries, const ALuint* bids);
void           alSourceUnqueueBuffers(ALuint sid, ALsizei numEntries, ALuint* bids);

void           alGenBuffers(ALsizei n, ALuint* buffers);
void           alDeleteBuffers(ALsizei n, const ALuint* buffers);
ALboolean      alIsBuffer(ALuint bid);
void           alBufferData(ALuint bid, ALenum format, const ALvoid* data, ALsizei size, ALsizei freq);
void           alGetBufferi(ALuint bid, ALenum param, ALint* value);

ALCcontext*    alcGetCurrentContext(void);
ALCdevice*     alcGetContextsDevice(ALCcontext* context);
const ALCchar* alcGetString(ALCdevice* device, ALCenum param);
void           alcGetIntegerv(ALCdevice* device, ALCenum param, ALCsizei size, ALCint* values);

ALCdevice*     alcCaptureOpenDevice(const ALCchar* devicename, ALCuint frequency, ALCenum format, ALCsizei buffersize);
ALCboolean     alcCaptureCloseDevice(ALCdevice* device);
void           alcCaptureStart(ALCdevice* device);
void           alcCaptureStop(ALCdevice* device);
void           alcCaptureSamples(ALCdevice* device, ALCvoid* buffer, ALCsizei samples);

ALuint         alutCreateBufferFromFileImage(const void* data, ALsizei length);

#ifdef __cplusplus
}
#endif

// YoYo Games custom YYOpenAL source parameter & C++ extension API
#ifndef AL_YY_SYNC_SOURCE
#define AL_YY_SYNC_SOURCE               0xE000
#endif

void alSourceSetListenerMask(ALuint sid, ALuint mask);
void alBufferDebugName(ALuint bid, const char* _pszName);
void alBufferMarkNeedsFreed(ALuint buffer);
void alcSetListenerMask(uint32 _mask);
void alcPauseCurrentDevice();
void alcResumeCurrentDevice();

extern int64 g_mixerTimestamp;
extern bool  g_fNoAudio;

#endif // __YY_OPENAL_DECLS_DEFINED__

// ============================================================================
// SoundHardware (Files/Sound/SoundHardware.h:44, sizeof == 4)
// Implemented in Files/Sound/OpenAL/SoundHardware.cpp.
// ============================================================================

class SoundHardware
{
public:
    SoundHardware();
    ~SoundHardware();

    int   Init();
    void  Quit();
    void  Play(void* _pSound, bool _loop);
    bool  Playing(void* _pSound);
    bool  PlayingMP3();
    void  Stop(void* _pSound);
    bool  Pause(void* _pSound);
    void  Resume(void* _pSound);
    void* Load(void* _pBuffer, int _size, int _type);
    void  SetMasterVolume(float _vol);
    void  PlayMP3(const char* _pFilename, bool _loop);
    void  PlayMIDI(const char* _pFilename, bool _loop);
    void  StopMusic();
    void  PauseMusic();
    void  ResumeMusic();
    void  SetVolume(void* _pSound, float _vol, int _time);
    void  Tick();

private:
    /* +0x0000 */ float m_pMasterVolume;

    char* FindDataChunk(void* _pBuffer, int _size);
    char* FindSampleStart(void* _pBuffer, int _size);
    int   GetDataChunkSize(void* _pBuffer, int _size);
};

YY_LAYOUT_ASSERT(sizeof(SoundHardware) == 4, "SoundHardware size mismatch");

// ============================================================================
// Linux OpenAL MP3/Ogg background music bridge (Files/Sound/Linux/MP3.cpp)
// ============================================================================

void OpenAL_PlayMP3(const char* _pFilename, bool _loop);
void OpenAL_PauseMP3();
void OpenAL_ResumeMP3();
void OpenAL_StopMP3();
void OpenAL_MP3_SetVolume(float _vol);
bool OpenAL_PlayingMP3();
#if defined(_WIN32)
bool OpenAL_PlayingOrPausedMP3();
#endif
void OpenAL_Tick();
void OpenAL_Init();
void OpenAL_Close();
void OpenAL_Quit();
void OpenAL_Setup(IniFile* _pIni);

#endif // __SOUNDHARDWARE_H__
