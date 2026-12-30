// ============================================================================
// Mac_Runner/Mac/PVRTDecompression/PVRTTexture.cpp
// PowerVR texture twiddling, detwiddling, tiled copy, and PVR header creation.
// ============================================================================

#include <stdlib.h>
#include <string.h>

#include "PVRTTexture.h"

void PVRTTextureLoadTiled(
    unsigned char* const pDst,
    const unsigned int nWidthDst,
    const unsigned int nHeightDst,
    const unsigned char* const pSrc,
    const unsigned int nWidthSrc,
    const unsigned int nHeightSrc,
    const unsigned int nElementSize,
    const bool bTwiddled)
{
    const unsigned int nTotal = nWidthDst * nHeightDst;
    for (unsigned int i = 0; i < nTotal; ++i)
    {
        if (bTwiddled)
        {
            unsigned int nX = 0;
            unsigned int nY = 0;
            unsigned int nSrcIdx = 0;
            PVRTTextureDeTwiddle(nX, nY, i);
            PVRTTextureTwiddle(nSrcIdx, nX % nWidthSrc, nY % nHeightSrc);
            memcpy(pDst + i * nElementSize, pSrc + nSrcIdx * nElementSize, nElementSize);
        }
        else
        {
            unsigned int nX = (i % nWidthDst) % nWidthSrc;
            unsigned int nY = (i / nWidthDst) % nHeightSrc;
            memcpy(pDst + i * nElementSize, pSrc + (nY * nWidthSrc + nX) * nElementSize, nElementSize);
        }
    }
}

void PVRTTextureDeTwiddle(unsigned int& X, unsigned int& Y, const unsigned int Twiddled)
{
    X = 0;
    Y = 0;
    for (int i = 0; i < 16; ++i)
    {
        X |= (Twiddled & (1u << (2 * i + 1))) >> (i + 1);
        Y |= (Twiddled & (1u << (2 * i))) >> i;
    }
}

void PVRTTextureTwiddle(unsigned int& Twiddled, const unsigned int X, const unsigned int Y)
{
    Twiddled = 0;
    for (int i = 0; i < 16; ++i)
    {
        Twiddled |= ((X & (1u << i)) << (i + 1)) | ((Y & (1u << i)) << i);
    }
}

PVR_Texture_Header* PVRTTextureCreate(
    unsigned int u32Width,
    unsigned int u32Height,
    const unsigned int wMin,
    const unsigned int hMin,
    const unsigned int nBPP,
    const bool bMIPMap)
{
    size_t nSize = 0;
    if (bMIPMap)
    {
        unsigned int w = u32Width;
        unsigned int h = u32Height;
        for (;;)
        {
            unsigned int cw = (w > wMin) ? w : wMin;
            unsigned int ch = (h > hMin) ? h : hMin;
            nSize += (size_t)cw * (size_t)ch;
            unsigned int both = w | h;
            w >>= 1;
            h >>= 1;
            if ((both & 0xFFFFFFFEu) == 0)
            {
                break;
            }
        }
    }
    else
    {
        unsigned int cw = (u32Width > wMin) ? u32Width : wMin;
        unsigned int ch = (u32Height > hMin) ? u32Height : hMin;
        nSize = (size_t)cw * (size_t)ch;
    }

    size_t nDataSize = (nSize * (size_t)nBPP) >> 3;
    PVR_Texture_Header* pHeader = (PVR_Texture_Header*)malloc(nDataSize + sizeof(PVR_Texture_Header));
    if (pHeader == NULL)
    {
        return NULL;
    }

    pHeader->dwHeaderSize      = (unsigned int)sizeof(PVR_Texture_Header);
    pHeader->dwHeight          = u32Height;
    pHeader->dwWidth           = u32Width;
    pHeader->dwMipMapCount     = 0;
    pHeader->dwpfFlags         = 0;
    pHeader->dwTextureDataSize = (unsigned int)nDataSize;
    pHeader->dwBitCount        = nBPP;
    pHeader->dwRBitMask        = 0;
    pHeader->dwGBitMask        = 0;
    pHeader->dwBBitMask        = 0;
    pHeader->dwAlphaBitMask    = 0;
    pHeader->dwPVR             = 0;
    pHeader->dwNumSurfs        = 1;
    return pHeader;
}
