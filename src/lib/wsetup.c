/* newlib libc/stdio/wsetup.c: __swsetup. */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <reent.h>

extern void __smakebuf(FILE *);
extern void _free_r(struct _reent *, void *);
extern void __sinit(struct _reent *);

/* Macros from local.h. */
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

/* @implements 0x12ba70 us __swsetup
   WHAT IT DOES: Prepares a stream for writing: turns a read/write stream into a writer, gives it a buffer and sets the write space.
   HOW: newlib __swsetup: initialises stdio on first use; fails (EOF) when the stream cannot write; drops pushed back data; allocates the buffer with __smakebuf; _w is 0 for line buffered (with _lbfsize = -size) and unbuffered streams, else the buffer size.
   WAITS: no
   entry: fp; exit: 0, or EOF */
int __swsetup(register FILE *fp)
{
    /* Make sure stdio is set up.  */
    CHECK_INIT(_REENT);

    /* If we are not writing, we must be reading... */
    if ((fp->_flags & __SWR) == 0) {
        /* If we are not reading, can't write */
        if ((fp->_flags & __SRW) == 0)
            return EOF;
        if (fp->_flags & __SRD) {
            /* clobber any ungetc data */
            if (HASUB(fp))
                FREEUB(_REENT, fp);
            fp->_flags &= ~(__SRD | __SEOF);
            fp->_r = 0;
            fp->_p = fp->_bf._base;
        }
        fp->_flags |= __SWR;
    }

    /* Make a buffer if necessary, then set _w.  */
    if (fp->_bf._base == NULL)
        __smakebuf(fp);
    if (fp->_flags & __SLBF) {
        /* It is line buffered, so make _lbfsize be -_bufsize
           for the putc() macro.  We will change _lbfsize back
           to 0 whenever we turn off __SWR.  */
        fp->_w = 0;
        fp->_lbfsize = -fp->_bf._size;
    } else
        fp->_w = fp->_flags & __SNBF ? 0 : fp->_bf._size;
    return 0;
}
