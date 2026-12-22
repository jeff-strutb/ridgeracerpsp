/* The slow sway of the replay cameras, a sum of turning arms, and the ramp their moves are eased by. */
#include "race/CamSway.h"

#include "race/CamTable.h"
#include "race/CarMatrix.h"

/* @from 0x0f3f30
   Eight arms, all at angle 0. */
void CamSway_SetDefault(CamSway *self)
{
    static const CamSwayArm arms[8] = {
        { { 0 }, 0.028762141f, 8.0f },
        { { 0 }, 0.010546118f, 5.0f },
        { { 0 }, -0.00479369f, 3.0f },
        { { 0 }, 0.039308257f, 5.0f },
        { { 0 }, -0.067111664f, 4.0f },
        { { 0 }, 0.0071905353f, 2.0f },
        { { 0 }, -0.017449033f, 1.5f },
        { { 0 }, 0.0033555832f, 10.0f },
    };

    CamSway_SetArms(self, 8, arms);
}

/* @from 0x0f40bc */
void CamSway_SetArms(CamSway *self, int32_t count, const CamSwayArm *src)
{
    self->n = count;
    for (int i = 0; i < count && i < 16; i++)
        self->arm[i] = src[i];
}

/* @from 0x0f411c
   Turns every arm by its speed times t and adds up where the arms end. */
void CamSway_Step(CamSway *self, float t)
{
    Vec4 sum = { 0, 0, 0, 1.0f };

    for (int i = 0; i < self->n; i++) {
        CamSwayArm *e = &self->arm[i];
        Vec4 v = { e->len, 0, 0, 1.0f };
        Vec4 end;
        Mat34 m;

        e->angle.a = e->angle.a + t * e->speed;
        WrapAngleSplitTurn(&e->angle);
        Mat34_SetIdentity(&m);
        Mat34_RotatePlane(&m, WrappedAngle(e->angle.a), 0, 1);
        Vec3TransformBankE100(&end, &m, &v);
        sum.x += end.x;
        sum.y += end.y;
    }
    self->x = sum.x;
    self->y = sum.y;
}

/* @from 0x0f4290
   Half a sine wave from 0 to 1 while x goes from 0 to 1. */
float HalfSineRamp(float x)
{
    float d = x - 0.5f;

    if (0.5f < d)
        d = 0.5f;
    if (d < -0.5f)
        d = -0.5f;
    d *= 3.1415927f;
    return SinPolyHalfTurn(d) * 0.5f + 0.5f;
}
