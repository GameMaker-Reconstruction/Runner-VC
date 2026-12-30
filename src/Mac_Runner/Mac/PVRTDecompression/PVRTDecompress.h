#ifndef __PVRTDECOMPRESS_H__
#define __PVRTDECOMPRESS_H__

// ============================================================================
// Mac_Runner/Mac/PVRTDecompression/PVRTDecompress.h
// Software PVRTC (2bpp/4bpp) and ETC1 texture decompression utilities.
// ============================================================================

extern unsigned int ETC_FLIP;
extern unsigned int ETC_DIFF;

void PVRTDecompressPVRTC(
    const void* pCompressedData,
    const int Do2bitMode,
    const int XDim,
    const int YDim,
    unsigned char* pResultImage);

int PVRTDecompressETC(
    const void* const pSrcData,
    const unsigned int& x,
    const unsigned int& y,
    void* pDestData,
    const int& nMode);

int ETCTextureDecompress(
    const void* const pSrcData,
    const int& x,
    const int& y,
    const void* pDestData,
    const int& nMode);

unsigned long modifyPixel(
    int red,
    int green,
    int blue,
    int x,
    int y,
    unsigned long modBlock,
    int modTable);

bool util_number_is_power_2(unsigned int input);

#endif // __PVRTDECOMPRESS_H__
