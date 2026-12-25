// ============================================================================
// Files/Javascript/misc.cpp
// David M. Gay gdtoa arbitrary-precision Bigint allocator, arithmetic,
// double conversion, and power-of-10 constant tables.
// ============================================================================

#include "Files/Javascript/gdtoaimp.h"

static Bigint* freelist[GDTOA_KMAX + 1];
static double  private_mem[GDTOA_PRIVATE_DBL];
static double* pmem_next = private_mem;
static Bigint* p5s;

extern "C" Bigint* Balloc_D2A(int k)
{
    int x;
    Bigint* rv;
    unsigned int len;

    if (k <= GDTOA_KMAX && (rv = freelist[k]) != NULL)
    {
        freelist[k] = rv->next;
    }
    else
    {
        x = 1 << k;
        len = (unsigned int)((sizeof(Bigint) + (size_t)(x - 1) * sizeof(ULong) + sizeof(double) - 1) / sizeof(double));
        if (k <= GDTOA_KMAX && (size_t)(pmem_next - private_mem) + len <= GDTOA_PRIVATE_DBL)
        {
            rv = (Bigint*)pmem_next;
            pmem_next += len;
        }
        else
        {
            rv = (Bigint*)malloc(len * sizeof(double));
        }
        rv->k = k;
        rv->maxwds = x;
    }
    rv->sign = rv->wds = 0;
    return rv;
}

extern "C" void Bfree_D2A(Bigint* v)
{
    if (v != NULL)
    {
        if (v->k > GDTOA_KMAX)
        {
            free((void*)v);
        }
        else
        {
            v->next = freelist[v->k];
            freelist[v->k] = v;
        }
    }
}

extern "C" int lo0bits_D2A(ULong* y)
{
    int k;
    ULong x = *y;

    if (x & 7)
    {
        if (x & 1)
            return 0;
        if (x & 2)
        {
            *y = x >> 1;
            return 1;
        }
        *y = x >> 2;
        return 2;
    }
    k = 0;
    if (!(x & 0xffff))
    {
        k = 16;
        x >>= 16;
    }
    if (!(x & 0xff))
    {
        k += 8;
        x >>= 8;
    }
    if (!(x & 0xf))
    {
        k += 4;
        x >>= 4;
    }
    if (!(x & 0x3))
    {
        k += 2;
        x >>= 2;
    }
    if (!(x & 1))
    {
        k++;
        x >>= 1;
        if (!x)
            return 32;
    }
    *y = x;
    return k;
}

extern "C" Bigint* multadd_D2A(Bigint* b, int m, int a)
{
    int i, wds;
    ULong* x;
    ULLong carry, y;
    Bigint* b1;

    wds = b->wds;
    x = b->x;
    i = 0;
    carry = (ULLong)(long long)a;
    do
    {
        y = (ULLong)(long long)m * (ULLong)(*x) + carry;
        carry = y >> 32;
        *x++ = (ULong)(y & 0xffffffffU);
    }
    while (++i < wds);

    if (carry)
    {
        if (wds >= b->maxwds)
        {
            b1 = Balloc_D2A(b->k + 1);
            GDTOA_BCOPY(b1, b);
            Bfree_D2A(b);
            b = b1;
        }
        b->x[wds++] = (ULong)carry;
        b->wds = wds;
    }
    return b;
}

extern "C" int hi0bits_D2A(ULong x)
{
    int k = 0;

    if (!(x & 0xffff0000U))
    {
        k = 16;
        x <<= 16;
    }
    if (!(x & 0xff000000U))
    {
        k += 8;
        x <<= 8;
    }
    if (!(x & 0xf0000000U))
    {
        k += 4;
        x <<= 4;
    }
    if (!(x & 0xc0000000U))
    {
        k += 2;
        x <<= 2;
    }
    if (!(x & 0x80000000U))
    {
        k++;
        if (!(x & 0x40000000U))
            return 32;
    }
    return k;
}

extern "C" Bigint* i2b_D2A(int i)
{
    Bigint* b = Balloc_D2A(1);
    b->x[0] = (ULong)i;
    b->wds = 1;
    return b;
}

extern "C" Bigint* mult_D2A(Bigint* a, Bigint* b)
{
    Bigint* c;
    int k, wa, wb, wc;
    ULong *x, *xa, *xae, *xb, *xbe, *xc, *xc0;
    ULong y;
    ULLong carry, z;

    if (a->wds < b->wds)
    {
        c = a;
        a = b;
        b = c;
    }
    k = a->k;
    wa = a->wds;
    wb = b->wds;
    wc = wa + wb;
    if (wc > a->maxwds)
        k++;
    c = Balloc_D2A(k);
    for (x = c->x, xa = x + wc; x < xa; x++)
        *x = 0;
    xa = a->x;
    xae = xa + wa;
    xb = b->x;
    xbe = xb + wb;
    xc0 = c->x;
    for (; xb < xbe; xc0++)
    {
        if ((y = *xb++) != 0)
        {
            x = xa;
            xc = xc0;
            carry = 0;
            do
            {
                z = (ULLong)(*x++) * (ULLong)y + (ULLong)(*xc) + carry;
                carry = z >> 32;
                *xc++ = (ULong)(z & 0xffffffffU);
            }
            while (x < xae);
            *xc = (ULong)carry;
        }
    }
    for (xc0 = c->x + wc, xc = xc0; wc > 0 && !*--xc; --wc)
    {
    }
    c->wds = wc;
    return c;
}

extern "C" Bigint* pow5mult_D2A(Bigint* b, int k)
{
    Bigint *b1, *p5, *p51;
    int i;
    static const int p05[3] = { 5, 25, 125 };

    if ((i = k & 3) != 0)
        b = multadd_D2A(b, p05[i - 1], 0);

    if (!(k >>= 2))
        return b;
    p5 = p5s;
    if (p5 == NULL)
    {
        p5 = p5s = i2b_D2A(625);
        p5->next = NULL;
    }
    for (;;)
    {
        if (k & 1)
        {
            b1 = mult_D2A(b, p5);
            Bfree_D2A(b);
            b = b1;
        }
        if (!(k >>= 1))
            break;
        if ((p51 = p5->next) == NULL)
        {
            p51 = p5->next = mult_D2A(p5, p5);
            p51->next = NULL;
        }
        p5 = p51;
    }
    return b;
}

extern "C" Bigint* lshift_D2A(Bigint* b, int k)
{
    int i, k1, n, n1;
    Bigint* b1;
    ULong *x, *x1, *xe, z;

    n = k >> 5;
    k1 = b->k;
    n1 = n + b->wds + 1;
    for (i = b->maxwds; n1 > i; i <<= 1)
        k1++;
    b1 = Balloc_D2A(k1);
    x1 = b1->x;
    for (i = 0; i < n; i++)
        *x1++ = 0;
    x = b->x;
    xe = x + b->wds;
    if (k &= 0x1f)
    {
        k1 = 32 - k;
        z = 0;
        do
        {
            *x1++ = (*x << k) | z;
            z = *x++ >> k1;
        }
        while (x < xe);
        if ((*x1 = z) != 0)
            ++n1;
    }
    else
    {
        do
        {
            *x1++ = *x++;
        }
        while (x < xe);
    }
    b1->wds = n1 - 1;
    Bfree_D2A(b);
    return b1;
}

extern "C" int cmp_D2A(Bigint* a, Bigint* b)
{
    ULong *xa, *xa0, *xb, *xb0;
    int i, j;

    i = a->wds;
    j = b->wds;
    if (i -= j)
        return i;
    xa0 = a->x;
    xa = xa0 + j;
    xb0 = b->x;
    xb = xb0 + j;
    for (;;)
    {
        if (*--xa != *--xb)
            return *xa < *xb ? -1 : 1;
        if (xa <= xa0)
            break;
    }
    return 0;
}

extern "C" Bigint* diff_D2A(Bigint* a, Bigint* b)
{
    Bigint* c;
    int i, wa, wb;
    ULong *xa, *xae, *xb, *xbe, *xc;
    ULLong borrow, y;

    i = cmp_D2A(a, b);
    if (!i)
    {
        c = Balloc_D2A(0);
        c->wds = 1;
        c->x[0] = 0;
        return c;
    }
    if (i < 0)
    {
        c = a;
        a = b;
        b = c;
        i = 1;
    }
    else
    {
        i = 0;
    }
    c = Balloc_D2A(a->k);
    c->sign = i;
    wa = a->wds;
    xa = a->x;
    xae = xa + wa;
    wb = b->wds;
    xb = b->x;
    xbe = xb + wb;
    xc = c->x;
    borrow = 0;
    do
    {
        y = (ULLong)(*xa++) - (ULLong)(*xb++) - borrow;
        borrow = (y >> 32) & 1U;
        *xc++ = (ULong)(y & 0xffffffffU);
    }
    while (xb < xbe);
    while (xa < xae)
    {
        y = (ULLong)(*xa++) - borrow;
        borrow = (y >> 32) & 1U;
        *xc++ = (ULong)(y & 0xffffffffU);
    }
    while (!*--xc)
        wa--;
    c->wds = wa;
    return c;
}

extern "C" double b2d_D2A(Bigint* a, int* e)
{
    ULong *xa, *xa0, w, y, z;
    int k;
    U d;

    xa0 = a->x;
    xa = xa0 + a->wds;
    y = *--xa;
    k = hi0bits_D2A(y);
    *e = 32 - k;
    if (k < GDTOA_EBITS)
    {
        gdtoa_word0(&d) = GDTOA_EXP_1 | (y >> (GDTOA_EBITS - k));
        w = xa > xa0 ? *--xa : 0;
        gdtoa_word1(&d) = (y << ((32 - GDTOA_EBITS) + k)) | (w >> (GDTOA_EBITS - k));
        return gdtoa_dval(&d);
    }
    z = xa > xa0 ? *--xa : 0;
    if (k -= GDTOA_EBITS)
    {
        gdtoa_word0(&d) = GDTOA_EXP_1 | (y << k) | (z >> (32 - k));
        y = xa > xa0 ? *--xa : 0;
        gdtoa_word1(&d) = (z << k) | (y >> (32 - k));
    }
    else
    {
        gdtoa_word0(&d) = GDTOA_EXP_1 | y;
        gdtoa_word1(&d) = z;
    }
    return gdtoa_dval(&d);
}

extern "C" Bigint* d2b_D2A(double dd, int* e, int* bits)
{
    Bigint* b;
    int de, i, k;
    ULong *x, y, z;
    U d;

    d.d = dd;
    b = Balloc_D2A(1);
    x = b->x;

    z = gdtoa_word0(&d) & GDTOA_FRAC_MASK;
    gdtoa_word0(&d) &= 0x7fffffffU;
    if ((de = (int)(gdtoa_word0(&d) >> GDTOA_EXP_SHIFT)) != 0)
        z |= GDTOA_EXP_MSK1;

    if ((y = gdtoa_word1(&d)) != 0)
    {
        if ((k = lo0bits_D2A(&y)) != 0)
        {
            x[0] = y | (z << (32 - k));
            z >>= k;
        }
        else
        {
            x[0] = y;
        }
        i = b->wds = (x[1] = z) != 0 ? 2 : 1;
    }
    else
    {
        k = lo0bits_D2A(&z);
        x[0] = z;
        i = b->wds = 1;
        k += 32;
    }
    if (de)
    {
        *e = de - GDTOA_BIAS - (GDTOA_PREC - 1) + k;
        *bits = GDTOA_PREC - k;
    }
    else
    {
        *e = de - GDTOA_BIAS - (GDTOA_PREC - 1) + 1 + k;
        *bits = 32 * i - hi0bits_D2A(x[i - 1]);
    }
    return b;
}

extern "C" {
const double bigtens_D2A[5] = {
    1e16, 1e32, 1e64, 1e128, 1e256
};

const double tinytens_D2A[5] = {
    1e-16, 1e-32, 1e-64, 1e-128, 1e-256
};

const double tens_D2A[23] = {
    1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,
    1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19,
    1e20, 1e21, 1e22
};
}

extern "C" char* strcp_D2A(char* a, const char* b)
{
    while ((*a = *b++) != '\0')
        a++;
    return a;
}
