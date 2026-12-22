/* Matrix43p.c: Mat43p, a rotation in three rows and a translation in the fourth, rows
 * padded to four floats. The fourth column is never read or written, except by the conversion to Mat44. */
#include "math_int.h"

/* ---- setting up ---- */

/* @from 0x0a2890 0x0a28c4
   s on the rotation's diagonal, no translation. */
Mat43p *Mat43p_FromScale(Mat43p *m, float s)
{
    mat_diagonal(m->f, 4, 4, s);
    return m;
}

/* @from 0x0a28f8 0x0a293c
   From twelve elements, column by column. */
Mat43p *Mat43p_FromElements(Mat43p *m, float xx, float yx, float zx, float tx, float xy, float yy,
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

/* @from 0x0a2c30 0x0a2c70
   The first three columns of a 4x4 matrix. */
Mat43p *Mat43p_FromMat44(Mat43p *m, const Mat44 *s)
{
    mat_copy(m->f, 4, s->f, 4, 4);
    return m;
}

/* A rotation and no translation. */
static Mat43p *set_rotation(Mat43p *m, const float *r, int s)
{
    mat_copy(m->f, 4, r, s, 3);
    m->m[3][0] = m->m[3][1] = m->m[3][2] = 0.0f;
    return m;
}

/* A rotation and a translation. */
static Mat43p *set_rotation_pos(Mat43p *m, const float *r, int s, const Vec3 *t)
{
    mat_copy(m->f, 4, r, s, 3);
    m->m[3][0] = t->x;
    m->m[3][1] = t->y;
    m->m[3][2] = t->z;
    return m;
}

/* @from 0x0a2990 0x0a2a00 */
Mat43p *Mat43p_FromEuler(Mat43p *m, const Euler *e)
{
    Mat34 t;
    EulerToMat34Dup(&t, e);
    return set_rotation(m, t.f, 4);
}

/* @from 0x0a2a70 0x0a2ae0 */
Mat43p *Mat43p_FromRotationVector(Mat43p *m, const Vec3 *r)
{
    Mat34 t;
    RotationVectorToMat34Dup(&t, r);
    return set_rotation(m, t.f, 4);
}

/* @from 0x0a2b50 0x0a2bc0 */
Mat43p *Mat43p_FromQuat(Mat43p *m, const Quat *q)
{
    Mat34 t;
    QuatToMat34(&t, q);
    return set_rotation(m, t.f, 4);
}

/* @from 0x0a3264 0x0a32b0 */
Mat43p *Mat43p_FromMat33(Mat43p *m, const Mat33 *r) { return set_rotation(m, r->f, 3); }

/* @from 0x0a32fc 0x0a3344 */
Mat43p *Mat43p_FromMat34(Mat43p *m, const Mat34 *r) { return set_rotation(m, r->f, 4); }

/* @from 0x0a338c 0x0a33e4 */
Mat43p *Mat43p_FromMat33Pos(Mat43p *m, const Mat33 *r, const Vec3 *t) { return set_rotation_pos(m, r->f, 3, t); }

/* @from 0x0a343c 0x0a3490 */
Mat43p *Mat43p_FromMat34Pos(Mat43p *m, const Mat34 *r, const Vec3 *t) { return set_rotation_pos(m, r->f, 4, t); }

/* @from 0x0a34e4 0x0a3528 */
Mat43p *Mat43p_FromMat43(Mat43p *m, const Mat43 *s)
{
    mat_copy(m->f, 4, s->f, 3, 4);
    return m;
}

/* @from 0x0a2db0 */
Mat43p *Mat43p_SetIdentity(Mat43p *m)
{
    mat_diagonal(m->f, 4, 4, 1.0f);
    return m;
}

/* ---- its parts ---- */

/* @from 0x0a2980 */
Vec3 *Mat43p_Translation(Mat43p *m) { return (Vec3 *)m->m[3]; }

/* @from 0x0a2988 */
Mat34 *Mat43p_Rotation(Mat43p *m) { return &m->rot; }

/* @from 0x0a2cb8 */
const Vec3 *Mat43p_TranslationConst(const Mat43p *m) { return (const Vec3 *)m->m[3]; }

/* @from 0x0a2cb0 */
const Mat34 *Mat43p_RotationConst(const Mat43p *m) { return &m->rot; }

/* @from 0x0a2cc0 */
Vec3 *Mat43p_Row(Mat43p *m, int i) { return (Vec3 *)m->m[i]; }

/* @from 0x0a2ccc */
const Vec3 *Mat43p_RowConst(const Mat43p *m, int i) { return (const Vec3 *)m->m[i]; }

/* ---- a matrix by itself ---- */

/* @from 0x0a304c
   Turns every row's (i, j) pair of elements by the angle, the translation's too: the rotation comes after
   the matrix. */
Mat43p *Mat43p_RotatePlane(Mat43p *m, Angle a, int i, int j)
{
    mat_rotate_plane(m->f, 4, 4, a, i, j);
    return m;
}

/* @from 0x0a3104 */
Mat43p *Mat43p_RotateX(Mat43p *m, Angle a) { return Mat43p_RotatePlane(m, a, 1, 2); }

/* @from 0x0a3124 */
Mat43p *Mat43p_RotateY(Mat43p *m, Angle a) { return Mat43p_RotatePlane(m, a, 2, 0); }

/* @from 0x0a3144 */
Mat43p *Mat43p_RotateZ(Mat43p *m, Angle a) { return Mat43p_RotatePlane(m, a, 0, 1); }

/* @from 0x0a3164
   Of the matrix with (0, 0, 0, 1) as its fourth column. */
float Mat43p_Determinant(const Mat43p *m)
{
    Mat44 t;
    return Mat44_Determinant(Mat44_FromMat43p(&t, m));
}

/* ---- points ---- */

/* @from 0x0a2cd8
   v = a * m + the translation. v must not be a. */
Vec3 *Vec3_SetTransformedPoint43p(Vec3 *v, const Mat43p *m, const Vec3 *a)
{
    mat_point(v3_f(v), m->f, 4, v3_cf(a));
    return v;
}

/* @from 0x0a2d88 */
Vec3 *Vec3_SetTransformedPointViaCall43p(Vec3 *v, const Mat43p *m, const Vec3 *a)
{
    return Vec3_SetTransformedPoint43p(v, m, a);
}

/* ---- to a 4x4 matrix ---- */

/* @from 0x0a2df0 0x0a2e44
   The three columns, and (0, 0, 0, 1) as the fourth. */
Mat44 *Mat44_FromMat43p(Mat44 *m, const Mat43p *s)
{
    mat_copy(m->f, 4, s->f, 4, 4);
    m->m[2][3] = 0.0f;
    m->m[1][3] = 0.0f;
    m->m[0][3] = 0.0f;
    m->m[3][3] = 1.0f;
    return m;
}
