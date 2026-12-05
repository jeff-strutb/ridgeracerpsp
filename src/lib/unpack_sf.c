/* libgcc fp-bit.c (soft float), L_unpack_sf: __unpack_f. */
#include "FpBit.h"

#define FRACBITS 23
#define NGARDS 7
#define EXPBIAS 127
#define EXPMAX 0xff
#define IMPLICIT_1 ((USItype)1 << (FRACBITS + NGARDS))
#define QUIET_NAN 0x100000L
#define EXP_BIAS EXPBIAS

typedef union {
    float value;
    USItype value_raw;
    struct {
        USItype fraction : 23;
        unsigned int exp : 8;
        unsigned int sign : 1;
    } bits;
} SF_union_type;

/* @implements 0x168d44 us __unpack_f
   WHAT IT DOES: Splits a float into class, sign, exponent and a fraction with seven guard bits.
   HOW: exponent 0 is zero or a denormal (normalised by shifting), the maximum exponent is infinity or a NaN (quiet when the top fraction bit is set), anything else gets the implicit leading one.
   WAITS: no
   entry: src, dst; exit: dst filled */
void __unpack_f(void *src, sf_number_type *dst)
{
    SF_union_type *s = (SF_union_type *)src;
    USItype fraction;
    int exp;
    int sign;

    fraction = s->bits.fraction;
    exp = s->bits.exp;
    sign = s->bits.sign;

    dst->sign = sign;
    if (exp == 0) {
        /* Hmm.  Looks like 0 */
        if (fraction == 0) {
            /* tastes like zero */
            dst->class = CLASS_ZERO;
        } else {
            /* Zero exponent with non zero fraction - it's denormalized,
               so there isn't a leading implicit one - we'll shift it so
               it gets one.  */
            dst->normal_exp = exp - EXP_BIAS + 1;
            fraction <<= NGARDS;

            dst->class = CLASS_NUMBER;
            while (fraction < IMPLICIT_1) {
                fraction <<= 1;
                dst->normal_exp--;
            }
            dst->fraction.ll = fraction;
        }
    } else if (exp == EXPMAX) {
        /* Huge exponent*/
        if (fraction == 0) {
            /* Attached to a zero fraction - means infinity */
            dst->class = CLASS_INFINITY;
        } else {
            /* Nonzero fraction, means nan */
            if (fraction & QUIET_NAN) {
                dst->class = CLASS_QNAN;
            } else {
                dst->class = CLASS_SNAN;
            }
            /* Keep the fraction part as the nan number */
            dst->fraction.ll = fraction;
        }
    } else {
        /* Nothing strange about this number */
        dst->normal_exp = exp - EXP_BIAS;
        dst->class = CLASS_NUMBER;
        dst->fraction.ll = (fraction << NGARDS) | IMPLICIT_1;
    }
}
