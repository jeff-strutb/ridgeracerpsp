/* libgcc fp-bit.c (soft float), L_make_df: __make_dp. */
#include "FpBit.h"

/* @implements 0x164f48 us __make_dp
   WHAT IT DOES: Builds a double from its unpacked parts.
   HOW: fills an unpacked number with class, sign, exponent and 64 bit fraction and packs it.
   WAITS: no
   entry: class, sign, exp, frac; exit: the double */
double __make_dp(fp_class_type class, int sign, int exp, UDItype frac)
{
    fp_number_type in;

    in.class = class;
    in.sign = sign;
    in.normal_exp = exp;
    in.fraction.ll = frac;
    return __pack_d(&in);
}
