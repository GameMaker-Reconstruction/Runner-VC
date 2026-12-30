// ============================================================================
// Mac_Runner/Mac/Encrypt.mm
// Linear congruential XOR data cipher implementation.
// ============================================================================

#include "Mac_Runner/Mac/Encrypt.h"

static int       randLast = 1254;
static const int randA    = 1664525;
static const int randC    = 1013904223;

static void seedRand(int key)
{
    randLast = key;
}

static int nextRand(int mod)
{
    randLast = randLast * randA + randC;
    int ir = randLast;
    if (mod > 0)
    {
        ir = (ir & 0x7FFFFFFF) % mod;
    }
    return ir;
}

void encryptData(char* data, int len, int key)
{
    seedRand(key);
    for (int n = 0; n < len; ++n)
    {
        int r = nextRand(0);
        data[n] ^= (char)r;
    }
}
