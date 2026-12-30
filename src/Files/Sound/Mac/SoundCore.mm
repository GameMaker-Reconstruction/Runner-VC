// ============================================================================
// Files/Sound/Mac/SoundCore.mm
// macOS Cocoa NSSound legacy WAV, MIDI, and MP3 audio playback bridge.
// Compiled with Manual Retain-Release (-fno-objc-arc).
// ============================================================================

#import <Cocoa/Cocoa.h>
#include <math.h>
#include <stdlib.h>

#include "Files/Sound/Mac/SoundCore.h"

extern char* g_pGameName;

// ============================================================================
// Module globals and legacy WAV multi-channel sound wrapper
// ============================================================================

static const int MAX_WAV_CHANNELS = 8;

struct SAudioArray
{
    int       Magic;
    int       ID;
    int       CurrentIndex;
    float     Volume;
    NSSound** Samples;
};

float     g_MasterVolume = 1.0f;
float     g_MP3Volume    = 1.0f;
NSSound*  g_MP3Player    = nil;
bool      g_MP3Playing   = false;
NSString* g_MP3FileName  = nil;
int       g_ID           = 0;

// ============================================================================
// Internal MIDI / temporary file helpers
// ============================================================================

static bool IsMidi(NSData* data)
{
    char midiSig[4];
    [data getBytes:midiSig length:4];
    return (midiSig[0] == 'M' && midiSig[1] == 'T' && midiSig[2] == 'h' && midiSig[3] == 'd');
}

static NSURL* tempURLWithExt(NSString* ext)
{
    static int nNext = 0;
    NSString*  tempFullName = nil;

    do
    {
        NSString* tempName = [NSString stringWithFormat:@"yoyoTempDeleteMe_%06d.%@", nNext, ext];
        ++nNext;
        tempFullName = [NSTemporaryDirectory() stringByAppendingPathComponent:tempName];
    } while ([[NSFileManager defaultManager] fileExistsAtPath:tempFullName]);

    return [NSURL fileURLWithPath:tempFullName];
}

static NSURL* saveSoundDataToTempURL(NSData* data, NSString* ext)
{
    NSURL* tempURL = tempURLWithExt(ext);
    [data writeToURL:tempURL atomically:YES];
    return tempURL;
}

static NSSound* initSoundData(NSData* data)
{
    NSSound* sound = nil;
    if (IsMidi(data))
    {
        NSURL* tempURL = saveSoundDataToTempURL(data, @"mid");
        sound = [[NSSound alloc] initWithContentsOfURL:tempURL byReference:NO];
        [[NSFileManager defaultManager] removeItemAtURL:tempURL error:nil];
    }
    else
    {
        sound = [[NSSound alloc] initWithData:data];
    }
    return [sound autorelease];
}

// ============================================================================
// Public macOS audio API
// ============================================================================

void Mac_InitAudio()
{
    g_MP3Player = nil;
}

void Mac_QuitAudio()
{
}

void* Mac_InitWAV(void* pData, int _size)
{
    SAudioArray* pAudio = (SAudioArray*)malloc(sizeof(SAudioArray) + sizeof(NSSound*) * MAX_WAV_CHANNELS);
    if (pAudio == NULL)
    {
        return NULL;
    }

    pAudio->Samples = (NSSound**)(pAudio + 1);
    for (int i = 0; i < MAX_WAV_CHANNELS; ++i)
    {
        pAudio->Samples[i] = nil;
    }

    NSData* data = [[NSData alloc] initWithBytesNoCopy:pData length:(NSUInteger)_size freeWhenDone:NO];
    for (int i = 0; i < MAX_WAV_CHANNELS; ++i)
    {
        pAudio->Samples[i] = initSoundData(data);
        if (pAudio->Samples[i] == nil)
        {
            for (int j = 0; j < i; ++j)
            {
                [pAudio->Samples[j] release];
            }
            [data autorelease];
            free(pAudio);
            return NULL;
        }
        [pAudio->Samples[i] retain];
        [pAudio->Samples[i] setLoops:NO];
    }

    [data autorelease];
    pAudio->CurrentIndex = 0;
    pAudio->Volume       = 1.0f;
    pAudio->Magic        = 0x12345678;
    pAudio->ID           = g_ID++;
    return pAudio;
}

void Mac_Play(void* pData, bool _loop)
{
    SAudioArray* pAudio = (SAudioArray*)pData;
    [pAudio->Samples[pAudio->CurrentIndex] setLoops:(_loop ? YES : NO)];

    NSSound* pSound = pAudio->Samples[pAudio->CurrentIndex];
    pAudio->CurrentIndex++;
    if (pAudio->CurrentIndex >= MAX_WAV_CHANNELS)
    {
        pAudio->CurrentIndex = 0;
    }

    if (pSound != nil)
    {
        [pSound setVolume:pAudio->Volume];
        [pSound setVolume:(pAudio->Volume * g_MasterVolume)];
        [pSound stop];
        [pSound play];
    }
    else
    {
        NSLog(@"Mac_Play() - something went wrong - debugger time!");
    }
}

void Mac_Stop(void* pData)
{
    SAudioArray* pAudio = (SAudioArray*)pData;
    if (pAudio != NULL)
    {
        for (int i = 0; i < MAX_WAV_CHANNELS; ++i)
        {
            if (pAudio->Samples[i] != nil)
            {
                [pAudio->Samples[i] stop];
            }
        }
        pAudio->CurrentIndex = 0;
    }
}

void Mac_WAV_SetVolume(void* pData, float _vol)
{
    SAudioArray* pAudio = (SAudioArray*)pData;
    if (pAudio != NULL)
    {
        float clampedVol = fminf(_vol, 1.0f);
        pAudio->Volume   = clampedVol;

        for (int i = 0; i < MAX_WAV_CHANNELS; ++i)
        {
            if (pAudio->Samples[i] != nil && [pAudio->Samples[i] isPlaying])
            {
                [pAudio->Samples[i] setVolume:(clampedVol * g_MasterVolume)];
            }
        }
        pAudio->CurrentIndex = 0;
    }
}

bool Mac_Playing(void* pData)
{
    SAudioArray* pAudio = (SAudioArray*)pData;
    if (pAudio != NULL)
    {
        for (int i = 0; i < MAX_WAV_CHANNELS; ++i)
        {
            if (pAudio->Samples[i] != nil)
            {
                return [pAudio->Samples[i] isPlaying] ? true : false;
            }
        }
    }
    return false;
}

void Mac_PlayMP3(const char* _pFileName, bool _loop)
{
    NSString* lowerName = [[NSString stringWithUTF8String:_pFileName] lowercaseString];
    NSString* fullPath  = [NSString stringWithFormat:@"%@/%@", [[NSBundle mainBundle] resourcePath], lowerName];

    if (![[NSFileManager defaultManager] fileExistsAtPath:fullPath] && g_pGameName != NULL)
    {
        NSString* gameDir = [[NSString stringWithUTF8String:g_pGameName] stringByDeletingLastPathComponent];
        fullPath = [gameDir stringByAppendingPathComponent:lowerName];
    }

    if (g_MP3FileName == nil || [fullPath compare:g_MP3FileName options:NSCaseInsensitiveSearch] != NSOrderedSame)
    {
        [g_MP3Player release];
        g_MP3Player = [[NSSound alloc] initWithContentsOfFile:fullPath byReference:NO];

        [g_MP3FileName release];
        g_MP3FileName = [fullPath copy];

        if (g_MP3Player == nil)
        {
            NSLog(@"MP3 error - %@", (id)nil);
        }
    }

    [g_MP3Player setVolume:g_MP3Volume];
    [g_MP3Player setCurrentTime:0.0];

    if (g_MP3Player != nil)
    {
        [g_MP3Player setVolume:g_MP3Volume];
        [g_MP3Player play];
        [g_MP3Player setLoops:(_loop ? YES : NO)];
        g_MP3Playing = true;
    }
    else
    {
        NSError* err = nil;
        NSLog(@"MP3 error - %@", [err description]);
        [g_MP3FileName release];
        g_MP3FileName = nil;
    }
}

void Mac_MP3_SetVolume(float _vol)
{
    g_MP3Volume = _vol;
    if (g_MP3Player != nil)
    {
        [g_MP3Player setVolume:(_vol * g_MasterVolume)];
    }
}

void Mac_StopMP3()
{
    if (g_MP3Player != nil)
    {
        [g_MP3Player stop];
    }
}

void Mac_PauseMP3()
{
    if (g_MP3Player != nil)
    {
        [g_MP3Player pause];
    }
}

void Mac_ResumeMP3()
{
    if (g_MP3Player != nil)
    {
        [g_MP3Player resume];
    }
}

bool Mac_PlayingMP3()
{
    return (g_MP3Player != nil) && ([g_MP3Player isPlaying] == YES);
}

void Mac_SetMasterVolume(float _vol)
{
    g_MasterVolume = _vol;
}

void Mac_Tick()
{
}

void Mac_CloseAudio()
{
}

void OpenAL_Setup(IniFile* _pIni)
{
    (void)_pIni;
}
