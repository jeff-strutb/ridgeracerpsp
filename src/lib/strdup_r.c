/* newlib libc/string/strdup_r.c: _strdup_r. */
#include <reent.h>
#include <stdlib.h>
#include <string.h>

extern void *_malloc_r(struct _reent *, size_t);

/* @implements 0x16aeb0 us _strdup_r
   WHAT IT DOES: Copies a string into freshly allocated memory.
   HOW: _malloc_r of strlen + 1 bytes and memcpy; null when the allocation fails.
   WAITS: no
   entry: reent_ptr, str; exit: the copy, or null */
char *_strdup_r(struct _reent *reent_ptr, const char *str)
{
    size_t len = strlen(str) + 1;
    char *copy = _malloc_r(reent_ptr, len);
    if (copy)
        memcpy(copy, str, len);
    return copy;
}
