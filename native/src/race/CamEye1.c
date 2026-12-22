/* The first person camera: the driver's eye on the car, and the back mirror's view. */
#include "race/CamEye1.h"

#include <stdlib.h>

#include "race/CamTable.h"
#include "race/MapReflect.h"
#include "race/RidgeMycar.h"
#include "rr/rr_gfx.h"
#include "sequence/RaceView.h"

const CCamProtoVtbl CCamEye1_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamEye1_Fini,
    .Delete = (void (*)(CCamProto *))CCamEye1_Delete,
    .Set = (void (*)(CCamProto *, const CamParam *))CCamEye1_Set,
    .Reset = (void (*)(CCamProto *))CCamEye1_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamEye1_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamEye1_ApplyToView,
    .Step = CCamProto_Step,
    .Stop = (void (*)(CCamProto *))CCamEye1_Stop,
};

/* @from 0x0c4b8c */
void CCamEye1_Fini(CCamEye1 *self)
{
    CCamProto_Fini(&self->base);
}

/* @from 0x0c4b9c */
void CCamEye1_Delete(CCamEye1 *self)
{
    CCamEye1_Fini(self);
    free(self);
}

/* @from 0x0c4444 */
void CCamEye1_Set(CCamEye1 *self, const CamParam *p)
{
    CCamProto_Set(&self->base, p);
    self->shake = ((const CamEyeParam *)p)->shake;
}

/* @from 0x0c447c */
void CCamEye1_Reset(CCamEye1 *self)
{
    CCamProto_Reset(&self->base);
}

/* @from 0x0c4498
   Puts the eye on the car, at 0.9 of its height and 100 forward. The car followed from the driver's eye is
   always the player's kind, which keeps the offset. */
void CCamEye1_Start(CCamEye1 *self, int32_t *arg)
{
    RaceView *v = self->base.param.view;
    RaceView *mirror = self->base.param.prev;
    CRidgeMycar *c = (CRidgeMycar *)self->base.param.car;

    (void)arg;
    v->cameraMode = 0;
    v->lens = 0;
    v->firstPerson = 1;
    v->cameraCut = 1;
    gfx_cut();
    if (mirror)
        mirror->cameraMode = 0;
    v->base.zNear = 300.0f;
    c->eyeOffset = v4_make(0.0f, c->base.dims.height * 0.9f, -100.0f, 1.0f);
    self->ofs = c->eyeOffset;
}

void SetMirrorView(const CamParam *p, float angleX)
{
    const RaceView *v = p->view;
    const CRidgeCar *c = p->car;
    const MapReflect *g = &g_mapReflect;
    RaceView *m = p->prev;
    int32_t across = -g->w;
    int32_t down = g->h;

    m->angleX = angleX;
    m->angleY = v->angleY + 3.14159f;
    m->angleZ = -v->angleZ;
    m->base.pos.x = v->base.pos.x;
    m->base.pos.y = v->base.pos.y + g->lift * 1000.0f;
    m->base.pos.z = v->base.pos.z;
    m->lapsDone = c->base.course.lap;
    m->coursePos = c->base.course.courseT;
    m->followDistance = c->base.course.courseT;
    m->eyeKept = m->base.pos;
    m->base.aspect = (float)g->w / (float)g->h * g->aspect;
    m->base.zNear = g->nearDistance * 1000.0f;
    m->base.zFar = g->farDistance * 1000.0f;
    m->base.halfFov = g->fov / 180.0f * 3.14159f * 0.5f;
    m->base.scale = 1.0f / TanRational(m->base.halfFov);
    m->base.w = across * m->base.widthSign;
    m->base.x = 2048;
    m->base.y = g->y + down / 2 + 1912;
    m->base.h = down;
    m->base.halfW = (float)across * 0.5f;
    m->base.halfH = (float)down * 0.5f;
    m->base.clipHalfWidth = (float)(g->w / 2 + 5);
    m->base.clipHalfHeight = (float)(g->h / 2 + 5);
}

/* @from 0x0c453c
   The eye is the car's offset point, never lower than 300 above the mean height of the wheels; the angles
   are the car's, a degree down, shaken by the springs. The lens is 55 degrees high. */
void CCamEye1_ApplyToView(CCamEye1 *self)
{
    const CamParam *p = &self->base.param;
    const CRidgeCar *c = p->car;
    RaceView *v = p->view;
    Quat t = QuatRotateVector(&c->base.rot, v4_cxyz(&self->ofs));
    Vec4 eye;
    Mat44 car, turn, m;
    Euler rot;
    float sum = 0.0f;
    float lowest;

    eye.x = t.x + c->base.pos.x;
    eye.y = t.y + c->base.pos.y;
    eye.z = t.z + c->base.pos.z;

    Mat34_SetIdentity(&turn.rot);
    Mat34_RotatePlane(&turn.rot, WrappedAngle(0.017444444f), 1, 2);
    QuatToMat34(&car.rot, &c->base.rot);
    MulMat44Mat44Mat44ColRow3(&m, &car, &turn);
    Mat34ToEulerDup(&rot, &m.rot, 4);
    v->angleX = WrappedAngle(rot.a[0] + self->shake->landPos * 0.00026844439f * 1.75f).a;
    v->angleY = rot.a[1];
    v->angleZ = WrappedAngle(rot.a[2] + self->shake->hitPos * 1.5f * 9.5873e-05f * 1.5f).a;

    for (int i = 0; i < 4; i++)
        sum += c->base.course.prevHeight[i];
    lowest = sum * 0.25f;
    lowest += 300.0f;
    if (eye.y < lowest)
        eye.y = lowest;
    v->base.pos.x = eye.x;
    v->base.pos.y = eye.y;
    v->base.pos.z = eye.z;
    v->base.halfFov = 0.9599311f * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->lapsDone = c->base.course.lap;
    v->coursePos = c->base.course.courseT;
    v->eyeKept = v->base.pos;
    v->fov = v->base.halfFov + v->base.halfFov;
    v->followDistance = c->base.course.courseT;
    if (p->prev)
        SetMirrorView(p, g_mapReflect.pitch / 180.0f * 3.14159f - v->angleX);
}

/* @from 0x0c4b84 */
void CCamEye1_Stop(CCamEye1 *self)
{
    (void)self;
}
