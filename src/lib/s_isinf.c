/* newlib s_isinf.o: isinf. */
#include "Fdlibm.h"

/* @implements 0x12fa90 us isinf
   WHAT IT DOES: Nonzero when x is an infinity.
   HOW: the magnitude of the high word, with its low bit set when the low word is nonzero, equals the infinity pattern.
   WAITS: no
   entry: x; exit: 1 if infinite, else 0 */
int isinf(double x)
{
    __int32_t hx, lx;
    EXTRACT_WORDS(hx, lx, x);
    hx &= 0x7fffffff;
    hx |= (__uint32_t)(lx | (-lx)) >> 31;
    hx = 0x7ff00000 - hx;
    return 1 - (int)((__uint32_t)(hx | (-hx)) >> 31);
}
