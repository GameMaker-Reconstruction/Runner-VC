// ============================================================================
// Files/Graphics_API/Win32/TexturesM.cpp
// Direct3D 9 texture creation, on-demand upload (RAW, PNG, D3DX), surface
// copies, partial region updates, render target stack, and texture binding.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <d3d9.h>
#include <d3dx9.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"
#include "Files/Code/Code_Error.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"
#include "Files/Graphics_API/Graphics_Perf.h"
#include "Files/Platform/RomDisk.h"

// ============================================================================
// External Direct3D 9, PNG, WAD, & Vertex Builder Dependencies
// ============================================================================

extern LPDIRECT3DDEVICE9     GR_D3D_Device;
extern D3DCAPS9              GR_D3D_Caps;
extern D3DPRESENT_PARAMETERS g_D3D_Present;
extern D3DPOOL               g_DefaultPool;
extern D3DMULTISAMPLE_TYPE   g_Multisample;
extern int                   g_MaxSupportedRTs;
extern bool                  g_CompressTextures;
extern int                   g_TextureScale;
extern void*                 g_pLastTexture;

extern bool MemoryInWad(void* _pAddress);
extern bool ReadPNGFileHeader(void* _pFile, int _size, int* _pwidth, int* _pheight, bool _bAllowScaling);

// ============================================================================
// Render Target Stack Entry (sizeof == 36)
// ============================================================================

struct RTStackEntry
{
    /* +0x0000 */ IDirect3DSurface9* m_Targets[4];
    /* +0x0010 */ IDirect3DSurface9* m_DepthStencilTarget;
    /* +0x0014 */ Texture*           m_Textures[4];

    RTStackEntry()
    {
        for (int i = 0; i < 4; ++i)
        {
            m_Targets[i]  = NULL;
            m_Textures[i] = NULL;
        }
        m_DepthStencilTarget = NULL;
    }
};

YY_LAYOUT_ASSERT(sizeof(RTStackEntry) == 36, "RTStackEntry size mismatch");
YY_LAYOUT_ASSERT(offsetof(RTStackEntry, m_Targets)            == 0x00, "RTStackEntry::m_Targets offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTStackEntry, m_DepthStencilTarget) == 0x10, "RTStackEntry::m_DepthStencilTarget offset mismatch");
YY_LAYOUT_ASSERT(offsetof(RTStackEntry, m_Textures)           == 0x14, "RTStackEntry::m_Textures offset mismatch");

// ============================================================================
// File-Scope Texture & Render Target State Globals
// ============================================================================

bool         g_CreateTexturesOnDemand = false;
Texture*     target_textures[4]       = { NULL, NULL, NULL, NULL };
int          targetSP                 = 0;
void*        lasttex                  = NULL;
RTStackEntry target_stack[8];

// ============================================================================
// Pool Flag & Direct3D Texture Format Helpers
// ============================================================================

static D3DFORMAT _ConvertTextureFormat(eTextureFormat _format, int* _pBytesPerPixel)
{
    int bpp = 4;
    D3DFORMAT d3dFmt = (D3DFORMAT)_format;

    switch (_format)
    {
        case eTextureFormat_UnknownFormat: d3dFmt = (D3DFORMAT)D3DX_DEFAULT; break;
        case eTextureFormat_DXT1:          d3dFmt = D3DFMT_DXT1;             break;
        case eTextureFormat_DXT2:          d3dFmt = D3DFMT_DXT2;             break;
        case eTextureFormat_DXT3:          d3dFmt = D3DFMT_DXT3;             break;
        case eTextureFormat_DXT4:          d3dFmt = D3DFMT_DXT4;             break;
        case eTextureFormat_DXT5:          d3dFmt = D3DFMT_DXT5;             break;
        case eTextureFormat_A8R8G8B8:      d3dFmt = D3DFMT_A8R8G8B8;         break;
        case eTextureFormat_Depth:         d3dFmt = D3DFMT_D32;              break;
        case eTextureFormat_DepthStencil:  d3dFmt = D3DFMT_D24S8;            break;
        case eTextureFormat_Float16:       d3dFmt = D3DFMT_R16F;             break;
        case eTextureFormat_Float32:       d3dFmt = D3DFMT_R32F;             break;
        case eTextureFormat_A4R4G4B4:      d3dFmt = D3DFMT_A4R4G4B4; bpp = 2; break;
        default:                           break;
    }

    if (_pBytesPerPixel != NULL)
    {
        *_pBytesPerPixel = bpp;
    }
    return d3dFmt;
}

void SetPoolInfo(Texture* _pTexture, D3DPOOL _ePool)
{
    if (_pTexture != NULL)
    {
        _pTexture->m_Flags &= ~0x00030000;
        if (_ePool == D3DPOOL_DEFAULT)
        {
            _pTexture->m_Flags |= 0x00010000;
        }
        else if (_ePool == D3DPOOL_MANAGED)
        {
            _pTexture->m_Flags |= 0x00020000;
        }
    }
}

// ============================================================================
// Direct3D 9 Texture Creation & On-Demand Upload
// ============================================================================

void SetupD3DTexture(Texture* _pText)
{
    int  width          = _pText->width;
    int  height         = _pText->height;
    int  mips           = _pText->numMips;
    bool rendertarget   = false;
    void* imageData     = NULL;
    void* nativeFileData = NULL;

    if (_pText->m_pFile != NULL)
    {
        if (*(const uint32*)_pText->m_pFile == 0x20574152u) // "RAW "
        {
            imageData = (uint8*)_pText->m_pFile + 16;
        }
        else
        {
            nativeFileData = _pText->m_pFile;
        }
    }
    else if (_pText->m_pAlignedBuffer != NULL)
    {
        imageData = _pText->m_pAlignedBuffer;
    }
    else
    {
        rendertarget = true;
    }

    int BytesPerPixel = 4;
    D3DFORMAT d3dFmt  = _ConvertTextureFormat(_pText->TextureType, &BytesPerPixel);

    DWORD   Usage = 0;
    D3DPOOL ePool = g_DefaultPool;

    if (rendertarget)
    {
        ePool = D3DPOOL_DEFAULT;
        Usage = D3DUSAGE_RENDERTARGET;

        GR_D3D_Device->CreateTexture(
            (UINT)width,
            (UINT)height,
            1,
            Usage,
            d3dFmt,
            ePool,
            (IDirect3DTexture9**)&_pText->m_pPointer,
            NULL);

        GR_D3D_Device->CreateRenderTarget(
            (UINT)width,
            (UINT)height,
            d3dFmt,
            g_Multisample,
            0,
            FALSE,
            (IDirect3DSurface9**)&_pText->m_pSurface,
            NULL);

        HRESULT hr = GR_D3D_Device->CreateDepthStencilSurface(
            (UINT)width,
            (UINT)height,
            g_D3D_Present.AutoDepthStencilFormat,
            g_Multisample,
            0,
            TRUE,
            (IDirect3DSurface9**)&_pText->m_pDepth,
            NULL);

        if (FAILED(hr))
        {
            dbg_csol.Output("SetupD3DTexture failed - %08x\n", hr);
        }
    }
    else
    {
        Usage = 0;
        ePool = g_DefaultPool;

        if (nativeFileData == NULL)
        {
            HRESULT hr = GR_D3D_Device->CreateTexture(
                (UINT)width,
                (UINT)height,
                (UINT)mips,
                Usage,
                d3dFmt,
                ePool,
                (IDirect3DTexture9**)&_pText->m_pPointer,
                NULL);

            if (FAILED(hr))
            {
                dbg_csol.Output("SetupD3DTexture failed - %08x\n", hr);
            }
        }

        if (imageData != NULL)
        {
            const uint8* pSrc = (const uint8*)imageData;
            int PitchSize = width * BytesPerPixel;

            if (ePool == D3DPOOL_MANAGED)
            {
                IDirect3DTexture9* pD3DTex = (IDirect3DTexture9*)_pText->m_pPointer;
                D3DLOCKED_RECT rectLocked;
                if (FAILED(pD3DTex->LockRect(0, &rectLocked, NULL, 0)))
                {
                    return;
                }

                uint8* pDst = (uint8*)rectLocked.pBits;
                for (int y = 0; y < height; ++y)
                {
                    memcpy(pDst, pSrc, (size_t)PitchSize);
                    pSrc += PitchSize;
                    pDst += rectLocked.Pitch;
                }
                pD3DTex->UnlockRect(0);
            }
            else
            {
                IDirect3DTexture9* pSystemTexture = NULL;
                if (FAILED(GR_D3D_Device->CreateTexture(
                        (UINT)width,
                        (UINT)height,
                        1,
                        0,
                        D3DFMT_A8R8G8B8,
                        D3DPOOL_SYSTEMMEM,
                        &pSystemTexture,
                        NULL)))
                {
                    dbg_csol.Output("Failed CreateTexture on SystemMem");
                    return;
                }

                D3DLOCKED_RECT rectLocked;
                if (FAILED(pSystemTexture->LockRect(0, &rectLocked, NULL, 0)))
                {
                    return;
                }

                uint8* pDst = (uint8*)rectLocked.pBits;
                for (int y = 0; y < height; ++y)
                {
                    memcpy(pDst, pSrc, (size_t)PitchSize);
                    pSrc += PitchSize;
                    pDst += rectLocked.Pitch;
                }

                if (FAILED(pSystemTexture->UnlockRect(0)))
                {
                    return;
                }

                IDirect3DTexture9* pD3DTex = (IDirect3DTexture9*)_pText->m_pPointer;
                pD3DTex->AddDirtyRect(NULL);
                GR_D3D_Device->UpdateTexture(pSystemTexture, pD3DTex);
                pSystemTexture->Release();
            }
        }
        else if (nativeFileData != NULL)
        {
            IDirect3DTexture9* tex = NULL;
            HRESULT hr = D3D_OK;

            if (g_CompressTextures)
            {
                hr = D3DXCreateTextureFromFileInMemoryEx(
                    GR_D3D_Device,
                    nativeFileData,
                    (UINT)_pText->m_size,
                    D3DX_DEFAULT,
                    D3DX_DEFAULT,
                    (UINT)_pText->numMips,
                    Usage,
                    D3DFMT_DXT5,
                    ePool,
                    D3DX_FILTER_LINEAR,
                    D3DX_DEFAULT,
                    0,
                    NULL,
                    NULL,
                    &tex);
            }
            else
            {
                hr = D3DXCreateTextureFromFileInMemoryEx(
                    GR_D3D_Device,
                    nativeFileData,
                    (UINT)_pText->m_size,
                    (UINT)(width / g_TextureScale),
                    (UINT)(height / g_TextureScale),
                    (UINT)_pText->numMips,
                    Usage,
                    d3dFmt,
                    ePool,
                    D3DX_DEFAULT,
                    D3DX_DEFAULT,
                    0,
                    NULL,
                    NULL,
                    &tex);
            }

            _pText->m_pPointer = SUCCEEDED(hr) ? tex : NULL;
        }
    }

    if ((_pText->m_pSurface == NULL) && (_pText->m_pPointer != NULL))
    {
        ((IDirect3DTexture9*)_pText->m_pPointer)->GetSurfaceLevel(0, (IDirect3DSurface9**)&_pText->m_pSurface);
    }
}

void SetupD3DTextureIfInvalid(Texture* pTexture)
{
    if ((pTexture != NULL) && (pTexture->m_pPointer == NULL))
    {
        SetupD3DTexture(pTexture);
    }
}

void _InvalidateTextureState()
{
}

void _PNG_setTexture(Texture* pTexture, int color_type, int twidth, int theight, int rowbytes, int bit_depth, unsigned char* image_data)
{
    (void)pTexture;
    (void)color_type;
    (void)twidth;
    (void)theight;
    (void)rowbytes;
    (void)bit_depth;
    (void)image_data;
}

void _FreeTexInfo(Texture* _pText)
{
    if ((_pText != NULL) && (_pText->m_pPointer != NULL))
    {
        if (_pText->m_pSurface != NULL)
        {
            ((IDirect3DSurface9*)_pText->m_pSurface)->Release();
            _pText->m_pSurface = NULL;
        }
        if (_pText->m_pDepth != NULL)
        {
            ((IDirect3DSurface9*)_pText->m_pDepth)->Release();
            _pText->m_pDepth = NULL;
        }
        if (_pText->m_pPointer != NULL)
        {
            ((IDirect3DTexture9*)_pText->m_pPointer)->Release();
            _pText->m_pPointer = NULL;
        }
    }
}

void Graphics::FlushTexture(void* _pTexture)
{
    if (!g_CreateTexturesOnDemand)
    {
        return;
    }

    Texture* pTex = (Texture*)_pTexture;
    if (pTex == g_pLastTexture)
    {
        g_pLastTexture = NULL;
    }

    for (int sp = 0; sp < targetSP; ++sp)
    {
        for (int i = 0; i < 4; ++i)
        {
            if (target_stack[sp].m_Textures[i] == pTex)
            {
                target_stack[sp].m_Textures[i] = NULL;
            }
        }
    }

    for (int i = 0; i < 4; ++i)
    {
        if (target_textures[i] == pTex)
        {
            target_textures[i] = NULL;
        }
    }

    _FreeTexInfo(pTex);
}

// ============================================================================
// Size, Scaling, & PNG Header Helpers
// ============================================================================

int GetPOW2Size(int _size)
{
    int maxSize = 8192;
    if ((GR_D3D_Caps.MaxTextureWidth != 0) && (GR_D3D_Caps.MaxTextureHeight != 0))
    {
        maxSize = (GR_D3D_Caps.MaxTextureWidth < GR_D3D_Caps.MaxTextureHeight)
                    ? (int)GR_D3D_Caps.MaxTextureWidth
                    : (int)GR_D3D_Caps.MaxTextureHeight;
        if (maxSize < 1)
        {
            return maxSize;
        }
    }

    int pow2 = 1;
    while (_size > pow2)
    {
        pow2 *= 2;
        if (pow2 > maxSize)
        {
            return maxSize;
        }
    }
    return pow2;
}

uint32 Graphics::GetMaxTextureSize()
{
    uint32 maxSize = 8192;
    if ((GR_D3D_Caps.MaxTextureWidth != 0) && (GR_D3D_Caps.MaxTextureHeight != 0))
    {
        maxSize = (GR_D3D_Caps.MaxTextureWidth < GR_D3D_Caps.MaxTextureHeight)
                    ? GR_D3D_Caps.MaxTextureWidth
                    : GR_D3D_Caps.MaxTextureHeight;
    }
    return maxSize;
}

void ScaleTexture(int _destw, int _desth, uint32* _pDest, int _srcw, int _srch, uint32* _pTexture)
{
    int DY    = (_srch << 16) / _desth;
    int DX    = (_srcw << 16) / _destw;
    int sy    = 0;
    int line  = 0;
    int count = 0;

    while (line < _desth)
    {
        int sx = 0;
        if (_destw > 0)
        {
            count += _destw;
            for (int x = 0; x < _destw; ++x)
            {
                _pDest[x] = _pTexture[_srcw * (sy >> 16) + (sx >> 16)];
                sx += DX;
            }
        }
        sy += DY;
        ++line;
        _pDest += _destw;
        if (count > (_desth * _destw))
        {
            _desth = 0;
        }
    }
}

void LoadTextureFromPNG(Texture* pTexture)
{
    int ww = 0;
    int hh = 0;
    if (ReadPNGFileHeader(pTexture->m_pFile, pTexture->m_size, &ww, &hh, true))
    {
        pTexture->width       = ww;
        pTexture->height      = hh;
        pTexture->TextureType = eTextureFormat_A8R8G8B8;
    }
    else
    {
        dbg_csol.Output("an error occured");
    }
}

// ============================================================================
// Surface Copy, Region Update, & Texture Residency
// ============================================================================

bool Graphics::CopySurface(void* _pTexture, int _level, int _width, int _height, void* _pData)
{
    Texture* pTex = (Texture*)_pTexture;
    int texW = pTex->width;
    int texH = pTex->height;
    int BytesPerPixel = 4;

    if (pTex->TextureType == eTextureFormat_A4R4G4B4)
    {
        BytesPerPixel = 2;
        memcpy(pTex->m_pAlignedBuffer, _pData, (size_t)(2 * _width * _height));
    }
    else
    {
        uint8*       pDest = (uint8*)pTex->m_pAlignedBuffer;
        const uint8* pSrc  = (const uint8*)_pData;
        int copyW = (_width > texW) ? texW : _width;
        int copyH = (_height > texH) ? texH : _height;

        size_t copyBytes = (size_t)(copyW * 4);
        size_t srcPitch  = (size_t)(_width * 4);
        size_t dstPitch  = (size_t)(texW * 4);

        for (int y = 0; y < copyH; ++y)
        {
            memcpy(pDest, pSrc, copyBytes);
            pSrc  += srcPitch;
            pDest += dstPitch;
        }
    }

    const uint8* pSrcBuf = (const uint8*)pTex->m_pAlignedBuffer;
    if (g_CreateTexturesOnDemand && (pTex->m_pPointer == NULL))
    {
        SetupD3DTexture(pTex);
    }

    if ((pTex->m_Flags & 0x00020000) == 0)
    {
        IDirect3DTexture9* pSystemTexture = NULL;
        if (FAILED(GR_D3D_Device->CreateTexture(
                (UINT)texW,
                (UINT)texH,
                1,
                0,
                D3DFMT_A8R8G8B8,
                D3DPOOL_SYSTEMMEM,
                &pSystemTexture,
                NULL)))
        {
            dbg_csol.Output("Failed CreateTexture on SystemMem");
            return false;
        }

        D3DLOCKED_RECT rectLocked;
        if (FAILED(pSystemTexture->LockRect((UINT)_level, &rectLocked, NULL, 0)))
        {
            return false;
        }

        uint8* pDst     = (uint8*)rectLocked.pBits;
        int    rows     = texH >> _level;
        size_t rowBytes = (size_t)(BytesPerPixel * (texW >> _level));

        for (int y = 0; y < rows; ++y)
        {
            memcpy(pDst, pSrcBuf, rowBytes);
            pSrcBuf += rowBytes;
            pDst    += rectLocked.Pitch;
        }

        if (FAILED(pSystemTexture->UnlockRect((UINT)_level)))
        {
            return false;
        }

        IDirect3DTexture9* pD3DTex = (IDirect3DTexture9*)pTex->m_pPointer;
        pD3DTex->AddDirtyRect(NULL);
        GR_D3D_Device->UpdateTexture(pSystemTexture, pD3DTex);
        pSystemTexture->Release();
        return true;
    }

    IDirect3DTexture9* pD3DTex = (IDirect3DTexture9*)pTex->m_pPointer;
    D3DLOCKED_RECT rectLocked;
    if (FAILED(pD3DTex->LockRect((UINT)_level, &rectLocked, NULL, 0)))
    {
        return false;
    }

    uint8* pDst     = (uint8*)rectLocked.pBits;
    int    rows     = texH >> _level;
    size_t rowBytes = (size_t)(BytesPerPixel * (texW >> _level));

    for (int y = 0; y < rows; ++y)
    {
        memcpy(pDst, pSrcBuf, rowBytes);
        pSrcBuf += rowBytes;
        pDst    += rectLocked.Pitch;
    }

    pD3DTex->UnlockRect((UINT)_level);
    return true;
}

bool Graphics::UpdateRegion(void* _pTexture, int _x, int _y, int _width, int _height)
{
    Texture* pTex = (Texture*)_pTexture;
    if (pTex == NULL)
    {
        return false;
    }

    const uint8* pAligned = (const uint8*)pTex->m_pAlignedBuffer;
    if (pAligned == NULL)
    {
        return false;
    }

    if (pTex->m_pPointer == NULL)
    {
        return true;
    }

    int texW = pTex->width;
    int texH = pTex->height;
    int x1   = (_x < 0) ? 0 : _x;
    int y1   = (_y < 0) ? 0 : _y;
    int x2   = _x + _width;
    int y2   = _y + _height;

    if ((x1 >= texW) || (y1 >= texH) || (x2 < 0) || (y2 < 0))
    {
        return true;
    }

    if (x2 > texW) x2 = texW;
    if (y2 > texH) y2 = texH;

    int regW = x2 - x1;
    int regH = y2 - y1;
    if ((regW <= 0) || (regH <= 0))
    {
        return true;
    }

    if ((pTex->m_Flags & 0x00020000) == 0)
    {
        IDirect3DTexture9* pSystemTexture = NULL;
        if (FAILED(GR_D3D_Device->CreateTexture(
                (UINT)texW,
                (UINT)texH,
                1,
                0,
                D3DFMT_A8R8G8B8,
                D3DPOOL_SYSTEMMEM,
                &pSystemTexture,
                NULL)))
        {
            dbg_csol.Output("Failed CreateTexture on SystemMem");
            return false;
        }

        D3DLOCKED_RECT rectLocked;
        if (FAILED(pSystemTexture->LockRect(0, &rectLocked, NULL, D3DLOCK_NO_DIRTY_UPDATE)))
        {
            return false;
        }

        const uint8* pSrc = pAligned;
        uint8*       pDst = (uint8*)rectLocked.pBits;
        size_t       rowBytes = (size_t)(texW * 4);

        for (int y = 0; y < texH; ++y)
        {
            memcpy(pDst, pSrc, rowBytes);
            pSrc += rowBytes;
            pDst += rectLocked.Pitch;
        }

        if (FAILED(pSystemTexture->UnlockRect(0)))
        {
            return false;
        }

        IDirect3DTexture9* pD3DTex = (IDirect3DTexture9*)pTex->m_pPointer;
        pD3DTex->AddDirtyRect(NULL);
        GR_D3D_Device->UpdateTexture(pSystemTexture, pD3DTex);
        pSystemTexture->Release();
        return true;
    }

    RECT regionToLock;
    regionToLock.left   = x1;
    regionToLock.top    = y1;
    regionToLock.right  = x2;
    regionToLock.bottom = y2;

    IDirect3DTexture9* pD3DTex = (IDirect3DTexture9*)pTex->m_pPointer;
    D3DLOCKED_RECT rectLocked;
    if (FAILED(pD3DTex->LockRect(0, &rectLocked, &regionToLock, 0)))
    {
        return false;
    }

    const uint8* pSrc = pAligned + 4 * (x1 + y1 * texW);
    uint8*       pDst = (uint8*)rectLocked.pBits;
    size_t       PitchSize = (size_t)(texW * 4);
    size_t       copyBytes = (size_t)(regW * 4);

    for (int y = 0; y < regH; ++y)
    {
        memcpy(pDst, pSrc, copyBytes);
        pSrc += PitchSize;
        pDst += rectLocked.Pitch;
    }

    pD3DTex->UnlockRect(0);
    return true;
}

void Graphics::PreLoadTexture(void* _pTexture)
{
    Texture* pTex = (Texture*)_pTexture;
    ((IDirect3DTexture9*)pTex->m_pPointer)->PreLoad();
}

void Graphics::SetTexturePriority(void* _pTexture, int _priority)
{
    Texture* pTex = (Texture*)_pTexture;
    ((IDirect3DTexture9*)pTex->m_pPointer)->SetPriority((DWORD)_priority);
}

void Graphics::UpdateTexture(Texture* _pTexture)
{
    if (!g_CreateTexturesOnDemand || (_pTexture->m_pPointer != NULL))
    {
        _pTexture->m_Flags &= ~1;

        IDirect3DSurface9* pSurf = NULL;
        ((IDirect3DTexture9*)_pTexture->m_pPointer)->GetSurfaceLevel(0, &pSurf);

        RECT src;
        src.left   = 0;
        src.top    = 0;
        src.right  = _pTexture->width;
        src.bottom = _pTexture->height;

        RECT dest;
        dest.left   = 0;
        dest.top    = 0;
        dest.right  = _pTexture->width;
        dest.bottom = _pTexture->height;

        GR_D3D_Device->StretchRect(
            (IDirect3DSurface9*)_pTexture->m_pSurface,
            &src,
            pSurf,
            &dest,
            D3DTEXF_LINEAR);

        pSurf->Release();
    }
}

// ============================================================================
// Render Target Stack & Texture Stage Binding
// ============================================================================

bool Graphics::SaveRenderTarget()
{
    if (targetSP >= 8)
    {
        return false;
    }

    for (int i = 0; i < g_MaxSupportedRTs; ++i)
    {
        if (FAILED(GR_D3D_Device->GetRenderTarget((DWORD)i, &target_stack[targetSP].m_Targets[i])))
        {
            target_stack[targetSP].m_Targets[i] = NULL;
        }
        target_stack[targetSP].m_Textures[i] = target_textures[i];
    }

    if (FAILED(GR_D3D_Device->GetDepthStencilSurface(&target_stack[targetSP].m_DepthStencilTarget)))
    {
        target_stack[targetSP].m_DepthStencilTarget = NULL;
    }

    ++targetSP;
    return true;
}

bool Graphics::RestoreRenderTarget()
{
    if ((GR_D3D_Device == NULL) || (targetSP == 0))
    {
        return false;
    }

    Graphics::Flush();
    --targetSP;

    for (int i = 0; i < g_MaxSupportedRTs; ++i)
    {
        IDirect3DSurface9* pTarget = target_stack[targetSP].m_Targets[i];
        if (FAILED(GR_D3D_Device->SetRenderTarget((DWORD)i, pTarget)))
        {
            return false;
        }
        if (pTarget != NULL)
        {
            pTarget->Release();
        }
        target_stack[targetSP].m_Targets[i] = NULL;

        Texture* pTex = target_stack[targetSP].m_Textures[i];
        target_textures[i] = pTex;
        if (pTex != NULL)
        {
            if (g_CreateTexturesOnDemand && (pTex->m_pPointer == NULL))
            {
                SetupD3DTexture(pTex);
            }
            pTex->m_Flags |= 1;
            target_stack[targetSP].m_Textures[i] = NULL;
        }
    }

    IDirect3DSurface9* pDepth = target_stack[targetSP].m_DepthStencilTarget;
    if (FAILED(GR_D3D_Device->SetDepthStencilSurface(pDepth)))
    {
        return false;
    }
    if (pDepth != NULL)
    {
        pDepth->Release();
    }
    target_stack[targetSP].m_DepthStencilTarget = NULL;
    return true;
}

void Graphics::ReleaseTargetStacks()
{
    while (targetSP > 0)
    {
        Graphics::RestoreRenderTarget();
    }
}

bool Graphics::SetRenderTarget(int _target, void* _pTexture)
{
    if (GR_D3D_Device == NULL)
    {
        return false;
    }

    Graphics::Flush();

    Texture* pTex = (Texture*)_pTexture;
    if (g_CreateTexturesOnDemand && (pTex != NULL) && (pTex->m_pPointer == NULL))
    {
        SetupD3DTexture(pTex);
    }

    if ((_target < 0) || (_target >= g_MaxSupportedRTs))
    {
        return false;
    }

    HRESULT hr = GR_D3D_Device->SetRenderTarget((DWORD)_target, (IDirect3DSurface9*)pTex->m_pSurface);
    if (_target == 0)
    {
        hr = GR_D3D_Device->SetDepthStencilSurface((IDirect3DSurface9*)pTex->m_pDepth);
    }

    target_textures[_target] = pTex;
    pTex->m_Flags |= 1;
    return SUCCEEDED(hr);
}

void Graphics::SetTextureBlending(bool _blend)
{
    if (_blend)
    {
        GR_D3D_Device->SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
        GR_D3D_Device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        GR_D3D_Device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        GR_D3D_Device->SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
        GR_D3D_Device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        GR_D3D_Device->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    }
    else
    {
        GR_D3D_Device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        GR_D3D_Device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    }
}

void Graphics::SetTexture(int _stage, void* _pTexture)
{
    if (((unsigned int)_stage <= 8u) && (GR_D3D_Device != NULL))
    {
        if (_pTexture != NULL)
        {
            Texture* pTex = (Texture*)_pTexture;
            if (g_CreateTexturesOnDemand)
            {
                SetupD3DTextureIfInvalid(pTex);
            }
            if ((pTex->m_Flags & 1) != 0)
            {
                Graphics::UpdateTexture(pTex);
            }
            if (Graphics::m_DrawAll)
            {
                GR_D3D_Device->SetTexture((DWORD)_stage, (IDirect3DBaseTexture9*)pTex->m_pPointer);
                if (lasttex != pTex->m_pPointer)
                {
                    ++g_numTextureSwaps;
                    lasttex = pTex->m_pPointer;
                }
            }
        }
        else if (Graphics::m_DrawAll)
        {
            GR_D3D_Device->SetTexture((DWORD)_stage, NULL);
        }
    }
}

void Graphics::PrefetchTexture(void* _pTexture)
{
    Texture* pTex = (Texture*)_pTexture;
    if ((pTex != NULL) && g_CreateTexturesOnDemand && (pTex->m_pPointer == NULL))
    {
        SetupD3DTexture(pTex);
    }
}

// ============================================================================
// Texture Allocation & Destruction
// ============================================================================

void Graphics::FreeTexture(void* _pTexture)
{
    Texture* pTex = (Texture*)_pTexture;
    if (pTex == NULL)
    {
        return;
    }

    if (g_pLastTexture == pTex)
    {
        g_pLastTexture = NULL;
    }

    for (int sp = 0; sp < targetSP; ++sp)
    {
        for (int i = 0; i < 4; ++i)
        {
            if (target_stack[sp].m_Textures[i] == pTex)
            {
                Error_Show_Action("Cannot free this surface - call surface_reset_target before calling surface_free\n", false);
                return;
            }
        }
    }

    for (int i = 0; i < 4; ++i)
    {
        if (target_textures[i] == pTex)
        {
            target_textures[i] = NULL;
        }
    }

    if (pTex->m_pSurface != NULL)
    {
        ((IDirect3DSurface9*)pTex->m_pSurface)->Release();
        pTex->m_pSurface = NULL;
    }
    if (pTex->m_pDepth != NULL)
    {
        ((IDirect3DSurface9*)pTex->m_pDepth)->Release();
        pTex->m_pDepth = NULL;
    }
    if (pTex->m_pPointer != NULL)
    {
        ((IDirect3DTexture9*)pTex->m_pPointer)->Release();
        pTex->m_pPointer = NULL;
    }

    if (g_CreateTexturesOnDemand && !MemoryInWad(pTex->m_pFile) && !RomDisk::MemoryInRomDisk(pTex->m_pFile))
    {
        MemoryManager::Free(pTex->m_pFile);
    }
    if (pTex->m_pBasePointer != NULL)
    {
        MemoryManager::Free(pTex->m_pBasePointer);
    }

    pTex->Reset();
    delete pTex;
}

void* Graphics::CreateTexture(int _width, int _height, int _mips, eTextureFlags _flags, eTextureFormat _format)
{
    (void)_mips;

    int w = GetPOW2Size(_width);
    int h = GetPOW2Size(_height);
    if (g_CreateTexturesOnDemand)
    {
        w = _width;
        h = _height;
    }

    D3DFORMAT Format = _ConvertTextureFormat(_format, NULL);

    bool    isRenderTarget = ((_flags & eTextureFlags_RenderTarget) != 0);
    DWORD   Usage          = 0;
    D3DPOOL ePool          = g_DefaultPool;

    if (isRenderTarget)
    {
        w     = _width;
        h     = _height;
        Usage = D3DUSAGE_RENDERTARGET;
        ePool = D3DPOOL_DEFAULT;
    }
    else
    {
        Usage = 0;
        ePool = g_DefaultPool;
    }

    Texture* pTex = new Texture(w, h, 1);
    pTex->TextureType = _format;
    pTex->m_pSurface  = NULL;

    if (!isRenderTarget || !g_CreateTexturesOnDemand)
    {
        void* pMem = MemoryManager::Alloc((size_t)(4 * w * h + 16), __FILE__, __LINE__, true);
        pTex->m_pBasePointer   = pMem;
        pTex->m_pAlignedBuffer = (void*)(((uintptr_t)pMem + 15u) & ~(uintptr_t)15u);

        if (!g_CreateTexturesOnDemand)
        {
            HRESULT hr = D3D_OK;
            if (isRenderTarget)
            {
                GR_D3D_Device->CreateTexture(
                    (UINT)w,
                    (UINT)h,
                    1,
                    Usage,
                    Format,
                    ePool,
                    (IDirect3DTexture9**)&pTex->m_pPointer,
                    NULL);

                GR_D3D_Device->CreateRenderTarget(
                    (UINT)w,
                    (UINT)h,
                    Format,
                    g_Multisample,
                    0,
                    FALSE,
                    (IDirect3DSurface9**)&pTex->m_pSurface,
                    NULL);

                hr = GR_D3D_Device->CreateDepthStencilSurface(
                    (UINT)w,
                    (UINT)h,
                    g_D3D_Present.AutoDepthStencilFormat,
                    g_Multisample,
                    0,
                    TRUE,
                    (IDirect3DSurface9**)&pTex->m_pDepth,
                    NULL);
            }
            else
            {
                hr = GR_D3D_Device->CreateTexture(
                    (UINT)w,
                    (UINT)h,
                    1,
                    Usage,
                    Format,
                    ePool,
                    (IDirect3DTexture9**)&pTex->m_pPointer,
                    NULL);
            }

            if (FAILED(hr))
            {
                dbg_csol.Output("CreateTexture failed - %08x\n", hr);
                return NULL;
            }

            if (pTex->m_pSurface == NULL)
            {
                ((IDirect3DTexture9*)pTex->m_pPointer)->GetSurfaceLevel(0, (IDirect3DSurface9**)&pTex->m_pSurface);
            }
        }
    }

    pTex->m_Flags = 0;
    SetPoolInfo(pTex, ePool);
    return pTex;
}

void* Graphics::CreateTextureFromData(uint8* _pFile, int _w, int _h, ImageInfo* _pInfo, eTextureFormat _format)
{
    (void)_format;

    int w = GetPOW2Size(_w);
    int h = GetPOW2Size(_h);
    if (g_CreateTexturesOnDemand)
    {
        w = _w;
        h = _h;
    }

    _pInfo->width        = (uint32)w;
    _pInfo->height       = (uint32)h;
    _pInfo->depth        = 32;
    _pInfo->mipLevels    = 0;
    _pInfo->format       = eTextureFormat_A8R8G8B8;
    _pInfo->resourceType = (uint32)-1;
    _pInfo->fileFormat   = (uint32)eTextureFormat_A8R8G8B8;

    Texture* pTex = (Texture*)Graphics::CreateTexture(w, h, 0, eTextureFlags_NoFlags, eTextureFormat_A8R8G8B8);
    if (pTex != NULL)
    {
        Graphics::CopySurface(pTex, 0, _w, _h, _pFile);
    }
    return pTex;
}

void* Graphics::CreateTextureFromFile(uint8* _pFile, uint32 _size, ImageInfo* _pInfo, eTextureFormat _format, bool _allowScaling)
{
    (void)_allowScaling;

    if (*(const uint32*)_pFile == 0x20574152u) // "RAW "
    {
        uint32 w = ((const uint32*)_pFile)[1];
        uint32 h = ((const uint32*)_pFile)[2];
        _pInfo->width        = w;
        _pInfo->height       = h;
        _pInfo->mipLevels    = 0;
        _pInfo->resourceType = (uint32)-1;

        Texture* pTex = NULL;
        if (g_CreateTexturesOnDemand)
        {
            pTex = new Texture((int)w, (int)h, 1);
            pTex->m_size     = (int)_size;
            pTex->m_pFile    = _pFile;
            pTex->width      = (int)w;
            pTex->height     = (int)h;
            pTex->m_pSurface = NULL;
            SetPoolInfo(pTex, g_DefaultPool);
        }

        uint32 rawType = ((const uint32*)_pFile)[3];
        if (rawType == 0)
        {
            uint8* pPixels = _pFile + 16;
            _pInfo->depth      = 32;
            _pInfo->fileFormat = (uint32)eTextureFormat_A8R8G8B8;
            _pInfo->format     = eTextureFormat_A8R8G8B8;

            uint32 numPixels = w * h;
            uint8* pCur = pPixels;
            for (uint32 i = 0; i < numPixels; ++i)
            {
                uint8 tmp = pCur[0];
                pCur[0]   = pCur[2];
                pCur[2]   = tmp;
                pCur     += 4;
            }

            if (g_CreateTexturesOnDemand)
            {
                pTex->TextureType = (eTextureFormat)_pInfo->fileFormat;
                return pTex;
            }

            pTex = (Texture*)Graphics::CreateTexture((int)w, (int)h, 0, eTextureFlags_NoFlags, eTextureFormat_A8R8G8B8);
            if (pTex != NULL)
            {
                Graphics::CopySurface(pTex, 0, (int)w, (int)h, pPixels);
            }
            return pTex;
        }
        else if (rawType == 1)
        {
            uint8* pPixels = _pFile + 16;
            _pInfo->depth      = 16;
            _pInfo->fileFormat = (uint32)eTextureFormat_A4R4G4B4;
            _pInfo->format     = eTextureFormat_A4R4G4B4;

            uint32  numPixels = w * h;
            uint16* pCur = (uint16*)pPixels;
            for (uint32 i = 0; i < numPixels; ++i)
            {
                uint16 val = pCur[i];
                pCur[i] = (uint16)(((val & 0x000Fu) << 12)
                                 | ((val & 0x00F0u) << 4)
                                 | ((val & 0x0F00u) >> 4)
                                 | ((val & 0xF000u) >> 12));
            }

            if (g_CreateTexturesOnDemand)
            {
                pTex->TextureType = (eTextureFormat)_pInfo->fileFormat;
                return pTex;
            }

            pTex = (Texture*)Graphics::CreateTexture((int)w, (int)h, 0, eTextureFlags_NoFlags, eTextureFormat_A4R4G4B4);
            if (pTex != NULL)
            {
                Graphics::CopySurface(pTex, 0, (int)w, (int)h, pPixels);
            }
            return pTex;
        }

        return NULL;
    }

    if (g_CreateTexturesOnDemand)
    {
        if (*(const uint32*)_pFile == 0x474E5089u) // "\x89PNG"
        {
            Texture* pTex = new Texture(1, 1, 1);
            pTex->m_pSurface = NULL;
            pTex->m_pFile    = _pFile;
            pTex->m_size     = (int)_size;

            LoadTextureFromPNG(pTex);

            _pInfo->width      = (uint32)pTex->width;
            _pInfo->height     = (uint32)pTex->height;
            _pInfo->mipLevels  = 0;
            _pInfo->fileFormat = (uint32)pTex->TextureType;
            _pInfo->depth      = (pTex->TextureType != eTextureFormat_A8R8G8B8) ? 16u : 32u;

            SetPoolInfo(pTex, g_DefaultPool);
            return pTex;
        }
        else
        {
            Texture* pTex = new Texture(1, 1, 1);
            pTex->m_pSurface = NULL;
            pTex->m_pFile    = _pFile;
            pTex->m_size     = (int)_size;

            D3DXIMAGE_INFO info;
            if (D3DXGetImageInfoFromFileInMemory(_pFile, _size, &info) != D3D_OK)
            {
                return NULL;
            }

            pTex->width       = (int)info.Width;
            pTex->height      = (int)info.Height;
            pTex->TextureType = _format;

            _pInfo->width        = info.Width;
            _pInfo->height       = info.Height;
            _pInfo->depth        = info.Depth;
            _pInfo->mipLevels    = info.MipLevels;
            _pInfo->fileFormat   = (uint32)info.ImageFileFormat;
            _pInfo->resourceType = (uint32)info.ResourceType;
            _pInfo->format       = _format;

            SetPoolInfo(pTex, g_DefaultPool);
            return pTex;
        }
    }

    D3DFORMAT d3dFmt = _ConvertTextureFormat(_format, NULL);
    D3DXIMAGE_INFO info;
    IDirect3DTexture9* tex = NULL;
    HRESULT hr = D3D_OK;

    if (g_CompressTextures)
    {
        hr = D3DXCreateTextureFromFileInMemoryEx(
            GR_D3D_Device,
            _pFile,
            _size,
            D3DX_DEFAULT,
            D3DX_DEFAULT,
            D3DX_DEFAULT,
            0,
            D3DFMT_DXT5,
            g_DefaultPool,
            D3DX_FILTER_LINEAR,
            D3DX_DEFAULT,
            0,
            &info,
            NULL,
            &tex);
    }
    else
    {
        hr = D3DXCreateTextureFromFileInMemoryEx(
            GR_D3D_Device,
            _pFile,
            _size,
            D3DX_DEFAULT,
            D3DX_DEFAULT,
            D3DX_DEFAULT,
            0,
            d3dFmt,
            g_DefaultPool,
            D3DX_DEFAULT,
            D3DX_DEFAULT,
            0,
            &info,
            NULL,
            &tex);
    }

    if (FAILED(hr))
    {
        tex = NULL;
    }

    _pInfo->width        = info.Width;
    _pInfo->height       = info.Height;
    _pInfo->depth        = info.Depth;
    _pInfo->mipLevels    = info.MipLevels;
    _pInfo->fileFormat   = (uint32)info.ImageFileFormat;
    _pInfo->resourceType = (uint32)info.ResourceType;
    _pInfo->format       = _format;

    Texture* pTex = new Texture(tex, (int)info.Width, (int)info.Height, (int)info.MipLevels, _format);
    if (tex != NULL)
    {
        if (pTex->m_pSurface == NULL)
        {
            ((IDirect3DTexture9*)pTex->m_pPointer)->GetSurfaceLevel(0, (IDirect3DSurface9**)&pTex->m_pSurface);
        }
        SetPoolInfo(pTex, g_DefaultPool);
    }
    return pTex;
}
