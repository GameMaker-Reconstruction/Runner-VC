#ifndef __TBITMAP_H__
#define __TBITMAP_H__

// ============================================================================
// Files/Platform/TBitmap.h
// Concrete TBitmap and BitmapLoader implementations of IBitmap / IBitmapLoader.
// ============================================================================

#include "Files/Platform/IBitmap.h"

namespace Gdiplus
{
    class Bitmap;
}

// ============================================================================
// TBitmap (sizeof == 0x2c / 44 bytes on i386)
// ============================================================================
class TBitmap : public IBitmap
{
protected:
    SDIB*        m_pBmp;
    void*        m_pNativeBmp;
    char*        m_pBitmap;
    int          m_BitmapSize;

    TPixelFormat m_format;
    int          m_w;
    int          m_h;
    int          m_Stride;

    int          m_countBmp;
    int          m_count;

    void         Create();
    void         Setup();

    void         ReadDIB(CStream* str, int size);

public:
    SDIB*        GetBMP()  { return m_pBmp; }
    int          GetSize() { return m_BitmapSize; }

    TBitmap();
    TBitmap(Gdiplus::Bitmap* _pBmp);
    virtual ~TBitmap();

    virtual void         Clear();
    virtual TPixelFormat GetPixelFormat();
    virtual void         SetPixelFormat(TPixelFormat pf);
    virtual void         SetHeight(int h);
    virtual void         SetWidth(int w);
    virtual int          GetWidth();
    virtual int          GetHeight();

    virtual void         LoadFromStream(CStream* str);
    virtual void         FromBitmap(IBitmap* _pSrc);

    virtual void*        LockBits(int _y, void** _ppScanLine, int* _pStride);
    virtual void         UnlockBits(void* _pToken);

    virtual void*        GetNative();
    virtual void         SetDIB(SDIB* _pDIB, int _size);
};

// ============================================================================
// BitmapLoader (sizeof == 0x14 / 20 bytes on i386)
// ============================================================================
class BitmapLoader : public IBitmapLoader
{
protected:
    union
    {
        SDIB* m_pBMP;
    };
    int   m_frameCount;
    void* m_pDimensionIDs;
    int   m_pType;

public:
    BitmapLoader(const char* _pName);
    BitmapLoader(void* _pBits, int _size);
    BitmapLoader(void* _pData, int w, int h);
    virtual ~BitmapLoader();

    virtual bool     Animated();
    virtual int      GetFrameCount();
    virtual IBitmap* Create(int _frame);
};

YY_LAYOUT_ASSERT(sizeof(TBitmap)      == 44, "TBitmap size mismatch");
YY_LAYOUT_ASSERT(sizeof(BitmapLoader) == 20, "BitmapLoader size mismatch");

#endif // __TBITMAP_H__
