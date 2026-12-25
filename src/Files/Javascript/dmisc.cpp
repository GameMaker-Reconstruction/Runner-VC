// ============================================================================
// Files/Javascript/dmisc.cpp
// David M. Gay gdtoa result string allocator, freedtoa, and Bigint quorem.
// ============================================================================

#include "Files/Javascript/gdtoaimp.h"

extern "C" {
char* dtoa_result_D2A = NULL;
}

extern "C" char* rv_alloc_D2A(int i)
{
    int j, k, *r;

    j = (int)sizeof(ULong);
    for (k = 0; (int)sizeof(Bigint) - (int)sizeof(ULong) - (int)sizeof(int) + j <= i; j <<= 1)
        k++;
    r = (int*)Balloc_D2A(k);
    *r = k;
    return dtoa_result_D2A = (char*)(r + 1);
}

extern "C" char* nrv_alloc_D2A(char* s, char** rve, int n)
{
    char *rv, *t;

    t = rv = rv_alloc_D2A(n);
    while ((*t = *s++) != '\0')
        t++;
    if (rve != NULL)
        *rve = t;
    return rv;
}

void freedtoa(char* s)
{
    Bigint* b = (Bigint*)((int*)s - 1);
    b->maxwds = 1 << (b->k = *(int*)b);
    Bfree_D2A(b);
    if (s == dtoa_result_D2A)
        dtoa_result_D2A = NULL;
}

extern "C" int quorem_D2A(Bigint* b, Bigint* S)
{
    int n;
    ULong *bx, *bxe, q, *sx, *sxe;
    ULLong borrow, carry, y, ys;

    n = S->wds;
    if (b->wds < n)
        return 0;
    sx = S->x;
    sxe = sx + --n;
    bx = b->x;
    bxe = bx + n;
    q = *bxe / (*sxe + 1);
    if (q)
    {
        borrow = 0;
        carry = 0;
        do
        {
            ys = (ULLong)(*sx++) * (ULLong)q + carry;
            carry = ys >> 32;
            y = (ULLong)(*bx) - (ys & 0xffffffffU) - borrow;
            borrow = (y >> 32) & 1U;
            *bx++ = (ULong)(y & 0xffffffffU);
        }
        while (sx <= sxe);
        if (!*bxe)
        {
            bx = b->x;
            while (--bxe > bx && !*bxe)
                --n;
            b->wds = n;
        }
    }
    if (cmp_D2A(b, S) >= 0)
    {
        q++;
        borrow = 0;
        carry = 0;
        bx = b->x;
        sx = S->x;
        do
        {
            ys = (ULLong)(*sx++) + carry;
            carry = ys >> 32;
            y = (ULLong)(*bx) - (ys & 0xffffffffU) - borrow;
            borrow = (y >> 32) & 1U;
            *bx++ = (ULong)(y & 0xffffffffU);
        }
        while (sx <= sxe);
        bx = b->x;
        bxe = bx + n;
        if (!*bxe)
        {
            while (--bxe > bx && !*bxe)
                --n;
            b->wds = n;
        }
    }
    return (int)q;
}
