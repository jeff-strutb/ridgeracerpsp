/* newlib 1.12 libc/string/memchr.c: memchr. */
#include <string.h>

/* Nonzero if X is not aligned on a "long" boundary.  */
#define UNALIGNED(X) ((long)X & (sizeof(long) - 1))

/* How many bytes are loaded each iteration of the word copy loop.  */
#define LBLOCKSIZE (sizeof(long))

/* Threshhold for punting to the bytewise iterator.  */
#define TOO_SMALL(LEN) ((LEN) < LBLOCKSIZE)

/* Macros for detecting endchar */
#define DETECTNULL(X) (((X)-0x01010101) & ~(X) & 0x80808080)
#define DETECTCHAR(X, MASK) (DETECTNULL(X ^ MASK))

/* @draft 0x12e318 us memchr
   NOTE: the PSP libc memchr (debug info: variables src asrc buffer mask i j) differs from the generic one; 232 bytes retail, this source is 208.
   WHAT IT DOES: Finds the first byte equal to c in the first length bytes of src; null when absent.
   HOW: newlib memchr: bytes up to a long boundary, then a long at a time (the word xor the replicated byte is tested for a zero byte) until a word holds the byte, then bytewise.
   WAITS: no
   entry: src_void, c, length; exit: pointer to the byte or 0 */
void *memchr(const void *src_void, int c, size_t length)
{
    const unsigned char *src = (const unsigned char *)src_void;
    unsigned char d = c;
    unsigned long *asrc;
    unsigned long mask;
    int i;

    while (UNALIGNED(src)) {
        if (!length--)
            return 0;
        if (*src == d)
            return (void *)src;
        src++;
    }

    if (!TOO_SMALL(length)) {
        /* If we get this far, we know that length is large and src is
           word-aligned. */
        /* The fast code reads the source one word at a time and only
           performs the bytewise search on word-sized segments if they
           contain the search character, which is detected by XORing
           the word-sized segment with a word-sized block of the search
           character and then detecting for the presence of NUL in the
           result.  */
        asrc = (unsigned long *)src;
        mask = d << 8 | d;
        mask = mask << 16 | mask;
        for (i = 32; i < LBLOCKSIZE * 8; i <<= 1)
            mask = (mask << i) | mask;

        while (length >= LBLOCKSIZE) {
            if (DETECTCHAR(*asrc, mask))
                break;
            length -= LBLOCKSIZE;
            asrc++;
        }

        /* If there are fewer than LBLOCKSIZE characters left,
           then we resort to the bytewise loop.  */
        src = (unsigned char *)asrc;
    }

    while (length--) {
        if (*src == d)
            return (void *)src;
        src++;
    }

    return 0;
}
