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
    UINT4         i[2];       // number of bits handled mod 2^64
    UINT4         buf[4];     // scratch buffer (A, B, C, D)
    unsigned char in[64];     // input buffer
    unsigned char digest[16]; // actual digest after MD5Final call
} MD5_CTX;

void MD5Init(MD5_CTX* mdContext);
void MD5Update(MD5_CTX* mdContext, unsigned char* inBuf, unsigned int inLen);
void MD5Final(MD5_CTX* mdContext);

#endif // __SUPPORT_MD5_H__
