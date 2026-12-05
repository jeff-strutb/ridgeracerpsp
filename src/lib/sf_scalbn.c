/* @cflags: -fno-builtin */
/* newlib sf_scalbn.o: scalbnf. */
#include "Fdlibm.h"

extern float copysignf(float, float);

static const float two25 = 3.355443200e+07, twom25 = 2.9802322388e-08, huge = 1.0e+30, tiny = 1.0e-30;

/* @implements 0x125710 us scalbnf
   WHAT IT DOES: x times 2^n, by adjusting the exponent field.
   HOW: fdlibm sf_scalbn: subnormals are first scaled up by 2^25; the exponent is added to n; overflow and underflow give huge or tiny with the sign of x; a subnormal result is scaled back by 2^-25.
   WAITS: no
   entry: x, n; exit: x * 2^n */
float scalbnf(float x, int n)
{
    __int32_t k, ix;
    __uint32_t hx;

    GET_FLOAT_WORD(ix, x);
    hx = ix & 0x7fffffff;
    k = hx >> 23; /* extract exponent */
    if (hx == 0)
        return x;
    if (!(hx < 0x7f800000))
        return x + x; /* NaN or Inf */
    if (hx < 0x00800000) {
        x *= two25;
        GET_FLOAT_WORD(ix, x);
        k = ((ix & 0x7f800000) >> 23) - 25;
        if (n < -50000)
            return tiny * x; /*underflow*/
    }
    k = k + n;
    if (k > (0x7f7fffff >> 23))
        return huge * copysignf(huge, x); /* overflow  */
    if (k > 0) { /* normal result */
        SET_FLOAT_WORD(x, (ix & 0x807fffff) | (k << 23));
        return x;
    }
    if (k < -22) {
        if (n > 50000) /* in case integer overflow in n+k */
            return huge * copysignf(huge, x); /*overflow*/
        else
            return tiny * copysignf(tiny, x); /*underflow*/
    }
    k += 25; /* subnormal result */
    SET_FLOAT_WORD(x, (ix & 0x807fffff) | (k << 23));
    return x * twom25;
}
