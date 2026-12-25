// ============================================================================
// Files/Object/Object_Class.cpp
// ============================================================================

#include <stdlib.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Hash.h"
#include "Platform/List.h"
#include "Platform/SLinkedList.h"
#include "Platform/OLinkedList.h"
#include "Platform/LinkedList.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"


#include "Files/Instance/Instance_Class.h"


#include "Files/Room/Room_Class.h"


#include "Files/Runner/YYFile.h"


// ----------------------------------------------------------------------------
// External runtime globals & helpers
// ----------------------------------------------------------------------------
extern CRoom*           Run_Room;
extern int              Current_Event_Type;
extern int              Current_Event_Number;
extern List<CInstance*> g_InstanceChangeArray;
extern List<CInstance*> g_InstanceActivateDeactive;
extern int              g_wadVersion;
extern uint8*           g_pWADBaseAddress;

extern void Error_Show_Action(String errstr, bool serious);

// ----------------------------------------------------------------------------
// Module globals (Files/Object/Object_Class.cpp:25)
// ----------------------------------------------------------------------------
unsigned int g_CrackDetected = 0;

// ============================================================================
// WithObjIterator implementation
// ============================================================================

WithObjIterator::WithObjIterator(int _objind, CInstance* selfinst, CInstance* otherinst, bool _checkDeactive)
{
    m_iterator         = SLinkedList<CInstance>::iterator();
    m_iteratorAll      = OLinkedList<CInstance>::iterator();
    m_iteratorDeactive = LinkedList<CInstance>::iterator();
    m_counter          = 0;
    m_objind           = _objind;
    m_state            = -1;
    m_checkDeactive    = _checkDeactive;

    switch (_objind)
    {
    case OBJECT_ALL:
        m_iteratorAll = Run_Room->GetIterator();
        m_state       = -2;
        break;

    case OBJECT_OTHER:
        m_pInstance = otherinst;
        break;

    case OBJECT_SELF:
        m_pInstance = selfinst;
        break;

    default:
        if (_objind > 99999)
        {
            m_pInstance = CInstance::ms_ID2Instance.Find((unsigned int)_objind);
        }
        else
        {
            m_state = 0;
            m_pObj  = Object_Data(_objind);
            if (m_pObj != NULL)
            {
                m_iterator = m_pObj->GetRecursiveIterator();
                if (*m_iterator == NULL)
                {
                    m_state = 1;
                }
            }
        }
        break;
    }
}

CInstance* WithObjIterator::operator*()
{
    switch (m_state)
    {
    case -2:
        return *m_iteratorAll;

    case -1:
        return m_pInstance;

    case 0:
        return *m_iterator;

    case 1:
        while (m_counter < g_InstanceChangeArray.Count)
        {
            CInstance* pInst = (m_counter >= 0) ? g_InstanceChangeArray[m_counter] : NULL;
            if (pInst->i_objectindex == m_objind)
            {
                return pInst;
            }
            ++m_counter;
        }
        m_state   = 2;
        m_counter = 0;
        /* fall through */

    case 2:
        while (m_counter < g_InstanceActivateDeactive.Count)
        {
            CInstance* pInst = (m_counter >= 0) ? g_InstanceActivateDeactive[m_counter] : NULL;
            if (pInst->i_objectindex == m_objind)
            {
                return pInst;
            }
            ++m_counter;
        }
        m_state   = 3;
        m_counter = 0;
        if (!m_checkDeactive)
        {
            return NULL;
        }
        m_iteratorDeactive = Run_Room->GetDeactiveIterator();
        /* fall through */

    case 3:
        while (*m_iteratorDeactive != NULL)
        {
            CInstance* pInst = *m_iteratorDeactive;
            if ((pInst->i_objectindex == m_objind) || m_pObj->IsDecendentOf(m_objind))
            {
                return pInst;
            }
            m_iteratorDeactive.Next();
        }
        return NULL;

    default:
        return NULL;
    }
}

void WithObjIterator::Next()
{
    switch (m_state)
    {
    case -2:
        m_iteratorAll.Next();
        break;

    case -1:
        m_pInstance = NULL;
        break;

    case 0:
        if (m_iterator.Next() == NULL)
        {
            m_state   = 1;
            m_counter = 0;
        }
        break;

    case 1:
        if (m_counter < g_InstanceChangeArray.Count)
        {
            ++m_counter;
        }
        else
        {
            m_state   = 2;
            m_counter = 0;
        }
        break;

    case 2:
        if (m_counter < g_InstanceActivateDeactive.Count)
        {
            ++m_counter;
        }
        else
        {
            m_state   = 3;
            m_counter = 0;
        }
        break;

    case 3:
        m_iteratorDeactive.Next();
        break;

    default:
        break;
    }
}

// ============================================================================
// CObjectGM implementation
// ============================================================================

CObjectGM::CObjectGM(int _ID)
{
    m_pName = NULL;
    memset(m_events, 0, sizeof(m_events));
    Clear();
    m_ID      = _ID;
    m_pParent = NULL;
}

CObjectGM::~CObjectGM()
{
    Clear();
}

void CObjectGM::Clear()
{
    m_spriteindex = -1;
    m_Flags       = 0x12u; // visible (0x02) | fast collision (0x10)
    m_depth       = 0;
    m_parent      = -1;
    m_pParent     = NULL;
    m_mask        = -1;

    if (m_pName != NULL)
    {
        MemoryManager::Free(m_pName);
        m_pName = NULL;
    }

    for (int i = 0; i <= MAX_EVENT_TYPE; ++i)
    {
        for (int j = 0; j < m_events[i].length; ++j)
        {
            if (m_events[i].arr[j] != NULL)
            {
                delete m_events[i].arr[j];
                m_events[i].arr[j] = NULL;
            }
        }
        MemoryManager::Free(m_events[i].arr);
        m_events[i].arr    = NULL;
        m_events[i].length = 0;
    }

    m_Instances.Clear(eDelete_none);
    m_Instances_Recursive.Clear(eDelete_none);
}

void CObjectGM::SetName(char* _pStr)
{
    if (m_pName != NULL)
    {
        MemoryManager::Free(m_pName);
        m_pName = NULL;
    }

    if ((_pStr != NULL) && (_pStr[0] != '\0'))
    {
        size_t len = strlen(_pStr) + 1;
        m_pName    = (char*)MemoryManager::Alloc(len, __FILE__, __LINE__, true);
        memcpy(m_pName, _pStr, len);
    }
}

void CObjectGM::SetNameRef(char* _pStrRef)
{
    if (m_pName != NULL)
    {
        MemoryManager::Free(m_pName);
        m_pName = NULL;
    }
    m_pName = _pStrRef;
}

void CObjectGM::ClearInstanceInfo()
{
    m_Instances.Clear(eDelete_none);
    m_Instances_Recursive.Clear(eDelete_none);
}

CEvent* CObjectGM::YYCreateEvent(int etype, int enumb)
{
    int oldLen = m_events[etype].length;
    if (enumb >= oldLen)
    {
        MemoryManager::SetLength(
            (void**)&m_events[etype].arr,
            (size_t)(enumb + 1) * sizeof(CEvent*),
            __FILE__,
            __LINE__);
        m_events[etype].length = enumb + 1;

        for (int i = oldLen; i <= enumb; ++i)
        {
            m_events[etype].arr[i] = new CEvent();
        }
    }
    return m_events[etype].arr[enumb];
}

bool CObjectGM::LoadFromChunk(YYObject* _pObject, uint8* _pBase)
{
    Clear();

    int32 spriteIndex = _pObject->spriteIndex;
    if ((spriteIndex & 0x70000000) == 0)
    {
        g_CrackDetected |= (unsigned int)(spriteIndex & 0x80000000);
        spriteIndex      = _pObject->spriteIndex & 0x7FFFFFFF;
    }

    SetSpriteIndex(spriteIndex);
    SetSolid(_pObject->solid != 0);
    SetVisible(_pObject->visible != 0);
    SetDepth(_pObject->depth);
    SetPersistent(_pObject->persistent != 0);
    SetParent(_pObject->parent);
    SetMask(_pObject->mask);

    m_physicsData.m_physicsObject      = false;
    m_physicsData.m_physicsVertices    = NULL;
    m_physicsData.m_physicsVertexCount = 0;

    uint8* pPtr = (uint8*)(_pObject + 1);
    if (g_wadVersion >= 6)
    {
        YYObjectPhysics* pPhys                = (YYObjectPhysics*)pPtr;
        m_physicsData.m_physicsObject         = (pPhys->physicsObject != 0);
        m_physicsData.m_physicsSensor         = (pPhys->physicsSensor != 0);
        m_physicsData.m_physicsShape          = pPhys->physicsShape;
        m_physicsData.m_physicsDensity        = pPhys->physicsDensity;
        m_physicsData.m_physicsRestitution    = pPhys->physicsRestitution;
        m_physicsData.m_physicsGroup          = pPhys->physicsGroup;
        m_physicsData.m_physicsLinearDamping  = pPhys->physicsLinearDamping;
        m_physicsData.m_physicsAngularDamping = pPhys->physicsAngularDamping;
        m_physicsData.m_physicsVertexCount    = pPhys->physicsVertexCount;

        if (g_wadVersion >= 9)
        {
            YYObjectPhysicsWad9* pPhys9     = (YYObjectPhysicsWad9*)pPtr;
            m_physicsData.m_physicsFriction = pPhys9->physicsFriction;
            m_physicsData.m_physicsAwake    = (pPhys9->physicsAwake != 0);
            m_physicsData.m_physicsKinematic = (pPhys9->physicsKinematic != 0);
            pPtr += sizeof(YYObjectPhysicsWad9);
        }
        else
        {
            m_physicsData.m_physicsFriction  = 0.2f;
            m_physicsData.m_physicsAwake     = true;
            m_physicsData.m_physicsKinematic = false;
            pPtr += sizeof(YYObjectPhysics);
        }

        int vcount = m_physicsData.m_physicsVertexCount;
        m_physicsData.m_physicsVertices = (float*)malloc(sizeof(float) * 2 * (size_t)vcount);
        float* pVerts = (float*)pPtr;
        for (int i = 0; i < vcount; ++i)
        {
            m_physicsData.m_physicsVertices[2 * i]     = pVerts[2 * i];
            m_physicsData.m_physicsVertices[2 * i + 1] = pVerts[2 * i + 1];
        }
        if (vcount > 0)
        {
            pPtr = (uint8*)(pVerts + 2 * vcount);
        }
    }

    YYObjectEntryCount* pEntryCount  = (YYObjectEntryCount*)pPtr;
    uint32*             pTypeOffsets = (uint32*)(pEntryCount + 1);
    for (int etype = 0; etype < pEntryCount->count; ++etype)
    {
        uint32         typeOff = pTypeOffsets[etype];
        YYObjectEntry* pEntry  = (typeOff != 0) ? (YYObjectEntry*)(g_pWADBaseAddress + typeOff) : NULL;
        uint32*        pSubOffsets = (uint32*)(pEntry + 1);

        for (int i = 0; i < pEntry->count; ++i)
        {
            uint32               subOff   = pSubOffsets[i];
            YYObjectEntryLevel2* pEntryL2 = (subOff != 0) ? (YYObjectEntryLevel2*)(g_pWADBaseAddress + subOff) : NULL;
            int32                enumb    = pEntryL2->key;

            int oldLen = m_events[etype].length;
            if (enumb >= oldLen)
            {
                MemoryManager::SetLength(
                    (void**)&m_events[etype].arr,
                    (size_t)(enumb + 1) * sizeof(CEvent*),
                    __FILE__,
                    __LINE__);
                m_events[etype].length = enumb + 1;
                for (int k = oldLen; k <= enumb; ++k)
                {
                    m_events[etype].arr[k] = NULL;
                }
            }

            if (m_events[etype].arr[enumb] == NULL)
            {
                m_events[etype].arr[enumb] = new CEvent();
            }

            m_events[etype].arr[enumb]->LoadFromChunk((YYEvent*)&pEntryL2->count, _pBase);
        }
    }

    return true;
}

bool CObjectGM::Compile()
{
    for (int i = 0; i <= MAX_EVENT_TYPE; ++i)
    {
        Current_Event_Type = i;
        for (int j = 0; j < m_events[i].length; ++j)
        {
            Current_Event_Number = j;
            if (m_events[i].arr[j] != NULL)
            {
                if (!m_events[i].arr[j]->Compile())
                {
                    return false;
                }
            }
        }
    }
    return true;
}

CEvent* CObjectGM::GetEventDirect(int etype, int enumb)
{
    if ((etype < 0) || (etype > MAX_EVENT_TYPE) || (enumb < 0))
    {
        Error_Show_Action("Invalid event argument", true);
    }

    if (enumb < m_events[etype].length)
    {
        CEvent* pEv = m_events[etype].arr[enumb];
        if ((pEv != NULL) && (pEv->e_codeString != NULL))
        {
            return pEv;
        }
    }
    return NULL;
}

CEvent* CObjectGM::GetEventRecursive(int etype, int enumb)
{
    CObjectGM* pObj = this;
    while (pObj != NULL)
    {
        CEvent* pEv = pObj->GetEventDirect(etype, enumb);
        if (pEv != NULL)
        {
            return pEv;
        }
        if ((pObj->m_parent >= 0) && Object_Exists(pObj->m_parent))
        {
            pObj = Object_Data(pObj->m_parent);
        }
        else
        {
            break;
        }
    }

    if ((etype == EVENT_COLLISION) && Object_Exists(enumb))
    {
        int targetObj = Object_Data(enumb)->GetParent();
        while ((targetObj >= 0) && Object_Exists(targetObj))
        {
            CObjectGM* pCurObj = this;
            while (pCurObj != NULL)
            {
                CEvent* pEv = pCurObj->GetEventDirect(EVENT_COLLISION, targetObj);
                if (pEv != NULL)
                {
                    return pEv;
                }
                if ((pCurObj->m_parent >= 0) && Object_Exists(pCurObj->m_parent))
                {
                    pCurObj = Object_Data(pCurObj->m_parent);
                }
                else
                {
                    break;
                }
            }
            targetObj = Object_Data(targetObj)->GetParent();
        }
    }

    return NULL;
}

bool CObjectGM::HasEventRecursive(int etype, int _subtype)
{
    CObjectGM* pObj = this;
    while (pObj != NULL)
    {
        if ((_subtype < pObj->m_events[etype].length) && (pObj->m_events[etype].arr != NULL))
        {
            CEvent* pEv = pObj->m_events[etype].arr[_subtype];
            if ((pEv != NULL) && (pEv->e_codeString != NULL))
            {
                return true;
            }
        }
        if ((pObj->m_parent >= 0) && Object_Exists(pObj->m_parent))
        {
            pObj = Object_Data(pObj->m_parent);
        }
        else
        {
            return false;
        }
    }
    return false;
}

bool CObjectGM::IsDecendentOf(int objind)
{
    CObjectGM* pObj = this;
    while (pObj->m_parent >= 0)
    {
        if (pObj->m_parent == objind)
        {
            return true;
        }
        if (!Object_Exists(pObj->m_parent))
        {
            return false;
        }
        pObj = Object_Data(pObj->m_parent);
    }
    return false;
}

void CObjectGM::AddInstance(CInstance* _pInstance)
{
    m_Instances.AddLast(_pInstance);
    CObjectGM* pObj = this;
    while (pObj != NULL)
    {
        pObj->m_Instances_Recursive.AddLast(_pInstance);
        pObj = pObj->m_pParent;
    }
}

void CObjectGM::RemoveInstance(CInstance* _pInstance)
{
    m_Instances.Remove(_pInstance);
    CObjectGM* pObj = this;
    while (pObj != NULL)
    {
        pObj->m_Instances_Recursive.Remove(_pInstance);
        pObj = pObj->m_pParent;
    }
}

void FINALIZE_Object_Class()
{
}
