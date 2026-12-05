/* The newlib vfiprintf (integer only) front end (retail 0x12fc4c to 0x12fd40): the helpers that write the
   gathered output and print to an unbuffered stream through a temporary buffered one, and the
   vfiprintf entry that starts the C library up on first use. */

struct __sbuf {
    unsigned char *_base;
    int _size;
};

struct __siov {
    const void *iov_base;
    unsigned int iov_len;
};

struct __suio {
    struct __siov *uio_iov;
    int uio_iovcnt;
    int uio_resid;
};

/* The stream structure of this newlib (88 bytes in all; only the part used here is named). */
struct __sFILE {
    unsigned char *_p;
    int _r;
    int _w;
    short _flags;
    short _file;
    struct __sbuf _bf;
    int _lbfsize;
    void *_cookie;
    int (*_read)();
    int (*_write)();
    char m40[48];
};

struct _reent {
    char m0[56];
    int __sdidinit;
};

extern struct _reent *_impure_ptr;

int __sfvwrite(struct __sFILE *fp, struct __suio *uio);
int fflush(struct __sFILE *fp);
void __sinit(struct _reent *r);
int _vfiprintf_r(struct _reent *r, struct __sFILE *fp, const char *fmt, void *ap);

/* @implements 0x12fc4c us __sprint_i
   WHAT IT DOES: Writes the gathered output list of printf to the stream, then empties the list.
   HOW: returns 0 at once when nothing is pending, else __sfvwrite; the list is cleared either way.
   WAITS: no
   entry: fp = stream, uio = the pending list; exit: 0, or __sfvwrite's error */
int __sprint_i(struct __sFILE *fp, struct __suio *uio)
{
    int err;

    if (uio->uio_resid == 0) {
        uio->uio_iovcnt = 0;
        return 0;
    }
    err = __sfvwrite(fp, uio);
    uio->uio_resid = 0;
    uio->uio_iovcnt = 0;
    return err;
}

/* @implements 0x12fc98 us __sbprintf_i
   WHAT IT DOES: printf to an unbuffered stream: formats into a 1024 byte buffer on the stack
   through a temporary stream copied from fp, then flushes it to the real one.
   HOW: copies flags (without the unbuffered bit), file, cookie and write function, points the
   buffer at the stack, vfprintf's into it and fflush es; the error flag is copied back.
   WAITS: no
   entry: fp = stream, fmt, ap; exit: characters written or -1 */
int __sbprintf_i(struct __sFILE *fp, const char *fmt, void *ap)
{
    int ret;
    struct __sFILE fake;
    unsigned char buf[1024];

    fake._flags = fp->_flags & ~2;
    fake._file = fp->_file;
    fake._cookie = fp->_cookie;
    fake._write = fp->_write;

    fake._bf._base = fake._p = buf;
    fake._bf._size = fake._w = sizeof(buf);
    fake._lbfsize = 0;

    ret = vfiprintf(&fake, fmt, ap);
    if (ret >= 0 && fflush(&fake))
        ret = -1;
    if (fake._flags & 0x40)
        fp->_flags |= 0x40;
    return ret;
}

/* @implements 0x12fd40 us vfiprintf
   WHAT IT DOES: C vfiprintf: formats to a stream with a va_list.
   HOW: starts the C library if it has not been started (__sinit), then _vfiprintf_r with the
   global reent.
   WAITS: no
   entry: fp, fmt, ap; exit: characters written or -1 */
int vfiprintf(struct __sFILE *fp, const char *fmt, void *ap)
{
    if (!_impure_ptr->__sdidinit)
        __sinit(_impure_ptr);
    return _vfiprintf_r(_impure_ptr, fp, fmt, ap);
}
