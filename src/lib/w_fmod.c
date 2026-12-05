/* @cflags: -fno-builtin */
/* newlib libm w_fmod.o: the C fmod wrapper (SVID/POSIX error handling). */
#include <math.h>
#include <errno.h>

extern double __ieee754_fmod(double, double);

static const double zero = 0.0;

/* @implements 0x11ca1c us fmod
   WHAT IT DOES: C fmod: remainder of x / y, with errno = EDOM for y == 0.
   HOW: newlib w_fmod: calls __ieee754_fmod; unless the library version is IEEE (-1) or an argument is a NaN, y == 0 builds a DOMAIN exception record, lets matherr see it (POSIX mode skips matherr), sets errno = EDOM and returns the record's value (x in SVID mode, else NaN).
   WAITS: no
   entry: x, y; exit: fmod(x, y) */
double fmod(double x, double y)
{
    double z;
    struct exception exc;
    z = __ieee754_fmod(x, y);
    if (_LIB_VERSION == _IEEE_ || isnan(y) || isnan(x))
        return z;
    if (y == 0.0) {
        /* fmod(x,0) */
        exc.type = DOMAIN;
        exc.name = "fmod";
        exc.arg1 = x;
        exc.arg2 = y;
        exc.err = 0;
        if (_LIB_VERSION == _SVID_)
            exc.retval = x;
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
    } else
        return z;
}
