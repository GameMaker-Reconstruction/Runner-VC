// ============================================================================
// Files/Sound/Sound_DirectX.cpp
// Legacy GameMaker sound engine (SND_* API), platform pause/resume hooks,
// and main audio tick entry point (Sound_Tick).
// ============================================================================

#include <string.h>
#include "Platform/MemoryManager.h"
#include "Files/Support/Support_Stream.h"
#include "Files/Sound/SoundHardware.h"
#include "Files/Sound/Sound_DirectX.h"
#include "Files/Sound/Audio_Main.h"

#include "Files/Debug/Profiler.h"

namespace
{
    struct SProfileGuard
    {
        SProfileGuard(int _type, int _id)
        {
            if (g_bProfile)
            {
                g_Profiler.Push(_type, _id);
            }
        }

        ~SProfileGuard()
        {
            if (g_bProfile)
            {
                g_Profiler.Pop();
            }
        }
    };
}

static SoundHardware*          g_pSoundHW        = NULL;
cARRAY_STRUCTURE<RSoundSample> SND_List;
int                            SND_Count         = 0;
const char*                    pFilename_playing = NULL;

int SND_AddEmpty(int kind)
{
    int idx = 0;
    while (idx < SND_Count && SND_List.Array[idx].inuse)
    {
        ++idx;
    }

    if (idx == SND_Count)
    {
        SND_List.setLength(SND_Count + 1);
        ++SND_Count;
    }

    RSoundSample& sample = SND_List.Array[idx];
    sample.inuse           = true;
    sample.bPlatformPaused = false;
    sample.kind            = kind;
    sample.pSoundBuffer    = NULL;
    sample.path            = NULL;
    if (kind == 3)
    {
        sample.kind = 1;
    }

    return idx;
}

bool SND_Init()
{
    g_pSoundHW = new SoundHardware();
    g_pSoundHW->Init();
    SND_List.setLength(0);
    SND_Count = 0;
    Audio_Init(g_pSoundHW);
    return false;
}

bool SND_End()
{
    g_pSoundHW->Quit();
    return true;
}

void SND_Set_Search_Directory(String dir)
{
    (void)dir;
}

int SND_AddFromFile(String fname, int kind)
{
    (void)fname;
    (void)kind;
    return -1;
}

int SND_AddFromMemory(void* pBuffer, int kind)
{
    int idx = SND_AddEmpty(kind);
    if (SND_List.Array[idx].kind != 1 && SND_List.Array[idx].kind != 3)
    {
        int* pHeader = (int*)pBuffer;
        SND_List.Array[idx].pSoundBuffer = g_pSoundHW->Load(pHeader + 1, *pHeader, idx);
    }
    return idx;
}

int SND_AddFromMemory(CStream* str, int kind)
{
    int idx = SND_AddEmpty(kind);
    if (SND_List.Array[idx].kind != 3)
    {
        void* pMem = str->GetMemory();
        int   size = str->GetSize();
        SND_List.Array[idx].pSoundBuffer = g_pSoundHW->Load(pMem, size, idx);
    }
    return idx;
}

void SND_Delete(int ind)
{
    (void)ind;
}

void SND_Clear()
{
    SND_List.setLength(0);
    SND_Count = 0;
}

void SND_Set_Global_Volume(float val)
{
    g_pSoundHW->SetMasterVolume(val);
}

void SND_Set_Global_Tempo(double val)
{
    (void)val;
}

void SND_Play(const char* _filename, int ind, bool loop)
{
    if (g_fNoAudio)
    {
        return;
    }

    if (_filename != NULL)
    {
        size_t len = strlen(_filename);
        if (len >= 4 && _filename[len - 4] == '.' && _filename[len - 3] == 'm')
        {
            if (_filename[len - 2] == 'p' && _filename[len - 1] == '3')
            {
                pFilename_playing = _filename;
                g_pSoundHW->PlayMP3(_filename, loop);
                return;
            }
            if (_filename[len - 2] == 'i' && _filename[len - 1] == 'd')
            {
                pFilename_playing = _filename;
                g_pSoundHW->PlayMIDI(_filename, loop);
                return;
            }
        }
        if (len >= 5 && _filename[len - 5] == '.' && _filename[len - 4] == 'm' &&
            _filename[len - 3] == 'i' && _filename[len - 2] == 'd' && _filename[len - 1] == 'i')
        {
            pFilename_playing = _filename;
            g_pSoundHW->PlayMIDI(_filename, loop);
            return;
        }
    }

    if (ind >= 0 && ind < SND_Count)
    {
        g_pSoundHW->Play(SND_List.Array[ind].pSoundBuffer, loop);
    }
}

void SND_Stop(const char* _pFilename, int ind)
{
    if (g_fNoAudio)
    {
        return;
    }

    if (pFilename_playing != NULL && _pFilename != NULL && strcmp(pFilename_playing, _pFilename) == 0)
    {
        g_pSoundHW->StopMusic();
        pFilename_playing = NULL;
    }
    else if (ind >= 0 && ind < SND_Count)
    {
        g_pSoundHW->Stop(SND_List.Array[ind].pSoundBuffer);
    }
}

bool SND_IsPlaying(const char* _pFilename, int ind)
{
    if (g_fNoAudio)
    {
        return false;
    }

    if (pFilename_playing != NULL && _pFilename != NULL && strcmp(pFilename_playing, _pFilename) == 0)
    {
        return g_pSoundHW->PlayingMP3();
    }

    if (ind >= 0 && ind < SND_Count)
    {
        return g_pSoundHW->Playing(SND_List.Array[ind].pSoundBuffer);
    }
    return false;
}

void SND_StopAll()
{
    if (g_fNoAudio)
    {
        return;
    }

    for (int i = 0; i < SND_Count; ++i)
    {
        RSoundSample* pSample = SND_List.Get(i);
        if (pSample != NULL)
        {
            g_pSoundHW->Stop(pSample->pSoundBuffer);
        }
    }
    g_pSoundHW->StopMusic();
}

void SND_PlatformPause()
{
    if (g_fNoAudio || g_UseNewAudio)
    {
        return;
    }

    for (int i = 0; i < SND_Count; ++i)
    {
        RSoundSample* pSample = SND_List.Get(i);
        if (pSample != NULL)
        {
            pSample->bPlatformPaused = g_pSoundHW->Pause(pSample->pSoundBuffer);
        }
    }
}

void SND_PlatformResume()
{
    if (g_fNoAudio || g_UseNewAudio)
    {
        return;
    }

    for (int i = 0; i < SND_Count; ++i)
    {
        RSoundSample* pSample = SND_List.Get(i);
        if (pSample->bPlatformPaused)
        {
            if (pSample != NULL)
            {
                g_pSoundHW->Resume(pSample->pSoundBuffer);
            }
            pSample->bPlatformPaused = false;
        }
    }
}

void SND_Set_Volume(int ind, double val, int time)
{
    if (ind < 0 || g_fNoAudio || ind >= SND_Count)
    {
        return;
    }

    float vol = (float)val;
    if (SND_List.Array[ind].kind == 1)
    {
        g_pSoundHW->SetVolume((void*)1, vol, time);
    }
    else
    {
        g_pSoundHW->SetVolume(SND_List.Array[ind].pSoundBuffer, vol, time);
    }
}

void SND_Set_Panning(int ind, double val)
{
    (void)ind; (void)val;
}

void SND_Set_Effect(int ind, int effect)
{
    (void)ind; (void)effect;
}

void SND_Set_Effect_Chorus(int ind, double wetdry, double depth, double feedback, double frequency, int wave, double delay, int phase)
{
    (void)ind; (void)wetdry; (void)depth; (void)feedback; (void)frequency; (void)wave; (void)delay; (void)phase;
}

void SND_Get_Effect_Chorus(int ind, double* wetdry, double* depth, double* feedback, double* frequency, int* wave, double* delay, int* phase)
{
    (void)ind; (void)wetdry; (void)depth; (void)feedback; (void)frequency; (void)wave; (void)delay; (void)phase;
}

void SND_Set_Effect_Compressor(int ind, double gain, double attack, double release, double threshold, double ratio, double delay)
{
    (void)ind; (void)gain; (void)attack; (void)release; (void)threshold; (void)ratio; (void)delay;
}

void SND_Get_Effect_Compressor(int ind, double* gain, double* attack, double* release, double* threshold, double* ratio, double* delay)
{
    (void)ind; (void)gain; (void)attack; (void)release; (void)threshold; (void)ratio; (void)delay;
}

void SND_Set_Effect_Echo(int ind, double wetdry, double feedback, double leftdelay, double rightdelay, int pandelay)
{
    (void)ind; (void)wetdry; (void)feedback; (void)leftdelay; (void)rightdelay; (void)pandelay;
}

void SND_Get_Effect_Echo(int ind, double* wetdry, double* feedback, double* leftdelay, double* rightdelay, int* pandelay)
{
    (void)ind; (void)wetdry; (void)feedback; (void)leftdelay; (void)rightdelay; (void)pandelay;
}

void SND_Set_Effect_Flanger(int ind, double wetdry, double depth, double feedback, double frequency, int wave, double delay, int phase)
{
    (void)ind; (void)wetdry; (void)depth; (void)feedback; (void)frequency; (void)wave; (void)delay; (void)phase;
}

void SND_Get_Effect_Flanger(int ind, double* wetdry, double* depth, double* feedback, double* frequency, int* wave, double* delay, int* phase)
{
    (void)ind; (void)wetdry; (void)depth; (void)feedback; (void)frequency; (void)wave; (void)delay; (void)phase;
}

void SND_Set_Effect_Gargle(int ind, int rate, int wave)
{
    (void)ind; (void)rate; (void)wave;
}

void SND_Get_Effect_Gargle(int ind, int* rate, int* wave)
{
    (void)ind; (void)rate; (void)wave;
}

void SND_Set_Effect_Equalizer(int ind, double center, double bandwidth, double gain)
{
    (void)ind; (void)center; (void)bandwidth; (void)gain;
}

void SND_Get_Effect_Equalizer(int ind, double* center, double* bandwidth, double* gain)
{
    (void)ind; (void)center; (void)bandwidth; (void)gain;
}

void SND_Set_Effect_Reverb(int ind, double ingain, double mix, double rtime, double ratio)
{
    (void)ind; (void)ingain; (void)mix; (void)rtime; (void)ratio;
}

void SND_Get_Effect_Reverb(int ind, double* ingain, double* mix, double* rtime, double* ratio)
{
    (void)ind; (void)ingain; (void)mix; (void)rtime; (void)ratio;
}

void SND_Set_Effect_Distortion(int ind, double gain, double edge, double frequency, double bandwidth, double cutoff)
{
    (void)ind; (void)gain; (void)edge; (void)frequency; (void)bandwidth; (void)cutoff;
}

void SND_Get_Effect_Distortion(int ind, double* gain, double* edge, double* frequency, double* bandwidth, double* cutoff)
{
    (void)ind; (void)gain; (void)edge; (void)frequency; (void)bandwidth; (void)cutoff;
}

void SND_Set_Effect_Environmental(int ind, int preset)
{
    (void)ind; (void)preset;
}

void SND_Get_Effect_Environmental(int ind, int* preset)
{
    (void)ind; (void)preset;
}

void SND_3D_Set_Sound_Position(int ind, double x, double y, double z)
{
    (void)ind; (void)x; (void)y; (void)z;
}

void SND_3D_Set_Sound_Velocity(int ind, double x, double y, double z)
{
    (void)ind; (void)x; (void)y; (void)z;
}

void SND_3D_Set_Sound_Distance(int ind, double mindist, double maxdist)
{
    (void)ind; (void)mindist; (void)maxdist;
}

void SND_3D_Set_Sound_Cone(int ind, double x, double y, double z, int anglein, int angleout, double vol)
{
    (void)ind; (void)x; (void)y; (void)z; (void)anglein; (void)angleout; (void)vol;
}

void Sound_Tick()
{
    if (g_fNoAudio)
    {
        return;
    }

    SProfileGuard profileGuard(6, 17);

    if (g_pSoundHW != NULL)
    {
        g_pSoundHW->Tick();
    }
    Audio_Tick();
}

void INITIALIZE_Sound_DirectX()
{
}

void FINALIZATION_Sound_DirectX()
{
}
