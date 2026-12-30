// ============================================================================
// Files/Room/Room_Class.cpp
// Implements CRoom lifecycle, WAD/stream loading, binary serialization,
// instance/tile/layer management, and CLayer::Serialize.
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/Hash.h"
#include "Platform/List.h"
#include "Platform/LinkedList.h"
#include "Platform/OLinkedList.h"
#include "Files/Base/Common.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Event/Event_Main.h"
#include "Files/Object/Object_Class.h"
#include "Files/Instance/Instance_Class.h"


// --- Files/Buffer/IBuffer.h (must precede Room_Class.h for inline Serialise/DeSerialise) ---
#include "Files/Buffer/IBuffer.h"

#include "Files/Room/Room_Class.h"

// --- Files/Runner/YYFile.h ---
#include "Files/Runner/YYFile.h"

// --- Files/Support/Support_Stream.h ---
#include "Files/Support/Support_Stream.h"

// --- Files/Background/Background_Class.h ---
#include "Files/Background/Background_Class.h"

// --- Files/Sprite/Sprite_Class.h ---
#include "Files/Sprite/Sprite_Class.h"

// --- Files/Code/Code_Main.h ---
#include "Files/Code/Code_Main.h"

// --- Files/Physics/PhysicsWorld_Class.h ---
#include "Files/Physics/PhysicsWorld_Class.h"

// --- Files/Graphics/Graphics_Support.h ---
#include "Files/Graphics/Graphics_Support.h"
#include "Files/Run/Run_Handle_Collision.h"

// ============================================================================
// External Runner globals and functions
// ============================================================================

extern CRoom*           Run_Room;
extern uint8*           g_pWADBaseAddress;
extern uint8*           g_pWADEndAddress;
extern bool             g_isZeus;
extern bool             g_fCompiledToVM;
extern bool             g_fYYC;
extern int              g_wadVersion;
extern double           g_WadGameSpeed;
extern int              Current_Object;
extern CCameraManager   g_CM;
extern bool             option_use_fast_collision;

extern List<CInstance*> g_InstanceChangeDepth;
extern List<CInstance*> g_InstanceChangeArray;
extern List<CInstance*> g_InstanceActivateDeactive;

extern bool         Background_Exists(int _ind);
extern CBackground* Background_Data(int _ind);
extern bool         Sprite_Exists(int _ind);
extern CSprite*     Sprite_Data(int _ind);
extern int          Code_CreateEntry(uint32 _codeID, bool _bCompile);
extern CCode*       Code_GetEntry(int _index);
extern void         Error_Show(const char* _msg, bool _fatal);

// ============================================================================
// File-scope globals owned by Room_Class.cpp
// ============================================================================

int room_maxid     = 0;
int room_maxtileid = 0;

// ============================================================================
// Helper: write typed values to IBuffer matching original inline helpers
// ============================================================================

static inline void WriteBufferS32(IBuffer* _buffer, int32 _v)
{
    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)_v;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);
}

static inline void WriteBufferU32(IBuffer* _buffer, uint32 _v)
{
    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)_v;
    _buffer->Write(eBuffer_U32, &_buffer->m_Val);
}

static inline void WriteBufferF32(IBuffer* _buffer, float _v)
{
    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)_v;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);
}

static inline void WriteBufferBoolAsS32(IBuffer* _buffer, bool _v)
{
    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)_v;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);
}

// ============================================================================
// Free functions owned by Room_Class.cpp
// ============================================================================

bool MemoryInWad(void* _pAddress)
{
    return (g_pWADBaseAddress <= (uint8*)_pAddress) && (g_pWADEndAddress >= (uint8*)_pAddress);
}

int _GetSpriteFrames(int _index)
{
    int frames = 0;
    if (Sprite_Exists(_index))
    {
        CSprite* pSprite = Sprite_Data(_index);
        frames = 1;
        if (pSprite->m_type != 2)
        {
            frames = pSprite->i_numb;
        }
    }
    return frames;
}

// ============================================================================
// CLayer::Serialize
// ============================================================================

void CLayer::Serialize(IBuffer* _buffer)
{
    WriteBufferS32(_buffer, m_id);
    _buffer->Write(m_pName);
    WriteBufferS32(_buffer, m_depth);
    WriteBufferF32(_buffer, m_xoffset);
    WriteBufferF32(_buffer, m_yoffset);
    WriteBufferF32(_buffer, m_hspeed);
    WriteBufferF32(_buffer, m_vspeed);
    WriteBufferBoolAsS32(_buffer, m_visible);
    WriteBufferBoolAsS32(_buffer, m_dynamic);
    WriteBufferS32(_buffer, m_beginScriptID);
    WriteBufferS32(_buffer, m_endScriptID);
    WriteBufferS32(_buffer, m_shaderID);

    int numBacks    = 0;
    int numTilemaps = 0;
    int numSprites  = 0;
    int numTiles    = 0;

    for (CLayerElementBase* pEl = m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
    {
        switch (pEl->m_type)
        {
        case eLayerElementType_Background:
            ++numBacks;
            break;
        case eLayerElementType_Sprite:
            ++numSprites;
            break;
        case eLayerElementType_Tilemap:
            ++numTilemaps;
            break;
        case eLayerElementType_Tile:
            ++numTiles;
            break;
        default:
            break;
        }
    }

    // Backgrounds
    WriteBufferS32(_buffer, numBacks);
    for (CLayerElementBase* pEl = m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
    {
        if (pEl->m_type == eLayerElementType_Background)
        {
            CLayerBackgroundElement* pBackEl = (CLayerBackgroundElement*)pEl;
            pBackEl->m_pBackground->Serialise(_buffer);
        }
    }

    // Tilemaps
    WriteBufferS32(_buffer, numTilemaps);
    for (CLayerElementBase* pEl = m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
    {
        if (pEl->m_type == eLayerElementType_Tilemap)
        {
            CLayerTilemapElement* pMapEl = (CLayerTilemapElement*)pEl;
            WriteBufferS32(_buffer, pMapEl->m_backgroundIndex);
            _buffer->Write(pMapEl->m_pName);
            WriteBufferF32(_buffer, pMapEl->m_x);
            WriteBufferF32(_buffer, pMapEl->m_y);
            WriteBufferS32(_buffer, pMapEl->m_mapWidth);
            WriteBufferS32(_buffer, pMapEl->m_mapHeight);
            WriteBufferF32(_buffer, pMapEl->m_frame);

            int idx = 0;
            for (int x = 0; x < pMapEl->m_mapWidth; ++x)
            {
                for (int y = 0; y < pMapEl->m_mapHeight; ++y)
                {
                    WriteBufferU32(_buffer, pMapEl->m_pTiles[idx + y]);
                }
                idx += pMapEl->m_mapHeight;
            }

            WriteBufferU32(_buffer, pMapEl->m_tiledataMask);
        }
    }

    // Sprites
    WriteBufferS32(_buffer, numSprites);
    for (CLayerElementBase* pEl = m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
    {
        if (pEl->m_type == eLayerElementType_Sprite)
        {
            CLayerSpriteElement* pSprEl = (CLayerSpriteElement*)pEl;
            WriteBufferS32(_buffer, pSprEl->m_spriteIndex);
            WriteBufferF32(_buffer, pSprEl->m_imageSpeed);
            WriteBufferS32(_buffer, pSprEl->m_speedType);
            WriteBufferF32(_buffer, pSprEl->m_imageScaleX);
            WriteBufferF32(_buffer, pSprEl->m_imageScaleY);
            WriteBufferF32(_buffer, pSprEl->m_imageAngle);
            WriteBufferU32(_buffer, pSprEl->m_imageBlend);
            WriteBufferF32(_buffer, pSprEl->m_imageAlpha);
            WriteBufferF32(_buffer, pSprEl->m_x);
            WriteBufferF32(_buffer, pSprEl->m_y);
        }
    }

    // Tiles
    WriteBufferS32(_buffer, numTiles);
    for (CLayerElementBase* pEl = m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
    {
        if (pEl->m_type == eLayerElementType_Tile)
        {
            CLayerTileElement* pTileEl = (CLayerTileElement*)pEl;
            WriteBufferBoolAsS32(_buffer, pTileEl->m_visible);
            WriteBufferS32(_buffer, pTileEl->m_index);
            WriteBufferF32(_buffer, pTileEl->m_x);
            WriteBufferF32(_buffer, pTileEl->m_y);
            WriteBufferS32(_buffer, pTileEl->m_w);
            WriteBufferS32(_buffer, pTileEl->m_h);
            WriteBufferF32(_buffer, pTileEl->m_imageScaleX);
            WriteBufferF32(_buffer, pTileEl->m_imageScaleY);
            WriteBufferF32(_buffer, pTileEl->m_imageAngle);
            WriteBufferU32(_buffer, pTileEl->m_imageBlend);
            WriteBufferF32(_buffer, pTileEl->m_imageAlpha);
            WriteBufferS32(_buffer, pTileEl->m_xo);
            WriteBufferS32(_buffer, pTileEl->m_yo);
        }
    }
}

// ============================================================================
// CRoom Constructor & Destructor
// ============================================================================

CRoom::CRoom()
    : m_Active()
    , m_Deactive()
    , r_tile()
    , m_Layers()
    , m_LayerLookup()
    , m_LayerElementLookup()
    , m_LayerInstanceElementLookup()
{
    r_lasttile              = 0;
    r_color                 = 0;
    r_showcolor             = false;
    r_enableviews           = false;
    r_speed                 = 0;
    r_caption               = NULL;
    r_height                = 0;
    r_width                 = 0;
    r_persistent            = false;
    r_clearscreen           = true;
    r_cleardisplaybuffer    = true;
    r_code                  = NULL;
    r_codeCode              = NULL;
    m_pCreationOrderList    = NULL;
    m_CreationOrderListSize = 0;
    m_isDuplicate           = false;
    m_pName                 = NULL;
    m_pPhysicsWorld         = NULL;
    instance_handle         = this;

    for (int i = 0; i < MAX_BACKGROUND; ++i)
    {
        r_background[i] = new CBackGM();
    }
    for (int i = 0; i < MAX_VIEW; ++i)
    {
        r_view[i] = new CViewGM();
    }

    r_tile.Init();
    r_tnumb = 0;

    Clear();

    m_LayerLookup.Init();
    m_LayerElementLookup.Init();
    m_LayerInstanceElementLookup.Init();
}

CRoom::~CRoom()
{
    CRoom* pPrevRoom = Run_Room;
    Run_Room = this;

    if (g_isZeus)
    {
        CInstance* pInst = m_Active.m_pFirst;
        while (pInst != NULL)
        {
            CInstance* pNext = pInst->m_pNext;
            if (!pInst->i_marked && !pInst->i_deactivated && !pInst->i_persistent)
            {
                Perform_Event(pInst, pInst, EVENT_CLEAN_UP, 0);
            }
            pInst = pNext;
        }
    }

    if (m_isDuplicate && m_pRoom != NULL)
    {
        if (r_pInstances != NULL)
        {
            MemoryManager::Free(r_pInstances);
            r_pInstances = NULL;
        }
        if (r_pTiles != NULL)
        {
            MemoryManager::Free(r_pTiles);
            r_pTiles = NULL;
        }
        m_pRoom = NULL;
    }

    if (r_caption != NULL)
    {
        MemoryManager::Free((void*)r_caption);
        r_caption = NULL;
    }
    if (r_code != NULL)
    {
        MemoryManager::Free((void*)r_code);
        r_code = NULL;
    }

    Clear();

    for (int i = 0; i < MAX_BACKGROUND; ++i)
    {
        if (r_background[i] != NULL)
        {
            delete r_background[i];
            r_background[i] = NULL;
        }
    }

    for (int i = 0; i < MAX_VIEW; ++i)
    {
        if (r_view[i] != NULL)
        {
            delete r_view[i];
            r_view[i] = NULL;
        }
    }

    if (m_pPhysicsWorld != NULL)
    {
        delete m_pPhysicsWorld;
        m_pPhysicsWorld = NULL;
    }

    Run_Room = pPrevRoom;
}

// ============================================================================
// CRoom::CreateWADStorage & CRoom::Clear
// ============================================================================

void CRoom::CreateWADStorage()
{
    m_pRoom = (YYRoom*)MemoryManager::Alloc(sizeof(YYRoom) + 2 * sizeof(void*), __FILE__, __LINE__, true);
    memset(m_pRoom, 0, sizeof(YYRoom));

    m_pBase             = (uint8*)m_pRoom;
    m_pRoom->pInstances = (uint32)sizeof(YYRoom);
    m_pRoom->pTiles     = (uint32)(sizeof(YYRoom) + sizeof(void*));
    m_pRoom->speed      = 30;

    void** pInstSlot = (void**)((uint8*)m_pRoom + sizeof(YYRoom));
    int32* pInstMem  = (int32*)MemoryManager::Alloc(sizeof(YYRoomInstances), __FILE__, __LINE__, true);
    *pInstMem        = 0;
    *pInstSlot       = pInstMem;

    void** pTileSlot = (void**)((uint8*)m_pRoom + sizeof(YYRoom) + sizeof(void*));
    int32* pTileMem  = (int32*)MemoryManager::Alloc(sizeof(YYRoomTiles), __FILE__, __LINE__, true);
    *pTileMem        = 0;
    *pTileSlot       = pTileMem;

    r_pTiles = (YYRoomTiles*)pTileMem;
}

void CRoom::Clear()
{
    r_pTiles       = NULL;
    r_pInstances   = NULL;
    m_pRoom        = NULL;
    r_caption      = NULL;
    r_width        = 640;
    r_height       = 480;
    r_speed        = 30;
    r_persistent   = false;
    r_color        = 0x00C0C0C0;
    r_showcolor    = true;
    r_code         = NULL;
    r_physicsWorld = false;

    for (int i = 0; i < MAX_BACKGROUND; ++i)
    {
        CBackGM* pBack   = r_background[i];
        pBack->visible    = false;
        pBack->foreground = false;
        pBack->index      = -1;
        pBack->x          = 0.0f;
        pBack->y          = 0.0f;
        pBack->htiled     = true;
        pBack->vtiled     = true;
        pBack->xscale     = 1.0f;
        pBack->yscale     = 1.0f;
        pBack->hspeed     = 0.0f;
        pBack->vspeed     = 0.0f;
        pBack->blend      = 0x00FFFFFF;
        pBack->alpha      = 1.0f;
    }

    r_enableviews        = false;
    r_clearscreen        = false;
    r_cleardisplaybuffer = false;

    for (int i = 0; i < MAX_VIEW; ++i)
    {
        CViewGM* pView = r_view[i];
        pView->visible = false;
        pView->xview   = 0.0f;
        pView->yview   = 0.0f;
        pView->wview   = 640.0f;
        pView->hview   = 480.0f;
        pView->xport   = 0;
        pView->yport   = 0;
        pView->wport   = 640;
        pView->hport   = 480;
        pView->angle   = 0.0f;
        pView->hborder = 32;
        pView->vborder = 32;
        pView->hspeed  = -1;
        pView->vspeed  = -1;
        pView->index   = -1;

        if (g_isZeus && pView->cameraID != -1)
        {
            g_CM.DestroyCamera(pView->cameraID);
            r_view[i]->cameraID = -1;
        }
    }

    ClearInstances();
    ClearDeactiveInstances();

    m_CreationOrderListSize = 0;
    if (m_pCreationOrderList != NULL)
    {
        MemoryManager::Free(m_pCreationOrderList);
        m_pCreationOrderList = NULL;
    }

    ClearTiles();

    CLayerManager::CleanRoomLayers(this);
    m_LayerLookup.Clear();
    m_LayerElementLookup.Clear();
    m_LastLayerElementLookedUp = NULL;
    m_LayerInstanceElementLookup.Clear();
}

// ============================================================================
// CRoom::Assign
// ============================================================================

void CRoom::Assign(CRoom* _pRoom, bool _doClear, bool _fExpand)
{
    if (_doClear)
    {
        Clear();
    }
    if (_pRoom == NULL)
    {
        return;
    }

    r_caption            = YYStrDup(_pRoom->r_caption);
    r_width              = _pRoom->r_width;
    r_height             = _pRoom->r_height;
    r_speed              = _pRoom->r_speed;
    r_persistent         = _pRoom->r_persistent;
    r_color              = _pRoom->r_color;
    r_showcolor          = _pRoom->r_showcolor;
    r_code               = YYStrDup(_pRoom->r_code);
    r_codeCode           = _pRoom->r_codeCode;
    r_physicsWorld       = _pRoom->r_physicsWorld;
    r_physicsGravityX    = _pRoom->r_physicsGravityX;
    r_physicsGravityY    = _pRoom->r_physicsGravityY;
    r_physicsPixToMeters = _pRoom->r_physicsPixToMeters;

    for (int i = 0; i < MAX_BACKGROUND; ++i)
    {
        *r_background[i] = *_pRoom->r_background[i];
    }

    r_enableviews        = _pRoom->r_enableviews;
    r_clearscreen        = _pRoom->r_clearscreen;
    r_cleardisplaybuffer = _pRoom->r_cleardisplaybuffer;

    for (int i = 0; i < MAX_VIEW; ++i)
    {
        CViewGM* pSrcView = _pRoom->r_view[i];
        CViewGM* pDstView = r_view[i];
        pDstView->visible = pSrcView->visible;
        pDstView->xview   = pSrcView->xview;
        pDstView->yview   = pSrcView->yview;
        pDstView->wview   = pSrcView->wview;
        pDstView->hview   = pSrcView->hview;
        pDstView->xport   = pSrcView->xport;
        pDstView->yport   = pSrcView->yport;
        pDstView->wport   = pSrcView->wport;
        pDstView->hport   = pSrcView->hport;
        pDstView->angle   = pSrcView->angle;
        pDstView->hborder = pSrcView->hborder;
        pDstView->vborder = pSrcView->vborder;
        pDstView->hspeed  = pSrcView->hspeed;
        pDstView->vspeed  = pSrcView->vspeed;
        pDstView->index   = pSrcView->index;

        if (g_isZeus)
        {
            CCamera* pCloned = g_CM.CloneCamera(pSrcView->cameraID);
            if (pCloned != NULL)
            {
                r_view[i]->cameraID = pCloned->GetID();
            }
            else
            {
                r_view[i]->cameraID = -1;
            }
        }
    }

    if (_pRoom->m_pPhysicsWorld != NULL)
    {
        m_pPhysicsWorld = new CPhysicsWorld(_pRoom->m_pPhysicsWorld);
    }

    CLayerManager::DuplicateRoomLayers(this, _pRoom);

    YYRoom* pSrcYYRoom = _pRoom->m_pRoom;
    if (m_isDuplicate)
    {
        int              numInstances = 0;
        int              numTiles     = 0;
        YYRoomTiles*     pSrcTiles    = NULL;
        YYRoomInstances* pSrcInsts    = NULL;

        if (pSrcYYRoom->pTiles != 0)
        {
            pSrcTiles = _pRoom->r_pTiles;
            numTiles  = pSrcTiles->count;
        }
        if (pSrcYYRoom->pInstances != 0)
        {
            pSrcInsts    = _pRoom->r_pInstances;
            numInstances = pSrcInsts->count;
        }

        m_pRoom = (YYRoom*)MemoryManager::Alloc(sizeof(YYRoom) + 2 * sizeof(void*), __FILE__, __LINE__, true);
        memset(m_pRoom, 0, sizeof(YYRoom));
        m_pBase             = (uint8*)m_pRoom;
        m_pRoom->pInstances = (uint32)sizeof(YYRoom);
        m_pRoom->pTiles     = (uint32)(sizeof(YYRoom) + sizeof(void*));
        m_pRoom->speed      = _pRoom->m_pRoom->speed;

        // Deep-copy stored instances array
        void**           pInstSlot = (void**)((uint8*)m_pRoom + sizeof(YYRoom));
        size_t           instBytes = sizeof(YYRoomInstances) + (size_t)numInstances * (sizeof(YYRoomInstance5*) + sizeof(YYRoomInstance5));
        YYRoomInstances* pDstInsts = (YYRoomInstances*)MemoryManager::Alloc(instBytes, __FILE__, __LINE__, true);
        *pInstSlot       = pDstInsts;
        pDstInsts->count = numInstances;

        if (numInstances > 0)
        {
            YYRoomInstance5** pDstPtrs = (YYRoomInstance5**)(pDstInsts + 1);
            YYRoomInstance5** pSrcPtrs = (YYRoomInstance5**)(pSrcInsts + 1);
            YYRoomInstance5*  pDstData = (YYRoomInstance5*)(pDstPtrs + numInstances);
            for (int i = 0; i < numInstances; ++i)
            {
                pDstPtrs[i] = &pDstData[i];
                YYRoomInstance5* pSrcEntry = pSrcPtrs[i];
                pDstData[i] = *pSrcEntry;
            }
        }
        r_pInstances = pDstInsts;

        // Deep-copy stored tiles array
        void**       pTileSlot = (void**)((uint8*)m_pRoom + sizeof(YYRoom) + sizeof(void*));
        size_t       tileBytes = sizeof(YYRoomTiles) + (size_t)numTiles * (sizeof(YYRoomTile3*) + sizeof(YYRoomTile3));
        YYRoomTiles* pDstTiles = (YYRoomTiles*)MemoryManager::Alloc(tileBytes, __FILE__, __LINE__, true);
        *pTileSlot       = pDstTiles;
        pDstTiles->count = numTiles;
        r_tnumb          = numTiles;

        if (numTiles > 0)
        {
            YYRoomTile3** pDstPtrs = (YYRoomTile3**)(pDstTiles + 1);
            YYRoomTile3** pSrcPtrs = (YYRoomTile3**)(pSrcTiles + 1);
            YYRoomTile3*  pDstData = (YYRoomTile3*)(pDstPtrs + numTiles);
            for (int i = 0; i < numTiles; ++i)
            {
                pDstPtrs[i] = &pDstData[i];
                YYRoomTile3* pSrcEntry = pSrcPtrs[i];
                pDstData[i] = *pSrcEntry;
            }
        }
        r_pTiles = pDstTiles;
    }
    else
    {
        m_pRoom = pSrcYYRoom;
        m_pBase = _pRoom->m_pBase;
    }

    if (_fExpand && _pRoom->m_pRoom != NULL)
    {
        YYRoomTiles* pTiles = NULL;
        r_tnumb = 0;
        if (_pRoom->m_pRoom->pTiles != 0 && _pRoom->r_pTiles != NULL)
        {
            r_tnumb = _pRoom->r_pTiles->count;
            pTiles  = _pRoom->r_pTiles;
        }

        if (_pRoom->r_pInstances != NULL)
        {
            YYRoomInstances* pInsts = _pRoom->r_pInstances;
            m_pCreationOrderList    = (int32*)MemoryManager::Alloc(4 * pInsts->count, __FILE__, __LINE__, true);
            m_CreationOrderListSize = 0;
            memset(m_pCreationOrderList, 0, 4 * pInsts->count);

            YYRoomInstance5** pInstPtrs = (YYRoomInstance5**)(pInsts + 1);
            for (int i = 0; i < pInsts->count; ++i)
            {
                YYRoomInstance5* pEntry = pInstPtrs[i];
                if (pEntry->index >= 0)
                {
                    CInstance* pInst = new CInstance((float)pEntry->x, (float)pEntry->y, pEntry->id, pEntry->index, true);
                    pInst->i_initcode      = Code_GetEntry((int)pEntry->pCode);
                    pInst->i_precreatecode = Code_GetEntry((int)pEntry->pPreCode);
                    pInst->SetImageScaleX(pEntry->scaleX);
                    pInst->SetImageScaleY(pEntry->scaleY);
                    uint32 col = (uint32)pEntry->colour;
                    pInst->i_imageblend = (int)(col & 0x00FFFFFFU);
                    pInst->i_imagealpha = (float)((col >> 24) & 0xFFU) / 255.0f;
                    pInst->SetImageAngle(pEntry->rotation);

                    Current_Object = pInst->i_objectindex;
                    pInst->CreatePhysicsBody(this);

                    int     layerID = CLayerManager::GetLayerIDForInstance(this, pInst->i_id);
                    CLayer* pLayer  = CLayerManager::GetLayerFromID(this, layerID);
                    CLayerManager::AddInstanceToLayer(this, pLayer, pInst);

                    m_Active.Add(pInst);
                    CInstance::ms_ID2Instance.Add((unsigned int)pInst->i_id, pInst);
                    CollisionInsert(pInst);

                    m_pCreationOrderList[m_CreationOrderListSize++] = pEntry->id;
                }
            }
        }

        if (pTiles != NULL)
        {
            r_tile.setLength(r_tnumb);
            YYRoomTile3** pTilePtrs = (YYRoomTile3**)(pTiles + 1);
            for (int i = 0; i < r_tnumb; ++i)
            {
                YYRoomTile3* pSrcTile = pTilePtrs[i];
                RTile&       dstTile  = r_tile.Array[i];
                dstTile.x             = (float)pSrcTile->x;
                dstTile.y             = (float)pSrcTile->y;
                dstTile.index         = pSrcTile->index;
                dstTile.xo            = pSrcTile->xo;
                dstTile.yo            = pSrcTile->yo;
                dstTile.w             = pSrcTile->w;
                dstTile.h             = pSrcTile->h;
                dstTile.depth         = (float)pSrcTile->depth;
                dstTile.id            = pSrcTile->id;
                dstTile.xscale        = pSrcTile->scaleX;
                dstTile.yscale        = pSrcTile->scaleY;
                uint32 col            = (uint32)pSrcTile->colour;
                dstTile.blend         = (int)(col & 0x00FFFFFFU);
                dstTile.alpha         = (float)((col >> 24) & 0xFFU) / 255.0f;
                dstTile.visible       = true;
            }
        }
    }
    else if (!m_isDuplicate)
    {
        r_tnumb = _pRoom->r_tnumb;
        r_tile.setLength(r_tnumb);
        for (int i = 0; i < r_tnumb; ++i)
        {
            r_tile.Array[i] = _pRoom->r_tile.Array[i];
        }
    }

    // Copy active instances
    for (CInstance* pSrcInst = _pRoom->m_Active.m_pFirst; pSrcInst != NULL; )
    {
        CInstance* pNext = pSrcInst->m_pNext;
        CInstance* pCopy = new CInstance(0.0f, 0.0f, 0, 0, false);
        pCopy->Assign(pSrcInst, true);
        m_Active.Add(pCopy);
        CInstance::ms_ID2Instance.Add((unsigned int)pCopy->i_id, pCopy);
        pSrcInst = pNext;
    }

    // Copy deactivated instances
    for (CInstance* pSrcInst = _pRoom->m_Deactive.m_pFirst; pSrcInst != NULL; )
    {
        CInstance* pNext = pSrcInst->m_pNext;
        CInstance* pCopy = new CInstance(0.0f, 0.0f, 0, 0, false);
        pCopy->Assign(pSrcInst, false);
        m_Deactive.AddLast(pCopy);
        CInstance::ms_ID2Instance.Add((unsigned int)pCopy->i_id, pCopy);
        pSrcInst = pNext;
    }
}

// ============================================================================
// CRoom::LoadFromStream
// ============================================================================

bool CRoom::LoadFromStream(CStream* str)
{
    Clear();
    if (str->ReadInteger() != 541)
    {
        return false;
    }

    if (r_caption != NULL)
    {
        MemoryManager::Free((void*)r_caption);
        r_caption = NULL;
    }
    str->ReadString(r_caption);

    r_width      = str->ReadInteger();
    r_height     = str->ReadInteger();
    r_speed      = str->ReadInteger();
    r_persistent = str->ReadBoolean();
    r_color      = (TColor)str->ReadInteger();
    r_showcolor  = str->ReadBoolean();

    if (r_code != NULL)
    {
        MemoryManager::Free((void*)r_code);
        r_code = NULL;
    }
    str->ReadString(r_code);

    int numBacks = str->ReadInteger();
    r_physicsWorld = false;

    bool nextBool = str->ReadBoolean();
    for (int i = 0; i < numBacks; ++i)
    {
        CBackGM* pBack   = r_background[i];
        pBack->visible    = nextBool;
        pBack->foreground = str->ReadBoolean();
        pBack->index      = str->ReadInteger();
        pBack->x          = (float)str->ReadInteger();
        pBack->y          = (float)str->ReadInteger();
        pBack->htiled     = str->ReadBoolean();
        pBack->vtiled     = str->ReadBoolean();
        pBack->hspeed     = (float)str->ReadInteger();
        pBack->vspeed     = (float)str->ReadInteger();
        pBack->blend      = 0x00FFFFFF;
        pBack->alpha      = 1.0f;

        if (str->ReadBoolean() && Background_Exists(pBack->index))
        {
            float bw = (float)Background_Data(pBack->index)->GetWidth();
            if (bw > 0.0f)
            {
                pBack->xscale = (float)r_width / bw;
            }
            float bh = (float)Background_Data(pBack->index)->GetHeight();
            if (bh > 0.0f)
            {
                pBack->yscale = (float)r_height / bh;
            }
        }
        nextBool = str->ReadBoolean();
    }

    r_enableviews = nextBool;

    int numViews = str->ReadInteger();
    for (int i = 0; i < numViews; ++i)
    {
        CViewGM* pView = r_view[i];
        pView->visible = str->ReadBoolean();
        pView->xview   = (float)str->ReadInteger();
        pView->yview   = (float)str->ReadInteger();
        pView->wview   = (float)str->ReadInteger();
        pView->hview   = (float)str->ReadInteger();
        pView->xport   = str->ReadInteger();
        pView->yport   = str->ReadInteger();
        pView->wport   = str->ReadInteger();
        pView->hport   = str->ReadInteger();
        pView->angle   = 0.0f;
        pView->hborder = str->ReadInteger();
        pView->vborder = str->ReadInteger();
        pView->hspeed  = str->ReadInteger();
        pView->vspeed  = str->ReadInteger();
        pView->index   = str->ReadInteger();
    }

    int numInsts = str->ReadInteger();
    int nextInt  = str->ReadInteger();
    for (int i = 0; i < numInsts; ++i)
    {
        int x       = nextInt;
        int y       = str->ReadInteger();
        int objIdx  = str->ReadInteger();
        int id      = str->ReadInteger();
        CInstance* pInst = new CInstance((float)x, (float)y, id, objIdx, false);

        String codeStr = NULL;
        str->ReadString(codeStr);
        pInst->i_initcode      = NULL;
        pInst->i_precreatecode = NULL;
        m_Active.Add(pInst);

        if (codeStr != NULL)
        {
            MemoryManager::Free((void*)codeStr);
            codeStr = NULL;
        }
        nextInt = str->ReadInteger();
    }

    r_tnumb = nextInt;
    r_tile.setLength(r_tnumb);
    for (int i = 0; i < r_tnumb; ++i)
    {
        RTile& tile  = r_tile.Array[i];
        tile.x       = (float)str->ReadInteger();
        tile.y       = (float)str->ReadInteger();
        tile.index   = str->ReadInteger();
        tile.xo      = str->ReadInteger();
        tile.yo      = str->ReadInteger();
        tile.w       = str->ReadInteger();
        tile.h       = str->ReadInteger();
        tile.depth   = (float)str->ReadInteger();
        tile.id      = str->ReadInteger();
        tile.xscale  = 1.0f;
        tile.yscale  = 1.0f;
        tile.blend   = 0x00FFFFFF;
        tile.alpha   = 1.0f;
        tile.visible = true;
    }

    return true;
}

// ============================================================================
// CRoom::LoadFromChunk
// ============================================================================

bool CRoom::LoadFromChunk(YYRoom* _pRoom, uint8* _pBase)
{
    Clear();
    m_LayerLookup.Init();
    m_LayerElementLookup.Init();
    m_LayerInstanceElementLookup.Init();

    m_pRoom = _pRoom;
    m_pBase = _pBase;

    const char* pName = (_pRoom->pName != 0) ? (const char*)(g_pWADBaseAddress + _pRoom->pName) : NULL;
    if (m_pName != NULL)
    {
        MemoryManager::Free(m_pName);
    }
    size_t nameLen = strlen(pName);
    m_pName = (char*)MemoryManager::Alloc(nameLen + 1, __FILE__, __LINE__, true);
    strcpy(m_pName, pName);

    const char* pCaption = (_pRoom->pCaption != 0) ? (const char*)(g_pWADBaseAddress + _pRoom->pCaption) : NULL;
    r_caption    = YYStrDup(pCaption);
    r_width      = _pRoom->width;
    r_height     = _pRoom->height;
    r_speed      = _pRoom->speed;
    r_persistent = (_pRoom->persistent != 0);
    r_color      = (TColor)_pRoom->colour;
    r_showcolor  = (_pRoom->showColour != 0);

    if (g_fCompiledToVM || g_fYYC)
    {
        r_code = YYStrDup("");
        if ((int)_pRoom->pCode == -1)
        {
            r_codeCode = NULL;
        }
        else
        {
            r_codeCode = new CCode((int)_pRoom->pCode, false);
        }
    }

    int flags            = _pRoom->enableViews;
    r_enableviews        = (flags & 1) != 0;
    r_clearscreen        = (flags & 2) != 0;
    r_cleardisplaybuffer = (flags & 4) == 0;
    r_physicsWorld       = false;

    if (g_wadVersion >= 6)
    {
        r_physicsWorld       = (_pRoom->physicsWorld != 0);
        r_physicsGravityX    = (int)_pRoom->physicsWorldGravityX;
        r_physicsGravityY    = (int)_pRoom->physicsWorldGravityY;
        r_physicsPixToMeters = _pRoom->physicsWorldPixToMeters;

        if (_pRoom->physicsWorld != 0)
        {
            CPhysicsWorld* pWorld = new CPhysicsWorld(
                r_physicsPixToMeters,
                g_isZeus ? (int)g_WadGameSpeed : r_speed);
            pWorld->SetGravity((float)r_physicsGravityX, (float)r_physicsGravityY);
            m_pPhysicsWorld = pWorld;
        }
    }

    // Backgrounds
    YYRoomBackgrounds* pBacks = (_pRoom->pBackgrounds != 0)
        ? (YYRoomBackgrounds*)(g_pWADBaseAddress + _pRoom->pBackgrounds)
        : NULL;
    uint32* pBackOffsets = (uint32*)(pBacks + 1);
    for (int i = 0; i < pBacks->count; ++i)
    {
        YYRoomBackground* pSrcBack = (YYRoomBackground*)(g_pWADBaseAddress + pBackOffsets[i]);
        CBackGM*          pDstBack = r_background[i];

        pDstBack->visible    = (pSrcBack->visible != 0);
        pDstBack->foreground = (pSrcBack->foreground != 0);
        pDstBack->index      = pSrcBack->index;
        pDstBack->x          = (float)pSrcBack->x;
        pDstBack->y          = (float)pSrcBack->y;
        pDstBack->htiled     = (pSrcBack->hTiled != 0);
        pDstBack->vtiled     = (pSrcBack->vTiled != 0);
        pDstBack->hspeed     = (float)pSrcBack->hSpeed;
        pDstBack->vspeed     = (float)pSrcBack->vSpeed;
        pDstBack->blend      = 0x00FFFFFF;
        pDstBack->alpha      = 1.0f;

        if (pSrcBack->stretch != 0 && Background_Exists(pDstBack->index))
        {
            float bw = (float)Background_Data(pDstBack->index)->GetWidth();
            if (bw > 0.0f)
            {
                pDstBack->xscale = (float)r_width / bw;
            }
            float bh = (float)Background_Data(pDstBack->index)->GetHeight();
            if (bh > 0.0f)
            {
                pDstBack->yscale = (float)r_height / bh;
            }
        }
    }

    // Views
    YYRoomViews* pViews = (_pRoom->pViews != 0)
        ? (YYRoomViews*)(g_pWADBaseAddress + _pRoom->pViews)
        : NULL;
    uint32* pViewOffsets = (uint32*)(pViews + 1);
    for (int i = 0; i < pViews->count; ++i)
    {
        YYRoomView* pSrcView = (YYRoomView*)(g_pWADBaseAddress + pViewOffsets[i]);
        CViewGM*    pDstView = r_view[i];

        pDstView->visible = (pSrcView->visible != 0);
        pDstView->xview   = (float)pSrcView->xview;
        pDstView->yview   = (float)pSrcView->yview;
        pDstView->wview   = (float)pSrcView->wview;
        pDstView->hview   = (float)pSrcView->hview;
        pDstView->xport   = pSrcView->xport;
        pDstView->yport   = pSrcView->yport;
        pDstView->wport   = pSrcView->wport;
        pDstView->hport   = pSrcView->hport;
        pDstView->angle   = 0.0f;
        pDstView->hborder = pSrcView->hborder;
        pDstView->vborder = pSrcView->vborder;
        pDstView->hspeed  = pSrcView->hspeed;
        pDstView->vspeed  = pSrcView->vspeed;
        pDstView->index   = pSrcView->index;

        if (g_isZeus)
        {
            CCamera* pCam = g_CM.CreateCameraFromView(pSrcView);
            pDstView->cameraID = pCam->GetID();
        }
    }

    // Instances storage table
    YYRoomInstances* pInsts = (_pRoom->pInstances != 0)
        ? (YYRoomInstances*)(g_pWADBaseAddress + _pRoom->pInstances)
        : NULL;
    int roomVersion = flags >> 16;

    if (pInsts->count != 0)
    {
        size_t           copySize   = sizeof(YYRoomInstances) + (size_t)pInsts->count * sizeof(YYRoomInstance5*);
        YYRoomInstances* pCopyInsts = (YYRoomInstances*)MemoryManager::Alloc(copySize, __FILE__, __LINE__, true);
        pCopyInsts->count = pInsts->count;
        uint32*           pSrcOffsets = (uint32*)(pInsts + 1);
        YYRoomInstance5** pDstPtrs    = (YYRoomInstance5**)(pCopyInsts + 1);
        for (int i = 0; i < pInsts->count; ++i)
        {
            YYRoomInstance5* pEntry = (pSrcOffsets[i] != 0)
                ? (YYRoomInstance5*)(g_pWADBaseAddress + pSrcOffsets[i])
                : NULL;
            pDstPtrs[i]      = pEntry;
            pEntry->pCode    = Code_CreateEntry(pEntry->pCode, false);
            pEntry->pPreCode = Code_CreateEntry(pEntry->pPreCode, false);
        }
        r_pInstances = pCopyInsts;
    }
    else
    {
        _pRoom->pInstances = 0;
        r_pInstances       = NULL;
    }

    // Tiles storage table
    YYRoomTiles* pTiles = (_pRoom->pTiles != 0)
        ? (YYRoomTiles*)(g_pWADBaseAddress + _pRoom->pTiles)
        : NULL;
    r_tnumb = pTiles->count;

    size_t       tileCopySize = sizeof(YYRoomTiles) + (size_t)pTiles->count * sizeof(YYRoomTile3*);
    YYRoomTiles* pCopyTiles   = (YYRoomTiles*)MemoryManager::Alloc(tileCopySize, __FILE__, __LINE__, true);
    pCopyTiles->count = pTiles->count;
    uint32*       pTileOffsets = (uint32*)(pTiles + 1);
    YYRoomTile3** pDstTilePtrs = (YYRoomTile3**)(pCopyTiles + 1);
    for (int i = 0; i < pTiles->count; ++i)
    {
        YYRoomTile3* pTileEntry = (pTileOffsets[i] != 0)
            ? (YYRoomTile3*)(g_pWADBaseAddress + pTileOffsets[i])
            : NULL;
        pDstTilePtrs[i] = pTileEntry;
    }
    r_pTiles = pCopyTiles;

    // Room layers (GMS2 / room version >= 2)
    if (roomVersion >= 2)
    {
        YYRoom2*      pRoom2  = (YYRoom2*)_pRoom;
        YYRoomLayers* pLayers = (pRoom2->pLayers != 0)
            ? (YYRoomLayers*)(g_pWADBaseAddress + pRoom2->pLayers)
            : NULL;
        CLayerManager::BuildRoomLayers(this, pLayers);
    }

    return true;
}

// ============================================================================
// CRoom::Serialise & CRoom::DeSerialise
// ============================================================================

void CRoom::Serialise(IBuffer* _buffer)
{
    if (r_physicsWorld)
    {
        Error_Show("ERROR: game_save unavailable for rooms using physics", true);
    }

    _buffer->Write(r_caption);
    WriteBufferS32(_buffer, r_width);
    WriteBufferS32(_buffer, r_height);
    WriteBufferS32(_buffer, r_speed);
    WriteBufferBoolAsS32(_buffer, r_persistent);
    WriteBufferU32(_buffer, r_color);
    WriteBufferBoolAsS32(_buffer, r_showcolor);
    _buffer->Write(r_code);

    for (int i = 0; i < MAX_BACKGROUND; ++i)
    {
        r_background[i]->Serialise(_buffer);
    }

    WriteBufferBoolAsS32(_buffer, r_enableviews);

    for (int i = 0; i < MAX_VIEW; ++i)
    {
        r_view[i]->Serialise(_buffer);
    }

    WriteBufferS32(_buffer, r_tnumb);
    for (int i = 0; i < r_tnumb; ++i)
    {
        r_tile.Array[i].Serialise(_buffer);
    }

    WriteBufferS32(_buffer, m_Layers.m_Count);
    for (CLayer* pLayer = m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
    {
        pLayer->Serialize(_buffer);
    }

    WriteBufferS32(_buffer, m_Active.m_Count);
    for (CInstance* pInst = m_Active.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
    {
        pInst->Serialise(_buffer);
    }

    WriteBufferS32(_buffer, m_Deactive.m_Count);
    for (CInstance* pInst = m_Deactive.m_pFirst; pInst != NULL; pInst = pInst->m_pNext)
    {
        pInst->Serialise(_buffer);
    }
}

void CRoom::DeSerialise(IBuffer* _buffer, bool _fCurrentRoom)
{
    r_caption = _buffer->ReadString();

    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    r_width = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    r_height = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    r_speed = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    r_persistent = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_U32, &_buffer->m_Val);
    r_color = YYGetUint32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    r_showcolor = YYGetBool(&_buffer->m_Val, 0);

    r_code = _buffer->ReadString();

    for (int i = 0; i < MAX_BACKGROUND; ++i)
    {
        r_background[i]->DeSerialise(_buffer);
    }

    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    r_enableviews = YYGetBool(&_buffer->m_Val, 0);

    for (int i = 0; i < MAX_VIEW; ++i)
    {
        r_view[i]->DeSerialise(_buffer);
    }

    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    int numTiles = YYGetInt32(&_buffer->m_Val, 0);
    r_tile.setLength(numTiles);
    for (int i = 0; i < numTiles; ++i)
    {
        RTile tmpTile;
        tmpTile.DeSerialise(_buffer);
        int savedID = tmpTile.id;
        int idx     = AddTile(&tmpTile);
        r_tile.Array[idx].id = savedID;
        --room_maxtileid;
    }

    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    int numLayers = YYGetInt32(&_buffer->m_Val, 0);
    for (int i = 0; i < numLayers; ++i)
    {
        CLayerManager::DeSerializeLayer(this, _buffer);
    }

    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    int numActive = YYGetInt32(&_buffer->m_Val, 0);
    for (int i = 0; i < numActive; ++i)
    {
        CInstance* pInst = new CInstance(0.0f, 0.0f, 0, 0, false);
        pInst->DeSerialise(_buffer, _fCurrentRoom);
        m_Active.Add(pInst);
        if (_fCurrentRoom)
        {
            CInstance::ms_ID2Instance.Add((unsigned int)pInst->i_id, pInst);
            CLayerManager::AddInstance(this, pInst);
        }
    }

    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    int numDeactive = YYGetInt32(&_buffer->m_Val, 0);
    for (int i = 0; i < numDeactive; ++i)
    {
        CInstance* pInst = new CInstance(0.0f, 0.0f, 0, 0, false);
        pInst->DeSerialise(_buffer, _fCurrentRoom);
        m_Deactive.AddLast(pInst);
        if (_fCurrentRoom)
        {
            CInstance::ms_ID2Instance.Add((unsigned int)pInst->i_id, pInst);
            CLayerManager::AddInstance(this, pInst);
        }
    }
}

// ============================================================================
// CRoom Storage Instance / Tile Helpers
// ============================================================================

int CRoom::AddTileToStorage(int _background, int _xo, int _yo, int _w, int _h, int _x, int _y, int _depth, float _xscale, float _yscale, uint32 _blend)
{
    YYRoomTiles* pOld     = r_pTiles;
    int          oldCount = pOld->count;
    size_t       newSize  = sizeof(YYRoomTiles) + (size_t)(oldCount + 1) * (sizeof(YYRoomTile3*) + sizeof(YYRoomTile3));
    YYRoomTiles* pNew     = (YYRoomTiles*)MemoryManager::Alloc(newSize, __FILE__, __LINE__, true);

    YYRoomTile3** pNewPtrs = (YYRoomTile3**)(pNew + 1);
    YYRoomTile3*  pNewData = (YYRoomTile3*)(pNewPtrs + oldCount + 1);

    if (oldCount > 0)
    {
        YYRoomTile3** pOldPtrs = (YYRoomTile3**)(pOld + 1);
        for (int i = 0; i < oldCount; ++i)
        {
            YYRoomTile3* pSrc = pOldPtrs[i];
            if (pSrc != NULL)
            {
                pNewPtrs[i] = &pNewData[i];
                pNewData[i] = *pSrc;
            }
            else
            {
                pNewPtrs[i] = NULL;
            }
        }
    }

    pNew->count = oldCount;
    MemoryManager::Free(pOld);
    r_pTiles = pNew;

    YYRoomTile3* pAdded = &pNewData[oldCount];
    pNewPtrs[oldCount]  = pAdded;

    pAdded->id     = ++room_maxtileid;
    pAdded->index  = _background;
    pAdded->xo     = _xo;
    pAdded->yo     = _yo;
    pAdded->w      = _w;
    pAdded->h      = _h;
    pAdded->x      = _x;
    pAdded->y      = _y;
    pAdded->depth  = _depth;
    pAdded->scaleX = _xscale;
    pAdded->scaleY = _yscale;
    pAdded->colour = (int32)_blend;

    ++pNew->count;
    return pAdded->id;
}

void CRoom::ClearStorageTiles()
{
    MemoryManager::Free(r_pTiles);
    YYRoomTiles* pNew = (YYRoomTiles*)MemoryManager::Alloc(sizeof(YYRoomTiles), __FILE__, __LINE__, true);
    pNew->count = 0;
    r_pTiles    = pNew;
}

int CRoom::AddInstanceToStorage(float _x, float _y, int _objectind)
{
    YYRoomInstances* pOld = r_pInstances;
    YYRoomInstances* pNew = NULL;
    int              oldCount = 0;

    if (pOld != NULL)
    {
        oldCount = pOld->count;
        size_t newSize = sizeof(YYRoomInstances) + (size_t)(oldCount + 1) * (sizeof(YYRoomInstance5*) + sizeof(YYRoomInstance5));
        pNew = (YYRoomInstances*)MemoryManager::Alloc(newSize, __FILE__, __LINE__, true);

        YYRoomInstance5** pNewPtrs = (YYRoomInstance5**)(pNew + 1);
        YYRoomInstance5*  pNewData = (YYRoomInstance5*)(pNewPtrs + oldCount + 1);

        if (oldCount > 0)
        {
            YYRoomInstance5** pOldPtrs = (YYRoomInstance5**)(pOld + 1);
            for (int i = 0; i < oldCount; ++i)
            {
                YYRoomInstance5* pSrc = pOldPtrs[i];
                if (pSrc != NULL)
                {
                    pNewPtrs[i] = &pNewData[i];
                    pNewData[i] = *pSrc;
                }
                else
                {
                    pNewPtrs[i] = NULL;
                }
            }
        }

        pNew->count = oldCount;
        MemoryManager::Free(pOld);
    }
    else
    {
        size_t initSize = sizeof(YYRoomInstances) + sizeof(YYRoomInstance5*) + sizeof(YYRoomInstance5);
        pNew = (YYRoomInstances*)MemoryManager::Alloc(initSize, __FILE__, __LINE__, true);
        pNew->count = 0;
    }

    r_pInstances = pNew;

    YYRoomInstance5** pNewPtrs = (YYRoomInstance5**)(pNew + 1);
    YYRoomInstance5*  pNewData = (YYRoomInstance5*)(pNewPtrs + oldCount + 1);
    YYRoomInstance5*  pAdded   = &pNewData[oldCount];
    pNewPtrs[oldCount]         = pAdded;

    pAdded->id       = ++room_maxid;
    pAdded->index    = _objectind;
    pAdded->x        = (int32)_x;
    pAdded->y        = (int32)_y;
    pAdded->rotation = 0.0f;
    pAdded->scaleX   = 1.0f;
    pAdded->scaleY   = 1.0f;
    pAdded->colour   = -1;
    pAdded->pCode    = 0;
    pAdded->pPreCode = 0;

    ++pNew->count;
    return pAdded->id;
}

void CRoom::ClearStorageInstances()
{
}

// ============================================================================
// CRoom Instance Management
// ============================================================================

CInstance* CRoom::AddInstance(float x, float y, int objectind)
{
    CInstance* pInst = new CInstance(x, y, ++room_maxid, objectind, true);
    pInst->CreatePhysicsBody(this);
    m_Active.Add(pInst);
    CInstance::ms_ID2Instance.Add((unsigned int)pInst->i_id, pInst);
    CLayerManager::AddInstance(this, pInst);
    CollisionInsert(pInst);
    return pInst;
}

CInstance* CRoom::AddInstance(float x, float y, int depth, int objectind)
{
    CInstance* pInst = new CInstance(x, y, ++room_maxid, objectind, true);
    pInst->i_depth = (float)depth;
    pInst->CreatePhysicsBody(this);
    m_Active.Add(pInst);
    CInstance::ms_ID2Instance.Add((unsigned int)pInst->i_id, pInst);
    CLayerManager::AddInstance(this, pInst);
    CollisionInsert(pInst);
    return pInst;
}

CInstance* CRoom::AddInstance(float x, float y, CLayer* _pLayer, int objectind)
{
    if (_pLayer == NULL)
    {
        return NULL;
    }

    CInstance* pInst = new CInstance(x, y, ++room_maxid, objectind, true);
    pInst->i_depth = (float)_pLayer->m_depth;
    pInst->CreatePhysicsBody(this);
    m_Active.Add(pInst);
    CInstance::ms_ID2Instance.Add((unsigned int)pInst->i_id, pInst);
    CLayerManager::AddInstanceToLayer(this, _pLayer, pInst);
    CollisionInsert(pInst);
    return pInst;
}

void CRoom::AddInstance(CInstance* _pInstance)
{
    m_Active.Add(_pInstance);
    CInstance::ms_ID2Instance.Add((unsigned int)_pInstance->i_id, _pInstance);
    CLayerManager::AddInstance(this, _pInstance);
    CollisionInsert(_pInstance);
}

void CRoom::ClearInstances()
{
    if (CInstance::ms_ID2Instance.m_pHashingTable == NULL)
    {
        m_Active.m_Count  = 0;
        m_Active.m_pLast  = NULL;
        m_Active.m_pFirst = NULL;
        return;
    }

    CInstance* pInst = m_Active.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->m_pNext;
        CLayerManager::RemoveInstance(this, pInst);
        CInstance::ms_ID2Instance.Delete(pInst->i_id, eDelete_none);
        m_Active.Delete(pInst, eDelete_delete);

        g_InstanceChangeDepth.Delete(pInst);
        g_InstanceChangeArray.Delete(pInst);
        g_InstanceActivateDeactive.Delete(pInst);

        pInst = pNext;
    }

    m_Active.m_Count  = 0;
    m_Active.m_pLast  = NULL;
    m_Active.m_pFirst = NULL;
}

void CRoom::ClearDeactiveInstances()
{
    if (CInstance::ms_ID2Instance.m_pHashingTable == NULL)
    {
        m_Deactive.m_Count  = 0;
        m_Deactive.m_pLast  = NULL;
        m_Deactive.m_pFirst = NULL;
        return;
    }

    CInstance* pInst = m_Deactive.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->m_pNext;
        CLayerManager::RemoveInstance(this, pInst);
        CInstance::ms_ID2Instance.Delete(pInst->i_id, eDelete_none);
        m_Deactive.Delete(pInst, eDelete_delete);
        pInst = pNext;
    }

    m_Deactive.m_Count  = 0;
    m_Deactive.m_pLast  = NULL;
    m_Deactive.m_pFirst = NULL;
}

void CRoom::RemoveDeadInstance(CInstance* _pInst)
{
    for (CInstance* pCurr = m_Deactive.m_pFirst; pCurr != NULL; )
    {
        CInstance* pNext = pCurr->m_pNext;
        if (pCurr == _pInst)
        {
            m_Deactive.Remove(_pInst);
        }
        pCurr = pNext;
    }

    for (CInstance* pCurr = m_Active.m_pFirst; pCurr != NULL; )
    {
        CInstance* pNext = pCurr->m_pNext;
        if (pCurr == _pInst)
        {
            m_Active.Delete(_pInst, eDelete_none);
        }
        pCurr = pNext;
    }
}

void CRoom::CleanPersistent()
{
    CInstance* pInst = m_Active.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->m_pNext;
        if (pInst->i_persistent)
        {
            Perform_Event(pInst, pInst, EVENT_CLEAN_UP, 0);
        }
        pInst = pNext;
    }
}

void CRoom::RemoveMarked()
{
    int markedCount = CInstance::ms_markedCount;
    if (option_use_fast_collision && markedCount >= 251)
    {
        if (g_tree != NULL)
        {
            delete g_tree;
        }
        g_tree = NULL;
    }

    CInstance* pInst = m_Active.m_pFirst;
    while (pInst != NULL)
    {
        CInstance* pNext = pInst->m_pNext;
        if (pInst->i_marked)
        {
            g_InstanceChangeDepth.Delete(pInst);
            DeleteInstance(pInst);
        }
        pInst = pNext;
    }

    if (option_use_fast_collision && markedCount >= 251)
    {
        RebuildTree();
    }

    CInstance::ms_markedCount = 0;
}

void CRoom::UpdateActive()
{
    // Move reactivated instances from m_Deactive to m_Active
    for (CInstance* pInst = m_Deactive.m_pFirst; pInst != NULL; )
    {
        CInstance* pNext = pInst->m_pNext;
        if (!pInst->i_deactivated)
        {
            m_Deactive.Remove(pInst);
            m_Active.Add(pInst);
            pInst->m_pObject->AddInstance(pInst);
        }
        pInst = pNext;
    }

    // Move deactivated instances from m_Active to m_Deactive
    for (CInstance* pInst = m_Active.m_pFirst; pInst != NULL; )
    {
        CInstance* pNext = pInst->m_pNext;
        if (pInst->i_deactivated)
        {
            m_Active.Delete(pInst, eDelete_none);
            m_Deactive.AddLast(pInst);
            pInst->m_pObject->RemoveInstance(pInst);
        }
        pInst = pNext;
    }
}

// ============================================================================
// CRoom::UpdateLayers & CRoom::ScrollBackground
// ============================================================================

void CRoom::UpdateLayers()
{
    if (!g_isZeus)
    {
        return;
    }

    for (CLayer* pLayer = m_Layers.m_pFirst; pLayer != NULL; pLayer = pLayer->m_pNext)
    {
        double fps = pLayer->m_timer.GetFPS();
        pLayer->m_xoffset += pLayer->m_hspeed;
        pLayer->m_yoffset += pLayer->m_vspeed;

        float fFps = (float)fps;
        for (CLayerElementBase* pEl = pLayer->m_elements.m_pFirst; pEl != NULL; pEl = pEl->m_pNext)
        {
            switch (pEl->m_type)
            {
            case eLayerElementType_Background:
            {
                CLayerBackgroundElement* pBackEl = (CLayerBackgroundElement*)pEl;
                CBackGM2* pBack = pBackEl->m_pBackground;
                if (pBack != NULL)
                {
                    if (pBack->speed_type == 1)
                    {
                        pBack->image_index += pBack->image_speed;
                    }
                    else if (fps != 0.0)
                    {
                        pBack->image_index += pBack->image_speed / fFps;
                    }

                    float numFrames = (float)_GetSpriteFrames(pBack->index);
                    if (pBack->image_index >= numFrames)
                    {
                        pBack->image_index -= numFrames;
                    }
                    else if (pBack->image_index < 0.0f)
                    {
                        pBack->image_index += numFrames;
                    }
                }
                break;
            }
            case eLayerElementType_Instance:
            {
                CLayerInstanceElement* pInstEl = (CLayerInstanceElement*)pEl;
                if (pInstEl->m_pInstance != NULL && pInstEl->m_pInstance->i_deactivated)
                {
                    // Deactivated instances are sorted to the tail of the layer
                    goto next_layer;
                }
                break;
            }
            case eLayerElementType_Sprite:
            {
                CLayerSpriteElement* pSprEl = (CLayerSpriteElement*)pEl;
                if (pSprEl->m_speedType == 1)
                {
                    pSprEl->m_imageIndex += pSprEl->m_imageSpeed;
                }
                else if (fps != 0.0)
                {
                    pSprEl->m_imageIndex += pSprEl->m_imageSpeed / fFps;
                }

                float numFrames = (float)_GetSpriteFrames(pSprEl->m_spriteIndex);
                if (pSprEl->m_imageIndex >= numFrames)
                {
                    pSprEl->m_imageIndex -= numFrames;
                }
                else if (pSprEl->m_imageIndex < 0.0f)
                {
                    pSprEl->m_imageIndex += numFrames;
                }
                break;
            }
            case eLayerElementType_Tilemap:
            {
                CLayerTilemapElement* pMapEl = (CLayerTilemapElement*)pEl;
                CBackground* pBack = Background_Data(pMapEl->m_backgroundIndex);
                if (pBack != NULL)
                {
                    pMapEl->m_frame = (float)((double)pMapEl->m_frame + (1000000.0 / (double)pBack->GetFrameLengthMicroSeconds()) / fps);
                    pMapEl->m_frame = fmodf(pMapEl->m_frame, (float)pBack->GetFrameCount());
                }
                break;
            }
            default:
                break;
            }
        }
    next_layer:
        ;
    }
}

void CRoom::ScrollBackground()
{
    for (int i = 0; i < MAX_BACKGROUND; ++i)
    {
        if (r_background[i] != NULL)
        {
            r_background[i]->x += r_background[i]->hspeed;
            r_background[i]->y += r_background[i]->vspeed;
        }
    }
}

// ============================================================================
// CRoom Legacy Tile Management
// ============================================================================

int CRoom::AddTile(RTile* val)
{
    if (r_tnumb >= r_tile.Length)
    {
        r_tile.setLength(r_tnumb + 10);
    }

    int idx = r_tnumb++;
    r_tile.Array[idx] = *val;
    ++room_maxtileid;
    r_tile.Array[idx].id = room_maxtileid;
    r_lasttile = idx;
    return idx;
}

void CRoom::ClearTiles()
{
    r_tile.setLength(0);
    r_tnumb    = 0;
    r_lasttile = -1;
}

int CRoom::FindTile(int id)
{
    if (r_lasttile >= 0 && r_lasttile < r_tnumb && r_tile.Array[r_lasttile].id == id)
    {
        return r_lasttile;
    }

    for (int i = 0; i < r_tnumb; ++i)
    {
        if (r_tile.Array[i].id == id)
        {
            r_lasttile = i;
            return i;
        }
    }

    return -1;
}

void CRoom::DeleteTile(int ind)
{
    if (ind < 0 || ind >= r_tnumb)
    {
        return;
    }

    for (int i = ind; i < r_tnumb - 1; ++i)
    {
        r_tile.Array[i] = r_tile.Array[i + 1];
    }

    --r_tnumb;
    if (r_tnumb == 0)
    {
        r_tile.setLength(0);
    }
}

void CRoom::SortTiles()
{
    // Early-out if already sorted in descending depth order
    bool sorted = true;
    for (int i = 0; i < r_tnumb - 1; ++i)
    {
        if (r_tile.Array[i + 1].depth > r_tile.Array[i].depth)
        {
            sorted = false;
            break;
        }
    }
    if (sorted)
    {
        return;
    }

    // Insertion sort in descending depth order
    for (int i = 1; i < r_tnumb; ++i)
    {
        for (int j = i; j > 0; --j)
        {
            if (r_tile.Array[j].depth <= r_tile.Array[j - 1].depth)
            {
                break;
            }
            RTile temptile      = r_tile.Array[j];
            r_tile.Array[j]     = r_tile.Array[j - 1];
            r_tile.Array[j - 1] = temptile;
        }
    }
}

void CRoom::HideTilesDepth(float depth)
{
    for (int i = 0; i < r_tnumb; ++i)
    {
        if (r_tile.Array[i].depth == depth)
        {
            r_tile.Array[i].visible = false;
        }
    }
}

void CRoom::ShowTilesDepth(float depth)
{
    for (int i = 0; i < r_tnumb; ++i)
    {
        if (r_tile.Array[i].depth == depth)
        {
            r_tile.Array[i].visible = true;
        }
    }
}

void CRoom::DeleteTilesDepth(float depth)
{
    int writeIdx = 0;
    for (int i = 0; i < r_tnumb; ++i)
    {
        if (r_tile.Array[i].depth != depth)
        {
            r_tile.Array[writeIdx++] = r_tile.Array[i];
        }
    }

    r_tnumb = writeIdx;
    if (r_tnumb == 0)
    {
        r_tile.setLength(0);
    }
}

void CRoom::ShiftTilesDepth(float depth, float x, float y)
{
    for (int i = 0; i < r_tnumb; ++i)
    {
        if (r_tile.Array[i].depth == depth)
        {
            r_tile.Array[i].x += x;
            r_tile.Array[i].y += y;
        }
    }
}

int CRoom::FindTileAtDepth(float depth, float x, float y)
{
    float bestDistSq = 3.4028235e38f;
    int   bestIdx    = -1;

    for (int i = 0; i < r_tnumb; ++i)
    {
        const RTile& tile = r_tile.Array[i];
        if (tile.depth == depth)
        {
            float x0 = tile.x;
            float y0 = tile.y;
            float x1 = x0 + (float)tile.w * tile.xscale;
            float y1 = y0 + (float)tile.h * tile.yscale;

            float minX = fminf(x1, x0);
            float maxX = fmaxf(x0, x1);
            float minY = fminf(y1, y0);
            float maxY = fmaxf(y0, y1);

            if (x >= minX && x < maxX && y >= minY && y < maxY)
            {
                float cx = (minX + maxX) * 0.5f - x;
                float cy = (minY + maxY) * 0.5f - y;
                float distSq = cx * cx + cy * cy;
                if (distSq < bestDistSq)
                {
                    bestDistSq = distSq;
                    bestIdx    = i;
                }
            }
        }
    }

    if (bestIdx != -1)
    {
        r_lasttile = r_tnumb;
        return bestIdx;
    }

    return -1;
}

void CRoom::DeleteTilesAtDepth(float depth, float x, float y)
{
    int writeIdx = 0;
    for (int i = 0; i < r_tnumb; ++i)
    {
        const RTile& tile = r_tile.Array[i];
        bool remove = false;
        if (tile.depth == depth)
        {
            float x0 = tile.x;
            float y0 = tile.y;
            float x1 = x0 + (float)tile.w * tile.xscale;
            float y1 = y0 + (float)tile.h * tile.yscale;

            float minX = fminf(x1, x0);
            float maxX = fmaxf(x0, x1);
            float minY = fminf(y1, y0);
            float maxY = fmaxf(y0, y1);

            if (x >= minX && x < maxX && y >= minY && y < maxY)
            {
                remove = true;
            }
        }

        if (!remove)
        {
            r_tile.Array[writeIdx++] = r_tile.Array[i];
        }
    }

    r_tnumb = writeIdx;
    if (r_tnumb == 0)
    {
        r_tile.setLength(0);
    }
}

void CRoom::ChangeTilesDepth(float olddepth, float newdepth)
{
    for (int i = 0; i < r_tnumb; ++i)
    {
        if (r_tile.Array[i].depth == olddepth)
        {
            r_tile.Array[i].depth = newdepth;
        }
    }
}

// ============================================================================
// CRoom::Debug
// ============================================================================

void CRoom::Debug()
{
    dbg_csol.Output("Dump active list\n");
    int count = 0;
    for (CInstance* pInst = m_Active.m_pFirst; pInst != NULL && count < 1000; pInst = pInst->m_pNext, ++count)
    {
        dbg_csol.Output("0x%p\t%f\t%s\n", pInst, pInst->i_depth, pInst->m_pObject->GetName());
    }
}
