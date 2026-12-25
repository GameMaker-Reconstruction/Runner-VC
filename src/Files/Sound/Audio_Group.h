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

    /* +0x0000 */ eLoadState     m_eLoadState;
    /* +0x0004 */ int            m_groupId;
    /* +0x0008 */ int            m_soundCount;
    /* +0x000c */ int            m_soundsAdded;
    /* +0x0010 */ int            m_soundsLoaded;
    /* +0x0014 */ int            m_loadProgress;
    /* +0x0018 */ void*          m_pData;
    /* +0x001c */ const char*    m_pszName;
    /* +0x0020 */ CThread*       m_pLoadThread;
    /* +0x0024 */ cAudio_Sound** m_ppSoundList;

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

YY_LAYOUT_ASSERT(sizeof(CAudioGroup) == 40,                              "CAudioGroup size mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_eLoadState)   == 0x00,          "CAudioGroup::m_eLoadState offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_groupId)      == 0x04,          "CAudioGroup::m_groupId offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_soundCount)   == 0x08,          "CAudioGroup::m_soundCount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_soundsAdded)  == 0x0c,          "CAudioGroup::m_soundsAdded offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_soundsLoaded) == 0x10,          "CAudioGroup::m_soundsLoaded offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_loadProgress) == 0x14,          "CAudioGroup::m_loadProgress offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_pData)        == 0x18,          "CAudioGroup::m_pData offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_pszName)      == 0x1c,          "CAudioGroup::m_pszName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_pLoadThread)  == 0x20,          "CAudioGroup::m_pLoadThread offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroup, m_ppSoundList)  == 0x24,          "CAudioGroup::m_ppSoundList offset mismatch");

// ============================================================================
// CAudioGroupMan (Files/Sound/Audio_Group.h:51, sizeof == 8)
// ============================================================================

class CAudioGroupMan
{
public:
    /* +0x0000 */ CAudioGroup** m_ppGroups;
    /* +0x0004 */ int           m_groupCount;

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

YY_LAYOUT_ASSERT(sizeof(CAudioGroupMan) == 8,                            "CAudioGroupMan size mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroupMan, m_ppGroups)   == 0x00,         "CAudioGroupMan::m_ppGroups offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CAudioGroupMan, m_groupCount) == 0x04,         "CAudioGroupMan::m_groupCount offset mismatch");

const int kAudioGroupDefault = 0;

extern CAudioGroupMan g_AudioGroups;

#endif // __AUDIO_GROUP_H__
