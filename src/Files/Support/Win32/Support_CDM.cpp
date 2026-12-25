// ============================================================================
// Files/Support/Win32/Support_CDM.cpp
// Legacy Win32 MCI Audio CD playback routines.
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
#include <stdlib.h>
#include <string.h>

#include "Files/Base/Common.h"

static char MCI_Work[256];
static char MCI_Answer[256];
static char buffer[256];

void SendMCIString(const char* cmd)
{
    mciSendStringA(cmd, MCI_Answer, 20, NULL);
}

bool StrEQ(const char* a)
{
    return strcmp(MCI_Answer, a) == 0;
}

int MyStrToInt(const char* str)
{
    return atoi(str);
}

static char* Copy(char* str, int first, int count)
{
    if ((int)strlen(str) <= first)
    {
        buffer[0] = '\0';
        return buffer;
    }

    int i = 0;
    for (; i < count; ++i)
    {
        buffer[i] = str[first + i];
    }
    buffer[i] = '\0';
    return buffer;
}

void CD_Init()
{
    SendMCIString("close cdaudio");
    SendMCIString("open cdaudio");
}

bool CD_Present()
{
    SendMCIString("open cdaudio");
    SendMCIString("status cdaudio media present");
    return StrEQ("true");
}

int CD_NumberOfTracks()
{
    SendMCIString("open cdaudio");
    if (!CD_Present())
    {
        return 0;
    }
    SendMCIString("status cdaudio number of tracks");
    return MyStrToInt(MCI_Answer);
}

bool CD_Playing()
{
    SendMCIString("open cdaudio");
    if (!CD_Present())
    {
        return false;
    }
    SendMCIString("status cdaudio mode");
    return StrEQ("playing");
}

bool CD_Paused()
{
    SendMCIString("open cdaudio");
    if (CD_Present())
    {
        SendMCIString("status cdaudio mode");
        if (StrEQ("paused") || StrEQ("stopped"))
        {
            return true;
        }
    }
    return false;
}

int CD_Track()
{
    SendMCIString("open cdaudio");
    SendMCIString("set cdaudio time format tmsf wait");
    if (!CD_Present())
    {
        return 0;
    }
    SendMCIString("status cdaudio position");
    return MyStrToInt(Copy(MCI_Answer, 0, 2));
}

int CD_Length()
{
    int res = 0;
    SendMCIString("open cdaudio");
    SendMCIString("set cdaudio time format ms wait");
    if (CD_Present())
    {
        SendMCIString("status cdaudio length wait");
        res = MyStrToInt(MCI_Answer);
    }
    SendMCIString("set cdaudio time format tmsf wait");
    return res;
}

int CD_TrackLength(int track)
{
    int res = 0;
    SendMCIString("open cdaudio");
    if (track <= 0 || track > CD_NumberOfTracks())
    {
        return 0;
    }
    SendMCIString("set cdaudio time format milliseconds wait");
    if (CD_Present())
    {
        sprintf_s(MCI_Work, sizeof(MCI_Work), "status cdaudio length track %d", track);
        SendMCIString(MCI_Work);
        res = MyStrToInt(MCI_Answer);
    }
    SendMCIString("set cdaudio time format tmsf wait");
    return res;
}

int CD_Position()
{
    int res = 0;
    SendMCIString("open cdaudio");
    SendMCIString("set cdaudio time format milliseconds wait");
    if (CD_Present())
    {
        SendMCIString("status cdaudio position");
        res = MyStrToInt(MCI_Answer);
    }
    SendMCIString("set cdaudio time format tmsf wait");
    return res;
}

int CD_TrackPosition()
{
    SendMCIString("open cdaudio");
    SendMCIString("set cdaudio time format tmsf wait");
    if (!CD_Present())
    {
        return 0;
    }
    SendMCIString("status cdaudio position");
    int mins = MyStrToInt(Copy(MCI_Answer, 4, 2));
    int secs = MyStrToInt(Copy(MCI_Answer, 7, 2));
    return 1000 * (secs + 60 * mins);
}

void CD_Play(int start_track, int end_track)
{
    if (CD_Present())
    {
        SendMCIString("set cdaudio time format tmsf wait");
        if (end_track >= start_track)
        {
            if (start_track < 1)
            {
                start_track = 1;
            }
            if (end_track < CD_NumberOfTracks())
            {
                sprintf_s(MCI_Work, sizeof(MCI_Work), "play cdaudio from %d to %d", start_track, end_track + 1);
            }
            else
            {
                sprintf_s(MCI_Work, sizeof(MCI_Work), "play cdaudio from %d", start_track);
            }
            SendMCIString(MCI_Work);
        }
    }
}

void CD_Stop()
{
    if (CD_Present())
    {
        SendMCIString("stop cdaudio");
    }
}

void CD_Pause()
{
    if (CD_Present())
    {
        SendMCIString("pause cdaudio");
    }
}

void CD_Resume()
{
    if (CD_Present())
    {
        SendMCIString("play cdaudio");
    }
}

void CD_SetPosition(int pos)
{
    if (CD_Present())
    {
        SendMCIString("set cdaudio time format milliseconds wait");
        if (CD_Playing())
        {
            sprintf_s(MCI_Work, sizeof(MCI_Work), "play cdaudio from ");
        }
        else
        {
            sprintf_s(MCI_Work, sizeof(MCI_Work), "seek cdaudio to %d", pos);
        }
        SendMCIString(MCI_Work);
        SendMCIString("set cdaudio time format tmsf");
    }
}

void CD_SetTrackPosition(int pos)
{
    char temp[256];

    if (CD_Present() && CD_Track() > 0)
    {
        int track = CD_Track();
        sprintf_s(temp, sizeof(temp), "%d:%d:%d", track, pos / 60000, (pos % 60000) / 1000);
        SendMCIString("set cdaudio time format tmsf wait");
        if (CD_Playing())
        {
            strcpy_s(MCI_Work, sizeof(MCI_Work), "play cdaudio from ");
        }
        else
        {
            strcpy_s(MCI_Work, sizeof(MCI_Work), "seek cdaudio to ");
        }
        strcat_s(MCI_Work, sizeof(MCI_Work), temp);
        SendMCIString(MCI_Work);
        SendMCIString("set cdaudio time format tmsf");
    }
}

void CD_OpenDoor()
{
    SendMCIString("open cdaudio");
    SendMCIString("set cdaudio door open");
}

void CD_CloseDoor()
{
    SendMCIString("open cdaudio");
    SendMCIString("set cdaudio door closed");
}
