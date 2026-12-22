/* The camera mounted on the car, at one of ten places. */
#include "race/CamOnBoard.h"

#include <stdlib.h>

#include "race/CamTV.h"
#include "race/CamTable.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_gfx.h"
#include "sequence/RaceView.h"

const CCamProtoVtbl CCamOnBoard_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamOnBoard_Fini,
    .Delete = (void (*)(CCamProto *))CCamOnBoard_Delete,
    .Set = (void (*)(CCamProto *, const CamParam *))CCamOnBoard_Set,
    .Reset = (void (*)(CCamProto *))CCamOnBoard_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamOnBoard_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamOnBoard_ApplyToView,
    .Step = CCamProto_Step,
    .Stop = (void (*)(CCamProto *))CCamOnBoard_Stop,
};

OnBoardMount g_onBoardMounts[10];
float g_onBoardMaxSwaySpeed, g_onBoardMinSwaySpeed;

/* @from 0x0f47c4 0x0f4a10
   In front, behind, and beside the car at four heights, all looking away from it, through a 38 degree
   lens. */
void CamOnBoard_InitStatics(void)
{
    static const struct { Vec3 pos; float yaw; } places[10] = {
        { { 0.0f, 600.0f, -500.0f }, 0.0f },
        { { 0.0f, 600.0f, 500.0f }, 180.0f },
        { { 800.0f, 300.0f, 0.0f }, -90.0f },
        { { -800.0f, 300.0f, 0.0f }, 90.0f },
        { { 800.0f, 1000.0f, 0.0f }, -90.0f },
        { { -800.0f, 1000.0f, 0.0f }, 90.0f },
        { { 800.0f, 2000.0f, 0.0f }, -90.0f },
        { { -800.0f, 2000.0f, 0.0f }, 90.0f },
        { { 800.0f, 5000.0f, 0.0f }, -90.0f },
        { { -800.0f, 5000.0f, 0.0f }, 90.0f },
    };

    g_onBoardMaxSwaySpeed = g_speedUnitFactor * 350.0f;
    g_onBoardMinSwaySpeed = g_speedUnitFactor * 150.0f;
    for (int i = 0; i < 10; i++) {
        OnBoardMount *e = &g_onBoardMounts[i];

        e->pos = places[i].pos;
        e->ang = v3_make(0.0f, g_degToRad * places[i].yaw, 0.0f);
        e->fov = g_degToRad * 38.0f;
        e->lens = 0;
        e->sways = 1;
    }
}

/* @from 0x0f4a30 */
void CCamOnBoard_Fini(CCamOnBoard *self)
{
    CCamProto_Fini(&self->base);
}

/* @from 0x0f4a40 */
void CCamOnBoard_Delete(CCamOnBoard *self)
{
    CCamOnBoard_Fini(self);
    free(self);
}

/* @from 0x0f42f8 */
void CCamOnBoard_Set(CCamOnBoard *self, const CamParam *p)
{
    CCamProto_Set(&self->base, p);
}

/* @from 0x0f4314 */
void CCamOnBoard_Reset(CCamOnBoard *self)
{
    CCamProto_Reset(&self->base);
}

/* @from 0x0f4330
   Goes to mount *arg. */
void CCamOnBoard_Start(CCamOnBoard *self, int32_t *arg)
{
    RaceView *v = self->base.param.view;
    RaceView *mirror = self->base.param.prev;

    self->cur = &g_onBoardMounts[*arg];
    CamSway_SetDefault(&self->sway);
    v->firstPerson = 1;
    v->lens = self->cur->lens;
    SetLensSetting(3, v);
    self->startPos = self->base.param.car->base.pos;
    v->base.halfFov = self->cur->fov * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->cameraCut = 1;
    gfx_cut();
    v->base.zNear = 300.0f;
    v->cameraMode = (*arg + 1) << 16 | 3;
    self->peakSway = 0;
    if (mirror)
        mirror->cameraMode = -1;
}

/* @from 0x0f4444
   The mount turned with the car, swaying with its speed. */
void CCamOnBoard_ApplyToView(CCamOnBoard *self)
{
    const CRidgeCar *c = self->base.param.car;
    RaceView *v = self->base.param.view;
    const OnBoardMount *e = self->cur;
    Quat t = QuatRotateVector(&c->base.rot, &e->pos);
    Vec4 eye;
    Mat44 car, turn, m;
    Euler look;
    float a = 0.0f, b = 0.0f;

    eye = v4_make(t.x + c->base.pos.x, t.y + c->base.pos.y, t.z + c->base.pos.z, t.w);
    if (e->sways != 0) {
        float k;

        a = Vec3LengthInl(&c->base.vel) - g_onBoardMinSwaySpeed;
        if (a < 0.0f) {
            a = 0.0f;
        } else {
            a = a / (g_onBoardMaxSwaySpeed - g_onBoardMinSwaySpeed);
            if (1.0f < a)
                a = 1.0f;
            if (self->peakSway < a)
                self->peakSway = a;
        }
        CamSway_Step(&self->sway, a * g_onBoardSwaySpeed * g_camTimeScale * 60.0f);
        k = (a + 0.01f) * 3.14159274f * g_onBoardSwayAmplitude;
        a = k * 1.2f * self->sway.x;
        b = k * 0.6f * self->sway.y;
    }
    Mat34_SetIdentity(&turn.rot);
    Mat34_RotatePlane(&turn.rot, WrappedAngle(e->ang.z), 0, 1);
    Mat34_RotatePlane(&turn.rot, WrappedAngle(a + e->ang.x), 1, 2);
    Mat34_RotatePlane(&turn.rot, WrappedAngle(b + e->ang.y), 2, 0);
    QuatToMat34(&car.rot, &c->base.rot);
    MulMat44Mat44Mat44ColRow3(&m, &car, &turn);
    v->firstPerson = 1;
    v->lens = e->lens;
    self->startPos = eye;
    Mat34ToEulerDup(&look, &m.rot, 4);
    v->angleX = look.a[0];
    v->angleY = look.a[1];
    v->angleZ = look.a[2];
    v->lapsDone = c->base.course.lap;
    v->base.pos.x = eye.x;
    v->base.pos.y = eye.y;
    v->base.pos.z = eye.z;
    v->coursePos = c->base.course.courseT;
    v->eyeKept = v->base.pos;
    v->fov = v->base.halfFov + v->base.halfFov;
    v->followDistance = c->base.course.courseT;
}

/* @from 0x0f47bc */
void CCamOnBoard_Stop(CCamOnBoard *self)
{
    (void)self;
}
