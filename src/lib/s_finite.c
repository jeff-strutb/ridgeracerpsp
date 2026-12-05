/* newlib s_finite.o: finite. */
#include "Fdlibm.h"

/* @implements 0x124fe0 us finite
   WHAT IT DOES: Nonzero when x is neither infinity nor NaN.
   HOW: the high word's magnitude minus the infinity pattern is negative.
   WAITS: no
   entry: x; exit: 1 if finite, else 0 */
int finite(double x)
{
    __int32_t hx;
    GET_HIGH_WORD(hx, x);
    return (int)((__uint32_t)((hx & 0x7fffffff) - 0x7ff00000) >> 31);
}
