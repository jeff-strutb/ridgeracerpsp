/* The newlib reentrant system call wrappers (retail 0x130d60 to 0x131018): each clears errno,
   calls the plain system call (the PSP file glue of LibcFileGlue.c) and copies errno into the
   reent when the call failed with -1 (newlib reent/*r.c). */

struct _reent {
    int _errno;
};

extern int errno;
int _write(int fd, const void *buf, unsigned n);
int _close(int fd);
int _fstat(int fd, int *st);
int _lseek(int fd, int off, int whence);
int _read(int fd, void *buf, unsigned n);

/* @implements 0x130d60 us _write_r
   WHAT IT DOES: C library write for a reent: write(fd, buf, cnt) with errno copied into the reent on failure.
   HOW: clears errno, calls _write, copies errno into ptr->_errno when the result is -1 and errno is set.
   WAITS: no
   entry: ptr = reent, fd, buf, cnt; exit: the result of _write */
int _write_r(struct _reent *ptr, int fd, const void *buf, unsigned cnt)
{
    int ret;

    errno = 0;
    if ((ret = _write(fd, buf, cnt)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

/* @implements 0x130e88 us _close_r
   WHAT IT DOES: C library close for a reent, errno copied into the reent on failure.
   HOW: as _write_r around _close.
   WAITS: no
   entry: ptr = reent, fd; exit: the result of _close */
int _close_r(struct _reent *ptr, int fd)
{
    int ret;

    errno = 0;
    if ((ret = _close(fd)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

/* @implements 0x130ee4 us _fstat_r
   WHAT IT DOES: C library fstat for a reent, errno copied into the reent on failure.
   HOW: as _write_r around _fstat.
   WAITS: no
   entry: ptr = reent, fd, st; exit: the result of _fstat */
int _fstat_r(struct _reent *ptr, int fd, int *st)
{
    int ret;

    errno = 0;
    if ((ret = _fstat(fd, st)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

/* @implements 0x130f48 us _lseek_r
   WHAT IT DOES: C library lseek for a reent, errno copied into the reent on failure.
   HOW: as _write_r around _lseek.
   WAITS: no
   entry: ptr = reent, fd, off, whence; exit: the result of _lseek */
int _lseek_r(struct _reent *ptr, int fd, int off, int whence)
{
    int ret;

    errno = 0;
    if ((ret = _lseek(fd, off, whence)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

/* @implements 0x130fb0 us _read_r
   WHAT IT DOES: C library read for a reent, errno copied into the reent on failure.
   HOW: as _write_r around _read.
   WAITS: no
   entry: ptr = reent, fd, buf, cnt; exit: the result of _read */
int _read_r(struct _reent *ptr, int fd, void *buf, unsigned cnt)
{
    int ret;

    errno = 0;
    if ((ret = _read(fd, buf, cnt)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}
