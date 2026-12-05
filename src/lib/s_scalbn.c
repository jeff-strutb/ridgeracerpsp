/* @cflags: -fno-builtin */
/* newlib s_scalbn.o: scalbn. */
#include "Fdlibm.h"

extern double copysign(double, double);

static const double two54 = 1.80143985094819840000e+16, twom54 = 5.55111512312578270212e-17, huge = 1.0e+300,
                    tiny = 1.0e-300;

/* @implements 0x12525c us scalbn
   WHAT IT DOES: x times 2^n, by adjusting the exponent field.
   HOW: fdlibm s_scalbn: subnormals are first scaled up by 2^54; the exponent is added to n; overflow and underflow give huge or tiny with the sign of x; a subnormal result is scaled back by 2^-54.
   WAITS: no
   entry: x, n; exit: x * 2^n */
double scalbn(double x, int n)
{
    __int32_t k, hx, lx;
    EXTRACT_WORDS(hx, lx, x);
    k = (hx & 0x7ff00000) >> 20; /* extract exponent */
    if (k == 0) { /* 0 or subnormal x */
        if ((lx | (hx & 0x7fffffff)) == 0)
            return x; /* +-0 */
        x *= two54;
        GET_HIGH_WORD(hx, x);
        k = ((hx & 0x7ff00000) >> 20) - 54;
        if (n < -50000)
            return tiny * x; /*underflow*/
    }
    if (k == 0x7ff)
        return x + x; /* NaN or Inf */
    k = k + n;
    if (k > 0x7fe)
        return huge * copysign(huge, x); /* overflow  */
    if (k > 0) { /* normal result */
        SET_HIGH_WORD(x, (hx & 0x800fffff) | (k << 20));
        return x;
    }
    if (k <= -54) {
        if (n > 50000) /* in case integer overflow in n+k */
            return huge * copysign(huge, x); /*overflow*/
        else
            return tiny * copysign(tiny, x); /*underflow*/
    }
    k += 54; /* subnormal result */
    SET_HIGH_WORD(x, (hx & 0x800fffff) | (k << 20));
    return x * twom54;
}
