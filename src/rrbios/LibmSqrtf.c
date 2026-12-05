/* The newlib float square root (retail 0x122ae8): __ieee754_sqrtf, bit by bit. */

static const float one = 1.0f, tiny = 1.0e-30f;

#define GET_FLOAT_WORD(i, d) \
    do { union { float f; int i; } u; u.f = (d); (i) = u.i; } while (0)
#define SET_FLOAT_WORD(d, i) \
    do { union { float f; int i; } u; u.i = (i); (d) = u.f; } while (0)

/* @implements 0x122ae8 us __ieee754_sqrtf
   WHAT IT DOES: Square root of a float, correctly rounded.
   HOW: newlib e_sqrtf (fdlibm.h word macros): Inf/NaN, zero and negative handled first, the exponent made even, then the
   root generated one bit at a time with a moving bit, and rounded by one floating point add.
   WAITS: no
   entry: x; exit: sqrt(x) (NaN for negative x) */
float __ieee754_sqrtf(float x)
{
    float z;
    int ix, s, q, m, t, i;
    unsigned int hx;
    unsigned int r;

    GET_FLOAT_WORD(ix, x);
    hx = ix & 0x7fffffff;

    if (!(hx < 0x7f800000)) {
        return x * x + x;
    }
    if (hx == 0)
        return x;
    if (ix < 0)
        return (x - x) / (x - x);
    m = (ix >> 23);
    if (hx < 0x00800000) {
        for (i = 0; (ix & 0x00800000) == 0; i++)
            ix <<= 1;
        m -= i - 1;
    }
    m -= 127;
    ix = (ix & 0x007fffff) | 0x00800000;
    if (m & 1)
        ix += ix;
    m >>= 1;

    ix += ix;
    q = s = 0;
    r = 0x01000000;

    while (r != 0) {
        t = s + r;
        if (t <= ix) {
            s = t + r;
            ix -= t;
            q += r;
        }
        ix += ix;
        r >>= 1;
    }

    if (ix != 0) {
        z = one - tiny;
        if (z >= one) {
            z = one + tiny;
            if (z > one)
                q += 2;
            else
                q += (q & 1);
        }
    }
    ix = (q >> 1) + 0x3f000000;
    ix += (m << 23);
    SET_FLOAT_WORD(z, ix);
    return z;
}
