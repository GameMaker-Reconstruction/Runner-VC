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
    /* +0x0000 */ uint8         mRequestState;
    /* +0x0004 */ cAudio_Sound* mpRequestSound;
};

YY_LAYOUT_ASSERT(sizeof(SWorkData) == 8,                              "SWorkData size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWorkData, mRequestState)  == 0x00,         "SWorkData::mRequestState offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWorkData, mpRequestSound) == 0x04,         "SWorkData::mpRequestSound offset mismatch");

// ============================================================================
// COggThread (Files/Sound/OggThread.h:23, sizeof == 2100)
// ============================================================================

class COggThread
{
public:
    /* +0x0000 */ char          m_pszErrorMsg[2048];
    /* +0x0800 */ bool          m_bError;
    /* +0x0801 */ bool          m_bQuitRequest;
    /* +0x0802 */ bool          m_bCreated;
    /* +0x0804 */ SOggChannel*  m_pOggChannels;
    /* +0x0808 */ int           m_numChannels;
    /* +0x080c */ int           m_threadIndex;
    /* +0x0810 */ SWorkData*    m_pWorkData;
    /* +0x0814 */ Mutex*        m_mutex;
    /* +0x0818 */ CThread       m_thread;
    /* +0x0830 */ volatile bool m_bThreadRunning;
    /* +0x0831 */ volatile bool m_bSuspended;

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

YY_LAYOUT_ASSERT(sizeof(COggThread) == 2100,                             "COggThread size mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_pszErrorMsg)    == 0x000,        "COggThread::m_pszErrorMsg offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_bError)         == 0x800,        "COggThread::m_bError offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_bQuitRequest)   == 0x801,        "COggThread::m_bQuitRequest offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_bCreated)       == 0x802,        "COggThread::m_bCreated offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_pOggChannels)   == 0x804,        "COggThread::m_pOggChannels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_numChannels)    == 0x808,        "COggThread::m_numChannels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_threadIndex)    == 0x80c,        "COggThread::m_threadIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_pWorkData)      == 0x810,        "COggThread::m_pWorkData offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_mutex)          == 0x814,        "COggThread::m_mutex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_thread)         == 0x818,        "COggThread::m_thread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_bThreadRunning) == 0x830,        "COggThread::m_bThreadRunning offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggThread, m_bSuspended)     == 0x831,        "COggThread::m_bSuspended offset mismatch");

// ============================================================================
// COggSyncThread (Files/Sound/OggThread.h:72, sizeof == 2160)
// ============================================================================

class COggSyncThread
{
public:
    /* +0x0000 */ char          m_pszErrorMsg[2048];
    /* +0x0800 */ bool          m_bError;
    /* +0x0801 */ bool          m_bFatalError;
    /* +0x0802 */ bool          m_bQuitRequest;
    /* +0x0803 */ bool          m_bCreated;
    /* +0x0804 */ SOggChannel*  m_pOggChannels;
    /* +0x0808 */ int           m_numChannels;
    /* +0x080c */ int           m_syncUsedChannels;
    /* +0x0810 */ int           m_threadIndex;
    /* +0x0814 */ int64         m_readSyncPos;
    /* +0x081c */ int64         m_syncPos;
    /* +0x0824 */ int           m_outOfTimeFails;
    /* +0x0828 */ SWorkData*    m_pWorkData;
    /* +0x082c */ Mutex*        m_mutex;
    /* +0x0830 */ CThread       m_thread;
    /* +0x0848 */ volatile bool m_bThreadRunning;
    /* +0x0849 */ volatile bool m_bSuspended;
    /* +0x084a */ bool          m_bSyncThread;
    /* +0x084b */ bool          m_bStopThread;
    /* +0x084c */ bool          m_bStartThread;
    /* +0x084d */ bool          m_bPauseThread;
    /* +0x084e */ bool          m_bResumeThread;
    /* +0x084f */ bool          m_bLooping;
    /* +0x0850 */ bool          m_bPlaying;
    /* +0x0854 */ char*         m_buffer;
    /* +0x0858 */ char*         m_pMixBuffer[2];
    /* +0x0860 */ ALuint        mMixBuffers[2];
    /* +0x0868 */ ALuint        mMixSource;
    /* +0x086c */ int           m_mixBufferTarget;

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

YY_LAYOUT_ASSERT(sizeof(COggSyncThread) == 2160,                             "COggSyncThread size mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_pszErrorMsg)      == 0x000,      "COggSyncThread::m_pszErrorMsg offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bError)           == 0x800,      "COggSyncThread::m_bError offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bFatalError)      == 0x801,      "COggSyncThread::m_bFatalError offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bQuitRequest)     == 0x802,      "COggSyncThread::m_bQuitRequest offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bCreated)         == 0x803,      "COggSyncThread::m_bCreated offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_pOggChannels)     == 0x804,      "COggSyncThread::m_pOggChannels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_numChannels)      == 0x808,      "COggSyncThread::m_numChannels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_syncUsedChannels) == 0x80c,      "COggSyncThread::m_syncUsedChannels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_threadIndex)      == 0x810,      "COggSyncThread::m_threadIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_readSyncPos)      == 0x814,      "COggSyncThread::m_readSyncPos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_syncPos)          == 0x81c,      "COggSyncThread::m_syncPos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_outOfTimeFails)   == 0x824,      "COggSyncThread::m_outOfTimeFails offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_pWorkData)        == 0x828,      "COggSyncThread::m_pWorkData offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_mutex)            == 0x82c,      "COggSyncThread::m_mutex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_thread)           == 0x830,      "COggSyncThread::m_thread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bThreadRunning)   == 0x848,      "COggSyncThread::m_bThreadRunning offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bSuspended)       == 0x849,      "COggSyncThread::m_bSuspended offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bSyncThread)      == 0x84a,      "COggSyncThread::m_bSyncThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bStopThread)      == 0x84b,      "COggSyncThread::m_bStopThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bStartThread)     == 0x84c,      "COggSyncThread::m_bStartThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bPauseThread)     == 0x84d,      "COggSyncThread::m_bPauseThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bResumeThread)    == 0x84e,      "COggSyncThread::m_bResumeThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bLooping)         == 0x84f,      "COggSyncThread::m_bLooping offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_bPlaying)         == 0x850,      "COggSyncThread::m_bPlaying offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_buffer)           == 0x854,      "COggSyncThread::m_buffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_pMixBuffer)       == 0x858,      "COggSyncThread::m_pMixBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, mMixBuffers)        == 0x860,      "COggSyncThread::mMixBuffers offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, mMixSource)         == 0x868,      "COggSyncThread::mMixSource offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggSyncThread, m_mixBufferTarget)  == 0x86c,      "COggSyncThread::m_mixBufferTarget offset mismatch");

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
