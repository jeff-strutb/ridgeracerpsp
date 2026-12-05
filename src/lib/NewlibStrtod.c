/* @cflags: -fno-builtin */
/* The newlib strtod entry points (retail 0x125954, 0x12937c, 0x1293a8): the non-reentrant
   wrappers over _strtod_r. */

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
    int _errno;
};
extern struct _reent *_impure_ptr;
union double_union {
    double d;
    __ULong i[2];
};
#define word0(x) (x).i[1]
#define word1(x) (x).i[0]

struct _Bigint *_Balloc(struct _reent *r, int k);
void _Bfree(struct _reent *r, struct _Bigint *v);
struct _Bigint *_s2b(struct _reent *r, const char *s, int nd0, int nd, __ULong y9);
struct _Bigint *_i2b(struct _reent *r, int i);
struct _Bigint *_multiply(struct _reent *r, struct _Bigint *a, struct _Bigint *b);
struct _Bigint *_pow5mult(struct _reent *r, struct _Bigint *b, int k);
struct _Bigint *_lshift(struct _reent *r, struct _Bigint *b, int k);
struct _Bigint *__mdiff(struct _reent *r, struct _Bigint *a, struct _Bigint *b);
struct _Bigint *_d2b(struct _reent *r, double d, int *e, int *bits);
int __mcmp(struct _Bigint *a, struct _Bigint *b);
double _ulp(double x);
double _ratio(struct _Bigint *a, struct _Bigint *b);
void *memcpy(void *d, const void *s, unsigned int n);
extern const double __mprec_tens[24];
extern const double __mprec_bigtens[5];
extern const double __mprec_tinytens[5];
#define Bcopy(x, y) memcpy((char *)&x->_sign, (char *)&y->_sign, y->_wds * sizeof(__Long) + 2 * sizeof(int))

double _strtod_r(struct _reent *r, const char *s, char **ptr);
double strtod(const char *s, char **ptr);

/* @implements 0x125954 us atof
   WHAT IT DOES: C atof: string to double.
   HOW: strtod(s, 0).
   WAITS: no
   entry: s; exit: the double */
double atof(const char *s)
{
    return strtod(s, 0);
}

/* @implements 0x12937c us strtod
   WHAT IT DOES: C strtod with the global reent.
   HOW: _strtod_r(_impure_ptr, ...).
   WAITS: no
   entry: s, ptr; exit: the double */
double strtod(const char *s, char **ptr)
{
    return _strtod_r(_impure_ptr, s, ptr);
}

/* @implements 0x1293a8 us strtof
   WHAT IT DOES: C strtof: string to float.
   HOW: _strtod_r, narrowed to float.
   WAITS: no
   entry: s, ptr; exit: the float */
float strtof(const char *s, char **ptr)
{
    return (float)_strtod_r(_impure_ptr, s, ptr);
}

/* @draft 0x128318 us _strtod_r
   WHAT IT DOES: Converts the decimal text at s00 to the nearest double (David Gay's strtod); *se gets the
   end of the number.
   HOW: newlib mprec.c _strtod_r: reads the sign, up to 16 significant digits and the exponent, handles the
   easy cases with exact double arithmetic, otherwise forms a first estimate and corrects it with exact big
   integer comparisons (Bigints) until it is within half a unit in the last place; sets errno to ERANGE
   on overflow and underflow.
   WAITS: no
   entry: ptr = reent, s00, se; exit: the value */
double _strtod_r(struct _reent *ptr, const char *s00, char **se)
{
    int bb2, bb5, bbe, bd2, bd5, bbbits, bs2, c, dsign, e, e1, esign, i, j, k, nd, nd0, nf, nz, nz0, sign;
    register const char *s, *s0, *s1;
    double aadj, aadj1, adj;
    union double_union rv, rv0;
    __Long L;
    __ULong y, z;
    struct _Bigint *bb, *bb1, *bd, *bd0, *bs, *delta;

    sign = nz0 = nz = 0;
    rv.d = 0.;
    for (s = s00;; s++)
        switch (*s) {
        case '-':
            sign = 1;
        case '+':
            if (*++s == '\0')
                goto ret0;
        default:
            goto break2;
        case 0:
            goto ret0;
        case '\t':
        case '\n':
        case '\v':
        case '\f':
        case '\r':
        case ' ':
            continue;
        }
break2:
    if (*s == '0') {
        nz0 = 1;
        while (*++s == '0')
            ;
        if (!*s)
            goto ret;
    }
    s0 = s;
    y = z = 0;
    for (nd = nf = 0; (c = *s) >= '0' && c <= '9'; nd++, s++)
        if (nd < 9)
            y = 10 * y + c - '0';
        else if (nd < 16)
            z = 10 * z + c - '0';
    nd0 = nd;
    if (c == '.') {
        c = *++s;
        if (!nd) {
            for (; c == '0'; c = *++s)
                nz++;
            if (c > '0' && c <= '9') {
                s0 = s;
                nf += nz;
                nz = 0;
                goto have_dig;
            }
            goto dig_done;
        }
        for (; c >= '0' && c <= '9'; c = *++s) {
        have_dig:
            nz++;
            if (c -= '0') {
                nf += nz;
                for (i = 1; i < nz; i++)
                    if (nd++ < 9)
                        y *= 10;
                    else if (nd <= 15 + 1)
                        z *= 10;
                if (nd++ < 9)
                    y = 10 * y + c;
                else if (nd <= 15 + 1)
                    z = 10 * z + c;
                nz = 0;
            }
        }
    }
dig_done:
    e = 0;
    if (c == 'e' || c == 'E') {
        if (!nd && !nz && !nz0) {
            goto ret0;
        }
        s00 = s;
        esign = 0;
        switch (c = *++s) {
        case '-':
            esign = 1;
        case '+':
            c = *++s;
        }
        if (c >= '0' && c <= '9') {
            while (c == '0')
                c = *++s;
            if (c > '0' && c <= '9') {
                e = c - '0';
                s1 = s;
                while ((c = *++s) >= '0' && c <= '9')
                    e = 10 * e + c - '0';
                if (s - s1 > 8)
                    e = 9999999;
                if (esign)
                    e = -e;
            } else
                e = 0;
        } else
            s = s00;
    }
    if (!nd) {
        if (!nz && !nz0) {
        ret0:
            s = s00;
        }
        goto ret;
    }
    e1 = e -= nf;

    if (!nd0)
        nd0 = nd;
    k = nd < 15 + 1 ? nd : 15 + 1;
    rv.d = y;
    if (k > 9)
        rv.d = __mprec_tens[k - 9] * rv.d + z;
    bd0 = 0;
    if (nd <= 15) {
        if (!e)
            goto ret;
        if (e > 0) {
            if (e <= 22) {
                rv.d *= __mprec_tens[e];
                goto ret;
            }
            i = 15 - nd;
            if (e <= 22 + i) {
                e -= i;
                rv.d *= __mprec_tens[i];
                rv.d *= __mprec_tens[e];
                goto ret;
            }
        } else if (e >= -22) {
            rv.d /= __mprec_tens[-e];
            goto ret;
        }
    }
    e1 += nd - k;

    if (e1 > 0) {
        if ((i = e1 & 15))
            rv.d *= __mprec_tens[i];
        if (e1 &= ~15) {
            if (e1 > 308) {
            ovfl:
                ptr->_errno = 34;
                word0(rv) = 0x7ff00000;
                word1(rv) = 0;
                if (bd0)
                    goto retfree;
                goto ret;
            }
            e1 >>= 4;
            for (j = 0; e1 > 1; j++, e1 >>= 1)
                if (e1 & 1)
                    rv.d *= __mprec_bigtens[j];
            word0(rv) -= 53 * 0x100000;
            rv.d *= __mprec_bigtens[j];
            if ((z = word0(rv) & 0x7ff00000) > 0x100000 * (1024 + 1023 - 53))
                goto ovfl;
            if (z > 0x100000 * (1024 + 1023 - 1 - 53)) {
                word0(rv) = 0x7fefffff;
                word1(rv) = 0xffffffff;
            } else
                word0(rv) += 53 * 0x100000;
        }
    } else if (e1 < 0) {
        e1 = -e1;
        if ((i = e1 & 15))
            rv.d /= __mprec_tens[i];
        if (e1 &= ~15) {
            e1 >>= 4;
            if (e1 >= 1 << 5)
                goto undfl;
            for (j = 0; e1 > 1; j++, e1 >>= 1)
                if (e1 & 1)
                    rv.d *= __mprec_tinytens[j];
            rv0.d = rv.d;
            rv.d *= __mprec_tinytens[j];
            if (!rv.d) {
                rv.d = 2. * rv0.d;
                rv.d *= __mprec_tinytens[j];
                if (!rv.d) {
                undfl:
                    rv.d = 0.;
                    ptr->_errno = 34;
                    if (bd0)
                        goto retfree;
                    goto ret;
                }
                word0(rv) = 0;
                word1(rv) = 1;
            }
        }
    }

    bd0 = _s2b(ptr, s0, nd0, nd, y);

    for (;;) {
        bd = _Balloc(ptr, bd0->_k);
        Bcopy(bd, bd0);
        bb = _d2b(ptr, rv.d, &bbe, &bbbits);
        bs = _i2b(ptr, 1);

        if (e >= 0) {
            bb2 = bb5 = 0;
            bd2 = bd5 = e;
        } else {
            bb2 = bb5 = -e;
            bd2 = bd5 = 0;
        }
        if (bbe >= 0)
            bb2 += bbe;
        else
            bd2 -= bbe;
        bs2 = bb2;
        i = bbe + bbbits - 1;
        if (i < -1022)
            i = bbe + (1023 + (53 - 1) - 1);
        else
            i = 1 + 53 - bbbits;
        bb2 += i;
        bd2 += i;
        bs2 += i;
        i = bb2 < bd2 ? bb2 : bd2;
        if (i > bs2)
            i = bs2;
        if (i > 0) {
            bb2 -= i;
            bd2 -= i;
            bs2 -= i;
        }
        if (bb5 > 0) {
            bs = _pow5mult(ptr, bs, bb5);
            bb1 = _multiply(ptr, bs, bb);
            _Bfree(ptr, bb);
            bb = bb1;
        }
        if (bb2 > 0)
            bb = _lshift(ptr, bb, bb2);
        if (bd5 > 0)
            bd = _pow5mult(ptr, bd, bd5);
        if (bd2 > 0)
            bd = _lshift(ptr, bd, bd2);
        if (bs2 > 0)
            bs = _lshift(ptr, bs, bs2);
        delta = __mdiff(ptr, bb, bd);
        dsign = delta->_sign;
        delta->_sign = 0;
        i = __mcmp(delta, bs);
        if (i < 0) {
            if (dsign || word1(rv) || word0(rv) & 0xfffff)
                break;
            delta = _lshift(ptr, delta, 1);
            if (__mcmp(delta, bs) > 0)
                goto drop_down;
            break;
        }
        if (i == 0) {
            if (dsign) {
                if ((word0(rv) & 0xfffff) == 0xfffff && word1(rv) == 0xffffffff) {
                    word0(rv) = (word0(rv) & 0x7ff00000) + 0x100000;
                    word1(rv) = 0;
                    break;
                }
            } else if (!(word0(rv) & 0xfffff) && !word1(rv)) {
            drop_down:
                L = word0(rv) & 0x7ff00000;
                if (L <= 0x100000)
                    goto undfl;
                L -= 0x100000;
                word0(rv) = L | 0xfffff;
                word1(rv) = 0xffffffff;
                break;
            }
            if (!(word1(rv) & 1))
                break;
            if (dsign)
                rv.d += _ulp(rv.d);
            else {
                rv.d -= _ulp(rv.d);
                if (!rv.d)
                    goto undfl;
            }
            break;
        }
        if ((aadj = _ratio(delta, bs)) <= 2.) {
            if (dsign)
                aadj = aadj1 = 1.;
            else if (word1(rv) || word0(rv) & 0xfffff) {
                if (word1(rv) == 0 && !word0(rv))
                    goto undfl;
                aadj = 1.;
                aadj1 = -1.;
            } else {
                if (aadj < 2. / 2)
                    aadj = 1. / 2;
                else
                    aadj *= 0.5;
                aadj1 = -aadj;
            }
        } else {
            aadj *= 0.5;
            aadj1 = dsign ? aadj : -aadj;
        }
        y = word0(rv) & 0x7ff00000;

        if (y == 0x100000 * (1024 + 1023 - 1)) {
            rv0.d = rv.d;
            word0(rv) -= 53 * 0x100000;
            adj = aadj1 * _ulp(rv.d);
            rv.d += adj;
            if ((word0(rv) & 0x7ff00000) >= 0x100000 * (1024 + 1023 - 53)) {
                if (word0(rv0) == 0x7fefffff && word1(rv0) == 0xffffffff)
                    goto ovfl;
                word0(rv) = 0x7fefffff;
                word1(rv) = 0xffffffff;
                goto cont;
            } else
                word0(rv) += 53 * 0x100000;
        } else {
            if (y <= (53 - 1) * 0x100000 && aadj >= 1.) {
                aadj1 = (double)(int)(aadj + 0.5);
                if (!dsign)
                    aadj1 = -aadj1;
            }
            adj = aadj1 * _ulp(rv.d);
            rv.d += adj;
        }
        z = word0(rv) & 0x7ff00000;
        if (y == z) {
            L = aadj;
            aadj -= L;
            if (dsign || word1(rv) || word0(rv) & 0xfffff) {
                if (aadj < .4999999 || aadj > .5000001)
                    break;
            } else if (aadj < .4999999 / 2)
                break;
        }
    cont:
        _Bfree(ptr, bb);
        _Bfree(ptr, bd);
        _Bfree(ptr, bs);
        _Bfree(ptr, delta);
    }
retfree:
    _Bfree(ptr, bb);
    _Bfree(ptr, bd);
    _Bfree(ptr, bs);
    _Bfree(ptr, bd0);
    _Bfree(ptr, delta);
ret:
    if (se)
        *se = (char *)s;
    return sign ? -rv.d : rv.d;
}
