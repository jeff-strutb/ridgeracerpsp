/* CarRotationSetup.c: a car's three rotation angles and the directions they stand for. x is the pitch,
 * y the heading, z the roll. */
#include "race/CarMatrix.h"
#include "race/CarRotationSetup.h"

static inline Angle Wrapped(float x)
{
    Angle a = { x };
    WrapAngleSplitTurn(&a);
    return a;
}

static inline Vec4 Vec4Of(float x, float y, float z, float w)
{
    Vec4 r = { x, y, z, w };
    return r;
}

static inline float Size(float x)
{
    return x < 0.0f ? -x : x;
}

/* v * m */
static Vec4 Turned(const Mat34 *m, Vec4 v)
{
    Vec4 r = v;
    Vec3TransformBankE100(&r, m, &v);
    return r;
}

static Vec4 TransposedProduct(const Mat34 *m, Vec4 v)
{
    Vec4 r = v;
    Vec3_SetTransposedProduct34(v4_xyz(&r), m, v4_cxyz(&v));
    return r;
}

/* The car's rotation: the three negated angles, roll, pitch and heading in turn. */
static void SetRotation(Mat34 *m, const Vec4 *rot)
{
    Mat34_SetIdentity(m);
    Mat34_RotatePlane(m, Wrapped(-rot->z), 0, 1);
    Mat34_RotatePlane(m, Wrapped(-rot->x), 1, 2);
    Mat34_RotatePlane(m, Wrapped(-rot->y), 2, 0);
}

/* @from 0x0bf23c
   Gives the car's forward and up directions for its three angles: the rotation applied to (0, 0, 1) and
   to (0, -1, 0). */
void CarRotationToAxes(Vec4 *forward, Vec4 *up, Vec4 rot)
{
    Mat34 m;

    SetRotation(&m, &rot);
    *forward = TransposedProduct(&m, Vec4Of(0.0f, 0.0f, 1.0f, 1.0f));
    *up = TransposedProduct(&m, Vec4Of(0.0f, -1.0f, 0.0f, 1.0f));
}

/* @from 0x0bf3b4
   Works the three angles out of a forward and an up direction: the pitch from the unit forward vector's
   height against its level part (taken from the vector as given), the heading from its x and z, and the
   roll from the unit up vector turned back by the other two. */
void CarRotationFromAxes(Vec4 forward, Vec4 up, Vec4 *rot)
{
    Mat34 m;
    Vec4 v, f, u;
    float k;

    *rot = Vec4Of(0.0f, 0.0f, 0.0f, 0.0f);
    k = 1.0f / sqrtf(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
    f = Vec4Of(k * forward.x, k * forward.y, k * forward.z, 1.0f);
    k = 1.0f / sqrtf(up.x * up.x + up.y * up.y + up.z * up.z);
    u = Vec4Of(k * up.x, k * up.y, k * up.z, 1.0f);
    rot->x = Atan2Poly(f.y, sqrtf(1.0f - forward.y * forward.y));
    rot->y = Atan2Poly(-f.x, f.z);
    Mat34_SetIdentity(&m);
    Mat34_RotatePlane(&m, Wrapped(rot->y), 2, 0);
    Mat34_RotatePlane(&m, Wrapped(rot->x), 1, 2);
    v = TransposedProduct(&m, u);
    rot->z = -Atan2Poly(v.x, -v.y);
}

/* @from 0x0bf604
   Turns the car's angles by a step about its own axes: the pitch step and then the heading step (each
   only from 0.001 up) turn the forward and up directions before the car's rotation is applied, and new
   angles are worked out from them; the roll step is just added. */
void CarRotationTurn(Vec4 rot, Vec4 *out, Vec4 turn)
{
    Mat34 step, body;
    Vec4 f, u, angles;

    SetRotation(&body, &rot);
    f = Vec4Of(0.0f, 0.0f, 1.0f, 1.0f);
    u = Vec4Of(0.0f, -1.0f, 0.0f, 1.0f);
    if (Size(turn.x) >= 0.001f) {
        Mat34_SetIdentity(&step);
        Mat34_RotatePlane(&step, Wrapped(-turn.x), 1, 2);
        f = Turned(&step, f);
        u = Turned(&step, u);
        f = Turned(&body, f);
        u = Turned(&body, u);
        CarRotationFromAxes(f, u, &angles);
    } else {
        angles = rot;
    }

    SetRotation(&body, &angles);
    f = Vec4Of(0.0f, 0.0f, 1.0f, 1.0f);
    u = Vec4Of(0.0f, -1.0f, 0.0f, 1.0f);
    if (Size(turn.y) >= 0.001f) {
        Mat34_SetIdentity(&step);
        Mat34_RotatePlane(&step, Wrapped(-turn.y), 2, 0);
        f = Turned(&step, f);
        f = Turned(&body, f);
        u = Turned(&body, u);
        CarRotationFromAxes(f, u, &angles);
    }
    if (Size(turn.z) >= 0.001f)
        angles.z += turn.z;
    *out = angles;
}
