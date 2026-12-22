/* RotationMath.c: rotations between their forms: matrices with rows of three or four floats, Euler angles
 * in any of six axis orders, quaternions and rotation vectors (the axis times the angle); inverses,
 * quaternion interpolation, and the products between the matrix shapes that MatrixProduct.c does not have.
 *
 * The original has most conversions twice, at two addresses, with the same arithmetic: the second is the
 * one called ...Dup.
 */
#include "math_int.h"

/* A rotation vector shorter than this is no rotation; the antisymmetric part of a matrix must be above it
   to give an axis; and a quaternion of this norm or less gives the identity. */
#define TINY            1.1920929e-07f
/* Gimbal lock: the middle angle's cosine is no larger than this, and the last angle is taken as 0. */
#define GIMBAL_COS      1.90734863e-06f
/* Quaternions closer than this (1 - the cosine between them) are blended in a straight line. */
#define SLERP_MIN       9.99999975e-06f

/* An angle brought into (-pi, pi]. */
static float wrapped(float x)
{
    Angle a = { x };
    WrapAngleSplitTurn(&a);
    return a.a;
}

/* ---- Euler angles to the other forms ---- */

/* The rotation's matrix. Odd axis orders turn the other way about every axis. */
static void euler_to_rows(float *m, int s, const Euler *e)
{
    const int8_t *t = EulerAxisOrderTable[e->order];
    int i = t[0], j = t[1], k = t[2];
    float ti, tj, th;
    if (e->order & 1) {
        ti = -e->a[i];
        tj = -e->a[j];
        th = -e->a[k];
    } else {
        ti = e->a[i];
        tj = e->a[j];
        th = e->a[k];
    }
    float ci = CosPolyHalfTurn(ti);
    float cj = CosPolyHalfTurn(tj);
    float ch = CosPolyHalfTurn(th);
    float si = SinPolyHalfTurn(ti);
    float sj = SinPolyHalfTurn(tj);
    float sh = SinPolyHalfTurn(th);
    float cc = ci * ch;
    float cs = ci * sh;
    float sc = si * ch;
    float ss = si * sh;
    m[i * s + i] = cj * ch;
    m[j * s + i] = sj * sc - cs;
    m[k * s + i] = sj * cc + ss;
    m[i * s + j] = cj * sh;
    m[j * s + j] = sj * ss + cc;
    m[k * s + j] = sj * cs - sc;
    m[i * s + k] = -sj;
    m[j * s + k] = cj * si;
    m[k * s + k] = cj * ci;
}

/* @from 0x09d228 */
void EulerToMat33(Mat33 *d, const Euler *e) { euler_to_rows(d->f, 3, e); }
/* @from 0x09d450 */
void EulerToMat33Dup(Mat33 *d, const Euler *e) { euler_to_rows(d->f, 3, e); }
/* @from 0x09f704 */
void EulerToMat34(Mat34 *d, const Euler *e) { euler_to_rows(d->f, 4, e); }
/* @from 0x09f92c */
void EulerToMat34Dup(Mat34 *d, const Euler *e) { euler_to_rows(d->f, 4, e); }

/* @from 0x09bd84
   From the half angles; an odd axis order negates the middle angle going in and its component coming out. */
void EulerToQuat(Quat *d, const Euler *e)
{
    const int8_t *t = EulerAxisOrderTable[e->order];
    int i = t[0], j = t[1], k = t[2];
    int odd = e->order & 1;
    float ti = e->a[i] * 0.5f;
    float tj = e->a[j] * 0.5f;
    float th = e->a[k] * 0.5f;
    if (odd)
        tj = -tj;
    float ci = CosPolyHalfTurn(ti);
    float cj = CosPolyHalfTurn(tj);
    float ch = CosPolyHalfTurn(th);
    float si = SinPolyHalfTurn(ti);
    float sj = SinPolyHalfTurn(tj);
    float sh = SinPolyHalfTurn(th);
    float cc = ci * ch;
    float cs = ci * sh;
    float sc = si * ch;
    float ss = si * sh;
    float a[3];
    a[i] = cj * sc - sj * cs;
    a[j] = cj * ss + sj * cc;
    a[k] = cj * cs - sj * sc;
    d->w = cj * cc + sj * ss;
    if (odd)
        a[j] = -a[j];
    d->x = a[0];
    d->y = a[1];
    d->z = a[2];
}

/* @from 0x09bf24 */
void EulerToQuatDup(Quat *d, const Euler *e) { EulerToQuat(d, e); }

/* @from 0x09b0fc
   Through a quaternion; w becomes 1. */
void EulerToRotationVector(Vec4 *d, const Euler *e)
{
    Quat q;
    Vec4 r;
    EulerToQuatDup(&q, e);
    QuatToRotationVectorDup(&r, &q);
    *d = r;
}

/* @from 0x09b15c */
void EulerToRotationVectorDup(Vec4 *d, const Euler *e) { EulerToRotationVector(d, e); }

/* ---- matrices to the other forms ---- */

/* The Euler angles of a rotation, for an axis order. */
static void rows_to_euler(Euler *d, const float *m, int s, int order)
{
    const int8_t *t = EulerAxisOrderTable[order];
    int i = t[0], j = t[1], k = t[2];
    const float *ri = m + i * s, *rj = m + j * s, *rk = m + k * s;
    float cy = sqrtf(ri[i] * ri[i] + ri[j] * ri[j]);
    if (cy > GIMBAL_COS) {
        d->a[i] = wrapped(Atan2PolyUnchecked(rj[k], rk[k]));
        d->a[j] = wrapped(Atan2PolyUnchecked(-ri[k], cy));
        d->a[k] = wrapped(Atan2PolyUnchecked(ri[j], ri[i]));
    } else {
        d->a[i] = wrapped(Atan2PolyUnchecked(-rk[j], rj[j]));
        d->a[j] = wrapped(Atan2PolyUnchecked(-ri[k], cy));
        d->a[k] = 0.0f;
    }
    if (order & 1) {
        d->a[0] = wrapped(-d->a[0]);
        d->a[1] = wrapped(-d->a[1]);
        d->a[2] = wrapped(-d->a[2]);
    }
    d->order = order;
}

/* @from 0x0a3938 */
void Mat33ToEuler(Euler *d, const Mat33 *m, int order) { rows_to_euler(d, m->f, 3, order); }
/* @from 0x0a3bf8 */
void Mat33ToEulerDup(Euler *d, const Mat33 *m, int order) { rows_to_euler(d, m->f, 3, order); }
/* @from 0x0a3eb8 */
void Mat34ToEuler(Euler *d, const Mat34 *m, int order) { rows_to_euler(d, m->f, 4, order); }
/* @from 0x0a4160 */
void Mat34ToEulerDup(Euler *d, const Mat34 *m, int order) { rows_to_euler(d, m->f, 4, order); }

/* Through the Euler angles about x, y, z. */
static void rows_to_quat(Quat *d, const float *m, int s)
{
    Euler e;
    rows_to_euler(&e, m, s, 0);
    EulerToQuatDup(d, &e);
}

/* @from 0x09e5a0 */
void Mat33ToQuatViaEuler(Quat *d, const Mat33 *m) { rows_to_quat(d, m->f, 3); }
/* @from 0x09e770 */
void Mat33ToQuatViaEulerDup(Quat *d, const Mat33 *m) { rows_to_quat(d, m->f, 3); }
/* @from 0x0a0a2c */
void Mat34ToQuatViaEuler(Quat *d, const Mat34 *m) { rows_to_quat(d, m->f, 4); }
/* @from 0x0a0bfc */
void Mat34ToQuatViaEulerDup(Quat *d, const Mat34 *m) { rows_to_quat(d, m->f, 4); }

/* The antisymmetric part of the matrix is the axis times the angle's sine, the trace gives the cosine.
   Near no turn and near a half turn that part vanishes: then through a quaternion, which also sets w
   to 1; otherwise w stays as it is. */
static void rows_to_rotation_vector(Vec4 *d, const float *m, int s)
{
    const float *r0 = m, *r1 = m + s, *r2 = m + 2 * s;
    d->x = r1[2] - r2[1];
    d->y = r2[0] - r0[2];
    d->z = r0[1] - r1[0];
    if (fabsf(d->x) > TINY || fabsf(d->y) > TINY || fabsf(d->z) > TINY) {
        float tr = r0[0] + r1[1] + r2[2];
        if (tr <= -1.0f)
            tr = -1.0f;
        else if (tr >= 3.0f)
            tr = 3.0f;
        float angle = FastAcosTable((tr - 1.0f) * 0.5f);
        float k = angle / sqrtf(d->x * d->x + d->y * d->y + d->z * d->z);
        d->x *= k;
        d->y *= k;
        d->z *= k;
        return;
    }
    Quat q;
    Vec4 r;
    rows_to_quat(&q, m, s);
    QuatToRotationVectorDup(&r, &q);
    *d = r;
}

/* @from 0x0a4408 */
void Mat33ToRotationVector(Vec4 *d, const Mat33 *m) { rows_to_rotation_vector(d, m->f, 3); }
/* @from 0x0a4724 */
void Mat33ToRotationVectorDup(Vec4 *d, const Mat33 *m) { rows_to_rotation_vector(d, m->f, 3); }
/* @from 0x0a4a40 */
void Mat34ToRotationVector(Vec4 *d, const Mat34 *m) { rows_to_rotation_vector(d, m->f, 4); }
/* @from 0x0a4d5c */
void Mat34ToRotationVectorDup(Vec4 *d, const Mat34 *m) { rows_to_rotation_vector(d, m->f, 4); }

/* ---- quaternions to the other forms ---- */

/* The quaternion need not be a unit one. */
static void quat_to_rows(float *m, int s, const Quat *q)
{
    float x = q->x, y = q->y, z = q->z, w = q->w;
    float n = x * x + y * y + z * z + w * w;
    float k = fabsf(n) > TINY ? 2.0f / n : 0.0f;
    float xs = x * k, ys = y * k, zs = z * k;
    float wx = w * xs, wy = w * ys, wz = w * zs;
    float xx = x * xs, xy = x * ys, xz = x * zs;
    float yy = y * ys, yz = y * zs, zz = z * zs;
    m[0] = 1.0f - (yy + zz);
    m[s] = xy - wz;
    m[2 * s] = xz + wy;
    m[1] = xy + wz;
    m[s + 1] = 1.0f - (xx + zz);
    m[2 * s + 1] = yz - wx;
    m[2] = xz - wy;
    m[s + 2] = yz + wx;
    m[2 * s + 2] = 1.0f - (xx + yy);
}

/* @from 0x09d858 */
void QuatToMat33(Mat33 *d, const Quat *q) { quat_to_rows(d->f, 3, q); }
/* @from 0x09d770 */
void QuatToMat33Dup(Mat33 *d, const Quat *q) { quat_to_rows(d->f, 3, q); }
/* @from 0x09fd1c */
void QuatToMat34(Mat34 *d, const Quat *q) { quat_to_rows(d->f, 4, q); }
/* @from 0x09fc34 */
void QuatToMat34Dup(Mat34 *d, const Quat *q) { quat_to_rows(d->f, 4, q); }

/* @from 0x09afe4
   Clears the angles first, so d must not be q. */
void QuatToEuler(Euler *d, const Quat *q, int order)
{
    Mat34 m;
    Euler r;
    d->a[0] = d->a[1] = d->a[2] = 0.0f;
    QuatToMat34(&m, q);
    Mat34ToEulerDup(&r, &m, order);
    *d = r;
}

/* @from 0x09b070 */
void QuatToEulerDup(Euler *d, const Quat *q, int order) { QuatToEuler(d, q, order); }

/* @from 0x09b1bc
   The axis scaled from its length to twice the arc cosine of w; w becomes 1. No turn has no axis: the
   result is then not a number. */
void QuatToRotationVector(Vec4 *d, const Quat *q)
{
    *d = v4_make(q->x, q->y, q->z, 1.0f);
    float len = sqrtf(d->x * d->x + d->y * d->y + d->z * d->z);
    float s = 2.0f * FastAcosTable(q->w) / len;
    d->x *= s;
    d->y *= s;
    d->z *= s;
}

/* @from 0x09b2a8 */
void QuatToRotationVectorDup(Vec4 *d, const Quat *q) { QuatToRotationVector(d, q); }

/* ---- an axis with an angle, and rotation vectors, to the other forms ---- */

/* @from 0x09c0c4
   The axis is a unit vector. The sine is the polynomial, the cosine the C library's. */
void AxisAngleToQuat(Quat *d, const Vec3 *axis, Angle a)
{
    float half = wrapped(a.a * 0.5f);
    float s = SinPolyHalfTurn(half);
    d->x = axis->x * s;
    d->y = axis->y * s;
    d->z = axis->z * s;
    d->w = rr_cosf(half);
}

/* @from 0x09c158 */
void AxisAngleToQuatDup(Quat *d, const Vec3 *axis, Angle a) { AxisAngleToQuat(d, axis, a); }

/* @from 0x09c1ec */
void RotationVectorToQuat(Quat *d, const Vec3 *r)
{
    float n = sqrtf(r->x * r->x + r->y * r->y + r->z * r->z);
    if (n < TINY) {
        d->x = d->y = d->z = 0.0f;
        d->w = 1.0f;
        return;
    }
    Vec3 axis = { r->x / n, r->y / n, r->z / n };
    Angle a = { n };
    WrapAngleSplitTurn(&a);
    AxisAngleToQuatDup(d, &axis, a);
}

/* @from 0x09c314 */
void RotationVectorToQuatDup(Quat *d, const Vec3 *r) { RotationVectorToQuat(d, r); }

/* @from 0x09d6f4 */
void RotationVectorToMat33(Mat33 *d, const Vec3 *r)
{
    Quat q;
    RotationVectorToQuatDup(&q, r);
    QuatToMat33(d, &q);
}

/* @from 0x09d678 */
void RotationVectorToMat33Dup(Mat33 *d, const Vec3 *r) { RotationVectorToMat33(d, r); }

/* @from 0x09fb54 */
void RotationVectorToMat34(Mat34 *d, const Vec3 *r)
{
    Quat q;
    RotationVectorToQuatDup(&q, r);
    QuatToMat34(d, &q);
}

/* @from 0x09fbc4 */
void RotationVectorToMat34Dup(Mat34 *d, const Vec3 *r) { RotationVectorToMat34(d, r); }

/* @from 0x09ae9c
   Clears the angles first, so d must not be r. */
void RotationVectorToEuler(Euler *d, const Vec3 *r, int order)
{
    Mat34 m;
    Quat q;
    Euler e;
    d->a[0] = d->a[1] = d->a[2] = 0.0f;
    RotationVectorToQuatDup(&q, r);
    QuatToMat34(&m, &q);
    Mat34ToEulerDup(&e, &m, order);
    *d = e;
}

/* @from 0x09af40 */
void RotationVectorToEulerDup(Euler *d, const Vec3 *r, int order) { RotationVectorToEuler(d, r, order); }

/* ---- inverses ---- */

/* @from 0x09de90
   In place. */
Mat33 *Mat33Invert(Mat33 *m)
{
    Mat33 t = *m;
    return Mat33_SetInverse(m, &t);
}

/* @from 0x0a0334
   In place. */
Mat34 *Mat34Invert(Mat34 *m)
{
    Mat34 t = *m;
    return Mat34_SetInverse(m, &t);
}

/* @from 0x0a2e98
   Through the 4x4 matrix: right for scaled and skewed matrices too. */
Mat43p *Mat43pInverse(Mat43p *d, const Mat43p *s)
{
    Mat44 t;
    return Mat43p_FromMat44(d, Mat44_Invert(Mat44_FromMat43p(&t, s)));
}

/* @from 0x0a2f50
   In place. */
Mat43p *Mat43pInvert(Mat43p *m) { return Mat43pInverse(m, m); }

/* The inverse of a rotation with a translation: the rotation transposed, the translation negated and
   turned by that. The original stores a fourth float with the translation, whatever its stack held. */
static void invert_translation(float *d, const float *rot, int s, const float *t)
{
    float n[3] = { -t[0], -t[1], -t[2] };
    float r[3];
    mat3_cols_dot(r, rot, s, n);
    d[0] = r[0];
    d[1] = r[1];
    d[2] = r[2];
}

/* @from 0x0a20f8 */
Mat43 *Mat43InvertRigid(Mat43 *m)
{
    Mat33_Transpose(&m->rot);
    invert_translation(m->m[3], m->f, 3, m->m[3]);
    return m;
}

/* @from 0x0a2fb8 */
Mat43p *Mat43pInvertRigid(Mat43p *m)
{
    Mat34_Transpose(&m->rot);
    invert_translation(m->m[3], m->f, 4, m->m[3]);
    return m;
}

/* @from 0x0a22cc */
Mat43 *Mat43InverseRigid(Mat43 *d, const Mat43 *s)
{
    Mat33 t = Mat33_Transposed(&s->rot);
    mat_copy(d->f, 3, t.f, 3, 3);
    invert_translation(d->m[3], d->f, 3, s->m[3]);
    return d;
}

/* @from 0x0a318c */
Mat43p *Mat43pInverseRigid(Mat43p *d, const Mat43p *s)
{
    Mat34 t = Mat34_Transposed(&s->rot);
    mat_copy(d->f, 4, t.f, 4, 3);
    invert_translation(d->m[3], d->f, 4, s->m[3]);
    return d;
}

/* ---- vectors ---- */

/* @from 0x0a51e0
   Each row dot a. In these four d must not be a. */
Vec3 *Vec3MulMat33(Vec3 *d, const Vec3 *a, const Mat33 *m)
{
    mat3_rows_dot(v3_f(d), m->f, 3, v3_cf(a));
    return d;
}

/* @from 0x0a5278 */
Vec3 *Vec3MulMat34(Vec3 *d, const Vec3 *a, const Mat34 *m)
{
    mat3_rows_dot(v3_f(d), m->f, 4, v3_cf(a));
    return d;
}

/* @from 0x0a5310
   a as a row vector: a * m. */
Vec3 *Vec3MulMat33Transposed(Vec3 *d, const Vec3 *a, const Mat33 *m)
{
    mat3_cols_dot(v3_f(d), m->f, 3, v3_cf(a));
    return d;
}

/* @from 0x0a53a8 */
Vec3 *Vec3MulMat34Transposed(Vec3 *d, const Vec3 *a, const Mat34 *m)
{
    mat3_cols_dot(v3_f(d), m->f, 4, v3_cf(a));
    return d;
}

/* @from 0x0a5078
   Each row dot v; w becomes 1. */
Vec4 *Vec4MulMat33InPlace(Vec4 *v, const Mat33 *m)
{
    float r[3];
    mat3_rows_dot(r, m->f, 3, v4_cf(v));
    *v = v4_make(r[0], r[1], r[2], 1.0f);
    return v;
}

/* @from 0x0a512c */
Vec4 *Vec4MulMat34InPlace(Vec4 *v, const Mat34 *m)
{
    float r[3];
    mat3_rows_dot(r, m->f, 4, v4_cf(v));
    *v = v4_make(r[0], r[1], r[2], 1.0f);
    return v;
}

/* ---- quaternion interpolation ---- */

static Quat quat_make(float x, float y, float z, float w)
{
    Quat q = { x, y, z, w };
    return q;
}
static Quat quat_scale(float s, const Quat *q) { return quat_make(s * q->x, s * q->y, s * q->z, s * q->w); }
static Quat quat_add(const Quat *a, const Quat *b)
{
    return quat_make(a->x + b->x, a->y + b->y, a->z + b->z, a->w + b->w);
}
static float quat_dot(const Quat *a, const Quat *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z + a->w * b->w;
}

/* d = sa * a, then + sb * b: d may be a, but not b. */
static Quat *quat_blend(Quat *d, float sa, const Quat *a, float sb, const Quat *b)
{
    *d = quat_scale(sa, a);
    Quat t = quat_scale(sb, b);
    *d = quat_add(d, &t);
    return d;
}

/* @from 0x09c720
   q * v * the inverse of q. The original gives v a w of 1, and the inverse is a true one, so q need not be
   a unit quaternion. */
Quat QuatRotateVector(const Quat *q, const Vec3 *v)
{
    Quat p = { v->x, v->y, v->z, 1.0f };
    Quat inv = Quat_Inverse(q);
    Quat t, r;
    Quat_SetProduct(&t, q, &p);
    Quat_SetProduct(&r, &t, &inv);
    return quat_make(r.x, r.y, r.z, 1.0f);
}

/* @from 0x09c810
   A straight blend, by the shorter way round. */
Quat *QuatLerp(Quat *d, const Quat *a, const Quat *b, float t)
{
    float cosom = quat_dot(a, b);
    float sa = 1.0f - t;
    if (cosom < 0.0f)
        t = -t;
    return quat_blend(d, sa, a, t, b);
}

/* @from 0x09c930
   By the longer way round. */
Quat *QuatLerpLongArc(Quat *d, const Quat *a, const Quat *b, float t)
{
    float cosom = quat_dot(a, b);
    float sa = 1.0f - t;
    if (cosom >= 0.0f)
        t = -t;
    return quat_blend(d, sa, a, t, b);
}

/* @from 0x09ca50
   From a toward b by the angle t, however far apart they are; a itself when they are nearly the same. */
Quat *QuatSlerpAngle(Quat *d, const Quat *a, const Quat *b, Angle t)
{
    float cosom = quat_dot(a, b);
    bool flip = cosom < 0.0f;
    if (flip)
        cosom = -cosom;
    if (1.0f - cosom > SLERP_MIN) {
        float omega = FastAcosTable(cosom);
        float sinom = SinPolyHalfTurn(omega);
        float half = wrapped(t.a * 0.5f);
        float sa = SinPolyHalfTurn(wrapped(omega - half)) / sinom;
        float sb = SinPolyHalfTurn(half) / sinom;
        if (flip)
            sb = -sb;
        Quat qa = quat_scale(sa, a);
        Quat qb = quat_scale(sb, b);
        *d = quat_add(&qa, &qb);
    } else
        *d = *a;
    return d;
}

/* The two weights of a spherical blend at t; cosom is the cosine between the quaternions. */
static void slerp_weights(float cosom, float t, float *sa, float *sb)
{
    if (1.0f - cosom > SLERP_MIN) {
        float omega = FastAcosTable(cosom);
        float sinom = SinPolyHalfTurn(omega);
        *sa = SinPolyHalfTurn((1.0f - t) * omega) / sinom;
        *sb = SinPolyHalfTurn(t * omega) / sinom;
    } else {
        *sa = 1.0f - t;
        *sb = t;
    }
}

/* @from 0x09cc50
   By the shorter way round. */
Quat *QuatSlerp(Quat *d, const Quat *a, const Quat *b, float t)
{
    float sa, sb;
    float cosom = quat_dot(a, b);
    bool flip = cosom < 0.0f;
    slerp_weights(flip ? -cosom : cosom, t, &sa, &sb);
    return quat_blend(d, sa, a, flip ? -sb : sb, b);
}

/* @from 0x09ce44
   By the longer way round. */
Quat *QuatSlerpLongArc(Quat *d, const Quat *a, const Quat *b, float t)
{
    float sa, sb;
    float cosom = quat_dot(a, b);
    bool flip = cosom >= 0.0f;
    slerp_weights(flip ? -cosom : cosom, t, &sa, &sb);
    return quat_blend(d, sa, a, flip ? -sb : sb, b);
}

/* @from 0x09e940
   The rotation m moved toward q by t. */
Mat33 *Mat33SlerpToQuat(Mat33 *d, const Mat33 *m, float t, const Quat *q)
{
    Quat a, r;
    Mat33ToQuatViaEulerDup(&a, m);
    QuatSlerp(&r, &a, q, t);
    QuatToMat33(d, &r);
    return d;
}

/* @from 0x0a0dcc */
Mat34 *Mat34SlerpToQuat(Mat34 *d, const Mat34 *m, float t, const Quat *q)
{
    Quat a, r;
    Mat34ToQuatViaEulerDup(&a, m);
    QuatSlerp(&r, &a, q, t);
    QuatToMat34(d, &r);
    return d;
}

/* ---- products (see MatrixProduct.c for the names) ---- */

/* @from 0x09eb40 */
Mat33 *MulMat33Mat33Mat33ColRow(Mat33 *d, const Mat33 *a, const Mat33 *b)
{
    mat_mul(d->f, 3, 3, a->f, 1, 3, b->f, 3, 1);
    return d;
}

/* @from 0x09ec14 */
Mat33 *MulMat33Mat33Mat33ColCol(Mat33 *d, const Mat33 *a, const Mat33 *b)
{
    mat_mul(d->f, 3, 3, a->f, 1, 3, b->f, 1, 3);
    return d;
}

/* @from 0x09eda0 */
Mat33 *MulMat33Mat33Mat33RowCol(Mat33 *d, const Mat33 *a, const Mat33 *b)
{
    mat_mul(d->f, 3, 3, a->f, 3, 1, b->f, 1, 3);
    return d;
}

/* @from 0x09ef20 */
Mat34 *MulMat34Mat33Mat34ColCol(Mat34 *d, const Mat33 *a, const Mat34 *b)
{
    mat_mul(d->f, 4, 3, a->f, 1, 3, b->f, 1, 4);
    return d;
}

/* @from 0x09f090 */
Mat34 *MulMat34Mat33Mat34RowCol(Mat34 *d, const Mat33 *a, const Mat34 *b)
{
    mat_mul(d->f, 4, 3, a->f, 3, 1, b->f, 1, 4);
    return d;
}

/* @from 0x09f158 */
Mat43 *MulMat43Mat33Mat43ColRow(Mat43 *d, const Mat33 *a, const Mat43 *b)
{
    mat_mul(d->f, 3, 4, a->f, 1, 3, b->f, 3, 1);
    return d;
}

/* @from 0x0a0fcc */
Mat33 *MulMat33Mat44Mat33ColRow(Mat33 *d, const Mat44 *a, const Mat33 *b)
{
    mat_mul(d->f, 3, 3, a->f, 1, 4, b->f, 3, 1);
    return d;
}

/* @from 0x0a1084 */
Mat33 *MulMat33Mat44Mat33ColCol(Mat33 *d, const Mat44 *a, const Mat33 *b)
{
    mat_mul(d->f, 3, 3, a->f, 1, 4, b->f, 1, 3);
    return d;
}

/* @from 0x0a113c */
Mat33 *MulMat33Mat44Mat33RowRow(Mat33 *d, const Mat44 *a, const Mat33 *b)
{
    mat_mul(d->f, 3, 3, a->f, 4, 1, b->f, 3, 1);
    return d;
}

/* @from 0x0a11f4 */
Mat33 *MulMat33Mat44Mat33RowCol(Mat33 *d, const Mat44 *a, const Mat33 *b)
{
    mat_mul(d->f, 3, 3, a->f, 4, 1, b->f, 1, 3);
    return d;
}

/* @from 0x0a12ac
   The 3x3 parts. */
Mat44 *MulMat44Mat44Mat44ColRow3(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    mat_mul(d->f, 4, 3, a->f, 1, 4, b->f, 4, 1);
    return d;
}

/* @from 0x0a1380
   The 3x3 parts. */
Mat44 *MulMat44Mat44Mat44ColCol3(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    mat_mul(d->f, 4, 3, a->f, 1, 4, b->f, 1, 4);
    return d;
}

/* @from 0x0a1454 */
Mat34 *MulMat34Mat44Mat34RowRow(Mat34 *d, const Mat44 *a, const Mat34 *b)
{
    mat_mul(d->f, 4, 3, a->f, 4, 1, b->f, 4, 1);
    return d;
}

/* @from 0x0a150c */
Mat34 *MulMat34Mat44Mat34RowCol(Mat34 *d, const Mat44 *a, const Mat34 *b)
{
    mat_mul(d->f, 4, 3, a->f, 4, 1, b->f, 1, 4);
    return d;
}

/* @from 0x0a15c4 */
Mat43 *MulMat43Mat44Mat43ColRow(Mat43 *d, const Mat44 *a, const Mat43 *b)
{
    mat_mul(d->f, 3, 4, a->f, 1, 4, b->f, 3, 1);
    return d;
}

/* @from 0x0a16ac */
Mat43 *MulMat43Mat44Mat43RowRow(Mat43 *d, const Mat44 *a, const Mat43 *b)
{
    mat_mul(d->f, 3, 4, a->f, 4, 1, b->f, 3, 1);
    return d;
}

/* @from 0x0a1794
   The 3x3 part of a with all four rows of b; the result's fourth column stays as it is. */
Mat44 *MulMat44Mat44Mat44ColRow4(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    mat_mul(d->f, 4, 4, a->f, 1, 4, b->f, 4, 1);
    return d;
}

/* @from 0x0a1898
   As above, with the rows of a. */
Mat44 *MulMat44Mat44Mat44RowRow(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    mat_mul(d->f, 4, 4, a->f, 4, 1, b->f, 4, 1);
    return d;
}

/* Transforms with their translations: b, then a. d must be neither a nor b. */

/* @from 0x0a26b4 */
Mat43 *MulMat43Mat43Mat43ColRowAffine(Mat43 *d, const Mat43 *a, const Mat43 *b)
{
    mat_mul_affine(d->f, 3, a->f, 3, b->f, 3);
    return d;
}

/* @from 0x0a27a0 */
Mat44 *MulMat44Mat43Mat44ColRowAffine(Mat44 *d, const Mat43 *a, const Mat44 *b)
{
    mat_mul_affine(d->f, 4, a->f, 3, b->f, 4);
    return d;
}

/* @from 0x0a356c */
Mat43 *MulMat43Mat44Mat43ColRowAffine(Mat43 *d, const Mat44 *a, const Mat43 *b)
{
    mat_mul_affine(d->f, 3, a->f, 4, b->f, 3);
    return d;
}

/* @from 0x0a365c */
Mat44 *MulMat44Mat44Mat44ColRowAffine(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    mat_mul_affine(d->f, 4, a->f, 4, b->f, 4);
    return d;
}

/* Two empty functions beside the products of each kind. */

/* @from 0x09ee58 */
void MulMat33EmptyHook(void) {}
/* @from 0x09ee60 */
void MulMat33EmptyHook2(void) {}
/* @from 0x09f148 */
void MulMat34EmptyHook(void) {}
/* @from 0x09f150 */
void MulMat34EmptyHook2(void) {}
