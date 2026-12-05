/* @cflags: -fno-builtin */
/* newlib libm w_sqrt.o: the C sqrt wrapper (SVID/POSIX error handling). */

#include <math.h>
#include <errno.h>

extern double __ieee754_sqrt(double);

static const double zero = 0.0;

/* @implements 0x11d280 us sqrt
   WHAT IT DOES: C sqrt: square root, with errno = EDOM for negative x.
   HOW: newlib w_sqrt: calls __ieee754_sqrt; unless the library version is IEEE (-1) or x is a NaN, a negative argument builds a DOMAIN exception record, lets matherr see it (POSIX mode skips matherr), sets errno = EDOM and returns the record's value (0 in SVID mode, else NaN).
   WAITS: no
   entry: x; exit: sqrt(x) */
double sqrt(double x)
{
    double z;
    struct exception exc;
    z = __ieee754_sqrt(x);
    if (_LIB_VERSION == _IEEE_ || isnan(x))
        return z;
    if (!(x < 0.0))
        return z;
    /* sqrt(negative) */
    exc.type = DOMAIN;
    exc.name = "sqrt";
    exc.err = 0;
    exc.arg1 = exc.arg2 = x;
    if (_LIB_VERSION == _SVID_)
        exc.retval = zero;
    else
        exc.retval = zero / zero;
    if (_LIB_VERSION == _POSIX_)
        errno = EDOM;
    else if (!matherr(&exc)) {
        errno = EDOM;
    }
    if (exc.err != 0)
        errno = exc.err;
    return exc.retval;
}
