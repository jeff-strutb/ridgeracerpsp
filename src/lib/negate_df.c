/* libgcc fp-bit.c (soft float), L_negate_df: __negdf2. */
#include "FpBit.h"

static inline void flip_sign(fp_number_type *x)
{
    x->sign = !x->sign;
}

/* @implements 0x164f04 us __negdf2
   WHAT IT DOES: Negates a double.
   HOW: unpacks it, flips the sign of the unpacked number, packs it again.
   WAITS: no
   entry: arg_a; exit: -arg_a */
double __negdf2(double arg_a)
{
    fp_number_type a;
    FLO_union_type au;

    au.value = arg_a;
    __unpack_d(&au, &a);
    flip_sign(&a);
    return __pack_d(&a);
}
