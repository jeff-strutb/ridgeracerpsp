/* The camera beside the course: it stands at one of the course's spots, sways, and zooms in as a car
 * passes. */
#include "race/CamBurial.h"

#include <stdlib.h>

#include "race/CamTV.h"
#include "race/CamTable.h"
#include "race/MapManager.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_gfx.h"
#include "sequence/RaceView.h"

const CCamProtoVtbl CCamBurial_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamBurial_Fini,
    .Delete = (void (*)(CCamProto *))CCamBurial_Delete,
    .Set = (void (*)(CCamProto *, const CamParam *))CCamBurial_Set,
    .Reset = (void (*)(CCamProto *))CCamBurial_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamBurial_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamBurial_ApplyToView,
    .Step = (void (*)(CCamProto *))CCamBurial_Step,
    .Stop = (void (*)(CCamProto *))CCamBurial_Stop,
};

float g_burialFastSpeed, g_burialSlowSpeed;

/* @from 0x0f2eac 0x0f2efc */
void CamBurial_InitStatics(void)
{
    g_burialFastSpeed = g_speedUnitFactor * 105.0f;
    g_burialSlowSpeed = g_speedUnitFactor * 75.0f;
}

/* @from 0x0f2f1c */
void CCamBurial_Fini(CCamBurial *self)
{
    CCamProto_Fini(&self->base);
}

/* @from 0x0f2f2c */
void CCamBurial_Delete(CCamBurial *self)
{
    CCamBurial_Fini(self);
    free(self);
}

/* @from 0x0f27b4
   The spots are the Replay file's; none is chosen yet. */
void CCamBurial_Set(CCamBurial *self, const CamParam *p)
{
    CCamProto_Set(&self->base, p);
    self->table = ((const CamReplayParam *)p)->replay->spots;
    self->cur = NULL;
}

/* @from 0x0f27f8 */
void CCamBurial_Reset(CCamBurial *self)
{
    CCamProto_Reset(&self->base);
}

/* @from 0x0f2814
   Stands at spot *arg, and finds where that is on the course near the car followed: within 1000 road
   points of it either way. */
void CCamBurial_Start(CCamBurial *self, int32_t *arg)
{
    RaceView *v = self->base.param.view;
    RaceView *mirror = self->base.param.prev;
    const BurialPoint *e = &self->table[*arg];
    int32_t d, lo, hi;
    float side;

    v->lens = 1;
    v->firstPerson = 0;
    CamSway_SetDefault(&self->sway);
    self->cur = &self->table[*arg];
    SetLensSetting(2, v);
    v->base.pos.x = e->pos.x;
    v->base.pos.y = e->pos.y;
    v->base.pos.z = e->pos.z;
    v->base.halfFov = e->fov * 0.5f * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->angleX = e->at.x;
    v->angleY = e->at.y;
    v->angleZ = e->at.z;
    v->base.zNear = 300.0f;
    v->coursePos = (float)CourseAreas_FindNearestPoint(&g_courseAreas, e->pos.x, e->pos.z);
    v->cameraCut = 1;
    v->cameraMode = 2;
    gfx_cut();
    self->zoom = 0;
    if (mirror)
        mirror->cameraMode = -1;
    d = rr_f2i(self->base.param.car->base.course.courseT);
    lo = CourseAreas_WrapIndex(&g_courseAreas, d - 1000);
    hi = CourseAreas_WrapIndex(&g_courseAreas, d + 1000);
    self->pointCourseDistance =
        (float)CourseAreas_FindNearestPointBetween(&g_courseAreas, lo, hi, e->pos.x, e->pos.z);
    CourseAreas_ProjectOnRoad(&g_courseAreas, rr_f2i(self->pointCourseDistance), &side,
                              &self->pointCourseDistance, e->pos.x, e->pos.z);
}

static float DistanceTo(const Vec3 *from, const Vec4 *p)
{
    Vec4 d = { p->x - from->x, p->y - from->y, p->z - from->z, 1.0f };

    return Vec3LengthInl(&d);
}

/* @from 0x0f29e0
   The nearest car within the zoom's range sets the zoom, by its nearness and its speed; the zoom keeps the
   most it reached and decays. It makes the camera sway more: the lens stays the spot's. */
void CCamBurial_ApplyToView(CCamBurial *self)
{
    const CamParam *p = &self->base.param;
    const BurialPoint *e = self->cur;
    const CRidgeCar *near = p->car;
    RaceView *v = p->view;
    float best = g_burialZoomRange;
    float amp;
    Mat34 m;
    Euler look;

    for (int i = 0; i < p->carCount; i++) {
        float l = DistanceTo(&e->pos, &p->cars[i]->base.pos);

        if (l < best) {
            best = l;
            near = p->cars[i];
        }
    }
    if (best < g_burialZoomRange) {
        float r;

        best -= g_burialFullZoomRange;
        if (best < 0.0f) {
            best = 1.0f;
        } else {
            best /= g_burialZoomRange - g_burialFullZoomRange;
            best = 1.0f - best;
            best *= g_burialZoomCurve * best;
        }
        r = Vec3LengthInl(&near->base.vel) - g_burialSlowSpeed;
        if (!(r < 0.0f)) {
            r /= g_burialFastSpeed - g_burialSlowSpeed;
            if (r > 1.0f)
                r = 1.0f;
            best *= r;
            if (best > 1.0f)
                best = 1.0f;
            if (self->zoom < best)
                self->zoom = best;
        }
    }
    CamSway_Step(&self->sway, g_burialSwayStep * g_camTimeScale);
    amp = (self->zoom + 0.01f) * 3.1415927f * g_burialSwayAmplitude;
    Mat34_SetIdentity(&m);
    Mat34_RotatePlane(&m, WrappedAngle(e->at.z), 0, 1);
    Mat34_RotatePlane(&m, WrappedAngle(amp * self->sway.x + e->at.x), 1, 2);
    Mat34_RotatePlane(&m, WrappedAngle(amp * self->sway.y + e->at.y), 2, 0);
    Mat34ToEulerDup(&look, &m, 4);
    v->angleX = look.a[0];
    v->angleY = look.a[1];
    v->angleZ = look.a[2];
    self->zoom *= g_burialZoomDecay;
    v->base.pos.x = e->pos.x;
    v->base.pos.y = e->pos.y;
    v->base.pos.z = e->pos.z;
    v->base.halfFov = e->fov * 0.5f * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->lapsDone = p->car->base.course.lap;
    v->eyeKept = v->base.pos;
    v->fov = v->base.halfFov + v->base.halfFov;
}

/* @from 0x0f2f54 */
void CCamBurial_Step(CCamBurial *self)
{
    (void)self;
}

/* @from 0x0f2de0 */
void CCamBurial_Stop(CCamBurial *self)
{
    (void)self;
}

/* @from 0x0f2de8
   Whether the spot is in use and the car followed is near it: a distance, whatever the window shows. */
int32_t CCamBurial_IsFollowedCarInView(CCamBurial *self)
{
    const BurialPoint *e = self->cur;

    return e && e->inUse && DistanceTo(&e->pos, &self->base.param.car->base.pos) < g_burialInViewRange;
}
