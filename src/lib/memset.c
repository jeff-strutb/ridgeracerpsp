/* PSP libc memset: aligns with bytes, then eight bytes per step. */
#include <string.h>

/* @implements 0x126c00 us memset
   WHAT IT DOES: Fills n bytes at m with the byte c; returns m.
   HOW: for 16 or more bytes: bytes up to a word boundary, then the byte replicated into a word is stored two words per step, then one word if 4 or more remain; the remaining bytes (and any short fill) are stored bytewise.
   WAITS: no
   entry: m, c, n; exit: m */
void *memset(void *m, int c, size_t n)
{
    char *s = (char *)m;
    unsigned long buffer;
    unsigned long *aligned_addr;
    unsigned int iter;
    unsigned int unaligned;

    if (n >= 16) {
        unaligned = (unsigned long)s & 3;
        if (unaligned) {
            while (unaligned++ < 4) {
                *s++ = (char)c;
                n--;
            }
        }

        c &= 0xff;
        aligned_addr = (unsigned long *)s;
        buffer = c;
        if (buffer) {
            buffer = (buffer << 8) | buffer;
            buffer = (buffer << 16) | buffer;
        }

        iter = n >> 3;
        n &= 7;
        while (iter) {
            aligned_addr[0] = buffer;
            aligned_addr[1] = buffer;
            aligned_addr += 2;
            iter--;
        }
        if (n >= 4) {
            *aligned_addr++ = buffer;
            n -= 4;
        }
        s = (char *)aligned_addr;
    }

    while (n) {
        *s++ = (char)c;
        n--;
    }

    return m;
}
