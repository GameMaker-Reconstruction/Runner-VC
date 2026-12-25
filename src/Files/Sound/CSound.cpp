// ============================================================================
// Files/Sound/CSound.cpp
// Legacy GameMaker sound resource class (CSound).
// ============================================================================

#include <string.h>
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYStd.h"
#include "Files/Support/Support_File.h"
#include "Files/Support/Support_Stream.h"
#include "Files/Sound/CSound.h"
#include "Files/Sound/Sound_DirectX.h"

const char* g_pSoundLoadName = NULL;

CSound::CSound()
{
    instance_handle = NULL;
    s_kind          = 0;
    s_extension     = NULL;
    s_origname      = NULL;
    s_sound         = NULL;
    s_preload       = false;
    s_effects       = 0;
    s_volume        = 0.0;
    s_pan           = 0.0;
    s_soundid       = 0;
    s_fname         = NULL;
    m_pBuffer       = NULL;
    m_WAVindex      = 0;

    instance_handle = this;
    s_sound         = NULL;
    s_soundid       = -1;
    Clear();
}

CSound::~CSound()
{
    Clear();
}

void CSound::Clear()
{
    s_kind = -1;
    if (s_extension != NULL)
    {
        MemoryManager::Free(s_extension);
        s_extension = NULL;
    }
    if (s_origname != NULL)
    {
        MemoryManager::Free(s_origname);
        s_origname = NULL;
    }

    s_effects = 0;
    s_volume  = 1.0;
    s_pan     = 0.0;
    s_preload = true;

    if (s_sound != NULL)
    {
        s_sound->Free();
    }
    s_sound = NULL;

    if (s_soundid >= 0)
    {
        SND_Delete(s_soundid);
    }
    s_soundid = -1;

    if (s_fname != NULL)
    {
        MemoryManager::Free(s_fname);
        s_fname = NULL;
    }
}

bool CSound::LoadFromStream(CStream* str)
{
    Clear();
    int version = str->ReadInteger();
    if (version != 600 && version != 800)
    {
        return false;
    }

    s_kind = str->ReadInteger();
    if (s_extension != NULL)
    {
        MemoryManager::Free(s_extension);
        s_extension = NULL;
    }
    str->ReadString(s_extension);

    if (s_origname != NULL)
    {
        MemoryManager::Free(s_origname);
        s_origname = NULL;
    }
    str->ReadString(s_origname);

    if (str->ReadBoolean())
    {
        if (version == 600)
        {
            str->SkipCompressedStream();
            s_sound = NULL;
        }
        else
        {
            s_sound = str->ReadStream();
        }
    }

    s_effects = str->ReadInteger();
    s_volume  = str->ReadReal();
    s_pan     = str->ReadReal();
    s_preload = str->ReadBoolean();
    return true;
}

bool CSound::LoadFromFile(String fname, int kind, bool preload)
{
    Clear();
    if (!FileExists(fname))
    {
        return false;
    }

    s_extension = YYStrDup(ExtractFileExt(fname));
    s_origname  = YYStrDup(ExtractFileName(fname));
    s_sound     = new CStream(0);
    s_sound->LoadFromFile(fname, 0);
    s_kind    = kind;
    s_preload = preload;

    if (preload)
    {
        Restore();
    }
    return true;
}

void CSound::Prepare()
{
    if (s_preload)
    {
        Restore();
    }
}

bool CSound::LoadFromChunk(YYSound* _pSound, uint8* _pBase)
{
    (void)_pBase;
    Clear();

    s_kind = _pSound->kind;
    const char* pExt  = (_pSound->pExtension != 0) ? (const char*)(g_pWADBaseAddress + _pSound->pExtension) : NULL;
    const char* pOrig = (_pSound->pOrigName  != 0) ? (const char*)(g_pWADBaseAddress + _pSound->pOrigName)  : NULL;
    s_extension = YYStrDup(pExt);
    s_origname  = YYStrDup(pOrig);
    s_effects   = _pSound->effects;
    s_volume    = (double)_pSound->volume;
    s_pan       = (double)_pSound->pan;
    s_preload   = (_pSound->preload != 0);
    m_WAVindex  = _pSound->SampleIndex;
    return true;
}

void CSound::Restore()
{
    g_pSoundLoadName = s_origname;

    if (s_kind != 0 && strncmp(s_extension, ".mp3", 4) == 0)
    {
        s_soundid = SND_AddFromMemory((void*)NULL, s_kind);
        return;
    }

    if (s_kind >= 0 && s_kind != 3)
    {
        if (s_sound == NULL && m_pBuffer == NULL)
        {
            return;
        }

        if (m_pBuffer != NULL)
        {
            s_soundid = SND_AddFromMemory(m_pBuffer, s_kind);
        }
        else
        {
            s_soundid = SND_AddFromMemory(s_sound, s_kind);
        }

        if (s_soundid == -1)
        {
            s_kind = 3;
        }
    }

    if (s_kind == 3)
    {
        s_soundid = SND_AddFromMemory((void*)NULL, 3);
    }

    if (s_soundid >= 0)
    {
        if (s_effects > 0)
        {
            SND_Set_Effect(s_soundid, s_effects);
        }
        if (s_soundid >= 0)
        {
            SND_Set_Volume(s_soundid, s_volume, 0);
            if (s_soundid >= 0)
            {
                SND_Set_Panning(s_soundid, s_pan);
            }
        }
    }
}

void CSound::Discard()
{
    if (s_soundid >= 0)
    {
        SND_Delete(s_soundid);
    }
    s_soundid = -1;
}

int CSound::GetSoundId()
{
    if (s_soundid < 0)
    {
        Restore();
    }
    return s_soundid;
}
