#ifndef __MAC_SOUNDCORE_H__
#define __MAC_SOUNDCORE_H__

// ============================================================================
// Files/Sound/Mac/SoundCore.h
// macOS Cocoa NSSound legacy WAV/MIDI/MP3 audio bridge declarations.
// ============================================================================

class IniFile;

void  Mac_InitAudio();
void  Mac_QuitAudio();
void* Mac_InitWAV(void* pData, int _size);
void  Mac_Play(void* pData, bool _loop);
void  Mac_Stop(void* pData);
void  Mac_WAV_SetVolume(void* pData, float _vol);
bool  Mac_Playing(void* pData);
void  Mac_PlayMP3(const char* _pFileName, bool _loop);
void  Mac_MP3_SetVolume(float _vol);
void  Mac_StopMP3();
void  Mac_PauseMP3();
void  Mac_ResumeMP3();
bool  Mac_PlayingMP3();
void  Mac_SetMasterVolume(float _vol);
void  Mac_Tick();
void  Mac_CloseAudio();
void  OpenAL_Setup(IniFile* _pIni);

#endif // __MAC_SOUNDCORE_H__
