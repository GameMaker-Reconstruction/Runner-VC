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
    float*          Points;
    unsigned short* Lines;
    unsigned short* Triangles;

    float*          LinePoints;
    unsigned short* LineTriangles;

    unsigned short* AAlines;
    float*          AAvectors;

    unsigned short* LineAAlines;
    float*          LineAAvectors;

    int             FillStyle0;
    int             FillStyle1;
    int             LineStyle;

    unsigned int    numPoints;
    unsigned int    numLines;
    unsigned int    numTriangles;

    unsigned int    numLinePoints;
    unsigned int    numLineTriangles;

    unsigned int    numAAlines;
    unsigned int    numAAvectors;

    unsigned int    numLineAAlines;
    unsigned int    numLineAAvectors;
};

struct SWF_GradientRecord
{
    int          ratio;
    unsigned int col;
};

struct SWF_FillStyleData
{
    unsigned int type;
};

struct SWF_SolidFillStyleData : public SWF_FillStyleData
{
    unsigned int col;
};

struct SWF_GradientFillStyleData : public SWF_FillStyleData
{
    int                 gradType;
    int                 tpeindex;
    yyMatrix            transMat;
    int                 numRecords;
    SWF_GradientRecord* pRecords;
    int                 texture;
    void*               pTexture;
};

struct SWF_BitmapFillStyleData : public SWF_FillStyleData
{
    int      bitmapFillType;
    int      charID;
    int      charIndex;
    yyMatrix transMat;
};

struct SWF_LineStyleData
{
    unsigned int col;
};

struct SWF_StyleGroup
{
    SWF_SubShape*       SubShapes;
    SWF_FillStyleData** FillStyles;
    SWF_LineStyleData*  LineStyles;
    unsigned int        numSubShapes;
    unsigned int        numFillStyles;
    unsigned int        numLineStyles;
};

struct SWF_DictionaryItem
{
    unsigned int type;
    int          ID;
};

struct SWF_Shape : public SWF_DictionaryItem
{
    SWF_StyleGroup* StyleGroups;
    float           minX;
    float           maxX;
    float           minY;
    float           maxY;
    unsigned int    numStyleGroups;
};

struct SWF_Bitmap : public SWF_DictionaryItem
{
    int   texture;
    void* pTexture;
    int   tpeindex;
    int   width;
    int   height;
};

struct SWF_TimelineObject
{
    int      ID;
    int      index;
    int      depth;
    int      clipDepth;
    int      colTransMul[4];
    int      colTransAdd[4];
    int      colTransAddZeroAlpha[4];
    float    minX;
    float    maxX;
    float    minY;
    float    maxY;
    yyMatrix transMat;
};

struct SWF_TimelineFrame
{
    SWF_TimelineObject* Objects;
    float               minX;
    float               maxX;
    float               minY;
    float               maxY;
    int                 numObjects;
};

struct SWF_Timeline
{
    SWF_TimelineFrame* Frames;
    int                FrameRate;
    float              minX;
    float              maxX;
    float              minY;
    float              maxY;
    int                numFrames;
};

// ============================================================================
// Collision Mask and Sprite Dynamic Array Wrappers
// ============================================================================

struct CMask
{
    int   length;
    bool* arr;
};

struct DynamicArrayOfCMask
{
    int    length;
    CMask* arr;
};

class CSprite;

struct DynamicArrayOfCSprite
{
    int       length;
    CSprite** arr;
};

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

    int                     i_bboxmode;
    YYRECT                  i_bbox;
    int                     i_numb;
    int                     i_w;
    int                     i_h;
    int                     i_xorig;
    int                     i_yorig;
    int                     i_cullRadius;
    bool                    i_colcheck;
    bool                    i_rotatedBounds;
    bool                    i_maskcreated;
    bool                    i_transp;
    bool                    i_smooth;
    bool                    i_preload;
    bool                    i_sepmasks;
    bool                    i_localTPE;
    int                     i_numLocalTPE;
    DynamicArrayOfCMask     i_colmask;
    DynamicArrayOfCBitmap32 i_bitmaps;
    DynamicArrayOfInteger   i_tex;
    YYTPageEntry**          i_ppTPE;
    CSkeletonSprite*        m_pSkeleton;
    String                  m_name;
    int                     m_index;
    int                     i_WADmaskcount;
    uint8*                  m_pWADMaskBase;
    float                   m_playbackSpeed;
    int                     m_playbackSpeedType;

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
    int                  m_type;
    bool                 m_LoadedFromChunk;
    SWF_DictionaryItem** m_SWF_DictionaryItems;
    int                  m_SWF_NumDictionaryItems;
    SWF_Timeline*        m_SWF_Timeline;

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
