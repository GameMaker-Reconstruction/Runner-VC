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
    int16 x;
    int16 y;
    int16 w;
    int16 h;
    int16 XOffset;
    int16 YOffset;
    int16 CropWidth;
    int16 CropHeight;
    int16 ow;
    int16 oh;
    int16 tp;
};

struct YYSprite
{
    uint32 pName;
    int32  width;
    int32  height;
    int32  bboxLeft;
    int32  bboxRight;
    int32  bboxBottom;
    int32  bboxTop;
    int32  transparent;
    int32  smooth;
    int32  preload;
    int32  bboxMode;
    int32  colCheck;
    int32  xOrigin;
    int32  yOrigin;
    int32  count;
};

struct YYSpriteExt
{
    int32 spriteversion;
    int32 spritetype;
};

struct YYSpriteExt2
{
    float playbackspeed;
    int32 playbackspeedtype;
};

// ============================================================================
// Background Structures (YYFile.h:75-101)
// ============================================================================

struct YYBackground
{
    int32 pName;
    int32 transparent;
    int32 smooth;
    int32 preload;
    int32 pTPE;
};

struct YYBackgroundExt : public YYBackground
{
    int32 version;
};

struct YYBackground2 : public YYBackgroundExt
{
    int32 tilewidth;
    int32 tileheight;
    int32 tilehsep;
    int32 tilevsep;
    int32 tilecolumns;
    int32 frames;
    int32 tilecount;
    int32 unused_padding;
    int64 framelength_micros;
};

// ============================================================================
// Path, Script, Shader, and Font Structures (YYFile.h:104-187)
// ============================================================================

struct YYPath
{
    uint32 pName;
    int32  kind;
    int32  closed;
    int32  precision;
    int32  count;
};

struct YYPathPoint
{
    float x;
    float y;
    float speed;
};

struct YYScript
{
    uint32 pName;
    uint32 script;
};

struct YYShader
{
    uint32 pName;
    int    ShaderType;
    uint32 GLSLES_VShader;
    uint32 GLSLES_FShader;
    uint32 GLSL_VShader;
    uint32 GLSL_FShader;
    uint32 HLSL9_VShader;
    uint32 HLSL9_PShader;
    uint32 HLSL11_VShader;
    uint32 HLSL11_PShader;
    int    AttributeCount;
};

struct YYFont
{
    uint32 pName;
    uint32 pFontName;
    int32  size;
    int32  bold;
    int32  italic;
    int32  first;
    int32  last;
    uint32 tpe;
    float  scaleX;
    float  scaleY;
    int32  count;
};

struct YYGlyph2
{
    uint16 c;
    int16  x;
    int16  y;
    int16  w;
    int16  h;
    int16  shift;
    int16  offset;
    int16  count;
};

struct YYKerning
{
    int16 other;
    int16 amount;
};

// ============================================================================
// Event, Action, Timeline, and Object Structures (YYFile.h:189-290)
// ============================================================================

struct YYAction
{
    int32  libID;
    int32  id;
    int32  kind;
    int32  useRelative;
    int32  isQuestion;
    int32  useApplyTo;
    int32  exeType;
    uint32 name;
    uint32 code;
    int32  argCount;
    int32  who;
    int32  relative;
    int32  isNot;
    int    countArgs;
};

struct YYEvent
{
    int32 count;
};

struct YYTimeline
{
    uint32 pName;
    int32  count;
};

struct YYTimelineEntry
{
    int32  key;
    uint32 value;
};

struct YYObject
{
    uint32 pName;
    int32  spriteIndex;
    int32  visible;
    int32  solid;
    int32  depth;
    int32  persistent;
    int32  parent;
    int32  mask;
};

struct YYObjectPhysics
{
    int32 physicsObject;
    int32 physicsSensor;
    int32 physicsShape;
    float physicsDensity;
    float physicsRestitution;
    int32 physicsGroup;
    float physicsLinearDamping;
    float physicsAngularDamping;
    int32 physicsVertexCount;
};

struct YYObjectPhysicsWad9 : public YYObjectPhysics
{
    float physicsFriction;
    int32 physicsAwake;
    int32 physicsKinematic;
};

struct YYObjectEntryCount
{
    int32 count;
};

struct YYObjectEntry
{
    int32 count;
};

struct YYObjectEntryLevel2
{
    int32 key;
    int32 count;
};

// ============================================================================
// Room and GMS2 Layer Structures (YYFile.h:292-551)
// ============================================================================

struct YYRoomBackgrounds
{
    int32 count;
};

struct YYRoomViews
{
    int32 count;
};

struct YYRoomInstances
{
    int32 count;
};

struct YYRoomTiles
{
    int32 count;
};

struct YYRoom
{
    uint32 pName;
    uint32 pCaption;
    int    width;
    int    height;
    int    speed;
    int    persistent;
    int    colour;
    int    showColour;
    uint32 pCode;
    int    enableViews;
    uint32 pBackgrounds;
    uint32 pViews;
    uint32 pInstances;
    uint32 pTiles;
    int    physicsWorld;
    int    physicsWorldTop;
    int    physicsWorldLeft;
    int    physicsWorldRight;
    int    physicsWorldBottom;
    float  physicsWorldGravityX;
    float  physicsWorldGravityY;
    float  physicsWorldPixToMeters;
};

struct YYRoom2 : public YYRoom
{
    uint32 pLayers;
};

struct YYRoomBackground
{
    int32 visible;
    int32 foreground;
    int32 index;
    int32 x;
    int32 y;
    int32 hTiled;
    int32 vTiled;
    int32 hSpeed;
    int32 vSpeed;
    int32 stretch;
};

struct YYRoomView
{
    int32 visible;
    int32 xview;
    int32 yview;
    int32 wview;
    int32 hview;
    int32 xport;
    int32 yport;
    int32 wport;
    int32 hport;
    int32 hborder;
    int32 vborder;
    int32 hspeed;
    int32 vspeed;
    int32 index;
};

struct YYRoomInstance5
{
    int32  x;
    int32  y;
    int32  index;
    int32  id;
    uint32 pCode;
    float  scaleX;
    float  scaleY;
    int32  colour;
    float  rotation;
    uint32 pPreCode;
};

struct YYRoomTile3
{
    int32 x;
    int32 y;
    int32 index;
    int32 xo;
    int32 yo;
    int32 w;
    int32 h;
    int32 depth;
    int32 id;
    float scaleX;
    float scaleY;
    int32 colour;
};

struct YYRoomBackground2
{
    int32 visible;
    int32 foreground;
    int32 index;
    int32 hTiled;
    int32 vTiled;
    int32 stretch;
    int32 colour;
    float firstframe;
    float framespeed;
    int32 speedtype;
};

struct YYRoomLayers
{
    int32 count;
};

struct YYRoomLayer
{
    int32 pName;
    int32 id;
    int32 type;
    int32 depth;
    float x;
    float y;
    float hspeed;
    float vspeed;
    int32 visible;
};

struct YYBackgroundLayerData
{
    YYRoomBackground2 back;
};

struct YYInstanceLayerData
{
    int32 count;
};

struct YYAssetLayerData
{
    uint32 pTiles;
    uint32 pSprites;
};

struct YYTileLayerData
{
    int32 index;
    int   mapwidth;
    int   mapheight;
};

struct YYAssetLayerSprites
{
    int32 count;
};

struct YYAssetLayerSpriteData
{
    int32 pName;
    int32 index;
    int32 x;
    int32 y;
    float scalex;
    float scaley;
    int32 colour;
    float imagespeed;
    int32 speedtype;
    float imageindex;
    float angle;
};

// ============================================================================
// GEN8 Header Structures (YYFile.h:599-677)
// ============================================================================

#define YYHEADER_COMMON                   \
    int32  debug;           \
    uint32 pName;           \
    uint32 pConfig;         \
    int32  roomMaxId;       \
    int32  roomMaxTileId;   \
    int32  id;              \
    int32  buildNumber;     \
    int32  revisionNumber;  \
    int32  guid3;           \
    int32  guid4;           \
    uint32 pGameName;       \
    int32  MajorVersion;    \
    int32  MinorVersion;    \
    int32  ReleaseVersion;  \
    int32  BuildVersion;    \
    int32  xscreensize;     \
    int32  yscreensize;     \
    int32  screenflags;     \
    int32  crc;             \
    uint8  md5[16];         \
    int32  datetimeUTCLow;  \
    int32  datetimeUTCHigh;

struct YYHeader
{
    YYHEADER_COMMON
    int32 count;
};

struct YYHeader_000A
{
    YYHEADER_COMMON
    uint32 pDisplayName;
    int32  count;
};

struct YYHeader_000B
{
    YYHEADER_COMMON
    uint32 pDisplayName;
    int32  Licensed_Low;
    int32  Licensed_High;
    int32  count;
};

struct YYHeader_000C
{
    YYHEADER_COMMON
    uint32 pDisplayName;
    int32  Licensed_Low;
    int32  Licensed_High;
    int32  functionClasses_Low;
    int32  functionClasses_High;
    int32  count;
};

struct YYHeader_000D
{
    YYHEADER_COMMON
    uint32 pDisplayName;
    int32  Licensed_Low;
    int32  Licensed_High;
    int32  functionClasses_Low;
    int32  functionClasses_High;
    int32  steamAppId;
    int32  count;
};

struct YYHeader_000E
{
    YYHEADER_COMMON
    uint32 pDisplayName;
    int32  Licensed_Low;
    int32  Licensed_High;
    int32  functionClasses_Low;
    int32  functionClasses_High;
    int32  steamAppId;
    int32  debuggerServerPort;
    int32  count;
};

struct YYGMS2HeaderData
{
    float GameSpeed;
    int   AllowStatistics;
    uint8 GameGUID[16];
};

struct YYHeader_old
{
    int32 debug;
    char* pName;
    int32 roomMaxId;
    int32 roomMaxTileId;
    int32 id;
    int32 buildNumber;
    int32 revisionNumber;
    int32 guid3;
    int32 guid4;
    int32 count;
};

// ============================================================================
// Options Chunk Structures & Option Flags (YYFile.h:680-782)
// ============================================================================

struct YYOptions
{
    int fullScreen;
    int interpolatePixels;
    int useNewAudio;
    int noBorder;
    int showCursor;
    int scale;
    int sizeable;
    int stayOnTop;
    int windowColour;
    int changeResolution;
    int colorDepth;
    int resolution;
    int frequency;
    int noButtons;
    int sync;
    int screenKey;
    int helpKey;
    int quitKey;
    int saveKey;
    int screenshotKey;
    int closeSec;
    int priority;
    int freeze;
    int showProgress;
    int tpeBackImage;
    int tpeFrontImage;
    int tpeLoadImage;
    int loadTransparent;
    int loadAlpha;
    int scaleProgress;
    int displayErrors;
    int writeErrors;
    int abortErrors;
    int variableErrors;
    int ChangeEventOrder;
    int count;
};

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
    int64 optionsFlags;
    int   scale;
    int   windowColour;
    int   colorDepth;
    int   resolution;
    int   frequency;
    int   sync;
    int   priority;
    int   tpeBackImage;
    int   tpeFrontImage;
    int   tpeLoadImage;
    int   loadAlpha;
    int   count;
};

struct YYOptionKVP
{
    uint32 key;
    uint32 value;
};

// ============================================================================
// Sound, Code, Extension, Debug, Texture, Language & Embedded Assets
// (YYFile.h:783-941)
// ============================================================================

struct YYSound
{
    uint32 pName;
    int    kind;
    uint32 pExtension;
    uint32 pOrigName;
    int    effects;
    float  volume;
    float  pan;
    int    preload;
    int    SampleIndex;
};

struct YYAudioGroup
{
    uint32 pName;
};

struct YYCode
{
    uint32 NameOffset;
    int    size;
    uint16 numlocalvars;
    uint16 numargs;
    int    offsetCodeBase;
    int    offsetStart;
};

struct YYExtensionFunctions
{
    uint32 pName;
    int    ID;
    int    Kind;
    int    ReturnType;
    uint32 pExtName;
    int    ArgCount;
};

struct YYExtensionIncludes
{
    uint32 pFilename;
    uint32 pFinalFunc;
    uint32 pInitFunc;
    int    Kind;
};

struct YYExtension
{
    uint32 pFolderName;
    uint32 pName;
    uint32 pClassName;
};

struct YYDebugScript
{
    uint32 pScript;
};

struct YYDebugInfo
{
    int count;
};

struct YYTextureInfo
{
    int32  Flags;
    uint32 pTexture;
};

struct YYTextureInfo2
{
    int32  Flags;
    int32  MipsToGenerate;
    uint32 pTexture;
};

struct YYLanguages
{
    int32 version;
    int32 numlanguages;
    int32 numstrings;
};

struct YYLanguage
{
    int32 lang;
    int32 region;
};

struct YYEmbeddedGlyph
{
    uint16     c;
    int16      x;
    int16      y;
    int16      w;
    int16      h;
    int16      shift;
    int16      offset;
    int16      count;
    YYKerning* pKerning;
};

struct YYEmbeddedFont
{
    char*            pName;
    char*            pFontName;
    int32            size;
    int32            bold;
    int32            italic;
    int32            first;
    int32            last;
    float            scaleX;
    float            scaleY;
    int32            count;
    YYEmbeddedGlyph* pGlyphs;
    int32            numKernStructs;
    int              pngSize;
    uint8*           pPNGData;
};

struct YYEmbeddedImage
{
    uint32 pName;
    uint32 tpe;
};

struct SubFunction
{
    char* pName;
    int   codeIndex;
    int   offset;
};

extern uint8* g_pWADBaseAddress;

#endif // __YYFILE_H__
