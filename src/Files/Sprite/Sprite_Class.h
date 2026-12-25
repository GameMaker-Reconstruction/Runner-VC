#ifndef __SPRITE_CLASS_H__
#define __SPRITE_CLASS_H__

// ============================================================================
// Files/Sprite/Sprite_Class.h
// Defines SWF vector sprite data structures, collision mask arrays, and the
// core CSprite resource class (bitmap, SWF vector, and Spine skeleton sprites).
// ============================================================================

#include <stddef.h>
#include <stdint.h>

#include "Platform/common.h"
#include "Platform/Matrix.h"
#include "Files/Base/Common.h"
#include "Files/Platform/IBitmap.h"

#ifndef __defined_TColor__
#define __defined_TColor__
typedef unsigned int TColor;
#endif

#ifndef __defined_PYYRECT__
#define __defined_PYYRECT__
typedef YYRECT* PYYRECT;
#endif

// Forward declarations for peer/later-layer types
class  CBitmap32;
class  CSkeletonSprite;
class  CStream;
class  Texture;
struct YYTPageEntry;
struct YYSprite;

#include "Files/Graphics/Graphics_Bitmap32.h"


// ============================================================================
// Sprite playback speed, type, and SWF vector enums
// ============================================================================

enum
{
    ePlaybackSpeedType_FramesPerSecond    = 0,
    ePlaybackSpeedType_FramesPerGameFrame = 1,
};

enum
{
    eSWFFillType_Invalid  = 0,
    eSWFFillType_Solid    = 1,
    eSWFFillType_Gradient = 2,
    eSWFFillType_Bitmap   = 3,
};

enum
{
    eSWFGradType_Linear = 0,
    eSWFGradType_Radial = 1,
};

enum
{
    eDIType_Invalid = 0,
    eDIType_Shape   = 1,
    eDIType_Bitmap  = 2,
};

enum
{
    eBitmapFillType_Repeat      = 0,
    eBitmapFillType_Clamp       = 1,
    eBitmapFillType_RepeatPoint = 2,
    eBitmapFillType_ClampPoint  = 3,
};

enum
{
    SPRITETYPE_BITMAP = 0,
    SPRITETYPE_SWF    = 1,
    SPRITETYPE_SPINE  = 2,
};

// ============================================================================
// SWF Vector Sprite Structures (exact 32-bit i386 DWARF layouts)
// ============================================================================

struct SWF_SubShape
{
    /* +0x0000 */ float*          Points;
    /* +0x0004 */ unsigned short* Lines;
    /* +0x0008 */ unsigned short* Triangles;

    /* +0x000c */ float*          LinePoints;
    /* +0x0010 */ unsigned short* LineTriangles;

    /* +0x0014 */ unsigned short* AAlines;
    /* +0x0018 */ float*          AAvectors;

    /* +0x001c */ unsigned short* LineAAlines;
    /* +0x0020 */ float*          LineAAvectors;

    /* +0x0024 */ int             FillStyle0;
    /* +0x0028 */ int             FillStyle1;
    /* +0x002c */ int             LineStyle;

    /* +0x0030 */ unsigned int    numPoints;
    /* +0x0034 */ unsigned int    numLines;
    /* +0x0038 */ unsigned int    numTriangles;

    /* +0x003c */ unsigned int    numLinePoints;
    /* +0x0040 */ unsigned int    numLineTriangles;

    /* +0x0044 */ unsigned int    numAAlines;
    /* +0x0048 */ unsigned int    numAAvectors;

    /* +0x004c */ unsigned int    numLineAAlines;
    /* +0x0050 */ unsigned int    numLineAAvectors;
};
YY_LAYOUT_ASSERT(sizeof(SWF_SubShape) == 84, "SWF_SubShape size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_SubShape, LinePoints) == 0x0c, "SWF_SubShape::LinePoints offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_SubShape, FillStyle0) == 0x24, "SWF_SubShape::FillStyle0 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_SubShape, numPoints) == 0x30, "SWF_SubShape::numPoints offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_SubShape, numLineAAvectors) == 0x50, "SWF_SubShape::numLineAAvectors offset mismatch");

struct SWF_GradientRecord
{
    /* +0x0000 */ int          ratio;
    /* +0x0004 */ unsigned int col;
};
YY_LAYOUT_ASSERT(sizeof(SWF_GradientRecord) == 8, "SWF_GradientRecord size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_GradientRecord, col) == 0x04, "SWF_GradientRecord::col offset mismatch");

struct SWF_FillStyleData
{
    /* +0x0000 */ unsigned int type;
};
YY_LAYOUT_ASSERT(sizeof(SWF_FillStyleData) == 4, "SWF_FillStyleData size mismatch");

struct SWF_SolidFillStyleData : public SWF_FillStyleData
{
    /* +0x0004 */ unsigned int col;
};
YY_LAYOUT_ASSERT(sizeof(SWF_SolidFillStyleData) == 8, "SWF_SolidFillStyleData size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_SolidFillStyleData, col) == 0x04, "SWF_SolidFillStyleData::col offset mismatch");

struct SWF_GradientFillStyleData : public SWF_FillStyleData
{
    /* +0x0004 */ int                 gradType;
    /* +0x0008 */ int                 tpeindex;
    /* +0x000c */ yyMatrix            transMat;
    /* +0x004c */ int                 numRecords;
    /* +0x0050 */ SWF_GradientRecord* pRecords;
    /* +0x0054 */ int                 texture;
    /* +0x0058 */ void*               pTexture;
};
YY_LAYOUT_ASSERT(sizeof(SWF_GradientFillStyleData) == 92, "SWF_GradientFillStyleData size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_GradientFillStyleData, transMat) == 0x0c, "SWF_GradientFillStyleData::transMat offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_GradientFillStyleData, numRecords) == 0x4c, "SWF_GradientFillStyleData::numRecords offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_GradientFillStyleData, pTexture) == 0x58, "SWF_GradientFillStyleData::pTexture offset mismatch");

struct SWF_BitmapFillStyleData : public SWF_FillStyleData
{
    /* +0x0004 */ int      bitmapFillType;
    /* +0x0008 */ int      charID;
    /* +0x000c */ int      charIndex;
    /* +0x0010 */ yyMatrix transMat;
};
YY_LAYOUT_ASSERT(sizeof(SWF_BitmapFillStyleData) == 80, "SWF_BitmapFillStyleData size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_BitmapFillStyleData, charIndex) == 0x0c, "SWF_BitmapFillStyleData::charIndex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_BitmapFillStyleData, transMat) == 0x10, "SWF_BitmapFillStyleData::transMat offset mismatch");

struct SWF_LineStyleData
{
    /* +0x0000 */ unsigned int col;
};
YY_LAYOUT_ASSERT(sizeof(SWF_LineStyleData) == 4, "SWF_LineStyleData size mismatch");

struct SWF_StyleGroup
{
    /* +0x0000 */ SWF_SubShape*       SubShapes;
    /* +0x0004 */ SWF_FillStyleData** FillStyles;
    /* +0x0008 */ SWF_LineStyleData*  LineStyles;
    /* +0x000c */ unsigned int        numSubShapes;
    /* +0x0010 */ unsigned int        numFillStyles;
    /* +0x0014 */ unsigned int        numLineStyles;
};
YY_LAYOUT_ASSERT(sizeof(SWF_StyleGroup) == 24, "SWF_StyleGroup size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_StyleGroup, numSubShapes) == 0x0c, "SWF_StyleGroup::numSubShapes offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_StyleGroup, numLineStyles) == 0x14, "SWF_StyleGroup::numLineStyles offset mismatch");

struct SWF_DictionaryItem
{
    /* +0x0000 */ unsigned int type;
    /* +0x0004 */ int          ID;
};
YY_LAYOUT_ASSERT(sizeof(SWF_DictionaryItem) == 8, "SWF_DictionaryItem size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_DictionaryItem, ID) == 0x04, "SWF_DictionaryItem::ID offset mismatch");

struct SWF_Shape : public SWF_DictionaryItem
{
    /* +0x0008 */ SWF_StyleGroup* StyleGroups;
    /* +0x000c */ float           minX;
    /* +0x0010 */ float           maxX;
    /* +0x0014 */ float           minY;
    /* +0x0018 */ float           maxY;
    /* +0x001c */ unsigned int    numStyleGroups;
};
YY_LAYOUT_ASSERT(sizeof(SWF_Shape) == 32, "SWF_Shape size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_Shape, StyleGroups) == 0x08, "SWF_Shape::StyleGroups offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_Shape, numStyleGroups) == 0x1c, "SWF_Shape::numStyleGroups offset mismatch");

struct SWF_Bitmap : public SWF_DictionaryItem
{
    /* +0x0008 */ int   texture;
    /* +0x000c */ void* pTexture;
    /* +0x0010 */ int   tpeindex;
    /* +0x0014 */ int   width;
    /* +0x0018 */ int   height;
};
YY_LAYOUT_ASSERT(sizeof(SWF_Bitmap) == 28, "SWF_Bitmap size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_Bitmap, tpeindex) == 0x10, "SWF_Bitmap::tpeindex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_Bitmap, height) == 0x18, "SWF_Bitmap::height offset mismatch");

struct SWF_TimelineObject
{
    /* +0x0000 */ int      ID;
    /* +0x0004 */ int      index;
    /* +0x0008 */ int      depth;
    /* +0x000c */ int      clipDepth;
    /* +0x0010 */ int      colTransMul[4];
    /* +0x0020 */ int      colTransAdd[4];
    /* +0x0030 */ int      colTransAddZeroAlpha[4];
    /* +0x0040 */ float    minX;
    /* +0x0044 */ float    maxX;
    /* +0x0048 */ float    minY;
    /* +0x004c */ float    maxY;
    /* +0x0050 */ yyMatrix transMat;
};
YY_LAYOUT_ASSERT(sizeof(SWF_TimelineObject) == 144, "SWF_TimelineObject size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_TimelineObject, colTransMul) == 0x10, "SWF_TimelineObject::colTransMul offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_TimelineObject, colTransAdd) == 0x20, "SWF_TimelineObject::colTransAdd offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_TimelineObject, colTransAddZeroAlpha) == 0x30, "SWF_TimelineObject::colTransAddZeroAlpha offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_TimelineObject, minX) == 0x40, "SWF_TimelineObject::minX offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_TimelineObject, transMat) == 0x50, "SWF_TimelineObject::transMat offset mismatch");

struct SWF_TimelineFrame
{
    /* +0x0000 */ SWF_TimelineObject* Objects;
    /* +0x0004 */ float               minX;
    /* +0x0008 */ float               maxX;
    /* +0x000c */ float               minY;
    /* +0x0010 */ float               maxY;
    /* +0x0014 */ int                 numObjects;
};
YY_LAYOUT_ASSERT(sizeof(SWF_TimelineFrame) == 24, "SWF_TimelineFrame size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_TimelineFrame, numObjects) == 0x14, "SWF_TimelineFrame::numObjects offset mismatch");

struct SWF_Timeline
{
    /* +0x0000 */ SWF_TimelineFrame* Frames;
    /* +0x0004 */ int                FrameRate;
    /* +0x0008 */ float              minX;
    /* +0x000c */ float              maxX;
    /* +0x0010 */ float              minY;
    /* +0x0014 */ float              maxY;
    /* +0x0018 */ int                numFrames;
};
YY_LAYOUT_ASSERT(sizeof(SWF_Timeline) == 28, "SWF_Timeline size mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_Timeline, FrameRate) == 0x04, "SWF_Timeline::FrameRate offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SWF_Timeline, numFrames) == 0x18, "SWF_Timeline::numFrames offset mismatch");

// ============================================================================
// Collision Mask and Sprite Dynamic Array Wrappers
// ============================================================================

struct CMask
{
    /* +0x0000 */ int   length;
    /* +0x0004 */ bool* arr;
};
YY_LAYOUT_ASSERT(sizeof(CMask) == 8, "CMask size mismatch");
YY_LAYOUT_ASSERT(offsetof(CMask, arr) == 0x04, "CMask::arr offset mismatch");

struct DynamicArrayOfCMask
{
    /* +0x0000 */ int    length;
    /* +0x0004 */ CMask* arr;
};
YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCMask) == 8, "DynamicArrayOfCMask size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCMask, arr) == 0x04, "DynamicArrayOfCMask::arr offset mismatch");

class CSprite;

struct DynamicArrayOfCSprite
{
    /* +0x0000 */ int       length;
    /* +0x0004 */ CSprite** arr;
};
YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCSprite) == 8, "DynamicArrayOfCSprite size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCSprite, arr) == 0x04, "DynamicArrayOfCSprite::arr offset mismatch");

// ============================================================================
// CSprite (Files/Sprite/Sprite_Class.h:316, sizeof == 136 / 0x88)
// ============================================================================

class CSprite
{
private:
    static bool ms_ignoreCull;

public:
    static void SetIgnoreCull(bool _b) { ms_ignoreCull = _b; }
    static bool GetCull()              { return ms_ignoreCull; }

    /* +0x0004 */ int                     i_bboxmode;
    /* +0x0008 */ YYRECT                  i_bbox;
    /* +0x0018 */ int                     i_numb;
    /* +0x001c */ int                     i_w;
    /* +0x0020 */ int                     i_h;
    /* +0x0024 */ int                     i_xorig;
    /* +0x0028 */ int                     i_yorig;
    /* +0x002c */ int                     i_cullRadius;
    /* +0x0030 */ bool                    i_colcheck;
    /* +0x0031 */ bool                    i_rotatedBounds;
    /* +0x0032 */ bool                    i_maskcreated;
    /* +0x0033 */ bool                    i_transp;
    /* +0x0034 */ bool                    i_smooth;
    /* +0x0035 */ bool                    i_preload;
    /* +0x0036 */ bool                    i_sepmasks;
    /* +0x0037 */ bool                    i_localTPE;
    /* +0x0038 */ int                     i_numLocalTPE;
    /* +0x003c */ DynamicArrayOfCMask     i_colmask;
    /* +0x0044 */ DynamicArrayOfCBitmap32 i_bitmaps;
    /* +0x004c */ DynamicArrayOfInteger   i_tex;
    /* +0x0054 */ YYTPageEntry**          i_ppTPE;
    /* +0x0058 */ CSkeletonSprite*        m_pSkeleton;
    /* +0x005c */ String                  m_name;
    /* +0x0060 */ int                     m_index;
    /* +0x0064 */ int                     i_WADmaskcount;
    /* +0x0068 */ uint8*                  m_pWADMaskBase;
    /* +0x006c */ float                   m_playbackSpeed;
    /* +0x0070 */ int                     m_playbackSpeedType;

    void Set_BoundingBox(YYRECT val);
    void Set_BoundingBoxMode(int val);
    void Set_CollisionChecking(bool val);
    void ComputeBoundingBox();
    void LoadStrip(IBitmapLoader* pLoader, bool transp, bool smooth, int _imgnumb, bool _useAlpha);
    void LoadFromAnimation(IBitmapLoader* pLoader, bool transp, bool smooth);

    void CreateMask();
    void FreeMask();
    void ComputeMask(bool sepmasks, int mode, const YYRECT& rect, int kind, int tolerance);
    void UnpackWADMask(int ind);

private:
    void TMaskCreate(CMask* mask, CMask* mask2, CBitmap32* bmp, int kind, int tolerance, int mode);

public:
    CSprite();
    virtual ~CSprite();
    void Free();

    // Property accessors
    void          SetBoundingBoxMode(int _mode);
    void          SetBoundingBox(YYRECT* _bbox);
    void          SetCollisionChecking(bool _colcheck);
    int           GetType()              { return m_type; }
    int           GetCount()             { return i_numb; }
    int           GetWidth()             { return i_w; }
    int           GetHeight()            { return i_h; }
    bool          GetTransparent()       { return i_transp; }
    bool          GetSmooth()            { return i_smooth; }
    bool          GetPreload()           { return i_preload; }
    int           GetXOrigin()           { return i_xorig; }
    int           GetYOrigin()           { return i_yorig; }
    void          SetXOrigin(int _val)   { i_xorig = _val; }
    void          SetYOrigin(int _val)   { i_yorig = _val; }
    int           GetBoundingBoxMode()   { return i_bboxmode; }
    bool          GetCollisionChecking() { return i_colcheck; }
    const YYRECT* GetBoundingBox()       { return &i_bbox; }

    // Collision checking routines
    void ComputeCollisionMask();

    bool PreciseCollision(
        int img1, YYRECT* bb1, int x1, int y1, float scale1x, float scale1y, float angle1,
        CSprite* spr, int img2, YYRECT* bb2, int x2, int y2, float scale2x, float scale2y, float angle2);

    bool PreciseCollisionPoint(
        int img1, YYRECT* bb1, int x1, int y1, float scalex, float scaley, float angle,
        int xp, int yp);

    bool PreciseCollisionRectangle(
        int img1, YYRECT* bb1, int x1, int y1, float scalex, float scaley, float angle,
        YYRECT* rr);

    bool PreciseCollisionEllipse(
        int img1, YYRECT* bb1, int x1, int y1, float scalex, float scaley, float angle,
        YYRECT* _rr);

    bool PreciseCollisionLine(
        int img1, YYRECT* bb1, int x1, int y1, float scalex, float scaley, float angle,
        int xl, int yl, int xr, int yr);

    // Loading & creation routines
    bool LoadFromFile(String fname, int imgnumb, bool precise, bool transp, bool smooth, bool preload, int xorig, int yorig, bool usealpha);
    bool LoadFromData(void* pData, int w, int h, int imgnumb, bool transp, bool smooth, bool preload, int xorig, int yorig, bool usealpha);
    bool LoadFromPNGData(void* pData, int size, int imgnumb, bool transp, bool smooth, bool preload, int xorig, int yorig, bool usealpha);
    bool LoadFromJPEGData(void* pData, int size, int imgnumb, bool transp, bool smooth, bool preload, int xorig, int yorig, bool usealpha);
    bool LoadFromGIFData(void* pData, int size, int imgnumb, bool transp, bool smooth, bool preload, int xorig, int yorig, bool usealpha);

    void CreateFromBitmap(IBitmap* bbb, bool precise, bool transp, bool smooth, bool preload, int xo, int yo, bool usealpha);
    void AddFromBitmap(IBitmap* bbb, bool transp, bool smooth, bool usealpha);
    void AddFromSprite(CSprite* spr);
    void SetAlphaFromSprite(CSprite* spr);

    // Texture management
    void     InitTexture();
    void     FreeTexture();
    intptr_t GetTexture(int ind);
    void     InitLocalTPE();

    // Drawing routines
    void DrawSimple(int ind, float x, float y);
    void Draw(int ind, float x, float y, float xscale, float yscale, float angle, TColor col, float alpha);
    void DrawStretched(int ind, float x, float y, float w, float h, TColor col, float alpha);
    void DrawPart(int ind, float left, float top, float w, float h, float x, float y, float xscale, float yscale, TColor col, float alpha);
    void DrawGeneral(int ind, float left, float top, float w, float h, float x, float y, float xscale, float yscale, float angle, TColor c1, TColor c2, TColor c3, TColor c4, float alpha);
    void DrawTiled(int ind, float x, float y, float xscale, float yscale, bool htiled, bool vtiled, float left, float top, float right, float bottom, TColor col, float alpha);
    void DrawPos(int ind, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, unsigned int col, float alpha);

    // Management, serialization, and bitmap extraction
    void     Clear();
    void     Assign(CSprite* spr);
    IBitmap* GetBitmap24(int ind);
    IBitmap* GetBitmap32(int ind);
    YYRECT*  GetBoundingBoxImg(int ind);

    bool LoadFromStream(CStream* str);
    bool LoadMaskFromStream(int ind, CStream* str);
    bool LoadFromChunk(YYSprite* _pSpr, uint8* _pBase);
    bool GenerateBitmapData();

private:
    unsigned int SampleGradient(SWF_GradientFillStyleData* pGrad, int ratio);
    void         SetupGradientTexture(SWF_GradientFillStyleData* pGrad);
    void         SetupBitmapTexture(
        SWF_Bitmap* pBitmap, int width, int height,
        int imgDataType, int imgDataLength, int imgDataOffset,
        int alphaDataLength,
        unsigned char* pImgData, unsigned char* pColourTable, unsigned char* pAlphaData, unsigned char* pRawImgData,
        unsigned int colTableSize);
    void         SetupSWFCollisionMasks(unsigned char** ppMasks, int* pMaskSizes, int numMasks);
    void         DrawSWFTiled(int ind, float x, float y, float xscale, float yscale, bool htiled, bool vtiled, float left, float top, float right, float bottom, TColor col, float alpha);

public:
    /* +0x0074 */ int                  m_type;
    /* +0x0078 */ bool                 m_LoadedFromChunk;
    /* +0x007c */ SWF_DictionaryItem** m_SWF_DictionaryItems;
    /* +0x0080 */ int                  m_SWF_NumDictionaryItems;
    /* +0x0084 */ SWF_Timeline*        m_SWF_Timeline;

    void ClearSWFData();
    bool Collision(int ind, float x, float y, float xscale, float yscale, float angle, float xp, float yp);
    bool BuildSWFData(char* pData, int xorig, int yorig);
    bool LoadFromYYSFile(String fname, int xorig, int yorig);
    int  DrawSWFObject(SWF_TimelineObject* pObject, yyMatrix* pSpriteMat, yyMatrix* pGradTransMat, TColor* pCol, unsigned int* pColVals, TColor* pTransCol, unsigned int* pTransColVals, bool _aa);
    void DrawSWF(int ind, float x, float y, float xscale, float yscale, float angle, float xoff, float yoff, TColor col, float alpha);
    void DrawShape(int char_id, int depth, int clipdepth, float x, float y, float xscale, float yscale, float angle, TColor colormul, TColor coloradd, float alpha);
    void DrawShapeString(int char_id, const char* str, float x, float y, float xscale, float yscale, float angle, TColor colormul, TColor coloradd, float alpha);
    int  DrawDictionaryItem(
        SWF_DictionaryItem* pItem, yyMatrix combinedMat, float aascale,
        bool _aa, bool useTextureWithSolidFill,
        yyMatrix* _pGradTransMat, unsigned int* _colvals, unsigned int* _transcolvals,
        int* colmul, int* coladd, int* transcoladd,
        Texture* pBlankTexture, float blankTexU, float blankTexV);

private:
    void BuildSpineData(char* pData, uint32 jsonSize, uint32 atlasSize, uint32 texSize);
};

YY_LAYOUT_ASSERT(sizeof(CSprite) == 136, "CSprite size mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_bboxmode) == 0x04, "CSprite::i_bboxmode offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_bbox) == 0x08, "CSprite::i_bbox offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_numb) == 0x18, "CSprite::i_numb offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_w) == 0x1c, "CSprite::i_w offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_h) == 0x20, "CSprite::i_h offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_xorig) == 0x24, "CSprite::i_xorig offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_yorig) == 0x28, "CSprite::i_yorig offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_cullRadius) == 0x2c, "CSprite::i_cullRadius offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_colcheck) == 0x30, "CSprite::i_colcheck offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_numLocalTPE) == 0x38, "CSprite::i_numLocalTPE offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_colmask) == 0x3c, "CSprite::i_colmask offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_bitmaps) == 0x44, "CSprite::i_bitmaps offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_tex) == 0x4c, "CSprite::i_tex offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_ppTPE) == 0x54, "CSprite::i_ppTPE offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_pSkeleton) == 0x58, "CSprite::m_pSkeleton offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_name) == 0x5c, "CSprite::m_name offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_index) == 0x60, "CSprite::m_index offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, i_WADmaskcount) == 0x64, "CSprite::i_WADmaskcount offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_pWADMaskBase) == 0x68, "CSprite::m_pWADMaskBase offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_playbackSpeed) == 0x6c, "CSprite::m_playbackSpeed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_playbackSpeedType) == 0x70, "CSprite::m_playbackSpeedType offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_type) == 0x74, "CSprite::m_type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_LoadedFromChunk) == 0x78, "CSprite::m_LoadedFromChunk offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_SWF_DictionaryItems) == 0x7c, "CSprite::m_SWF_DictionaryItems offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_SWF_NumDictionaryItems) == 0x80, "CSprite::m_SWF_NumDictionaryItems offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CSprite, m_SWF_Timeline) == 0x84, "CSprite::m_SWF_Timeline offset mismatch");

// ============================================================================
// Globals and helpers declared across Sprite_Class / Sprite_Main
// ============================================================================

extern int   g_ColMasksDBG;
extern bool  g_SWF_AA;
extern float g_inv_SWF_twipscale;
extern float g_SWF_twipscale;
extern float g_AA_extrascale;

float fwrap(float _val, float _div);
void  FINALIZE_Sprite_Class();

// Core sprite manager accessors also required by callers including only Sprite_Class.h
extern bool     Sprite_Exists(int ind);
extern CSprite* Sprite_Data(int ind);
extern String   Sprite_Name(int ind);

#endif // __SPRITE_CLASS_H__
