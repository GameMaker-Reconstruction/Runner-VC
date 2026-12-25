#ifndef __SOUND_DIRECTX_H__
#define __SOUND_DIRECTX_H__

// ============================================================================
// Files/Sound/Sound_DirectX.h
// Legacy GameMaker sound engine (SND_* API) backed by SoundHardware / OpenAL
// and new-audio engine tick dispatch.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Platform/cARRAY_STRUCTURE.h"

class CStream;

// ============================================================================
// RSoundSample (Files/Sound/Sound_DirectX.h:187, sizeof == 20)
// ============================================================================

struct RSoundSample
{
    /* +0x0000 */ bool   inuse;
    /* +0x0001 */ bool   bPlatformPaused;
    /* +0x0004 */ int    kind;
    /* +0x0008 */ void*  pSoundBuffer;
    /* +0x000c */ void*  path;
    /* +0x0010 */ String fname;
};

YY_LAYOUT_ASSERT(sizeof(RSoundSample) == 20,                             "RSoundSample size mismatch");
YY_LAYOUT_ASSERT(offsetof(RSoundSample, inuse)           == 0x00,        "RSoundSample::inuse offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RSoundSample, bPlatformPaused) == 0x01,        "RSoundSample::bPlatformPaused offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RSoundSample, kind)            == 0x04,        "RSoundSample::kind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RSoundSample, pSoundBuffer)    == 0x08,        "RSoundSample::pSoundBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RSoundSample, path)            == 0x0c,        "RSoundSample::path offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RSoundSample, fname)           == 0x10,        "RSoundSample::fname offset mismatch");

// ============================================================================
// Exported globals (defined in Files/Sound/Sound_DirectX.cpp)
// ============================================================================

extern cARRAY_STRUCTURE<RSoundSample> SND_List;
extern int                            SND_Count;
extern const char*                    pFilename_playing;

// ============================================================================
// Legacy Sound API (Files/Sound/Sound_DirectX.cpp)
// ============================================================================

int  SND_AddEmpty(int kind);
bool SND_Init();
bool SND_End();
void SND_Set_Search_Directory(String dir);
int  SND_AddFromFile(String fname, int kind);
int  SND_AddFromMemory(void* pBuffer, int kind);
int  SND_AddFromMemory(CStream* str, int kind);
void SND_Delete(int ind);
void SND_Clear();
void SND_Set_Global_Volume(float val);
void SND_Set_Global_Tempo(double val);
void SND_Play(const char* _filename, int ind, bool loop);
void SND_Stop(const char* _pFilename, int ind);
bool SND_IsPlaying(const char* _pFilename, int ind);
void SND_StopAll();
void SND_PlatformPause();
void SND_PlatformResume();
void SND_Set_Volume(int ind, double val, int time);
void SND_Set_Panning(int ind, double val);
void SND_Set_Effect(int ind, int effect);

void SND_Set_Effect_Chorus(int ind, double wetdry, double depth, double feedback, double frequency, int wave, double delay, int phase);
void SND_Get_Effect_Chorus(int ind, double* wetdry, double* depth, double* feedback, double* frequency, int* wave, double* delay, int* phase);
void SND_Set_Effect_Compressor(int ind, double gain, double attack, double release, double threshold, double ratio, double delay);
void SND_Get_Effect_Compressor(int ind, double* gain, double* attack, double* release, double* threshold, double* ratio, double* delay);
void SND_Set_Effect_Echo(int ind, double wetdry, double feedback, double leftdelay, double rightdelay, int pandelay);
void SND_Get_Effect_Echo(int ind, double* wetdry, double* feedback, double* leftdelay, double* rightdelay, int* pandelay);
void SND_Set_Effect_Flanger(int ind, double wetdry, double depth, double feedback, double frequency, int wave, double delay, int phase);
void SND_Get_Effect_Flanger(int ind, double* wetdry, double* depth, double* feedback, double* frequency, int* wave, double* delay, int* phase);
void SND_Set_Effect_Gargle(int ind, int rate, int wave);
void SND_Get_Effect_Gargle(int ind, int* rate, int* wave);
void SND_Set_Effect_Equalizer(int ind, double center, double bandwidth, double gain);
void SND_Get_Effect_Equalizer(int ind, double* center, double* bandwidth, double* gain);
void SND_Set_Effect_Reverb(int ind, double ingain, double mix, double rtime, double ratio);
void SND_Get_Effect_Reverb(int ind, double* ingain, double* mix, double* rtime, double* ratio);
void SND_Set_Effect_Distortion(int ind, double gain, double edge, double frequency, double bandwidth, double cutoff);
void SND_Get_Effect_Distortion(int ind, double* gain, double* edge, double* frequency, double* bandwidth, double* cutoff);
void SND_Set_Effect_Environmental(int ind, int preset);
void SND_Get_Effect_Environmental(int ind, int* preset);

void SND_3D_Set_Sound_Position(int ind, double x, double y, double z);
void SND_3D_Set_Sound_Velocity(int ind, double x, double y, double z);
void SND_3D_Set_Sound_Distance(int ind, double mindist, double maxdist);
void SND_3D_Set_Sound_Cone(int ind, double x, double y, double z, int anglein, int angleout, double vol);

void Sound_Tick();
void INITIALIZE_Sound_DirectX();
void FINALIZATION_Sound_DirectX();

#endif // __SOUND_DIRECTX_H__
