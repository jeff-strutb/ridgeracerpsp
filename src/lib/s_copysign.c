/* newlib s_copysign.o: copysign. */
#include "Fdlibm.h"

/* @implements 0x125844 us copysign
   WHAT IT DOES: x with the sign of y.
   HOW: joins the high word of x without its sign to the sign bit of y's high word.
   WAITS: no
   entry: x, y; exit: copysign(x, y) */
double copysign(double x, double y)
{
    __uint32_t hx, hy;
    GET_HIGH_WORD(hx, x);
    GET_HIGH_WORD(hy, y);
    SET_HIGH_WORD(x, (hx & 0x7fffffff) | (hy & 0x80000000));
    return x;
}
