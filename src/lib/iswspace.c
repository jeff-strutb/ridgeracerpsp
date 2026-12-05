/* newlib libc/ctype/iswspace.c: iswspace. */
#include <wctype.h>
#include <ctype.h>

/* @implements 0x16d928 us iswspace
   WHAT IT DOES: Nonzero when a wide character is white space (only the Latin 1 range is classified).
   HOW: isspace for c below 256, else 0.
   WAITS: no
   entry: c; exit: nonzero if space */
int iswspace(wint_t c)
{
    return (c < 0x100 ? isspace(c) : 0);
}
