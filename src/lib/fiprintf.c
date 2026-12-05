/* newlib libc/stdio/fiprintf.c (fprintf is the same code in this build): fiprintf. */
#include <stdio.h>
#include <stdarg.h>
#include <reent.h>

extern int vfiprintf(FILE *, const char *, va_list);

/* @implements 0x12d4cc us fiprintf
   WHAT IT DOES: Formatted output to a stream (also fprintf: same bytes).
   HOW: vfiprintf.
   WAITS: no
   entry: fp, fmt, ...; exit: characters written */
int fiprintf(FILE *fp, const char *fmt, ...)
{
    int ret;
    va_list ap;

    va_start(ap, fmt);
    ret = vfiprintf(fp, fmt, ap);
    va_end(ap);
    return ret;
}
