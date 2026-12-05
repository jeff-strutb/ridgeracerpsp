/* newlib libc/stdio/fdopen.c: _fdopen_r, fdopen. */
#include <stdio.h>
#include <fcntl.h>
#include <reent.h>

extern int __sflags(struct _reent *, const char *, int *);
extern FILE *__sfp(struct _reent *);
extern int __sread(void *, char *, int);
extern int __swrite(void *, const char *, int);
extern fpos_t __sseek(void *, fpos_t, int);
extern int __sclose(void *);

/* @implements 0x169b98 us _fdopen_r
   WHAT IT DOES: Makes a stream for an open descriptor.
   HOW: __sflags for the mode and a free FILE from __sfp, then the descriptor and the library's read, write, seek and close functions are installed.
   WAITS: no
   entry: ptr, fd, mode; exit: the stream, or null */
FILE *_fdopen_r(struct _reent *ptr, int fd, const char *mode)
{
    register FILE *fp;
    int flags, oflags;

    if ((flags = __sflags(ptr, mode, &oflags)) == 0)
        return 0;
    if ((fp = __sfp(ptr)) == 0)
        return 0;
    fp->_flags = flags;
    if (oflags & O_APPEND)
        fp->_flags |= __SAPP;
    fp->_file = fd;
    fp->_cookie = (void *)fp;
    fp->_read = __sread;
    fp->_write = __swrite;
    fp->_seek = __sseek;
    fp->_close = __sclose;
    return fp;
}

/* @implements 0x169c54 us fdopen
   WHAT IT DOES: _fdopen_r on the current reent block.
   HOW: _fdopen_r (_REENT, fd, mode).
   WAITS: no
   entry: fd, mode; exit: the stream, or null */
FILE *fdopen(int fd, const char *mode)
{
    return _fdopen_r(_REENT, fd, mode);
}
