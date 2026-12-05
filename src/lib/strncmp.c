/* newlib libc/string/strncmp.c: strncmp. */
#include <string.h>

/* Nonzero if either X or Y is not aligned on a "long" boundary.  */
#define UNALIGNED(X, Y) (((long)X & (sizeof(long) - 1)) | ((long)Y & (sizeof(long) - 1)))

/* Macros for detecting a NUL byte in a long */
#define DETECTNULL(X) (((X)-0x01010101) & ~(X) & 0x80808080)

/* @implements 0x128074 us strncmp
   WHAT IT DOES: Compares at most n characters of two strings.
   HOW: newlib strncmp: aligned strings are compared a long at a time while the words are equal, n is large enough and no NUL is seen; the rest bytewise.
   WAITS: no
   entry: s1, s2, n; exit: <0, 0, >0 */
int strncmp(const char *s1, const char *s2, size_t n)
{
    unsigned long *a1;
    unsigned long *a2;

    if (n == 0)
        return 0;

    /* If s1 or s2 are unaligned, then compare bytes. */
    if (!UNALIGNED(s1, s2)) {
        /* If s1 and s2 are word-aligned, compare them a word at a time. */
        a1 = (unsigned long *)s1;
        a2 = (unsigned long *)s2;
        while (n >= sizeof(long) && *a1 == *a2) {
            n -= sizeof(long);

            /* If we've run out of bytes or hit a null, return zero
               since we already know *a1 == *a2.  */
            if (n == 0 || DETECTNULL(*a1))
                return 0;

            a1++;
            a2++;
        }

        /* A difference was detected in last few bytes of s1, so search bytewise */
        s1 = (char *)a1;
        s2 = (char *)a2;
    }

    while (n-- > 0 && *s1 == *s2) {
        /* If we've run out of bytes or hit a null, return zero
           since we already know *s1 == *s2.  */
        if (n == 0 || *s1 == '\0')
            return 0;
        s1++;
        s2++;
    }
    return (*(unsigned char *)s1) - (*(unsigned char *)s2);
}
