#ifndef __BACKGROUND_CLASS_H__
#define __BACKGROUND_CLASS_H__

#include <stddef.h>
#include <stdint.h>
#include "Platform/common.h"

// ============================================================================
// Background / tileset resource definition
// ============================================================================

#ifndef __defined_TColor__
#define __defined_TColor__
typedef unsigned int TColor;
#endif

class CBackground;
class CBitmap32;
class CStream;
struct IBitmap;
struct YYTPageEntry;
struct YYBackground;

// ----------------------------------------------------------------------------
// DynamicArrayOfCBackground (Files/Background/Background_Class.h:28, sizeof == 8)
// ----------------------------------------------------------------------------
struct DynamicArrayOfCBackground
{
    /* +0x0000 */ int           length;
    /* +0x0004 */ CBackground** arr;
};

YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfCBackground) == 8, "DynamicArrayOfCBackground size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCBackground, length) == 0x00, "DynamicArrayOfCBackground::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfCBackground, arr) == 0x04, "DynamicArrayOfCBackground::arr offset mismatch");

// ----------------------------------------------------------------------------
// CBackground (Files/Background/Background_Class.h:36, sizeof == 68)
// Represents a background image or GMS2/Zeus animated tileset resource.
// ----------------------------------------------------------------------------
class CBackground
{
    friend struct CBackground_LayoutCheck;

private:
    /* +0x0000 */ int           i_w;
    /* +0x0004 */ int           i_h;
    /* +0x0008 */ bool          i_transp;
    /* +0x0009 */ bool          i_smooth;
    /* +0x000a */ bool          i_preload;
    /* +0x000c */ int           i_tex;
    /* +0x0010 */ CBitmap32*    i_bitmap;
    /* +0x0014 */ YYTPageEntry* i_pTPE;
    /* +0x0018 */ bool          i_localTPE;
    /* +0x001c */ int           i_tilewidth;
    /* +0x0020 */ int           i_tileheight;
    /* +0x0024 */ int           i_tilehsep;
    /* +0x0028 */ int           i_tilevsep;
    /* +0x002c */ int           i_tilecolumns;
    /* +0x0030 */ int           i_frames;
    /* +0x0034 */ int           i_tilecount;
    /* +0x0038 */ int64         i_framelength_micros;
    /* +0x0040 */ unsigned int* i_pFrameData;

public:
    CBackground();
    ~CBackground();
    void Free();

    int   GetWidth();
    int   GetHeight();
    bool  GetTransparent();
    bool  Smooth();
    bool  GetPreload();

    int   GetTileWidth()                 { return i_tilewidth; }
    int   GetTileHeight()                { return i_tileheight; }
    int   GetTileHSep()                  { return i_tilehsep; }
    int   GetTileVSep()                  { return i_tilevsep; }
    int   GetTileColumns()               { return i_tilecolumns; }
    int64 GetFrameLengthMicroSeconds()   { return i_framelength_micros; }
    int   GetFrameCount()                { return i_frames; }
    int   GetTileCount()                 { return i_tilecount; }
    int   GetAnimatedTileIndex(int _tileindex, int _frame)
    {
        return (int)i_pFrameData[_tileindex * i_frames + (_frame % i_frames)];
    }

    bool LoadFromFile(String fname, bool transp, bool smooth, bool preload, bool usealpha);
    bool LoadFromData(void* pData, int w, int h, bool transp, bool smooth, bool preload, bool usealpha);
    bool LoadFromPNGData(void* pData, int size, bool transp, bool smooth, bool preload, bool usealpha);
    bool LoadFromJPEGData(void* pData, int size, bool transp, bool smooth, bool preload, bool usealpha);
    bool LoadFromGIFData(void* pData, int size, bool transp, bool smooth, bool preload, bool usealpha);
    bool LoadFromFileData(const char* _pFilename, void* _pData, int size, bool transp, bool smooth, bool preload, bool usealpha);
    bool LoadFromChunk(YYBackground* _pBack, uint8* _pBase);

    void CreateFromBitmap(IBitmap* bbb, bool transp, bool smooth, bool preload, bool usealpha);
    void CreateColor(int w, int h, TColor col, bool preload);
    void CreateGradient(int w, int h, TColor col1, TColor col2, int kind, bool preload);
    void SetAlphaFromBackground(CBackground* back);
    bool GenerateBitmapData();

    void     InitTexture();
    void     FreeTexture();
    intptr_t GetTexture();
    void     InitLocalTPE();

    void DrawSimple(float x, float y);
    void Draw(float x, float y, float xscale, float yscale, float angle, uint32 color, float alpha);
    void DrawStretched(float x, float y, float w, float h, uint32 color, float alpha);
    void DrawPart(float xo, float yo, float w, float h, float x, float y, float xscale, float yscale, uint32 color, float alpha);
    void DrawGeneral(float xo, float yo, float w, float h, float x, float y, float xscale, float yscale, float angle, uint32 c1, uint32 c2, uint32 c3, uint32 c4, float alpha);
    void DrawTiled(float x, float y, float xscale, float yscale, bool htiled, bool vtiled, float xr, float yr, float wr, float hr, uint32 color, float alpha);

    void       Clear();
    void       Assign(CBackground* back);
    IBitmap*   GetBitmap24();
    bool       LoadFromStream(CStream* str);
    CBitmap32* GetBitmap32() { return i_bitmap; }
};

YY_LAYOUT_ASSERT(sizeof(CBackground) == 68, "CBackground size mismatch");

struct CBackground_LayoutCheck
{
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_w) == 0x00, "CBackground::i_w offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_h) == 0x04, "CBackground::i_h offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_transp) == 0x08, "CBackground::i_transp offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_smooth) == 0x09, "CBackground::i_smooth offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_preload) == 0x0a, "CBackground::i_preload offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_tex) == 0x0c, "CBackground::i_tex offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_bitmap) == 0x10, "CBackground::i_bitmap offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_pTPE) == 0x14, "CBackground::i_pTPE offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_localTPE) == 0x18, "CBackground::i_localTPE offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_tilewidth) == 0x1c, "CBackground::i_tilewidth offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_tileheight) == 0x20, "CBackground::i_tileheight offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_tilehsep) == 0x24, "CBackground::i_tilehsep offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_tilevsep) == 0x28, "CBackground::i_tilevsep offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_tilecolumns) == 0x2c, "CBackground::i_tilecolumns offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_frames) == 0x30, "CBackground::i_frames offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_tilecount) == 0x34, "CBackground::i_tilecount offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_framelength_micros) == 0x38, "CBackground::i_framelength_micros offset mismatch");
    YY_LAYOUT_ASSERT(offsetof(CBackground, i_pFrameData) == 0x40, "CBackground::i_pFrameData offset mismatch");
};

#endif // __BACKGROUND_CLASS_H__
