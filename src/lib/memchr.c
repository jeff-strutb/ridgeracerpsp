/* newlib libc/string/memchr.c as the PSP libc has it (mask built by a loop, the match found by a second byte loop). */
#include <string.h>

/* Nonzero if X is not aligned on a "long" boundary.  */
#define UNALIGNED(X) ((long)X & (sizeof(long) - 1))

/* How many bytes are loaded each iteration of the word copy loop.  */
#define LBLOCKSIZE (sizeof(long))

/* Threshhold for punting to the bytewise iterator.  */
#define TOO_SMALL(LEN) ((LEN) < LBLOCKSIZE)

/* Macros for detecting endchar */
#define DETECTNULL(X) (((X)-0x01010101) & ~(X) & 0x80808080)

/* @implements 0x12e318 us memchr
   WHAT IT DOES: Finds the first byte equal to c in the first length bytes of src; null when absent.
   HOW: for an aligned source of 4 or more bytes, a long at a time (the word xor the replicated byte is tested for a zero byte); a word holding the byte is searched bytewise; the rest is searched bytewise.
   WAITS: no
   entry: src_void, c, length; exit: pointer to the byte or 0 */
void *memchr(const void *src_void, int c, size_t length)
{
    const unsigned char *src = (const unsigned char *)src_void;
    unsigned char d = c;
    unsigned long *asrc;
    unsigned long buffer;
    unsigned long mask;
    int i, j;

    if (!TOO_SMALL(length) && !UNALIGNED(src)) {
        asrc = (unsigned long *)src;

        mask = 0;
        for (i = 0; i < LBLOCKSIZE; i++)
            mask = (mask << 8) + d;

        while (length >= LBLOCKSIZE) {
            buffer = *asrc ^ mask;
            if (DETECTNULL(buffer)) {
                src = (unsigned char *)asrc;
                for (j = 0; j < LBLOCKSIZE; j++) {
                    if (*src == d)
                        return (void *)src;
                    src++;
                }
            }
            length -= LBLOCKSIZE;
            asrc++;
        }

        src = (unsigned char *)asrc;
    }

    while (length--) {
        if (*src == d)
            return (void *)src;
        src++;
    }

    return 0;
}
