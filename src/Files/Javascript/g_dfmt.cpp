// ============================================================================
// Files/Javascript/g_dfmt.cpp
// IEEE 754 double-to-string formatter using David M. Gay's gdtoa + g__fmt.
// ============================================================================

#include "Files/Javascript/gdtoaimp.h"

char* g_dfmt(char* buf, double* d, int ndig, size_t bufsize)
{
    static FPI fpi0 = { 53, 1 - 1023 - 53 + 1, 2046 - 1023 - 53 + 1, 1, 0, 14 };
    char *b, *s, *se;
    ULong bits[2], *L, sign;
    int decpt, ex, i, mode;

    if (ndig < 0)
        ndig = 0;
    if (bufsize < (size_t)(ndig + 10))
        return NULL;

    L = (ULong*)d;
    sign = L[1] & 0x80000000U;
    if ((L[1] & 0x7ff00000U) == 0x7ff00000U)
    {
        // Infinity or NaN
        if (bufsize < 10)
            return NULL;
        if ((L[1] & 0x000fffffU) || L[0])
        {
            b = buf;
            strcpy(b, "NaN");
            return b + 3;
        }
        b = buf;
        if (sign)
            *b++ = '-';
        strcpy(b, "Infinity");
        return b + 8;
    }

    if (L[0] == 0 && (L[1] & 0x7fffffffU) == 0)
    {
        b = buf;
        if (sign)
            *b++ = '-';
        *b++ = '0';
        *b = '\0';
        return b;
    }

    bits[0] = L[0];
    bits[1] = L[1] & 0x000fffffU;
    if ((ex = (int)((L[1] >> 20) & 0x7ffU)) != 0)
    {
        bits[1] |= 0x00100000U;
        ex -= 1075;
    }
    else
    {
        ex = -1074;
    }

    mode = ndig ? 2 : 0;
    i = STRTOG_Normal;
    if (sign)
        i |= STRTOG_Neg;

    s = gdtoa(&fpi0, ex, bits, &i, mode, ndig, &decpt, &se);
    return g__fmt_D2A(buf, s, se, decpt, sign, bufsize);
}
