/* newlib libc/stdio/printf.c: _printf_r, printf. */
#include <stdio.h>
#include <stdarg.h>
#include <reent.h>

extern int _vfprintf_r(struct _reent *, FILE *, const char *, va_list);
extern int vfprintf(FILE *, const char *, va_list);

/* @implements 0x126e14 us _printf_r
   WHAT IT DOES: Reentrant printf to stdout.
   HOW: _vfprintf_r (ptr, stdout of ptr, fmt, ap).
   WAITS: no
   entry: ptr, fmt, ...; exit: characters written */
int _printf_r(struct _reent *ptr, const char *fmt, ...)
{
    int ret;
    va_list ap;

    va_start(ap, fmt);
    ret = _vfprintf_r(ptr, _stdout_r(ptr), fmt, ap);
    va_end(ap);
    return ret;
}

/* @implements 0x126e54 us printf
   WHAT IT DOES: Formatted output to stdout.
   HOW: vfprintf on the current reent block's stdout.
   WAITS: no
   entry: fmt, ...; exit: characters written */
int printf(const char *fmt, ...)
{
    int ret;
    va_list ap;

    va_start(ap, fmt);
    ret = vfprintf(_stdout_r(_REENT), fmt, ap);
    va_end(ap);
    return ret;
}
