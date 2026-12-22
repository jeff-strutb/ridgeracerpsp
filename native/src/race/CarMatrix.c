/* CarMatrix.c: a car's rotation turned about its own axes, products of rotations with either of them taken
 * transposed, and calls of the math library for the car's code. A rotation's fourth column is never touched.
 */
#include "race/CarMatrix.h"

/* Turns m about one of its own axes (0, 1, 2 for x, y, z). The original wraps the angle after it has made
   quarter turns of it, as if they were radians: past pi quarter turns (half a turn and more) that takes 2 pi
   of them off, which is not a whole number of turns. */
static Mat34 *turn(Mat34 *m, int axis, Angle a)
{
    int i = (axis + 1) % 3, j = (axis + 2) % 3;
    Angle q = { a.a * 0.6366197466850281f };
    float c, s;
    Mat34 r;
    WrapAngleSplitTurn(&q);
    c = rr_vcos(q.a);
    s = rr_vsin(q.a);
    Mat34_SetIdentity(&r);
    r.m[i][i] = c;
    r.m[i][j] = s;
    r.m[j][i] = -s;
    r.m[j][j] = c;
    return Mat3Mul(m, m, &r);
}

/* @from 0x0a6990 */
Mat34 *Mat3RotateX(Mat34 *m, Angle a) { return turn(m, 0, a); }

/* @from 0x0a6a04 */
Mat34 *Mat3RotateY(Mat34 *m, Angle a) { return turn(m, 1, a); }

/* @from 0x0a6a78 */
Mat34 *Mat3RotateZ(Mat34 *m, Angle a) { return turn(m, 2, a); }

/* d = b * a. b's rows are bk floats apart and the elements of a row bs; a's columns are aj apart and the
   elements of a column as. d may be a or b. */
static Mat34 *product(Mat34 *d, const float *b, int bk, int bs, const float *a, int as, int aj)
{
    float r[3][3];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            r[i][j] = b[i * bk] * a[j * aj] + b[i * bk + bs] * a[j * aj + as]
                    + b[i * bk + 2 * bs] * a[j * aj + 2 * as];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            d->m[i][j] = r[i][j];
    return d;
}

/* @from 0x0a6aec
   b, then a. */
Mat34 *Mat3Mul(Mat34 *d, const Mat34 *a, const Mat34 *b) { return product(d, b->f, 4, 1, a->f, 4, 1); }

/* @from 0x0a6b20
   The same with b's fourth row in the place of its third: b is a whole transform, and its translation goes
   in. */
Mat34 *Mat3MulReloadLast(Mat34 *d, const Mat34 *a, const Mat34 *b)
{
    const Mat44 *whole = (const Mat44 *)b;
    Mat34 t = *b;
    for (int j = 0; j < 3; j++)
        t.m[2][j] = whole->m[3][j];
    return Mat3Mul(d, a, &t);
}

/* @from 0x0a6b58
   b transposed, then a. */
Mat34 *Mat3MulBankE100(Mat34 *d, const Mat34 *a, const Mat34 *b) { return product(d, b->f, 1, 4, a->f, 4, 1); }

/* @from 0x0a6b8c
   b, then a transposed. */
Mat34 *Mat3MulBankE000(Mat34 *d, const Mat34 *a, const Mat34 *b) { return product(d, b->f, 4, 1, a->f, 1, 4); }

/* @from 0x0a6bc0
   Both transposed. */
Mat34 *Mat3MulBanks(Mat34 *d, const Mat34 *a, const Mat34 *b) { return product(d, b->f, 1, 4, a->f, 1, 4); }

/* The result's w is left alone. */
static Vec4 *put(Vec4 *d, float x, float y, float z)
{
    d->x = x;
    d->y = y;
    d->z = z;
    return d;
}

/* @from 0x0a6bf4
   v * m. */
Vec4 *Vec3TransformBankE100(Vec4 *d, const Mat34 *m, const Vec4 *v)
{
    float x = v->x, y = v->y, z = v->z;
    return put(d, m->m[0][0] * x + m->m[1][0] * y + m->m[2][0] * z,
               m->m[0][1] * x + m->m[1][1] * y + m->m[2][1] * z,
               m->m[0][2] * x + m->m[1][2] * y + m->m[2][2] * z);
}

/* @from 0x0a6c18
   Each row dot v. */
Vec4 *Vec3TransformM100(Vec4 *d, const Mat34 *m, const Vec4 *v)
{
    float x = v->x, y = v->y, z = v->z;
    return put(d, m->m[0][0] * x + m->m[0][1] * y + m->m[0][2] * z,
               m->m[1][0] * x + m->m[1][1] * y + m->m[1][2] * z,
               m->m[2][0] * x + m->m[2][1] * y + m->m[2][2] * z);
}

/* @from 0x0a6c3c */
Mat44 *Mat4Identity(Mat44 *m)
{
    *m = mat44_identity();
    return m;
}

/* @from 0x0a6c74 */
void Mat43pInvertRigidWrap(Mat43p *m) { Mat43pInvertRigid(m); }

/* @from 0x0a6c90
   d = src, then d. The product leaves the fourth column alone, and so d keeps its own. */
Mat44 *Mat44MulAffineInPlaceWrap(Mat44 *d, const Mat44 *src)
{
    Mat44 t = *d;
    MulMat44Mat44Mat44ColRowAffine(&t, d, src);
    *d = t;
    return d;
}

/* @from 0x0a6cfc */
Mat43p *Mat43pInverseRigidWrap(Mat43p *d, const Mat43p *s) { return Mat43pInverseRigid(d, s); }

/* @from 0x0a6d24 */
Mat44 *Mat44MulAffineWrap(Mat44 *d, const Mat44 *a, const Mat44 *b)
{
    return MulMat44Mat44Mat44ColRowAffine(d, a, b);
}

/* @from 0x0a6d4c */
Vec3 *Vec3SetTransformedPointMat43pWrap(Vec3 *d, const Mat43p *m, const Vec3 *v)
{
    return Vec3_SetTransformedPoint43p(d, m, v);
}

/* @from 0x0a6d74 */
void Mat44SetIdentityWrap(Mat44 *m) { Mat44_SetIdentity(m); }

/* @from 0x0a6d90
   d = src, then d. */
Mat44 *Mat44SetProductInPlaceWrap(Mat44 *d, const Mat44 *src)
{
    Mat44 t;
    Mat44_SetProduct(&t, d, src);
    *d = t;
    return d;
}

/* @from 0x0a6dfc */
Mat44 *Mat44SetProductWrap(Mat44 *d, const Mat44 *a, const Mat44 *b) { return Mat44_SetProduct(d, a, b); }

/* @from 0x0a6e24 */
Vec4 *Vec4SetTransposedProductWrap(Vec4 *d, const Mat44 *m, const Vec4 *v)
{
    return Vec4_SetTransposedProduct(d, m, v);
}

/* @from 0x0a6e4c */
void QuatNormalizeWrap(Quat *q) { Quat_Normalize(q); }

/* @from 0x0a6e68 */
void QuatInvertWrap(Quat *q) { Quat_Invert(q); }

/* @from 0x0a6e84
   d = d * src. */
Quat *QuatSetProductInPlaceWrap(Quat *d, const Quat *src)
{
    Quat t;
    Quat_SetProduct(&t, d, src);
    *d = t;
    return d;
}

/* @from 0x0a6ed8 */
Quat *QuatInverseWrap(Quat *d, const Quat *q)
{
    *d = Quat_Inverse(q);
    return d;
}

/* @from 0x0a6f00 */
float QuatNormWrap(const Quat *q) { return Quat_Norm(q); }

/* @from 0x0a6f1c */
Quat *QuatSetProductWrap(Quat *d, const Quat *a, const Quat *b) { return Quat_SetProduct(d, a, b); }

/* @from 0x0a6f44
   The original stores a w of 1 as well. */
Vec3 *QuatRotateVectorWrap(Vec3 *d, const Quat *q, const Vec3 *v)
{
    Quat r = QuatRotateVector(q, v);
    *d = v3_make(r.x, r.y, r.z);
    return d;
}
