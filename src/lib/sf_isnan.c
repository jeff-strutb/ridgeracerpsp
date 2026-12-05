/* newlib sf_isnan.o: isnanf. */
#include "Fdlibm.h"

/* @implements 0x1256f4 us isnanf
   WHAT IT DOES: Nonzero when x is a NaN.
   HOW: the magnitude word is above the infinity pattern.
   WAITS: no
   entry: x; exit: 1 if NaN, else 0 */
int isnanf(float x)
{
    __int32_t ix;
    GET_FLOAT_WORD(ix, x);
    ix &= 0x7fffffff;
    return ix > 0x7f800000;
}
