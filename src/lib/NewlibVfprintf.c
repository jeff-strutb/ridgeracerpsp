/* The newlib vfprintf front end (retail 0x1295c4 to 0x1296b8): the helpers that write the
   gathered output and print to an unbuffered stream through a temporary buffered one, and the
   vfprintf entry that starts the C library up on first use. */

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
char *_dtoa_r(struct _reent *r, double value, int mode, int ndigits, int *decpt, int *sign, char **rve);
union double_union {
    double d;
    unsigned long i[2];
};

int _vfprintf_r(struct _reent *r, struct __sFILE *fp, const char *fmt, void *ap);

/* @implements 0x1295c4 us __sprint
   WHAT IT DOES: Writes the gathered output list of printf to the stream, then empties the list.
   HOW: returns 0 at once when nothing is pending, else __sfvwrite; the list is cleared either way.
   WAITS: no
   entry: fp = stream, uio = the pending list; exit: 0, or __sfvwrite's error */
int __sprint(struct __sFILE *fp, struct __suio *uio)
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

/* @implements 0x129610 us __sbprintf
   WHAT IT DOES: printf to an unbuffered stream: formats into a 1024 byte buffer on the stack
   through a temporary stream copied from fp, then flushes it to the real one.
   HOW: copies flags (without the unbuffered bit), file, cookie and write function, points the
   buffer at the stack, vfprintf's into it and fflush es; the error flag is copied back.
   WAITS: no
   entry: fp = stream, fmt, ap; exit: characters written or -1 */
int __sbprintf(struct __sFILE *fp, const char *fmt, void *ap)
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

    ret = vfprintf(&fake, fmt, ap);
    if (ret >= 0 && fflush(&fake))
        ret = -1;
    if (fake._flags & 0x40)
        fp->_flags |= 0x40;
    return ret;
}

/* @implements 0x1296b8 us vfprintf
   WHAT IT DOES: C vfprintf: formats to a stream with a va_list.
   HOW: starts the C library if it has not been started (__sinit), then _vfprintf_r with the
   global reent.
   WAITS: no
   entry: fp, fmt, ap; exit: characters written or -1 */
int vfprintf(struct __sFILE *fp, const char *fmt, void *ap)
{
    if (!_impure_ptr->__sdidinit)
        __sinit(_impure_ptr);
    return _vfprintf_r(_impure_ptr, fp, fmt, ap);
}

/* @implements 0x12b138 us cvt
   WHAT IT DOES: Converts a double to its digit string for the e, f and g formats of printf.
   HOW: newlib vfprintf cvt: mode 3 (digits after the point) for f, else mode 2 (significant
   digits, one more for e/E); takes the sign off the value, calls _dtoa_r and pads the digits with
   zeros up to the requested count unless g without the alternate form.
   WAITS: no
   entry: data = reent, value, ndigits, flags (1 = alternate form), sign out, decpt out, ch =
   format letter, length out; exit: the digits (length = number of them) */
static char *cvt(struct _reent *data, double value, int ndigits, int flags, char *sign, int *decpt,
                 int ch, int *length)
{
    int mode, dsgn;
    char *digits, *bp, *rve;
    union double_union tmp;

    if (ch == 'f') {
        mode = 3;
    } else {
        if (ch == 'e' || ch == 'E') {
            ndigits++;
        }
        mode = 2;
    }
    tmp.d = value;
    if (tmp.i[1] & 0x80000000) {
        value = -value;
        *sign = '-';
    } else
        *sign = '\000';
    digits = _dtoa_r(data, value, mode, ndigits, decpt, &dsgn, &rve);
    if ((ch != 'g' && ch != 'G') || flags & 1) {
        bp = digits + ndigits;
        if (ch == 'f') {
            if (*digits == '0' && value)
                *decpt = -ndigits + 1;
            bp += *decpt;
        }
        if (value == 0)
            rve = bp;
        while (rve < bp)
            *rve++ = '0';
    }
    *length = rve - digits;
    return digits;
}

/* @implements 0x12b300 us exponent
   WHAT IT DOES: Writes the exponent part of a printf %e number: the letter, the sign and at least
   two digits.
   HOW: newlib vfprintf exponent: digits generated backwards into a 40 byte buffer, then copied.
   WAITS: no
   entry: p0 = output, exp = the exponent, fmtch = 'e' or 'E'; exit: number of characters written */
static int exponent(char *p0, int exp, int fmtch)
{
    char *p, *t;
    char expbuf[40];

    p = p0;
    *p++ = fmtch;
    if (exp < 0) {
        exp = -exp;
        *p++ = '-';
    } else
        *p++ = '+';
    t = expbuf + 40;
    if (exp > 9) {
        do {
            *--t = (exp % 10) + '0';
        } while ((exp /= 10) > 9);
        *--t = exp + '0';
        for (; t < expbuf + 40; *p++ = *t++)
            ;
    } else {
        *p++ = '0';
        *p++ = exp + '0';
    }
    return p - p0;
}
