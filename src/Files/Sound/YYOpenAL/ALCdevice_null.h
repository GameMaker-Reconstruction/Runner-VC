#ifndef __YYOPENAL_ALCDEVICE_NULL_H__
#define __YYOPENAL_ALCDEVICE_NULL_H__

// ============================================================================
// Files/Sound/YYOpenAL/ALCdevice_null.h
// Dummy/null audio device fallback (ALCdevice_null, 18876 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/Thread.h"
#include "Files/Sound/YYOpenAL/ALCdevice.h"

struct ALCdevice_null : public ALCdevice_struct
{
    CThread* m_pThread;
    uint8*   m_data;

    ALCdevice_null();
    virtual ~ALCdevice_null();

    virtual void openPlayback(char* _pDeviceName);
    virtual void closePlayback();
    virtual void resetPlayback();
    virtual void startPlayback();
    virtual void stopPlayback();

    static void* ThreadFunc(CThread* pThread);

    virtual void openRecording(int frequency, int bufferSize) { (void)frequency; (void)bufferSize; }
    virtual void closeRecording() {}
    virtual void startRecording() {}
    virtual void stopRecording() {}
    virtual void getRecordingData(void* outputData, int numSamples) { (void)outputData; (void)numSamples; }
    virtual int  getRecordingDataLen() { return 0; }

    static char*      GetDeviceString();
    static ALCdevice* GetCaptureDevice(const char* devicename);
};

#endif // __YYOPENAL_ALCDEVICE_NULL_H__
