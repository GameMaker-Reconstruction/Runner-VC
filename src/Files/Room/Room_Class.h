#ifndef __ROOM_CLASS_H__
#define __ROOM_CLASS_H__

// ============================================================================
// Files/Room/Room_Class.h
// Defines room geometry, view/background/tile descriptors, room layer and
// layer element hierarchy, and CRoom.
// ============================================================================

#include <stddef.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Platform/LinkedList.h"
#include "Platform/OLinkedList.h"
#include "Files/Platform/cARRAY_STRUCTURE.h"
#include "Files/Support/yoyo_unordered_hash.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Instance/Instance_Class.h"

#include "Files/Support/Support_Timing.h"
#include "Files/Buffer/IBuffer.h"

// Fallback CTimingSource (36 bytes, Files/Support/Support_Timing.h:19).
// Variable_BuiltIn.cpp defines its own fallback CTimingSource before including
// Room_Class.h when Support_Timing.h is absent, so skip if already provided.

// Forward declarations for Layer 3+ peer types
class IBuffer;
class CStream;
class CCode;
class CPhysicsWorld;
struct YYRoom;
struct YYRoomTiles;
struct YYRoomInstances;
struct YYRoomLayers;
class CLayer;

// ============================================================================
// Constants & typedefs (Files/Room/Room_Class.h)
// ============================================================================

typedef unsigned int TColor;

const int MAX_BACKGROUND = 8;
const int MAX_VIEW       = 8;

const int          TileRotate_Shift      = 30;
const int          TileFlip_Shift        = 29;
const int          TileMirror_Shift      = 28;
const int          TileInherit_Mask      = (int)0x80000000;
const int          TileFlip_Mask         = 0x20000000;
const int          TileMirror_Mask       = 0x10000000;
const int          TileRotate_Mask       = 0x40000000;
const int          TileScaleRot_Mask     = 0x70000000;
const int          TileIndex_Shift       = 0;
const unsigned int TileIndex_ShiftedMask = 0x7FFFFU;
const int          TileIndex_Mask        = 0x7FFFF;

// Helper exported by Room_Class.cpp to test whether a pointer lies inside the WAD image
bool MemoryInWad(void* _pAddress);

// ============================================================================
// ELayerElementType (Files/Room/Room_Class.h:263, size=4)
// ============================================================================

enum ELayerElementType
{
    eLayerElementType_Undefined      = 0,
    eLayerElementType_Background     = 1,
    eLayerElementType_Instance       = 2,
    eLayerElementType_OldTilemap     = 3,
    eLayerElementType_Sprite         = 4,
    eLayerElementType_Tilemap        = 5,
    eLayerElementType_ParticleSystem = 6,
    eLayerElementType_Tile           = 7,
};

// ============================================================================
// RTile (Files/Room/Room_Class.h:40, sizeof == 56)
// ============================================================================

struct RTile
{
    float x;
    float y;
    int   index;
    int   xo;
    int   yo;
    int   w;
    int   h;
    float depth;
    int   id;
    float xscale;
    float yscale;
    int   blend;
    float alpha;
    bool  visible;

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer);
};

// ============================================================================
// CBackGM (Files/Room/Room_Class.h:89, sizeof == 44)
// ============================================================================

struct CBackGM
{
    bool  visible;
    bool  foreground;
    int   index;
    float x;
    float y;
    bool  htiled;
    bool  vtiled;
    float hspeed;
    float vspeed;
    float xscale;
    float yscale;
    int   blend;
    float alpha;

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer);
};

// ============================================================================
// CBackGM2 (Files/Room/Room_Class.h:137, sizeof == 44)
// ============================================================================

struct CBackGM2
{
    bool  visible;
    bool  foreground;
    int   index;
    bool  htiled;
    bool  vtiled;
    float xscale;
    float yscale;
    bool  stretch;
    int   blend;
    float alpha;
    float image_index;
    float image_speed;
    int   speed_type;

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer);
};

// ============================================================================
// CViewGM (Files/Room/Room_Class.h:200, sizeof == 68)
// ============================================================================

struct CViewGM
{
    bool  visible;
    float xview;
    float yview;
    float wview;
    float hview;
    int   xport;
    int   yport;
    int   wport;
    int   hport;
    float angle;
    int   hborder;
    int   vborder;
    int   hspeed;
    int   vspeed;
    int   index;
    int   SurfaceID;
    int   cameraID;

    CViewGM()
    {
        SurfaceID = -1;
        cameraID  = -1;
    }

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer);
};

// ============================================================================
// CLayerElementBase (Files/Room/Room_Class.h:279, sizeof == 28)
// ============================================================================

class CLayerElementBase
{
public:
    int                m_type;
    int                m_id;
    bool               m_bRuntimeDataInitialised;
    char*              m_pName;
    CLayer*            m_pLayer;
    CLayerElementBase* m_pNext;
    CLayerElementBase* m_pPrev;

    CLayerElementBase* GetNext() { return m_pNext; }
    void               SetNext(CLayerElementBase* _pNext) { m_pNext = _pNext; }
    CLayerElementBase* GetPrev() { return m_pPrev; }
    void               SetPrev(CLayerElementBase* _pPrev) { m_pPrev = _pPrev; }

    CLayerElementBase()
    {
        m_type                    = eLayerElementType_Undefined;
        m_id                      = -1;
        m_bRuntimeDataInitialised = false;
        m_pName                   = NULL;
        m_pLayer                  = NULL;
        m_pNext                   = NULL;
        m_pPrev                   = NULL;
    }
};

// ============================================================================
// CLayerBackgroundElement (Files/Room/Room_Class.h:307, sizeof == 32)
// ============================================================================

class CLayerBackgroundElement : public CLayerElementBase
{
public:
    CBackGM2* m_pBackground;

    CLayerBackgroundElement()
    {
        m_type        = eLayerElementType_Background;
        m_pBackground = NULL;
    }

    CLayerBackgroundElement* GetNext() { return (CLayerBackgroundElement*)m_pNext; }
    CLayerBackgroundElement* GetPrev() { return (CLayerBackgroundElement*)m_pPrev; }
};

// ============================================================================
// CLayerInstanceElement (Files/Room/Room_Class.h:315, sizeof == 36)
// ============================================================================

class CLayerInstanceElement : public CLayerElementBase
{
public:
    int        m_instanceID;
    CInstance* m_pInstance;

    CLayerInstanceElement()
    {
        m_type       = eLayerElementType_Instance;
        m_instanceID = -1;
        m_pInstance  = NULL;
    }

    CLayerInstanceElement* GetNext() { return (CLayerInstanceElement*)m_pNext; }
    CLayerInstanceElement* GetPrev() { return (CLayerInstanceElement*)m_pPrev; }
};

// ============================================================================
// CTileSlab (Files/Room/Room_Class.h:326, sizeof == 1804)
// ============================================================================

class CTileSlab
{
public:
    RTile      m_Tiles[32];
    int        m_nTilesUsed;
    CTileSlab* m_pNext;
    CTileSlab* m_pPrev;

    CTileSlab* GetNext() { return m_pNext; }
    void       SetNext(CTileSlab* _pNext) { m_pNext = _pNext; }
    CTileSlab* GetPrev() { return m_pPrev; }
    void       SetPrev(CTileSlab* _pPrev) { m_pPrev = _pPrev; }

    CTileSlab()
    {
        m_nTilesUsed = 0;
        m_pNext      = NULL;
        m_pPrev      = NULL;
    }
};

// ============================================================================
// CLayerOldTilemapElement (Files/Room/Room_Class.h:344, sizeof == 52)
// ============================================================================

class CLayerOldTilemapElement : public CLayerElementBase
{
public:
    YYRoomTiles*          m_pTileData;
    int                   m_nNumTiles;
    LinkedList<CTileSlab> m_tiles;

    CLayerOldTilemapElement()
    {
        m_type      = eLayerElementType_OldTilemap;
        m_pTileData = NULL;
        m_nNumTiles = 0;
    }

    CLayerOldTilemapElement* GetNext() { return (CLayerOldTilemapElement*)m_pNext; }
    CLayerOldTilemapElement* GetPrev() { return (CLayerOldTilemapElement*)m_pPrev; }
};

// ============================================================================
// CLayerSpriteElement (Files/Room/Room_Class.h:358, sizeof == 72)
// ============================================================================

class CLayerSpriteElement : public CLayerElementBase
{
public:
    int          m_spriteIndex;
    float        m_imageIndex;
    float        m_imageSpeed;
    int          m_speedType;
    float        m_imageScaleX;
    float        m_imageScaleY;
    float        m_imageAngle;
    unsigned int m_imageBlend;
    float        m_imageAlpha;
    float        m_x;
    float        m_y;

    CLayerSpriteElement()
    {
        m_type        = eLayerElementType_Sprite;
        m_spriteIndex = -1;
        m_imageIndex  = 0.0f;
        m_imageSpeed  = 1.0f;
        m_speedType   = 0;
        m_imageScaleX = 1.0f;
        m_imageScaleY = 1.0f;
        m_imageAngle  = 0.0f;
        m_imageBlend  = 0xFFFFFFFFU;
        m_imageAlpha  = 1.0f;
        m_x           = 0.0f;
        m_y           = 0.0f;
    }

    CLayerSpriteElement* GetNext() { return (CLayerSpriteElement*)m_pNext; }
    CLayerSpriteElement* GetPrev() { return (CLayerSpriteElement*)m_pPrev; }
};

// ============================================================================
// CLayerTileElement (Files/Room/Room_Class.h:377, sizeof == 80)
// ============================================================================

class CLayerTileElement : public CLayerElementBase
{
public:
    bool         m_visible;
    int          m_index;
    float        m_x;
    float        m_y;
    int          m_w;
    int          m_h;
    float        m_imageScaleX;
    float        m_imageScaleY;
    float        m_imageAngle;
    unsigned int m_imageBlend;
    float        m_imageAlpha;
    int          m_xo;
    int          m_yo;

    CLayerTileElement()
    {
        m_type        = eLayerElementType_Tile;
        m_visible     = true;
        m_index       = -1;
        m_x           = 0.0f;
        m_y           = 0.0f;
        m_w           = 0;
        m_h           = 0;
        m_imageScaleX = 1.0f;
        m_imageScaleY = 1.0f;
        m_imageAngle  = 0.0f;
        m_imageBlend  = 0xFFFFFFFFU;
        m_imageAlpha  = 1.0f;
        m_xo          = 0;
        m_yo          = 0;
    }

    CLayerTileElement* GetNext() { return (CLayerTileElement*)m_pNext; }
    CLayerTileElement* GetPrev() { return (CLayerTileElement*)m_pPrev; }
};

// ============================================================================
// CLayerTilemapElement (Files/Room/Room_Class.h:420, sizeof == 60)
// ============================================================================

class CLayerTilemapElement : public CLayerElementBase
{
public:
    int           m_backgroundIndex;
    float         m_x;
    float         m_y;
    int           m_mapWidth;
    int           m_mapHeight;
    float         m_frame;
    unsigned int* m_pTiles;
    unsigned int  m_tiledataMask;

    CLayerTilemapElement()
    {
        m_type            = eLayerElementType_Tilemap;
        m_backgroundIndex = -1;
        m_x               = 0.0f;
        m_y               = 0.0f;
        m_mapWidth        = 0;
        m_mapHeight       = 0;
        m_frame           = 0.0f;
        m_pTiles          = NULL;
        m_tiledataMask    = 0x7FFFFFFFU;
    }

    void Resize(int _newWidth, int _newHeight);

    CLayerTilemapElement* GetNext() { return (CLayerTilemapElement*)m_pNext; }
    CLayerTilemapElement* GetPrev() { return (CLayerTilemapElement*)m_pPrev; }
};

// ============================================================================
// CLayerParticleElement (Files/Room/Room_Class.h:450, sizeof == 32)
// ============================================================================

class CLayerParticleElement : public CLayerElementBase
{
public:
    int m_systemID;

    CLayerParticleElement()
    {
        m_type     = eLayerElementType_ParticleSystem;
        m_systemID = -1;
    }

    CLayerParticleElement* GetNext() { return (CLayerParticleElement*)m_pNext; }
    CLayerParticleElement* GetPrev() { return (CLayerParticleElement*)m_pPrev; }
};

// ============================================================================
// CLayer (Files/Room/Room_Class.h:459, sizeof == 104)
// ============================================================================

class CLayer
{
public:
    int                           m_id;
    int                           m_depth;
    float                         m_xoffset;
    float                         m_yoffset;
    float                         m_hspeed;
    float                         m_vspeed;
    bool                          m_visible;
    bool                          m_deleting;
    bool                          m_dynamic;
    char*                         m_pName;
    int                           m_beginScriptID;
    int                           m_endScriptID;
    int                           m_shaderID;
    CTimingSource                 m_timer;
    LinkedList<CLayerElementBase> m_elements;
    CLayer*                       m_pNext;
    CLayer*                       m_pPrev;

    CLayer()
    {
        m_id            = -1;
        m_depth         = 0;
        m_xoffset       = 0.0f;
        m_yoffset       = 0.0f;
        m_hspeed        = 0.0f;
        m_vspeed        = 0.0f;
        m_visible       = true;
        m_deleting      = false;
        m_dynamic       = false;
        m_pName         = NULL;
        m_beginScriptID = -1;
        m_endScriptID   = -1;
        m_shaderID      = -1;
        m_pNext         = NULL;
        m_pPrev         = NULL;
    }

    ~CLayer()
    {
        if (!MemoryInWad(m_pName))
        {
            MemoryManager::Free(m_pName);
        }
        m_pName = NULL;
    }

    CLayer* GetNext() { return m_pNext; }
    void    SetNext(CLayer* _pNext) { m_pNext = _pNext; }
    CLayer* GetPrev() { return m_pPrev; }
    void    SetPrev(CLayer* _pPrev) { m_pPrev = _pPrev; }

    void Serialize(IBuffer* _buffer);
};

// ============================================================================
// CRoom (Files/Room/Room_Class.h:512, sizeof == 292)
// ============================================================================

class CRoom
{
public:
    int                                    r_lasttile;
    CRoom*                                 instance_handle;
    String                                 r_caption;
    int                                    r_speed;
    int                                    r_width;
    int                                    r_height;
    bool                                   r_persistent;
    TColor                                 r_color;
    bool                                   r_showcolor;
    CBackGM*                               r_background[MAX_BACKGROUND];
    bool                                   r_enableviews;
    bool                                   r_clearscreen;
    bool                                   r_cleardisplaybuffer;
    CViewGM*                               r_view[MAX_VIEW];
    String                                 r_code;
    CCode*                                 r_codeCode;
    bool                                   r_physicsWorld;
    int                                    r_physicsGravityX;
    int                                    r_physicsGravityY;
    float                                  r_physicsPixToMeters;
    OLinkedList<CInstance>                 m_Active;
    LinkedList<CInstance>                  m_Deactive;
    CInstance*                             m_pMarkedFirst;
    CInstance*                             m_pMarkedLast;
    int32*                                 m_pCreationOrderList;
    int32                                  m_CreationOrderListSize;
    YYRoom*                                m_pRoom;
    uint8*                                 m_pBase;
    CPhysicsWorld*                         m_pPhysicsWorld;
    int                                    r_tnumb;
    cARRAY_STRUCTURE<RTile>                r_tile;
    YYRoomTiles*                           r_pTiles;
    YYRoomInstances*                       r_pInstances;
    char*                                  m_pName;
    bool                                   m_isDuplicate;
    LinkedList<CLayer>                     m_Layers;
    CHashMap<int, CLayer*, 7>              m_LayerLookup;
    CHashMap<int, CLayerElementBase*, 7>   m_LayerElementLookup;
    CLayerElementBase*                     m_LastLayerElementLookedUp;
    CHashMap<int, CLayerInstanceElement*, 7> m_LayerInstanceElementLookup;

    CRoom();
    ~CRoom();

    void Destroy() { Clear(); }

    CInstance* GetMarkedFirst() { return m_pMarkedFirst; }
    CInstance* GetMarkedLast() { return m_pMarkedLast; }
    void       SetMarkedFirst(CInstance* _pInst) { m_pMarkedFirst = _pInst; }
    void       SetMarkedLast(CInstance* _pInst) { m_pMarkedLast = _pInst; }

    OLinkedList<CInstance>* GetActiveList() { return &m_Active; }
    LinkedList<CInstance>*  GetDeactiveList() { return &m_Deactive; }

    OLinkedList<CInstance>::iterator GetIterator()
    {
        return OLinkedList<CInstance>::iterator(m_Active.m_pFirst);
    }
    OLinkedList<CInstance>::reverse_iterator GetReverseIterator()
    {
        return OLinkedList<CInstance>::reverse_iterator(m_Active.m_pLast);
    }
    LinkedList<CInstance>::iterator GetDeactiveIterator()
    {
        return LinkedList<CInstance>::iterator(m_Deactive.m_pFirst);
    }
    LinkedList<CInstance>::reverse_iterator GetDeactiveReverseIterator()
    {
        return LinkedList<CInstance>::reverse_iterator(m_Deactive.m_pLast);
    }

    void  RemoveDeadInstance(CInstance* _pInst);

    void  SetName(char* _name)
    {
        if (m_pName != NULL && !MemoryInWad(m_pName))
        {
            YYFree(m_pName);
        }
        m_pName = (char*)YYStrDup(_name);
    }
    char* GetName() { return m_pName; }

    void Debug();

    void CreateWADStorage();
    void Clear();
    void Assign(CRoom* _pRoom, bool _doClear = true, bool _fExpand = true);
    bool LoadFromStream(CStream* _pStream);
    bool LoadFromChunk(YYRoom* _pRoom, uint8* _pBase);

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer, bool _doClear);

    int        AddTileToStorage(int _background, int _xo, int _yo, int _w, int _h, int _x, int _y, int _depth, float _xscale, float _yscale, uint32 _blend);
    void       ClearStorageTiles();
    int        AddInstanceToStorage(float _x, float _y, int _obj);
    void       ClearStorageInstances();
    CInstance* AddInstance(float _x, float _y, int _obj);
    CInstance* AddInstance(float _x, float _y, int _depth, int _obj);
    CInstance* AddInstance(float _x, float _y, CLayer* _pLayer, int _obj);
    void       AddInstance(CInstance* _pInstance);
    void       ClearInstances();
    void       ClearDeactiveInstances();
    void       DeleteInstance(CInstance* _pInstance);

    void CleanPersistent();
    void RemoveMarked();
    void UpdateActive();
    void UpdateLayers();
    void ScrollBackground();

    int  AddTile(RTile* _pTile);
    void ClearTiles();
    void DeleteTilesAt(int _x, int _y, bool _all);
    int  FindTile(int _id);
    int  FindTileAt(int _x, int _y, bool _top);
    void DeleteTile(int _ind);
    void SortTiles();
    void HideTilesDepth(float _depth);
    void ShowTilesDepth(float _depth);
    void DeleteTilesDepth(float _depth);
    void ShiftTilesDepth(float _depth, float _x, float _y);
    int  FindTileAtDepth(float _depth, float _x, float _y);
    void DeleteTilesAtDepth(float _depth, float _x, float _y);
    void ChangeTilesDepth(float _oldDepth, float _newDepth);

    String GetCaption() { return r_caption; }
    void   SetCaption(const char* _c)
    {
        if (r_caption != NULL && !MemoryInWad((void*)r_caption))
        {
            YYFree((void*)r_caption);
        }
        r_caption = YYStrDup(_c);
    }

    String GetCode() { return r_code; }
    void   SetCode(String _c)
    {
        if (r_code != NULL && !MemoryInWad((void*)r_code))
        {
            YYFree((void*)r_code);
        }
        r_code = YYStrDup(_c);
    }

    CViewGM* GetView(int _ind)
    {
        return (_ind >= 0 && _ind < MAX_VIEW) ? r_view[_ind] : NULL;
    }

    RTile* GetTile(int _ind)
    {
        return (_ind >= 0 && _ind < r_tnumb) ? r_tile.Get(_ind) : NULL;
    }

    void SetTile(int _ind, RTile* _pTile)
    {
        if (_ind >= 0 && _ind < r_tnumb && _pTile != NULL)
        {
            r_tile.Set(_ind, _pTile);
        }
    }

    CBackGM* GetBackground(int _ind)
    {
        return (_ind >= 0 && _ind < MAX_BACKGROUND) ? r_background[_ind] : NULL;
    }

    int GetNumber() { return m_Active.GetCount(); }

    int  GetHeight() { return r_height; }
    void SetHeight(int _h) { r_height = _h; }

    int  GetWidth() { return r_width; }
    void SetWidth(int _w) { r_width = _w; }

    int  GetSpeed() { return r_speed; }
    void SetSpeed(int _s) { r_speed = _s; }

    bool GetPersistent() { return r_persistent; }
    void SetPersistent(bool _p) { r_persistent = _p; }

    void   SetColor(TColor _c) { r_color = _c; }
    TColor GetColor() { return r_color; }

    void SetShowColor(bool _s) { r_showcolor = _s; }
    bool GetShowColor() { return r_showcolor; }

    void SetEnableViews(bool _e) { r_enableviews = _e; }
    bool GetEnableViews() { return r_enableviews; }

    int  GetTileNumber() { return r_tnumb; }
    void SetTileNumber(int _n) { r_tnumb = _n; }

    CPhysicsWorld* GetPhysicsWorld() const { return m_pPhysicsWorld; }
    void           SetPhysicsWorld(CPhysicsWorld* _pWorld) { m_pPhysicsWorld = _pWorld; }
};

// Globals owned by Room_Class.cpp
extern int room_maxid;
extern int room_maxtileid;

// Helper exported by Room_Class.cpp
int _GetSpriteFrames(int _index);

// Include Room_Layers.h so CLayerManager is complete for callers that include
// Room_Class.h alone (e.g. Instance_Class.cpp) and for CRoom::DeleteInstance.
#include "Files/Room/Room_Layers.h"

inline void CRoom::DeleteInstance(CInstance* _pInstance)
{
    CLayerManager::RemoveInstance(this, _pInstance);
    CInstance::ms_ID2Instance.Delete(_pInstance->i_id, eDelete_none);
    if (_pInstance->i_deactivated)
    {
        m_Deactive.Delete(_pInstance, eDelete_delete);
    }
    else
    {
        m_Active.Delete(_pInstance, eDelete_delete);
    }
}

// ============================================================================
// Inline Serialise / DeSerialise implementations (when IBuffer is complete)
// ============================================================================

inline void RTile::Serialise(IBuffer* _buffer)
{
    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)x;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)y;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)index;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)xo;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)yo;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)w;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)h;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)depth;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)id;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)xscale;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)yscale;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)blend;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)alpha;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)visible;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);
}

inline void RTile::DeSerialise(IBuffer* _buffer)
{
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    x = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    y = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    index = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    xo = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    yo = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    w = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    h = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    depth = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    id = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    xscale = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    yscale = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    blend = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    alpha = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    visible = YYGetBool(&_buffer->m_Val, 0);
}

inline void CBackGM::Serialise(IBuffer* _buffer)
{
    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)visible;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)foreground;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)index;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)x;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)y;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)htiled;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)vtiled;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)hspeed;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)vspeed;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)xscale;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)yscale;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)blend;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)alpha;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);
}

inline void CBackGM::DeSerialise(IBuffer* _buffer)
{
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    visible = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    foreground = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    index = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    x = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    y = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    htiled = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    vtiled = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    hspeed = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    vspeed = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    xscale = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    yscale = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    blend = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    alpha = YYGetFloat(&_buffer->m_Val, 0);
}

inline void CBackGM2::Serialise(IBuffer* _buffer)
{
    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)visible;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)foreground;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)index;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)htiled;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)vtiled;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)xscale;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)yscale;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)stretch;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)blend;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)alpha;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)image_index;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)image_speed;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)speed_type;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);
}

inline void CBackGM2::DeSerialise(IBuffer* _buffer)
{
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    visible = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    foreground = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    index = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    htiled = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    vtiled = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    xscale = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    yscale = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    stretch = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    blend = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    alpha = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    image_index = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    image_speed = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    speed_type = YYGetInt32(&_buffer->m_Val, 0);
}

inline void CViewGM::Serialise(IBuffer* _buffer)
{
    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)visible;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)(int32)xview;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)(int32)yview;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)(int32)wview;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)(int32)hview;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)xport;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)yport;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)wport;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)hport;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)angle;
    _buffer->Write(eBuffer_F32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)hborder;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)vborder;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)hspeed;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)vspeed;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)index;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)SurfaceID;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);

    _buffer->m_Val.kind = VALUE_REAL;
    _buffer->m_Val.val  = (double)cameraID;
    _buffer->Write(eBuffer_S32, &_buffer->m_Val);
}

inline void CViewGM::DeSerialise(IBuffer* _buffer)
{
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    visible = YYGetBool(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    xview = (float)YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    yview = (float)YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    wview = (float)YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    hview = (float)YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    xport = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    yport = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    wport = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    hport = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_F32, &_buffer->m_Val);
    angle = YYGetFloat(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    hborder = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    vborder = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    hspeed = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    vspeed = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    index = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    SurfaceID = YYGetInt32(&_buffer->m_Val, 0);
    _buffer->Read(eBuffer_S32, &_buffer->m_Val);
    cameraID = YYGetInt32(&_buffer->m_Val, 0);
}

#endif // __ROOM_CLASS_H__
