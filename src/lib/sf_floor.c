/* @cflags: -fno-builtin */
/* newlib libm sf_floor.o: floorf (fdlibm, single precision). */
#include "Fdlibm.h"

static const float huge = 1.0e30;

/* @implements 0x11c290 us floorf
   WHAT IT DOES: Largest integer value not above x, as a float.
   HOW: fdlibm sf_floor: reads the exponent; fraction bits below the binary point are masked off and, for negative x, one unit is added first; |x| < 1 gives 0, -0 or -1.
   WAITS: no
   entry: x; exit: floor(x) */
float floorf(float x)
{
    __int32_t i0, j0;
    __uint32_t ix;
    __uint32_t i;

    GET_FLOAT_WORD(i0, x);
    ix = (i0 & 0x7fffffff);
    j0 = (ix >> 23) - 0x7f;
    if (j0 < 23) {
        if (j0 < 0) { /* raise inexact if x != 0 */
            if (huge + x > (float)0.0) { /* return 0*sign(x) if |x|<1 */
                if (i0 >= 0) {
                    i0 = 0;
                } else if (ix != 0) {
                    i0 = 0xbf800000;
                }
            }
        } else {
            i = (0x007fffff) >> j0;
            if ((i0 & i) == 0)
                return x; /* x is integral */
            if (huge + x > (float)0.0) { /* raise inexact flag */
                if (i0 < 0)
                    i0 += (0x00800000) >> j0;
                i0 &= (~i);
            }
        }
    } else {
        if (!(ix < 0x7f800000))
            return x + x; /* inf or NaN */
        else
            return x; /* x is integral */
    }
    SET_FLOAT_WORD(x, i0);
    return x;
}
