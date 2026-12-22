/* The TV camera of the replay. Each lap has a list of shots; a shot stands somewhere, follows the car
 * and may zoom, glide, turn round the car or blend its aim from one object to another. */
#include "race/CamTV.h"

#include <stdio.h>
#include <stdlib.h>

#include "race/CamTable.h"
#include "race/CarMatrix.h"
#include "race/MapManager.h"
#include "race/MapReflect.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_gfx.h"
#include "sequence/InfoBase.h"
#include "sequence/RaceView.h"

const CCamProtoVtbl CCamTV_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamTV_Fini,
    .Delete = (void (*)(CCamProto *))CCamTV_Delete,
    .Set = (void (*)(CCamProto *, const CamParam *))CCamTV_Set,
    .Reset = (void (*)(CCamProto *))CCamTV_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamTV_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamTV_ApplyToView,
    .Step = (void (*)(CCamProto *))CCamTV_Step,
    .Stop = (void (*)(CCamProto *))CCamTV_Stop,
};

enum { SHOT_ON_COURSE = 1, SHOT_ON_CAR = 2, SHOT_KEEPS_FRAME = 3 };     /* TVShot.fixed */

float g_tvSpeedUnit;
Ramp g_tvRampFar, g_tvRampNear;

/* @from 0x081cc4 0x081d74 */
void CamTV_InitStatics(void)
{
    g_tvSpeedUnit = g_speedUnitFactor * 150.0f;
    g_tvRampFar = (Ramp){ g_degToRad * 0.4f, 300000.0f, g_degToRad * 1.65f, 40000.0f };
    g_tvRampNear = (Ramp){ g_degToRad * 1.65f, 40000.0f, g_degToRad * 6.0f, 5000.0f };
}

/* @from 0x081d94 */
void CCamTV_Fini(CCamTV *self)
{
    CCamProto_Fini(&self->base);
}

/* @from 0x081da4 */
void CCamTV_Delete(CCamTV *self)
{
    CCamTV_Fini(self);
    free(self);
}

/* Puts a place that is given as a distance along the course (z) and a place across it (x) on the course;
   the height stays. */
static void PlaceOnCourse(Vec3 *p)
{
    float y;

    CourseAreas_GetRoadPosition(&g_courseAreas, &p->x, &y, &p->z, p->x, p->z);
}

/* The road point nearest the shot, within 1000 of the car either way. */
static float FindShotOnCourse(CCamTV *self)
{
    int32_t pos = rr_f2i(self->car->courseT);
    int32_t a = CourseAreas_WrapIndex(&g_courseAreas, pos - 1000);
    int32_t b = CourseAreas_WrapIndex(&g_courseAreas, pos + 1000);

    return (float)CourseAreas_FindNearestPointBetween(&g_courseAreas, a, b, self->shotPos.x, self->shotPos.z);
}

/* The point p of the car in the world. */
static Vec4 FromCar(const CCamTV *self, const Vec3 *p)
{
    Mat43p m = CCarBufferPSP_GetMatrix(&self->base.param.car->base);
    Vec4 r;

    Vec3SetTransformedPointMat43pWrap(v4_xyz(&r), &m, p);
    r.w = 1.0f;
    return r;
}

static Vec4 Rotated(const Quat *q, const Vec4 *v)
{
    Quat r = QuatRotateVector(q, v4_cxyz(v));

    return v4_make(r.x, r.y, r.z, r.w);
}

static void SetPlace(Vec4 *d, const Vec3 *p)
{
    d->x = p->x;
    d->y = p->y;
    d->z = p->z;
}

/* d = d + v * f */
static void AddScaled(Vec4 *d, const Vec4 *v, float f)
{
    d->x += v->x * f;
    d->y += v->y * f;
    d->z += v->z * f;
}

/* Whether the clock has come to a move's start. The clock goes round with the lap, so half a lap at most
   counts as past. */
static bool HasStarted(const CCamTV *self, float start)
{
    float d = g_tvClock - start;

    while (d < 0.0f)
        d += self->period * 2.0f;
    return (self->timedMode != 0 && start <= g_tvClock) || d <= self->period;
}

/* Five frames on, up to the end. */
static void CountFrames(int32_t *frame, int32_t total)
{
    if (*frame < total) {
        *frame += 5;
        if (total < *frame)
            *frame = total;
    }
}

/* @from 0x07f600
   Sets every part up for the first shot, though none is shown yet. */
void CCamTV_Set(CCamTV *self, const CamParam *cp)
{
    TVShot *s;

    CCamProto_Set(&self->base, cp);
    self->shotData = ((const CamReplayParam *)cp)->replay;
    self->car = &self->base.param.car->base.course;
    self->coursePos = self->car->courseT;
    self->shotCoursePos = self->car->courseT;
    self->lapsWrapped = self->car->lap;
    self->frames = 0;
    s = CCamTV_SearchTVCameraData(self);
    self->shot = s;
    self->period = (float)g_courseLength * 0.5f;
    if (s->fixed == SHOT_ON_COURSE) {
        PlaceOnCourse(&s->pos);
        s->fixed = 0;
    } else {
        SetPlace(&self->shotPos, &s->pos);
    }
    if (s->glide.retarget != 0) {
        PlaceOnCourse(&s->glide.tgt);
        s->glide.retarget = 0;
    }
    CCamTV_ResetGlide(self);
    CCamTV_StepGlide(self);
    CCamTV_InitTurn(self);
    CCamTV_StepTurn(self);
    CCamTV_ResetSway(self);
    CCamTV_ResetShake(self);
    self->lookShare = 0;
    self->zoomShare = 0;
    CCamTV_ResetProgress(self);
    CCamTV_Aim(self);
    self->aimTarget = self->aimDir;
    self->viewValue524 = 1.0f;
    self->lensParam = 0;
    self->shot = NULL;
    self->shotValue540 = 0;
    self->clearedAtSet536 = 0;
    self->keepLevel = 0;
    self->shotValue560 = 0;
    self->timedMode = 0;
    self->shotIndex = 0;
    self->fixedMode = 0;
    self->shotCoursePos = FindShotOnCourse(self);
}

/* @from 0x07f818 */
void CCamTV_Reset(CCamTV *self)
{
    CCamProto_Reset(&self->base);
}

/* @from 0x07f834 */
void CCamTV_Start(CCamTV *self, int32_t *arg)
{
    RaceView *v = self->base.param.view;
    RaceView *mirror = self->base.param.prev;

    (void)arg;
    v->lens = 1;
    v->firstPerson = 0;
    SetLensSetting(4, v);
    self->savedLensParam = v->lensParam;
    if (g_tvLap == 0)
        v->base.zNear = 300.0f;
    else
        v->base.zNear = g_courseViewDistance * 1000.0f;
    v->cameraCut = 1;
    v->cameraMode = 4;
    gfx_cut();
    if (mirror)
        mirror->cameraMode = -1;
}

/* @from 0x07f8cc
   During a lap the near distance follows the lens: g_lensSteps, from wide to narrow. That is the shot's own
   lens, not the opened one. */
void CCamTV_ApplyToView(CCamTV *self)
{
    RaceView *v = self->base.param.view;

    v->base.halfFov = self->fieldOfView * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->base.pos.x = self->shotPos.x;
    v->base.pos.y = self->shotPos.y;
    v->base.pos.z = self->shotPos.z;
    v->angleX = self->aim.a[0];
    v->angleY = self->aim.a[1];
    v->angleZ = self->aim.a[2];
    self->coursePos = CourseAreas_WrapDistance(&g_courseAreas, self->coursePos);
    v->coursePos = self->coursePos;
    v->eyeKept.x = self->look.x;
    v->eyeKept.y = self->look.y;
    v->eyeKept.z = self->look.z;
    v->lapsDone = self->lapsWrapped;
    v->keepLevel = self->keepLevel;
    v->fov = self->fullFov;
    v->shotValue740 = self->shot->viewValue276;
    v->lensParam = self->lensParam;
    v->followDistance = self->shot->dist0 < 0.0f ? self->base.param.car->base.course.courseT : self->shotCoursePos;
    v->lensValue736 = self->viewValue524;
    v->cameraCut = self->cut;
    if (self->cut)
        gfx_cut();
    if (g_tvLap != 0) {
        const LensStep *e = g_lensSteps;
        float x = v->base.halfFov * 2.0f;
        float r = e[5].val;

        for (int i = 0; i < 6; i++, e++) {
            if (e->key < x) {
                if (i == 0) {
                    r = e->val;
                } else {
                    float t = (x - e->key) / (e[-1].key - e->key);

                    r = e[-1].val * t + e->val * (1.0f - t);
                }
                break;
            }
        }
        v->base.zNear = r * 1000.0f;
    }
}

/* Takes up another shot: puts it on the course and starts every part of the camera again. */
static void TakeShot(CCamTV *self, TVShot *s)
{
    self->cut = 1;
    if (self->fixedMode != 0)
        CCamTV_PlaceFixedShot(self);
    self->shot = s;
    if (s->fixed == SHOT_ON_COURSE) {
        PlaceOnCourse(&s->pos);
        s->fixed = 0;
    } else if (s->fixed == SHOT_ON_CAR) {
        self->shotPos = FromCar(self, &s->pos);
    }
    if (s->glide.retarget != 0) {
        PlaceOnCourse(&s->glide.tgt);
        s->glide.retarget = 0;
    }
    self->lensParam = s->lensParam;
    self->viewValue524 = 0;
    self->shotValue540 = s->cameraValue284;
    self->shotValue560 = s->cameraValue304;
    CCamTV_InitTurn(self);
    CCamTV_StepTurn(self);
    CCamTV_Aim(self);
    self->aimTarget = self->aimDir;
    CCamTV_ResetGlide(self);
    CCamTV_ResetLookAngle(self);
    self->shakeFade = 0;
    CCamTV_DebugDisplay(self);
}

/* @from 0x07fa84
   A tick of the camera. */
void CCamTV_Step(CCamTV *self)
{
    const CRidgeCar *c = self->base.param.car;
    TVShot *s = CCamTV_SearchTVCameraData(self);
    float prev, d, z, a, k;
    Mat34 m, turned, t;
    Vec4 v, r;
    Euler e;

    self->cut = 0;
    if (s != self->shot)
        TakeShot(self, s);
    if (s->fixed == SHOT_ON_CAR)
        self->shotPos = FromCar(self, &s->pos);
    else
        SetPlace(&self->shotPos, &s->pos);

    /* Where on the course the view is, and the laps it has gone round. */
    prev = self->coursePos;
    if (s->fixedCoursePos == 0.0f)
        self->coursePos = c->base.course.courseT;
    else
        self->coursePos = s->fixedCoursePos;
    d = self->coursePos - prev;
    if (d < -g_halfTurn)
        self->lapsWrapped++;
    else if (g_halfTurn < d)
        self->lapsWrapped--;
    if (g_raceInfo->replay != 0) {
        if (self->cut == 1) {
            self->shotCoursePos = FindShotOnCourse(self);
        } else {
            float side;

            CourseAreas_ProjectOnRoad(&g_courseAreas, rr_f2i(self->shotCoursePos), &side, &self->shotCoursePos,
                                      self->shotPos.x, self->shotPos.z);
        }
    }
    CCamTV_StepGlide(self);
    CCamTV_StepTurn(self);

    /* The aim, and the lens by the distance. */
    self->aimDir = c->base.pos;
    self->aimDir.y = g_cameraHeight + self->car->posY + s->lookHeight * (1.0f - self->progress);
    self->aimDir.x -= self->shotPos.x;
    self->aimDir.y -= self->shotPos.y;
    self->aimDir.z -= self->shotPos.z;
    v = CCamTV_LookAheadOffset(self);
    self->aimDir.x += v.x;
    self->aimDir.y += v.y;
    self->aimDir.z += v.z;
    self->rampValue = Vec3LengthInl(&self->aimDir);
    self->fieldOfView = ReadRamp(&s->fovRamp, self->rampValue) * 0.5f;
    CCamTV_StepZoom(self);
    CCamTV_AimChange(self);
    self->aimTarget = self->aimDir;
    CCamTV_StepLookBlend(self);

    /* The sway and the shake: the shot's own strengths, or the timing's. */
    z = CCamTV_StepTiming(self);
    if (1.0f < z) {
        a = 0.0f;
        k = 1.0f;
    } else {
        a = 1.0f - z;
        k = z;
    }
    v = self->aimDir;
    CCamTV_UpdateSway(self, &t, s->sway[0] * a + k * 2.6f, s->sway[1] * a + z * 0.8f, s->sway[2] * a + z * 0.5f);
    Vec3TransformBankE100(&r, &t, &v);
    v = r;
    CCamTV_UpdateShake(self, &t, s->shake[0] * a + k * 3.0f, s->shake[1] * a + z * 2.4f,
                       s->shake[2] * a + z * 1.4f, s->shake[3] * a + z * 3.0f);
    Vec3TransformBankE100(&r, &t, &v);

    /* The angles, turned by the shot's own. */
    e = DirectionToEuler(r);
    EulerToMat34(&m, &e);
    e.a[0] = WrappedAngle(s->ang[0]).a;
    e.a[1] = WrappedAngle(s->ang[1]).a;
    e.a[2] = WrappedAngle(s->ang[2] + self->lookAngle).a;
    e.order = 4;
    EulerToMat34(&t, &e);
    Mat3Mul(&turned, &m, &t);
    Mat34ToEulerDup(&self->aim, &turned, 4);
    self->fullFov = self->fieldOfView + s->fovOffset;
    switch (s->lookFrom) {
    case 0:
        self->look = self->shotPos;
        break;
    case 1:
        self->look = c->base.pos;
        break;
    case 2:
        SetPlace(&self->look, &s->lookPoint);
        break;
    }
    self->keepLevel = s->keepLevel;
    if (self->keepLevel != 0)
        self->aim.a[2] = 0;
    CCamTV_EndStepNothing1(self);
    CCamTV_EndStepNothing2(self);
}

/* @from 0x0802f0 */
void CCamTV_Stop(CCamTV *self)
{
    self->base.param.view->shotValue740 = 0;
}

/* @from 0x0802fc
   The shot of the lap's list whose time has come: the last one that began before the clock. Before the first
   lap there is one shot, and the fixed modes have theirs. */
TVShot *CCamTV_SearchTVCameraData(CCamTV *self)
{
    const ReplayTrackRef *e;
    int32_t i = 0;

    if (self->fixedMode == 1)
        return &g_tvFixedShots[0];
    if (self->fixedMode == 2)
        return &g_tvFixedShots[1];
    if (g_tvLap == 0)
        return (TVShot *)&g_tvStartShot;        /* never written to: its place is final */
    if (g_tvLap >= 7) {
        fprintf(stderr, "!!!ERROR!!! No Such Data Lap %d @CCamTV::SearchTVCameraData\n", g_tvLap);
        exit(1);
    }
    e = self->shotData->lap[g_tvLap].track;
    while (0.0f <= e[1].time && e[1].time < g_tvClock) {
        i++;
        e++;
    }
    self->shotChanged = i != self->shotIndex;
    self->shotIndex = i;
    return e->shot;
}

/* @from 0x0803dc */
void CCamTV_DebugDisplay(CCamTV *self)
{
    (void)self;
}

/* @from 0x0803e4
   How far ahead of the car the camera looks along the course: the shot's ramp by the distance, scaled by
   the speed unit. */
Vec4 CCamTV_LookAheadOffset(CCamTV *self)
{
    float d = ReadRamp(&self->shot->ramp, self->rampValue);
    float k = 80.0f / g_tvSpeedUnit;
    float h;
    Vec4 r;

    GetCarCourseDirection(&r.x, self->car, &d);
    if (1.0f < k)
        k = 1.0f;
    self->lookAheadScale = k;
    h = k * 0.5f;
    r.x *= h;
    r.y *= h;
    r.z *= h;
    return r;
}

/* @from 0x0804bc
   The aim at the start of a shot, and the direction its look blends from. */
void CCamTV_Aim(CCamTV *self)
{
    const CRidgeCar *c = self->base.param.car;
    const TVLook *lk = &self->shot->look;

    self->aimDir = c->base.pos;
    self->aimDir.y = (self->aimDir.y + (g_cameraHeight + self->car->posY + self->shot->lookHeight)) * 0.5f;
    self->aimDir.x -= self->shotPos.x;
    self->aimDir.y -= self->shotPos.y;
    self->aimDir.z -= self->shotPos.z;
    self->rampValue = Vec3LengthInl(&self->aimDir);
    self->lookBlend = lk->on;
    if (self->lookBlend != 0) {
        self->lookDir = v4_make(0.0f, 0.0f, -1.0f, 1.0f);
        self->lookHold = lk->mode;
        RotatePair(WrappedAngle(lk->a), &self->lookDir.y, &self->lookDir.z);
        RotatePair(WrappedAngle(lk->b), &self->lookDir.z, &self->lookDir.x);
        if (self->shot->fixed == SHOT_ON_CAR)
            self->lookDir = Rotated(&c->base.rot, &self->lookDir);
    }
}

/* @from 0x080660
   The aim blends from the look's direction to the car, after a hold; the lens and the roll with it. */
void CCamTV_StepLookBlend(CCamTV *self)
{
    const TVLook *lk = &self->shot->look;
    float share, len;
    Vec4 dir;

    if (self->lookBlend == 0) {
        self->lookShare = 0.0f;
        return;
    }
    if (HasStarted(self, lk->start)) {
        if (0 < self->lookHold) {
            self->lookHold -= 5;
        } else {
            self->lookBlend -= 5;
            if (self->lookBlend < 0)
                self->lookBlend = 0;
        }
    }
    self->lookShare = HalfSineRamp((float)self->lookBlend / (float)lk->on);
    dir = self->aimDir;
    len = Vec3LengthInl(&dir);
    if (len <= 0.0f) {
        dir = v4_make(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        dir.x /= len;
        dir.y /= len;
        dir.z /= len;
    }
    share = self->lookShare;
    self->aimDir = v4_make(share * self->lookDir.x, share * self->lookDir.y, share * self->lookDir.z, 1.0f);
    AddScaled(&self->aimDir, &dir, 1.0f - share);
    self->lookAngle = self->lookShare * lk->startAngle;
    self->fieldOfView = lk->fov * 0.5f * self->lookShare + self->fieldOfView * (1.0f - self->lookShare);
}

/* @from 0x0808d0
   The lens eases to the zoom's value while the aim goes back to where it was a frame ago. Unlike the other
   moves it ends when the timed mode's clock is before its start. */
void CCamTV_StepZoom(CCamTV *self)
{
    const TVZoom *z = &self->shot->zoom;
    float d;

    if (z->frames == 0) {
        self->zoomShare = 0;
        return;
    }
    d = g_tvClock - z->start;
    while (d < 0.0f)
        d += self->period * 2.0f;
    if ((self->timedMode != 0 && g_tvClock < z->start) || self->period < d) {
        self->zoomFrame = 0;
        self->blendFrame = 0;
        self->zoomShare = 0;
        return;
    }
    if (self->zoomFrame == 0)
        self->lensSaved = self->fieldOfView;
    if (z->frames < 0) {
        self->zoomFrame = -1;
        self->fieldOfView = self->lensSaved;
    } else {
        CountFrames(&self->zoomFrame, z->frames);
        self->zoomShare = HalfSineRamp((float)self->zoomFrame / (float)z->frames);
        self->fieldOfView = z->value * 0.5f * self->zoomShare + self->fieldOfView * (1.0f - self->zoomShare);
    }
    if (self->blendFrame < z->blend) {
        const Vec4 *to = &self->aimTarget;
        float left;
        Vec4 v;

        CountFrames(&self->blendFrame, z->blend);
        self->zoomShare = HalfSineRamp((float)self->blendFrame / (float)z->blend);
        left = 1.0f - self->zoomShare;
        v = v4_make(self->aimDir.x - to->x, self->aimDir.y - to->y, self->aimDir.z - to->z, 1.0f);
        self->aimDir = v4_make(left * v.x + to->x, left * v.y + to->y, left * v.z + to->z, 1.0f);
    } else {
        self->aimDir = self->aimTarget;
    }
}

/* @from 0x080b48 */
void CCamTV_ResetGlide(CCamTV *self)
{
    self->glideFrame = 0;
}

/* The speed of a move at a frame of it, 0 to 1. */
static float MoveSpeed(int32_t t, int32_t accel, int32_t cruise, int32_t decel)
{
    float f;

    if (t < accel)
        return (float)t / (float)accel;
    if (t < accel + cruise)
        return 1.0f;
    f = (float)(t - accel - cruise);
    f /= (float)decel;
    return 1.0f - f;
}

/* @from 0x080b50
   Moves the camera to the glide's target, gathering speed and slowing down. On the car both places are the
   car's. */
void CCamTV_StepGlide(CCamTV *self)
{
    const TVShot *s = self->shot;
    const TVGlide *g = &s->glide;
    float n;
    Vec4 v;

    if (g->cruise == 0 || !HasStarted(self, g->start))
        return;
    if (self->glideFrame == 0 && g->keep == 0) {
        if (s->fixed == SHOT_ON_CAR)
            self->glidePos = FromCar(self, &s->pos);
        else
            SetPlace(&self->glidePos, &s->pos);
    }
    CountFrames(&self->glideFrame, g->cruise + g->accel + g->decel);
    n = ((float)(g->accel + g->decel) * 0.5f + (float)g->cruise) / g_shotFrameStep;
    v.x = (g->tgt.x - s->pos.x) / n;
    v.y = (g->tgt.y - s->pos.y) / n;
    v.z = (g->tgt.z - s->pos.z) / n;
    if (s->fixed == SHOT_ON_CAR) {
        const Vec4 *from = &self->base.param.car->base.pos;

        v = FromCar(self, v4_cxyz(&v));
        v.x -= from->x;
        v.y -= from->y;
        v.z -= from->z;
    }
    AddScaled(&self->glidePos, &v, MoveSpeed(self->glideFrame, g->accel, g->cruise, g->decel));
    self->shotPos = self->glidePos;
}

/* @from 0x080f04 */
void CCamTV_InitTurn(CCamTV *self)
{
    const TVTurn *t = &self->shot->turn;

    self->turnFrame = 0;
    self->turnAngleA = WrappedAngle(t->a0);
    self->turnAngleB = WrappedAngle(t->b0);
    self->ownerFrame = self->base.param.car->base.rot;
}

/* @from 0x080f90
   Swings the camera round its place at a distance, by two angles; the second goes the way the shot says. */
void CCamTV_StepTurn(CCamTV *self)
{
    const TVTurn *t = &self->shot->turn;
    int32_t total;
    float n, da, db, f = 0;
    bool moves = true;
    Vec4 dir;

    if (t->cruise == 0)
        return;
    total = t->accel + t->cruise + t->decel;
    if (HasStarted(self, t->start))
        CountFrames(&self->turnFrame, total);
    n = (float)(t->accel + t->decel) * 0.5f + (float)t->cruise;
    n /= g_shotFrameStep;
    db = t->b1 - t->b0;
    while (g_pi < db)
        db -= g_pi * 2.0f;
    while (db < -g_pi)
        db += g_pi * 2.0f;
    if (t->up != 0) {
        while (db < 0.0f)
            db += g_pi * 2.0f;
    } else {
        while (0.0f < db)
            db -= g_pi * 2.0f;
    }
    db = db / n;
    da = (t->a1 - t->a0) / n;
    if (self->turnFrame < t->accel) {
        f = (float)self->turnFrame / (float)t->accel;
    } else if (self->turnFrame <= t->accel + t->cruise) {
        f = 1.0f;
    } else if (self->turnFrame < total) {
        f = (float)(self->turnFrame - t->accel - t->cruise);
        f /= (float)t->decel;
        f = 1.0f - f;
    } else {
        moves = false;
    }
    if (moves) {
        self->turnAngleA = WrappedAngle(self->turnAngleA.a + da * f);
        self->turnAngleB = WrappedAngle(self->turnAngleB.a + db * f);
    }
    dir = v4_make(0, 0, -t->dist, 1.0f);
    RotatePair(self->turnAngleA, &dir.y, &dir.z);
    RotatePair(self->turnAngleB, &dir.z, &dir.x);
    if (self->shot->fixed == SHOT_ON_CAR)
        dir = Rotated(&self->base.param.car->base.rot, &dir);
    else if (self->shot->fixed == SHOT_KEEPS_FRAME)
        dir = Rotated(&self->ownerFrame, &dir);
    self->shotPos.x += dir.x;
    self->shotPos.y += dir.y;
    self->shotPos.z += dir.z;
}

/* @from 0x081360 */
void CCamTV_ResetShake(CCamTV *self)
{
    CamSway_SetDefault(&self->sway);
    self->shakeFade = 0;
}

/* @from 0x08138c
   The aim's change since the last step, as a distance between directions. */
void CCamTV_AimChange(CCamTV *self)
{
    Vec4 a, b;

    Vec3NormalizeInl(&a, &self->aimDir);
    Vec3NormalizeInl(&b, &self->aimTarget);
    a.x = a.x - b.x;
    a.y = a.y - b.y;
    a.z = a.z - b.z;
    self->shakeFromAim = Vec3LengthInl(&a) * g_aimChangeScale;
}

static void SwayMatrix(Mat34 *out, float x, float y)
{
    Euler e = { { WrappedAngle(x).a, WrappedAngle(y).a, 0 }, 4 };

    EulerToMat34(out, &e);
}

/* @from 0x08140c
   The shake grows with how fast the aim moves, up to lim, and comes in slowly after a cut. */
void CCamTV_UpdateShake(CCamTV *self, Mat34 *out, float t, float ry, float rx, float lim)
{
    float x = self->shakeFromAim * (1.0f - self->shakeMix);
    float l = lim * 0.03f;

    x = x + self->shakeBase * self->shakeMix;
    if (l < x)
        x = 1.0f;
    else
        x = x / l;
    x = HalfSineRamp(x) * self->shakeFade * 16.0f * g_pi * g_swayUnitToRadian;
    CamSway_Step(&self->sway, t * g_camTimeScale);
    SwayMatrix(out, rx * self->sway.x * x, ry * self->sway.y * x);
    self->shakeFade = self->shakeFade + g_camTimeScale * 0.2f;
    if (1.0f < self->shakeFade)
        self->shakeFade = 1.0f;
}

/* @from 0x081604 */
void CCamTV_ResetProgress(CCamTV *self)
{
    self->progress = 0;
    self->shakeMix = 0;
}

/* @from 0x081610
   Over the shot's first frames the lens eases to one that fits the distance. Returns how strongly the
   timing sways the camera: more and more for 150 frames, then less for 600. */
float CCamTV_StepTiming(CCamTV *self)
{
    int32_t frames = self->frames;
    float k, lens, x;

    self->progress = (float)frames / 600.0f;
    if (self->progress < 0.0f)
        self->progress = 0.0f;
    else if (1.0f < self->progress)
        self->progress = 1.0f;
    self->progress = HalfSineRamp(self->progress);
    k = 1.0f - (self->lookShare + self->zoomShare);
    self->shakeBase = self->shakeFromAim;
    self->shakeMix = 0;
    if (frames <= 0)
        return 0.0f;
    lens = ReadRamp(40000.0f < self->rampValue ? &g_tvRampFar : &g_tvRampNear, self->rampValue);
    x = (float)frames;
    x /= 150.0f;
    if (1.0f < x)
        x = 1.0f;
    x = HalfSineRamp(x);
    x *= k;
    self->fieldOfView = lens * x + self->fieldOfView * (1.0f - x);
    x = (float)frames;
    if (frames < 150) {
        x /= 150.0f;
        x = HalfSineRamp(x) * k;
        return x * ReadRamp(&g_tvLookRamp, self->rampValue);
    }
    if (frames < 750) {
        x -= 150.0f;
        x /= 600.0f;
        x = 1.0f - HalfSineRamp(x);
        x *= k;
        return x * ReadRamp(&g_tvLookRamp, self->rampValue);
    }
    return 0.0f;
}

/* @from 0x0817d0 */
void CCamTV_EndStepNothing1(CCamTV *self)
{
    (void)self;
}

/* @from 0x0817d8 */
void CCamTV_EndStepNothing2(CCamTV *self)
{
    (void)self;
}

/* @from 0x0817e0 */
void CCamTV_ResetSway(CCamTV *self)
{
    CamSway_SetDefault(&self->sway2);
}

/* @from 0x0817fc */
void CCamTV_UpdateSway(CCamTV *self, Mat34 *out, float t, float ry, float rx)
{
    CamSway_Step(&self->sway2, t * g_camTimeScale);
    SwayMatrix(out, rx * self->sway2.x * 16.0f * g_pi * g_swayUnitToRadian,
               ry * self->sway2.y * 16.0f * g_pi * g_swayUnitToRadian);
}

/* @from 0x081938 */
void CCamTV_ResetLookAngle(CCamTV *self)
{
    self->moveFrame = 0;
    self->lookAngle = 0;
}

/* @from 0x081944
   Rolls the picture from the look's angle to the move's. */
void CCamTV_StepMove(CCamTV *self)
{
    const TVMove *m = &self->shot->move;
    const TVLook *lk = &self->shot->look;
    float step;

    if (m->cruise == 0 || !HasStarted(self, m->start))
        return;
    if (self->moveFrame == 0 && m->keep == 0)
        self->lookAngle = lk->startAngle;
    CountFrames(&self->moveFrame, m->cruise + m->accel + m->decel);
    step = (m->target - lk->startAngle) /
           (((float)(m->accel + m->decel) * 0.5f + (float)m->cruise) / g_shotFrameStep);
    self->lookAngle += step * MoveSpeed(self->moveFrame, m->accel, m->cruise, m->decel);
}

/* @from 0x081b10
   Puts the shot of a fixed mode on the course: 1 beside the car, 2 over the race's place, coming down. */
void CCamTV_PlaceFixedShot(CCamTV *self)
{
    if (self->fixedMode == 1) {
        const CRidgeCar *c = self->base.param.car;
        TVShot *s = &g_tvFixedShots[0];
        float pos = c->base.course.courseT;
        float side = c->base.course.lateral - 0.8f;

        if (pos < 0.0f)
            pos = 0.0f;
        CourseAreas_GetRoadPosition(&g_courseAreas, &s->pos.x, &s->pos.y, &s->pos.z, side, pos);
        s->pos.y = c->base.pos.y;
        s->fixed = SHOT_KEEPS_FRAME;
    } else if (self->fixedMode == 2) {
        TVShot *s = &g_tvFixedShots[1];
        TVGlide *g = &s->glide;
        float pos = g_raceInfo->coursePos;

        if (pos < 0.0f)
            pos = 0.0f;
        CourseAreas_GetRoadPosition(&g_courseAreas, &s->pos.x, &s->pos.y, &s->pos.z, 5.0f, pos);
        s->pos.y = s->pos.y + 4000.0f;
        g->start = g_raceInfo->coursePos - 10.0f;
        g->accel = 450;
        g->decel = 450;
        g->cruise = 0;
        g->retarget = 0;
        g->keep = 0;
        CourseAreas_GetRoadPosition(&g_courseAreas, &g->tgt.x, &g->tgt.y, &g->tgt.z, -1.5f, pos);
        g->tgt.y = g->tgt.y + 2200.0f;
    }
}
