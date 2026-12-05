/* newlib libc/stdio/fopen.c: _fopen_r, fopen. */
#include <stdio.h>
#include <reent.h>

extern int __sflags(struct _reent *, const char *, int *);
extern FILE *__sfp(struct _reent *);
extern int _open_r(struct _reent *, const char *, int, int);
extern int __sread(void *, char *, int);
extern int __swrite(void *, const char *, int);
extern fpos_t __sseek(void *, fpos_t, int);
extern int __sclose(void *);
extern int _fseek_r(struct _reent *, FILE *, long, int);

/* @implements 0x169d6c us _fopen_r
   WHAT IT DOES: Opens a file as a stream.
   HOW: __sflags for the mode, a free FILE from __sfp, _open_r with permissions 0666, then the library's read, write, seek and close functions are installed; an append stream is positioned at the end.
   WAITS: no
   entry: ptr, file, mode; exit: the stream, or null */
FILE *_fopen_r(struct _reent *ptr, const char *file, const char *mode)
{
    register FILE *fp;
    register int f;
    int flags, oflags;

    if ((flags = __sflags(ptr, mode, &oflags)) == 0)
        return NULL;
    if ((fp = __sfp(ptr)) == NULL)
        return NULL;

    if ((f = _open_r(ptr, file, oflags, 0666)) < 0) {
        fp->_flags = 0; /* release */
        return NULL;
    }

    fp->_file = f;
    fp->_flags = flags;
    fp->_cookie = (void *)fp;
    fp->_read = __sread;
    fp->_write = __swrite;
    fp->_seek = __sseek;
    fp->_close = __sclose;

    if (fp->_flags & __SAPP)
        _fseek_r(ptr, fp, 0, SEEK_END);

    return fp;
}

/* @implements 0x169e68 us fopen
   WHAT IT DOES: _fopen_r on the current reent block.
   HOW: _fopen_r (_REENT, file, mode).
   WAITS: no
   entry: file, mode; exit: the stream, or null */
FILE *fopen(const char *file, const char *mode)
{
    return _fopen_r(_REENT, file, mode);
}
