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
    /* +0x49b4 */ CThread* m_pThread;
    /* +0x49b8 */ uint8*   m_data;
    /* +0x49bc */ int      m_handle;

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

YY_LAYOUT_ASSERT(sizeof(ALCdevice_openal) == 0x49c0,                       "ALCdevice_openal size mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_openal, m_pThread) == 0x49b4,          "ALCdevice_openal::m_pThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_openal, m_data)    == 0x49b8,          "ALCdevice_openal::m_data offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_openal, m_handle)  == 0x49bc,          "ALCdevice_openal::m_handle offset mismatch");

struct ALCdevice_capture_openal : public ALCdevice_struct
{
    ALCdevice_capture_openal();
    virtual ~ALCdevice_capture_openal();

    /* +0x49b4 */ CThread*      m_pThread;
    /* +0x49b8 */ YYRingBuffer* m_pRingBuffer;
    /* +0x49bc */ int16*        m_pFetchBuffer;
    /* +0x49c0 */ int           m_port;
    /* +0x49c4 */ bool          m_bRecording;
    /* +0x49c5 */ bool          m_bNeedsClose;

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

YY_LAYOUT_ASSERT(sizeof(ALCdevice_capture_openal) == 0x49c8,                      "ALCdevice_capture_openal size mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_capture_openal, m_pThread)      == 0x49b4,    "ALCdevice_capture_openal::m_pThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_capture_openal, m_pRingBuffer)  == 0x49b8,    "ALCdevice_capture_openal::m_pRingBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_capture_openal, m_pFetchBuffer) == 0x49bc,    "ALCdevice_capture_openal::m_pFetchBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_capture_openal, m_port)         == 0x49c0,    "ALCdevice_capture_openal::m_port offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_capture_openal, m_bRecording)   == 0x49c4,    "ALCdevice_capture_openal::m_bRecording offset mismatch");
YY_LAYOUT_ASSERT(offsetof(ALCdevice_capture_openal, m_bNeedsClose)  == 0x49c5,    "ALCdevice_capture_openal::m_bNeedsClose offset mismatch");

#endif // __YYOPENAL_ALCDEVICE_OPENAL_H__
