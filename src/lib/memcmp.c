/* newlib 1.12 libc/string/memcmp.c: memcmp. */
#include <string.h>

/* Nonzero if either pointer is not long aligned. */
#define LBLOCKSIZE (sizeof(long))
#define UNALIGNED(X, Y) (((long)X & (LBLOCKSIZE - 1)) | ((long)Y & (LBLOCKSIZE - 1)))

/* How many bytes are copied each iteration of the word copy loop.  */
#define TOO_SMALL(LEN) ((LEN) < LBLOCKSIZE)

/* @implements 0x126608 us memcmp
   WHAT IT DOES: Compares n bytes of two blocks; the difference of the first differing bytes (as unsigned chars), 0 when equal.
   HOW: newlib memcmp: aligned blocks of 4 or more bytes are compared a long at a time until a word differs, then the rest bytewise.
   WAITS: no
   entry: m1, m2, n; exit: <0, 0, >0 */
int memcmp(const void *m1, const void *m2, size_t n)
{
    unsigned char *s1 = (unsigned char *)m1;
    unsigned char *s2 = (unsigned char *)m2;
    unsigned long *a1;
    unsigned long *a2;

    /* If the size is too small, or either pointer is unaligned,
       then we punt to the byte compare loop.  Hopefully this will
       not turn up in inner loops.  */
    if (!TOO_SMALL(n) && !UNALIGNED(s1, s2)) {
        /* Otherwise, load and compare the blocks of memory one
           word at a time.  */
        a1 = (unsigned long *)s1;
        a2 = (unsigned long *)s2;
        while (n >= LBLOCKSIZE) {
            if (*a1 != *a2)
                break;
            a1++;
            a2++;
            n -= LBLOCKSIZE;
        }

        /* check m mod LBLOCKSIZE remaining characters */
        s1 = (unsigned char *)a1;
        s2 = (unsigned char *)a2;
    }

    while (n--) {
        if (*s1 != *s2)
            return *s1 - *s2;
        s1++;
        s2++;
    }

    return 0;
}
