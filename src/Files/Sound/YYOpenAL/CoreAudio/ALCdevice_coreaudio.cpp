// ============================================================================
// Files/Sound/YYOpenAL/CoreAudio/ALCdevice_coreaudio.cpp
// macOS CoreAudio AudioUnit playback backend (ALCdevice_coreaudio) and
// AUHAL capture + fixed-point resampling backend (ALCdevice_capture_coreaudio).
// ============================================================================

#include <stdlib.h>
#include <string.h>

#include "Platform/RingBuffer.h"
#include "Files/Base/Common.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/CoreAudio/ALCdevice_coreaudio.h"

// ============================================================================
// Static member definitions
// ============================================================================

ALCdevice* ALCdevice_capture_coreaudio::s_captureDevice = NULL;

// ============================================================================
// AudioBufferList allocation helpers
// ============================================================================

void destroy_buffer_list(AudioBufferList* bufferList)
{
    if (bufferList != NULL)
    {
        for (UInt32 i = 0; i < bufferList->mNumberBuffers; ++i)
        {
            free(bufferList->mBuffers[i].mData);
        }
        free(bufferList);
    }
}

AudioBufferList* allocate_buffer_list(UInt32 numChannels, UInt32 size)
{
    AudioBufferList* list = (AudioBufferList*)calloc(1, sizeof(AudioBufferList) + sizeof(AudioBuffer));
    if (list == NULL)
    {
        return NULL;
    }

    list->mNumberBuffers              = 1;
    list->mBuffers[0].mNumberChannels = numChannels;
    list->mBuffers[0].mDataByteSize   = size;
    list->mBuffers[0].mData           = malloc(size);
    if (list->mBuffers[0].mData == NULL)
    {
        free(list);
        return NULL;
    }

    return list;
}

// ============================================================================
// CoreAudio render callback for playback
// ============================================================================

OSStatus ca_callback(
    void*                       inRefCon,
    AudioUnitRenderActionFlags* ioActionFlags,
    const AudioTimeStamp*       inTimeStamp,
    UInt32                      inBusNumber,
    UInt32                      inNumberFrames,
    AudioBufferList*            ioData)
{
    (void)ioActionFlags;
    (void)inTimeStamp;
    (void)inBusNumber;

    ALCdevice_struct* pDevice = (ALCdevice_struct*)inRefCon;
    aluMixData(pDevice, ioData->mBuffers[0].mData, (ALsizei)inNumberFrames);
    aluAdvanceSource(pDevice, (ALsizei)inNumberFrames);
    return noErr;
}

// ============================================================================
// CoreAudio AUHAL input callback for capture
// ============================================================================

static OSStatus ca_capture_callback(
    void*                       inRefCon,
    AudioUnitRenderActionFlags* ioActionFlags,
    const AudioTimeStamp*       inTimeStamp,
    UInt32                      inBusNumber,
    UInt32                      inNumberFrames,
    AudioBufferList*            ioData)
{
    (void)ioActionFlags;
    (void)inBusNumber;
    (void)ioData;

    ALCdevice_capture_coreaudio* pDevice = (ALCdevice_capture_coreaudio*)inRefCon;
    AudioUnitRenderActionFlags   flags   = 0;

    OSStatus err = AudioUnitRender(
        pDevice->m_audioUnit,
        &flags,
        inTimeStamp,
        1,
        inNumberFrames,
        pDevice->m_bufferList);
    if (err != noErr)
    {
        rel_csol.Output("Error : ca_capture_callback : AudioUnitRender failed err=%08x\n", (unsigned int)err);
    }
    else if (pDevice->m_bRecording && pDevice->m_pRingBuffer != NULL)
    {
        pDevice->m_pRingBuffer->Write(
            pDevice->m_bufferList->mBuffers[0].mData,
            pDevice->m_bufferList->mBuffers[0].mDataByteSize);
    }

    return noErr;
}

// ============================================================================
// ALCdevice_coreaudio playback backend
// ============================================================================

ALCdevice_coreaudio::ALCdevice_coreaudio()
    : ALCdevice_struct()
{
    m_audioUnit = NULL;
}

ALCdevice_coreaudio::~ALCdevice_coreaudio()
{
}

void ALCdevice_coreaudio::openPlayback(char* _pDeviceName)
{
    (void)_pDeviceName;

    AudioComponentDescription inDesc;
    inDesc.componentType         = kAudioUnitType_Output;
    inDesc.componentSubType      = kAudioUnitSubType_DefaultOutput;
    inDesc.componentManufacturer = kAudioUnitManufacturer_Apple;
    inDesc.componentFlags        = 0;
    inDesc.componentFlagsMask    = 0;

    AudioComponent comp = AudioComponentFindNext(NULL, &inDesc);
    if (comp == NULL)
    {
        dbg_csol.Output("Error: AudioComponentFindNext unable to find a default audio output device\n");
    }

    AudioUnit audioUnit = NULL;
    OSStatus  err       = AudioComponentInstanceNew(comp, &audioUnit);
    if (err != noErr)
    {
        dbg_csol.Output("Error: AudioComponentInstanceNew failed with error=%08x\n", (unsigned int)err);
        return;
    }

    err = AudioUnitInitialize(audioUnit);
    if (err != noErr)
    {
        dbg_csol.Output("Error: AudioUnitInitialize failed with error=%08x\n", (unsigned int)err);
        AudioComponentInstanceDispose(audioUnit);
        return;
    }

    m_audioUnit = audioUnit;
}

void ALCdevice_coreaudio::closePlayback()
{
    AudioUnitUninitialize(m_audioUnit);
    AudioComponentInstanceDispose(m_audioUnit);
    m_audioUnit = NULL;
}

void ALCdevice_coreaudio::pausePlayback()
{
    closePlayback();
}

void ALCdevice_coreaudio::resumePlayback()
{
    openPlayback((char*)"null");
    initPanning();
    resetPlayback();
    startPlayback();
}

void ALCdevice_coreaudio::resetPlayback()
{
    OSStatus err = AudioUnitUninitialize(m_audioUnit);
    if (err != noErr)
    {
        dbg_csol.Output("Error: resetPlayback : AudioUnitUnititialize failed - %08x", (unsigned int)err);
        return;
    }

    AudioStreamBasicDescription streamFormat;
    UInt32                      size = sizeof(streamFormat);
    err = AudioUnitGetProperty(
        m_audioUnit,
        kAudioUnitProperty_StreamFormat,
        kAudioUnitScope_Output,
        0,
        &streamFormat,
        &size);
    if (err != noErr || size != sizeof(streamFormat))
    {
        dbg_csol.Output("Error: resetPlayback : AudioUnitGetProperty failed err=%08x, size=%d\n", (unsigned int)err, (int)size);
        return;
    }

    err = AudioUnitSetProperty(
        m_audioUnit,
        kAudioUnitProperty_StreamFormat,
        kAudioUnitScope_Input,
        0,
        &streamFormat,
        sizeof(streamFormat));
    if (err != noErr)
    {
        dbg_csol.Output("Error: resetPlayback : AudioUnitSetProperty failed err=%08x\n", (unsigned int)err);
        return;
    }

    frequency = (ALuint)streamFormat.mSampleRate;

    UInt32 bytesPerFrame = 8;
    switch (streamFormat.mChannelsPerFrame)
    {
        case 1:
            streamFormat.mChannelsPerFrame = 1;
            format                         = AL_FORMAT_MONO_FLOAT32;
            bytesPerFrame                  = 4;
            break;
        case 2:
            streamFormat.mChannelsPerFrame = 2;
            format                         = AL_FORMAT_STEREO_FLOAT32;
            bytesPerFrame                  = 8;
            break;
        case 4:
            streamFormat.mChannelsPerFrame = 4;
            format                         = AL_FORMAT_QUAD32;
            bytesPerFrame                  = 16;
            break;
        case 6:
            streamFormat.mChannelsPerFrame = 6;
            format                         = AL_FORMAT_51CHN32;
            bytesPerFrame                  = 24;
            break;
        case 7:
            streamFormat.mChannelsPerFrame = 7;
            format                         = AL_FORMAT_61CHN32;
            bytesPerFrame                  = 28;
            break;
        case 8:
            streamFormat.mChannelsPerFrame = 8;
            format                         = AL_FORMAT_71CHN32;
            bytesPerFrame                  = 32;
            break;
        default:
            dbg_csol.Output("Warning: unhandled channel count %d, using Stereo\n", (int)streamFormat.mChannelsPerFrame);
            streamFormat.mChannelsPerFrame = 2;
            format                         = AL_FORMAT_STEREO_FLOAT32;
            bytesPerFrame                  = 8;
            break;
    }

    streamFormat.mFormatID        = kAudioFormatLinearPCM;
    streamFormat.mFormatFlags     = kAudioFormatFlagsNativeFloatPacked;
    streamFormat.mFramesPerPacket = 1;
    streamFormat.mBitsPerChannel  = 32;
    streamFormat.mBytesPerFrame   = bytesPerFrame;
    streamFormat.mBytesPerPacket  = bytesPerFrame;
    updateSize                    = bytesPerFrame;

    err = AudioUnitSetProperty(
        m_audioUnit,
        kAudioUnitProperty_StreamFormat,
        kAudioUnitScope_Input,
        0,
        &streamFormat,
        sizeof(streamFormat));
    if (err != noErr)
    {
        dbg_csol.Output("Error: resetPlayback : AudioUnitSetProperty (set input format) failed err=%08x\n", (unsigned int)err);
        return;
    }

    AURenderCallbackStruct callback;
    callback.inputProc       = ca_callback;
    callback.inputProcRefCon = this;
    err = AudioUnitSetProperty(
        m_audioUnit,
        kAudioUnitProperty_SetRenderCallback,
        kAudioUnitScope_Input,
        0,
        &callback,
        sizeof(callback));
    if (err != noErr)
    {
        dbg_csol.Output("Error: resetPlayback : AudioUnitSetProperty (set callback) failed err=%08x\n", (unsigned int)err);
        return;
    }

    err = AudioUnitInitialize(m_audioUnit);
    if (err != noErr)
    {
        dbg_csol.Output("Error: resetPlayback : AudioUnitInitialize (set callback) failed err=%08x\n", (unsigned int)err);
        return;
    }
}

void ALCdevice_coreaudio::startPlayback()
{
    OSStatus err = AudioOutputUnitStart(m_audioUnit);
    if (err != noErr)
    {
        dbg_csol.Output("Error: startPlayback : AudioOutputUnitStart failed err=%08x\n", (unsigned int)err);
    }
}

void ALCdevice_coreaudio::stopPlayback()
{
    OSStatus err = AudioOutputUnitStop(m_audioUnit);
    if (err != noErr)
    {
        dbg_csol.Output("Error: stopPlayback : AudioOutputUnitStop failed err=%08x\n", (unsigned int)err);
    }
}

// ============================================================================
// ALCdevice_capture_coreaudio recording backend
// ============================================================================

ALCdevice_capture_coreaudio::ALCdevice_capture_coreaudio()
    : ALCdevice_struct()
{
    m_audioUnit       = NULL;
    m_bNeedsClose     = false;
    m_bRecording      = false;
    m_pRingBuffer     = NULL;
    m_bufferList      = NULL;
    m_audioConverter  = NULL;
    m_pResampleBuffer = NULL;
}

ALCdevice_capture_coreaudio::~ALCdevice_capture_coreaudio()
{
    if (m_bNeedsClose)
    {
        closeRecording();
    }
}

void ALCdevice_capture_coreaudio::openRecording(int _frequency, int _bufferSize)
{
    UInt32 enableIO = 0;
    AudioObjectPropertyAddress propAddress;
    propAddress.mSelector = kAudioHardwarePropertyDefaultInputDevice;
    propAddress.mScope    = kAudioObjectPropertyScopeGlobal;
    propAddress.mElement  = kAudioObjectPropertyElementMaster;

    UInt32 propSize = sizeof(AudioDeviceID);

    AudioComponentDescription inDesc;
    inDesc.componentType         = kAudioUnitType_Output;
    inDesc.componentSubType      = kAudioUnitSubType_HALOutput;
    inDesc.componentManufacturer = kAudioUnitManufacturer_Apple;
    inDesc.componentFlags        = 0;
    inDesc.componentFlagsMask    = 0;

    AudioComponent comp = AudioComponentFindNext(NULL, &inDesc);
    if (comp == NULL)
    {
        rel_csol.Output("Error: AudioComponentFindNext unable to find a default audio output device\n");
    }

    OSStatus err = AudioComponentInstanceNew(comp, &m_audioUnit);
    if (err != noErr)
    {
        rel_csol.Output("Error: AudioComponentInstanceNew failed with error=%08x\n", (unsigned int)err);
        return;
    }

    enableIO = 0;
    err = AudioUnitSetProperty(
        m_audioUnit,
        kAudioOutputUnitProperty_EnableIO,
        kAudioUnitScope_Output,
        0,
        &enableIO,
        sizeof(enableIO));
    if (err != noErr)
    {
        rel_csol.Output("Error : openRecording : AudioUnitSetProperty for kAudioOutputUnitProperty_EnableIO, kAudioUnitScope_Output failed err=%d\n", (int)err);
        closeRecording();
        return;
    }

    enableIO = 1;
    err = AudioUnitSetProperty(
        m_audioUnit,
        kAudioOutputUnitProperty_EnableIO,
        kAudioUnitScope_Input,
        1,
        &enableIO,
        sizeof(enableIO));
    if (err != noErr)
    {
        rel_csol.Output("Error : openRecording : AudioUnitSetProperty for kAudioOutputUnitProperty_EnableIO, kAudioUnitScope_Input failed err=%d\n", (int)err);
        closeRecording();
        return;
    }

    AudioDeviceID inputDevice = kAudioDeviceUnknown;
    err = AudioObjectGetPropertyData(
        kAudioObjectSystemObject,
        &propAddress,
        0,
        NULL,
        &propSize,
        &inputDevice);
    if (err != noErr)
    {
        rel_csol.Output("Error : openRecording : AudioObjectGetPropertyData failed err=%d\n", (int)err);
        closeRecording();
        return;
    }

    if (inputDevice == kAudioDeviceUnknown)
    {
        rel_csol.Output("Error : openRecording : unknown audio device id\n");
        closeRecording();
        return;
    }

    err = AudioUnitSetProperty(
        m_audioUnit,
        kAudioOutputUnitProperty_CurrentDevice,
        kAudioUnitScope_Global,
        0,
        &inputDevice,
        sizeof(inputDevice));
    if (err != noErr)
    {
        rel_csol.Output("Error : openRecording : AudioUnitSetProperty for kAudioOutputUnitProperty_CurrentDevice, kAudioUnitScope_Global failed err=%d\n", (int)err);
        closeRecording();
        return;
    }

    AURenderCallbackStruct callback;
    callback.inputProc       = ca_capture_callback;
    callback.inputProcRefCon = this;
    err = AudioUnitSetProperty(
        m_audioUnit,
        kAudioOutputUnitProperty_SetInputCallback,
        kAudioUnitScope_Global,
        0,
        &callback,
        sizeof(callback));
    if (err != noErr)
    {
        rel_csol.Output("Error : openRecording : AudioUnitSetProperty for kAudioOutputUnitProperty_SetInputCallback, kAudioUnitScope_Global failed err=%d\n", (int)err);
        closeRecording();
        return;
    }

    err = AudioUnitInitialize(m_audioUnit);
    if (err != noErr)
    {
        rel_csol.Output("Error : openRecording : AudioUnitInitialize failed err=%d\n", (int)err);
        closeRecording();
        return;
    }

    AudioStreamBasicDescription hwFormat;
    propSize = sizeof(hwFormat);
    err = AudioUnitGetProperty(
        m_audioUnit,
        kAudioUnitProperty_StreamFormat,
        kAudioUnitScope_Input,
        1,
        &hwFormat,
        &propSize);
    if (err != noErr || propSize != sizeof(hwFormat))
    {
        rel_csol.Output("Error : openRecording : AudioUnitGetProperty (get the hardware format) failed err=%d\n", (int)err);
        closeRecording();
        return;
    }

    m_requestedFormat.mSampleRate       = (Float64)_frequency;
    m_requestedFormat.mFormatID         = kAudioFormatLinearPCM;
    m_requestedFormat.mFormatFlags      = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
    m_requestedFormat.mBytesPerPacket   = 2;
    m_requestedFormat.mFramesPerPacket  = 1;
    m_requestedFormat.mBytesPerFrame    = 2;
    m_requestedFormat.mChannelsPerFrame = 1;
    m_requestedFormat.mBitsPerChannel   = 16;
    m_requestedFormat.mReserved         = 0;

    AudioStreamBasicDescription outputFormat = m_requestedFormat;
    outputFormat.mSampleRate = hwFormat.mSampleRate;

    m_sampleRatio  = (float)(hwFormat.mSampleRate / (double)_frequency);
    m_bufferSize   = _bufferSize;
    frequency      = (ALuint)_frequency;
    m_recordedFreq = (int)hwFormat.mSampleRate;

    err = AudioUnitSetProperty(
        m_audioUnit,
        kAudioUnitProperty_StreamFormat,
        kAudioUnitScope_Output,
        1,
        &outputFormat,
        sizeof(outputFormat));
    if (err != noErr)
    {
        rel_csol.Output("Error : openRecording : AudioUnitSetProperty for kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output failed err=%d\n", (int)err);
        closeRecording();
        return;
    }

    UInt32 maxFrames = (UInt32)((float)_bufferSize * m_sampleRatio);
    err = AudioUnitSetProperty(
        m_audioUnit,
        kAudioUnitProperty_MaximumFramesPerSlice,
        kAudioUnitScope_Output,
        0,
        &maxFrames,
        sizeof(maxFrames));
    if (err != noErr)
    {
        rel_csol.Output("Error : openRecording : AudioUnitSetProperty for kAudioUnitProperty_MaximumFramesPerSlice, kAudioUnitScope_Output failed err=%d\n", (int)err);
        closeRecording();
        return;
    }

    int resampleSize  = (int)(outputFormat.mSampleRate * 2.0);
    m_pResampleBuffer = (uint8*)malloc((size_t)resampleSize);
    m_bufferList      = allocate_buffer_list(outputFormat.mChannelsPerFrame, (UInt32)resampleSize);
    if (m_bufferList == NULL)
    {
        closeRecording();
        return;
    }

    m_pRingBuffer = new YYRingBuffer((size_t)(resampleSize * 32));
}

void ALCdevice_capture_coreaudio::closeRecording()
{
    if (m_bRecording)
    {
        stopRecording();
    }

    if (m_pRingBuffer != NULL)
    {
        delete m_pRingBuffer;
        m_pRingBuffer = NULL;
    }

    free(m_pResampleBuffer);
    m_pResampleBuffer = NULL;

    if (m_bufferList != NULL)
    {
        destroy_buffer_list(m_bufferList);
        m_bufferList = NULL;
    }

    if (m_audioUnit != NULL)
    {
        AudioUnitUninitialize(m_audioUnit);
        AudioComponentInstanceDispose(m_audioUnit);
        m_audioUnit = NULL;
    }
}

void ALCdevice_capture_coreaudio::startRecording()
{
    closeRecording();
    openRecording(16000, 32000);
    m_bRecording = true;

    OSStatus err = AudioOutputUnitStart(m_audioUnit);
    if (err != noErr)
    {
        rel_csol.Output("Error : startRecording : AudioOutputUnitStart failed err=%08x\n", (unsigned int)err);
    }
}

void ALCdevice_capture_coreaudio::stopRecording()
{
    m_bRecording = false;

    OSStatus err = AudioOutputUnitStop(m_audioUnit);
    if (err != noErr)
    {
        rel_csol.Output("Error : startRecording : AudioOutputUnitStop failed err=%08x\n", (unsigned int)err);
    }
}

void ALCdevice_capture_coreaudio::getRecordingData(void* outputData, int numSamples)
{
    int numRecordedBytes = (int)((float)m_requestedFormat.mBytesPerFrame * ((float)numSamples * m_sampleRatio)) & ~1;
    m_pRingBuffer->Read(m_pResampleBuffer, (size_t)numRecordedBytes);

    if (numSamples > 0)
    {
        int    step    = (int)(m_sampleRatio * (float)FRACTIONONE);
        int16* pSrc    = (int16*)m_pResampleBuffer;
        int16* pDst    = (int16*)outputData;
        int16* pCurr   = pSrc;
        uint32 fracPos = 0;

        for (int i = 0; i < numSamples; ++i)
        {
            int16* pTarget = &pSrc[fracPos >> FRACTIONBITS];
            int16  sample  = *pCurr;

            while (pCurr != pTarget)
            {
                sample = (int16)(sample + *pCurr);
                sample >>= 1;
                ++pCurr;
            }

            pDst[i] = sample;
            fracPos += (uint32)step;
        }
    }
}

int ALCdevice_capture_coreaudio::getRecordingDataLen()
{
    if (m_pRingBuffer == NULL)
    {
        return 0;
    }

    size_t usedBytes = m_pRingBuffer->LengthUsed();
    return (int)((float)usedBytes / ((float)m_requestedFormat.mBytesPerFrame * m_sampleRatio));
}

ALCdevice* ALCdevice_capture_coreaudio::GetCaptureDevice(const char* devicename)
{
    (void)devicename;
    if (s_captureDevice == NULL)
    {
        s_captureDevice = new ALCdevice_capture_coreaudio();
    }
    return s_captureDevice;
}
