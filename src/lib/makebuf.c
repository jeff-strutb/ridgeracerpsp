/* newlib libc/stdio/makebuf.c: __smakebuf. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <reent.h>

extern int _fstat_r(struct _reent *, int, struct stat *);
extern int _isatty_r(int);
extern void *_malloc_r(struct _reent *, size_t);
extern fpos_t __sseek(void *, fpos_t, int);
extern void _cleanup_r(struct _reent *);

/* @implements 0x12dec0 us __smakebuf
   WHAT IT DOES: Gives a stream a buffer the first time it is written or read.
   HOW: an unbuffered stream uses its one byte buffer; otherwise fstat decides: character devices get line buffering when isatty says so, regular files with the library's seek function are marked optimisable (__SOPT), others __SNPT; a 1024 byte buffer is malloc'd, falling back to the one byte buffer when that fails.
   WAITS: no
   entry: fp; exit: none */
void __smakebuf(register FILE *fp)
{
    register size_t size, couldbetty;
    register void *p;
    struct stat st;

    if (fp->_flags & __SNBF) {
        fp->_bf._base = fp->_p = fp->_nbuf;
        fp->_bf._size = 1;
        return;
    }
    if (fp->_file < 0 || _fstat_r(_REENT, fp->_file, &st) < 0) {
        couldbetty = 0;
        /* Do not try to optimise fseek() */
        fp->_flags |= __SNPT;
        size = BUFSIZ;
    } else {
        couldbetty = (st.st_mode & S_IFMT) == S_IFCHR;
        size = BUFSIZ;
        /* Optimise fseek() only if it is a regular file.
           (The test for __sseek is mainly paranoia.)  */
        if ((st.st_mode & S_IFMT) == S_IFREG && fp->_seek == __sseek) {
            fp->_flags |= __SOPT;
            fp->_blksize = size;
        } else
            fp->_flags |= __SNPT;
    }
    if ((p = _malloc_r(_REENT, size)) == NULL) {
        fp->_flags |= __SNBF;
        fp->_bf._base = fp->_p = fp->_nbuf;
        fp->_bf._size = 1;
    } else {
        _REENT->__cleanup = _cleanup_r;
        fp->_flags |= __SMBF;
        fp->_bf._base = fp->_p = (unsigned char *)p;
        fp->_bf._size = size;
        if (couldbetty && _isatty_r(fp->_file))
            fp->_flags |= __SLBF;
    }
}
