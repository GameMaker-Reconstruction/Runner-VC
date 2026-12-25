// ============================================================================
// Files/Sound/OggStream.cpp
// Implementation of single-channel streaming Ogg Vorbis music player
// (COggStream).
// ============================================================================

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "GameMaker.h"
#include "Files/Base/Common.h"
#include "Files/Support/Support_Timing.h"
#include "Files/Sound/OggStream.h"

static const int kOggStreamBufferSize = 32768;
static char data[kOggStreamBufferSize];

COggStream::COggStream()
{
    mTimer        = 0;
    mbPlaying     = false;
    mbInitialised = false;
    mbBuffering   = false;
    mbLoop        = false;
    mBufferFill   = 0;
    mfMusicVolume = 1.0f;
}

bool COggStream::PlayOggPath(const char* _pPath, bool _loop)
{
    if (!mbInitialised)
    {
        alGenBuffers(2, mBuffers);
        checkAL(NULL);
        alGenSources(1, &mSource);
        checkAL(NULL);
        alSourcef(mSource, AL_GAIN, mfMusicVolume);
        mbInitialised = true;
    }

    if (!open(_pPath))
    {
        return false;
    }

    if (!playback())
    {
        return false;
    }

    mbPlaying = true;
    mbLoop    = _loop;
    dbg_csol.Output("playing %s\n", _pPath);
    return true;
}

void COggStream::checkAL(const char* pszMsg)
{
    ALenum error = alGetError();
    if (error != AL_NO_ERROR)
    {
        if (pszMsg != NULL)
        {
            dbg_csol.Output("OpenAL error: %d (%s)\n", error, pszMsg);
        }
        else
        {
            dbg_csol.Output("OpenAL error: %d\n", error);
        }
    }
}

bool COggStream::open(const char* _pFilename)
{
    mFile = fopen(_pFilename, "rb");
    if (mFile == NULL)
    {
        return false;
    }

    int result = ov_open(mFile, &mOggStream, NULL, 0);
    if (result < 0)
    {
        fclose(mFile);
        dbg_csol.Output("Could not open Ogg stream: Error %d\n", result);
        return false;
    }

    mVorbisInfo = ov_info(&mOggStream, -1);
    if (mVorbisInfo->channels == 1)
    {
        mFormat = AL_FORMAT_MONO16;
    }
    else
    {
        mFormat = AL_FORMAT_STEREO16;
    }
    return true;
}

bool COggStream::playback()
{
    if (playing())
    {
        return true;
    }

    mBufferFill = 0;
    int queued = 0;
    if (stream(mBuffers[0]))
    {
        queued++;
    }
    if (stream(mBuffers[1]))
    {
        queued++;
    }

    if (queued == 0)
    {
        return false;
    }

    alSourceQueueBuffers(mSource, queued, mBuffers);
    alSourcePlay(mSource);
    mbBuffering = true;
    return true;
}

bool COggStream::PlayOgg(const char* _pFilename, bool _loop)
{
    StopOgg();

    char szPath[1024];
    if (_pFilename[0] == '/' || _pFilename[0] == '\\')
    {
        strcpy(szPath, _pFilename);
    }
    else
    {
        strcpy(szPath, GetFilePrePend());
        char* pDest = szPath + strlen(szPath);
        const char* pSrc = _pFilename;
        while (*pSrc != '\0')
        {
            *pDest++ = (char)tolower((unsigned char)*pSrc++);
        }
        *pDest = '\0';
    }

    int len = (int)strlen(szPath);
    if (len >= 4)
    {
        strcpy(szPath + len - 4, ".ogg");
    }

    return PlayOggPath(szPath, _loop);
}

void COggStream::StopOgg()
{
    if (mbPlaying)
    {
        release();
    }
    mbPlaying   = false;
    mbBuffering = false;
    mbLoop      = false;
}

void COggStream::PauseOgg()
{
    if (mbPlaying)
    {
        alSourcePause(mSource);
    }
}

void COggStream::ResumeOgg()
{
    if (mbPlaying)
    {
        ALint state = 0;
        alGetSourcei(mSource, AL_SOURCE_STATE, &state);
        if (state == AL_PAUSED)
        {
            alSourcePlay(mSource);
        }
    }
}

void COggStream::release()
{
    alSourceStop(mSource);
    empty();
    ov_clear(&mOggStream);
}

void COggStream::OggSetVolume(float _vol)
{
    mfMusicVolume = _vol;
    if (mbInitialised)
    {
        alSourcef(mSource, AL_GAIN, _vol);
    }
}

bool COggStream::IsOggPlaying()
{
    return mbPlaying;
}

void COggStream::Quit()
{
    StopOgg();
    if (mbInitialised)
    {
        alDeleteSources(1, &mSource);
        alDeleteBuffers(2, mBuffers);
        mbInitialised = false;
    }
}

void COggStream::Tick()
{
    int64 nowMS = Timing_Time() / 1000;
    int timeStepMS = 16;
    if (mTimer != 0)
    {
        timeStepMS = (int)(nowMS - mTimer);
    }
    mTimer = nowMS;

    if (mbPlaying)
    {
        ALint state = 0;
        alGetSourcei(mSource, AL_SOURCE_STATE, &state);
        if (state != AL_PAUSED)
        {
            update(timeStepMS);
            if (state == AL_STOPPED)
            {
                if (mbBuffering)
                {
                    alSourcePlay(mSource);
                }
                else
                {
                    release();
                    mbPlaying = false;
                }
            }
        }
    }
}

bool COggStream::update(int timeStepMS)
{
    ALint processed = 0;
    alGetSourcei(mSource, AL_BUFFERS_PROCESSED, &processed);

    double bytesPerStep = (double)(2 * mVorbisInfo->channels * mVorbisInfo->rate * timeStepMS) * 0.001;
    fillBuffer((int)bytesPerStep);

    while (processed-- > 0)
    {
        ALuint buffer = 0;
        alSourceUnqueueBuffers(mSource, 1, &buffer);
        checkAL(NULL);

        mbBuffering = stream(buffer);
        if (mbBuffering)
        {
            alSourceQueueBuffers(mSource, 1, &buffer);
            checkAL(NULL);
        }
    }

    return mbBuffering;
}

void COggStream::empty()
{
    ALint queued = 0;
    alGetSourcei(mSource, AL_BUFFERS_QUEUED, &queued);

    while (queued-- > 0)
    {
        ALuint buffer = 0;
        alSourceUnqueueBuffers(mSource, 1, &buffer);
        checkAL(NULL);
    }
}

bool COggStream::playing()
{
    ALint state = 0;
    alGetSourcei(mSource, AL_SOURCE_STATE, &state);
    return (state == AL_PLAYING);
}

bool COggStream::stream(ALuint buffer)
{
    int size = mBufferFill;
    int bitstream = 0;

    while (size < kOggStreamBufferSize)
    {
        long result = ov_read(&mOggStream, data + size, kOggStreamBufferSize - size, &bitstream);
        if (result > 0)
        {
            size += (int)result;
        }
        else if (result < 0)
        {
            dbg_csol.Output("ov_read error: %d\n", (int)result);
            return false;
        }
        else
        {
            if (mbLoop)
            {
                int seekRes = ov_raw_seek(&mOggStream, 0);
                if (seekRes == 0)
                {
                    continue;
                }
                dbg_csol.Output("ov_raw_seek error %d\n", seekRes);
            }
            break;
        }
    }

    if (size == 0)
    {
        return false;
    }

    alBufferData(buffer, mFormat, data, size, (ALsizei)mVorbisInfo->rate);
    mBufferFill = 0;
    checkAL(NULL);
    return true;
}

void COggStream::fillBuffer(int _fillSize)
{
    int target = mBufferFill + ((_fillSize + 128) & ~255);
    if (target > kOggStreamBufferSize)
    {
        target = kOggStreamBufferSize;
    }

    int bitstream = 0;
    while (mBufferFill < target)
    {
        long result = ov_read(&mOggStream, data + mBufferFill, target - mBufferFill, &bitstream);
        if (result <= 0)
        {
            break;
        }
        mBufferFill += (int)result;
    }
}
