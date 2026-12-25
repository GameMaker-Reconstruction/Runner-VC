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
    /* +0x0000 */ CSound*  instance_handle;
    /* +0x0004 */ int      s_kind;
    /* +0x0008 */ String   s_extension;
    /* +0x000c */ String   s_origname;
    /* +0x0010 */ CStream* s_sound;
    /* +0x0014 */ bool     s_preload;
    /* +0x0018 */ int      s_effects;
    /* +0x001c */ double   s_volume;
    /* +0x0024 */ double   s_pan;
    /* +0x002c */ int      s_soundid;
    /* +0x0030 */ String   s_fname;
    /* +0x0034 */ void*    m_pBuffer;
    /* +0x0038 */ int      m_WAVindex;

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

YY_LAYOUT_ASSERT(sizeof(CSound) == 60,                             "CSound size mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, instance_handle) == 0x00,        "CSound::instance_handle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_kind)          == 0x04,        "CSound::s_kind offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_extension)     == 0x08,        "CSound::s_extension offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_origname)      == 0x0c,        "CSound::s_origname offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_sound)         == 0x10,        "CSound::s_sound offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_preload)       == 0x14,        "CSound::s_preload offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_effects)       == 0x18,        "CSound::s_effects offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_volume)        == 0x1c,        "CSound::s_volume offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_pan)           == 0x24,        "CSound::s_pan offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_soundid)       == 0x2c,        "CSound::s_soundid offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, s_fname)         == 0x30,        "CSound::s_fname offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, m_pBuffer)       == 0x34,        "CSound::m_pBuffer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSound, m_WAVindex)      == 0x38,        "CSound::m_WAVindex offset mismatch");

extern const char* g_pSoundLoadName;

#endif // __CSOUND_H__
