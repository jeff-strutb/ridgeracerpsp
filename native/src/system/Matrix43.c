/* Matrix43.c: Mat43, a rotation in three rows and a translation in the fourth, rows of three floats. */
#include "math_int.h"

/* ---- setting up ---- */

/* @from 0x0a1980 0x0a19b4
   s on the rotation's diagonal, no translation. */
Mat43 *Mat43_FromScale(Mat43 *m, float s)
{
    mat_diagonal(m->f, 3, 4, s);
    return m;
}

/* @from 0x0a19e8 0x0a1a2c
   From twelve elements, column by column. */
Mat43 *Mat43_FromElements(Mat43 *m, float xx, float yx, float zx, float tx, float xy, float yy,
                             float zy, float ty, float xz, float yz, float zz, float tz)
{
    m->m[0][0] = xx;
    m->m[1][0] = yx;
    m->m[2][0] = zx;
    m->m[3][0] = tx;
    m->m[0][1] = xy;
    m->m[1][1] = yy;
    m->m[2][1] = zy;
    m->m[3][1] = ty;
    m->m[0][2] = xz;
    m->m[1][2] = yz;
    m->m[2][2] = zz;
    m->m[3][2] = tz;
    return m;
}

/* @from 0x0a1d50 0x0a1d94
   The first three columns of a 4x4 matrix. */
Mat43 *Mat43_FromMat44(Mat43 *m, const Mat44 *s)
{
    mat_copy(m->f, 3, s->f, 4, 4);
    return m;
}

/* A rotation and no translation. */
static Mat43 *set_rotation(Mat43 *m, const float *r, int s)
{
    mat_copy(m->f, 3, r, s, 3);
    m->m[3][0] = m->m[3][1] = m->m[3][2] = 0.0f;
    return m;
}

/* A rotation and a translation. */
static Mat43 *set_rotation_pos(Mat43 *m, const float *r, int s, const Vec3 *t)
{
    mat_copy(m->f, 3, r, s, 3);
    m->m[3][0] = t->x;
    m->m[3][1] = t->y;
    m->m[3][2] = t->z;
    return m;
}

/* @from 0x0a1a80 0x0a1af8 */
Mat43 *Mat43_FromEuler(Mat43 *m, const Euler *e)
{
    Mat33 t;
    EulerToMat33Dup(&t, e);
    return set_rotation(m, t.f, 3);
}

/* @from 0x0a1b70 0x0a1be8 */
Mat43 *Mat43_FromRotationVector(Mat43 *m, const Vec3 *r)
{
    Mat33 t;
    RotationVectorToMat33(&t, r);
    return set_rotation(m, t.f, 3);
}

/* @from 0x0a1c60 0x0a1cd8 */
Mat43 *Mat43_FromQuat(Mat43 *m, const Quat *q)
{
    Mat33 t;
    QuatToMat33(&t, q);
    return set_rotation(m, t.f, 3);
}

/* @from 0x0a23ac 0x0a23f4 */
Mat43 *Mat43_FromMat33(Mat43 *m, const Mat33 *r) { return set_rotation(m, r->f, 3); }

/* @from 0x0a243c 0x0a2488 */
Mat43 *Mat43_FromMat34(Mat43 *m, const Mat34 *r) { return set_rotation(m, r->f, 4); }

/* @from 0x0a24d4 0x0a2528 */
Mat43 *Mat43_FromMat33Pos(Mat43 *m, const Mat33 *r, const Vec3 *t) { return set_rotation_pos(m, r->f, 3, t); }

/* @from 0x0a257c 0x0a25d4 */
Mat43 *Mat43_FromMat34Pos(Mat43 *m, const Mat34 *r, const Vec3 *t) { return set_rotation_pos(m, r->f, 4, t); }

/* @from 0x0a262c 0x0a2670 */
Mat43 *Mat43_FromMat43p(Mat43 *m, const Mat43p *s)
{
    mat_copy(m->f, 3, s->f, 4, 4);
    return m;
}

/* @from 0x0a1ee8 */
Mat43 *Mat43_SetIdentity(Mat43 *m)
{
    mat_diagonal(m->f, 3, 4, 1.0f);
    return m;
}

/* ---- its parts ---- */

/* @from 0x0a1a70 */
Vec3 *Mat43_Translation(Mat43 *m) { return (Vec3 *)m->m[3]; }

/* @from 0x0a1a78 */
Mat33 *Mat43_Rotation(Mat43 *m) { return &m->rot; }

/* @from 0x0a1de0 */
const Vec3 *Mat43_TranslationConst(const Mat43 *m) { return (const Vec3 *)m->m[3]; }

/* @from 0x0a1dd8 */
const Mat33 *Mat43_RotationConst(const Mat43 *m) { return &m->rot; }

/* @from 0x0a1de8 */
Vec3 *Mat43_Row(Mat43 *m, int i) { return (Vec3 *)m->m[i]; }

/* @from 0x0a1dfc */
const Vec3 *Mat43_RowConst(const Mat43 *m, int i) { return (const Vec3 *)m->m[i]; }

/* ---- a matrix by itself ---- */

/* @from 0x0a218c
   Turns every row's (i, j) pair of elements by the angle, the translation's too: the rotation comes after
   the matrix. */
Mat43 *Mat43_RotatePlane(Mat43 *m, Angle a, int i, int j)
{
    mat_rotate_plane(m->f, 3, 4, a, i, j);
    return m;
}

/* @from 0x0a2244 */
Mat43 *Mat43_RotateX(Mat43 *m, Angle a) { return Mat43_RotatePlane(m, a, 1, 2); }

/* @from 0x0a2264 */
Mat43 *Mat43_RotateY(Mat43 *m, Angle a) { return Mat43_RotatePlane(m, a, 2, 0); }

/* @from 0x0a2284 */
Mat43 *Mat43_RotateZ(Mat43 *m, Angle a) { return Mat43_RotatePlane(m, a, 0, 1); }

/* @from 0x0a22a4
   Of the matrix with (0, 0, 0, 1) as its fourth column. */
float Mat43_Determinant(const Mat43 *m)
{
    Mat44 t;
    return Mat44_Determinant(Mat44_FromMat43(&t, m));
}

/* @from 0x0a1fd8
   The inverse, taken as a 4x4 matrix: right for scaled and skewed matrices too. */
Mat43 Mat43_Inverted(const Mat43 *m)
{
    Mat44 t;
    Mat43 r;
    Mat43_FromMat44(&r, Mat44_Invert(Mat44_FromMat43(&t, m)));
    return r;
}

/* @from 0x0a2090 */
Mat43 *Mat43_Invert(Mat43 *m)
{
    *m = Mat43_Inverted(m);
    return m;
}

/* ---- points ---- */

/* @from 0x0a1e10
   v = a * m + the translation. v must not be a. */
Vec3 *Vec3_SetTransformedPoint43(Vec3 *v, const Mat43 *m, const Vec3 *a)
{
    mat_point(v3_f(v), m->f, 3, v3_cf(a));
    return v;
}

/* @from 0x0a1ec0 */
Vec3 *Vec3_SetTransformedPointViaCall43(Vec3 *v, const Mat43 *m, const Vec3 *a)
{
    return Vec3_SetTransformedPoint43(v, m, a);
}

/* ---- to a 4x4 matrix ---- */

/* @from 0x0a1f28 0x0a1f80
   The three columns, and (0, 0, 0, 1) as the fourth. */
Mat44 *Mat44_FromMat43(Mat44 *m, const Mat43 *s)
{
    mat_copy(m->f, 4, s->f, 3, 4);
    m->m[2][3] = 0.0f;
    m->m[1][3] = 0.0f;
    m->m[0][3] = 0.0f;
    m->m[3][3] = 1.0f;
    return m;
}
