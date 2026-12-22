/* The camera that circles the car, turned by hand from the pad. */
#include "race/CamCarCheck.h"

#include <stdlib.h>

#include "race/CamTV.h"
#include "race/CamTable.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_gfx.h"
#include "sequence/RaceView.h"
#include "system/CustomController.h"

const CCamProtoVtbl CCamCarCheck_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamCarCheck_Fini,
    .Delete = (void (*)(CCamProto *))CCamCarCheck_Delete,
    .Set = (void (*)(CCamProto *, const CamParam *))CCamCarCheck_Set,
    .Reset = (void (*)(CCamProto *))CCamCarCheck_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamCarCheck_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamCarCheck_ApplyToView,
    .Step = CCamProto_Step,
    .Stop = (void (*)(CCamProto *))CCamCarCheck_Stop,
};

/* @from 0x0f3588 */
void CCamCarCheck_Fini(CCamCarCheck *self)
{
    CCamProto_Fini(&self->base);
}

/* @from 0x0f3598 */
void CCamCarCheck_Delete(CCamCarCheck *self)
{
    CCamCarCheck_Fini(self);
    free(self);
}

/* @from 0x0f2f5c */
void CCamCarCheck_Set(CCamCarCheck *self, const CamParam *p)
{
    CCamProto_Set(&self->base, p);
}

/* @from 0x0f2f78 */
void CCamCarCheck_Reset(CCamCarCheck *self)
{
    CCamProto_Reset(&self->base);
}

/* @from 0x0f2f94 */
void CCamCarCheck_Start(CCamCarCheck *self, int32_t *arg)
{
    RaceView *v = self->base.param.view;
    RaceView *mirror = self->base.param.prev;

    (void)arg;
    v->lens = 1;
    SetLensSetting(7, v);
    v->base.halfFov = g_degToRad * 48.0f * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->cameraCut = 1;
    v->cameraMode = 7;
    gfx_cut();
    if (mirror)
        mirror->cameraMode = -1;
}

/* How far one input is pressed beyond the other, less a dead zone of 80. */
static int32_t PressedBeyond(int more, int less)
{
    const uint16_t *level = (const uint16_t *)g_pad[0].base.level;
    int32_t d = level[more] - level[less];

    if (d > 80)
        return d - 80;
    if (d < -80)
        return d + 80;
    return 0;
}

/* @from 0x0f3034
   Cross turns the camera's own spin on and off; pairs of inputs change the lens, the distance, the spin,
   the yaw (the stick sideways) and the pitch (the stick up and down). */
void CCamCarCheck_ApplyToView(CCamCarCheck *self)
{
    const CamParam *p = &self->base.param;
    const CRidgeCar *c = p->car;
    RaceView *v = p->view;
    int32_t dy, dp, dr, dd, dl;
    float heading;
    Vec4 eye;
    Quat t;
    Mat34 m;
    Euler look;

    if (g_pad[0].base.trig & 0x1000)
        self->spin = !self->spin;
    dy = PressedBeyond(15, 14);
    dp = PressedBeyond(16, 17);
    dr = PressedBeyond(2, 4);
    dd = PressedBeyond(20, 21);
    dl = PressedBeyond(19, 18);
    if (dl)
        self->lens += (float)dl * 1e-5f;
    if (dd)
        self->dist += (float)dd;
    if (dr)
        self->spinRate += (float)dr * 1e-6f;
    if (dy)
        self->yaw += g_pi * 0.005f * 0.01f * (float)dy;
    if (dp)
        self->pitch += g_pi * 0.005f * 0.005f * (float)dp;
    if (self->spin && dy == 0)
        self->yaw += g_pi * self->spinRate;
    if (self->yaw > g_pi * 2.0f)
        self->yaw -= g_pi * 2.0f;
    if (self->yaw < -g_pi * 2.0f)
        self->yaw += g_pi * 2.0f;
    if (self->pitch >= g_pi * 0.5f - 0.001f)
        self->pitch = g_pi * 0.5f - 0.001f;
    if (self->pitch < 0.0f)
        self->pitch = 0.0f;
    if (self->lens < g_degToRad)
        self->lens = g_degToRad;
    if (self->lens > g_degToRad * 75.0f)
        self->lens = g_degToRad * 75.0f;

    eye = v4_make(0.0f, 0.0f, -self->dist, 1.0f);
    RotatePair(WrappedAngle(self->pitch), &eye.y, &eye.z);
    RotatePair(WrappedAngle(self->yaw), &eye.z, &eye.x);
    t = QuatRotateVector(&c->base.rot, v4_cxyz(&eye));
    eye.x = t.x + c->base.pos.x;
    eye.y = t.y + c->base.pos.y;
    eye.z = t.z + c->base.pos.z;

    Mat34_SetIdentity(&m);
    heading = Atan2Poly(eye.x - c->base.pos.x, eye.z - c->base.pos.z);
    Mat34_RotatePlane(&m, WrappedAngle(0.0f), 0, 1);
    Mat34_RotatePlane(&m, WrappedAngle(-self->pitch), 1, 2);
    Mat34_RotatePlane(&m, WrappedAngle(heading), 2, 0);
    Mat34ToEulerDup(&look, &m, 4);
    v->angleX = look.a[0];
    v->angleY = look.a[1];
    v->angleZ = look.a[2];
    v->base.pos.x = eye.x;
    v->base.pos.y = eye.y;
    v->base.pos.z = eye.z;
    v->base.halfFov = self->lens * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->lapsDone = c->base.course.lap;
    v->coursePos = c->base.course.courseT;
    v->eyeKept = v->base.pos;
    v->fov = v->base.halfFov + v->base.halfFov;
    v->followDistance = c->base.course.courseT;
}

/* @from 0x0f3580 */
void CCamCarCheck_Stop(CCamCarCheck *self)
{
    (void)self;
}
