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
#include "ivorbisfile.h"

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

    /* +0x0000 */ OggVorbis_File mOggStream;
    /* +0x028c */ vorbis_info*   mpVorbisInfo;
    /* +0x0290 */ char*          m_pDecodeBuffer;
    /* +0x0294 */ char*          m_pDecode[2];
    /* +0x029c */ int            m_buffer;
    /* +0x02a0 */ ALuint         mBuffers[2];
    /* +0x02a8 */ ALuint         mSource;
    /* +0x02ac */ int            mSourceIndex;
    /* +0x02b0 */ cAudio_Sound*  mpSound;
    /* +0x02b4 */ uint32         mStreamPos;
    /* +0x02b8 */ EStreamState   mStreamState;
    /* +0x02bc */ bool           mbInitialised;
    /* +0x02bd */ bool           mbPlaying;
    /* +0x02be */ uint8          mRequestState;
    /* +0x02c0 */ cAudio_Sound*  mpRequestSound;
    /* +0x02c4 */ int            mListenerMask;
    /* +0x02c8 */ int            mQueueCount;
    /* +0x02cc */ int            mSeekTime;
    /* +0x02d0 */ float          mfSeekRequestTime;
    /* +0x02d4 */ float          mLastGain;
    /* +0x02d8 */ int64          mSyncLen;
    /* +0x02e0 */ ESyncState     mSyncState;
    /* +0x02e4 */ bool           mProcessed;
};

YY_LAYOUT_ASSERT(sizeof(SOggChannel) == 744,                              "SOggChannel size mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mOggStream)        == 0x000,       "SOggChannel::mOggStream offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mpVorbisInfo)      == 0x28c,       "SOggChannel::mpVorbisInfo offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, m_pDecodeBuffer)   == 0x290,       "SOggChannel::m_pDecodeBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, m_pDecode)         == 0x294,       "SOggChannel::m_pDecode offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, m_buffer)          == 0x29c,       "SOggChannel::m_buffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mBuffers)          == 0x2a0,       "SOggChannel::mBuffers offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mSource)           == 0x2a8,       "SOggChannel::mSource offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mSourceIndex)      == 0x2ac,       "SOggChannel::mSourceIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mpSound)           == 0x2b0,       "SOggChannel::mpSound offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mStreamPos)        == 0x2b4,       "SOggChannel::mStreamPos offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mStreamState)      == 0x2b8,       "SOggChannel::mStreamState offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mbInitialised)     == 0x2bc,       "SOggChannel::mbInitialised offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mbPlaying)         == 0x2bd,       "SOggChannel::mbPlaying offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mRequestState)     == 0x2be,       "SOggChannel::mRequestState offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mpRequestSound)    == 0x2c0,       "SOggChannel::mpRequestSound offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mListenerMask)     == 0x2c4,       "SOggChannel::mListenerMask offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mQueueCount)       == 0x2c8,       "SOggChannel::mQueueCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mSeekTime)         == 0x2cc,       "SOggChannel::mSeekTime offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mfSeekRequestTime) == 0x2d0,       "SOggChannel::mfSeekRequestTime offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mLastGain)         == 0x2d4,       "SOggChannel::mLastGain offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mSyncLen)          == 0x2d8,       "SOggChannel::mSyncLen offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mSyncState)        == 0x2e0,       "SOggChannel::mSyncState offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SOggChannel, mProcessed)        == 0x2e4,       "SOggChannel::mProcessed offset mismatch");

#endif // __OGGCHANNEL_H__
