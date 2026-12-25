// ============================================================================
// Files/Javascript/g__fmt.cpp
// David M. Gay g__fmt decimal/scientific formatter (customized for ECMAScript
// Number::toString thresholds and exponent formatting) and NaN payload tables.
// ============================================================================

#include "Files/Javascript/gdtoaimp.h"

extern "C" {
const char* InfName_D2A[6] = {
    "Infinity", "infinity", "INFINITY", "Inf", "inf", "INF"
};

const char* NanName_D2A[3] = {
    "NaN", "nan", "NAN"
};

ULong NanDflt_Q_D2A[4] = {
    0xffffffffU, 0xffffffffU, 0xffffffffU, 0x7fffffffU
};

ULong NanDflt_d_D2A[2] = {
    0x7ff80000U, 0x00000000U
};

ULong NanDflt_f_D2A[1] = {
    0x7fc00000U
};

ULong NanDflt_xL_D2A[3] = {
    0x00000001U, 0x80000000U, 0x7fff0000U
};

UShort NanDflt_ldus_D2A[5] = {
    0x0000U, 0x0000U, 0x0000U, 0xc000U, 0x7fffU
};
}

extern "C" char* g__fmt_D2A(char* b, char* s, char* se, int decpt, ULong sign, size_t blen)
{
    int i, j, k;
    char *s0, *be;

    s0 = s;
    if ((size_t)(se - s) + 6 > blen)
    {
        b = NULL;
        goto done;
    }

    be = b + blen - 1;
    if (sign)
        *b++ = '-';

    if (decpt <= -6 || decpt > (int)(se - s) + 20)
    {
        *b++ = *s++;
        if (*s)
        {
            *b++ = '.';
            while ((*b = *s++) != '\0')
                b++;
        }
        *b++ = 'e';
        if (--decpt < 0)
        {
            *b++ = '-';
            decpt = -decpt;
        }
        else
        {
            *b++ = '+';
        }
        for (j = 1, k = 1; 10 * k <= decpt; j++, k *= 10)
        {
        }
        for (;;)
        {
            if (b >= be)
            {
                b = NULL;
                goto done;
            }
            i = decpt / k;
            *b++ = (char)(i + '0');
            if (--j <= 0)
                break;
            decpt -= i * k;
            decpt *= 10;
        }
        *b = '\0';
    }
    else if (decpt <= 0)
    {
        *b++ = '0';
        *b++ = '.';
        if (b + (-decpt) + (se - s) > be)
        {
            b = NULL;
            goto done;
        }
        for (; decpt < 0; decpt++)
            *b++ = '0';
        while ((*b = *s++) != '\0')
            b++;
    }
    else
    {
        while ((*b = *s++) != '\0')
        {
            b++;
            if (--decpt == 0 && *s)
                *b++ = '.';
        }
        if (decpt > 0)
        {
            if (b + decpt > be)
            {
                b = NULL;
                goto done;
            }
            for (; decpt > 0; decpt--)
                *b++ = '0';
            *b = '\0';
        }
    }

done:
    freedtoa(s0);
    return b;
}

extern "C" char* add_nanbits_D2A(char* b, size_t blen, ULong* bits, int nb)
{
    static const char hex[] = "0123456789abcdef";
    int i, j, k;
    ULong x;
    char *b0, *rv;

    while (nb > 0 && bits[nb - 1] == 0)
        --nb;
    if (nb <= 0)
        return b;

    x = bits[nb - 1];
    k = 0;
    do
    {
        x >>= 4;
        k++;
    }
    while (x != 0);

    j = (nb - 1) * 8 + k;
    if ((size_t)(j + 3) > blen)
        return b;

    b0 = b + j + 1;
    rv = b0 + 1;
    *rv = '\0';
    *b0-- = ')';

    for (i = 0; i < nb - 1; i++)
    {
        x = bits[i];
        *b0-- = hex[x & 0xf];
        *b0-- = hex[(x >> 4) & 0xf];
        *b0-- = hex[(x >> 8) & 0xf];
        *b0-- = hex[(x >> 12) & 0xf];
        *b0-- = hex[(x >> 16) & 0xf];
        *b0-- = hex[(x >> 20) & 0xf];
        *b0-- = hex[(x >> 24) & 0xf];
        *b0-- = hex[(x >> 28) & 0xf];
    }

    x = bits[nb - 1];
    do
    {
        *b0-- = hex[x & 0xf];
        x >>= 4;
    }
    while (x != 0);
    *b0 = '(';
    return rv;
}
