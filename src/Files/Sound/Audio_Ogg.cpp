// ============================================================================
// Files/Sound/Audio_Ogg.cpp
// Ogg Vorbis streaming & sync-group audio manager (COggAudio).
// ============================================================================

#include <string.h>
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/LoadSave.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Sound/Audio_Ogg.h"
#include "Files/Sound/Audio_Main.h"

volatile bool g_bOggSuspendRequest = false;
char          g_szTestOggFile[1024];

COggAudio::COggAudio()
    : m_pOggThreads(NULL)
    , m_apSyncOggThreads(8)
    , m_numThreads(0)
    , m_numChannels(0)
{
}

void COggAudio::Init(int numThreads, int numChannels)
{
    m_numThreads  = numThreads;
    m_numChannels = numChannels - (numChannels % numThreads);
    m_pOggThreads = new COggThread[numThreads];
}

int COggAudio::Create_SyncThread(bool looping)
{
    COggSyncThread* pSync = new COggSyncThread();
    pSync->m_bSyncThread = true;
    pSync->m_bLooping    = looping;
    int id = m_apSyncOggThreads.AddPointer(pSync);
    pSync->Create(id, 1, m_numChannels / m_numThreads, true);
    return id;
}

void COggAudio::Delete_SyncThread(int threadId)
{
    COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Get(threadId);
    if (pSync != NULL)
    {
        pSync->Quit();
        delete pSync;
        m_apSyncOggThreads.Set(threadId, NULL);
    }
}

COggThread* COggAudio::GetThreadForChannel(int channelIndex, int& iOggChannel)
{
    int threadIndex = channelIndex % m_numThreads;
    iOggChannel     = channelIndex / m_numThreads;

    COggThread* pThread = &m_pOggThreads[threadIndex];
    if (!pThread->m_bCreated)
    {
        if (!pThread->Create(threadIndex, m_numThreads, m_numChannels / m_numThreads))
        {
            return NULL;
        }
    }
    return pThread;
}

int COggAudio::Play_Sound(int channelIndex, cAudio_Sound* pSound, bool bLoop, float fSeekTime, int listenerMask, int syncThreadId)
{
    if (pSound->m_bStreamed && pSound->m_pszFilePath == NULL)
    {
        dbg_csol.Output("COggAudio::PlaySound- could not find audio file for sound %s\n", pSound->m_pFilename);
        return -1;
    }

    int iOggChannel = 0;
    if (syncThreadId != -1)
    {
        COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Get(syncThreadId);
        if (pSync != NULL)
        {
            iOggChannel = channelIndex;
            pSync->Play_Sound(iOggChannel, pSound, bLoop, fSeekTime, listenerMask);
        }
        return iOggChannel;
    }

    COggThread* pThread = GetThreadForChannel(channelIndex, iOggChannel);
    if (pThread != NULL)
    {
        pThread->Play_Sound(iOggChannel, pSound, bLoop, fSeekTime, listenerMask);
    }
    return iOggChannel;
}

void COggAudio::Stop_Sound(int channelIndex)
{
    int iOggChannel = 0;
    COggThread* pThread = GetThreadForChannel(channelIndex, iOggChannel);
    if (pThread != NULL)
    {
        pThread->Stop_Sound(iOggChannel);
    }
}

void COggAudio::Seek_Sound(int channelIndex, float fSeekTime)
{
    int iOggChannel = 0;
    COggThread* pThread = GetThreadForChannel(channelIndex, iOggChannel);
    if (pThread != NULL)
    {
        pThread->Seek_Sound(iOggChannel, fSeekTime);
    }
}

void COggAudio::Pause_Sound(int channelIndex)
{
    ALint state = 0;
    alGetSourcei(g_pAudioSources[channelIndex], AL_SOURCE_STATE, &state);
    if (state == AL_PAUSED)
    {
        return;
    }
    if (state == AL_PLAYING)
    {
        alSourcePause(g_pAudioSources[channelIndex]);
        return;
    }

    int iOggChannel = 0;
    COggThread* pThread = GetThreadForChannel(channelIndex, iOggChannel);
    if (pThread != NULL)
    {
        pThread->PauseResume_Sound(iOggChannel, true);
    }
}

void COggAudio::Resume_Sound(int channelIndex)
{
    ALint state = 0;
    alGetSourcei(g_pAudioSources[channelIndex], AL_SOURCE_STATE, &state);
    if (state == AL_PLAYING)
    {
        return;
    }
    if (state == AL_PAUSED)
    {
        alSourcePlay(g_pAudioSources[channelIndex]);
        return;
    }

    int iOggChannel = 0;
    COggThread* pThread = GetThreadForChannel(channelIndex, iOggChannel);
    if (pThread != NULL)
    {
        pThread->PauseResume_Sound(iOggChannel, false);
    }
}

void COggAudio::Quit()
{
    if (m_pOggThreads != NULL)
    {
        for (int i = 0; i < m_numThreads; ++i)
        {
            m_pOggThreads[i].Quit();
        }
        delete[] m_pOggThreads;
        m_pOggThreads = NULL;
        m_numThreads  = 0;
    }

    for (int i = 0; i < m_apSyncOggThreads.Length; ++i)
    {
        if (m_apSyncOggThreads.Array[i] != NULL)
        {
            Delete_SyncThread(i);
        }
    }
}

void COggAudio::Suspend()
{
    if (m_pOggThreads != NULL)
    {
        g_bOggSuspendRequest = true;
        for (int i = 0; i < m_numThreads; ++i)
        {
            m_pOggThreads[i].Suspend();
        }
    }
}

void COggAudio::Unsuspend()
{
    g_bOggSuspendRequest = false;
}

SOggChannel* COggAudio::GetOggChannel(int channelIndex, int sync_group_id)
{
    if (sync_group_id == -1)
    {
        int threadIndex = channelIndex % m_numThreads;
        int oggChan     = channelIndex / m_numThreads;
        if (m_pOggThreads[threadIndex].m_bCreated)
        {
            return &m_pOggThreads[threadIndex].m_pOggChannels[oggChan];
        }
        return NULL;
    }

    COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Array[sync_group_id];
    for (int i = 0; i < pSync->m_syncUsedChannels; ++i)
    {
        if (pSync->m_pOggChannels[i].mSourceIndex == channelIndex)
        {
            return &pSync->m_pOggChannels[i];
        }
    }
    return NULL;
}

void COggAudio::StartSyncGroup(int sync_group_id)
{
    COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Get(sync_group_id);
    if (pSync != NULL)
    {
        pSync->StartSyncGroup();
    }
}

void COggAudio::StopSyncGroup(int sync_group_id)
{
    COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Get(sync_group_id);
    if (pSync != NULL)
    {
        pSync->StopSyncGroup();
    }
}

void COggAudio::PauseSyncGroup(int sync_group_id)
{
    COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Get(sync_group_id);
    if (pSync != NULL)
    {
        pSync->PauseSyncGroup();
    }
}

void COggAudio::ResumeSyncGroup(int sync_group_id)
{
    COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Get(sync_group_id);
    if (pSync != NULL)
    {
        pSync->ResumeSyncGroup();
    }
}

bool COggAudio::IsSyncGroupPlaying(int sync_group_id)
{
    COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Get(sync_group_id);
    return (pSync != NULL && pSync->m_bPlaying);
}

float COggAudio::GetSyncGroupTrackPos(int sync_group_id)
{
    COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Get(sync_group_id);
    if (pSync == NULL)
    {
        return -1.0f;
    }

    ALint sampleOffset = 0;
    alGetSourcei(pSync->mMixSource, AL_SAMPLE_OFFSET, &sampleOffset);

    int rate = 44100;
    cAudio_Sound* pSound = pSync->m_pOggChannels[0].mpSound;
    if (pSound != NULL)
    {
        rate = pSound->m_Rate;
        if (rate <= 0)
        {
            CalcSoundInfo(pSound);
            rate = pSync->m_pOggChannels[0].mpSound->m_Rate;
        }
    }

    return (float)(pSync->m_readSyncPos + (int64)sampleOffset) / (float)rate;
}

void COggAudio::CalcSoundInfo(cAudio_Sound* pSound)
{
    if (pSound->m_bStreamed && pSound->m_pszFilePath == NULL)
    {
        char szPath[1024];
        LoadSave::_GetBundleFileName(szPath, sizeof(szPath), pSound->m_pFilename);
        if (LoadSave::BundleFileExists(szPath))
        {
            if (pSound->m_pszFilePath != NULL)
            {
                YYFree(pSound->m_pszFilePath);
            }
            pSound->m_pszFilePath = (char*)YYStrDup(szPath);
        }
    }
    GetStreamInfo(pSound);
}

void COggAudio::DebugSyncGroup(int sync_group_id)
{
    m_debugSyncGroup = sync_group_id;
}

void COggAudio::SyncDrawDebug()
{
    if (m_debugSyncGroup == -1)
    {
        return;
    }

    COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Get(m_debugSyncGroup);
    if (pSync == NULL)
    {
        GraphicsPerf::oprintf(10.0f, 100.0f, 0xFF000000, 0xFFFFFFFF,
                              "Audio Sync Count %d", m_apSyncOggThreads.Count());
        return;
    }

    GraphicsPerf::oprintf(10.0f, 100.0f, 0xFF000000, 0xFFFFFFFF,
                          "Audio Sync Count %d Debug %d, %d channels, %d fails",
                          m_apSyncOggThreads.Count(), m_debugSyncGroup,
                          pSync->m_syncUsedChannels, pSync->m_outOfTimeFails);

    float y = 100.0f + GraphicsPerf::ms_heightFont * 2.0f;
    ALint queued = 0;
    alGetSourcei(pSync->mMixSource, AL_BUFFERS_QUEUED, &queued);

    float x = 10.0f;
    for (int i = 0; i < queued; ++i)
    {
        GraphicsPerf::RenderRectangle(x, y, 100.0f, GraphicsPerf::ms_heightFont, 0xFFFFFFFF);
        if (i == 0)
        {
            float channels = 1.0f;
            if (pSync->m_pOggChannels[0].mpSound != NULL)
            {
                channels = (float)pSync->m_pOggChannels[0].mpSound->m_Channels;
            }
            ALint sampleOffset = 0;
            alGetSourcei(pSync->mMixSource, AL_SAMPLE_OFFSET, &sampleOffset);
            float cursorX = x + ((float)sampleOffset * 100.0f * 2.0f * channels) / 16384.0f;
            GraphicsPerf::RenderRectangle(cursorX, y, 1.0f, GraphicsPerf::ms_heightFont, 0xFF0000FF);
        }
        x += 105.0f;
    }

    GraphicsPerf::oprintf(10.0f, y, 0xFF000000, 0xFFFFFFFF, "%d buffers queued", queued);

    ALint state = 0;
    alGetSourcei(pSync->mMixSource, AL_SOURCE_STATE, &state);

    y += GraphicsPerf::ms_heightFont * 2.0f;
    for (int i = 0; i < pSync->m_syncUsedChannels; ++i)
    {
        SOggChannel& ch = pSync->m_pOggChannels[i];
        cAudio_Sound* pSound = ch.mpSound;

        const char* pszName = "NULL";
        int channels = 1;
        int rate     = 44100;
        uint32 col   = 0xFF0000FF;

        if (pSound != NULL)
        {
            rate     = pSound->m_Rate;
            channels = pSound->m_Channels;
            if (rate <= 0)
            {
                CalcSoundInfo(pSound);
                pSound = ch.mpSound;
                if (pSound != NULL)
                {
                    rate = pSound->m_Rate;
                }
            }
            if (pSound != NULL)
            {
                pszName = pSound->m_pFilename;
                col     = (pSound->m_Gain > 0.01f) ? 0xFF00FF00 : 0xFF0000FF;
            }
        }

        int64 totalPcm = 0;
        uint32 drawCol = col;
        switch (state)
        {
        case AL_INITIAL:
            drawCol  = 0xFF00FFFF;
            totalPcm = 0;
            break;
        case AL_PLAYING:
            drawCol  = col;
            totalPcm = ov_pcm_total(&ch.mOggStream, -1);
            break;
        case AL_PAUSED:
            totalPcm = ov_pcm_total(&ch.mOggStream, -1);
            drawCol  = 0xFFFF0000;
            break;
        case AL_STOPPED:
            totalPcm = ov_pcm_total(&ch.mOggStream, -1);
            drawCol  = 0xFFFF00FF;
            break;
        default:
            drawCol  = col;
            totalPcm = 0;
            break;
        }

        GraphicsPerf::oprintf(10.0f, y, 0xFF000000, drawCol,
                              "Channel %d : %s : %lld bytes %d channels %d hz synclen %lld (%lld)",
                              i, pszName, (long long)totalPcm, channels, rate,
                              (long long)ch.mSyncLen, (long long)(pSync->m_syncPos % ch.mSyncLen));
        y += GraphicsPerf::ms_heightFont;
    }

    UpdateTimingEvents(pSync);
    DrawTimingEvents(pSync);
}

void COggAudio::Tick(cARRAY_CLASS<CNoise*>* pPlayingSounds)
{
    for (int t = 0; t < m_numThreads; ++t)
    {
        COggThread* pThread = &m_pOggThreads[t];
        if (!pThread->m_bCreated)
        {
            continue;
        }

        pThread->Tick();

        for (int c = 0; c < pThread->m_numChannels; ++c)
        {
            SOggChannel* pChan = &pThread->m_pOggChannels[c];
            int srcIdx = pChan->mSourceIndex;
            if (srcIdx >= pPlayingSounds->Length)
            {
                break;
            }

            CNoise* pNoise = pPlayingSounds->Get(srcIdx);
            if (pNoise != NULL && pNoise->mActive && pNoise->mbOggSound)
            {
                pThread->Lock();
                bool bPlaying = pChan->mbPlaying;
                pThread->Unlock();

                if (!bPlaying)
                {
                    Audio_SetNoiseInactive(pNoise);
                }
            }
        }
    }

    for (int i = mStreamSounds.Length - 1; i >= 0; --i)
    {
        cAudio_Sound* pSound = mStreamSounds.Get(i);
        if (pSound != NULL && pSound->m_bOggDeleteMe)
        {
            int activeCount = 0;
            for (int t = 0; t < m_numThreads; ++t)
            {
                COggThread* pThread = &m_pOggThreads[t];
                if (!pThread->m_bCreated)
                {
                    continue;
                }

                for (int c = 0; c < pThread->m_numChannels; ++c)
                {
                    SOggChannel* pChan = &pThread->m_pOggChannels[c];
                    if (pChan->mpSound == pSound)
                    {
                        pThread->Lock();
                        activeCount += pChan->mbPlaying ? 1 : 0;
                        pThread->Unlock();
                    }
                }
            }

            if (activeCount == 0)
            {
                delete pSound;
                mStreamSounds.Array[i] = NULL;
            }
        }
    }

    for (int i = 0; i < m_apSyncOggThreads.Length; ++i)
    {
        COggSyncThread* pSync = (COggSyncThread*)m_apSyncOggThreads.Array[i];
        if (pSync != NULL)
        {
            if (pSync->Tick())
            {
                Delete_SyncThread(i);
            }
        }
    }
}

uint32 COggAudio::DecompressOgg(cAudio_Sound* pSound)
{
    if (pSound->m_pOggData == NULL || pSound->m_dataSize == 0)
    {
        return 0;
    }

    dbg_csol.Output("Decoding ogg %s ...\n", pSound->m_pFilename);

    SOggChannel channel;
    channel.mpSound    = pSound;
    channel.mStreamPos = 0;

    int res = ov_open_callbacks(&channel, &channel.mOggStream, NULL, 0, Ogg_ov_callbacks);
    if (res != 0)
    {
        dbg_csol.Output("Error %d opening ogg stream for %s\n", res, pSound->m_pFilename);
        return 0;
    }

    vorbis_info* pInfo = ov_info(&channel.mOggStream, -1);
    bool isStereo = (pInfo->channels != 1);
    ogg_int64_t totalSamples = ov_pcm_total(&channel.mOggStream, -1);
    int bytesPerSample = isStereo ? 4 : 2;
    int64 expectedSize = totalSamples * bytesPerSample;

    char* pData = (char*)MemoryManager::Alloc((uint32)expectedSize, "Files/Sound/Audio_Ogg.cpp", 667, true);
    if (pData == NULL)
    {
        dbg_csol.Output("ERROR: failed to allocate buffer of %d bytes for sound %s\n", (int)expectedSize, pSound->m_pFilename);
        return 0;
    }

    int bitstream = 0;
    int totalRead = 0;
    while ((int64)totalRead < expectedSize)
    {
        long bytes = ov_read(&channel.mOggStream, pData + totalRead, (int)(expectedSize - totalRead), &bitstream);
        if (bytes <= 0)
        {
            if (bytes < 0)
            {
                dbg_csol.Output("ov_read error: %d\n", (int)bytes);
            }
            break;
        }
        totalRead += (int)bytes;
    }

    if ((int64)totalRead != expectedSize)
    {
        dbg_csol.Output("Ogg unexpected decompressed size: %d (expected: %d)\n", totalRead, (int)expectedSize);
    }

    ALuint buf = 0;
    alGenBuffers(1, &buf);
    ALenum format = isStereo ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16;
    alBufferData(buf, format, pData, totalRead, (ALsizei)pInfo->rate);
    checkAL("DecompressOgg: alBufferData");
    return buf;
}
