/* newlib libc/stdio/sscanf.c: eofread, sscanf, _sscanf_r. */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <reent.h>

extern int _vfscanf_r(struct _reent *, FILE *, const char *, va_list);

/* @implements 0x16ac60 us eofread
   WHAT IT DOES: Read function of a string stream: always end of input.
   HOW: returns 0.
   WAITS: no
   entry: cookie, buf, len; exit: 0 */
static int eofread(void *cookie, char *buf, int len)
{
    return 0;
}

/* @implements 0x16ac68 us sscanf
   WHAT IT DOES: Scans formatted input from a string.
   HOW: builds a read-only string FILE over the text (its length as the buffer and read count, eofread as read function) and runs _vfscanf_r on the current reent block.
   WAITS: no
   entry: str, fmt, ...; exit: items assigned */
int sscanf(const char *str, const char *fmt, ...)
{
    int ret;
    va_list ap;
    FILE f;

    f._flags = __SRD;
    f._bf._base = f._p = (unsigned char *)str;
    f._bf._size = f._r = strlen(str);
    f._read = eofread;
    f._ub._base = NULL;
    f._lb._base = NULL;
    va_start(ap, fmt);
    ret = _vfscanf_r(_REENT, &f, fmt, ap);
    va_end(ap);
    return ret;
}

/* @implements 0x16ace8 us _sscanf_r
   WHAT IT DOES: Reentrant sscanf.
   HOW: as sscanf with the given reent block.
   WAITS: no
   entry: ptr, str, fmt, ...; exit: items assigned */
int _sscanf_r(struct _reent *ptr, const char *str, const char *fmt, ...)
{
    int ret;
    va_list ap;
    FILE f;

    f._flags = __SRD;
    f._bf._base = f._p = (unsigned char *)str;
    f._bf._size = f._r = strlen(str);
    f._read = eofread;
    f._ub._base = NULL;
    f._lb._base = NULL;
    va_start(ap, fmt);
    ret = _vfscanf_r(ptr, &f, fmt, ap);
    va_end(ap);
    return ret;
}
