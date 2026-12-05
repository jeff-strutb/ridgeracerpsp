/* libgcc fp-bit.c (soft float), L_sf_to_df: __extendsfdf2. */
#include "FpBit.h"

#define F_D_BITOFF 30

/* @implements 0x16401c us __extendsfdf2
   WHAT IT DOES: Converts a float to a double.
   HOW: unpacks the float and builds the double from the same class, sign and exponent with the fraction shifted up by the difference of the fraction widths.
   WAITS: no
   entry: arg_a; exit: the double */
double __extendsfdf2(float arg_a)
{
    sf_number_type in;
    SFLO_union_type au;

    au.value = arg_a;
    __unpack_f(&au, &in);

    return __make_dp(in.class, in.sign, in.normal_exp, ((UDItype)in.fraction.ll) << F_D_BITOFF);
}
