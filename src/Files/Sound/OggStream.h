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

    /* +0x0000 */ FILE*          mFile;
    /* +0x0004 */ int64          mTimer;
    /* +0x000c */ int            mBufferFill;
    /* +0x0010 */ bool           mbPlaying;
    /* +0x0011 */ bool           mbInitialised;
    /* +0x0012 */ bool           mbBuffering;
    /* +0x0013 */ bool           mbLoop;
    /* +0x0014 */ float          mfMusicVolume;
    /* +0x0018 */ OggVorbis_File mOggStream;
    /* +0x02a4 */ vorbis_info*   mVorbisInfo;
    /* +0x02a8 */ ALuint         mBuffers[2];
    /* +0x02b0 */ ALuint         mSource;
    /* +0x02b4 */ ALenum         mFormat;
};

YY_LAYOUT_ASSERT(sizeof(COggStream) == 696,                             "COggStream size mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mFile)         == 0x000,          "COggStream::mFile offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mTimer)        == 0x004,          "COggStream::mTimer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mBufferFill)   == 0x00c,          "COggStream::mBufferFill offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mbPlaying)     == 0x010,          "COggStream::mbPlaying offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mbInitialised) == 0x011,          "COggStream::mbInitialised offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mbBuffering)   == 0x012,          "COggStream::mbBuffering offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mbLoop)        == 0x013,          "COggStream::mbLoop offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mfMusicVolume) == 0x014,          "COggStream::mfMusicVolume offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mOggStream)    == 0x018,          "COggStream::mOggStream offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mVorbisInfo)   == 0x2a4,          "COggStream::mVorbisInfo offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mBuffers)      == 0x2a8,          "COggStream::mBuffers offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mSource)       == 0x2b0,          "COggStream::mSource offset mismatch");
YY_LAYOUT_ASSERT(offsetof(COggStream, mFormat)       == 0x2b4,          "COggStream::mFormat offset mismatch");

#endif // __OGGSTREAM_H__
