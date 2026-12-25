#ifndef __YYOPENAL_ALCDEVICE_OPENAL_H__
#define __YYOPENAL_ALCDEVICE_OPENAL_H__

// ============================================================================
// Files/Sound/YYOpenAL/AL/ALCdevice_openal.h
// Linux libopenal.so dynamically-loaded playback and capture devices
// (ALCdevice_openal, 18880 bytes; ALCdevice_capture_openal, 18888 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/Thread.h"
#include "Platform/RingBuffer.h"
#include "Files/Sound/YYOpenAL/ALCdevice.h"

struct ALCdevice_openal : public ALCdevice_struct
{
    CThread* m_pThread;
    uint8*   m_data;
    int      m_handle;

    ALCdevice_openal();
    virtual ~ALCdevice_openal();

    virtual void openPlayback(char* _pDeviceName);
    virtual void closePlayback();
    virtual void resetPlayback();
    virtual void startPlayback();
    virtual void stopPlayback();

    static void* ThreadFunc(CThread* pThread);

    static uint32 ms_sizeUpdate;
    static uint32 ms_freq;
    static int    ms_numUpdates;

    virtual void openRecording(int frequency, int bufferSize) { (void)frequency; (void)bufferSize; }
    virtual void closeRecording() {}
    virtual void startRecording() {}
    virtual void stopRecording() {}
    virtual void getRecordingData(void* outputData, int numSamples) { (void)outputData; (void)numSamples; }
    virtual int  getRecordingDataLen() { return 0; }
};

struct ALCdevice_capture_openal : public ALCdevice_struct
{
    ALCdevice_capture_openal();
    virtual ~ALCdevice_capture_openal();

    CThread*      m_pThread;
    YYRingBuffer* m_pRingBuffer;
    int16*        m_pFetchBuffer;
    int           m_port;
    bool          m_bRecording;
    bool          m_bNeedsClose;

    virtual void openPlayback(char* _pDeviceName) { (void)_pDeviceName; }
    virtual void closePlayback() {}
    virtual void resetPlayback() {}
    virtual void startPlayback() {}
    virtual void stopPlayback() {}

    static void* ThreadFunc(CThread* pThread);

    virtual void openRecording(int freq, int bufferSizeInSamples);
    virtual void closeRecording();
    virtual void startRecording();
    virtual void stopRecording();
    virtual void getRecordingData(void* outputData, int numSamples);
    virtual int  getRecordingDataLen();

    static char*      GetDeviceString();
    static ALCdevice* GetCaptureDevice(const char* devicename);
};

#endif // __YYOPENAL_ALCDEVICE_OPENAL_H__
