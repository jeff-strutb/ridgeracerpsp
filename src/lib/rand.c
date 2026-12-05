/* newlib libc/stdlib/rand.c: srand, rand. */
#include <stdlib.h>
#include <reent.h>

/* @implements 0x127818 us srand
   WHAT IT DOES: Seeds rand.
   HOW: stores the 32 bit seed in the reent block's 64 bit rand state.
   WAITS: no
   entry: seed; exit: none */
void srand(unsigned int seed)
{
    _REENT->_new._reent._rand_next = seed;
}

/* @implements 0x127830 us rand
   WHAT IT DOES: Next pseudo random number in 0..RAND_MAX.
   HOW: 64 bit linear congruential step with Knuth's multiplier 6364136223846793005 and increment 1; returns bits 32..62.
   WAITS: no
   entry: none; exit: the number */
int rand(void)
{
    /* This multiplier was obtained from Knuth, D.E., "The Art of
       Computer Programming," Vol 2, Seminumerical Algorithms, Third
       Edition, Addison-Wesley, 1998, p. 106 (line 26) & p. 108 */
    _REENT->_new._reent._rand_next = _REENT->_new._reent._rand_next * __extension__ 6364136223846793005LL + 1;
    return (int)((_REENT->_new._reent._rand_next >> 32) & RAND_MAX);
}
