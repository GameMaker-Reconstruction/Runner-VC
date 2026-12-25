#ifndef __OGGSTREAM_H__
#define __OGGSTREAM_H__

// ============================================================================
// Files/Sound/OggStream.h
// Single-channel streaming Ogg Vorbis music player used by the legacy
// OpenAL MP3/Ogg background music bridge (COggStream, 696 bytes).
// ============================================================================

#include <stddef.h>
#include <stdio.h>
#include "Platform/common.h"
#include "Files/Sound/OggChannel.h"

// ============================================================================
// COggStream (Files/Sound/OggStream.h:13, sizeof == 696)
// ============================================================================

class COggStream
{
public:
    COggStream();

    bool PlayOgg(const char* _pFilename, bool _loop);
    bool PlayOggPath(const char* _pPath, bool _loop);
    void PauseOgg();
    void ResumeOgg();
    void StopOgg();
    void OggSetVolume(float _vol);
    bool IsOggPlaying();
    void Tick();
    void Quit();

    bool open(const char* _pFilename);
    void release();
    void display();
    bool playback();
    bool playing();
    bool update(int timeStepMS);
    bool stream(ALuint buffer);
    void empty();
    void checkAL(const char* pszMsg);
    void fillBuffer(int _fillSize);

    FILE*          mFile;
    int64          mTimer;
    int            mBufferFill;
    bool           mbPlaying;
    bool           mbInitialised;
    bool           mbBuffering;
    bool           mbLoop;
    float          mfMusicVolume;
    OggVorbis_File mOggStream;
    vorbis_info*   mVorbisInfo;
    ALuint         mBuffers[2];
    ALuint         mSource;
    ALenum         mFormat;
};

#endif // __OGGSTREAM_H__
