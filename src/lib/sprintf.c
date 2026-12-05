/* newlib libc/stdio/sprintf.c: _sprintf_r, sprintf. */
#include <stdio.h>
#include <limits.h>
#include <stdarg.h>
#include <reent.h>

extern int _vfprintf_r(struct _reent *, FILE *, const char *, va_list);

/* @implements 0x127dc4 us _sprintf_r
   WHAT IT DOES: Reentrant sprintf.
   HOW: builds a string FILE over the buffer (write mode, size INT_MAX, no descriptor), runs _vfprintf_r on it and terminates the string.
   WAITS: no
   entry: ptr, str, fmt, ...; exit: characters written */
int _sprintf_r(struct _reent *ptr, char *str, const char *fmt, ...)
{
    int ret;
    va_list ap;
    FILE f;

    f._flags = __SWR | __SSTR;
    f._bf._base = f._p = (unsigned char *)str;
    f._bf._size = f._w = INT_MAX;
    f._file = -1; /* No file. */
    va_start(ap, fmt);
    ret = _vfprintf_r(ptr, &f, fmt, ap);
    va_end(ap);
    *f._p = 0;
    return (ret);
}

/* @implements 0x127e2c us sprintf
   WHAT IT DOES: Formatted output into a string.
   HOW: as _sprintf_r on the current reent block.
   WAITS: no
   entry: str, fmt, ...; exit: characters written */
int sprintf(char *str, const char *fmt, ...)
{
    int ret;
    va_list ap;
    FILE f;

    f._flags = __SWR | __SSTR;
    f._bf._base = f._p = (unsigned char *)str;
    f._bf._size = f._w = INT_MAX;
    f._file = -1; /* No file. */
    va_start(ap, fmt);
    ret = _vfprintf_r(_REENT, &f, fmt, ap);
    va_end(ap);
    *f._p = 0;
    return (ret);
}
