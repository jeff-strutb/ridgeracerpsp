/* newlib libm s_sin.o: sin (fdlibm). */
#include "Fdlibm.h"

extern double __kernel_cos(double, double);
extern double __kernel_sin(double, double, int);
extern int __ieee754_rem_pio2(double, double *);

/* @implements 0x11c018 us sin
   WHAT IT DOES: Sine of x (radians).
   HOW: fdlibm s_sin: |x| <= pi/4 goes straight to the kernel; otherwise x is reduced by pi/2 and the quadrant picks the kernel sin or cos and the sign.
   WAITS: no
   entry: x; exit: sin(x) */
double sin(double x)
{
    double y[2], z = 0.0;
    __int32_t n, ix;

    /* High word of x. */
    GET_HIGH_WORD(ix, x);

    /* |x| ~< pi/4 */
    ix &= 0x7fffffff;
    if (ix <= 0x3fe921fb)
        return __kernel_sin(x, z, 0);

    /* sin(Inf or NaN) is NaN */
    else if (ix >= 0x7ff00000)
        return x - x;

    /* argument reduction needed */
    else {
        n = __ieee754_rem_pio2(x, y);
        switch (n & 3) {
        case 0:
            return __kernel_sin(y[0], y[1], 1);
        case 1:
            return __kernel_cos(y[0], y[1]);
        case 2:
            return -__kernel_sin(y[0], y[1], 1);
        default:
            return -__kernel_cos(y[0], y[1]);
        }
    }
}
