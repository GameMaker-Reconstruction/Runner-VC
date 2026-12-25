// ============================================================================
// Files/Sound/Audio_Group.cpp
// Asynchronous audio group loader and lifecycle manager (CAudioGroup,
// CAudioGroupMan, g_AudioGroups).
// ============================================================================

#include <stdio.h>
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYStd.h"
#include "Files/IO/LoadSave.h"
#include "Files/Runner/YYFile.h"
#include "Files/Sound/Audio_Group.h"
#include "Files/Sound/Audio_Main.h"

#include "Files/Support/Support_Data_Structures.h"

static const int EVENT_OTHER_ASYNC_SAVE_LOAD = 72;

CAudioGroupMan g_AudioGroups;

static void* loadThreadFunc(void* pArg)
{
    CThread*     pThread = (CThread*)pArg;
    CAudioGroup* pGroup  = (CAudioGroup*)pThread->m_pFunctionArg;
    Audio_PrepareGroup(pGroup->m_groupId);
    return NULL;
}

// ============================================================================
// CAudioGroup
// ============================================================================

CAudioGroup::CAudioGroup(int groupId)
{
    m_groupId      = groupId;
    m_eLoadState   = eLS_Unloaded;
    m_soundCount   = 0;
    m_soundsAdded  = 0;
    m_soundsLoaded = 0;
    m_pszName      = NULL;
    m_pData        = NULL;
    m_ppSoundList  = NULL;
    m_pLoadThread  = NULL;
}

CAudioGroup::~CAudioGroup()
{
    if (m_pLoadThread != NULL)
    {
        delete m_pLoadThread;
        m_pLoadThread = NULL;
    }

    MemoryManager::Free(m_ppSoundList);
    m_ppSoundList = NULL;

    MemoryManager::Free(m_pData);
    m_pData = NULL;

    MemoryManager::Free(m_pszName);
    m_pszName = NULL;

    m_soundsAdded = 0;
    m_soundCount  = 0;
}

void CAudioGroup::SetName(const char* pszName)
{
    if (m_pszName != NULL)
    {
        YYFree(m_pszName);
    }
    m_pszName = YYStrDup(pszName);
}

void CAudioGroup::AddSound(cAudio_Sound* pSound)
{
    if (m_ppSoundList == NULL)
    {
        m_ppSoundList = (cAudio_Sound**)MemoryManager::Alloc(
            (uint32)(sizeof(cAudio_Sound*) * m_soundCount),
            "Files/Sound/Audio_Group.cpp",
            61,
            true);
    }

    if (m_soundsAdded < m_soundCount)
    {
        m_ppSoundList[m_soundsAdded++] = pSound;
    }
}

void CAudioGroup::FreeBuffers()
{
    for (int i = 0; i < m_soundCount; ++i)
    {
        m_ppSoundList[i]->FreeALBuffer();
    }
}

void CAudioGroup::AsyncDecode()
{
    if (m_pLoadThread == NULL)
    {
        m_pLoadThread = new CThread();
    }
    m_pLoadThread->Start(loadThreadFunc, this);
}

void CAudioGroup::SetLoadState(eLoadState _newState)
{
    static const char* s_pszStates[eLS_NumStates] =
    {
        "Unloaded",
        "Loading...",
        "Loaded",
        "Unloading...",
    };

    if (m_eLoadState != _newState)
    {
        m_eLoadState = _newState;
        dbg_csol.Output("Audio group %d -> %s\n", m_groupId, s_pszStates[_newState]);
    }
}

int CAudioGroup::GetLoadProgress()
{
    if (m_eLoadState == eLS_Loaded)
    {
        return 100;
    }

    if (m_eLoadState == eLS_Loading)
    {
        if (m_pLoadThread != NULL)
        {
            m_pLoadThread->m_pTermMutex->Lock();
            int progress = m_loadProgress;
            m_pLoadThread->m_pTermMutex->Unlock();
            return progress;
        }
        return 0;
    }

    return 0;
}

void CAudioGroup::IncLoadCount()
{
    ++m_soundsLoaded;
    int progress = (100 * m_soundsLoaded) / m_soundCount;
    m_pLoadThread->m_pTermMutex->Lock();
    m_loadProgress = progress;
    m_pLoadThread->m_pTermMutex->Unlock();
}

// ============================================================================
// CAudioGroupMan
// ============================================================================

CAudioGroupMan::CAudioGroupMan()
{
    m_ppGroups   = NULL;
    m_groupCount = 0;
}

void CAudioGroupMan::CreateGroups(int _groupCount)
{
    m_ppGroups = (CAudioGroup**)MemoryManager::Alloc(
        (uint32)(sizeof(CAudioGroup*) * _groupCount),
        "Files/Sound/Audio_Group.cpp",
        164,
        true);
    m_groupCount = _groupCount;

    for (int i = 0; i < _groupCount; ++i)
    {
        m_ppGroups[i] = new CAudioGroup(i);
    }
}

void CAudioGroupMan::Finalise()
{
    for (int i = 0; i < m_groupCount; ++i)
    {
        if (m_ppGroups[i] != NULL)
        {
            delete m_ppGroups[i];
        }
    }
    MemoryManager::Free(m_ppGroups);
    m_ppGroups   = NULL;
    m_groupCount = 0;
}

const char* CAudioGroupMan::GetGroupName(int _groupId)
{
    CAudioGroup* pGroup = GetGroup(_groupId);
    if (pGroup != NULL)
    {
        return pGroup->m_pszName;
    }
    return "<undefined>";
}

CAudioGroup* CAudioGroupMan::GetGroup(int groupId)
{
    if (groupId >= 0 && groupId < m_groupCount)
    {
        return m_ppGroups[groupId];
    }
    return NULL;
}

void CAudioGroupMan::IncSoundCount(int _groupId)
{
    CAudioGroup* pGroup = GetGroup(_groupId);
    if (pGroup != NULL)
    {
        ++pGroup->m_soundCount;
    }
}

void CAudioGroupMan::InitSoundLists(cARRAY_CLASS<cAudio_Sound*>& _items)
{
    if (m_groupCount == 0)
    {
        return;
    }

    int len = _items.Length;
    for (int i = 0; i < len; ++i)
    {
        cAudio_Sound* pSound = _items.Array[i];
        if (pSound != NULL)
        {
            IncSoundCount(pSound->m_GroupId);
        }
    }

    for (int i = 0; i < _items.Length; ++i)
    {
        cAudio_Sound* pSound = _items.Array[i];
        if (pSound != NULL)
        {
            CAudioGroup* pGroup = GetGroup(pSound->m_GroupId);
            if (pGroup != NULL)
            {
                pGroup->AddSound(pSound);
            }
        }
    }
}

bool CAudioGroupMan::LoadGroup(int _groupId)
{
    if (_groupId <= kAudioGroupDefault)
    {
        return false;
    }

    CAudioGroup* pGroup = GetGroup(_groupId);
    if (pGroup == NULL || pGroup->m_soundCount <= 0 || pGroup->m_eLoadState != CAudioGroup::eLS_Unloaded)
    {
        return false;
    }

    char szFileName[128];
    snprintf(szFileName, sizeof(szFileName), "audiogroup%d.dat", _groupId);

    char* pData = LoadSave::ReadBundleFile(szFileName, NULL);
    if (pData == NULL)
    {
        dbg_csol.Output("Failed to load %s\n", szFileName);
        return false;
    }

    uint32 chunkId   = *(uint32*)(pData + 8);
    uint32 chunkSize = *(uint32*)(pData + 12);
    if (chunkSize == 0 || chunkId != ID_AUDO)
    {
        dbg_csol.Output("Format error loading %s\n", szFileName);
        MemoryManager::Free(pData);
        return false;
    }

    pGroup->m_pData = pData;
    pGroup->SetLoadState(CAudioGroup::eLS_Loading);
    pGroup->m_soundsLoaded = 0;
    pGroup->m_loadProgress = 0;

    Audio_WAVs((uint8*)pData + 16, chunkSize, (uint8*)pData, _groupId);
    pGroup->AsyncDecode();
    return true;
}

bool CAudioGroupMan::UnloadGroup(int _groupId)
{
    if (_groupId <= kAudioGroupDefault)
    {
        return false;
    }

    CAudioGroup* pGroup = GetGroup(_groupId);
    if (pGroup == NULL || pGroup->m_eLoadState != CAudioGroup::eLS_Loaded)
    {
        return false;
    }

    pGroup->SetLoadState(CAudioGroup::eLS_Unloading);
    Audio_StopAllGroup(_groupId);
    return true;
}

bool CAudioGroupMan::IsGroupLoaded(int _groupId)
{
    if (_groupId == kAudioGroupDefault)
    {
        return true;
    }

    CAudioGroup* pGroup = GetGroup(_groupId);
    if (pGroup != NULL && pGroup->IsLoaded())
    {
        return true;
    }
    return false;
}

double CAudioGroupMan::GetLoadProgress(int _groupId)
{
    if (_groupId == kAudioGroupDefault)
    {
        return 100.0;
    }

    CAudioGroup* pGroup = GetGroup(_groupId);
    if (pGroup != NULL)
    {
        return (double)pGroup->GetLoadProgress();
    }
    return 0.0;
}

void CAudioGroupMan::Update()
{
    for (int i = 1; i < m_groupCount; ++i)
    {
        CAudioGroup* pGroup = m_ppGroups[i];
        if (pGroup->m_eLoadState == CAudioGroup::eLS_Loading)
        {
            if (pGroup->m_pLoadThread != NULL && !pGroup->m_pLoadThread->m_bRunning)
            {
                pGroup->SetLoadState(CAudioGroup::eLS_Loaded);
                int dsMap = CreateDsMap(2,
                                        "type", 0.0, "audiogroup_load",
                                        "group_id", (double)pGroup->m_groupId, NULL);
                CreateAsynEventWithDSMap(dsMap, EVENT_OTHER_ASYNC_SAVE_LOAD);
            }
        }
        else if (pGroup->m_eLoadState == CAudioGroup::eLS_Unloading)
        {
            if (Audio_AllGroupSoundsStopped(pGroup->m_groupId))
            {
                pGroup->FreeBuffers();
                MemoryManager::Free(pGroup->m_pData);
                pGroup->m_pData = NULL;
                pGroup->SetLoadState(CAudioGroup::eLS_Unloaded);
            }
        }
    }
}
