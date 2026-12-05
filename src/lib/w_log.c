/* @cflags: -fno-builtin */
/* newlib libm w_log.o: the C log wrapper (SVID/POSIX error handling). */
#include <math.h>
#include <errno.h>

#define HUGE ((float)3.40282346638528860e+38)

extern double __ieee754_log(double);

/* @implements 0x11cba8 us log
   WHAT IT DOES: C log: natural logarithm, with errno set for x <= 0.
   HOW: newlib w_log: calls __ieee754_log; unless the library version is IEEE (-1), x is a NaN or x > 0, builds an exception record: SING with -HUGE_VAL for log(0) (errno ERANGE in POSIX mode), DOMAIN for negative x (errno EDOM); matherr sees it unless POSIX mode.
   WAITS: no
   entry: x; exit: log(x) */
double log(double x)
{
    double z;
    struct exception exc;
    z = __ieee754_log(x);
    if (_LIB_VERSION == _IEEE_ || isnan(x) || x > 0.0)
        return z;
    exc.name = "log";
    exc.err = 0;
    exc.arg1 = x;
    exc.arg2 = x;
    if (_LIB_VERSION == _SVID_)
        exc.retval = -HUGE;
    else
        exc.retval = -HUGE_VAL;
    if (x == 0.0) {
        /* log(0) */
        exc.type = SING;
        if (_LIB_VERSION == _POSIX_)
            errno = ERANGE;
        else if (!matherr(&exc)) {
            errno = EDOM;
        }
    } else {
        /* log(x<0) */
        exc.type = DOMAIN;
        if (_LIB_VERSION == _POSIX_)
            errno = EDOM;
        else if (!matherr(&exc)) {
            errno = EDOM;
        }
    }
    if (exc.err != 0)
        errno = exc.err;
    return exc.retval;
}
