/* rr_libm.c: the C library's sines, arcs, powers and logarithms (newlib's, from fdlibm), angles in radians.
 * They are here so that the game computes the same numbers on every system, whatever its own library would
 * round to; the square root, floor and scalbn are exact everywhere and are the system's. Out of range, the
 * answers are those of the console's library, which are not always the usual ones.
 *
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */
#include "rr/rr_math.h"

/* 2 / pi, eight bits to an entry. */
static const int32_t two_over_pi[] = {
    0xA2, 0xF9, 0x83, 0x6E, 0x4E, 0x44, 0x15, 0x29, 0xFC, 0x27, 0x57,
    0xD1, 0xF5, 0x34, 0xDD, 0xC0, 0xDB, 0x62, 0x95, 0x99, 0x3C, 0x43,
    0x90, 0x41, 0xFE, 0x51, 0x63, 0xAB, 0xDE, 0xBB, 0xC5, 0x61, 0xB7,
    0x24, 0x6E, 0x3A, 0x42, 0x4D, 0xD2, 0xE0, 0x06, 0x49, 0x2E, 0xEA,
    0x09, 0xD1, 0x92, 0x1C, 0xFE, 0x1D, 0xEB, 0x1C, 0xB1, 0x29, 0xA7,
    0x3E, 0xE8, 0x82, 0x35, 0xF5, 0x2E, 0xBB, 0x44, 0x84, 0xE9, 0x9C,
    0x70, 0x26, 0xB4, 0x5F, 0x7E, 0x41, 0x39, 0x91, 0xD6, 0x39, 0x83,
    0x53, 0x39, 0xF4, 0x9C, 0x84, 0x5F, 0x8B, 0xBD, 0xF9, 0x28, 0x3B,
    0x1F, 0xF8, 0x97, 0xFF, 0xDE, 0x05, 0x98, 0x0F, 0xEF, 0x2F, 0x11,
    0x8B, 0x5A, 0x0A, 0x6D, 0x1F, 0x6D, 0x36, 0x7E, 0xCF, 0x27, 0xCB,
    0x09, 0xB7, 0x4F, 0x46, 0x3F, 0x66, 0x9E, 0x5F, 0xEA, 0x2D, 0x75,
    0x27, 0xBA, 0xC7, 0xEB, 0xE5, 0xF1, 0x7B, 0x3D, 0x07, 0x39, 0xF7,
    0x8A, 0x52, 0x92, 0xEA, 0x6B, 0xFB, 0x5F, 0xB1, 0x1F, 0x8D, 0x5D,
    0x08, 0x56, 0x03, 0x30, 0x46, 0xFC, 0x7B, 0x6B, 0xAB, 0xF0, 0xCF,
    0xBC, 0x20, 0x9A, 0xF4, 0x36, 0x1D, 0xA9, 0xE3, 0x91, 0x61, 0x5E,
    0xE6, 0x1B, 0x08, 0x65, 0x99, 0x85, 0x5F, 0x14, 0xA0, 0x68, 0x40,
    0x8D, 0xFF, 0xD8, 0x80, 0x4D, 0x73, 0x27, 0x31, 0x06, 0x06, 0x15,
    0x56, 0xCA, 0x73, 0xA8, 0xC9, 0x60, 0xE2, 0x7B, 0xC0, 0x8C, 0x6B,
};

/* The multiples of pi / 2 up to 32, their last eight bits 0. */
static const int32_t npio2_hw[] = {
    0x3fc90f00, 0x40490f00, 0x4096cb00, 0x40c90f00,
    0x40fb5300, 0x4116cb00, 0x412fed00, 0x41490f00,
    0x41623100, 0x417b5300, 0x418a3a00, 0x4196cb00,
    0x41a35c00, 0x41afed00, 0x41bc7e00, 0x41c90f00,
    0x41d5a000, 0x41e23100, 0x41eec200, 0x41fb5300,
    0x4203f200, 0x420a3a00, 0x42108300, 0x4216cb00,
    0x421d1400, 0x42235c00, 0x4229a500, 0x422fed00,
    0x42363600, 0x423c7e00, 0x4242c700, 0x42490f00,
};

/* pi / 2 in pieces of eight bits. */
static const float PIo2[] = {
    1.5703125000e+00, /* 0x3fc90000 */
    4.5776367188e-04, /* 0x39f00000 */
    2.5987625122e-05, /* 0x37da0000 */
    7.5437128544e-08, /* 0x33a20000 */
    6.0026650317e-11, /* 0x2e840000 */
    7.3896444519e-13, /* 0x2b500000 */
    5.3845816694e-15, /* 0x27c20000 */
    5.6378512969e-18, /* 0x22d00000 */
    8.3009228831e-20, /* 0x1fc40000 */
    3.2756352257e-22, /* 0x1bc60000 */
    6.3331015649e-25, /* 0x17440000 */
};

/*
 * invpio2:  24 bits of 2/pi
 * pio2_1:   first  17 bit of pi/2
 * pio2_1t:  pi/2 - pio2_1
 * pio2_2:   second 17 bit of pi/2
 * pio2_2t:  pi/2 - (pio2_1+pio2_2)
 * pio2_3:   third  17 bit of pi/2
 * pio2_3t:  pi/2 - (pio2_1+pio2_2+pio2_3)
 */
static const float invpio2 = 6.3661980629e-01f;
static const float pio2_1 = 1.5707855225e+00f, pio2_1t = 1.0804334124e-05f;
static const float pio2_2 = 1.0804273188e-05f, pio2_2t = 6.0770999344e-11f;
static const float pio2_3 = 6.0770943833e-11f, pio2_3t = 6.1232342629e-17f;

/* __kernel_rem_pio2f, 0x124744:
   x (nx pieces of eight bits, the first times 2^e0) less a multiple of pi / 2, into y[0] + y[1]; returns the
   multiple modulo 8. Multiplies x by the digits of 2 / pi that matter, keeps the fraction, takes more digits
   if its leading bits cancelled, and multiplies it by pi / 2. */
static int32_t rem_half_pi_large(const float *x, float *y, int32_t e0, int32_t nx)
{
    int32_t jz, jx, jv, jp, jk, carry, n, iq[20], i, j, k, m, q0, ih;
    float z, fw, f[20], fq[20], q[20];

    jk = 9;     /* digits of 2 / pi to begin with */
    jp = jk;

    /* determine jx,jv,q0, note that 3>q0 */
    jx = nx - 1;
    jv = (e0 - 3) / 8;
    if (jv < 0)
        jv = 0;
    q0 = e0 - 8 * (jv + 1);

    /* set up f[0] to f[jx+jk] where f[jx+jk] = two_over_pi[jv+jk] */
    j = jv - jx;
    m = jx + jk;
    for (i = 0; i <= m; i++, j++)
        f[i] = (j < 0) ? 0.0f : (float)two_over_pi[j];

    /* compute q[0],q[1],...q[jk] */
    for (i = 0; i <= jk; i++) {
        for (j = 0, fw = 0.0f; j <= jx; j++)
            fw += x[j] * f[jx + i - j];
        q[i] = fw;
    }

    jz = jk;
recompute:
    /* distill q[] into iq[] reversingly */
    for (i = 0, j = jz, z = q[jz]; j > 0; i++, j--) {
        fw = (float)((int32_t)(0.00390625f * z));
        iq[i] = (int32_t)(z - 256.0f * fw);
        z = q[j - 1] + fw;
    }

    /* compute n */
    z = scalbnf(z, q0); /* actual value of z */
    z -= 8.0f * floorf(z * 0.125f); /* trim off integer >= 8 */
    n = (int32_t)z;
    z -= (float)n;
    ih = 0;
    if (q0 > 0) { /* need iq[jz-1] to determine n */
        i = (iq[jz - 1] >> (8 - q0));
        n += i;
        iq[jz - 1] -= i << (8 - q0);
        ih = iq[jz - 1] >> (7 - q0);
    } else if (q0 == 0)
        ih = iq[jz - 1] >> 8;
    else if (z >= 0.5f)
        ih = 2;

    if (ih > 0) { /* q > 0.5 */
        n += 1;
        carry = 0;
        for (i = 0; i < jz; i++) { /* compute 1-q */
            j = iq[i];
            if (carry == 0) {
                if (j != 0) {
                    carry = 1;
                    iq[i] = 0x100 - j;
                }
            } else
                iq[i] = 0xff - j;
        }
        if (q0 > 0) { /* rare case: chance is 1 in 12 */
            switch (q0) {
            case 1:
                iq[jz - 1] &= 0x7f;
                break;
            case 2:
                iq[jz - 1] &= 0x3f;
                break;
            }
        }
        if (ih == 2) {
            z = 1.0f - z;
            if (carry != 0)
                z -= scalbnf(1.0f, q0);
        }
    }

    /* check if recomputation is needed */
    if (z == 0.0f) {
        j = 0;
        for (i = jz - 1; i >= jk; i--)
            j |= iq[i];
        if (j == 0) { /* need recomputation */
            for (k = 1; iq[jk - k] == 0; k++)
                ; /* k = no. of terms needed */

            for (i = jz + 1; i <= jz + k; i++) { /* add q[jz+1] to q[jz+k] */
                f[jx + i] = (float)two_over_pi[jv + i];
                for (j = 0, fw = 0.0f; j <= jx; j++)
                    fw += x[j] * f[jx + i - j];
                q[i] = fw;
            }
            jz += k;
            goto recompute;
        }
    }

    /* chop off zero terms */
    if (z == 0.0f) {
        jz -= 1;
        q0 -= 8;
        while (iq[jz] == 0) {
            jz--;
            q0 -= 8;
        }
    } else { /* break z into 8-bit if necessary */
        z = scalbnf(z, -q0);
        if (z >= 256.0f) {
            fw = (float)((int32_t)(0.00390625f * z));
            iq[jz] = (int32_t)(z - 256.0f * fw);
            jz += 1;
            q0 += 8;
            iq[jz] = (int32_t)fw;
        } else
            iq[jz] = (int32_t)z;
    }

    /* convert integer "bit" chunk to floating-point value */
    fw = scalbnf(1.0f, q0);
    for (i = jz; i >= 0; i--) {
        q[i] = fw * (float)iq[i];
        fw *= 0.00390625f;
    }

    /* compute PIo2[0,...,jp]*q[jz,...,0] */
    for (i = jz; i >= 0; i--) {
        for (fw = 0.0f, k = 0; k <= jp && k <= jz - i; k++)
            fw += PIo2[k] * q[i + k];
        fq[jz - i] = fw;
    }

    /* the pieces, smallest first, and what that sum lost */
    fw = 0.0f;
    for (i = jz; i >= 0; i--)
        fw += fq[i];
    y[0] = (ih == 0) ? fw : -fw;
    fw = fq[0] - fw;
    for (i = 1; i <= jz; i++)
        fw += fq[i];
    y[1] = (ih == 0) ? fw : -fw;
    return n & 7;
}

/* __ieee754_rem_pio2f, 0x12278c:
   x less its nearest multiple n of pi / 2, into y[0] + y[1]; returns n. */
static int32_t rem_half_pi(float x, float *y)
{
    float z, w, t, r, fn;
    float tx[3];
    int32_t e0, i, j, nx, n, ix, hx;

    hx = (int32_t)rr_f2bits(x);
    ix = hx & 0x7fffffff;
    if (ix <= 0x3f490fd8) { /* |x| ~<= pi/4 , no need for reduction */
        y[0] = x;
        y[1] = 0;
        return 0;
    }
    if (ix < 0x4016cbe4) { /* |x| < 3pi/4, special case with n=+-1 */
        if (hx > 0) {
            z = x - pio2_1;
            if ((ix & 0xfffffff0) != 0x3fc90fd0) { /* 24+24 bit pi OK */
                y[0] = z - pio2_1t;
                y[1] = (z - y[0]) - pio2_1t;
            } else { /* near pi/2, use 24+24+24 bit pi */
                z -= pio2_2;
                y[0] = z - pio2_2t;
                y[1] = (z - y[0]) - pio2_2t;
            }
            return 1;
        } else { /* negative x */
            z = x + pio2_1;
            if ((ix & 0xfffffff0) != 0x3fc90fd0) { /* 24+24 bit pi OK */
                y[0] = z + pio2_1t;
                y[1] = (z - y[0]) + pio2_1t;
            } else { /* near pi/2, use 24+24+24 bit pi */
                z += pio2_2;
                y[0] = z + pio2_2t;
                y[1] = (z - y[0]) + pio2_2t;
            }
            return -1;
        }
    }
    if (ix <= 0x43490f80) { /* |x| ~<= 2^7*(pi/2), medium size */
        t = fabsf(x);
        n = (int32_t)(t * invpio2 + 0.5f);
        fn = (float)n;
        r = t - fn * pio2_1;
        w = fn * pio2_1t; /* 1st round good to 40 bit */
        if (n < 32 && (int32_t)(ix & 0xffffff00) != npio2_hw[n - 1]) {
            y[0] = r - w; /* quick check no cancellation */
        } else {
            uint32_t high;
            j = ix >> 23;
            y[0] = r - w;
            high = rr_f2bits(y[0]);
            i = j - ((high >> 23) & 0xff);
            if (i > 8) { /* 2nd iteration needed, good to 57 */
                t = r;
                w = fn * pio2_2;
                r = t - w;
                w = fn * pio2_2t - ((t - r) - w);
                y[0] = r - w;
                high = rr_f2bits(y[0]);
                i = j - ((high >> 23) & 0xff);
                if (i > 25) { /* 3rd iteration need, 74 bits acc */
                    t = r; /* will cover all possible cases */
                    w = fn * pio2_3;
                    r = t - w;
                    w = fn * pio2_3t - ((t - r) - w);
                    y[0] = r - w;
                }
            }
        }
        y[1] = (r - y[0]) - w;
        if (hx < 0) {
            y[0] = -y[0];
            y[1] = -y[1];
            return -n;
        } else
            return n;
    }
    /*
     * all other (large) arguments
     */
    if (!(ix < 0x7f800000)) { /* x is inf or NaN */
        y[0] = y[1] = x - x;
        return 0;
    }
    /* set z = scalbn(|x|,ilogb(x)-7) */
    e0 = (ix >> 23) - 134; /* e0 = ilogb(z)-7; */
    z = rr_bits2f((uint32_t)(ix - ((int32_t)(e0 << 23))));
    for (i = 0; i < 2; i++) {
        tx[i] = (float)((int32_t)(z));
        z = (z - tx[i]) * 256.0f;
    }
    tx[2] = z;
    nx = 3;
    while (tx[nx - 1] == 0.0f)
        nx--; /* skip zero terms */
    n = rem_half_pi_large(tx, y, e0, nx);
    if (hx < 0) {
        y[0] = -y[0];
        y[1] = -y[1];
        return -n;
    }
    return n;
}

/* __kernel_cosf, 0x12461c:
   The cosine of x + y, |x| at most pi / 4 and y the little that x lacks. Above 0.3 the term 1 - x^2 / 2 is
   split so that its subtraction is exact. */
static float kernel_cos(float x, float y)
{
    int32_t ix = rr_f2bits(x) & 0x7fffffff;
    float hz, z, r, qx;
    if (ix < 0x32000000)
        return 1.0f;
    z = x * x;
    r = z * (4.1666667908e-02f + z * (-1.3888889225e-03f + z * (2.4801587642e-05f + z * (-2.7557314297e-07f
        + z * (2.0875723372e-09f + z * -1.1359647598e-11f)))));
    if (ix < 0x3e99999a)
        return 1.0f - (0.5f * z - (z * r - x * y));
    qx = ix > 0x3f480000 ? 0.28125f : rr_bits2f((uint32_t)(ix - 0x01000000));    /* x / 4 */
    hz = 0.5f * z - qx;
    return (1.0f - qx) - (hz - (z * r - x * y));
}

/* __kernel_sinf, 0x124f04:
   The sine of x + y; has_y is false where y is 0. */
static float kernel_sin(float x, float y, bool has_y)
{
    const float s1 = -1.6666667163e-01f;
    float z, r, v;
    if ((rr_f2bits(x) & 0x7fffffff) < 0x32000000)
        return x;
    z = x * x;
    v = z * x;
    r = 8.3333337680e-03f + z * (-1.9841270114e-04f + z * (2.7557314297e-06f + z * (-2.5050759689e-08f
        + z * 1.5896910177e-10f)));
    if (!has_y)
        return x + v * (s1 + z * r);
    return x - ((z * (0.5f * y - v * r) - y) - v * s1);
}

/* cosf, 0x11c1c0. */
float rr_cosf(float x)
{
    int32_t ix = rr_f2bits(x) & 0x7fffffff;
    float y[2];
    if (ix <= 0x3f490fd8)
        return kernel_cos(x, 0.0f);
    if (ix >= 0x7f800000)
        return x - x;
    switch (rem_half_pi(x, y) & 3) {
    case 0:
        return kernel_cos(y[0], y[1]);
    case 1:
        return -kernel_sin(y[0], y[1], true);
    case 2:
        return -kernel_cos(y[0], y[1]);
    default:
        return kernel_sin(y[0], y[1], true);
    }
}

/* sinf, 0x11c370. */
float rr_sinf(float x)
{
    int32_t ix = rr_f2bits(x) & 0x7fffffff;
    float y[2];
    if (ix <= 0x3f490fd8)
        return kernel_sin(x, 0.0f, false);
    if (ix >= 0x7f800000)
        return x - x;
    switch (rem_half_pi(x, y) & 3) {
    case 0:
        return kernel_sin(y[0], y[1], true);
    case 1:
        return kernel_cos(y[0], y[1]);
    case 2:
        return -kernel_sin(y[0], y[1], true);
    default:
        return -kernel_cos(y[0], y[1]);
    }
}

/* atanf, 0x125414:
   The arc tangent. |x| is brought under 7 / 16 by atan(x) = atan(c) + atan((x - c) / (1 + c x)), c one of
   0.5, 1, 1.5 and infinity; then a polynomial in x^2, its odd and even terms apart. */
float rr_atanf(float x)
{
    static const float hi[] = { 4.6364760399e-01f, 7.8539812565e-01f, 9.8279368877e-01f, 1.5707962513e+00f };
    static const float lo[] = { 5.0121582440e-09f, 3.7748947079e-08f, 3.4473217170e-08f, 7.5497894159e-08f };
    static const float a[] = {
        3.3333334327e-01f, -2.0000000298e-01f, 1.4285714924e-01f, -1.1111110449e-01f, 9.0908870101e-02f,
        -7.6918758452e-02f, 6.6610731184e-02f, -5.8335702866e-02f, 4.9768779427e-02f, -3.6531571299e-02f,
        1.6285819933e-02f,
    };
    int32_t hx = (int32_t)rr_f2bits(x), ix = hx & 0x7fffffff, id;
    float w, s1, s2, z;

    if (ix >= 0x50800000) { /* |x| >= 2^34 */
        if (ix > 0x7f800000)
            return x + x; /* not a number */
        return hx > 0 ? hi[3] + lo[3] : -hi[3] - lo[3];
    }
    if (ix < 0x3ee00000) { /* |x| < 0.4375 */
        if (ix < 0x31000000)
            return x;
        id = -1;
    } else {
        x = fabsf(x);
        if (ix < 0x3f300000) { /* < 11/16 */
            id = 0;
            x = (2.0f * x - 1.0f) / (2.0f + x);
        } else if (ix < 0x3f980000) { /* < 19/16 */
            id = 1;
            x = (x - 1.0f) / (x + 1.0f);
        } else if (ix < 0x401c0000) { /* < 2.4375 */
            id = 2;
            x = (x - 1.5f) / (1.0f + 1.5f * x);
        } else {
            id = 3;
            x = -1.0f / x;
        }
    }
    z = x * x;
    w = z * z;
    s1 = z * (a[0] + w * (a[2] + w * (a[4] + w * (a[6] + w * (a[8] + w * a[10])))));
    s2 = w * (a[1] + w * (a[3] + w * (a[5] + w * (a[7] + w * a[9]))));
    if (id < 0)
        return x - x * (s1 + s2);
    z = hi[id] - ((x * (s1 + s2) - lo[id]) - x);
    return hx < 0 ? -z : z;
}

/* atan2f, 0x11d3d8, and __ieee754_atan2f, 0x121dc0:
   The angle of the point (x, y), -pi to pi. That of (0, 0) is 0 whatever the signs of the zeros. */
float rr_atan2f(float y, float x)
{
    const float pi_4 = 7.8539818525e-01f, pi_2 = 1.5707963705e+00f;
    const float pi = 3.1415925026e+00f, pi_lo = 1.5099578832e-07f;
    int32_t hx = (int32_t)rr_f2bits(x), hy = (int32_t)rr_f2bits(y);
    int32_t ix = hx & 0x7fffffff, iy = hy & 0x7fffffff, k;
    float z;

    if (ix > 0x7f800000 || iy > 0x7f800000)
        return x + y; /* not a number */
    if (hx == 0x3f800000)
        return rr_atanf(y);
    if (iy == 0) {
        if (ix == 0)
            return 0.0f;
        return hx >= 0 ? y : hy < 0 ? -pi : pi;
    }
    if (ix == 0)
        return hy < 0 ? -pi_2 : pi_2;
    if (ix == 0x7f800000) {
        if (iy == 0x7f800000)
            z = hx < 0 ? 3.0f * pi_4 : pi_4;
        else
            z = hx < 0 ? pi : 0.0f;
        return hy < 0 ? -z : z;
    }
    if (iy == 0x7f800000)
        return hy < 0 ? -pi_2 : pi_2;

    k = (iy - ix) >> 23;
    if (k > 60)
        z = pi_2 + 0.5f * pi_lo; /* |y / x| > 2^60 */
    else if (hx < 0 && k < -60)
        z = 0.0f; /* |y / x| < 2^-60 */
    else
        z = rr_atanf(fabsf(y / x));
    if (hx >= 0)
        return hy < 0 ? -z : z;
    return hy < 0 ? (z - pi_lo) - pi : pi - (z - pi_lo);
}

/* The upper 12 bits of a float's fraction, the rest 0: a head whose products are exact. */
static float head_f(float x) { return rr_bits2f(rr_f2bits(x) & 0xfffff000); }

/* __ieee754_powf, 0x12200c:
   x to the power y: the logarithm of x to the base 2 in two pieces, times y, then 2 to that power from its
   whole part and a polynomial. A result too small for a float is 0, one too large infinite. */
static float power_f(float x, float y)
{
    static const float bp[] = { 1.0f, 1.5f }, dp_h[] = { 0.0f, 5.84960938e-01f }, dp_l[] = { 0.0f, 1.56322085e-06f };
    const float cp = 9.6179670095e-01f, cp_h = 9.6179199219e-01f, cp_l = 4.7017383622e-06f;    /* 2 / (3 ln 2) */
    const float ivln2 = 1.4426950216e+00f, ivln2_h = 1.4426879883e+00f, ivln2_l = 7.0526075433e-06f;
    const float lg2 = 6.9314718246e-01f, lg2_h = 6.93145752e-01f, lg2_l = 1.42860654e-06f;
    const float ovt = 4.2995665694e-08f;
    float z, ax, z_h, z_l, p_h, p_l, y1, t1, t2, r, s, t, u, v, w;
    int32_t hx = (int32_t)rr_f2bits(x), hy = (int32_t)rr_f2bits(y);
    int32_t ix = hx & 0x7fffffff, iy = hy & 0x7fffffff, i, j, k, n, yisint;

    if (iy == 0)
        return 1.0f;
    if (ix > 0x7f800000 || iy > 0x7f800000)
        return x + y; /* not a number */

    /* for a negative x: is y a whole number, odd (1) or even (2)? */
    yisint = 0;
    if (hx < 0) {
        if (iy >= 0x4b800000)
            yisint = 2;
        else if (iy >= 0x3f800000) {
            k = (iy >> 23) - 0x7f;
            j = iy >> (23 - k);
            if ((j << (23 - k)) == iy)
                yisint = 2 - (j & 1);
        }
    }

    if (iy == 0x7f800000) {
        if (ix == 0x3f800000)
            return y - y;
        if (ix > 0x3f800000)
            return hy >= 0 ? y : 0.0f;
        return hy < 0 ? -y : 0.0f;
    }
    if (iy == 0x3f800000)
        return hy < 0 ? 1.0f / x : x;
    if (hy == 0x40000000)
        return x * x;
    if (hy == 0x3f000000 && hx >= 0)
        return sqrtf(x);

    ax = fabsf(x);
    if (ix == 0x7f800000 || ix == 0 || ix == 0x3f800000) { /* infinite, 0 or 1 */
        z = ax;
        if (hy < 0)
            z = 1.0f / z;
        if (hx < 0) {
            if (((ix - 0x3f800000) | yisint) == 0)
                z = (z - z) / (z - z); /* -1 to a broken power */
            else if (yisint == 1)
                z = -z;
        }
        return z;
    }
    if (hx < 0 && yisint == 0)
        return (x - x) / (x - x);
    s = hx < 0 && yisint == 1 ? -1.0f : 1.0f;

    if (iy > 0x4d000000) { /* |y| > 2^27 */
        if (ix < 0x3f7ffff8)
            return hy < 0 ? s * HUGE_VALF : 0.0f;
        if (ix > 0x3f800007)
            return hy > 0 ? s * HUGE_VALF : 0.0f;
        /* x is all but 1: log(x) from x - x^2/2 + x^3/3 - x^4/4 */
        t = ax - 1;
        w = (t * t) * (0.5f - t * (0.333333333333f - t * 0.25f));
        u = ivln2_h * t;
        v = t * ivln2_l - w * ivln2;
        t1 = head_f(u + v);
        t2 = v - (t1 - u);
    } else {
        float s2, s_h, s_l, t_h, t_l;
        n = 0;
        if (ix < 0x00800000) {
            ax *= 16777216.0f;
            n -= 24;
            ix = (int32_t)rr_f2bits(ax);
        }
        n += (ix >> 23) - 0x7f;
        j = ix & 0x007fffff;
        ix = j | 0x3f800000;
        if (j <= 0x1cc471)
            k = 0; /* |x| < sqrt(3/2) */
        else if (j < 0x5db3d7)
            k = 1; /* |x| < sqrt(3) */
        else {
            k = 0;
            n += 1;
            ix -= 0x00800000;
        }
        ax = rr_bits2f((uint32_t)ix);

        /* log(ax) = log(bp) + 2 s + 2/3 s^3 + ..., s = (ax - bp) / (ax + bp) */
        float ss;
        u = ax - bp[k];
        v = 1.0f / (ax + bp[k]);
        ss = u * v;
        s_h = head_f(ss);
        t_h = rr_bits2f(((((uint32_t)ix >> 1) & 0xfffff000) | 0x20000000) + 0x00400000 + ((uint32_t)k << 21));
        t_l = ax - (t_h - bp[k]);
        s_l = v * ((u - s_h * t_h) - s_h * t_l);
        s2 = ss * ss;
        r = s2 * s2 * (6.0000002384e-01f + s2 * (4.2857143283e-01f + s2 * (3.3333334327e-01f + s2 * (2.7272811532e-01f
            + s2 * (2.3066075146e-01f + s2 * 2.0697501302e-01f)))));
        r += s_l * (s_h + ss);
        s2 = s_h * s_h;
        t_h = head_f(3.0f + s2 + r);
        t_l = r - ((t_h - 3.0f) - s2);
        u = s_h * t_h;
        v = s_l * t_h + t_l * ss;
        p_h = head_f(u + v);
        p_l = v - (p_h - u);
        z_h = cp_h * p_h;
        z_l = cp_l * p_h + p_l * cp + dp_l[k];
        t = (float)n;
        t1 = head_f(((z_h + z_l) + dp_h[k]) + t);
        t2 = z_l - (((t1 - t) - dp_h[k]) - z_h);
    }

    /* y in two pieces too: the power of 2 is p_h + p_l */
    y1 = head_f(y);
    p_l = (y - y1) * t1 + y * t2;
    p_h = y1 * t1;
    z = p_l + p_h;
    j = (int32_t)rr_f2bits(z);
    if (j > 0x43000000 || (j == 0x43000000 && p_l + ovt > z - p_h))
        return s * HUGE_VALF; /* 128 or more */
    if ((j & 0x7fffffff) > 0x43160000 || (j == (int32_t)0xc3160000 && p_l <= z - p_h))
        return 0.0f; /* -150 or less */

    i = j & 0x7fffffff;
    k = (i >> 23) - 0x7f;
    n = 0;
    if (i > 0x3f000000) { /* the whole part, rounded */
        n = j + (0x00800000 >> (k + 1));
        k = ((n & 0x7fffffff) >> 23) - 0x7f;
        t = rr_bits2f((uint32_t)(n & ~(0x007fffff >> k)));
        n = ((n & 0x007fffff) | 0x00800000) >> (23 - k);
        if (j < 0)
            n = -n;
        p_h -= t;
    }
    t = head_f(p_l + p_h);
    u = t * lg2_h;
    v = (p_l - (t - p_h)) * lg2 + t * lg2_l;
    z = u + v;
    w = v - (z - u);
    t = z * z;
    t1 = z - t * (1.6666667163e-01f + t * (-2.7777778450e-03f + t * (6.6137559770e-05f + t * (-1.6533901998e-06f
        + t * 4.1381369442e-08f))));
    r = (z * t1) / (t1 - 2.0f) - (w + z * w);
    z = 1.0f - (r - z);
    j = (int32_t)rr_f2bits(z) + n * 0x00800000;
    if ((j >> 23) <= 0)
        z = scalbnf(z, n); /* below the normal numbers */
    else
        z = rr_bits2f((uint32_t)j);
    return s * z;
}

/* powf, 0x11d51c:
   0 to a negative power is minus infinity here, and a result lost to smallness is always plus 0. */
float rr_powf(float x, float y)
{
    float z;
    if (x != x || y != y)
        return x + y;
    if (x == 0.0f && y == 0.0f)
        return 1.0f;
    if (x == 0.0f && y < 0.0f && isfinite(y))
        return -HUGE_VALF;
    z = power_f(x, y);
    return z == 0.0f && x != 0.0f && isfinite(x) && isfinite(y) ? 0.0f : z;
}

/* ---- the routines of a double: the Math object of the menu movies' scripts, and the vector unit's sine ---- */

static uint64_t bits_of(double x) { uint64_t b; memcpy(&b, &x, sizeof b); return b; }
static double from_words(uint32_t hi, uint32_t lo)
{
    uint64_t b = (uint64_t)hi << 32 | lo;
    double x;
    memcpy(&x, &b, sizeof x);
    return x;
}
static uint32_t hi_word(double x) { return (uint32_t)(bits_of(x) >> 32); }
static uint32_t lo_word(double x) { return (uint32_t)bits_of(x); }
static double with_hi(double x, uint32_t hi) { return from_words(hi, lo_word(x)); }
static double head_d(double x) { return from_words(hi_word(x), 0); }

/* 2 / pi, 24 bits to an entry. */
static const int32_t two_over_pi_d[] = {
    0xA2F983, 0x6E4E44, 0x1529FC, 0x2757D1, 0xF534DD, 0xC0DB62, 0x95993C, 0x439041, 0xFE5163, 0xABDEBB, 0xC561B7,
    0x246E3A, 0x424DD2, 0xE00649, 0x2EEA09, 0xD1921C, 0xFE1DEB, 0x1CB129, 0xA73EE8, 0x8235F5, 0x2EBB44, 0x84E99C,
    0x7026B4, 0x5F7E41, 0x3991D6, 0x398353, 0x39F49C, 0x845F8B, 0xBDF928, 0x3B1FF8, 0x97FFDE, 0x05980F, 0xEF2F11,
    0x8B5A0A, 0x6D1F6D, 0x367ECF, 0x27CB09, 0xB74F46, 0x3F669E, 0x5FEA2D, 0x7527BA, 0xC7EBE5, 0xF17B3D, 0x0739F7,
    0x8A5292, 0xEA6BFB, 0x5FB11F, 0x8D5D08, 0x560330, 0x46FC7B, 0x6BABF0, 0xCFBC20, 0x9AF436, 0x1DA9E3, 0x91615E,
    0xE61B08, 0x659985, 0x5F14A0, 0x68408D, 0xFFD880, 0x4D7327, 0x310606, 0x1556CA, 0x73A8C9, 0x60E27B, 0xC08C6B,
};

/* The upper words of the multiples of pi / 2 up to 32. */
static const int32_t npio2_hw_d[] = {
    0x3FF921FB, 0x400921FB, 0x4012D97C, 0x401921FB, 0x401F6A7A, 0x4022D97C, 0x4025FDBB, 0x402921FB,
    0x402C463A, 0x402F6A7A, 0x4031475C, 0x4032D97C, 0x40346B9C, 0x4035FDBB, 0x40378FDB, 0x403921FB,
    0x403AB41B, 0x403C463A, 0x403DD85A, 0x403F6A7A, 0x40407E4C, 0x4041475C, 0x4042106C, 0x4042D97C,
    0x4043A28C, 0x40446B9C, 0x404534AC, 0x4045FDBB, 0x4046C6CB, 0x40478FDB, 0x404858EB, 0x404921FB,
};

/* pi / 2 in pieces of 24 bits. */
static const double PIo2_d[] = {
    1.57079625129699707031e+00, 7.54978941586159635335e-08, 5.39030252995776476554e-15, 3.28200341580791294123e-22,
    1.27065575308067607349e-29, 1.22933308981111328932e-36, 2.73370053816464559624e-44, 2.16741683877804819444e-51,
};

/* __kernel_rem_pio2, 0x122f88:
   The same for a large |x| in nx pieces of 24 bits, the first worth 2^e0: x times as many digits of 2 / pi
   as it takes, the whole quarter turns off, times pi / 2. Returns n modulo 8. */
static int32_t rem_half_pi_large_d(const double *x, double *y, int32_t e0, int32_t nx)
{
    const double two24 = 1.67772160000000000000e+07, twon24 = 5.96046447753906250000e-08;
    const int32_t jk = 4, jp = 4;
    int32_t jz, jx, jv, carry, n, iq[20], i, j, k, m, q0, ih;
    double z, fw, f[20], fq[20], q[20];

    jx = nx - 1;
    jv = (e0 - 3) / 24;
    if (jv < 0)
        jv = 0;
    q0 = e0 - 24 * (jv + 1);

    /* f[0] to f[jx+jk], where f[jx+jk] is the digit jv+jk */
    j = jv - jx;
    m = jx + jk;
    for (i = 0; i <= m; i++, j++)
        f[i] = j < 0 ? 0.0 : (double)two_over_pi_d[j];
    for (i = 0; i <= jk; i++) {
        for (j = 0, fw = 0.0; j <= jx; j++)
            fw += x[j] * f[jx + i - j];
        q[i] = fw;
    }

    jz = jk;
recompute:
    /* distill q[] into iq[] reversingly */
    for (i = 0, j = jz, z = q[jz]; j > 0; i++, j--) {
        fw = (double)((int32_t)(twon24 * z));
        iq[i] = (int32_t)(z - two24 * fw);
        z = q[j - 1] + fw;
    }

    /* compute n */
    z = scalbn(z, q0); /* actual value of z */
    z -= 8.0 * floor(z * 0.125); /* trim off integer >= 8 */
    n = (int32_t)z;
    z -= (double)n;
    ih = 0;
    if (q0 > 0) { /* need iq[jz-1] to determine n */
        i = (iq[jz - 1] >> (24 - q0));
        n += i;
        iq[jz - 1] -= i << (24 - q0);
        ih = iq[jz - 1] >> (23 - q0);
    } else if (q0 == 0)
        ih = iq[jz - 1] >> 23;
    else if (z >= 0.5)
        ih = 2;

    if (ih > 0) { /* q > 0.5 */
        n += 1;
        carry = 0;
        for (i = 0; i < jz; i++) { /* compute 1-q */
            j = iq[i];
            if (carry == 0) {
                if (j != 0) {
                    carry = 1;
                    iq[i] = 0x1000000 - j;
                }
            } else
                iq[i] = 0xffffff - j;
        }
        if (q0 == 1) /* rare case: chance is 1 in 12 */
            iq[jz - 1] &= 0x7fffff;
        else if (q0 == 2)
            iq[jz - 1] &= 0x3fffff;
        if (ih == 2) {
            z = 1.0 - z;
            if (carry != 0)
                z -= scalbn(1.0, q0);
        }
    }

    /* check if recomputation is needed */
    if (z == 0.0) {
        j = 0;
        for (i = jz - 1; i >= jk; i--)
            j |= iq[i];
        if (j == 0) {
            for (k = 1; iq[jk - k] == 0; k++)
                ; /* k = no. of terms needed */
            for (i = jz + 1; i <= jz + k; i++) { /* add q[jz+1] to q[jz+k] */
                f[jx + i] = (double)two_over_pi_d[jv + i];
                for (j = 0, fw = 0.0; j <= jx; j++)
                    fw += x[j] * f[jx + i - j];
                q[i] = fw;
            }
            jz += k;
            goto recompute;
        }
    }

    /* chop off zero terms */
    if (z == 0.0) {
        jz -= 1;
        q0 -= 24;
        while (iq[jz] == 0) {
            jz--;
            q0 -= 24;
        }
    } else { /* break z into 24-bit if necessary */
        z = scalbn(z, -q0);
        if (z >= two24) {
            fw = (double)((int32_t)(twon24 * z));
            iq[jz] = (int32_t)(z - two24 * fw);
            jz += 1;
            q0 += 24;
            iq[jz] = (int32_t)fw;
        } else
            iq[jz] = (int32_t)z;
    }

    /* convert integer "bit" chunk to floating-point value */
    fw = scalbn(1.0, q0);
    for (i = jz; i >= 0; i--) {
        q[i] = fw * (double)iq[i];
        fw *= twon24;
    }

    /* compute PIo2[0,...,jp]*q[jz,...,0] */
    for (i = jz; i >= 0; i--) {
        for (fw = 0.0, k = 0; k <= jp && k <= jz - i; k++)
            fw += PIo2_d[k] * q[i + k];
        fq[jz - i] = fw;
    }

    /* the pieces, smallest first, and what that sum lost */
    fw = 0.0;
    for (i = jz; i >= 0; i--)
        fw += fq[i];
    y[0] = (ih == 0) ? fw : -fw;
    fw = fq[0] - fw;
    for (i = 1; i <= jz; i++)
        fw += fq[i];
    y[1] = (ih == 0) ? fw : -fw;
    return n & 7;
}

/* __ieee754_rem_pio2, 0x1213c4:
   x less its nearest multiple n of pi / 2, into y[0] + y[1]; returns n. x is finite. */
static int32_t rem_half_pi_d(double x, double *y)
{
    /* pi / 2 in pieces of 33 bits, each with all that is left after it */
    const double p1 = 1.57079632673412561417e+00, p1t = 6.07710050650619224932e-11;
    const double p2 = 6.07710050630396597660e-11, p2t = 2.02226624879595063154e-21;
    const double p3 = 2.02226624871116645580e-21, p3t = 8.47842766036889956997e-32;
    double z, w, t, r, fn, tx[3];
    int32_t hx = (int32_t)hi_word(x), ix = hx & 0x7fffffff, e0, i, j, nx, n;

    if (ix <= 0x3fe921fb) { /* |x| ~<= pi/4 , no need for reduction */
        y[0] = x;
        y[1] = 0;
        return 0;
    }
    if (ix < 0x4002d97c) { /* |x| < 3pi/4, special case with n=+-1 */
        if (hx > 0) {
            z = x - p1;
            if (ix != 0x3ff921fb) { /* 33+53 bit pi is good enough */
                y[0] = z - p1t;
                y[1] = (z - y[0]) - p1t;
            } else { /* near pi/2, use 33+33+53 bit pi */
                z -= p2;
                y[0] = z - p2t;
                y[1] = (z - y[0]) - p2t;
            }
            return 1;
        } else { /* negative x */
            z = x + p1;
            if (ix != 0x3ff921fb) { /* 33+53 bit pi is good enough */
                y[0] = z + p1t;
                y[1] = (z - y[0]) + p1t;
            } else { /* near pi/2, use 33+33+53 bit pi */
                z += p2;
                y[0] = z + p2t;
                y[1] = (z - y[0]) + p2t;
            }
            return -1;
        }
    }
    if (ix <= 0x413921fb) { /* |x| ~<= 2^19*(pi/2), medium size */
        t = fabs(x);
        n = (int32_t)(t * 6.36619772367581382433e-01 + 0.5);
        fn = (double)n;
        r = t - fn * p1;
        w = fn * p1t; /* 1st round good to 85 bit */
        y[0] = r - w;
        if (!(n < 32 && ix != npio2_hw_d[n - 1])) { /* what cancelled? */
            j = ix >> 20;
            i = j - (int32_t)((hi_word(y[0]) >> 20) & 0x7ff);
            if (i > 16) { /* 2nd iteration needed, good to 118 */
                t = r;
                w = fn * p2;
                r = t - w;
                w = fn * p2t - ((t - r) - w);
                y[0] = r - w;
                i = j - (int32_t)((hi_word(y[0]) >> 20) & 0x7ff);
                if (i > 49) { /* 3rd iteration need, 151 bits acc */
                    t = r; /* will cover all possible cases */
                    w = fn * p3;
                    r = t - w;
                    w = fn * p3t - ((t - r) - w);
                    y[0] = r - w;
                }
            }
        }
        y[1] = (r - y[0]) - w;
    } else { /* |x| as three pieces of 24 bits */
        e0 = (ix >> 20) - 1046; /* e0 = ilogb(z)-23; */
        z = from_words((uint32_t)ix - ((uint32_t)e0 << 20), lo_word(x));
        for (i = 0; i < 2; i++) {
            tx[i] = (double)((int32_t)z);
            z = (z - tx[i]) * 1.67772160000000000000e+07;
        }
        tx[2] = z;
        nx = 3;
        while (tx[nx - 1] == 0.0)
            nx--; /* skip zero terms */
        n = rem_half_pi_large_d(tx, y, e0, nx);
    }
    if (hx < 0) {
        y[0] = -y[0];
        y[1] = -y[1];
        return -n;
    }
    return n;
}

/* __kernel_cos, 0x122c18:
   The cosine of x + y, |x| at most pi / 4 and y the little that x lacks. */
static double kernel_cos_d(double x, double y)
{
    int32_t ix = (int32_t)(hi_word(x) & 0x7fffffff);
    double hz, z, r, qx;
    if (ix < 0x3e400000)
        return 1.0;
    z = x * x;
    r = z * (4.16666666666666019037e-02 + z * (-1.38888888888741095749e-03 + z * (2.48015872894767294178e-05
        + z * (-2.75573143513906633035e-07 + z * (2.08757232129817482790e-09 + z * -1.13596475577881948265e-11)))));
    if (ix < 0x3FD33333)
        return 1.0 - (0.5 * z - (z * r - x * y));
    qx = ix > 0x3fe90000 ? 0.28125 : from_words((uint32_t)(ix - 0x00200000), 0);    /* x / 4 */
    hz = 0.5 * z - qx;
    return (1.0 - qx) - (hz - (z * r - x * y));
}

/* __kernel_sin, 0x123c60:
   The sine of x + y; has_y is false where y is 0. */
static double kernel_sin_d(double x, double y, bool has_y)
{
    const double s1 = -1.66666666666666324348e-01;
    double z, r, v;
    if ((hi_word(x) & 0x7fffffff) < 0x3e400000)
        return x;
    z = x * x;
    v = z * x;
    r = 8.33333333332248946124e-03 + z * (-1.98412698298579493134e-04 + z * (2.75573137070700676789e-06
        + z * (-2.50507602534068634195e-08 + z * 1.58969099521155010221e-10)));
    if (!has_y)
        return x + v * (s1 + z * r);
    return x - ((z * (0.5 * y - v * r) - y) - v * s1);
}

/* __kernel_tan, 0x123f34:
   The tangent of x + y, or -1 over it where the angle is an odd number of quarter turns on. From 0.6744 up
   it is that of pi / 4 - x that is worked out. */
static double kernel_tan_d(double x, double y, bool odd)
{
    static const double T[] = {
        3.33333333333334091986e-01, 1.33333333333201242699e-01, 5.39682539762260521377e-02,
        2.18694882948595424599e-02, 8.86323982359930005737e-03, 3.59207910759131235356e-03,
        1.45620945432529025516e-03, 5.88041240820264096874e-04, 2.46463134818469906812e-04,
        7.81794442939557092300e-05, 7.14072491382608190305e-05, -1.85586374855275456654e-05,
        2.59073051863633712884e-05,
    };
    int32_t hx = (int32_t)hi_word(x), ix = hx & 0x7fffffff;
    double z, r, v, w, s, a, t;

    if (ix < 0x3e300000) { /* x < 2**-28 */
        if (!odd)
            return x;
        return x == 0.0 ? 1.0 / fabs(x) : -1.0 / x;
    }
    if (ix >= 0x3FE59428) { /* |x|>=0.6744 */
        if (hx < 0) {
            x = -x;
            y = -y;
        }
        z = 7.85398163397448278999e-01 - x;
        w = 3.06161699786838301793e-17 - y;
        x = z + w;
        y = 0.0;
    }
    z = x * x;
    w = z * z;
    r = T[1] + w * (T[3] + w * (T[5] + w * (T[7] + w * (T[9] + w * T[11]))));
    v = z * (T[2] + w * (T[4] + w * (T[6] + w * (T[8] + w * (T[10] + w * T[12])))));
    s = z * x;
    r = y + z * (s * (r + v) + y);
    r += T[0] * s;
    w = x + r;
    if (ix >= 0x3FE59428) {
        v = odd ? -1.0 : 1.0;
        return (hx < 0 ? -1.0 : 1.0) * (v - 2.0 * (x - (w * w / (w + v) - r)));
    }
    if (!odd)
        return w;
    /* -1.0 / (x + r), accurately */
    z = head_d(w);
    v = r - (z - x); /* z+v = r+x */
    a = -1.0 / w;
    t = head_d(a);
    s = 1.0 + t * z;
    return t + a * (s + t * v);
}

/* cos, 0x11bce8. */
double rr_cos(double x)
{
    uint32_t ix = hi_word(x) & 0x7fffffff;
    double y[2];
    if (ix <= 0x3fe921fb)
        return kernel_cos_d(x, 0.0);
    if (ix >= 0x7ff00000)
        return x - x; /* not a number */
    switch (rem_half_pi_d(x, y) & 3) {
    case 0:  return kernel_cos_d(y[0], y[1]);
    case 1:  return -kernel_sin_d(y[0], y[1], true);
    case 2:  return -kernel_cos_d(y[0], y[1]);
    default: return kernel_sin_d(y[0], y[1], true);
    }
}

/* sin, 0x11c018. */
double rr_sin(double x)
{
    uint32_t ix = hi_word(x) & 0x7fffffff;
    double y[2];
    if (ix <= 0x3fe921fb)
        return kernel_sin_d(x, 0.0, false);
    if (ix >= 0x7ff00000)
        return x - x; /* not a number */
    switch (rem_half_pi_d(x, y) & 3) {
    case 0:  return kernel_sin_d(y[0], y[1], true);
    case 1:  return kernel_cos_d(y[0], y[1]);
    case 2:  return -kernel_sin_d(y[0], y[1], true);
    default: return -kernel_cos_d(y[0], y[1]);
    }
}

/* tan, 0x11c12c. */
double rr_tan(double x)
{
    uint32_t ix = hi_word(x) & 0x7fffffff;
    double y[2];
    int32_t n;
    if (ix <= 0x3fe921fb)
        return kernel_tan_d(x, 0.0, false);
    if (ix >= 0x7ff00000)
        return x - x; /* not a number */
    n = rem_half_pi_d(x, y);
    return kernel_tan_d(y[0], y[1], (n & 1) != 0);
}

static const double pio2_hi = 1.57079632679489655800e+00, pio2_lo = 6.12323399573676603587e-17;

/* asin(x) = x + x R(x^2), |x| under 0.5: this is R. */
static double arc_ratio(double z)
{
    double p = z * (1.66666666666666657415e-01 + z * (-3.25565818622400915405e-01 + z * (2.01212532134862925881e-01
        + z * (-4.00555345006794114027e-02 + z * (7.91534994289814532176e-04 + z * 3.47933107596021167570e-05)))));
    double q = 1.0 + z * (-2.40339491173441421878e+00 + z * (2.02094576023350569471e+00
        + z * (-6.88283971605453293030e-01 + z * 7.70381505559019352791e-02)));
    return p / q;
}

/* acos, 0x11c448, and __ieee754_acos, 0x11dbe4:
   From 0.5 up by way of the sine of half the angle. Beyond 1 the answer is 0. */
double rr_acos(double x)
{
    const double pi = 3.14159265358979311600e+00;
    int32_t hx = (int32_t)hi_word(x), ix = hx & 0x7fffffff;
    double z, w, s, c, df;

    if (x != x)
        return x + x;
    if (ix >= 0x3ff00000) /* |x| >= 1 */
        return x == -1.0 ? pi + 2.0 * pio2_lo : 0.0;
    if (ix < 0x3fe00000) { /* |x| < 0.5 */
        if (ix <= 0x3c600000)
            return pio2_hi + pio2_lo;
        return pio2_hi - (x - (pio2_lo - x * arc_ratio(x * x)));
    }
    if (hx < 0) { /* x < -0.5 */
        z = (1.0 + x) * 0.5;
        s = sqrt(z);
        w = arc_ratio(z) * s - pio2_lo;
        return pi - 2.0 * (s + w);
    }
    z = (1.0 - x) * 0.5;
    s = sqrt(z);
    df = head_d(s);
    c = (z - df * df) / (s + df);
    w = arc_ratio(z) * s + c;
    return 2.0 * (df + w);
}

/* asin, 0x11c590, and __ieee754_asin, 0x11e538:
   The same way. Beyond 1 the answer is 0. */
double rr_asin(double x)
{
    const double pio4_hi = 7.85398163397448278999e-01;
    int32_t hx = (int32_t)hi_word(x), ix = hx & 0x7fffffff;
    double t, w, p, q, c, r, s;

    if (x != x)
        return x + x;
    if (ix >= 0x3ff00000) /* |x| >= 1 */
        return fabs(x) == 1.0 ? x * pio2_hi + x * pio2_lo : 0.0;
    if (ix < 0x3fe00000) { /* |x| < 0.5 */
        if (ix < 0x3e400000)
            return x;
        return x + x * arc_ratio(x * x);
    }
    t = (1.0 - fabs(x)) * 0.5;
    r = arc_ratio(t);
    s = sqrt(t);
    if (ix >= 0x3FEF3333) { /* |x| > 0.975 */
        t = pio2_hi - (2.0 * (s + s * r) - pio2_lo);
    } else {
        w = head_d(s);
        c = (t - w * w) / (s + w);
        p = 2.0 * s * r - (pio2_lo - 2.0 * c);
        q = pio4_hi - 2.0 * w;
        t = pio4_hi - (p - q);
    }
    return hx > 0 ? t : -t;
}

/* atan, 0x11b514:
   As rr_atanf. */
double rr_atan(double x)
{
    static const double hi[] = {
        4.63647609000806093515e-01, 7.85398163397448278999e-01, 9.82793723247329054082e-01, 1.57079632679489655800e+00,
    };
    static const double lo[] = {
        2.26987774529616870924e-17, 3.06161699786838301793e-17, 1.39033110312309984516e-17, 6.12323399573676603587e-17,
    };
    static const double a[] = {
        3.33333333333329318027e-01, -1.99999999998764832476e-01, 1.42857142725034663711e-01, -1.11111104054623557880e-01,
        9.09088713343650656196e-02, -7.69187620504482999495e-02, 6.66107313738753120669e-02, -5.83357013379057348645e-02,
        4.97687799461593236017e-02, -3.65315727442169155270e-02, 1.62858201153657823623e-02,
    };
    int32_t hx = (int32_t)hi_word(x), ix = hx & 0x7fffffff, id;
    double w, s1, s2, z;

    if (x != x)
        return x + x;
    if (ix >= 0x44100000) /* |x| >= 2^66 */
        return hx > 0 ? hi[3] + lo[3] : -hi[3] - lo[3];
    if (ix < 0x3fdc0000) { /* |x| < 0.4375 */
        if (ix < 0x3e200000)
            return x;
        id = -1;
    } else {
        x = fabs(x);
        if (ix < 0x3fe60000) { /* < 11/16 */
            id = 0;
            x = (2.0 * x - 1.0) / (2.0 + x);
        } else if (ix < 0x3ff30000) { /* < 19/16 */
            id = 1;
            x = (x - 1.0) / (x + 1.0);
        } else if (ix < 0x40038000) { /* < 2.4375 */
            id = 2;
            x = (x - 1.5) / (1.0 + 1.5 * x);
        } else {
            id = 3;
            x = -1.0 / x;
        }
    }
    z = x * x;
    w = z * z;
    s1 = z * (a[0] + w * (a[2] + w * (a[4] + w * (a[6] + w * (a[8] + w * a[10])))));
    s2 = w * (a[1] + w * (a[3] + w * (a[5] + w * (a[7] + w * a[9]))));
    if (id < 0)
        return x - x * (s1 + s2);
    z = hi[id] - ((x * (s1 + s2) - lo[id]) - x);
    return hx < 0 ? -z : z;
}

/* atan2, 0x11c6d8, and __ieee754_atan2, 0x11ed4c:
   As rr_atan2f. */
double rr_atan2(double y, double x)
{
    const double pi_4 = 7.8539816339744827900E-01, pi_2 = 1.5707963267948965580E+00;
    const double pi = 3.1415926535897931160E+00, pi_lo = 1.2246467991473531772E-16;
    int32_t hx = (int32_t)hi_word(x), hy = (int32_t)hi_word(y);
    int32_t ix = hx & 0x7fffffff, iy = hy & 0x7fffffff, k;
    double z;

    if (x != x || y != y)
        return x + y;
    if (x == 1.0)
        return rr_atan(y);
    if (y == 0.0) {
        if (x == 0.0)
            return 0.0;
        return hx >= 0 ? y : hy < 0 ? -pi : pi;
    }
    if (x == 0.0)
        return hy < 0 ? -pi_2 : pi_2;
    if (ix == 0x7ff00000) {
        if (iy == 0x7ff00000)
            z = hx < 0 ? 3.0 * pi_4 : pi_4;
        else
            z = hx < 0 ? pi : 0.0;
        return hy < 0 ? -z : z;
    }
    if (iy == 0x7ff00000)
        return hy < 0 ? -pi_2 : pi_2;

    k = (iy - ix) >> 20;
    if (k > 60)
        z = pi_2 + 0.5 * pi_lo; /* |y / x| > 2^60 */
    else if (hx < 0 && k < -60)
        z = 0.0; /* |y / x| < 2^-60 */
    else
        z = rr_atan(fabs(y / x));
    if (hx >= 0)
        return hy < 0 ? -z : z;
    return hy < 0 ? (z - pi_lo) - pi : pi - (z - pi_lo);
}

/* z - z^2 (1/6 - z^2/360 ...), the polynomial that both exp and pow make e^z from. */
static double exp_series(double z)
{
    double t = z * z;
    return z - t * (1.66666666666666019037e-01 + t * (-2.77777777770155933842e-03 + t * (6.61375632143793436117e-05
        + t * (-1.65339022054652515390e-06 + t * 4.13813679705723846039e-08))));
}

/* exp, 0x11c848, and __ieee754_exp, 0x11f0e0:
   x is k ln 2 and a rest of at most half of ln 2; e to the rest comes from exp_series, and k goes into the
   exponent. */
double rr_exp(double x)
{
    const double ln2_hi = 6.93147180369123816490e-01, ln2_lo = 1.90821492927058770002e-10;
    uint32_t hx = hi_word(x) & 0x7fffffff;
    double y, hi = 0.0, lo = 0.0, c, t;
    int32_t k = 0;

    if (x != x)
        return x + x;
    if (x > 7.09782712893383973096e+02)
        return HUGE_VAL;
    if (x < -7.45133219101941108420e+02)
        return 0.0;
    if (hx > 0x3fd62e42) { /* |x| > 0.5 ln2 */
        if (hx < 0x3FF0A2B2) { /* and |x| < 1.5 ln2 */
            k = x < 0.0 ? -1 : 1;
            hi = x < 0.0 ? x + ln2_hi : x - ln2_hi;
            lo = x < 0.0 ? -ln2_lo : ln2_lo;
        } else {
            k = (int32_t)(1.44269504088896338700e+00 * x + (x < 0.0 ? -0.5 : 0.5));
            t = k;
            hi = x - t * ln2_hi; /* t*ln2_hi is exact here */
            lo = t * ln2_lo;
        }
        x = hi - lo;
    } else if (hx < 0x3e300000) /* |x| < 2^-28 */
        return 1.0 + x;

    c = exp_series(x);
    if (k == 0)
        return 1.0 - ((x * c) / (c - 2.0) - x);
    y = 1.0 - ((lo - (x * c) / (2.0 - c)) - hi);
    if (k >= -1021)
        return with_hi(y, hi_word(y) + ((uint32_t)k << 20));
    return with_hi(y, hi_word(y) + ((uint32_t)(k + 1000) << 20)) * 9.33263618503218878990e-302; /* 2^-1000 */
}

/* log, 0x11cba8, and __ieee754_log, 0x11fa10:
   x is 2^k (1 + f), 1 + f between sqrt(2) / 2 and sqrt(2). That of 0 and of anything below is minus
   infinity. */
double rr_log(double x)
{
    const double ln2_hi = 6.93147180369123816490e-01, ln2_lo = 1.90821492927058770002e-10;
    double hfsq, f, s, z, R, w, t1, t2, dk;
    int32_t k = 0, hx, i, j;

    if (x != x)
        return x + x;
    if (x <= 0.0)
        return -HUGE_VAL;
    hx = (int32_t)hi_word(x);
    if (hx < 0x00100000) { /* x < 2**-1022  */
        k -= 54;
        x *= 1.80143985094819840000e+16; /* subnormal number, scale up x */
        hx = (int32_t)hi_word(x);
    }
    if (hx >= 0x7ff00000)
        return x + x;
    k += (hx >> 20) - 1023;
    hx &= 0x000fffff;
    i = (hx + 0x95f64) & 0x100000;
    x = with_hi(x, (uint32_t)(hx | (i ^ 0x3ff00000))); /* normalize x or x/2 */
    k += (i >> 20);
    dk = (double)k;
    f = x - 1.0;
    if ((0x000fffff & (2 + hx)) < 3) { /* |f| < 2**-20 */
        if (f == 0.0)
            return k == 0 ? 0.0 : dk * ln2_hi + dk * ln2_lo;
        R = f * f * (0.5 - 0.33333333333333333 * f);
        return k == 0 ? f - R : dk * ln2_hi - ((R - dk * ln2_lo) - f);
    }
    s = f / (2.0 + f);
    z = s * s;
    i = hx - 0x6147a;
    w = z * z;
    j = 0x6b851 - hx;
    t1 = w * (3.999999999940941908e-01 + w * (2.222219843214978396e-01 + w * 1.531383769920937332e-01));
    t2 = z * (6.666666666666735130e-01 + w * (2.857142874366239149e-01 + w * (1.818357216161805012e-01
        + w * 1.479819860511658591e-01)));
    i |= j;
    R = t2 + t1;
    if (i > 0) {
        hfsq = 0.5 * f * f;
        if (k == 0)
            return f - (hfsq - s * (hfsq + R));
        return dk * ln2_hi - ((hfsq - (s * (hfsq + R) + dk * ln2_lo)) - f);
    }
    if (k == 0)
        return f - s * (f - R);
    return dk * ln2_hi - ((s * (f - R) - dk * ln2_lo) - f);
}

/* __ieee754_pow, 0x120150:
   As power_f. */
static double power_d(double x, double y)
{
    static const double bp[] = { 1.0, 1.5 }, dp_h[] = { 0.0, 5.84962487220764160156e-01 };
    static const double dp_l[] = { 0.0, 1.35003920212974897128e-08 };
    const double cp = 9.61796693925975554329e-01, cp_h = 9.61796700954437255859e-01, cp_l = -7.02846165095275826516e-09;
    const double ivln2 = 1.44269504088896338700e+00, ivln2_h = 1.44269502162933349609e+00,
                 ivln2_l = 1.92596299112661746887e-08;
    const double lg2 = 6.93147180559945286227e-01, lg2_h = 6.93147182464599609375e-01,
                 lg2_l = -1.90465429995776804525e-09;
    const double ovt = 8.0085662595372944372e-0017;
    double z, ax, z_h, z_l, p_h, p_l, y1, t1, t2, r, s, t, u, v, w;
    int32_t hx = (int32_t)hi_word(x), hy = (int32_t)hi_word(y);
    int32_t ix = hx & 0x7fffffff, iy = hy & 0x7fffffff, i, j, k, n, yisint;
    uint32_t lx = lo_word(x), ly = lo_word(y), low, whole;

    if (y == 0.0)
        return 1.0;
    if (x != x || y != y)
        return x + y; /* not a number */

    /* for a negative x: is y a whole number, odd (1) or even (2)? */
    yisint = 0;
    if (hx < 0) {
        if (iy >= 0x43400000)
            yisint = 2;
        else if (iy >= 0x3ff00000) {
            k = (iy >> 20) - 0x3ff;
            if (k > 20) {
                whole = ly >> (52 - k);
                if ((whole << (52 - k)) == ly)
                    yisint = 2 - (int32_t)(whole & 1);
            } else if (ly == 0) {
                j = iy >> (20 - k);
                if ((j << (20 - k)) == iy)
                    yisint = 2 - (j & 1);
            }
        }
    }

    if (ly == 0) {
        if (iy == 0x7ff00000) {
            if (ix == 0x3ff00000 && lx == 0)
                return y - y;
            if (ix >= 0x3ff00000)
                return hy >= 0 ? y : 0.0;
            return hy < 0 ? -y : 0.0;
        }
        if (iy == 0x3ff00000)
            return hy < 0 ? 1.0 / x : x;
        if (hy == 0x40000000)
            return x * x;
        if (hy == 0x3fe00000 && hx >= 0)
            return sqrt(x);
    }

    ax = fabs(x);
    if (lx == 0 && (ix == 0x7ff00000 || ix == 0 || ix == 0x3ff00000)) { /* infinite, 0 or 1 */
        z = ax;
        if (hy < 0)
            z = 1.0 / z;
        if (hx < 0) {
            if (((ix - 0x3ff00000) | yisint) == 0)
                z = (z - z) / (z - z); /* -1 to a broken power */
            else if (yisint == 1)
                z = -z;
        }
        return z;
    }
    if (hx < 0 && yisint == 0)
        return (x - x) / (x - x);
    s = hx < 0 && yisint == 1 ? -1.0 : 1.0;

    if (iy > 0x41e00000) { /* |y| > 2^31 */
        if (iy > 0x43f00000) { /* > 2^64 */
            if (ix <= 0x3fefffff)
                return hy < 0 ? HUGE_VAL : 0.0;
            return hy > 0 ? HUGE_VAL : 0.0;
        }
        if (ix < 0x3fefffff)
            return hy < 0 ? s * HUGE_VAL : 0.0;
        if (ix > 0x3ff00000)
            return hy > 0 ? s * HUGE_VAL : 0.0;
        /* x is all but 1: log(x) from x - x^2/2 + x^3/3 - x^4/4 */
        t = ax - 1.0;
        w = (t * t) * (0.5 - t * (0.3333333333333333333333 - t * 0.25));
        u = ivln2_h * t;
        v = t * ivln2_l - w * ivln2;
        t1 = head_d(u + v);
        t2 = v - (t1 - u);
    } else {
        double ss, s2, s_h, s_l, t_h, t_l;
        n = 0;
        if (ix < 0x00100000) {
            ax *= 9007199254740992.0;
            n -= 53;
            ix = (int32_t)hi_word(ax);
        }
        n += (ix >> 20) - 0x3ff;
        j = ix & 0x000fffff;
        ix = j | 0x3ff00000;
        if (j <= 0x3988E)
            k = 0; /* |x| < sqrt(3/2) */
        else if (j < 0xBB67A)
            k = 1; /* |x| < sqrt(3) */
        else {
            k = 0;
            n += 1;
            ix -= 0x00100000;
        }
        ax = with_hi(ax, (uint32_t)ix);

        /* log(ax) = log(bp) + 2 s + 2/3 s^3 + ..., s = (ax - bp) / (ax + bp) */
        u = ax - bp[k];
        v = 1.0 / (ax + bp[k]);
        ss = u * v;
        s_h = head_d(ss);
        t_h = from_words((((uint32_t)ix >> 1) | 0x20000000) + 0x00080000 + ((uint32_t)k << 18), 0);
        t_l = ax - (t_h - bp[k]);
        s_l = v * ((u - s_h * t_h) - s_h * t_l);
        s2 = ss * ss;
        r = s2 * s2 * (5.99999999999994648725e-01 + s2 * (4.28571428578550184252e-01 + s2 * (3.33333329818377432918e-01
            + s2 * (2.72728123808534006489e-01 + s2 * (2.30660745775561754067e-01 + s2 * 2.06975017800338417784e-01)))));
        r += s_l * (s_h + ss);
        s2 = s_h * s_h;
        t_h = head_d(3.0 + s2 + r);
        t_l = r - ((t_h - 3.0) - s2);
        u = s_h * t_h;
        v = s_l * t_h + t_l * ss;
        p_h = head_d(u + v);
        p_l = v - (p_h - u);
        z_h = cp_h * p_h;
        z_l = cp_l * p_h + p_l * cp + dp_l[k];
        t = (double)n;
        t1 = head_d(((z_h + z_l) + dp_h[k]) + t);
        t2 = z_l - (((t1 - t) - dp_h[k]) - z_h);
    }

    /* y in two pieces too: the power of 2 is p_h + p_l */
    y1 = head_d(y);
    p_l = (y - y1) * t1 + y * t2;
    p_h = y1 * t1;
    z = p_l + p_h;
    j = (int32_t)hi_word(z);
    low = lo_word(z);
    if (j >= 0x40900000) { /* 1024 or more */
        if (j != 0x40900000 || low != 0 || p_l + ovt > z - p_h)
            return s * HUGE_VAL;
    } else if ((j & 0x7fffffff) >= 0x4090cc00) { /* -1075 or less */
        if (j != (int32_t)0xc090cc00 || low != 0 || p_l <= z - p_h)
            return 0.0;
    }

    i = j & 0x7fffffff;
    k = (i >> 20) - 0x3ff;
    n = 0;
    if (i > 0x3fe00000) { /* the whole part, rounded */
        n = j + (0x00100000 >> (k + 1));
        k = ((n & 0x7fffffff) >> 20) - 0x3ff;
        t = from_words((uint32_t)(n & ~(0x000fffff >> k)), 0);
        n = ((n & 0x000fffff) | 0x00100000) >> (20 - k);
        if (j < 0)
            n = -n;
        p_h -= t;
    }
    t = head_d(p_l + p_h);
    u = t * lg2_h;
    v = (p_l - (t - p_h)) * lg2 + t * lg2_l;
    z = u + v;
    w = v - (z - u);
    t1 = exp_series(z);
    r = (z * t1) / (t1 - 2.0) - (w + z * w);
    z = 1.0 - (r - z);
    j = (int32_t)hi_word(z) + n * 0x00100000;
    if ((j >> 20) <= 0)
        z = scalbn(z, n); /* below the normal numbers */
    else
        z = with_hi(z, (uint32_t)j);
    return s * z;
}

/* pow, 0x11cd44:
   As rr_powf. */
double rr_pow(double x, double y)
{
    double z;
    if (x != x || y != y)
        return x + y;
    if (x == 0.0 && y == 0.0)
        return 1.0;
    if (x == 0.0 && y < 0.0 && isfinite(y))
        return -HUGE_VAL;
    z = power_d(x, y);
    return z == 0.0 && x != 0.0 && isfinite(x) && isfinite(y) ? 0.0 : z;
}

/* A double's fraction with its leading 1, and the exponent of that 1; a number below the normal ones is
   brought up to the same shape. x is above 0. */
static uint64_t fraction_of(double x, int32_t *e)
{
    uint64_t m = bits_of(x) & 0xfffffffffffff;
    *e = (int32_t)(hi_word(x) >> 20) - 1023;
    if (*e != -1023)
        return m | 1ull << 52;
    for (*e = -1022; !(m >> 52); m <<= 1)
        *e -= 1;
    return m;
}

/* fmod, 0x11ca1c, and __ieee754_fmod, 0x11f640:
   What is left of x after whole multiples of y, with the sign of x: a long division bit by bit, exact. */
double rr_fmod(double x, double y)
{
    double ax = fabs(x), ay = fabs(y);
    uint64_t mx, my;
    int32_t ex, ey;

    if (x != x || y != y || !isfinite(x) || ay == 0.0)
        return (x * y) / (x * y); /* not a number */
    if (ax < ay)
        return x;
    if (ax == ay)
        return x < 0.0 ? -0.0 : 0.0;
    mx = fraction_of(ax, &ex);
    my = fraction_of(ay, &ey);
    for (; ex > ey; ex--) {
        if (mx >= my)
            mx -= my;
        mx <<= 1;
    }
    if (mx >= my)
        mx -= my;
    if (mx == 0)
        return x < 0.0 ? -0.0 : 0.0;
    ax = scalbn((double)mx, ey - 52);
    return x < 0.0 ? -ax : ax;
}
