#ifndef __PVRTTEXTURE_H__
#define __PVRTTEXTURE_H__

// ============================================================================
// Mac_Runner/Mac/PVRTDecompression/PVRTTexture.h
// PowerVR texture header descriptor and tiling/twiddling utilities.
// ============================================================================

#include <stddef.h>

#define PVRTEX_IDENTIFIER 0x21525650u

struct PVR_Texture_Header
{
    unsigned int dwHeaderSize;
    unsigned int dwHeight;
    unsigned int dwWidth;
    unsigned int dwMipMapCount;
    unsigned int dwpfFlags;
    unsigned int dwTextureDataSize;
    unsigned int dwBitCount;
    unsigned int dwRBitMask;
    unsigned int dwGBitMask;
    unsigned int dwBBitMask;
    unsigned int dwAlphaBitMask;
    unsigned int dwPVR;
    unsigned int dwNumSurfs;
};

void PVRTTextureLoadTiled(
    unsigned char* const pDst,
    const unsigned int nWidthDst,
    const unsigned int nHeightDst,
    const unsigned char* const pSrc,
    const unsigned int nWidthSrc,
    const unsigned int nHeightSrc,
    const unsigned int nElementSize,
    const bool bTwiddled);

void PVRTTextureDeTwiddle(unsigned int& X, unsigned int& Y, const unsigned int Twiddled);

void PVRTTextureTwiddle(unsigned int& Twiddled, const unsigned int X, const unsigned int Y);

PVR_Texture_Header* PVRTTextureCreate(
    unsigned int u32Width,
    unsigned int u32Height,
    const unsigned int wMin,
    const unsigned int hMin,
    const unsigned int nBPP,
    const bool bMIPMap);

#endif // __PVRTTEXTURE_H__
