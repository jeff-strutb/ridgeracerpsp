/* libgcc fp-bit.c (soft float), L_make_sf: __make_fp. */
#include "FpBit.h"

/* @implements 0x168e10 us __make_fp
   WHAT IT DOES: Builds a float from its unpacked parts.
   HOW: fills an unpacked number with class, sign, exponent and 32 bit fraction and packs it.
   WAITS: no
   entry: class, sign, exp, frac; exit: the float */
float __make_fp(fp_class_type class, unsigned int sign, int exp, USItype frac)
{
    sf_number_type in;

    in.class = class;
    in.sign = sign;
    in.normal_exp = exp;
    in.fraction.ll = frac;
    return __pack_f(&in);
}
