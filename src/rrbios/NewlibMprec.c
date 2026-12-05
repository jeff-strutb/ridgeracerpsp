/* The newlib multiple precision helpers used by printf's and strtod's floating point conversion
   (newlib mprec.c, retail 0x12e400 to 0x12f2c4): arbitrary length integers ("Bigints") kept in
   per size class free lists hanging off the reent, with their arithmetic. */

struct _reent;
struct _Bigint;
typedef unsigned long __ULong;
typedef long __Long;

struct _Bigint {
    struct _Bigint *_next;
    int _k;
    int _maxwds;
    int _sign;
    int _wds;
    __ULong _x[1];
};

struct _reent {
    char m0[72];
    struct _Bigint *_p5s;
    struct _Bigint **_freelist;
};

void *_calloc_r(struct _reent *r, unsigned int n, unsigned int size);
void *memcpy(void *d, const void *s, unsigned int n);
struct _Bigint *_Balloc(struct _reent *r, int k);
void _Bfree(struct _reent *r, struct _Bigint *v);
struct _Bigint *_multiply(struct _reent *r, struct _Bigint *a, struct _Bigint *b);
struct _Bigint *_i2b(struct _reent *r, int i);
struct _Bigint *_multadd(struct _reent *r, struct _Bigint *b, int m, int a);

#define Storeinc(a, b, c) (((unsigned short *)a)[1] = (unsigned short)b, ((unsigned short *)a)[0] = (unsigned short)c, a++)

union double_union {
    double d;
    __ULong i[2];
};
#define word0(x) (x).i[1]
#define word1(x) (x).i[0]

extern const double __mprec_tens[24];
int _hi0bits(__ULong x);
int _lo0bits(__ULong *y);
double _b2d(struct _Bigint *a, int *e);
int __mcmp(struct _Bigint *a, struct _Bigint *b);
struct _Bigint *_lshift(struct _reent *r, struct _Bigint *b, int k);

#define Bcopy(x, y) memcpy((char *)&x->_sign, (char *)&y->_sign, y->_wds * sizeof(__Long) + 2 * sizeof(int))

/* @implements 0x12e400 us _Balloc
   WHAT IT DOES: Takes a Bigint of 2^k words from its size class free list, allocating the list
   array and the Bigint when they are not there yet. Returns 0 if the memory cannot be had.
   HOW: newlib Balloc: the freelist array is 16 pointers; a new Bigint is the 24 byte header plus
   (2^k - 1) more words, zeroed by _calloc_r.
   WAITS: no
   entry: r = reent, k = size class; exit: the Bigint with _sign = _wds = 0, or 0 */
struct _Bigint *_Balloc(struct _reent *r, int k)
{
    int x;
    struct _Bigint *rv;

    if (r->_freelist == 0) {
        r->_freelist = (struct _Bigint **)_calloc_r(r, sizeof(struct _Bigint *), 16);
        if (r->_freelist == 0)
            return 0;
    }
    if ((rv = r->_freelist[k])) {
        r->_freelist[k] = rv->_next;
    } else {
        x = 1 << k;
        rv = (struct _Bigint *)_calloc_r(r, 1, sizeof(struct _Bigint) + (x - 1) * sizeof(__Long));
        if (rv == 0)
            return 0;
        rv->_k = k;
        rv->_maxwds = x;
    }
    rv->_sign = rv->_wds = 0;
    return rv;
}

/* @implements 0x12e4b8 us _Bfree
   WHAT IT DOES: Returns a big integer (the printf/strtod arithmetic type) to its size class free list.
   HOW: pushes it on r->_freelist[k] when non-null.
   WAITS: no
   entry: see the signature; exit: see the signature */
void _Bfree(struct _reent *r, struct _Bigint *v)
{
    if (v) {
        v->_next = r->_freelist[v->_k];
        r->_freelist[v->_k] = v;
    }
}

/* @implements 0x12e4e4 us _multadd
   WHAT IT DOES: b = b * m + a for a Bigint b and small m, a; the Bigint grows by a word if a carry
   is left over.
   HOW: newlib multadd: two 16 bit halves per word so the products fit 32 bits; if the carry
   is non-zero and b is full, a Bigint one class up is allocated and the words copied.
   WAITS: no
   entry: r = reent, b, m, a; exit: b (or the grown copy; b is then freed) */
struct _Bigint *_multadd(struct _reent *r, struct _Bigint *b, int m, int a)
{
    int i, wds;
    __ULong *x, y;
    __ULong xi, z;
    struct _Bigint *b1;

    wds = b->_wds;
    x = b->_x;
    i = 0;
    do {
        xi = *x;
        y = (xi & 0xffff) * m + a;
        z = (xi >> 16) * m + (y >> 16);
        a = (int)(z >> 16);
        *x++ = (z << 16) + (y & 0xffff);
    } while (++i < wds);
    if (a) {
        if (wds >= b->_maxwds) {
            b1 = _Balloc(r, b->_k + 1);
            Bcopy(b1, b);
            _Bfree(r, b);
            b = b1;
        }
        b->_x[wds++] = a;
        b->_wds = wds;
    }
    return b;
}

/* @implements 0x12e5f4 us _s2b
   WHAT IT DOES: Builds a Bigint from the first nd decimal digits of a string (the digits before
   the point are the first nd0, the point is skipped), given the value y9 of the first 9 digits.
   HOW: newlib s2b: size class from (nd + 8) / 9 words, y9 as word 0, then _multadd by 10 for each
   digit after the ninth.
   WAITS: no
   entry: r = reent, s = digits, nd0 = digits before the point, nd = digits in all, y9; exit: Bigint */
struct _Bigint *_s2b(struct _reent *r, const char *s, int nd0, int nd, __ULong y9)
{
    struct _Bigint *b;
    int i, k;
    __Long x, y;

    x = (nd + 8) / 9;
    for (k = 0, y = 1; x > y; y <<= 1, k++)
        ;
    b = _Balloc(r, k);
    b->_x[0] = y9;
    b->_wds = 1;

    i = 9;
    if (9 < nd0) {
        s += 9;
        do
            b = _multadd(r, b, 10, *s++ - '0');
        while (++i < nd0);
        s++;
    } else
        s += 10;
    for (; i < nd; i++)
        b = _multadd(r, b, 10, *s++ - '0');
    return b;
}

/* @implements 0x12e714 us _hi0bits
   WHAT IT DOES: Counts the leading zero bits of a 32 bit word (32 for 0).
   HOW: newlib hi0bits: tests the top 16, 8, 4, 2 bits, shifting left when they are clear.
   WAITS: no
   entry: x; exit: number of leading zeros */
int _hi0bits(__ULong x)
{
    int k = 0;

    if (!(x & 0xffff0000)) {
        k = 16;
        x <<= 16;
    }
    if (!(x & 0xff000000)) {
        k += 8;
        x <<= 8;
    }
    if (!(x & 0xf0000000)) {
        k += 4;
        x <<= 4;
    }
    if (!(x & 0xc0000000)) {
        k += 2;
        x <<= 2;
    }
    if (!(x & 0x80000000)) {
        k++;
        if (!(x & 0x40000000))
            return 32;
    }
    return k;
}

/* @implements 0x12e794 us _lo0bits
   WHAT IT DOES: Counts the trailing zero bits of *y and shifts them out of it (32 for 0).
   HOW: newlib lo0bits: a fast path for the low three bits, then 16, 8, 4, 2, 1 tests.
   WAITS: no
   entry: y = pointer to the word; exit: number of trailing zeros, *y shifted right by that many */
int _lo0bits(__ULong *y)
{
    int k;
    __ULong x = *y;

    if (x & 7) {
        if (x & 1)
            return 0;
        if (x & 2) {
            *y = x >> 1;
            return 1;
        }
        *y = x >> 2;
        return 2;
    }
    k = 0;
    if (!(x & 0xffff)) {
        k = 16;
        x >>= 16;
    }
    if (!(x & 0xff)) {
        k += 8;
        x >>= 8;
    }
    if (!(x & 0xf)) {
        k += 4;
        x >>= 4;
    }
    if (!(x & 0x3)) {
        k += 2;
        x >>= 2;
    }
    if (!(x & 1)) {
        k++;
        x >>= 1;
        if (!x & 1)
            return 32;
    }
    *y = x;
    return k;
}

/* @implements 0x12e84c us _i2b
   WHAT IT DOES: Makes a one word Bigint holding the integer i.
   HOW: newlib i2b: _Balloc class 1 (2 words), word 0 = i, length 1.
   WAITS: no
   entry: r = reent, i; exit: the Bigint */
struct _Bigint *_i2b(struct _reent *r, int i)
{
    struct _Bigint *b;

    b = _Balloc(r, 1);
    b->_x[0] = i;
    b->_wds = 1;
    return b;
}

/* @implements 0x12e880 us _multiply
   WHAT IT DOES: Returns the product of two Bigints as a new Bigint.
   HOW: newlib mult: schoolbook multiplication a 16 bit half of a word of b at a time, the result
   words stored as two halves; leading zero words are trimmed.
   WAITS: no
   entry: r = reent, a, b; exit: the product */
struct _Bigint *_multiply(struct _reent *r, struct _Bigint *a, struct _Bigint *b)
{
    struct _Bigint *c;
    int k, wa, wb, wc;
    __ULong carry, y, z;
    __ULong *x, *xa, *xae, *xb, *xbe, *xc, *xc0;
    __ULong z2;

    if (a->_wds < b->_wds) {
        c = a;
        a = b;
        b = c;
    }
    k = a->_k;
    wa = a->_wds;
    wb = b->_wds;
    wc = wa + wb;
    if (wc > a->_maxwds)
        k++;
    c = _Balloc(r, k);
    for (x = c->_x, xa = x + wc; x < xa; x++)
        *x = 0;
    xa = a->_x;
    xae = xa + wa;
    xb = b->_x;
    xbe = xb + wb;
    xc0 = c->_x;
    for (; xb < xbe; xb++, xc0++) {
        if ((y = *xb & 0xffff)) {
            x = xa;
            xc = xc0;
            carry = 0;
            do {
                z = (*x & 0xffff) * y + (*xc & 0xffff) + carry;
                carry = z >> 16;
                z2 = (*x++ >> 16) * y + (*xc >> 16) + carry;
                carry = z2 >> 16;
                Storeinc(xc, z2, z);
            } while (x < xae);
            *xc = carry;
        }
        if ((y = *xb >> 16)) {
            x = xa;
            xc = xc0;
            carry = 0;
            z2 = *xc;
            do {
                z = (*x & 0xffff) * y + (*xc >> 16) + carry;
                carry = z >> 16;
                Storeinc(xc, z, z2);
                z2 = (*x++ >> 16) * y + (*xc & 0xffff) + carry;
                carry = z2 >> 16;
            } while (x < xae);
            *xc = z2;
        }
    }
    for (xc0 = c->_x, xc = xc0 + wc; wc > 0 && !*--xc; --wc)
        ;
    c->_wds = wc;
    return c;
}

/* @implements 0x12ea98 us _pow5mult
   WHAT IT DOES: Multiplies a Bigint by 5 to the power k.
   HOW: newlib pow5mult: the low two bits of k by _multadd with 5, 25 or 125, the rest by
   repeated squaring of 625 (the squares are cached in a list hanging off the reent's _p5s).
   WAITS: no
   entry: r = reent, b, k; exit: the product (b is freed when it is replaced) */
struct _Bigint *_pow5mult(struct _reent *r, struct _Bigint *b, int k)
{
    static const int p05[3] = {5, 25, 125};
    struct _Bigint *b1, *p5, *p51;
    int i;

    if ((i = k & 3))
        b = _multadd(r, b, p05[i - 1], 0);

    if (!(k >>= 2))
        return b;
    if (!(p5 = r->_p5s)) {
        p5 = r->_p5s = _i2b(r, 625);
        p5->_next = 0;
    }
    for (;;) {
        if (k & 1) {
            b1 = _multiply(r, b, p5);
            _Bfree(r, b);
            b = b1;
        }
        if (!(k >>= 1))
            break;
        if (!(p51 = p5->_next)) {
            p51 = p5->_next = _multiply(r, p5, p5);
            p51->_next = 0;
        }
        p5 = p51;
    }
    return b;
}

/* @implements 0x12ebb0 us _lshift
   WHAT IT DOES: Shifts a Bigint left by k bits, into a new Bigint (b is freed).
   HOW: newlib lshift: k >> 5 zero words, then the rest of the shift word by word with the bits
   that fall out carried into the next word.
   WAITS: no
   entry: r = reent, b, k; exit: the shifted Bigint */
struct _Bigint *_lshift(struct _reent *r, struct _Bigint *b, int k)
{
    int i, k1, n, n1;
    struct _Bigint *b1;
    __ULong *x, *x1, *xe, z;

    n = k >> 5;
    k1 = b->_k;
    n1 = n + b->_wds + 1;
    for (i = b->_maxwds; n1 > i; i <<= 1)
        k1++;
    b1 = _Balloc(r, k1);
    x1 = b1->_x;
    for (i = 0; i < n; i++)
        *x1++ = 0;
    x = b->_x;
    xe = x + b->_wds;
    if (k &= 0x1f) {
        k1 = 32 - k;
        z = 0;
        do {
            *x1++ = *x << k | z;
            z = *x++ >> k1;
        } while (x < xe);
        if ((*x1 = z))
            ++n1;
    } else
        do
            *x1++ = *x++;
        while (x < xe);
    b1->_wds = n1 - 1;
    _Bfree(r, b);
    return b1;
}

/* @implements 0x12ece8 us __mcmp
   WHAT IT DOES: Compares two Bigints: negative, 0 or positive for a <, ==, > b.
   HOW: newlib mcmp: by length, then word by word from the top.
   WAITS: no
   entry: a, b; exit: -1, 0 or 1 (or the length difference) */
int __mcmp(struct _Bigint *a, struct _Bigint *b)
{
    __ULong *xa, *xa0, *xb, *xb0;
    int i, j;

    i = a->_wds;
    j = b->_wds;
    if (i -= j)
        return i;
    xa0 = a->_x;
    xa = xa0 + j;
    xb0 = b->_x;
    xb = xb0 + j;
    for (;;) {
        if (*--xa != *--xb)
            return *xa < *xb ? -1 : 1;
        if (xa <= xa0)
            break;
    }
    return 0;
}

/* @implements 0x12ed48 us __mdiff
   WHAT IT DOES: Returns |a - b| as a new Bigint, with _sign set when b > a.
   HOW: newlib mdiff: compares, swaps so the larger is first, then subtracts 16 bits at a time
   with a signed borrow; leading zero words are trimmed.
   WAITS: no
   entry: r = reent, a, b; exit: the difference */
struct _Bigint *__mdiff(struct _reent *r, struct _Bigint *a, struct _Bigint *b)
{
    struct _Bigint *c;
    int i, wa, wb;
    __Long borrow, y;
    __ULong *xa, *xae, *xb, *xbe, *xc;
    __Long z;

    i = __mcmp(a, b);
    if (!i) {
        c = _Balloc(r, 0);
        c->_wds = 1;
        c->_x[0] = 0;
        return c;
    }
    if (i < 0) {
        c = a;
        a = b;
        b = c;
        i = 1;
    } else
        i = 0;
    c = _Balloc(r, a->_k);
    c->_sign = i;
    wa = a->_wds;
    xa = a->_x;
    xae = xa + wa;
    wb = b->_wds;
    xb = b->_x;
    xbe = xb + wb;
    xc = c->_x;
    borrow = 0;
    do {
        y = (*xa & 0xffff) - (*xb & 0xffff) + borrow;
        borrow = y >> 16;
        z = (*xa++ >> 16) - (*xb++ >> 16) + borrow;
        borrow = z >> 16;
        Storeinc(xc, z, y);
    } while (xb < xbe);
    while (xa < xae) {
        y = (*xa & 0xffff) + borrow;
        borrow = y >> 16;
        z = (*xa++ >> 16) + borrow;
        borrow = z >> 16;
        Storeinc(xc, z, y);
    }
    while (!*--xc)
        wa--;
    c->_wds = wa;
    return c;
}

/* @implements 0x12eec4 us _ulp
   WHAT IT DOES: Returns the value of the last place of a double (its unit in the last place).
   HOW: newlib ulp: the exponent field minus 52 gives the exponent of the result; when that is not
   positive the result is a denormal built from a shifted bit.
   WAITS: no
   entry: x (a pair of registers); exit: the double */
double _ulp(double _x)
{
    union double_union x, a;
    __Long L;

    x.d = _x;
    L = (word0(x) & 0x7ff00000) - 52 * 0x100000;
    if (L > 0) {
        word0(a) = L;
        word1(a) = 0;
    } else {
        L = -L >> 20;
        if (L < 20) {
            word0(a) = 0x80000 >> L;
            word1(a) = 0;
        } else {
            word0(a) = 0;
            L -= 20;
            word1(a) = L >= 31 ? 1 : 1 << (31 - L);
        }
    }
    return a.d;
}

/* @implements 0x12ef30 us _b2d
   WHAT IT DOES: Converts the top bits of a Bigint to a double in [1,2) and gives its exponent.
   HOW: newlib b2d: the top 53 bits of the top three words, packed under the exponent of 1.0.
   WAITS: no
   entry: a = Bigint, e = where to store the number of bits; exit: the double, *e = bit count */
double _b2d(struct _Bigint *a, int *e)
{
    __ULong *xa, *xa0, w, y, z;
    int k;
    union double_union d;

    xa0 = a->_x;
    xa = xa0 + a->_wds;
    y = *--xa;
    k = _hi0bits(y);
    *e = 32 - k;
    if (k < 11) {
        word0(d) = 0x3ff00000 | y >> (11 - k);
        w = xa > xa0 ? *--xa : 0;
        word1(d) = y << (32 - 11 + k) | w >> (11 - k);
        goto ret_d;
    }
    z = xa > xa0 ? *--xa : 0;
    if (k -= 11) {
        word0(d) = 0x3ff00000 | y << k | z >> (32 - k);
        y = xa > xa0 ? *--xa : 0;
        word1(d) = z << k | y >> (32 - k);
    } else {
        word0(d) = 0x3ff00000 | y;
        word1(d) = z;
    }
ret_d:
    return d.d;
}

/* @implements 0x12f054 us _d2b
   WHAT IT DOES: Converts a double to a Bigint of its mantissa, with the binary exponent and the
   number of significant bits.
   HOW: newlib d2b: the 52 fraction bits (and the hidden bit unless denormal) with trailing zero
   bits shifted out by _lo0bits.
   WAITS: no
   entry: r = reent, d, e = exponent out, bits = bit count out; exit: the Bigint */
struct _Bigint *_d2b(struct _reent *r, double _d, int *e, int *bits)
{
    union double_union d;
    struct _Bigint *b;
    int de, i, k;
    __ULong *x, y, z;

    d.d = _d;
    b = _Balloc(r, 1);
    x = b->_x;

    z = word0(d) & 0xfffff;
    word0(d) &= 0x7fffffff;
    if ((de = (int)(word0(d) >> 20)))
        z |= 0x100000;
    if (word1(d)) {
        y = word1(d);
        if ((k = _lo0bits(&y))) {
            x[0] = y | z << (32 - k);
            z >>= k;
        } else
            x[0] = y;
        i = b->_wds = (x[1] = z) ? 2 : 1;
    } else {
        k = _lo0bits(&z);
        x[0] = z;
        i = b->_wds = 1;
        k += 32;
    }
    if (de) {
        *e = de - 1023 - 52 + k;
        *bits = 53 - k;
    } else {
        *e = de - 1023 - 52 + 1 + k;
        *bits = 32 * i - _hi0bits(x[i - 1]);
    }
    return b;
}

/* @implements 0x12f1c4 us _ratio
   WHAT IT DOES: Returns a / b for two Bigints as a double.
   HOW: newlib ratio: _b2d of each, the difference of their bit counts folded into the exponent
   of one of them, then one double divide.
   WAITS: no
   entry: a, b; exit: the quotient */
double _ratio(struct _Bigint *a, struct _Bigint *b)
{
    union double_union da, db;
    int k, ka, kb;

    da.d = _b2d(a, &ka);
    db.d = _b2d(b, &kb);
    k = ka - kb + 32 * (a->_wds - b->_wds);
    if (k > 0)
        word0(da) += k * 0x100000;
    else {
        k = -k;
        word0(db) += k * 0x100000;
    }
    return da.d / db.d;
}

/* @implements 0x12f264 us _mprec_log10
   WHAT IT DOES: Returns 10 to the power dig as a double.
   HOW: newlib mprec_log10: a table for 0 to 23, repeated multiplication above that.
   WAITS: no
   entry: dig; exit: the double */
double _mprec_log10(int dig)
{
    double v = 1.0;

    if (dig < 24)
        return __mprec_tens[dig];
    while (dig > 0) {
        v *= 10;
        dig--;
    }
    return v;
}
