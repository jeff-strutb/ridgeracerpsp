/* newlib sf_finite.o: finitef. */
#include "Fdlibm.h"

/* @implements 0x1256d0 us finitef
   WHAT IT DOES: Nonzero when x is neither infinity nor NaN.
   HOW: the magnitude word is below the infinity pattern.
   WAITS: no
   entry: x; exit: 1 if finite, else 0 */
int finitef(float x)
{
    __int32_t ix;
    GET_FLOAT_WORD(ix, x);
    ix &= 0x7fffffff;
    return ix < 0x7f800000;
}
