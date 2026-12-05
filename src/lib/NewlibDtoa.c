/* @cflags: -fno-builtin */
/* The newlib dtoa support (retail 0x12bb84 to 0x12bdc8): the big integer division step of the
   double to digits conversion. */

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
    char m0[64];
    struct _Bigint *_result;
    int _result_k;
    struct _Bigint *_p5s;
    struct _Bigint **_freelist;
};

int __mcmp(struct _Bigint *a, struct _Bigint *b);
struct _Bigint *_Balloc(struct _reent *r, int k);
void _Bfree(struct _reent *r, struct _Bigint *v);
struct _Bigint *_multadd(struct _reent *r, struct _Bigint *b, int m, int a);
struct _Bigint *_i2b(struct _reent *r, int i);
struct _Bigint *_multiply(struct _reent *r, struct _Bigint *a, struct _Bigint *b);
struct _Bigint *_pow5mult(struct _reent *r, struct _Bigint *b, int k);
struct _Bigint *_lshift(struct _reent *r, struct _Bigint *b, int k);
struct _Bigint *__mdiff(struct _reent *r, struct _Bigint *a, struct _Bigint *b);
struct _Bigint *_d2b(struct _reent *r, double d, int *e, int *bits);
int _hi0bits(__ULong x);
void *memcpy(void *d, const void *s, unsigned int n);
extern const double __mprec_tens[24];
extern const double __mprec_bigtens[5];
int quorem(struct _Bigint *b, struct _Bigint *S);

#define Storeinc(a, b, c) (((unsigned short *)a)[1] = (unsigned short)b, ((unsigned short *)a)[0] = (unsigned short)c, a++)

/* @implements 0x12bb84 us quorem
   WHAT IT DOES: One digit of long division on Bigints: returns floor(b / S) (a single digit) and
   leaves the remainder in b.
   HOW: newlib quorem: estimates the quotient from the top words (never too big), subtracts q * S
   from b 16 bits at a time, then corrects by one more subtraction of S if b >= S.
   WAITS: no
   entry: b = dividend, S = divisor; exit: the quotient digit (0 if b is shorter than S) */
int quorem(struct _Bigint *b, struct _Bigint *S)
{
    int n;
    __Long borrow, y;
    __ULong carry, q, ys;
    __ULong *bx, *bxe, *sx, *sxe;
    __Long z;
    __ULong si, zs;

    n = S->_wds;
    if (b->_wds < n)
        return 0;
    sx = S->_x;
    sxe = sx + --n;
    bx = b->_x;
    bxe = bx + n;
    q = *bxe / (*sxe + 1);
    if (q) {
        borrow = 0;
        carry = 0;
        do {
            si = *sx++;
            ys = (si & 0xffff) * q + carry;
            zs = (si >> 16) * q + (ys >> 16);
            carry = zs >> 16;
            y = (*bx & 0xffff) - (ys & 0xffff) + borrow;
            borrow = y >> 16;
            z = (*bx >> 16) - (zs & 0xffff) + borrow;
            borrow = z >> 16;
            Storeinc(bx, z, y);
        } while (sx <= sxe);
        if (!*bxe) {
            bx = b->_x;
            while (--bxe > bx && !*bxe)
                --n;
            b->_wds = n;
        }
    }
    if (__mcmp(b, S) >= 0) {
        q++;
        borrow = 0;
        carry = 0;
        bx = b->_x;
        sx = S->_x;
        do {
            si = *sx++;
            ys = (si & 0xffff) + carry;
            zs = (si >> 16) + (ys >> 16);
            carry = zs >> 16;
            y = (*bx & 0xffff) - (ys & 0xffff) + borrow;
            borrow = y >> 16;
            z = (*bx >> 16) - (zs & 0xffff) + borrow;
            borrow = z >> 16;
            Storeinc(bx, z, y);
        } while (sx <= sxe);
        bx = b->_x;
        bxe = bx + n;
        if (!*bxe) {
            while (--bxe > bx && !*bxe)
                --n;
            b->_wds = n;
        }
    }
    return q;
}

union double_union {
    double d;
    __ULong i[2];
};
#define word0(x) (x).i[1]
#define word1(x) (x).i[0]
#define pword0(x) ((__ULong *)&x)[1]
#define Bcopy(x, y) memcpy((char *)&x->_sign, (char *)&y->_sign, y->_wds * sizeof(__Long) + 2 * sizeof(int))

/* @implements 0x12bdc8 us _dtoa_r
   NOTE: every word matches retail; only 7 call relocations differ: the double `<` calls resolve through symbols.csv to
   0x164bc0 (__ltdf2) but retail calls 0x164c48, and the `>=` (0x6b0) the other way: symbols.csv has __ltdf2/__gedf2
   swapped (libgcc order eq ne gt ge lt le makes 0x164bc0 __gedf2 and 0x164c48 __ltdf2). Becomes EXACT when renamed.
   WHAT IT DOES: Converts a double to its decimal digits (David Gay's dtoa): the digit string, the decimal point
   position and the sign, in one of ten modes (shortest, n significant digits, n digits after the point).
   HOW: newlib mprec.c _dtoa_r: tries floating point arithmetic for small digit counts, then exact big
   integer arithmetic (Bigints scaled so the digits come out of quorem); the result is kept in
   the reent's _result so the next call frees it.
   WAITS: no
   entry: ptr = reent, _d, mode, ndigits, decpt/sign/rve out; exit: the digit string (NUL terminated) */
char *_dtoa_r(struct _reent *ptr, double _d, int mode, int ndigits, int *decpt, int *sign, char **rve)
{
    int bbits, b2, b5, be, dig, i, ieps, ilim, ilim0, ilim1, j, j1, k, k0, k_check, leftright, m2, m5, s2, s5,
        spec_case, try_quick;
    union double_union d2, eps;
    double ds;
    int denorm;
    __ULong x;
    __Long L;
    struct _Bigint *b, *b1, *delta, *mlo = 0, *mhi, *S;
    char *s, *s0;
    union double_union d;

    d.d = _d;
    if (ptr->_result) {
        ptr->_result->_k = ptr->_result_k;
        ptr->_result->_maxwds = 1 << ptr->_result_k;
        _Bfree(ptr, ptr->_result);
        ptr->_result = 0;
    }
    if (word0(d) & 0x80000000) {
        *sign = 1;
        word0(d) &= ~0x80000000;
    } else
        *sign = 0;

    if ((word0(d) & 0x7ff00000) == 0x7ff00000) {
        *decpt = 9999;
        s = !word1(d) && !(word0(d) & 0xfffff) ? "Infinity" : "NaN";
        if (rve)
            *rve = s[3] ? s + 8 : s + 3;
        return s;
    }
    if (!d.d) {
        *decpt = 1;
        s = "0";
        if (rve)
            *rve = s + 1;
        return s;
    }

    b = _d2b(ptr, d.d, &be, &bbits);
    if ((i = (int)(word0(d) >> 20 & (0x7ff00000 >> 20)))) {
        d2.d = d.d;
        word0(d2) &= 0xfffff;
        word0(d2) |= 0x3ff00000;
        i -= 1023;
        denorm = 0;
    } else {
        i = bbits + be + (1023 + (53 - 1) - 1);
        x = i > 32 ? word0(d) << (64 - i) | word1(d) >> (i - 32) : word1(d) << (32 - i);
        d2.d = x;
        word0(d2) -= 31 * 0x100000;
        i -= (1023 + (53 - 1) - 1) + 1;
        denorm = 1;
    }
    ds = (d2.d - 1.5) * 0.289529654602168 + 0.1760912590558 + i * 0.301029995663981;
    k = (int)ds;
    if (ds < 0. && ds != k)
        k--;
    k_check = 1;
    if (k >= 0 && k <= 22) {
        if (d.d < __mprec_tens[k])
            k--;
        k_check = 0;
    }
    j = bbits - i - 1;
    if (j >= 0) {
        b2 = 0;
        s2 = j;
    } else {
        b2 = -j;
        s2 = 0;
    }
    if (k >= 0) {
        b5 = 0;
        s5 = k;
        s2 += k;
    } else {
        b2 -= k;
        b5 = -k;
        s5 = 0;
    }
    if (mode < 0 || mode > 9)
        mode = 0;
    try_quick = 1;
    if (mode > 5) {
        mode -= 4;
        try_quick = 0;
    }
    leftright = 1;
    ilim = ilim1 = -1;
    switch (mode) {
    case 0:
    case 1:
        i = 18;
        ndigits = 0;
        break;
    case 2:
        leftright = 0;
    case 4:
        if (ndigits <= 0)
            ndigits = 1;
        ilim = ilim1 = i = ndigits;
        break;
    case 3:
        leftright = 0;
    case 5:
        i = ndigits + k + 1;
        ilim = i;
        ilim1 = i - 1;
        if (i <= 0)
            i = 1;
    }
    j = sizeof(__ULong);
    for (ptr->_result_k = 0; (int)sizeof(struct _Bigint) - sizeof(__ULong) + j <= i; j <<= 1)
        ptr->_result_k++;
    ptr->_result = _Balloc(ptr, ptr->_result_k);
    s = s0 = (char *)ptr->_result;

    if (ilim >= 0 && ilim <= 14 && try_quick) {
        i = 0;
        d2.d = d.d;
        k0 = k;
        ilim0 = ilim;
        ieps = 2;
        if (k > 0) {
            ds = __mprec_tens[k & 0xf];
            j = k >> 4;
            if (j & 0x10) {
                j &= 0x10 - 1;
                d.d /= __mprec_bigtens[5 - 1];
                ieps++;
            }
            for (; j; j >>= 1, i++)
                if (j & 1) {
                    ieps++;
                    ds *= __mprec_bigtens[i];
                }
            d.d /= ds;
        } else if ((j1 = -k)) {
            d.d *= __mprec_tens[j1 & 0xf];
            for (j = j1 >> 4; j; j >>= 1, i++)
                if (j & 1) {
                    ieps++;
                    d.d *= __mprec_bigtens[i];
                }
        }
        if (k_check && d.d < 1. && ilim > 0) {
            if (ilim1 <= 0)
                goto fast_failed;
            ilim = ilim1;
            k--;
            d.d *= 10.;
            ieps++;
        }
        eps.d = ieps * d.d + 7.;
        word0(eps) -= (53 - 1) * 0x100000;
        if (ilim == 0) {
            S = mhi = 0;
            d.d -= 5.;
            if (d.d > eps.d)
                goto one_digit;
            if (d.d < -eps.d)
                goto no_digits;
            goto fast_failed;
        }
        if (leftright) {
            eps.d = 0.5 / __mprec_tens[ilim - 1] - eps.d;
            for (i = 0;;) {
                L = d.d;
                d.d -= L;
                *s++ = '0' + (int)L;
                if (d.d < eps.d)
                    goto ret1;
                if (1. - d.d < eps.d)
                    goto bump_up;
                if (++i >= ilim)
                    break;
                eps.d *= 10.;
                d.d *= 10.;
            }
        } else {
            eps.d *= __mprec_tens[ilim - 1];
            for (i = 1;; i++, d.d *= 10.) {
                L = d.d;
                d.d -= L;
                *s++ = '0' + (int)L;
                if (i == ilim) {
                    if (d.d > 0.5 + eps.d)
                        goto bump_up;
                    else if (d.d < 0.5 - eps.d) {
                        while (*--s == '0')
                            ;
                        s++;
                        goto ret1;
                    }
                    break;
                }
            }
        }
    fast_failed:
        s = s0;
        d.d = d2.d;
        k = k0;
        ilim = ilim0;
    }

    if (be >= 0 && k <= 14) {
        ds = __mprec_tens[k];
        if (ndigits < 0 && ilim <= 0) {
            S = mhi = 0;
            if (ilim < 0 || d.d <= 5 * ds)
                goto no_digits;
            goto one_digit;
        }
        for (i = 1;; i++) {
            L = d.d / ds;
            d.d -= L * ds;
            *s++ = '0' + (int)L;
            if (i == ilim) {
                d.d += d.d;
                if (d.d > ds || (d.d == ds && L & 1)) {
                bump_up:
                    while (*--s == '9')
                        if (s == s0) {
                            k++;
                            *s = '0';
                            break;
                        }
                    ++*s++;
                }
                break;
            }
            if (!(d.d *= 10.))
                break;
        }
        goto ret1;
    }

    m2 = b2;
    m5 = b5;
    mhi = mlo = 0;
    if (leftright) {
        if (mode < 2) {
            i = denorm ? be + (1023 + (53 - 1) - 1 + 1) : 1 + 53 - bbits;
        } else {
            j = ilim - 1;
            if (m5 >= j)
                m5 -= j;
            else {
                s5 += j -= m5;
                b5 += j;
                m5 = 0;
            }
            if ((i = ilim) < 0) {
                m2 -= i;
                i = 0;
            }
        }
        b2 += i;
        s2 += i;
        mhi = _i2b(ptr, 1);
    }
    if (m2 > 0 && s2 > 0) {
        i = m2 < s2 ? m2 : s2;
        b2 -= i;
        m2 -= i;
        s2 -= i;
    }
    if (b5 > 0) {
        if (leftright) {
            if (m5 > 0) {
                mhi = _pow5mult(ptr, mhi, m5);
                b1 = _multiply(ptr, mhi, b);
                _Bfree(ptr, b);
                b = b1;
            }
            if ((j = b5 - m5))
                b = _pow5mult(ptr, b, j);
        } else
            b = _pow5mult(ptr, b, b5);
    }
    S = _i2b(ptr, 1);
    if (s5 > 0)
        S = _pow5mult(ptr, S, s5);

    spec_case = 0;
    if (mode < 2) {
        if (!word1(d) && !(word0(d) & 0xfffff) && word0(d) & 0x7ff00000) {
            b2 += 1;
            s2 += 1;
            spec_case = 1;
        }
    }

    if ((i = ((s5 ? 32 - _hi0bits(S->_x[S->_wds - 1]) : 1) + s2) & 0x1f))
        i = 32 - i;
    if (i > 4) {
        i -= 4;
        b2 += i;
        m2 += i;
        s2 += i;
    } else if (i < 4) {
        i += 28;
        b2 += i;
        m2 += i;
        s2 += i;
    }
    if (b2 > 0)
        b = _lshift(ptr, b, b2);
    if (s2 > 0)
        S = _lshift(ptr, S, s2);
    if (k_check) {
        if (__mcmp(b, S) < 0) {
            k--;
            b = _multadd(ptr, b, 10, 0);
            if (leftright)
                mhi = _multadd(ptr, mhi, 10, 0);
            ilim = ilim1;
        }
    }
    if (ilim <= 0 && mode > 2) {
        if (ilim < 0 || __mcmp(b, S = _multadd(ptr, S, 5, 0)) <= 0) {
        no_digits:
            k = -1 - ndigits;
            goto ret;
        }
    one_digit:
        *s++ = '1';
        k++;
        goto ret;
    }
    if (leftright) {
        if (m2 > 0)
            mhi = _lshift(ptr, mhi, m2);
        mlo = mhi;
        if (spec_case) {
            mhi = _Balloc(ptr, mhi->_k);
            Bcopy(mhi, mlo);
            mhi = _lshift(ptr, mhi, 1);
        }
        for (i = 1;; i++) {
            dig = quorem(b, S) + '0';
            j = __mcmp(b, mlo);
            delta = __mdiff(ptr, S, mhi);
            j1 = delta->_sign ? 1 : __mcmp(b, delta);
            _Bfree(ptr, delta);
            if (j1 == 0 && !mode && !(word1(d) & 1)) {
                if (dig == '9')
                    goto round_9_up;
                if (j > 0)
                    dig++;
                *s++ = dig;
                goto ret;
            }
            if (j < 0 || (j == 0 && !mode && !(word1(d) & 1))) {
                if (j1 > 0) {
                    b = _lshift(ptr, b, 1);
                    j1 = __mcmp(b, S);
                    if ((j1 > 0 || (j1 == 0 && dig & 1)) && dig++ == '9')
                        goto round_9_up;
                }
                *s++ = dig;
                goto ret;
            }
            if (j1 > 0) {
                if (dig == '9') {
                round_9_up:
                    *s++ = '9';
                    goto roundoff;
                }
                *s++ = dig + 1;
                goto ret;
            }
            *s++ = dig;
            if (i == ilim)
                break;
            b = _multadd(ptr, b, 10, 0);
            if (mlo == mhi)
                mlo = mhi = _multadd(ptr, mhi, 10, 0);
            else {
                mlo = _multadd(ptr, mlo, 10, 0);
                mhi = _multadd(ptr, mhi, 10, 0);
            }
        }
    } else
        for (i = 1;; i++) {
            *s++ = dig = quorem(b, S) + '0';
            if (i >= ilim)
                break;
            b = _multadd(ptr, b, 10, 0);
        }

    b = _lshift(ptr, b, 1);
    j = __mcmp(b, S);
    if (j > 0 || (j == 0 && dig & 1)) {
    roundoff:
        while (*--s == '9')
            if (s == s0) {
                k++;
                *s++ = '1';
                goto ret;
            }
        ++*s++;
    } else {
        while (*--s == '0')
            ;
        s++;
    }
ret:
    _Bfree(ptr, S);
    if (mhi) {
        if (mlo && mlo != mhi)
            _Bfree(ptr, mlo);
        _Bfree(ptr, mhi);
    }
ret1:
    _Bfree(ptr, b);
    *s = 0;
    *decpt = k + 1;
    if (rve)
        *rve = s;
    return s0;
}
