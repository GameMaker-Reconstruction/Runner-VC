// Ensure Room_Class.h completes before defining Room_Layers.h types,
// regardless of whether a translation unit includes Room_Class.h or Room_Layers.h first.
#include "Files/Room/Room_Class.h"

#ifndef __ROOM_LAYERS_H__
#define __ROOM_LAYERS_H__

// ============================================================================
// Files/Room/Room_Layers.h
// Defines the ObjectPool<T> allocator pool template and the static
// CLayerManager room-layer manager class.
// ============================================================================

#include <stddef.h>
#include <new>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/LinkedList.h"

// ============================================================================
// ObjectPool<T> (Files/Room/Room_Layers.h:10, sizeof == 20)
// ============================================================================

template <class T>
class ObjectPool : public LinkedList<T>
{
public:
    /* +0x0010 */ int m_ReservedCount;

    ObjectPool()
        : LinkedList<T>()
        , m_ReservedCount(0)
    {
        this->m_DeleteType = eDelete_placementdelete;
    }

    void CleanPool()
    {
        T* pCurr = this->m_pFirst;
        while (pCurr != NULL)
        {
            T* pNext = (T*)pCurr->GetNext();
            pCurr->~T();
            MemoryManager::Free(pCurr);
            pCurr = pNext;
        }
        this->m_pFirst = NULL;
        this->m_pLast  = NULL;
        this->m_Count  = 0;
    }

    void InitWithSize(int _size)
    {
        this->m_pFirst     = NULL;
        this->m_pLast      = NULL;
        this->m_Count      = 0;
        this->m_DeleteType = eDelete_placementdelete;

        for (int i = 0; i < _size; ++i)
        {
            void* pMem = MemoryManager::Alloc(sizeof(T), __FILE__, __LINE__, true);
            T*    pObj = (pMem != NULL) ? new (pMem) T() : NULL;
            this->AddFirst(pObj);
        }

        m_ReservedCount = _size;
    }

    T* GetFromPool()
    {
        if (this->m_Count == 0)
        {
            for (int i = 0; i < m_ReservedCount; ++i)
            {
                void* pMem = MemoryManager::Alloc(sizeof(T), __FILE__, __LINE__, true);
                T*    pObj = (pMem != NULL) ? new (pMem) T() : NULL;
                this->AddFirst(pObj);
            }
            m_ReservedCount *= 2;
        }

        T* pObj = this->m_pFirst;
        this->Remove(pObj);
        return pObj;
    }

    void ReturnToPool(T* _pObj)
    {
        if (_pObj != NULL)
        {
            _pObj->~T();
            new (_pObj) T();
            this->AddFirst(_pObj);
        }
    }
};

YY_LAYOUT_ASSERT(sizeof(ObjectPool<CLayer>) == 20, "ObjectPool<CLayer> size mismatch");
YY_LAYOUT_ASSERT(offsetof(ObjectPool<CLayer>, m_ReservedCount) == 0x10, "ObjectPool::m_ReservedCount offset mismatch");

// ============================================================================
// CLayerManager (Files/Room/Room_Layers.h:98, sizeof == 1)
// ============================================================================

class CLayerManager
{
public:
    static void Init();
    static void Close();

    static void SetLayerIndexWatermark(int _id);
    static int  GetLayerIDWatermark() { return m_LayerIDWatermark; }

    static void BuildRoomLayers(CRoom* _pRoom, YYRoomLayers* _pLayers);
    static void CleanRoomLayers(CRoom* _pRoom);
    static void BuildRoomLayerRuntimeData(CRoom* _pRoom);
    static void CleanRoomLayerRuntimeData(CRoom* _pRoom);
    static void DuplicateRoomLayers(CRoom* _pDestRoom, CRoom* _pSrcRoom);

    static CLayer* AddDynamicLayer(CRoom* _pRoom, int _depth);
    static CLayer* AddLayer(CRoom* _pRoom, int _depth, const char* _pName);
    static void    DeSerializeLayer(CRoom* _pRoom, IBuffer* _buffer);

    static void RemoveLayer(CRoom* _pRoom, int _layerID, bool _destroyInstances);
    static void ChangeLayerDepth(CRoom* _pRoom, CLayer* _pLayer, int _newDepth, bool _allowMerging);
    static void ChangeLayerDepth(CRoom* _pRoom, int _layerID, int _newDepth, bool _allowMerging);

    static int     GetLayerDepth(CRoom* _pRoom, int _layerID);
    static CLayer* GetLayerWithDepth(CRoom* _pRoom, int _depth, bool _dynamic);

    static CLayer* GetLayerFromID(CRoom* _pRoom, int _layerID);
    static CLayer* GetLayerFromName(CRoom* _pRoom, const char* _pName);

    static int     GetNumLayersInRoom(CRoom* _pRoom);
    static CLayer* GetNthLayerInRoom(CRoom* _pRoom, int _n);

    static void AddInstance(CRoom* _pRoom, CInstance* _pInst);
    static void AddInstanceToLayer(CRoom* _pRoom, CLayer* _pLayer, CInstance* _pInst);
    static void UpdateInstanceActivation(CRoom* _pRoom, CInstance* _pInst);
    static void SortDeactivatedInstances(CLayer* _pLayer);

    static void RemoveInstance(CRoom* _pRoom, CInstance* _pInst);
    static void RemoveInstanceFromLayer(CRoom* _pRoom, CLayer* _pLayer, CInstance* _pInst);
    static void RemoveStorageInstanceFromLayer(CRoom* _pRoom, CLayer* _pLayer, int _instID);

    static void ChangeInstanceDepth(CRoom* _pRoom, CInstance* _pInst);

    static int GetLayerIDForInstance(CRoom* _pRoom, int _instID);

    static int  AddNewElement(CRoom* _pRoom, CLayer* _pLayer, CLayerElementBase* _pElement, bool _buildRuntimeData);
    static int  AddNewElementAtDepth(CRoom* _pRoom, int _depth, CLayerElementBase* _pElement, bool _buildRuntimeData, bool _useDynamicLayers);
    static void AddElementToLayer(CRoom* _pRoom, CLayer* _pLayer, CLayerElementBase* _pElement, bool _addToEnd);
    static void RemoveElement(CRoom* _pRoom, int _elementID, bool _removeDynamicLayers, bool _destroyInstances);

    static void MoveElement(CRoom* _pRoom, CLayerElementBase* _pElement, CLayer* _pDestLayer);

    static CLayerElementBase* GetElementFromName(CRoom* _pRoom, const char* _pName, CLayer** _ppLayer);
    static CLayerElementBase* GetElementFromID(CRoom* _pRoom, int _elementID, CLayer** _ppLayer);

    static CLayerElementBase* GetElementFromName(CLayer* _pLayer, const char* _pName);
    static CLayerElementBase* GetElementFromID(CLayer* _pLayer, int _elementID);

    static CLayerBackgroundElement* GetNewBackgroundElement();
    static CLayerInstanceElement*   GetNewInstanceElement();
    static CLayerOldTilemapElement* GetNewOldTilemapElement();
    static CLayerSpriteElement*     GetNewSpriteElement();
    static CLayerTilemapElement*    GetNewTilemapElement();
    static CLayerParticleElement*   GetNewParticleElement();
    static CLayerTileElement*       GetNewTileElement();

    static CInstance* GetScriptInstance() { return m_pScriptInstance; }
    static void       SetScriptInstance(CInstance* _pInst) { m_pScriptInstance = _pInst; }

    static void         SetTiledataMask(unsigned int _mask) { m_TiledataMask = _mask; }
    static unsigned int GetTiledataMask() { return m_TiledataMask; }

    static void   SetTargetRoom(int _roomID) { m_nTargetRoom = _roomID; }
    static int    GetTargetRoom() { return m_nTargetRoom; }
    static CRoom* GetTargetRoomObj();

    static bool IsDepthForced() { return m_ForceDepth; }
    static int  GetForcedDepth() { return m_ForcedDepth; }

    static void SetForceDepth(bool _force) { m_ForceDepth = _force; }
    static void SetForcedDepth(int _depth) { m_ForcedDepth = _depth; }

    static void InitLayerFunctions();

    static void InsertLayerIntoActiveList(CRoom* _pRoom, CLayer* _pLayer);

    static void RemoveElement(CRoom* _pRoom, CLayer* _pLayer, CLayerElementBase* _pElement, bool _destroyInst);
    static void RemoveBackgroundElement(CLayer* _pLayer, CLayerBackgroundElement* _pEl);
    static void RemoveInstanceElement(CLayer* _pLayer, CLayerInstanceElement* _pEl, bool _destroyInst);
    static void RemoveOldTilemapElement(CLayer* _pLayer, CLayerOldTilemapElement* _pEl);
    static void RemoveSpriteElement(CLayer* _pLayer, CLayerSpriteElement* _pEl);
    static void RemoveTilemapElement(CLayer* _pLayer, CLayerTilemapElement* _pEl);
    static void RemoveParticleElement(CLayer* _pLayer, CLayerParticleElement* _pEl);
    static void RemoveTileElement(CLayer* _pLayer, CLayerTileElement* _pEl);

    static void BuildElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerElementBase* _pElement);
    static void BuildBackgroundElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerBackgroundElement* _pEl);
    static void BuildInstanceElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerInstanceElement* _pEl);
    static void BuildOldTilemapElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerOldTilemapElement* _pEl);
    static void BuildSpriteElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerSpriteElement* _pEl);
    static void BuildTilemapElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerTilemapElement* _pEl);
    static void BuildParticleElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerParticleElement* _pEl);
    static void BuildTileElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerTileElement* _pEl);

    static void CleanElementRuntimeData(CLayerElementBase* _pElement);
    static void CleanBackgroundElementRuntimeData(CLayerBackgroundElement* _pEl);
    static void CleanInstanceElementRuntimeData(CLayerInstanceElement* _pEl);
    static void CleanOldTilemapElementRuntimeData(CLayerOldTilemapElement* _pEl);
    static void CleanSpriteElementRuntimeData(CLayerSpriteElement* _pEl);
    static void CleanTilemapElementRuntimeData(CLayerTilemapElement* _pEl);
    static void CleanParticleElementRuntimeData(CLayerParticleElement* _pEl);
    static void CleanTileElementRuntimeData(CLayerTileElement* _pEl);

    static LinkedList<CTileSlab> GetTilesFromPool(int _numTiles);

    static int GetNextLayerID()
    {
        if (m_CurrentLayerID < m_LayerIDWatermark)
        {
            m_CurrentLayerID = m_LayerIDWatermark;
        }
        return ++m_CurrentLayerID;
    }
    static int GetNextElementID() { return m_CurrentElementID++; }

    static ObjectPool<CLayer>                  m_LayerPool;
    static ObjectPool<CLayerBackgroundElement> m_BackgroundElementPool;
    static ObjectPool<CLayerInstanceElement>   m_InstanceElementPool;
    static ObjectPool<CLayerOldTilemapElement> m_OldTilemapElementPool;
    static ObjectPool<CLayerSpriteElement>     m_SpriteElementPool;
    static ObjectPool<CLayerTilemapElement>    m_TilemapElementPool;
    static ObjectPool<CLayerParticleElement>   m_ParticleElementPool;
    static ObjectPool<CLayerTileElement>       m_TileElementPool;
    static CInstance*                          m_pScriptInstance;
    static ObjectPool<CTileSlab>               m_TilePool;
    static int                                 m_LayerIDWatermark;
    static int                                 m_CurrentLayerID;
    static int                                 m_CurrentElementID;
    static unsigned int                        m_TiledataMask;
    static bool                                m_ForceDepth;
    static int                                 m_ForcedDepth;
    static int                                 m_nTargetRoom;
    static bool                                m_bInitialised;
};

YY_LAYOUT_ASSERT(sizeof(CLayerManager) == 1, "CLayerManager size mismatch");

// Diagnostic helpers exported by Room_Layers.cpp
bool ElementsHaveLoop(LinkedList<CLayerElementBase>* _pList);
bool IsLayerListInOrder(CRoom* _pRoom);

#endif // __ROOM_LAYERS_H__
