/* newlib libc/stdlib/erand48.c: _erand48_r, erand48. */
#include <stdlib.h>
#include <math.h>
#include <reent.h>

extern void __dorand48(struct _reent *, unsigned short *);

/* @implements 0x1259ec us _erand48_r
   WHAT IT DOES: Next double in [0, 1) from the 48 bit generator state xseed.
   HOW: advances the state, then adds the three 16 bit words scaled by 2^-48, 2^-32 and 2^-16.
   WAITS: no
   entry: r, xseed; exit: the random double */
double _erand48_r(struct _reent *r, unsigned short xseed[3])
{
    __dorand48(r, xseed);
    return ldexp((double)xseed[0], -48) + ldexp((double)xseed[1], -32) + ldexp((double)xseed[2], -16);
}

/* @implements 0x125b2c us erand48
   WHAT IT DOES: erand48 on the current reent block.
   HOW: _erand48_r (_REENT, xseed).
   WAITS: no
   entry: xseed; exit: the random double */
double erand48(unsigned short xseed[3])
{
    return _erand48_r(_REENT, xseed);
}
