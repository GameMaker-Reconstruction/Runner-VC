#ifndef __OGGCHANNEL_H__
#define __OGGCHANNEL_H__

// ============================================================================
// Files/Sound/OggChannel.h
// Streaming Ogg Vorbis decode channel descriptor (SOggChannel, 744 bytes)
// using upstream Xiph Tremor (fixed-point Ogg Vorbis) & libogg.
// ============================================================================

#include <stddef.h>
#include <stdio.h>
#include "Platform/common.h"
#include "Files/Sound/SoundHardware.h"
#include "tremor/ivorbisfile.h"

class cAudio_Sound;

enum EOggRequest
{
    eOGG_None  = 0,
    eOGG_Play  = 1,
    eOGG_Loop  = 2,
    eOGG_Pause = 4,
    eOGG_Stop  = 8,
    eOGG_Seek  = 16,
};

enum EStreamState
{
    eSS_Closed   = 0,
    eSS_Open     = 1,
    eSS_OpenLoop = 2,
    eSS_Finished = 3,
};

// ============================================================================
// SOggChannel (Files/Sound/OggChannel.h:40, sizeof == 744)
// ============================================================================

struct SOggChannel
{
    enum ESyncState
    {
        ESS_silent            = 0,
        ESS_wait_for_parent_1 = 1,
        ESS_wait_for_parent_2 = 2,
        ESS_playing           = 3,
    };

    SOggChannel();
    ~SOggChannel();

    void Init(ALuint source);

    OggVorbis_File mOggStream;
    vorbis_info*   mpVorbisInfo;
    char*          m_pDecodeBuffer;
    char*          m_pDecode[2];
    int            m_buffer;
    ALuint         mBuffers[2];
    ALuint         mSource;
    int            mSourceIndex;
    cAudio_Sound*  mpSound;
    uint32         mStreamPos;
    EStreamState   mStreamState;
    bool           mbInitialised;
    bool           mbPlaying;
    uint8          mRequestState;
    cAudio_Sound*  mpRequestSound;
    int            mListenerMask;
    int            mQueueCount;
    int            mSeekTime;
    float          mfSeekRequestTime;
    float          mLastGain;
    int64          mSyncLen;
    ESyncState     mSyncState;
    bool           mProcessed;
};

#endif // __OGGCHANNEL_H__
