/* libgcc fp-bit.c (soft float), L_si_to_df: __floatsidf. */
#include "FpBit.h"

#define FRACBITS 52
#define NGARDS 8
#define IMPLICIT_1 ((UDItype)1 << (FRACBITS + NGARDS))
#define MAX_SI_INT 0x7fffffff

/* @implements 0x164d58 us __floatsidf
   WHAT IT DOES: Converts an int to a double.
   HOW: builds the unpacked number: zero, or the magnitude (minint is returned as the constant -2^31) shifted up until its top bit is the implicit one, with the exponent lowered to match; then packs it.
   WAITS: no
   entry: arg_a; exit: the double */
double __floatsidf(int arg_a)
{
    fp_number_type in;

    in.class = CLASS_NUMBER;
    in.sign = arg_a < 0;
    if (!arg_a) {
        in.class = CLASS_ZERO;
    } else {
        in.normal_exp = FRACBITS + NGARDS;
        if (in.sign) {
            /* Special case for minint, since there is no +ve integer
               representation for it */
            if (arg_a == (-1 - 0x7fffffff)) {
                return (double)(-MAX_SI_INT - 1);
            }
            in.fraction.ll = (-arg_a);
        } else
            in.fraction.ll = arg_a;

        while (in.fraction.ll < IMPLICIT_1) {
            in.fraction.ll <<= 1;
            in.normal_exp -= 1;
        }
    }
    return __pack_d(&in);
}
