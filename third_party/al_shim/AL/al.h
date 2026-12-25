#ifndef __YOYO_AL_SHIM_AL_H__
#define __YOYO_AL_SHIM_AL_H__

/* Minimal OpenAL 1.1 C header binding freealut to YoYo's embedded YYOpenAL */

#ifdef __cplusplus
extern "C" {
#endif

typedef char           ALboolean;
typedef char           ALchar;
typedef signed char    ALbyte;
typedef unsigned char  ALubyte;
typedef short          ALshort;
typedef unsigned short ALushort;
typedef int            ALint;
typedef unsigned int   ALuint;
typedef int            ALsizei;
typedef int            ALenum;
typedef float          ALfloat;
typedef double         ALdouble;
typedef void           ALvoid;

#define AL_NONE              0
#define AL_FALSE             0
#define AL_TRUE              1
#define AL_NO_ERROR          0
#define AL_INVALID_NAME      0xA001
#define AL_INVALID_ENUM      0xA002
#define AL_INVALID_VALUE     0xA003
#define AL_INVALID_OPERATION 0xA004
#define AL_OUT_OF_MEMORY     0xA005

#define AL_FORMAT_MONO8      0x1100
#define AL_FORMAT_MONO16     0x1101
#define AL_FORMAT_STEREO8    0x1102
#define AL_FORMAT_STEREO16   0x1103

extern ALenum alGetError(void);
extern void   alGenBuffers(ALsizei n, ALuint* buffers);
extern void   alDeleteBuffers(ALsizei n, const ALuint* buffers);
extern void   alBufferData(ALuint bid, ALenum format, const ALvoid* data, ALsizei size, ALsizei freq);

#ifdef __cplusplus
}
#endif

#endif /* __YOYO_AL_SHIM_AL_H__ */
