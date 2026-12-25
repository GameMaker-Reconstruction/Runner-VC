// ============================================================================
// Files/Base/Common.cpp
// ============================================================================

#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "Platform/MemoryManager.h"
#include "Files/Base/Common.h"

// ============================================================================
// No-op console implementation used for init_csol (Common.cpp:35)
// ============================================================================

class DummyConsole : public IConsole
{
public:
    virtual bool Create(const wchar_t* szTitle, bool bNoClose = true) { return true; }
    virtual void Output(const char* szOutput, ...) {}
};
YY_LAYOUT_ASSERT(sizeof(DummyConsole) == 4, "DummyConsole size mismatch");

DummyConsole g_dummyConsole;
IConsole&    init_csol = g_dummyConsole;

// ============================================================================
// WELL512 PRNG globals (Common.cpp:46-49)
// ============================================================================

unsigned int        state[16];
unsigned int        g_RndIndex = 0;
unsigned int        g_nRandSeed = InitRandom(0);
static unsigned int s_nRandomPoly = 0xDA442D24u;

// ============================================================================
// Spine C runtime error hook (Common.cpp:54)
// ============================================================================

extern "C" void ReportSpineError(char* ErrorMsg)
{
    dbg_csol.Output("Spine Error:%s\n", ErrorMsg);
}

// ============================================================================
// WELL512 pseudorandom number generator (Common.cpp:71-185)
// ============================================================================

unsigned int InitRandom(unsigned int _seed)
{
    g_nRandSeed = _seed;
    int s = (int)_seed;
    for (int i = 0; i < 16; i++)
    {
        s = ((s * 214013 + 2531011) >> 16) & 0x7FFFFFFF;
        state[i] = (unsigned int)s;
    }
    g_RndIndex = 0;
    return g_nRandSeed;
}

void ChangeToOldPoly(bool trueFalse)
{
    if (trueFalse)
    {
        s_nRandomPoly = 0xDA442D20u;
    }
    else
    {
        s_nRandomPoly = 0xDA442D24u;
    }
}

unsigned int YYRandom()
{
    unsigned int a, b, c, d;
    a = state[g_RndIndex];
    c = state[(g_RndIndex + 13) & 15];
    b = a ^ c ^ (a << 16) ^ (c << 15);
    c = state[(g_RndIndex + 9) & 15];
    c ^= (c >> 11);
    a = state[g_RndIndex] = b ^ c;
    d = a ^ ((a << 5) & s_nRandomPoly);
    g_RndIndex = (g_RndIndex + 15) & 15;
    volatile unsigned int e = state[g_RndIndex];
    state[g_RndIndex] = e ^ b ^ d ^ (e << 2) ^ (b << 18) ^ (c << 28);
    return state[g_RndIndex];
}

int iYYRandom()
{
    return (int)(YYRandom() & 0x7FFFFFFFu);
}

double fYYRandom(double _range)
{
    double r = (double)YYRandom() / 4294967296.0;
    if (_range != 1.0)
    {
        r *= _range;
    }
    return r;
}

unsigned int YYRandom(int _range)
{
    unsigned int r = YYRandom();
    return r % (unsigned int)abs(_range);
}

// ============================================================================
// ASCII <-> 16-bit Unicode conversion helpers (Common.cpp:195-230)
// ============================================================================

char* ASCIIToUnicode(const char* _pStr)
{
    int len = (int)strlen(_pStr);
    unsigned short* pOut = (unsigned short*)MemoryManager::Alloc((size_t)(len * 2 + 2), __FILE__, __LINE__, true);
    for (int i = 0; i < len; i++)
    {
        pOut[i] = (unsigned short)_pStr[i];
    }
    pOut[len] = 0;
    return (char*)pOut;
}

char* UnicodeToASCII(const char* _pStr)
{
    const unsigned short* pUni = (const unsigned short*)_pStr;
    int len = (int)wcslen((const wchar_t*)_pStr);
    char* pOut = (char*)MemoryManager::Alloc((size_t)(len + 1), __FILE__, __LINE__, true);
    for (int i = 0; i < len; i++)
    {
        pOut[i] = (char)pUni[i];
    }
    pOut[len] = '\0';
    return pOut;
}
