// ============================================================================
// Files/Graphics/Graphics_Bitmap32.cpp
// Implements CBitmap32 creation (solid fill, 6 gradient modes, stream load,
// sub-rect crop, IBitmap 24/32-bit conversion), background keying, boundary
// color bleeding, edge smoothing, alpha transfer, nearest-neighbor stretch,
// bounding box computation, IBitmap export, stream save, and PNG file export.
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <png.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Base/VCL.h"
#include "Files/Platform/IBitmap.h"
#include "Files/Graphics/Graphics_Bitmap32.h"


#include "Files/Support/Support_Stream.h"


// ============================================================================
// Graphics_Bitmap32::Color_Merge (0x00752650)
// ============================================================================
namespace Graphics_Bitmap32
{
    TColor Color_Merge(TColor col1, TColor col2, double value)
    {
        double inv = 1.0 - value;
        unsigned char r = (unsigned char)lrint((double)(col2 & 0xFFu) * value + (double)(col1 & 0xFFu) * inv);
        unsigned char g = (unsigned char)lrint((double)((col2 >> 8) & 0xFFu) * value + (double)((col1 >> 8) & 0xFFu) * inv);
        unsigned char b = (unsigned char)lrint((double)((col2 >> 16) & 0xFFu) * value + (double)((col1 >> 16) & 0xFFu) * inv);
        return (TColor)((unsigned int)r | ((unsigned int)g << 8) | ((unsigned int)b << 16));
    }
}

// ============================================================================
// CBitmap32::Assign (0x00752730)
// ============================================================================
void CBitmap32::Assign(CBitmap32* from)
{
    s_created = from->s_created;
    s_w       = from->s_w;
    s_h       = from->s_h;

    if (s_data.length <= 0)
    {
        s_data.arr = NULL;
    }
    else
    {
        MemoryManager::Free(s_data.arr);
        s_data.length = 0;
    }

    s_data.length = from->s_data.length;
    MemoryManager::SetLength((void**)&s_data.arr, from->s_data.length);
    memcpy(s_data.arr, from->s_data.arr, (size_t)from->s_data.length);
}

// ============================================================================
// CBitmap32::CBitmap32(CStream*) (0x007527c0)
// ============================================================================
CBitmap32::CBitmap32(CStream* str)
{
    s_created     = false;
    s_w           = 0;
    s_h           = 0;
    s_data.arr    = NULL;
    s_data.length = 0;

    int version = str->ReadInteger();
    if (version == 800)
    {
        s_created     = true;
        s_w           = str->ReadInteger();
        s_h           = str->ReadInteger();
        int byteCount = 4 * s_w * s_h;
        s_data.arr    = (uint32*)MemoryManager::Alloc((size_t)byteCount, __FILE__, __LINE__, true);
        s_data.length = byteCount;

        CStream* pSub = str->ReadStream();
        pSub->ReadBuffer(s_data.arr, 4 * s_w * s_h);
        if (pSub != NULL)
        {
            delete pSub;
        }
    }
    else if (version == 540)
    {
        s_created = str->ReadBoolean();
        if (s_created)
        {
            s_w           = str->ReadInteger();
            s_h           = str->ReadInteger();
            int byteCount = 4 * s_w * s_h;
            s_data.arr    = (uint32*)MemoryManager::Alloc((size_t)byteCount, __FILE__, __LINE__, true);
            s_data.length = byteCount;

            CStream* pSub = str->ReadCompressedStream();
            pSub->ReadBuffer(s_data.arr, 4 * s_w * s_h);
            if (pSub != NULL)
            {
                delete pSub;
            }
        }
    }
}

// ============================================================================
// CBitmap32::CBitmap32(CBitmap32*) (0x00752960)
// ============================================================================
CBitmap32::CBitmap32(CBitmap32* bb32)
{
    s_created     = bb32->s_created;
    s_w           = bb32->s_w;
    s_h           = bb32->s_h;
    s_data.arr    = NULL;
    s_data.length = 0;

    if (s_created)
    {
        int byteCount = 4 * s_w * s_h;
        s_data.arr    = (uint32*)MemoryManager::Alloc((size_t)byteCount, __FILE__, __LINE__, true);
        s_data.length = byteCount;
        memcpy(s_data.arr, bb32->s_data.arr, (size_t)byteCount);
    }
}

// ============================================================================
// CBitmap32::CBitmap32(CBitmap32*, int, int, int, int) (0x007529e0)
// ============================================================================
CBitmap32::CBitmap32(CBitmap32* bb32, int x, int y, int w, int h)
{
    s_created     = false;
    s_w           = 0;
    s_h           = 0;
    s_data.arr    = NULL;
    s_data.length = 0;

    if (bb32->s_created && bb32->s_w >= x + w && bb32->s_h >= y + h)
    {
        s_created     = true;
        s_w           = w;
        s_h           = h;
        int byteCount = 4 * w * h;
        s_data.arr    = (uint32*)MemoryManager::Alloc((size_t)byteCount, __FILE__, __LINE__, true);
        s_data.length = byteCount;

        uint32* dst = s_data.arr;
        uint32* src = &bb32->s_data.arr[x + bb32->s_w * y];
        for (int row = 0; row < s_h; ++row)
        {
            memcpy(dst, src, (size_t)(4 * s_w));
            dst += s_w;
            src += bb32->s_w;
        }
    }
    else
    {
        s_created = false;
    }
}

// ============================================================================
// CBitmap32::CBitmap32(int, int, TColor) (0x00752af0)
// ============================================================================
CBitmap32::CBitmap32(int w, int h, TColor col)
{
    s_created     = true;
    s_w           = (w <= 0) ? 1 : w;
    s_h           = (h <= 0) ? 1 : h;
    s_data.arr    = NULL;
    s_data.length = 0;

    int total     = s_w * s_h;
    s_data.arr    = (uint32*)MemoryManager::Alloc((size_t)(4 * total), __FILE__, __LINE__, true);
    s_data.length = 4 * total;

    uint32 pixel = ((col >> 16) & 0xFFu) | (col & 0xFF00u) | ((col & 0xFFu) << 16) | 0xFF000000u;
    for (int i = 0; i < total; ++i)
    {
        s_data.arr[i] = pixel;
    }
}

// ============================================================================
// CBitmap32::CBitmap32(int, int, TColor, TColor, int) (0x00752bc0)
// ============================================================================
CBitmap32::CBitmap32(int w, int h, TColor col1, TColor col2, int kind)
{
    s_created     = false;
    s_w           = 0;
    s_h           = 0;
    s_data.arr    = NULL;
    s_data.length = 0;

    IBitmap* pBmp = IBitmap::Create();
    pBmp->SetPixelFormat(pf24bit);
    pBmp->SetWidth((w <= 0) ? 1 : w);
    pBmp->SetHeight((h <= 0) ? 1 : h);

    void* pScan = NULL;
    int   stride = 0;
    void* pToken = pBmp->LockBits(0, &pScan, &stride);
    unsigned char* pBase = (unsigned char*)pScan;

    switch (kind)
    {
    case 0: // Horizontal gradient
    {
        unsigned char* pCol = pBase;
        for (int x = 0; x < w; ++x)
        {
            TColor c = Graphics_Bitmap32::Color_Merge(col1, col2, (double)x / (double)w);
            unsigned char r = (unsigned char)(c & 0xFFu);
            unsigned char g = (unsigned char)((c >> 8) & 0xFFu);
            unsigned char b = (unsigned char)((c >> 16) & 0xFFu);
            unsigned char* pPix = pCol;
            for (int y = 0; y < h; ++y)
            {
                pPix[0] = b;
                pPix[1] = g;
                pPix[2] = r;
                pPix += stride;
            }
            pCol += 3;
        }
        break;
    }

    case 1: // Vertical gradient
    {
        unsigned char* pRow = pBase;
        for (int y = 0; y < h; ++y)
        {
            TColor c = Graphics_Bitmap32::Color_Merge(col1, col2, (double)y / (double)h);
            unsigned char r = (unsigned char)(c & 0xFFu);
            unsigned char g = (unsigned char)((c >> 8) & 0xFFu);
            unsigned char b = (unsigned char)((c >> 16) & 0xFFu);
            unsigned char* pPix = pRow;
            for (int x = 0; x < w; ++x)
            {
                pPix[0] = b;
                pPix[1] = g;
                pPix[2] = r;
                pPix += 3;
            }
            pRow += stride;
        }
        break;
    }

    case 2: // Rectangular gradient
    {
        double halfMin = (double)((w <= h) ? w : h) * 0.5;
        unsigned char* pRow = pBase;
        for (int y = 0; y < h; ++y)
        {
            int dy = (y <= (h - 1 - y)) ? y : (h - 1 - y);
            unsigned char* pPix = pRow;
            for (int x = 0; x < w; ++x)
            {
                int dx = (x <= (w - 1 - x)) ? x : (w - 1 - x);
                double t = fmin((double)dx, (double)dy) / halfMin;
                TColor c = Graphics_Bitmap32::Color_Merge(col1, col2, t);
                pPix[0] = (unsigned char)((c >> 16) & 0xFFu);
                pPix[1] = (unsigned char)((c >> 8) & 0xFFu);
                pPix[2] = (unsigned char)(c & 0xFFu);
                pPix += 3;
            }
            pRow += stride;
        }
        break;
    }

    case 3: // Elliptical gradient
    {
        unsigned char r1 = (unsigned char)(col1 & 0xFFu);
        unsigned char g1 = (unsigned char)((col1 >> 8) & 0xFFu);
        unsigned char b1 = (unsigned char)((col1 >> 16) & 0xFFu);
        unsigned char* pRow = pBase;
        for (int y = 0; y < h; ++y)
        {
            unsigned char* pPix = pRow;
            for (int x = 0; x < w; ++x)
            {
                pPix[0] = b1;
                pPix[1] = g1;
                pPix[2] = r1;
                pPix += 3;
            }
            pRow += stride;
        }

        double halfMin = (double)((w <= h) ? w : h) * 0.5;
        double halfW   = (double)w * 0.5;
        double halfH   = (double)h * 0.5;
        for (int i = 0; (double)i < halfMin; ++i)
        {
            TColor c = Graphics_Bitmap32::Color_Merge(col1, col2, (double)i / halfMin);
            unsigned char r = (unsigned char)(c & 0xFFu);
            unsigned char g = (unsigned char)((c >> 8) & 0xFFu);
            unsigned char b = (unsigned char)((c >> 16) & 0xFFu);

            double rx  = (double)(w - 2 * i) * 0.5;
            double ry  = (double)(h - 2 * i) * 0.5;
            double rx2 = rx * rx;
            double ry2 = ry * ry;

            unsigned char* pCurRow = pBase + i * stride;
            for (int y = i; y < h - i; ++y)
            {
                double dy = (double)y - halfH;
                double dyTerm = (dy * dy) / ry2;
                unsigned char* pPix = pCurRow + 3 * i;
                for (int x = i; x < w - i; ++x)
                {
                    double dx = (double)x - halfW;
                    if (((dx * dx) / rx2) + dyTerm <= 1.0)
                    {
                        pPix[0] = b;
                        pPix[1] = g;
                        pPix[2] = r;
                    }
                    pPix += 3;
                }
                pCurRow += stride;
            }
        }
        break;
    }

    case 4: // Double horizontal gradient
    {
        double halfW = (double)w * 0.5;
        unsigned char* pRow = pBase;
        for (int y = 0; y < h; ++y)
        {
            unsigned char* pPix = pRow;
            for (int x = 0; x < w; ++x)
            {
                int dx = (x <= (w - 1 - x)) ? x : (w - 1 - x);
                TColor c = Graphics_Bitmap32::Color_Merge(col1, col2, (double)dx / halfW);
                pPix[0] = (unsigned char)((c >> 16) & 0xFFu);
                pPix[1] = (unsigned char)((c >> 8) & 0xFFu);
                pPix[2] = (unsigned char)(c & 0xFFu);
                pPix += 3;
            }
            pRow += stride;
        }
        break;
    }

    case 5: // Double vertical gradient
    {
        double halfH = (double)h * 0.5;
        unsigned char* pRow = pBase;
        for (int y = 0; y < h; ++y)
        {
            int dy = (y <= (h - 1 - y)) ? y : (h - 1 - y);
            double t = (double)dy / halfH;
            unsigned char* pPix = pRow;
            for (int x = 0; x < w; ++x)
            {
                TColor c = Graphics_Bitmap32::Color_Merge(col1, col2, t);
                pPix[0] = (unsigned char)((c >> 16) & 0xFFu);
                pPix[1] = (unsigned char)((c >> 8) & 0xFFu);
                pPix[2] = (unsigned char)(c & 0xFFu);
                pPix += 3;
            }
            pRow += stride;
        }
        break;
    }

    default:
        break;
    }

    pBmp->UnlockBits(pToken);

    CBitmap32* pTmp = new CBitmap32(0, pBmp, false, false);
    Assign(pTmp);
    delete pTmp;
    delete pBmp;
}

// ============================================================================
// CBitmap32::CBitmap32(IBitmap*, bool, bool, bool) (0x00753c30)
// ============================================================================
CBitmap32::CBitmap32(IBitmap* bbb, bool masked, bool smooth, bool usealpha)
{
    s_created     = false;
    s_w           = 0;
    s_h           = 0;
    s_data.arr    = NULL;
    s_data.length = 0;

    CBitmap32* pTmp = NULL;
    if (usealpha)
    {
        pTmp = new CBitmap32(bbb, masked, smooth, 0);
    }
    else
    {
        pTmp = new CBitmap32(bbb, masked, smooth);
    }

    Assign(pTmp);
    delete pTmp;
}

// ============================================================================
// CBitmap32::CBitmap32(IBitmap*, bool, bool) (0x00753d60)
// ============================================================================
CBitmap32::CBitmap32(IBitmap* bbb, bool masked, bool smooth)
{
    s_created     = false;
    s_w           = 0;
    s_h           = 0;
    s_data.arr    = NULL;
    s_data.length = 0;

    if (bbb == NULL)
    {
        return;
    }

    TPixelFormat pf = bbb->GetPixelFormat();
    if (pf == pf24bit || pf == pf32bit)
    {
        CBitmap32* pTmp = new CBitmap32(0, bbb, masked, smooth);
        Assign(pTmp);
        delete pTmp;
    }
    else
    {
        IBitmap* pConv = IBitmap::Create();
        pConv->FromBitmap(bbb);
        CBitmap32* pTmp = new CBitmap32(0, pConv, masked, smooth);
        Assign(pTmp);
        delete pTmp;
        delete pConv;
    }
}

// ============================================================================
// CBitmap32::CBitmap32(int, IBitmap*, bool, bool) (0x00753f80)
// ============================================================================
CBitmap32::CBitmap32(int dum24, IBitmap* bbb, bool masked, bool smooth)
{
    (void)dum24;

    s_created     = false;
    s_w           = 0;
    s_h           = 0;
    s_data.arr    = NULL;
    s_data.length = 0;

    if (bbb == NULL)
    {
        return;
    }

    TPixelFormat pf = bbb->GetPixelFormat();
    if (pf == pf24bit)
    {
        s_created     = true;
        s_w           = bbb->GetWidth();
        s_h           = bbb->GetHeight();
        int byteCount = 4 * s_w * s_h;
        s_data.arr    = (uint32*)MemoryManager::Alloc((size_t)byteCount, __FILE__, __LINE__, true);
        s_data.length = byteCount;

        void* pScan  = NULL;
        int   stride = 0;
        void* pToken = bbb->LockBits(0, &pScan, &stride);
        unsigned char* pRow = (unsigned char*)pScan;

        for (int y = 0; y < s_h; ++y)
        {
            unsigned char* pPix = pRow;
            for (int x = 0; x < s_w; ++x)
            {
                s_data.arr[x + y * s_w] =
                    (uint32)pPix[0] | ((uint32)pPix[1] << 8) | ((uint32)pPix[2] << 16) | 0xFF000000u;
                pPix += 3;
            }
            pRow += stride;
        }

        bbb->UnlockBits(pToken);

        if (masked)
        {
            RemoveBackground();
            if (smooth)
            {
                SmoothEdges();
            }
        }
    }
    else if (pf == pf32bit)
    {
        s_created     = true;
        s_w           = bbb->GetWidth();
        s_h           = bbb->GetHeight();
        int byteCount = 4 * s_w * s_h;
        s_data.arr    = (uint32*)MemoryManager::Alloc((size_t)byteCount, __FILE__, __LINE__, true);
        s_data.length = byteCount;

        void* pScan  = NULL;
        int   stride = 0;
        void* pToken = bbb->LockBits(0, &pScan, &stride);
        unsigned char* pRow = (unsigned char*)pScan;

        for (int y = 0; y < s_h; ++y)
        {
            unsigned char* pPix = pRow;
            for (int x = 0; x < s_w; ++x)
            {
                s_data.arr[x + y * s_w] =
                    (uint32)pPix[0] | ((uint32)pPix[1] << 8) | ((uint32)pPix[2] << 16) | 0xFF000000u;
                pPix += 4;
            }
            pRow += stride;
        }

        bbb->UnlockBits(pToken);

        if (masked)
        {
            RemoveBackground();
            if (smooth)
            {
                SmoothEdges();
            }
        }
    }
}

// ============================================================================
// CBitmap32::CBitmap32(IBitmap*, bool, bool, int) (0x007545a0)
// ============================================================================
CBitmap32::CBitmap32(IBitmap* bbb, bool masked, bool smooth, int dum32)
{
    (void)dum32;

    s_created     = false;
    s_w           = 0;
    s_h           = 0;
    s_data.arr    = NULL;
    s_data.length = 0;

    if (bbb == NULL)
    {
        return;
    }

    if (bbb->GetNative() != NULL)
    {
        bbb->FromBitmap(bbb);
    }

    if (bbb->GetPixelFormat() == pf32bit)
    {
        s_created     = true;
        s_w           = bbb->GetWidth();
        s_h           = bbb->GetHeight();
        int byteCount = 4 * s_w * s_h;
        s_data.arr    = (uint32*)MemoryManager::Alloc((size_t)byteCount, __FILE__, __LINE__, true);
        s_data.length = byteCount;

        void* pScan  = NULL;
        int   stride = 0;
        void* pToken = bbb->LockBits(0, &pScan, &stride);
        unsigned char* pRow = (unsigned char*)pScan;

        uint32* dst = s_data.arr;
        for (int y = 0; y < s_h; ++y)
        {
            memcpy(dst, pRow, (size_t)(4 * s_w));
            dst  += s_w;
            pRow += stride;
        }

        bbb->UnlockBits(pToken);

        if (masked)
        {
            RemoveBackground();
            if (smooth)
            {
                SmoothEdges();
            }
        }
    }
}

// ============================================================================
// CBitmap32::~CBitmap32 (0x007550f0 / 0x00755130)
// ============================================================================
CBitmap32::~CBitmap32()
{
    __Free();
}

// ============================================================================
// CBitmap32::__Free (0x00755170)
// ============================================================================
void CBitmap32::__Free()
{
    if (s_data.arr != NULL)
    {
        MemoryManager::Free(s_data.arr);
        s_data.arr    = NULL;
        s_data.length = 0;
        s_created     = false;
    }
}

// ============================================================================
// CBitmap32 accessors (0x007551a0 .. 0x007551c0)
// ============================================================================
int CBitmap32::GetWidth()
{
    return s_w;
}

int CBitmap32::GetHeight()
{
    return s_h;
}

PDWordArray CBitmap32::GetData()
{
    return &s_data;
}

// ============================================================================
// CBitmap32::RemoveBackground (0x007543a0)
// ============================================================================
void CBitmap32::RemoveBackground()
{
    if (!s_created || s_h == 0 || s_w == 0)
    {
        return;
    }

    int total = s_h * s_w;
    if (total > 0)
    {
        uint32 keyCol = s_data.arr[s_w * (s_h - 1)] & 0x00FFFFFFu;
        for (int i = 0; i < total; ++i)
        {
            if ((s_data.arr[i] & 0x00FFFFFFu) == keyCol)
            {
                s_data.arr[i] = keyCol;
            }
        }
    }

    ImproveBoundary();
}

// ============================================================================
// CBitmap32::SmoothEdges (0x00754430)
// ============================================================================
void CBitmap32::SmoothEdges()
{
    if (!s_created || s_h == 0 || s_w == 0)
    {
        return;
    }

    for (int y = 0; y < s_h; ++y)
    {
        for (int x = 0; x < s_w; ++x)
        {
            if (s_data.arr[x + y * s_w] <= 0x00FFFFFFu)
            {
                int y0 = (y > 0) ? (y - 1) : 0;
                int y1 = (y + 1 < s_h) ? (y + 1) : (s_h - 1);
                int x0 = (x > 0) ? (x - 1) : 0;
                int x1 = (x + 1 < s_w) ? (x + 1) : (s_w - 1);

                for (int yy = y0; yy <= y1; ++yy)
                {
                    for (int xx = x0; xx <= x1; ++xx)
                    {
                        uint32& pix = s_data.arr[xx + yy * s_w];
                        if (pix >= 0x20000000u)
                        {
                            pix -= 0x20000000u;
                        }
                    }
                }
            }
        }
    }
}

// ============================================================================
// CBitmap32::ImproveBoundary (0x00754780)
// ============================================================================
void CBitmap32::ImproveBoundary()
{
    if (!s_created || s_h == 0 || s_w == 0)
    {
        return;
    }

    for (int y = 0; y < s_h; ++y)
    {
        for (int x = 0; x < s_w; ++x)
        {
            int idx = x + y * s_w;
            if (s_data.arr[idx] <= 0x00FFFFFFu)
            {
                if (x > 0 && s_data.arr[idx - 1] >= 0x01000000u)
                {
                    s_data.arr[idx] = s_data.arr[idx - 1] & 0x00FFFFFFu;
                }
                else if (x < s_w - 1 && s_data.arr[idx + 1] >= 0x01000000u)
                {
                    s_data.arr[idx] = s_data.arr[idx + 1] & 0x00FFFFFFu;
                }
                else if (y > 0 && s_data.arr[x + (y - 1) * s_w] >= 0x01000000u)
                {
                    s_data.arr[idx] = s_data.arr[x + (y - 1) * s_w] & 0x00FFFFFFu;
                }
                else if (y < s_h - 1 && s_data.arr[x + (y + 1) * s_w] >= 0x01000000u)
                {
                    s_data.arr[idx] = s_data.arr[x + (y + 1) * s_w] & 0x00FFFFFFu;
                }
            }
        }
    }
}

// ============================================================================
// CBitmap32::SetAlpha (0x00754940)
// ============================================================================
void CBitmap32::SetAlpha(int alpha)
{
    if (!s_created)
    {
        return;
    }

    int total = s_h * s_w;
    for (int i = 0; i < total; ++i)
    {
        s_data.arr[i] = ((uint32)alpha << 24) | (s_data.arr[i] & 0x00FFFFFFu);
    }
}

// ============================================================================
// CBitmap32::SetAlphaFromBitmap (0x00754990)
// ============================================================================
void CBitmap32::SetAlphaFromBitmap(CBitmap32* bbb)
{
    if (!s_created || bbb == NULL)
    {
        return;
    }

    int hh = (s_h <= bbb->s_h) ? s_h : bbb->s_h;
    int ww = (s_w <= bbb->s_w) ? s_w : bbb->s_w;

    for (int y = 0; y < hh; ++y)
    {
        for (int x = 0; x < ww; ++x)
        {
            uint32 srcPix = bbb->s_data.arr[x + y * bbb->s_w];
            uint32 avg    = ((srcPix & 0xFFu) + ((srcPix >> 8) & 0xFFu) + ((srcPix >> 16) & 0xFFu)) / 3u;
            int    dstIdx = x + y * s_w;
            uint32 curA   = (s_data.arr[dstIdx] >> 24) & 0xFFu;
            uint32 newA   = (curA < avg) ? curA : avg;
            s_data.arr[dstIdx] = (s_data.arr[dstIdx] & 0x00FFFFFFu) | (newA << 24);
        }
    }
}

// ============================================================================
// CBitmap32::Stretch (0x00754a90)
// ============================================================================
void CBitmap32::Stretch(int neww, int newh)
{
    if (!s_created || (s_w == neww && s_h == newh))
    {
        return;
    }

    uint32* pNewData = (uint32*)MemoryManager::Alloc((size_t)(4 * neww * newh), __FILE__, __LINE__, true);

    for (int y = 0; y < newh; ++y)
    {
        uint32* pDstRow = pNewData + y * neww;
        for (int x = 0; x < neww; ++x)
        {
            int sx = (int)floor((double)(x * s_w / neww));
            int sy = (int)floor((double)(y * s_h / newh));
            if (sx < s_w && sy < s_h)
            {
                pDstRow[x] = s_data.arr[sx + sy * s_w];
            }
        }
    }

    MemoryManager::Free(s_data.arr);
    s_data.length = 0;
    s_data.arr    = pNewData;
    s_w           = neww;
    s_h           = newh;
}

// ============================================================================
// CBitmap32::BoundingBox (0x00754c20)
// ============================================================================
PYYRECT CBitmap32::BoundingBox()
{
    PYYRECT pRect = (PYYRECT)MemoryManager::Alloc(sizeof(YYRECT), __FILE__, __LINE__, true);

    if (s_created && s_h != 0 && s_w != 0)
    {
        pRect->left   = s_w - 1;
        pRect->top    = s_h - 1;
        pRect->right  = 0;
        pRect->bottom = 0;

        for (int y = 0; y < s_h; ++y)
        {
            uint32* pRow = &s_data.arr[y * s_w];
            for (int x = 0; x < s_w; ++x)
            {
                if (pRow[x] >= 0x01000000u)
                {
                    if (x < pRect->left)   pRect->left   = x;
                    if (x > pRect->right)  pRect->right  = x;
                    if (y < pRect->top)    pRect->top    = y;
                    if (y > pRect->bottom) pRect->bottom = y;
                }
            }
        }
    }

    return pRect;
}

// ============================================================================
// CBitmap32::CreateBitmap24 (0x00754d50)
// ============================================================================
IBitmap* CBitmap32::CreateBitmap24()
{
    if (!s_created)
    {
        return NULL;
    }

    IBitmap* pBmp = IBitmap::Create();
    pBmp->SetPixelFormat(pf24bit);
    pBmp->SetWidth(s_w);
    pBmp->SetHeight(s_h);

    void* pScan  = NULL;
    int   stride = 0;
    void* pToken = pBmp->LockBits(0, &pScan, &stride);
    unsigned char* pRow = (unsigned char*)pScan;

    for (int y = 0; y < s_h; ++y)
    {
        uint32*        pSrc = &s_data.arr[y * s_w];
        unsigned char* pDst = pRow;
        for (int x = 0; x < s_w; ++x)
        {
            uint32 pix = pSrc[x];
            pDst[0] = (unsigned char)(pix & 0xFFu);
            pDst[1] = (unsigned char)((pix >> 8) & 0xFFu);
            pDst[2] = (unsigned char)((pix >> 16) & 0xFFu);
            pDst += 3;
        }
        pRow += stride;
    }

    pBmp->UnlockBits(pToken);
    return pBmp;
}

// ============================================================================
// CBitmap32::CreateBitmap32 (0x00754eb0)
// ============================================================================
IBitmap* CBitmap32::CreateBitmap32()
{
    if (!s_created)
    {
        return NULL;
    }

    IBitmap* pBmp = IBitmap::Create();
    pBmp->SetPixelFormat(pf32bit);
    pBmp->SetWidth(s_w);
    pBmp->SetHeight(s_h);

    void* pScan  = NULL;
    int   stride = 0;
    void* pToken = pBmp->LockBits(0, &pScan, &stride);
    unsigned char* pRow = (unsigned char*)pScan;

    for (int y = 0; y < s_h; ++y)
    {
        uint32* pSrc = &s_data.arr[y * s_w];
        uint32* pDst = (uint32*)pRow;
        for (int x = 0; x < s_w; ++x)
        {
            pDst[x] = pSrc[x];
        }
        pRow += stride;
    }

    pBmp->UnlockBits(pToken);
    return pBmp;
}

// ============================================================================
// CBitmap32::SaveToStream (0x00755020)
// ============================================================================
bool CBitmap32::SaveToStream(CStream* str)
{
    str->WriteInteger(540);
    str->WriteBoolean(s_created);
    if (s_created)
    {
        str->WriteInteger(s_w);
        str->WriteInteger(s_h);

        CStream* pSub = new CStream(0);
        pSub->WriteBuffer(s_data.arr, 4 * s_w * s_h);
        str->WriteCompressedStream(pSub);
        delete pSub;
    }
    return true;
}

// ============================================================================
// CBitmap32::SaveToFile (0x007551d0)
// ============================================================================
bool CBitmap32::SaveToFile(const char* file_name)
{
    FILE* fp = fopen(file_name, "wb");
    if (fp == NULL)
    {
        dbg_csol.Output("[write_png_file] File %s could not be opened for writing\n", file_name);
        return false;
    }

    png_structp png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (png_ptr == NULL)
    {
        dbg_csol.Output("[write_png_file] png_create_write_struct failed\n");
        return false;
    }

    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL)
    {
        dbg_csol.Output("[write_png_file] png_create_info_struct failed\n");
        return false;
    }

    if (setjmp(png_jmpbuf(png_ptr)))
    {
        dbg_csol.Output("[write_png_file] Error during init_io\n");
        return false;
    }

    png_init_io(png_ptr, fp);

    if (setjmp(png_jmpbuf(png_ptr)))
    {
        dbg_csol.Output("[write_png_file] Error during writing header\n");
        return false;
    }

    png_set_IHDR(
        png_ptr,
        info_ptr,
        (png_uint_32)s_w,
        (png_uint_32)s_h,
        8,
        PNG_COLOR_TYPE_RGBA,
        PNG_INTERLACE_NONE,
        PNG_COMPRESSION_TYPE_BASE,
        PNG_FILTER_TYPE_BASE);

    png_write_info(png_ptr, info_ptr);

    if (setjmp(png_jmpbuf(png_ptr)))
    {
        dbg_csol.Output("[write_png_file] Error during writing bytes\n");
        return false;
    }

    png_bytep* row_pointers = (png_bytep*)malloc(sizeof(png_bytep) * (size_t)s_h);
    for (int y = 0; y < s_h; ++y)
    {
        row_pointers[y] = (png_bytep)(s_data.arr + y * s_w);
    }

    png_write_image(png_ptr, row_pointers);

    if (setjmp(png_jmpbuf(png_ptr)))
    {
        dbg_csol.Output("[write_png_file] Error during end of write\n");
        return false;
    }

    png_write_end(png_ptr, NULL);

    free(row_pointers);
    fclose(fp);
    return true;
}
