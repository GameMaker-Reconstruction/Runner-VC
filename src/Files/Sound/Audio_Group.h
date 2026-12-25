#ifndef __AUDIO_GROUP_H__
#define __AUDIO_GROUP_H__

// ============================================================================
// Files/Sound/Audio_Group.h
// Asynchronous audio group loader and manager (CAudioGroup, 40 bytes;
// CAudioGroupMan, 8 bytes).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"
#include "Platform/Thread.h"
#include "Files/Platform/cARRAY_CLASS.h"

class cAudio_Sound;

// ============================================================================
// CAudioGroup (Files/Sound/Audio_Group.h:10, sizeof == 40)
// ============================================================================

class CAudioGroup
{
public:
    enum eLoadState
    {
        eLS_Unloaded  = 0,
        eLS_Loading   = 1,
        eLS_Loaded    = 2,
        eLS_Unloading = 3,
        eLS_NumStates = 4,
    };

    eLoadState     m_eLoadState;
    int            m_groupId;
    int            m_soundCount;
    int            m_soundsAdded;
    int            m_soundsLoaded;
    int            m_loadProgress;
    void*          m_pData;
    const char*    m_pszName;
    CThread*       m_pLoadThread;
    cAudio_Sound** m_ppSoundList;

    CAudioGroup(int groupId);
    ~CAudioGroup();

    void AddSound(cAudio_Sound* pSound);
    void FreeBuffers();
    void AsyncDecode();
    void SetLoadState(eLoadState _newState);
    bool IsLoaded() { return m_eLoadState == eLS_Loaded; }
    int  GetLoadProgress();
    void IncLoadCount();
    void SetName(const char* pszName);
};

// ============================================================================
// CAudioGroupMan (Files/Sound/Audio_Group.h:51, sizeof == 8)
// ============================================================================

class CAudioGroupMan
{
public:
    CAudioGroup** m_ppGroups;
    int           m_groupCount;

    CAudioGroupMan();

    void         CreateGroups(int _groupCount);
    CAudioGroup* GetGroup(int groupId);
    bool         LoadGroup(int _groupId);
    bool         UnloadGroup(int _groupId);
    bool         IsGroupLoaded(int _groupId);
    double       GetLoadProgress(int _groupId);
    bool         Enabled() { return m_groupCount > 0; }
    void         IncSoundCount(int _groupId);
    void         InitSoundLists(cARRAY_CLASS<cAudio_Sound*>& _items);
    void         Update();
    void         Finalise();
    const char*  GetGroupName(int _groupId);
};

const int kAudioGroupDefault = 0;

extern CAudioGroupMan g_AudioGroups;

#endif // __AUDIO_GROUP_H__
