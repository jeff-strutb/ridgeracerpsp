/* newlib s_isnan.o: isnan. */
#include "Fdlibm.h"

/* @implements 0x124ffc us isnan
   WHAT IT DOES: Nonzero when x is a NaN.
   HOW: the magnitude of the high word, with its low bit set when the low word is nonzero, is above the infinity pattern.
   WAITS: no
   entry: x; exit: 1 if NaN, else 0 */
int isnan(double x)
{
    __int32_t hx, lx;
    EXTRACT_WORDS(hx, lx, x);
    hx &= 0x7fffffff;
    hx |= (__uint32_t)(lx | (-lx)) >> 31;
    hx = 0x7ff00000 - hx;
    return (int)(((__uint32_t)(hx)) >> 31);
}
