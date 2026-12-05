/* libgcc fp-bit.c (soft float), L_div_df: _fpdiv_parts (inlined) and __divdf3. */
#include "FpBit.h"

#define FRACBITS 52
#define NGARDS 8
#define GARDROUND 0x7f
#define GARDMASK 0xff
#define GARDMSB 0x80
#define IMPLICIT_1 ((UDItype)1 << (FRACBITS + NGARDS))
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

/* Retail has it inlined, but the 3.3 inliner refuses it at the default limit (-Winline: inlining failed). */
static inline __attribute__((always_inline)) fp_number_type *_fpdiv_parts(fp_number_type *a, fp_number_type *b)
{
    fractype bit;
    fractype numerator;
    fractype denominator;
    fractype quotient;

    if (isnan(a)) {
        return a;
    }
    if (isnan(b)) {
        return b;
    }

    a->sign = a->sign ^ b->sign;

    if (isinf(a) || iszero(a)) {
        if (a->class == b->class)
            return makenan();
        return a;
    }

    if (isinf(b)) {
        a->fraction.ll = 0;
        a->normal_exp = 0;
        return a;
    }
    if (iszero(b)) {
        a->class = CLASS_INFINITY;
        return a;
    }

    {
        a->normal_exp = a->normal_exp - b->normal_exp;
        numerator = a->fraction.ll;
        denominator = b->fraction.ll;

        if (numerator < denominator) {
            /* Fraction will be less than 1.0 */
            numerator *= 2;
            a->normal_exp--;
        }
        bit = IMPLICIT_1;
        quotient = 0;
        /* ??? Does divide one bit at a time.  Optimize.  */
        while (bit) {
            if (numerator >= denominator) {
                quotient |= bit;
                numerator -= denominator;
            }
            bit >>= 1;
            numerator *= 2;
        }

        if ((quotient & GARDMASK) == GARDMSB) {
            if (quotient & (1 << NGARDS)) {
                /* half way, so round to even */
                quotient += GARDROUND + 1;
            } else if (numerator) {
                /* but we really weren't half way, more bits exist */
                quotient += GARDROUND + 1;
            }
        }

        a->fraction.ll = quotient;
        return a;
    }
}

/* @implements 0x164804 us __divdf3
   WHAT IT DOES: Divides two doubles.
   HOW: unpacks both, divides the 64 bit fractions one bit at a time with round to even, and packs the result.
   WAITS: no
   entry: arg_a, arg_b; exit: the quotient */
double __divdf3(double arg_a, double arg_b)
{
    fp_number_type a;
    fp_number_type b;
    fp_number_type *res;
    FLO_union_type au, bu;

    au.value = arg_a;
    bu.value = arg_b;

    __unpack_d(&au, &a);
    __unpack_d(&bu, &b);

    res = _fpdiv_parts(&a, &b);

    return __pack_d(res);
}
