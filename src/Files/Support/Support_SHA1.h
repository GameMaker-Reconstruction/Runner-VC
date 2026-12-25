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
    /* +0x0000 */ unsigned int  Message_Digest[5];    // Message Digest (output)
    /* +0x0014 */ unsigned int  Length_Low;           // Message length in bits (low 32 bits)
    /* +0x0018 */ unsigned int  Length_High;          // Message length in bits (high 32 bits)
    /* +0x001c */ unsigned char Message_Block[64];    // 512-bit message blocks
    /* +0x005c */ int           Message_Block_Index;  // Index into message block array
    /* +0x0060 */ int           Computed;             // Is the digest computed?
    /* +0x0064 */ int           Corrupted;            // Is the message digest corrupted?
};

YY_LAYOUT_ASSERT(sizeof(SHA1Context) == 104,                          "SHA1Context size mismatch");
YY_LAYOUT_ASSERT(offsetof(SHA1Context, Message_Digest) == 0x00,       "SHA1Context::Message_Digest offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SHA1Context, Length_Low) == 0x14,           "SHA1Context::Length_Low offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SHA1Context, Length_High) == 0x18,          "SHA1Context::Length_High offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SHA1Context, Message_Block) == 0x1c,        "SHA1Context::Message_Block offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SHA1Context, Message_Block_Index) == 0x5c,  "SHA1Context::Message_Block_Index offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SHA1Context, Computed) == 0x60,             "SHA1Context::Computed offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SHA1Context, Corrupted) == 0x64,            "SHA1Context::Corrupted offset mismatch");

void SHA1Reset(SHA1Context* context);
int  SHA1Result(SHA1Context* context);
void SHA1Input(SHA1Context* context, const unsigned char* message_array, unsigned int length);
void SHA1ProcessMessageBlock(SHA1Context* context);
void SHA1PadMessage(SHA1Context* context);

#endif // __SUPPORT_SHA1_H__
