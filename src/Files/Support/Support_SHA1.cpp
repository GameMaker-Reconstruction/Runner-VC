// ============================================================================
// Files/Support/Support_SHA1.cpp
// Secure Hash Algorithm 1 (SHA-1, FIPS 180-1 / RFC 3174) implementation.
// ============================================================================

#include "Files/Support/Support_SHA1.h"

#define SHA1CircularShift(bits, word) \
    ((((word) << (bits)) & 0xFFFFFFFFu) | ((word) >> (32 - (bits))))

// ============================================================================
// SHA1Reset (Files/Support/Support_SHA1.cpp:71, 0x0066d950)
// ============================================================================

void SHA1Reset(SHA1Context* context)
{
    context->Length_Low          = 0;
    context->Length_High         = 0;
    context->Message_Block_Index = 0;

    context->Message_Digest[0] = 0x67452301u;
    context->Message_Digest[1] = 0xEFCDAB89u;
    context->Message_Digest[2] = 0x98BADCFEu;
    context->Message_Digest[3] = 0x10325476u;
    context->Message_Digest[4] = 0xC3D2E1F0u;

    context->Computed  = 0;
    context->Corrupted = 0;
}

// ============================================================================
// SHA1Result (Files/Support/Support_SHA1.cpp:104, 0x0066d9a0)
// ============================================================================

int SHA1Result(SHA1Context* context)
{
    if (context->Corrupted)
    {
        return 0;
    }

    if (!context->Computed)
    {
        SHA1PadMessage(context);
        context->Computed = 1;
    }

    return 1;
}

// ============================================================================
// SHA1Input (Files/Support/Support_SHA1.cpp:143, 0x0066dab0)
// ============================================================================

void SHA1Input(SHA1Context* context, const unsigned char* message_array, unsigned int length)
{
    if (!length)
    {
        return;
    }

    if (context->Computed || context->Corrupted)
    {
        context->Corrupted = 1;
        return;
    }

    while (length-- && !context->Corrupted)
    {
        context->Message_Block[context->Message_Block_Index++] = (*message_array & 0xFFu);

        context->Length_Low += 8;
        context->Length_Low &= 0xFFFFFFFFu;
        if (context->Length_Low == 0)
        {
            context->Length_High++;
            context->Length_High &= 0xFFFFFFFFu;
            if (context->Length_High == 0)
            {
                context->Corrupted = 1;
            }
        }

        if (context->Message_Block_Index == 64)
        {
            SHA1ProcessMessageBlock(context);
        }

        message_array++;
    }
}

// ============================================================================
// SHA1ProcessMessageBlock (Files/Support/Support_SHA1.cpp:207, 0x0066db40)
// ============================================================================

void SHA1ProcessMessageBlock(SHA1Context* context)
{
    const unsigned int K[] = {
        0x5A827999u,
        0x6ED9EBA1u,
        0x8F1BBCDCu,
        0xCA62C1D6u
    };
    int          t;
    unsigned int temp;
    unsigned int W[80];
    unsigned int A, B, C, D, E;

    // Initialize the first 16 words in the array W (big-endian)
    for (t = 0; t < 16; t++)
    {
        W[t]  = ((unsigned int)context->Message_Block[t * 4]) << 24;
        W[t] |= ((unsigned int)context->Message_Block[t * 4 + 1]) << 16;
        W[t] |= ((unsigned int)context->Message_Block[t * 4 + 2]) << 8;
        W[t] |= ((unsigned int)context->Message_Block[t * 4 + 3]);
    }

    for (t = 16; t < 80; t++)
    {
        W[t] = SHA1CircularShift(1, W[t - 3] ^ W[t - 8] ^ W[t - 14] ^ W[t - 16]);
    }

    A = context->Message_Digest[0];
    B = context->Message_Digest[1];
    C = context->Message_Digest[2];
    D = context->Message_Digest[3];
    E = context->Message_Digest[4];

    for (t = 0; t < 20; t++)
    {
        temp = SHA1CircularShift(5, A) + ((B & C) | ((~B) & D)) + E + W[t] + K[0];
        temp &= 0xFFFFFFFFu;
        E = D;
        D = C;
        C = SHA1CircularShift(30, B);
        B = A;
        A = temp;
    }

    for (t = 20; t < 40; t++)
    {
        temp = SHA1CircularShift(5, A) + (B ^ C ^ D) + E + W[t] + K[1];
        temp &= 0xFFFFFFFFu;
        E = D;
        D = C;
        C = SHA1CircularShift(30, B);
        B = A;
        A = temp;
    }

    for (t = 40; t < 60; t++)
    {
        temp = SHA1CircularShift(5, A) + ((B & C) | (B & D) | (C & D)) + E + W[t] + K[2];
        temp &= 0xFFFFFFFFu;
        E = D;
        D = C;
        C = SHA1CircularShift(30, B);
        B = A;
        A = temp;
    }

    for (t = 60; t < 80; t++)
    {
        temp = SHA1CircularShift(5, A) + (B ^ C ^ D) + E + W[t] + K[3];
        temp &= 0xFFFFFFFFu;
        E = D;
        D = C;
        C = SHA1CircularShift(30, B);
        B = A;
        A = temp;
    }

    context->Message_Digest[0] = (context->Message_Digest[0] + A) & 0xFFFFFFFFu;
    context->Message_Digest[1] = (context->Message_Digest[1] + B) & 0xFFFFFFFFu;
    context->Message_Digest[2] = (context->Message_Digest[2] + C) & 0xFFFFFFFFu;
    context->Message_Digest[3] = (context->Message_Digest[3] + D) & 0xFFFFFFFFu;
    context->Message_Digest[4] = (context->Message_Digest[4] + E) & 0xFFFFFFFFu;

    context->Message_Block_Index = 0;
}

// ============================================================================
// SHA1PadMessage (Files/Support/Support_SHA1.cpp:326, 0x0066d9e0)
// ============================================================================

void SHA1PadMessage(SHA1Context* context)
{
    if (context->Message_Block_Index > 55)
    {
        context->Message_Block[context->Message_Block_Index++] = 0x80;
        while (context->Message_Block_Index < 64)
        {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }

        SHA1ProcessMessageBlock(context);

        while (context->Message_Block_Index < 56)
        {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }
    }
    else
    {
        context->Message_Block[context->Message_Block_Index++] = 0x80;
        while (context->Message_Block_Index < 56)
        {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }
    }

    // Store the message length as the last 8 octets (big-endian)
    context->Message_Block[56] = (unsigned char)((context->Length_High >> 24) & 0xFFu);
    context->Message_Block[57] = (unsigned char)((context->Length_High >> 16) & 0xFFu);
    context->Message_Block[58] = (unsigned char)((context->Length_High >> 8) & 0xFFu);
    context->Message_Block[59] = (unsigned char)((context->Length_High) & 0xFFu);
    context->Message_Block[60] = (unsigned char)((context->Length_Low >> 24) & 0xFFu);
    context->Message_Block[61] = (unsigned char)((context->Length_Low >> 16) & 0xFFu);
    context->Message_Block[62] = (unsigned char)((context->Length_Low >> 8) & 0xFFu);
    context->Message_Block[63] = (unsigned char)((context->Length_Low) & 0xFFu);

    SHA1ProcessMessageBlock(context);
}
