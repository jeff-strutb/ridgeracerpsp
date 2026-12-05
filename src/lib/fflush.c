/* newlib libc/stdio/fflush.c: fflush. */
#include <stdio.h>
#include <reent.h>

extern int _fwalk(struct _reent *, int (*)(FILE *));
extern void __sinit(struct _reent *);

#define CHECK_INIT(ptr) \
    do { \
        if (!(ptr)->__sdidinit) \
            __sinit(ptr); \
    } while (0)

/* @draft 0x12d160 us fflush
   NOTE: 7 of 61 words differ: retail keeps the flags (lh) in v1 and returns through v1, here the return value is formed in a0 (a register choice around the CHECK_INIT call); cause not found.
   WHAT IT DOES: Writes out the buffered data of a stream; fflush (NULL) flushes every open stream.
   HOW: newlib fflush: a null stream walks all streams with _fwalk; a stream that is not writing or has no buffer has nothing to do; otherwise the buffered bytes are written with the stream's write function until all are out, a failed write sets __SERR and gives EOF.
   WAITS: no
   entry: fp; exit: 0, or EOF */
int fflush(register FILE *fp)
{
    register unsigned char *p;
    register int n, t;

    if (fp == NULL)
        return _fwalk(_REENT, fflush);

    CHECK_INIT(_REENT);

    t = fp->_flags;
    if ((t & __SWR) == 0)
        return 0;

    if ((p = fp->_bf._base) == NULL)
        return 0;

    n = fp->_p - p; /* write this much */

    /*
     * Set these immediately to allow exchange_flush() to ...
     */
    fp->_p = p;
    fp->_w = t & (__SLBF | __SNBF) ? 0 : fp->_bf._size;

    while (n > 0) {
        t = (*fp->_write)(fp->_cookie, (char *)p, n);
        if (t <= 0) {
            fp->_flags |= __SERR;
            return EOF;
        }
        p += t;
        n -= t;
    }
    return 0;
}
