/* newlib libm s_fabs.o: fabs (fdlibm). */
#include "Fdlibm.h"

/* @implements 0x11bdfc us fabs
   WHAT IT DOES: Absolute value of a double.
   HOW: clears the sign bit of the high word.
   WAITS: no
   entry: x; exit: |x| */
double fabs(double x)
{
    __uint32_t high;
    GET_HIGH_WORD(high, x);
    SET_HIGH_WORD(x, high & 0x7fffffff);
    return x;
}
