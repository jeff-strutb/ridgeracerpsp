/* @cflags: -fno-builtin */
/* newlib libm wf_pow.o: the C powf wrapper (SVID/POSIX error handling). */
#include <math.h>
#include <errno.h>

#define HUGE ((float)3.40282346638528860e+38)

extern float __ieee754_powf(float, float);

static const double zero = 0.0;

/* @implements 0x11d51c us powf
   WHAT IT DOES: C powf: x raised to y, with errno set for domain errors, overflow and underflow.
   HOW: newlib wf_pow: calls __ieee754_powf; unless the library version is IEEE (-1) or y is a NaN, builds an exception record (arguments widened to double) for powf(NaN, 0), powf(0, 0), powf(0, negative), a negative base with a non-integer exponent (DOMAIN), overflow (OVERFLOW, signed HUGE or infinity) and underflow (UNDERFLOW, 0); matherr sees it unless POSIX mode, errno is set to EDOM or ERANGE; the record's value is narrowed to float.
   WAITS: no
   entry: x, y; exit: pow(x, y) */
float powf(float x, float y)
{
    float z;
    struct exception exc;
    z = __ieee754_powf(x, y);
    if (_LIB_VERSION == _IEEE_ || isnanf(y))
        return z;
    if (isnanf(x)) {
        if (y == (float)0.0) {
            /* powf(NaN,0.0) */
            /* error only if _LIB_VERSION == _SVID_ & _XOPEN_ */
            exc.type = DOMAIN;
            exc.name = "powf";
            exc.err = 0;
            exc.arg1 = (double)x;
            exc.arg2 = (double)y;
            exc.retval = x;
            if (_LIB_VERSION == _IEEE_ || _LIB_VERSION == _POSIX_)
                exc.retval = 1.0;
            else if (!matherr(&exc)) {
                errno = EDOM;
            }
            if (exc.err != 0)
                errno = exc.err;
            return (float)exc.retval;
        } else
            return z;
    }
    if (x == (float)0.0) {
        if (y == (float)0.0) {
            /* powf(0.0,0.0) */
            /* error only if _LIB_VERSION == _SVID_ */
            exc.type = DOMAIN;
            exc.name = "powf";
            exc.err = 0;
            exc.arg1 = (double)x;
            exc.arg2 = (double)y;
            exc.retval = zero;
            if (_LIB_VERSION != _SVID_)
                exc.retval = 1.0;
            else if (!matherr(&exc)) {
                errno = EDOM;
            }
            if (exc.err != 0)
                errno = exc.err;
            return (float)exc.retval;
        }
        if (finitef(y) && y < (float)0.0) {
            /* 0**neg */
            exc.type = DOMAIN;
            exc.name = "powf";
            exc.err = 0;
            exc.arg1 = (double)x;
            exc.arg2 = (double)y;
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
            return (float)exc.retval;
        }
        return z;
    }
    if (!finitef(z)) {
        if (finitef(x) && finitef(y)) {
            if (isnanf(z)) {
                /* neg**non-int */
                exc.type = DOMAIN;
                exc.name = "powf";
                exc.err = 0;
                exc.arg1 = (double)x;
                exc.arg2 = (double)y;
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
                return (float)exc.retval;
            } else {
                /* powf(x,y) overflow */
                exc.type = OVERFLOW;
                exc.name = "powf";
                exc.err = 0;
                exc.arg1 = (double)x;
                exc.arg2 = (double)y;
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
                return (float)exc.retval;
            }
        }
    }
    if (z == (float)0.0 && finitef(x) && finitef(y)) {
        /* powf(x,y) underflow */
        exc.type = UNDERFLOW;
        exc.name = "powf";
        exc.err = 0;
        exc.arg1 = (double)x;
        exc.arg2 = (double)y;
        exc.retval = zero;
        if (_LIB_VERSION == _POSIX_)
            errno = ERANGE;
        else if (!matherr(&exc)) {
            errno = ERANGE;
        }
        if (exc.err != 0)
            errno = exc.err;
        return (float)exc.retval;
    }
    return z;
}
