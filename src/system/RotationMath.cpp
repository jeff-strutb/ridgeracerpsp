/* Rotation and transform helpers of the camera math library (TU 210, retail 0x09ae9c to
   0x0a5d48): quaternion and Euler conversions, in-place copies, transform inverses and the
   matrix-times-vector products, and the 3x3 row-times-matrix products walked by a biased row
   pointer. The rest of this object file is in Vector3, Matrix33/34/43/44,
   Matrix43p, MatrixProduct and Quaternion; free functions keep C linkage under their game names. */

#include <math.h>

namespace m210 {

struct Vec3 { float v[3]; };
struct Vec4 { float v[4]; };
struct Mat44 { float m[4][4]; };
struct Quat { float v[4]; };
struct Mat33 { float m[3][3]; };
struct Mat34 { float m[3][4]; };

extern "C" {

/* @implements 0x09ee58 us MulMat33EmptyHook
   WHAT IT DOES: Empty function; returns immediately. */
void MulMat33EmptyHook() {}
/* @implements 0x09ee60 us MulMat33EmptyHook2
   WHAT IT DOES: Empty function; returns immediately. */
void MulMat33EmptyHook2() {}
/* @implements 0x09f148 us MulMat34EmptyHook
   WHAT IT DOES: Empty function; returns immediately. */
void MulMat34EmptyHook() {}
/* @implements 0x09f150 us MulMat34EmptyHook2
   WHAT IT DOES: Empty function; returns immediately. */
void MulMat34EmptyHook2() {}

Mat34 Mat34SetInverse(const Mat34 *a) __asm__("_ZN5Mat3410SetInverseERKS_");
Mat44 Mat43pInverse(const Mat44 *a);

/* @implements 0x0a0334 us Mat34Invert
   WHAT IT DOES: Replaces the 3x4 matrix with the result of SetInverse on it (in-place transform) and returns it. */
Mat34 *Mat34Invert(Mat34 *a)
{
    *a = Mat34SetInverse(a);
    return a;
}

/* @implements 0x0a2f50 us Mat43pInvert
   WHAT IT DOES: Replaces the 4x4 matrix with the result of Mat43pInverse on it (in-place transform) and returns it. */
Mat44 *Mat43pInvert(Mat44 *a)
{
    *a = Mat43pInverse(a);
    return a;
}

Mat33 Mat33SetInverse(const Mat33 *a) __asm__("_ZN5Mat3310SetInverseERKS_");
void RotationVectorToQuatDup(Quat *o, const Vec3 *a);
void QuatToMat33(Mat33 *o, const Quat *q);
void QuatToMat34(Mat34 *o, const Quat *q);
void Mat33ToQuat(Quat *o, const Mat33 *m);
Quat *QuatSlerp(Quat *o, const Quat *a, const Quat *b, float t);

/* @implements 0x09de90 us Mat33Invert
   WHAT IT DOES: Replaces the 3x3 matrix with the result of SetInverse on it (in-place inverse) and returns it. */
Mat33 *Mat33Invert(Mat33 *a)
{
    *a = Mat33SetInverse(a);
    return a;
}

/* @implements 0x09e940 us Mat33SlerpToQuat
   WHAT IT DOES: Converts the matrix to a quaternion, interpolates it toward q by t, and writes the result back as a 3x3 matrix. */
Mat33 *Mat33SlerpToQuat(Mat33 *d, float tt, const Mat33 *m, const Quat *q)
{
    Quat r;
    Quat a;
    Mat33ToQuat(&a, m);
    QuatSlerp(&r, &a, q, tt);
    QuatToMat33(d, &r);
    return d;
}

/* @implements 0x09fb54 us RotationVectorToMat34
   WHAT IT DOES: Builds a quaternion from the rotation vector and converts it to a 3x4 matrix in the destination. */
void RotationVectorToMat34(Mat34 *d, const Vec3 *a)
{
    Mat34 t;
    Quat q;
    RotationVectorToQuatDup(&q, a);
    QuatToMat34(&t, &q);
    *d = t;
}

/* @implements 0x09d6f4 us RotationVectorToMat33
   WHAT IT DOES: Builds a quaternion from the rotation vector and converts it to a 3x3 matrix in the destination. */
void RotationVectorToMat33(Mat33 *d, const Vec3 *a)
{
    Mat33 t;
    Quat q;
    RotationVectorToQuatDup(&q, a);
    QuatToMat33(&t, &q);
    *d = t;
}

/* @implements 0x09d678 us RotationVectorToMat33Dup
   WHAT IT DOES: The same as RotationVectorToMat33 (twin at another address). */
void RotationVectorToMat33Dup(Mat33 *d, const Vec3 *a)
{
    Mat33 t;
    Quat q;
    RotationVectorToQuatDup(&q, a);
    QuatToMat33(&t, &q);
    *d = t;
}

void Mat34ToEulerDup(Vec4 *o, const Mat34 *m, int order);

/* Zeroes three floats with the front end's down-counting array loop. */
#define ZERO3(d) { float *zp = (d)->v; int zi = 2; do { *zp++ = 0; } while (--zi != -1); }

/* @implements 0x09afe4 us QuatToEuler
   WHAT IT DOES: Zeroes the first three floats, converts the quaternion to a 3x4 matrix and extracts Euler angles of the given axis order into the destination. */
void QuatToEuler(Vec4 *d, const Quat *q, int order)
{
    ZERO3(d)
    Vec4 r;
    Mat34 t;
    QuatToMat34(&t, q);
    Mat34ToEulerDup(&r, &t, order);
    *d = r;
}

/* @implements 0x09b070 us QuatToEulerDup
   WHAT IT DOES: The same as QuatToEuler (twin at another address). */
void QuatToEulerDup(Vec4 *d, const Quat *q, int order)
{
    ZERO3(d)
    Vec4 r;
    Mat34 t;
    QuatToMat34(&t, q);
    Mat34ToEulerDup(&r, &t, order);
    *d = r;
}

struct Vec4a {
    float v[4];
    Vec4a() {}
    Vec4a(float x, float y, float z, float w)
    {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = w;
    }
};
struct Mat33T { Mat33 r; Vec4a t; };
struct Mat34T { Mat34 r; Vec4a t; };

Mat33 *Mat33Transpose(Mat33 *m) __asm__("_ZN5Mat339TransposeEv");
Vec3 *Vec3SetTransposedProductViaCallMat33(Vec3 *d, const Mat33 *m, const Vec4a *a) __asm__("_ZN4Vec327SetTransposedProductViaCallERK5Mat33RKS_");
Mat34 *Mat34Transpose(Mat34 *m) __asm__("_ZN5Mat349TransposeEv");
Vec3 *Vec3SetTransposedProductViaCallMat34(Vec3 *d, const Mat34 *m, const Vec4a *a) __asm__("_ZN4Vec327SetTransposedProductViaCallERK5Mat34RKS_");

/* @implements 0x0a20f8 us Mat43InvertRigid
   WHAT IT DOES: Inverts a rigid transform in place: transposes the 3x3 rotation, then replaces the translation with the rotation times the negated translation. */
Mat33T *Mat43InvertRigid(Mat33T *m)
{
    Mat33Transpose(&m->r);
    Vec4a *tr = &m->t;
    Vec4a res;
    Vec4a n(-tr->v[0], -tr->v[1], -tr->v[2], 1.0f);
    Vec3SetTransposedProductViaCallMat33((Vec3 *)&res, &m->r, &n);
    *tr = res;
    return m;
}

/* @implements 0x0a2fb8 us Mat43pInvertRigid
   WHAT IT DOES: The same as Mat43InvertRigid for the 3x4-row rotation layout (translation at +48). */
Mat34T *Mat43pInvertRigid(Mat34T *m)
{
    Mat34Transpose(&m->r);
    Vec4a *tr = &m->t;
    Vec4a res;
    Vec4a n(-tr->v[0], -tr->v[1], -tr->v[2], 1.0f);
    Vec3SetTransposedProductViaCallMat34((Vec3 *)&res, &m->r, &n);
    *tr = res;
    return m;
}

/* @implements 0x0a51e0 us Vec3MulMat33
   WHAT IT DOES: Sets d to the 3x3 matrix times vector a (row dot products). */
Vec3 *Vec3MulMat33(Vec3 *d, const Vec3 *a, const Mat33 *m)
{
    d->v[0] = a->v[0] * m->m[0][0] + a->v[1] * m->m[0][1] + a->v[2] * m->m[0][2];
    d->v[1] = a->v[0] * m->m[1][0] + a->v[1] * m->m[1][1] + a->v[2] * m->m[1][2];
    d->v[2] = a->v[0] * m->m[2][0] + a->v[1] * m->m[2][1] + a->v[2] * m->m[2][2];
    return d;
}

/* @implements 0x0a5278 us Vec3MulMat34
   WHAT IT DOES: Sets d to the 3x4-padded matrix times vector a (row dot products). */
Vec3 *Vec3MulMat34(Vec3 *d, const Vec3 *a, const Mat34 *m)
{
    d->v[0] = a->v[0] * m->m[0][0] + a->v[1] * m->m[0][1] + a->v[2] * m->m[0][2];
    d->v[1] = a->v[0] * m->m[1][0] + a->v[1] * m->m[1][1] + a->v[2] * m->m[1][2];
    d->v[2] = a->v[0] * m->m[2][0] + a->v[1] * m->m[2][1] + a->v[2] * m->m[2][2];
    return d;
}

/* @implements 0x0a5310 us Vec3MulMat33Transposed
   WHAT IT DOES: Sets d to the transposed 3x3 matrix times vector a (column dot products). */
Vec3 *Vec3MulMat33Transposed(Vec3 *d, const Vec3 *a, const Mat33 *m)
{
    d->v[0] = a->v[0] * m->m[0][0] + a->v[1] * m->m[1][0] + a->v[2] * m->m[2][0];
    d->v[1] = a->v[0] * m->m[0][1] + a->v[1] * m->m[1][1] + a->v[2] * m->m[2][1];
    d->v[2] = a->v[0] * m->m[0][2] + a->v[1] * m->m[1][2] + a->v[2] * m->m[2][2];
    return d;
}

/* @implements 0x0a53a8 us Vec3MulMat34Transposed
   WHAT IT DOES: Sets d to the transposed 3x4-padded matrix times vector a (column dot products). */
Vec3 *Vec3MulMat34Transposed(Vec3 *d, const Vec3 *a, const Mat34 *m)
{
    d->v[0] = a->v[0] * m->m[0][0] + a->v[1] * m->m[1][0] + a->v[2] * m->m[2][0];
    d->v[1] = a->v[0] * m->m[0][1] + a->v[1] * m->m[1][1] + a->v[2] * m->m[2][1];
    d->v[2] = a->v[0] * m->m[0][2] + a->v[1] * m->m[1][2] + a->v[2] * m->m[2][2];
    return d;
}

/* @implements 0x09ae9c us RotationVectorToEuler
   WHAT IT DOES: Zeroes three floats, builds a quaternion from the rotation vector, converts it to a 3x4 matrix and extracts Euler angles of the given axis order into the destination. */
void RotationVectorToEuler(Vec4 *d, const Vec3 *axis, int order)
{
    ZERO3(d)
    Vec4 r;
    Mat34 t;
    Quat q;
    RotationVectorToQuatDup(&q, axis);
    QuatToMat34(&t, &q);
    Mat34ToEulerDup(&r, &t, order);
    *d = r;
}

/* @implements 0x09af40 us RotationVectorToEulerDup
   WHAT IT DOES: The same as RotationVectorToEuler (twin at another address). */
void RotationVectorToEulerDup(Vec4 *d, const Vec3 *axis, int order)
{
    ZERO3(d)
    Vec4 r;
    Mat34 t;
    Quat q;
    RotationVectorToQuatDup(&q, axis);
    QuatToMat34(&t, &q);
    Mat34ToEulerDup(&r, &t, order);
    *d = r;
}

/* @implements 0x0a5078 us Vec4MulMat33InPlace
   WHAT IT DOES: Replaces the vector in place with the 3x3 matrix times it, with w set to 1.0, and returns it. */
Vec4a *Vec4MulMat33InPlace(Vec4a *v, const Mat33 *m)
{
    Vec4a r(v->v[0] * m->m[0][0] + v->v[1] * m->m[0][1] + v->v[2] * m->m[0][2],
            v->v[0] * m->m[1][0] + v->v[1] * m->m[1][1] + v->v[2] * m->m[1][2],
            v->v[0] * m->m[2][0] + v->v[1] * m->m[2][1] + v->v[2] * m->m[2][2], 1.0f);
    *v = r;
    return v;
}

/* @implements 0x0a512c us Vec4MulMat34InPlace
   WHAT IT DOES: The same as Vec4MulMat33InPlace for the 3x4-padded matrix. */
Vec4a *Vec4MulMat34InPlace(Vec4a *v, const Mat34 *m)
{
    Vec4a r(v->v[0] * m->m[0][0] + v->v[1] * m->m[0][1] + v->v[2] * m->m[0][2],
            v->v[0] * m->m[1][0] + v->v[1] * m->m[1][1] + v->v[2] * m->m[1][2],
            v->v[0] * m->m[2][0] + v->v[1] * m->m[2][1] + v->v[2] * m->m[2][2], 1.0f);
    *v = r;
    return v;
}

/* @implements 0x09d858 us QuatToMat33
   WHAT IT DOES: Converts a quaternion to a 3x3 rotation matrix (scale 2/norm, or 0 when the norm is tiny).
   As 0x09d770, reading q and writing the matrix directly. */
void QuatToMat33(Mat33 *m, const Quat *q)
{
    float n = q->v[0] * q->v[0] + q->v[1] * q->v[1] + q->v[2] * q->v[2] + q->v[3] * q->v[3];
    float s = fabsf(n) > 1.1920929e-07f ? 2.0f / n : 0.0f;
    float xs = q->v[0] * s, ys = q->v[1] * s, zs = q->v[2] * s;
    float wx = q->v[3] * xs, wy = q->v[3] * ys, wz = q->v[3] * zs;
    float xx = q->v[0] * xs, xy = q->v[0] * ys, xz = q->v[0] * zs;
    float yy = q->v[1] * ys, yz = q->v[1] * zs, zz = q->v[2] * zs;
    m->m[0][0] = 1.0f - (yy + zz);
    m->m[1][0] = xy - wz;
    m->m[2][0] = xz + wy;
    m->m[0][1] = xy + wz;
    m->m[1][1] = 1.0f - (xx + zz);
    m->m[2][1] = yz - wx;
    m->m[0][2] = xz - wy;
    m->m[1][2] = yz + wx;
    m->m[2][2] = 1.0f - (xx + yy);
}

/* @implements 0x09d770 us QuatToMat33Dup
   WHAT IT DOES: Converts a quaternion to a 3x3 rotation matrix (scale 2/norm, or 0 when the norm is tiny).
   The products are taken in the order x*xs, y*ys, z*zs, xy, xz, yz, wx, wy, wz, held in
   locals. */
void QuatToMat33Dup(Mat33 *m, const Quat *q)
{
    float x = q->v[0], y = q->v[1], z = q->v[2], w = q->v[3];
    float n = x * x + y * y + z * z + w * w;
    float s = fabsf(n) > 1.1920929e-07f ? 2.0f / n : 0.0f;
    float xs = x * s, ys = y * s, zs = z * s;
    float wx = w * xs, wy = w * ys, wz = w * zs;
    float xx = x * xs, xy = x * ys, xz = x * zs;
    float yy = y * ys, yz = y * zs, zz = z * zs;
    m->m[0][0] = 1.0f - (yy + zz);
    m->m[1][0] = xy - wz;
    m->m[2][0] = xz + wy;
    m->m[0][1] = xy + wz;
    m->m[1][1] = 1.0f - (xx + zz);
    m->m[2][1] = yz - wx;
    m->m[0][2] = xz - wy;
    m->m[1][2] = yz + wx;
    m->m[2][2] = 1.0f - (xx + yy);
}

/* @implements 0x09fd1c us QuatToMat34
   WHAT IT DOES: Converts a quaternion to a 3x4-padded rotation matrix (scale 2/norm, or 0 when the norm is tiny).
   As 0x09d858. */
void QuatToMat34(Mat34 *m, const Quat *q)
{
    float n = q->v[0] * q->v[0] + q->v[1] * q->v[1] + q->v[2] * q->v[2] + q->v[3] * q->v[3];
    float s = fabsf(n) > 1.1920929e-07f ? 2.0f / n : 0.0f;
    float xs = q->v[0] * s, ys = q->v[1] * s, zs = q->v[2] * s;
    float wx = q->v[3] * xs, wy = q->v[3] * ys, wz = q->v[3] * zs;
    float xx = q->v[0] * xs, xy = q->v[0] * ys, xz = q->v[0] * zs;
    float yy = q->v[1] * ys, yz = q->v[1] * zs, zz = q->v[2] * zs;
    m->m[0][0] = 1.0f - (yy + zz);
    m->m[1][0] = xy - wz;
    m->m[2][0] = xz + wy;
    m->m[0][1] = xy + wz;
    m->m[1][1] = 1.0f - (xx + zz);
    m->m[2][1] = yz - wx;
    m->m[0][2] = xz - wy;
    m->m[1][2] = yz + wx;
    m->m[2][2] = 1.0f - (xx + yy);
}

/* @implements 0x09fc34 us QuatToMat34Dup
   WHAT IT DOES: Converts a quaternion to a 3x4-padded rotation matrix (scale 2/norm, or 0 when the norm is tiny).
   As 0x09d770. */
void QuatToMat34Dup(Mat34 *m, const Quat *q)
{
    float x = q->v[0], y = q->v[1], z = q->v[2], w = q->v[3];
    float n = x * x + y * y + z * z + w * w;
    float s = fabsf(n) > 1.1920929e-07f ? 2.0f / n : 0.0f;
    float xs = x * s, ys = y * s, zs = z * s;
    float wx = w * xs, wy = w * ys, wz = w * zs;
    float xx = x * xs, xy = x * ys, xz = x * zs;
    float yy = y * ys, yz = y * zs, zz = z * zs;
    m->m[0][0] = 1.0f - (yy + zz);
    m->m[1][0] = xy - wz;
    m->m[2][0] = xz + wy;
    m->m[0][1] = xy + wz;
    m->m[1][1] = 1.0f - (xx + zz);
    m->m[2][1] = yz - wx;
    m->m[0][2] = xz - wy;
    m->m[1][2] = yz + wx;
    m->m[2][2] = 1.0f - (xx + yy);
}

/* Euler angles with their axis order code. */
struct EulIn {
    float a[3];
    int order;
};
extern const signed char EulerAxisOrderTable[];
float CosPolyHalfTurn(float a);
float SinPolyHalfTurn(float a);

/* @implements 0x09bd84 us EulerToQuat
   WHAT IT DOES: Builds the quaternion of three Euler angles with an axis order code (the
   axis triple from the table at EulerAxisOrderTable, the low bit the parity that negates the middle
   angle): the half angles' cosines and sines combined into the axis part (written through
   the permutation, middle component negated for odd parity) and w. */
void EulerToQuat(Quat *o, const void *in)
{
    const EulIn *e = (const EulIn *)in;
    const signed char *t = EulerAxisOrderTable + e->order * 3;
    int i = t[0];
    int j = t[1];
    int k = t[2];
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
    o->v[3] = cj * cc + sj * ss;
    if (odd)
        a[j] = -a[j];
    o->v[0] = a[0];
    o->v[1] = a[1];
    o->v[2] = a[2];
}

/* @implements 0x09bf24 us EulerToQuatDup
   WHAT IT DOES: Builds the quaternion of three Euler angles with an axis order code (the
   axis triple from the table at EulerAxisOrderTable, the low bit the parity that negates the middle
   angle; twin of EulerToQuat): the half angles' cosines and sines combined into the axis part (written through
   the permutation, middle component negated for odd parity) and w. */
void EulerToQuatDup(Quat *o, const void *in)
{
    const EulIn *e = (const EulIn *)in;
    const signed char *t = EulerAxisOrderTable + e->order * 3;
    int i = t[0];
    int j = t[1];
    int k = t[2];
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
    o->v[3] = cj * cc + sj * ss;
    if (odd)
        a[j] = -a[j];
    o->v[0] = a[0];
    o->v[1] = a[1];
    o->v[2] = a[2];
}

/* @implements 0x09d228 us EulerToMat33
   WHAT IT DOES: Builds the rotation matrix of three Euler angles with an axis order code (the
   axis triple from the table at EulerAxisOrderTable; odd parity negates all three angles) from their
   cosines and sines, written transposed (column by column).
   The matrix is written flat through row bases i*3, j*3, k*3 held in locals, so each index is
   formed as row + column before the *4 (m[i][i] folds to i*16). */
void EulerToMat33(Mat33 *o, const void *in)
{
    const EulIn *e = (const EulIn *)in;
    const signed char *t = EulerAxisOrderTable + e->order * 3;
    int i = t[0];
    int j = t[1];
    int k = t[2];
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
    float *m = &o->m[0][0];
    int ri = i * 3, rj = j * 3, rk = k * 3;
    m[ri + i] = cj * ch;
    m[rj + i] = sj * sc - cs;
    m[rk + i] = sj * cc + ss;
    m[ri + j] = cj * sh;
    m[rj + j] = sj * ss + cc;
    m[rk + j] = sj * cs - sc;
    m[ri + k] = -sj;
    m[rj + k] = cj * si;
    m[rk + k] = cj * ci;
}

/* @implements 0x09d450 us EulerToMat33Dup
   WHAT IT DOES: Builds the rotation matrix of three Euler angles with an axis order code (the
   axis triple from the table at EulerAxisOrderTable; odd parity negates all three angles) from their
   cosines and sines, written transposed (column by column).
   The matrix is written flat through row bases i*3, j*3, k*3 held in locals, so each index is
   formed as row + column before the *4 (m[i][i] folds to i*16). (Twin of EulerToMat33.) */
void EulerToMat33Dup(Mat33 *o, const void *in)
{
    const EulIn *e = (const EulIn *)in;
    const signed char *t = EulerAxisOrderTable + e->order * 3;
    int i = t[0];
    int j = t[1];
    int k = t[2];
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
    float *m = &o->m[0][0];
    int ri = i * 3, rj = j * 3, rk = k * 3;
    m[ri + i] = cj * ch;
    m[rj + i] = sj * sc - cs;
    m[rk + i] = sj * cc + ss;
    m[ri + j] = cj * sh;
    m[rj + j] = sj * ss + cc;
    m[rk + j] = sj * cs - sc;
    m[ri + k] = -sj;
    m[rj + k] = cj * si;
    m[rk + k] = cj * ci;
}

/* @implements 0x09f704 us EulerToMat34
   WHAT IT DOES: Builds the rotation matrix of three Euler angles with an axis order code (the
   axis triple from the table at EulerAxisOrderTable; odd parity negates all three angles) from their
   cosines and sines, written transposed (column by column).
   The matrix is written flat through row bases i*4, j*4, k*4 held in locals, so each index is
   formed as row + column before the *4 (m[i][i] folds to i*20). */
void EulerToMat34(Mat34 *o, const void *in)
{
    const EulIn *e = (const EulIn *)in;
    const signed char *t = EulerAxisOrderTable + e->order * 3;
    int i = t[0];
    int j = t[1];
    int k = t[2];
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
    float *m = &o->m[0][0];
    int ri = i * 4, rj = j * 4, rk = k * 4;
    m[ri + i] = cj * ch;
    m[rj + i] = sj * sc - cs;
    m[rk + i] = sj * cc + ss;
    m[ri + j] = cj * sh;
    m[rj + j] = sj * ss + cc;
    m[rk + j] = sj * cs - sc;
    m[ri + k] = -sj;
    m[rj + k] = cj * si;
    m[rk + k] = cj * ci;
}

/* @implements 0x09f92c us EulerToMat34Dup
   WHAT IT DOES: Builds the rotation matrix of three Euler angles with an axis order code (the
   axis triple from the table at EulerAxisOrderTable; odd parity negates all three angles) from their
   cosines and sines, written transposed (column by column).
   The matrix is written flat through row bases i*4, j*4, k*4 held in locals, so each index is
   formed as row + column before the *4 (m[i][i] folds to i*20). (Twin of EulerToMat34.) */
void EulerToMat34Dup(Mat34 *o, const void *in)
{
    const EulIn *e = (const EulIn *)in;
    const signed char *t = EulerAxisOrderTable + e->order * 3;
    int i = t[0];
    int j = t[1];
    int k = t[2];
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
    float *m = &o->m[0][0];
    int ri = i * 4, rj = j * 4, rk = k * 4;
    m[ri + i] = cj * ch;
    m[rj + i] = sj * sc - cs;
    m[rk + i] = sj * cc + ss;
    m[ri + j] = cj * sh;
    m[rj + j] = sj * ss + cc;
    m[rk + j] = sj * cs - sc;
    m[ri + k] = -sj;
    m[rj + k] = cj * si;
    m[rk + k] = cj * ci;
}

float *WrapAngleSplitTurn(float *a);
float SinPolyHalfTurn(float a);
float cosf(float);
extern const float kEulerToQuatHalf, kEulerToQuatDupHalf;

/* Rotation vector scaled to an axis-angle quaternion: (axis * sin(a/2), cos(a/2)). */
/* An angle passed by value in an integer register. */
union rtm01Angle {
    float a;
};

/* An angle wrapped into (-pi, pi] on construction, in memory. */
struct rtm01Wrapped {
    float a;
    rtm01Wrapped(float x) : a(x) { WrapAngleSplitTurn(&a); }
};

/* @implements 0x09c0c4 us AxisAngleToQuat
   WHAT IT DOES: Builds an axis-angle quaternion: the axis scaled by sin(angle/2) with
   w = cos(angle/2).
   HOW: as QuatSlerpAngle: the angle is read into a float local, and each use of its half
   wraps an angle object of its own.
   WAITS: no
   entry: d the result, ax the unit axis, a the angle in radians; exit: none */
void AxisAngleToQuat(Quat *d, const Vec3 *ax, rtm01Angle a)
{
    float t = a.a;
    rtm01Wrapped hs(t * 0.5f);
    float s = SinPolyHalfTurn(hs.a);
    d->v[0] = ax->v[0] * s;
    d->v[1] = ax->v[1] * s;
    d->v[2] = ax->v[2] * s;
    rtm01Wrapped hc(t * 0.5f);
    d->v[3] = cosf(hc.a);
}

/* @implements 0x09c158 us AxisAngleToQuatDup
   WHAT IT DOES: Builds an axis-angle quaternion: the axis scaled by sin(angle/2) with
   w = cos(angle/2).
   HOW: as QuatSlerpAngle: the angle is read into a float local, and each use of its half
   wraps an angle object of its own.
   WAITS: no
   entry: d the result, ax the unit axis, a the angle in radians; exit: none */
void AxisAngleToQuatDup(Quat *d, const Vec3 *ax, rtm01Angle a)
{
    float t = a.a;
    rtm01Wrapped hs(t * 0.5f);
    float s = SinPolyHalfTurn(hs.a);
    d->v[0] = ax->v[0] * s;
    d->v[1] = ax->v[1] * s;
    d->v[2] = ax->v[2] * s;
    rtm01Wrapped hc(t * 0.5f);
    d->v[3] = cosf(hc.a);
}

/* @implements 0x09eda0 us MulMat33Mat33Mat33RowCol
   WHAT IT DOES: Sets d to the product of two 3x3 matrices, one result row of d per pass. */
Mat33 *MulMat33Mat33Mat33RowCol(Mat33 *d, const Mat33 *a, const Mat33 *b)
{
    const float *p = (const float *)a + 2;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * b->m[0][0] + p[-1] * b->m[1][0] + p[0] * b->m[2][0];
        q[3] = p[-2] * b->m[0][1] + p[-1] * b->m[1][1] + p[0] * b->m[2][1];
        q[6] = p[-2] * b->m[0][2] + p[-1] * b->m[1][2] + p[0] * b->m[2][2];
        p += 3;
        q++;
    }
    return d;
}

}
}

/* ---- m210b ---- */
#undef W
#undef B
#undef FLD
#undef DBL
#include <math.h>
namespace m210b {
struct FVec3 { float v[3]; };
struct Vec4a { float v[4]; Vec4a() {} Vec4a(float x, float y, float z, float w) { v[0] = x; v[1] = y; v[2] = z; v[3] = w; } };
struct Vec3 { float v[3]; };
struct Vec4 { float x, y, z, w; Vec4() {} Vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {} };
struct Quat { float v[4]; };
struct QuatC { float v[4]; QuatC() {} QuatC(float x, float y, float z, float w) { v[0]=x; v[1]=y; v[2]=z; v[3]=w; } };
struct Mat33 { float m[3][3]; };
struct Mat34 { float m[3][4]; };
struct Mat44 { float m[4][4]; };
struct Mat43 { float m[4][3]; };
extern "C" {
void RotationVectorToQuatDup(Vec4a *d, const FVec3 *v);

void EulerToQuatDup(Quat *o, const void *in);
void QuatToRotationVectorDup(QuatC *o, const QuatC *a);
void QuatToMat34(Mat34 *o, const Quat *q);

/* @implements 0x09b0fc us EulerToRotationVector
   WHAT IT DOES: Fills a temporary quaternion with EulerToQuatDup, passes it to QuatToRotationVectorDup and stores the result in the destination. */
void EulerToRotationVector(Quat *d, const void *in)
{
    QuatC r;
    QuatC t;
    EulerToQuatDup((Quat *)&t, in);
    QuatToRotationVectorDup(&r, &t);
    *(QuatC *)d = r;
}

/* @implements 0x09b15c us EulerToRotationVectorDup
   WHAT IT DOES: Fills a temporary quaternion with EulerToQuatDup, passes it to QuatToRotationVectorDup and stores the result in the destination. */
void EulerToRotationVectorDup(Quat *d, const void *in)
{
    QuatC r;
    QuatC t;
    EulerToQuatDup((Quat *)&t, in);
    QuatToRotationVectorDup(&r, &t);
    *(QuatC *)d = r;
}

/* @implements 0x09fbc4 us RotationVectorToMat34Dup
   WHAT IT DOES: Builds a quaternion from the rotation vector and converts it to a 3x4 matrix in the destination. */
void RotationVectorToMat34Dup(Mat34 *d, const Vec3 *a)
{
    Mat34 t;
    Quat q;
    RotationVectorToQuatDup((Vec4a *)&q, (const FVec3 *)a);
    QuatToMat34(&t, &q);
    *d = t;
}

void Mat34ToQuat(Quat *o, const Mat34 *m);
Quat *QuatSlerp(Quat *o, const Quat *a, const Quat *b, float t);

/* @implements 0x0a0dcc us Mat34SlerpToQuat
   WHAT IT DOES: Converts the matrix to a quaternion, interpolates it toward q by t, and writes the result back as a 3x4 matrix. */
Mat34 *Mat34SlerpToQuat(Mat34 *d, const Mat34 *m, float tt, const Quat *q)
{
    Quat r;
    Quat a;
    Mat34ToQuat(&a, m);
    QuatSlerp(&r, &a, q, tt);
    QuatToMat34(d, &r);
    return d;
}

/* @implements 0x09ef20 us MulMat34Mat33Mat34ColCol
   WHAT IT DOES: Sets d to the product of the 3x3 matrix transposed times the 3x4 matrix, three passes over the source in a down-counting loop, pointer-walking the source with the +24 byte bias. */
Mat34 *MulMat34Mat33Mat34ColCol(Mat34 *d, const Mat33 *a, const Mat34 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 6;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-6] * bf[0] + p[-3] * bf[4] + p[0] * bf[8];
        q[4] = p[-6] * bf[1] + p[-3] * bf[5] + p[0] * bf[9];
        q[8] = p[-6] * bf[2] + p[-3] * bf[6] + p[0] * bf[10];
        p += 1;
        q++;
    }
    return d;
}

/* @implements 0x09f090 us MulMat34Mat33Mat34RowCol
   WHAT IT DOES: Sets d to the product of a 3x3 matrix by a 3x4 matrix, one result column per pass, three passes over the source in a down-counting loop, pointer-walking the source with the +8 byte bias. */
Mat34 *MulMat34Mat33Mat34RowCol(Mat34 *d, const Mat33 *a, const Mat34 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 2;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * bf[0] + p[-1] * bf[4] + p[0] * bf[8];
        q[4] = p[-2] * bf[1] + p[-1] * bf[5] + p[0] * bf[9];
        q[8] = p[-2] * bf[2] + p[-1] * bf[6] + p[0] * bf[10];
        p += 3;
        q++;
    }
    return d;
}

/* @implements 0x0a0fcc us MulMat33Mat44Mat33ColRow
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 3x3 matrix, three passes over the source in a down-counting loop, pointer-walking the source with the +32 byte bias. */
Mat33 *MulMat33Mat44Mat33ColRow(Mat33 *d, const Mat44 *a, const Mat33 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 8;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-8] * bf[0] + p[-4] * bf[1] + p[0] * bf[2];
        q[3] = p[-8] * bf[3] + p[-4] * bf[4] + p[0] * bf[5];
        q[6] = p[-8] * bf[6] + p[-4] * bf[7] + p[0] * bf[8];
        p += 1;
        q++;
    }
    return d;
}

/* @implements 0x0a1084 us MulMat33Mat44Mat33ColCol
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 3x3 matrix, three passes over the source in a down-counting loop, pointer-walking the source with the +32 byte bias. */
Mat33 *MulMat33Mat44Mat33ColCol(Mat33 *d, const Mat44 *a, const Mat33 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 8;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-8] * bf[0] + p[-4] * bf[3] + p[0] * bf[6];
        q[3] = p[-8] * bf[1] + p[-4] * bf[4] + p[0] * bf[7];
        q[6] = p[-8] * bf[2] + p[-4] * bf[5] + p[0] * bf[8];
        p += 1;
        q++;
    }
    return d;
}

/* @implements 0x0a113c us MulMat33Mat44Mat33RowRow
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 3x3 matrix, three passes over the source in a down-counting loop, pointer-walking the source with the +8 byte bias. */
Mat33 *MulMat33Mat44Mat33RowRow(Mat33 *d, const Mat44 *a, const Mat33 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 2;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * bf[0] + p[-1] * bf[1] + p[0] * bf[2];
        q[3] = p[-2] * bf[3] + p[-1] * bf[4] + p[0] * bf[5];
        q[6] = p[-2] * bf[6] + p[-1] * bf[7] + p[0] * bf[8];
        p += 4;
        q++;
    }
    return d;
}

/* @implements 0x0a11f4 us MulMat33Mat44Mat33RowCol
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 3x3 matrix, three passes over the source in a down-counting loop, pointer-walking the source with the +8 byte bias. */
Mat33 *MulMat33Mat44Mat33RowCol(Mat33 *d, const Mat44 *a, const Mat33 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 2;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * bf[0] + p[-1] * bf[3] + p[0] * bf[6];
        q[3] = p[-2] * bf[1] + p[-1] * bf[4] + p[0] * bf[7];
        q[6] = p[-2] * bf[2] + p[-1] * bf[5] + p[0] * bf[8];
        p += 4;
        q++;
    }
    return d;
}

/* @implements 0x0a1454 us MulMat34Mat44Mat34RowRow
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 3x4 matrix, three passes over the source in a down-counting loop, pointer-walking the source with the +8 byte bias. */
Mat34 *MulMat34Mat44Mat34RowRow(Mat34 *d, const Mat44 *a, const Mat34 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 2;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * bf[0] + p[-1] * bf[1] + p[0] * bf[2];
        q[4] = p[-2] * bf[4] + p[-1] * bf[5] + p[0] * bf[6];
        q[8] = p[-2] * bf[8] + p[-1] * bf[9] + p[0] * bf[10];
        p += 4;
        q++;
    }
    return d;
}

/* @implements 0x0a150c us MulMat34Mat44Mat34RowCol
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 3x4 matrix, three passes over the source in a down-counting loop, pointer-walking the source with the +8 byte bias. */
Mat34 *MulMat34Mat44Mat34RowCol(Mat34 *d, const Mat44 *a, const Mat34 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 2;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * bf[0] + p[-1] * bf[4] + p[0] * bf[8];
        q[4] = p[-2] * bf[1] + p[-1] * bf[5] + p[0] * bf[9];
        q[8] = p[-2] * bf[2] + p[-1] * bf[6] + p[0] * bf[10];
        p += 4;
        q++;
    }
    return d;
}

/* @implements 0x0a15c4 us MulMat43Mat44Mat43ColRow
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 4x3 matrix, three passes over the source in a down-counting loop, pointer-walking the source with the +32 byte bias. */
Mat43 *MulMat43Mat44Mat43ColRow(Mat43 *d, const Mat44 *a, const Mat43 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 8;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-8] * bf[0] + p[-4] * bf[1] + p[0] * bf[2];
        q[3] = p[-8] * bf[3] + p[-4] * bf[4] + p[0] * bf[5];
        q[6] = p[-8] * bf[6] + p[-4] * bf[7] + p[0] * bf[8];
        q[9] = p[-8] * bf[9] + p[-4] * bf[10] + p[0] * bf[11];
        p += 1;
        q++;
    }
    return d;
}

/* @implements 0x0a16ac us MulMat43Mat44Mat43RowRow
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 4x3 matrix, three passes over the source in a down-counting loop, pointer-walking the source with the +8 byte bias. */
Mat43 *MulMat43Mat44Mat43RowRow(Mat43 *d, const Mat44 *a, const Mat43 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 2;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * bf[0] + p[-1] * bf[1] + p[0] * bf[2];
        q[3] = p[-2] * bf[3] + p[-1] * bf[4] + p[0] * bf[5];
        q[6] = p[-2] * bf[6] + p[-1] * bf[7] + p[0] * bf[8];
        q[9] = p[-2] * bf[9] + p[-1] * bf[10] + p[0] * bf[11];
        p += 4;
        q++;
    }
    return d;
}


void Mat34Transposed(Mat34 *o, const Mat34 *s) __asm__("_ZNK5Mat3410TransposedEv");
void Vec4SetTransposedProductMat34(Vec4 *o, const Mat34 *m, const Vec4 *a) __asm__("_ZN4Vec320SetTransposedProductERK5Mat34RKS_");
void Mat33Transposed(Mat33 *o, const Mat33 *s) __asm__("_ZNK5Mat3310TransposedEv");
void Vec4SetTransposedProductMat33(Vec4 *o, const Mat33 *m, const Vec4 *a) __asm__("_ZN4Vec320SetTransposedProductERK5Mat33RKS_");

/* Element (row, col) of a matrix with rows of three floats. */
inline float rtm01At3(const void *m, int row, int col)
{
    return ((const float *)m)[row * 3 + col];
}

inline float &rtm01Ref3(void *m, int row, int col)
{
    return ((float *)m)[row * 3 + col];
}

/* @implements 0x09eb40 us MulMat33Mat33Mat33ColRow
   WHAT IT DOES: Sets d[j][i] to the sum over k of a[k][i] * b[j][k] for two
   3x3 matrices (a transposed times b transposed).
   HOW: one column of d per pass. d and a have rows of the same length, so the offset of
   (row, i) is worked out once and serves both; a is read again for every result because d
   may be a.
   WAITS: no
   entry: d the result, a and b the factors; exit: d */
Mat33 *MulMat33Mat33Mat33ColRow(Mat33 *d, const Mat33 *a, const Mat33 *b)
{
    for (int i = 0; i < 3; i++) {
        rtm01Ref3(d, 0, i) = rtm01At3(a, 0, i) * rtm01At3(b, 0, 0)
            + rtm01At3(a, 1, i) * rtm01At3(b, 0, 1)
            + rtm01At3(a, 2, i) * rtm01At3(b, 0, 2);
        rtm01Ref3(d, 1, i) = rtm01At3(a, 0, i) * rtm01At3(b, 1, 0)
            + rtm01At3(a, 1, i) * rtm01At3(b, 1, 1)
            + rtm01At3(a, 2, i) * rtm01At3(b, 1, 2);
        rtm01Ref3(d, 2, i) = rtm01At3(a, 0, i) * rtm01At3(b, 2, 0)
            + rtm01At3(a, 1, i) * rtm01At3(b, 2, 1)
            + rtm01At3(a, 2, i) * rtm01At3(b, 2, 2);
    }
    return d;
}

/* @implements 0x09f158 us MulMat43Mat33Mat43ColRow
   WHAT IT DOES: Sets d[j][i] to the sum over k of a[k][i] * b[j][k] for a 3x3
   matrix a and a four-row matrix b (a transposed times b transposed).
   HOW: one column of d per pass. d and a have rows of the same length, so the offset of
   (row, i) is worked out once and serves both; a is read again for every result because d
   may be a.
   WAITS: no
   entry: d the result, a and b the factors; exit: d */
Mat43 *MulMat43Mat33Mat43ColRow(Mat43 *d, const Mat33 *a, const Mat43 *b)
{
    for (int i = 0; i < 3; i++) {
        rtm01Ref3(d, 0, i) = rtm01At3(a, 0, i) * rtm01At3(b, 0, 0)
            + rtm01At3(a, 1, i) * rtm01At3(b, 0, 1)
            + rtm01At3(a, 2, i) * rtm01At3(b, 0, 2);
        rtm01Ref3(d, 1, i) = rtm01At3(a, 0, i) * rtm01At3(b, 1, 0)
            + rtm01At3(a, 1, i) * rtm01At3(b, 1, 1)
            + rtm01At3(a, 2, i) * rtm01At3(b, 1, 2);
        rtm01Ref3(d, 2, i) = rtm01At3(a, 0, i) * rtm01At3(b, 2, 0)
            + rtm01At3(a, 1, i) * rtm01At3(b, 2, 1)
            + rtm01At3(a, 2, i) * rtm01At3(b, 2, 2);
        rtm01Ref3(d, 3, i) = rtm01At3(a, 0, i) * rtm01At3(b, 3, 0)
            + rtm01At3(a, 1, i) * rtm01At3(b, 3, 1)
            + rtm01At3(a, 2, i) * rtm01At3(b, 3, 2);
    }
    return d;
}

/* @implements 0x09ec14 us MulMat33Mat33Mat33ColCol
   WHAT IT DOES: Sets d[j][i] to the sum over k of a[k][i] * b[k][j] for two
   3x3 matrices (a transposed times b).
   HOW: one column of d per pass. d and a have rows of the same length, so the offset of
   (row, i) is worked out once and serves both; a is read again for every result because d
   may be a.
   WAITS: no
   entry: d the result, a and b the factors; exit: d */
Mat33 *MulMat33Mat33Mat33ColCol(Mat33 *d, const Mat33 *a, const Mat33 *b)
{
    for (int i = 0; i < 3; i++) {
        rtm01Ref3(d, 0, i) = rtm01At3(a, 0, i) * rtm01At3(b, 0, 0)
            + rtm01At3(a, 1, i) * rtm01At3(b, 1, 0)
            + rtm01At3(a, 2, i) * rtm01At3(b, 2, 0);
        rtm01Ref3(d, 1, i) = rtm01At3(a, 0, i) * rtm01At3(b, 0, 1)
            + rtm01At3(a, 1, i) * rtm01At3(b, 1, 1)
            + rtm01At3(a, 2, i) * rtm01At3(b, 2, 1);
        rtm01Ref3(d, 2, i) = rtm01At3(a, 0, i) * rtm01At3(b, 0, 2)
            + rtm01At3(a, 1, i) * rtm01At3(b, 1, 2)
            + rtm01At3(a, 2, i) * rtm01At3(b, 2, 2);
    }
    return d;
}

/* @implements 0x0a318c us Mat43pInverseRigid
   WHAT IT DOES: Inverts a rigid transform: the rotation part is transposed (Transposed) into d and the translation becomes the negated source translation rotated by the inverse (SetTransposedProduct). The destination row pointer is taken before the call. */
Mat44 *Mat43pInverseRigid(Mat44 *d, const Mat44 *s)
{
    Mat34 t;
    Vec4 r;
    Mat34Transposed(&t, (const Mat34 *)s);
    *(Mat34 *)d = t;
    const Vec3 *tr = (const Vec3 *)s->m[3];
    Vec4 n(-s->m[3][0], -tr->v[1], -tr->v[2], 1.0f);
    Vec4 *dt = (Vec4 *)d->m[3];
    Vec4SetTransposedProductMat34(&r, (const Mat34 *)d, &n);
    *dt = r;
    return d;
}

/* @implements 0x0a22cc us Mat43InverseRigid
   WHAT IT DOES: Inverts a 3x3 rotation plus translation transform: the rotation is transposed (Transposed) into d and the translation becomes the negated source translation rotated by the inverse (SetTransposedProduct). The destination row pointer is taken before the call. */
Mat43 *Mat43InverseRigid(Mat43 *d, const Mat43 *s)
{
    Mat33 t;
    Vec4 r;
    Mat33Transposed(&t, (const Mat33 *)s);
    *(Mat33 *)d = t;
    const Vec3 *tr = (const Vec3 *)s->m[3];
    Vec4 n(-s->m[3][0], -tr->v[1], -tr->v[2], 1.0f);
    Vec4 *dt = (Vec4 *)d->m[3];
    Vec4SetTransposedProductMat33(&r, (const Mat33 *)d, &n);
    *dt = r;
    return d;
}

/* @implements 0x0a1898 us MulMat44Mat44Mat44RowRow
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 4x4 matrix using only the first three columns of each source row, three passes over the source in a down-counting loop, pointer-walking the source with the +8 byte bias. */
Mat44 *MulMat44Mat44Mat44RowRow(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    const float *bf = (const float *)b;
    const float *p = (const float *)a + 2;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-2] * bf[0] + p[-1] * bf[1] + p[0] * bf[2];
        q[4] = p[-2] * bf[4] + p[-1] * bf[5] + p[0] * bf[6];
        q[8] = p[-2] * bf[8] + p[-1] * bf[9] + p[0] * bf[10];
        q[12] = p[-2] * bf[12] + p[-1] * bf[13] + p[0] * bf[14];
        p += 4;
        q++;
    }
    return d;
}

float FastAcosTable(float x);
/* @implements 0x09b1bc us QuatToRotationVector
   WHAT IT DOES: Builds a rotation vector from a quaternion: copies the axis part with a constant fourth component, then scales it by twice FastAcosTable of the quaternion's w over the axis length. */
void QuatToRotationVector(QuatC *d, const QuatC *q)
{
    *d = QuatC(q->v[0], q->v[1], q->v[2], 1.0f);
    float len = sqrtf(d->v[0] * d->v[0] + d->v[1] * d->v[1] + d->v[2] * d->v[2]);
    float s = 2.0f * FastAcosTable(q->v[3]) / len;
    d->v[0] *= s;
    d->v[1] *= s;
    d->v[2] *= s;
}

/* @implements 0x09b2a8 us QuatToRotationVectorDup
   WHAT IT DOES: Builds a rotation vector from a quaternion: copies the axis part with a constant fourth component, then scales it by twice FastAcosTable of the quaternion's w over the axis length. (Twin of QuatToRotationVector with its own constant.) */
void QuatToRotationVectorDup(QuatC *d, const QuatC *q)
{
    *d = QuatC(q->v[0], q->v[1], q->v[2], 1.0f);
    float len = sqrtf(d->v[0] * d->v[0] + d->v[1] * d->v[1] + d->v[2] * d->v[2]);
    float s = 2.0f * FastAcosTable(q->v[3]) / len;
    d->v[0] *= s;
    d->v[1] *= s;
    d->v[2] *= s;
}

/* @implements 0x0a365c us MulMat44Mat44Mat44ColRowAffine
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 4x4 matrix with the fourth row of the source added to the last result row, three passes in a down-counting loop. */
Mat44 *MulMat44Mat44Mat44ColRowAffine(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    const float *p = (const float *)a;
    const float *bf = (const float *)b;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[0] * bf[0] + p[4] * bf[1] + p[8] * bf[2];
        q[4] = p[0] * bf[4] + p[4] * bf[5] + p[8] * bf[6];
        q[8] = p[0] * bf[8] + p[4] * bf[9] + p[8] * bf[10];
        q[12] = p[0] * bf[12] + p[4] * bf[13] + p[8] * bf[14] + p[12];
        p++;
        q++;
    }
    return d;
}

/* @implements 0x0a27a0 us MulMat44Mat43Mat44ColRowAffine
   WHAT IT DOES: Sets d to the product of a 4x3 matrix by a 4x4 matrix with the fourth row of the source added to the last result row, three passes in a down-counting loop. */
Mat44 *MulMat44Mat43Mat44ColRowAffine(Mat44 *d, const Mat43 *a, const Mat44 *b)
{
    const float *p = (const float *)a + 6;
    const float *bf = (const float *)b;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-6] * bf[0] + p[-3] * bf[1] + p[0] * bf[2];
        q[4] = p[-6] * bf[4] + p[-3] * bf[5] + p[0] * bf[6];
        q[8] = p[-6] * bf[8] + p[-3] * bf[9] + p[0] * bf[10];
        q[12] = p[-6] * bf[12] + p[-3] * bf[13] + p[0] * bf[14] + p[3];
        p++;
        q++;
    }
    return d;
}

/* @implements 0x0a356c us MulMat43Mat44Mat43ColRowAffine
   WHAT IT DOES: Sets d to the product of a 4x4 matrix by a 4x3 matrix with the fourth row of the source added to the last result row, three passes in a down-counting loop. */
Mat43 *MulMat43Mat44Mat43ColRowAffine(Mat43 *d, const Mat44 *a, const Mat43 *b)
{
    const float *p = (const float *)a + 8;
    const float *bf = (const float *)b;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[-8] * bf[0] + p[-4] * bf[1] + p[0] * bf[2];
        q[3] = p[-8] * bf[3] + p[-4] * bf[4] + p[0] * bf[5];
        q[6] = p[-8] * bf[6] + p[-4] * bf[7] + p[0] * bf[8];
        q[9] = p[-8] * bf[9] + p[-4] * bf[10] + p[0] * bf[11] + p[4];
        p++;
        q++;
    }
    return d;
}

/* @implements 0x0a26b4 us MulMat43Mat43Mat43ColRowAffine
   WHAT IT DOES: Sets d to the product of two 4x3 matrices with the fourth row of the first added to the last result row, three passes in a down-counting loop. */
Mat43 *MulMat43Mat43Mat43ColRowAffine(Mat43 *d, const Mat43 *a, const Mat43 *b)
{
    const float *p = (const float *)a;
    const float *bf = (const float *)b;
    float *q = (float *)d;
    for (int i = 2; i >= 0; i--) {
        q[0] = p[0] * bf[0] + p[3] * bf[1] + p[6] * bf[2];
        q[3] = p[0] * bf[3] + p[3] * bf[4] + p[6] * bf[5];
        q[6] = p[0] * bf[6] + p[3] * bf[7] + p[6] * bf[8];
        q[9] = p[0] * bf[9] + p[3] * bf[10] + p[6] * bf[11] + p[9];
        p++;
        q++;
    }
    return d;
}

extern const float kRotationVectorToQuatEpsilon, kRotationVectorToQuatIdentityW, kRotationVectorToQuatDupEpsilon, kRotationVectorToQuatDupIdentityW;
float *WrapAngleSplitTurn(float *a);
void AxisAngleToQuatDup(Quat *d, const Vec4a *ax, int a);

/* @implements 0x09c1ec us RotationVectorToQuat
   WHAT IT DOES: Builds the rotation quaternion of a rotation vector: if its length is below a small epsilon the result is (0, 0, 0, 1); otherwise the unit axis and the length (adjusted through WrapAngleSplitTurn) go to AxisAngleToQuatDup and the result is copied out. */
void RotationVectorToQuat(Vec4a *d, const FVec3 *v)
{
    Vec4a ax;
    float s = sqrtf(v->v[0] * v->v[0] + v->v[1] * v->v[1] + v->v[2] * v->v[2]);
    if (s < kRotationVectorToQuatEpsilon) {
        d->v[2] = 0;
        d->v[1] = 0;
        d->v[0] = 0;
        d->v[3] = kRotationVectorToQuatIdentityW;
        return;
    }
    float n = s;
    float uy = v->v[1] / n;
    float uz = v->v[2] / n;
    ax = Vec4a(v->v[0] / n, uy, uz, 1.0f);
    Quat r;
    WrapAngleSplitTurn(&n);
    AxisAngleToQuatDup(&r, &ax, *(int *)&n);
    *d = *(Vec4a *)&r;
}

/* @implements 0x09c314 us RotationVectorToQuatDup
   WHAT IT DOES: The same as RotationVectorToQuat (twin at another address): builds the rotation quaternion of a rotation vector: if its length is below a small epsilon the result is (0, 0, 0, 1); otherwise the unit axis and the length (adjusted through WrapAngleSplitTurn) go to AxisAngleToQuatDup and the result is copied out. */
void RotationVectorToQuatDup(Vec4a *d, const FVec3 *v)
{
    Vec4a ax;
    float s = sqrtf(v->v[0] * v->v[0] + v->v[1] * v->v[1] + v->v[2] * v->v[2]);
    if (s < kRotationVectorToQuatDupEpsilon) {
        d->v[2] = 0;
        d->v[1] = 0;
        d->v[0] = 0;
        d->v[3] = kRotationVectorToQuatDupIdentityW;
        return;
    }
    float n = s;
    float uy = v->v[1] / n;
    float uz = v->v[2] / n;
    ax = Vec4a(v->v[0] / n, uy, uz, 1.0f);
    Quat r;
    WrapAngleSplitTurn(&n);
    AxisAngleToQuatDup(&r, &ax, *(int *)&n);
    *d = *(Vec4a *)&r;
}


}
}

/* ---- m210s: quaternion interpolation ---- */
namespace m210s {
struct Quat {
    float v[4];
    Quat() {}
    Quat(float x, float y, float z, float w)
    {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = w;
    }
};

inline Quat operator*(float s, const Quat &q)
{
    return Quat(s * q.v[0], s * q.v[1], s * q.v[2], s * q.v[3]);
}

inline Quat operator+(const Quat &a, const Quat &b)
{
    return Quat(a.v[0] + b.v[0], a.v[1] + b.v[1], a.v[2] + b.v[2], a.v[3] + b.v[3]);
}

/* Sets o to x + y. */
inline void Sum(Quat &o, const Quat &x, const Quat &y)
{
    o.v[0] = x.v[0] + y.v[0];
    o.v[1] = x.v[1] + y.v[1];
    o.v[2] = x.v[2] + y.v[2];
    o.v[3] = x.v[3] + y.v[3];
}

/* An angle in radians, passed by value in an integer register. */
union Angle {
    float a;
};

/* An angle wrapped into (-pi, pi] on construction (through WrapAngleSplitTurn, in memory). */
extern "C" float *WrapAngleSplitTurn(float *a);
struct WAng {
    float a;
    WAng(float x) : a(x) { WrapAngleSplitTurn(&a); }
};

extern "C" {
float FastAcosTable(float x);
float SinPolyHalfTurn(float a);

/* @implements 0x09ca50 us QuatSlerpAngle
   WHAT IT DOES: Quaternion interpolation from a toward b by a half angle: when a and b differ
   (1 - |a.b| above a small epsilon) o is a weighted sum of a and b whose weights are the
   sines of the wrapped angles (omega - t/2) and t/2 over sin(omega), omega the angle between
   them (b's weight negated when their dot product is negative); otherwise o is a copy of a.
   Returns o. t is read into a float local first (local-alloc then ties the half angle to
   it, not to the 0.5 constant). */
Quat *QuatSlerpAngle(Quat *o, const Quat *a, const Quat *b, Angle t)
{
    int flip;
    float cosom = a->v[0] * b->v[0] + a->v[1] * b->v[1] + a->v[2] * b->v[2] + a->v[3] * b->v[3];
    if (cosom < 0.0f) {
        cosom = -cosom;
        flip = 1;
    } else
        flip = 0;
    if (1.0f - cosom > 9.99999975e-06f) {
        float omega = FastAcosTable(cosom);
        float sinom = SinPolyHalfTurn(omega);
        float ta = t.a;
        WAng h(ta * 0.5f);
        WAng d(omega - h.a);
        float scale0 = SinPolyHalfTurn(d.a) / sinom;
        WAng e(ta * 0.5f);
        float scale1 = SinPolyHalfTurn(e.a) / sinom;
        if (flip)
            scale1 = -scale1;
        Sum(*o, scale0 * *a, scale1 * *b);
    } else
        *o = *a;
    return o;
}

/* @implements 0x09cc50 us QuatSlerp
   WHAT IT DOES: Spherical linear interpolation from quaternion a to b at t (through the
   shorter arc: b's weight is negated when the dot product is negative), falling back to a
   linear blend when the quaternions are nearly equal; writes o and returns it. The weight of
   b is kept in t itself. */
Quat *QuatSlerp(Quat *o, const Quat *a, const Quat *b, float t)
{
    float scale0;
    int flip;
    float cosom = a->v[0] * b->v[0] + a->v[1] * b->v[1] + a->v[2] * b->v[2] + a->v[3] * b->v[3];
    if (cosom < 0.0f) {
        cosom = -cosom;
        flip = 1;
    } else
        flip = 0;
    if (1.0f - cosom > 9.99999975e-06f) {
        float omega = FastAcosTable(cosom);
        float sinom = SinPolyHalfTurn(omega);
        scale0 = SinPolyHalfTurn((1.0f - t) * omega) / sinom;
        t = SinPolyHalfTurn(t * omega) / sinom;
    } else
        scale0 = 1.0f - t;
    if (flip)
        t = -t;
    *o = scale0 * *a;
    *o = *o + t * *b;
    return o;
}

/* @implements 0x09ce44 us QuatSlerpLongArc
   WHAT IT DOES: Spherical linear interpolation from quaternion a to b at t through the
   longer arc (twin of QuatSlerp with the test reversed: b's weight is negated and the cosine
   flipped when the dot product is not negative), falling back to a
   linear blend when the quaternions are nearly equal; writes o and returns it. The weight of
   b is kept in t itself. */
Quat *QuatSlerpLongArc(Quat *o, const Quat *a, const Quat *b, float t)
{
    float scale0;
    int flip;
    float cosom = a->v[0] * b->v[0] + a->v[1] * b->v[1] + a->v[2] * b->v[2] + a->v[3] * b->v[3];
    if (cosom >= 0.0f) {
        cosom = -cosom;
        flip = 1;
    } else
        flip = 0;
    if (1.0f - cosom > 9.99999975e-06f) {
        float omega = FastAcosTable(cosom);
        float sinom = SinPolyHalfTurn(omega);
        scale0 = SinPolyHalfTurn((1.0f - t) * omega) / sinom;
        t = SinPolyHalfTurn(t * omega) / sinom;
    } else
        scale0 = 1.0f - t;
    if (flip)
        t = -t;
    *o = scale0 * *a;
    *o = *o + t * *b;
    return o;
}

}
}

/* ---- m210c ---- */
namespace m210c {
struct Mat44 { float m[4][4]; };

extern "C" {
/* Element (row, col) of a matrix with rows of four floats. */
inline float rtm01At4(const void *m, int row, int col)
{
    return ((const float *)m)[row * 4 + col];
}

inline float &rtm01Ref4(void *m, int row, int col)
{
    return ((float *)m)[row * 4 + col];
}

/* @implements 0x0a12ac us MulMat44Mat44Mat44ColRow3
   WHAT IT DOES: Sets d[j][i] to the sum over k of a[k][i] * b[j][k] for the
   upper-left 3x3 of two 4x4 matrices.
   HOW: one column of d per pass. d and a have rows of the same length, so the offset of
   (row, i) is worked out once and serves both; a is read again for every result because d
   may be a.
   WAITS: no
   entry: d the result, a and b the factors; exit: d */
Mat44 *MulMat44Mat44Mat44ColRow3(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    for (int i = 0; i < 3; i++) {
        rtm01Ref4(d, 0, i) = rtm01At4(a, 0, i) * rtm01At4(b, 0, 0)
            + rtm01At4(a, 1, i) * rtm01At4(b, 0, 1)
            + rtm01At4(a, 2, i) * rtm01At4(b, 0, 2);
        rtm01Ref4(d, 1, i) = rtm01At4(a, 0, i) * rtm01At4(b, 1, 0)
            + rtm01At4(a, 1, i) * rtm01At4(b, 1, 1)
            + rtm01At4(a, 2, i) * rtm01At4(b, 1, 2);
        rtm01Ref4(d, 2, i) = rtm01At4(a, 0, i) * rtm01At4(b, 2, 0)
            + rtm01At4(a, 1, i) * rtm01At4(b, 2, 1)
            + rtm01At4(a, 2, i) * rtm01At4(b, 2, 2);
    }
    return d;
}

/* @implements 0x0a1794 us MulMat44Mat44Mat44ColRow4
   WHAT IT DOES: Sets d[j][i] to the sum over k of a[k][i] * b[j][k] for 4x4
   matrices (the upper-left 3x3 of a, all four rows of b).
   HOW: one column of d per pass. d and a have rows of the same length, so the offset of
   (row, i) is worked out once and serves both; a is read again for every result because d
   may be a.
   WAITS: no
   entry: d the result, a and b the factors; exit: d */
Mat44 *MulMat44Mat44Mat44ColRow4(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    for (int i = 0; i < 3; i++) {
        rtm01Ref4(d, 0, i) = rtm01At4(a, 0, i) * rtm01At4(b, 0, 0)
            + rtm01At4(a, 1, i) * rtm01At4(b, 0, 1)
            + rtm01At4(a, 2, i) * rtm01At4(b, 0, 2);
        rtm01Ref4(d, 1, i) = rtm01At4(a, 0, i) * rtm01At4(b, 1, 0)
            + rtm01At4(a, 1, i) * rtm01At4(b, 1, 1)
            + rtm01At4(a, 2, i) * rtm01At4(b, 1, 2);
        rtm01Ref4(d, 2, i) = rtm01At4(a, 0, i) * rtm01At4(b, 2, 0)
            + rtm01At4(a, 1, i) * rtm01At4(b, 2, 1)
            + rtm01At4(a, 2, i) * rtm01At4(b, 2, 2);
        rtm01Ref4(d, 3, i) = rtm01At4(a, 0, i) * rtm01At4(b, 3, 0)
            + rtm01At4(a, 1, i) * rtm01At4(b, 3, 1)
            + rtm01At4(a, 2, i) * rtm01At4(b, 3, 2);
    }
    return d;
}

/* @implements 0x0a1380 us MulMat44Mat44Mat44ColCol3
   WHAT IT DOES: Sets d[j][i] to the sum over k of a[k][i] * b[k][j] for the
   upper-left 3x3 of two 4x4 matrices.
   HOW: one column of d per pass. d and a have rows of the same length, so the offset of
   (row, i) is worked out once and serves both; a is read again for every result because d
   may be a.
   WAITS: no
   entry: d the result, a and b the factors; exit: d */
Mat44 *MulMat44Mat44Mat44ColCol3(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    for (int i = 0; i < 3; i++) {
        rtm01Ref4(d, 0, i) = rtm01At4(a, 0, i) * rtm01At4(b, 0, 0)
            + rtm01At4(a, 1, i) * rtm01At4(b, 1, 0)
            + rtm01At4(a, 2, i) * rtm01At4(b, 2, 0);
        rtm01Ref4(d, 1, i) = rtm01At4(a, 0, i) * rtm01At4(b, 0, 1)
            + rtm01At4(a, 1, i) * rtm01At4(b, 1, 1)
            + rtm01At4(a, 2, i) * rtm01At4(b, 2, 1);
        rtm01Ref4(d, 2, i) = rtm01At4(a, 0, i) * rtm01At4(b, 0, 2)
            + rtm01At4(a, 1, i) * rtm01At4(b, 1, 2)
            + rtm01At4(a, 2, i) * rtm01At4(b, 2, 2);
    }
    return d;
}

}
extern "C" {
void Mat44FromMat43p(Mat44 *r) __asm__("_ZN5Mat44C1ERK6Mat43p");
Mat44 *Mat44Invert(Mat44 *a) __asm__("_ZN5Mat446InvertEv");
void Mat43pFromMat44(Mat44 *d, const Mat44 *s) __asm__("_ZN6Mat43pC1ERK5Mat44");

/* @implements 0x0a2e98 us Mat43pInverse
   WHAT IT DOES: Builds a 4x4 matrix with Mat44::Mat44, runs it through Invert on a copy, and passes the result to Mat43p::Mat43p to fill the destination. */
Mat44 *Mat43pInverse(Mat44 *d)
{
    Mat44 t1;
    Mat44 t3;
    Mat44 t2;
    Mat44FromMat43p(&t1);
    t2 = t1;
    t3 = *Mat44Invert(&t2);
    Mat43pFromMat44(d, &t3);
    return d;
}

struct Quat2 { float v[4]; Quat2() {} Quat2(float x, float y, float z, float w) { v[0] = x; v[1] = y; v[2] = z; v[3] = w; } };
struct Vec3b { float v[3]; };
extern const float kQuatRotateVectorW, kQuatLerpOne, kQuatLerpLongArcOne;
Quat2 *c_qmul(Quat2 *d, const Quat2 *a, Quat2 b) __asm__("_ZN4Quat10SetProductERKS_S1_");
Quat2 c_qinv(const Quat2 *q) __asm__("_ZNK4Quat7InverseEv");

/* @draft 0x09c720 us QuatRotateVector
   WHAT IT DOES: Rotates the vector b by the quaternion q: multiplies q by (b, 1), then by the
   inverse of q, and returns the vector part with w = 1.
   HOW: the point is a whole quaternion copied before the first product and after the second;
   the last copy's w is never read, so only three words of it are left.
   WAITS: no
   entry: q the rotation, b the vector; exit: the rotated vector
   Remaining: 9 words: retail loads the last copy's three words in turn before the first store;
   here z is loaded before y, and y only after x is stored. The first scheduling pass copies the
   result's address to v0 right after the first store of that copy, in retail one step later, which
   gives the loads v0, v1 and a0 and leaves them free to go first. A three-float copy,
   separate named products and the point made by an inline function give the same words; a named
   result is built in place, without the last copy. That pass has two idle steps between the first two
   stores; the address fills the first, and two others would have to fill both. */
Quat2 *QuatSetProduct(Quat2 *d, const Quat2 *a, const Quat2 &b) __asm__("_ZN4Quat10SetProductERKS_S1_");

/* a * b. */
inline Quat2 operator*(const Quat2 &a, const Quat2 &b)
{
    Quat2 r;
    QuatSetProduct(&r, &a, b);
    return r;
}

Quat2 QuatRotateVector(const Quat2 *q, const Vec3b *b)
{
    Quat2 p;
    p = Quat2(b->v[0], b->v[1], b->v[2], 1.0f);
    p = *q * p * c_qinv(q);
    return Quat2(p.v[0], p.v[1], p.v[2], 1.0f);
}

inline float QuatDot(const Quat2 &a, const Quat2 &b)
{
    return a.v[0] * b.v[0] + a.v[1] * b.v[1] + a.v[2] * b.v[2] + a.v[3] * b.v[3];
}

/* s * q. */
inline Quat2 rtm01Scale(float s, const Quat2 &q)
{
    return Quat2(s * q.v[0], s * q.v[1], s * q.v[2], s * q.v[3]);
}

/* a + b. */
inline Quat2 rtm01Add(const Quat2 &a, const Quat2 &b)
{
    return Quat2(a.v[0] + b.v[0], a.v[1] + b.v[1], a.v[2] + b.v[2], a.v[3] + b.v[3]);
}

/* @implements 0x09c810 us QuatLerp
   WHAT IT DOES: Quaternion lerp: d = (1 - t) * a + (t or -t) * b, taking the negated weight
   when the dot product of a and b is negative.
   HOW: the linear end of QuatSlerp: d is set to the scaled a, then the scaled b is added.
   WAITS: no
   entry: d the result, a and b the ends, t the weight of b; exit: d */
Quat2 *QuatLerp(Quat2 *d, const Quat2 *a, const Quat2 *b, float t)
{
    float cosom = a->v[0] * b->v[0] + a->v[1] * b->v[1] + a->v[2] * b->v[2] + a->v[3] * b->v[3];
    float scale0 = 1.0f - t;
    if (cosom < 0.0f)
        t = -t;
    *d = rtm01Scale(scale0, *a);
    *d = rtm01Add(*d, rtm01Scale(t, *b));
    return d;
}

/* @implements 0x09c930 us QuatLerpLongArc
   WHAT IT DOES: Quaternion lerp: d = (1 - t) * a + (t or -t) * b, taking the negated weight
   when the dot product of a and b is not negative.
   HOW: the linear end of QuatSlerp: d is set to the scaled a, then the scaled b is added.
   WAITS: no
   entry: d the result, a and b the ends, t the weight of b; exit: d */
Quat2 *QuatLerpLongArc(Quat2 *d, const Quat2 *a, const Quat2 *b, float t)
{
    float cosom = a->v[0] * b->v[0] + a->v[1] * b->v[1] + a->v[2] * b->v[2] + a->v[3] * b->v[3];
    float scale0 = 1.0f - t;
    if (cosom >= 0.0f)
        t = -t;
    *d = rtm01Scale(scale0, *a);
    *d = rtm01Add(*d, rtm01Scale(t, *b));
    return d;
}

}

/* Rotation matrix to rotation vector: the antisymmetric part gives the axis and acos of the
   clamped trace the angle; near 0 or pi it goes through Euler angles and a quaternion. */
struct Vec3 { float v[3]; };
struct Quat4 { float v[4]; };
extern "C" {
float c_acos(float x) __asm__("FastAcosTable");
float c_atan2(float y, float x) __asm__("Atan2PolyUnchecked");
float *c_wrap(float *a) __asm__("WrapAngleSplitTurn");
void c_eul2quat(Quat4 *o, const void *in) __asm__("EulerToQuatDup");
void c_quat2rv(Quat4 *o, const Quat4 *a) __asm__("QuatToRotationVectorDup");
}
struct Ang {
    float a;
    Ang() : a(0.0f) {}
    Ang(float x) : a(x) { c_wrap(&a); }
};
union AngI { int a; float f; AngI() : a(0) {} AngI(const Ang &o) { a = *(const int *)&o; } };
struct Euler {
    AngI e[3];
    float w;
    Euler() __attribute__((always_inline));
};
inline Euler::Euler()
{
    e[0] = Ang(0.0f);
    e[1] = Ang(0.0f);
    e[2] = Ang(0.0f);
    w = 0.0f;
}
extern "C" {
extern const float kMat33ToRotationVectorAxisEpsilon, kMat33ToRotationVectorTraceMin, kMat33ToRotationVectorTraceMax, kMat33ToRotationVectorOne, kMat33ToRotationVectorHalf, kMat33ToRotationVectorGimbalEpsilon;
extern const float kMat33ToRotationVectorDupAxisEpsilon, kMat33ToRotationVectorDupTraceMin, kMat33ToRotationVectorDupTraceMax, kMat33ToRotationVectorDupOne, kMat33ToRotationVectorDupHalf, kMat33ToRotationVectorDupGimbalEpsilon;
extern const float kMat34ToRotationVectorAxisEpsilon, kMat34ToRotationVectorTraceMin, kMat34ToRotationVectorTraceMax, kMat34ToRotationVectorOne, kMat34ToRotationVectorHalf, kMat34ToRotationVectorGimbalEpsilon;
extern const float kMat34ToRotationVectorDupAxisEpsilon, kMat34ToRotationVectorDupTraceMin, kMat34ToRotationVectorDupTraceMax, kMat34ToRotationVectorDupOne, kMat34ToRotationVectorDupHalf, kMat34ToRotationVectorDupGimbalEpsilon;

extern const float kMat33ToQuatGimbalEpsilon, kMat33ToQuatDupGimbalEpsilon, kMat34ToQuatGimbalEpsilon, kMat34ToQuatDupGimbalEpsilon;

/* @implements 0x09e5a0 us Mat33ToQuatViaEuler
   WHAT IT DOES: Converts a rotation matrix (3x3, rows of three) to a quaternion through Euler angles: the angles are each wrapped by
   WrapAngleSplitTurn, with a gimbal fallback when the cosine of the middle angle is tiny, and EulerToQuatDup builds the quaternion.
   HOW: the Euler path of Mat33ToRotationVector without its axis shortcut.
   WAITS: no
   entry: d = result quaternion, m = the matrix; exit: d filled  */
void Mat33ToQuatViaEuler(Quat4 *d, const float *m)
{
    Euler e;
    float cy = sqrtf(m[0] * m[0] + m[1] * m[1]);
    if (cy > kMat33ToQuatGimbalEpsilon) {
        e.e[0] = Ang(c_atan2(m[5], m[8]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(c_atan2(m[1], m[0]));
    } else {
        e.e[0] = Ang(c_atan2(-m[7], m[4]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(0.0f);
    }
    Quat4 q;
    c_eul2quat(&q, &e);
    *d = q;
}

/* @implements 0x09e770 us Mat33ToQuatViaEulerDup
   WHAT IT DOES: Converts a rotation matrix (3x3, rows of three) to a quaternion through Euler angles: the angles are each wrapped by
   WrapAngleSplitTurn, with a gimbal fallback when the cosine of the middle angle is tiny, and EulerToQuatDup builds the quaternion.
   HOW: the Euler path of Mat33ToRotationVector without its axis shortcut.
   WAITS: no
   entry: d = result quaternion, m = the matrix; exit: d filled  */
void Mat33ToQuatViaEulerDup(Quat4 *d, const float *m)
{
    Euler e;
    float cy = sqrtf(m[0] * m[0] + m[1] * m[1]);
    if (cy > kMat33ToQuatDupGimbalEpsilon) {
        e.e[0] = Ang(c_atan2(m[5], m[8]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(c_atan2(m[1], m[0]));
    } else {
        e.e[0] = Ang(c_atan2(-m[7], m[4]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(0.0f);
    }
    Quat4 q;
    c_eul2quat(&q, &e);
    *d = q;
}

/* @implements 0x0a0a2c us Mat34ToQuatViaEuler
   WHAT IT DOES: Converts a rotation matrix (3x4, rows of four) to a quaternion through Euler angles: the angles are each wrapped by
   WrapAngleSplitTurn, with a gimbal fallback when the cosine of the middle angle is tiny, and EulerToQuatDup builds the quaternion.
   HOW: the Euler path of Mat34ToRotationVector without its axis shortcut.
   WAITS: no
   entry: d = result quaternion, m = the matrix; exit: d filled  */
void Mat34ToQuatViaEuler(Quat4 *d, const float *m)
{
    Euler e;
    float cy = sqrtf(m[0] * m[0] + m[1] * m[1]);
    if (cy > kMat34ToQuatGimbalEpsilon) {
        e.e[0] = Ang(c_atan2(m[6], m[10]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(c_atan2(m[1], m[0]));
    } else {
        e.e[0] = Ang(c_atan2(-m[9], m[5]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(0.0f);
    }
    Quat4 q;
    c_eul2quat(&q, &e);
    *d = q;
}

/* @implements 0x0a0bfc us Mat34ToQuatViaEulerDup
   WHAT IT DOES: Converts a rotation matrix (3x4, rows of four) to a quaternion through Euler angles: the angles are each wrapped by
   WrapAngleSplitTurn, with a gimbal fallback when the cosine of the middle angle is tiny, and EulerToQuatDup builds the quaternion.
   HOW: the Euler path of Mat34ToRotationVector without its axis shortcut.
   WAITS: no
   entry: d = result quaternion, m = the matrix; exit: d filled  */
void Mat34ToQuatViaEulerDup(Quat4 *d, const float *m)
{
    Euler e;
    float cy = sqrtf(m[0] * m[0] + m[1] * m[1]);
    if (cy > kMat34ToQuatDupGimbalEpsilon) {
        e.e[0] = Ang(c_atan2(m[6], m[10]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(c_atan2(m[1], m[0]));
    } else {
        e.e[0] = Ang(c_atan2(-m[9], m[5]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(0.0f);
    }
    Quat4 q;
    c_eul2quat(&q, &e);
    *d = q;
}

/* @implements 0x0a4408 us Mat33ToRotationVector
   WHAT IT DOES: Converts a rotation matrix (3x3, rows of three) to a rotation vector in d: if the antisymmetric part of the matrix is above a small threshold the axis is that part scaled to the angle acos((clamped trace - 1) / 2); otherwise it extracts Euler angles (each wrapped by WrapAngleSplitTurn, with a gimbal fallback when the cosine of the middle angle is tiny), builds a quaternion with EulerToQuatDup and converts it with QuatToRotationVectorDup. */
void Mat33ToRotationVector(Vec3 *d, const float *m)
{
    d->v[0] = m[5] - m[7];
    d->v[1] = m[6] - m[2];
    d->v[2] = m[1] - m[3];
    if (fabsf(d->v[0]) > kMat33ToRotationVectorAxisEpsilon || fabsf(d->v[1]) > kMat33ToRotationVectorAxisEpsilon || fabsf(d->v[2]) > kMat33ToRotationVectorAxisEpsilon) {
        float tr = m[0] + m[4] + m[8];
        if (tr <= kMat33ToRotationVectorTraceMin)
            tr = kMat33ToRotationVectorTraceMin;
        else if (tr >= kMat33ToRotationVectorTraceMax)
            tr = kMat33ToRotationVectorTraceMax;
        float ang = c_acos((tr - kMat33ToRotationVectorOne) * kMat33ToRotationVectorHalf);
        float s = ang / sqrtf(d->v[0] * d->v[0] + d->v[1] * d->v[1] + d->v[2] * d->v[2]);
        d->v[0] *= s;
        d->v[1] *= s;
        d->v[2] *= s;
        return;
    }
    Euler e;
    float cy = sqrtf(m[0] * m[0] + m[1] * m[1]);
    if (cy > kMat33ToRotationVectorGimbalEpsilon) {
        e.e[0] = Ang(c_atan2(m[5], m[8]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(c_atan2(m[1], m[0]));
    } else {
        e.e[0] = Ang(c_atan2(-m[7], m[4]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(0.0f);
    }
    Quat4 r;
    Quat4 q;
    c_eul2quat(&q, &e);
    c_quat2rv(&r, &q);
    *(Quat4 *)d = r;
}

/* @implements 0x0a4724 us Mat33ToRotationVectorDup
   WHAT IT DOES: Converts a rotation matrix (3x3, rows of three) to a rotation vector in d: if the antisymmetric part of the matrix is above a small threshold the axis is that part scaled to the angle acos((clamped trace - 1) / 2); otherwise it extracts Euler angles (each wrapped by WrapAngleSplitTurn, with a gimbal fallback when the cosine of the middle angle is tiny), builds a quaternion with EulerToQuatDup and converts it with QuatToRotationVectorDup. */
void Mat33ToRotationVectorDup(Vec3 *d, const float *m)
{
    d->v[0] = m[5] - m[7];
    d->v[1] = m[6] - m[2];
    d->v[2] = m[1] - m[3];
    if (fabsf(d->v[0]) > kMat33ToRotationVectorDupAxisEpsilon || fabsf(d->v[1]) > kMat33ToRotationVectorDupAxisEpsilon || fabsf(d->v[2]) > kMat33ToRotationVectorDupAxisEpsilon) {
        float tr = m[0] + m[4] + m[8];
        if (tr <= kMat33ToRotationVectorDupTraceMin)
            tr = kMat33ToRotationVectorDupTraceMin;
        else if (tr >= kMat33ToRotationVectorDupTraceMax)
            tr = kMat33ToRotationVectorDupTraceMax;
        float ang = c_acos((tr - kMat33ToRotationVectorDupOne) * kMat33ToRotationVectorDupHalf);
        float s = ang / sqrtf(d->v[0] * d->v[0] + d->v[1] * d->v[1] + d->v[2] * d->v[2]);
        d->v[0] *= s;
        d->v[1] *= s;
        d->v[2] *= s;
        return;
    }
    Euler e;
    float cy = sqrtf(m[0] * m[0] + m[1] * m[1]);
    if (cy > kMat33ToRotationVectorDupGimbalEpsilon) {
        e.e[0] = Ang(c_atan2(m[5], m[8]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(c_atan2(m[1], m[0]));
    } else {
        e.e[0] = Ang(c_atan2(-m[7], m[4]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(0.0f);
    }
    Quat4 r;
    Quat4 q;
    c_eul2quat(&q, &e);
    c_quat2rv(&r, &q);
    *(Quat4 *)d = r;
}

/* @implements 0x0a4a40 us Mat34ToRotationVector
   WHAT IT DOES: Converts a rotation matrix (3x4, rows of four) to a rotation vector in d: if the antisymmetric part of the matrix is above a small threshold the axis is that part scaled to the angle acos((clamped trace - 1) / 2); otherwise it extracts Euler angles (each wrapped by WrapAngleSplitTurn, with a gimbal fallback when the cosine of the middle angle is tiny), builds a quaternion with EulerToQuatDup and converts it with QuatToRotationVectorDup. */
void Mat34ToRotationVector(Vec3 *d, const float *m)
{
    d->v[0] = m[6] - m[9];
    d->v[1] = m[8] - m[2];
    d->v[2] = m[1] - m[4];
    if (fabsf(d->v[0]) > kMat34ToRotationVectorAxisEpsilon || fabsf(d->v[1]) > kMat34ToRotationVectorAxisEpsilon || fabsf(d->v[2]) > kMat34ToRotationVectorAxisEpsilon) {
        float tr = m[0] + m[5] + m[10];
        if (tr <= kMat34ToRotationVectorTraceMin)
            tr = kMat34ToRotationVectorTraceMin;
        else if (tr >= kMat34ToRotationVectorTraceMax)
            tr = kMat34ToRotationVectorTraceMax;
        float ang = c_acos((tr - kMat34ToRotationVectorOne) * kMat34ToRotationVectorHalf);
        float s = ang / sqrtf(d->v[0] * d->v[0] + d->v[1] * d->v[1] + d->v[2] * d->v[2]);
        d->v[0] *= s;
        d->v[1] *= s;
        d->v[2] *= s;
        return;
    }
    Euler e;
    float cy = sqrtf(m[0] * m[0] + m[1] * m[1]);
    if (cy > kMat34ToRotationVectorGimbalEpsilon) {
        e.e[0] = Ang(c_atan2(m[6], m[10]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(c_atan2(m[1], m[0]));
    } else {
        e.e[0] = Ang(c_atan2(-m[9], m[5]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(0.0f);
    }
    Quat4 r;
    Quat4 q;
    c_eul2quat(&q, &e);
    c_quat2rv(&r, &q);
    *(Quat4 *)d = r;
}

/* @implements 0x0a4d5c us Mat34ToRotationVectorDup
   WHAT IT DOES: Converts a rotation matrix (3x4, rows of four) to a rotation vector in d: if the antisymmetric part of the matrix is above a small threshold the axis is that part scaled to the angle acos((clamped trace - 1) / 2); otherwise it extracts Euler angles (each wrapped by WrapAngleSplitTurn, with a gimbal fallback when the cosine of the middle angle is tiny), builds a quaternion with EulerToQuatDup and converts it with QuatToRotationVectorDup. */
void Mat34ToRotationVectorDup(Vec3 *d, const float *m)
{
    d->v[0] = m[6] - m[9];
    d->v[1] = m[8] - m[2];
    d->v[2] = m[1] - m[4];
    if (fabsf(d->v[0]) > kMat34ToRotationVectorDupAxisEpsilon || fabsf(d->v[1]) > kMat34ToRotationVectorDupAxisEpsilon || fabsf(d->v[2]) > kMat34ToRotationVectorDupAxisEpsilon) {
        float tr = m[0] + m[5] + m[10];
        if (tr <= kMat34ToRotationVectorDupTraceMin)
            tr = kMat34ToRotationVectorDupTraceMin;
        else if (tr >= kMat34ToRotationVectorDupTraceMax)
            tr = kMat34ToRotationVectorDupTraceMax;
        float ang = c_acos((tr - kMat34ToRotationVectorDupOne) * kMat34ToRotationVectorDupHalf);
        float s = ang / sqrtf(d->v[0] * d->v[0] + d->v[1] * d->v[1] + d->v[2] * d->v[2]);
        d->v[0] *= s;
        d->v[1] *= s;
        d->v[2] *= s;
        return;
    }
    Euler e;
    float cy = sqrtf(m[0] * m[0] + m[1] * m[1]);
    if (cy > kMat34ToRotationVectorDupGimbalEpsilon) {
        e.e[0] = Ang(c_atan2(m[6], m[10]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(c_atan2(m[1], m[0]));
    } else {
        e.e[0] = Ang(c_atan2(-m[9], m[5]));
        e.e[1] = Ang(c_atan2(-m[2], cy));
        e.e[2] = Ang(0.0f);
    }
    Quat4 r;
    Quat4 q;
    c_eul2quat(&q, &e);
    c_quat2rv(&r, &q);
    *(Quat4 *)d = r;
}


struct EulOut {
    AngI e[3];
    int order;
    static void *operator new(unsigned, void *p) { return p; }
    EulOut(const float *m, int order_, const float &eps) __attribute__((always_inline));
};
extern "C" { extern const signed char EulerAxisOrderTable[]; }
inline EulOut::EulOut(const float *m, int order_, const float &eps)
{
    const signed char *t = EulerAxisOrderTable + order_ * 3;
    int i = t[0];
    int j = t[1];
    int k = t[2];
    int i3 = 3 * i;
    float cy = sqrtf(m[i3 + i] * m[i3 + i] + m[i3 + j] * m[i3 + j]);
    if (cy > eps) {
        e[i] = Ang(c_atan2(m[3 * j + k], m[4 * k]));
        e[j] = Ang(c_atan2(-m[i3 + k], cy));
        e[k] = Ang(c_atan2(m[i3 + j], m[i3 + i]));
    } else {
        e[i] = Ang(c_atan2(-m[3 * k + j], m[4 * j]));
        e[j] = Ang(c_atan2(-m[i3 + k], cy));
        e[k] = Ang(0.0f);
    }
    if (order_ & 1) {
        e[0] = Ang(-*(float *)&e[0]);
        e[1] = Ang(-*(float *)&e[1]);
        e[2] = Ang(-*(float *)&e[2]);
    }
    order = order_;
}
extern "C" { extern const float kMat33ToEulerGimbalEpsilon; extern const float kMat33ToEulerDupGimbalEpsilon; }
/* Element (row, col) of a 3x3 matrix. */
inline float rtm01Elem(const float *m, int row, int col)
{
    return m[row * 3 + col];
}

/* The Euler angles of a 3x3 matrix with their axis order code (EulOut's layout). */
struct rtm01Euler {
    AngI e[3];
    int order;
    static void *operator new(unsigned, void *p) { return p; }
    rtm01Euler(const float *m, int order_, const float &eps) __attribute__((always_inline));
};
inline rtm01Euler::rtm01Euler(const float *m, int order_, const float &eps)
{
    const signed char *t = EulerAxisOrderTable + order_ * 3;
    int i = t[0];
    int j = t[1];
    int k = t[2];
    float cy = sqrtf(rtm01Elem(m, i, i) * rtm01Elem(m, i, i) + rtm01Elem(m, i, j) * rtm01Elem(m, i, j));
    if (cy > eps) {
        e[i] = Ang(c_atan2(rtm01Elem(m, j, k), rtm01Elem(m, k, k)));
        e[j] = Ang(c_atan2(-rtm01Elem(m, i, k), cy));
        e[k] = Ang(c_atan2(rtm01Elem(m, i, j), rtm01Elem(m, i, i)));
    } else {
        e[i] = Ang(c_atan2(-rtm01Elem(m, k, j), rtm01Elem(m, j, j)));
        e[j] = Ang(c_atan2(-rtm01Elem(m, i, k), cy));
        e[k] = Ang(0.0f);
    }
    if (order_ & 1) {
        e[0] = Ang(-*(float *)&e[0]);
        e[1] = Ang(-*(float *)&e[1]);
        e[2] = Ang(-*(float *)&e[2]);
    }
    order = order_;
}

/* @implements 0x0a3938 us Mat33ToEuler
   WHAT IT DOES: Extracts three Euler angles from a 3x3 rotation matrix for an axis order code
   (0 to 23: an axis triple in EulerAxisOrderTable, the low bit the parity).
   HOW: the middle angle comes from the off-axis element and the length of the other two in its
   row; when that length is tiny (gimbal lock) the last angle is 0. Every angle is wrapped, and
   negated and wrapped again for odd parity. Elements are taken by row and column, the diagonal
   ones too.
   WAITS: no
   entry: d the result, m the matrix, order the axis order; exit: none */
void Mat33ToEuler(EulOut *d, const float *m, int order)
{
    new (d) rtm01Euler(m, order, kMat33ToEulerGimbalEpsilon);
}

/* @implements 0x0a3bf8 us Mat33ToEulerDup
   WHAT IT DOES: Extracts three Euler angles from a 3x3 rotation matrix for an axis order code
   (0 to 23: an axis triple in EulerAxisOrderTable, the low bit the parity).
   HOW: the middle angle comes from the off-axis element and the length of the other two in its
   row; when that length is tiny (gimbal lock) the last angle is 0. Every angle is wrapped, and
   negated and wrapped again for odd parity. Elements are taken by row and column, the diagonal
   ones too.
   WAITS: no
   entry: d the result, m the matrix, order the axis order; exit: none */
void Mat33ToEulerDup(EulOut *d, const float *m, int order)
{
    new (d) rtm01Euler(m, order, kMat33ToEulerDupGimbalEpsilon);
}

struct EulOutB {
    AngI e[3];
    int order;
    static void *operator new(unsigned, void *p) { return p; }
    EulOutB(const float *m, int order_, const float &eps) __attribute__((always_inline));
};
inline EulOutB::EulOutB(const float *m, int order_, const float &eps)
{
    const signed char *t = EulerAxisOrderTable + order_ * 3;
    int i = t[0];
    int j = t[1];
    int k = t[2];
    int i4 = 4 * i;
    float cy = sqrtf(m[i4 + i] * m[i4 + i] + m[i4 + j] * m[i4 + j]);
    if (cy > eps) {
        e[i] = Ang(c_atan2(m[4 * j + k], m[5 * k]));
        e[j] = Ang(c_atan2(-m[i4 + k], cy));
        e[k] = Ang(c_atan2(m[i4 + j], m[i4 + i]));
    } else {
        e[i] = Ang(c_atan2(-m[4 * k + j], m[5 * j]));
        e[j] = Ang(c_atan2(-m[i4 + k], cy));
        e[k] = Ang(0.0f);
    }
    if (order_ & 1) {
        e[0] = Ang(-*(float *)&e[0]);
        e[1] = Ang(-*(float *)&e[1]);
        e[2] = Ang(-*(float *)&e[2]);
    }
    order = order_;
}
extern "C" { extern const float kMat34ToEulerGimbalEpsilon; extern const float kMat34ToEulerDupGimbalEpsilon; }

/* @implements 0x0a3eb8 us Mat34ToEuler
   WHAT IT DOES: Extracts three Euler angles from a 3x3 rotation matrix for the axis order code (0..23, three signed bytes per order in the table at EulerAxisOrderTable plus a parity bit): the middle angle from atan2 of the off-axis element and the sqrt of the sum of squares of two elements, with the gimbal-lock fallback when that is below a threshold; every angle is wrapped by WrapAngleSplitTurn, negated first when the order's low bit is set; the rows of the matrix are four floats wide. */
void Mat34ToEuler(EulOutB *d, const float *m, int order)
{
    new (d) EulOutB(m, order, kMat34ToEulerGimbalEpsilon);
}

/* @implements 0x0a4160 us Mat34ToEulerDup
   WHAT IT DOES: Extracts three Euler angles from a 3x3 rotation matrix for the axis order code (0..23, three signed bytes per order in the table at EulerAxisOrderTable plus a parity bit): the middle angle from atan2 of the off-axis element and the sqrt of the sum of squares of two elements, with the gimbal-lock fallback when that is below a threshold; every angle is wrapped by WrapAngleSplitTurn, negated first when the order's low bit is set; the rows of the matrix are four floats wide. */
void Mat34ToEulerDup(EulOutB *d, const float *m, int order)
{
    new (d) EulOutB(m, order, kMat34ToEulerDupGimbalEpsilon);
}

}
}
