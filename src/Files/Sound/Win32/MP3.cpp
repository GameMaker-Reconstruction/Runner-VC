// ============================================================================
// Files/Sound/Win32/MP3.cpp
// Win32 MCI (winmm) MP3 background music playback and OpenAL audio lifecycle
// bridge (OpenAL_Init / OpenAL_Quit / OpenAL_*MP3*).
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>

#ifdef PlaySound
#undef PlaySound
#endif

#include "Platform/common.h"
#include "Files/Base/Common.h"
#include "Files/Base/IniFile.h"
#include "Files/Sound/SoundHardware.h"

// External dependencies owned by Support / OpenAL / YYOpenAL layers
extern const char* GetFilePrePend();
extern float       g_MP3UpdateVolume;

extern "C" {
void alc_init(void);
void alc_deinit(void);
}

// ============================================================================
// Globals
// ============================================================================

char g_error[1024];
int  g_nMP3 = 0;

// ============================================================================
// MCI MP3 playback functions
// ============================================================================

void OpenAL_PauseMP3()
{
    char pCommand[1024];
    sprintf(pCommand, "pause MediaFile%d", g_nMP3);

    MCIERROR err = mciSendStringA(pCommand, NULL, 0, NULL);
    if (err != 0)
    {
        mciGetErrorStringA(err, g_error, sizeof(g_error));
        dbg_csol.Output("error pausing mp3 file - %s\n", g_error);
    }
}

void OpenAL_ResumeMP3()
{
    char pCommand[1024];
    sprintf(pCommand, "resume MediaFile%d", g_nMP3);

    MCIERROR err = mciSendStringA(pCommand, NULL, 0, NULL);
    if (err != 0)
    {
        mciGetErrorStringA(err, g_error, sizeof(g_error));
        dbg_csol.Output("error resuming mp3 file - %s\n", g_error);
    }
}

bool OpenAL_PlayingOrPausedMP3()
{
    char retString[1024];
    char pCommand[1024];

    retString[0] = '\0';
    sprintf(pCommand, "status MediaFile%d mode", g_nMP3);

    MCIERROR err = mciSendStringA(pCommand, retString, sizeof(retString), NULL);
    if (err != 0)
    {
        mciGetErrorStringA(err, g_error, sizeof(g_error));
        dbg_csol.Output("error getting mp3 status - %s\n", g_error);
    }

    return (_stricmp(retString, "playing") == 0) || (_stricmp(retString, "paused") == 0);
}

void OpenAL_StopMP3()
{
    char pCommand[1024];

    if (g_nMP3 != 0 && OpenAL_PlayingOrPausedMP3())
    {
        sprintf(pCommand, "seek MediaFile%d to start", g_nMP3);
        MCIERROR err = mciSendStringA(pCommand, NULL, 0, NULL);
        if (err != 0)
        {
            mciGetErrorStringA(err, g_error, sizeof(g_error));
            dbg_csol.Output("error stopping mp3 file seeking - %s\n", g_error);
        }

        sprintf(pCommand, "stop MediaFile%d", g_nMP3);
        err = mciSendStringA(pCommand, NULL, 0, NULL);
        if (err != 0)
        {
            mciGetErrorStringA(err, g_error, sizeof(g_error));
            dbg_csol.Output("error stopping mp3 - %s\n", g_error);
        }

        sprintf(pCommand, "close MediaFile%d", g_nMP3);
        err = mciSendStringA(pCommand, NULL, 0, NULL);
        if (err != 0)
        {
            mciGetErrorStringA(err, g_error, sizeof(g_error));
            dbg_csol.Output("error closing mp3 - %s\n", g_error);
        }

        g_nMP3 = 0;
    }
}

void OpenAL_MP3_SetVolume(float _vol)
{
    char pCommand[1024];

    if (g_nMP3 != 0)
    {
        int iVol = (int)(_vol * 1000.0f);
        sprintf(pCommand, "setaudio MediaFile%d volume to %d", g_nMP3, iVol);

        MCIERROR err = mciSendStringA(pCommand, NULL, 0, NULL);
        if (err != 0)
        {
            mciGetErrorStringA(err, g_error, sizeof(g_error));
            dbg_csol.Output("error setting mp3 volume to %g(%d) - %s\n", _vol, iVol, g_error);
        }
    }
}

bool OpenAL_PlayingMP3()
{
    char retString[1024];
    char pCommand[1024];

    retString[0] = '\0';
    sprintf(pCommand, "status MediaFile%d mode", g_nMP3);

    MCIERROR err = mciSendStringA(pCommand, retString, sizeof(retString), NULL);
    if (err != 0)
    {
        mciGetErrorStringA(err, g_error, sizeof(g_error));
        dbg_csol.Output("error getting mp3 status - %s\n", g_error);
    }

    return _stricmp(retString, "playing") == 0;
}

void OpenAL_Tick()
{
}

void OpenAL_Close()
{
}

void OpenAL_Quit()
{
    OpenAL_StopMP3();
    alc_deinit();
}

void OpenAL_Init()
{
    alc_init();
}

void OpenAL_Setup(IniFile* _pIni)
{
    (void)_pIni;
}

void OpenAL_PlayMP3(const char* _pFilename, bool _loop)
{
    char pCommand[1024];
    char _name[1024];

    if (_pFilename[0] == '\\' || _pFilename[0] == '/')
    {
        strcpy(_name, _pFilename);
    }
    else
    {
        strcpy(_name, GetFilePrePend());
        strcat(_name, _pFilename);
    }

    sprintf(pCommand, "open \"%s\" type mpegvideo alias MediaFile%d", _name, ++g_nMP3);
    MCIERROR err = mciSendStringA(pCommand, NULL, 0, NULL);
    if (err != 0)
    {
        mciGetErrorStringA(err, g_error, sizeof(g_error));
        dbg_csol.Output("error opening mp3 file %s - %s\n", _name, g_error);
    }

    sprintf(pCommand, "set MediaFile%d time format milliseconds", g_nMP3);
    err = mciSendStringA(pCommand, NULL, 0, NULL);
    if (err != 0)
    {
        mciGetErrorStringA(err, g_error, sizeof(g_error));
        dbg_csol.Output("error opening set file time format for %s - %s\n", _name, g_error);
    }

    sprintf(pCommand, "set MediaFile%d seek exactly on", g_nMP3);
    err = mciSendStringA(pCommand, NULL, 0, NULL);
    if (err != 0)
    {
        mciGetErrorStringA(err, g_error, sizeof(g_error));
        dbg_csol.Output("error opening set file seek exactly for %s - %s\n", _name, g_error);
    }

    if (_loop)
    {
        sprintf(pCommand, "play MediaFile%d repeat", g_nMP3);
    }
    else
    {
        sprintf(pCommand, "play MediaFile%d", g_nMP3);
    }

    err = mciSendStringA(pCommand, NULL, 0, NULL);
    if (err != 0)
    {
        mciGetErrorStringA(err, g_error, sizeof(g_error));
        dbg_csol.Output("error playing file for %s - %s\n", _name, g_error);
    }

    OpenAL_MP3_SetVolume(g_MP3UpdateVolume);
}
