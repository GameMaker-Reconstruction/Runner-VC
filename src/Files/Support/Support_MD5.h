#ifndef __SUPPORT_MD5_H__
#define __SUPPORT_MD5_H__

// ============================================================================
// Files/Support/Support_MD5.h
// RSA Data Security, Inc. MD5 message-digest algorithm interface (RFC 1321).
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

typedef uint32 UINT4;

typedef struct MD5_CTX
{
    /* +0x0000 */ UINT4         i[2];       // number of bits handled mod 2^64
    /* +0x0008 */ UINT4         buf[4];     // scratch buffer (A, B, C, D)
    /* +0x0018 */ unsigned char in[64];     // input buffer
    /* +0x0058 */ unsigned char digest[16]; // actual digest after MD5Final call
} MD5_CTX;

YY_LAYOUT_ASSERT(sizeof(MD5_CTX) == 104,                "MD5_CTX size mismatch");
YY_LAYOUT_ASSERT(offsetof(MD5_CTX, i) == 0x00,          "MD5_CTX::i offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MD5_CTX, buf) == 0x08,        "MD5_CTX::buf offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MD5_CTX, in) == 0x18,         "MD5_CTX::in offset mismatch");
YY_LAYOUT_ASSERT(offsetof(MD5_CTX, digest) == 0x58,     "MD5_CTX::digest offset mismatch");

void MD5Init(MD5_CTX* mdContext);
void MD5Update(MD5_CTX* mdContext, unsigned char* inBuf, unsigned int inLen);
void MD5Final(MD5_CTX* mdContext);

#endif // __SUPPORT_MD5_H__
