// ============================================================================
// Mac_Runner/Mac/PVRTDecompression/PVRTDecompress.cpp
// Software PVRTC (2bpp and 4bpp) and ETC1 texture decompressors.
// ============================================================================

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "PVRTDecompress.h"

// ============================================================================
// PVRTC Decompression Constants & Helpers
// ============================================================================

static const int PT_INDEX = 2;

struct AMTC_BLOCK_STRUCT
{
    unsigned int PackedData[2];
};

static inline int WrapWordIndex(int numWords, int word)
{
    return (word + numWords) & (numWords - 1);
}

static unsigned int TwiddleUV(
    unsigned int YSize,
    unsigned int XSize,
    unsigned int YPos,
    unsigned int XPos)
{
    unsigned int MinDimension;
    unsigned int MaxValue;

    if (YSize < XSize)
    {
        MinDimension = YSize;
        MaxValue = XPos;
    }
    else
    {
        MinDimension = XSize;
        MaxValue = YPos;
    }

    unsigned int Twiddled = 0;
    unsigned int SrcBitPos = 1;
    unsigned int DstBitPos = 1;
    unsigned int ShiftCount = 0;

    while (SrcBitPos < MinDimension)
    {
        if ((YPos & SrcBitPos) != 0)
        {
            Twiddled |= DstBitPos;
        }
        if ((XPos & SrcBitPos) != 0)
        {
            Twiddled |= (DstBitPos << 1);
        }

        SrcBitPos <<= 1;
        DstBitPos <<= 2;
        ++ShiftCount;
    }

    MaxValue >>= ShiftCount;
    Twiddled |= (MaxValue << (2 * ShiftCount));
    return Twiddled;
}

static void Unpack5554Colour(const AMTC_BLOCK_STRUCT* pBlock, int ABColours[2][4])
{
    unsigned int RawBits[2];
    RawBits[0] = pBlock->PackedData[1] & 0xFFFEu;
    RawBits[1] = pBlock->PackedData[1] >> 16;

    for (int i = 0; i < 2; ++i)
    {
        if ((RawBits[i] & (1u << 15)) != 0)
        {
            ABColours[i][0] = (int)((RawBits[i] >> 10) & 0x1Fu);
            ABColours[i][1] = (int)((RawBits[i] >> 5) & 0x1Fu);
            ABColours[i][2] = (int)(RawBits[i] & 0x1Fu);
            if (i == 0)
            {
                ABColours[0][2] |= (ABColours[0][2] >> 4);
            }
            ABColours[i][3] = 0x0F;
        }
        else
        {
            ABColours[i][0] = (int)((RawBits[i] >> (8 - 1)) & 0x1Eu);
            ABColours[i][1] = (int)((RawBits[i] >> (4 - 1)) & 0x1Eu);

            ABColours[i][0] |= (ABColours[i][0] >> 4);
            ABColours[i][1] |= (ABColours[i][1] >> 4);

            ABColours[i][2] = (int)((RawBits[i] & 0x0Fu) << 1);
            if (i == 0)
            {
                ABColours[0][2] |= (ABColours[0][2] >> 3);
            }
            else
            {
                ABColours[0][2] |= (ABColours[0][2] >> 4);
            }

            ABColours[i][3] = (int)((RawBits[i] >> 11) & 0x0Eu);
        }
    }
}

static void UnpackModulations(
    const AMTC_BLOCK_STRUCT* pBlock,
    const int Do2bitMode,
    int ModulationVals[8][16],
    int ModulationModes[8][16],
    int StartX,
    int StartY)
{
    int BlockModMode = (int)(pBlock->PackedData[1] & 1u);
    unsigned int ModulationBits = pBlock->PackedData[0];

    if (Do2bitMode && BlockModMode)
    {
        for (int y = 0; y < 4; ++y)
        {
            for (int x = 0; x < 8; ++x)
            {
                ModulationModes[y + StartY][x + StartX] = BlockModMode;
                if (((x ^ y) & 1) == 0)
                {
                    ModulationVals[y + StartY][x + StartX] = (int)(ModulationBits & 3u);
                    ModulationBits >>= 2;
                }
            }
        }
    }
    else if (Do2bitMode)
    {
        for (int y = 0; y < 4; ++y)
        {
            for (int x = 0; x < 8; ++x)
            {
                ModulationModes[y + StartY][x + StartX] = BlockModMode;
                if ((ModulationBits & 1u) != 0)
                {
                    ModulationVals[y + StartY][x + StartX] = 3;
                }
                else
                {
                    ModulationVals[y + StartY][x + StartX] = 0;
                }
                ModulationBits >>= 1;
            }
        }
    }
    else
    {
        for (int y = 0; y < 4; ++y)
        {
            for (int x = 0; x < 4; ++x)
            {
                ModulationModes[y + StartY][x + StartX] = BlockModMode;
                ModulationVals[y + StartY][x + StartX] = (int)(ModulationBits & 3u);
                ModulationBits >>= 2;
            }
        }
    }
}

static void InterpolateColours(
    const int ColourP[4],
    const int ColourQ[4],
    const int ColourR[4],
    const int ColourS[4],
    const int Do2bitMode,
    const int x,
    const int y,
    int Result[4])
{
    int XBlockSize = Do2bitMode ? 8 : 4;
    int u = Do2bitMode ? ((x + 4) & 7) : ((x + 2) & 3);
    int v = (y + 2) & 3;

    for (int i = 0; i < 4; ++i)
    {
        int P = ColourP[i] * XBlockSize + u * (ColourQ[i] - ColourP[i]);
        int R = ColourR[i] * XBlockSize + u * (ColourS[i] - ColourR[i]);
        Result[i] = P * 4 + v * (R - P);
    }

    if (Do2bitMode)
    {
        Result[0] >>= 2;
        Result[1] >>= 2;
        Result[2] >>= 2;
        Result[3] >>= 1;
    }
    else
    {
        Result[0] >>= 1;
        Result[1] >>= 1;
        Result[2] >>= 1;
    }

    Result[0] += Result[0] >> 5;
    Result[1] += Result[1] >> 5;
    Result[2] += Result[2] >> 5;
    Result[3] += Result[3] >> 4;
}

static void GetModulationValue(
    int x,
    int y,
    const int Do2bitMode,
    const int ModulationVals[8][16],
    const int ModulationModes[8][16],
    int* Mod,
    int* DoPT)
{
    static const int RepVals0[4] = { 0, 3, 5, 8 };
    static const int RepVals1[4] = { 0, 4, 4, 8 };

    int yIdx = ((y + 2) & 3) + 2;
    int xIdx = Do2bitMode ? (((x + 4) & 7) + 4) : (((x + 2) & 3) + 2);

    *DoPT = 0;

    if (ModulationModes[yIdx][xIdx] == 0)
    {
        *Mod = RepVals0[ModulationVals[yIdx][xIdx]];
    }
    else if (Do2bitMode == 0)
    {
        *DoPT = (ModulationVals[yIdx][xIdx] == PT_INDEX) ? 1 : 0;
        *Mod = RepVals1[ModulationVals[yIdx][xIdx]];
    }
    else
    {
        if (((x ^ y) & 1) == 0)
        {
            *Mod = RepVals0[ModulationVals[yIdx][xIdx]];
        }
        else if (ModulationModes[yIdx][xIdx] == 1)
        {
            *Mod = (RepVals0[ModulationVals[yIdx - 1][xIdx]] +
                    RepVals0[ModulationVals[yIdx + 1][xIdx]] +
                    RepVals0[ModulationVals[yIdx][xIdx - 1]] +
                    RepVals0[ModulationVals[yIdx][xIdx + 1]] + 2) / 4;
        }
        else if (ModulationModes[yIdx][xIdx] == 2)
        {
            *Mod = (RepVals0[ModulationVals[yIdx][xIdx - 1]] +
                    RepVals0[ModulationVals[yIdx][xIdx + 1]] + 1) / 2;
        }
        else
        {
            *Mod = (RepVals0[ModulationVals[yIdx - 1][xIdx]] +
                    RepVals0[ModulationVals[yIdx + 1][xIdx]] + 1) / 2;
        }
    }
}

void PVRTDecompressPVRTC(
    const void* pCompressedData,
    const int Do2bitMode,
    const int XDim,
    const int YDim,
    unsigned char* pResultImage)
{
    const AMTC_BLOCK_STRUCT* pBlocks = (const AMTC_BLOCK_STRUCT*)pCompressedData;
    const int XBlockSize = Do2bitMode ? 8 : 4;
    const int YBlockSize = 4;

    const int BlkXDim = (XDim / XBlockSize > 2) ? (XDim / XBlockSize) : 2;
    const int BlkYDim = (YDim / YBlockSize > 2) ? (YDim / YBlockSize) : 2;

    const AMTC_BLOCK_STRUCT* pPrevious[2][2] = { { NULL, NULL }, { NULL, NULL } };

    int ModulationVals[8][16];
    int ModulationModes[8][16];
    int Colours5554[2][2][2][4];

    for (int y = 0; y < YDim; ++y)
    {
        int BlkY = ((y - YBlockSize / 2) & (YDim - 1)) / YBlockSize;
        int BlkY1 = WrapWordIndex(BlkYDim, BlkY + 1);

        for (int x = 0; x < XDim; ++x)
        {
            int BlkX = ((x - XBlockSize / 2) & (XDim - 1)) / XBlockSize;
            int BlkX1 = WrapWordIndex(BlkXDim, BlkX + 1);

            const AMTC_BLOCK_STRUCT* pCurrent[2][2];
            pCurrent[0][0] = &pBlocks[TwiddleUV((unsigned int)BlkYDim, (unsigned int)BlkXDim, (unsigned int)BlkY, (unsigned int)BlkX)];
            pCurrent[0][1] = &pBlocks[TwiddleUV((unsigned int)BlkYDim, (unsigned int)BlkXDim, (unsigned int)BlkY, (unsigned int)BlkX1)];
            pCurrent[1][0] = &pBlocks[TwiddleUV((unsigned int)BlkYDim, (unsigned int)BlkXDim, (unsigned int)BlkY1, (unsigned int)BlkX)];
            pCurrent[1][1] = &pBlocks[TwiddleUV((unsigned int)BlkYDim, (unsigned int)BlkXDim, (unsigned int)BlkY1, (unsigned int)BlkX1)];

            if (memcmp(pPrevious, pCurrent, sizeof(pCurrent)) != 0)
            {
                int StartY = 0;
                for (int r = 0; r < 2; ++r)
                {
                    int StartX = 0;
                    for (int c = 0; c < 2; ++c)
                    {
                        Unpack5554Colour(pCurrent[r][c], Colours5554[r][c]);
                        UnpackModulations(pCurrent[r][c], Do2bitMode, ModulationVals, ModulationModes, StartX, StartY);
                        StartX += XBlockSize;
                    }
                    StartY += YBlockSize;
                }
                memcpy(pPrevious, pCurrent, sizeof(pCurrent));
            }

            int ASig[4];
            int BSig[4];
            InterpolateColours(
                Colours5554[0][0][0], Colours5554[0][1][0],
                Colours5554[1][0][0], Colours5554[1][1][0],
                Do2bitMode, x, y, ASig);
            InterpolateColours(
                Colours5554[0][0][1], Colours5554[0][1][1],
                Colours5554[1][0][1], Colours5554[1][1][1],
                Do2bitMode, x, y, BSig);

            int Mod = 0;
            int DoPT = 0;
            GetModulationValue(x, y, Do2bitMode, ModulationVals, ModulationModes, &Mod, &DoPT);

            int idx = (x + y * XDim) * 4;
            pResultImage[idx + 0] = (unsigned char)((ASig[0] * 8 + Mod * (BSig[0] - ASig[0])) >> 3);
            pResultImage[idx + 1] = (unsigned char)((ASig[1] * 8 + Mod * (BSig[1] - ASig[1])) >> 3);
            pResultImage[idx + 2] = (unsigned char)((ASig[2] * 8 + Mod * (BSig[2] - ASig[2])) >> 3);
            pResultImage[idx + 3] = DoPT ? 0 : (unsigned char)((ASig[3] * 8 + Mod * (BSig[3] - ASig[3])) >> 3);
        }
    }
}

// ============================================================================
// ETC1 Decompression Constants & Functions
// ============================================================================

unsigned int ETC_FLIP = 0x01000000u;
unsigned int ETC_DIFF = 0x02000000u;

static const int mod[8][4] = {
    { 2,   8,  -2,   -8 },
    { 5,  17,  -5,  -17 },
    { 9,  29,  -9,  -29 },
    { 13, 42, -13,  -42 },
    { 18, 60, -18,  -60 },
    { 24, 80, -24,  -80 },
    { 33, 106, -33, -106 },
    { 47, 183, -47, -183 }
};

bool util_number_is_power_2(unsigned int input)
{
    if (input == 0)
    {
        return false;
    }
    unsigned int minus1 = input - 1;
    return ((input | minus1) == (input ^ minus1));
}

static inline int ClampByte(int val)
{
    if (val < 0)
    {
        return 0;
    }
    if (val > 255)
    {
        return 255;
    }
    return val;
}

unsigned long modifyPixel(
    int red,
    int green,
    int blue,
    int x,
    int y,
    unsigned long modBlock,
    int modTable)
{
    int index = x * 4 + y;
    unsigned long pixelMod;
    if (index < 8)
    {
        pixelMod = ((modBlock >> (index + 24)) & 0x1ul) + (((modBlock >> (index + 8)) & 0x1ul) << 1);
    }
    else
    {
        pixelMod = ((modBlock >> (index + 8)) & 0x1ul) + (((modBlock >> (index - 8)) & 0x1ul) << 1);
    }

    int delta = mod[modTable][pixelMod];
    int r = ClampByte(red + delta);
    int g = ClampByte(green + delta);
    int b = ClampByte(blue + delta);

    return (unsigned long)(((unsigned int)(r << 16) + (unsigned int)(g << 8) + (unsigned int)b) | 0xFF000000u);
}

int ETCTextureDecompress(
    const void* const pSrcData,
    const int& x,
    const int& y,
    const void* pDestData,
    const int& nMode)
{
    (void)nMode;

    uint32_t* output = (uint32_t*)pDestData;
    const uint32_t* input = (const uint32_t*)pSrcData;

    for (int i = 0; i < y; i += 4)
    {
        for (int j = 0; j < x; j += 4)
        {
            uint32_t blockTop = input[0];
            uint32_t blockBot = input[1];
            input += 2;

            unsigned char red1, green1, blue1;
            unsigned char red2, green2, blue2;

            if ((blockTop & ETC_DIFF) != 0)
            {
                red1   = (unsigned char)(blockTop & 0xF8u);
                green1 = (unsigned char)((blockTop >> 8) & 0xF8u);
                blue1  = (unsigned char)((blockTop >> 16) & 0xF8u);

                int dr = (int)((int32_t)(blockTop << 29) >> 29);
                int dg = (int)((int32_t)(blockTop << 21) >> 29);
                int db = (int)((int32_t)(blockTop << 13) >> 29);

                unsigned char r2 = (unsigned char)((red1 >> 3) + dr);
                unsigned char g2 = (unsigned char)((green1 >> 3) + dg);
                unsigned char b2 = (unsigned char)((blue1 >> 3) + db);

                red1   = (unsigned char)(red1 | (red1 >> 5));
                green1 = (unsigned char)(green1 | (green1 >> 5));
                blue1  = (unsigned char)(blue1 | (blue1 >> 5));

                red2   = (unsigned char)((r2 << 3) | (r2 >> 2));
                green2 = (unsigned char)((g2 << 3) | (g2 >> 2));
                blue2  = (unsigned char)((b2 << 3) | (b2 >> 2));
            }
            else
            {
                red1   = (unsigned char)((blockTop & 0xF0u) | ((blockTop & 0xF0u) >> 4));
                green1 = (unsigned char)(((blockTop >> 8) & 0xF0u) | (((blockTop >> 8) & 0xF0u) >> 4));
                blue1  = (unsigned char)(((blockTop >> 16) & 0xF0u) | (((blockTop >> 16) & 0xF0u) >> 4));

                red2   = (unsigned char)(((blockTop & 0x0Fu) << 4) | (blockTop & 0x0Fu));
                green2 = (unsigned char)((((blockTop >> 4) & 0xF0u)) | (((blockTop >> 4) & 0xF0u) >> 4));
                blue2  = (unsigned char)((((blockTop >> 12) & 0xF0u)) | (((blockTop >> 12) & 0xF0u) >> 4));
            }

            int modTable1 = (int)((blockTop >> 29) & 0x7u);
            int modTable2 = (int)((blockTop >> 26) & 0x7u);

            if ((blockTop & ETC_FLIP) != 0)
            {
                for (int m = 0; m < 2; ++m)
                {
                    for (int n = 0; n < 4; ++n)
                    {
                        output[(i + m) * x + (j + n)] =
                            (uint32_t)modifyPixel(red1, green1, blue1, n, m, blockBot, modTable1);
                        output[(i + m + 2) * x + (j + n)] =
                            (uint32_t)modifyPixel(red2, green2, blue2, n, m + 2, blockBot, modTable2);
                    }
                }
            }
            else
            {
                for (int m = 0; m < 4; ++m)
                {
                    for (int n = 0; n < 2; ++n)
                    {
                        output[(i + m) * x + (j + n)] =
                            (uint32_t)modifyPixel(red1, green1, blue1, n, m, blockBot, modTable1);
                        output[(i + m) * x + (j + n + 2)] =
                            (uint32_t)modifyPixel(red2, green2, blue2, n + 2, m, blockBot, modTable2);
                    }
                }
            }
        }
    }

    return (x * y) / 2;
}

int PVRTDecompressETC(
    const void* const pSrcData,
    const unsigned int& x,
    const unsigned int& y,
    void* pDestData,
    const int& nMode)
{
    int i32read;

    if (x < 4 || y < 4)
    {
        int paddedW = (x > 4) ? (int)x : 4;
        int paddedH = (y > 4) ? (int)y : 4;
        char* pTemp = (char*)malloc((size_t)(paddedW * paddedH * 4));
        i32read = ETCTextureDecompress(pSrcData, paddedW, paddedH, pTemp, nMode);

        for (unsigned int row = 0; row < y; ++row)
        {
            memcpy((char*)pDestData + row * x * 4, pTemp + row * (unsigned int)paddedW * 4, x * 4);
        }

        if (pTemp != NULL)
        {
            free(pTemp);
        }
    }
    else
    {
        int ix = (int)x;
        int iy = (int)y;
        i32read = ETCTextureDecompress(pSrcData, ix, iy, pDestData, nMode);
    }

    unsigned char* pPixels = (unsigned char*)pDestData;
    for (unsigned int row = 0; row < y; ++row)
    {
        for (unsigned int col = 0; col < x; ++col)
        {
            unsigned char tmp = pPixels[0];
            pPixels[0] = pPixels[2];
            pPixels[2] = tmp;
            pPixels += 4;
        }
    }

    return i32read;
}
