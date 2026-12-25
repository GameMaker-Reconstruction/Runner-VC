// ============================================================================
// Files/Room/Room_Layers.cpp
// Implements room layer management (CLayerManager), layer element pools,
// tilemap resizing, layer serialization/duplication, and all 153 built-in
// GML layer_* / tilemap_* / tile_* / instance_*_layer functions.
// ============================================================================

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#if !defined(_WIN32)
#include <strings.h>
#endif
#include <math.h>
#include <new>

// Declare non-template int hash overload BEFORE yoyo_unordered_hash.h is
// included via Room_Layers.h so CHashMap<int, *, 7> instantiations in this TU
// bind to _Z21CHashMapCalculateHashi (matching the original ELF binary).
unsigned int CHashMapCalculateHash(int _k);

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/LinkedList.h"
#include "Platform/Hash.h"
#include "Platform/List.h"

#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Room/Room_Class.h"
#include "Files/Room/Room_Layers.h"
#include "Files/Room/Room_Main.h"
#include "Files/Room/Room_Draw.h"

#include "Files/Runner/YYFile.h"
#include "Files/Buffer/IBuffer.h"
#include "Files/Background/Background_Class.h"
#include "Files/Background/Background_Main.h"
#include "Files/Code/Code_Main.h"

// ============================================================================
// External engine symbols from Layer 3+ modules not yet on disk
// ============================================================================

typedef void (*TRoutine)(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg);

extern bool g_isZeus;
extern CRoom* Run_Room;
extern List<CInstance*> g_InstanceActivateDeactive;
extern List<CInstance*> g_InstanceChangeDepth;

static const int TILE_SLAB_SIZE = 32;

extern void Function_Add(const char* _name, TRoutine _routine, int _numArgs, bool _isGML);
extern void Error_Show(const char* _pMsg, bool _abort);
extern RefDynamicArrayOfRValue* ARRAY_RefAlloc(void* _pOwner);
extern void CreateArray(RValue* _pResult, int _count, ...);
extern void DoInstanceDestroy(CInstance* _pSelf, CInstance* _pOther, int _id, bool _performEvent);


// ============================================================================
// Static member definitions for CLayerManager
// ============================================================================

ObjectPool<CLayer>                  CLayerManager::m_LayerPool;
ObjectPool<CLayerBackgroundElement> CLayerManager::m_BackgroundElementPool;
ObjectPool<CLayerInstanceElement>   CLayerManager::m_InstanceElementPool;
ObjectPool<CLayerOldTilemapElement> CLayerManager::m_OldTilemapElementPool;
ObjectPool<CLayerSpriteElement>     CLayerManager::m_SpriteElementPool;
ObjectPool<CLayerTilemapElement>    CLayerManager::m_TilemapElementPool;
ObjectPool<CLayerParticleElement>   CLayerManager::m_ParticleElementPool;
ObjectPool<CLayerTileElement>       CLayerManager::m_TileElementPool;
CInstance*                          CLayerManager::m_pScriptInstance  = NULL;
ObjectPool<CTileSlab>               CLayerManager::m_TilePool;
int                                 CLayerManager::m_LayerIDWatermark = 0;
int                                 CLayerManager::m_CurrentLayerID   = 0;
int                                 CLayerManager::m_CurrentElementID = 0;
unsigned int                        CLayerManager::m_TiledataMask     = 0x7FFFFFFFU;
bool                                CLayerManager::m_ForceDepth       = false;
int                                 CLayerManager::m_ForcedDepth      = 0;
int                                 CLayerManager::m_nTargetRoom      = -1;
bool                                CLayerManager::m_bInitialised     = false;

// ============================================================================
// Hash & diagnostic helpers
// ============================================================================

unsigned int CHashMapCalculateHash(int _k)
{
    return (unsigned int)(_k + 1);
}

bool ElementsHaveLoop(LinkedList<CLayerElementBase>* _elements)
{
    if (_elements != NULL)
    {
        CLayerElementBase* pSlow = _elements->m_pFirst;
        if (pSlow != NULL)
        {
            CLayerElementBase* pFast = pSlow->m_pNext;
            while (pSlow != NULL && pFast != NULL)
            {
                if (pSlow == pFast)
                {
                    return true;
                }
                pSlow = pSlow->m_pNext;
                pFast = pFast->m_pNext;
                if (pFast != NULL)
                {
                    pFast = pFast->m_pNext;
                }
            }
        }
    }
    return false;
}

bool IsLayerListInOrder(CRoom* _pRoom)
{
    CLayer* pCurr = _pRoom->m_Layers.m_pFirst;
    if (pCurr != NULL)
    {
        int prevDepth = pCurr->m_depth;
        while (pCurr != NULL)
        {
            int curDepth = pCurr->m_depth;
            if (curDepth < prevDepth)
            {
                return false;
            }
            prevDepth = curDepth;
            pCurr = pCurr->m_pNext;
        }
    }
    return true;
}

// ============================================================================
// CLayerTilemapElement::Resize
// ============================================================================

void CLayerTilemapElement::Resize(int _newWidth, int _newHeight)
{
    if (m_mapWidth == _newWidth && m_mapHeight == _newHeight)
    {
        return;
    }

    int newW = (_newWidth > 0) ? _newWidth : 1;
    int newH = (_newHeight > 0) ? _newHeight : 1;

    unsigned int* pNewTiles = (unsigned int*)MemoryManager::Alloc(
        (size_t)(4 * newW * newH),
        __FILE__,
        __LINE__,
        true);

    int copyRows = (newH <= m_mapHeight) ? newH : m_mapHeight;
    if (copyRows > 0)
    {
        int copyCols = (newW <= m_mapWidth) ? newW : m_mapWidth;
        unsigned int* pSrc = m_pTiles;
        unsigned int* pDst = pNewTiles;
        for (int row = 0; row < copyRows; ++row)
        {
            memcpy(pDst, pSrc, (size_t)(4 * copyCols));
            pDst += newW;
            pSrc += m_mapWidth;
        }
    }

    if (m_pTiles != NULL && !MemoryInWad(m_pTiles))
    {
        MemoryManager::Free(m_pTiles);
    }

    m_pTiles    = pNewTiles;
    m_mapWidth  = newW;
    m_mapHeight = newH;
}

// ============================================================================
// CLayerManager lifecycle & room-layer construction
// ============================================================================

void CLayerManager::Init()
{
    if (!m_bInitialised)
    {
        m_LayerPool.InitWithSize(32);
        m_BackgroundElementPool.InitWithSize(32);
        m_InstanceElementPool.InitWithSize(256);
        m_OldTilemapElementPool.InitWithSize(32);
        m_SpriteElementPool.InitWithSize(64);
        m_TilemapElementPool.InitWithSize(32);
        m_ParticleElementPool.InitWithSize(32);
        m_TileElementPool.InitWithSize(1024);
        m_TilePool.InitWithSize(32);

        if (m_pScriptInstance != NULL)
        {
            delete m_pScriptInstance;
            m_pScriptInstance = NULL;
        }

        m_bInitialised = true;
    }

    m_TiledataMask = 0x7FFFFFFFU;
}

void CLayerManager::Close()
{
    if (m_bInitialised)
    {
        m_LayerPool.CleanPool();
        m_BackgroundElementPool.CleanPool();
        m_InstanceElementPool.CleanPool();
        m_OldTilemapElementPool.CleanPool();
        m_SpriteElementPool.CleanPool();
        m_TilemapElementPool.CleanPool();
        m_TilePool.CleanPool();

        if (m_pScriptInstance != NULL)
        {
            delete m_pScriptInstance;
            m_pScriptInstance = NULL;
        }

        m_bInitialised = false;
    }
}

void CLayerManager::SetLayerIndexWatermark(int _id)
{
    m_LayerIDWatermark = _id;
}

void CLayerManager::BuildRoomLayers(CRoom* _pRoom, YYRoomLayers* _pRoomLayers)
{
    if (_pRoom == NULL || _pRoomLayers == NULL)
    {
        return;
    }

    if (!m_bInitialised)
    {
        Init();
    }

    int layerCount = _pRoomLayers->count;
    if (layerCount <= 0)
    {
        return;
    }

    uint32* pLayerOffsets = (uint32*)((uint8*)_pRoomLayers + sizeof(YYRoomLayers));
    for (int i = 0; i < layerCount; ++i)
    {
        CLayer* pLayer = m_LayerPool.GetFromPool();
        YYRoomLayer* pLayerData = (pLayerOffsets[i] != 0)
            ? (YYRoomLayer*)(g_pWADBaseAddress + pLayerOffsets[i])
            : NULL;

        pLayer->m_pName   = (pLayerData->pName != 0)
            ? (char*)(g_pWADBaseAddress + (uint32)pLayerData->pName)
            : NULL;
        pLayer->m_id      = pLayerData->id;
        pLayer->m_depth   = pLayerData->depth;
        pLayer->m_xoffset = pLayerData->x;
        pLayer->m_yoffset = pLayerData->y;
        pLayer->m_hspeed  = pLayerData->hspeed;
        pLayer->m_vspeed  = pLayerData->vspeed;
        pLayer->m_visible = (pLayerData->visible != 0);

        uint8* pPayload = (uint8*)pLayerData + sizeof(YYRoomLayer);
        switch (pLayerData->type)
        {
        case 1:
        {
            YYBackgroundLayerData* pBackData = (YYBackgroundLayerData*)pPayload;
            CLayerBackgroundElement* pBackEl = m_BackgroundElementPool.GetFromPool();
            void* pBackMem = MemoryManager::Alloc(sizeof(CBackGM2), __FILE__, __LINE__, true);
            CBackGM2* pBack = (pBackMem != NULL) ? new (pBackMem) CBackGM2() : NULL;
            pBackEl->m_pBackground = pBack;

            pBack->stretch     = false;
            pBack->xscale      = 1.0f;
            pBack->yscale      = 1.0f;
            pBack->visible     = (pBackData->back.visible != 0);
            pBack->foreground  = (pBackData->back.foreground != 0);
            pBack->index       = pBackData->back.index;
            pBack->htiled      = (pBackData->back.hTiled != 0);
            pBack->vtiled      = (pBackData->back.vTiled != 0);
            unsigned int col   = (unsigned int)pBackData->back.colour;
            pBack->blend       = (int)(col & 0x00FFFFFFU);
            pBack->alpha       = (float)((col >> 24) & 0xFFU) / 255.0f;
            pBack->image_index = pBackData->back.firstframe;
            pBack->image_speed = pBackData->back.framespeed;
            pBack->speed_type  = pBackData->back.speedtype;
            pBackEl->m_pName   = pLayer->m_pName;
            if (pBackData->back.stretch != 0)
            {
                pBack->stretch = true;
            }

            AddNewElement(_pRoom, pLayer, pBackEl, false);
            break;
        }
        case 2:
        {
            YYInstanceLayerData* pInstData = (YYInstanceLayerData*)pPayload;
            int instCount = pInstData->count;
            int32* pInstIDs = (int32*)((uint8*)pInstData + sizeof(YYInstanceLayerData));
            for (int j = 0; j < instCount; ++j)
            {
                CLayerInstanceElement* pInstEl = m_InstanceElementPool.GetFromPool();
                pInstEl->m_instanceID = pInstIDs[j];
                AddNewElement(_pRoom, pLayer, pInstEl, false);
            }
            break;
        }
        case 3:
        {
            YYAssetLayerData* pAssetData = (YYAssetLayerData*)pPayload;
            if (pAssetData->pTiles != 0)
            {
                YYRoomTiles* pTiles = (YYRoomTiles*)(g_pWADBaseAddress + pAssetData->pTiles);
                if (pTiles != NULL && pTiles->count > 0)
                {
                    uint32* pTileOffsets = (uint32*)((uint8*)pTiles + sizeof(YYRoomTiles));
                    for (int j = 0; j < pTiles->count; ++j)
                    {
                        YYRoomTile3* pTileData = (pTileOffsets[j] != 0)
                            ? (YYRoomTile3*)(g_pWADBaseAddress + pTileOffsets[j])
                            : NULL;
                        CLayerTileElement* pTileEl = m_TileElementPool.GetFromPool();
                        pTileEl->m_index       = pTileData->index;
                        pTileEl->m_imageScaleX = pTileData->scaleX;
                        pTileEl->m_imageScaleY = pTileData->scaleY;
                        unsigned int col       = (unsigned int)pTileData->colour;
                        pTileEl->m_imageBlend  = col & 0x00FFFFFFU;
                        pTileEl->m_imageAlpha  = (float)((col >> 24) & 0xFFU) / 255.0f;
                        pTileEl->m_x           = (float)pTileData->x;
                        pTileEl->m_y           = (float)pTileData->y;
                        pTileEl->m_xo          = pTileData->xo;
                        pTileEl->m_yo          = pTileData->yo;
                        pTileEl->m_w           = pTileData->w;
                        pTileEl->m_h           = pTileData->h;
                        pTileEl->m_imageAngle  = 0.0f;
                        pTileEl->m_visible     = true;
                        pTileEl->m_pName       = NULL;
                        AddNewElement(_pRoom, pLayer, pTileEl, false);
                    }
                }
            }
            if (pAssetData->pSprites != 0)
            {
                YYAssetLayerSprites* pSprites = (YYAssetLayerSprites*)(g_pWADBaseAddress + pAssetData->pSprites);
                if (pSprites != NULL && pSprites->count > 0)
                {
                    uint32* pSpriteOffsets = (uint32*)((uint8*)pSprites + sizeof(YYAssetLayerSprites));
                    for (int j = 0; j < pSprites->count; ++j)
                    {
                        YYAssetLayerSpriteData* pSprData = (pSpriteOffsets[j] != 0)
                            ? (YYAssetLayerSpriteData*)(g_pWADBaseAddress + pSpriteOffsets[j])
                            : NULL;
                        CLayerSpriteElement* pSprEl = m_SpriteElementPool.GetFromPool();
                        pSprEl->m_spriteIndex = pSprData->index;
                        pSprEl->m_imageIndex  = pSprData->imageindex;
                        pSprEl->m_imageSpeed  = pSprData->imagespeed;
                        pSprEl->m_speedType   = pSprData->speedtype;
                        pSprEl->m_imageScaleX = pSprData->scalex;
                        pSprEl->m_imageScaleY = pSprData->scaley;
                        pSprEl->m_imageAngle  = pSprData->angle;
                        unsigned int col      = (unsigned int)pSprData->colour;
                        pSprEl->m_imageBlend  = col & 0x00FFFFFFU;
                        pSprEl->m_imageAlpha  = (float)((col >> 24) & 0xFFU) / 255.0f;
                        pSprEl->m_x           = (float)pSprData->x;
                        pSprEl->m_y           = (float)pSprData->y;
                        pSprEl->m_pName       = (pSprData->pName != 0)
                            ? (char*)(g_pWADBaseAddress + (uint32)pSprData->pName)
                            : NULL;
                        AddNewElement(_pRoom, pLayer, pSprEl, false);
                    }
                }
            }
            break;
        }
        case 4:
        {
            YYTileLayerData* pTileData = (YYTileLayerData*)pPayload;
            CLayerTilemapElement* pTilemapEl = m_TilemapElementPool.GetFromPool();
            pTilemapEl->m_backgroundIndex = pTileData->index;
            pTilemapEl->m_mapWidth        = pTileData->mapwidth;
            pTilemapEl->m_mapHeight       = pTileData->mapheight;
            pTilemapEl->m_pTiles          = (unsigned int*)(pPayload + sizeof(YYTileLayerData));
            pTilemapEl->m_pName           = pLayer->m_pName;
            AddNewElement(_pRoom, pLayer, pTilemapEl, false);
            break;
        }
        default:
            break;
        }

        InsertLayerIntoActiveList(_pRoom, pLayer);
        if (m_LayerIDWatermark < pLayer->m_id)
        {
            m_LayerIDWatermark = pLayer->m_id;
        }
    }
}

void CLayerManager::CleanRoomLayers(CRoom* _pRoom)
{
    if (_pRoom == NULL)
    {
        return;
    }

    while (_pRoom->m_Layers.m_pFirst != NULL)
    {
        CLayer* pLayer = _pRoom->m_Layers.m_pFirst;
        while (pLayer->m_elements.m_pFirst != NULL)
        {
            RemoveElement(_pRoom, pLayer, pLayer->m_elements.m_pFirst, false);
        }

        _pRoom->m_Layers.Remove(pLayer);
        m_LayerPool.ReturnToPool(pLayer);
    }

    _pRoom->m_LayerLookup.Clear();
}

void CLayerManager::BuildRoomLayerRuntimeData(CRoom* _pRoom)
{
    if (!g_isZeus)
    {
        return;
    }

    for (CLayer* pLayer = _pRoom->m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
    {
        pLayer->m_timer.Reset();
        for (CLayerElementBase* pEl = pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
        {
            BuildElementRuntimeData(_pRoom, pLayer, pEl);
        }
    }

    Hash<CInstance>::iterator it(&CInstance::ms_ID2Instance);
    for (CInstance* pInst = *it; pInst != NULL; pInst = it.Next())
    {
        AddInstance(_pRoom, pInst);
    }

    for (CLayer* pLayer = _pRoom->m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
    {
        SortDeactivatedInstances(pLayer);
    }
}

void CLayerManager::CleanRoomLayerRuntimeData(CRoom* _pRoom)
{
    if (_pRoom != NULL)
    {
        for (CLayer* pLayer = _pRoom->m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
        {
            for (CLayerElementBase* pEl = pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
            {
                CleanElementRuntimeData(pEl);
            }
        }
    }

    if (m_pScriptInstance != NULL)
    {
        delete m_pScriptInstance;
        m_pScriptInstance = NULL;
    }
}

void CLayerManager::DuplicateRoomLayers(CRoom* _pDestRoom, CRoom* _pSrcRoom)
{
    if (_pDestRoom == NULL || _pSrcRoom == NULL)
    {
        return;
    }

    CleanRoomLayers(_pDestRoom);
    _pDestRoom->m_LayerLookup.Init();
    _pDestRoom->m_LayerElementLookup.Init();
    _pDestRoom->m_LayerInstanceElementLookup.Init();

    for (CLayer* pSrcLayer = _pSrcRoom->m_Layers.m_pFirst; pSrcLayer != NULL; pSrcLayer = pSrcLayer->m_pNext)
    {
        CLayer* pDstLayer = m_LayerPool.GetFromPool();
        pDstLayer->m_id            = pSrcLayer->m_id;
        pDstLayer->m_depth         = pSrcLayer->m_depth;
        pDstLayer->m_xoffset       = pSrcLayer->m_xoffset;
        pDstLayer->m_yoffset       = pSrcLayer->m_yoffset;
        pDstLayer->m_hspeed        = pSrcLayer->m_hspeed;
        pDstLayer->m_vspeed        = pSrcLayer->m_vspeed;
        pDstLayer->m_visible       = pSrcLayer->m_visible;
        pDstLayer->m_beginScriptID = pSrcLayer->m_beginScriptID;
        pDstLayer->m_endScriptID   = pSrcLayer->m_endScriptID;
        pDstLayer->m_shaderID      = pSrcLayer->m_shaderID;

        if ((pSrcLayer->m_beginScriptID != -1 || pSrcLayer->m_endScriptID != -1) && m_pScriptInstance == NULL)
        {
            m_pScriptInstance = new CInstance(0.0f, 0.0f, 0, -1, false);
        }

        if (pSrcLayer->m_pName != NULL && !MemoryInWad(pSrcLayer->m_pName))
        {
            size_t len = strlen(pSrcLayer->m_pName) + 1;
            char* pCopy = (char*)MemoryManager::Alloc(len, __FILE__, __LINE__, true);
            memcpy(pCopy, pSrcLayer->m_pName, len);
            pDstLayer->m_pName = pCopy;
        }
        else
        {
            pDstLayer->m_pName = pSrcLayer->m_pName;
        }

        for (CLayerElementBase* pSrcEl = pSrcLayer->m_elements.m_pFirst; pSrcEl != NULL; pSrcEl = pSrcEl->m_pNext)
        {
            switch (pSrcEl->m_type)
            {
            case eLayerElementType_Background:
            {
                CLayerBackgroundElement* pSrcBackEl = (CLayerBackgroundElement*)pSrcEl;
                if (pSrcBackEl->m_pBackground != NULL)
                {
                    CLayerBackgroundElement* pDstBackEl = m_BackgroundElementPool.GetFromPool();
                    pDstBackEl->m_id = pSrcBackEl->m_id;
                    void* pBackMem = MemoryManager::Alloc(sizeof(CBackGM2), __FILE__, __LINE__, true);
                    CBackGM2* pDstBack = (pBackMem != NULL) ? new (pBackMem) CBackGM2() : NULL;
                    pDstBackEl->m_pBackground = pDstBack;

                    CBackGM2* pSrcBack = pSrcBackEl->m_pBackground;
                    pDstBack->visible     = pSrcBack->visible;
                    pDstBack->foreground  = pSrcBack->foreground;
                    pDstBack->index       = pSrcBack->index;
                    pDstBack->htiled      = pSrcBack->htiled;
                    pDstBack->vtiled      = pSrcBack->vtiled;
                    pDstBack->blend       = pSrcBack->blend;
                    pDstBack->alpha       = pSrcBack->alpha;
                    pDstBack->stretch     = pSrcBack->stretch;
                    pDstBack->xscale      = pSrcBack->xscale;
                    pDstBack->yscale      = pSrcBack->yscale;
                    pDstBack->image_index = pSrcBack->image_index;
                    pDstBack->image_speed = pSrcBack->image_speed;
                    pDstBack->speed_type  = pSrcBack->speed_type;
                    pDstBackEl->m_pName   = pSrcBackEl->m_pName;

                    AddElementToLayer(_pDestRoom, pDstLayer, pDstBackEl, false);
                }
                break;
            }
            case eLayerElementType_Instance:
            {
                CLayerInstanceElement* pSrcInstEl = (CLayerInstanceElement*)pSrcEl;
                CLayerInstanceElement* pDstInstEl = m_InstanceElementPool.GetFromPool();
                pDstInstEl->m_id         = pSrcInstEl->m_id;
                pDstInstEl->m_instanceID = pSrcInstEl->m_instanceID;
                AddElementToLayer(_pDestRoom, pDstLayer, pDstInstEl, false);
                break;
            }
            case eLayerElementType_OldTilemap:
            {
                CLayerOldTilemapElement* pSrcOldEl = (CLayerOldTilemapElement*)pSrcEl;
                if (pSrcOldEl->m_pTileData != NULL || pSrcOldEl->m_tiles.m_Count > 0)
                {
                    CLayerOldTilemapElement* pDstOldEl = m_OldTilemapElementPool.GetFromPool();
                    pDstOldEl->m_id = pSrcOldEl->m_id;

                    if (pSrcOldEl->m_pTileData != NULL)
                    {
                        int count = pSrcOldEl->m_pTileData->count;
                        size_t allocSize = sizeof(int32) + (size_t)count * (sizeof(YYRoomTile3*) + sizeof(YYRoomTile3));
                        YYRoomTiles* pNewData = (YYRoomTiles*)MemoryManager::Alloc(allocSize, __FILE__, __LINE__, true);
                        pNewData->count = count;
                        if (count > 0)
                        {
                            YYRoomTile3** pDstPtrs = (YYRoomTile3**)((uint8*)pNewData + sizeof(int32));
                            YYRoomTile3** pSrcPtrs = (YYRoomTile3**)((uint8*)pSrcOldEl->m_pTileData + sizeof(int32));
                            YYRoomTile3*  pDstArr  = (YYRoomTile3*)(pDstPtrs + count);
                            for (int j = 0; j < count; ++j)
                            {
                                pDstPtrs[j] = &pDstArr[j];
                                pDstArr[j]  = *pSrcPtrs[j];
                            }
                        }
                        pDstOldEl->m_pTileData = pNewData;
                    }

                    if (pSrcOldEl->m_tiles.m_Count > 0)
                    {
                        for (CTileSlab* pSrcSlab = pSrcOldEl->m_tiles.m_pFirst; pSrcSlab != NULL; pSrcSlab = pSrcSlab->m_pNext)
                        {
                            CTileSlab* pDstSlab = m_TilePool.GetFromPool();
                            pDstSlab->m_nTilesUsed = pSrcSlab->m_nTilesUsed;
                            memcpy(pDstSlab->m_Tiles, pSrcSlab->m_Tiles, sizeof(pDstSlab->m_Tiles));
                            pDstOldEl->m_tiles.AddLast(pDstSlab);
                        }
                        pDstOldEl->m_bRuntimeDataInitialised = true;
                    }

                    AddElementToLayer(_pDestRoom, pDstLayer, pDstOldEl, false);
                }
                break;
            }
            case eLayerElementType_Sprite:
            {
                CLayerSpriteElement* pSrcSprEl = (CLayerSpriteElement*)pSrcEl;
                CLayerSpriteElement* pDstSprEl = m_SpriteElementPool.GetFromPool();
                pDstSprEl->m_id          = pSrcSprEl->m_id;
                pDstSprEl->m_spriteIndex = pSrcSprEl->m_spriteIndex;
                pDstSprEl->m_imageIndex  = pSrcSprEl->m_imageIndex;
                pDstSprEl->m_imageSpeed  = pSrcSprEl->m_imageSpeed;
                pDstSprEl->m_speedType   = pSrcSprEl->m_speedType;
                pDstSprEl->m_imageScaleX = pSrcSprEl->m_imageScaleX;
                pDstSprEl->m_imageScaleY = pSrcSprEl->m_imageScaleY;
                pDstSprEl->m_imageAngle  = pSrcSprEl->m_imageAngle;
                pDstSprEl->m_imageAlpha  = pSrcSprEl->m_imageAlpha;
                pDstSprEl->m_imageBlend  = pSrcSprEl->m_imageBlend;
                pDstSprEl->m_x           = pSrcSprEl->m_x;
                pDstSprEl->m_y           = pSrcSprEl->m_y;
                pDstSprEl->m_pName       = pSrcSprEl->m_pName;
                AddElementToLayer(_pDestRoom, pDstLayer, pDstSprEl, false);
                break;
            }
            case eLayerElementType_Tilemap:
            {
                CLayerTilemapElement* pSrcMapEl = (CLayerTilemapElement*)pSrcEl;
                CLayerTilemapElement* pDstMapEl = m_TilemapElementPool.GetFromPool();
                pDstMapEl->m_id              = pSrcMapEl->m_id;
                pDstMapEl->m_backgroundIndex = pSrcMapEl->m_backgroundIndex;
                pDstMapEl->m_x               = pSrcMapEl->m_x;
                pDstMapEl->m_y               = pSrcMapEl->m_y;
                pDstMapEl->m_mapWidth        = pSrcMapEl->m_mapWidth;
                pDstMapEl->m_mapHeight       = pSrcMapEl->m_mapHeight;
                pDstMapEl->m_pName           = pSrcMapEl->m_pName;
                pDstMapEl->m_frame           = pSrcMapEl->m_frame;
                size_t byteSize = (size_t)(4 * pDstMapEl->m_mapWidth * pDstMapEl->m_mapHeight);
                unsigned int* pNewTiles = (unsigned int*)MemoryManager::Alloc(byteSize, __FILE__, __LINE__, true);
                pDstMapEl->m_pTiles = pNewTiles;
                memcpy(pNewTiles, pSrcMapEl->m_pTiles, byteSize);
                AddElementToLayer(_pDestRoom, pDstLayer, pDstMapEl, false);
                break;
            }
            case eLayerElementType_ParticleSystem:
            {
                CLayerParticleElement* pSrcPartEl = (CLayerParticleElement*)pSrcEl;
                CLayerParticleElement* pDstPartEl = m_ParticleElementPool.GetFromPool();
                pDstPartEl->m_id       = pSrcPartEl->m_id;
                pDstPartEl->m_systemID = pSrcPartEl->m_systemID;
                pDstPartEl->m_pName    = pSrcPartEl->m_pName;
                AddElementToLayer(_pDestRoom, pDstLayer, pDstPartEl, false);
                break;
            }
            case eLayerElementType_Tile:
            {
                CLayerTileElement* pSrcTileEl = (CLayerTileElement*)pSrcEl;
                CLayerTileElement* pDstTileEl = m_TileElementPool.GetFromPool();
                pDstTileEl->m_id          = pSrcTileEl->m_id;
                pDstTileEl->m_pName       = pSrcTileEl->m_pName;
                pDstTileEl->m_index       = pSrcTileEl->m_index;
                pDstTileEl->m_imageScaleX = pSrcTileEl->m_imageScaleX;
                pDstTileEl->m_imageScaleY = pSrcTileEl->m_imageScaleY;
                pDstTileEl->m_imageAngle  = pSrcTileEl->m_imageAngle;
                pDstTileEl->m_imageBlend  = pSrcTileEl->m_imageBlend;
                pDstTileEl->m_imageAlpha  = pSrcTileEl->m_imageAlpha;
                pDstTileEl->m_x           = pSrcTileEl->m_x;
                pDstTileEl->m_y           = pSrcTileEl->m_y;
                pDstTileEl->m_xo          = pSrcTileEl->m_xo;
                pDstTileEl->m_yo          = pSrcTileEl->m_yo;
                pDstTileEl->m_w           = pSrcTileEl->m_w;
                pDstTileEl->m_h           = pSrcTileEl->m_h;
                pDstTileEl->m_visible     = pSrcTileEl->m_visible;
                AddElementToLayer(_pDestRoom, pDstLayer, pDstTileEl, false);
                break;
            }
            default:
                break;
            }
        }

        _pDestRoom->m_Layers.AddLast(pDstLayer);
        _pDestRoom->m_LayerLookup.Insert(pDstLayer->m_id, pDstLayer);
    }
}

// ============================================================================
// CLayerManager layer creation, deserialization, removal, depth & queries
// ============================================================================

void CLayerManager::InsertLayerIntoActiveList(CRoom* _pRoom, CLayer* _pLayer)
{
    if (_pRoom == NULL || _pLayer == NULL)
    {
        return;
    }

    CLayer* pCurr = _pRoom->m_Layers.m_pFirst;
    while (pCurr != NULL)
    {
        if (pCurr->m_depth > _pLayer->m_depth)
        {
            CLayer* pPrev = pCurr->m_pPrev;
            if (pPrev != NULL)
            {
                _pRoom->m_Layers.InsertAfter(pPrev, _pLayer);
            }
            else
            {
                _pRoom->m_Layers.AddFirst(_pLayer);
            }
            _pRoom->m_LayerLookup.Insert(_pLayer->m_id, _pLayer);
            return;
        }
        pCurr = pCurr->m_pNext;
    }

    _pRoom->m_Layers.AddLast(_pLayer);
    _pRoom->m_LayerLookup.Insert(_pLayer->m_id, _pLayer);
}

CLayer* CLayerManager::AddDynamicLayer(CRoom* _pRoom, int _depth)
{
    CLayer* pLayer = m_LayerPool.GetFromPool();
    pLayer->m_id      = GetNextLayerID();
    pLayer->m_depth   = _depth;
    pLayer->m_dynamic = true;
    InsertLayerIntoActiveList(_pRoom, pLayer);
    return pLayer;
}

CLayer* CLayerManager::AddLayer(CRoom* _pRoom, int _depth, const char* _pName)
{
    CLayer* pLayer = m_LayerPool.GetFromPool();
    pLayer->m_id      = GetNextLayerID();
    pLayer->m_depth   = _depth;
    pLayer->m_dynamic = false;
    if (_pName != NULL)
    {
        size_t len = strlen(_pName) + 1;
        char* pCopy = (char*)MemoryManager::Alloc(len, __FILE__, __LINE__, true);
        memcpy(pCopy, _pName, len);
        pLayer->m_pName = pCopy;
    }
    InsertLayerIntoActiveList(_pRoom, pLayer);
    return pLayer;
}

void CLayerManager::DeSerializeLayer(CRoom* _pRoom, IBuffer* _buffer)
{
    CLayer* pLayer = m_LayerPool.GetFromPool();

    pLayer->m_id            = _buffer->ReadS32();
    pLayer->m_pName         = (char*)_buffer->ReadString();
    pLayer->m_depth         = _buffer->ReadS32();
    pLayer->m_xoffset       = _buffer->ReadFloat();
    pLayer->m_yoffset       = _buffer->ReadFloat();
    pLayer->m_hspeed        = _buffer->ReadFloat();
    pLayer->m_vspeed        = _buffer->ReadFloat();
    pLayer->m_visible       = _buffer->ReadBool();
    pLayer->m_dynamic       = _buffer->ReadBool();
    pLayer->m_beginScriptID = _buffer->ReadS32();
    pLayer->m_endScriptID   = _buffer->ReadS32();

    if ((pLayer->m_beginScriptID != -1 || pLayer->m_endScriptID != -1) && m_pScriptInstance == NULL)
    {
        m_pScriptInstance = new CInstance(0.0f, 0.0f, 0, -1, false);
    }

    pLayer->m_shaderID = _buffer->ReadS32();
    InsertLayerIntoActiveList(_pRoom, pLayer);

    // Deserialize background elements
    int numBacks = _buffer->ReadS32();
    for (int i = 0; i < numBacks; ++i)
    {
        CLayerBackgroundElement* pBackEl = m_BackgroundElementPool.GetFromPool();
        void* pBackMem = MemoryManager::Alloc(sizeof(CBackGM2), __FILE__, __LINE__, true);
        CBackGM2* pBack = (pBackMem != NULL) ? new (pBackMem) CBackGM2() : NULL;
        pBackEl->m_pBackground = pBack;
        pBack->DeSerialise(_buffer);
        AddNewElement(_pRoom, pLayer, pBackEl, _pRoom == Run_Room);
    }

    // Deserialize tilemap elements
    int numTilemaps = _buffer->ReadS32();
    for (int i = 0; i < numTilemaps; ++i)
    {
        CLayerTilemapElement* pTilemapEl = m_TilemapElementPool.GetFromPool();
        pTilemapEl->m_backgroundIndex = _buffer->ReadS32();
        pTilemapEl->m_pName           = (char*)_buffer->ReadString();
        pTilemapEl->m_x               = _buffer->ReadFloat();
        pTilemapEl->m_y               = _buffer->ReadFloat();
        pTilemapEl->m_mapWidth        = _buffer->ReadS32();
        pTilemapEl->m_mapHeight       = _buffer->ReadS32();
        pTilemapEl->m_frame           = _buffer->ReadFloat();

        size_t byteSize = (size_t)(4 * pTilemapEl->m_mapWidth * pTilemapEl->m_mapHeight);
        unsigned int* pTiles = (unsigned int*)MemoryManager::Alloc(byteSize, __FILE__, __LINE__, true);
        pTilemapEl->m_pTiles = pTiles;
        memset(pTiles, 0, byteSize);

        int idx = 0;
        for (int x = 0; x < pTilemapEl->m_mapWidth; ++x)
        {
            for (int y = 0; y < pTilemapEl->m_mapHeight; ++y)
            {
                pTilemapEl->m_pTiles[idx++] = _buffer->ReadU32();
            }
        }

        pTilemapEl->m_tiledataMask = _buffer->ReadU32();
        AddNewElement(_pRoom, pLayer, pTilemapEl, _pRoom == Run_Room);
    }

    // Deserialize sprite elements
    int numSprites = _buffer->ReadS32();
    for (int i = 0; i < numSprites; ++i)
    {
        CLayerSpriteElement* pSpriteEl = m_SpriteElementPool.GetFromPool();
        pSpriteEl->m_spriteIndex = _buffer->ReadS32();
        pSpriteEl->m_imageSpeed  = _buffer->ReadFloat();
        pSpriteEl->m_speedType   = _buffer->ReadS32();
        pSpriteEl->m_imageScaleX = _buffer->ReadFloat();
        pSpriteEl->m_imageScaleY = _buffer->ReadFloat();
        pSpriteEl->m_imageAngle  = _buffer->ReadFloat();
        pSpriteEl->m_imageBlend  = (unsigned int)_buffer->ReadS32();
        pSpriteEl->m_imageAlpha  = _buffer->ReadFloat();
        pSpriteEl->m_x           = _buffer->ReadFloat();
        pSpriteEl->m_y           = _buffer->ReadFloat();
        AddNewElement(_pRoom, pLayer, pSpriteEl, _pRoom == Run_Room);
    }

    // Deserialize tile elements
    int numTiles = _buffer->ReadS32();
    for (int i = 0; i < numTiles; ++i)
    {
        CLayerTileElement* pTileEl = m_TileElementPool.GetFromPool();
        pTileEl->m_visible     = _buffer->ReadBool();
        pTileEl->m_index       = _buffer->ReadS32();
        pTileEl->m_x           = _buffer->ReadFloat();
        pTileEl->m_y           = _buffer->ReadFloat();
        pTileEl->m_w           = _buffer->ReadS32();
        pTileEl->m_h           = _buffer->ReadS32();
        pTileEl->m_imageScaleX = _buffer->ReadFloat();
        pTileEl->m_imageScaleY = _buffer->ReadFloat();
        pTileEl->m_imageAngle  = _buffer->ReadFloat();
        pTileEl->m_imageBlend  = _buffer->ReadU32();
        pTileEl->m_imageAlpha  = _buffer->ReadFloat();
        pTileEl->m_xo          = _buffer->ReadS32();
        pTileEl->m_yo          = _buffer->ReadS32();
        AddElementToLayer(_pRoom, pLayer, pTileEl, false);
    }
}

void CLayerManager::RemoveLayer(CRoom* _pRoom, int _layerID, bool _destroyInstances)
{
    (void)_destroyInstances;

    CLayer** ppLayer = _pRoom->m_LayerLookup.Find(_layerID);
    if (ppLayer == NULL)
    {
        return;
    }

    CLayer* pLayer = *ppLayer;
    if (pLayer != NULL && !pLayer->m_deleting)
    {
        pLayer->m_deleting = true;
        while (pLayer->m_elements.m_pFirst != NULL)
        {
            RemoveElement(_pRoom, pLayer, pLayer->m_elements.m_pFirst, true);
        }

        _pRoom->m_Layers.Remove(pLayer);
        _pRoom->m_LayerLookup.Delete(pLayer->m_id);
        m_LayerPool.ReturnToPool(pLayer);
        pLayer->m_deleting = false;
    }
}

void CLayerManager::ChangeLayerDepth(CRoom* _pRoom, CLayer* _pLayer, int _newDepth, bool _allowMerging)
{
    if (_pRoom == NULL || _pLayer == NULL)
    {
        return;
    }

    int oldDepth = _pLayer->m_depth;
    if (oldDepth == _newDepth)
    {
        return;
    }

    _pLayer->m_depth = _newDepth;

    if (oldDepth <= _newDepth)
    {
        CLayer* pCurr = _pLayer->m_pNext;
        while (pCurr != NULL)
        {
            if (pCurr->m_depth > _newDepth)
            {
                CLayer* pPrev = pCurr->m_pPrev;
                if (pPrev != _pLayer)
                {
                    _pRoom->m_Layers.Remove(_pLayer);
                    _pRoom->m_Layers.InsertAfter(pPrev, _pLayer);
                }
                return;
            }

            if (_allowMerging && pCurr->m_depth == _newDepth && pCurr->m_dynamic && _pLayer->m_dynamic)
            {
                // Merge elements of _pLayer onto the end of pCurr
                CLayerElementBase* pFirst = _pLayer->m_elements.m_pFirst;
                for (CLayerElementBase* pEl = pFirst; pEl != NULL; pEl = pEl->m_pNext)
                {
                    if (pEl->m_type == eLayerElementType_Instance)
                    {
                        CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)pEl;
                        if (pInstEl->m_pInstance != NULL)
                        {
                            pInstEl->m_pInstance->m_nLayerID = pCurr->m_id;
                        }
                    }
                    pEl->m_pLayer = pCurr;
                }

                CLayerElementBase* pDestLast = pCurr->m_elements.m_pLast;
                if (pDestLast != NULL)
                {
                    pDestLast->m_pNext = pFirst;
                }
                else
                {
                    pCurr->m_elements.m_pLast  = pFirst;
                    pCurr->m_elements.m_pFirst = pFirst;
                    pDestLast = pFirst;
                }
                pFirst->m_pPrev = pDestLast;
                pCurr->m_elements.m_pLast = _pLayer->m_elements.m_pLast;
                pCurr->m_elements.m_Count += _pLayer->m_elements.m_Count;

                _pLayer->m_elements.m_Count  = 0;
                _pLayer->m_elements.m_pLast  = NULL;
                _pLayer->m_elements.m_pFirst = NULL;

                SortDeactivatedInstances(pCurr);

                _pRoom->m_Layers.Remove(_pLayer);
                _pRoom->m_LayerLookup.Delete(_pLayer->m_id);
                m_LayerPool.ReturnToPool(_pLayer);
                return;
            }

            pCurr = pCurr->m_pNext;
        }

        // Move to end of layer list
        _pRoom->m_Layers.Remove(_pLayer);
        _pRoom->m_Layers.AddLast(_pLayer);
    }
    else
    {
        CLayer* pCurr = _pLayer->m_pPrev;
        while (pCurr != NULL && pCurr->m_depth >= _newDepth)
        {
            pCurr = pCurr->m_pPrev;
        }

        if (pCurr != NULL)
        {
            if (pCurr->m_pNext != _pLayer)
            {
                _pRoom->m_Layers.Remove(_pLayer);
                _pRoom->m_Layers.InsertAfter(pCurr, _pLayer);
            }
        }
        else
        {
            _pRoom->m_Layers.Remove(_pLayer);
            _pRoom->m_Layers.AddFirst(_pLayer);
        }
    }
}

void CLayerManager::ChangeLayerDepth(CRoom* _pRoom, int _layerID, int _newDepth, bool _allowMerging)
{
    if (_pRoom == NULL)
    {
        return;
    }

    CLayer* pLayer = GetLayerFromID(_pRoom, _layerID);
    if (pLayer != NULL)
    {
        ChangeLayerDepth(_pRoom, pLayer, _newDepth, _allowMerging);
    }
}

int CLayerManager::GetLayerDepth(CRoom* _pRoom, int _layerID)
{
    CLayer* pLayer = GetLayerFromID(_pRoom, _layerID);
    return (pLayer != NULL) ? pLayer->m_depth : -1;
}

CLayer* CLayerManager::GetLayerWithDepth(CRoom* _pRoom, int _depth, bool _dynamicOnly)
{
    if (_pRoom == NULL)
    {
        return NULL;
    }

    for (CLayer* pCurr = _pRoom->m_Layers.m_pFirst; pCurr != NULL; pCurr = pCurr->m_pNext)
    {
        if (pCurr->m_depth == _depth)
        {
            if (!_dynamicOnly || pCurr->m_dynamic)
            {
                return pCurr;
            }
        }
        if (pCurr->m_depth > _depth)
        {
            break;
        }
    }

    return NULL;
}

CLayer* CLayerManager::GetLayerFromID(CRoom* _pRoom, int _id)
{
    CLayer** ppLayer = _pRoom->m_LayerLookup.Find(_id);
    return (ppLayer != NULL) ? *ppLayer : NULL;
}

CLayer* CLayerManager::GetLayerFromName(CRoom* _pRoom, const char* _pName)
{
    if (_pName == NULL)
    {
        return NULL;
    }

    for (CLayer* pCurr = _pRoom->m_Layers.m_pFirst; pCurr != NULL; pCurr = pCurr->m_pNext)
    {
        if (pCurr->m_pName != NULL && strcasecmp(_pName, pCurr->m_pName) == 0)
        {
            return pCurr;
        }
    }

    return NULL;
}

int CLayerManager::GetNumLayersInRoom(CRoom* _pRoom)
{
    return (_pRoom != NULL) ? _pRoom->m_Layers.m_Count : 0;
}

CLayer* CLayerManager::GetNthLayerInRoom(CRoom* _pRoom, int _n)
{
    if (_pRoom == NULL || _n < 0)
    {
        return NULL;
    }

    CLayer* pCurr = _pRoom->m_Layers.m_pFirst;
    for (int idx = 0; pCurr != NULL; ++idx, pCurr = pCurr->m_pNext)
    {
        if (idx == _n)
        {
            return pCurr;
        }
    }

    return NULL;
}

CRoom* CLayerManager::GetTargetRoomObj()
{
    if (m_nTargetRoom == -1)
    {
        return Run_Room;
    }

    CRoom* pRoom = Room_Data(m_nTargetRoom);
    return (pRoom != NULL) ? pRoom : Run_Room;
}

// ============================================================================
// CLayerManager instance management
// ============================================================================

void CLayerManager::AddInstance(CRoom* _pRoom, CInstance* _pInstance)
{
    if (!g_isZeus || _pRoom == NULL || _pInstance == NULL || _pInstance->m_bOnActiveLayer)
    {
        return;
    }

    CLayer* pLayer = NULL;
    if (_pInstance->m_nLayerID != -1)
    {
        pLayer = GetLayerFromID(_pRoom, _pInstance->m_nLayerID);
    }

    if (pLayer == NULL)
    {
        int depth = (int)_pInstance->i_depth;
        pLayer = GetLayerWithDepth(_pRoom, depth, true);
        if (pLayer == NULL)
        {
            pLayer = AddDynamicLayer(_pRoom, depth);
        }
    }

    AddInstanceToLayer(_pRoom, pLayer, _pInstance);
}

void CLayerManager::AddInstanceToLayer(CRoom* _pRoom, CLayer* _pLayer, CInstance* _pInstance)
{
    if (_pRoom == NULL || _pLayer == NULL || _pInstance == NULL || _pInstance->m_bOnActiveLayer)
    {
        return;
    }

    bool bNewElement = false;
    CLayerInstanceElement* pInstEl = NULL;
    CLayerInstanceElement** ppExisting = _pRoom->m_LayerInstanceElementLookup.Find(_pInstance->i_id);
    if (ppExisting != NULL && *ppExisting != NULL)
    {
        pInstEl = *ppExisting;
        if (pInstEl->m_pInstance != NULL)
        {
            dbg_csol.Output("Attempting to add instance %d multiple times to a layer", _pInstance->i_id);
            return;
        }
    }
    else
    {
        pInstEl = m_InstanceElementPool.GetFromPool();
        pInstEl->m_id         = GetNextElementID();
        pInstEl->m_instanceID = _pInstance->i_id;
        bNewElement           = true;
    }

    pInstEl->m_pInstance               = _pInstance;
    _pInstance->m_nLayerID             = _pLayer->m_id;
    _pInstance->m_bOnActiveLayer       = true;
    _pInstance->i_depth                = (float)_pLayer->m_depth;
    pInstEl->m_bRuntimeDataInitialised = true;

    if (bNewElement)
    {
        AddElementToLayer(_pRoom, _pLayer, pInstEl, _pInstance->i_deactivated);
    }
    else if (_pInstance->i_deactivated)
    {
        UpdateInstanceActivation(_pRoom, _pInstance);
    }
}

void CLayerManager::UpdateInstanceActivation(CRoom* _pRoom, CInstance* _pInstance)
{
    if (!g_isZeus || _pRoom == NULL || _pInstance == NULL || !_pInstance->m_bOnActiveLayer)
    {
        return;
    }

    CLayer* pLayer = GetLayerFromID(_pRoom, _pInstance->m_nLayerID);
    if (pLayer == NULL)
    {
        return;
    }

    CLayerInstanceElement** ppInstEl = _pRoom->m_LayerInstanceElementLookup.Find(_pInstance->i_id);
    if (ppInstEl == NULL || *ppInstEl == NULL)
    {
        return;
    }

    CLayerInstanceElement* pInstEl = *ppInstEl;
    if (pInstEl->m_pLayer == NULL)
    {
        return;
    }

    pLayer->m_elements.Remove(pInstEl);
    if (_pInstance->i_deactivated)
    {
        pLayer->m_elements.AddLast(pInstEl);
    }
    else
    {
        pLayer->m_elements.AddFirst(pInstEl);
    }
}

void CLayerManager::SortDeactivatedInstances(CLayer* _pLayer)
{
    if (_pLayer == NULL)
    {
        return;
    }

    CLayerElementBase* pCurr = _pLayer->m_elements.m_pLast;
    while (pCurr != NULL)
    {
        CLayerElementBase* pEl = pCurr;
        pCurr = pCurr->m_pPrev;

        if (pEl->m_type == eLayerElementType_Instance)
        {
            CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)pEl;
            if (pInstEl->m_pInstance != NULL && pInstEl->m_pInstance->i_deactivated)
            {
                _pLayer->m_elements.Remove(pEl);
                _pLayer->m_elements.AddLast(pEl);
            }
        }
    }
}

void CLayerManager::RemoveInstance(CRoom* _pRoom, CInstance* _pInstance)
{
    if (_pInstance == NULL || !_pInstance->m_bOnActiveLayer)
    {
        return;
    }

    CLayer* pLayer = GetLayerFromID(_pRoom, _pInstance->m_nLayerID);
    if (pLayer != NULL)
    {
        RemoveInstanceFromLayer(_pRoom, pLayer, _pInstance);
    }
    else
    {
        _pInstance->m_bOnActiveLayer = false;
        _pInstance->m_nLayerID       = -1;
    }
}

void CLayerManager::RemoveInstanceFromLayer(CRoom* _pRoom, CLayer* _pLayer, CInstance* _pInstance)
{
    if (_pRoom == NULL || _pLayer == NULL || _pInstance == NULL || !_pInstance->m_bOnActiveLayer)
    {
        return;
    }

    CLayerInstanceElement** ppInstEl = _pRoom->m_LayerInstanceElementLookup.Find(_pInstance->i_id);
    if (ppInstEl == NULL || *ppInstEl == NULL)
    {
        return;
    }

    CLayerInstanceElement* pInstEl = *ppInstEl;
    if (pInstEl->m_pLayer == NULL)
    {
        return;
    }

    if (pInstEl->m_pLayer == _pLayer)
    {
        _pRoom->m_LayerElementLookup.Delete(pInstEl->m_id);
        _pRoom->m_LayerInstanceElementLookup.Delete(pInstEl->m_instanceID);
        _pLayer->m_elements.Remove(pInstEl);
        m_InstanceElementPool.ReturnToPool(pInstEl);

        _pInstance->m_bOnActiveLayer = false;
        _pInstance->m_nLayerID       = -1;

        if (_pRoom->m_LastLayerElementLookedUp == pInstEl)
        {
            _pRoom->m_LastLayerElementLookedUp = NULL;
        }

        if (_pLayer->m_dynamic && _pLayer->m_elements.m_Count == 0)
        {
            RemoveLayer(_pRoom, _pLayer->m_id, false);
        }
    }
    else
    {
        dbg_csol.Output("Layer system integrity compromised, instance %d not on layer %d\n", _pInstance->i_id, _pLayer->m_id);
    }
}

void CLayerManager::RemoveStorageInstanceFromLayer(CRoom* _pRoom, CLayer* _pLayer, int _instanceID)
{
    if (_pRoom == NULL || _pLayer == NULL || _instanceID == -1)
    {
        return;
    }

    CLayerInstanceElement** ppInstEl = _pRoom->m_LayerInstanceElementLookup.Find(_instanceID);
    if (ppInstEl == NULL || *ppInstEl == NULL)
    {
        return;
    }

    CLayerInstanceElement* pInstEl = *ppInstEl;
    if (pInstEl->m_pLayer == NULL)
    {
        return;
    }

    if (pInstEl->m_pLayer == _pLayer)
    {
        _pRoom->m_LayerElementLookup.Delete(pInstEl->m_id);
        _pRoom->m_LayerInstanceElementLookup.Delete(pInstEl->m_instanceID);
        _pLayer->m_elements.Remove(pInstEl);
        m_InstanceElementPool.ReturnToPool(pInstEl);

        if (_pRoom->m_LastLayerElementLookedUp == pInstEl)
        {
            _pRoom->m_LastLayerElementLookedUp = NULL;
        }

        if (_pLayer->m_dynamic && _pLayer->m_elements.m_Count == 0)
        {
            RemoveLayer(_pRoom, _pLayer->m_id, false);
        }
    }
    else
    {
        dbg_csol.Output("Layer system integrity compromised, instance %d not on layer %d\n", _instanceID, _pLayer->m_id);
    }
}

void CLayerManager::ChangeInstanceDepth(CRoom* _pRoom, CInstance* _pInstance)
{
    if (_pRoom == NULL || _pInstance == NULL || !_pInstance->m_bOnActiveLayer)
    {
        return;
    }

    CLayer* pLayer = GetLayerFromID(_pRoom, _pInstance->m_nLayerID);
    if (pLayer != NULL && pLayer->m_depth != (int)_pInstance->i_depth)
    {
        RemoveInstance(_pRoom, _pInstance);
        _pInstance->m_nLayerID = -1;
        AddInstance(_pRoom, _pInstance);
    }
}

int CLayerManager::GetLayerIDForInstance(CRoom* _pRoom, int _instanceID)
{
    if (_pRoom == NULL)
    {
        return -1;
    }

    CLayerInstanceElement** ppInstEl = _pRoom->m_LayerInstanceElementLookup.Find(_instanceID);
    if (ppInstEl != NULL && (*ppInstEl)->m_pLayer != NULL)
    {
        return (*ppInstEl)->m_pLayer->m_id;
    }

    return -1;
}

// ============================================================================
// CLayerManager element management & queries
// ============================================================================

int CLayerManager::AddNewElement(CRoom* _pRoom, CLayer* _pLayer, CLayerElementBase* _pElement, bool _buildRuntimeData)
{
    if (_pRoom == NULL || _pLayer == NULL || _pElement == NULL)
    {
        return -1;
    }

    _pElement->m_id = GetNextElementID();
    AddElementToLayer(_pRoom, _pLayer, _pElement, false);

    if (_buildRuntimeData)
    {
        BuildElementRuntimeData(_pRoom, _pLayer, _pElement);
    }

    return _pElement->m_id;
}

int CLayerManager::AddNewElementAtDepth(CRoom* _pRoom, int _depth, CLayerElementBase* _pElement, bool _buildRuntimeData, bool _useDynamicLayers)
{
    if (_pRoom == NULL || _pElement == NULL)
    {
        return -1;
    }

    CLayer* pLayer = GetLayerWithDepth(_pRoom, _depth, _useDynamicLayers);
    if (pLayer == NULL && _useDynamicLayers)
    {
        pLayer = AddDynamicLayer(_pRoom, _depth);
    }

    if (pLayer != NULL)
    {
        return AddNewElement(_pRoom, pLayer, _pElement, _buildRuntimeData);
    }

    return -1;
}

void CLayerManager::AddElementToLayer(CRoom* _pRoom, CLayer* _pLayer, CLayerElementBase* _pElement, bool _addToEnd)
{
    if (_addToEnd)
    {
        _pLayer->m_elements.AddLast(_pElement);
    }
    else
    {
        _pLayer->m_elements.AddFirst(_pElement);
    }

    _pElement->m_pLayer = _pLayer;
    _pRoom->m_LayerElementLookup.Insert(_pElement->m_id, _pElement);

    if (_pElement->m_type == eLayerElementType_Instance)
    {
        CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)_pElement;
        _pRoom->m_LayerInstanceElementLookup.Insert(pInstEl->m_instanceID, pInstEl);
    }
}

void CLayerManager::RemoveElement(CRoom* _pRoom, int _elementID, bool _removeDynamicLayers, bool _destroyInstances)
{
    if (_pRoom == NULL)
    {
        return;
    }

    CLayer* pLayer = NULL;
    CLayerElementBase* pElement = GetElementFromID(_pRoom, _elementID, &pLayer);
    if (pElement != NULL)
    {
        RemoveElement(_pRoom, pLayer, pElement, _destroyInstances);
        if (_removeDynamicLayers && pLayer->m_dynamic && pLayer->m_elements.m_Count == 0)
        {
            RemoveLayer(_pRoom, pLayer->m_id, false);
        }
    }
}

void CLayerManager::RemoveElement(CRoom* _pRoom, CLayer* _pDestLayer, CLayerElementBase* _pElement, bool _destroyInstances)
{
    if (_pDestLayer == NULL || _pElement == NULL)
    {
        return;
    }

    _pRoom->m_LayerElementLookup.Delete(_pElement->m_id);
    if (_pRoom->m_LastLayerElementLookedUp == _pElement)
    {
        _pRoom->m_LastLayerElementLookedUp = NULL;
    }

    CleanElementRuntimeData(_pElement);

    switch (_pElement->m_type)
    {
    case eLayerElementType_Background:
        RemoveBackgroundElement(_pDestLayer, (CLayerBackgroundElement*)_pElement);
        break;
    case eLayerElementType_Instance:
    {
        CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)_pElement;
        _pRoom->m_LayerInstanceElementLookup.Delete(pInstEl->m_instanceID);
        RemoveInstanceElement(_pDestLayer, pInstEl, _destroyInstances);
        break;
    }
    case eLayerElementType_OldTilemap:
        RemoveOldTilemapElement(_pDestLayer, (CLayerOldTilemapElement*)_pElement);
        break;
    case eLayerElementType_Sprite:
        RemoveSpriteElement(_pDestLayer, (CLayerSpriteElement*)_pElement);
        break;
    case eLayerElementType_Tilemap:
        RemoveTilemapElement(_pDestLayer, (CLayerTilemapElement*)_pElement);
        break;
    case eLayerElementType_ParticleSystem:
        RemoveParticleElement(_pDestLayer, (CLayerParticleElement*)_pElement);
        break;
    case eLayerElementType_Tile:
        RemoveTileElement(_pDestLayer, (CLayerTileElement*)_pElement);
        break;
    default:
        break;
    }
}

void CLayerManager::MoveElement(CRoom* _pRoom, CLayerElementBase* _pElement, CLayer* _pTargetLayer)
{
    if (_pRoom == NULL || _pElement == NULL || _pTargetLayer == NULL)
    {
        return;
    }

    CLayer* pCurrLayer = _pElement->m_pLayer;
    if (pCurrLayer == _pTargetLayer)
    {
        return;
    }

    if (pCurrLayer != NULL)
    {
        pCurrLayer->m_elements.Remove(_pElement);
    }

    if (_pElement->m_type == eLayerElementType_Instance)
    {
        CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)_pElement;
        if (pInstEl->m_pInstance != NULL)
        {
            pInstEl->m_pInstance->m_nLayerID       = _pTargetLayer->m_id;
            pInstEl->m_pInstance->m_bOnActiveLayer = true;
        }
    }

    _pTargetLayer->m_elements.AddFirst(_pElement);
    _pElement->m_pLayer = _pTargetLayer;

    if (_pElement->m_type == eLayerElementType_Instance)
    {
        CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)_pElement;
        UpdateInstanceActivation(_pRoom, pInstEl->m_pInstance);
    }
}

CLayerElementBase* CLayerManager::GetElementFromName(CRoom* _pRoom, const char* _pElementName, CLayer** _pLayerContainingElement)
{
    if (_pRoom == NULL || _pElementName == NULL)
    {
        return NULL;
    }

    for (CLayer* pLayer = _pRoom->m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
    {
        for (CLayerElementBase* pEl = pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
        {
            if (pEl->m_pName != NULL && strcasecmp(_pElementName, pEl->m_pName) == 0)
            {
                if (_pLayerContainingElement != NULL)
                {
                    *_pLayerContainingElement = pLayer;
                }
                return pEl;
            }
        }
    }

    return NULL;
}

CLayerElementBase* CLayerManager::GetElementFromID(CRoom* _pRoom, int _elementID, CLayer** _pLayerContainingElement)
{
    if (_pRoom == NULL)
    {
        return NULL;
    }

    if (_pRoom->m_LastLayerElementLookedUp != NULL && _pRoom->m_LastLayerElementLookedUp->m_id == _elementID)
    {
        if (_pLayerContainingElement != NULL)
        {
            *_pLayerContainingElement = _pRoom->m_LastLayerElementLookedUp->m_pLayer;
        }
        return _pRoom->m_LastLayerElementLookedUp;
    }

    CLayerElementBase** ppEl = _pRoom->m_LayerElementLookup.Find(_elementID);
    if (ppEl != NULL)
    {
        CLayerElementBase* pEl = *ppEl;
        if (_pLayerContainingElement != NULL)
        {
            *_pLayerContainingElement = pEl->m_pLayer;
        }
        _pRoom->m_LastLayerElementLookedUp = pEl;
        return pEl;
    }

    return NULL;
}

CLayerElementBase* CLayerManager::GetElementFromName(CLayer* _pLayer, const char* _pElementName)
{
    if (_pLayer == NULL || _pElementName == NULL)
    {
        return NULL;
    }

    for (CLayerElementBase* pEl = _pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
    {
        if (pEl->m_pName != NULL && strcasecmp(_pElementName, pEl->m_pName) == 0)
        {
            return pEl;
        }
    }

    return NULL;
}

CLayerElementBase* CLayerManager::GetElementFromID(CLayer* _pLayer, int _elementID)
{
    if (_pLayer == NULL)
    {
        return NULL;
    }

    for (CLayerElementBase* pEl = _pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
    {
        if (pEl->m_id == _elementID)
        {
            return pEl;
        }
    }

    return NULL;
}

// ============================================================================
// CLayerManager pool allocation helpers
// ============================================================================

CLayerBackgroundElement* CLayerManager::GetNewBackgroundElement()
{
    return m_BackgroundElementPool.GetFromPool();
}

CLayerInstanceElement* CLayerManager::GetNewInstanceElement()
{
    return m_InstanceElementPool.GetFromPool();
}

CLayerOldTilemapElement* CLayerManager::GetNewOldTilemapElement()
{
    return m_OldTilemapElementPool.GetFromPool();
}

CLayerSpriteElement* CLayerManager::GetNewSpriteElement()
{
    return m_SpriteElementPool.GetFromPool();
}

CLayerTilemapElement* CLayerManager::GetNewTilemapElement()
{
    return m_TilemapElementPool.GetFromPool();
}

CLayerParticleElement* CLayerManager::GetNewParticleElement()
{
    return m_ParticleElementPool.GetFromPool();
}

CLayerTileElement* CLayerManager::GetNewTileElement()
{
    return m_TileElementPool.GetFromPool();
}

// ============================================================================
// CLayerManager typed element removal helpers
// ============================================================================

void CLayerManager::RemoveBackgroundElement(CLayer* _pDestLayer, CLayerBackgroundElement* _pBackEl)
{
    if (_pBackEl->m_pBackground != NULL)
    {
        MemoryManager::Free(_pBackEl->m_pBackground);
        _pBackEl->m_pBackground = NULL;
    }
    _pDestLayer->m_elements.Remove(_pBackEl);
    m_BackgroundElementPool.ReturnToPool(_pBackEl);
}

void CLayerManager::RemoveInstanceElement(CLayer* _pDestLayer, CLayerInstanceElement* _pInstEl, bool _destroyInstance)
{
    if (_pInstEl->m_pInstance != NULL)
    {
        _pInstEl->m_pInstance->m_bOnActiveLayer = false;
        _pInstEl->m_pInstance->m_nLayerID       = -1;
    }
    if (_destroyInstance && _pInstEl->m_instanceID != -14)
    {
        DoInstanceDestroy(NULL, NULL, _pInstEl->m_instanceID, true);
    }
    _pDestLayer->m_elements.Remove(_pInstEl);
    m_InstanceElementPool.ReturnToPool(_pInstEl);
}

void CLayerManager::RemoveOldTilemapElement(CLayer* _pDestLayer, CLayerOldTilemapElement* _pTilemapEl)
{
    MemoryManager::Free(_pTilemapEl->m_pTileData);
    _pDestLayer->m_elements.Remove(_pTilemapEl);
    m_OldTilemapElementPool.ReturnToPool(_pTilemapEl);
}

void CLayerManager::RemoveSpriteElement(CLayer* _pDestLayer, CLayerSpriteElement* _pSpriteEl)
{
    _pDestLayer->m_elements.Remove(_pSpriteEl);
    m_SpriteElementPool.ReturnToPool(_pSpriteEl);
}

void CLayerManager::RemoveTilemapElement(CLayer* _pDestLayer, CLayerTilemapElement* _pTilemapEl)
{
    if (!MemoryInWad(_pTilemapEl->m_pTiles) && _pTilemapEl->m_pTiles != NULL)
    {
        MemoryManager::Free(_pTilemapEl->m_pTiles);
    }
    _pTilemapEl->m_pTiles = NULL;
    _pDestLayer->m_elements.Remove(_pTilemapEl);
    m_TilemapElementPool.ReturnToPool(_pTilemapEl);
}

void CLayerManager::RemoveParticleElement(CLayer* _pDestLayer, CLayerParticleElement* _pInstEl)
{
    _pDestLayer->m_elements.Remove(_pInstEl);
    m_ParticleElementPool.ReturnToPool(_pInstEl);
}

void CLayerManager::RemoveTileElement(CLayer* _pDestLayer, CLayerTileElement* _pTileEl)
{
    _pDestLayer->m_elements.Remove(_pTileEl);
    m_TileElementPool.ReturnToPool(_pTileEl);
}

// ============================================================================
// CLayerManager runtime data builders & cleaners
// ============================================================================

void CLayerManager::BuildElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerElementBase* _pElement)
{
    if (_pRoom == NULL || _pLayer == NULL || _pElement == NULL || _pElement->m_bRuntimeDataInitialised)
    {
        return;
    }

    switch (_pElement->m_type)
    {
    case eLayerElementType_Background:
        BuildBackgroundElementRuntimeData(_pRoom, _pLayer, (CLayerBackgroundElement*)_pElement);
        break;
    case eLayerElementType_Instance:
        BuildInstanceElementRuntimeData(_pRoom, _pLayer, (CLayerInstanceElement*)_pElement);
        break;
    case eLayerElementType_OldTilemap:
        BuildOldTilemapElementRuntimeData(_pRoom, _pLayer, (CLayerOldTilemapElement*)_pElement);
        break;
    case eLayerElementType_Sprite:
        BuildSpriteElementRuntimeData(_pRoom, _pLayer, (CLayerSpriteElement*)_pElement);
        break;
    case eLayerElementType_Tilemap:
        BuildTilemapElementRuntimeData(_pRoom, _pLayer, (CLayerTilemapElement*)_pElement);
        break;
    case eLayerElementType_ParticleSystem:
        BuildParticleElementRuntimeData(_pRoom, _pLayer, (CLayerParticleElement*)_pElement);
        break;
    case eLayerElementType_Tile:
        BuildTileElementRuntimeData(_pRoom, _pLayer, (CLayerTileElement*)_pElement);
        break;
    default:
        break;
    }
}

void CLayerManager::BuildBackgroundElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerBackgroundElement* _pBackEl)
{
    (void)_pRoom;
    (void)_pLayer;
    _pBackEl->m_bRuntimeDataInitialised = true;
}

void CLayerManager::BuildInstanceElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerInstanceElement* _pInstEl)
{
    int instID = _pInstEl->m_instanceID;
    if (instID < 0)
    {
        return;
    }

    CInstance* pInst = CInstance::ms_ID2Instance.Find((unsigned int)instID);
    if (pInst == NULL)
    {
        return;
    }

    if (pInst->m_nLayerID != -1 && pInst->m_bOnActiveLayer)
    {
        for (CLayer* pOtherLayer = _pRoom->m_Layers.m_pFirst; pOtherLayer != NULL; pOtherLayer = pOtherLayer->m_pNext)
        {
            if (pOtherLayer->m_id == pInst->m_nLayerID)
            {
                for (CLayerElementBase* pEl = pOtherLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
                {
                    if (pEl->m_type == eLayerElementType_Instance)
                    {
                        CLayerInstanceElement* pOtherInstEl = (CLayerInstanceElement*)pEl;
                        if (pOtherInstEl->m_pInstance == pInst)
                        {
                            pOtherLayer->m_elements.Remove(pOtherInstEl);
                            m_InstanceElementPool.ReturnToPool(pOtherInstEl);
                            goto found_and_removed;
                        }
                    }
                }
            }
        }
    }

found_and_removed:
    _pInstEl->m_pInstance               = pInst;
    pInst->m_nLayerID                   = _pLayer->m_id;
    pInst->m_bOnActiveLayer             = true;
    _pInstEl->m_bRuntimeDataInitialised = true;
}

void CLayerManager::BuildOldTilemapElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerOldTilemapElement* _pTilemapEl)
{
    (void)_pRoom;
    (void)_pLayer;

    int numTiles = _pTilemapEl->m_pTileData->count;
    _pTilemapEl->m_nNumTiles = numTiles;
    _pTilemapEl->m_tiles     = GetTilesFromPool(numTiles);

    if (numTiles > 0)
    {
        CTileSlab* pSlab = _pTilemapEl->m_tiles.m_pFirst;
        if (pSlab != NULL)
        {
            YYRoomTile3** pTilePtrs = (YYRoomTile3**)((uint8*)_pTilemapEl->m_pTileData + sizeof(YYRoomTiles));
            for (int i = 0; i < numTiles && pSlab != NULL; ++i)
            {
                YYRoomTile3* pSrc = pTilePtrs[i];
                int slot = i % TILE_SLAB_SIZE;
                RTile& dst = pSlab->m_Tiles[slot];

                dst.x       = (float)pSrc->x;
                dst.y       = (float)pSrc->y;
                dst.index   = pSrc->index;
                dst.xo      = pSrc->xo;
                dst.yo      = pSrc->yo;
                dst.w       = pSrc->w;
                dst.h       = pSrc->h;
                dst.depth   = (float)pSrc->depth;
                dst.id      = pSrc->id;
                dst.xscale  = pSrc->scaleX;
                dst.yscale  = pSrc->scaleY;
                unsigned int col = (unsigned int)pSrc->colour;
                dst.blend   = (int)(col & 0x00FFFFFFU);
                dst.alpha   = (float)((col >> 24) & 0xFFU) / 255.0f;
                dst.visible = true;

                ++pSlab->m_nTilesUsed;
                if (((i + 1) % TILE_SLAB_SIZE) == 0)
                {
                    pSlab = pSlab->m_pNext;
                }
            }
        }
    }

    _pTilemapEl->m_bRuntimeDataInitialised = true;
}

void CLayerManager::BuildSpriteElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerSpriteElement* _pSpriteEl)
{
    (void)_pRoom;
    (void)_pLayer;
    _pSpriteEl->m_bRuntimeDataInitialised = true;
}

void CLayerManager::BuildTilemapElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerTilemapElement* _pTilemapEl)
{
    (void)_pRoom;
    (void)_pLayer;
    _pTilemapEl->m_bRuntimeDataInitialised = true;
}

void CLayerManager::BuildParticleElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerParticleElement* _pParticleEl)
{
    (void)_pRoom;
    (void)_pLayer;
    _pParticleEl->m_bRuntimeDataInitialised = true;
}

void CLayerManager::BuildTileElementRuntimeData(CRoom* _pRoom, CLayer* _pLayer, CLayerTileElement* _pTileEl)
{
    (void)_pRoom;
    (void)_pLayer;
    _pTileEl->m_bRuntimeDataInitialised = true;
}

void CLayerManager::CleanElementRuntimeData(CLayerElementBase* _pElement)
{
    if (_pElement == NULL)
    {
        return;
    }

    switch (_pElement->m_type)
    {
    case eLayerElementType_Background:
        CleanBackgroundElementRuntimeData((CLayerBackgroundElement*)_pElement);
        break;
    case eLayerElementType_Instance:
        CleanInstanceElementRuntimeData((CLayerInstanceElement*)_pElement);
        break;
    case eLayerElementType_OldTilemap:
        CleanOldTilemapElementRuntimeData((CLayerOldTilemapElement*)_pElement);
        break;
    case eLayerElementType_Sprite:
        CleanSpriteElementRuntimeData((CLayerSpriteElement*)_pElement);
        break;
    case eLayerElementType_Tilemap:
        CleanTilemapElementRuntimeData((CLayerTilemapElement*)_pElement);
        break;
    case eLayerElementType_ParticleSystem:
        CleanParticleElementRuntimeData((CLayerParticleElement*)_pElement);
        break;
    case eLayerElementType_Tile:
        CleanTileElementRuntimeData((CLayerTileElement*)_pElement);
        break;
    default:
        break;
    }

    _pElement->m_bRuntimeDataInitialised = false;
}

void CLayerManager::CleanBackgroundElementRuntimeData(CLayerBackgroundElement* _pBackEl)
{
    (void)_pBackEl;
}

void CLayerManager::CleanInstanceElementRuntimeData(CLayerInstanceElement* _pInstEl)
{
    if (_pInstEl->m_instanceID >= 0)
    {
        CInstance* pInst = CInstance::ms_ID2Instance.Find((unsigned int)_pInstEl->m_instanceID);
        if (pInst != NULL)
        {
            pInst->m_bOnActiveLayer = false;
            pInst->m_nLayerID       = -1;
        }
    }
    _pInstEl->m_pInstance = NULL;
}

void CLayerManager::CleanOldTilemapElementRuntimeData(CLayerOldTilemapElement* _pTilemapEl)
{
    while (_pTilemapEl->m_tiles.m_pFirst != NULL)
    {
        CTileSlab* pSlab = _pTilemapEl->m_tiles.m_pFirst;
        _pTilemapEl->m_tiles.Remove(pSlab);
        m_TilePool.ReturnToPool(pSlab);
    }
}

void CLayerManager::CleanSpriteElementRuntimeData(CLayerSpriteElement* _pSpriteEl)
{
    (void)_pSpriteEl;
}

void CLayerManager::CleanTilemapElementRuntimeData(CLayerTilemapElement* _pTilemapEl)
{
    (void)_pTilemapEl;
}

void CLayerManager::CleanParticleElementRuntimeData(CLayerParticleElement* _pParticleEl)
{
    (void)_pParticleEl;
}

void CLayerManager::CleanTileElementRuntimeData(CLayerTileElement* _pTileEl)
{
    (void)_pTileEl;
}

LinkedList<CTileSlab> CLayerManager::GetTilesFromPool(int _numTiles)
{
    LinkedList<CTileSlab> list;
    list.m_DeleteType = eDelete_none;

    int numSlabs = (_numTiles + (TILE_SLAB_SIZE - 1)) / TILE_SLAB_SIZE;
    for (int i = 0; i < numSlabs; ++i)
    {
        CTileSlab* pSlab = m_TilePool.GetFromPool();
        list.AddLast(pSlab);
    }

    return list;
}

// ============================================================================
// Internal helper for GML layer argument resolution (name string or layer ID)
// ============================================================================

static inline CLayer* _GetLayerFromArg(CRoom* _pRoom, RValue* _arg, int _idx)
{
    if ((_arg[_idx].kind & MASK_KIND_RVALUE) == VALUE_STRING)
    {
        return CLayerManager::GetLayerFromName(_pRoom, YYGetString(_arg, _idx));
    }
    return CLayerManager::GetLayerFromID(_pRoom, YYGetInt32(_arg, _idx));
}

// ============================================================================
// Built-in GML layer_* core functions
// ============================================================================

void F_LayerGetId(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_get_id() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom != NULL)
    {
        const char* pName = YYGetString(arg, 0);
        CLayer* pLayer = CLayerManager::GetLayerFromName(pRoom, pName);
        if (pLayer != NULL)
        {
            Result.val = (double)pLayer->m_id;
        }
    }
}

void F_LayerGetIdAtDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom == NULL)
    {
        CreateArray(&Result, 1, -1.0);
        return;
    }

    if (argc != 1)
    {
        Error_Show("layer_get_id_at_depth() - takes a single argument", false);
        CreateArray(&Result, 1, -1.0);
        return;
    }

    int depth = YYGetInt32(arg, 0);
    int count = 0;
    for (CLayer* pLayer = pRoom->m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
    {
        if (!pLayer->m_dynamic && pLayer->m_depth == depth)
        {
            ++count;
        }
    }

    if (count == 0)
    {
        CreateArray(&Result, 1, -1.0);
        return;
    }

    Result.kind      = VALUE_ARRAY;
    Result.pRefArray = ARRAY_RefAlloc(&Result);
    Result.pRefArray->length = 1;
    Result.pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(
        sizeof(DynamicArrayOfRValue), __FILE__, __LINE__, true);
    Result.pRefArray->pArray->arr = (RValue*)MemoryManager::Alloc(
        (size_t)(sizeof(RValue) * count), __FILE__, __LINE__, true);
    Result.pRefArray->pArray->length = count;

    int idx = 0;
    for (CLayer* pLayer = pRoom->m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
    {
        if (pLayer->m_depth == depth)
        {
            RValue& entry = Result.pRefArray->pArray->arr[idx++];
            entry.kind = VALUE_REAL;
            entry.val  = (double)pLayer->m_id;
        }
    }
}

void F_LayerGetDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_get_depth() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_depth;
        return;
    }

    dbg_csol.Output("layer_get_depth() - layer not found in current room\n");
}

void F_LayerCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc < 1)
    {
        Error_Show("layer_create() - must have at least 1 argument", false);
        return;
    }

    int depth = YYGetInt32(arg, 0);
    const char* pName = NULL;
    if (argc >= 2)
    {
        pName = YYGetString(arg, 1);
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = CLayerManager::AddLayer(pRoom, depth, pName);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_id;
    }
    else
    {
        Error_Show("layer_create() - can't create layer", false);
    }
}

void F_LayerDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_destroy() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        CLayerManager::RemoveLayer(pRoom, pLayer->m_id, true);
        return;
    }

    dbg_csol.Output("layer_destroy() - layer not found in current room\n");
}

void F_LayerDestroyInstances(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_destroy_instances() - takes one argument", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom == NULL)
    {
        return;
    }

    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_destroy_instances() - can't find specified layer\n");
        return;
    }

    CLayerElementBase* pEl = pLayer->m_elements.m_pFirst;
    while (pEl != NULL)
    {
        if (pEl->m_type == eLayerElementType_Instance)
        {
            CLayerElementBase* pPrev = pEl->m_pPrev;
            CLayerManager::RemoveElement(pRoom, pEl->m_id, false, true);
            pEl = (pPrev != NULL) ? pPrev : pLayer->m_elements.m_pFirst;
        }
        else
        {
            pEl = pEl->m_pNext;
        }
    }
}

void F_LayerAddInstance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_add_instance() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        Error_Show("layer_add_instance() - could not find specified layer in current room", false);
        return;
    }

    int instID = YYGetInt32(arg, 1);
    if (pRoom == Run_Room)
    {
        CInstance* pInst = (instID >= 0) ? CInstance::ms_ID2Instance.Find((unsigned int)instID) : NULL;
        if (pInst == NULL)
        {
            Error_Show("layer_add_instance() - could not find specified instance", false);
            return;
        }

        if (pInst->m_bOnActiveLayer)
        {
            CLayerManager::RemoveInstance(pRoom, pInst);
        }
        CLayerManager::AddInstanceToLayer(pRoom, pLayer, pInst);
    }
    else
    {
        int oldLayerID = CLayerManager::GetLayerIDForInstance(pRoom, instID);
        if (oldLayerID != -1)
        {
            CLayer* pOldLayer = CLayerManager::GetLayerFromID(pRoom, oldLayerID);
            CLayerManager::RemoveStorageInstanceFromLayer(pRoom, pOldLayer, instID);
        }

        CLayerInstanceElement* pInstEl = CLayerManager::GetNewInstanceElement();
        pInstEl->m_instanceID = instID;
        CLayerManager::AddNewElement(pRoom, pLayer, pInstEl, false);
    }
}

void F_LayerRemoveInstance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_remove_instance() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        Error_Show("layer_remove_instance() - could not find specified layer in current room", false);
        return;
    }

    int instID = YYGetInt32(arg, 1);
    CInstance* pInst = (instID >= 0) ? CInstance::ms_ID2Instance.Find((unsigned int)instID) : NULL;
    if (pInst == NULL)
    {
        Error_Show("layer_remove_instance() - could not find specified instance", false);
        return;
    }

    if (pInst->m_bOnActiveLayer)
    {
        if (pInst->m_nLayerID == pLayer->m_id)
        {
            CLayerManager::RemoveInstanceFromLayer(Run_Room, pLayer, pInst);
        }
        else
        {
            dbg_csol.Output("layer_remove_instance() - instance not on specified layer\n");
        }
    }
    else
    {
        dbg_csol.Output("layer_remove_instance() - instance not on any layer\n");
    }
}

void F_LayerHasInstance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_has_instance() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_has_instance() - could not find specified layer in current room\n");
        return;
    }

    int target = YYGetInt32(arg, 1);
    if (target >= 100000)
    {
        CInstance* pInst = CInstance::ms_ID2Instance.Find((unsigned int)target);
        if (pInst == NULL)
        {
            dbg_csol.Output("layer_has_instance() - could not find specified instance\n");
            return;
        }
        if (pInst->m_bOnActiveLayer && pInst->m_nLayerID == pLayer->m_id)
        {
            Result.val = 1.0;
        }
    }
    else
    {
        for (CLayerElementBase* pEl = pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
        {
            if (pEl->m_type == eLayerElementType_Instance)
            {
                CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)pEl;
                int objIdx = pInstEl->m_pInstance->i_objectindex;
                if (objIdx == target)
                {
                    Result.val = 1.0;
                    return;
                }
                CObjectGM* pObj = g_ObjectHash->Find((unsigned int)objIdx);
                if (pObj->IsDecendentOf(target))
                {
                    Result.val = 1.0;
                    return;
                }
            }
        }
    }
}

void F_LayerSetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_set_visible() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        pLayer->m_visible = YYGetBool(arg, 1);
        return;
    }

    dbg_csol.Output("layer_set_visible() - could not find specified layer in current room\n");
}

void F_LayerGetVisible(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1)
    {
        Error_Show("layer_get_visible() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_visible;
        return;
    }

    dbg_csol.Output("layer_get_visible() - could not find specified layer in current room\n");
}

void F_LayerExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1)
    {
        Error_Show("layer_exists() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    Result.val = (pLayer != NULL) ? 1.0 : 0.0;
}

void F_LayerX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_x() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        pLayer->m_xoffset = YYGetFloat(arg, 1);
    }
}

void F_LayerY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_y() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        pLayer->m_yoffset = YYGetFloat(arg, 1);
    }
}

void F_LayerGetX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1)
    {
        Error_Show("layer_get_x() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_xoffset;
    }
}

void F_LayerGetY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1)
    {
        Error_Show("layer_get_y() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_yoffset;
    }
}

void F_LayerHspeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_hspeed() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        pLayer->m_hspeed = YYGetFloat(arg, 1);
    }
}

void F_LayerVspeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_vspeed() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        pLayer->m_vspeed = YYGetFloat(arg, 1);
    }
}

void F_LayerGetHspeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1)
    {
        Error_Show("layer_get_hspeed() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_hspeed;
    }
}

void F_LayerGetVspeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1)
    {
        Error_Show("layer_get_vspeed() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_vspeed;
    }
}

void F_LayerScriptBegin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_script_begin() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        int scriptID = YYGetInt32(arg, 1);
        pLayer->m_beginScriptID = scriptID;
        if (scriptID != 1 && CLayerManager::m_pScriptInstance == NULL)
        {
            CLayerManager::m_pScriptInstance = new CInstance(0.0f, 0.0f, 0, -1, false);
        }
    }
}

void F_LayerScriptEnd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_script_end() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        int scriptID = YYGetInt32(arg, 1);
        pLayer->m_endScriptID = scriptID;
        if (scriptID != 1 && CLayerManager::m_pScriptInstance == NULL)
        {
            CLayerManager::m_pScriptInstance = new CInstance(0.0f, 0.0f, 0, -1, false);
        }
    }
}

void F_LayerShader(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_shader() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        pLayer->m_shaderID = YYGetInt32(arg, 1);
    }
}

void F_LayerGetScriptBegin(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_get_script_begin() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_beginScriptID;
    }
}

void F_LayerGetScriptEnd(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_get_script_end() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_endScriptID;
    }
}

void F_LayerGetShader(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_get_shader() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        Result.val = (double)pLayer->m_shaderID;
    }
}

// ============================================================================
// Built-in GML layer_background_* functions
// ============================================================================

void F_LayerBackgroundGetID(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_background_get_id() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        CLayerElementBase* pEl = CLayerManager::GetElementFromName(pLayer, pLayer->m_pName);
        if (pEl != NULL && pEl->m_type == eLayerElementType_Background)
        {
            Result.val = (double)pEl->m_id;
        }
    }
}

void F_LayerBackgroundExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 2)
    {
        Error_Show("layer_background_exists() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        CLayerElementBase* pEl = CLayerManager::GetElementFromID(pLayer, YYGetInt32(arg, 1));
        if (pEl != NULL && pEl->m_type == eLayerElementType_Background)
        {
            Result.val = 1.0;
        }
    }
}

void F_LayerBackgroundCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_background_create() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_background_create() - could not find specified layer in current room");
        return;
    }

    CLayerBackgroundElement* pBackEl = CLayerManager::GetNewBackgroundElement();
    void* pBackMem = MemoryManager::Alloc(sizeof(CBackGM2), __FILE__, __LINE__, true);
    CBackGM2* pBack = (pBackMem != NULL) ? new (pBackMem) CBackGM2() : NULL;
    pBackEl->m_pBackground = pBack;

    pBack->stretch     = false;
    pBack->xscale      = 1.0f;
    pBack->yscale      = 1.0f;
    pBack->visible     = true;
    pBack->foreground  = false;
    pBack->index       = YYGetInt32(arg, 1);
    pBack->htiled      = false;
    pBack->vtiled      = false;
    pBack->blend       = -1;
    pBack->alpha       = 1.0f;
    pBack->image_index = 0.0f;
    pBack->image_speed = 1.0f;

    CLayerManager::AddNewElement(pRoom, pLayer, pBackEl, pRoom == Run_Room);
    Result.val = (double)pBackEl->m_id;
}

void F_LayerBackgroundDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_background_destroy() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerManager::RemoveElement(pRoom, YYGetInt32(arg, 0), true, false);
}

#define DEFINE_LAYER_BG_SETTER(_funcName, _gmlName, _field, _getter) \
void _funcName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg) \
{ \
    (void)selfinst; \
    (void)otherinst; \
    Result.kind = VALUE_REAL; \
    Result.val  = -1.0; \
    if (argc != 2) \
    { \
        Error_Show(_gmlName "() - wrong number of arguments", false); \
        return; \
    } \
    CRoom* pRoom = CLayerManager::GetTargetRoomObj(); \
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL); \
    if (pEl != NULL && pEl->m_type == eLayerElementType_Background) \
    { \
        CLayerBackgroundElement* pBackEl = (CLayerBackgroundElement*)pEl; \
        if (pBackEl->m_pBackground != NULL) \
        { \
            pBackEl->m_pBackground->_field = _getter(arg, 1); \
        } \
    } \
}

#define DEFINE_LAYER_BG_GETTER(_funcName, _gmlName, _defaultVal, _expr) \
void _funcName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg) \
{ \
    (void)selfinst; \
    (void)otherinst; \
    Result.kind = VALUE_REAL; \
    Result.val  = -1.0; \
    if (argc != 1) \
    { \
        Error_Show(_gmlName "() - wrong number of arguments", false); \
        return; \
    } \
    Result.val = (_defaultVal); \
    CRoom* pRoom = CLayerManager::GetTargetRoomObj(); \
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL); \
    if (pEl != NULL && pEl->m_type == eLayerElementType_Background) \
    { \
        CLayerBackgroundElement* pBackEl = (CLayerBackgroundElement*)pEl; \
        CBackGM2* pBack = pBackEl->m_pBackground; \
        if (pBack != NULL) \
        { \
            Result.val = (double)(_expr); \
        } \
    } \
}

DEFINE_LAYER_BG_SETTER(F_LayerBackgroundVisible, "layer_background_visible", visible,     YYGetBool)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundHtiled,  "layer_background_htiled",  htiled,      YYGetBool)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundVtiled,  "layer_background_vtiled",  vtiled,      YYGetBool)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundStretch, "layer_background_stretch", stretch,     YYGetBool)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundXscale,  "layer_background_xscale",  xscale,      YYGetFloat)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundYscale,  "layer_background_yscale",  yscale,      YYGetFloat)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundBlend,   "layer_background_blend",   blend,       YYGetInt32)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundAlpha,   "layer_background_alpha",   alpha,       YYGetFloat)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundIndex,   "layer_background_index",   image_index, YYGetFloat)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundSpeed,   "layer_background_speed",   image_speed, YYGetFloat)
DEFINE_LAYER_BG_SETTER(F_LayerBackgroundSprite,  "layer_background_sprite",  index,       YYGetInt32)

DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetVisible, "layer_background_get_visible",  1.0, pBack->visible)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetSprite,  "layer_background_get_sprite",  -1.0, pBack->index)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetHtiled,  "layer_background_get_htiled",   0.0, pBack->htiled)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetVtiled,  "layer_background_get_vtiled",   0.0, pBack->vtiled)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetStretch, "layer_background_get_stretch",  0.0, pBack->stretch)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetXscale,  "layer_background_get_xscale",   1.0, pBack->xscale)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetYscale,  "layer_background_get_yscale",   1.0, pBack->yscale)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetBlend,   "layer_background_get_blend",    0.0, pBack->blend)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetAlpha,   "layer_background_get_alpha",    0.0, pBack->alpha)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetIndex,   "layer_background_get_index",   -1.0, pBack->image_index)
DEFINE_LAYER_BG_GETTER(F_LayerBackgroundGetSpeed,   "layer_background_get_speed",    0.0, pBack->image_speed)

#undef DEFINE_LAYER_BG_SETTER
#undef DEFINE_LAYER_BG_GETTER

// ============================================================================
// Built-in GML layer_sprite_* functions
// ============================================================================

void F_LayerSpriteGetID(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_sprite_get_id() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        CLayerElementBase* pEl = CLayerManager::GetElementFromName(pLayer, YYGetString(arg, 1));
        if (pEl != NULL && pEl->m_type == eLayerElementType_Sprite)
        {
            Result.val = (double)pEl->m_id;
        }
    }
}

void F_LayerSpriteExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 2)
    {
        Error_Show("layer_sprite_exists() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer != NULL)
    {
        CLayerElementBase* pEl = CLayerManager::GetElementFromID(pLayer, YYGetInt32(arg, 1));
        if (pEl != NULL && pEl->m_type == eLayerElementType_Sprite)
        {
            Result.val = 1.0;
        }
    }
}

void F_LayerSpriteCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 4)
    {
        Error_Show("layer_sprite_create() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_sprite_create() - could not find specified layer in current room\n");
        return;
    }

    CLayerSpriteElement* pSpriteEl = CLayerManager::GetNewSpriteElement();
    pSpriteEl->m_spriteIndex = YYGetInt32(arg, 3);
    pSpriteEl->m_x           = YYGetFloat(arg, 1);
    pSpriteEl->m_y           = YYGetFloat(arg, 2);

    CLayerManager::AddNewElement(pRoom, pLayer, pSpriteEl, pRoom == Run_Room);
    Result.val = (double)pSpriteEl->m_id;
}

void F_LayerSpriteDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_sprite_destroy() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerManager::RemoveElement(pRoom, YYGetInt32(arg, 0), true, false);
}

#define DEFINE_LAYER_SPRITE_SETTER(_funcName, _gmlName, _field, _expr) \
void _funcName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg) \
{ \
    (void)selfinst; \
    (void)otherinst; \
    Result.kind = VALUE_REAL; \
    Result.val  = -1.0; \
    if (argc != 2) \
    { \
        Error_Show(_gmlName "() - wrong number of arguments", false); \
        return; \
    } \
    CRoom* pRoom = CLayerManager::GetTargetRoomObj(); \
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL); \
    if (pEl != NULL && pEl->m_type == eLayerElementType_Sprite) \
    { \
        CLayerSpriteElement* pSprEl = (CLayerSpriteElement*)pEl; \
        pSprEl->_field = (_expr); \
    } \
}

#define DEFINE_LAYER_SPRITE_GETTER(_funcName, _gmlName, _defaultVal, _expr) \
void _funcName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg) \
{ \
    (void)selfinst; \
    (void)otherinst; \
    Result.kind = VALUE_REAL; \
    Result.val  = -1.0; \
    if (argc != 1) \
    { \
        Error_Show(_gmlName "() - wrong number of arguments", false); \
        return; \
    } \
    Result.val = (_defaultVal); \
    CRoom* pRoom = CLayerManager::GetTargetRoomObj(); \
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL); \
    if (pEl != NULL && pEl->m_type == eLayerElementType_Sprite) \
    { \
        CLayerSpriteElement* pSprEl = (CLayerSpriteElement*)pEl; \
        Result.val = (double)(_expr); \
    } \
}

DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteChange, "layer_sprite_change", m_spriteIndex, YYGetInt32(arg, 1))
DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteIndex,  "layer_sprite_index",  m_imageIndex,  YYGetFloat(arg, 1))
DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteSpeed,  "layer_sprite_speed",  m_imageSpeed,  YYGetFloat(arg, 1))
DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteXScale, "layer_sprite_xscale", m_imageScaleX, YYGetFloat(arg, 1))
DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteYScale, "layer_sprite_yscale", m_imageScaleY, YYGetFloat(arg, 1))
DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteAngle,  "layer_sprite_angle",  m_imageAngle,  YYGetFloat(arg, 1))
DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteBlend,  "layer_sprite_blend",  m_imageBlend,  (unsigned int)YYGetInt32(arg, 1))
DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteAlpha,  "layer_sprite_alpha",  m_imageAlpha,  YYGetFloat(arg, 1))
DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteX,      "layer_sprite_x",      m_x,           YYGetFloat(arg, 1))
DEFINE_LAYER_SPRITE_SETTER(F_LayerSpriteY,      "layer_sprite_y",      m_y,           YYGetFloat(arg, 1))

DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetSprite, "layer_sprite_get_sprite", -1.0, pSprEl->m_spriteIndex)
DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetIndex,  "layer_sprite_get_index",  -1.0, pSprEl->m_imageIndex)
DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetSpeed,  "layer_sprite_get_speed",   0.0, pSprEl->m_imageSpeed)
DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetXScale, "layer_sprite_get_xscale",  1.0, pSprEl->m_imageScaleX)
DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetYScale, "layer_sprite_get_yscale",  1.0, pSprEl->m_imageScaleY)
DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetAngle,  "layer_sprite_get_angle",   0.0, pSprEl->m_imageAngle)
DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetBlend,  "layer_sprite_get_blend",   0.0, pSprEl->m_imageBlend)
DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetAlpha,  "layer_sprite_get_alpha",   0.0, pSprEl->m_imageAlpha)
DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetX,      "layer_sprite_get_x",       0.0, pSprEl->m_x)
DEFINE_LAYER_SPRITE_GETTER(F_LayerSpriteGetY,      "layer_sprite_get_y",       0.0, pSprEl->m_y)

#undef DEFINE_LAYER_SPRITE_SETTER
#undef DEFINE_LAYER_SPRITE_GETTER

// ============================================================================
// Built-in GML instance_activate_layer / instance_deactivate_layer
// ============================================================================

void F_LayerActivate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1)
    {
        Error_Show("instance_activate_layer() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        return;
    }

    CLayerElementBase* pCurr = pLayer->m_elements.m_pLast;
    while (pCurr != NULL)
    {
        CLayerElementBase* pEl = pCurr;
        pCurr = pCurr->m_pPrev;

        if (pEl->m_type == eLayerElementType_Instance)
        {
            CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)pEl;
            if (pInstEl->m_pInstance != NULL)
            {
                if (!pInstEl->m_pInstance->i_deactivated)
                {
                    return;
                }
                pInstEl->m_pInstance->SetDeactivated(false);
                g_InstanceActivateDeactive.Add(pInstEl->m_pInstance);
            }
        }
    }
}

void F_LayerDeactivate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1)
    {
        Error_Show("instance_deactivate_layer() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        return;
    }

    CLayerElementBase* pCurr = pLayer->m_elements.m_pFirst;
    while (pCurr != NULL)
    {
        CLayerElementBase* pNext = pCurr->m_pNext;
        if (pCurr->m_type == eLayerElementType_Instance)
        {
            CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)pCurr;
            if (pInstEl->m_pInstance->i_deactivated)
            {
                return;
            }
            pInstEl->m_pInstance->SetDeactivated(true);
            g_InstanceActivateDeactive.Add(pInstEl->m_pInstance);
        }
        pCurr = pNext;
    }
}

// ============================================================================
// Built-in GML layer_tilemap_* & tilemap_* functions
// ============================================================================

void F_LayerTilemapGetID(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_tilemap_get_id() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_tilemap_get_id() - specified tilemap not found\n");
        return;
    }

    CLayerElementBase* pEl = CLayerManager::GetElementFromName(pLayer, pLayer->m_pName);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        Result.val = (double)pEl->m_id;
    }
}

void F_LayerTilemapExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 2)
    {
        Error_Show("layer_tilemap_exists() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_tilemap_exists() - specified tilemap not found\n");
        return;
    }

    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pLayer, YYGetInt32(arg, 1));
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        Result.val = 1.0;
    }
}

void F_LayerTilemapCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 6)
    {
        Error_Show("layer_tilemap_create() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_tilemap_create() - could not find specified layer in current room\n");
        return;
    }

    CLayerTilemapElement* pTilemapEl = CLayerManager::GetNewTilemapElement();
    pTilemapEl->m_backgroundIndex = YYGetInt32(arg, 3);
    pTilemapEl->m_x               = YYGetFloat(arg, 1);
    pTilemapEl->m_y               = YYGetFloat(arg, 2);
    pTilemapEl->m_mapWidth        = YYGetInt32(arg, 4);
    pTilemapEl->m_mapHeight       = YYGetInt32(arg, 5);

    size_t byteSize = (size_t)(4 * pTilemapEl->m_mapWidth * pTilemapEl->m_mapHeight);
    unsigned int* pTiles = (unsigned int*)MemoryManager::Alloc(byteSize, __FILE__, __LINE__, true);
    pTilemapEl->m_pTiles = pTiles;
    memset(pTiles, 0, byteSize);

    CLayerManager::AddNewElement(pRoom, pLayer, pTilemapEl, pRoom == Run_Room);
    Result.val = (double)pTilemapEl->m_id;
}

void F_LayerTilemapDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_tilemap_destroy() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerManager::RemoveElement(pRoom, YYGetInt32(arg, 0), true, false);
}

void F_TilemapTileset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("tilemap_tileset() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        pTilemapEl->m_backgroundIndex = YYGetInt32(arg, 1);
    }
}

void F_TilemapX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("tilemap_x() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        pTilemapEl->m_x = YYGetFloat(arg, 1);
    }
}

void F_TilemapY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("tilemap_y() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        pTilemapEl->m_y = YYGetFloat(arg, 1);
    }
}

void F_TilemapSet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_BOOL;
    Result.val  = 0.0;

    if (argc != 4)
    {
        Error_Show("tilemap_set() - wrong number of arguments\n", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl == NULL || pEl->m_type != eLayerElementType_Tilemap)
    {
        dbg_csol.Output("tilemap_set() - couldn't find specified tilemap\n");
        return;
    }

    CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
    if (pTilemapEl->m_pTiles == NULL)
    {
        dbg_csol.Output("tilemap_set() - tilemap is 0 by 0, not setting anything\n");
        return;
    }

    int cellX = YYGetInt32(arg, 2);
    int cellY = YYGetInt32(arg, 3);
    if (cellX >= 0 && cellX < pTilemapEl->m_mapWidth && cellY >= 0 && cellY < pTilemapEl->m_mapHeight)
    {
        CBackground* pBack = Background_Data(pTilemapEl->m_backgroundIndex);
        unsigned int globalMask  = CLayerManager::m_TiledataMask;
        unsigned int elementMask = pTilemapEl->m_tiledataMask;
        unsigned int tiledata    = (unsigned int)YYGetInt32(arg, 1);

        if (pBack != NULL && (int)(tiledata & elementMask & globalMask & TileIndex_ShiftedMask) >= pBack->GetTileCount())
        {
            dbg_csol.Output("tilemap_set() - tile index outside tile set size\n");
        }
        else
        {
            Result.val = 1.0;
            pTilemapEl->m_pTiles[cellX + cellY * pTilemapEl->m_mapWidth] = tiledata;
        }
    }
}

void F_TilemapSetAtPixel(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_BOOL;
    Result.val  = 0.0;

    if (argc != 4)
    {
        Error_Show("tilemap_set_at_pixel() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = NULL;
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), &pLayer);
    if (pEl == NULL || pEl->m_type != eLayerElementType_Tilemap || pLayer == NULL)
    {
        dbg_csol.Output("tilemap_set_at_pixel() - couldn't find specified tilemap\n");
        return;
    }

    CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
    if (pTilemapEl->m_pTiles == NULL)
    {
        Error_Show("tilemap_set_at_pixel() - tilemap element corrupted\n", false);
        return;
    }

    CBackground* pBack = Background_Data(pTilemapEl->m_backgroundIndex);
    if (pBack == NULL)
    {
        Error_Show("tilemap_set_at_pixel() - could not find tileset for this map\n", false);
        return;
    }

    unsigned int globalMask  = CLayerManager::m_TiledataMask;
    unsigned int elementMask = pTilemapEl->m_tiledataMask;
    int tileW = pBack->GetTileWidth();
    int tileH = pBack->GetTileHeight();

    float originX = pTilemapEl->m_x + pLayer->m_xoffset;
    float originY = pTilemapEl->m_y + pLayer->m_yoffset;
    float px      = YYGetFloat(arg, 2);
    float py      = YYGetFloat(arg, 3);
    float relX    = px - originX;
    float relY    = py - originY;

    if (relX >= 0.0f && relY >= 0.0f &&
        relX < (float)(tileW * pTilemapEl->m_mapWidth) &&
        relY < (float)(tileH * pTilemapEl->m_mapHeight))
    {
        int cellX = (int)floorf(relX * (1.0f / (float)tileW));
        int cellY = (int)floorf(relY * (1.0f / (float)tileH));
        if (cellX > pTilemapEl->m_mapWidth)
        {
            cellX = pTilemapEl->m_mapWidth;
        }
        if (cellY > pTilemapEl->m_mapHeight)
        {
            cellY = pTilemapEl->m_mapHeight;
        }

        unsigned int tiledata = (unsigned int)YYGetInt32(arg, 1);
        if ((int)(tiledata & elementMask & globalMask & TileIndex_ShiftedMask) >= pBack->GetTileCount())
        {
            dbg_csol.Output("tilemap_set_at_pixel() - tile index outside tile set count\n");
        }
        else
        {
            if (cellX < 0)
            {
                cellX = 0;
            }
            if (cellY < 0)
            {
                cellY = 0;
            }
            Result.val = 1.0;
            pTilemapEl->m_pTiles[cellX + cellY * pTilemapEl->m_mapWidth] = tiledata;
        }
    }
}

void F_TilemapGetTileset(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("tilemap_get_tileset() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        Result.val = (double)pTilemapEl->m_backgroundIndex;
    }
}

void F_TilemapGetTileWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("tilemap_get_tile_width() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        CBackground* pBack = Background_Data(pTilemapEl->m_backgroundIndex);
        if (pBack != NULL)
        {
            Result.val = (double)pBack->GetTileWidth();
        }
        else
        {
            Error_Show("tilemap_get_tile_width() - could not find tileset for this map", false);
        }
    }
}

void F_TilemapGetTileHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("tilemap_get_tile_height() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        CBackground* pBack = Background_Data(pTilemapEl->m_backgroundIndex);
        if (pBack != NULL)
        {
            Result.val = (double)pBack->GetTileHeight();
        }
        else
        {
            Error_Show("tilemap_get_tile_height() - could not find tileset for this map", false);
        }
    }
}

void F_TilemapGetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("tilemap_get_width() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        Result.val = (double)pTilemapEl->m_mapWidth;
    }
}

void F_TilemapGetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("tilemap_get_height() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        Result.val = (double)pTilemapEl->m_mapHeight;
    }
}

void F_TilemapSetWidth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("tilemap_set_width() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        pTilemapEl->Resize(YYGetInt32(arg, 1), pTilemapEl->m_mapHeight);
    }
}

void F_TilemapSetHeight(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("tilemap_set_height() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        pTilemapEl->Resize(pTilemapEl->m_mapWidth, YYGetInt32(arg, 1));
    }
}

void F_TilemapGetX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("tilemap_get_x() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        Result.val = (double)pTilemapEl->m_x;
    }
}

void F_TilemapGetY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("tilemap_get_y() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        Result.val = (double)pTilemapEl->m_y;
    }
}

void F_TilemapGet(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show("tilemap_get() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl == NULL || pEl->m_type != eLayerElementType_Tilemap)
    {
        dbg_csol.Output("tilemap_get() - couldn't find specified tilemap\n");
        return;
    }

    CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
    if (pTilemapEl->m_pTiles == NULL)
    {
        Error_Show("tilemap_get() - tilemap element corrupted", false);
        return;
    }

    int cellX = YYGetInt32(arg, 1);
    int cellY = YYGetInt32(arg, 2);
    if (cellX >= 0 && cellX < pTilemapEl->m_mapWidth && cellY >= 0 && cellY < pTilemapEl->m_mapHeight)
    {
        Result.val = (double)pTilemapEl->m_pTiles[cellX + cellY * pTilemapEl->m_mapWidth];
    }
}

void F_TilemapGetAtPixel(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show("tilemap_get_at_pixel() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = NULL;
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), &pLayer);
    if (pEl == NULL || pEl->m_type != eLayerElementType_Tilemap || pLayer == NULL)
    {
        dbg_csol.Output("tilemap_get_at_pixel() - couldn't find specified tilemap\n");
        return;
    }

    CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
    if (pTilemapEl->m_pTiles == NULL)
    {
        Error_Show("tilemap_get_at_pixel() - tilemap element corrupted", false);
        return;
    }

    CBackground* pBack = Background_Data(pTilemapEl->m_backgroundIndex);
    if (pBack == NULL)
    {
        Error_Show("tilemap_get_at_pixel() - could not find tileset for this map", false);
        return;
    }

    int tileW = pBack->GetTileWidth();
    int tileH = pBack->GetTileHeight();
    float originX = pTilemapEl->m_x + pLayer->m_xoffset;
    float originY = pTilemapEl->m_y + pLayer->m_yoffset;
    float px      = YYGetFloat(arg, 1);
    float py      = YYGetFloat(arg, 2);
    float relX    = px - originX;
    float relY    = py - originY;

    if (relX >= 0.0f && relY >= 0.0f &&
        relX < (float)(tileW * pTilemapEl->m_mapWidth) &&
        relY < (float)(tileH * pTilemapEl->m_mapHeight))
    {
        int cellX = (int)floorf(relX * (1.0f / (float)tileW));
        int cellY = (int)floorf(relY * (1.0f / (float)tileH));
        if (cellX > pTilemapEl->m_mapWidth)
        {
            cellX = pTilemapEl->m_mapWidth;
        }
        if (cellX < 0)
        {
            cellX = 0;
        }
        if (cellY > pTilemapEl->m_mapHeight)
        {
            cellY = pTilemapEl->m_mapHeight;
        }
        if (cellY < 0)
        {
            cellY = 0;
        }
        Result.val = (double)pTilemapEl->m_pTiles[cellX + cellY * pTilemapEl->m_mapWidth];
    }
}

void F_TilemapGetCellXAtPixel(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show("tilemap_get_cell_x_at_pixel() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = NULL;
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), &pLayer);
    if (pEl == NULL || pEl->m_type != eLayerElementType_Tilemap || pLayer == NULL)
    {
        dbg_csol.Output("tilemap_get_cell_x_at_pixel() - couldn't find specified tilemap\n");
        return;
    }

    CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
    if (pTilemapEl->m_pTiles == NULL)
    {
        Error_Show("tilemap_get_cell_x_at_pixel() - tilemap element corrupted", false);
        return;
    }

    CBackground* pBack = Background_Data(pTilemapEl->m_backgroundIndex);
    if (pBack == NULL)
    {
        Error_Show("tilemap_get_cell_x_at_pixel() - could not find tileset for this map", false);
        return;
    }

    int tileW = pBack->GetTileWidth();
    int tileH = pBack->GetTileHeight();
    float originX = pTilemapEl->m_x + pLayer->m_xoffset;
    float originY = pTilemapEl->m_y + pLayer->m_yoffset;
    float px      = YYGetFloat(arg, 1);
    float py      = YYGetFloat(arg, 2);
    float relX    = px - originX;
    float relY    = py - originY;

    if (relX >= 0.0f && relY >= 0.0f &&
        relX < (float)(tileW * pTilemapEl->m_mapWidth) &&
        relY < (float)(tileH * pTilemapEl->m_mapHeight))
    {
        Result.val = (double)(int)floorf(relX * (1.0f / (float)tileW));
    }
}

void F_TilemapGetCellYAtPixel(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show("tilemap_get_cell_y_at_pixel() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = NULL;
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), &pLayer);
    if (pEl == NULL || pEl->m_type != eLayerElementType_Tilemap || pLayer == NULL)
    {
        dbg_csol.Output("tilemap_get_cell_y_at_pixel() - couldn't find specified tilemap\n");
        return;
    }

    CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
    if (pTilemapEl->m_pTiles == NULL)
    {
        Error_Show("tilemap_get_cell_y_at_pixel() - tilemap element corrupted", false);
        return;
    }

    CBackground* pBack = Background_Data(pTilemapEl->m_backgroundIndex);
    if (pBack == NULL)
    {
        Error_Show("tilemap_get_cell_y_at_pixel() - could not find tileset for this map", false);
        return;
    }

    int tileW = pBack->GetTileWidth();
    int tileH = pBack->GetTileHeight();
    float originX = pTilemapEl->m_x + pLayer->m_xoffset;
    float originY = pTilemapEl->m_y + pLayer->m_yoffset;
    float px      = YYGetFloat(arg, 1);
    float py      = YYGetFloat(arg, 2);
    float relX    = px - originX;
    float relY    = py - originY;

    if (relX >= 0.0f && relY >= 0.0f &&
        relX < (float)(tileW * pTilemapEl->m_mapWidth) &&
        relY < (float)(tileH * pTilemapEl->m_mapHeight))
    {
        Result.val = (double)(int)floorf(relY * (1.0f / (float)tileH));
    }
}

void F_TilemapClear(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("tilemap_clear() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = NULL;
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), &pLayer);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap && pLayer != NULL)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        if (pTilemapEl->m_pTiles != NULL)
        {
            unsigned int tiledata = (unsigned int)YYGetInt32(arg, 1);
            int idx = 0;
            for (int y = 0; y < pTilemapEl->m_mapHeight; ++y)
            {
                for (int x = 0; x < pTilemapEl->m_mapWidth; ++x)
                {
                    pTilemapEl->m_pTiles[idx++] = tiledata;
                }
            }
        }
        else
        {
            Error_Show("tilemap_clear() - tilemap element corrupted", false);
        }
    }
}

void F_DrawTilemap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 3)
    {
        Error_Show("draw_tilemap() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl == NULL || pEl->m_type != eLayerElementType_Tilemap)
    {
        dbg_csol.Output("draw_tilemap() - couldn't find specified tilemap\n");
        return;
    }

    CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
    if (pTilemapEl->m_pTiles == NULL)
    {
        Error_Show("draw_tilemap() - tilemap element corrupted", false);
        return;
    }

    float xpos = YYGetFloat(arg, 1);
    float ypos = YYGetFloat(arg, 2);
    DrawLayerTilemapElement(&g_roomExtents, NULL, pTilemapEl, xpos, ypos, selfinst->i_depth);
}

void F_DrawTile(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 5)
    {
        Error_Show("draw_tile() - wrong number of arguments", false);
        return;
    }

    CBackground* pBack = Background_Data(YYGetInt32(arg, 0));
    if (pBack == NULL)
    {
        dbg_csol.Output("draw_tile() - couldn't find specified tilemap\n");
        return;
    }

    unsigned int tiledata = (unsigned int)YYGetInt32(arg, 1);
    if ((int)(tiledata & TileIndex_ShiftedMask) >= pBack->GetTileCount())
    {
        dbg_csol.Output("draw_tile() - tile index outside tile set count\n");
        return;
    }

    int   frame = YYGetInt32(arg, 2);
    float xpos  = YYGetFloat(arg, 3);
    float ypos  = YYGetFloat(arg, 4);
    DrawTile(&g_roomExtents, pBack, tiledata, frame, xpos, ypos, selfinst->i_depth);
}

void F_TilemapSetGlobalMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        CLayerManager::m_TiledataMask = YYGetUint32(arg, 0);
    }
    else
    {
        Error_Show("tilemap_set_global_mask() - wrong number of arguments", false);
    }
}

void F_TilemapGetGlobalMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)CLayerManager::m_TiledataMask;
}

void F_TilemapSetMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("tilemap_set_mask() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        pTilemapEl->m_tiledataMask = YYGetUint32(arg, 1);
    }
    else
    {
        dbg_csol.Output("tilemap_set_mask() - couldn't find specified tilemap\n");
    }
}

void F_TilemapGetMask(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("tilemap_get_mask() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        Result.val = (double)pTilemapEl->m_tiledataMask;
    }
    else
    {
        dbg_csol.Output("tilemap_set_mask() - couldn't find specified tilemap\n");
    }
}

void F_TilemapGetFrame(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("tilemap_get_frame() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tilemap)
    {
        CLayerTilemapElement* pTilemapEl = (CLayerTilemapElement*)pEl;
        Result.val = (double)pTilemapEl->m_frame;
    }
    else
    {
        dbg_csol.Output("tilemap_get_frame() - couldn't find specified tilemap\n");
    }
}

// ============================================================================
// Built-in GML tile_* bit-manipulation functions
// ============================================================================

void F_TileSetEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        Result.val = (double)(YYGetInt32(arg, 0) & ~TileIndex_Mask);
    }
    else
    {
        Error_Show("tile_set_empty() - wrong number of arguments", false);
    }
}

void F_TileSetIndex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        int tiledata = YYGetInt32(arg, 0);
        int index    = YYGetInt32(arg, 1);
        Result.val   = (double)((tiledata & ~TileIndex_Mask) | index);
    }
    else
    {
        Error_Show("tile_set_index() - wrong number of arguments", false);
    }
}

void F_TileSetFlip(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        float flag     = YYGetFloat(arg, 1);
        int   tiledata = YYGetInt32(arg, 0);
        tiledata = (flag > 0.5f) ? (tiledata | TileFlip_Mask) : (tiledata & ~TileFlip_Mask);
        Result.val = (double)tiledata;
    }
    else
    {
        Error_Show("tile_set_flip() - wrong number of arguments", false);
    }
}

void F_TileSetMirror(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        float flag     = YYGetFloat(arg, 1);
        int   tiledata = YYGetInt32(arg, 0);
        tiledata = (flag > 0.5f) ? (tiledata | TileMirror_Mask) : (tiledata & ~TileMirror_Mask);
        Result.val = (double)tiledata;
    }
    else
    {
        Error_Show("tile_set_mirror() - wrong number of arguments", false);
    }
}

void F_TileSetRotate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 2)
    {
        float flag     = YYGetFloat(arg, 1);
        int   tiledata = YYGetInt32(arg, 0);
        tiledata = (flag > 0.5f) ? (tiledata | TileRotate_Mask) : (tiledata & ~TileRotate_Mask);
        Result.val = (double)tiledata;
    }
    else
    {
        Error_Show("tile_set_rotate() - wrong number of arguments", false);
    }
}

void F_TilemapTileGetEmpty(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        Result.val = ((YYGetInt32(arg, 0) & TileIndex_Mask) == 0) ? 1.0 : 0.0;
    }
    else
    {
        Error_Show("tilemap_tile_get_empty() - wrong number of arguments", false);
    }
}

void F_TilemapTileGetIndex(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        Result.val = (double)(YYGetInt32(arg, 0) & TileIndex_Mask);
    }
    else
    {
        Error_Show("tilemap_tile_get_index() - wrong number of arguments", false);
    }
}

void F_TilemapTileGetFlip(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        Result.val = ((YYGetInt32(arg, 0) & TileFlip_Mask) != 0) ? 1.0 : 0.0;
    }
    else
    {
        Error_Show("tilemap_tile_get_flip() - wrong number of arguments", false);
    }
}

void F_TilemapTileGetMirror(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        Result.val = ((YYGetInt32(arg, 0) & TileMirror_Mask) != 0) ? 1.0 : 0.0;
    }
    else
    {
        Error_Show("tilemap_tile_get_mirror() - wrong number of arguments", false);
    }
}

void F_TilemapTileGetRotate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc == 1)
    {
        Result.val = ((YYGetInt32(arg, 0) & TileRotate_Mask) != 0) ? 1.0 : 0.0;
    }
    else
    {
        Error_Show("tilemap_tile_get_rotate() - wrong number of arguments", false);
    }
}

// ============================================================================
// Built-in GML target room, reflection, depth, and element movement functions
// ============================================================================

void F_LayerSetTargetRoom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    CLayerManager::m_nTargetRoom = YYGetInt32(arg, 0);
}

void F_LayerGetTargetRoom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)CLayerManager::m_nTargetRoom;
}

void F_LayerResetTargetRoom(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    CLayerManager::m_nTargetRoom = -1;
}

void F_LayerGetAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 0)
    {
        Error_Show("layer_get_all() - doesn't take any arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom == NULL)
    {
        return;
    }

    int count = 0;
    for (CLayer* pLayer = pRoom->m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
    {
        if (!pLayer->m_dynamic)
        {
            ++count;
        }
    }

    Result.kind      = VALUE_ARRAY;
    Result.pRefArray = ARRAY_RefAlloc(&Result);
    Result.pRefArray->length = 1;
    Result.pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(
        sizeof(DynamicArrayOfRValue), __FILE__, __LINE__, true);
    Result.pRefArray->pArray->arr = (RValue*)MemoryManager::Alloc(
        (size_t)(sizeof(RValue) * count), __FILE__, __LINE__, true);
    Result.pRefArray->pArray->length = count;

    int idx = 0;
    for (CLayer* pLayer = pRoom->m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
    {
        if (!pLayer->m_dynamic)
        {
            RValue& entry = Result.pRefArray->pArray->arr[idx++];
            entry.kind = VALUE_REAL;
            entry.val  = (double)pLayer->m_id;
        }
    }
}

void F_LayerGetAllElements(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_get_all_elements() - takes one argument", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom == NULL)
    {
        return;
    }

    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_get_all_elements() - can't find specified layer\n");
        return;
    }

    int count = pLayer->m_elements.m_Count;
    Result.kind      = VALUE_ARRAY;
    Result.pRefArray = ARRAY_RefAlloc(&Result);
    Result.pRefArray->length = 1;
    Result.pRefArray->pArray = (DynamicArrayOfRValue*)MemoryManager::Alloc(
        sizeof(DynamicArrayOfRValue), __FILE__, __LINE__, true);
    Result.pRefArray->pArray->arr = (RValue*)MemoryManager::Alloc(
        (size_t)(sizeof(RValue) * count), __FILE__, __LINE__, true);
    Result.pRefArray->pArray->length = count;

    CLayerElementBase* pEl = pLayer->m_elements.m_pFirst;
    for (int idx = 0; pEl != NULL && idx < count; ++idx, pEl = pEl->m_pNext)
    {
        RValue& entry = Result.pRefArray->pArray->arr[idx];
        entry.kind = VALUE_REAL;
        entry.val  = (double)pEl->m_id;
    }
}

void F_LayerGetName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_get_name() - takes a layer name or ID", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom == NULL)
    {
        return;
    }

    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_get_all_elements() - can't find specified layer\n");
        return;
    }

    YYCreateString(&Result, (pLayer->m_pName != NULL) ? pLayer->m_pName : "");
}

void F_LayerDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_depth() - wrong number of parameters", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom == NULL)
    {
        return;
    }

    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_depth() - can't find specified layer\n");
        return;
    }

    int newDepth = YYGetInt32(arg, 1);
    if (pLayer->m_depth != newDepth)
    {
        CLayerManager::ChangeLayerDepth(pRoom, pLayer, newDepth, false);

        float fDepth = (float)newDepth;
        for (CLayerElementBase* pEl = pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
        {
            if (pEl->m_type == eLayerElementType_Instance)
            {
                CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)pEl;
                if (pInstEl->m_pInstance != NULL)
                {
                    pInstEl->m_pInstance->i_depth = fDepth;
                    g_InstanceChangeDepth.AddDupCheck(pInstEl->m_pInstance);
                }
            }
        }
    }
}

void F_LayerGetElementLayer(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_get_element_layer() - takes a single parameter", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom == NULL)
    {
        dbg_csol.Output("layer_get_element_layer() - room is invalid\n");
        return;
    }

    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl == NULL)
    {
        dbg_csol.Output("layer_get_element_layer() - can't find specified element\n");
        return;
    }

    if (pEl->m_pLayer != NULL)
    {
        Result.val = (double)pEl->m_pLayer->m_id;
    }
    else
    {
        dbg_csol.Output("layer_get_element_layer() - element is not on a valid layer\n");
    }
}

void F_LayerGetElementType(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_get_element_type() - takes a single parameter", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom == NULL)
    {
        dbg_csol.Output("layer_get_element_type() - room is invalid\n");
        return;
    }

    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL)
    {
        Result.val = (double)pEl->m_type;
    }
    else
    {
        dbg_csol.Output("layer_get_element_type() - can't find specified element\n");
    }
}

void F_LayerElementMove(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 2)
    {
        Error_Show("layer_element_move() - takes two parameters", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (pRoom == NULL)
    {
        dbg_csol.Output("layer_element_move() - room is invalid\n");
        return;
    }

    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl == NULL)
    {
        dbg_csol.Output("layer_element_move() - can't find specified element\n");
        return;
    }

    CLayer* pTargetLayer = CLayerManager::GetLayerFromID(pRoom, YYGetInt32(arg, 1));
    if (pTargetLayer == NULL)
    {
        dbg_csol.Output("layer_element_move() - can't find target layer\n");
        return;
    }

    CLayerManager::MoveElement(pRoom, pEl, pTargetLayer);
}

void F_LayerForceDrawDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result;
    (void)selfinst;
    (void)otherinst;

    if (argc == 2)
    {
        CLayerManager::m_ForceDepth  = YYGetBool(arg, 0);
        CLayerManager::m_ForcedDepth = YYGetInt32(arg, 1);
    }
    else
    {
        Error_Show("layer_force_draw_depth() - takes two parameters", false);
    }
}

void F_LayerIsDrawDepthForced(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = CLayerManager::m_ForceDepth ? 1.0 : 0.0;
}

void F_LayerGetForcedDepth(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    Result.kind = VALUE_REAL;
    Result.val  = (double)CLayerManager::m_ForcedDepth;
}

// ============================================================================
// Built-in GML layer_tile_* & layer_instance_get_instance functions
// ============================================================================

void F_LayerTileExists(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = 0.0;

    if (argc != 1 && argc != 2)
    {
        Error_Show("layer_tile_exists() - takes one or two parameters", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    if (argc == 2)
    {
        CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
        if (pLayer != NULL)
        {
            CLayerElementBase* pEl = CLayerManager::GetElementFromID(pLayer, YYGetInt32(arg, 1));
            if (pEl != NULL && pEl->m_type == eLayerElementType_Tile)
            {
                Result.val = 1.0;
            }
        }
    }
    else
    {
        CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
        if (pEl != NULL)
        {
            Result.val = 1.0;
        }
    }
}

void F_LayerTileCreate(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 8)
    {
        Error_Show("layer_tile_create() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayer* pLayer = _GetLayerFromArg(pRoom, arg, 0);
    if (pLayer == NULL)
    {
        dbg_csol.Output("layer_tile_create() - could not find specified layer in current room\n");
        return;
    }

    CLayerTileElement* pTileEl = CLayerManager::GetNewTileElement();
    pTileEl->m_index   = YYGetInt32(arg, 3);
    pTileEl->m_x       = YYGetFloat(arg, 1);
    pTileEl->m_y       = YYGetFloat(arg, 2);
    pTileEl->m_xo      = YYGetInt32(arg, 4);
    pTileEl->m_yo      = YYGetInt32(arg, 5);
    pTileEl->m_w       = YYGetInt32(arg, 6);
    pTileEl->m_h       = YYGetInt32(arg, 7);
    pTileEl->m_visible = true;

    CLayerManager::AddNewElement(pRoom, pLayer, pTileEl, pRoom == Run_Room);
    Result.val = (double)pTileEl->m_id;
}

void F_LayerTileDestroy(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_tile_destroy() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerManager::RemoveElement(pRoom, YYGetInt32(arg, 0), true, false);
}

#define DEFINE_LAYER_TILE_SETTER(_funcName, _gmlQuotedName, _field, _expr) \
void _funcName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg) \
{ \
    (void)selfinst; \
    (void)otherinst; \
    Result.kind = VALUE_REAL; \
    Result.val  = -1.0; \
    if (argc != 2) \
    { \
        Error_Show(_gmlQuotedName "() - wrong number of arguments", false); \
        return; \
    } \
    CRoom* pRoom = CLayerManager::GetTargetRoomObj(); \
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL); \
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tile) \
    { \
        CLayerTileElement* pTileEl = (CLayerTileElement*)pEl; \
        pTileEl->_field = (_expr); \
    } \
}

#define DEFINE_LAYER_TILE_GETTER(_funcName, _gmlQuotedName, _defaultVal, _expr) \
void _funcName(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg) \
{ \
    (void)selfinst; \
    (void)otherinst; \
    Result.kind = VALUE_REAL; \
    Result.val  = -1.0; \
    if (argc != 1) \
    { \
        Error_Show(_gmlQuotedName "() - wrong number of arguments", false); \
        return; \
    } \
    Result.val = (_defaultVal); \
    CRoom* pRoom = CLayerManager::GetTargetRoomObj(); \
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL); \
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tile) \
    { \
        CLayerTileElement* pTileEl = (CLayerTileElement*)pEl; \
        Result.val = (double)(_expr); \
    } \
}

DEFINE_LAYER_TILE_SETTER(F_LayerTileChange,  "\"layer_tile_change\"",  m_index,       YYGetInt32(arg, 1))
DEFINE_LAYER_TILE_SETTER(F_LayerTileXScale,  "\"layer_tile_xscale\"",  m_imageScaleX, YYGetFloat(arg, 1))
DEFINE_LAYER_TILE_SETTER(F_LayerTileYScale,  "\"layer_tile_yscale\"",  m_imageScaleY, YYGetFloat(arg, 1))
DEFINE_LAYER_TILE_SETTER(F_LayerTileBlend,   "\"layer_tile_blend\"",   m_imageBlend,  (unsigned int)YYGetFloat(arg, 1))
DEFINE_LAYER_TILE_SETTER(F_LayerTileAlpha,   "\"layer_tile_alpha\"",   m_imageAlpha,  YYGetFloat(arg, 1))
DEFINE_LAYER_TILE_SETTER(F_LayerTileX,       "\"layer_tile_x\"",       m_x,           YYGetFloat(arg, 1))
DEFINE_LAYER_TILE_SETTER(F_LayerTileY,       "\"layer_tile_y\"",       m_y,           YYGetFloat(arg, 1))
DEFINE_LAYER_TILE_SETTER(F_LayerTileVisible, "\"layer_tile_visible\"", m_visible,     (YYGetFloat(arg, 1) != 0.0f))

DEFINE_LAYER_TILE_GETTER(F_LayerTileGetSprite,  "\"layer_tile_get_sprite\"",  -1.0, pTileEl->m_index)
DEFINE_LAYER_TILE_GETTER(F_LayerTileGetXScale,  "\"layer_tile_get_xscale\"",   1.0, pTileEl->m_imageScaleX)
DEFINE_LAYER_TILE_GETTER(F_LayerTileGetYScale,  "\"layer_tile_get_yscale\"",   1.0, pTileEl->m_imageScaleY)
DEFINE_LAYER_TILE_GETTER(F_LayerTileGetBlend,   "\"layer_tile_get_blend\"",    0.0, pTileEl->m_imageBlend)
DEFINE_LAYER_TILE_GETTER(F_LayerTileGetAlpha,   "\"layer_tile_get_alpha\"",    0.0, pTileEl->m_imageAlpha)
DEFINE_LAYER_TILE_GETTER(F_LayerTileGetX,       "\"layer_tile_get_x\"",        0.0, pTileEl->m_x)
DEFINE_LAYER_TILE_GETTER(F_LayerTileGetY,       "\"layer_tile_get_y\"",        0.0, pTileEl->m_y)
DEFINE_LAYER_TILE_GETTER(F_LayerTileGetVisible, "\"layer_tile_get_visible\"",  0.0, pTileEl->m_visible)

#undef DEFINE_LAYER_TILE_SETTER
#undef DEFINE_LAYER_TILE_GETTER

void F_LayerTileRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 5)
    {
        Error_Show("layer_tile_region() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tile)
    {
        CLayerTileElement* pTileEl = (CLayerTileElement*)pEl;
        pTileEl->m_xo = YYGetInt32(arg, 1);
        pTileEl->m_yo = YYGetInt32(arg, 2);
        pTileEl->m_w  = YYGetInt32(arg, 3);
        pTileEl->m_h  = YYGetInt32(arg, 4);
    }
}

void F_LayerTileGetRegion(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = -1.0;

    if (argc != 1)
    {
        Error_Show("layer_tile_get_region() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Tile)
    {
        CLayerTileElement* pTileEl = (CLayerTileElement*)pEl;
        CreateArray(&Result, 4,
            (double)pTileEl->m_xo,
            (double)pTileEl->m_yo,
            (double)pTileEl->m_w,
            (double)pTileEl->m_h);
    }
}

void F_LayerInstanceGetInstance(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    Result.kind = VALUE_REAL;
    Result.val  = (double)OBJECT_NOONE;

    if (argc != 1)
    {
        Error_Show("layer_instance_get_instance() - wrong number of arguments", false);
        return;
    }

    CRoom* pRoom = CLayerManager::GetTargetRoomObj();
    CLayerElementBase* pEl = CLayerManager::GetElementFromID(pRoom, YYGetInt32(arg, 0), NULL);
    if (pEl != NULL && pEl->m_type == eLayerElementType_Instance)
    {
        CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)pEl;
        Result.val = (double)pInstEl->m_instanceID;
    }
}

// ============================================================================
// CLayerManager::InitLayerFunctions
// ============================================================================

void CLayerManager::InitLayerFunctions()
{
    Function_Add("layer_get_id",                F_LayerGetId,               1, true);
    Function_Add("layer_get_id_at_depth",       F_LayerGetIdAtDepth,        1, true);
    Function_Add("layer_get_depth",             F_LayerGetDepth,            1, true);
    Function_Add("layer_create",                F_LayerCreate,              2, true);
    Function_Add("layer_destroy",               F_LayerDestroy,             1, true);
    Function_Add("layer_destroy_instances",     F_LayerDestroyInstances,    1, true);
    Function_Add("layer_add_instance",          F_LayerAddInstance,         2, true);
    Function_Add("layer_has_instance",          F_LayerHasInstance,         2, true);
    Function_Add("layer_set_visible",           F_LayerSetVisible,          2, true);
    Function_Add("layer_get_visible",           F_LayerGetVisible,          1, true);
    Function_Add("layer_exists",                F_LayerExists,              1, true);
    Function_Add("layer_x",                     F_LayerX,                   2, true);
    Function_Add("layer_y",                     F_LayerY,                   2, true);
    Function_Add("layer_get_x",                 F_LayerGetX,                1, true);
    Function_Add("layer_get_y",                 F_LayerGetY,                1, true);
    Function_Add("layer_hspeed",                F_LayerHspeed,              2, true);
    Function_Add("layer_vspeed",                F_LayerVspeed,              2, true);
    Function_Add("layer_get_hspeed",            F_LayerGetHspeed,           1, true);
    Function_Add("layer_get_vspeed",            F_LayerGetVspeed,           1, true);
    Function_Add("layer_script_begin",          F_LayerScriptBegin,         2, true);
    Function_Add("layer_script_end",            F_LayerScriptEnd,           2, true);
    Function_Add("layer_shader",                F_LayerShader,              2, true);
    Function_Add("layer_get_script_begin",      F_LayerGetScriptBegin,      1, true);
    Function_Add("layer_get_script_end",        F_LayerGetScriptEnd,        1, true);
    Function_Add("layer_get_shader",            F_LayerGetShader,           1, true);
    Function_Add("layer_set_target_room",       F_LayerSetTargetRoom,       1, true);
    Function_Add("layer_get_target_room",       F_LayerGetTargetRoom,       0, true);
    Function_Add("layer_reset_target_room",     F_LayerResetTargetRoom,     0, true);
    Function_Add("layer_get_all",               F_LayerGetAll,              0, true);
    Function_Add("layer_get_all_elements",      F_LayerGetAllElements,      1, true);
    Function_Add("layer_get_name",              F_LayerGetName,             1, true);
    Function_Add("layer_depth",                 F_LayerDepth,               2, true);
    Function_Add("layer_get_element_layer",     F_LayerGetElementLayer,     1, true);
    Function_Add("layer_get_element_type",      F_LayerGetElementType,      1, true);
    Function_Add("layer_element_move",          F_LayerElementMove,         2, true);
    Function_Add("layer_force_draw_depth",      F_LayerForceDrawDepth,      2, true);
    Function_Add("layer_is_draw_depth_forced",  F_LayerIsDrawDepthForced,   0, true);
    Function_Add("layer_get_forced_depth",      F_LayerGetForcedDepth,      0, true);

    Function_Add("layer_background_get_id",      F_LayerBackgroundGetID,      1, true);
    Function_Add("layer_background_exists",      F_LayerBackgroundExists,     2, true);
    Function_Add("layer_background_create",      F_LayerBackgroundCreate,     2, true);
    Function_Add("layer_background_destroy",     F_LayerBackgroundDestroy,    1, true);
    Function_Add("layer_background_visible",     F_LayerBackgroundVisible,    2, true);
    Function_Add("layer_background_htiled",      F_LayerBackgroundHtiled,     2, true);
    Function_Add("layer_background_vtiled",      F_LayerBackgroundVtiled,     2, true);
    Function_Add("layer_background_xscale",      F_LayerBackgroundXscale,     2, true);
    Function_Add("layer_background_yscale",      F_LayerBackgroundYscale,     2, true);
    Function_Add("layer_background_stretch",     F_LayerBackgroundStretch,    2, true);
    Function_Add("layer_background_blend",       F_LayerBackgroundBlend,      2, true);
    Function_Add("layer_background_alpha",       F_LayerBackgroundAlpha,      2, true);
    Function_Add("layer_background_index",       F_LayerBackgroundIndex,      2, true);
    Function_Add("layer_background_speed",       F_LayerBackgroundSpeed,      2, true);
    Function_Add("layer_background_sprite",      F_LayerBackgroundSprite,     2, true);
    Function_Add("layer_background_change",      F_LayerBackgroundSprite,     2, true);
    Function_Add("layer_background_get_visible", F_LayerBackgroundGetVisible, 1, true);
    Function_Add("layer_background_get_sprite",  F_LayerBackgroundGetSprite,  1, true);
    Function_Add("layer_background_get_htiled",  F_LayerBackgroundGetHtiled,  1, true);
    Function_Add("layer_background_get_vtiled",  F_LayerBackgroundGetVtiled,  1, true);
    Function_Add("layer_background_get_xscale",  F_LayerBackgroundGetXscale,  1, true);
    Function_Add("layer_background_get_yscale",  F_LayerBackgroundGetYscale,  1, true);
    Function_Add("layer_background_get_stretch", F_LayerBackgroundGetStretch, 1, true);
    Function_Add("layer_background_get_blend",   F_LayerBackgroundGetBlend,   1, true);
    Function_Add("layer_background_get_alpha",   F_LayerBackgroundGetAlpha,   1, true);
    Function_Add("layer_background_get_index",   F_LayerBackgroundGetIndex,   1, true);
    Function_Add("layer_background_get_speed",   F_LayerBackgroundGetSpeed,   1, true);

    Function_Add("layer_sprite_get_id",      F_LayerSpriteGetID,     2, true);
    Function_Add("layer_sprite_exists",      F_LayerSpriteExists,    2, true);
    Function_Add("layer_sprite_create",      F_LayerSpriteCreate,    4, true);
    Function_Add("layer_sprite_destroy",     F_LayerSpriteDestroy,   1, true);
    Function_Add("layer_sprite_change",      F_LayerSpriteChange,    2, true);
    Function_Add("layer_sprite_index",       F_LayerSpriteIndex,     2, true);
    Function_Add("layer_sprite_speed",       F_LayerSpriteSpeed,     2, true);
    Function_Add("layer_sprite_xscale",      F_LayerSpriteXScale,    2, true);
    Function_Add("layer_sprite_yscale",      F_LayerSpriteYScale,    2, true);
    Function_Add("layer_sprite_angle",       F_LayerSpriteAngle,     2, true);
    Function_Add("layer_sprite_blend",       F_LayerSpriteBlend,     2, true);
    Function_Add("layer_sprite_alpha",       F_LayerSpriteAlpha,     2, true);
    Function_Add("layer_sprite_x",           F_LayerSpriteX,         2, true);
    Function_Add("layer_sprite_y",           F_LayerSpriteY,         2, true);
    Function_Add("layer_sprite_get_sprite",  F_LayerSpriteGetSprite, 1, true);
    Function_Add("layer_sprite_get_index",   F_LayerSpriteGetIndex,  1, true);
    Function_Add("layer_sprite_get_speed",   F_LayerSpriteGetSpeed,  1, true);
    Function_Add("layer_sprite_get_xscale",  F_LayerSpriteGetXScale, 1, true);
    Function_Add("layer_sprite_get_yscale",  F_LayerSpriteGetYScale, 1, true);
    Function_Add("layer_sprite_get_angle",   F_LayerSpriteGetAngle,  1, true);
    Function_Add("layer_sprite_get_blend",   F_LayerSpriteGetBlend,  1, true);
    Function_Add("layer_sprite_get_alpha",   F_LayerSpriteGetAlpha,  1, true);
    Function_Add("layer_sprite_get_x",       F_LayerSpriteGetX,      1, true);
    Function_Add("layer_sprite_get_y",       F_LayerSpriteGetY,      1, true);

    Function_Add("instance_activate_layer",   F_LayerActivate,   1, true);
    Function_Add("instance_deactivate_layer", F_LayerDeactivate, 1, true);

    Function_Add("layer_tilemap_get_id",          F_LayerTilemapGetID,      1, true);
    Function_Add("layer_tilemap_exists",          F_LayerTilemapExists,     2, true);
    Function_Add("layer_tilemap_create",          F_LayerTilemapCreate,     6, true);
    Function_Add("layer_tilemap_destroy",         F_LayerTilemapDestroy,    1, true);
    Function_Add("tilemap_tileset",               F_TilemapTileset,         2, true);
    Function_Add("tilemap_x",                     F_TilemapX,               2, true);
    Function_Add("tilemap_y",                     F_TilemapY,               2, true);
    Function_Add("tilemap_set",                   F_TilemapSet,             4, true);
    Function_Add("tilemap_set_at_pixel",          F_TilemapSetAtPixel,      4, true);
    Function_Add("tilemap_get_tileset",           F_TilemapGetTileset,      1, true);
    Function_Add("tilemap_get_tile_width",        F_TilemapGetTileWidth,    1, true);
    Function_Add("tilemap_get_tile_height",       F_TilemapGetTileHeight,   1, true);
    Function_Add("tilemap_get_width",             F_TilemapGetWidth,        1, true);
    Function_Add("tilemap_get_height",            F_TilemapGetHeight,       1, true);
    Function_Add("tilemap_set_width",             F_TilemapSetWidth,        1, true);
    Function_Add("tilemap_set_height",            F_TilemapSetHeight,       1, true);
    Function_Add("tilemap_get_x",                 F_TilemapGetX,            1, true);
    Function_Add("tilemap_get_y",                 F_TilemapGetY,            1, true);
    Function_Add("tilemap_get",                   F_TilemapGet,             3, true);
    Function_Add("tilemap_get_at_pixel",          F_TilemapGetAtPixel,      3, true);
    Function_Add("tilemap_get_cell_x_at_pixel",   F_TilemapGetCellXAtPixel, 3, true);
    Function_Add("tilemap_get_cell_y_at_pixel",   F_TilemapGetCellYAtPixel, 3, true);
    Function_Add("tilemap_clear",                 F_TilemapClear,           2, true);
    Function_Add("draw_tilemap",                  F_DrawTilemap,            3, true);
    Function_Add("draw_tile",                     F_DrawTile,               5, true);
    Function_Add("tilemap_set_global_mask",       F_TilemapSetGlobalMask,   1, true);
    Function_Add("tilemap_get_global_mask",       F_TilemapGetGlobalMask,   0, true);
    Function_Add("tilemap_set_mask",              F_TilemapSetMask,         2, true);
    Function_Add("tilemap_get_mask",              F_TilemapGetMask,         1, true);
    Function_Add("tilemap_get_frame",             F_TilemapGetFrame,        1, true);

    Function_Add("tile_set_empty",  F_TileSetEmpty,          1, true);
    Function_Add("tile_set_index",  F_TileSetIndex,          2, true);
    Function_Add("tile_set_flip",   F_TileSetFlip,           2, true);
    Function_Add("tile_set_mirror", F_TileSetMirror,         2, true);
    Function_Add("tile_set_rotate", F_TileSetRotate,         2, true);
    Function_Add("tile_get_empty",  F_TilemapTileGetEmpty,   1, true);
    Function_Add("tile_get_index",  F_TilemapTileGetIndex,   1, true);
    Function_Add("tile_get_flip",   F_TilemapTileGetFlip,    1, true);
    Function_Add("tile_get_mirror", F_TilemapTileGetMirror,  1, true);
    Function_Add("tile_get_rotate", F_TilemapTileGetRotate,  1, true);

    Function_Add("layer_tile_exists",      F_LayerTileExists,     2, true);
    Function_Add("layer_tile_create",      F_LayerTileCreate,     8, true);
    Function_Add("layer_tile_destroy",     F_LayerTileDestroy,    1, true);
    Function_Add("layer_tile_change",      F_LayerTileChange,     2, true);
    Function_Add("layer_tile_xscale",      F_LayerTileXScale,     2, true);
    Function_Add("layer_tile_yscale",      F_LayerTileYScale,     2, true);
    Function_Add("layer_tile_blend",       F_LayerTileBlend,      2, true);
    Function_Add("layer_tile_alpha",       F_LayerTileAlpha,      2, true);
    Function_Add("layer_tile_x",           F_LayerTileX,          2, true);
    Function_Add("layer_tile_y",           F_LayerTileY,          2, true);
    Function_Add("layer_tile_region",      F_LayerTileRegion,     5, true);
    Function_Add("layer_tile_visible",     F_LayerTileVisible,    2, true);
    Function_Add("layer_tile_get_sprite",  F_LayerTileGetSprite,  1, true);
    Function_Add("layer_tile_get_xscale",  F_LayerTileGetXScale,  1, true);
    Function_Add("layer_tile_get_yscale",  F_LayerTileGetYScale,  1, true);
    Function_Add("layer_tile_get_blend",   F_LayerTileGetBlend,   1, true);
    Function_Add("layer_tile_get_alpha",   F_LayerTileGetAlpha,   1, true);
    Function_Add("layer_tile_get_x",       F_LayerTileGetX,       1, true);
    Function_Add("layer_tile_get_y",       F_LayerTileGetY,       1, true);
    Function_Add("layer_tile_get_region",  F_LayerTileGetRegion,  1, true);
    Function_Add("layer_tile_get_visible", F_LayerTileGetVisible, 1, true);

    Function_Add("layer_instance_get_instance", F_LayerInstanceGetInstance, 1, true);
}
