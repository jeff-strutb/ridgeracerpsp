/* @cflags: -fno-builtin */
/* newlib libm w_exp.o: the C exp wrapper (SVID/POSIX error handling). */
#include <math.h>
#include <errno.h>

#define HUGE ((float)3.40282346638528860e+38)

extern double __ieee754_exp(double);
extern int finite(double);

static const double o_threshold = 7.09782712893383973096e+02, /* 0x40862E42, 0xFEFA39EF */
    u_threshold = -7.45133219101941108420e+02; /* 0xc0874910, 0xD52D3051 */

/* @implements 0x11c848 us exp
   WHAT IT DOES: C exp: e raised to x, with errno = ERANGE on overflow and underflow.
   HOW: newlib w_exp: calls __ieee754_exp; unless the library version is IEEE (-1), a finite x above 709.78 (OVERFLOW exception, HUGE in SVID mode else infinity) or below -745.13 (UNDERFLOW, 0) builds an exception record, lets matherr see it (POSIX mode skips matherr) and sets errno = ERANGE.
   WAITS: no
   entry: x; exit: exp(x) */
double exp(double x)
{
    double z;
    struct exception exc;
    z = __ieee754_exp(x);
    if (_LIB_VERSION == _IEEE_)
        return z;
    if (finite(x)) {
        if (x > o_threshold) {
            /* exp(finite) overflow */
            exc.type = OVERFLOW;
            exc.name = "exp";
            exc.err = 0;
            exc.arg1 = exc.arg2 = x;
            if (_LIB_VERSION == _SVID_)
                exc.retval = HUGE;
            else
                exc.retval = HUGE_VAL;
            if (_LIB_VERSION == _POSIX_)
                errno = ERANGE;
            else if (!matherr(&exc)) {
                errno = ERANGE;
            }
            if (exc.err != 0)
                errno = exc.err;
            return exc.retval;
        } else if (!(x >= u_threshold)) {
            /* exp(finite) underflow */
            exc.type = UNDERFLOW;
            exc.name = "exp";
            exc.err = 0;
            exc.arg1 = exc.arg2 = x;
            exc.retval = 0.0;
            if (_LIB_VERSION == _POSIX_)
                errno = ERANGE;
            else if (!matherr(&exc)) {
                errno = ERANGE;
            }
            if (exc.err != 0)
                errno = exc.err;
            return exc.retval;
        }
    }
    return z;
}
