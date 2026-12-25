// ============================================================================
// Files/Support/Support_MD5.cpp
// RSA Data Security, Inc. MD5 message-digest algorithm implementation.
// ============================================================================

#include "Files/Support/Support_MD5.h"

// ============================================================================
// File-scope constants & round helpers
// ============================================================================

static unsigned char PADDING[64] = {
    0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// Basic MD5 functions (F, G, H, I)
#define MD5_F(x, y, z) (((x) & (y)) | ((~(x)) & (z)))
#define MD5_G(x, y, z) (((x) & (z)) | ((y) & (~(z))))
#define MD5_H(x, y, z) ((x) ^ (y) ^ (z))
#define MD5_I(x, y, z) ((y) ^ ((x) | (~(z))))

// Rotate 32-bit word left by n bits
#define MD5_ROTATE_LEFT(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

// Round transformations
#define MD5_FF(a, b, c, d, x, s, ac)                                            \
    do {                                                                        \
        (a) += MD5_F((b), (c), (d)) + (x) + (UINT4)(ac);                        \
        (a) = MD5_ROTATE_LEFT((a), (s));                                        \
        (a) += (b);                                                             \
    } while (0)

#define MD5_GG(a, b, c, d, x, s, ac)                                            \
    do {                                                                        \
        (a) += MD5_G((b), (c), (d)) + (x) + (UINT4)(ac);                        \
        (a) = MD5_ROTATE_LEFT((a), (s));                                        \
        (a) += (b);                                                             \
    } while (0)

#define MD5_HH(a, b, c, d, x, s, ac)                                            \
    do {                                                                        \
        (a) += MD5_H((b), (c), (d)) + (x) + (UINT4)(ac);                        \
        (a) = MD5_ROTATE_LEFT((a), (s));                                        \
        (a) += (b);                                                             \
    } while (0)

#define MD5_II(a, b, c, d, x, s, ac)                                            \
    do {                                                                        \
        (a) += MD5_I((b), (c), (d)) + (x) + (UINT4)(ac);                        \
        (a) = MD5_ROTATE_LEFT((a), (s));                                        \
        (a) += (b);                                                             \
    } while (0)

// ============================================================================
// Transform (Files/Support/Support_MD5.cpp:167, 0x006719e0)
// ============================================================================

static void Transform(UINT4* buf, UINT4* in)
{
    UINT4 a = buf[0];
    UINT4 b = buf[1];
    UINT4 c = buf[2];
    UINT4 d = buf[3];

    // Round 1
    MD5_FF(a, b, c, d, in[ 0],  7, 0xd76aa478u); // 1
    MD5_FF(d, a, b, c, in[ 1], 12, 0xe8c7b756u); // 2
    MD5_FF(c, d, a, b, in[ 2], 17, 0x242070dbu); // 3
    MD5_FF(b, c, d, a, in[ 3], 22, 0xc1bdceeeu); // 4
    MD5_FF(a, b, c, d, in[ 4],  7, 0xf57c0fafu); // 5
    MD5_FF(d, a, b, c, in[ 5], 12, 0x4787c62au); // 6
    MD5_FF(c, d, a, b, in[ 6], 17, 0xa8304613u); // 7
    MD5_FF(b, c, d, a, in[ 7], 22, 0xfd469501u); // 8
    MD5_FF(a, b, c, d, in[ 8],  7, 0x698098d8u); // 9
    MD5_FF(d, a, b, c, in[ 9], 12, 0x8b44f7afu); // 10
    MD5_FF(c, d, a, b, in[10], 17, 0xffff5bb1u); // 11
    MD5_FF(b, c, d, a, in[11], 22, 0x895cd7beu); // 12
    MD5_FF(a, b, c, d, in[12],  7, 0x6b901122u); // 13
    MD5_FF(d, a, b, c, in[13], 12, 0xfd987193u); // 14
    MD5_FF(c, d, a, b, in[14], 17, 0xa679438eu); // 15
    MD5_FF(b, c, d, a, in[15], 22, 0x49b40821u); // 16

    // Round 2
    MD5_GG(a, b, c, d, in[ 1],  5, 0xf61e2562u); // 17
    MD5_GG(d, a, b, c, in[ 6],  9, 0xc040b340u); // 18
    MD5_GG(c, d, a, b, in[11], 14, 0x265e5a51u); // 19
    MD5_GG(b, c, d, a, in[ 0], 20, 0xe9b6c7aau); // 20
    MD5_GG(a, b, c, d, in[ 5],  5, 0xd62f105du); // 21
    MD5_GG(d, a, b, c, in[10],  9, 0x02441453u); // 22
    MD5_GG(c, d, a, b, in[15], 14, 0xd8a1e681u); // 23
    MD5_GG(b, c, d, a, in[ 4], 20, 0xe7d3fbc8u); // 24
    MD5_GG(a, b, c, d, in[ 9],  5, 0x21e1cde6u); // 25
    MD5_GG(d, a, b, c, in[14],  9, 0xc33707d6u); // 26
    MD5_GG(c, d, a, b, in[ 3], 14, 0xf4d50d87u); // 27
    MD5_GG(b, c, d, a, in[ 8], 20, 0x455a14edu); // 28
    MD5_GG(a, b, c, d, in[13],  5, 0xa9e3e905u); // 29
    MD5_GG(d, a, b, c, in[ 2],  9, 0xfcefa3f8u); // 30
    MD5_GG(c, d, a, b, in[ 7], 14, 0x676f02d9u); // 31
    MD5_GG(b, c, d, a, in[12], 20, 0x8d2a4c8au); // 32

    // Round 3
    MD5_HH(a, b, c, d, in[ 5],  4, 0xfffa3942u); // 33
    MD5_HH(d, a, b, c, in[ 8], 11, 0x8771f681u); // 34
    MD5_HH(c, d, a, b, in[11], 16, 0x6d9d6122u); // 35
    MD5_HH(b, c, d, a, in[14], 23, 0xfde5380cu); // 36
    MD5_HH(a, b, c, d, in[ 1],  4, 0xa4beea44u); // 37
    MD5_HH(d, a, b, c, in[ 4], 11, 0x4bdecfa9u); // 38
    MD5_HH(c, d, a, b, in[ 7], 16, 0xf6bb4b60u); // 39
    MD5_HH(b, c, d, a, in[10], 23, 0xbebfbc70u); // 40
    MD5_HH(a, b, c, d, in[13],  4, 0x289b7ec6u); // 41
    MD5_HH(d, a, b, c, in[ 0], 11, 0xeaa127fau); // 42
    MD5_HH(c, d, a, b, in[ 3], 16, 0xd4ef3085u); // 43
    MD5_HH(b, c, d, a, in[ 6], 23, 0x04881d05u); // 44
    MD5_HH(a, b, c, d, in[ 9],  4, 0xd9d4d039u); // 45
    MD5_HH(d, a, b, c, in[12], 11, 0xe6db99e5u); // 46
    MD5_HH(c, d, a, b, in[15], 16, 0x1fa27cf8u); // 47
    MD5_HH(b, c, d, a, in[ 2], 23, 0xc4ac5665u); // 48

    // Round 4
    MD5_II(a, b, c, d, in[ 0],  6, 0xf4292244u); // 49
    MD5_II(d, a, b, c, in[ 7], 10, 0x432aff97u); // 50
    MD5_II(c, d, a, b, in[14], 15, 0xab9423a7u); // 51
    MD5_II(b, c, d, a, in[ 5], 21, 0xfc93a039u); // 52
    MD5_II(a, b, c, d, in[12],  6, 0x655b59c3u); // 53
    MD5_II(d, a, b, c, in[ 3], 10, 0x8f0ccc92u); // 54
    MD5_II(c, d, a, b, in[10], 15, 0xffeff47du); // 55
    MD5_II(b, c, d, a, in[ 1], 21, 0x85845dd1u); // 56
    MD5_II(a, b, c, d, in[ 8],  6, 0x6fa87e4fu); // 57
    MD5_II(d, a, b, c, in[15], 10, 0xfe2ce6e0u); // 58
    MD5_II(c, d, a, b, in[ 6], 15, 0xa3014314u); // 59
    MD5_II(b, c, d, a, in[13], 21, 0x4e0811a1u); // 60
    MD5_II(a, b, c, d, in[ 4],  6, 0xf7537e82u); // 61
    MD5_II(d, a, b, c, in[11], 10, 0xbd3af235u); // 62
    MD5_II(c, d, a, b, in[ 2], 15, 0x2ad7d2bbu); // 63
    MD5_II(b, c, d, a, in[ 9], 21, 0xeb86d391u); // 64

    buf[0] += a;
    buf[1] += b;
    buf[2] += c;
    buf[3] += d;
}

// ============================================================================
// MD5Init (Files/Support/Support_MD5.cpp:83, 0x00671900)
// ============================================================================

void MD5Init(MD5_CTX* mdContext)
{
    mdContext->i[0] = 0;
    mdContext->i[1] = 0;

    // Load magic initialization constants
    mdContext->buf[0] = 0x67452301u;
    mdContext->buf[1] = 0xefcdab89u;
    mdContext->buf[2] = 0x98badcfeu;
    mdContext->buf[3] = 0x10325476u;
}

// ============================================================================
// MD5Update (Files/Support/Support_MD5.cpp:95, 0x00671930)
// ============================================================================

void MD5Update(MD5_CTX* mdContext, unsigned char* inBuf, unsigned int inLen)
{
    UINT4 in[16];
    int mdi = (int)((mdContext->i[0] >> 3) & 0x3Fu);

    // Update number of bits
    if ((mdContext->i[0] + ((UINT4)inLen << 3)) < mdContext->i[0])
    {
        mdContext->i[1]++;
    }
    mdContext->i[0] += ((UINT4)inLen << 3);
    mdContext->i[1] += ((UINT4)inLen >> 29);

    while (inLen--)
    {
        mdContext->in[mdi++] = *inBuf++;
        if (mdi == 0x40)
        {
            for (int i = 0, ii = 0; i < 16; i++, ii += 4)
            {
                in[i] = (((UINT4)mdContext->in[ii + 3]) << 24) |
                        (((UINT4)mdContext->in[ii + 2]) << 16) |
                        (((UINT4)mdContext->in[ii + 1]) << 8)  |
                        ((UINT4)mdContext->in[ii]);
            }
            Transform(mdContext->buf, in);
            mdi = 0;
        }
    }
}

// ============================================================================
// MD5Final (Files/Support/Support_MD5.cpp:127, 0x00672100)
// ============================================================================

void MD5Final(MD5_CTX* mdContext)
{
    UINT4 in[16];

    // Save number of bits
    in[14] = mdContext->i[0];
    in[15] = mdContext->i[1];

    // Compute number of bytes mod 64
    int mdi = (int)((mdContext->i[0] >> 3) & 0x3Fu);

    // Pad out to 56 mod 64
    unsigned int padLen = (mdi < 56) ? (unsigned int)(56 - mdi) : (unsigned int)(120 - mdi);
    MD5Update(mdContext, PADDING, padLen);

    // Append length in bits and transform
    for (int i = 0, ii = 0; i < 14; i++, ii += 4)
    {
        in[i] = (((UINT4)mdContext->in[ii + 3]) << 24) |
                (((UINT4)mdContext->in[ii + 2]) << 16) |
                (((UINT4)mdContext->in[ii + 1]) << 8)  |
                ((UINT4)mdContext->in[ii]);
    }
    Transform(mdContext->buf, in);

    // Store buffer in digest (little-endian)
    for (int i = 0, ii = 0; i < 4; i++, ii += 4)
    {
        mdContext->digest[ii]     = (unsigned char)(mdContext->buf[i] & 0xFFu);
        mdContext->digest[ii + 1] = (unsigned char)((mdContext->buf[i] >> 8) & 0xFFu);
        mdContext->digest[ii + 2] = (unsigned char)((mdContext->buf[i] >> 16) & 0xFFu);
        mdContext->digest[ii + 3] = (unsigned char)((mdContext->buf[i] >> 24) & 0xFFu);
    }
}
