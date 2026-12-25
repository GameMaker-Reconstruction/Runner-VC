// ============================================================================
// Files/Platform/TBitmap.cpp
// ============================================================================

#include <stddef.h>
#include <string.h>
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Platform/IBitmap.h"
#include "Files/Platform/TBitmap.h"

#include "Files/Support/Support_Stream.h"


// ----------------------------------------------------------------------------
// Helper: Bits-per-pixel to TPixelFormat
// ----------------------------------------------------------------------------

TPixelFormat GetTPixelFormat(int _format)
{
    switch (_format)
    {
    case 1:  return pf1bit;
    case 4:  return pf4bit;
    case 8:  return pf8bit;
    case 15: return pf15bit;
    case 16: return pf16bit;
    case 24: return pf24bit;
    default: return pf32bit;
    }
}

// ----------------------------------------------------------------------------
// TBitmap
// ----------------------------------------------------------------------------

TBitmap::TBitmap()
{
    m_pBmp       = NULL;
    m_pNativeBmp = NULL;
    m_format     = pf32bit;
    m_w          = 0;
    m_h          = 0;
    m_countBmp   = -1;
    m_count      = -1;
}

TBitmap::TBitmap(Gdiplus::Bitmap* _pBmp)
{
    (void)_pBmp;
    m_countBmp = -1;
    m_count    = -1;
}

TBitmap::~TBitmap()
{
    if (m_pBmp != NULL)
    {
        MemoryManager::Free(m_pBmp);
    }
    m_pBmp = NULL;
    ++m_count;
}

TPixelFormat TBitmap::GetPixelFormat()
{
    return m_format;
}

void TBitmap::SetPixelFormat(TPixelFormat pf)
{
    m_format = pf;
    ++m_count;
    Create();
}

void TBitmap::Create()
{
    switch (m_format)
    {
    case pf1bit:
        m_Stride = m_w / 8;
        break;
    case pf4bit:
        m_Stride = m_w / 2;
        break;
    case pf8bit:
        m_Stride = m_w;
        break;
    case pf15bit:
    case pf16bit:
        m_Stride = m_w * 2;
        break;
    case pf24bit:
        m_Stride = m_w * 3;
        break;
    default:
        m_Stride = m_w * 4;
        break;
    }
}

void TBitmap::SetHeight(int h)
{
    m_h = h;
    ++m_count;
    Create();
}

void TBitmap::SetWidth(int w)
{
    m_w = w;
    ++m_count;
    Create();
}

int TBitmap::GetWidth()
{
    return m_w;
}

int TBitmap::GetHeight()
{
    return m_h;
}

void TBitmap::ReadDIB(CStream* str, int size)
{
    (void)size;

    m_pBmp       = (SDIB*)MemoryManager::Alloc((size_t)str->GetSize(), __FILE__, __LINE__, true);
    m_BitmapSize = str->GetSize() - 2;

    str->Seek(0, 0);
    str->ReadBuffer(m_pBmp, 2);
    str->ReadBuffer(m_pBmp, str->GetSize() - 2);

    Setup();

    str->ReadBuffer(m_pBitmap, m_Stride * m_h);

    // Vertically flip scanlines from bottom-up DIB order to top-down order
    int bottom = m_h - 1;
    for (int top = 0; top < bottom; ++top, --bottom)
    {
        for (int x = 0; x < m_Stride; ++x)
        {
            char* pTop    = &m_pBitmap[top * m_Stride];
            char* pBottom = &m_pBitmap[bottom * m_Stride];
            char  tmp     = pTop[x];
            pTop[x]       = pBottom[x];
            pBottom[x]    = tmp;
        }
    }

    // Expand 8-bit paletted DIB into 32-bit buffer (matches original binary logic)
    if (m_format == pf8bit)
    {
        SDIB* pNewBmp = (SDIB*)MemoryManager::Alloc((size_t)(m_w * m_h * 4 + (int)sizeof(SDIB)), __FILE__, __LINE__, true);
        *pNewBmp = *m_pBmp;
        pNewBmp->BitsPerPixel = 32;
        pNewBmp->ImageOffset  = (uint32)sizeof(SDIB);

        SDIB*          pOldBmp = m_pBmp;
        unsigned char* pPal    = (unsigned char*)(pOldBmp + 1);
        int            count   = m_w * m_h;
        char*          pSrc    = m_pBitmap;
        unsigned int*  pDst    = (unsigned int*)(pNewBmp + 1);

        for (int i = 0; i < count; ++i)
        {
            int idx = (int)(*pSrc) * 3;
            *pDst = (unsigned int)(unsigned char)(pPal[idx + 2] | pPal[idx + 0] | pPal[idx + 1]) | 0xFF000000u;
            ++pSrc;
            ++pDst;
        }

        m_pBitmap = (char*)(pNewBmp + 1);
        MemoryManager::Free(pOldBmp);
        m_pBmp       = pNewBmp;
        m_format     = pf32bit;
        m_BitmapSize = m_w * m_h * 4 + (int)sizeof(SDIB);
    }
}

void TBitmap::Setup()
{
    m_pBitmap = (char*)m_pBmp + m_pBmp->ImageOffset - 2;
    m_w       = (int)m_pBmp->ImageWidth;
    m_h       = (int)m_pBmp->ImageHeight;
    m_format  = GetTPixelFormat((int)m_pBmp->BitsPerPixel);
    Create();
}

void TBitmap::LoadFromStream(CStream* str)
{
    Clear();
    if (str->GetSize() != str->GetPosition())
    {
        uint16 magic = 0;
        str->ReadBuffer(&magic, 2);
        if (magic == 0x4D42) // 'BM'
        {
            ReadDIB(str, 0);
        }
    }
}

void TBitmap::Clear()
{
    if (m_pBmp != NULL)
    {
        MemoryManager::Free(m_pBmp);
    }
    m_pBmp = NULL;
    ++m_count;
}

void TBitmap::FromBitmap(IBitmap* _pSrc)
{
    Clear();
    m_w = _pSrc->GetWidth();
    m_h = _pSrc->GetHeight();

    TBitmap* pSrc = (TBitmap*)_pSrc;
    if (pSrc->GetBMP() != NULL)
    {
        m_BitmapSize = pSrc->GetSize();
        m_pBmp       = (SDIB*)MemoryManager::Alloc((size_t)m_BitmapSize, __FILE__, __LINE__, true);
        memcpy(m_pBmp, pSrc->GetBMP(), (size_t)m_BitmapSize);
        Setup();
    }
    else
    {
        m_pBmp = NULL;
    }

    ++m_count;
}

void* TBitmap::LockBits(int _y, void** _ppScanLine, int* _pStride)
{
    if (m_pBmp == NULL)
    {
        char* pBuf          = (char*)MemoryManager::Alloc((size_t)(m_Stride * m_h + (int)sizeof(SDIB)), __FILE__, __LINE__, true);
        m_pBmp              = (SDIB*)pBuf;
        m_pBitmap           = pBuf + sizeof(SDIB);
        m_pBmp->ImageOffset = (uint32)sizeof(SDIB);
    }

    if (_pStride != NULL)
    {
        *_pStride = m_Stride;
    }
    if (_ppScanLine != NULL)
    {
        *_ppScanLine = &m_pBitmap[m_Stride * _y];
    }
    return m_pBitmap;
}

void TBitmap::UnlockBits(void* _pToken)
{
    (void)_pToken;
}

void* TBitmap::GetNative()
{
    return m_pNativeBmp;
}

void TBitmap::SetDIB(SDIB* _pDIB, int _size)
{
    m_pBmp       = _pDIB;
    m_BitmapSize = _size;
    m_pBitmap    = (char*)_pDIB + _pDIB->ImageOffset;
    m_w          = (int)_pDIB->ImageWidth;
    m_h          = (int)_pDIB->ImageHeight;
    m_format     = pf32bit;
    m_Stride     = m_w * 4;
}

// ----------------------------------------------------------------------------
// IBitmap factory
// ----------------------------------------------------------------------------

IBitmap* IBitmap::Create()
{
    return new TBitmap();
}

// ----------------------------------------------------------------------------
// BitmapLoader
// ----------------------------------------------------------------------------

BitmapLoader::BitmapLoader(const char* _pName)
{
    (void)_pName;
    m_frameCount    = 0;
    m_pDimensionIDs = NULL;
}

BitmapLoader::BitmapLoader(void* _pBits, int _size)
{
    (void)_pBits;
    (void)_size;
    m_frameCount    = 0;
    m_pDimensionIDs = NULL;
}

BitmapLoader::BitmapLoader(void* _pData, int w, int h)
{
    m_pDimensionIDs = NULL;
    m_pType         = 1;
    m_frameCount    = 0;

    m_pBMP                    = (SDIB*)MemoryManager::Alloc((size_t)(w * h * 4 + (int)sizeof(SDIB)), __FILE__, __LINE__, false);
    m_pBMP->SizeofImageHeader = 40;
    m_pBMP->ImageWidth        = (uint32)w;
    m_pBMP->ImageHeight       = (uint32)h;
    m_pBMP->BitsPerPixel      = 32;
    m_pBMP->Compression       = 0;
    m_pBMP->Planes            = 1;
    m_pBMP->ImageOffset       = (uint32)sizeof(SDIB);

    memcpy(m_pBMP + 1, _pData, (size_t)(w * h * 4));
    m_frameCount = 1;
}

BitmapLoader::~BitmapLoader()
{
    MemoryManager::Free(m_pBMP);
}

bool BitmapLoader::Animated()
{
    return false;
}

int BitmapLoader::GetFrameCount()
{
    return m_frameCount;
}

IBitmap* BitmapLoader::Create(int _frame)
{
    IBitmap* pRet = NULL;
    if (_frame < m_frameCount)
    {
        int   size  = (int)(m_pBMP->ImageWidth * m_pBMP->ImageHeight * 4 + sizeof(SDIB));
        SDIB* pCopy = (SDIB*)MemoryManager::Alloc((size_t)size, __FILE__, __LINE__, false);
        memcpy(pCopy, m_pBMP, (size_t)size);
        pRet = IBitmap::Create();
        pRet->SetDIB(pCopy, size);
    }
    return pRet;
}

// ----------------------------------------------------------------------------
// IBitmapLoader factories
// ----------------------------------------------------------------------------

IBitmapLoader* IBitmapLoader::Create(const char* _pName)
{
    return new BitmapLoader(_pName);
}

IBitmapLoader* IBitmapLoader::Create(void* _pBits, int _size)
{
    return new BitmapLoader(_pBits, _size);
}

IBitmapLoader* IBitmapLoader::Create(void* _pBits, int w, int h)
{
    return new BitmapLoader(_pBits, w, h);
}
