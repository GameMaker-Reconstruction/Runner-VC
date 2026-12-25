#ifndef __OGGTHREAD_H__
#define __OGGTHREAD_H__

// ============================================================================
// Files/Sound/OggThread.h
// Background Ogg Vorbis decode worker thread (COggThread, 2100 bytes),
// synchronized multi-track mixer thread (COggSyncThread, 2160 bytes),
// in-memory Tremor callbacks, and sync timing debug helpers.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Thread.h"
#include "Platform/mutex.h"
#include "Files/Sound/OggChannel.h"

class cAudio_Sound;

// ============================================================================
// SWorkData (Files/Sound/OggThread.h:17, sizeof == 8)
// ============================================================================

struct SWorkData
{
    uint8         mRequestState;
    cAudio_Sound* mpRequestSound;
};

// ============================================================================
// COggThread (Files/Sound/OggThread.h:23, sizeof == 2100)
// ============================================================================

class COggThread
{
public:
    char          m_pszErrorMsg[2048];
    bool          m_bError;
    bool          m_bQuitRequest;
    bool          m_bCreated;
    SOggChannel*  m_pOggChannels;
    int           m_numChannels;
    int           m_threadIndex;
    SWorkData*    m_pWorkData;
    Mutex*        m_mutex;
    CThread       m_thread;
    volatile bool m_bThreadRunning;
    volatile bool m_bSuspended;

    COggThread();

    bool Create(int threadIndex, int threadCount, int numChannels);
    void Play_Sound(int iOggChannel, cAudio_Sound* pSound, bool bLoop, float fSeekTime, int listenerMask);
    void Stop_Sound(int iOggChannel);
    void PauseResume_Sound(int iOggChannel, bool bPause);
    void Seek_Sound(int iOggChannel, float fSeekTime);
    void Quit();
    void Suspend();
    void LogError(const char* format, ...);
    void ShowError();
    void Lock();
    void Unlock();
    void Tick();
    void CleanUp();
    bool StartThread();
    void WaitForThreadExit();
};

// ============================================================================
// COggSyncThread (Files/Sound/OggThread.h:72, sizeof == 2160)
// ============================================================================

class COggSyncThread
{
public:
    char          m_pszErrorMsg[2048];
    bool          m_bError;
    bool          m_bFatalError;
    bool          m_bQuitRequest;
    bool          m_bCreated;
    SOggChannel*  m_pOggChannels;
    int           m_numChannels;
    int           m_syncUsedChannels;
    int           m_threadIndex;
    int64         m_readSyncPos;
    int64         m_syncPos;
    int           m_outOfTimeFails;
    SWorkData*    m_pWorkData;
    Mutex*        m_mutex;
    CThread       m_thread;
    volatile bool m_bThreadRunning;
    volatile bool m_bSuspended;
    bool          m_bSyncThread;
    bool          m_bStopThread;
    bool          m_bStartThread;
    bool          m_bPauseThread;
    bool          m_bResumeThread;
    bool          m_bLooping;
    bool          m_bPlaying;
    char*         m_buffer;
    char*         m_pMixBuffer[2];
    ALuint        mMixBuffers[2];
    ALuint        mMixSource;
    int           m_mixBufferTarget;

    COggSyncThread();

    bool Create(int threadIndex, int threadCount, int numChannels, bool syncThread);
    void Play_Sound(int& iOggChannel, cAudio_Sound* pSound, bool bLoop, float fSeekTime, int listenerMask);
    void Stop_Sound(int iOggChannel);
    void PauseResume_Sound(int iOggChannel, bool bPause);
    void Seek_Sound(int iOggChannel, float fSeekTime);
    void Quit();
    void Suspend();
    void LogError(const char* format, ...);
    void ShowError();
    void Lock();
    void Unlock();
    bool Tick();
    void StartSyncGroup();
    void StopSyncGroup();
    void PauseSyncGroup();
    void ResumeSyncGroup();
    void MixData(void* data, int format, int size, int rate, float lastgain, float endgain);
    bool StartThread();
    void CleanUp();
    void WaitForThreadExit();
};

// ============================================================================
// In-memory Ogg Vorbis callbacks & sync timing debug API (OggThread.cpp)
// ============================================================================

extern ov_callbacks Ogg_ov_callbacks;

size_t ogg_read(void* ptr, size_t size, size_t count, void* pData);
int    ogg_seek(void* pData, ogg_int64_t offset, int whence);
int    ogg_close(void* pData);
long   ogg_tell(void* pData);

void   GetStreamInfo(cAudio_Sound* pSound);

void   UpdateTimingEvents(COggSyncThread* cot);
void   DrawTimingEvents(COggSyncThread* cot);
void   AddTimingEvent(COggSyncThread* cot, uint32 col, int64 start, int64 end);

#endif // __OGGTHREAD_H__
