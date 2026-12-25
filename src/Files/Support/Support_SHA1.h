#ifndef __SUPPORT_SHA1_H__
#define __SUPPORT_SHA1_H__

// ============================================================================
// Files/Support/Support_SHA1.h
// Secure Hash Algorithm 1 (SHA-1, FIPS 180-1 / RFC 3174) context and API.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

struct SHA1Context
{
    unsigned int  Message_Digest[5];    // Message Digest (output)
    unsigned int  Length_Low;           // Message length in bits (low 32 bits)
    unsigned int  Length_High;          // Message length in bits (high 32 bits)
    unsigned char Message_Block[64];    // 512-bit message blocks
    int           Message_Block_Index;  // Index into message block array
    int           Computed;             // Is the digest computed?
    int           Corrupted;            // Is the message digest corrupted?
};

void SHA1Reset(SHA1Context* context);
int  SHA1Result(SHA1Context* context);
void SHA1Input(SHA1Context* context, const unsigned char* message_array, unsigned int length);
void SHA1ProcessMessageBlock(SHA1Context* context);
void SHA1PadMessage(SHA1Context* context);

#endif // __SUPPORT_SHA1_H__
