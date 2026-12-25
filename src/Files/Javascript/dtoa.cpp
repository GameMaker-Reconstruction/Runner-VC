// ============================================================================
// Files/Javascript/dtoa.cpp
// David M. Gay general binary-to-decimal conversion (gdtoa).
// ============================================================================

#include "Files/Javascript/gdtoaimp.h"

static Bigint* bitstob(ULong* bits, int nbits, int* bbits)
{
    int i, k;
    Bigint* b;
    ULong *be, *x, *x0;

    i = GDTOA_ULBITS;
    k = 0;
    while (i < nbits)
    {
        i <<= 1;
        k++;
    }
    b = Balloc_D2A(k);
    be = bits + ((nbits - 1) >> 5);
    x = x0 = b->x;
    do
    {
        *x++ = *bits & GDTOA_ALL_ON;
    }
    while (++bits <= be);
    i = (int)(x - x0);
    while (!x0[--i])
    {
        if (!i)
        {
            b->wds = 0;
            *bbits = 0;
            return b;
        }
    }
    b->wds = i + 1;
    *bbits = i * GDTOA_ULBITS + 32 - hi0bits_D2A(b->x[i]);
    return b;
}

char* gdtoa(FPI* fpi, int be, ULong* bits, int* kindp, int mode, int ndigits, int* decpt, char** rve)
{
    int bbits, b2, b5, be0, dig, i, ieps, ilim, ilim0, ilim1, inex;
    int j, j1, k, k0, k_check, kind, leftright, m2, m5, nbits;
    int rdir, s2, s5, spec_case, try_quick;
    Long L;
    Bigint *b, *b1, *delta, *mlo, *mhi, *mhi1, *S;
    double d2, ds;
    char *s, *s0;
    U d, eps;

    if (dtoa_result_D2A != NULL)
    {
        freedtoa(dtoa_result_D2A);
        dtoa_result_D2A = NULL;
    }

    inex = 0;
    kind = *kindp &= ~STRTOG_Inexact;
    switch (kind & STRTOG_Retmask)
    {
        case STRTOG_Zero:
            goto ret_zero;
        case STRTOG_Normal:
        case STRTOG_Denormal:
            break;
        case STRTOG_Infinite:
            *decpt = -32768;
            return nrv_alloc_D2A((char*)"Infinity", rve, 8);
        case STRTOG_NaN:
            *decpt = -32768;
            return nrv_alloc_D2A((char*)"NaN", rve, 3);
        default:
            return NULL;
    }

    b = bitstob(bits, nbits = fpi->nbits, &bbits);
    be0 = be;
    if ((i = trailz_D2A(b)) != 0)
    {
        rshift_D2A(b, i);
        be += i;
        bbits -= i;
    }
    if (!b->wds)
    {
        Bfree_D2A(b);
    ret_zero:
        *decpt = 1;
        return nrv_alloc_D2A((char*)"0", rve, 1);
    }

    gdtoa_dval(&d) = b2d_D2A(b, &i);
    i = be + bbits - 1;
    gdtoa_word0(&d) &= GDTOA_FRAC_MASK1;
    gdtoa_word0(&d) |= GDTOA_EXP_11;

    ds = (gdtoa_dval(&d) - 1.5) * 0.289529654602168 + 0.1760912590558 + i * 0.301029995663981;

    if ((j = i) < 0)
        j = -j;
    if ((j -= 1077) > 0)
        ds += j * 7e-17;

    k = (int)ds;
    if (ds < 0.0 && ds != k)
        k--;
    k_check = 1;
    gdtoa_word0(&d) += (ULong)((be + bbits - 1) << GDTOA_EXP_SHIFT);
    if (k >= 0 && k <= GDTOA_TEN_PMAX)
    {
        if (gdtoa_dval(&d) < tens_D2A[k])
            k--;
        k_check = 0;
    }

    if (be >= 0)
    {
        b2 = be;
        s2 = 0;
    }
    else
    {
        b2 = 0;
        s2 = -be;
    }
    if (k >= 0)
    {
        b5 = 0;
        s5 = k;
        s2 += k;
    }
    else
    {
        b2 -= k;
        b5 = -k;
        s5 = 0;
    }

    if (mode < 0 || mode > 9)
        mode = 0;
    try_quick = 1;
    if (mode > 5)
    {
        mode -= 4;
        try_quick = 0;
    }
    else
    {
        // IEEE double fast-path exponent range guard
        try_quick = ((unsigned int)(be + bbits + 1021) < 0x7f8U) ? 1 : 0;
    }

    leftright = 1;
    ilim = ilim1 = -1;
    switch (mode)
    {
        case 0:
        case 1:
            i = (int)(nbits * 0.30103) + 3;
            ndigits = 0;
            break;
        case 2:
            leftright = 0;
            // fallthrough
        case 4:
            if (ndigits <= 0)
                ndigits = 1;
            ilim = ilim1 = i = ndigits;
            break;
        case 3:
            leftright = 0;
            // fallthrough
        case 5:
            i = ndigits + k + 1;
            ilim = i;
            ilim1 = i - 1;
            if (i <= 0)
                i = 1;
            break;
    }
    s = s0 = rv_alloc_D2A(i);

    if ((rdir = fpi->rounding - 1) != 0)
    {
        if (rdir < 0)
            rdir = 2;
        if (kind & STRTOG_Neg)
            rdir = 3 - rdir;
    }

    if (k == 0 && ilim >= 0 && ilim <= GDTOA_QUICK_MAX && try_quick && !rdir)
    {
        k0 = k;
        ilim0 = ilim;
        ieps = 2;
        i = 0;
        d2 = gdtoa_dval(&d);
        if (k_check && d2 < 1.0 && ilim > 0)
        {
            if (ilim1 <= 0)
                goto fast_failed;
            ilim = ilim1;
            k--;
            d2 *= 10.0;
            ieps++;
        }
        gdtoa_dval(&eps) = ieps * d2 + 7.0;
        gdtoa_word0(&eps) -= (GDTOA_PREC - 1) << GDTOA_EXP_SHIFT;
        if (ilim == 0)
        {
            S = mhi = NULL;
            d2 -= 5.0;
            if (d2 > gdtoa_dval(&eps))
                goto one_digit;
            if (d2 < -gdtoa_dval(&eps))
                goto no_digits;
            goto fast_failed;
        }
        if (leftright)
        {
            gdtoa_dval(&eps) = 0.5 / tens_D2A[ilim - 1] - gdtoa_dval(&eps);
            for (i = 0;;)
            {
                L = (Long)d2;
                d2 -= L;
                *s++ = (char)('0' + (int)L);
                if (d2 < gdtoa_dval(&eps))
                {
                    if (d2 != 0.0)
                        inex = STRTOG_Inexlo;
                    goto ret1;
                }
                if (1.0 - d2 < gdtoa_dval(&eps))
                    goto bump_up;
                if (++i >= ilim)
                    break;
                gdtoa_dval(&eps) *= 10.0;
                d2 *= 10.0;
            }
        }
        else
        {
            gdtoa_dval(&eps) *= tens_D2A[ilim - 1];
            for (i = 1;; i++, d2 *= 10.0)
            {
                if ((L = (Long)d2) != 0)
                    d2 -= L;
                *s++ = (char)('0' + (int)L);
                if (i == ilim)
                {
                    if (d2 > 0.5 + gdtoa_dval(&eps))
                        goto bump_up;
                    else if (d2 < 0.5 - gdtoa_dval(&eps))
                    {
                        if (d2 != 0.0)
                            inex = STRTOG_Inexlo;
                        goto trimzeros;
                    }
                    break;
                }
            }
        }
    fast_failed:
        s = s0;
        k = k0;
        ilim = ilim0;
    }

    // Check for exact integer fast path (be >= 0 && k <= fpi->int_max)
    if (be >= 0 && k <= fpi->int_max)
    {
        ds = tens_D2A[k];
        if (ndigits < 0 && ilim <= 0)
        {
            S = mhi = NULL;
            if (ilim < 0 || gdtoa_dval(&d) <= 5.0 * ds)
                goto no_digits;
            goto one_digit;
        }
        for (i = 1;; i++, gdtoa_dval(&d) *= 10.0)
        {
            L = (Long)(gdtoa_dval(&d) / ds);
            gdtoa_dval(&d) -= L * ds;
            *s++ = (char)('0' + (int)L);
            if (gdtoa_dval(&d) == 0.0)
                break;
            if (i == ilim)
            {
                if (rdir)
                {
                    if (rdir == 2)
                    {
                        inex = STRTOG_Inexlo;
                        goto ret1;
                    }
                    goto bump_up;
                }
                gdtoa_dval(&d) += gdtoa_dval(&d);
                if (gdtoa_dval(&d) > ds || (gdtoa_dval(&d) == ds && (L & 1)))
                {
                bump_up:
                    inex = STRTOG_Inexhi;
                    while (*--s == '9')
                    {
                        if (s == s0)
                        {
                            k++;
                            *s = '0';
                            break;
                        }
                    }
                    ++*s++;
                }
                else
                {
                    inex = STRTOG_Inexlo;
                trimzeros:
                    while (*--s == '0')
                    {
                    }
                    s++;
                }
                break;
            }
        }
        goto ret1;
    }

    m2 = b2;
    m5 = b5;
    mhi = mlo = NULL;
    if (leftright)
    {
        i = nbits - bbits;
        if (be - i++ < fpi->emin && mode != 3 && mode != 5)
        {
            i = be - fpi->emin + 1;
            if (mode >= 2 && ilim > 0 && ilim < i)
                goto small_ilim;
        }
        else if (mode >= 2)
        {
        small_ilim:
            j = ilim - 1;
            if (m5 >= j)
            {
                m5 -= j;
            }
            else
            {
                s5 += j -= m5;
                b5 += j;
                m5 = 0;
            }
            if ((i = ilim) < 0)
            {
                m2 -= i;
                i = 0;
            }
        }
        b2 += i;
        s2 += i;
        mhi = i2b_D2A(1);
    }

    if (m2 > 0 && s2 > 0)
    {
        i = m2 < s2 ? m2 : s2;
        b2 -= i;
        m2 -= i;
        s2 -= i;
    }

    if (b5 > 0)
    {
        if (leftright)
        {
            if (m5 > 0)
            {
                mhi = pow5mult_D2A(mhi, m5);
                b1 = mult_D2A(mhi, b);
                Bfree_D2A(b);
                b = b1;
            }
            if ((j = b5 - m5) != 0)
                b = pow5mult_D2A(b, j);
        }
        else
        {
            b = pow5mult_D2A(b, b5);
        }
    }

    S = i2b_D2A(1);
    if (s5 > 0)
        S = pow5mult_D2A(S, s5);

    spec_case = 0;
    if (mode < 2)
    {
        if (bbits == 1 && be0 > fpi->emin + 1)
        {
            b2++;
            s2++;
            spec_case = 1;
        }
    }

    i = ((s5 ? hi0bits_D2A(S->x[S->wds - 1]) : GDTOA_ULBITS - 1) - s2 - 4) & GDTOA_KMASK;
    m2 += i;
    if ((b2 += i) > 0)
        b = lshift_D2A(b, b2);
    if ((s2 += i) > 0)
        S = lshift_D2A(S, s2);
    if (k_check)
    {
        if (cmp_D2A(b, S) < 0)
        {
            k--;
            b = multadd_D2A(b, 10, 0);
            if (leftright)
                mhi = multadd_D2A(mhi, 10, 0);
            ilim = ilim1;
        }
    }
    if (ilim <= 0 && mode > 2)
    {
        if (ilim < 0 || cmp_D2A(b, S = multadd_D2A(S, 5, 0)) <= 0)
        {
        no_digits:
            k = -1 - ndigits;
            inex = STRTOG_Inexlo;
            goto ret;
        }
    one_digit:
        inex = STRTOG_Inexhi;
        *s++ = '1';
        k++;
        goto ret;
    }

    if (leftright)
    {
        if (m2 > 0)
            mhi = lshift_D2A(mhi, m2);
        mlo = mhi;
        if (spec_case)
        {
            mhi = Balloc_D2A(mhi->k);
            GDTOA_BCOPY(mhi, mlo);
            mhi = lshift_D2A(mhi, 1);
        }

        for (i = 1;; i++)
        {
            dig = quorem_D2A(b, S) + '0';
            j = cmp_D2A(b, mlo);
            delta = diff_D2A(S, mhi);
            j1 = delta->sign ? 1 : cmp_D2A(b, delta);
            Bfree_D2A(delta);

            if (j1 == 0 && !mode && !(bits[0] & 1) && !rdir)
            {
                if (dig == '9')
                    goto round_9_up;
                if (j <= 0)
                {
                    if (b->wds > 1 || b->x[0])
                        inex = STRTOG_Inexlo;
                }
                else
                {
                    dig++;
                    inex = STRTOG_Inexhi;
                }
                *s++ = (char)dig;
                goto ret;
            }
            if (j < 0 || (j == 0 && !mode && !(bits[0] & 1)))
            {
                if (rdir && (b->wds > 1 || b->x[0]))
                {
                    if (rdir == 2)
                    {
                        inex = STRTOG_Inexlo;
                        goto accept;
                    }
                    while (cmp_D2A(S, mhi) > 0)
                    {
                        *s++ = (char)dig;
                        mhi1 = multadd_D2A(mhi, 10, 0);
                        if (mlo == mhi)
                            mlo = mhi1;
                        mhi = mhi1;
                        b = multadd_D2A(b, 10, 0);
                        dig = quorem_D2A(b, S) + '0';
                    }
                    if (dig++ == '9')
                        goto round_9_up;
                    inex = STRTOG_Inexhi;
                    goto accept;
                }
                if (j1 > 0)
                {
                    b = lshift_D2A(b, 1);
                    j1 = cmp_D2A(b, S);
                    if ((j1 > 0 || (j1 == 0 && (dig & 1))) && dig++ == '9')
                        goto round_9_up;
                    inex = STRTOG_Inexhi;
                }
                if (b->wds > 1 || b->x[0])
                    inex = STRTOG_Inexlo;
            accept:
                *s++ = (char)dig;
                goto ret;
            }
            if (j1 > 0 && rdir != 2)
            {
                if (dig == '9')
                {
                round_9_up:
                    *s++ = '9';
                    inex = STRTOG_Inexhi;
                    goto roundoff;
                }
                inex = STRTOG_Inexhi;
                *s++ = (char)(dig + 1);
                goto ret;
            }
            *s++ = (char)dig;
            if (i == ilim)
                break;
            b = multadd_D2A(b, 10, 0);
            if (mlo == mhi)
                mlo = mhi = multadd_D2A(mhi, 10, 0);
            else
            {
                mlo = multadd_D2A(mlo, 10, 0);
                mhi = multadd_D2A(mhi, 10, 0);
            }
        }
    }
    else
    {
        for (i = 1;; i++)
        {
            *s++ = (char)(dig = quorem_D2A(b, S) + '0');
            if (i >= ilim)
                break;
            b = multadd_D2A(b, 10, 0);
        }
    }

    // Round off last digit
    if (rdir)
    {
        if (rdir == 2 || (b->wds <= 1 && !b->x[0]))
            goto chopzeros;
        goto roundoff;
    }
    b = lshift_D2A(b, 1);
    j = cmp_D2A(b, S);
    if (j > 0 || (j == 0 && (dig & 1)))
    {
    roundoff:
        inex = STRTOG_Inexhi;
        while (*--s == '9')
        {
            if (s == s0)
            {
                k++;
                *s++ = '1';
                goto ret;
            }
        }
        ++*s++;
    }
    else
    {
    chopzeros:
        if (b->wds > 1 || b->x[0])
            inex = STRTOG_Inexlo;
        while (*--s == '0')
        {
        }
        s++;
    }

ret:
    Bfree_D2A(S);
    if (mhi != NULL)
    {
        if (mlo != NULL && mlo != mhi)
            Bfree_D2A(mlo);
        Bfree_D2A(mhi);
    }
ret1:
    Bfree_D2A(b);
    *s = '\0';
    *decpt = k + 1;
    if (rve != NULL)
        *rve = s;
    *kindp |= inex;
    return s0;
}
