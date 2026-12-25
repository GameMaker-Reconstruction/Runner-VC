#ifndef __YYOPENAL_ALCDEVICE_H__
#define __YYOPENAL_ALCDEVICE_H__

// ============================================================================
// Files/Sound/YYOpenAL/ALCdevice.h
// Abstract YYOpenAL playback/capture device base (ALCdevice_struct, 18868 bytes).
// ============================================================================

#include <stddef.h>
#include "Files/Sound/YYOpenAL/ALinternal.h"

struct ALCdevice_struct
{
    /* +0x0004 */ ALCenum error;
    /* +0x0008 */ ALenum  format;
    /* +0x000c */ ALuint  frequency;
    /* +0x0010 */ ALuint  updateSize;
    /* +0x0014 */ ALuint  numUpdates;
    /* +0x0018 */ ALfloat headDampen;
    /* +0x001c */ ALuint  activeListenerMask;

    /* +0x0020 */ bool    duplicateStereo;
    /* +0x0024 */ ALint   numChan;
    /* +0x0028 */ ALuint  devChannels[OUTPUTCHANNELS];
    /* +0x004c */ ALfloat channelMatrix[OUTPUTCHANNELS][OUTPUTCHANNELS];
    /* +0x0190 */ Channel speaker2Chan[OUTPUTCHANNELS];
    /* +0x01b4 */ ALfloat panningLUT[OUTPUTCHANNELS * LUT_NUM];

    ALCdevice_struct()
    {
        error              = ALC_NO_ERROR;
        format             = AL_FORMAT_STEREO16;
        frequency          = 48000;
        updateSize         = 1600;
        numUpdates         = 1;
        headDampen         = 0.25f;
        numChan            = 2;
        activeListenerMask = 1;
    }

    virtual ~ALCdevice_struct() {}

    void initPanning();

    virtual void openPlayback(char* _pDeviceName) { (void)_pDeviceName; }
    virtual void closePlayback() {}
    virtual void resetPlayback() {}
    virtual void startPlayback() {}
    virtual void stopPlayback() {}

    virtual void pausePlayback() {}
    virtual void resumePlayback() {}

    virtual void openRecording(int frequency, int bufferSize) { (void)frequency; (void)bufferSize; }
    virtual void closeRecording() {}
    virtual void startRecording() {}
    virtual void stopRecording() {}
    virtual void getRecordingData(void* outputData, int numSamples) { (void)outputData; (void)numSamples; }
    virtual int  getRecordingDataLen() { return 0; }
};

YY_LAYOUT_ASSERT(sizeof(ALCdevice_struct) == 0x49b4,                                "ALCdevice_struct size mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, error)              == 0x0004,          "ALCdevice_struct::error offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, format)             == 0x0008,          "ALCdevice_struct::format offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, frequency)          == 0x000c,          "ALCdevice_struct::frequency offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, updateSize)         == 0x0010,          "ALCdevice_struct::updateSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, numUpdates)         == 0x0014,          "ALCdevice_struct::numUpdates offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, headDampen)         == 0x0018,          "ALCdevice_struct::headDampen offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, activeListenerMask) == 0x001c,          "ALCdevice_struct::activeListenerMask offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, duplicateStereo)    == 0x0020,          "ALCdevice_struct::duplicateStereo offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, numChan)            == 0x0024,          "ALCdevice_struct::numChan offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, devChannels)        == 0x0028,          "ALCdevice_struct::devChannels offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, channelMatrix)      == 0x004c,          "ALCdevice_struct::channelMatrix offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, speaker2Chan)       == 0x0190,          "ALCdevice_struct::speaker2Chan offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_struct, panningLUT)         == 0x01b4,          "ALCdevice_struct::panningLUT offset mismatch");

#endif // __YYOPENAL_ALCDEVICE_H__
