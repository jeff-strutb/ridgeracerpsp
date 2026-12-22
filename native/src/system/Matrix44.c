/* Matrix44.c: Mat44, the full 4x4 matrix. */
#include "math_int.h"

/* @from 0x09b7a0 0x09b7e4
   s on the diagonal, all four, 0 everywhere else. */
Mat44 *Mat44_FromScale(Mat44 *m, float s)
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            m->m[i][j] = i == j ? s : 0.0f;
    return m;
}

/* @from 0x09b828 0x09b870
   The transpose of a 4x4 array. */
Mat44 *Mat44_FromTransposed(Mat44 *m, const float (*src)[4])
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            m->m[j][i] = src[i][j];
    return m;
}

/* @from 0x09b8b8 */
Mat44 *Mat44_SetIdentity(Mat44 *m)
{
    return Mat44_FromScale(m, 1.0f);
}

/* The last row and column of a matrix made from a rotation. */
static Mat44 *close_rotation(Mat44 *m)
{
    m->m[3][0] = m->m[3][1] = m->m[3][2] = 0.0f;
    m->m[0][3] = m->m[1][3] = m->m[2][3] = 0.0f;
    m->m[3][3] = 1.0f;
    return m;
}

/* @from 0x0a3790 0x0a37fc */
Mat44 *Mat44_FromMat33(Mat44 *m, const Mat33 *s)
{
    mat_copy(m->f, 4, s->f, 3, 3);
    return close_rotation(m);
}

/* @from 0x0a3868 0x0a38d0 */
Mat44 *Mat44_FromMat34(Mat44 *m, const Mat34 *s)
{
    mat_copy(m->f, 4, s->f, 4, 3);
    return close_rotation(m);
}

/* Gauss-Jordan elimination on the diagonal, without a search for a better pivot: a zero there gives
   infinities even when the matrix has an inverse. Returns the product of the pivots. */
static float eliminate(Mat44 *m)
{
    float (*e)[4] = m->m;
    float d = 1.0f;
    for (int k = 0; k < 4; k++) {
        float p = e[k][k];
        d *= p;
        for (int i = 0; i < 4; i++)
            e[i][k] /= p;
        e[k][k] = 1.0f / p;
        for (int j = 0; j < 4; j++) {
            if (j == k)
                continue;
            float g = e[k][j];
            for (int i = 0; i < 4; i++) {
                if (i == k)
                    e[k][j] = -g / p;
                else
                    e[i][j] -= e[i][k] * g;
            }
        }
    }
    return d;
}

/* @from 0x09b908
   In place. */
Mat44 *Mat44_Invert(Mat44 *m)
{
    eliminate(m);
    return m;
}

/* @from 0x09b9f4 */
float Mat44_Determinant(const Mat44 *m)
{
    Mat44 t = *m;
    return eliminate(&t);
}

/* @from 0x09bb28
   m = b, then a: p * m is (p * b) * a. One column at a time, so m must be neither a nor b. */
Mat44 *Mat44_SetProduct(Mat44 *m, const Mat44 *a, const Mat44 *b)
{
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 4; k++)
            m->m[k][i] = a->m[0][i] * b->m[k][0] + a->m[1][i] * b->m[k][1] + a->m[2][i] * b->m[k][2]
                       + a->m[3][i] * b->m[k][3];
    return m;
}

/* @from 0x0a3748 */
Vec3 *Mat44_Row(Mat44 *m, int i) { return (Vec3 *)m->m[i]; }

/* @from 0x0a3754 */
Vec3 *Mat44_XAxis(Mat44 *m) { return (Vec3 *)m->m[0]; }

/* @from 0x0a375c */
Vec3 *Mat44_YAxis(Mat44 *m) { return (Vec3 *)m->m[1]; }

/* @from 0x0a3764 */
Vec3 *Mat44_ZAxis(Mat44 *m) { return (Vec3 *)m->m[2]; }

/* @from 0x0a376c */
const Vec3 *Mat44_RowConst(const Mat44 *m, int i) { return (const Vec3 *)m->m[i]; }

/* @from 0x0a3778 */
const Vec3 *Mat44_XAxisConst(const Mat44 *m) { return (const Vec3 *)m->m[0]; }

/* @from 0x0a3780 */
const Vec3 *Mat44_YAxisConst(const Mat44 *m) { return (const Vec3 *)m->m[1]; }

/* @from 0x0a3788 */
const Vec3 *Mat44_ZAxisConst(const Mat44 *m) { return (const Vec3 *)m->m[2]; }
