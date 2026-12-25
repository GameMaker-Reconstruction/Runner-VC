// ============================================================================
// Files/Function/Function_Sound.cpp
// Built-in GML sound, OpenAL audio engine, audio group, recording, play queue,
// sync group, stream, legacy CD, and MCI functions (138 functions).
// ============================================================================

#include <string.h>

#include "Platform/common.h"
#include "Platform/Vector3.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Error.h"
#include "Files/Sound/CSound.h"
#include "Files/Sound/Sound_Main.h"
#include "Files/Sound/Sound_DirectX.h"
#include "Files/Sound/SoundHardware.h"
#include "Files/Sound/Audio_Main.h"
#include "Files/Sound/Audio_Group.h"

// ============================================================================
// External legacy CD audio API (Files/Support/Linux/Support_CDM.cpp)
// ============================================================================

extern void CD_Init();
extern bool CD_Present();
extern int  CD_NumberOfTracks();
extern bool CD_Playing();
extern bool CD_Paused();
extern int  CD_Track();
extern int  CD_Length();
extern int  CD_TrackLength(int track);
extern int  CD_Position();
extern int  CD_TrackPosition();
extern void CD_Play(int start_track, int end_track);
extern void CD_Stop();
extern void CD_Pause();
extern void CD_Resume();
extern void CD_SetPosition(int pos);
extern void CD_SetTrackPosition(int pos);
extern void CD_OpenDoor();
extern void CD_CloseDoor();

// ============================================================================
// Legacy sound playback & control functions
// ============================================================================

void F_SoundPlay(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int id = YYGetInt32(arg, 0);
    YYGML_sound_play(id);
}

void YYGML_sound_play(int _soundid)
{
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(_soundid);
        if (snd != NULL)
        {
            SND_Play(snd->s_origname, snd->GetSoundId(), false);
            SND_Set_Volume(snd->GetSoundId(), snd->s_volume, 1);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundLoop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            SND_Play(snd->s_origname, snd->GetSoundId(), true);
            SND_Set_Volume(snd->GetSoundId(), snd->s_volume, 1);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundStop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int id = YYGetInt32(arg, 0);
    YYGML_sound_stop(id);
}

void YYGML_sound_stop(int _soundid)
{
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(_soundid);
        if (snd != NULL)
        {
            SND_Stop(snd->s_origname, snd->GetSoundId());
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundStopAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        SND_StopAll();
    }
}

void F_SoundIsPlaying(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            Result.val = (double)SND_IsPlaying(snd->s_origname, snd->GetSoundId());
        }
        else
        {
            Result.val = 0.0;
        }
    }
}

void F_SoundVolume(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            snd->s_volume = YYGetReal(arg, 1);
            SND_Set_Volume(snd->GetSoundId(), YYGetReal(arg, 1), 1);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundFade(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double vol = YYGetReal(arg, 1);
            int time = YYGetInt32(arg, 2);
            SND_Set_Volume(sid, vol, time);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundPan(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double pan = YYGetReal(arg, 1);
            SND_Set_Panning(sid, pan);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundBackgroundTempo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        SND_Set_Global_Tempo(YYGetReal(arg, 0));
    }
}

void F_SoundGlobalVolume(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        SND_Set_Global_Volume(YYGetFloat(arg, 0));
    }
}

void F_SoundSetSearchDirectory(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        SND_Set_Search_Directory((String)YYGetString(arg, 0));
    }
}

// ============================================================================
// Legacy sound effects functions
// ============================================================================

void F_SoundEffectSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            int eff = YYGetInt32(arg, 1);
            SND_Set_Effect(sid, eff);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundEffectChorus(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double wetdry = YYGetReal(arg, 1);
            double depth = YYGetReal(arg, 2);
            double feedback = YYGetReal(arg, 3);
            double frequency = YYGetReal(arg, 4);
            int wave = YYGetInt32(arg, 5);
            double delay = YYGetReal(arg, 6);
            int phase = YYGetInt32(arg, 7);
            SND_Set_Effect_Chorus(sid, wetdry, depth, feedback, frequency, wave, delay, phase);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundEffectCompressor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double gain = YYGetReal(arg, 1);
            double attack = YYGetReal(arg, 2);
            double release = YYGetReal(arg, 3);
            double threshold = YYGetReal(arg, 4);
            double ratio = YYGetReal(arg, 5);
            double delay = YYGetReal(arg, 6);
            SND_Set_Effect_Compressor(sid, gain, attack, release, threshold, ratio, delay);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundEffectEcho(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double wetdry = YYGetReal(arg, 1);
            double feedback = YYGetReal(arg, 2);
            double leftdelay = YYGetReal(arg, 3);
            double rightdelay = YYGetReal(arg, 4);
            int pandelay = YYGetInt32(arg, 5);
            SND_Set_Effect_Echo(sid, wetdry, feedback, leftdelay, rightdelay, pandelay);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundEffectFlanger(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double wetdry = YYGetReal(arg, 1);
            double depth = YYGetReal(arg, 2);
            double feedback = YYGetReal(arg, 3);
            double frequency = YYGetReal(arg, 4);
            int wave = YYGetInt32(arg, 5);
            double delay = YYGetReal(arg, 6);
            int phase = YYGetInt32(arg, 7);
            SND_Set_Effect_Flanger(sid, wetdry, depth, feedback, frequency, wave, delay, phase);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundEffectGargle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            int rate = YYGetInt32(arg, 1);
            int wave = YYGetInt32(arg, 2);
            SND_Set_Effect_Gargle(sid, rate, wave);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundEffectEqualizer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double center = YYGetReal(arg, 1);
            double bandwidth = YYGetReal(arg, 2);
            double gain = YYGetReal(arg, 3);
            SND_Set_Effect_Equalizer(sid, center, bandwidth, gain);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_SoundEffectReverb(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double ingain = YYGetReal(arg, 1);
            double mix = YYGetReal(arg, 2);
            double rtime = YYGetReal(arg, 3);
            double ratio = YYGetReal(arg, 4);
            SND_Set_Effect_Reverb(sid, ingain, mix, rtime, ratio);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_Sound3DSetSoundPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_UseNewAudio && !g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double x = YYGetReal(arg, 1);
            double y = YYGetReal(arg, 2);
            double z = YYGetReal(arg, 3);
            SND_3D_Set_Sound_Position(sid, x, y, z);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

// ============================================================================
// OpenAL Audio Engine functions
// ============================================================================

void F_AudioSetListenerPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        double x = YYGetReal(arg, 0);
        double y = YYGetReal(arg, 1);
        double z = YYGetReal(arg, 2);
        Audio_SetListenerPosition(0, x, y, z);
    }
}

void F_AudioSetListenerVelocity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        double vx = YYGetReal(arg, 0);
        double vy = YYGetReal(arg, 1);
        double vz = YYGetReal(arg, 2);
        Audio_SetListenerVelocity(0, vx, vy, vz);
    }
}

void F_AudioSetListenerOrientation(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        double lookat_x = YYGetReal(arg, 0);
        double lookat_y = YYGetReal(arg, 1);
        double lookat_z = YYGetReal(arg, 2);
        double up_x = YYGetReal(arg, 3);
        double up_y = YYGetReal(arg, 4);
        double up_z = YYGetReal(arg, 5);
        Audio_SetListenerOrientation(0, lookat_x, lookat_y, lookat_z, up_x, up_y, up_z);
    }
}

void F_AudioSystem(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_Model();
    }
}

void F_AudioCreateEmitter(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_CreateEmitter();
    }
}

void F_AudioReleaseEmitter(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Audio_ReleaseEmitter(YYGetInt32(arg, 0));
    }
}

void F_AudioSetEmitterPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        double x = YYGetReal(arg, 1);
        double y = YYGetReal(arg, 2);
        double z = YYGetReal(arg, 3);
        Audio_SetEmitterPosition(id, x, y, z);
    }
}

void F_AudioSetEmitterVelocity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        double vx = YYGetReal(arg, 1);
        double vy = YYGetReal(arg, 2);
        double vz = YYGetReal(arg, 3);
        Audio_SetEmitterVelocity(id, vx, vy, vz);
    }
}

void F_AudioPlaySound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        int id = YYGetInt32(arg, 0);
        double priority = YYGetReal(arg, 1);
        int loops = YYGetInt32(arg, 2);
        Result.val = (double)Audio_PlaySound(id, priority, loops);
    }
}

void F_Audio_SetFalloff(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Audio_FalloffSet(YYGetInt32(arg, 0));
    }
}

void F_AudioPlaySoundOn(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        int emitter = YYGetInt32(arg, 0);
        int soundid = YYGetInt32(arg, 1);
        int loops = YYGetInt32(arg, 2);
        double priority = YYGetReal(arg, 3);
        Result.val = (double)Audio_PlaySoundOn(emitter, soundid, loops, priority);
    }
}

void F_AudioPlaySoundAt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        int soundid = YYGetInt32(arg, 0);
        double x = YYGetReal(arg, 1);
        double y = YYGetReal(arg, 2);
        double z = YYGetReal(arg, 3);
        double falloff_ref = YYGetReal(arg, 4);
        double falloff_max = YYGetReal(arg, 5);
        double falloff_fac = YYGetReal(arg, 6);
        int loops = YYGetInt32(arg, 7);
        double priority = YYGetReal(arg, 8);
        Result.val = (double)Audio_PlaySoundAt(soundid, x, y, z, falloff_ref, falloff_max, falloff_fac, loops, priority);
    }
}

void F_AudioStopSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Audio_StopSound(YYGetInt32(arg, 0));
    }
}

void F_AudioPauseSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Audio_PauseSound(YYGetInt32(arg, 0));
    }
}

void F_AudioPauseAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        Audio_PauseAll();
    }
}

void F_AudioResumeAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        Audio_ResumeAll();
    }
}

void F_AudioExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = Audio_Exists(YYGetInt32(arg, 0)) ? 1.0 : 0.0;
    }
}

void F_AudioIsPlaying(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_SoundIsPlaying(YYGetInt32(arg, 0));
    }
}

void F_AudioIsPaused(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_SoundIsPaused(YYGetInt32(arg, 0));
    }
}

void F_AudioGetType(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetSoundType(YYGetInt32(arg, 0));
    }
}

void F_AudioEmitterExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_EmitterExists(YYGetInt32(arg, 0));
    }
}

void F_AudioResumeSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Audio_ResumeSound(YYGetInt32(arg, 0));
    }
}

void F_AudioSetMasterGain(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Audio_SetMasterGain(0, YYGetReal(arg, 0));
    }
}

void F_AudioSetEmitterGain(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        double gain = YYGetReal(arg, 1);
        Audio_SetEmitterGain(id, gain);
    }
}

void F_AudioSetEmitterPitch(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        double pitch = YYGetReal(arg, 1);
        Audio_SetEmitterPitch(id, pitch);
    }
}

void F_AudioSetEmitterFalloff(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        double falloff_ref = YYGetReal(arg, 1);
        double falloff_max = YYGetReal(arg, 2);
        double falloff_fac = YYGetReal(arg, 3);
        Audio_SetEmitterFalloff(id, falloff_ref, falloff_max, falloff_fac);
    }
}

void F_AudioSetNumChannels(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Audio_SetNumChannels(YYGetInt32(arg, 0));
    }
}

void F_AudioPlayMusic(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        dbg_csol.Output("audio_play_music :: deprecated function\n");
    }
}

void F_AudioStopMusic(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        dbg_csol.Output("audio_stop_music :: deprecated function\n");
    }
}

void F_AudioStopAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        Audio_StopAll(false);
    }
}

void F_AudioPauseMusic(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        dbg_csol.Output("audio_pause_music :: deprecated function\n");
    }
}

void F_AudioResumeMusic(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        dbg_csol.Output("audio_resume_music :: deprecated function\n");
    }
}

void F_AudioMusicIsPlaying(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        dbg_csol.Output("audio_music_is_playing :: deprecated function\n");
        Result.kind = VALUE_REAL;
        Result.val = 0.0;
    }
}

void F_AudioMusicGain(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        dbg_csol.Output("audio_music_gain :: deprecated function\n");
    }
}

void F_AudioSoundGain(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int index = YYGetInt32(arg, 0);
        float gain = YYGetFloat(arg, 1);
        int time = YYGetInt32(arg, 2);
        Audio_SoundGain(index, gain, time);
    }
}

void F_AudioSoundPitch(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int index = YYGetInt32(arg, 0);
        float pitch = YYGetFloat(arg, 1);
        Audio_SoundPitch(index, pitch);
    }
}

void F_AudioSoundLength(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_SoundLength(YYGetInt32(arg, 0));
    }
}

void F_AudioGetEmitterGain(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetEmitterGain(YYGetInt32(arg, 0));
    }
}

void F_AudioGetEmitterPitch(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetEmitterPitch(YYGetInt32(arg, 0));
    }
}

void F_AudioGetEmitterPositionX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        yyVector3 pos = Audio_GetEmitterPosition(YYGetInt32(arg, 0));
        Result.val = (double)pos.x;
    }
}

void F_AudioGetEmitterPositionY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        yyVector3 pos = Audio_GetEmitterPosition(YYGetInt32(arg, 0));
        Result.val = (double)pos.y;
    }
}

void F_AudioGetEmitterPositionZ(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        yyVector3 pos = Audio_GetEmitterPosition(YYGetInt32(arg, 0));
        Result.val = (double)pos.z;
    }
}

void F_AudioGetEmitterVelocityX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        yyVector3 vel = Audio_GetEmitterVelocity(YYGetInt32(arg, 0));
        Result.val = (double)vel.x;
    }
}

void F_AudioGetEmitterVelocityY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        yyVector3 vel = Audio_GetEmitterVelocity(YYGetInt32(arg, 0));
        Result.val = (double)vel.y;
    }
}

void F_AudioGetEmitterVelocityZ(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        yyVector3 vel = Audio_GetEmitterVelocity(YYGetInt32(arg, 0));
        Result.val = (double)vel.z;
    }
}

void F_AudioSetListenerPositionN(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        double x = YYGetReal(arg, 1);
        double y = YYGetReal(arg, 2);
        double z = YYGetReal(arg, 3);
        Audio_SetListenerPosition(id, x, y, z);
    }
}

void F_AudioSetListenerVelocityN(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        double vx = YYGetReal(arg, 1);
        double vy = YYGetReal(arg, 2);
        double vz = YYGetReal(arg, 3);
        Audio_SetListenerVelocity(id, vx, vy, vz);
    }
}

void F_AudioSetListenerOrientationN(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        double lookat_x = YYGetReal(arg, 1);
        double lookat_y = YYGetReal(arg, 2);
        double lookat_z = YYGetReal(arg, 3);
        double up_x = YYGetReal(arg, 4);
        double up_y = YYGetReal(arg, 5);
        double up_z = YYGetReal(arg, 6);
        Audio_SetListenerOrientation(id, lookat_x, lookat_y, lookat_z, up_x, up_y, up_z);
    }
}

void F_AudioGetListenerData(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetListenerData(YYGetInt32(arg, 0));
    }
}

void F_AudioGetMasterGainN(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetMasterGain(YYGetInt32(arg, 0));
    }
}

void F_AudioSetMasterGainN(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        double gain = YYGetReal(arg, 1);
        Audio_SetMasterGain(id, gain);
    }
}

void F_AudioGetSoundGain(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetSoundGain(YYGetInt32(arg, 0));
    }
}

void F_AudioGetSoundPitch(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetSoundPitch(YYGetInt32(arg, 0));
    }
}

void F_AudioGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        YYCreateString(&Result, Audio_GetName(YYGetInt32(arg, 0)));
    }
}

void F_AudioSetTrackPos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        float time = YYGetFloat(arg, 1);
        Audio_SetTrackPos(id, time);
    }
}

void F_AudioGetTrackPos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetTrackPos(YYGetInt32(arg, 0));
    }
}

// ============================================================================
// Audio groups, buffer sounds, recording, and play queues
// ============================================================================

void F_Audio_LoadGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)g_AudioGroups.LoadGroup(YYGetInt32(arg, 0));
    }
}

void F_Audio_UnloadGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)g_AudioGroups.UnloadGroup(YYGetInt32(arg, 0));
    }
}

void F_Audio_GroupIsLoaded(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)g_AudioGroups.IsGroupLoaded(YYGetInt32(arg, 0));
    }
}

void F_Audio_GroupLoadProgress(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = g_AudioGroups.GetLoadProgress(YYGetInt32(arg, 0));
    }
}

void F_Audio_GroupName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        YYCreateString(&Result, g_AudioGroups.GetGroupName(YYGetInt32(arg, 0)));
    }
}

void F_Audio_GroupStopAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Audio_StopAllGroup(YYGetInt32(arg, 0));
    }
}

void F_Audio_GroupSetGain(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int groupId = YYGetInt32(arg, 0);
        float gain = YYGetFloat(arg, 1);
        int timeMs = YYGetInt32(arg, 2);
        Audio_SetGainGroup(groupId, gain, timeMs);
    }
}

void F_Audio_CreateBufferSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int bufferId = YYGetInt32(arg, 0);
        int format = YYGetInt32(arg, 1);
        int rate = YYGetInt32(arg, 2);
        int offset = YYGetInt32(arg, 3);
        int length = YYGetInt32(arg, 4);
        int channels = YYGetInt32(arg, 5);
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_CreateBufferSound(bufferId, format, rate, offset, length, channels);
    }
}

void F_Audio_FreeBufferSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_FreeBufferSound(YYGetInt32(arg, 0));
    }
}

void F_Audio_StartRecording(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_StartRecording(YYGetInt32(arg, 0));
    }
}

void F_Audio_StopRecording(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = (double)Audio_StopRecording(YYGetInt32(arg, 0));
}

void F_Audio_GetRecorderCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetRecorderCount();
    }
}

void F_Audio_GetRecorderInfo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetRecorderInfo(YYGetInt32(arg, 0));
    }
}

void F_Audio_CreatePlayQueue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        int format = YYGetInt32(arg, 0);
        int rate = YYGetInt32(arg, 1);
        int channels = YYGetInt32(arg, 2);
        Result.val = (double)Audio_CreatePlayQueue(format, rate, channels);
    }
}

void F_Audio_FreePlayQueue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_FreePlayQueue(YYGetInt32(arg, 0));
    }
}

void F_Audio_QueueSound(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        int queueId = YYGetInt32(arg, 0);
        int bufferId = YYGetInt32(arg, 1);
        int offset = YYGetInt32(arg, 2);
        int len = YYGetInt32(arg, 3);
        Result.val = (double)Audio_QueueBufferSound(queueId, bufferId, offset, len);
    }
}

// ============================================================================
// Listener masks & sync groups
// ============================================================================

void F_AudioSoundGetListenerMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_SoundGetListenerMask(YYGetInt32(arg, 0));
    }
}

void F_AudioSoundSetListenerMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        uint32 mask = (uint32)YYGetInt32(arg, 1);
        Audio_SoundSetListenerMask(id, mask);
    }
}

void F_AudioEmitterGetListenerMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_EmitterGetListenerMask(YYGetInt32(arg, 0));
    }
}

void F_AudioEmitterSetListenerMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        int id = YYGetInt32(arg, 0);
        uint32 mask = (uint32)YYGetInt32(arg, 1);
        Audio_EmitterSetListenerMask(id, mask);
    }
}

void F_AudioGetListenerMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetListenerMask();
    }
}

void F_AudioSetListenerMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Audio_SetListenerMask((uint32)YYGetInt32(arg, 0));
    }
}

void F_AudioGetListenerInfo(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetListenerInfo(YYGetInt32(arg, 0));
    }
}

void F_AudioGetListenerCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_GetListenerCount();
    }
}

void F_AudioCreateSyncGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        bool looping = YYGetInt32(arg, 0) > 0;
        Result.val = (double)Audio_CreateSyncGroup(looping);
    }
}

void F_AudioDestroySyncGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Audio_DestroySyncGroup(YYGetInt32(arg, 0));
    }
}

void F_AudioPlayInSyncGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        int groupId = YYGetInt32(arg, 0);
        int soundId = YYGetInt32(arg, 1);
        Result.val = (double)Audio_PlayInSyncGroup(groupId, soundId);
    }
}

void F_AudioStartSyncGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Audio_StartSyncGroup(YYGetInt32(arg, 0));
    }
}

void F_AudioStopSyncGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Audio_StopSyncGroup(YYGetInt32(arg, 0));
    }
}

void F_AudioPauseSyncGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Audio_PauseSyncGroup(YYGetInt32(arg, 0));
    }
}

void F_AudioResumeSyncGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Audio_ResumeSyncGroup(YYGetInt32(arg, 0));
    }
}

void F_AudioSyncGroupGetTrackPos(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_SyncGroupGetTrackPos(YYGetInt32(arg, 0));
    }
}

void F_AudioSyncGroupDebug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Audio_SyncGroupDebug(YYGetInt32(arg, 0));
    }
}

void F_AudioSyncGroupIsPlaying(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_SyncGroupIsPlaying(YYGetInt32(arg, 0));
    }
}

void F_AudioDebug(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Audio_Debug(YYGetInt32(arg, 0) > 0);
    }
}

// ============================================================================
// Remaining legacy 3D sound functions
// ============================================================================

void F_Sound3DSetSoundVelocity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double x = YYGetReal(arg, 1);
            double y = YYGetReal(arg, 2);
            double z = YYGetReal(arg, 3);
            SND_3D_Set_Sound_Velocity(sid, x, y, z);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_Sound3DSetSoundDistance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double mindist = YYGetReal(arg, 1);
            double maxdist = YYGetReal(arg, 2);
            SND_3D_Set_Sound_Distance(sid, mindist, maxdist);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

void F_Sound3DSetSoundCone(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        CSound* snd = Sound_Data(YYGetInt32(arg, 0));
        if (snd != NULL)
        {
            int sid = snd->GetSoundId();
            double x = YYGetReal(arg, 1);
            double y = YYGetReal(arg, 2);
            double z = YYGetReal(arg, 3);
            int anglein = YYGetInt32(arg, 4);
            int angleout = YYGetInt32(arg, 5);
            double vol = YYGetReal(arg, 6);
            SND_3D_Set_Sound_Cone(sid, x, y, z, anglein, angleout, vol);
        }
        else
        {
            Error_Show_Action("Sound does not exist.", false);
        }
    }
}

// ============================================================================
// Legacy CD audio & MCI functions
// ============================================================================

void F_CDInit(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CD_Init();
}

void F_CDPresent(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_Present();
}

void F_CDNumber(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_NumberOfTracks();
}

void F_CDPlaying(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_Playing();
}

void F_CDPaused(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_Paused();
}

void F_CDTrack(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_Track();
}

void F_CDLength(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_Length();
}

void F_CDTrackLength(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_TrackLength(YYGetInt32(arg, 0));
}

void F_CDPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_Position();
}

void F_CDTrackPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = (double)CD_TrackPosition();
}

void F_CDPlay(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    int start_track = YYGetInt32(arg, 0);
    int end_track = YYGetInt32(arg, 1);
    CD_Play(start_track, end_track);
}

void F_CDStop(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CD_Stop();
}

void F_CDPause(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CD_Pause();
}

void F_CDResume(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CD_Resume();
}

void F_CDSetPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CD_SetPosition(YYGetInt32(arg, 0));
}

void F_CDSetTrackPosition(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CD_SetTrackPosition(YYGetInt32(arg, 0));
}

void F_CDOpenDoor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CD_OpenDoor();
}

void F_CDCloseDoor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CD_CloseDoor();
}

void F_MCICommand(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    char res[256];
    memset(res, 0, sizeof(res));
    Result.kind = VALUE_STRING;
    YYCreateString(&Result, res);
}

// ============================================================================
// Audio streams
// ============================================================================

void F_AudioCreateStream(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_CreateStream(YYGetString(arg, 0));
    }
}

void F_AudioDestroyStream(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    if (!g_fNoAudio)
    {
        Result.kind = VALUE_REAL;
        Result.val = (double)Audio_DestroyStream(YYGetInt32(arg, 0));
    }
}

// ============================================================================
// Function table registration (0x006f3430)
// ============================================================================

void InitSoundFunctions()
{
    Function_Add("sound_play", F_SoundPlay, 1, false);
    Function_Add("sound_loop", F_SoundLoop, 1, false);
    Function_Add("sound_stop", F_SoundStop, 1, false);
    Function_Add("sound_stop_all", F_SoundStopAll, 0, false);
    Function_Add("sound_isplaying", F_SoundIsPlaying, 1, false);
    Function_Add("sound_volume", F_SoundVolume, 2, false);
    Function_Add("sound_fade", F_SoundFade, 3, false);
    Function_Add("sound_pan", F_SoundPan, 2, false);
    Function_Add("sound_background_tempo", F_SoundBackgroundTempo, 1, false);
    Function_Add("sound_global_volume", F_SoundGlobalVolume, 1, false);
    Function_Add("sound_set_search_directory", F_SoundSetSearchDirectory, 1, false);
    Function_Add("sound_effect_set", F_SoundEffectSet, 2, true);
    Function_Add("sound_effect_chorus", F_SoundEffectChorus, 8, true);
    Function_Add("sound_effect_compressor", F_SoundEffectCompressor, 7, true);
    Function_Add("sound_effect_echo", F_SoundEffectEcho, 6, true);
    Function_Add("sound_effect_flanger", F_SoundEffectFlanger, 8, true);
    Function_Add("sound_effect_gargle", F_SoundEffectGargle, 3, true);
    Function_Add("sound_effect_equalizer", F_SoundEffectEqualizer, 4, true);
    Function_Add("sound_effect_reverb", F_SoundEffectReverb, 5, true);
    Function_Add("sound_3d_set_sound_position", F_Sound3DSetSoundPosition, 4, true);
    Function_Add("sound_3d_set_sound_velocity", F_Sound3DSetSoundVelocity, 4, true);
    Function_Add("sound_3d_set_sound_distance", F_Sound3DSetSoundDistance, 3, true);
    Function_Add("sound_3d_set_sound_cone", F_Sound3DSetSoundCone, 7, true);
    Function_Add("cd_init", F_CDInit, 0, true);
    Function_Add("cd_present", F_CDPresent, 0, true);
    Function_Add("cd_number", F_CDNumber, 0, true);
    Function_Add("cd_playing", F_CDPlaying, 0, true);
    Function_Add("cd_paused", F_CDPaused, 0, true);
    Function_Add("cd_track", F_CDTrack, 0, true);
    Function_Add("cd_length", F_CDLength, 0, true);
    Function_Add("cd_track_length", F_CDTrackLength, 1, true);
    Function_Add("cd_position", F_CDPosition, 0, true);
    Function_Add("cd_track_position", F_CDTrackPosition, 0, true);
    Function_Add("cd_play", F_CDPlay, 2, true);
    Function_Add("cd_stop", F_CDStop, 0, true);
    Function_Add("cd_pause", F_CDPause, 0, true);
    Function_Add("cd_resume", F_CDResume, 0, true);
    Function_Add("cd_set_position", F_CDSetPosition, 1, true);
    Function_Add("cd_set_track_position", F_CDSetTrackPosition, 1, true);
    Function_Add("cd_open_door", F_CDOpenDoor, 0, true);
    Function_Add("cd_close_door", F_CDCloseDoor, 0, true);
    Function_Add("MCI_command", F_MCICommand, 1, true);
    Function_Add("audio_listener_position", F_AudioSetListenerPosition, 3, true);
    Function_Add("audio_listener_velocity", F_AudioSetListenerVelocity, 3, true);
    Function_Add("audio_listener_orientation", F_AudioSetListenerOrientation, 6, true);
    Function_Add("audio_emitter_position", F_AudioSetEmitterPosition, 4, true);
    Function_Add("audio_emitter_velocity", F_AudioSetEmitterVelocity, 4, true);
    Function_Add("audio_system", F_AudioSystem, 0, true);
    Function_Add("audio_emitter_create", F_AudioCreateEmitter, 0, true);
    Function_Add("audio_emitter_free", F_AudioReleaseEmitter, 1, true);
    Function_Add("audio_play_sound", F_AudioPlaySound, 3, true);
    Function_Add("audio_play_sound_on", F_AudioPlaySoundOn, 4, true);
    Function_Add("audio_play_sound_at", F_AudioPlaySoundAt, 9, true);
    Function_Add("audio_falloff_set_model", F_Audio_SetFalloff, 1, true);
    Function_Add("audio_stop_sound", F_AudioStopSound, 1, true);
    Function_Add("audio_pause_sound", F_AudioPauseSound, 1, true);
    Function_Add("audio_resume_sound", F_AudioResumeSound, 1, true);
    Function_Add("audio_pause_all", F_AudioPauseAll, 0, true);
    Function_Add("audio_resume_all", F_AudioResumeAll, 0, true);
    Function_Add("audio_is_playing", F_AudioIsPlaying, 1, true);
    Function_Add("audio_is_paused", F_AudioIsPaused, 1, true);
    Function_Add("audio_exists", F_AudioExists, 1, true);
    Function_Add("audio_master_gain", F_AudioSetMasterGain, 1, true);
    Function_Add("audio_emitter_exists", F_AudioEmitterExists, 1, true);
    Function_Add("audio_get_type", F_AudioGetType, 1, true);
    Function_Add("audio_emitter_gain", F_AudioSetEmitterGain, 2, true);
    Function_Add("audio_emitter_pitch", F_AudioSetEmitterPitch, 2, true);
    Function_Add("audio_emitter_falloff", F_AudioSetEmitterFalloff, 4, true);
    Function_Add("audio_channel_num", F_AudioSetNumChannels, 1, true);
    Function_Add("audio_play_music", F_AudioPlayMusic, 2, false);
    Function_Add("audio_stop_music", F_AudioStopMusic, 0, true);
    Function_Add("audio_pause_music", F_AudioPauseMusic, 0, true);
    Function_Add("audio_resume_music", F_AudioResumeMusic, 0, true);
    Function_Add("audio_music_is_playing", F_AudioMusicIsPlaying, 0, true);
    Function_Add("audio_music_gain", F_AudioMusicGain, 2, true);
    Function_Add("audio_sound_gain", F_AudioSoundGain, 3, true);
    Function_Add("audio_sound_pitch", F_AudioSoundPitch, 2, true);
    Function_Add("audio_stop_all", F_AudioStopAll, 0, true);
    Function_Add("audio_sound_length", F_AudioSoundLength, 1, true);
    Function_Add("audio_emitter_get_gain", F_AudioGetEmitterGain, 1, true);
    Function_Add("audio_emitter_get_pitch", F_AudioGetEmitterPitch, 1, true);
    Function_Add("audio_emitter_get_x", F_AudioGetEmitterPositionX, 1, true);
    Function_Add("audio_emitter_get_y", F_AudioGetEmitterPositionY, 1, true);
    Function_Add("audio_emitter_get_z", F_AudioGetEmitterPositionZ, 1, true);
    Function_Add("audio_emitter_get_vx", F_AudioGetEmitterVelocityX, 1, true);
    Function_Add("audio_emitter_get_vy", F_AudioGetEmitterVelocityY, 1, true);
    Function_Add("audio_emitter_get_vz", F_AudioGetEmitterVelocityZ, 1, true);
    Function_Add("audio_listener_set_position", F_AudioSetListenerPositionN, 4, true);
    Function_Add("audio_listener_set_velocity", F_AudioSetListenerVelocityN, 4, true);
    Function_Add("audio_listener_set_orientation", F_AudioSetListenerOrientationN, 7, true);
    Function_Add("audio_listener_get_data", F_AudioGetListenerData, 1, true);
    Function_Add("audio_set_master_gain", F_AudioSetMasterGainN, 2, true);
    Function_Add("audio_get_master_gain", F_AudioGetMasterGainN, 1, true);
    Function_Add("audio_sound_get_gain", F_AudioGetSoundGain, 1, true);
    Function_Add("audio_sound_get_pitch", F_AudioGetSoundPitch, 1, true);
    Function_Add("audio_get_name", F_AudioGetName, 1, true);
    Function_Add("audio_sound_set_track_position", F_AudioSetTrackPos, 2, true);
    Function_Add("audio_sound_get_track_position", F_AudioGetTrackPos, 1, true);
    Function_Add("audio_group_load", F_Audio_LoadGroup, 1, false);
    Function_Add("audio_group_unload", F_Audio_UnloadGroup, 1, false);
    Function_Add("audio_group_is_loaded", F_Audio_GroupIsLoaded, 1, false);
    Function_Add("audio_group_load_progress", F_Audio_GroupLoadProgress, 1, false);
    Function_Add("audio_group_name", F_Audio_GroupName, 1, false);
    Function_Add("audio_group_stop_all", F_Audio_GroupStopAll, 1, false);
    Function_Add("audio_group_set_gain", F_Audio_GroupSetGain, 3, false);
    Function_Add("audio_create_buffer_sound", F_Audio_CreateBufferSound, 6, false);
    Function_Add("audio_free_buffer_sound", F_Audio_FreeBufferSound, 1, false);
    Function_Add("audio_create_play_queue", F_Audio_CreatePlayQueue, 3, false);
    Function_Add("audio_free_play_queue", F_Audio_FreePlayQueue, 0, false);
    Function_Add("audio_queue_sound", F_Audio_QueueSound, 4, false);
    Function_Add("audio_start_recording", F_Audio_StartRecording, 1, false);
    Function_Add("audio_stop_recording", F_Audio_StopRecording, 1, false);
    Function_Add("audio_get_recorder_count", F_Audio_GetRecorderCount, 0, false);
    Function_Add("audio_get_recorder_info", F_Audio_GetRecorderInfo, 1, false);
    Function_Add("audio_sound_get_listener_mask", F_AudioSoundGetListenerMask, 1, true);
    Function_Add("audio_sound_set_listener_mask", F_AudioSoundSetListenerMask, 2, true);
    Function_Add("audio_emitter_get_listener_mask", F_AudioEmitterGetListenerMask, 1, true);
    Function_Add("audio_emitter_set_listener_mask", F_AudioEmitterSetListenerMask, 2, true);
    Function_Add("audio_get_listener_mask", F_AudioGetListenerMask, 0, true);
    Function_Add("audio_set_listener_mask", F_AudioSetListenerMask, 1, true);
    Function_Add("audio_get_listener_info", F_AudioGetListenerInfo, 0, true);
    Function_Add("audio_get_listener_count", F_AudioGetListenerCount, 0, true);
    Function_Add("audio_create_sync_group", F_AudioCreateSyncGroup, 1, false);
    Function_Add("audio_destroy_sync_group", F_AudioDestroySyncGroup, 1, false);
    Function_Add("audio_play_in_sync_group", F_AudioPlayInSyncGroup, 4, false);
    Function_Add("audio_start_sync_group", F_AudioStartSyncGroup, 1, false);
    Function_Add("audio_pause_sync_group", F_AudioPauseSyncGroup, 1, false);
    Function_Add("audio_resume_sync_group", F_AudioResumeSyncGroup, 1, false);
    Function_Add("audio_stop_sync_group", F_AudioStopSyncGroup, 1, false);
    Function_Add("audio_sync_group_get_track_pos", F_AudioSyncGroupGetTrackPos, 1, false);
    Function_Add("audio_sync_group_debug", F_AudioSyncGroupDebug, 1, false);
    Function_Add("audio_sync_group_is_playing", F_AudioSyncGroupIsPlaying, 1, false);
    Function_Add("audio_create_stream", F_AudioCreateStream, 1, false);
    Function_Add("audio_destroy_stream", F_AudioDestroyStream, 1, false);
    Function_Add("audio_debug", F_AudioDebug, 1, false);
}
