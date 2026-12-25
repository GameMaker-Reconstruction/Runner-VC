#ifndef __GDTOAIMP_H__
#define __GDTOAIMP_H__

// ============================================================================
// Files/Javascript/gdtoaimp.h
// Internal header for David M. Gay's gdtoa binary-to-decimal conversion
// routines used by the embedded JavaScript runtime (Number::toString).
// ============================================================================

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "Platform/common.h"

// Little-endian IEEE 754 (x86 / i386)
#ifndef IEEE_8087
#define IEEE_8087 1
#endif

// Exact 32-bit / 16-bit / 64-bit integer types matching DWARF
typedef unsigned int       ULong;
typedef int                Long;
typedef unsigned short     UShort;
typedef unsigned long long ULLong;

// Return / classification flags from gdtoa (gdtoaimp.h:216)
enum
{
    STRTOG_Zero      = 0,
    STRTOG_Normal    = 1,
    STRTOG_Denormal  = 2,
    STRTOG_Infinite  = 3,
    STRTOG_NaN       = 4,
    STRTOG_NaNbits   = 5,
    STRTOG_NoNumber  = 6,
    STRTOG_Retmask   = 7,

    // Flag bits OR'd into kind
    STRTOG_Neg       = 0x08,
    STRTOG_Inexlo    = 0x10,
    STRTOG_Inexhi    = 0x20,
    STRTOG_Inexact   = 0x30,
    STRTOG_Underflow = 0x40,
    STRTOG_Overflow  = 0x80,
};

// Rounding modes for FPI::rounding
enum
{
    FPI_Round_zero = 0,
    FPI_Round_near = 1,
    FPI_Round_up   = 2,
    FPI_Round_down = 3,
};

// Floating-point format descriptor (gdtoaimp.h:237, sizeof == 24)
typedef struct FPI
{
    /* +0x0000 */ int nbits;
    /* +0x0004 */ int emin;
    /* +0x0008 */ int emax;
    /* +0x000c */ int rounding;
    /* +0x0010 */ int sudden_underflow;
    /* +0x0014 */ int int_max;
} FPI;

YY_LAYOUT_ASSERT(sizeof(FPI) == 24, "FPI size mismatch");
YY_LAYOUT_ASSERT(offsetof(FPI, nbits)            == 0x00, "FPI::nbits offset mismatch");
YY_LAYOUT_ASSERT(offsetof(FPI, emin)             == 0x04, "FPI::emin offset mismatch");
YY_LAYOUT_ASSERT(offsetof(FPI, emax)             == 0x08, "FPI::emax offset mismatch");
YY_LAYOUT_ASSERT(offsetof(FPI, rounding)         == 0x0c, "FPI::rounding offset mismatch");
YY_LAYOUT_ASSERT(offsetof(FPI, sudden_underflow) == 0x10, "FPI::sudden_underflow offset mismatch");
YY_LAYOUT_ASSERT(offsetof(FPI, int_max)          == 0x14, "FPI::int_max offset mismatch");

// Double / raw IEEE-754 word access union (gdtoaimp.h:349, sizeof == 8)
typedef union
{
    double d;
    ULong  L[2];
} U;

YY_LAYOUT_ASSERT(sizeof(U) == 8, "U size mismatch");

// Arbitrary-precision unsigned integer (gdtoaimp.h:540, sizeof == 24)
typedef struct Bigint
{
    /* +0x0000 */ struct Bigint* next;
    /* +0x0004 */ int            k;
    /* +0x0008 */ int            maxwds;
    /* +0x000c */ int            sign;
    /* +0x0010 */ int            wds;
    /* +0x0014 */ ULong          x[1];
} Bigint;

YY_LAYOUT_ASSERT(sizeof(Bigint) == 24, "Bigint size mismatch");
YY_LAYOUT_ASSERT(offsetof(Bigint, next)   == 0x00, "Bigint::next offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Bigint, k)      == 0x04, "Bigint::k offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Bigint, maxwds) == 0x08, "Bigint::maxwds offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Bigint, sign)   == 0x0c, "Bigint::sign offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Bigint, wds)    == 0x10, "Bigint::wds offset mismatch");
YY_LAYOUT_ASSERT(offsetof(Bigint, x)      == 0x14, "Bigint::x offset mismatch");

// ============================================================================
// IEEE 754 bit-field and allocator constants
// ============================================================================

#define GDTOA_KMAX        9
#define GDTOA_PRIVATE_MEM 2304
#define GDTOA_PRIVATE_DBL ((GDTOA_PRIVATE_MEM + sizeof(double) - 1) / sizeof(double))

#define GDTOA_ULBITS      32
#define GDTOA_KMASK       31
#define GDTOA_ALL_ON      0xffffffffU

#define GDTOA_SIGN_BIT    0x80000000U
#define GDTOA_EXP_SHIFT   20
#define GDTOA_EXP_MASK    0x7ff00000U
#define GDTOA_EXP_MSK1    0x00100000U
#define GDTOA_EXP_1       0x3ff00000U
#define GDTOA_EXP_11      0x3ff00000U
#define GDTOA_FRAC_MASK   0x000fffffU
#define GDTOA_FRAC_MASK1  0x000fffffU
#define GDTOA_EBITS       11
#define GDTOA_BIAS        1023
#define GDTOA_PREC        53
#define GDTOA_TEN_PMAX    22
#define GDTOA_QUICK_MAX   14
#define GDTOA_INT_MAX     14
#define GDTOA_BLETCH      0x10

#ifdef IEEE_8087
#define gdtoa_word0(x) ((x)->L[1])
#define gdtoa_word1(x) ((x)->L[0])
#else
#define gdtoa_word0(x) ((x)->L[0])
#define gdtoa_word1(x) ((x)->L[1])
#endif
#define gdtoa_dval(x) ((x)->d)

#define GDTOA_BCOPY(x, y) \
    memcpy(&(x)->sign, &(y)->sign, (size_t)(y)->wds * sizeof(ULong) + 2 * sizeof(int))

// ============================================================================
// Internal C-linkage (_D2A) helper prototypes and tables
// ============================================================================

#ifdef __cplusplus
extern "C" {
#endif

extern const double bigtens_D2A[5];
extern const double tinytens_D2A[5];
extern const double tens_D2A[23];
extern char*        dtoa_result_D2A;

extern const char*  InfName_D2A[6];
extern const char*  NanName_D2A[3];
extern ULong        NanDflt_Q_D2A[4];
extern ULong        NanDflt_d_D2A[2];
extern ULong        NanDflt_f_D2A[1];
extern ULong        NanDflt_xL_D2A[3];
extern UShort       NanDflt_ldus_D2A[5];

extern Bigint* Balloc_D2A(int k);
extern void    Bfree_D2A(Bigint* v);
extern int     lo0bits_D2A(ULong* y);
extern Bigint* multadd_D2A(Bigint* b, int m, int a);
extern int     hi0bits_D2A(ULong x);
extern Bigint* i2b_D2A(int i);
extern Bigint* mult_D2A(Bigint* a, Bigint* b);
extern Bigint* pow5mult_D2A(Bigint* b, int k);
extern Bigint* lshift_D2A(Bigint* b, int k);
extern int     cmp_D2A(Bigint* a, Bigint* b);
extern Bigint* diff_D2A(Bigint* a, Bigint* b);
extern double  b2d_D2A(Bigint* a, int* e);
extern Bigint* d2b_D2A(double dd, int* e, int* bits);
extern char*   strcp_D2A(char* a, const char* b);

extern void    rshift_D2A(Bigint* b, int k);
extern int     trailz_D2A(Bigint* b);

extern char*   rv_alloc_D2A(int i);
extern char*   nrv_alloc_D2A(char* s, char** rve, int n);
extern int     quorem_D2A(Bigint* b, Bigint* S);

extern char*   g__fmt_D2A(char* b, char* s, char* se, int decpt, ULong sign, size_t blen);
extern char*   add_nanbits_D2A(char* b, size_t blen, ULong* bits, int nb);

#ifdef __cplusplus
}
#endif

// ============================================================================
// Public C++-linkage gdtoa entry points (matching ELF mangled symbols)
// ============================================================================

void  freedtoa(char* s);
char* gdtoa(FPI* fpi, int be, ULong* bits, int* kindp, int mode, int ndigits, int* decpt, char** rve);
char* g_dfmt(char* buf, double* d, int ndig, size_t bufsize);

#endif // __GDTOAIMP_H__
