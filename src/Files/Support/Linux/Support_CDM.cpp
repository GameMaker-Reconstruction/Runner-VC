// ============================================================================
// Files/Support/Linux/Support_CDM.cpp
// Legacy Audio CD playback platform stubs for Linux.
// ============================================================================

void CD_Init()
{
}

bool CD_Present()
{
    return true;
}

int CD_NumberOfTracks()
{
    return 0;
}

bool CD_Playing()
{
    return false;
}

bool CD_Paused()
{
    return false;
}

int CD_Track()
{
    return 0;
}

int CD_Length()
{
    return 0;
}

int CD_TrackLength(int track)
{
    (void)track;
    return 0;
}

int CD_Position()
{
    return 0;
}

int CD_TrackPosition()
{
    return 0;
}

void CD_Play(int start_track, int end_track)
{
    (void)start_track;
    (void)end_track;
}

void CD_Stop()
{
}

void CD_Pause()
{
}

void CD_Resume()
{
}

void CD_SetPosition(int pos)
{
    (void)pos;
}

void CD_SetTrackPosition(int pos)
{
    (void)pos;
}

void CD_OpenDoor()
{
}

void CD_CloseDoor()
{
}
