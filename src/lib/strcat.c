/* newlib libc/string/strcat.c: strcat. */
#include <string.h>

/* Nonzero if X is aligned on a "long" boundary.  */
#define ALIGNED(X) (((long)X & (sizeof(long) - 1)) == 0)

/* Macros for detecting a NUL byte in a long */
#define DETECTNULL(X) (((X)-0x01010101) & ~(X) & 0x80808080)

/* @implements 0x127ea4 us strcat
   WHAT IT DOES: Appends s2 to s1; returns s1.
   HOW: newlib strcat: skips the existing text a word at a time while s1 is long aligned, then bytewise to the NUL, and lets strcpy copy.
   WAITS: no
   entry: s1, s2; exit: s1 */
char *strcat(char *s1, const char *s2)
{
    char *s = s1;

    /* Skip over the data in s1 as quickly as possible.  */
    if (ALIGNED(s1)) {
        unsigned long *aligned_s1 = (unsigned long *)s1;
        while (!DETECTNULL(*aligned_s1))
            aligned_s1++;

        s1 = (char *)aligned_s1;
    }

    while (*s1)
        s1++;

    /* s1 now points to the its trailing null character, we can
       just use strcpy to do the work for us now.  */
    strcpy(s1, s2);

    return s;
}
