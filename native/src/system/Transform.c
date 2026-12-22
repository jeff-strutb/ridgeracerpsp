/* Transform.c: the current transform (g_transform, which MatrixStack.c saves and restores) built up from
 * rotations, translations and scales, matrices from Euler angles and from an axis, and the flat matrices that
 * throw a model's shadow on a plane. Angles are in radians. What is applied last acts first: a point goes
 * through the newest operation, then through those before it.
 */
#include "math_int.h"

/* The transform becomes m, then what it was. */
static void apply(const Mat44 *m) { g_transform = mat44_mul(m, &g_transform); }

/* A rotation about the x, y or z axis (0, 1, 2) by an angle in radians. */
static Mat44 axis_rotation(int axis, float angle)
{
    int i = (axis + 1) % 3, j = (axis + 2) % 3;
    float q = angle * RR_RAD_TO_QUARTER;
    float c = rr_vcos(q), s = rr_vsin(q);
    Mat44 r = mat44_identity();
    r.m[i][i] = c;
    r.m[i][j] = s;
    r.m[j][i] = -s;
    r.m[j][j] = c;
    return r;
}

/* @from 0x0281d8
   a through the transform with its rotation transposed: for a w of 0, out of the transform's axes and back. */
Vec4 *InverseRotateVec(Vec4 *d, const Vec4 *a)
{
    Matrix save;
    StoreTransform(&save);
    TransposeRotation();
    Vec4Transform(d, a);
    LoadTransform(&save);
    return d;
}

/* @from 0x02822c
   The rotation about a unit vector. */
Matrix *RotationMatrixAxis(Matrix *m, const float *axis, float angle)
{
    float a = angle * RR_RAD_TO_QUARTER;
    float c = rr_vcos(a);
    float s = rr_vsin(a);
    float x = axis[0], y = axis[1], z = axis[2];
    float t = 1.0f - c;
    float xy = x * y * t;
    float xz = x * z * t;
    float yz = y * z * t;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    m->xx = c + x * x * t;
    m->xy = xy + sz;
    m->xz = xz - sy;
    m->yx = xy - sz;
    m->yy = c + y * y * t;
    m->yz = yz + sx;
    m->zx = xz + sy;
    m->zy = yz - sx;
    m->zz = c + z * z * t;
    m->tx = m->ty = m->tz = 0.0f;
    m->xw = m->yw = m->zw = 0.0f;
    m->tw = 1.0f;
    return m;
}

/* @from 0x02832c
   The same turned the other way: its transpose. */
Matrix *RotationMatrixAxisInverse(Matrix *m, const float *axis, float angle)
{
    Matrix r;
    RotationMatrixAxis(&r, axis, angle);
    *m = mat44_transpose(&r);
    return m;
}

/* @from 0x02842c */
void SetIdentityTransform(void) { g_transform = mat44_identity(); }

/* @from 0x028438 */
void SetRotationX(float a) { g_transform = axis_rotation(0, a); }

/* @from 0x028464 */
void SetRotationY(float a) { g_transform = axis_rotation(1, a); }

/* @from 0x028490 */
void SetRotationZ(float a) { g_transform = axis_rotation(2, a); }

/* @from 0x0284bc */
void RotateX(float a)
{
    Mat44 r = axis_rotation(0, a);
    apply(&r);
}

/* @from 0x0284fc */
void RotateY(float a)
{
    Mat44 r = axis_rotation(1, a);
    apply(&r);
}

/* @from 0x02853c */
void RotateZ(float a)
{
    Mat44 r = axis_rotation(2, a);
    apply(&r);
}

/* @from 0x02857c
   About z, then y, then x applied: a point turns about x first. The transform is left as it was, here and in
   the next two. */
Matrix *EulerMatrixZYX(Matrix *m, float x, float y, float z)
{
    Matrix save;
    StoreTransform(&save);
    SetIdentityTransform();
    RotateZ(z);
    RotateY(y);
    RotateX(x);
    StoreTransform(m);
    LoadTransform(&save);
    return m;
}

/* @from 0x0285fc */
Matrix *EulerMatrixXYZ(Matrix *m, float x, float y, float z)
{
    Matrix save;
    StoreTransform(&save);
    SetIdentityTransform();
    RotateX(x);
    RotateY(y);
    RotateZ(z);
    StoreTransform(m);
    LoadTransform(&save);
    return m;
}

/* @from 0x02867c */
Matrix *EulerMatrixYXZ(Matrix *m, float x, float y, float z)
{
    Matrix save;
    StoreTransform(&save);
    SetIdentityTransform();
    RotateY(y);
    RotateX(x);
    RotateZ(z);
    StoreTransform(m);
    LoadTransform(&save);
    return m;
}

/* @from 0x0286fc */
void RotateEulerZYX(float x, float y, float z)
{
    Matrix m;
    MultiplyTransform(EulerMatrixZYX(&m, x, y, z));
}

/* @from 0x028720 */
void RotateAxis(const float *axis, float angle)
{
    Matrix m;
    MultiplyTransform(RotationMatrixAxis(&m, axis, angle));
}

/* @from 0x028748 */
void MultiplyTransform(const Matrix *m) { apply(m); }

/* @from 0x028774 */
void MultiplyTransformTransposed(const Matrix *m)
{
    Mat44 t = mat44_transpose(m);
    apply(&t);
}

/* @from 0x0287a0
   The 3x3 part only; the translation and the fourth column stay. */
void TransposeRotation(void) { mat3_transpose(g_transform.f, 4); }

/* @from 0x0287b0
   Taken as a rotation and a translation. */
void InvertTransform(void)
{
    Vec3 t = mat44_dir_t(&g_transform, *v4_cxyz(&g_transform.t));
    TransposeRotation();
    put3(&g_transform.t, v3_neg(t));
}

/* The translation moved by v, which is in the transform's own axes. */
static void translate(Vec3 v)
{
    put3(&g_transform.t, v3_add(*v4_cxyz(&g_transform.t), mat44_dir(&g_transform, v)));
}

/* @from 0x0287cc */
void Translate(float x, float y, float z) { translate(v3_make(x, y, z)); }

/* @from 0x0287f8 */
void TranslateVec(const Vec4 *v) { translate(*v4_cxyz(v)); }

/* @from 0x02880c */
void SetTranslation(float x, float y, float z)
{
    Vec4 v = { x, y, z, 1.0f };
    SetTranslationVec(&v);
}

/* @from 0x028840
   All four components. */
void SetTranslationVec(const Vec4 *v) { g_transform.t = *v; }

/* @from 0x02884c */
void Scale(float x, float y, float z)
{
    const float s[3] = { x, y, z };
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            g_transform.m[i][j] *= s[i];
}

/* @from 0x028880 */
void ScaleVec(const Vec4 *v) { Scale(v->x, v->y, v->z); }

/* The first three columns of the matrix that moves a point along its line to the light l until it meets the
   plane; d belongs to the light and k scales it all. */
static void flatten(Matrix *m, const Vec4 *plane, const float *l, float d, float k)
{
    const float *p = v4_cf(plane);
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 4; i++)
            m->m[i][j] = i == j ? (d - l[j] * p[i]) * k : -l[j] * p[i] * k;
    m->m[3][3] = 1.0f;
    m->m[0][3] = m->m[1][3] = m->m[2][3] = 0.0f;
}

/* @from 0x02889c
   For a light at a point. Its division by the point's distance is taken once for the whole model, k, as the
   fourth column stays (0, 0, 0, 1). */
void ShadowMatrix(Matrix *m, const Vec4 *plane, const float *light)
{
    float d = plane->x * light[0] + plane->y * light[1] + plane->z * light[2] + plane->w;
    float k = 1.0f / (d - ((-plane->x - plane->y - plane->z) + (d - plane->w)));
    flatten(m, plane, light, d, k);
}

/* @from 0x028a00
   For a light from a direction. */
void ApplyShadowProjection(const Vec4 *plane, const float *light)
{
    Matrix m;
    float d = plane->x * light[0] + plane->y * light[1] + plane->z * light[2];
    flatten(&m, plane, light, d, 1.0f / d);
    MultiplyTransform(&m);
}

/* @from 0x028b04 */
void SetShadowTransform(const Vec4 *plane, const float *light)
{
    Matrix m;
    ShadowMatrix(&m, plane, light);
    LoadTransform(&m);
}
