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
    char m0[76];
    struct _Bigint **_freelist;
};

void *_calloc_r(struct _reent *r, unsigned int n, unsigned int size);
void *memcpy(void *d, const void *s, unsigned int n);
struct _Bigint *_Balloc(struct _reent *r, int k);
void _Bfree(struct _reent *r, struct _Bigint *v);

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
