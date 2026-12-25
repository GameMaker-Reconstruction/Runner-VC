#ifndef __YYFILE_H__
#define __YYFILE_H__

// ============================================================================
// Files/Runner/YYFile.h
// Binary WAD / IFF chunk format structures, option flags, and FourCC IDs.
// Every struct layout and size is verified against 32-bit i386 DWARF metadata.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// IFF Chunk FourCC Identifiers (little-endian 32-bit packed tags)
// ============================================================================

#define YY_MAKE_ID(a, b, c, d) \
    ((uint32)(((uint32)(uint8)(a))        | \
              ((uint32)(uint8)(b) << 8)   | \
              ((uint32)(uint8)(c) << 16)  | \
              ((uint32)(uint8)(d) << 24)))

static const uint32 ID_FORM = YY_MAKE_ID('F', 'O', 'R', 'M'); // 0x4d524f46
static const uint32 ID_MROF = YY_MAKE_ID('M', 'R', 'O', 'F'); // 0x464f524d (byte-swapped FORM)
static const uint32 ID_GEN7 = YY_MAKE_ID('G', 'E', 'N', '7'); // 0x374e4547
static const uint32 ID_GEN8 = YY_MAKE_ID('G', 'E', 'N', '8'); // 0x384e4547
static const uint32 ID_GENL = YY_MAKE_ID('G', 'E', 'N', 'L'); // 0x4c4e4547
static const uint32 ID_OPTN = YY_MAKE_ID('O', 'P', 'T', 'N'); // 0x4e54504f
static const uint32 ID_LANG = YY_MAKE_ID('L', 'A', 'N', 'G'); // 0x474e414c
static const uint32 ID_EXTN = YY_MAKE_ID('E', 'X', 'T', 'N'); // 0x4e545845
static const uint32 ID_SOND = YY_MAKE_ID('S', 'O', 'N', 'D'); // 0x444e4f53
static const uint32 ID_AGRP = YY_MAKE_ID('A', 'G', 'R', 'P'); // 0x50524741
static const uint32 ID_SPRT = YY_MAKE_ID('S', 'P', 'R', 'T'); // 0x54525053
static const uint32 ID_BGND = YY_MAKE_ID('B', 'G', 'N', 'D'); // 0x444e4742
static const uint32 ID_PATH = YY_MAKE_ID('P', 'A', 'T', 'H'); // 0x48544150
static const uint32 ID_SCPT = YY_MAKE_ID('S', 'C', 'P', 'T'); // 0x54504353
static const uint32 ID_GLOB = YY_MAKE_ID('G', 'L', 'O', 'B'); // 0x424f4c47
static const uint32 ID_SHDR = YY_MAKE_ID('S', 'H', 'D', 'R'); // 0x52444853
static const uint32 ID_FONT = YY_MAKE_ID('F', 'O', 'N', 'T'); // 0x544e4f46
static const uint32 ID_TMLN = YY_MAKE_ID('T', 'M', 'L', 'N'); // 0x4e4c4d54
static const uint32 ID_OBJT = YY_MAKE_ID('O', 'B', 'J', 'T'); // 0x544a424f
static const uint32 ID_ROOM = YY_MAKE_ID('R', 'O', 'O', 'M'); // 0x4d4f4f52
static const uint32 ID_DAFL = YY_MAKE_ID('D', 'A', 'F', 'L'); // 0x4c464144
static const uint32 ID_EMBI = YY_MAKE_ID('E', 'M', 'B', 'I'); // 0x49424d45
static const uint32 ID_TPAG = YY_MAKE_ID('T', 'P', 'A', 'G'); // 0x47415054
static const uint32 ID_CODE = YY_MAKE_ID('C', 'O', 'D', 'E'); // 0x45444f43
static const uint32 ID_VARI = YY_MAKE_ID('V', 'A', 'R', 'I'); // 0x49524156
static const uint32 ID_FUNC = YY_MAKE_ID('F', 'U', 'N', 'C'); // 0x434e5546
static const uint32 ID_STRG = YY_MAKE_ID('S', 'T', 'R', 'G'); // 0x47525453
static const uint32 ID_TXTR = YY_MAKE_ID('T', 'X', 'T', 'R'); // 0x52545854
static const uint32 ID_AUDO = YY_MAKE_ID('A', 'U', 'D', 'O'); // 0x4f445541
static const uint32 ID_HELP = YY_MAKE_ID('H', 'E', 'L', 'P'); // 0x504c4548
static const uint32 ID_RASP = YY_MAKE_ID('R', 'A', 'S', 'P'); // 0x50534152
static const uint32 ID_PSPS = YY_MAKE_ID('P', 'S', 'P', 'S'); // 0x53505350
static const uint32 ID_STAT = YY_MAKE_ID('S', 'T', 'A', 'T'); // 0x54415453

// Debug file (.yydebug) chunk IDs
static const uint32 ID_DBGI = YY_MAKE_ID('D', 'B', 'G', 'I'); // 0x49474244
static const uint32 ID_INST = YY_MAKE_ID('I', 'N', 'S', 'T'); // 0x54534e49

// ============================================================================
// Texture Page & Sprite Structures (YYFile.h:27-73)
// ============================================================================

struct YYTPageEntry
{
    /* +0x0000 */ int16 x;
    /* +0x0002 */ int16 y;
    /* +0x0004 */ int16 w;
    /* +0x0006 */ int16 h;
    /* +0x0008 */ int16 XOffset;
    /* +0x000a */ int16 YOffset;
    /* +0x000c */ int16 CropWidth;
    /* +0x000e */ int16 CropHeight;
    /* +0x0010 */ int16 ow;
    /* +0x0012 */ int16 oh;
    /* +0x0014 */ int16 tp;
};
YY_LAYOUT_ASSERT(sizeof(YYTPageEntry) == 22, "YYTPageEntry size mismatch");

struct YYSprite
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ int32  width;
    /* +0x0008 */ int32  height;
    /* +0x000c */ int32  bboxLeft;
    /* +0x0010 */ int32  bboxRight;
    /* +0x0014 */ int32  bboxBottom;
    /* +0x0018 */ int32  bboxTop;
    /* +0x001c */ int32  transparent;
    /* +0x0020 */ int32  smooth;
    /* +0x0024 */ int32  preload;
    /* +0x0028 */ int32  bboxMode;
    /* +0x002c */ int32  colCheck;
    /* +0x0030 */ int32  xOrigin;
    /* +0x0034 */ int32  yOrigin;
    /* +0x0038 */ int32  count;
};
YY_LAYOUT_ASSERT(sizeof(YYSprite) == 60, "YYSprite size mismatch");

struct YYSpriteExt
{
    /* +0x0000 */ int32 spriteversion;
    /* +0x0004 */ int32 spritetype;
};
YY_LAYOUT_ASSERT(sizeof(YYSpriteExt) == 8, "YYSpriteExt size mismatch");

struct YYSpriteExt2
{
    /* +0x0000 */ float playbackspeed;
    /* +0x0004 */ int32 playbackspeedtype;
};
YY_LAYOUT_ASSERT(sizeof(YYSpriteExt2) == 8, "YYSpriteExt2 size mismatch");

// ============================================================================
// Background Structures (YYFile.h:75-101)
// ============================================================================

struct YYBackground
{
    /* +0x0000 */ int32 pName;
    /* +0x0004 */ int32 transparent;
    /* +0x0008 */ int32 smooth;
    /* +0x000c */ int32 preload;
    /* +0x0010 */ int32 pTPE;
};
YY_LAYOUT_ASSERT(sizeof(YYBackground) == 20, "YYBackground size mismatch");

struct YYBackgroundExt : public YYBackground
{
    /* +0x0014 */ int32 version;
};
YY_LAYOUT_ASSERT(sizeof(YYBackgroundExt) == 24, "YYBackgroundExt size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYBackgroundExt, version) == 0x14, "YYBackgroundExt::version offset mismatch");

struct YYBackground2 : public YYBackgroundExt
{
    /* +0x0018 */ int32 tilewidth;
    /* +0x001c */ int32 tileheight;
    /* +0x0020 */ int32 tilehsep;
    /* +0x0024 */ int32 tilevsep;
    /* +0x0028 */ int32 tilecolumns;
    /* +0x002c */ int32 frames;
    /* +0x0030 */ int32 tilecount;
    /* +0x0034 */ int32 unused_padding;
    /* +0x0038 */ int64 framelength_micros;
};
YY_LAYOUT_ASSERT(sizeof(YYBackground2) == 64, "YYBackground2 size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYBackground2, framelength_micros) == 0x38, "YYBackground2::framelength_micros offset mismatch");

// ============================================================================
// Path, Script, Shader, and Font Structures (YYFile.h:104-187)
// ============================================================================

struct YYPath
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ int32  kind;
    /* +0x0008 */ int32  closed;
    /* +0x000c */ int32  precision;
    /* +0x0010 */ int32  count;
};
YY_LAYOUT_ASSERT(sizeof(YYPath) == 20, "YYPath size mismatch");

struct YYPathPoint
{
    /* +0x0000 */ float x;
    /* +0x0004 */ float y;
    /* +0x0008 */ float speed;
};
YY_LAYOUT_ASSERT(sizeof(YYPathPoint) == 12, "YYPathPoint size mismatch");

struct YYScript
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ uint32 script;
};
YY_LAYOUT_ASSERT(sizeof(YYScript) == 8, "YYScript size mismatch");

struct YYShader
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ int    ShaderType;
    /* +0x0008 */ uint32 GLSLES_VShader;
    /* +0x000c */ uint32 GLSLES_FShader;
    /* +0x0010 */ uint32 GLSL_VShader;
    /* +0x0014 */ uint32 GLSL_FShader;
    /* +0x0018 */ uint32 HLSL9_VShader;
    /* +0x001c */ uint32 HLSL9_PShader;
    /* +0x0020 */ uint32 HLSL11_VShader;
    /* +0x0024 */ uint32 HLSL11_PShader;
    /* +0x0028 */ int    AttributeCount;
};
YY_LAYOUT_ASSERT(sizeof(YYShader) == 44, "YYShader size mismatch");

struct YYFont
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ uint32 pFontName;
    /* +0x0008 */ int32  size;
    /* +0x000c */ int32  bold;
    /* +0x0010 */ int32  italic;
    /* +0x0014 */ int32  first;
    /* +0x0018 */ int32  last;
    /* +0x001c */ uint32 tpe;
    /* +0x0020 */ float  scaleX;
    /* +0x0024 */ float  scaleY;
    /* +0x0028 */ int32  count;
};
YY_LAYOUT_ASSERT(sizeof(YYFont) == 44, "YYFont size mismatch");

struct YYGlyph2
{
    /* +0x0000 */ uint16 c;
    /* +0x0002 */ int16  x;
    /* +0x0004 */ int16  y;
    /* +0x0006 */ int16  w;
    /* +0x0008 */ int16  h;
    /* +0x000a */ int16  shift;
    /* +0x000c */ int16  offset;
    /* +0x000e */ int16  count;
};
YY_LAYOUT_ASSERT(sizeof(YYGlyph2) == 16, "YYGlyph2 size mismatch");

struct YYKerning
{
    /* +0x0000 */ int16 other;
    /* +0x0002 */ int16 amount;
};
YY_LAYOUT_ASSERT(sizeof(YYKerning) == 4, "YYKerning size mismatch");

// ============================================================================
// Event, Action, Timeline, and Object Structures (YYFile.h:189-290)
// ============================================================================

struct YYAction
{
    /* +0x0000 */ int32  libID;
    /* +0x0004 */ int32  id;
    /* +0x0008 */ int32  kind;
    /* +0x000c */ int32  useRelative;
    /* +0x0010 */ int32  isQuestion;
    /* +0x0014 */ int32  useApplyTo;
    /* +0x0018 */ int32  exeType;
    /* +0x001c */ uint32 name;
    /* +0x0020 */ uint32 code;
    /* +0x0024 */ int32  argCount;
    /* +0x0028 */ int32  who;
    /* +0x002c */ int32  relative;
    /* +0x0030 */ int32  isNot;
    /* +0x0034 */ int    countArgs;
};
YY_LAYOUT_ASSERT(sizeof(YYAction) == 56, "YYAction size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYAction, code) == 0x20, "YYAction::code offset mismatch");

struct YYEvent
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYEvent) == 4, "YYEvent size mismatch");

struct YYTimeline
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ int32  count;
};
YY_LAYOUT_ASSERT(sizeof(YYTimeline) == 8, "YYTimeline size mismatch");

struct YYTimelineEntry
{
    /* +0x0000 */ int32  key;
    /* +0x0004 */ uint32 value;
};
YY_LAYOUT_ASSERT(sizeof(YYTimelineEntry) == 8, "YYTimelineEntry size mismatch");

struct YYObject
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ int32  spriteIndex;
    /* +0x0008 */ int32  visible;
    /* +0x000c */ int32  solid;
    /* +0x0010 */ int32  depth;
    /* +0x0014 */ int32  persistent;
    /* +0x0018 */ int32  parent;
    /* +0x001c */ int32  mask;
};
YY_LAYOUT_ASSERT(sizeof(YYObject) == 32, "YYObject size mismatch");

struct YYObjectPhysics
{
    /* +0x0000 */ int32 physicsObject;
    /* +0x0004 */ int32 physicsSensor;
    /* +0x0008 */ int32 physicsShape;
    /* +0x000c */ float physicsDensity;
    /* +0x0010 */ float physicsRestitution;
    /* +0x0014 */ int32 physicsGroup;
    /* +0x0018 */ float physicsLinearDamping;
    /* +0x001c */ float physicsAngularDamping;
    /* +0x0020 */ int32 physicsVertexCount;
};
YY_LAYOUT_ASSERT(sizeof(YYObjectPhysics) == 36, "YYObjectPhysics size mismatch");

struct YYObjectPhysicsWad9 : public YYObjectPhysics
{
    /* +0x0024 */ float physicsFriction;
    /* +0x0028 */ int32 physicsAwake;
    /* +0x002c */ int32 physicsKinematic;
};
YY_LAYOUT_ASSERT(sizeof(YYObjectPhysicsWad9) == 48, "YYObjectPhysicsWad9 size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYObjectPhysicsWad9, physicsFriction) == 0x24, "YYObjectPhysicsWad9::physicsFriction offset mismatch");

struct YYObjectEntryCount
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYObjectEntryCount) == 4, "YYObjectEntryCount size mismatch");

struct YYObjectEntry
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYObjectEntry) == 4, "YYObjectEntry size mismatch");

struct YYObjectEntryLevel2
{
    /* +0x0000 */ int32 key;
    /* +0x0004 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYObjectEntryLevel2) == 8, "YYObjectEntryLevel2 size mismatch");

// ============================================================================
// Room and GMS2 Layer Structures (YYFile.h:292-551)
// ============================================================================

struct YYRoomBackgrounds
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomBackgrounds) == 4, "YYRoomBackgrounds size mismatch");

struct YYRoomViews
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomViews) == 4, "YYRoomViews size mismatch");

struct YYRoomInstances
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomInstances) == 4, "YYRoomInstances size mismatch");

struct YYRoomTiles
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomTiles) == 4, "YYRoomTiles size mismatch");

struct YYRoom
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ uint32 pCaption;
    /* +0x0008 */ int    width;
    /* +0x000c */ int    height;
    /* +0x0010 */ int    speed;
    /* +0x0014 */ int    persistent;
    /* +0x0018 */ int    colour;
    /* +0x001c */ int    showColour;
    /* +0x0020 */ uint32 pCode;
    /* +0x0024 */ int    enableViews;
    /* +0x0028 */ uint32 pBackgrounds;
    /* +0x002c */ uint32 pViews;
    /* +0x0030 */ uint32 pInstances;
    /* +0x0034 */ uint32 pTiles;
    /* +0x0038 */ int    physicsWorld;
    /* +0x003c */ int    physicsWorldTop;
    /* +0x0040 */ int    physicsWorldLeft;
    /* +0x0044 */ int    physicsWorldRight;
    /* +0x0048 */ int    physicsWorldBottom;
    /* +0x004c */ float  physicsWorldGravityX;
    /* +0x0050 */ float  physicsWorldGravityY;
    /* +0x0054 */ float  physicsWorldPixToMeters;
};
YY_LAYOUT_ASSERT(sizeof(YYRoom) == 88, "YYRoom size mismatch");

struct YYRoom2 : public YYRoom
{
    /* +0x0058 */ uint32 pLayers;
};
YY_LAYOUT_ASSERT(sizeof(YYRoom2) == 92, "YYRoom2 size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYRoom2, pLayers) == 0x58, "YYRoom2::pLayers offset mismatch");

struct YYRoomBackground
{
    /* +0x0000 */ int32 visible;
    /* +0x0004 */ int32 foreground;
    /* +0x0008 */ int32 index;
    /* +0x000c */ int32 x;
    /* +0x0010 */ int32 y;
    /* +0x0014 */ int32 hTiled;
    /* +0x0018 */ int32 vTiled;
    /* +0x001c */ int32 hSpeed;
    /* +0x0020 */ int32 vSpeed;
    /* +0x0024 */ int32 stretch;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomBackground) == 40, "YYRoomBackground size mismatch");

struct YYRoomView
{
    /* +0x0000 */ int32 visible;
    /* +0x0004 */ int32 xview;
    /* +0x0008 */ int32 yview;
    /* +0x000c */ int32 wview;
    /* +0x0010 */ int32 hview;
    /* +0x0014 */ int32 xport;
    /* +0x0018 */ int32 yport;
    /* +0x001c */ int32 wport;
    /* +0x0020 */ int32 hport;
    /* +0x0024 */ int32 hborder;
    /* +0x0028 */ int32 vborder;
    /* +0x002c */ int32 hspeed;
    /* +0x0030 */ int32 vspeed;
    /* +0x0034 */ int32 index;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomView) == 56, "YYRoomView size mismatch");

struct YYRoomInstance5
{
    /* +0x0000 */ int32  x;
    /* +0x0004 */ int32  y;
    /* +0x0008 */ int32  index;
    /* +0x000c */ int32  id;
    /* +0x0010 */ uint32 pCode;
    /* +0x0014 */ float  scaleX;
    /* +0x0018 */ float  scaleY;
    /* +0x001c */ int32  colour;
    /* +0x0020 */ float  rotation;
    /* +0x0024 */ uint32 pPreCode;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomInstance5) == 40, "YYRoomInstance5 size mismatch");

struct YYRoomTile3
{
    /* +0x0000 */ int32 x;
    /* +0x0004 */ int32 y;
    /* +0x0008 */ int32 index;
    /* +0x000c */ int32 xo;
    /* +0x0010 */ int32 yo;
    /* +0x0014 */ int32 w;
    /* +0x0018 */ int32 h;
    /* +0x001c */ int32 depth;
    /* +0x0020 */ int32 id;
    /* +0x0024 */ float scaleX;
    /* +0x0028 */ float scaleY;
    /* +0x002c */ int32 colour;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomTile3) == 48, "YYRoomTile3 size mismatch");

struct YYRoomBackground2
{
    /* +0x0000 */ int32 visible;
    /* +0x0004 */ int32 foreground;
    /* +0x0008 */ int32 index;
    /* +0x000c */ int32 hTiled;
    /* +0x0010 */ int32 vTiled;
    /* +0x0014 */ int32 stretch;
    /* +0x0018 */ int32 colour;
    /* +0x001c */ float firstframe;
    /* +0x0020 */ float framespeed;
    /* +0x0024 */ int32 speedtype;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomBackground2) == 40, "YYRoomBackground2 size mismatch");

struct YYRoomLayers
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomLayers) == 4, "YYRoomLayers size mismatch");

struct YYRoomLayer
{
    /* +0x0000 */ int32 pName;
    /* +0x0004 */ int32 id;
    /* +0x0008 */ int32 type;
    /* +0x000c */ int32 depth;
    /* +0x0010 */ float x;
    /* +0x0014 */ float y;
    /* +0x0018 */ float hspeed;
    /* +0x001c */ float vspeed;
    /* +0x0020 */ int32 visible;
};
YY_LAYOUT_ASSERT(sizeof(YYRoomLayer) == 36, "YYRoomLayer size mismatch");

struct YYBackgroundLayerData
{
    /* +0x0000 */ YYRoomBackground2 back;
};
YY_LAYOUT_ASSERT(sizeof(YYBackgroundLayerData) == 40, "YYBackgroundLayerData size mismatch");

struct YYInstanceLayerData
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYInstanceLayerData) == 4, "YYInstanceLayerData size mismatch");

struct YYAssetLayerData
{
    /* +0x0000 */ uint32 pTiles;
    /* +0x0004 */ uint32 pSprites;
};
YY_LAYOUT_ASSERT(sizeof(YYAssetLayerData) == 8, "YYAssetLayerData size mismatch");

struct YYTileLayerData
{
    /* +0x0000 */ int32 index;
    /* +0x0004 */ int   mapwidth;
    /* +0x0008 */ int   mapheight;
};
YY_LAYOUT_ASSERT(sizeof(YYTileLayerData) == 12, "YYTileLayerData size mismatch");

struct YYAssetLayerSprites
{
    /* +0x0000 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYAssetLayerSprites) == 4, "YYAssetLayerSprites size mismatch");

struct YYAssetLayerSpriteData
{
    /* +0x0000 */ int32 pName;
    /* +0x0004 */ int32 index;
    /* +0x0008 */ int32 x;
    /* +0x000c */ int32 y;
    /* +0x0010 */ float scalex;
    /* +0x0014 */ float scaley;
    /* +0x0018 */ int32 colour;
    /* +0x001c */ float imagespeed;
    /* +0x0020 */ int32 speedtype;
    /* +0x0024 */ float imageindex;
    /* +0x0028 */ float angle;
};
YY_LAYOUT_ASSERT(sizeof(YYAssetLayerSpriteData) == 44, "YYAssetLayerSpriteData size mismatch");

// ============================================================================
// GEN8 Header Structures (YYFile.h:599-677)
// ============================================================================

#define YYHEADER_COMMON                   \
    /* +0x0000 */ int32  debug;           \
    /* +0x0004 */ uint32 pName;           \
    /* +0x0008 */ uint32 pConfig;         \
    /* +0x000c */ int32  roomMaxId;       \
    /* +0x0010 */ int32  roomMaxTileId;   \
    /* +0x0014 */ int32  id;              \
    /* +0x0018 */ int32  buildNumber;     \
    /* +0x001c */ int32  revisionNumber;  \
    /* +0x0020 */ int32  guid3;           \
    /* +0x0024 */ int32  guid4;           \
    /* +0x0028 */ uint32 pGameName;       \
    /* +0x002c */ int32  MajorVersion;    \
    /* +0x0030 */ int32  MinorVersion;    \
    /* +0x0034 */ int32  ReleaseVersion;  \
    /* +0x0038 */ int32  BuildVersion;    \
    /* +0x003c */ int32  xscreensize;     \
    /* +0x0040 */ int32  yscreensize;     \
    /* +0x0044 */ int32  screenflags;     \
    /* +0x0048 */ int32  crc;             \
    /* +0x004c */ uint8  md5[16];         \
    /* +0x005c */ int32  datetimeUTCLow;  \
    /* +0x0060 */ int32  datetimeUTCHigh;

struct YYHeader
{
    YYHEADER_COMMON
    /* +0x0064 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYHeader) == 104, "YYHeader size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader, count) == 0x64, "YYHeader::count offset mismatch");

struct YYHeader_000A
{
    YYHEADER_COMMON
    /* +0x0064 */ uint32 pDisplayName;
    /* +0x0068 */ int32  count;
};
YY_LAYOUT_ASSERT(sizeof(YYHeader_000A) == 108, "YYHeader_000A size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000A, pDisplayName) == 0x64, "YYHeader_000A::pDisplayName offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000A, count) == 0x68, "YYHeader_000A::count offset mismatch");

struct YYHeader_000B
{
    YYHEADER_COMMON
    /* +0x0064 */ uint32 pDisplayName;
    /* +0x0068 */ int32  Licensed_Low;
    /* +0x006c */ int32  Licensed_High;
    /* +0x0070 */ int32  count;
};
YY_LAYOUT_ASSERT(sizeof(YYHeader_000B) == 116, "YYHeader_000B size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000B, Licensed_Low) == 0x68, "YYHeader_000B::Licensed_Low offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000B, count) == 0x70, "YYHeader_000B::count offset mismatch");

struct YYHeader_000C
{
    YYHEADER_COMMON
    /* +0x0064 */ uint32 pDisplayName;
    /* +0x0068 */ int32  Licensed_Low;
    /* +0x006c */ int32  Licensed_High;
    /* +0x0070 */ int32  functionClasses_Low;
    /* +0x0074 */ int32  functionClasses_High;
    /* +0x0078 */ int32  count;
};
YY_LAYOUT_ASSERT(sizeof(YYHeader_000C) == 124, "YYHeader_000C size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000C, functionClasses_Low) == 0x70, "YYHeader_000C::functionClasses_Low offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000C, count) == 0x78, "YYHeader_000C::count offset mismatch");

struct YYHeader_000D
{
    YYHEADER_COMMON
    /* +0x0064 */ uint32 pDisplayName;
    /* +0x0068 */ int32  Licensed_Low;
    /* +0x006c */ int32  Licensed_High;
    /* +0x0070 */ int32  functionClasses_Low;
    /* +0x0074 */ int32  functionClasses_High;
    /* +0x0078 */ int32  steamAppId;
    /* +0x007c */ int32  count;
};
YY_LAYOUT_ASSERT(sizeof(YYHeader_000D) == 128, "YYHeader_000D size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000D, steamAppId) == 0x78, "YYHeader_000D::steamAppId offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000D, count) == 0x7c, "YYHeader_000D::count offset mismatch");

struct YYHeader_000E
{
    YYHEADER_COMMON
    /* +0x0064 */ uint32 pDisplayName;
    /* +0x0068 */ int32  Licensed_Low;
    /* +0x006c */ int32  Licensed_High;
    /* +0x0070 */ int32  functionClasses_Low;
    /* +0x0074 */ int32  functionClasses_High;
    /* +0x0078 */ int32  steamAppId;
    /* +0x007c */ int32  debuggerServerPort;
    /* +0x0080 */ int32  count;
};
YY_LAYOUT_ASSERT(sizeof(YYHeader_000E) == 132, "YYHeader_000E size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000E, debuggerServerPort) == 0x7c, "YYHeader_000E::debuggerServerPort offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYHeader_000E, count) == 0x80, "YYHeader_000E::count offset mismatch");

struct YYGMS2HeaderData
{
    /* +0x0000 */ float GameSpeed;
    /* +0x0004 */ int   AllowStatistics;
    /* +0x0008 */ uint8 GameGUID[16];
};
YY_LAYOUT_ASSERT(sizeof(YYGMS2HeaderData) == 24, "YYGMS2HeaderData size mismatch");

struct YYHeader_old
{
    /* +0x0000 */ int32 debug;
    /* +0x0004 */ char* pName;
    /* +0x0008 */ int32 roomMaxId;
    /* +0x000c */ int32 roomMaxTileId;
    /* +0x0010 */ int32 id;
    /* +0x0014 */ int32 buildNumber;
    /* +0x0018 */ int32 revisionNumber;
    /* +0x001c */ int32 guid3;
    /* +0x0020 */ int32 guid4;
    /* +0x0024 */ int32 count;
};
YY_LAYOUT_ASSERT(sizeof(YYHeader_old) == 40, "YYHeader_old size mismatch");

// ============================================================================
// Options Chunk Structures & Option Flags (YYFile.h:680-782)
// ============================================================================

struct YYOptions
{
    /* +0x0000 */ int fullScreen;
    /* +0x0004 */ int interpolatePixels;
    /* +0x0008 */ int useNewAudio;
    /* +0x000c */ int noBorder;
    /* +0x0010 */ int showCursor;
    /* +0x0014 */ int scale;
    /* +0x0018 */ int sizeable;
    /* +0x001c */ int stayOnTop;
    /* +0x0020 */ int windowColour;
    /* +0x0024 */ int changeResolution;
    /* +0x0028 */ int colorDepth;
    /* +0x002c */ int resolution;
    /* +0x0030 */ int frequency;
    /* +0x0034 */ int noButtons;
    /* +0x0038 */ int sync;
    /* +0x003c */ int screenKey;
    /* +0x0040 */ int helpKey;
    /* +0x0044 */ int quitKey;
    /* +0x0048 */ int saveKey;
    /* +0x004c */ int screenshotKey;
    /* +0x0050 */ int closeSec;
    /* +0x0054 */ int priority;
    /* +0x0058 */ int freeze;
    /* +0x005c */ int showProgress;
    /* +0x0060 */ int tpeBackImage;
    /* +0x0064 */ int tpeFrontImage;
    /* +0x0068 */ int tpeLoadImage;
    /* +0x006c */ int loadTransparent;
    /* +0x0070 */ int loadAlpha;
    /* +0x0074 */ int scaleProgress;
    /* +0x0078 */ int displayErrors;
    /* +0x007c */ int writeErrors;
    /* +0x0080 */ int abortErrors;
    /* +0x0084 */ int variableErrors;
    /* +0x0088 */ int ChangeEventOrder;
    /* +0x008c */ int count;
};
YY_LAYOUT_ASSERT(sizeof(YYOptions) == 144, "YYOptions size mismatch");

// Bit flags stored in YYOptions2::optionsFlags (YYFile.h:723)
enum
{
    YYOPTION_fullscreen                 = (1 << 0),
    YYOPTION_interpolatePixels          = (1 << 1),
    YYOPTION_useNewAudio                = (1 << 2),
    YYOPTION_noBorder                   = (1 << 3),
    YYOPTION_showCursor                 = (1 << 4),
    YYOPTION_sizeable                   = (1 << 5),
    YYOPTION_stayOnTop                  = (1 << 6),
    YYOPTION_changeResolution           = (1 << 7),
    YYOPTION_noButtons                  = (1 << 8),
    YYOPTION_screenKey                  = (1 << 9),
    YYOPTION_helpKey                    = (1 << 10),
    YYOPTION_quitKey                    = (1 << 11),
    YYOPTION_saveKey                    = (1 << 12),
    YYOPTION_screenshotKey              = (1 << 13),
    YYOPTION_closeSec                   = (1 << 14),
    YYOPTION_freeze                     = (1 << 15),
    YYOPTION_showProgress               = (1 << 16),
    YYOPTION_loadTransparent            = (1 << 17),
    YYOPTION_scaleProgress              = (1 << 18),
    YYOPTION_displayErrors              = (1 << 19),
    YYOPTION_writeErrors                = (1 << 20),
    YYOPTION_abortErrors                = (1 << 21),
    YYOPTION_variableErrors             = (1 << 22),
    YYOPTION_ChangeEventOrder           = (1 << 23),
    YYOPTION_useFrontTouch              = (1 << 24),
    YYOPTION_useRearTouch               = (1 << 25),
    YYOPTION_useFastCollision           = (1 << 26),
    YYOPTION_fastCollisionCompatibility = (1 << 27),
};

struct YYOptions2
{
    /* +0x0000 */ int64 optionsFlags;
    /* +0x0008 */ int   scale;
    /* +0x000c */ int   windowColour;
    /* +0x0010 */ int   colorDepth;
    /* +0x0014 */ int   resolution;
    /* +0x0018 */ int   frequency;
    /* +0x001c */ int   sync;
    /* +0x0020 */ int   priority;
    /* +0x0024 */ int   tpeBackImage;
    /* +0x0028 */ int   tpeFrontImage;
    /* +0x002c */ int   tpeLoadImage;
    /* +0x0030 */ int   loadAlpha;
    /* +0x0034 */ int   count;
};
YY_LAYOUT_ASSERT(sizeof(YYOptions2) == 56, "YYOptions2 size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYOptions2, scale) == 0x08, "YYOptions2::scale offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYOptions2, count) == 0x34, "YYOptions2::count offset mismatch");

struct YYOptionKVP
{
    /* +0x0000 */ uint32 key;
    /* +0x0004 */ uint32 value;
};
YY_LAYOUT_ASSERT(sizeof(YYOptionKVP) == 8, "YYOptionKVP size mismatch");

// ============================================================================
// Sound, Code, Extension, Debug, Texture, Language & Embedded Assets
// (YYFile.h:783-941)
// ============================================================================

struct YYSound
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ int    kind;
    /* +0x0008 */ uint32 pExtension;
    /* +0x000c */ uint32 pOrigName;
    /* +0x0010 */ int    effects;
    /* +0x0014 */ float  volume;
    /* +0x0018 */ float  pan;
    /* +0x001c */ int    preload;
    /* +0x0020 */ int    SampleIndex;
};
YY_LAYOUT_ASSERT(sizeof(YYSound) == 36, "YYSound size mismatch");

struct YYAudioGroup
{
    /* +0x0000 */ uint32 pName;
};
YY_LAYOUT_ASSERT(sizeof(YYAudioGroup) == 4, "YYAudioGroup size mismatch");

struct YYCode
{
    /* +0x0000 */ uint32 NameOffset;
    /* +0x0004 */ int    size;
    /* +0x0008 */ uint16 numlocalvars;
    /* +0x000a */ uint16 numargs;
    /* +0x000c */ int    offsetCodeBase;
    /* +0x0010 */ int    offsetStart;
};
YY_LAYOUT_ASSERT(sizeof(YYCode) == 20, "YYCode size mismatch");

struct YYExtensionFunctions
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ int    ID;
    /* +0x0008 */ int    Kind;
    /* +0x000c */ int    ReturnType;
    /* +0x0010 */ uint32 pExtName;
    /* +0x0014 */ int    ArgCount;
};
YY_LAYOUT_ASSERT(sizeof(YYExtensionFunctions) == 24, "YYExtensionFunctions size mismatch");

struct YYExtensionIncludes
{
    /* +0x0000 */ uint32 pFilename;
    /* +0x0004 */ uint32 pFinalFunc;
    /* +0x0008 */ uint32 pInitFunc;
    /* +0x000c */ int    Kind;
};
YY_LAYOUT_ASSERT(sizeof(YYExtensionIncludes) == 16, "YYExtensionIncludes size mismatch");

struct YYExtension
{
    /* +0x0000 */ uint32 pFolderName;
    /* +0x0004 */ uint32 pName;
    /* +0x0008 */ uint32 pClassName;
};
YY_LAYOUT_ASSERT(sizeof(YYExtension) == 12, "YYExtension size mismatch");

struct YYDebugScript
{
    /* +0x0000 */ uint32 pScript;
};
YY_LAYOUT_ASSERT(sizeof(YYDebugScript) == 4, "YYDebugScript size mismatch");

struct YYDebugInfo
{
    /* +0x0000 */ int count;
};
YY_LAYOUT_ASSERT(sizeof(YYDebugInfo) == 4, "YYDebugInfo size mismatch");

struct YYTextureInfo
{
    /* +0x0000 */ int32  Flags;
    /* +0x0004 */ uint32 pTexture;
};
YY_LAYOUT_ASSERT(sizeof(YYTextureInfo) == 8, "YYTextureInfo size mismatch");

struct YYTextureInfo2
{
    /* +0x0000 */ int32  Flags;
    /* +0x0004 */ int32  MipsToGenerate;
    /* +0x0008 */ uint32 pTexture;
};
YY_LAYOUT_ASSERT(sizeof(YYTextureInfo2) == 12, "YYTextureInfo2 size mismatch");

struct YYLanguages
{
    /* +0x0000 */ int32 version;
    /* +0x0004 */ int32 numlanguages;
    /* +0x0008 */ int32 numstrings;
};
YY_LAYOUT_ASSERT(sizeof(YYLanguages) == 12, "YYLanguages size mismatch");

struct YYLanguage
{
    /* +0x0000 */ int32 lang;
    /* +0x0004 */ int32 region;
};
YY_LAYOUT_ASSERT(sizeof(YYLanguage) == 8, "YYLanguage size mismatch");

struct YYEmbeddedGlyph
{
    /* +0x0000 */ uint16     c;
    /* +0x0002 */ int16      x;
    /* +0x0004 */ int16      y;
    /* +0x0006 */ int16      w;
    /* +0x0008 */ int16      h;
    /* +0x000a */ int16      shift;
    /* +0x000c */ int16      offset;
    /* +0x000e */ int16      count;
    /* +0x0010 */ YYKerning* pKerning;
};
YY_LAYOUT_ASSERT(sizeof(YYEmbeddedGlyph) == 20, "YYEmbeddedGlyph size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYEmbeddedGlyph, pKerning) == 0x10, "YYEmbeddedGlyph::pKerning offset mismatch");

struct YYEmbeddedFont
{
    /* +0x0000 */ char*            pName;
    /* +0x0004 */ char*            pFontName;
    /* +0x0008 */ int32            size;
    /* +0x000c */ int32            bold;
    /* +0x0010 */ int32            italic;
    /* +0x0014 */ int32            first;
    /* +0x0018 */ int32            last;
    /* +0x001c */ float            scaleX;
    /* +0x0020 */ float            scaleY;
    /* +0x0024 */ int32            count;
    /* +0x0028 */ YYEmbeddedGlyph* pGlyphs;
    /* +0x002c */ int32            numKernStructs;
    /* +0x0030 */ int              pngSize;
    /* +0x0034 */ uint8*           pPNGData;
};
YY_LAYOUT_ASSERT(sizeof(YYEmbeddedFont) == 56, "YYEmbeddedFont size mismatch");
YY_LAYOUT_ASSERT(offsetof(YYEmbeddedFont, pGlyphs) == 0x28, "YYEmbeddedFont::pGlyphs offset mismatch");
YY_LAYOUT_ASSERT(offsetof(YYEmbeddedFont, pPNGData) == 0x34, "YYEmbeddedFont::pPNGData offset mismatch");

struct YYEmbeddedImage
{
    /* +0x0000 */ uint32 pName;
    /* +0x0004 */ uint32 tpe;
};
YY_LAYOUT_ASSERT(sizeof(YYEmbeddedImage) == 8, "YYEmbeddedImage size mismatch");

struct SubFunction
{
    /* +0x0000 */ char* pName;
    /* +0x0004 */ int   codeIndex;
    /* +0x0008 */ int   offset;
};
YY_LAYOUT_ASSERT(sizeof(SubFunction) == 12, "SubFunction size mismatch");

extern uint8* g_pWADBaseAddress;

#endif // __YYFILE_H__
