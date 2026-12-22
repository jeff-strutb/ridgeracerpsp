/* Matrix34.c: Mat34, a 3x3 matrix whose rows are padded to four floats; the fourth ones are never touched. */
#include "math_int.h"

/* ---- setting up ---- */

/* @from 0x09f524 0x09f54c
   s on the diagonal, 0 everywhere else. */
Mat34 *Mat34_FromScale(Mat34 *m, float s)
{
    mat_diagonal(m->f, 4, 3, s);
    return m;
}

/* @from 0x09f574 0x09f5c4
   The transpose of a 3x3 array. */
Mat34 *Mat34_FromTransposed(Mat34 *m, const float (*src)[3])
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            m->m[j][i] = src[i][j];
    return m;
}

/* @from 0x09f614 0x09f640
   From nine elements, column by column. */
Mat34 *Mat34_FromElements(Mat34 *m, float xx, float yx, float zx, float xy, float yy, float zy,
                          float xz, float yz, float zz)
{
    m->m[0][0] = xx;
    m->m[1][0] = yx;
    m->m[2][0] = zx;
    m->m[0][1] = xy;
    m->m[1][1] = yy;
    m->m[2][1] = zy;
    m->m[0][2] = xz;
    m->m[1][2] = yz;
    m->m[2][2] = zz;
    return m;
}

/* @from 0x09f66c 0x09f6b8 */
Mat34 *Mat34_FromRows(Mat34 *m, const Vec3 *r0, const Vec3 *r1, const Vec3 *r2)
{
    mat3_set_rows(m->f, 4, v3_cf(r0), v3_cf(r1), v3_cf(r2));
    return m;
}

/* @from 0x09fe04 0x09fe44 */
Mat34 *Mat34_FromMat34(Mat34 *m, const Mat34 *s)
{
    mat_copy(m->f, 4, s->f, 4, 3);
    return m;
}

/* @from 0x0a0e3c 0x0a0e80 */
Mat34 *Mat34_FromMat33(Mat34 *m, const Mat33 *s)
{
    mat_copy(m->f, 4, s->f, 3, 3);
    return m;
}

/* @from 0x0a0ec4 0x0a0f08
   The rotation part. */
Mat34 *Mat34_FromMat43(Mat34 *m, const Mat43 *s)
{
    mat_copy(m->f, 4, s->f, 3, 3);
    return m;
}

/* @from 0x0a0f4c 0x0a0f8c
   The upper left 3x3 part. */
Mat34 *Mat34_FromMat44(Mat34 *m, const Mat44 *s)
{
    mat_copy(m->f, 4, s->f, 4, 3);
    return m;
}

/* @from 0x09ff44 */
Mat34 *Mat34_SetIdentity(Mat34 *m)
{
    mat_diagonal(m->f, 4, 3, 1.0f);
    return m;
}

/* ---- a matrix by itself ---- */

/* @from 0x09ff78
   Makes the rows unit vectors at right angles again (Gram-Schmidt), in one of six row orders: the first
   is only normalised, the second made perpendicular to it, the third replaced by their cross product.
   The replaced row's fourth float becomes 1. */
Mat34 *Mat34_Orthonormalize(Mat34 *m, int order)
{
    const int8_t *row = OrthonormalizeRowOrder[order];
    float *a = m->m[row[0]];
    float *b = m->m[row[1]];
    float p[3];
    normalize3(a);
    perpendicular3(b, a, b[0] * a[0] + b[1] * a[1] + b[2] * a[2]);
    cross3(p, a, b);
    for (int i = 0; i < 3; i++)
        m->m[row[2]][i] = p[i];
    m->m[row[2]][3] = 1.0f;
    return m;
}

/* @from 0x0a0140 */
float Mat34_Determinant(const Mat34 *m)
{
    return mat3_determinant(m->f, 4);
}

/* @from 0x0a01ac
   The adjugate of s over its determinant. m must not be s: Mat34Invert inverts in place. */
Mat34 *Mat34_SetInverse(Mat34 *m, const Mat34 *s)
{
    mat3_inverse(m->f, s->f, 4);
    return m;
}

/* @from 0x0a039c
   In place. */
Mat34 *Mat34_Transpose(Mat34 *m)
{
    mat3_transpose(m->f, 4);
    return m;
}

/* @from 0x0a0944 */
Mat34 Mat34_Transposed(const Mat34 *m)
{
    Mat34 r = { 0 };
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            r.m[j][i] = m->m[i][j];
    return r;
}

/* @from 0x0a082c
   Turns every row's (i, j) pair of elements by the angle: the rotation comes after the matrix. */
Mat34 *Mat34_RotatePlane(Mat34 *m, Angle a, int i, int j)
{
    mat_rotate_plane(m->f, 4, 3, a, i, j);
    return m;
}

/* @from 0x0a08e4 */
Mat34 *Mat34_RotateX(Mat34 *m, Angle a) { return Mat34_RotatePlane(m, a, 1, 2); }

/* @from 0x0a0904 */
Mat34 *Mat34_RotateY(Mat34 *m, Angle a) { return Mat34_RotatePlane(m, a, 2, 0); }

/* @from 0x0a0924 */
Mat34 *Mat34_RotateZ(Mat34 *m, Angle a) { return Mat34_RotatePlane(m, a, 0, 1); }

/* ---- views ---- */

/* @from 0x0a03d4
   The rotation that looks along dir: its third row is the unit vector opposite to dir, its second the
   world's up (0, 1, 0) made perpendicular to it, its first their cross product. */
Mat34 *Mat34LookDirection(Mat34 *out, const Vec4 *dir)
{
    float f[3] = { -dir->x, -dir->y, -dir->z };
    float up[3] = { 0.0f, 1.0f, 0.0f };
    look_rows(out->f, 4, f, up);
    return out;
}

/* @from 0x0a05f8
   The same with an up vector of the caller's. */
Mat34 *Mat34LookDirWithUp(Mat34 *out, Vec4 dir, Vec4 up)
{
    float f[3] = { -dir.x, -dir.y, -dir.z };
    float u[3] = { up.x, up.y, up.z };
    look_rows(out->f, 4, f, u);
    return out;
}

/* @from 0x0a5678
   The rotation that looks from eye toward target: the third row points from the target to the eye. */
void Mat34LookToward(const Vec3 *eye, const Vec3 *target, Mat34 *out)
{
    float f[3] = { eye->x - target->x, eye->y - target->y, eye->z - target->z };
    look_rows_y(out->f, 4, f);
}

/* @from 0x0a5afc */
void Mat34LookTowardUp(const Vec3 *eye, const Vec3 *target, Vec4 up, Mat34 *out)
{
    float f[3] = { eye->x - target->x, eye->y - target->y, eye->z - target->z };
    float u[3] = { up.x, up.y, up.z };
    look_rows(out->f, 4, f, u);
}

/* ---- vectors ---- */

/* @from 0x09fe84
   v = a * m: a as a row vector, from the matrix's axes to the outside. v must not be a. */
Vec3 *Vec3_SetTransposedProduct34(Vec3 *v, const Mat34 *m, const Vec3 *a)
{
    mat3_cols_dot(v3_f(v), m->f, 4, v3_cf(a));
    return v;
}

/* @from 0x09ff1c */
Vec3 *Vec3_SetTransposedProductViaCall34(Vec3 *v, const Mat34 *m, const Vec3 *a)
{
    return Vec3_SetTransposedProduct34(v, m, a);
}

/* @from 0x0a0994
   v = each row dot a: from the outside to the matrix's axes. v must not be a. */
Vec3 *Vec3_SetProduct34(Vec3 *v, const Mat34 *m, const Vec3 *a)
{
    mat3_rows_dot(v3_f(v), m->f, 4, v3_cf(a));
    return v;
}
