// ============================================================================
// Files/Javascript/gmisc.cpp
// David M. Gay gdtoa Bigint right-shift and trailing-zero bit helpers.
// ============================================================================

#include "Files/Javascript/gdtoaimp.h"

extern "C" void rshift_D2A(Bigint* b, int k)
{
    ULong *x, *x1, *xe, y;
    int n;

    x = x1 = b->x;
    n = k >> 5;
    if (n < b->wds)
    {
        xe = x + b->wds;
        x += n;
        if (k &= GDTOA_KMASK)
        {
            n = GDTOA_ULBITS - k;
            y = *x++ >> k;
            while (x < xe)
            {
                *x1++ = (y | (*x << n)) & GDTOA_ALL_ON;
                y = *x++ >> k;
            }
            if ((*x1 = y) != 0)
                x1++;
        }
        else
        {
            while (x < xe)
                *x1++ = *x++;
        }
    }
    if ((b->wds = (int)(x1 - b->x)) == 0)
        b->x[0] = 0;
}

extern "C" int trailz_D2A(Bigint* b)
{
    ULong L, *x, *xe;
    int n = 0;

    x = b->x;
    xe = x + b->wds;
    for (n = 0; x < xe && !*x; x++)
        n += GDTOA_ULBITS;
    if (x < xe)
    {
        L = *x;
        n += lo0bits_D2A(&L);
    }
    return n;
}
