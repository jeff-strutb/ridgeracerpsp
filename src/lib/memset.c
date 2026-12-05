/* newlib 1.12 libc/string/memset.c: memset. */
#include <string.h>

#define LBLOCKSIZE (sizeof(long))
#define UNALIGNED(X) ((long)X & (LBLOCKSIZE - 1))
#define TOO_SMALL(LEN) ((LEN) < LBLOCKSIZE)

/* @draft 0x126c00 us memset
   NOTE: not newlib's generic memset. The PSP libc member (debug info: variables s i buffer aligned_addr short_addr iter unaligned) also has a halfword path. 184 bytes retail; this source is 204. Needs a rewrite from the retail listing.
   WHAT IT DOES: Fills n bytes at m with the byte c; returns m.
   HOW: newlib memset: bytes up to a long boundary, then four longs per step of the byte replicated into a word, then single longs, then the tail bytewise.
   WAITS: no
   entry: m, c, n; exit: m */
void *memset(void *m, int c, size_t n)
{
    char *s = (char *)m;
    int i;
    unsigned long buffer;
    unsigned long *aligned_addr;
    unsigned int d = c & 0xff; /* To avoid sign extension, copy C to an
                                  unsigned variable.  */

    while (UNALIGNED(s)) {
        if (n--)
            *s++ = (char)c;
        else
            return m;
    }

    if (!TOO_SMALL(n)) {
        /* If we get this far, we know that n is large and s is word-aligned. */
        aligned_addr = (unsigned long *)s;

        /* Store D into each char sized location in BUFFER so that
           we can set large blocks quickly.  */
        buffer = (d << 8) | d;
        buffer |= (buffer << 16);
        for (i = 32; i < LBLOCKSIZE * 8; i <<= 1)
            buffer = (buffer << i) | buffer;

        /* Unroll the loop.  */
        while (n >= LBLOCKSIZE * 4) {
            *aligned_addr++ = buffer;
            *aligned_addr++ = buffer;
            *aligned_addr++ = buffer;
            *aligned_addr++ = buffer;
            n -= 4 * LBLOCKSIZE;
        }

        while (n >= LBLOCKSIZE) {
            *aligned_addr++ = buffer;
            n -= LBLOCKSIZE;
        }
        /* Pick up the remainder with a bytewise loop.  */
        s = (char *)aligned_addr;
    }

    while (n--) {
        *s++ = (char)c;
    }

    return m;
}
