/* newlib libc/stdio/ftell.c: _ftell_r, ftell. */
#include <stdio.h>
#include <errno.h>
#include <reent.h>

extern void __sinit(struct _reent *);

#define CHECK_INIT(ptr) \
    do { \
        if (!(ptr)->__sdidinit) \
            __sinit(ptr); \
    } while (0)
#define HASUB(fp) ((fp)->_ub._base != NULL)

/* @implements 0x16a460 us _ftell_r
   WHAT IT DOES: Current position of a stream.
   HOW: flushes pending output, takes the offset of the underlying object (asking the seek function when it is not cached) and corrects it for unread input (including ungetc data) or buffered output.
   WAITS: no
   entry: ptr, fp; exit: the position, or -1 (ESPIPE when the stream cannot seek) */
long _ftell_r(struct _reent *ptr, register FILE *fp)
{
    fpos_t pos;

    /* Ensure stdio is set up */
    CHECK_INIT(_REENT);

    if (fp->_seek == NULL) {
        ptr->_errno = ESPIPE;
        return -1L;
    }

    /* Find offset of underlying I/O object, then
       adjust for buffered bytes.  */
    fflush(fp);
    if (fp->_flags & __SOFF)
        pos = fp->_offset;
    else {
        pos = (*fp->_seek)(fp->_cookie, (fpos_t)0, SEEK_CUR);
        if (pos == -1L)
            return pos;
    }
    if (fp->_flags & __SRD) {
        /*
         * Reading.  Any unread characters (including
         * those from ungetc) cause the position to be
         * smaller than that in the underlying object.
         */
        pos -= fp->_r;
        if (HASUB(fp))
            pos -= fp->_ur;
    } else if ((fp->_flags & __SWR) && fp->_p != NULL) {
        /*
         * Writing.  Any buffered characters cause the
         * position to be greater than that in the
         * underlying object.
         */
        pos += fp->_p - fp->_bf._base;
    }
    return pos;
}

/* @implements 0x16a55c us ftell
   WHAT IT DOES: _ftell_r on the current reent block.
   HOW: _ftell_r (_REENT, fp).
   WAITS: no
   entry: fp; exit: the position or -1 */
long ftell(FILE *fp)
{
    return _ftell_r(_REENT, fp);
}
