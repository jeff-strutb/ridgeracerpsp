/* newlib libc/string/strxfrm.c: strxfrm. */
#include <string.h>

/* @implements 0x16bf70 us strxfrm
   WHAT IT DOES: Transforms a string for collation; in the C locale it is a bounded copy.
   HOW: copies at most n characters including the terminator, then counts the rest of the source.
   WAITS: no
   entry: s1, s2, n; exit: the length of the transformed string */
size_t strxfrm(char *s1, const char *s2, size_t n)
{
    size_t res;
    res = 0;
    while (n-- > 0) {
        if ((*s1++ = *s2++) != '\0')
            ++res;
        else
            return res;
    }
    while (*s2) {
        ++s2;
        ++res;
    }
    return res;
}
