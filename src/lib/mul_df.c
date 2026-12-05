/* libgcc fp-bit.c (soft float), L_mul_df: _fpmul_parts (inlined) and __muldf3. */
#include "FpBit.h"

#define FRACBITS 52
#define NGARDS 8
#define FRAC_NBITS 64
#define GARDROUND 0x7f
#define GARDMASK 0xff
#define GARDMSB 0x80
#define IMPLICIT_1 ((UDItype)1 << (FRACBITS + NGARDS))
#define IMPLICIT_2 ((UDItype)1 << (FRACBITS + NGARDS + 1))
#define FRACHIGH ((UDItype)1 << (FRAC_NBITS - 1))
typedef UDItype fractype;

#define isnan(x) ((x)->class == CLASS_SNAN || (x)->class == CLASS_QNAN)

static inline int isinf(fp_number_type *x)
{
    return x->class == CLASS_INFINITY;
}

static inline int iszero(fp_number_type *x)
{
    return x->class == CLASS_ZERO;
}

extern const fp_number_type __thenan_df;

static inline fp_number_type *makenan(void)
{
    return (fp_number_type *)&__thenan_df;
}

static inline __attribute__((always_inline)) fp_number_type *_fpmul_parts(fp_number_type *a, fp_number_type *b, fp_number_type *tmp)
{
    fractype low = 0;
    fractype high = 0;

    if (isnan(a)) {
        a->sign = a->sign != b->sign;
        return a;
    }
    if (isnan(b)) {
        b->sign = a->sign != b->sign;
        return b;
    }
    if (isinf(a)) {
        if (iszero(b))
            return makenan();
        a->sign = a->sign != b->sign;
        return a;
    }
    if (isinf(b)) {
        if (iszero(a)) {
            return makenan();
        }
        b->sign = a->sign != b->sign;
        return b;
    }
    if (iszero(a)) {
        a->sign = a->sign != b->sign;
        return a;
    }
    if (iszero(b)) {
        b->sign = a->sign != b->sign;
        return b;
    }

    /* Calculate the mantissa by multiplying both 64bit numbers to get a 128 bit number */
    {
        USItype nl, nh, ml, mh;
        fractype pp_ll, pp_hl, pp_lh, pp_hh;
        fractype res2 = 0;
        fractype res0 = 0;
        fractype res1 = 0;

        nl = a->fraction.ll & (((fractype)1 << (FRAC_NBITS / 2)) - 1);
        nh = a->fraction.ll >> (FRAC_NBITS / 2);
        ml = b->fraction.ll & (((fractype)1 << (FRAC_NBITS / 2)) - 1);
        mh = b->fraction.ll >> (FRAC_NBITS / 2);

        pp_ll = (fractype)ml * nl;
        pp_hl = (fractype)mh * nl;
        pp_lh = (fractype)ml * nh;
        pp_hh = (fractype)mh * nh;

        res0 = pp_ll;
        res1 = pp_hl + pp_lh;
        if (res1 < pp_hl)
            res2 += (fractype)1 << (FRAC_NBITS / 2);
        res0 += (res1 << (FRAC_NBITS / 2));
        if (res0 < (res1 << (FRAC_NBITS / 2)))
            res2++;
        res2 += (res1 >> (FRAC_NBITS / 2)) + pp_hh;
        low = res0;
        high = res2;
    }

    tmp->normal_exp = a->normal_exp + b->normal_exp + FRAC_NBITS - (FRACBITS + NGARDS);
    tmp->sign = a->sign != b->sign;
    while (high >= IMPLICIT_2) {
        tmp->normal_exp++;
        if (high & 1) {
            low >>= 1;
            low |= FRACHIGH;
        }
        high >>= 1;
    }
    while (high < IMPLICIT_1) {
        tmp->normal_exp--;

        high <<= 1;
        if (low & FRACHIGH)
            high |= 1;
        low <<= 1;
    }
    /* rounding is tricky. if we only round if it won't make us round... */
    if ((high & GARDMASK) == GARDMSB) {
        if (high & (1 << NGARDS)) {
            /* half way, so round to even */
            high += GARDROUND + 1;
        } else if (low) {
            /* but we really weren't half way */
            high += GARDROUND + 1;
        }
    }
    tmp->fraction.ll = high;
    tmp->class = CLASS_NUMBER;
    return tmp;
}

/* @draft 0x16448c us __muldf3
   WHAT IT DOES: Multiplies two doubles.
   HOW: unpacks both, multiplies the 64 bit fractions through four 32x32 products, normalises and rounds to even, and packs the result.
   NOTE: 872 bytes against 888, all differences are register choices in the 64 bit multiply: retail keeps res2 in s2:s3 and pp_hh in s4:s5 (it saves s4 and s5 too), here pp_hh gets s2:s3 and res2 gets t8:t9. _fpmul_parts must be inlined at retail but is too big for the default inline limit (-Winline: inlining failed; it takes -finline-limit between 1000 and 100000), so it is always_inline here; cause of the register choice not found.
   WAITS: no
   entry: arg_a, arg_b; exit: the product */
double __muldf3(double arg_a, double arg_b)
{
    fp_number_type a;
    fp_number_type b;
    fp_number_type tmp;
    fp_number_type *res;
    FLO_union_type au, bu;

    au.value = arg_a;
    bu.value = arg_b;

    __unpack_d(&au, &a);
    __unpack_d(&bu, &b);

    res = _fpmul_parts(&a, &b, &tmp);

    return __pack_d(res);
}
