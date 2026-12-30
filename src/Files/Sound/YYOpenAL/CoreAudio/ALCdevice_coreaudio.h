#ifndef __YYOPENAL_ALCDEVICE_COREAUDIO_H__
#define __YYOPENAL_ALCDEVICE_COREAUDIO_H__

// ============================================================================
// Files/Sound/YYOpenAL/CoreAudio/ALCdevice_coreaudio.h
// macOS CoreAudio / AudioUnit playback and AUHAL microphone capture backends
// for YYOpenAL.
// ============================================================================

#include <stddef.h>
#include <AudioUnit/AudioUnit.h>
#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>

#include "Platform/RingBuffer.h"
#include "Files/Sound/YYOpenAL/ALCdevice.h"

AudioBufferList* allocate_buffer_list(UInt32 numChannels, UInt32 size);
void             destroy_buffer_list(AudioBufferList* bufferList);

OSStatus ca_callback(
    void*                       inRefCon,
    AudioUnitRenderActionFlags* ioActionFlags,
    const AudioTimeStamp*       inTimeStamp,
    UInt32                      inBusNumber,
    UInt32                      inNumberFrames,
    AudioBufferList*            ioData);

struct ALCdevice_coreaudio : public ALCdevice_struct
{
    AudioUnit m_audioUnit;

    ALCdevice_coreaudio();
    virtual ~ALCdevice_coreaudio();

    virtual void openPlayback(char* _pDeviceName);
    virtual void closePlayback();
    virtual void resetPlayback();
    virtual void startPlayback();
    virtual void stopPlayback();

    virtual void pausePlayback();
    virtual void resumePlayback();
};

struct ALCdevice_capture_coreaudio : public ALCdevice_struct
{
    AudioUnit                   m_audioUnit;
    bool                        m_bNeedsClose;
    bool                        m_bRecording;
    YYRingBuffer*               m_pRingBuffer;
    AudioBufferList*            m_bufferList;
    float                       m_sampleRatio;
    int                         m_bufferSize;
    int                         m_recordedFreq;
    AudioStreamBasicDescription m_requestedFormat;
    AudioConverterRef           m_audioConverter;
    uint8*                      m_pResampleBuffer;

    static ALCdevice* s_captureDevice;

    ALCdevice_capture_coreaudio();
    virtual ~ALCdevice_capture_coreaudio();

    virtual void openPlayback(char* _pDeviceName) { (void)_pDeviceName; }
    virtual void closePlayback() {}
    virtual void resetPlayback() {}
    virtual void startPlayback() {}
    virtual void stopPlayback() {}

    virtual void openRecording(int frequency, int bufferSize);
    virtual void closeRecording();
    virtual void startRecording();
    virtual void stopRecording();
    virtual void getRecordingData(void* outputData, int numSamples);
    virtual int  getRecordingDataLen();

    static char*      GetDeviceString();
    static ALCdevice* GetCaptureDevice(const char* devicename);
};

#endif // __YYOPENAL_ALCDEVICE_COREAUDIO_H__
