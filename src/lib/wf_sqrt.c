/* @cflags: -fno-builtin */
/* newlib libm wf_sqrt.o: the C sqrtf wrapper (SVID/POSIX error handling). */
#include <math.h>
#include <errno.h>

extern float __ieee754_sqrtf(float);

static const double zero = 0.0;

/* @implements 0x11dab4 us sqrtf
   WHAT IT DOES: C sqrtf: square root of a float, with errno = EDOM for negative x.
   HOW: newlib wf_sqrt: calls __ieee754_sqrtf; unless the library version is IEEE (-1) or x is a NaN, a negative argument builds a DOMAIN exception record (arguments widened to double), lets matherr see it (POSIX mode skips matherr), sets errno = EDOM and returns the record's value narrowed to float (0 in SVID mode, else NaN).
   WAITS: no
   entry: x; exit: sqrt(x) */
float sqrtf(float x)
{
    float z;
    struct exception exc;
    z = __ieee754_sqrtf(x);
    if (_LIB_VERSION == _IEEE_ || isnanf(x))
        return z;
    if (x < (float)0.0) {
        /* sqrtf(negative) */
        exc.type = DOMAIN;
        exc.name = "sqrtf";
        exc.err = 0;
        exc.arg1 = exc.arg2 = (double)x;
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
        return (float)exc.retval;
    } else
        return z;
}
