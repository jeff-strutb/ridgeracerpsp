/* The camera that shows the scenery: a slow move between two places, looking from one point to another. */
#include "race/CamScenery.h"

#include <stdlib.h>

#include "race/CamTV.h"
#include "race/CamTable.h"
#include "race/CarMatrix.h"
#include "race/MapManager.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_gfx.h"
#include "sequence/RaceView.h"

const CCamProtoVtbl CCamScenery_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamScenery_Fini,
    .Delete = (void (*)(CCamProto *))CCamScenery_Delete,
    .Set = (void (*)(CCamProto *, const CamParam *))CCamScenery_Set,
    .Reset = (void (*)(CCamProto *))CCamScenery_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamScenery_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamScenery_ApplyToView,
    .Step = (void (*)(CCamProto *))CCamScenery_Step,
    .Stop = (void (*)(CCamProto *))CCamScenery_Stop,
};

/* @from 0x0f5264 */
void CCamScenery_Fini(CCamScenery *self)
{
    CCamProto_Fini(&self->base);
}

/* @from 0x0f5274 */
void CCamScenery_Delete(CCamScenery *self)
{
    CCamScenery_Fini(self);
    free(self);
}

/* @from 0x0f4a68
   The moves are the Replay file's zones. */
void CCamScenery_Set(CCamScenery *self, const CamParam *p)
{
    CCamProto_Set(&self->base, p);
    self->table = ((const CamReplayParam *)p)->replay->zones;
}

/* @from 0x0f4aa8 */
void CCamScenery_Reset(CCamScenery *self)
{
    CCamProto_Reset(&self->base);
}

/* @from 0x0f4ac4
   Begins move *arg, and finds where it is on the course near the car followed. */
void CCamScenery_Start(CCamScenery *self, int32_t *arg)
{
    RaceView *v = self->base.param.view;
    RaceView *mirror = self->base.param.prev;
    const SceneryPoint *e = &self->table[*arg];
    int32_t d, lo, hi;

    v->lens = 1;
    v->firstPerson = 0;
    CamSway_SetDefault(&self->sway);
    CamSway_SetDefault(&self->sway2);
    CamSway_Step(&self->sway, 50.0f);
    self->cur = &self->table[*arg];
    SetLensSetting(5, v);
    v->base.pos.x = e->pos.x;
    v->base.pos.y = e->pos.y;
    v->base.pos.z = e->pos.z;
    v->base.halfFov = e->fov * 0.5f * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->angleX = e->at.x;
    v->angleY = e->at.y;
    v->angleZ = e->at.z;
    d = rr_f2i(self->base.param.car->base.course.courseT);
    lo = CourseAreas_WrapIndex(&g_courseAreas, d - 1000);
    hi = CourseAreas_WrapIndex(&g_courseAreas, d + 1000);
    self->coursePos = (float)CourseAreas_FindNearestPointBetween(&g_courseAreas, lo, hi, e->pos.x, e->pos.z);
    v->cameraCut = 1;
    gfx_cut();
    v->base.zNear = 3500.0f;
    self->moveFrame = 0;
    v->cameraMode = 5;
    if (mirror)
        mirror->cameraMode = -1;
    v->lensValue736 = 0;
    v->lensParam = e->lensParam;
}

static float Between(float a, float b, float t)
{
    return (b - a) * t + a;
}

static Vec4 PointBetween(const Vec3 *a, const Vec3 *b, float t)
{
    return v4_make(Between(a->x, b->x, t), Between(a->y, b->y, t), Between(a->z, b->z, t), 1.0f);
}

/* d = d turned by e. */
static void TurnBy(Mat34 *d, const Euler *e)
{
    Mat34 a = *d;
    Mat34 b;

    EulerToMat34(&b, e);
    Mat3Mul(d, &a, &b);
}

/* @from 0x0f4c7c
   Five frames of the move: it gathers speed, cruises and slows down. The sway is stronger while it
   moves. */
void CCamScenery_ApplyToView(CCamScenery *self)
{
    const SceneryPoint *e = self->cur;
    const CRidgeCar *c = self->base.param.car;
    RaceView *v = self->base.param.view;
    float share = 0.0f, speed = 0.0f;       /* how much of the move is done, and how fast it goes */
    float total, amp, side;
    int32_t frame;
    Vec4 eye, dir;
    Euler r, look;
    Mat34 m;

    self->moveFrame += 5;
    frame = self->moveFrame;
    total = (float)(e->accel + e->decel) * 0.5f + (float)e->cruise;
    if (frame <= e->start) {
        share = 0.0f;
    } else if (frame <= e->start + e->accel) {
        speed = (float)(frame - e->start) / (float)e->accel;
        share = speed * speed * 0.5f * (float)e->accel / total;
    } else if (frame <= e->start + e->accel + e->cruise) {
        share = (float)(frame - e->start - e->accel) / (float)e->cruise;
        speed = 1.0f;
        share = ((float)e->accel * 0.5f + share * (float)e->cruise) / total;
    } else if (frame <= e->start + e->accel + e->cruise + e->decel) {
        float gone = (float)(frame - e->start - e->accel - e->cruise) / (float)e->decel;

        speed = 1.0f - gone;
        share = (float)e->accel * 0.5f + (float)e->cruise +
                (float)e->decel * 0.5f * (1.0f - speed * speed);
        share /= total;
    } else {
        share = 1.0f;
    }
    amp = g_scenerySwayLeast + (1.0f - g_scenerySwayLeast) * speed;
    v->base.halfFov = Between(e->fov, e->fov1, share) * 0.5f * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    eye = PointBetween(&e->pos, &e->pos1, share);
    v->base.pos.x = eye.x;
    v->base.pos.y = eye.y;
    v->base.pos.z = eye.z;
    dir = PointBetween(&e->at, &e->at1, share);
    dir.x -= eye.x;
    dir.y -= eye.y;
    dir.z -= eye.z;
    r = DirectionToEuler(dir);
    EulerToMat34(&m, &r);
    CamSway_Step(&self->sway2, e->swayRate * g_camTimeScale);
    r.a[0] = WrappedAngle(amp * e->swayX * self->sway2.x * 16.0f * g_pi * 3.0517578125e-05f).a;
    r.a[1] = WrappedAngle(amp * e->swayY * self->sway2.y * 16.0f * g_pi * 3.0517578125e-05f).a;
    CamSway_Step(&self->sway, e->swayRate * g_camTimeScale);
    r.a[2] = WrappedAngle(amp * e->swayZ * self->sway.x * 16.0f * g_pi * 3.0517578125e-05f).a;
    TurnBy(&m, &r);
    r.a[0] = WrappedAngle(e->ang[0]).a;
    r.a[1] = WrappedAngle(e->ang[1]).a;
    r.a[2] = WrappedAngle(e->ang[2]).a;
    TurnBy(&m, &r);
    Mat34ToEulerDup(&look, &m, 4);
    v->angleX = look.a[0];
    v->angleY = look.a[1];
    v->angleZ = look.a[2];
    if (e->base.x == 0.0f) {
        v->eyeKept = v->base.pos;
    } else {
        v->eyeKept.x = e->base.x;
        v->eyeKept.y = e->base.y;
        v->eyeKept.z = e->base.z;
    }
    if (e->coursePos != 0.0f)
        v->coursePos = e->coursePos;
    else
        v->coursePos = c->base.course.courseT;
    v->lapsDone = c->base.course.lap + 1;
    v->fov = v->base.halfFov + v->base.halfFov;
    CourseAreas_ProjectOnRoad(&g_courseAreas, rr_f2i(self->coursePos), &side, &self->coursePos, eye.x, eye.z);
}

/* @from 0x0f529c */
void CCamScenery_Step(CCamScenery *self)
{
    (void)self;
}

/* @from 0x0f525c */
void CCamScenery_Stop(CCamScenery *self)
{
    (void)self;
}
