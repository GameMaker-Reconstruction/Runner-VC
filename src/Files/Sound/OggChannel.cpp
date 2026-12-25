// ============================================================================
// Files/Sound/OggChannel.cpp
// Implementation of streaming Ogg Vorbis decode channel (SOggChannel).
// ============================================================================

#include <stdlib.h>
#include <string.h>
#include "Files/Sound/OggChannel.h"
#include "Files/Sound/Audio_Main.h"

SOggChannel::SOggChannel()
{
    mpRequestSound = NULL;
    memset(&mOggStream, 0, sizeof(mOggStream) + sizeof(mpVorbisInfo));
    mStreamPos    = 0;
    mpSound       = NULL;
    mRequestState = eOGG_None;
    mbInitialised = false;
    mbPlaying     = false;
    mStreamState  = eSS_Closed;
    mSourceIndex  = -1;
    mQueueCount   = 0;
    mLastGain     = 1.0f;
    mSyncState    = ESS_playing;
    mSyncLen      = 0x7FFFFFFFFFFFFFFFLL;
    mProcessed    = false;
    m_pDecode[0]  = NULL;
    m_pDecode[1]  = NULL;
    m_pDecodeBuffer = NULL;
    m_buffer      = 0;
}

void SOggChannel::Init(ALuint source)
{
    mSource = source;
    checkAL("SOggChannel before alGenBuffers");
    alGenBuffers(2, mBuffers);
    checkAL("SOggChannel alGenBuffers");
    mbInitialised   = true;
    m_pDecodeBuffer = (char*)malloc(0x8000);
    m_pDecode[0]    = m_pDecodeBuffer;
    m_pDecode[1]    = m_pDecodeBuffer + 0x4000;
}

SOggChannel::~SOggChannel()
{
    if (mbInitialised)
    {
        alDeleteBuffers(2, mBuffers);
        mbInitialised = false;
    }

    free(m_pDecodeBuffer);
    m_pDecodeBuffer = NULL;

    ov_clear(&mOggStream);
}
