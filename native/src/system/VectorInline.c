/* VectorInline.c: the second vector library, which the car, the cameras and the effects use. Names with Fp ran
 * on the scalar unit, the others on the vector unit. As in Vector.c the result may be any of the arguments,
 * and a three-component operation leaves its w alone unless a comment says otherwise. Divisions go by the
 * reciprocal, except the Fp ones. A rotation is three rows of four floats.
 */
#include <stdlib.h>

#include "math_int.h"

/* OrthonormalizeRows: the row kept, the one made perpendicular to it, and the one replaced by their cross
   product. */
static const int8_t s_rowOrders[6][3] = {
    { 0, 1, 2 }, { 0, 2, 1 }, { 1, 2, 0 }, { 1, 0, 2 }, { 2, 0, 1 }, { 2, 1, 0 },
};

/* The first three rows of m; the fourth, which a three-component product does not read, is left out. */
static Mat44 rows3(const Vec4 *m)
{
    Mat44 r = mat44_identity();
    for (int i = 0; i < 3; i++)
        r.r[i] = m[i];
    return r;
}

/* @from 0x0a5d48
   Element (column i, row j); the next three likewise. */
float *MatElementPtr(Mat44 *m, int i, int j) { return &m->m[j][i]; }
/* @from 0x0a5d5c */
float *MatElementPtr2(Mat44 *m, int i, int j) { return &m->m[j][i]; }
/* @from 0x0a5d70 */
float MatElement(const Mat44 *m, int i, int j) { return m->m[j][i]; }
/* @from 0x0a5d88 */
float *MatElementPtr3(Mat44 *m, int i, int j) { return &m->m[j][i]; }

/* @from 0x0a5d9c */
Vec4 *Vec3NegateSelf(Vec4 *d) { return put3(d, v3_neg(*v4_cxyz(d))); }

/* @from 0x0a5dc8 */
Vec4 *Vec3AddSelf(Vec4 *d, const Vec4 *b) { return put3(d, v3_add(*v4_cxyz(d), *v4_cxyz(b))); }

/* @from 0x0a5de4 */
Vec4 *Vec3SubSelf(Vec4 *d, const Vec4 *b) { return put3(d, v3_sub(*v4_cxyz(d), *v4_cxyz(b))); }

/* @from 0x0a5e00 */
Vec4 *Vec3MulSelf(Vec4 *d, const Vec4 *b) { return put3(d, v3_mul(*v4_cxyz(d), *v4_cxyz(b))); }

/* @from 0x0a5e1c */
Vec4 *Vec3ScaleSelf(Vec4 *d, float s) { return put3(d, v3_scale(*v4_cxyz(d), s)); }

/* @from 0x0a5e40 */
Vec4 *Vec3DivSelf(Vec4 *d, float s) { return put3(d, v3_scale(*v4_cxyz(d), rr_rcp(s))); }

/* @from 0x0a5e6c */
Vec4 *Vec3AddInl(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put3(d, v3_add(*v4_cxyz(a), *v4_cxyz(b))); }

/* @from 0x0a5e88 */
Vec4 *Vec3SubInl(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put3(d, v3_sub(*v4_cxyz(a), *v4_cxyz(b))); }

/* @from 0x0a5ea4 */
Vec4 *Vec3ScaleInl(Vec4 *d, const Vec4 *a, float s) { return put3(d, v3_scale(*v4_cxyz(a), s)); }

/* @from 0x0a5ec8 */
Vec4 *Vec3DivInl(Vec4 *d, const Vec4 *a, float s) { return put3(d, v3_scale(*v4_cxyz(a), rr_rcp(s))); }

/* @from 0x0a5ef4 */
Vec4 *Vec3ScaleInlRev(Vec4 *d, const Vec4 *a, float s) { return put3(d, v3_scale(*v4_cxyz(a), s)); }

/* @from 0x0a5f18 */
Vec4 *Vec3MulInl(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put3(d, v3_mul(*v4_cxyz(a), *v4_cxyz(b))); }

/* @from 0x0a5f34 */
float Vec3LengthSq(const Vec4 *a) { return v3_dot(*v4_cxyz(a), *v4_cxyz(a)); }

/* @from 0x0a5f54 */
float Vec3DotInl(const Vec4 *a, const Vec4 *b) { return v3_dot(*v4_cxyz(a), *v4_cxyz(b)); }

/* @from 0x0a5f74 */
Vec4 *Vec3CrossInl(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    return put3(d, v3_cross(*v4_cxyz(a), *v4_cxyz(b)));
}

/* @from 0x0a5f90 */
Vec4 *Vec4NegateSelf(Vec4 *d) { return put4(d, v4_make(-d->x, -d->y, -d->z, -d->w)); }

/* @from 0x0a5fc8 */
Vec4 *Vec4AddSelf(Vec4 *d, const Vec4 *b) { return put4(d, v4_add(*d, *b)); }

/* @from 0x0a5fe4 */
Vec4 *Vec4SubSelf(Vec4 *d, const Vec4 *b) { return put4(d, v4_sub(*d, *b)); }

/* @from 0x0a6000 */
Vec4 *Vec4ScaleSelf(Vec4 *d, float s) { return put4(d, v4_scale(*d, s)); }

/* @from 0x0a6024 */
Vec4 *Vec4DivSelf(Vec4 *d, float s) { return put4(d, v4_scale(*d, rr_rcp(s))); }

/* @from 0x0a6050 */
Vec4 *Vec4Negate(Vec4 *d, const Vec4 *a) { return put4(d, v4_make(-a->x, -a->y, -a->z, -a->w)); }

/* @from 0x0a6088
   The Point functions set w to 1. */
Vec4 *PointAdd(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    return put_point(d, v3_add(*v4_cxyz(a), *v4_cxyz(b)));
}

/* @from 0x0a60cc */
Vec4 *PointSub(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    return put_point(d, v3_sub(*v4_cxyz(a), *v4_cxyz(b)));
}

/* @from 0x0a6110 */
Vec4 *PointScale(Vec4 *d, const Vec4 *a, float s) { return put_point(d, v3_scale(*v4_cxyz(a), s)); }

/* @from 0x0a6158 */
Vec4 *PointDiv(Vec4 *d, const Vec4 *a, float s) { return put_point(d, v3_scale(*v4_cxyz(a), rr_rcp(s))); }

/* @from 0x0a61a8 */
Vec4 *PointScaleRev(Vec4 *d, const Vec4 *a, float s) { return put_point(d, v3_scale(*v4_cxyz(a), s)); }

/* @from 0x0a61f0 */
Vec4 *PointSetOrigin(Vec4 *d) { return put4(d, v4_make(0.0f, 0.0f, 0.0f, 1.0f)); }

/* @from 0x0a6210 */
Vec4 *Vec4NegateSelf2(Vec4 *d) { return put4(d, v4_make(-d->x, -d->y, -d->z, -d->w)); }

/* @from 0x0a6248 */
Vec4 *Vec3NegateSelf2(Vec4 *d) { return put3(d, v3_neg(*v4_cxyz(d))); }

/* @from 0x0a6274 */
Vec4 *Vec4AddSelfFp(Vec4 *d, const float *a)
{
    d->x += a[0];
    d->y += a[1];
    d->z += a[2];
    d->w += a[3];
    return d;
}

/* @from 0x0a62bc */
Vec4 *Vec4SubSelfFp(Vec4 *d, const float *a)
{
    d->x -= a[0];
    d->y -= a[1];
    d->z -= a[2];
    d->w -= a[3];
    return d;
}

/* @from 0x0a6304 */
Vec4 *Vec4ScaleSelfFp(Vec4 *d, float s)
{
    d->x *= s;
    d->y *= s;
    d->z *= s;
    d->w *= s;
    return d;
}

/* @from 0x0a633c */
Vec4 *Vec4DivSelfFp(Vec4 *d, float s)
{
    d->x /= s;
    d->y /= s;
    d->z /= s;
    d->w /= s;
    return d;
}

/* @from 0x0a6374 */
float Vec4LengthSqFp(const Vec4 *a) { return v4_dot(*a, *a); }

/* @from 0x0a63a4
   Keeps a's w. */
Vec4 *PointNegateXyz(Vec4 *d, const Vec4 *a) { return put4(d, v4_make(-a->x, -a->y, -a->z, a->w)); }

/* @from 0x0a63d8 */
Vec4 *Vec4Negate2(Vec4 *d, const Vec4 *a) { return put4(d, v4_make(-a->x, -a->y, -a->z, -a->w)); }

/* @from 0x0a6410 */
Vec4 *Vec4AddFp(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put4(d, v4_add(*a, *b)); }

/* @from 0x0a6458 */
Vec4 *Vec4SubFp(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put4(d, v4_sub(*a, *b)); }

/* @from 0x0a64a0 */
Vec4 *Vec4ScaleFp(Vec4 *d, const Vec4 *a, float s) { return put4(d, v4_scale(*a, s)); }

/* @from 0x0a64d8 */
Vec4 *Vec4DivFp(Vec4 *d, const Vec4 *a, float s)
{
    d->x = a->x / s;
    d->y = a->y / s;
    d->z = a->z / s;
    d->w = a->w / s;
    return d;
}

/* @from 0x0a6510 */
Vec4 *Vec4ScaleFp2(Vec4 *d, const Vec4 *a, float s) { return put4(d, v4_scale(*a, s)); }

/* @from 0x0a6548
   For a case that cannot happen: the original loops on itself for ever. */
_Noreturn void TrapUnreachable(void) { abort(); }

/* @from 0x0a6550
   Scaled to length 1, then to s. */
Vec4 *Vec3SetLength(Vec4 *d, float s) { return put3(d, v3_scale(v3_norm(*v4_cxyz(d)), s)); }

/* @from 0x0a6580 */
Vec4 *Vec3NormalizeSelf(Vec4 *d) { return put3(d, v3_norm(*v4_cxyz(d))); }

/* @from 0x0a65a0
   Each row dot d. */
Vec4 *Vec3RotateSelf(Vec4 *d, const Vec4 *m) { return Vec3Rotate(d, d, m); }

/* @from 0x0a65c4 */
float Vec3LengthInl(const Vec4 *a) { return v3_len(*v4_cxyz(a)); }

/* @from 0x0a65e4
   This one takes a's w. */
Vec4 *Vec3NormalizeInl(Vec4 *d, const Vec4 *a) { return put4(d, v4_from3(v3_norm(*v4_cxyz(a)), a->w)); }

/* @from 0x0a6604
   Each row dot a: into the axes whose rows m holds. */
Vec4 *Vec3Rotate(Vec4 *d, const Vec4 *a, const Vec4 *m)
{
    Mat44 r = rows3(m);
    return put3(d, mat44_dir_t(&r, *v4_cxyz(a)));
}

/* @from 0x0a6628
   a * m: out of them. */
Vec4 *Vec3RotateTranspose(Vec4 *d, const Vec4 *a, const Vec4 *m)
{
    Mat44 r = rows3(m);
    return put3(d, mat44_dir(&r, *v4_cxyz(a)));
}

/* @from 0x0a6650 */
float Vec3Distance(const Vec4 *a, const Vec4 *b) { return v3_len(v3_sub(*v4_cxyz(a), *v4_cxyz(b))); }

/* Three rows from the third one's direction and an up vector: the third its unit vector, the second up less
   its part along the third, made a unit vector, the first their cross product. upIsY: that part is taken to
   be the third row's y. The first and third rows keep their w, the second takes up's. */
static void look(Vec4 *m, Vec3 dir, Vec4 up, bool upIsY)
{
    Vec3 z = v3_norm(dir);
    Vec3 u = v3_from4(up);
    Vec3 y = v3_norm(v3_sub(u, v3_scale(z, upIsY ? z.y : v3_dot(u, z))));
    put3(&m[0], v3_cross(y, z));
    m[1] = v4_from3(y, up.w);
    put3(&m[2], z);
}

/* @from 0x0a6680
   The rotation of a view from eye to at, the y axis up: the third row points from at to the eye. */
void LookAtRows(const Vec4 *eye, const Vec4 *at, Vec4 *m)
{
    look(m, v3_sub(*v4_cxyz(eye), *v4_cxyz(at)), v4_make(0.0f, 1.0f, 0.0f, 1.0f), true);
}

/* @from 0x0a66e8
   With an up vector; but what is taken off it along the view is still the view's y, so it comes out at right
   angles only for the y axis. */
void LookAtRowsUp(const Vec4 *eye, const Vec4 *at, const Vec4 *up, Vec4 *m)
{
    look(m, v3_sub(*v4_cxyz(eye), *v4_cxyz(at)), *up, true);
}

/* @from 0x0a6730
   The original works the blend out into a local and returns d as it was. */
Vec4 *Vec3Lerp(Vec4 *d, const Vec4 *a, const Vec4 *b, float t)
{
    (void)a;
    (void)b;
    (void)t;
    return d;
}

/* @from 0x0a6760
   x, y and z over w, and w becomes 1. */
void PointDivideByW(Vec4 *d) { put_point(d, v3_scale(*v4_cxyz(d), rr_rcp(d->w))); }

/* The four rows of m. */
static Mat44 rows4(const Vec4 *m)
{
    Mat44 r = rows3(m);
    r.r[3] = m[3];
    return r;
}

/* @from 0x0a6784
   Each row dot d. */
Vec4 *Vec4TransformSelf(Vec4 *d, const Vec4 *m)
{
    Mat44 r = rows4(m);
    return put4(d, mat44_vec4_t(&r, *d));
}

/* @from 0x0a67ac
   Each of the first three rows dot a, all four components; w becomes 1. */
Vec4 *PointTransform(Vec4 *d, const Vec4 *a, const Vec4 *m)
{
    Mat44 r = rows4(m);
    return put_point(d, v3_from4(mat44_vec4_t(&r, *a)));
}

/* @from 0x0a67fc
   Makes a rotation's rows unit vectors at right angles again, in the row order k. */
Vec4 *OrthonormalizeRows(Vec4 *m, int k)
{
    const int8_t *row = s_rowOrders[k];
    Vec3 a = v3_norm(*v4_cxyz(&m[row[0]]));
    Vec3 b = *v4_cxyz(&m[row[1]]);
    b = v3_norm(v3_sub(b, v3_scale(a, v3_dot(a, b))));
    put3(&m[row[0]], a);
    put3(&m[row[1]], b);
    put3(&m[row[2]], v3_cross(a, b));
    return m;
}

/* @from 0x0a687c
   d = m * d: m comes first, then what d did. */
Vec4 *RotationMulSelf(Vec4 *d, const Vec4 *m)
{
    Mat44 a = rows3(m), b = rows3(d);
    Mat44 r = mat44_mul3(&a, &b);
    for (int i = 0; i < 3; i++)
        put3(&d[i], *v4_cxyz(&r.r[i]));
    return d;
}

/* @from 0x0a68b0
   The rotation of a view along dir, the y axis up: the third row points against dir. */
Vec4 *LookAlongRows(Vec4 *m, const Vec4 *dir)
{
    Vec4 up = { 0.0f, 1.0f, 0.0f, 1.0f };
    return LookAlongRowsUp(m, dir, &up);
}

/* @from 0x0a6920 */
Vec4 *LookAlongRowsUp(Vec4 *m, const Vec4 *dir, const Vec4 *u)
{
    look(m, v3_sub(v3_make(0.0f, 0.0f, 0.0f), *v4_cxyz(dir)), *u, false);
    return m;
}
