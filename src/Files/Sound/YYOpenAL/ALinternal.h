#ifndef __YYOPENAL_ALINTERNAL_H__
#define __YYOPENAL_ALINTERNAL_H__

// ============================================================================
// Files/Sound/YYOpenAL/ALinternal.h
// Internal YYOpenAL constants, channel definitions, math helpers, and
// internal/public OpenAL & ALC declarations.
// ============================================================================

#include <math.h>
#include <stddef.h>
#include "Platform/common.h"
#include "Files/Sound/SoundHardware.h"

// ============================================================================
// Additional OpenAL 1.1 / ALext constants not declared in SoundHardware.h
// ============================================================================

#ifndef AL_INVALID_NAME
#define AL_INVALID_NAME                 0xA001
#define AL_INVALID_ENUM                 0xA002
#define AL_INVALID_VALUE                0xA003
#define AL_INVALID_OPERATION            0xA004
#define AL_OUT_OF_MEMORY                0xA005
#endif

#ifndef AL_CONE_INNER_ANGLE
#define AL_CONE_INNER_ANGLE             0x1001
#define AL_CONE_OUTER_ANGLE             0x1002
#define AL_CONE_OUTER_GAIN              0x1022
#endif

#ifndef AL_SOURCE_TYPE
#define AL_SOURCE_TYPE                  0x1027
#define AL_STATIC                       0x1028
#define AL_STREAMING                    0x1029
#define AL_UNDETERMINED                 0x1030
#endif

#ifndef AL_DOPPLER_FACTOR
#define AL_DOPPLER_FACTOR               0xC000
#endif

#ifndef AL_FORMAT_QUAD8
#define AL_FORMAT_QUAD8                 0x1204
#define AL_FORMAT_QUAD16                0x1205
#define AL_FORMAT_QUAD32                0x1206
#define AL_FORMAT_51CHN8                0x120A
#define AL_FORMAT_51CHN16               0x120B
#define AL_FORMAT_51CHN32               0x120C
#define AL_FORMAT_61CHN8                0x120D
#define AL_FORMAT_61CHN16               0x120E
#define AL_FORMAT_61CHN32               0x120F
#define AL_FORMAT_71CHN8                0x1210
#define AL_FORMAT_71CHN16               0x1211
#define AL_FORMAT_71CHN32               0x1212
#endif

#ifndef AL_FORMAT_QUAD8_LOKI
#define AL_FORMAT_QUAD8_LOKI            0x10004
#define AL_FORMAT_QUAD16_LOKI           0x10005
#endif

#ifndef AL_FORMAT_MONO_FLOAT32
#define AL_FORMAT_MONO_FLOAT32          0x10010
#define AL_FORMAT_STEREO_FLOAT32        0x10011
#define AL_FORMAT_MONO_DOUBLE_EXT       0x10012
#define AL_FORMAT_STEREO_DOUBLE_EXT     0x10013
#endif

#ifndef ALC_NO_ERROR
#define ALC_NO_ERROR                    0
#define ALC_FALSE                       0
#define ALC_TRUE                        1
#endif

// Fixed-point resampling and panning LUT constants
#define FRACTIONBITS                    14
#define FRACTIONONE                     (1 << FRACTIONBITS)
#define FRACTIONMASK                    (FRACTIONONE - 1)

#define QUADRANT_NUM                    128
#define LUT_NUM                         (4 * QUADRANT_NUM)

#ifndef M_PI
#define M_PI                            3.14159265358979323846
#endif

// ============================================================================
// Output speaker channel enum (Files/Sound/YYOpenAL/ALinternal.h:11)
// ============================================================================

typedef enum
{
    FRONT_LEFT      = 0,
    FRONT_RIGHT     = 1,
    FRONT_CENTER    = 2,
    LFE             = 3,
    BACK_LEFT       = 4,
    BACK_RIGHT      = 5,
    BACK_CENTER     = 6,
    SIDE_LEFT       = 7,
    SIDE_RIGHT      = 8,
    OUTPUTCHANNELS  = 9
} Channel;

YY_LAYOUT_ASSERT(sizeof(Channel) == 4, "Channel enum size mismatch");

// ============================================================================
// Additional OpenAL / ALC C ABI declarations
// ============================================================================

#ifdef __cplusplus
extern "C" {
#endif

ALCenum     alcGetError(ALCdevice* device);
ALCdevice*  alcOpenDevice(const ALCchar* devicename);
ALCboolean  alcCloseDevice(ALCdevice* device);
void        alc_deinit(void);
void        alc_init(void);

ALCcontext* alcCreateContext(ALCdevice* device, const ALCint* attrlist);
ALCboolean  alcMakeContextCurrent(ALCcontext* context);
void        alcProcessContext(ALCcontext* context);
void        alcSuspendContext(ALCcontext* context);
void        alcDestroyContext(ALCcontext* context);

void        alSourcePlayv(int nsids, const ALuint* sids);

#ifdef __cplusplus
}
#endif

// ============================================================================
// Internal YYOpenAL globals & functions
// ============================================================================

struct ALbuffer;
struct ALsource;

extern ALCcontext_struct* g_pCurrentContext;
extern ALenum             g_ALError;

void        ALCInit();
ALenum      alSetError(ALCcontext* context, ALenum _enum);

ALuint      channelsFromFormat(ALenum format);
ALuint      bytesFromFormat(ALenum format);
void        ConvertData(ALfloat* dst, const void* src, ALint origBytes, ALsizei len);
ALenum      LoadAndConvertData(ALbuffer* ALBuf, const void* data, ALsizei size, ALuint freq, ALenum OrigFormat, ALenum NewFormat);

const char* GetConfigValue(const char* blockName, const char* keyName, const char* def);
int         ConfigValueExists(const char* blockName, const char* keyName);
int         GetConfigValueInt(const char* blockName, const char* keyName, int def);
float       GetConfigValueFloat(const char* blockName, const char* keyName, float def);
int         GetConfigValueBool(const char* blockName, const char* keyName, int def);

void        aluMixData(ALCdevice* pDevice, void* buffer, ALsizei size);
void        aluAdvanceSource(ALCdevice* pDevice, ALsizei size);
void        YYAudioDrawDebug();

// ============================================================================
// Static inline 3D audio math helpers (Files/Sound/YYOpenAL/ALinternal.h:60)
// ============================================================================

static inline void aluCrossproduct(const ALfloat* inVector1, const ALfloat* inVector2, ALfloat* outVector)
{
    outVector[0] = inVector1[1] * inVector2[2] - inVector1[2] * inVector2[1];
    outVector[1] = inVector1[2] * inVector2[0] - inVector1[0] * inVector2[2];
    outVector[2] = inVector1[0] * inVector2[1] - inVector1[1] * inVector2[0];
}

static inline ALfloat aluDotproduct(const ALfloat* inVector1, const ALfloat* inVector2)
{
    return inVector1[0] * inVector2[0] + inVector1[1] * inVector2[1] + inVector1[2] * inVector2[2];
}

static inline void aluNormalize(ALfloat* inVector)
{
    ALfloat length = sqrtf(aluDotproduct(inVector, inVector));
    if (length != 0.0f)
    {
        ALfloat inverse_length = 1.0f / length;
        inVector[0] *= inverse_length;
        inVector[1] *= inverse_length;
        inVector[2] *= inverse_length;
    }
}

static inline void aluMatrixVector(ALfloat* vector, ALfloat w, ALfloat matrix[4][4])
{
    ALfloat temp[4] = {
        vector[0], vector[1], vector[2], w
    };

    vector[0] = temp[0] * matrix[0][0] + temp[1] * matrix[1][0] + temp[2] * matrix[2][0] + temp[3] * matrix[3][0];
    vector[1] = temp[0] * matrix[0][1] + temp[1] * matrix[1][1] + temp[2] * matrix[2][1] + temp[3] * matrix[3][1];
    vector[2] = temp[0] * matrix[0][2] + temp[1] * matrix[1][2] + temp[2] * matrix[2][2] + temp[3] * matrix[3][2];
}

static inline ALint aluCart2LUTpos(ALfloat re, ALfloat im)
{
    ALint pos = 0;
    ALfloat denom = fabsf(re) + fabsf(im);
    if (denom > 0.0f)
        pos = (ALint)(QUADRANT_NUM * fabsf(im) / denom + 0.5f);

    if (re < 0.0f)
        pos = 2 * QUADRANT_NUM - pos;
    if (im < 0.0f)
        pos = LUT_NUM - pos;
    return pos % LUT_NUM;
}

#endif // __YYOPENAL_ALINTERNAL_H__
