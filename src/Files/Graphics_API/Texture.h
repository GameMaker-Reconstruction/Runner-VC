#ifndef __TEXTURE_H__
#define __TEXTURE_H__

// ============================================================================
// Files/Graphics_API/Texture.h
// Defines texture format/flag enumerations and the 60-byte Texture resource
// descriptor shared across OpenGL and platform graphics layers.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#elif !defined(_WIN32)
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES 1
#endif
#include <GL/gl.h>
#else
typedef unsigned int GLuint;
#endif

// ============================================================================
// Texture Format & Flag Enumerations
// ============================================================================

enum eTextureFormat
{
    eTextureFormat_UnknownFormat = 0,
    eTextureFormat_DXT1          = 1,
    eTextureFormat_DXT2          = 2,
    eTextureFormat_DXT3          = 3,
    eTextureFormat_DXT4          = 4,
    eTextureFormat_DXT5          = 5,
    eTextureFormat_A8R8G8B8      = 6,
    eTextureFormat_Depth         = 7,
    eTextureFormat_DepthStencil  = 8,
    eTextureFormat_Float16       = 9,
    eTextureFormat_Float32       = 10,
    eTextureFormat_A4R4G4B4      = 11,
    eTextureFormat_R8            = 12,
    eTextureFormat_R8G8          = 13,
};

enum eTextureFlags
{
    eTextureFlags_NoFlags            = 0,
    eTextureFlags_Dirty              = 1,
    eTextureFlags_RenderTarget       = 2,
    eTextureFlags_DepthBuffer        = 4,
    eTextureFlags_RenderTargetLinear = 8,
    eTextureFlags_Hack               = 16,
    eTextureFlags_GenerateMips       = 32,
    eTextureFlags_ScreenTex          = 64,
};

enum eInternalTextureFlagBits
{
    eInternalTextureFlagBits_Dirty        = 0,
    eInternalTextureFlagBits_NoScaling    = 1,
    eInternalTextureFlagBits_NPOT         = 2,
    eInternalTextureFlagBits_RenderTarget = 3,
    eInternalTextureFlagBits_GenerateMips = 4,
    eInternalTextureFlagBits_HasMips      = 5,
    eInternalTextureFlagBits_SupportsMips = 6,
    eInternalTextureFlagBits_Plat         = 16,
    eInternalTextureFlagBits_ScreenTex    = 64,
};

enum eInternalTextureFlags
{
    eInternalTextureFlags_NoFlags      = 0,
    eInternalTextureFlags_Dirty        = 1,
    eInternalTextureFlags_NoScaling    = 2,
    eInternalTextureFlags_NPOT         = 4,
    eInternalTextureFlags_RenderTarget = 8,
    eInternalTextureFlags_GenerateMips = 16,
    eInternalTextureFlags_HasMips      = 32,
    eInternalTextureFlags_SupportsMips = 64,
};

// ============================================================================
// Texture Descriptor Class (sizeof == 60)
// ============================================================================

class Texture
{
public:
    eTextureFormat TextureType;
    int            width;
    int            height;
    int            numMips;
    int            m_Flags;
    union
    {
        void*        m_pPointer;
        unsigned int m_pTextureID;
    };
    union
    {
        void*        m_pSurface;
        unsigned int m_pSurfaceID;
    };
    union
    {
        void*        m_pDepth;
        unsigned int m_pDepthID;
    };
    unsigned int   m_pStencilID;
    void*          m_pBasePointer;
    void*          m_pAlignedBuffer;
    void*          m_pFile;
    int            m_size;
    Texture*       m_pNext;
    GLuint         frameBufferObject;

    static Texture* ms_pFirst;

    Texture()
    {
        Reset();
        m_pNext   = ms_pFirst;
        ms_pFirst = this;
    }

    Texture(int _w, int _h, int _mips)
    {
        Reset();
        width     = _w;
        height    = _h;
        numMips   = _mips;
        m_pNext   = ms_pFirst;
        ms_pFirst = this;
    }

    ~Texture()
    {
        Texture* pCurr = ms_pFirst;
        Texture* pPrev = NULL;
        while (pCurr != NULL)
        {
            if (pCurr == this)
            {
                if (pPrev != NULL)
                    pPrev->m_pNext = pCurr->m_pNext;
                else
                    ms_pFirst = pCurr->m_pNext;
                break;
            }
            pPrev = pCurr;
            pCurr = pCurr->m_pNext;
        }
    }

    Texture(void* _pTex, int _w, int _h, int _mips, eTextureFormat _format)
    {
        Reset();
        m_pPointer  = _pTex;
        width       = _w;
        height      = _h;
        numMips     = _mips;
        TextureType = _format;
        m_pNext     = ms_pFirst;
        ms_pFirst   = this;
    }

    eTextureFormat GetType() const
    {
        return TextureType;
    }

    void SetType(eTextureFormat _type)
    {
        TextureType = _type;
    }

    void Reset()
    {
        m_pAlignedBuffer  = NULL;
        m_pBasePointer    = NULL;
        m_size            = 0;
        m_pFile           = NULL;
        height            = 0;
        width             = 0;
        m_Flags           = 0;
        numMips           = 0;
        m_pSurfaceID      = 0;
        m_pTextureID      = 0;
        m_pDepthID        = 0;
        m_pStencilID      = 0;
        TextureType       = eTextureFormat_UnknownFormat;
        frameBufferObject = 0;
    }

    void SetWidth(int _w)
    {
        width = _w;
    }

    int GetWidth() const
    {
        return width;
    }

    void SetHeight(int _h)
    {
        height = _h;
    }

    int GetHeight() const
    {
        return height;
    }

    void SetMips(int _mips)
    {
        numMips = _mips;
    }

    int GetMips() const
    {
        return numMips;
    }

    int GetBPP() const
    {
        switch (TextureType)
        {
            case eTextureFormat_A8R8G8B8:
            case eTextureFormat_Depth:
            case eTextureFormat_DepthStencil:
            case eTextureFormat_Float32:
                return 4;
            case eTextureFormat_Float16:
            case eTextureFormat_A4R4G4B4:
            case eTextureFormat_R8G8:
                return 2;
            case eTextureFormat_R8:
            default:
                return 1;
        }
    }

    unsigned char* GetAlignedBuffer(int* _pPitch) const
    {
        if (_pPitch != NULL)
        {
            *_pPitch = width * GetBPP();
        }
        return (unsigned char*)m_pAlignedBuffer;
    }
};

#endif // __TEXTURE_H__
