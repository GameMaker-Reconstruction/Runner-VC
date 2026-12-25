#ifndef __CSOUND_H__
#define __CSOUND_H__

// ============================================================================
// Files/Sound/CSound.h
// Legacy GameMaker sound resource class (CSound, 60 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Files/Runner/YYFile.h"

class CStream;

// ============================================================================
// CSound (Files/Sound/CSound.h:36, sizeof == 60)
// ============================================================================

class CSound
{
public:
    CSound*  instance_handle;
    int      s_kind;
    String   s_extension;
    String   s_origname;
    CStream* s_sound;
    bool     s_preload;
    int      s_effects;
    double   s_volume;
    double   s_pan;
    int      s_soundid;
    String   s_fname;
    void*    m_pBuffer;
    int      m_WAVindex;

    CSound();
    ~CSound();

    CSound* Create() { return this; }
    void    Destroy() {}

    void    Clear();
    bool    LoadFromStream(CStream* str);
    bool    LoadFromFile(String fname, int kind, bool preload);
    bool    LoadFromChunk(YYSound* _pSound, uint8* _pBase);
    void    Prepare();
    void    Restore();
    void    Discard();
    int     GetSoundId();

    bool    Preload()      { return s_preload; }
    String  GetExtension() { return s_extension; }
    String  GetFileName()  { return s_origname; }
    int     Kind()         { return s_kind; }
    int     Effects()      { return s_effects; }
    double  Volume()       { return s_volume; }
    double  Pan()          { return s_pan; }
};

extern const char* g_pSoundLoadName;

#endif // __CSOUND_H__
