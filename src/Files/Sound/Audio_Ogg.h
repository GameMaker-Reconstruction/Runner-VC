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
    /* +0x0000 */ COggThread*        m_pOggThreads;
    /* +0x0004 */ cARRAY_OF_POINTERS m_apSyncOggThreads;
    /* +0x0014 */ int                m_numThreads;
    /* +0x0018 */ int                m_numChannels;
    /* +0x001c */ int                m_debugSyncGroup;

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

YY_LAYOUT_ASSERT(sizeof(COggAudio) == 32,                                "COggAudio size mismatch");
YY_LAYOUT_ASSERT(offsetof(COggAudio, m_pOggThreads)      == 0x00,        "COggAudio::m_pOggThreads offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggAudio, m_apSyncOggThreads) == 0x04,        "COggAudio::m_apSyncOggThreads offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggAudio, m_numThreads)       == 0x14,        "COggAudio::m_numThreads offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggAudio, m_numChannels)      == 0x18,        "COggAudio::m_numChannels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggAudio, m_debugSyncGroup)   == 0x1c,        "COggAudio::m_debugSyncGroup offset mismatch");

extern volatile bool g_bOggSuspendRequest;
extern char          g_szTestOggFile[1024];

#endif // __AUDIO_OGG_H__
