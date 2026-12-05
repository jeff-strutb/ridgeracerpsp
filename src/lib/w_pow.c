/* @cflags: -fno-builtin */
/* newlib libm w_pow.o: the C pow wrapper (SVID/POSIX error handling). */
#include <math.h>
#include <errno.h>

#define HUGE ((float)3.40282346638528860e+38)

extern double __ieee754_pow(double, double);

static const double zero = 0.0;

/* @implements 0x11cd44 us pow
   WHAT IT DOES: C pow: x raised to y, with errno set for domain errors, overflow and underflow.
   HOW: newlib w_pow: calls __ieee754_pow; unless the library version is IEEE (-1) or y is a NaN, builds an exception record for pow(NaN, 0), pow(0, 0), pow(0, negative), a negative base with a non-integer exponent (DOMAIN), overflow (OVERFLOW, signed HUGE or infinity) and underflow (UNDERFLOW, 0); matherr sees it unless POSIX mode, errno is set to EDOM or ERANGE.
   WAITS: no
   entry: x, y; exit: pow(x, y) */
double pow(double x, double y)
{
    double z;
    struct exception exc;
    z = __ieee754_pow(x, y);
    if (_LIB_VERSION == _IEEE_ || isnan(y))
        return z;
    if (isnan(x)) {
        if (y == 0.0) {
            /* pow(NaN,0.0) */
            /* error only if _LIB_VERSION == _SVID_ & _XOPEN_ */
            exc.type = DOMAIN;
            exc.name = "pow";
            exc.err = 0;
            exc.arg1 = x;
            exc.arg2 = y;
            exc.retval = x;
            if (_LIB_VERSION == _IEEE_ || _LIB_VERSION == _POSIX_)
                exc.retval = 1.0;
            else if (!matherr(&exc)) {
                errno = EDOM;
            }
            if (exc.err != 0)
                errno = exc.err;
            return exc.retval;
        } else
            return z;
    }
    if (x == zero) {
        if (y == zero) {
            /* pow(0.0,0.0) */
            /* error only if _LIB_VERSION == _SVID_ */
            exc.type = DOMAIN;
            exc.name = "pow";
            exc.err = 0;
            exc.arg1 = x;
            exc.arg2 = y;
            exc.retval = zero;
            if (_LIB_VERSION != _SVID_)
                exc.retval = 1.0;
            else if (!matherr(&exc)) {
                errno = EDOM;
            }
            if (exc.err != 0)
                errno = exc.err;
            return exc.retval;
        }
        if (finite(y) && !(y >= zero)) {
            /* 0**neg */
            exc.type = DOMAIN;
            exc.name = "pow";
            exc.err = 0;
            exc.arg1 = x;
            exc.arg2 = y;
            if (_LIB_VERSION == _SVID_)
                exc.retval = zero;
            else
                exc.retval = -HUGE_VAL;
            if (_LIB_VERSION == _POSIX_)
                errno = EDOM;
            else if (!matherr(&exc)) {
                errno = EDOM;
            }
            if (exc.err != 0)
                errno = exc.err;
            return exc.retval;
        }
        return z;
    }
    if (!finite(z)) {
        if (finite(x) && finite(y)) {
            if (isnan(z)) {
                /* neg**non-int */
                exc.type = DOMAIN;
                exc.name = "pow";
                exc.err = 0;
                exc.arg1 = x;
                exc.arg2 = y;
                if (_LIB_VERSION == _SVID_)
                    exc.retval = zero;
                else
                    exc.retval = zero / zero; /* X/Open allow NaN */
                if (_LIB_VERSION == _POSIX_)
                    errno = EDOM;
                else if (!matherr(&exc)) {
                    errno = EDOM;
                }
                if (exc.err != 0)
                    errno = exc.err;
                return exc.retval;
            } else {
                /* pow(x,y) overflow */
                exc.type = OVERFLOW;
                exc.name = "pow";
                exc.err = 0;
                exc.arg1 = x;
                exc.arg2 = y;
                if (_LIB_VERSION == _SVID_) {
                    exc.retval = HUGE;
                    y *= 0.5;
                    if (!(x >= zero) && rint(y) != y)
                        exc.retval = -HUGE;
                } else {
                    exc.retval = HUGE_VAL;
                    y *= 0.5;
                    if (!(x >= zero) && rint(y) != y)
                        exc.retval = -HUGE_VAL;
                }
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
    }
    if (z == zero && finite(x) && finite(y)) {
        /* pow(x,y) underflow */
        exc.type = UNDERFLOW;
        exc.name = "pow";
        exc.err = 0;
        exc.arg1 = x;
        exc.arg2 = y;
        exc.retval = zero;
        if (_LIB_VERSION == _POSIX_)
            errno = ERANGE;
        else if (!matherr(&exc)) {
            errno = ERANGE;
        }
        if (exc.err != 0)
            errno = exc.err;
        return exc.retval;
    }
    return z;
}
