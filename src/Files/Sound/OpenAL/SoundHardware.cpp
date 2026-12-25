// ============================================================================
// Files/Sound/OpenAL/SoundHardware.cpp
// OpenAL / ALUT hardware facade implementing SoundHardware and legacy
// sound-effect / background-music playback & fading.
// ============================================================================

#include <math.h>
#include <stddef.h>
#include <string.h>
#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/Room/Room_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Sound/SoundHardware.h"
#include "Files/Sound/Sound_DirectX.h"
#include "Files/Sound/Audio_Main.h"
#include "Files/Sound/CSound.h"

#ifdef __cplusplus
extern "C" {
#endif
ALboolean alutInit(int* argcp, char** argv);
ALboolean alutExit(void);
#ifdef __cplusplus
}
#endif

// ============================================================================
// Exported & module-local globals (Files/Sound/OpenAL/SoundHardware.cpp:40-50)
// ============================================================================

char        g_MP3_FileName[256];
ALCdevice*  g_pDevice;
ALCcontext* g_pContext;
bool        g_fNoAudio;
bool        g_UserAudio;
bool        g_fTraceAudio;
bool        g_fNoALUT;
float       g_MP3VolumeStep;
float       g_MP3UpdateVolume = 1.0f;
int         g_MP3VolumeNumSteps;

static bool s_bALInitialised = false;

// ============================================================================
// SAudio (Files/Sound/OpenAL/SoundHardware.cpp:59, sizeof == 36)
// ============================================================================

struct SAudio
{
    /* +0x0000 */ ALuint m_buffer;
    /* +0x0004 */ ALuint m_source[4];
    /* +0x0014 */ int    m_currSource;
    /* +0x0018 */ float  m_volume;
    /* +0x001c */ float  m_volumeStep;
    /* +0x0020 */ int    m_numSteps;
};

YY_LAYOUT_ASSERT(sizeof(SAudio) == 0x24,                               "SAudio size mismatch");
YY_LAYOUT_ASSERT(offsetof(SAudio, m_buffer)     == 0x0000,             "SAudio::m_buffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAudio, m_source)     == 0x0004,             "SAudio::m_source offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAudio, m_currSource) == 0x0014,             "SAudio::m_currSource offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAudio, m_volume)     == 0x0018,             "SAudio::m_volume offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAudio, m_volumeStep) == 0x001c,             "SAudio::m_volumeStep offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SAudio, m_numSteps)   == 0x0020,             "SAudio::m_numSteps offset mismatch");

// ============================================================================
// Helper functions
// ============================================================================

uint32 ReadU32(void* _pSrc)
{
    uint8* p = (uint8*)_pSrc;
    return (uint32)p[0] | ((uint32)p[1] << 8) | ((uint32)p[2] << 16) | ((uint32)p[3] << 24);
}

void CheckALError()
{
    ALenum error = alGetError();
    if (error != AL_NO_ERROR)
    {
        dbg_csol.Output("AL Error : %08x(%d)\n", error, error);
    }
}

// ============================================================================
// SoundHardware implementation
// ============================================================================

SoundHardware::SoundHardware()
{
    m_pMasterVolume = 1.0f;
}

SoundHardware::~SoundHardware()
{
}

int SoundHardware::Init()
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "Init");

    if (!g_fNoAudio)
    {
        OpenAL_Init();
        s_bALInitialised = true;
        g_MP3_FileName[0] = '\0';

        if (!g_UserAudio && !g_fNoALUT)
        {
            int argc = 0;
            char* argv = (char*)"";
            alutInit(&argc, &argv);
            CheckALError();
        }
    }
    return 0;
}

void SoundHardware::Quit()
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "Quit");

    if (!g_fNoAudio && !g_fNoALUT && s_bALInitialised)
    {
        OpenAL_Close();
        Audio_Quit();
        if (!g_UserAudio)
        {
            alutExit();
        }
        OpenAL_Quit();
    }
}

char* SoundHardware::FindDataChunk(void* _pBaseAddress, int _size)
{
    (void)_pBaseAddress;
    (void)_size;
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "FindDataChunk");
    return NULL;
}

char* SoundHardware::FindSampleStart(void* _pBaseAddress, int _size)
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "FindSampleStart");
    char* pData = FindDataChunk(_pBaseAddress, _size);
    return pData + 8;
}

int SoundHardware::GetDataChunkSize(void* _pBaseAddress, int _size)
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "GetDataChunkSize");
    char* pData = FindDataChunk(_pBaseAddress, _size);
    return (int)ReadU32(pData + 4);
}

void* SoundHardware::Load(void* _pBaseAddress, int _size, int _index)
{
    (void)_index;
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "Load");

    SAudio* pRet = NULL;
    if (!g_fNoAudio && !g_UserAudio && !g_fNoALUT)
    {
        ALuint buffer = alutCreateBufferFromFileImage(_pBaseAddress, _size);
        if (buffer != 0)
        {
            ALenum error = alGetError();
            if (error != AL_NO_ERROR)
            {
                dbg_csol.Output("AL error on load %08x(%d)\n", error, error);
            }
            else
            {
                const int num = 4;
                pRet = new SAudio();
                pRet->m_buffer     = buffer;
                pRet->m_currSource = 0;
                pRet->m_volume     = 1.0f;
                pRet->m_volumeStep = 0.0f;
                pRet->m_numSteps   = 0;

                if (g_fTraceAudio)
                    dbg_csol.Output("%d, %8x\n", num, pRet->m_source);

                alGenSources(num, pRet->m_source);
                CheckALError();

                for (int i = 0; i < num; ++i)
                {
                    alSourcei(pRet->m_source[i], AL_BUFFER, (ALint)pRet->m_buffer);
                    CheckALError();
                    alBufferDebugName(pRet->m_buffer, g_pSoundLoadName);
                    CheckALError();
                }
            }
        }
        else
        {
            dbg_csol.Output("error on loading sfx\n");
        }
    }
    return pRet;
}

void SoundHardware::Play(void* _pSoundBuffer, bool _loop)
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "Play");

    if (!g_fNoAudio && !g_UserAudio && !g_fNoALUT && _pSoundBuffer != NULL)
    {
        SAudio* pAudio = (SAudio*)_pSoundBuffer;
        ALuint source = pAudio->m_source[pAudio->m_currSource];
        pAudio->m_currSource++;
        if (pAudio->m_currSource >= 4)
            pAudio->m_currSource = 0;

        alSourcef(source, AL_GAIN, pAudio->m_volume * m_pMasterVolume);
        CheckALError();
        alSourcei(source, AL_LOOPING, _loop ? AL_TRUE : AL_FALSE);
        CheckALError();
        alSourcePlay(source);
        CheckALError();
    }
}

void SoundHardware::SetMasterVolume(float _volume)
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "SetMasterVolume");

    m_pMasterVolume = _volume;
}

void SoundHardware::PlayMP3(const char* _pFileName, bool _loop)
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "PlayMP3");

    if (!g_fNoAudio && !g_UserAudio)
    {
        if (g_MP3_FileName[0] != '\0')
        {
            StopMusic();
        }
        strcpy(g_MP3_FileName, _pFileName);
        OpenAL_PlayMP3(_pFileName, _loop);
    }
}

void SoundHardware::StopMusic()
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "StopMusic");

    if (!g_fNoAudio && !g_UserAudio)
    {
        g_MP3_FileName[0] = '\0';
        OpenAL_StopMP3();
    }
}

void SoundHardware::PauseMusic()
{
    if (!g_fNoAudio && !g_UserAudio)
    {
        OpenAL_PauseMP3();
    }
}

void SoundHardware::ResumeMusic()
{
    if (!g_fNoAudio && !g_UserAudio)
    {
        OpenAL_ResumeMP3();
    }
}

void SoundHardware::PlayMIDI(const char* _pFileName, bool _loop)
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "PlayMIDI");

    if (!g_fNoAudio && !g_UserAudio)
    {
        if (g_MP3_FileName[0] != '\0')
        {
            StopMusic();
        }
        strcpy(g_MP3_FileName, _pFileName);
        size_t len = strlen(g_MP3_FileName);
        g_MP3_FileName[len - 3] = 'm';
        g_MP3_FileName[len - 2] = 'p';
        g_MP3_FileName[len - 1] = '3';
        OpenAL_PlayMP3(g_MP3_FileName, _loop);
    }
}

void SoundHardware::SetVolume(void* _pSoundBuffer, float _volume, int _time)
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "SetVolume");

    if (!g_fNoAudio && !g_UserAudio && _pSoundBuffer != NULL)
    {
        int fps;
        if (g_isZeus)
        {
            fps = (int)g_GameTimer.GetFPS();
        }
        else
        {
            fps = (Run_Room != NULL) ? Run_Room->r_speed : 30;
        }

        int frameMs = 1000 / fps;
        if (frameMs <= 0)
            frameMs = 1;

        int numSteps = _time / frameMs;
        if (numSteps <= 0)
            numSteps = 1;

        if (_pSoundBuffer == (void*)1)
        {
            g_MP3VolumeStep     = (_volume - g_MP3UpdateVolume) / (float)numSteps;
            g_MP3VolumeNumSteps = numSteps;
        }
        else if (!g_fNoALUT)
        {
            SAudio* pAudio       = (SAudio*)_pSoundBuffer;
            pAudio->m_volumeStep = (_volume - pAudio->m_volume) / (float)numSteps;
            pAudio->m_numSteps   = numSteps;
        }
    }
}

void SoundHardware::Stop(void* _pSoundBuffer)
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "Stop");

    if (!g_fNoAudio && !g_UserAudio && !g_fNoALUT && _pSoundBuffer != NULL)
    {
        SAudio* pAudio = (SAudio*)_pSoundBuffer;
        for (int i = 0; i < 4; ++i)
        {
            alSourceStop(pAudio->m_source[i]);
            CheckALError();
        }
    }
}

bool SoundHardware::Pause(void* _pSoundBuffer)
{
    if (!g_fNoAudio && !g_UserAudio && !g_fNoALUT && _pSoundBuffer != NULL)
    {
        if (Playing(_pSoundBuffer))
        {
            SAudio* pAudio = (SAudio*)_pSoundBuffer;
            for (int i = 0; i < 4; ++i)
            {
                alSourcePause(pAudio->m_source[i]);
                CheckALError();
            }
            return true;
        }
    }
    return false;
}

bool SoundHardware::Playing(void* _pSoundBuffer)
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "Playing");

    if (!g_fNoAudio && !g_UserAudio && !g_fNoALUT && _pSoundBuffer != NULL)
    {
        SAudio* pAudio = (SAudio*)_pSoundBuffer;
        for (int i = 0; i < 4; ++i)
        {
            ALint state = 0;
            alGetSourcei(pAudio->m_source[i], AL_SOURCE_STATE, &state);
            CheckALError();
            if (state == AL_PLAYING)
                return true;
        }
    }
    return false;
}

void SoundHardware::Resume(void* _pSoundBuffer)
{
    if (!g_fNoAudio && !g_UserAudio && !g_fNoALUT && _pSoundBuffer != NULL)
    {
        SAudio* pAudio = (SAudio*)_pSoundBuffer;
        for (int i = 0; i < 4; ++i)
        {
            alSourcePlay(pAudio->m_source[i]);
            CheckALError();
        }
    }
}

bool SoundHardware::PlayingMP3()
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "PlayingMP3");

    if (!g_fNoAudio && !g_UserAudio && !g_fNoALUT)
        return OpenAL_PlayingMP3();

    return false;
}

void SoundHardware::Tick()
{
    if (g_fTraceAudio)
        dbg_csol.Output("%s :: \n", "Tick");

    if (!g_fNoAudio && !g_bAudioInterupt)
    {
        if (!g_fNoALUT)
            checkAL("SoundHardware::Tick");

        OpenAL_Tick();

        for (int i = 0; i < SND_Count; ++i)
        {
            if (SND_List.Array[i].inuse && SND_List.Array[i].pSoundBuffer != NULL)
            {
                SAudio* pAudio = (SAudio*)SND_List.Array[i].pSoundBuffer;
                if (pAudio->m_numSteps > 0)
                {
                    pAudio->m_volume = fminf(1.0f, fmaxf(0.0f, pAudio->m_volume + pAudio->m_volumeStep));
                    pAudio->m_numSteps--;
                    for (int j = 0; j < 4; ++j)
                    {
                        ALint state = 0;
                        alGetSourcei(pAudio->m_source[j], AL_SOURCE_STATE, &state);
                        CheckALError();
                        if (state == AL_PLAYING)
                        {
                            alSourcef(pAudio->m_source[j], AL_GAIN, pAudio->m_volume * m_pMasterVolume);
                            CheckALError();
                        }
                    }
                }
            }
        }

        if (g_MP3VolumeNumSteps > 0)
        {
            g_MP3UpdateVolume += g_MP3VolumeStep;
            g_MP3VolumeNumSteps--;
            OpenAL_MP3_SetVolume(g_MP3UpdateVolume);
        }
    }
}

void Sound_Setup(IniFile* _pIni)
{
    OpenAL_Setup(_pIni);
}
