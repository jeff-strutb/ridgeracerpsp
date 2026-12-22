/* The stand-in cameras: one that does nothing, and two plain driving eyes that no replay uses. */
#include "race/CamDammy.h"

#include <stdlib.h>

#include "race/CamEye1.h"
#include "race/CamTable.h"
#include "race/MapReflect.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_gfx.h"
#include "sequence/RaceView.h"

const CCamProtoVtbl CCamDammy_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamDammy_Fini,
    .Delete = (void (*)(CCamProto *))CCamDammy_Delete,
    .Set = (void (*)(CCamProto *, const CamParam *))CCamDammy_Set,
    .Reset = (void (*)(CCamProto *))CCamDammy_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamDammy_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamDammy_ApplyToView,
    .Step = CCamProto_Step,
    .Stop = (void (*)(CCamProto *))CCamDammy_Stop,
};

const CCamProtoVtbl CCamDammyEye1_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamDammyEye1_Fini,
    .Delete = (void (*)(CCamProto *))CCamDammyEye1_Delete,
    .Set = CCamProto_Set,
    .Reset = CCamProto_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamDammyEye1_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamDammyEye1_ApplyToView,
    .Step = CCamProto_Step,
    .Stop = CCamProto_Stop,
};

const CCamProtoVtbl CCamDammyEye3_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamDammyEye3_Fini,
    .Delete = (void (*)(CCamProto *))CCamDammyEye3_Delete,
    .Set = CCamProto_Set,
    .Reset = CCamProto_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamDammyEye3_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamDammyEye3_ApplyToView,
    .Step = CCamProto_Step,
    .Stop = CCamProto_Stop,
};

/* @from 0x0f3e88 */
void CCamDammy_Fini(CCamDammy *self)
{
    CCamProto_Fini(&self->base);
}

/* @from 0x0f3e98 */
void CCamDammy_Delete(CCamDammy *self)
{
    CCamDammy_Fini(self);
    free(self);
}

/* @from 0x0f35c0 */
void CCamDammy_Set(CCamDammy *self, const CamParam *p)
{
    CCamProto_Set(&self->base, p);
}

/* @from 0x0f35dc */
void CCamDammy_Reset(CCamDammy *self)
{
    CCamProto_Reset(&self->base);
}

/* @from 0x0f35f8 */
void CCamDammy_Start(CCamDammy *self, int32_t *arg)
{
    (void)self;
    (void)arg;
}

/* @from 0x0f3600 */
void CCamDammy_ApplyToView(CCamDammy *self)
{
    (void)self;
}

/* @from 0x0f3608 */
void CCamDammy_Stop(CCamDammy *self)
{
    (void)self;
}

/* @from 0x0f3ec0 */
void CCamDammyEye1_Fini(CCamDammyEye1 *self)
{
    CCamProto_Fini(&self->base);
}

/* @from 0x0f3ed0 */
void CCamDammyEye1_Delete(CCamDammyEye1 *self)
{
    CCamDammyEye1_Fini(self);
    free(self);
}

/* @from 0x0f3610 */
void CCamDammyEye1_Start(CCamDammyEye1 *self, int32_t *arg)
{
    RaceView *v = self->base.param.view;

    (void)arg;
    v->cameraMode = 0;
    v->lens = 0;
    self->base.param.prev->cameraMode = 0;
    v->firstPerson = 1;
    v->cameraCut = 1;
    gfx_cut();
}

/* The eye at a fixed place on the car, looking along it a degree down, through a 55 degree lens. */
static void LookFromCar(const CamParam *p, float height, float back)
{
    const CRidgeCar *c = p->car;
    RaceView *v = p->view;
    const Vec3 ofs = { 0.0f, height, back };
    Quat t = QuatRotateVector(&c->base.rot, &ofs);
    Mat44 car, turn, m;
    Euler rot;

    Mat34_SetIdentity(&turn.rot);
    Mat34_RotatePlane(&turn.rot, WrappedAngle(0.017444444f), 1, 2);
    Mat34_RotatePlane(&turn.rot, WrappedAngle(0.0f), 2, 0);
    QuatToMat34(&car.rot, &c->base.rot);
    MulMat44Mat44Mat44ColRow3(&m, &car, &turn);
    Mat34ToEulerDup(&rot, &m.rot, 4);
    v->angleX = rot.a[0];
    v->angleY = rot.a[1];
    v->angleZ = rot.a[2];
    v->base.pos.x = t.x + c->base.pos.x;
    v->base.pos.y = t.y + c->base.pos.y;
    v->base.pos.z = t.z + c->base.pos.z;
    v->base.halfFov = 0.9599311f * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->lapsDone = c->base.course.lap;
    v->coursePos = c->base.course.courseT;
    v->eyeKept.x = v->base.pos.x;
    v->eyeKept.y = v->base.pos.y;
    v->eyeKept.z = v->base.pos.z;
    v->fov = 0.9599311f;
    v->followDistance = c->base.course.courseT;
}

/* @from 0x0f3634
   The original reads the car's height through a pointer that no car has any more (it is from an older
   form of the car); the height itself is the car's. */
void CCamDammyEye1_ApplyToView(CCamDammyEye1 *self)
{
    const CamParam *p = &self->base.param;

    LookFromCar(p, p->car->dims.height * 0.9f, -100.0f);
    if (p->prev)
        SetMirrorView(p, p->view->angleX + g_mapReflect.pitch / 180.0f * 3.14159f);
}

/* @from 0x0f3ef8 */
void CCamDammyEye3_Fini(CCamDammyEye3 *self)
{
    CCamProto_Fini(&self->base);
}

/* @from 0x0f3f08 */
void CCamDammyEye3_Delete(CCamDammyEye3 *self)
{
    CCamDammyEye3_Fini(self);
    free(self);
}

/* @from 0x0f3b88 */
void CCamDammyEye3_Start(CCamDammyEye3 *self, int32_t *arg)
{
    RaceView *v = self->base.param.view;

    (void)arg;
    v->cameraMode = 1;
    v->firstPerson = 1;
    self->base.param.prev->cameraMode = -1;
    v->cameraCut = 1;
    v->lens = 1;
    gfx_cut();
}

/* @from 0x0f3bb0
   The height as in CCamDammyEye1_ApplyToView. */
void CCamDammyEye3_ApplyToView(CCamDammyEye3 *self)
{
    const CamParam *p = &self->base.param;

    LookFromCar(p, p->car->dims.height + 800.0f, 5000.0f);
}
