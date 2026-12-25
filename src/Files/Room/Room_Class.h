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
    /* +0x0000 */ float x;
    /* +0x0004 */ float y;
    /* +0x0008 */ int   index;
    /* +0x000c */ int   xo;
    /* +0x0010 */ int   yo;
    /* +0x0014 */ int   w;
    /* +0x0018 */ int   h;
    /* +0x001c */ float depth;
    /* +0x0020 */ int   id;
    /* +0x0024 */ float xscale;
    /* +0x0028 */ float yscale;
    /* +0x002c */ int   blend;
    /* +0x0030 */ float alpha;
    /* +0x0034 */ bool  visible;

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer);
};
YY_LAYOUT_ASSERT(sizeof(RTile) == 56, "RTile size mismatch");
YY_LAYOUT_ASSERT(offsetof(RTile, depth) == 0x1c, "RTile::depth offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTile, visible) == 0x34, "RTile::visible offset mismatch");

// ============================================================================
// CBackGM (Files/Room/Room_Class.h:89, sizeof == 44)
// ============================================================================

struct CBackGM
{
    /* +0x0000 */ bool  visible;
    /* +0x0001 */ bool  foreground;
    /* +0x0004 */ int   index;
    /* +0x0008 */ float x;
    /* +0x000c */ float y;
    /* +0x0010 */ bool  htiled;
    /* +0x0011 */ bool  vtiled;
    /* +0x0014 */ float hspeed;
    /* +0x0018 */ float vspeed;
    /* +0x001c */ float xscale;
    /* +0x0020 */ float yscale;
    /* +0x0024 */ int   blend;
    /* +0x0028 */ float alpha;

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer);
};
YY_LAYOUT_ASSERT(sizeof(CBackGM) == 44, "CBackGM size mismatch");
YY_LAYOUT_ASSERT(offsetof(CBackGM, hspeed) == 0x14, "CBackGM::hspeed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CBackGM, alpha) == 0x28, "CBackGM::alpha offset mismatch");

// ============================================================================
// CBackGM2 (Files/Room/Room_Class.h:137, sizeof == 44)
// ============================================================================

struct CBackGM2
{
    /* +0x0000 */ bool  visible;
    /* +0x0001 */ bool  foreground;
    /* +0x0004 */ int   index;
    /* +0x0008 */ bool  htiled;
    /* +0x0009 */ bool  vtiled;
    /* +0x000c */ float xscale;
    /* +0x0010 */ float yscale;
    /* +0x0014 */ bool  stretch;
    /* +0x0018 */ int   blend;
    /* +0x001c */ float alpha;
    /* +0x0020 */ float image_index;
    /* +0x0024 */ float image_speed;
    /* +0x0028 */ int   speed_type;

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer);
};
YY_LAYOUT_ASSERT(sizeof(CBackGM2) == 44, "CBackGM2 size mismatch");
YY_LAYOUT_ASSERT(offsetof(CBackGM2, stretch) == 0x14, "CBackGM2::stretch offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CBackGM2, speed_type) == 0x28, "CBackGM2::speed_type offset mismatch");

// ============================================================================
// CViewGM (Files/Room/Room_Class.h:200, sizeof == 68)
// ============================================================================

struct CViewGM
{
    /* +0x0000 */ bool  visible;
    /* +0x0004 */ float xview;
    /* +0x0008 */ float yview;
    /* +0x000c */ float wview;
    /* +0x0010 */ float hview;
    /* +0x0014 */ int   xport;
    /* +0x0018 */ int   yport;
    /* +0x001c */ int   wport;
    /* +0x0020 */ int   hport;
    /* +0x0024 */ float angle;
    /* +0x0028 */ int   hborder;
    /* +0x002c */ int   vborder;
    /* +0x0030 */ int   hspeed;
    /* +0x0034 */ int   vspeed;
    /* +0x0038 */ int   index;
    /* +0x003c */ int   SurfaceID;
    /* +0x0040 */ int   cameraID;

    CViewGM()
    {
        SurfaceID = -1;
        cameraID  = -1;
    }

    void Serialise(IBuffer* _buffer);
    void DeSerialise(IBuffer* _buffer);
};
YY_LAYOUT_ASSERT(sizeof(CViewGM) == 68, "CViewGM size mismatch");
YY_LAYOUT_ASSERT(offsetof(CViewGM, angle) == 0x24, "CViewGM::angle offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CViewGM, SurfaceID) == 0x3c, "CViewGM::SurfaceID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CViewGM, cameraID) == 0x40, "CViewGM::cameraID offset mismatch");

// ============================================================================
// CLayerElementBase (Files/Room/Room_Class.h:279, sizeof == 28)
// ============================================================================

class CLayerElementBase
{
public:
    /* +0x0000 */ int                m_type;
    /* +0x0004 */ int                m_id;
    /* +0x0008 */ bool               m_bRuntimeDataInitialised;
    /* +0x000c */ char*              m_pName;
    /* +0x0010 */ CLayer*            m_pLayer;
    /* +0x0014 */ CLayerElementBase* m_pNext;
    /* +0x0018 */ CLayerElementBase* m_pPrev;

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
YY_LAYOUT_ASSERT(sizeof(CLayerElementBase) == 28, "CLayerElementBase size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerElementBase, m_pName) == 0x0c, "CLayerElementBase::m_pName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerElementBase, m_pNext) == 0x14, "CLayerElementBase::m_pNext offset mismatch");

// ============================================================================
// CLayerBackgroundElement (Files/Room/Room_Class.h:307, sizeof == 32)
// ============================================================================

class CLayerBackgroundElement : public CLayerElementBase
{
public:
    /* +0x001c */ CBackGM2* m_pBackground;

    CLayerBackgroundElement()
    {
        m_type        = eLayerElementType_Background;
        m_pBackground = NULL;
    }

    CLayerBackgroundElement* GetNext() { return (CLayerBackgroundElement*)m_pNext; }
    CLayerBackgroundElement* GetPrev() { return (CLayerBackgroundElement*)m_pPrev; }
};
YY_LAYOUT_ASSERT(sizeof(CLayerBackgroundElement) == 32, "CLayerBackgroundElement size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerBackgroundElement, m_pBackground) == 0x1c, "CLayerBackgroundElement::m_pBackground offset mismatch");

// ============================================================================
// CLayerInstanceElement (Files/Room/Room_Class.h:315, sizeof == 36)
// ============================================================================

class CLayerInstanceElement : public CLayerElementBase
{
public:
    /* +0x001c */ int        m_instanceID;
    /* +0x0020 */ CInstance* m_pInstance;

    CLayerInstanceElement()
    {
        m_type       = eLayerElementType_Instance;
        m_instanceID = -1;
        m_pInstance  = NULL;
    }

    CLayerInstanceElement* GetNext() { return (CLayerInstanceElement*)m_pNext; }
    CLayerInstanceElement* GetPrev() { return (CLayerInstanceElement*)m_pPrev; }
};
YY_LAYOUT_ASSERT(sizeof(CLayerInstanceElement) == 36, "CLayerInstanceElement size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerInstanceElement, m_instanceID) == 0x1c, "CLayerInstanceElement::m_instanceID offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerInstanceElement, m_pInstance) == 0x20, "CLayerInstanceElement::m_pInstance offset mismatch");

// ============================================================================
// CTileSlab (Files/Room/Room_Class.h:326, sizeof == 1804)
// ============================================================================

class CTileSlab
{
public:
    /* +0x0000 */ RTile      m_Tiles[32];
    /* +0x0700 */ int        m_nTilesUsed;
    /* +0x0704 */ CTileSlab* m_pNext;
    /* +0x0708 */ CTileSlab* m_pPrev;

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
YY_LAYOUT_ASSERT(sizeof(CTileSlab) == 1804, "CTileSlab size mismatch");
YY_LAYOUT_ASSERT(offsetof(CTileSlab, m_nTilesUsed) == 0x700, "CTileSlab::m_nTilesUsed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CTileSlab, m_pNext) == 0x704, "CTileSlab::m_pNext offset mismatch");

// ============================================================================
// CLayerOldTilemapElement (Files/Room/Room_Class.h:344, sizeof == 52)
// ============================================================================

class CLayerOldTilemapElement : public CLayerElementBase
{
public:
    /* +0x001c */ YYRoomTiles*          m_pTileData;
    /* +0x0020 */ int                   m_nNumTiles;
    /* +0x0024 */ LinkedList<CTileSlab> m_tiles;

    CLayerOldTilemapElement()
    {
        m_type      = eLayerElementType_OldTilemap;
        m_pTileData = NULL;
        m_nNumTiles = 0;
    }

    CLayerOldTilemapElement* GetNext() { return (CLayerOldTilemapElement*)m_pNext; }
    CLayerOldTilemapElement* GetPrev() { return (CLayerOldTilemapElement*)m_pPrev; }
};
YY_LAYOUT_ASSERT(sizeof(CLayerOldTilemapElement) == 52, "CLayerOldTilemapElement size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerOldTilemapElement, m_pTileData) == 0x1c, "CLayerOldTilemapElement::m_pTileData offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerOldTilemapElement, m_tiles) == 0x24, "CLayerOldTilemapElement::m_tiles offset mismatch");

// ============================================================================
// CLayerSpriteElement (Files/Room/Room_Class.h:358, sizeof == 72)
// ============================================================================

class CLayerSpriteElement : public CLayerElementBase
{
public:
    /* +0x001c */ int          m_spriteIndex;
    /* +0x0020 */ float        m_imageIndex;
    /* +0x0024 */ float        m_imageSpeed;
    /* +0x0028 */ int          m_speedType;
    /* +0x002c */ float        m_imageScaleX;
    /* +0x0030 */ float        m_imageScaleY;
    /* +0x0034 */ float        m_imageAngle;
    /* +0x0038 */ unsigned int m_imageBlend;
    /* +0x003c */ float        m_imageAlpha;
    /* +0x0040 */ float        m_x;
    /* +0x0044 */ float        m_y;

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
YY_LAYOUT_ASSERT(sizeof(CLayerSpriteElement) == 72, "CLayerSpriteElement size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerSpriteElement, m_spriteIndex) == 0x1c, "CLayerSpriteElement::m_spriteIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerSpriteElement, m_imageBlend) == 0x38, "CLayerSpriteElement::m_imageBlend offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerSpriteElement, m_y) == 0x44, "CLayerSpriteElement::m_y offset mismatch");

// ============================================================================
// CLayerTileElement (Files/Room/Room_Class.h:377, sizeof == 80)
// ============================================================================

class CLayerTileElement : public CLayerElementBase
{
public:
    /* +0x001c */ bool         m_visible;
    /* +0x0020 */ int          m_index;
    /* +0x0024 */ float        m_x;
    /* +0x0028 */ float        m_y;
    /* +0x002c */ int          m_w;
    /* +0x0030 */ int          m_h;
    /* +0x0034 */ float        m_imageScaleX;
    /* +0x0038 */ float        m_imageScaleY;
    /* +0x003c */ float        m_imageAngle;
    /* +0x0040 */ unsigned int m_imageBlend;
    /* +0x0044 */ float        m_imageAlpha;
    /* +0x0048 */ int          m_xo;
    /* +0x004c */ int          m_yo;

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
YY_LAYOUT_ASSERT(sizeof(CLayerTileElement) == 80, "CLayerTileElement size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerTileElement, m_visible) == 0x1c, "CLayerTileElement::m_visible offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerTileElement, m_imageBlend) == 0x40, "CLayerTileElement::m_imageBlend offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerTileElement, m_yo) == 0x4c, "CLayerTileElement::m_yo offset mismatch");

// ============================================================================
// CLayerTilemapElement (Files/Room/Room_Class.h:420, sizeof == 60)
// ============================================================================

class CLayerTilemapElement : public CLayerElementBase
{
public:
    /* +0x001c */ int           m_backgroundIndex;
    /* +0x0020 */ float         m_x;
    /* +0x0024 */ float         m_y;
    /* +0x0028 */ int           m_mapWidth;
    /* +0x002c */ int           m_mapHeight;
    /* +0x0030 */ float         m_frame;
    /* +0x0034 */ unsigned int* m_pTiles;
    /* +0x0038 */ unsigned int  m_tiledataMask;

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
YY_LAYOUT_ASSERT(sizeof(CLayerTilemapElement) == 60, "CLayerTilemapElement size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerTilemapElement, m_backgroundIndex) == 0x1c, "CLayerTilemapElement::m_backgroundIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerTilemapElement, m_pTiles) == 0x34, "CLayerTilemapElement::m_pTiles offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerTilemapElement, m_tiledataMask) == 0x38, "CLayerTilemapElement::m_tiledataMask offset mismatch");

// ============================================================================
// CLayerParticleElement (Files/Room/Room_Class.h:450, sizeof == 32)
// ============================================================================

class CLayerParticleElement : public CLayerElementBase
{
public:
    /* +0x001c */ int m_systemID;

    CLayerParticleElement()
    {
        m_type     = eLayerElementType_ParticleSystem;
        m_systemID = -1;
    }

    CLayerParticleElement* GetNext() { return (CLayerParticleElement*)m_pNext; }
    CLayerParticleElement* GetPrev() { return (CLayerParticleElement*)m_pPrev; }
};
YY_LAYOUT_ASSERT(sizeof(CLayerParticleElement) == 32, "CLayerParticleElement size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayerParticleElement, m_systemID) == 0x1c, "CLayerParticleElement::m_systemID offset mismatch");

// ============================================================================
// CLayer (Files/Room/Room_Class.h:459, sizeof == 104)
// ============================================================================

class CLayer
{
public:
    /* +0x0000 */ int                           m_id;
    /* +0x0004 */ int                           m_depth;
    /* +0x0008 */ float                         m_xoffset;
    /* +0x000c */ float                         m_yoffset;
    /* +0x0010 */ float                         m_hspeed;
    /* +0x0014 */ float                         m_vspeed;
    /* +0x0018 */ bool                          m_visible;
    /* +0x0019 */ bool                          m_deleting;
    /* +0x001a */ bool                          m_dynamic;
    /* +0x001c */ char*                         m_pName;
    /* +0x0020 */ int                           m_beginScriptID;
    /* +0x0024 */ int                           m_endScriptID;
    /* +0x0028 */ int                           m_shaderID;
    /* +0x002c */ CTimingSource                 m_timer;
    /* +0x0050 */ LinkedList<CLayerElementBase> m_elements;
    /* +0x0060 */ CLayer*                       m_pNext;
    /* +0x0064 */ CLayer*                       m_pPrev;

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
YY_LAYOUT_ASSERT(sizeof(CLayer) == 104, "CLayer size mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayer, m_dynamic) == 0x1a, "CLayer::m_dynamic offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayer, m_timer) == 0x2c, "CLayer::m_timer offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayer, m_elements) == 0x50, "CLayer::m_elements offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CLayer, m_pNext) == 0x60, "CLayer::m_pNext offset mismatch");

// ============================================================================
// CRoom (Files/Room/Room_Class.h:512, sizeof == 292)
// ============================================================================

class CRoom
{
public:
    /* +0x0000 */ int                                    r_lasttile;
    /* +0x0004 */ CRoom*                                 instance_handle;
    /* +0x0008 */ String                                 r_caption;
    /* +0x000c */ int                                    r_speed;
    /* +0x0010 */ int                                    r_width;
    /* +0x0014 */ int                                    r_height;
    /* +0x0018 */ bool                                   r_persistent;
    /* +0x001c */ TColor                                 r_color;
    /* +0x0020 */ bool                                   r_showcolor;
    /* +0x0024 */ CBackGM*                               r_background[MAX_BACKGROUND];
    /* +0x0044 */ bool                                   r_enableviews;
    /* +0x0045 */ bool                                   r_clearscreen;
    /* +0x0046 */ bool                                   r_cleardisplaybuffer;
    /* +0x0048 */ CViewGM*                               r_view[MAX_VIEW];
    /* +0x0068 */ String                                 r_code;
    /* +0x006c */ CCode*                                 r_codeCode;
    /* +0x0070 */ bool                                   r_physicsWorld;
    /* +0x0074 */ int                                    r_physicsGravityX;
    /* +0x0078 */ int                                    r_physicsGravityY;
    /* +0x007c */ float                                  r_physicsPixToMeters;
    /* +0x0080 */ OLinkedList<CInstance>                 m_Active;
    /* +0x008c */ LinkedList<CInstance>                  m_Deactive;
    /* +0x009c */ CInstance*                             m_pMarkedFirst;
    /* +0x00a0 */ CInstance*                             m_pMarkedLast;
    /* +0x00a4 */ int32*                                 m_pCreationOrderList;
    /* +0x00a8 */ int32                                  m_CreationOrderListSize;
    /* +0x00ac */ YYRoom*                                m_pRoom;
    /* +0x00b0 */ uint8*                                 m_pBase;
    /* +0x00b4 */ CPhysicsWorld*                         m_pPhysicsWorld;
    /* +0x00b8 */ int                                    r_tnumb;
    /* +0x00bc */ cARRAY_STRUCTURE<RTile>                r_tile;
    /* +0x00c4 */ YYRoomTiles*                           r_pTiles;
    /* +0x00c8 */ YYRoomInstances*                       r_pInstances;
    /* +0x00cc */ char*                                  m_pName;
    /* +0x00d0 */ bool                                   m_isDuplicate;
    /* +0x00d4 */ LinkedList<CLayer>                     m_Layers;
    /* +0x00e4 */ CHashMap<int, CLayer*, 7>              m_LayerLookup;
    /* +0x00f8 */ CHashMap<int, CLayerElementBase*, 7>   m_LayerElementLookup;
    /* +0x010c */ CLayerElementBase*                     m_LastLayerElementLookedUp;
    /* +0x0110 */ CHashMap<int, CLayerInstanceElement*, 7> m_LayerInstanceElementLookup;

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
YY_LAYOUT_ASSERT(sizeof(CRoom) == 292, "CRoom size mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, r_persistent) == 0x18, "CRoom::r_persistent offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, r_background) == 0x24, "CRoom::r_background offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, r_view) == 0x48, "CRoom::r_view offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, m_Active) == 0x80, "CRoom::m_Active offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, m_Deactive) == 0x8c, "CRoom::m_Deactive offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, m_pPhysicsWorld) == 0xb4, "CRoom::m_pPhysicsWorld offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, r_tile) == 0xbc, "CRoom::r_tile offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, m_Layers) == 0xd4, "CRoom::m_Layers offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, m_LayerLookup) == 0xe4, "CRoom::m_LayerLookup offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, m_LayerElementLookup) == 0xf8, "CRoom::m_LayerElementLookup offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, m_LastLayerElementLookedUp) == 0x10c, "CRoom::m_LastLayerElementLookedUp offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CRoom, m_LayerInstanceElementLookup) == 0x110, "CRoom::m_LayerInstanceElementLookup offset mismatch");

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
