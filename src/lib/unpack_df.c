/* libgcc fp-bit.c (soft float), L_unpack_df: __unpack_d. */
#include "FpBit.h"

#define FRACBITS 52
#define NGARDS 8
#define EXPBIAS 1023
#define EXPMAX 0x7ff
#define IMPLICIT_1 ((UDItype)1 << (FRACBITS + NGARDS))
#define QUIET_NAN ((UDItype)1 << (FRACBITS - 1))
#define EXP_BIAS EXPBIAS

typedef union {
    double value;
    UDItype value_raw;
    struct {
        UDItype fraction : 52;
        unsigned int exp : 11;
        unsigned int sign : 1;
    } bits;
    unsigned int words[4];
} DF_union_type;

/* @implements 0x1690dc us __unpack_d
   WHAT IT DOES: Splits a double into class, sign, exponent and a fraction with eight guard bits.
   HOW: exponent 0 is zero or a denormal (normalised by shifting), the maximum exponent is infinity or a NaN (quiet when the top fraction bit is set), anything else gets the implicit leading one.
   WAITS: no
   entry: src, dst; exit: dst filled */
void __unpack_d(FLO_union_type *src, fp_number_type *dst)
{
    DF_union_type *s = (DF_union_type *)src;
    UDItype fraction;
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
