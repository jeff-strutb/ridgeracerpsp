/* newlib libc/stdio/ungetc.c: __submore, ungetc. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <reent.h>

extern void __sinit(struct _reent *);
extern void *_malloc_r(struct _reent *, size_t);
extern void *_realloc_r(struct _reent *, void *, size_t);

#define CHECK_INIT(ptr) \
    do { \
        if (!(ptr)->__sdidinit) \
            __sinit(ptr); \
    } while (0)
#define HASUB(fp) ((fp)->_ub._base != NULL)

/* @implements 0x16c4f0 us __submore
   NOTE: the three closing stores are written _p, _ub._base, _ub._size: sched1 issues the source-last store first (it kills fp and its value), then the tie goes to the lower luid.
   WHAT IT DOES: Makes the push back buffer of a stream bigger.
   HOW: the first time the reserve buffer is replaced by a malloc'd BUFSIZ one holding the saved bytes at its end; later the buffer is doubled with _realloc_r and the old contents copied to its upper half.
   WAITS: no
   entry: fp; exit: 0, or EOF when out of memory */
int __submore(register FILE *fp)
{
    register int i;
    register unsigned char *p;

    if (fp->_ub._base == fp->_ubuf) {
        /*
         * Get a new buffer (rather than expanding the old one).
         */
        if ((p = (unsigned char *)_malloc_r(_REENT, (size_t)BUFSIZ)) == NULL)
            return EOF;
        fp->_ub._base = p;
        fp->_ub._size = BUFSIZ;
        p += BUFSIZ - sizeof(fp->_ubuf);
        for (i = sizeof(fp->_ubuf); --i >= 0;)
            p[i] = fp->_ubuf[i];
        fp->_p = p;
        return 0;
    }
    i = fp->_ub._size;
    p = (unsigned char *)_realloc_r(_REENT, (void *)(fp->_ub._base), i << 1);
    if (p == NULL)
        return EOF;
    /* no overlap (hence can use memcpy) because we doubled the buffer itself */
    (void)memcpy((void *)(p + i), (void *)p, (size_t)i);
    fp->_p = p + i;
    fp->_ub._base = p;
    fp->_ub._size = i << 1;
    return 0;
}

/* @implements 0x16c5d8 us ungetc
   WHAT IT DOES: Pushes a character back onto an input stream.
   HOW: a read/write stream is first switched to reading; with push back already in use the character goes in front (growing the buffer through __submore when full); when it equals the character before the read pointer the pointer just moves back; otherwise the small reserve buffer takes it.
   WAITS: no
   entry: c, fp; exit: c, or EOF */
int ungetc(int c, register FILE *fp)
{
    if (c == EOF)
        return EOF;

    /* Ensure stdio has been initialized.  */
    CHECK_INIT(_REENT);

    /* After ungetc, we won't be at eof anymore */
    fp->_flags &= ~__SEOF;

    if ((fp->_flags & __SRD) == 0) {
        /*
         * Not already reading: no good unless reading-and-writing.
         * Otherwise, flush any current write stuff.
         */
        if ((fp->_flags & __SRW) == 0)
            return EOF;
        if (fp->_flags & __SWR) {
            if (fflush(fp))
                return EOF;
            fp->_flags &= ~__SWR;
            fp->_w = 0;
            fp->_lbfsize = 0;
        }
        fp->_flags |= __SRD;
    }
    c = (unsigned char)c;

    /*
     * If we are in the middle of ungetc'ing, just continue.
     * This may require expanding the current ungetc buffer.
     */
    if (HASUB(fp)) {
        if (fp->_r >= fp->_ub._size && __submore(fp))
            return EOF;
        *--fp->_p = c;
        fp->_r++;
        return c;
    }

    /*
     * If we can handle this by simply backing up, do so,
     * but never replace the original character.
     * (This makes sscanf() work when scanning `const' data.)
     */
    if (fp->_bf._base != NULL && fp->_p > fp->_bf._base && fp->_p[-1] == c) {
        fp->_p--;
        fp->_r++;
        return c;
    }

    /*
     * Create an ungetc buffer.
     * Initially, we will use the `reserve' buffer.
     */
    fp->_ur = fp->_r;
    fp->_up = fp->_p;
    fp->_ub._base = fp->_ubuf;
    fp->_ub._size = sizeof(fp->_ubuf);
    fp->_ubuf[sizeof(fp->_ubuf) - 1] = c;
    fp->_p = &fp->_ubuf[sizeof(fp->_ubuf) - 1];
    fp->_r = 1;
    return c;
}
