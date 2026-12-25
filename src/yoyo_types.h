#ifndef __YOYO_TYPES_H__
#define __YOYO_TYPES_H__

#include <stddef.h>
#include <stdint.h>
#include <limits.h>

// ============================================================================
// Primitive fixed-width and YoYo Engine types
// ============================================================================

typedef signed char         int8;
typedef unsigned char       uint8;
typedef short               int16;
typedef unsigned short      uint16;
typedef int                 int32;
typedef unsigned int        uint32;
typedef long long           int64;
typedef unsigned long long  uint64;

typedef unsigned char       uchar;
typedef unsigned char       Byte;
typedef unsigned short      yywchar;
typedef unsigned int        uint;
typedef const char*         String;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

// ============================================================================
// Min / Max helpers (used across YYSlot.h and core Runner modules)
// ============================================================================

template <typename T>
inline T yymin(T _a, T _b)
{
    return (_a < _b) ? _a : _b;
}

template <typename T>
inline T yymax(T _a, T _b)
{
    return (_a > _b) ? _a : _b;
}

// ============================================================================
// Assertion action enum (yoyo_types.h:117)
// ============================================================================

enum eAssertValue
{
    eASSERT_NONE     = 0,
    eASSERT_CONTINUE = 1,
    eASSERT_IGNORE   = 2,
    eASSERT_STOP     = 3,
};

// ============================================================================
// Basic geometry & GUID structures (yoyo_types.h:198-216)
// ============================================================================

typedef struct tagYYPOINT
{
    int32 x;
    int32 y;
} YYPOINT;

typedef struct tagYYRECT
{
    int32 left;
    int32 top;
    int32 right;
    int32 bottom;
} YYRECT;

typedef struct tagYYGUID
{
    unsigned long  Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char  Data4[8];
} YYGUID;

// ============================================================================
// Standard VCL / GML colour constants (BGR 0x00BBGGRR, yoyo_types.h:235-252)
// ============================================================================

const int clBlack   = 0x000000; // 0
const int clMaroon  = 0x000080; // 128
const int clGreen   = 0x008000; // 32768
const int clOlive   = 0x008080; // 32896
const int clNavy    = 0x800000; // 8388608
const int clPurple  = 0x800080; // 8388736
const int clTeal    = 0x808000; // 8421376
const int clGray    = 0x808080; // 8421504
const int clSilver  = 0xC0C0C0; // 12632256
const int clRed     = 0x0000FF; // 255
const int clLime    = 0x00FF00; // 65280
const int clYellow  = 0x00FFFF; // 65535
const int clBlue    = 0xFF0000; // 16711680
const int clFuchsia = 0xFF00FF; // 16711935
const int clAqua    = 0xFFFF00; // 16776960
const int clLtGray  = 0xC0C0C0; // 12632256
const int clDkGray  = 0x808080; // 8421504
const int clWhite   = 0xFFFFFF; // 16777215

#if defined(__i386__) || defined(_M_IX86)
static_assert(sizeof(YYPOINT) == 8,  "YYPOINT size mismatch");
static_assert(sizeof(YYRECT)  == 16, "YYRECT size mismatch");
static_assert(sizeof(YYGUID)  == 16, "YYGUID size mismatch");
#endif

#endif // __YOYO_TYPES_H__
