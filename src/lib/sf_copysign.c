/* newlib sf_copysign.o: copysignf. */
#include "Fdlibm.h"

/* @implements 0x125868 us copysignf
   WHAT IT DOES: x with the sign of y.
   HOW: joins the magnitude bits of x to the sign bit of y.
   WAITS: no
   entry: x, y; exit: copysign(x, y) */
float copysignf(float x, float y)
{
    __uint32_t ix, iy;
    GET_FLOAT_WORD(ix, x);
    GET_FLOAT_WORD(iy, y);
    SET_FLOAT_WORD(x, (ix & 0x7fffffff) | (iy & 0x80000000));
    return x;
}
