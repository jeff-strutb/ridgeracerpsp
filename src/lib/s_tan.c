/* newlib libm s_tan.o: tan (fdlibm). */
#include "Fdlibm.h"

extern double __kernel_tan(double, double, int);
extern int __ieee754_rem_pio2(double, double *);

/* @implements 0x11c12c us tan
   WHAT IT DOES: Tangent of x (radians).
   HOW: fdlibm s_tan: |x| <= pi/4 goes straight to the kernel; otherwise x is reduced by pi/2 and the kernel is called with 1 (even quadrant) or -1 (odd).
   WAITS: no
   entry: x; exit: tan(x) */
double tan(double x)
{
    double y[2], z = 0.0;
    __int32_t n, ix;

    /* High word of x. */
    GET_HIGH_WORD(ix, x);

    /* |x| ~< pi/4 */
    ix &= 0x7fffffff;
    if (ix <= 0x3fe921fb)
        return __kernel_tan(x, z, 1);

    /* tan(Inf or NaN) is NaN */
    else if (ix >= 0x7ff00000)
        return x - x; /* NaN */

    /* argument reduction needed */
    else {
        n = __ieee754_rem_pio2(x, y);
        return __kernel_tan(y[0], y[1], 1 - ((n & 1) << 1)); /* 1 -- n even, -1 -- n odd */
    }
}
