/* @cflags: -fno-builtin */
/* newlib libm w_atan2.o: the C atan2 wrapper (SVID/POSIX error handling). */
#include <math.h>
#include <errno.h>

extern double __ieee754_atan2(double, double);

static const double zero = 0.0;

/* @implements 0x11c6d8 us atan2
   WHAT IT DOES: C atan2: angle of the point (x, y), with errno = EDOM for atan2(0, 0).
   HOW: newlib w_atan2: calls __ieee754_atan2; unless the library version is IEEE (-1) or an argument is a NaN, x == 0 and y == 0 builds a DOMAIN exception record, lets matherr see it (POSIX mode skips matherr), sets errno = EDOM and returns the record's value (0).
   WAITS: no
   entry: y, x; exit: atan2(y, x) */
double atan2(double y, double x)
{
    double z;
    struct exception exc;
    z = __ieee754_atan2(y, x);
    if (_LIB_VERSION == _IEEE_ || isnan(x) || isnan(y))
        return z;
    if (x == 0.0 && y == 0.0) {
        /* atan2(+-0,+-0) */
        exc.arg1 = y;
        exc.arg2 = x;
        exc.type = DOMAIN;
        exc.name = "atan2";
        exc.err = 0;
        exc.retval = zero;
        if (_LIB_VERSION == _POSIX_)
            errno = EDOM;
        else if (!matherr(&exc)) {
            errno = EDOM;
        }
        if (exc.err != 0)
            errno = exc.err;
        return exc.retval;
    } else
        return z;
}
