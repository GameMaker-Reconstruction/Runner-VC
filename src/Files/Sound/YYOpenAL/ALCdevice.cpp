// ============================================================================
// Files/Sound/YYOpenAL/ALCdevice.cpp
// Speaker panning LUT initialization and ALC device/capture entry points
// (alcOpenDevice, alcCloseDevice, alcGetError, alcCapture*, alcGetIntegerv,
// alcGetString).
// ============================================================================

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "Files/Base/Common.h"
#include "Files/Sound/YYOpenAL/ALinternal.h"
#include "Files/Sound/YYOpenAL/ALCdevice.h"
#include "Files/Sound/YYOpenAL/ALCdevice_null.h"
#if defined(_WIN32)
#include "Files/Sound/YYOpenAL/Win32/ALCdevice_dsound.h"
#elif defined(__APPLE__)
#include "Files/Sound/YYOpenAL/CoreAudio/ALCdevice_coreaudio.h"
#else
#include "Files/Sound/YYOpenAL/AL/ALCdevice_openal.h"
#endif

#define DEG2RAD(x) ((ALfloat)((x) * 3.14159265358979323846 / 180.0))

static void SetSpeakerArrangement(const char* name, ALfloat* SpeakerAngle, Channel* Speaker2Chan, ALint chans)
{
    char conf[256];
    const char* val = GetConfigValue(NULL, name, "");
    strncpy(conf, val, sizeof(conf));
    conf[sizeof(conf) - 1] = '\0';

    if (conf[0] == '\0')
        return;

    char* next = conf;
    while (next != NULL && *next != '\0')
    {
        char* entry = next;
        next = strchr(entry, ',');
        if (next != NULL)
        {
            *next = '\0';
            do
            {
                do
                {
                    ++next;
                } while (isspace((unsigned char)*next));
            } while (*next == ',');
        }

        char* sep = strchr(entry, '=');
        if (sep == NULL || sep == entry)
            continue;

        char* end = sep - 1;
        while (end != entry && isspace((unsigned char)*end))
        {
            --end;
        }
        end[1] = '\0';

        Channel chan;
        if (strcmp(entry, "fl") == 0 || strcmp(entry, "front-left") == 0)
            chan = FRONT_LEFT;
        else if (strcmp(entry, "fr") == 0 || strcmp(entry, "front-right") == 0)
            chan = FRONT_RIGHT;
        else if (strcmp(entry, "fc") == 0 || strcmp(entry, "front-center") == 0)
            chan = FRONT_CENTER;
        else if (strcmp(entry, "bl") == 0 || strcmp(entry, "back-left") == 0)
            chan = BACK_LEFT;
        else if (strcmp(entry, "br") == 0 || strcmp(entry, "back-right") == 0)
            chan = BACK_RIGHT;
        else if (strcmp(entry, "bc") == 0 || strcmp(entry, "back-center") == 0)
            chan = BACK_CENTER;
        else if (strcmp(entry, "sl") == 0 || strcmp(entry, "side-left") == 0)
            chan = SIDE_LEFT;
        else if (strcmp(entry, "sr") == 0 || strcmp(entry, "side-right") == 0)
            chan = SIDE_RIGHT;
        else
        {
            dbg_csol.Output("Unknown speaker for %s: \"%s\"\n", name, entry);
            continue;
        }

        *sep = '\0';
        do
        {
            ++sep;
        } while (isspace((unsigned char)*sep));

        for (ALint i = 0; i < chans; ++i)
        {
            if (Speaker2Chan[i] == chan)
            {
                long angle = strtol(sep, NULL, 10);
                if (angle >= -180 && angle <= 180)
                    SpeakerAngle[i] = ((ALfloat)angle * 3.1415927f) / 180.0f;
                else
                    dbg_csol.Output("Invalid angle for speaker \"%s\": %ld\n", entry, angle);
                break;
            }
        }
    }

    for (ALint i = 0; i < chans; ++i)
    {
        ALint minIdx = i;
        for (ALint j = i + 1; j < chans; ++j)
        {
            if (SpeakerAngle[j] < SpeakerAngle[minIdx])
                minIdx = j;
        }
        if (minIdx != i)
        {
            ALfloat tmpAngle = SpeakerAngle[i];
            SpeakerAngle[i]      = SpeakerAngle[minIdx];
            SpeakerAngle[minIdx] = tmpAngle;

            Channel tmpChan = Speaker2Chan[i];
            Speaker2Chan[i]      = Speaker2Chan[minIdx];
            Speaker2Chan[minIdx] = tmpChan;
        }
    }
}

void ALCdevice_struct::initPanning()
{
    ALfloat SpeakerAngle[OUTPUTCHANNELS] = {};
    ALint chans = -1;

    for (ALint s = 0; s < OUTPUTCHANNELS; ++s)
    {
        for (ALint s2 = 0; s2 < OUTPUTCHANNELS; ++s2)
        {
            channelMatrix[s][s2] = (s == s2) ? 1.0f : 0.0f;
        }
    }

    switch (format)
    {
    case AL_FORMAT_MONO8:
    case AL_FORMAT_MONO16:
    case AL_FORMAT_MONO_FLOAT32:
        duplicateStereo = false;
        channelMatrix[FRONT_LEFT][FRONT_CENTER]  = 0.70710677f;
        channelMatrix[FRONT_RIGHT][FRONT_CENTER] = 0.70710677f;
        channelMatrix[SIDE_LEFT][FRONT_CENTER]   = 0.70710677f;
        channelMatrix[SIDE_RIGHT][FRONT_CENTER]  = 0.70710677f;
        channelMatrix[BACK_LEFT][FRONT_CENTER]   = 0.70710677f;
        channelMatrix[BACK_RIGHT][FRONT_CENTER]  = 0.70710677f;
        channelMatrix[BACK_CENTER][FRONT_CENTER] = 1.0f;
        numChan = 1;
        speaker2Chan[0] = FRONT_CENTER;
        SpeakerAngle[0] = 0.0f;
        chans = 1;
        break;

    case AL_FORMAT_STEREO8:
    case AL_FORMAT_STEREO16:
    case AL_FORMAT_STEREO_FLOAT32:
        duplicateStereo = false;
        channelMatrix[FRONT_CENTER][FRONT_LEFT]  = 0.70710677f;
        channelMatrix[FRONT_CENTER][FRONT_RIGHT] = 0.70710677f;
        channelMatrix[SIDE_LEFT][FRONT_LEFT]     = 1.0f;
        channelMatrix[SIDE_RIGHT][FRONT_RIGHT]   = 1.0f;
        channelMatrix[BACK_LEFT][FRONT_LEFT]     = 1.0f;
        channelMatrix[BACK_RIGHT][FRONT_RIGHT]   = 1.0f;
        channelMatrix[BACK_CENTER][FRONT_LEFT]   = 0.70710677f;
        channelMatrix[BACK_CENTER][FRONT_RIGHT]  = 0.70710677f;
        numChan = 2;
        speaker2Chan[0] = FRONT_LEFT;
        speaker2Chan[1] = FRONT_RIGHT;
        SpeakerAngle[0] = DEG2RAD(-90.0);
        SpeakerAngle[1] = DEG2RAD(90.0);
        SetSpeakerArrangement("layout", SpeakerAngle, speaker2Chan, 2);
        chans = 2;
        break;

    case AL_FORMAT_QUAD8:
    case AL_FORMAT_QUAD16:
    case AL_FORMAT_QUAD32:
        duplicateStereo = (GetConfigValueBool(NULL, "stereodup", 0) != 0);
        channelMatrix[FRONT_CENTER][FRONT_LEFT]  = 0.70710677f;
        channelMatrix[FRONT_CENTER][FRONT_RIGHT] = 0.70710677f;
        channelMatrix[SIDE_LEFT][FRONT_LEFT]     = 0.70710677f;
        channelMatrix[SIDE_LEFT][BACK_LEFT]      = 0.70710677f;
        channelMatrix[SIDE_RIGHT][FRONT_RIGHT]   = 0.70710677f;
        channelMatrix[SIDE_RIGHT][BACK_RIGHT]    = 0.70710677f;
        channelMatrix[BACK_CENTER][BACK_LEFT]    = 0.70710677f;
        channelMatrix[BACK_CENTER][BACK_RIGHT]   = 0.70710677f;
        numChan = 4;
        speaker2Chan[0] = BACK_LEFT;
        speaker2Chan[1] = FRONT_LEFT;
        speaker2Chan[2] = FRONT_RIGHT;
        speaker2Chan[3] = BACK_RIGHT;
        SpeakerAngle[0] = DEG2RAD(-135.0);
        SpeakerAngle[1] = DEG2RAD(-45.0);
        SpeakerAngle[2] = DEG2RAD(45.0);
        SpeakerAngle[3] = DEG2RAD(135.0);
        SetSpeakerArrangement("layout", SpeakerAngle, speaker2Chan, 4);
        chans = 4;
        break;

    case AL_FORMAT_51CHN8:
    case AL_FORMAT_51CHN16:
    case AL_FORMAT_51CHN32:
        duplicateStereo = (GetConfigValueBool(NULL, "stereodup", 0) != 0);
        channelMatrix[SIDE_LEFT][FRONT_LEFT]   = 0.70710677f;
        channelMatrix[SIDE_LEFT][BACK_LEFT]    = 0.70710677f;
        channelMatrix[SIDE_RIGHT][FRONT_RIGHT] = 0.70710677f;
        channelMatrix[SIDE_RIGHT][BACK_RIGHT]  = 0.70710677f;
        channelMatrix[BACK_CENTER][BACK_LEFT]  = 0.70710677f;
        channelMatrix[BACK_CENTER][BACK_RIGHT] = 0.70710677f;
        numChan = 5;
        speaker2Chan[0] = BACK_LEFT;
        speaker2Chan[1] = FRONT_LEFT;
        speaker2Chan[2] = FRONT_CENTER;
        speaker2Chan[3] = FRONT_RIGHT;
        speaker2Chan[4] = BACK_RIGHT;
        SpeakerAngle[0] = DEG2RAD(-110.0);
        SpeakerAngle[1] = DEG2RAD(-30.0);
        SpeakerAngle[2] = DEG2RAD(0.0);
        SpeakerAngle[3] = DEG2RAD(30.0);
        SpeakerAngle[4] = DEG2RAD(110.0);
        SetSpeakerArrangement("layout", SpeakerAngle, speaker2Chan, 5);
        chans = 5;
        break;

    case AL_FORMAT_61CHN8:
    case AL_FORMAT_61CHN16:
    case AL_FORMAT_61CHN32:
        duplicateStereo = (GetConfigValueBool(NULL, "stereodup", 0) != 0);
        channelMatrix[BACK_LEFT][BACK_CENTER]  = 0.70710677f;
        channelMatrix[BACK_LEFT][SIDE_LEFT]    = 0.70710677f;
        channelMatrix[BACK_RIGHT][BACK_CENTER] = 0.70710677f;
        channelMatrix[BACK_RIGHT][SIDE_RIGHT]  = 0.70710677f;
        numChan = 6;
        speaker2Chan[0] = SIDE_LEFT;
        speaker2Chan[1] = FRONT_LEFT;
        speaker2Chan[2] = FRONT_CENTER;
        speaker2Chan[3] = FRONT_RIGHT;
        speaker2Chan[4] = SIDE_RIGHT;
        speaker2Chan[5] = BACK_CENTER;
        SpeakerAngle[0] = DEG2RAD(-90.0);
        SpeakerAngle[1] = DEG2RAD(-30.0);
        SpeakerAngle[2] = DEG2RAD(0.0);
        SpeakerAngle[3] = DEG2RAD(30.0);
        SpeakerAngle[4] = DEG2RAD(90.0);
        SpeakerAngle[5] = DEG2RAD(180.0);
        SetSpeakerArrangement("layout", SpeakerAngle, speaker2Chan, 6);
        chans = 6;
        break;

    case AL_FORMAT_71CHN8:
    case AL_FORMAT_71CHN16:
    case AL_FORMAT_71CHN32:
        duplicateStereo = (GetConfigValueBool(NULL, "stereodup", 0) != 0);
        channelMatrix[BACK_CENTER][BACK_LEFT]  = 0.70710677f;
        channelMatrix[BACK_CENTER][BACK_RIGHT] = 0.70710677f;
        numChan = 8;
        speaker2Chan[0] = BACK_LEFT;
        speaker2Chan[1] = SIDE_LEFT;
        speaker2Chan[2] = FRONT_LEFT;
        speaker2Chan[3] = FRONT_CENTER;
        speaker2Chan[4] = FRONT_RIGHT;
        speaker2Chan[5] = SIDE_RIGHT;
        speaker2Chan[6] = BACK_RIGHT;
        speaker2Chan[7] = LFE;
        SpeakerAngle[0] = DEG2RAD(-150.0);
        SpeakerAngle[1] = DEG2RAD(-90.0);
        SpeakerAngle[2] = DEG2RAD(-30.0);
        SpeakerAngle[3] = DEG2RAD(0.0);
        SpeakerAngle[4] = DEG2RAD(30.0);
        SpeakerAngle[5] = DEG2RAD(90.0);
        SpeakerAngle[6] = DEG2RAD(150.0);
        SpeakerAngle[7] = 0.0f;
        SetSpeakerArrangement("layout", SpeakerAngle, speaker2Chan, 8);
        chans = 7;
        break;

    default:
        break;
    }

    if (GetConfigValueBool(NULL, "scalemix", 0))
    {
        ALfloat maxscale = 1.0f;
        for (ALint s = 0; s < OUTPUTCHANNELS; ++s)
        {
            ALfloat scale = 0.0f;
            for (ALint s2 = 0; s2 < OUTPUTCHANNELS; ++s2)
                scale += channelMatrix[s2][s];
            maxscale = fmaxf(maxscale, scale);
        }

        ALfloat invScale = 1.0f / maxscale;
        for (ALint s = 0; s < OUTPUTCHANNELS; ++s)
        {
            for (ALint s2 = 0; s2 < OUTPUTCHANNELS; ++s2)
                channelMatrix[s2][s] *= invScale;
        }
    }

    for (ALint pos = 0; pos < LUT_NUM; ++pos)
    {
        for (ALint s = 0; s < OUTPUTCHANNELS; ++s)
            panningLUT[OUTPUTCHANNELS * pos + s] = 0.0f;

        if (chans == 1)
        {
            panningLUT[OUTPUTCHANNELS * pos + speaker2Chan[0]] = 1.0f;
            continue;
        }

        ALfloat alpha;
        if (pos < QUADRANT_NUM)
        {
            alpha = (ALfloat)atan((double)((ALfloat)pos / (ALfloat)(QUADRANT_NUM - pos)));
        }
        else if (pos < 2 * QUADRANT_NUM)
        {
            alpha = (ALfloat)atan((double)((ALfloat)(pos - QUADRANT_NUM) / (ALfloat)(2 * QUADRANT_NUM - pos))) + 1.5707964f;
        }
        else if (pos < 3 * QUADRANT_NUM)
        {
            alpha = (ALfloat)atan((double)((ALfloat)(pos - 2 * QUADRANT_NUM) / (ALfloat)(3 * QUADRANT_NUM - pos))) - 3.1415927f;
        }
        else
        {
            alpha = (ALfloat)atan((double)((ALfloat)(pos - 3 * QUADRANT_NUM) / (ALfloat)(4 * QUADRANT_NUM - pos))) - 1.5707964f;
        }

        ALint s;
        for (s = 0; s < chans - 1; ++s)
        {
            if (alpha >= SpeakerAngle[s] && alpha < SpeakerAngle[s + 1])
            {
                ALfloat theta = ((alpha - SpeakerAngle[s]) * 1.5707964f) / (SpeakerAngle[s + 1] - SpeakerAngle[s]);
                panningLUT[OUTPUTCHANNELS * pos + speaker2Chan[s]]     = (ALfloat)cos((double)theta);
                panningLUT[OUTPUTCHANNELS * pos + speaker2Chan[s + 1]] = (ALfloat)sin((double)theta);
                break;
            }
        }

        if (s == chans - 1)
        {
            if (alpha < SpeakerAngle[0])
                alpha += 6.2831855f;
            ALfloat theta = ((alpha - SpeakerAngle[s]) * 1.5707964f) / (SpeakerAngle[0] + 6.2831855f - SpeakerAngle[s]);
            panningLUT[OUTPUTCHANNELS * pos + speaker2Chan[s]] = (ALfloat)cos((double)theta);
            panningLUT[OUTPUTCHANNELS * pos + speaker2Chan[0]] = (ALfloat)sin((double)theta);
        }
    }
}

extern "C" ALCenum alcGetError(ALCdevice* device)
{
    return device->error;
}

extern "C" ALCdevice* alcOpenDevice(const ALCchar* devicename)
{
    (void)devicename;
#if defined(_WIN32)
    ALCdevice* pDevice = new ALCdevice_dsound();
#elif defined(__APPLE__)
    ALCdevice* pDevice = new ALCdevice_coreaudio();
#else
    ALCdevice* pDevice = new ALCdevice_openal();
#endif
    pDevice->openPlayback((char*)"null");
    if (alGetError() != AL_NO_ERROR ||
        (pDevice->initPanning(), alGetError() != AL_NO_ERROR) ||
        (pDevice->resetPlayback(), alGetError() != AL_NO_ERROR) ||
        (pDevice->startPlayback(), alGetError() != AL_NO_ERROR))
    {
        delete pDevice;
        rel_csol.Output("Could not initialize audio output device.  Falling back to use dummy output.\n");

        pDevice = new ALCdevice_null();
        pDevice->openPlayback((char*)"null");
        pDevice->initPanning();
        pDevice->resetPlayback();
        pDevice->startPlayback();
    }
    return pDevice;
}

extern "C" ALCboolean alcCloseDevice(ALCdevice* device)
{
    device->stopPlayback();
    device->closePlayback();
    delete device;
    return ALC_TRUE;
}

extern "C" void alc_deinit(void)
{
}

extern "C" void alc_init(void)
{
}

extern "C" ALCdevice* alcCaptureOpenDevice(const ALCchar* devicename, ALCuint frequency, ALCenum format, ALCsizei samples)
{
    (void)frequency;
    (void)format;
    (void)samples;
#if defined(_WIN32)
    (void)devicename;
    return NULL;
#elif defined(__APPLE__)
    return ALCdevice_capture_coreaudio::GetCaptureDevice(devicename);
#else
    return ALCdevice_capture_openal::GetCaptureDevice(devicename);
#endif
}

extern "C" ALCboolean alcCaptureCloseDevice(ALCdevice* device)
{
    device->stopRecording();
    device->closeRecording();
    return ALC_TRUE;
}

extern "C" void alcCaptureStart(ALCdevice* device)
{
    device->startRecording();
}

extern "C" void alcCaptureStop(ALCdevice* device)
{
    device->stopRecording();
}

extern "C" void alcCaptureSamples(ALCdevice* device, ALCvoid* buffer, ALCsizei samples)
{
    device->getRecordingData(buffer, samples);
}

extern "C" void alcGetIntegerv(ALCdevice* device, ALCenum param, ALCsizei size, ALCint* values)
{
    if (param == ALC_CAPTURE_SAMPLES)
    {
        if (values != NULL && size > 0)
        {
            *values = device->getRecordingDataLen();
        }
    }
    else
    {
        dbg_csol.Output("YYOpenAl alcGetIntegerv currently does not support parameter %d\n", param);
    }
}

extern "C" const ALCchar* alcGetString(ALCdevice* device, ALCenum param)
{
    if (param == ALC_DEVICE_SPECIFIER)
    {
        if (device == NULL)
            return NULL;
        return "YYOpenAL Device";
    }
    else if (param == ALC_CAPTURE_DEVICE_SPECIFIER)
    {
        if (device == NULL)
        {
#if defined(_WIN32)
            return "";
#elif defined(__APPLE__)
            return "default\0";
#else
            return ALCdevice_capture_openal::GetDeviceString();
#endif
        }

        dbg_csol.Output("YYOpenAl alcGetString currently does not support getting the name of a device\n");
        return NULL;
    }
    else
    {
        dbg_csol.Output("YYOpenAl alcGetIntegerv currently does not support parameter %d\n", param);
        return NULL;
    }
}
