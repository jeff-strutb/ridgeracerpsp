/* Vector3.c: the vectors of the cameras' math library, on the scalar unit. Results are written one component
 * after another, so unless a function says otherwise its result must not be one of its arguments.
 */
#include "math_int.h"

/* @from 0x09b394
   Turns the pair (x, y) by the angle in its plane. */
void RotatePair(Angle a, float *x, float *y)
{
    float s = SinPolyHalfTurn(a.a);
    float c = CosPolyHalfTurn(a.a);
    float px = *x, py = *y;
    *x = px * c - py * s;
    *y = px * s + py * c;
}

/* @from 0x09b414
   In place, about the x, y or z axis (0, 1, 2). */
Vec3 *Vec3_RotateAxis(Vec3 *v, Angle a, int axis)
{
    static const int8_t next[3] = { 1, 2, 0 }, prev[3] = { 2, 0, 1 };
    float *f = v3_f(v);
    RotatePair(a, &f[next[axis]], &f[prev[axis]]);
    return v;
}

/* @from 0x09b474 */
Vec3 *Vec3_SetCross(Vec3 *v, const Vec3 *a, const Vec3 *b)
{
    cross3(v3_f(v), v3_cf(a), v3_cf(b));
    return v;
}

/* @from 0x09b4dc */
float Vec3_Distance(const Vec3 *v, const Vec3 *b)
{
    float x = v->x - b->x, y = v->y - b->y, z = v->z - b->z;
    return sqrtf(x * x + y * y + z * z);
}

/* @from 0x09b548
   The result may be a or b. */
Vec3 *Vec3_SetLerp(Vec3 *v, const Vec3 *a, const Vec3 *b, float t)
{
    v->x = a->x + (b->x - a->x) * t;
    v->y = a->y + (b->y - a->y) * t;
    v->z = a->z + (b->z - a->z) * t;
    return v;
}

/* @from 0x09b598
   Each row dot v. */
Vec4 *Vec4_TransformInPlace(Vec4 *v, const Mat44 *m) { return put4(v, mat44_vec4_t(m, *v)); }

/* @from 0x09b698
   Each row dot a. */
Vec4 *Vec4_SetProduct(Vec4 *v, const Vec4 *a, const Mat44 *m)
{
    float *d = v4_f(v);
    for (int i = 0; i < 4; i++)
        d[i] = m->m[i][0] * a->x + m->m[i][1] * a->y + m->m[i][2] * a->z + m->m[i][3] * a->w;
    return v;
}

/* @from 0x09bc7c
   a as a row vector: a * m. */
Vec4 *Vec4_SetTransposedProduct(Vec4 *v, const Mat44 *m, const Vec4 *a)
{
    float *d = v4_f(v);
    for (int i = 0; i < 4; i++)
        d[i] = m->m[0][i] * a->x + m->m[1][i] * a->y + m->m[2][i] * a->z + m->m[3][i] * a->w;
    return v;
}
