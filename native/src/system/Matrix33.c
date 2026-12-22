/* Matrix33.c: Mat33, a 3x3 matrix with rows of three floats: a rotation, its rows the axes. */
#include "math_int.h"

/* ---- setting up ---- */

/* @from 0x09d048 0x09d070
   s on the diagonal, 0 everywhere else. */
Mat33 *Mat33_FromScale(Mat33 *m, float s)
{
    mat_diagonal(m->f, 3, 3, s);
    return m;
}

/* @from 0x09d098 0x09d0e8
   The transpose of a 3x3 array. */
Mat33 *Mat33_FromTransposed(Mat33 *m, const float (*src)[3])
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            m->m[j][i] = src[i][j];
    return m;
}

/* @from 0x09d138 0x09d164
   From nine elements, column by column. */
Mat33 *Mat33_FromElements(Mat33 *m, float xx, float yx, float zx, float xy, float yy, float zy,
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

/* @from 0x09d190 0x09d1dc */
Mat33 *Mat33_FromRows(Mat33 *m, const Vec3 *r0, const Vec3 *r1, const Vec3 *r2)
{
    mat3_set_rows(m->f, 3, v3_cf(r0), v3_cf(r1), v3_cf(r2));
    return m;
}

/* @from 0x09ea38 0x09ea78 */
Mat33 *Mat33_FromMat33(Mat33 *m, const Mat33 *s)
{
    mat_copy(m->f, 3, s->f, 3, 3);
    return m;
}

/* @from 0x09d940 0x09d984 */
Mat33 *Mat33_FromMat34(Mat33 *m, const Mat34 *s)
{
    mat_copy(m->f, 3, s->f, 4, 3);
    return m;
}

/* @from 0x09e9b0 0x09e9f4
   The upper left 3x3 part. */
Mat33 *Mat33_FromMat44(Mat33 *m, const Mat44 *s)
{
    mat_copy(m->f, 3, s->f, 4, 3);
    return m;
}

/* @from 0x09eab8 0x09eafc
   The upper left 3x3 part. */
Mat33 *Mat33_FromVMatrix(Mat33 *m, const Matrix *s)
{
    mat_copy(m->f, 3, s->f, 4, 3);
    return m;
}

/* @from 0x09da88 */
Mat33 *Mat33_SetIdentity(Mat33 *m)
{
    mat_diagonal(m->f, 3, 3, 1.0f);
    return m;
}

/* ---- a matrix by itself ---- */

/* @from 0x09dabc
   Makes the rows unit vectors at right angles again (Gram-Schmidt), in one of six row orders: the first
   is only normalised, the second made perpendicular to it, the third replaced by their cross product.
   The original stores the cross product as four floats, the last one 1.0. Here that lands on the next
   row's first element, and the matrix comes out wrong for the orders that replace row 0 or 1; it is
   kept (nothing in the game calls this). After row 2 it is past the matrix, and left out. */
Mat33 *Mat33_Orthonormalize(Mat33 *m, int order)
{
    const int8_t *row = Orthonormalize33RowOrder[order];
    float *a = m->m[row[0]];
    float *b = m->m[row[1]];
    float p[3];
    normalize3(a);
    perpendicular3(b, a, b[0] * a[0] + b[1] * a[1] + b[2] * a[2]);
    cross3(p, a, b);
    for (int i = 0; i < 3; i++)
        m->m[row[2]][i] = p[i];
    if (row[2] < 2)
        m->m[row[2] + 1][0] = 1.0f;
    return m;
}

/* @from 0x09dc9c */
float Mat33_Determinant(const Mat33 *m)
{
    return mat3_determinant(m->f, 3);
}

/* @from 0x09dd08
   The adjugate of s over its determinant. m must not be s: Mat33Invert inverts in place. */
Mat33 *Mat33_SetInverse(Mat33 *m, const Mat33 *s)
{
    mat3_inverse(m->f, s->f, 3);
    return m;
}

/* @from 0x09df00
   In place. */
Mat33 *Mat33_Transpose(Mat33 *m)
{
    mat3_transpose(m->f, 3);
    return m;
}

/* @from 0x09e4b8 */
Mat33 Mat33_Transposed(const Mat33 *m)
{
    Mat33 r = { 0 };
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            r.m[j][i] = m->m[i][j];
    return r;
}

/* @from 0x09e3a0
   Turns every row's (i, j) pair of elements by the angle: the rotation comes after the matrix. */
Mat33 *Mat33_RotatePlane(Mat33 *m, Angle a, int i, int j)
{
    mat_rotate_plane(m->f, 3, 3, a, i, j);
    return m;
}

/* @from 0x09e458 */
Mat33 *Mat33_RotateX(Mat33 *m, Angle a) { return Mat33_RotatePlane(m, a, 1, 2); }

/* @from 0x09e478 */
Mat33 *Mat33_RotateY(Mat33 *m, Angle a) { return Mat33_RotatePlane(m, a, 2, 0); }

/* @from 0x09e498 */
Mat33 *Mat33_RotateZ(Mat33 *m, Angle a) { return Mat33_RotatePlane(m, a, 0, 1); }

/* ---- views ---- */

/* @from 0x09df38
   The rotation that looks along dir: its third row is the unit vector opposite to dir, its second the
   world's up (0, 1, 0) made perpendicular to it, its first their cross product. */
Mat33 *Mat33LookDirection(Mat33 *out, const Vec4 *dir)
{
    float f[3] = { -dir->x, -dir->y, -dir->z };
    float up[3] = { 0.0f, 1.0f, 0.0f };
    look_rows(out->f, 3, f, up);
    return out;
}

/* @from 0x09e164
   The same with an up vector of the caller's. */
Mat33 *Mat33LookDirWithUp(Mat33 *out, Vec4 dir, Vec4 up)
{
    float f[3] = { -dir.x, -dir.y, -dir.z };
    float u[3] = { up.x, up.y, up.z };
    look_rows(out->f, 3, f, u);
    return out;
}

/* @from 0x0a5440
   The rotation that looks from eye toward target: the third row points from the target to the eye. */
void Mat33LookToward(const Vec3 *eye, const Vec3 *target, Mat33 *out)
{
    float f[3] = { eye->x - target->x, eye->y - target->y, eye->z - target->z };
    look_rows_y(out->f, 3, f);
}

/* @from 0x0a58a8 */
void Mat33LookTowardUp(const Vec3 *eye, const Vec3 *target, Vec4 up, Mat33 *out)
{
    float f[3] = { eye->x - target->x, eye->y - target->y, eye->z - target->z };
    float u[3] = { up.x, up.y, up.z };
    look_rows(out->f, 3, f, u);
}

/* ---- vectors ---- */

/* @from 0x09d9c8
   v = a * m: a as a row vector, from the matrix's axes to the outside. v must not be a. */
Vec3 *Vec3_SetTransposedProduct33(Vec3 *v, const Mat33 *m, const Vec3 *a)
{
    mat3_cols_dot(v3_f(v), m->f, 3, v3_cf(a));
    return v;
}

/* @from 0x09da60 */
Vec3 *Vec3_SetTransposedProductViaCall33(Vec3 *v, const Mat33 *m, const Vec3 *a)
{
    return Vec3_SetTransposedProduct33(v, m, a);
}

/* @from 0x09e508
   v = each row dot a: from the outside to the matrix's axes. v must not be a. */
Vec3 *Vec3_SetProduct33(Vec3 *v, const Mat33 *m, const Vec3 *a)
{
    mat3_rows_dot(v3_f(v), m->f, 3, v3_cf(a));
    return v;
}
