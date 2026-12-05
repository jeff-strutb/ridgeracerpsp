/* @cflags: -fno-builtin */
/* The newlib vfprintf front end (retail 0x1295c4 to 0x1296b8): the helpers that write the
   gathered output and print to an unbuffered stream through a temporary buffered one, and the
   vfprintf entry that starts the C library up on first use. */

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
char *_dtoa_r(struct _reent *r, double value, int mode, int ndigits, int *decpt, int *sign, char **rve);
union double_union {
    double d;
    unsigned long i[2];
};

int _vfprintf_r(struct _reent *r, struct __sFILE *fp, const char *fmt, va_list ap);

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
int __sbprintf(struct __sFILE *fp, const char *fmt, va_list ap)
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
int vfprintf(struct __sFILE *fp, const char *fmt, va_list ap)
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

#define BUF 348
#define FPT 0x100
#define DEFPREC 6
extern struct lconv_ { char *decimal_point; } *localeconv(void);
extern int isinf(double);
extern int isnan(double);
/* `_double < 0`: the call retail makes is 0x164c48, which symbols.csv names __gedf2 (by a call site elsewhere);
   libgcc's own order (eq ne gt ge lt le) makes 0x164c48 the real __ltdf2. */
extern int __gedf2(double a, double b);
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
        if (__sprint(fp, &uio)) \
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
    if (uio.uio_resid && __sprint(fp, &uio)) \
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

/* @implements 0x129730 us _vfprintf_r
   WHAT IT DOES: The printf engine: formats fmt0 with the arguments of ap into the stream fp.
   HOW: newlib vfprintf.c (the BSD 4.4 derived one): scans the format for conversions, collects the
   pieces (literal runs, padding, sign, the digits built backwards in buf) in an 8 entry iovec list and
   hands it to __sprint; %c and %s have the wide character forms (%C %S %lc %ls) through
   _wcrtomb_r / _wcsrtombs_r.
   WAITS: no
   entry: data = reent, fp = stream, fmt0, ap; exit: characters written, or -1 on a stream error */
int _vfprintf_r(struct _reent *data, struct __sFILE *fp, const char *fmt0, va_list ap)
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
    char *decimal_point = localeconv()->decimal_point;
    char softsign;
    double _double = 0;
    int expt;
    int expsize = 0;
    int ndig;
    char expstr[7];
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
        return __sbprintf(fp, fmt0, ap);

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
        case 'L':
            flags |= LONGDBL;
            goto rflag;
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
        case 'e':
        case 'E':
        case 'f':
        case 'g':
        case 'G':
            if (prec == -1) {
                prec = 6;
            } else if ((ch == 'g' || ch == 'G') && prec == 0)
                prec = 1;
            if (flags & LONGDBL) {
                _double = (double)va_arg(ap, double);
            } else {
                _double = va_arg(ap, double);
            }
            if (isinf(_double)) {
                if (__gedf2(_double, 0.0) < 0)
                    sign = '-';
                cp = "Inf";
                size = 3;
                break;
            }
            if (isnan(_double)) {
                cp = "NaN";
                size = 3;
                break;
            }
            flags |= FPT;
            cp = cvt(data, _double, prec, flags, &softsign, &expt, ch, &ndig);
            if (ch == 'g' || ch == 'G') {
                if (expt <= -4 || expt > prec)
                    ch = (ch == 'g') ? 'e' : 'E';
                else
                    ch = 'g';
            }
            if (ch <= 'e') {
                --expt;
                expsize = exponent(expstr, expt, ch);
                size = expsize + ndig;
                if (ndig > 1 || flags & ALT)
                    ++size;
            } else if (ch == 'f') {
                if (expt > 0) {
                    size = expt;
                    if (prec || flags & ALT)
                        size += prec + 1;
                } else if (prec || flags & ALT)
                    size = prec + 2;
                else
                    size = 1;
            } else if (expt >= ndig) {
                size = expt;
                if (flags & ALT)
                    ++size;
            } else
                size = ndig + (expt > 0 ? 1 : 2 - expt);
            if (softsign)
                sign = '-';
            break;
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

        if ((flags & FPT) == 0) {
            PRINT(cp, size);
        } else {
            if (ch >= 'f') {
                if (_double == 0) {
                    PRINT("0", 1);
                    if (expt < ndig || (flags & ALT) != 0) {
                        PRINT(decimal_point, 1);
                        PAD(ndig - 1, zeroes);
                    }
                } else if (expt <= 0) {
                    PRINT("0", 1);
                    if (expt || ndig) {
                        PRINT(decimal_point, 1);
                        PAD(-expt, zeroes);
                        PRINT(cp, ndig);
                    }
                } else if (expt >= ndig) {
                    PRINT(cp, ndig);
                    PAD(expt - ndig, zeroes);
                    if (flags & ALT)
                        PRINT(".", 1);
                } else {
                    PRINT(cp, expt);
                    cp += expt;
                    PRINT(".", 1);
                    PRINT(cp, ndig - expt);
                }
            } else {
                if (ndig > 1 || flags & ALT) {
                    ox[0] = *cp++;
                    ox[1] = '.';
                    PRINT(ox, 2);
                    if (_double) {
                        PRINT(cp, ndig - 1);
                    } else
                        PAD(ndig - 1, zeroes);
                } else
                    PRINT(cp, 1);
                PRINT(expstr, expsize);
            }
        }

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
