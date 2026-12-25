#ifndef __YOYO_AL_SHIM_ALC_H__
#define __YOYO_AL_SHIM_ALC_H__

/* Minimal ALC 1.1 C header binding freealut to YoYo's embedded YYOpenAL */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ALCdevice_struct  ALCdevice;
typedef struct ALCcontext_struct ALCcontext;
typedef char           ALCboolean;
typedef char           ALCchar;
typedef signed char    ALCbyte;
typedef unsigned char  ALCubyte;
typedef short          ALCshort;
typedef unsigned short ALCushort;
typedef int            ALCint;
typedef unsigned int   ALCuint;
typedef int            ALCsizei;
typedef int            ALCenum;
typedef void           ALCvoid;

#define ALC_FALSE    0
#define ALC_TRUE     1
#define ALC_NO_ERROR 0

extern ALCdevice*  alcOpenDevice(const ALCchar* devicename);
extern ALCboolean  alcCloseDevice(ALCdevice* device);
extern ALCcontext* alcCreateContext(ALCdevice* device, const ALCint* attrlist);
extern ALCboolean  alcMakeContextCurrent(ALCcontext* context);
extern void        alcDestroyContext(ALCcontext* context);
extern ALCcontext* alcGetCurrentContext(void);
extern ALCdevice*  alcGetContextsDevice(ALCcontext* context);
extern ALCenum     alcGetError(ALCdevice* device);

#ifdef __cplusplus
}
#endif

#endif /* __YOYO_AL_SHIM_ALC_H__ */
