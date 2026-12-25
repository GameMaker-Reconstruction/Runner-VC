// ============================================================================
// Files/Graphics_API/Win32/Graphics_FunctionsM.cpp
// Win32 Direct3D 9 viewport configuration, back-buffer and surface readback
// (GrabScreenRect, Surface_GrabRect, Texture_GrabRect), surface pixel upload
// (Surface_SetRect), and surface-to-surface StretchRect blitting (SurfaceCopy).
// ============================================================================

#include <string.h>

#include "Files/Graphics_API/D3D.h"
#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Graphics/Graphics_Surface.h"
#include "Files/Graphics/Graphics_Texture.h"
#include "Files/Graphics_API/Texture.h"
#include "Files/Graphics_API/Graphics.h"

// ============================================================================
// Viewport Configuration
// ============================================================================

void Graphics::SetViewPort(int _x, int _y, int _w, int _h)
{
    if (GR_D3D_Device != NULL)
    {
        D3DVIEWPORT9 vp;
        vp.X      = (DWORD)_x;
        vp.Y      = (DWORD)_y;
        vp.Width  = (DWORD)_w;
        vp.Height = (DWORD)_h;
        vp.MinZ   = 0.0f;
        vp.MaxZ   = 1.0f;
        GR_D3D_Device->SetViewport(&vp);
    }
}

// ============================================================================
// Screen & Surface Readback / Upload / Blit
// ============================================================================

unsigned char* Graphics::GrabScreenRect(
    int _RegionWidth,
    int _RegionHeight,
    int x,
    int y,
    int* _w,
    int* _h)
{
    int w = *_w;
    int h = *_h;

    Graphics::Flush();

    if (x < 0)
    {
        x = 0;
    }
    if (y < 0)
    {
        y = 0;
    }

    if ((x + w) > _RegionWidth)
    {
        w = _RegionWidth - x;
    }
    if ((y + h) > _RegionHeight)
    {
        h = _RegionHeight - y;
    }

    if ((w <= 0) || (h <= 0))
    {
        return NULL;
    }

    D3DDISPLAYMODE d3ddm;
    if (FAILED(GR_D3D_Device->GetDisplayMode(0, &d3ddm)))
    {
        return NULL;
    }

    IDirect3DSurface9* surf = NULL;
    IDirect3DSurface9* back = NULL;

    int id      = currenttargets[0];
    int targetW = 0;
    int targetH = 0;

    if (id < 0)
    {
        GR_D3D_Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back);
        targetW = g_DeviceWidth;
        targetH = g_DeviceHeight;
    }
    else
    {
        RSurface* pSurf = GR_Surface_Get(id);
        Texture* pTexture = (Texture*)GR_Texture_Get_Surface(pSurf->tex);
        if (pTexture == NULL)
        {
            return NULL;
        }
        if (g_CreateTexturesOnDemand)
        {
            SetupD3DTextureIfInvalid(pTexture);
        }
        back    = (IDirect3DSurface9*)pTexture->m_pSurface;
        targetW = pTexture->GetWidth();
        targetH = pTexture->GetHeight();
    }

    if ((x + w) > targetW)
    {
        w = targetW - x;
    }
    if ((y + h) > targetH)
    {
        h = targetH - y;
    }

    *_w = w;
    *_h = h;

    GR_D3D_Device->CreateRenderTarget(
        (UINT)((w + 7) & ~7),
        (UINT)((h + 7) & ~7),
        D3DFMT_A8R8G8B8,
        D3DMULTISAMPLE_NONE,
        0,
        TRUE,
        &surf,
        NULL);

    RECT ds;
    ds.left   = x;
    ds.top    = y;
    ds.right  = x + w;
    ds.bottom = y + h;

    RECT pos;
    pos.left   = 0;
    pos.top    = 0;
    pos.right  = w;
    pos.bottom = h;

    if (GR_D3D_Device->StretchRect(back, &ds, surf, &pos, D3DTEXF_LINEAR) != D3D_OK)
    {
        if ((id < 0) && (back != NULL))
        {
            back->Release();
        }
        if (surf != NULL)
        {
            surf->Release();
        }
        return NULL;
    }

    if ((id < 0) && (back != NULL))
    {
        back->Release();
    }
    back = NULL;

    unsigned char* pBuffer = (unsigned char*)MemoryManager::Alloc(
        (size_t)(4 * w * h),
        __FILE__,
        __LINE__,
        true);

    D3DLOCKED_RECT r;
    if (FAILED(surf->LockRect(&r, NULL, D3DLOCK_READONLY)))
    {
        MemoryManager::Free(pBuffer);
        surf->Release();
        return NULL;
    }

    size_t         rowBytes = (size_t)(4 * w);
    unsigned char* pDst     = pBuffer;
    for (int row = 0; row < h; ++row)
    {
        memcpy(pDst, (const unsigned char*)r.pBits + row * r.Pitch, rowBytes);
        pDst += rowBytes;
    }

    surf->UnlockRect();
    surf->Release();
    return pBuffer;
}

unsigned char* Graphics::Surface_GrabRect(void* _pTexture, int x, int y, int w, int h)
{
    Graphics::Flush();

    if (x < 0)
    {
        x = 0;
    }
    if (y < 0)
    {
        y = 0;
    }

    if ((w <= 0) || (h <= 0))
    {
        return NULL;
    }

    D3DDISPLAYMODE d3ddm;
    if (FAILED(GR_D3D_Device->GetDisplayMode(0, &d3ddm)))
    {
        return NULL;
    }

    Texture* pTex = (Texture*)_pTexture;
    if (g_CreateTexturesOnDemand)
    {
        SetupD3DTextureIfInvalid(pTex);
    }

    int regionWidth  = w;
    int regionHeight = h;

    if ((x + w) > pTex->GetWidth())
    {
        regionWidth = pTex->GetWidth() - x;
    }
    if ((y + h) > pTex->GetHeight())
    {
        regionHeight = pTex->GetHeight() - y;
    }

    if ((regionWidth <= 0) || (regionHeight <= 0))
    {
        return NULL;
    }

    RECT ds;
    ds.left   = x;
    ds.top    = y;
    ds.right  = x + regionWidth;
    ds.bottom = y + regionHeight;

    RECT pos;
    pos.left   = 0;
    pos.top    = 0;
    pos.right  = regionWidth;
    pos.bottom = regionHeight;

    unsigned char* pBuffer = (unsigned char*)MemoryManager::Alloc(
        (size_t)(4 * w * h),
        __FILE__,
        __LINE__,
        true);
    memset(pBuffer, 0, (size_t)(4 * w * h));

    if ((pTex->m_Flags & 0x20000) != 0)
    {
        D3DLOCKED_RECT     rectLocked;
        IDirect3DTexture9* pD3DTex = (IDirect3DTexture9*)pTex->m_pPointer;
        if (FAILED(pD3DTex->LockRect(0, &rectLocked, &ds, 0)))
        {
            MemoryManager::Free(pBuffer);
            return NULL;
        }

        const unsigned char* pSrc     = (const unsigned char*)rectLocked.pBits;
        unsigned char*       pDst     = pBuffer;
        size_t               copyBytes = (size_t)(4 * regionWidth);
        size_t               dstPitch  = (size_t)(4 * w);

        for (int row = 0; row < regionHeight; ++row)
        {
            memcpy(pDst, pSrc, copyBytes);
            pSrc += rectLocked.Pitch;
            pDst += dstPitch;
        }

        pD3DTex->UnlockRect(0);
        return pBuffer;
    }

    IDirect3DSurface9* surf = NULL;
    GR_D3D_Device->CreateRenderTarget(
        (UINT)w,
        (UINT)h,
        D3DFMT_A8R8G8B8,
        D3DMULTISAMPLE_NONE,
        0,
        TRUE,
        &surf,
        NULL);

    if (GR_D3D_Device->StretchRect(
            (IDirect3DSurface9*)pTex->m_pSurface,
            &ds,
            surf,
            &pos,
            D3DTEXF_LINEAR) != D3D_OK)
    {
        if (surf != NULL)
        {
            surf->Release();
        }
        MemoryManager::Free(pBuffer);
        return NULL;
    }

    D3DLOCKED_RECT r;
    if (FAILED(surf->LockRect(&r, NULL, D3DLOCK_READONLY)))
    {
        MemoryManager::Free(pBuffer);
        surf->Release();
        return NULL;
    }

    size_t         rowBytes = (size_t)(4 * w);
    unsigned char* pDst     = pBuffer;
    for (int row = 0; row < h; ++row)
    {
        memcpy(pDst, (const unsigned char*)r.pBits + row * r.Pitch, rowBytes);
        pDst += rowBytes;
    }

    surf->UnlockRect();
    surf->Release();
    return pBuffer;
}

void Graphics::Surface_SetRect(void* _pBuffer, void* _pTexture, int x, int y, int w, int h)
{
    Graphics::Flush();

    if (x < 0)
    {
        x = 0;
    }
    if (y < 0)
    {
        y = 0;
    }

    if ((w <= 0) || (h <= 0))
    {
        return;
    }

    D3DDISPLAYMODE d3ddm;
    if (FAILED(GR_D3D_Device->GetDisplayMode(0, &d3ddm)))
    {
        return;
    }

    Texture* pTex = (Texture*)_pTexture;
    if (g_CreateTexturesOnDemand)
    {
        SetupD3DTextureIfInvalid(pTex);
    }

    int copyW = w;
    int copyH = h;

    if ((x + w) > pTex->GetWidth())
    {
        copyW = pTex->GetWidth() - x;
    }
    if ((y + h) > pTex->GetHeight())
    {
        copyH = pTex->GetHeight() - y;
    }

    if ((copyW <= 0) || (copyH <= 0))
    {
        return;
    }

    RECT ds;
    ds.left   = x;
    ds.top    = y;
    ds.right  = x + copyW;
    ds.bottom = y + copyH;

    RECT pos;
    pos.left   = 0;
    pos.top    = 0;
    pos.right  = copyW;
    pos.bottom = copyH;

    if ((pTex->m_Flags & 0x20000) != 0)
    {
        D3DLOCKED_RECT     rectLocked;
        IDirect3DTexture9* pD3DTex = (IDirect3DTexture9*)pTex->m_pPointer;
        if (SUCCEEDED(pD3DTex->LockRect(0, &rectLocked, &ds, 0)))
        {
            unsigned char*       pDst      = (unsigned char*)rectLocked.pBits;
            const unsigned char* pSrc      = (const unsigned char*)_pBuffer;
            size_t               stride    = (size_t)(4 * w);
            size_t               copyBytes = (size_t)(4 * copyW);

            for (int row = 0; row < copyH; ++row)
            {
                memcpy(pDst, pSrc, copyBytes);
                pDst += rectLocked.Pitch;
                pSrc += stride;
            }

            pD3DTex->UnlockRect(0);
        }
        return;
    }

    IDirect3DSurface9* surf = NULL;
    if (GR_D3D_Device->CreateRenderTarget(
            (UINT)w,
            (UINT)h,
            D3DFMT_A8R8G8B8,
            D3DMULTISAMPLE_NONE,
            0,
            TRUE,
            &surf,
            NULL) == D3D_OK)
    {
        D3DLOCKED_RECT r;
        if (SUCCEEDED(surf->LockRect(&r, NULL, 0)))
        {
            const unsigned char* pSrc     = (const unsigned char*)_pBuffer;
            size_t               rowBytes = (size_t)(4 * w);
            for (int row = 0; row < h; ++row)
            {
                memcpy((unsigned char*)r.pBits + row * r.Pitch, pSrc, rowBytes);
                pSrc += rowBytes;
            }

            surf->UnlockRect();

            if (GR_D3D_Device->StretchRect(
                    surf,
                    &pos,
                    (IDirect3DSurface9*)pTex->m_pSurface,
                    &ds,
                    D3DTEXF_LINEAR) == D3D_OK)
            {
                pTex->m_Flags |= eTextureFlags_Dirty;
            }
        }

        surf->Release();
    }
}

void Graphics::SurfaceCopy(void* _pDest, int _dx, int _dy, void* _pSrc, int _x, int _y, int _w, int _h)
{
    Texture* pDest = (Texture*)_pDest;
    Texture* pSrc  = (Texture*)_pSrc;

    if (g_CreateTexturesOnDemand)
    {
        SetupD3DTextureIfInvalid(pSrc);
        SetupD3DTextureIfInvalid(pDest);
    }

    Graphics::Flush();

    if (_x < 0)
    {
        _w  += _x;
        _dx -= _x;
        _x   = 0;
    }
    if (_y < 0)
    {
        _h  += _y;
        _dy -= _y;
        _y   = 0;
    }
    if (_dx < 0)
    {
        _w += _dx;
        _x -= _dx;
        _dx = 0;
    }
    if (_dy < 0)
    {
        _h += _dy;
        _y -= _dy;
        _dy = 0;
    }

    if ((_dx + _w) > pDest->GetWidth())
    {
        _w = pDest->GetWidth() - _dx;
    }
    if ((_dy + _h) > pDest->GetHeight())
    {
        _h = pDest->GetHeight() - _dy;
    }
    if ((_x + _w) > pSrc->GetWidth())
    {
        _w = pSrc->GetWidth() - _x;
    }
    if ((_y + _h) > pSrc->GetHeight())
    {
        _h = pSrc->GetHeight() - _y;
    }

    if ((_w > 0) && (_h > 0))
    {
        RECT src;
        src.left   = _x;
        src.top    = _y;
        src.right  = _x + _w;
        src.bottom = _y + _h;

        RECT dest;
        dest.left   = _dx;
        dest.top    = _dy;
        dest.right  = _dx + _w;
        dest.bottom = _dy + _h;

        GR_D3D_Device->StretchRect(
            (IDirect3DSurface9*)pSrc->m_pSurface,
            &src,
            (IDirect3DSurface9*)pDest->m_pSurface,
            &dest,
            D3DTEXF_LINEAR);

        pDest->m_Flags |= eTextureFlags_Dirty;
    }
}

unsigned char* Graphics::Texture_GrabRect(void* _pTexture, int x, int y, int w, int h)
{
    return Graphics::Surface_GrabRect(_pTexture, x, y, w, h);
}
