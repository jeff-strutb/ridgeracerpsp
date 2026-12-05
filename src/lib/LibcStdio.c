/* Standard I/O of the PSP C library (newlib): fclose (retail 0x169a84), written for the library's
   FILE record as that newlib release laid it out (flags at +12, buffer at +16, cookie at +28,
   close hook at +44, the unget buffer at +48 with its inline spare at +64, the line buffer at
   +68). The current reent is _impure_ptr; its init flag is at +56. */

typedef struct FILE_ {
    unsigned char *p;
    int r;
    int w;
    short flags;
    short file;
    unsigned char *buf_base;
    int buf_size;
    int lbfsize;
    void *cookie;
    int (*read)(void *, char *, int);
    int (*write)(void *, const char *, int);
    int (*seek)(void *, int, int);
    int (*close)(void *);
    unsigned char *ub_base;
    int ub_size;
    unsigned char *up;
    int ur;
    unsigned char ubuf[3];
    unsigned char nbuf[1];
    unsigned char *lb_base;
    int lb_size;
} FILE_;

struct Reent_ {
    int err;
    int pad[13];
    int sdidinit;
    void (*cleanup)(struct Reent_ *);
};

extern struct Reent_ *_impure_ptr;
extern void __sinit(struct Reent_ *);
extern int fflush(FILE_ *);
extern void _free_r(struct Reent_ *, void *);
extern void *malloc(unsigned);
extern int _cleanup_r(struct Reent_ *);

extern const char _ctype_[];
#define isspace(c) ((_ctype_ + 1)[(c)] & 8)
#define isdigit(c) ((_ctype_ + 1)[(c)] & 4)
#define isalpha(c) ((_ctype_ + 1)[(c)] & 3)
#define isupper(c) ((_ctype_ + 1)[(c)] & 1)

extern int errno;
extern int _open(const char *, int, int);
typedef unsigned char u_char;

extern int f_16c830(struct Reent_ *, void *, void *, void *);

/* @implements 0x169a84 us fclose
   WHAT IT DOES: closes a stdio stream
   HOW: flushes it when it was written, runs its close hook, frees its buffer, unget buffer and line buffer, and marks the record free; returns 0 or -1 (EOF) when the close hook failed
   WAITS: no
   entry/exit: see the C signature. */
int fclose(FILE_ *fp) {
    int r;
    if (fp == 0) return 0;
    if (!_impure_ptr->sdidinit) __sinit(_impure_ptr);
    if (fp->flags == 0) return 0;
    r = fp->flags & 0x8 ? fflush(fp) : 0;
    if (fp->close != 0 && fp->close(fp->cookie) < 0) r = -1;
    if (fp->flags & 0x80) _free_r(_impure_ptr, fp->buf_base);
    if (fp->ub_base != 0) {
        if (fp->ub_base != fp->ubuf) _free_r(_impure_ptr, fp->ub_base);
        fp->ub_base = 0;
    }
    if (fp->lb_base != 0) {
        _free_r(_impure_ptr, fp->lb_base);
        fp->lb_base = 0;
    }
    fp->flags = 0;
    return r;
}

/* @implements 0x16a7f8 us _open_r
   WHAT IT DOES: reentrant open: the C library's _open with the error number copied into the reent
   HOW: clears errno, calls _open, and on a -1 result with errno set stores it into rptr->err
   WAITS: no
   entry/exit: see the C signature. */
int _open_r(struct Reent_ *rptr, const char *file, int flags, int mode) {
    int ret;
    errno = 0;
    if ((ret = _open(file, flags, mode)) == -1 && errno != 0) rptr->err = errno;
    return ret;
}

/* @implements 0x16ad70 us strchr
   WHAT IT DOES: finds the first occurrence of a char in a string
   HOW: scans a word at a time while the string is word aligned and no word holds a NUL or the char, then byte by byte; NULL when the char is not found
   WAITS: no
   entry/exit: see the C signature. */
#define UNALIGNED(X) ((long)(X) & 3)
#define DETECTNULL(X) (((X) - 0x01010101) & ~(X) & 0x80808080)
#define DETECTCHAR(X, MASK) (DETECTNULL((X) ^ (MASK)))
char *strchr(const char *s1, int i) {
    const unsigned char *s = (const unsigned char *)s1;
    unsigned char c = i;
    unsigned long mask, j;
    unsigned long *aligned_addr;

    if (!UNALIGNED(s)) {
        mask = 0;
        for (j = 0; j < 4; j++) mask = (mask << 8) | c;
        aligned_addr = (unsigned long *)s;
        while (!DETECTNULL(*aligned_addr) && !DETECTCHAR(*aligned_addr, mask)) aligned_addr++;
        s = (unsigned char *)aligned_addr;
    }
    while (*s && *s != c) s++;
    if (*s == c) return (char *)s;
    return 0;
}

/* @implements 0x16b7e8 us _strtoll_r
   WHAT IT DOES: converts a string to a signed long long in a base (0 picks 8, 10 or 16 from the prefix)
   HOW: like _strtoull_r, with the overflow cutoff taken from the sign: LLONG_MAX, or the magnitude of LLONG_MIN for a negative number
   WAITS: no
   entry/exit: see the C signature. */
long long _strtoll_r(struct Reent_ *rptr, const char *nptr, char **endptr, int base) {
    register const char *s = nptr;
    register unsigned long long acc;
    register int c;
    register unsigned long long cutoff;
    register int neg = 0, any, cutlim;

    do {
        c = *s++;
    } while (isspace(c));
    if (c == '-') {
        neg = 1;
        c = *s++;
    } else if (c == '+')
        c = *s++;
    if ((base == 0 || base == 16) && c == '0' && (*s == 'x' || *s == 'X')) {
        c = s[1];
        s += 2;
        base = 16;
    }
    if (base == 0) base = c == '0' ? 8 : 10;
    cutoff = neg ? -(unsigned long long)(-0x7fffffffffffffffLL - 1) : 0x7fffffffffffffffLL;
    cutlim = cutoff % (unsigned long long)base;
    cutoff /= (unsigned long long)base;
    for (acc = 0, any = 0;; c = *s++) {
        if (isdigit(c))
            c -= '0';
        else if (isalpha(c))
            c -= isupper(c) ? 'A' - 10 : 'a' - 10;
        else
            break;
        if (c >= base) break;
        if (any < 0 || acc > cutoff || (acc == cutoff && c > cutlim))
            any = -1;
        else {
            any = 1;
            acc *= base;
            acc += c;
        }
    }
    if (any < 0) {
        acc = neg ? -0x7fffffffffffffffLL - 1 : 0x7fffffffffffffffLL;
        rptr->err = 34;
    } else if (neg)
        acc = -acc;
    if (endptr != 0) *endptr = (char *)(any ? s - 1 : nptr);
    return acc;
}

/* @implements 0x16babc us _strtoul_r
   WHAT IT DOES: converts a string to an unsigned long in a base (0 picks 8, 10 or 16 from the prefix)
   HOW: skips white space and a sign, reads digits and letters while they fit under the base with an overflow cutoff; stores the end pointer; ERANGE and ULONG_MAX on overflow
   WAITS: no
   entry/exit: see the C signature. */
unsigned long _strtoul_r(struct Reent_ *rptr, const char *nptr, char **endptr, int base) {
    register const char *s = nptr;
    register unsigned long acc;
    register int c;
    register unsigned long cutoff;
    register int neg = 0, any, cutlim;

    do {
        c = *s++;
    } while (isspace(c));
    if (c == '-') {
        neg = 1;
        c = *s++;
    } else if (c == '+')
        c = *s++;
    if ((base == 0 || base == 16) && c == '0' && (*s == 'x' || *s == 'X')) {
        c = s[1];
        s += 2;
        base = 16;
    }
    if (base == 0) base = c == '0' ? 8 : 10;
    cutoff = (unsigned long)0xffffffff / (unsigned long)base;
    cutlim = (unsigned long)0xffffffff % (unsigned long)base;
    for (acc = 0, any = 0;; c = *s++) {
        if (isdigit(c))
            c -= '0';
        else if (isalpha(c))
            c -= isupper(c) ? 'A' - 10 : 'a' - 10;
        else
            break;
        if (c >= base) break;
        if (any < 0 || acc > cutoff || (acc == cutoff && c > cutlim))
            any = -1;
        else {
            any = 1;
            acc *= base;
            acc += c;
        }
    }
    if (any < 0) {
        acc = 0xffffffff;
        rptr->err = 34;
    } else if (neg)
        acc = -acc;
    if (endptr != 0) *endptr = (char *)(any ? s - 1 : nptr);
    return acc;
}

/* @implements 0x16bcc4 us _strtoull_r
   WHAT IT DOES: converts a string to an unsigned long long in a base (0 picks 8, 10 or 16 from the prefix)
   HOW: the 64 bit form of _strtoul_r: the cutoff and limit come from libgcc's 64 bit divide and remainder
   WAITS: no
   entry/exit: see the C signature. */
unsigned long long _strtoull_r(struct Reent_ *rptr, const char *nptr, char **endptr, int base) {
    register const char *s = nptr;
    register unsigned long long acc;
    register int c;
    register unsigned long long cutoff;
    register int neg = 0, any, cutlim;

    do {
        c = *s++;
    } while (isspace(c));
    if (c == '-') {
        neg = 1;
        c = *s++;
    } else if (c == '+')
        c = *s++;
    if ((base == 0 || base == 16) && c == '0' && (*s == 'x' || *s == 'X')) {
        c = s[1];
        s += 2;
        base = 16;
    }
    if (base == 0) base = c == '0' ? 8 : 10;
    cutoff = (unsigned long long)0xffffffffffffffffULL / (unsigned long long)base;
    cutlim = (unsigned long long)0xffffffffffffffffULL % (unsigned long long)base;
    for (acc = 0, any = 0;; c = *s++) {
        if (isdigit(c))
            c -= '0';
        else if (isalpha(c))
            c -= isupper(c) ? 'A' - 10 : 'a' - 10;
        else
            break;
        if (c >= base) break;
        if (any < 0 || acc > cutoff || (acc == cutoff && c > cutlim))
            any = -1;
        else {
            any = 1;
            acc *= base;
            acc += c;
        }
    }
    if (any < 0) {
        acc = 0xffffffffffffffffULL;
        rptr->err = 34;
    } else if (neg)
        acc = -acc;
    if (endptr != 0) *endptr = (char *)(any ? s - 1 : nptr);
    return acc;
}

/* @implements 0x16c768 us vfscanf
   WHAT IT DOES: vfscanf(fp, fmt, ap): the scan with the current reent
   HOW: initialises the C library's stdio when it has not been (__sinit), then runs the scan routine f_16c830 with _impure_ptr
   WAITS: no
   entry/exit: see the C signature. */
int vfscanf(void *fp, void *fmt, void *ap) {
    if (!_impure_ptr->sdidinit) __sinit(_impure_ptr);
    return f_16c830(_impure_ptr, fp, fmt, ap);
}

/* @implements 0x16d840 us __sccl
   WHAT IT DOES: builds the 256 entry accept table for a scanf %[...] set
   HOW: clears the table to the default (accept for a ^ set), then marks the listed characters and ranges with the opposite; returns the pointer just past the closing ]
   WAITS: no
   entry/exit: see the C signature. */
char *__sccl(char *tab, char *fmt) {
    register int c, n, v;

    c = *fmt++;
    if (c == '^') {
        v = 1;
        c = *fmt++;
    } else
        v = 0;
    for (n = 0; n < 256; n++) tab[n] = v;
    if (c == 0) return fmt - 1;
    v = 1 - v;
    for (;;) {
        tab[c] = v;
    doswitch:
        n = *fmt++;
        switch (n) {
        case 0:
            return fmt - 1;
        case '-':
            n = *fmt;
            if (n == ']' || n < c) {
                c = '-';
                break;
            }
            fmt++;
            do {
                tab[++c] = v;
            } while (c < n);
            goto doswitch;
        case ']':
            return fmt;
        default:
            c = n;
            break;
        }
    }
}

/* @implements 0x16da00 us _mbtowc_r
   WHAT IT DOES: mbrtowc for the single byte C locale: the byte becomes the wide char
   HOW: returns -2 for an empty non-NULL string, 0 for NULL, else stores the byte (when a destination is given) and returns whether it was non-zero
   WAITS: no
   entry/exit: see the C signature. */
unsigned _mbtowc_r(struct Reent_ *ptr, int *pwc, const u_char *s, unsigned n, void *ps) {
    int dummy;
    if (pwc == 0) pwc = &dummy;
    if (s != 0 && n == 0) return -2;
    if (s == 0) return 0;
    *pwc = *s;
    return *s != 0;
}

/* @draft 0x16aaa0 us setvbuf
   WHAT IT DOES: setvbuf(fp, buf, mode, size): chooses full, line or no buffering for a stream
   HOW: checks the mode and size, flushes the stream and drops its buffer, then (unless unbuffered) takes the caller's buffer or allocates one of size (BUFSIZ when 0, one more try of BUFSIZ), sets the line-buffer size, registers the library's cleanup hook and the buffer; an unbuffered stream uses its one byte buffer; returns 0, or -1 when the allocation of the first size failed
   WAITS: no
   entry/exit: see the C signature. */
/* Remaining difference: 14 words, all register choices. Retail keeps the common return value pseudo in a1 (li a1,-1 / move a1,zero / move a1,s5, then move v0,a1) where ours picks v1, and the argument test orders srl before xori. Why retail's return value pseudo conflicts with v0 and v1 is not named. */
int setvbuf(FILE_ *fp, char *buf, int mode, unsigned size) {
    int ret = 0;
    if (!_impure_ptr->sdidinit) __sinit(_impure_ptr);
    if ((mode != 0 && mode != 1 && mode != 2) || (int)size < 0) return -1;
    fflush(fp);
    fp->r = 0;
    fp->lbfsize = 0;
    if (fp->flags & 0x80) _free_r(_impure_ptr, fp->buf_base);
    fp->flags &= ~(1 | 2 | 0x80);
    if (mode == 2) goto nbf;
    if (buf == 0) {
        if (size == 0) size = 1024;
        if ((buf = malloc(size)) == 0) {
            ret = -1;
            size = 1024;
            if ((buf = malloc(size)) == 0) goto nbf;
        }
        fp->flags |= 0x80;
    }
    switch (mode) {
    case 1:
        fp->flags |= 1;
        fp->lbfsize = buf ? -size : 0;
    case 0:
        _impure_ptr->cleanup = (void (*)(struct Reent_ *))_cleanup_r;
        fp->buf_base = fp->p = buf;
        fp->buf_size = size;
        break;
    }
    if (fp->flags & 8) fp->w = (fp->flags & 3) ? 0 : size;
    return 0;
nbf:
    fp->flags |= 2;
    fp->w = 0;
    fp->buf_base = fp->p = fp->nbuf;
    fp->buf_size = 1;
    return ret;
}
