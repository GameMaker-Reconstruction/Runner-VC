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
    ALCenum error;
    ALenum  format;
    ALuint  frequency;
    ALuint  updateSize;
    ALuint  numUpdates;
    ALfloat headDampen;
    ALuint  activeListenerMask;

    bool    duplicateStereo;
    ALint   numChan;
    ALuint  devChannels[OUTPUTCHANNELS];
    ALfloat channelMatrix[OUTPUTCHANNELS][OUTPUTCHANNELS];
    Channel speaker2Chan[OUTPUTCHANNELS];
    ALfloat panningLUT[OUTPUTCHANNELS * LUT_NUM];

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

#endif // __YYOPENAL_ALCDEVICE_H__
