/* newlib libc/stdlib/drand48.c: _drand48_r, drand48. */
#include <stdlib.h>
#include <reent.h>

extern double _erand48_r(struct _reent *, unsigned short *);

/* @implements 0x1259b0 us _drand48_r
   WHAT IT DOES: Next double in [0, 1) from the reent block's own generator state.
   HOW: _erand48_r (r, seed).
   WAITS: no
   entry: r; exit: the random double */
double _drand48_r(struct _reent *r)
{
    return _erand48_r(r, r->_new._reent._r48._seed);
}

/* @implements 0x1259cc us drand48
   WHAT IT DOES: drand48 on the current reent block.
   HOW: _drand48_r (_REENT).
   WAITS: no
   entry: none; exit: the random double */
double drand48(void)
{
    return _drand48_r(_REENT);
}
