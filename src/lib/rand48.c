/* newlib libc/stdlib/rand48.c: __dorand48, the 48 bit linear congruential step. */
#include <stdlib.h>
#include <reent.h>

#define __rand48_mult r->_new._reent._r48._mult
#define __rand48_add r->_new._reent._r48._add

/* @implements 0x12789c us __dorand48
   WHAT IT DOES: One step of the 48 bit generator: xseed = xseed * 0x5deece66d + 0xb (mod 2^48).
   HOW: 16 bit limb multiplication with carries through a 32 bit accumulator, using the multiplier and addend stored in the reent block.
   WAITS: no
   entry: r, xseed (three 16 bit words, low first); exit: xseed updated */
void __dorand48(struct _reent *r, unsigned short xseed[3])
{
    unsigned long accu;
    unsigned short temp[2];

    accu = (unsigned long)__rand48_mult[0] * (unsigned long)xseed[0] + (unsigned long)__rand48_add;
    temp[0] = (unsigned short)accu; /* lower 16 bits */
    accu >>= sizeof(unsigned short) * 8;
    accu += (unsigned long)__rand48_mult[0] * (unsigned long)xseed[1] +
            (unsigned long)__rand48_mult[1] * (unsigned long)xseed[0];
    temp[1] = (unsigned short)accu; /* middle 16 bits */
    accu >>= sizeof(unsigned short) * 8;
    accu += __rand48_mult[0] * xseed[2] + __rand48_mult[1] * xseed[1] + __rand48_mult[2] * xseed[0];
    xseed[0] = temp[0];
    xseed[1] = temp[1];
    xseed[2] = (unsigned short)accu;
}
