/* The newlib strtol (retail 0x1293e0 to 0x1295c4): string to long. */

#include <ctype.h>

struct _reent {
    int _errno;
};

extern struct _reent *_impure_ptr;

long _strtol_r(struct _reent *rptr, const char *nptr, char **endptr, int base);

/* @implements 0x1293e0 us _strtol_r
   WHAT IT DOES: C strtol: converts the number at the start of a string, in the given base (0 =
   from a 0x or 0 prefix), clamping at LONG_MIN/LONG_MAX with errno = ERANGE (34).
   HOW: skips white space, takes a sign, an optional 0x prefix, then accumulates digits against a
   precomputed cutoff and last digit limit; *endptr is set to the first unused character (or to the
   start if no digit was consumed).
   WAITS: no
   entry: rptr = reent, nptr, endptr (may be 0), base; exit: the value */
long _strtol_r(struct _reent *rptr, const char *nptr, char **endptr, int base)
{
    const char *s = nptr;
    unsigned long acc;
    int c;
    unsigned long cutoff;
    int neg = 0, any, cutlim;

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
    if (base == 0)
        base = c == '0' ? 8 : 10;

    cutoff = neg ? -(unsigned long)0x80000000 : 0x7fffffff;
    cutlim = cutoff % (unsigned long)base;
    cutoff /= (unsigned long)base;
    for (acc = 0, any = 0;; c = *s++) {
        if (isdigit(c))
            c -= '0';
        else if (isalpha(c))
            c -= isupper(c) ? 'A' - 10 : 'a' - 10;
        else
            break;
        if (c >= base)
            break;
        if (any < 0 || acc > cutoff || (acc == cutoff && c > cutlim))
            any = -1;
        else {
            any = 1;
            acc *= base;
            acc += c;
        }
    }
    if (any < 0) {
        acc = neg ? 0x80000000 : 0x7fffffff;
        rptr->_errno = 34;
    } else if (neg)
        acc = -acc;
    if (endptr != 0)
        *endptr = (char *)(any ? (char *)s - 1 : nptr);
    return acc;
}

/* @implements 0x129590 us strtol
   WHAT IT DOES: C strtol with the global reent.
   HOW: _strtol_r(_impure_ptr, ...).
   WAITS: no
   entry: s, endptr, base; exit: the value */
long strtol(const char *s, char **endptr, int base)
{
    return _strtol_r(_impure_ptr, s, endptr, base);
}
