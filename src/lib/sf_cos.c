/* @cflags: -fno-builtin */
/* newlib libm sf_cos.o: cosf (fdlibm, single precision). */
#include "Fdlibm.h"

extern float __kernel_cosf(float, float);
extern float __kernel_sinf(float, float, int);
extern __int32_t __ieee754_rem_pio2f(float, float *);

/* @implements 0x11c1c0 us cosf
   WHAT IT DOES: Cosine of x (radians), single precision.
   HOW: fdlibm sf_cos: |x| <= pi/4 goes straight to the kernel; otherwise x is reduced by pi/2 and the quadrant picks the kernel cos or sin and the sign.
   WAITS: no
   entry: x; exit: cos(x) */
float cosf(float x)
{
    float y[2], z = 0.0;
    __int32_t n, ix;

    GET_FLOAT_WORD(ix, x);

    /* |x| ~< pi/4 */
    ix &= 0x7fffffff;
    if (ix <= 0x3f490fd8)
        return __kernel_cosf(x, z);

    /* cos(Inf or NaN) is NaN */
    else if (ix >= 0x7f800000)
        return x - x;

    /* argument reduction needed */
    else {
        n = __ieee754_rem_pio2f(x, y);
        switch (n & 3) {
        case 0:
            return __kernel_cosf(y[0], y[1]);
        case 1:
            return -__kernel_sinf(y[0], y[1], 1);
        case 2:
            return -__kernel_cosf(y[0], y[1]);
        default:
            return __kernel_sinf(y[0], y[1], 1);
        }
    }
}
