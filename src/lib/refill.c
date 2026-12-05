/* newlib libc/stdio/refill.c: lflush, __srefill. */
#include <stdio.h>
#include <reent.h>

extern void __smakebuf(FILE *);
extern void __sinit(struct _reent *);
extern void _free_r(struct _reent *, void *);
extern int _fwalk(struct _reent *, int (*)(FILE *));

#define CHECK_INIT(ptr) \
    do { \
        if (!(ptr)->__sdidinit) \
            __sinit(ptr); \
    } while (0)
#define HASUB(fp) ((fp)->_ub._base != NULL)
#define FREEUB(ptr, fp) \
    { \
        if ((fp)->_ub._base != (fp)->_ubuf) \
            _free_r(ptr, (char *)(fp)->_ub._base); \
        (fp)->_ub._base = NULL; \
    }

/* @implements 0x16a88c us lflush
   WHAT IT DOES: Flushes a stream if it is line buffered and being written.
   HOW: fflush when both __SLBF and __SWR are set, else 0.
   WAITS: no
   entry: fp; exit: fflush result or 0 */
static int lflush(FILE *fp)
{
    if ((fp->_flags & (__SLBF | __SWR)) == (__SLBF | __SWR))
        return fflush(fp);
    return 0;
}

/* @implements 0x16a8c8 us __srefill
   WHAT IT DOES: Refills a stream's input buffer.
   HOW: a stream that is not reading must be read/write and is switched (flushing pending output); pushed back data is dropped and, if some remains, returned first; a buffer is made when missing; for line buffered and unbuffered streams all line buffered output streams are flushed first; then the stream's read function fills the buffer; EOF sets __SEOF, errors __SERR.
   WAITS: no
   entry: fp; exit: 0 when data is available, EOF otherwise */
int __srefill(register FILE *fp)
{
    /* make sure stdio is set up */
    CHECK_INIT(_REENT);

    fp->_r = 0; /* largely a convenience for callers */

    /* SysV does not make this test; take it out for compatibility */
    if (fp->_flags & __SEOF)
        return EOF;

    /* if not already reading, have to be reading and writing */
    if ((fp->_flags & __SRD) == 0) {
        if ((fp->_flags & __SRW) == 0)
            return EOF;
        /* switch to reading */
        if (fp->_flags & __SWR) {
            if (fflush(fp))
                return EOF;
            fp->_flags &= ~__SWR;
            fp->_w = 0;
            fp->_lbfsize = 0;
        }
        fp->_flags |= __SRD;
    } else {
        /*
         * We were reading.  If there is an ungetc buffer,
         * we must have been reading from that.  Drop it,
         * restoring the previous buffer (if any).  If there
         * is anything in that buffer, return.
         */
        if (HASUB(fp)) {
            FREEUB(_REENT, fp);
            if ((fp->_r = fp->_ur) != 0) {
                fp->_p = fp->_up;
                return 0;
            }
        }
    }

    if (fp->_bf._base == NULL)
        __smakebuf(fp);

    /*
     * Before reading from a line buffered or unbuffered file,
     * flush all line buffered output files, per the ANSI C
     * standard.
     */
    if (fp->_flags & (__SLBF | __SNBF))
        _fwalk(_REENT, lflush);

    fp->_p = fp->_bf._base;
    fp->_r = (*fp->_read)(fp->_cookie, (char *)fp->_p, fp->_bf._size);
    fp->_flags &= ~__SMOD; /* buffer contents are again pristine */
    if (fp->_r <= 0) {
        if (fp->_r == 0)
            fp->_flags |= __SEOF;
        else {
            fp->_r = 0;
            fp->_flags |= __SERR;
        }
        return EOF;
    }
    return 0;
}
