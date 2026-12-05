/* libgcc fp-bit.c (soft float), L_addsub_df: _fpadd_parts, __adddf3, __subdf3. */
#include "FpBit.h"

#define FRACBITS 52
#define NGARDS 8
#define FRAC_NBITS 64
#define IMPLICIT_1 ((UDItype)1 << (FRACBITS + NGARDS))
#define IMPLICIT_2 ((UDItype)1 << (FRACBITS + NGARDS + 1))
typedef UDItype fractype;
typedef long long intfrac;

static inline int isnan(fp_number_type *x)
{
    return x->class == CLASS_SNAN || x->class == CLASS_QNAN;
}

static inline int isinf(fp_number_type *x)
{
    return x->class == CLASS_INFINITY;
}

static inline int iszero(fp_number_type *x)
{
    return x->class == CLASS_ZERO;
}

/* Shift right by one, keeping the lost bit as a sticky bit. */
#define LSHIFT(a) \
    { \
        a = (a & 1) | (a >> 1); \
    }

extern const fp_number_type __thenan_df;

static inline fp_number_type *makenan(void)
{
    return (fp_number_type *)&__thenan_df;
}

/* @implements 0x164068 us _fpadd_parts
   WHAT IT DOES: Adds two unpacked doubles.
   HOW: NaNs and infinities first (opposite infinities give the NaN constant), then zeros; the smaller exponent's fraction is shifted down (sticky) to the larger; equal signs add the fractions, unequal signs subtract and renormalise; a carry shifts the sum down one bit.
   WAITS: no
   entry: a, b, tmp; exit: pointer to the result (a, b or tmp) */
static fp_number_type *_fpadd_parts(fp_number_type *a, fp_number_type *b, fp_number_type *tmp)
{
    intfrac tfraction;

    /* Put commonly used fields in local variables.  */
    int a_normal_exp;
    int b_normal_exp;
    fractype a_fraction;
    fractype b_fraction;

    if (isnan(a))
        return a;
    if (isnan(b))
        return b;
    if (isinf(a)) {
        /* Adding infinities with opposite signs yields a NaN.  */
        if (isinf(b) && a->sign != b->sign)
            return makenan();
        return a;
    }
    if (isinf(b)) {
        return b;
    }
    if (iszero(b)) {
        if (iszero(a)) {
            *tmp = *a;
            tmp->sign = a->sign & b->sign;
            return tmp;
        }
        return a;
    }
    if (iszero(a)) {
        return b;
    }

    /* Got two numbers. shift the smaller and increment the exponent till
       they're the same */
    {
        int diff;

        a_normal_exp = a->normal_exp;
        b_normal_exp = b->normal_exp;
        a_fraction = a->fraction.ll;
        b_fraction = b->fraction.ll;

        diff = a_normal_exp - b_normal_exp;

        if (diff < 0)
            diff = -diff;
        if (diff < FRAC_NBITS) {
            /* ??? This does shifts one bit at a time.  Optimize.  */
            while (a_normal_exp > b_normal_exp) {
                b_normal_exp++;
                LSHIFT(b_fraction);
            }
            while (b_normal_exp > a_normal_exp) {
                a_normal_exp++;
                LSHIFT(a_fraction);
            }
        } else {
            /* Somethings's up.. choose the biggest */
            if (a_normal_exp > b_normal_exp) {
                b_normal_exp = a_normal_exp;
                b_fraction = 0;
            } else {
                a_normal_exp = b_normal_exp;
                a_fraction = 0;
            }
        }
    }

    if (a->sign != b->sign) {
        if (a->sign) {
            tfraction = -a_fraction + b_fraction;
        } else {
            tfraction = a_fraction - b_fraction;
        }
        if (tfraction >= 0) {
            tmp->sign = 0;
            tmp->normal_exp = a_normal_exp;
            tmp->fraction.ll = tfraction;
        } else {
            tmp->sign = 1;
            tmp->normal_exp = a_normal_exp;
            tmp->fraction.ll = -tfraction;
        }
        /* and renormalize it */

        while (tmp->fraction.ll < IMPLICIT_1 && tmp->fraction.ll) {
            tmp->fraction.ll <<= 1;
            tmp->normal_exp--;
        }
    } else {
        tmp->sign = a->sign;
        tmp->normal_exp = a_normal_exp;
        tmp->fraction.ll = a_fraction + b_fraction;
    }
    tmp->class = CLASS_NUMBER;
    /* Now the fraction is added, we have to shift down to renormalize the
       number */

    if (tmp->fraction.ll >= IMPLICIT_2) {
        LSHIFT(tmp->fraction.ll);
        tmp->normal_exp++;
    }
    return tmp;
}

/* @implements 0x1643b0 us __adddf3
   WHAT IT DOES: Adds two doubles.
   HOW: unpacks both, adds the unpacked numbers and packs the result.
   WAITS: no
   entry: arg_a, arg_b; exit: the sum */
double __adddf3(double arg_a, double arg_b)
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

    res = _fpadd_parts(&a, &b, &tmp);

    return __pack_d(res);
}

/* @implements 0x164418 us __subdf3
   WHAT IT DOES: Subtracts two doubles.
   HOW: unpacks both, flips the sign of the second, adds the unpacked numbers and packs the result.
   WAITS: no
   entry: arg_a, arg_b; exit: the difference */
double __subdf3(double arg_a, double arg_b)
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

    b.sign ^= 1;

    res = _fpadd_parts(&a, &b, &tmp);

    return __pack_d(res);
}
