/* Quaternion.c: quaternions, x, y, z the axis part and w the cosine of half the angle. */
#include "math_int.h"

static float norm_sq(const Quat *q) { return q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w; }

/* @from 0x09c43c
   To length 1, in place. */
Quat *Quat_Normalize(Quat *q)
{
    float inv = 1.0f / sqrtf(norm_sq(q));
    q->x *= inv;
    q->y *= inv;
    q->z *= inv;
    q->w *= inv;
    return q;
}

/* @from 0x09c4e8
   In place: the conjugate over the squared length. */
Quat *Quat_Invert(Quat *q)
{
    *q = Quat_Inverse(q);
    return q;
}

/* @from 0x09c54c */
Quat Quat_Inverse(const Quat *q)
{
    float inv = 1.0f / norm_sq(q);
    Quat r = { -q->x * inv, -q->y * inv, -q->z * inv, q->w * inv };
    return r;
}

/* @from 0x09c5b8 */
float Quat_Norm(const Quat *q) { return sqrtf(norm_sq(q)); }

/* @from 0x09c618
   q = a * b: b's turn, then a's. q must be neither. */
Quat *Quat_SetProduct(Quat *q, const Quat *a, const Quat *b)
{
    q->x = a->w * b->x + b->w * a->x + a->y * b->z - a->z * b->y;
    q->y = a->w * b->y + b->w * a->y + a->z * b->x - a->x * b->z;
    q->z = a->w * b->z + b->w * a->z + a->x * b->y - a->y * b->x;
    q->w = a->w * b->w - a->x * b->x - a->y * b->y - a->z * b->z;
    return q;
}
