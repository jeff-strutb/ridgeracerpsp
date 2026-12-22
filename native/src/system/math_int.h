/* math_int.h: what the files of the math library share. The original has every matrix function twice, for
 * rows of three floats (Mat33, Mat43) and rows of four (Mat34, Mat43p, Mat44); here the arithmetic is
 * written once, with s the length of a row in memory.
 *
 * The statements keep the original's order, results written one by one, so that a call whose result is
 * also one of its arguments gives what it gave there.
 */
#ifndef MATH_INT_H
#define MATH_INT_H

#include "rr/rr_math.h"

/* The entry i of a table of n; an index from outside (it comes from a NaN or an angle out of range)
   takes the last entry instead of reading past the table. */
static inline int table_index(int32_t i, int n) { return i < 0 || i >= n ? n - 1 : i; }

/* ((c0 * t + c1) * t + c2) * t + c3 */
static inline float cubic(const float *c, float t) { return ((c[0] * t + c[1]) * t + c[2]) * t + c[3]; }
static inline float quintic(const float *c, float t)
{
    return ((((c[0] * t + c[1]) * t + c[2]) * t + c[3]) * t + c[4]) * t + c[5];
}

/* pi and pi / 2 in two parts, the second to be taken away last: more exact than one float. */
#define PI_HI           3.14160156f
#define PI_LO           8.90890988e-06f
#define HALF_PI_HI      1.57080078f
#define HALF_PI_LO      4.45445494e-06f
#define TWO_PI_HI       6.28320312f
#define TWO_PI_LO       1.78178198e-05f

/* An angle brought into (-pi, pi] by whole turns. */
static inline void wrap_angle(Angle *p)
{
    if (p->a > RR_PI) {
        do
            p->a = p->a - TWO_PI_HI + TWO_PI_LO;
        while (p->a > RR_PI);
    } else {
        while (p->a <= -RR_PI)
            p->a = p->a + TWO_PI_HI - TWO_PI_LO;
    }
}

/* The polynomials for the sine of a in [0, pi / 2] and the cosine. */
static inline float sin_poly(float a)
{
    float z = a * a;
    return ((((z * -2.50521079e-08f + 2.75573188e-06f) * z + -0.000198412701f) * z + 0.00833333377f) * z
            + -0.166666672f) * z * a + a;
}
static inline float cos_poly(float a)
{
    float z = a * a;
    return (((((z * 2.08767559e-09f + -2.755732e-07f) * z + 2.48015876e-05f) * z + -0.00138888892f) * z
             + 0.0416666679f) * z + -0.5f) * z + 1.0f;
}
/* The part both rational tangents share, of the angle less its nearest multiple of pi / 2. */
static inline float tan_ratio(float r)
{
    float z = r * r;
    return (315.0f - z * 14.0f) * z / ((z - 105.0f) * z + 945.0f);
}

/* The angle of (x, y) by octant; unit is an arc tangent for [0, 1]. */
static inline float atan2_octant(float (*unit)(float), float y, float x)
{
    if (y >= 0.0f) {
        if (x >= 0.0f) {
            if (y <= x)
                return unit(y / x);
            return -HALF_PI_LO - unit(x / y) + HALF_PI_HI;
        }
        x = -x;
        if (y <= x)
            return -PI_LO - unit(y / x) + PI_HI;
        return unit(x / y) - HALF_PI_LO + HALF_PI_HI;
    }
    y = -y;
    if (x >= 0.0f) {
        if (y <= x)
            return -unit(y / x);
        return unit(x / y) + HALF_PI_LO - HALF_PI_HI;
    }
    x = -x;
    if (y <= x)
        return unit(y / x) + PI_LO - PI_HI;
    return HALF_PI_LO - unit(x / y) - HALF_PI_HI;
}

/* The arc tangent of any x from one for [0, 1]. */
static inline float atan_any(float (*unit)(float), float x)
{
    float a = x < 0.0f ? -x : x;
    float r = a <= 1.0f ? unit(a) : -HALF_PI_LO - unit(1.0f / a) + HALF_PI_HI;
    return x < 0.0f ? -r : r;
}

/* Rows by rows, three columns: the fourth column of a padded matrix stays as it is. */
static inline void mat_copy(float *d, int ds, const float *a, int s, int rows)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < rows; i++)
            d[i * ds + j] = a[i * s + j];
}

static inline void mat_diagonal(float *m, int s, int rows, float v)
{
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < 3; j++)
            m[i * s + j] = i == j ? v : 0.0f;
}

static inline void mat3_set_rows(float *m, int s, const float *r0, const float *r1, const float *r2)
{
    m[0] = r0[0];
    m[1] = r0[1];
    m[2] = r0[2];
    m[s] = r1[0];
    m[s + 1] = r1[1];
    m[s + 2] = r1[2];
    m[2 * s] = r2[0];
    m[2 * s + 1] = r2[1];
    m[2 * s + 2] = r2[2];
}

static inline void mat3_transpose(float *m, int s)
{
    float t;
    t = m[s];
    m[s] = m[1];
    m[1] = t;
    t = m[2 * s];
    m[2 * s] = m[2];
    m[2] = t;
    t = m[2 * s + 1];
    m[2 * s + 1] = m[s + 2];
    m[s + 2] = t;
}

static inline float mat3_determinant(const float *m, int s)
{
    const float *x = m, *y = m + s, *z = m + 2 * s;
    return x[0] * y[1] * z[2] - x[0] * y[2] * z[1] + y[0] * z[1] * x[2]
         - y[0] * x[1] * z[2] + z[0] * y[2] * x[1] - z[0] * y[1] * x[2];
}

/* The inverse of a: its adjugate over the determinant. d must be another matrix than a. */
static inline void mat3_inverse(float *d, const float *a, int s)
{
    const float *x = a, *y = a + s, *z = a + 2 * s;
    float inv = 1.0f / mat3_determinant(a, s);
    d[0] = (y[1] * z[2] - y[2] * z[1]) * inv;
    d[s] = (y[2] * z[0] - y[0] * z[2]) * inv;
    d[2 * s] = (y[0] * z[1] - y[1] * z[0]) * inv;
    d[1] = (z[1] * x[2] - z[2] * x[1]) * inv;
    d[s + 1] = (z[2] * x[0] - z[0] * x[2]) * inv;
    d[2 * s + 1] = (z[0] * x[1] - z[1] * x[0]) * inv;
    d[2] = (x[1] * y[2] - x[2] * y[1]) * inv;
    d[s + 2] = (x[2] * y[0] - x[0] * y[2]) * inv;
    d[2 * s + 2] = (x[0] * y[1] - x[1] * y[0]) * inv;
}

/* Turns every row's (i, j) pair of elements by the angle. */
static inline void mat_rotate_plane(float *m, int s, int rows, Angle a, int i, int j)
{
    float sn = SinPolyHalfTurn(a.a);
    float cs = CosPolyHalfTurn(a.a);
    for (int r = 0; r < rows; r++) {
        float x = m[r * s + i], y = m[r * s + j];
        m[r * s + i] = x * cs - y * sn;
        m[r * s + j] = x * sn + y * cs;
    }
}

/* Each row dot a. */
static inline void mat3_rows_dot(float *v, const float *m, int s, const float *a)
{
    v[0] = m[0] * a[0] + m[1] * a[1] + m[2] * a[2];
    v[1] = m[s] * a[0] + m[s + 1] * a[1] + m[s + 2] * a[2];
    v[2] = m[2 * s] * a[0] + m[2 * s + 1] * a[1] + m[2 * s + 2] * a[2];
}

/* Each column dot a: a as a row vector through the matrix. */
static inline void mat3_cols_dot(float *v, const float *m, int s, const float *a)
{
    v[0] = m[0] * a[0] + m[s] * a[1] + m[2 * s] * a[2];
    v[1] = m[1] * a[0] + m[s + 1] * a[1] + m[2 * s + 1] * a[2];
    v[2] = m[2] * a[0] + m[s + 2] * a[1] + m[2 * s + 2] * a[2];
}

/* The same with the fourth row added: a point. */
static inline void mat_point(float *v, const float *m, int s, const float *a)
{
    v[0] = m[0] * a[0] + m[s] * a[1] + m[2 * s] * a[2] + m[3 * s];
    v[1] = m[1] * a[0] + m[s + 1] * a[1] + m[2 * s + 1] * a[2] + m[3 * s + 1];
    v[2] = m[2] * a[0] + m[s + 2] * a[1] + m[2 * s + 2] * a[2] + m[3 * s + 2];
}

/* d[k][i] = the dot product of a's row or column i with b's row or column k. ai is the step from one i to
   the next in a, as the step along the vector; bk and bs the same in b. Column i of d is finished, all
   its rows, before the next: d may be a where both have rows of the same length and i runs over a's
   columns, as far as that goes in the original. */
static inline void mat_mul(float *d, int ds, int rows, const float *a, int ai, int as,
                           const float *b, int bk, int bs)
{
    for (int i = 0; i < 3; i++)
        for (int k = 0; k < rows; k++)
            d[k * ds + i] = a[i * ai] * b[k * bk] + a[i * ai + as] * b[k * bk + bs]
                          + a[i * ai + 2 * as] * b[k * bk + 2 * bs];
}
/* a's columns with b's rows, a's fourth row added to the fourth row of the result: b, then a. */
static inline void mat_mul_affine(float *d, int ds, const float *a, int as, const float *b, int bk)
{
    for (int i = 0; i < 3; i++)
        for (int k = 0; k < 4; k++) {
            float v = a[i] * b[k * bk] + a[i + as] * b[k * bk + 1] + a[i + 2 * as] * b[k * bk + 2];
            d[k * ds + i] = k == 3 ? v + a[i + 3 * as] : v;
        }
}

/* The three-component operations on Vec4 leave the result's w alone; the point ones set it to 1. */
static inline Vec4 *put3(Vec4 *d, Vec3 v)
{
    d->x = v.x;
    d->y = v.y;
    d->z = v.z;
    return d;
}
static inline Vec4 *put4(Vec4 *d, Vec4 v)
{
    *d = v;
    return d;
}
static inline Vec4 *put_point(Vec4 *d, Vec3 v) { return put4(d, v4_from3(v, 1.0f)); }

/* Scales three floats to unit length on the scalar unit: 1 / sqrt, then the products. */
static inline void normalize3(float *v)
{
    float inv = 1.0f / sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    v[0] = v[0] * inv;
    v[1] = v[1] * inv;
    v[2] = v[2] * inv;
}

static inline void cross3(float *v, const float *a, const float *b)
{
    v[0] = a[1] * b[2] - a[2] * b[1];
    v[1] = a[2] * b[0] - a[0] * b[2];
    v[2] = a[0] * b[1] - a[1] * b[0];
}

/* Takes from b what lies along the unit vector a (d is their dot product), then normalises it. */
static inline void perpendicular3(float *b, const float *a, float d)
{
    float p[3] = { d * a[0], d * a[1], d * a[2] };
    b[0] = b[0] - p[0];
    b[1] = b[1] - p[1];
    b[2] = b[2] - p[2];
    normalize3(b);
}

/* The rows of a view that looks against f: the third is f made a unit vector, the second up made
   perpendicular to it, the first their cross product. */
static inline void look_rows(float *m, int s, float f[3], float up[3])
{
    float side[3];
    normalize3(f);
    perpendicular3(up, f, up[0] * f[0] + up[1] * f[1] + up[2] * f[2]);
    cross3(side, up, f);
    mat3_set_rows(m, s, side, up, f);
}
/* The same with the world's up, (0, 1, 0), whose dot product with f is just f's y. */
static inline void look_rows_y(float *m, int s, float f[3])
{
    float side[3], up[3] = { 0.0f, 1.0f, 0.0f };
    normalize3(f);
    perpendicular3(up, f, f[1]);
    cross3(side, up, f);
    mat3_set_rows(m, s, side, up, f);
}

#endif
