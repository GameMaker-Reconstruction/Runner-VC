// ============================================================================
// Files/Sound/Linux/MP3.cpp
// Linux OpenAL background music bridge delegating OpenAL_*MP3* calls to
// a static COggStream instance.
// ============================================================================

#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/Sound/OggStream.h"
#include "Files/Sound/SoundHardware.h"

static COggStream s_oggStream;

void OpenAL_PlayMP3(const char* _pFilename, bool _loop)
{
    dbg_csol.Output("OpenAL_PlayMP3: %s\n", _pFilename);
    s_oggStream.PlayOgg(_pFilename, _loop);
}

void OpenAL_PauseMP3()
{
    s_oggStream.PauseOgg();
}

void OpenAL_ResumeMP3()
{
    s_oggStream.ResumeOgg();
}

void OpenAL_StopMP3()
{
    s_oggStream.StopOgg();
}

void OpenAL_MP3_SetVolume(float _vol)
{
    s_oggStream.OggSetVolume(_vol);
}

bool OpenAL_PlayingMP3()
{
    return s_oggStream.IsOggPlaying();
}

void OpenAL_Tick()
{
    s_oggStream.Tick();
}

void OpenAL_Init()
{
}

void OpenAL_Close()
{
    s_oggStream.Quit();
}

void OpenAL_Quit()
{
}

void OpenAL_Setup(IniFile* _pIni)
{
    (void)_pIni;
}
