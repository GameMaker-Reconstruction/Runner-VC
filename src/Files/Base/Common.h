#ifndef __BASE_COMMON_H__
#define __BASE_COMMON_H__

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Core dynamic array types, console interface, PRNG, and string conversions
// ============================================================================

struct DynamicArrayOfByte
{
    int   length;
    Byte* arr;
};
YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfByte) == 8, "DynamicArrayOfByte size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfByte, length) == 0, "DynamicArrayOfByte::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfByte, arr) == 4, "DynamicArrayOfByte::arr offset mismatch");

struct DynamicArrayOfInteger
{
    int  length;
    int* arr;
};
YY_LAYOUT_ASSERT(sizeof(DynamicArrayOfInteger) == 8, "DynamicArrayOfInteger size mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfInteger, length) == 0, "DynamicArrayOfInteger::length offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DynamicArrayOfInteger, arr) == 4, "DynamicArrayOfInteger::arr offset mismatch");

// ============================================================================
// Abstract console output interface (Files/Base/Common.h:122)
// ============================================================================

typedef struct tagIConsole
{
    virtual ~tagIConsole() {}

    virtual bool Create(const wchar_t* szTitle, bool bNoClose = true) = 0;

    virtual void Output(const char* szOutput, ...) = 0;
} IConsole;
YY_LAYOUT_ASSERT(sizeof(tagIConsole) == 4, "tagIConsole size mismatch");

// Global console references
extern IConsole& dbg_csol;
extern IConsole& rel_csol;
extern IConsole& init_csol;

// ============================================================================
// WELL512 pseudorandom number generator state & API
// ============================================================================

extern unsigned int state[16];
extern unsigned int g_RndIndex;
extern unsigned int g_nRandSeed;

unsigned int InitRandom(unsigned int _seed);
void         ChangeToOldPoly(bool trueFalse);
unsigned int YYRandom();
int          iYYRandom();
double       fYYRandom(double _range = 1.0);
unsigned int YYRandom(int _range);

// ============================================================================
// ASCII / UTF-16 conversion helpers & Spine C callback
// ============================================================================

char* ASCIIToUnicode(const char* _pStr);
char* UnicodeToASCII(const char* _pStr);

extern "C" void ReportSpineError(char* ErrorMsg);

// ============================================================================
// Linux POSIX replacements for Win32 CRT string helpers (Linux/ConsoleM.cpp)
// ============================================================================

#if defined(__LINUX__) || defined(__YYLINUX__)
char* _itoa(int value, char* result, int base);
char* strlwr(char* _pS);
char* strupr(char* _pS);
#endif

#endif // __BASE_COMMON_H__
