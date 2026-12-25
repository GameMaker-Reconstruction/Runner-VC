#ifndef __IBITMAP_H__
#define __IBITMAP_H__

// ============================================================================
// Files/Platform/IBitmap.h
// Pixel format enum, DIB header struct (SDIB), and abstract IBitmap /
// IBitmapLoader interfaces.
// ============================================================================

#include "Platform/common.h"

class CStream;

enum TPixelFormat
{
    pfDevice = 0,
    pf1bit   = 1,
    pf4bit   = 2,
    pf8bit   = 3,
    pf15bit  = 4,
    pf16bit  = 5,
    pf24bit  = 6,
    pf32bit  = 7,
    pfCustom = 8,
};

// ============================================================================
// SDIB (sizeof == 0x34 / 52 bytes on i386)
// BMP file header (minus 2-byte 'BM' signature) + BITMAPINFOHEADER.
// ============================================================================
struct SDIB
{
    uint32 filesize;
    uint16 reserved1;
    uint16 reserved2;
    uint32 ImageOffset;

    uint32 SizeofImageHeader;
    uint32 ImageWidth;
    uint32 ImageHeight;
    uint16 Planes;
    uint16 BitsPerPixel;
    uint32 Compression;
    uint32 CompressedImageSize;
    uint32 HorizRes;
    uint32 VertRes;
    uint32 NumberCols;
    uint32 NumberImport;

    int GetWidth()       { return (int)ImageWidth; }
    int GetHeight()      { return (int)ImageHeight; }
    int GetPixelFormat() { return (int)BitsPerPixel; }
};

// ============================================================================
// IBitmap (sizeof == 4 on i386)
// Abstract bitmap interface; vtable order strictly matches _ZTV7IBitmap.
// ============================================================================
struct IBitmap
{
    virtual ~IBitmap() {}

    virtual void         LoadFromStream(CStream* str) = 0;

    virtual void         SetWidth(int w) = 0;
    virtual int          GetWidth() = 0;
    virtual void         SetHeight(int h) = 0;
    virtual int          GetHeight() = 0;
    virtual void         SetPixelFormat(TPixelFormat pf) = 0;
    virtual TPixelFormat GetPixelFormat() = 0;
    virtual void*        LockBits(int _y, void** _ppScanLine, int* _pStride) = 0;
    virtual void         UnlockBits(void* _pToken) = 0;
    virtual void         FromBitmap(IBitmap* _pSrc) = 0;
    virtual void         Clear() = 0;

    virtual void*        GetNative() = 0;
    virtual void         SetDIB(SDIB* _pDIB, int _size) = 0;

    static IBitmap*      Create();
};

// ============================================================================
// IBitmapLoader (sizeof == 4 on i386)
// Abstract image loader interface; vtable order strictly matches
// _ZTV13IBitmapLoader.
// ============================================================================
struct IBitmapLoader
{
    virtual ~IBitmapLoader() {}

    virtual bool            Animated() = 0;
    virtual int             GetFrameCount() = 0;
    virtual IBitmap*        Create(int _frame) = 0;

    static IBitmapLoader*   Create(const char* _pName);
    static IBitmapLoader*   Create(void* _pBits, int _size);
    static IBitmapLoader*   Create(void* _pBits, int w, int h);
};

YY_LAYOUT_ASSERT(sizeof(SDIB)          == 52, "SDIB size mismatch");
YY_LAYOUT_ASSERT(sizeof(IBitmap)       == 4,  "IBitmap size mismatch");
YY_LAYOUT_ASSERT(sizeof(IBitmapLoader) == 4,  "IBitmapLoader size mismatch");

#endif // __IBITMAP_H__
