/* Vector.c: vectors of two, three and four components, and planes. The three- and four-component ones ran on
 * the vector unit, which reads its operands whole before it writes: the result may be any of the arguments.
 * The two-component ones work in place too.
 */
#include "math_int.h"

/* @from 0x027c84 */
Vec2 *Vec2Add(Vec2 *d, const Vec2 *a, const Vec2 *b)
{
    d->x = a->x + b->x;
    d->y = a->y + b->y;
    return d;
}

/* @from 0x027cac */
Vec2 *Vec2AddScalar(Vec2 *d, const Vec2 *a, float s)
{
    d->x = a->x + s;
    d->y = a->y + s;
    return d;
}

/* @from 0x027ccc
   Always zero: the original takes a from a and never reads b. */
Vec2 *Vec2Sub(Vec2 *d, const Vec2 *a, const Vec2 *b)
{
    (void)b;
    d->x = a->x - a->x;
    d->y = a->y - a->y;
    return d;
}

/* @from 0x027cec */
Vec2 *Vec2SubScalar(Vec2 *d, const Vec2 *a, float s)
{
    d->x = a->x - s;
    d->y = a->y - s;
    return d;
}

/* @from 0x027d0c
   Scales both components by b's x, as the original does. */
Vec2 *Vec2Mul(Vec2 *d, const Vec2 *a, const Vec2 *b)
{
    return Vec2Scale(d, a, b->x);
}

/* @from 0x027d30 */
Vec2 *Vec2Scale(Vec2 *d, const Vec2 *a, float s)
{
    d->x = a->x * s;
    d->y = a->y * s;
    return d;
}

/* @from 0x027d50 */
Vec2 *Vec2Div(Vec2 *d, const Vec2 *a, float s)
{
    d->x = a->x / s;
    d->y = a->y / s;
    return d;
}

/* @from 0x027d70 */
float Vec2Length(const Vec2 *a) { return sqrtf(a->x * a->x + a->y * a->y); }

/* @from 0x027d8c */
Vec2 *Vec2Normalize(Vec2 *d, const Vec2 *a)
{
    return Vec2Scale(d, a, 1.0f / Vec2Length(a));
}

/* @from 0x027dc8 */
Vec4 *Vec3Add(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put3(d, v3_add(*v4_cxyz(a), *v4_cxyz(b))); }

/* @from 0x027de4 */
Vec4 *Vec3AddScalar(Vec4 *d, const Vec4 *a, float s) { return put3(d, v3_add(*v4_cxyz(a), v3_make(s, s, s))); }

/* @from 0x027e0c */
Vec4 *Vec3Sub(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put3(d, v3_sub(*v4_cxyz(a), *v4_cxyz(b))); }

/* @from 0x027e28 */
Vec4 *Vec3SubScalar(Vec4 *d, const Vec4 *a, float s) { return put3(d, v3_sub(*v4_cxyz(a), v3_make(s, s, s))); }

/* @from 0x027e50 */
Vec4 *Vec3Mul(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put3(d, v3_mul(*v4_cxyz(a), *v4_cxyz(b))); }

/* @from 0x027e6c */
Vec4 *Vec3Scale(Vec4 *d, const Vec4 *a, float s) { return put3(d, v3_scale(*v4_cxyz(a), s)); }

/* @from 0x027e90
   By the reciprocal. */
Vec4 *Vec3Div(Vec4 *d, const Vec4 *a, float s) { return Vec3Scale(d, a, rr_rcp(s)); }

/* @from 0x027ebc */
float Vec3Dot(const Vec4 *a, const Vec4 *b) { return v3_dot(*v4_cxyz(a), *v4_cxyz(b)); }

/* @from 0x027edc */
Vec4 *Vec3Cross(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put3(d, v3_cross(*v4_cxyz(a), *v4_cxyz(b))); }

/* @from 0x027ef8 */
float Vec3Length(const Vec4 *a) { return v3_len(*v4_cxyz(a)); }

/* @from 0x027f18 */
Vec4 *Vec3Normalize(Vec4 *d, const Vec4 *a) { return put3(d, v3_norm(*v4_cxyz(a))); }

/* @from 0x027f3c
   By the current transform, a's w taken as 1. The result's w is the transform's own. */
Vec4 *Vec3TransformPoint(Vec4 *d, const Vec4 *a)
{
    return put4(d, mat44_vec4(&g_transform, v4_from3(*v4_cxyz(a), 1.0f)));
}

/* @from 0x027f5c */
Vec4 *Vec3TransformDirection(Vec4 *d, const Vec4 *a) { return put3(d, mat44_dir(&g_transform, *v4_cxyz(a))); }

/* @from 0x027f74
   Transforms a point and divides x, y, z by its w, which stays. 0 when w comes out zero, and then nothing is
   divided. */
int Vec3Project(Vec4 *d, const Vec4 *a)
{
    float k;
    Vec3TransformPoint(d, a);
    if (d->w == 0.0f)
        return 0;
    k = rr_rcp(d->w);
    Vec3Scale(d, d, k);
    return k != 0.0f;
}

/* @from 0x027fd4 */
Vec4 *Vec4Add(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put4(d, v4_add(*a, *b)); }

/* @from 0x027ff0 */
Vec4 *Vec4AddScalar(Vec4 *d, const Vec4 *a, float s) { return put4(d, v4_add(*a, v4_make(s, s, s, s))); }

/* @from 0x028018 */
Vec4 *Vec4Sub(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put4(d, v4_sub(*a, *b)); }

/* @from 0x028034 */
Vec4 *Vec4SubScalar(Vec4 *d, const Vec4 *a, float s) { return put4(d, v4_sub(*a, v4_make(s, s, s, s))); }

/* @from 0x02805c */
Vec4 *Vec4Mul(Vec4 *d, const Vec4 *a, const Vec4 *b) { return put4(d, v4_mul(*a, *b)); }

/* @from 0x028078 */
Vec4 *Vec4Scale(Vec4 *d, const Vec4 *a, float s) { return put4(d, v4_scale(*a, s)); }

/* @from 0x02809c
   By the reciprocal. */
Vec4 *Vec4Div(Vec4 *d, const Vec4 *a, float s) { return Vec4Scale(d, a, rr_rcp(s)); }

/* @from 0x0280c8 */
float Vec4Dot(const Vec4 *a, const Vec4 *b) { return v4_dot(*a, *b); }

/* @from 0x0280e8 */
float Vec4Length(const Vec4 *a) { return rr_vsqrt(v4_dot(*a, *a)); }

/* @from 0x028108 */
Vec4 *Vec4Normalize(Vec4 *d, const Vec4 *a) { return Vec4Scale(d, a, rr_rsq(v4_dot(*a, *a))); }

/* @from 0x028128
   By the current transform. */
Vec4 *Vec4Transform(Vec4 *d, const Vec4 *a) { return put4(d, mat44_vec4(&g_transform, *a)); }

/* @from 0x028140 */
float Vec4DotAlias(const Vec4 *a, const Vec4 *b) { return Vec4Dot(a, b); }

/* @from 0x02815c
   Signed; the plane's normal is a unit vector in x, y, z. */
float PlaneDistance(const Vec4 *plane, const Vec4 *p) { return Vec3Dot(plane, p) + plane->w; }

/* @from 0x028188
   The plane through p with the normal n. The normal is stored before p is read, so d must not be p. */
Vec4 *PlaneFromPointNormal(Vec4 *d, const Vec4 *p, const float *n)
{
    d->x = n[0];
    d->y = n[1];
    d->z = n[2];
    d->w = -(p->x * n[0] + p->y * n[1] + p->z * n[2]);
    return d;
}
