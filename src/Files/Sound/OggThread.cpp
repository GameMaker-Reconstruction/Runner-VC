// ============================================================================
// Files/Sound/OggThread.cpp
// Background Ogg Vorbis decode worker thread (COggThread), synchronized
// multi-track mixer thread (COggSyncThread), in-memory Tremor callbacks,
// stream metadata inspection, and sync timing debug helpers.
// ============================================================================

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/LoadSave.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Graphics/Graphics_Window.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Sound/OggThread.h"
#include "Files/Sound/Audio_Ogg.h"
#include "Files/Sound/Audio_Main.h"

// ============================================================================
// Internal sync timing debug event (Files/Sound/OggThread.cpp, sizeof == 24)
// ============================================================================

struct STimingEvent
{
    /* +0x0000 */ uint32        m_colour;
    /* +0x0004 */ int64         m_start;
    /* +0x000c */ int64         m_end;
    /* +0x0014 */ STimingEvent* m_pNext;
};

YY_LAYOUT_ASSERT(sizeof(STimingEvent) == 24,                        "STimingEvent size mismatch");
YY_LAYOUT_ASSERT(offsetof(STimingEvent, m_colour) == 0x00,          "STimingEvent::m_colour offset mismatch");
YY_LAYOUT_ASSERT(offsetof(STimingEvent, m_start)  == 0x04,          "STimingEvent::m_start offset mismatch");
YY_LAYOUT_ASSERT(offsetof(STimingEvent, m_end)    == 0x0c,          "STimingEvent::m_end offset mismatch");
YY_LAYOUT_ASSERT(offsetof(STimingEvent, m_pNext)  == 0x14,          "STimingEvent::m_pNext offset mismatch");

STimingEvent* g_head = NULL;

static const int kOggDecodeChunkSize = 0x4000; // 16384 bytes

// ============================================================================
// In-memory Tremor ov_callbacks
// ============================================================================

size_t ogg_read(void* ptr, size_t size, size_t count, void* pData)
{
    SOggChannel*  pChan  = (SOggChannel*)pData;
    cAudio_Sound* pSound = pChan->mpSound;
    size_t bytes = size * count;
    int remaining = (int)(pSound->m_dataSize - pChan->mStreamPos);
    if ((int)bytes > remaining)
    {
        bytes = (size_t)remaining;
    }
    memcpy(ptr, pSound->m_pOggData + pChan->mStreamPos, bytes);
    pChan->mStreamPos += (uint32)bytes;
    return bytes;
}

int ogg_seek(void* pData, ogg_int64_t offset, int whence)
{
    SOggChannel*  pChan  = (SOggChannel*)pData;
    cAudio_Sound* pSound = pChan->mpSound;
    uint32 newPos = 0;

    switch (whence)
    {
    case SEEK_SET:
        newPos = (uint32)offset;
        pChan->mStreamPos = newPos;
        break;
    case SEEK_CUR:
        newPos = pChan->mStreamPos + (uint32)offset;
        pChan->mStreamPos = newPos;
        break;
    case SEEK_END:
        newPos = pSound->m_dataSize - (uint32)offset;
        pChan->mStreamPos = newPos;
        break;
    default:
        return -1;
    }

    if (newPos > pSound->m_dataSize)
    {
        pChan->mStreamPos = pSound->m_dataSize;
        return -1;
    }
    return 0;
}

int ogg_close(void* pData)
{
    (void)pData;
    return 0;
}

long ogg_tell(void* pData)
{
    SOggChannel* pChan = (SOggChannel*)pData;
    return (long)pChan->mStreamPos;
}

ov_callbacks Ogg_ov_callbacks =
{
    ogg_read,
    ogg_seek,
    ogg_close,
    ogg_tell,
};

// ============================================================================
// Local helpers & worker thread routines
// ============================================================================

static void ogg_close_channel(SOggChannel* pOC)
{
    if (pOC->mStreamState != eSS_Closed)
    {
        alSourceStop(pOC->mSource);
        ALint queued = 0;
        alGetSourcei(pOC->mSource, AL_BUFFERS_QUEUED, &queued);
        while (queued-- > 0)
        {
            ALuint buf = 0;
            alSourceUnqueueBuffers(pOC->mSource, 1, &buf);
        }
        ov_clear(&pOC->mOggStream);
        pOC->mStreamState = eSS_Closed;
        pOC->mQueueCount  = 0;
    }
}

static int ogg_decode_buffer(SOggChannel* pOC, COggThread* pOT, ALuint alBuffer, bool bLoop)
{
    int   totalBytes = 0;
    int   bitstream  = 0;
    char* pBufBase   = pOC->m_pDecode[pOC->m_buffer];
    int   bytesReq   = kOggDecodeChunkSize;

    while (totalBytes < kOggDecodeChunkSize)
    {
        long bytes = ov_read(&pOC->mOggStream, pBufBase + totalBytes, bytesReq, &bitstream);
        if (bytes > 0)
        {
            totalBytes += (int)bytes;
            bytesReq    = kOggDecodeChunkSize - totalBytes;
        }
        else if (bytes < 0)
        {
            pOT->LogError("ov_read error: %d\n", (int)bytes);
            totalBytes = 0;
            break;
        }
        else
        {
            if (bLoop)
            {
                int seekRes = ov_raw_seek(&pOC->mOggStream, 0);
                if (seekRes == 0)
                {
                    continue;
                }
                pOT->LogError("ov_raw_seek error %d\n", seekRes);
            }
            break;
        }
    }

    if (totalBytes > 0)
    {
        ALenum format = (pOC->mpVorbisInfo->channels == 1) ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;
        alBufferData(alBuffer, format, pBufBase, totalBytes, (ALsizei)pOC->mpVorbisInfo->rate);
    }

    pOC->m_buffer ^= 1;
    return totalBytes;
}

static int ogg_sync_decode_buffer(SOggChannel* pOC, COggSyncThread* pOT, ALuint alBuffer, bool bLoop)
{
    (void)alBuffer;
    int   totalBytes = 0;
    int   bitstream  = 0;
    char* pBufBase   = pOC->m_pDecode[pOC->m_buffer];
    int   bytesReq   = kOggDecodeChunkSize;

    while (totalBytes < kOggDecodeChunkSize)
    {
        long bytes = ov_read(&pOC->mOggStream, pBufBase + totalBytes, bytesReq, &bitstream);
        if (bytes > 0)
        {
            totalBytes += (int)bytes;
            bytesReq    = kOggDecodeChunkSize - totalBytes;
        }
        else if (bytes < 0)
        {
            pOT->LogError("ov_read error: %d\n", (int)bytes);
            totalBytes = 0;
            break;
        }
        else
        {
            if (bLoop)
            {
                int seekRes = ov_raw_seek(&pOC->mOggStream, 0);
                if (seekRes == 0)
                {
                    continue;
                }
                pOT->LogError("ov_raw_seek error %d\n", seekRes);
            }
            break;
        }
    }

    if (totalBytes > 0)
    {
        float endGain = pOC->mpSound->m_Gain;
        pOT->MixData(pBufBase, 0, totalBytes, 0, pOC->mLastGain, endGain);
        pOC->mLastGain = endGain;
    }

    pOC->m_buffer ^= 1;
    return totalBytes;
}

static void ogg_update_streams(SOggChannel* pOggChannels, int nChannels, int nBuffersToDecode, COggSyncThread* pOggThread, bool bLoop)
{
    (void)nBuffersToDecode;
    for (int i = 0; i < nChannels; ++i)
    {
        SOggChannel* pOC = &pOggChannels[i];
        ogg_int64_t pos = pOggThread->m_syncPos % pOC->mSyncLen;

        if ((pOC->mLastGain >= 0.01f || pOC->mpSound->m_Gain >= 0.01f) && pOC->mbPlaying)
        {
            ++pOC->mQueueCount;
            if (ov_pcm_tell(&pOC->mOggStream) != pos)
            {
                ov_pcm_seek(&pOC->mOggStream, pos);
            }

            if (ogg_sync_decode_buffer(pOC, pOggThread, 0, bLoop) <= 0)
            {
                pOC->mStreamState = eSS_Finished;
            }

            if (pOC->mStreamState == eSS_Finished)
            {
                ov_clear(&pOC->mOggStream);
                pOC->mStreamState = eSS_Closed;
                pOC->mQueueCount  = 0;
                pOggThread->Lock();
                pOC->mbPlaying = false;
                pOggThread->Unlock();
            }
        }
    }
}

void GetStreamInfo(cAudio_Sound* pSound)
{
    SOggChannel channel;
    channel.mpSound    = pSound;
    channel.mStreamPos = 0;

    if (pSound->m_bStreamed)
    {
        const char* pFilePath = pSound->m_pszFilePath;
        if (pFilePath == NULL)
        {
            char szPath[1024];
            LoadSave::_GetBundleFileName(szPath, sizeof(szPath), pSound->m_pFilename);
            if (!LoadSave::BundleFileExists(szPath))
            {
                dbg_csol.Output("can't find file for %s at %s\n", pSound->m_pFilename, szPath);
                return;
            }
            if (pSound->m_pszFilePath != NULL)
            {
                YYFree(pSound->m_pszFilePath);
            }
            pSound->m_pszFilePath = (char*)YYStrDup(szPath);
            pFilePath = pSound->m_pszFilePath;
        }

        FILE* fp = fopen(pFilePath, "rb");
        if (fp == NULL)
        {
            return;
        }
        if (ov_open(fp, &channel.mOggStream, NULL, 0) != 0)
        {
            fclose(fp);
            return;
        }
    }
    else
    {
        channel.mStreamPos = 0;
        if (ov_open_callbacks(&channel, &channel.mOggStream, NULL, 0, Ogg_ov_callbacks) != 0)
        {
            return;
        }
    }

    vorbis_info* pInfo = ov_info(&channel.mOggStream, -1);
    ogg_int64_t totalPcm = ov_pcm_total(&channel.mOggStream, -1);

    if (totalPcm != -131) // OV_EINVAL
    {
        pSound->m_fLengthInSeconds = (float)totalPcm / (float)pInfo->rate;
    }
    else
    {
        pSound->m_fLengthInSeconds = 0.0f;
    }
    pSound->m_Rate        = (int)pInfo->rate;
    pSound->m_Channels    = pInfo->channels;
    pSound->m_DecodedSize = totalPcm;

    ogg_close_channel(&channel);
}

static void* ogg_thread_func(void* pArg)
{
    CThread*    pThread    = (CThread*)pArg;
    COggThread* pOggThread = (COggThread*)pThread->m_pFunctionArg;

    while (true)
    {
        int64 startTime = Timing_Time();
        pOggThread->m_bSuspended = g_bOggSuspendRequest;

        if (!pOggThread->m_bSuspended)
        {
            pOggThread->Lock();
            bool bQuit = pOggThread->m_bQuitRequest;
            for (int i = 0; i < pOggThread->m_numChannels; ++i)
            {
                SOggChannel& ch = pOggThread->m_pOggChannels[i];
                pOggThread->m_pWorkData[i].mRequestState = ch.mRequestState;
                ch.mpSound      = ch.mpRequestSound;
                ch.mSeekTime    = (int)(ch.mfSeekRequestTime * 1000.0f);
                ch.mRequestState = eOGG_None;
            }
            pOggThread->Unlock();

            if (bQuit)
            {
                break;
            }

            for (int i = 0; i < pOggThread->m_numChannels; ++i)
            {
                SOggChannel* pOC = &pOggThread->m_pOggChannels[i];
                uint8 req = pOggThread->m_pWorkData[i].mRequestState;

                if (req == eOGG_None && pOC->mStreamState == eSS_Closed)
                {
                    continue;
                }

                if (((req & eOGG_Play) != 0 || req == eOGG_Stop) && pOC->mStreamState != eSS_Closed)
                {
                    ogg_close_channel(pOC);
                    if (req == eOGG_Stop)
                    {
                        pOggThread->Lock();
                        pOC->mbPlaying = false;
                        pOggThread->Unlock();
                    }
                }

                if ((req & eOGG_Play) != 0)
                {
                    int seekMs = ((req & eOGG_Seek) != 0) ? pOC->mSeekTime : 0;
                    bool bLoop = ((req & eOGG_Loop) != 0);
                    bool bOpened = true;

                    if (pOC->mpSound->m_bStreamed)
                    {
                        FILE* fp = fopen(pOC->mpSound->m_pszFilePath, "rb");
                        if (fp == NULL)
                        {
                            if (pOggThread != NULL)
                            {
                                pOggThread->LogError("Could not open Ogg file %s\n", pOC->mpSound->m_pszFilePath);
                            }
                            bOpened = false;
                        }
                        else
                        {
                            int err = ov_open(fp, &pOC->mOggStream, NULL, 0);
                            if (err != 0)
                            {
                                fclose(fp);
                                if (pOggThread != NULL)
                                {
                                    pOggThread->LogError("ov_open error %d\n", err);
                                }
                                bOpened = false;
                            }
                        }
                    }
                    else
                    {
                        pOC->mStreamPos = 0;
                        int err = ov_open_callbacks(pOC, &pOC->mOggStream, NULL, 0, Ogg_ov_callbacks);
                        if (err != 0)
                        {
                            if (pOggThread != NULL)
                            {
                                pOggThread->LogError("ov_open_callbacks error %d\n", err);
                            }
                            bOpened = false;
                        }
                    }

                    if (bOpened)
                    {
                        pOC->mStreamState = bLoop ? eSS_OpenLoop : eSS_Open;
                        pOC->mpVorbisInfo = ov_info(&pOC->mOggStream, -1);
                        pOC->mQueueCount  = 0;

                        alSourcei(pOC->mSource, AL_BUFFER, 0);
                        ALenum err = alGetError();
                        if (err != AL_NO_ERROR)
                        {
                            pOggThread->LogError("AL Error %x detaching buffer", err);
                        }

                        alSourcei(pOC->mSource, AL_LOOPING, AL_FALSE);
                        err = alGetError();
                        if (err != AL_NO_ERROR)
                        {
                            pOggThread->LogError("AL Error %x set looping to false", err);
                        }

                        if (seekMs > 0)
                        {
                            ov_time_seek(&pOC->mOggStream, (ogg_int64_t)seekMs);
                        }

                        pOC->m_buffer = 0;
                        if (ogg_decode_buffer(pOC, pOggThread, pOC->mBuffers[0], bLoop) > 0)
                        {
                            int nQueued = 1;
                            if (ogg_decode_buffer(pOC, pOggThread, pOC->mBuffers[1], bLoop) > 0)
                            {
                                nQueued = 2;
                            }
                            alSourceQueueBuffers(pOC->mSource, nQueued, pOC->mBuffers);
                            alcSetListenerMask((uint32)pOC->mListenerMask);
                            alSourcePlay(pOC->mSource);
                        }
                        else
                        {
                            ogg_close_channel(pOC);
                            pOggThread->Lock();
                            pOC->mbPlaying = false;
                            pOggThread->Unlock();
                        }
                    }
                }
                else if ((req & eOGG_Seek) != 0 && pOC->mStreamState != eSS_Closed)
                {
                    ALint prevState = 0;
                    alGetSourcei(pOC->mSource, AL_SOURCE_STATE, &prevState);
                    alSourceStop(pOC->mSource);

                    ALint queued = 0;
                    alGetSourcei(pOC->mSource, AL_BUFFERS_QUEUED, &queued);
                    while (queued-- > 0)
                    {
                        ALuint buf = 0;
                        alSourceUnqueueBuffers(pOC->mSource, 1, &buf);
                    }

                    pOC->mQueueCount = 0;
                    ov_time_seek(&pOC->mOggStream, (ogg_int64_t)pOC->mSeekTime);
                    pOC->m_buffer = 0;

                    bool bLoop = (pOC->mStreamState == eSS_OpenLoop);
                    if (ogg_decode_buffer(pOC, pOggThread, pOC->mBuffers[0], bLoop) > 0)
                    {
                        int nQueued = 1;
                        if (ogg_decode_buffer(pOC, pOggThread, pOC->mBuffers[1], bLoop) > 0)
                        {
                            nQueued = 2;
                        }
                        alSourceQueueBuffers(pOC->mSource, nQueued, pOC->mBuffers);
                        alSourcePlay(pOC->mSource);
                        alSourcef(pOC->mSource, AL_SAMPLE_OFFSET, 0.0f);
                        if (prevState == AL_PAUSED)
                        {
                            alSourcePause(pOC->mSource);
                        }
                    }
                    else
                    {
                        ogg_close_channel(pOC);
                        pOggThread->Lock();
                        pOC->mbPlaying = false;
                        pOggThread->Unlock();
                    }
                }

                if (pOC->mStreamState != eSS_Closed)
                {
                    ALint processed = 0;
                    alGetSourcei(pOC->mSource, AL_BUFFERS_PROCESSED, &processed);
                    while (processed-- > 0)
                    {
                        ALuint buf = 0;
                        alSourceUnqueueBuffers(pOC->mSource, 1, &buf);
                        ++pOC->mQueueCount;
                        bool bLoop = (pOC->mStreamState == eSS_OpenLoop);
                        if (ogg_decode_buffer(pOC, pOggThread, buf, bLoop) > 0)
                        {
                            alSourceQueueBuffers(pOC->mSource, 1, &buf);
                        }
                        else
                        {
                            pOC->mStreamState = eSS_Finished;
                        }
                    }

                    ALint state = 0;
                    alGetSourcei(pOC->mSource, AL_SOURCE_STATE, &state);
                    if (state == AL_STOPPED)
                    {
                        if (pOC->mStreamState == eSS_Finished)
                        {
                            ogg_close_channel(pOC);
                            pOggThread->Lock();
                            pOC->mbPlaying = false;
                            pOggThread->Unlock();
                        }
                        else
                        {
                            alSourcePlay(pOC->mSource);
                        }
                    }
                }
            }
        }

        int elapsedMs = (int)((double)(Timing_Time() - startTime) * 0.001);
        if (16 - elapsedMs > 0)
        {
            CThread::Sleep(16 - elapsedMs);
        }
    }

    pOggThread->Lock();
    for (int i = 0; i < pOggThread->m_numChannels; ++i)
    {
        SOggChannel* pOC = &pOggThread->m_pOggChannels[i];
        if (pOC->mStreamState != eSS_Closed)
        {
            ogg_close_channel(pOC);
            pOC->mbPlaying = false;
        }
    }
    pOggThread->Unlock();

    pOggThread->m_bThreadRunning = false;
    return NULL;
}

static void* ogg_sync_thread_func(void* pArg)
{
    CThread*        pThread = (CThread*)pArg;
    COggSyncThread* pSync   = (COggSyncThread*)pThread->m_pFunctionArg;

    int     activeCount = 0;
    ALsizei freq        = -1;
    ALenum  format      = -1;

    while (true)
    {
        int64 startTime = Timing_Time();
        pSync->m_bSuspended = g_bOggSuspendRequest;

        if (!pSync->m_bSuspended)
        {
            pSync->Lock();
            bool bFatal  = pSync->m_bFatalError;
            bool bQuit   = pSync->m_bQuitRequest;
            bool bStart  = pSync->m_bStartThread;
            bool bStop   = pSync->m_bStopThread;
            bool bPause  = pSync->m_bPauseThread;
            bool bResume = pSync->m_bResumeThread;
            pSync->m_bStopThread   = false;
            pSync->m_bStartThread  = false;
            pSync->m_bPauseThread  = false;
            pSync->m_bResumeThread = false;

            for (int i = 0; i < pSync->m_numChannels; ++i)
            {
                SOggChannel& ch = pSync->m_pOggChannels[i];
                pSync->m_pWorkData[i].mRequestState = ch.mRequestState;
                ch.mpSound       = ch.mpRequestSound;
                ch.mSeekTime     = (int)(ch.mfSeekRequestTime * 1000.0f);
                ch.mRequestState = eOGG_None;
            }
            pSync->Unlock();

            if (bQuit || bFatal)
            {
                break;
            }

            ALint sourceState = 0;
            alGetSourcei(pSync->mMixSource, AL_SOURCE_STATE, &sourceState);

            if (bStart)
            {
                if (sourceState == AL_PLAYING)
                {
                    pSync->LogError("OggSyncThread already playing, ignoring new play request\n");
                    continue;
                }

                memset(pSync->m_pMixBuffer[0], 0, kOggDecodeChunkSize);
                memset(pSync->m_pMixBuffer[1], 0, kOggDecodeChunkSize);
                pSync->m_syncPos = 0;

                for (int i = 0; i < pSync->m_numChannels; ++i)
                {
                    if (pSync->m_pOggChannels[i].mpRequestSound != NULL)
                    {
                        pSync->m_pOggChannels[i].mpSound = pSync->m_pOggChannels[i].mpRequestSound;
                        activeCount = i + 1;
                    }
                }

                pSync->m_mixBufferTarget = 0;
                bool bOpenFailed = false;
                for (int i = 0; i < activeCount; ++i)
                {
                    SOggChannel* pOC = &pSync->m_pOggChannels[i];
                    cAudio_Sound* pSound = pOC->mpSound;
                    pOC->mLastGain = pSound->m_Gain;

                    if (pSound->m_bStreamed)
                    {
                        FILE* fp = fopen(pSound->m_pszFilePath, "rb");
                        if (fp == NULL)
                        {
                            bOpenFailed = true;
                            break;
                        }
                        if (ov_open(fp, &pOC->mOggStream, NULL, 0) != 0)
                        {
                            fclose(fp);
                            bOpenFailed = true;
                            break;
                        }
                    }
                    else
                    {
                        pOC->mStreamPos = 0;
                        if (ov_open_callbacks(pOC, &pOC->mOggStream, NULL, 0, Ogg_ov_callbacks) != 0)
                        {
                            bOpenFailed = true;
                            break;
                        }
                    }

                    pOC->mStreamState = eSS_OpenLoop;
                    pOC->mpVorbisInfo = ov_info(&pOC->mOggStream, -1);
                    pOC->mQueueCount  = 0;
                    pOC->mSyncLen     = ov_pcm_total(&pOC->mOggStream, -1);
                    pOC->m_buffer     = 0;

                    if (pSound->m_Gain >= 0.01f)
                    {
                        if (ogg_sync_decode_buffer(pOC, pSync, 0, true) <= 0)
                        {
                            if (pOC->mStreamState != eSS_Closed)
                            {
                                ov_clear(&pOC->mOggStream);
                                pOC->mStreamState = eSS_Closed;
                                pOC->mQueueCount  = 0;
                            }
                            pSync->Lock();
                            pOC->mbPlaying = false;
                            pSync->Unlock();
                        }
                    }
                }

                if (bOpenFailed)
                {
                    pSync->LogError("failed to open stream file!");
                    pSync->Lock();
                    pSync->m_bFatalError = true;
                    pSync->Unlock();
                    continue;
                }

                if (pSync->m_bLooping)
                {
                    ov_pcm_total(&pSync->m_pOggChannels[0].mOggStream, -1);
                }

                vorbis_info* pInfo0 = pSync->m_pOggChannels[0].mpVorbisInfo;
                format = (pInfo0->channels == 1) ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;
                freq   = (ALsizei)pInfo0->rate;

                alBufferData(pSync->mMixBuffers[0], format, pSync->m_pMixBuffer[0], kOggDecodeChunkSize, freq);
                int samplesPerChunk = kOggDecodeChunkSize / (2 * pInfo0->channels);
                pSync->m_syncPos     += samplesPerChunk;
                pSync->m_readSyncPos  = pSync->m_syncPos;

                pSync->m_mixBufferTarget = 1;
                ogg_update_streams(pSync->m_pOggChannels, activeCount, 1, pSync, pSync->m_bLooping);
                alBufferData(pSync->mMixBuffers[1], format, pSync->m_pMixBuffer[1], kOggDecodeChunkSize, freq);
                pSync->m_syncPos     += kOggDecodeChunkSize / (2 * pSync->m_pOggChannels[0].mpVorbisInfo->channels);

                alSourceQueueBuffers(pSync->mMixSource, 2, pSync->mMixBuffers);
                pSync->m_readSyncPos = pSync->m_syncPos;
                alSourcePlay(pSync->mMixSource);
                alSourcef(pSync->mMixSource, AL_GAIN, 1.0f);
                pSync->m_mixBufferTarget = 0;
            }

            bool bStarved = false;
            if (bStop)
            {
                alSourceStop(pSync->mMixSource);
                ALint queued = 0;
                alGetSourcei(pSync->mMixSource, AL_BUFFERS_QUEUED, &queued);
                while (queued-- > 0)
                {
                    ALuint buf = 0;
                    alSourceUnqueueBuffers(pSync->mMixSource, 1, &buf);
                }
                activeCount = 0;
                bStarved    = false;
            }
            else if (activeCount > 0 && sourceState == AL_STOPPED)
            {
                bStarved = true;
            }

            if (sourceState == AL_PLAYING || bStarved)
            {
                ALint processed = 0;
                alGetSourcei(pSync->mMixSource, AL_BUFFERS_PROCESSED, &processed);
                while (processed-- > 0)
                {
                    ALuint buf = 0;
                    alSourceUnqueueBuffers(pSync->mMixSource, 1, &buf);

                    int samplesPerChunk = kOggDecodeChunkSize / (2 * pSync->m_pOggChannels[0].mpVorbisInfo->channels);
                    pSync->m_readSyncPos = pSync->m_syncPos + samplesPerChunk;

                    memset(pSync->m_pMixBuffer[pSync->m_mixBufferTarget], 0, kOggDecodeChunkSize);
                    ogg_update_streams(pSync->m_pOggChannels, activeCount, 1, pSync, pSync->m_bLooping);
                    alBufferData(buf, format, pSync->m_pMixBuffer[pSync->m_mixBufferTarget], kOggDecodeChunkSize, freq);

                    pSync->m_mixBufferTarget ^= 1;
                    pSync->m_syncPos = pSync->m_readSyncPos;
                    alSourceQueueBuffers(pSync->mMixSource, 1, &buf);
                }

                if (bStarved)
                {
                    alSourcePlay(pSync->mMixSource);
                    ++pSync->m_outOfTimeFails;
                }
            }

            if (bPause && sourceState == AL_PLAYING)
            {
                alSourcePause(pSync->mMixSource);
            }
            if (bResume && sourceState == AL_PAUSED)
            {
                alSourcePlay(pSync->mMixSource);
            }
        }

        int elapsedMs = (int)((double)(Timing_Time() - startTime) * 0.001);
        if (16 - elapsedMs > 0)
        {
            CThread::Sleep(16 - elapsedMs);
        }
    }

    alSourceStop(pSync->mMixSource);
    ALint queued = 0;
    alGetSourcei(pSync->mMixSource, AL_BUFFERS_QUEUED, &queued);
    while (queued-- > 0)
    {
        ALuint buf = 0;
        alSourceUnqueueBuffers(pSync->mMixSource, 1, &buf);
    }

    pSync->Lock();
    for (int i = 0; i < pSync->m_numChannels; ++i)
    {
        SOggChannel* pOC = &pSync->m_pOggChannels[i];
        if (pOC->mStreamState != eSS_Closed)
        {
            ov_clear(&pOC->mOggStream);
            pOC->mStreamState = eSS_Closed;
            pOC->mQueueCount  = 0;
            pOC->mbPlaying    = false;
        }
    }
    pSync->Unlock();

    pSync->m_bThreadRunning = false;
    return NULL;
}

// ============================================================================
// COggThread
// ============================================================================

COggThread::COggThread()
{
    memset(m_pszErrorMsg, 0, sizeof(m_pszErrorMsg));
    m_bError         = false;
    m_bQuitRequest   = false;
    m_bCreated       = false;
    m_threadIndex    = -1;
    m_numChannels    = 0;
    m_pWorkData      = NULL;
    m_bSuspended     = false;
    m_pOggChannels   = NULL;
    m_mutex          = NULL;
}

bool COggThread::Create(int threadIndex, int threadCount, int numChannels)
{
    if (threadIndex + threadCount * (numChannels - 1) >= g_NumSources)
    {
        return false;
    }

    m_numChannels    = numChannels;
    m_pOggChannels   = new SOggChannel[numChannels];
    m_bError         = false;
    m_bQuitRequest   = false;
    m_bThreadRunning = false;
    m_bSuspended     = false;
    m_threadIndex    = threadIndex;

    int srcIdx = threadIndex;
    for (int i = 0; i < numChannels; ++i)
    {
        m_pOggChannels[i].Init(g_pAudioSources[srcIdx]);
        m_pOggChannels[i].mSourceIndex = srcIdx;
        srcIdx += threadCount;
    }

    m_pWorkData = new SWorkData[numChannels];
    m_mutex     = new Mutex("OggMutex");

    if (!StartThread())
    {
        CleanUp();
        return false;
    }

    m_bCreated = true;
    return true;
}

bool COggThread::StartThread()
{
    bool ok = m_thread.Start(ogg_thread_func, this, CThread::ePriority_Normal);
    if (!ok)
    {
        dbg_csol.Output("Error %d creating ogg thread\n", m_thread.GetErrorCode());
    }
    return ok;
}

void COggThread::CleanUp()
{
    if (m_mutex != NULL)
    {
        delete m_mutex;
    }

    if (m_pOggChannels != NULL)
    {
        delete[] m_pOggChannels;
        m_pOggChannels = NULL;
    }

    if (m_pWorkData != NULL)
    {
        delete[] m_pWorkData;
        m_pWorkData = NULL;
    }

    m_bCreated = false;
}

void COggThread::WaitForThreadExit()
{
    m_thread.WaitForExit();
}

void COggThread::Play_Sound(int iOggChannel, cAudio_Sound* pSound, bool bLoop, float fSeekTime, int listenerMask)
{
    Lock();
    SOggChannel& ch = m_pOggChannels[iOggChannel];
    ch.mRequestState = eOGG_Play;
    ch.mListenerMask = listenerMask;
    if (bLoop)
    {
        ch.mRequestState |= eOGG_Loop;
    }
    if (fSeekTime > 0.0f)
    {
        ch.mfSeekRequestTime = fSeekTime;
        ch.mRequestState |= eOGG_Seek;
    }
    else
    {
        ch.mfSeekRequestTime = 0.0f;
    }
    ch.mpRequestSound = pSound;
    ch.mbPlaying      = true;
    ch.mQueueCount    = 0;
    Unlock();
}

void COggThread::Lock()
{
    m_mutex->Lock();
}

void COggThread::Unlock()
{
    m_mutex->Unlock();
}

void COggThread::PauseResume_Sound(int iOggChannel, bool bPause)
{
    Lock();
    SOggChannel& ch = m_pOggChannels[iOggChannel];
    if ((ch.mRequestState & eOGG_Play) != 0)
    {
        if (bPause)
        {
            ch.mRequestState |= eOGG_Pause;
        }
        else
        {
            ch.mRequestState &= ~eOGG_Pause;
        }
    }
    Unlock();
}

void COggThread::Stop_Sound(int iOggChannel)
{
    Lock();
    m_pOggChannels[iOggChannel].mRequestState = eOGG_Stop;
    Unlock();
}

void COggThread::Seek_Sound(int iOggChannel, float fSeekTime)
{
    Lock();
    m_pOggChannels[iOggChannel].mRequestState    |= eOGG_Seek;
    m_pOggChannels[iOggChannel].mfSeekRequestTime = fSeekTime;
    Unlock();
}

void COggThread::Quit()
{
    if (m_bCreated)
    {
        Lock();
        m_bQuitRequest = true;
        Unlock();

        WaitForThreadExit();
        CleanUp();
    }
}

void COggThread::Suspend()
{
    if (m_bCreated)
    {
        while (!m_bSuspended)
        {
        }
        dbg_csol.Output("Ogg thread %d suspended\n", m_threadIndex);
    }
}

void COggThread::LogError(const char* format, ...)
{
    char szBuf[256];
    va_list args;
    va_start(args, format);
    vsnprintf(szBuf, sizeof(szBuf) - 1, format, args);
    va_end(args);

    Lock();
    m_bError = true;
    size_t len = strlen(m_pszErrorMsg);
    strncat(m_pszErrorMsg, szBuf, sizeof(m_pszErrorMsg) - 1 - len);
    Unlock();
}

void COggThread::ShowError()
{
    Lock();
    if (m_bError)
    {
        dbg_csol.Output(m_pszErrorMsg);
        m_pszErrorMsg[0] = '\0';
        m_bError = false;
    }
    Unlock();
}

void COggThread::Tick()
{
    Lock();
    if (m_bError)
    {
        dbg_csol.Output("(%d): ", m_threadIndex);
        dbg_csol.Output(m_pszErrorMsg);
        m_pszErrorMsg[0] = '\0';
        m_bError = false;
    }
    Unlock();
}

// ============================================================================
// Sync timing debug events
// ============================================================================

void UpdateTimingEvents(COggSyncThread* cot)
{
    cot->Lock();
    int64 cutoff = Timing_Time() - 2000000;
    STimingEvent* pPrev = NULL;
    STimingEvent* pCurr = g_head;

    while (pCurr != NULL)
    {
        if (pCurr->m_end < cutoff)
        {
            if (pPrev != NULL)
            {
                pPrev->m_pNext = pCurr->m_pNext;
            }
            if (pCurr == g_head)
            {
                g_head = pCurr->m_pNext;
            }
            STimingEvent* pNext = pCurr->m_pNext;
            delete pCurr;
            pCurr = pNext;
        }
        else
        {
            pPrev = pCurr;
            pCurr = pCurr->m_pNext;
        }
    }
    cot->Unlock();
}

void DrawTimingEvents(COggSyncThread* cot)
{
    cot->Lock();
    int64 now    = Timing_Time();
    int   width  = GR_Window_Get_Width();
    int   height = GR_Window_Get_Height();

    STimingEvent* pCurr = g_head;
    if (pCurr != NULL)
    {
        float xScale = (float)width / 1000.0f;
        float yPos   = (float)(height - 50);
        float hBar   = GraphicsPerf::ms_heightFont;

        while (pCurr != NULL)
        {
            float age = (float)((now - pCurr->m_start) / 2000);
            float dur = (float)((pCurr->m_end - pCurr->m_start) / 2000);
            float xPos = (float)(GR_Window_Get_Width() - 10) - (age * xScale);
            GraphicsPerf::RenderRectangle(xPos, yPos, dur * xScale, hBar, pCurr->m_colour);
            pCurr = pCurr->m_pNext;
        }
    }
    cot->Unlock();
}

void AddTimingEvent(COggSyncThread* cot, uint32 col, int64 start, int64 end)
{
    cot->Lock();
    STimingEvent* pEvt = new STimingEvent();
    pEvt->m_colour = col;
    pEvt->m_start  = start;
    pEvt->m_end    = end;
    pEvt->m_pNext  = g_head;
    g_head         = pEvt;
    cot->Unlock();
}

// ============================================================================
// COggSyncThread
// ============================================================================

COggSyncThread::COggSyncThread()
{
    m_pszErrorMsg[0]   = '\0';
    m_bError           = false;
    m_bFatalError      = false;
    m_bQuitRequest     = false;
    m_bCreated         = false;
    m_threadIndex      = -1;
    m_numChannels      = 0;
    m_pWorkData        = NULL;
    m_bSuspended       = false;
    m_syncUsedChannels = 0;
    m_syncPos          = 0;
    m_outOfTimeFails   = 0;
    m_buffer           = NULL;
    m_pMixBuffer[0]    = NULL;
    m_pMixBuffer[1]    = NULL;
    m_bPlaying         = false;
    m_bResumeThread    = false;
    m_bLooping         = false;
    m_bSyncThread      = false;
    m_bStopThread      = false;
    m_bStartThread     = false;
    m_bPauseThread     = false;
}

bool COggSyncThread::Create(int threadIndex, int threadCount, int numChannels, bool syncThread)
{
    m_numChannels    = numChannels;
    m_pOggChannels   = new SOggChannel[numChannels];
    m_bError         = false;
    m_bFatalError    = false;
    m_bQuitRequest   = false;
    m_bThreadRunning = false;
    m_bSuspended     = false;
    m_threadIndex    = threadIndex;

    if (syncThread)
    {
        m_buffer = (char*)malloc(0x807F);
        uintptr_t aligned = ((uintptr_t)m_buffer + 127) & ~(uintptr_t)127;
        m_pMixBuffer[0] = (char*)aligned;
        m_pMixBuffer[1] = (char*)(aligned + kOggDecodeChunkSize);

        alGenSources(1, &mMixSource);
        alSourcef(mMixSource, AL_GAIN, 0.0f);
        alSourcei(mMixSource, AL_DISTANCE_MODEL, AL_NONE);
        alSourcei(mMixSource, AL_YY_SYNC_SOURCE, 1);
        alGenBuffers(2, mMixBuffers);
        m_mixBufferTarget = 0;

        for (int i = 0; i < numChannels; ++i)
        {
            m_pOggChannels[i].Init(0xFFFFFFFFu);
            m_pOggChannels[i].mSourceIndex = -1;
        }
    }
    else
    {
        int srcIdx = threadIndex;
        for (int i = 0; i < numChannels; ++i)
        {
            m_pOggChannels[i].Init(g_pAudioSources[srcIdx]);
            m_pOggChannels[i].mSourceIndex = srcIdx;
            srcIdx += threadCount;
        }
    }

    m_pWorkData = new SWorkData[numChannels];
    m_mutex     = new Mutex("OggMutex");

    if (!StartThread())
    {
        return false;
    }

    m_bCreated = true;
    return true;
}

bool COggSyncThread::StartThread()
{
    bool ok = m_thread.Start(ogg_sync_thread_func, this, CThread::ePriority_Low);
    if (!ok)
    {
        dbg_csol.Output("Error %d creating ogg thread\n", m_thread.GetErrorCode());
        CleanUp();
    }
    return ok;
}

void COggSyncThread::CleanUp()
{
    if (m_buffer != NULL)
    {
        alDeleteBuffers(2, mMixBuffers);
        alDeleteSources(1, &mMixSource);
    }

    if (m_mutex != NULL)
    {
        delete m_mutex;
    }

    if (m_pOggChannels != NULL)
    {
        delete[] m_pOggChannels;
        m_pOggChannels = NULL;
    }

    if (m_pWorkData != NULL)
    {
        delete[] m_pWorkData;
    }

    free(m_buffer);
    m_buffer    = NULL;
    m_pWorkData = NULL;
    m_bCreated  = false;
}

void COggSyncThread::WaitForThreadExit()
{
    m_thread.WaitForExit();
}

void COggSyncThread::Play_Sound(int& iOggChannel, cAudio_Sound* pSound, bool bLoop, float fSeekTime, int listenerMask)
{
    if (m_bSyncThread)
    {
        iOggChannel = m_syncUsedChannels;
        if (m_syncUsedChannels++ >= m_numChannels)
        {
            dbg_csol.Output("Too many sounds added to sync group, not adding this one.\n");
            return;
        }
    }

    Lock();
    SOggChannel& ch = m_pOggChannels[iOggChannel];
    ch.mRequestState = eOGG_Play;
    ch.mListenerMask = listenerMask;
    if (bLoop)
    {
        ch.mRequestState |= eOGG_Loop;
    }
    if (fSeekTime > 0.0f)
    {
        ch.mfSeekRequestTime = fSeekTime;
        ch.mRequestState |= eOGG_Seek;
    }
    else
    {
        ch.mfSeekRequestTime = 0.0f;
    }
    ch.mpRequestSound = pSound;
    ch.mbPlaying      = true;
    ch.mQueueCount    = 0;
    Unlock();
}

void COggSyncThread::Lock()
{
    m_mutex->Lock();
}

void COggSyncThread::Unlock()
{
    m_mutex->Unlock();
}

void COggSyncThread::PauseResume_Sound(int iOggChannel, bool bPause)
{
    Lock();
    SOggChannel& ch = m_pOggChannels[iOggChannel];
    if ((ch.mRequestState & eOGG_Play) != 0)
    {
        if (bPause)
        {
            ch.mRequestState |= eOGG_Pause;
        }
        else
        {
            ch.mRequestState &= ~eOGG_Pause;
        }
    }
    Unlock();
}

void COggSyncThread::Stop_Sound(int iOggChannel)
{
    Lock();
    m_pOggChannels[iOggChannel].mRequestState = eOGG_Stop;
    Unlock();
}

void COggSyncThread::Seek_Sound(int iOggChannel, float fSeekTime)
{
    Lock();
    m_pOggChannels[iOggChannel].mRequestState    |= eOGG_Seek;
    m_pOggChannels[iOggChannel].mfSeekRequestTime = fSeekTime;
    Unlock();
}

void COggSyncThread::Quit()
{
    if (m_bCreated)
    {
        Lock();
        m_bQuitRequest = true;
        Unlock();

        WaitForThreadExit();
        ShowError();
        CleanUp();
    }
}

void COggSyncThread::ShowError()
{
    Lock();
    if (m_bError)
    {
        dbg_csol.Output(m_pszErrorMsg);
        m_pszErrorMsg[0] = '\0';
        m_bError = false;
    }
    Unlock();
}

void COggSyncThread::Suspend()
{
    if (m_bCreated)
    {
        while (!m_bSuspended)
        {
        }
        dbg_csol.Output("Ogg thread %d suspended\n", m_threadIndex);
    }
}

void COggSyncThread::LogError(const char* format, ...)
{
    char szBuf[256];
    va_list args;
    va_start(args, format);
    vsnprintf(szBuf, sizeof(szBuf) - 1, format, args);
    va_end(args);

    Lock();
    m_bError = true;
    size_t len = strlen(m_pszErrorMsg);
    strncat(m_pszErrorMsg, szBuf, sizeof(m_pszErrorMsg) - 1 - len);
    Unlock();
}

bool COggSyncThread::Tick()
{
    Lock();
    if (m_bError)
    {
        dbg_csol.Output("(%d): ", m_threadIndex);
        dbg_csol.Output(m_pszErrorMsg);
        m_pszErrorMsg[0] = '\0';
        m_bError = false;
    }
    bool bFatal = m_bFatalError;
    Unlock();
    return bFatal;
}

void COggSyncThread::MixData(void* data, int format, int size, int rate, float lastgain, float endgain)
{
    (void)format;
    (void)rate;
    if (size < 2)
    {
        return;
    }

    int16* pSrc       = (int16*)data;
    int16* pDst       = (int16*)m_pMixBuffer[m_mixBufferTarget];
    int    numSamples = size / 2;
    float  gainDelta  = endgain - lastgain;

    for (int i = 0; i < numSamples; ++i)
    {
        float gain  = ((float)i / (float)numSamples) * gainDelta + lastgain;
        int   mixed = (int)((float)pSrc[i] * gain + (float)pDst[i]);
        if (mixed < -32767)
        {
            mixed = -32767;
        }
        if (mixed > 32767)
        {
            mixed = 32767;
        }
        pDst[i] = (int16)mixed;
    }
}

void COggSyncThread::StartSyncGroup()
{
    Lock();
    if (m_syncUsedChannels > 0)
    {
        m_bStartThread = true;
        m_bPlaying     = true;
    }
    Unlock();
}

void COggSyncThread::StopSyncGroup()
{
    Lock();
    m_bStopThread = true;
    m_bPlaying    = false;
    Unlock();
}

void COggSyncThread::PauseSyncGroup()
{
    Lock();
    m_bPauseThread = true;
    Unlock();
}

void COggSyncThread::ResumeSyncGroup()
{
    Lock();
    m_bResumeThread = true;
    Unlock();
}
