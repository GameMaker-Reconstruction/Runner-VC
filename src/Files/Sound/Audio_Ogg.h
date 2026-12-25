#ifndef __AUDIO_OGG_H__
#define __AUDIO_OGG_H__

// ============================================================================
// Files/Sound/Audio_Ogg.h
// Ogg Vorbis streaming & sync-group audio manager (COggAudio, 32 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Platform/cARRAY_CLASS.h"
#include "Files/Sound/OggThread.h"

class CNoise;
class cAudio_Sound;

// ============================================================================
// COggAudio (Files/Sound/Audio_Ogg.h:13, sizeof == 32)
// ============================================================================

class COggAudio
{
public:
    COggThread*        m_pOggThreads;
    cARRAY_OF_POINTERS m_apSyncOggThreads;
    int                m_numThreads;
    int                m_numChannels;
    int                m_debugSyncGroup;

    COggThread*  GetThreadForChannel(int channelIndex, int& iOggChannel);

    COggAudio();

    void         Init(int numThreads, int numChannels);
    int          Create_SyncThread(bool looping);
    void         Delete_SyncThread(int threadId);
    int          Play_Sound(int channelIndex, cAudio_Sound* pSound, bool bLoop, float fSeekTime, int listenerMask, int syncThreadId);
    void         Stop_Sound(int channelIndex);
    void         Pause_Sound(int channelIndex);
    void         Resume_Sound(int channelIndex);
    void         Seek_Sound(int channelIndex, float fSeekTime);
    void         CalcSoundInfo(cAudio_Sound* pSound);
    void         Quit();
    void         Tick(cARRAY_CLASS<CNoise*>* pPlayingSounds);
    uint32       DecompressOgg(cAudio_Sound* pSound);
    void         Suspend();
    void         Unsuspend();
    SOggChannel* GetOggChannel(int channelIndex, int sync_group_id);
    void         StartSyncGroup(int sync_group_id);
    void         StopSyncGroup(int sync_group_id);
    void         PauseSyncGroup(int sync_group_id);
    void         ResumeSyncGroup(int sync_group_id);
    float        GetSyncGroupTrackPos(int sync_group_id);
    bool         IsSyncGroupPlaying(int sync_group_id);
    void         DebugSyncGroup(int sync_group_id);
    void         SyncDrawDebug();
};

extern volatile bool g_bOggSuspendRequest;
extern char          g_szTestOggFile[1024];

#endif // __AUDIO_OGG_H__
