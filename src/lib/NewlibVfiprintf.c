/* @cflags: -fno-builtin */
/* newlib is built without builtins: memset(&ps, 0, 8) stays a call (retail 0x1309f8). */
/* The newlib vfiprintf (integer only) front end (retail 0x12fc4c to 0x12fd40): the helpers that write the
   gathered output and print to an unbuffered stream through a temporary buffered one, and the
   vfiprintf entry that starts the C library up on first use. */

#include <stdarg.h>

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
int _vfiprintf_r(struct _reent *r, struct __sFILE *fp, const char *fmt, va_list ap);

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
int __sbprintf_i(struct __sFILE *fp, const char *fmt, va_list ap)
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
int vfiprintf(struct __sFILE *fp, const char *fmt, va_list ap)
{
    if (!_impure_ptr->__sdidinit)
        __sinit(_impure_ptr);
    return _vfiprintf_r(_impure_ptr, fp, fmt, ap);
}

typedef struct {
    int __count;
    int __value;
} mbstate_t;

extern int __swsetup(struct __sFILE *fp);
extern void *_malloc_r(struct _reent *r, unsigned int n);
extern void free(void *p);
extern int _wcrtomb_r(struct _reent *r, char *s, int wc, mbstate_t *ps);
extern int _wcsrtombs_r(struct _reent *r, char *dst, const int **src, unsigned int len, mbstate_t *ps);
extern void *memset(void *s, int c, unsigned int n);
extern void *memchr(const void *s, int c, unsigned int n);
extern unsigned int strlen(const char *s);

typedef unsigned long long u_quad_t;
typedef long long quad_t;

#define ALT 0x001
#define HEXPREFIX 0x002
#define LADJUST 0x004
#define LONGDBL 0x008
#define LONGINT 0x010
#define QUADINT 0x020
#define SHORTINT 0x040
#define ZEROPAD 0x080

#define BUF 40
#define PADSIZE 16
#define NIOV 8

#define to_digit(c) ((c) - '0')
#define is_digit(c) ((unsigned)to_digit(c) <= 9)
#define to_char(n) ((n) + '0')

#define PRINT(ptr, len) { \
    iovp->iov_base = ptr; \
    iovp->iov_len = len; \
    uio.uio_resid += len; \
    iovp++; \
    if (++uio.uio_iovcnt >= NIOV) { \
        if (__sprint_i(fp, &uio)) \
            goto error; \
        iovp = iov; \
    } \
}
#define PAD(howmany, with) { \
    if ((n = (howmany)) > 0) { \
        while (n > PADSIZE) { \
            PRINT(with, PADSIZE); \
            n -= PADSIZE; \
        } \
        PRINT(with, n); \
    } \
}
#define FLUSH() { \
    if (uio.uio_resid && __sprint_i(fp, &uio)) \
        goto error; \
    uio.uio_iovcnt = 0; \
    iovp = iov; \
}

#define SARG() \
    (flags & QUADINT ? va_arg(ap, quad_t) : \
     flags & LONGINT ? va_arg(ap, long) : \
     flags & SHORTINT ? (long)(short)va_arg(ap, int) : \
     (long)va_arg(ap, int))
#define UARG() \
    (flags & QUADINT ? va_arg(ap, u_quad_t) : \
     flags & LONGINT ? va_arg(ap, unsigned long) : \
     flags & SHORTINT ? (unsigned long)(unsigned short)va_arg(ap, int) : \
     (unsigned long)va_arg(ap, unsigned int))

/* @implements 0x12fdb8 us _vfiprintf_r
   WHAT IT DOES: The integer-only printf engine: formats fmt0 with the arguments of ap into the stream fp.
   HOW: newlib vfiprintf.c (the BSD 4.4 derived one): scans the format for conversions, collects the
   pieces (literal runs, padding, sign, the digits built backwards in buf) in an 8 entry iovec list and
   hands it to __sprint_i; %c and %s have the wide character forms (%C %S %lc %ls) through
   _wcrtomb_r / _wcsrtombs_r.
   WAITS: no
   entry: data = reent, fp = stream, fmt0, ap; exit: characters written, or -1 on a stream error */
int _vfiprintf_r(struct _reent *data, struct __sFILE *fp, const char *fmt0, va_list ap)
{
    register char *fmt;
    register int ch;
    register int n, m;
    register char *cp;
    register struct __siov *iovp;
    register int flags;
    int ret;
    int width;
    int prec;
    char sign;
    u_quad_t _uquad;
    int base;
#define OCT 0
#define DEC 1
#define HEX 2
    int dprec;
    int realsz;
    int size;
    char *xdigs = 0;
    struct __suio uio;
    struct __siov iov[NIOV];
    char buf[BUF];
    char ox[2];
    char *malloc_buf = 0;
    static const char blanks[PADSIZE] = {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
                                         ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
    static const char zeroes[PADSIZE] = {'0', '0', '0', '0', '0', '0', '0', '0',
                                         '0', '0', '0', '0', '0', '0', '0', '0'};

    if ((((fp)->_flags & 8) == 0 || (fp)->_bf._base == 0) && __swsetup(fp))
        return -1;

    if ((fp->_flags & (2 | 8 | 0x10)) == (2 | 8) && fp->_file >= 0)
        return __sbprintf_i(fp, fmt0, ap);

    fmt = (char *)fmt0;
    uio.uio_iov = iovp = iov;
    uio.uio_resid = 0;
    uio.uio_iovcnt = 0;
    ret = 0;

    for (;;) {
        for (cp = fmt; *fmt != '\0' && *fmt != '%'; fmt++)
            ;
        if ((m = fmt - cp) != 0) {
            PRINT(cp, m);
            ret += m;
        }
        if (*fmt == '\0')
            goto done;
        fmt++;

        flags = 0;
        dprec = 0;
        width = 0;
        prec = -1;
        sign = '\0';

    rflag:
        ch = *fmt++;
    reswitch:
        switch (ch) {
        case ' ':
            if (!sign)
                sign = ' ';
            goto rflag;
        case '#':
            flags |= ALT;
            goto rflag;
        case '*':
            if ((width = va_arg(ap, int)) >= 0)
                goto rflag;
            width = -width;
        case '-':
            flags |= LADJUST;
            goto rflag;
        case '+':
            sign = '+';
            goto rflag;
        case '.':
            if ((ch = *fmt++) == '*') {
                if ((prec = va_arg(ap, int)) < 0)
                    prec = -1;
                goto rflag;
            }
            n = 0;
            while (is_digit(ch)) {
                n = 10 * n + to_digit(ch);
                ch = *fmt++;
            }
            prec = n < 0 ? -1 : n;
            goto reswitch;
        case '0':
            flags |= ZEROPAD;
            goto rflag;
        case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
            n = 0;
            do {
                n = 10 * n + to_digit(ch);
                ch = *fmt++;
            } while (is_digit(ch));
            width = n;
            goto reswitch;
        case 'h':
            flags |= SHORTINT;
            goto rflag;
        case 'l':
            if (*fmt == 'l') {
                fmt++;
                flags |= QUADINT;
            } else
                flags |= LONGINT;
            goto rflag;
        case 'q':
            flags |= QUADINT;
            goto rflag;
        case 'C':
        case 'c':
            cp = buf;
            if (ch == 'C' || (flags & LONGINT)) {
                mbstate_t ps;

                memset((void *)&ps, '\0', sizeof(mbstate_t));
                if ((size = (int)_wcrtomb_r(data, cp, (int)va_arg(ap, int), &ps)) == -1)
                    goto error;
            } else {
                *cp = va_arg(ap, int);
                size = 1;
            }
            sign = '\0';
            break;
        case 'D':
            flags |= LONGINT;
        case 'd':
        case 'i':
            _uquad = SARG();
            if ((quad_t)_uquad < 0) {
                _uquad = -_uquad;
                sign = '-';
            }
            base = DEC;
            goto number;
        case 'n':
            if (flags & QUADINT)
                *va_arg(ap, quad_t *) = ret;
            else if (flags & LONGINT)
                *va_arg(ap, long *) = ret;
            else if (flags & SHORTINT)
                *va_arg(ap, short *) = ret;
            else
                *va_arg(ap, int *) = ret;
            continue;
        case 'O':
            flags |= LONGINT;
        case 'o':
            _uquad = UARG();
            base = OCT;
            goto nosign;
        case 'p':
            _uquad = (unsigned long)va_arg(ap, void *);
            base = HEX;
            xdigs = "0123456789abcdef";
            flags |= HEXPREFIX;
            ch = 'x';
            goto nosign;
        case 'S':
        case 's':
            sign = '\0';
            if ((cp = va_arg(ap, char *)) == 0) {
                cp = "(null)";
                size = 6;
            } else if (ch == 'S' || (flags & LONGINT)) {
                mbstate_t ps;
                const int *wcp;

                wcp = (const int *)cp;
                size = m = 0;
                memset((void *)&ps, '\0', sizeof(mbstate_t));
                if (prec >= 0) {
                    while (1) {
                        if (wcp[m] == 0)
                            break;
                        if ((n = (int)_wcrtomb_r(data, buf, wcp[m], &ps)) == -1)
                            goto error;
                        if (n + size > prec)
                            break;
                        m += 1;
                        size += n;
                        if (size == prec)
                            break;
                    }
                } else {
                    if ((size = (int)_wcsrtombs_r(data, 0, &wcp, 0, &ps)) == -1)
                        goto error;
                    wcp = (const int *)cp;
                }
                if (size == 0)
                    break;
                if ((malloc_buf = (char *)_malloc_r(data, size + 1)) == 0)
                    goto error;
                memset((void *)&ps, '\0', sizeof(mbstate_t));
                if (_wcsrtombs_r(data, malloc_buf, &wcp, size, &ps) != size)
                    goto error;
                cp = malloc_buf;
                cp[size] = '\0';
            } else if (prec >= 0) {
                char *p = memchr(cp, 0, prec);

                if (p != 0) {
                    size = p - cp;
                    if (size > prec)
                        size = prec;
                } else
                    size = prec;
            } else
                size = strlen(cp);
            break;
        case 'U':
            flags |= LONGINT;
        case 'u':
            _uquad = UARG();
            base = DEC;
            goto nosign;
        case 'X':
            xdigs = "0123456789ABCDEF";
            goto hex;
        case 'x':
            xdigs = "0123456789abcdef";
        hex:
            _uquad = UARG();
            base = HEX;
            if (flags & ALT && _uquad != 0)
                flags |= HEXPREFIX;
        nosign:
            sign = '\0';
        number:
            if ((dprec = prec) >= 0)
                flags &= ~ZEROPAD;
            cp = buf + BUF;
            if (_uquad != 0 || prec != 0) {
                switch (base) {
                case OCT:
                    do {
                        *--cp = to_char(_uquad & 7);
                        _uquad >>= 3;
                    } while (_uquad);
                    if (flags & ALT && *cp != '0')
                        *--cp = '0';
                    break;
                case DEC:
                    while (_uquad >= 10) {
                        *--cp = to_char(_uquad % 10);
                        _uquad /= 10;
                    }
                    *--cp = to_char(_uquad);
                    break;
                case HEX:
                    do {
                        *--cp = xdigs[_uquad & 15];
                        _uquad >>= 4;
                    } while (_uquad);
                    break;
                default:
                    cp = "bug in vfprintf: bad base";
                    size = strlen(cp);
                    goto skipsize;
                }
            } else if (base == OCT && (flags & ALT))
                *--cp = '0';
            size = buf + BUF - cp;
        skipsize:
            break;
        default:
            if (ch == '\0')
                goto done;
            cp = buf;
            *cp = ch;
            size = 1;
            sign = '\0';
            break;
        }

        realsz = dprec > size ? dprec : size;
        if (sign)
            realsz++;
        else if (flags & HEXPREFIX)
            realsz += 2;

        if ((flags & (LADJUST | ZEROPAD)) == 0)
            PAD(width - realsz, blanks);

        if (sign) {
            PRINT(&sign, 1);
        } else if (flags & HEXPREFIX) {
            ox[0] = '0';
            ox[1] = ch;
            PRINT(ox, 2);
        }

        if ((flags & (LADJUST | ZEROPAD)) == ZEROPAD)
            PAD(width - realsz, zeroes);

        PAD(dprec - size, zeroes);

        PRINT(cp, size);

        if (flags & LADJUST)
            PAD(width - realsz, blanks);

        ret += width > realsz ? width : realsz;

        FLUSH();
        if (malloc_buf != 0) {
            free(malloc_buf);
            malloc_buf = 0;
        }
    }
done:
    FLUSH();
error:
    if (malloc_buf != 0)
        free(malloc_buf);
    return ((fp->_flags & 0x40) != 0 ? -1 : ret);
}
