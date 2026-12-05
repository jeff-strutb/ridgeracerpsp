/* newlib libm sf_fabs.o: fabsf (fdlibm, single precision). */
#include "Fdlibm.h"

/* @implements 0x1256b4 us fabsf
   WHAT IT DOES: Absolute value of a float.
   HOW: clears the sign bit of the float word.
   WAITS: no
   entry: x; exit: |x| */
float fabsf(float x)
{
    __uint32_t ix;
    GET_FLOAT_WORD(ix, x);
    SET_FLOAT_WORD(x, ix & 0x7fffffff);
    return x;
}
