/* @cflags: -fno-builtin */
/* newlib s_ldexp.o: ldexp. */
#include "Fdlibm.h"

extern int finite(double);
extern double scalbn(double, int);
extern int *__errno(void);
#define errno (*__errno())
#define ERANGE 34

/* @implements 0x127930 us ldexp
   WHAT IT DOES: value times 2^exp.
   HOW: newlib s_ldexp: zero, infinity and NaN pass through; scalbn does the work; errno is set to ERANGE when the result overflows to infinity or underflows to zero.
   WAITS: no
   entry: value, exp; exit: value * 2^exp */
double ldexp(double value, int exp)
{
    if (!finite(value) || value == 0.0)
        return value;
    value = scalbn(value, exp);
    if (!finite(value) || value == 0.0)
        errno = ERANGE;
    return value;
}
