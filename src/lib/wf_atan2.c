/* @cflags: -fno-builtin */
/* newlib libm wf_atan2.o: the C atan2f wrapper (SVID/POSIX error handling). */
#include <math.h>
#include <errno.h>

extern float __ieee754_atan2f(float, float);

static const double zero = 0.0;

/* @implements 0x11d3d8 us atan2f
   WHAT IT DOES: C atan2f: angle of the point (x, y), with errno = EDOM for atan2f(0, 0).
   HOW: newlib wf_atan2: calls __ieee754_atan2f; unless the library version is IEEE (-1) or an argument is a NaN, x == 0 and y == 0 builds a DOMAIN exception record (arguments widened to double), lets matherr see it (POSIX mode skips matherr), sets errno = EDOM and returns the record's value narrowed to float (0).
   WAITS: no
   entry: y, x; exit: atan2(y, x) */
float atan2f(float y, float x)
{
    float z;
    struct exception exc;
    z = __ieee754_atan2f(y, x);
    if (_LIB_VERSION == _IEEE_ || isnanf(x) || isnanf(y))
        return z;
    if (x == (float)0.0 && y == (float)0.0) {
        /* atan2(+-0,+-0) */
        exc.arg1 = (double)y;
        exc.arg2 = (double)x;
        exc.type = DOMAIN;
        exc.name = "atan2f";
        exc.err = 0;
        exc.retval = zero;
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
