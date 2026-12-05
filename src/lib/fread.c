/* newlib libc/stdio/fread.c: fread. */
#include <stdio.h>
#include <string.h>

extern int __srefill(FILE *);

/* @draft 0x169e94 us fread
   NOTE: 3 words differ: the fp->_p += r in the copy loop is formed in v1 in retail and in v0 here (a temporary register choice); cause not found.
   WHAT IT DOES: Reads count items of size bytes from a stream.
   HOW: copies from the stream's buffer, refilling it with __srefill whenever more is wanted than it holds; a refill failure returns the whole items read so far.
   WAITS: no
   entry: buf, size, count, fp; exit: items read */
size_t fread(void *buf, size_t size, size_t count, FILE *fp)
{
    register size_t resid;
    register char *p;
    register int r;
    size_t total;

    if ((resid = count * size) == 0)
        return 0;
    if (fp->_r < 0)
        fp->_r = 0;
    total = resid;
    p = buf;
    while (resid > (r = fp->_r)) {
        (void)memcpy((void *)p, (void *)fp->_p, (size_t)r);
        /* fp->_r = 0 ... done in __srefill */
        p += r;
        resid -= r;
        fp->_p += r;
        if (__srefill(fp)) {
            /* no more input: return partial result */
            return (total - resid) / size;
        }
    }
    (void)memcpy((void *)p, (void *)fp->_p, resid);
    fp->_r -= resid;
    fp->_p += resid;
    return count;
}
