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
        USItype nl = a->fraction.ll & (((fractype)1 << (FRAC_NBITS / 2)) - 1);
        USItype nh = a->fraction.ll >> (FRAC_NBITS / 2);
        USItype ml = b->fraction.ll & (((fractype)1 << (FRAC_NBITS / 2)) - 1);
        USItype mh = b->fraction.ll >> (FRAC_NBITS / 2);
        fractype pp_ll = (fractype)ml * nl;
        fractype pp_hl = (fractype)mh * nl;
        fractype pp_lh = (fractype)ml * nh;
        fractype pp_hh = (fractype)mh * nh;
        fractype res2 = 0;
        fractype res0 = 0;
        fractype res1 = 0;
        fractype ps_hh__ = pp_hl + pp_lh;
        if (ps_hh__ < pp_hl)
            res2 += (fractype)1 << (FRAC_NBITS / 2);
        pp_hl = (fractype)ps_hh__ << (FRAC_NBITS / 2);
        pp_lh = (fractype)ps_hh__ >> (FRAC_NBITS / 2);
        res0 = pp_ll + pp_hl;
        if (res0 < pp_ll)
            res2++;
        res2 += (ps_hh__ >> (FRAC_NBITS / 2)) + pp_hh;
        high = res2;
        low = res0;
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
   NOTE: size is exact (888); 6 of 222 words differ, both register choices in the normalise step: the carry of the res0 = pp_ll + pp_hl add is formed in v1 here and a1 in retail (0x1645+0x18c, 0x194), and the hoisted FRACHIGH constant gets s2:s3 here and t8:t9 in retail (0x220, 0x224, 0x264, 0x268; in the global-alloc dump both pseudos' ranges do not overlap t8:t9, cause not found). The multiply is gcc 3.3.3 fp-bit.c's ps_hh__ form; _fpmul_parts must be inlined at retail but is too big for the default inline limit (-Winline: inlining failed), so it is always_inline here.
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
