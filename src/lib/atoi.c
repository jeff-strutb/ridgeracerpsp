/* newlib libc/stdlib/atoi.c, atol.c, atoll.c: atoi (atol and atoll are the same code). */
#include <stdlib.h>
#include <reent.h>

/* @implements 0x125970 us atoi
   WHAT IT DOES: Decimal text to int (also atol and atoll: same bytes).
   HOW: strtol (nptr, NULL, 10).
   WAITS: no
   entry: s; exit: the converted value */
int atoi(const char *s)
{
    return (int)strtol(s, NULL, 10);
}

/* @implements 0x125990 us _atoi_r
   WHAT IT DOES: Reentrant atoi (also _atol_r and _atoll_r).
   HOW: _strtol_r (reent, s, NULL, 10).
   WAITS: no
   entry: reent, s; exit: the converted value */
int _atoi_r(struct _reent *reent, const char *s)
{
    return (int)_strtol_r(reent, s, NULL, 10);
}
