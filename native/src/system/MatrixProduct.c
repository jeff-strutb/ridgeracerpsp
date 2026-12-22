/* MatrixProduct.c: products between the matrix shapes. d[k][i] is the dot product of a's row or column i
 * (the first word of the name's ending) with b's row or column k (the second): ColRow is b, then a, for
 * points as row vectors. Six of them are here, the others in RotationMath.c.
 */
#include "math_int.h"

/* @from 0x09ece8 */
Mat33 *MulMat33Mat33Mat33RowRow(Mat33 *d, const Mat33 *a, const Mat33 *b)
{
    mat_mul(d->f, 3, 3, a->f, 3, 1, b->f, 3, 1);
    return d;
}

/* @from 0x09ee68 */
Mat34 *MulMat34Mat33Mat34ColRow(Mat34 *d, const Mat33 *a, const Mat34 *b)
{
    mat_mul(d->f, 4, 3, a->f, 1, 3, b->f, 4, 1);
    return d;
}

/* @from 0x09efd8 */
Mat34 *MulMat34Mat33Mat34RowRow(Mat34 *d, const Mat33 *a, const Mat34 *b)
{
    mat_mul(d->f, 4, 3, a->f, 3, 1, b->f, 4, 1);
    return d;
}

/* @from 0x09f25c */
Mat43 *MulMat43Mat33Mat43RowRow(Mat43 *d, const Mat33 *a, const Mat43 *b)
{
    mat_mul(d->f, 3, 4, a->f, 3, 1, b->f, 3, 1);
    return d;
}

/* @from 0x09f354
   The first three columns, as in the next. */
Mat44 *MulMat44Mat33Mat44ColRow(Mat44 *d, const Mat33 *a, const Mat44 *b)
{
    mat_mul(d->f, 4, 4, a->f, 1, 3, b->f, 4, 1);
    return d;
}

/* @from 0x09f43c */
Mat44 *MulMat44Mat33Mat44RowRow(Mat44 *d, const Mat33 *a, const Mat44 *b)
{
    mat_mul(d->f, 4, 4, a->f, 3, 1, b->f, 4, 1);
    return d;
}
