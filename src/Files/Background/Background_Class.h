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
    int           length;
    CBackground** arr;
};

// ----------------------------------------------------------------------------
// CBackground (Files/Background/Background_Class.h:36, sizeof == 68)
// Represents a background image or GMS2/Zeus animated tileset resource.
// ----------------------------------------------------------------------------
class CBackground
{
    friend struct CBackground_LayoutCheck;

private:
    int           i_w;
    int           i_h;
    bool          i_transp;
    bool          i_smooth;
    bool          i_preload;
    int           i_tex;
    CBitmap32*    i_bitmap;
    YYTPageEntry* i_pTPE;
    bool          i_localTPE;
    int           i_tilewidth;
    int           i_tileheight;
    int           i_tilehsep;
    int           i_tilevsep;
    int           i_tilecolumns;
    int           i_frames;
    int           i_tilecount;
    int64         i_framelength_micros;
    unsigned int* i_pFrameData;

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

struct CBackground_LayoutCheck
{
};

#endif // __BACKGROUND_CLASS_H__
