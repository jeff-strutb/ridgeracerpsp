/* newlib libc/stdio/stdio.c: the default read, write, seek and close functions of a FILE. */
#include <stdio.h>
#include <reent.h>
#include <unistd.h>

extern int _read_r(struct _reent *, int, void *, size_t);
extern int _write_r(struct _reent *, int, const void *, size_t);
extern off_t _lseek_r(struct _reent *, int, off_t, int);
extern int _close_r(struct _reent *, int);

/* @implements 0x12facc us __sread
   WHAT IT DOES: Default FILE read function: reads from the stream's descriptor and advances the stream's file offset.
   HOW: _read_r on the current reent block; a failed read clears __SOFF.
   WAITS: no
   entry: cookie (the FILE), buf, n; exit: bytes read or -1 */
int __sread(void *cookie, char *buf, int n)
{
    register FILE *fp = (FILE *)cookie;
    register int ret;

    ret = _read_r(_REENT, fp->_file, buf, n);

    /* If the read succeeded, update the current offset.  */

    if (ret >= 0)
        fp->_offset += ret;
    else
        fp->_flags &= ~__SOFF; /* paranoia */
    return ret;
}

/* @implements 0x12fb34 us __swrite
   WHAT IT DOES: Default FILE write function: writes to the stream's descriptor, seeking to the end first for append streams.
   HOW: _lseek_r (0, SEEK_END) when __SAPP is set, clears __SOFF, then _write_r.
   WAITS: no
   entry: cookie (the FILE), buf, n; exit: bytes written or -1 */
int __swrite(void *cookie, char const *buf, int n)
{
    register FILE *fp = (FILE *)cookie;

    if (fp->_flags & __SAPP)
        _lseek_r(_REENT, fp->_file, (off_t)0, SEEK_END);
    fp->_flags &= ~__SOFF; /* in case FAPPEND mode is set */
    return _write_r(_REENT, fp->_file, buf, n);
}

/* @implements 0x12fbbc us __sseek
   WHAT IT DOES: Default FILE seek function.
   HOW: _lseek_r on the stream's descriptor; on success records the offset and sets __SOFF, on -1 clears __SOFF.
   WAITS: no
   entry: cookie (the FILE), offset, whence; exit: the new position or -1 */
fpos_t __sseek(void *cookie, fpos_t offset, int whence)
{
    register FILE *fp = (FILE *)cookie;
    register off_t ret;

    ret = _lseek_r(_REENT, fp->_file, (off_t)offset, whence);
    if (ret == -1L)
        fp->_flags &= ~__SOFF;
    else {
        fp->_flags |= __SOFF;
        fp->_offset = ret;
    }
    return ret;
}

/* @implements 0x12fc28 us __sclose
   WHAT IT DOES: Default FILE close function.
   HOW: _close_r on the stream's descriptor.
   WAITS: no
   entry: cookie (the FILE); exit: _close_r result */
int __sclose(void *cookie)
{
    FILE *fp = (FILE *)cookie;

    return _close_r(_REENT, fp->_file);
}
