/* The third person camera: it follows the car as a body of its own on the course, sways with the
 * steering and the slide, tilts with the road, and keeps off the ground and the walls. */
#include "race/CamEye3.h"

#include <stdlib.h>

#include "race/CamTable.h"
#include "race/CarMatrix.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_gfx.h"
#include "sequence/RaceView.h"

const CCamProtoVtbl CCamEye3_vtbl = {
    .Fini = (void (*)(CCamProto *))CCamEye3_Fini,
    .Delete = (void (*)(CCamProto *))CCamEye3_Delete,
    .Set = (void (*)(CCamProto *, const CamParam *))CCamEye3_Set,
    .Reset = (void (*)(CCamProto *))CCamEye3_Reset,
    .Start = (void (*)(CCamProto *, int32_t *))CCamEye3_Start,
    .ApplyToView = (void (*)(CCamProto *))CCamEye3_ApplyToView,
    .Step = (void (*)(CCamProto *))CCamEye3_Step,
    .Stop = (void (*)(CCamProto *))CCamEye3_Stop,
};

/* @from 0x0c5890 */
void CCamEye3_Fini(CCamEye3 *self)
{
    CarPhysDestruct(&self->motion);
    CCamProto_Fini(&self->base);
}

/* @from 0x0c58e0 */
void CCamEye3_Delete(CCamEye3 *self)
{
    CCamEye3_Fini(self);
    free(self);
}

/* @from 0x0c4bc4 */
void CCamEye3_Set(CCamEye3 *self, const CamParam *p)
{
    CCamProto_Set(&self->base, p);
    self->shake = ((const CamEyeParam *)p)->shake;
    CCamEye3_PlaceEyes(self);
}

/* @from 0x0c4c04 */
void CCamEye3_Reset(CCamEye3 *self)
{
    CCamProto_Reset(&self->base);
}

/* @from 0x0c4c20
   The eye goes above and behind the car by the car's own offset, at rest. */
void CCamEye3_PlaceEyes(CCamEye3 *self)
{
    const CRidgeCar *c = self->base.param.car;
    const Vec4 *from = &c->base.pos;
    const CarPhys *road = &c->base.course;

    self->ofs = c->bodyOffset;
    self->ofs.y += c->dims.height + c->dims.chaseEyeRaise;
    self->ofs.z += c->dims.chaseEyeBack;
    self->eyePos = v4_make(from->x + self->ofs.x, from->y + self->ofs.y, from->z + self->ofs.z, 1.0f);
    self->lastEye = self->eyePos;
    self->push = v4_make(0, 0, 0, 0);
    self->dist = sqrtf(self->ofs.x * self->ofs.x + self->ofs.y * self->ofs.y + self->ofs.z * self->ofs.z);
    self->ang = Atan2Poly(self->ofs.y, self->ofs.z);
    self->offsetAngle = Atan2Poly(self->ofs.y, self->ofs.z);
    self->pitchState = 0;
    self->carPos = *from;
    self->eyePitch = 0;
    CarPhysSetPoint(&self->motion, road->posX, road->posY, road->posZ, road->courseT);
    self->setAtStart = 1.0f;
    self->swayCut = 0;
    self->sideSway = 0;
    self->turnSway = 0;
    self->turnSwayFast = 0;
    self->slipSway = 0;
    self->clearedAtStart = 0;
    self->maxPitchRise = 0.78539819f;
    self->maxPitchFall = 0.78539819f;
}

static void Move(Vec4 *v, const Vec4 *by)
{
    v->x += by->x;
    v->y += by->y;
    v->z += by->z;
}

/* The eye at its offset from carPos, tilted by eyePitch and turned to the heading. Returns the offset's
   height once tilted. */
static float PlaceEye(CCamEye3 *self, Angle heading)
{
    float y;

    self->eyePos = self->ofs;
    RotatePair(WrappedAngle(self->eyePitch), &self->eyePos.y, &self->eyePos.z);
    y = self->eyePos.y;
    RotatePair(heading, &self->eyePos.z, &self->eyePos.x);
    Move(&self->eyePos, &self->carPos);
    return y;
}

/* The road's slope along the heading moves the camera's pitch: a quarter of it uphill, more of it
   downhill. After a jump the pitch may turn at once; else it goes a degree a step at most. */
static void FollowSlope(CCamEye3 *self, const CRidgeCar *c, Angle heading)
{
    Vec4 up = c->base.course.normal;
    float rise = self->maxPitchRise;
    float fall = self->maxPitchFall;
    float want, step;

    RotatePair(WrappedAngle(-heading.a), &up.z, &up.x);
    want = Atan2Poly(up.z, up.y);
    want *= want > 0 ? 0.25f : 1.25f;
    step = want - self->eyePitch;
    if (self->pitchState == -1) {
        self->pitchState = 1;
        self->pitchRising = step > 0;
    }
    if (step < rise && step > -fall) {
        self->pitchState = 0;
    } else if (step > 0) {
        if (self->pitchRising != 1)
            self->pitchState = 0;
    } else if (self->pitchRising != 0) {
        self->pitchState = 0;
    }
    if (step > 0) {
        if (step > rise)
            step = rise;
    } else if (step < -fall) {
        step = -fall;
    }
    self->eyePitch += step;
    self->maxPitchRise = 0.017453292f;
    self->maxPitchFall = 0.017453292f;
}

/* @from 0x0c4df4
   sideSway is worked out but moves nothing: the original turns a sideways offset of 0 to the heading.
   Of the four wheels' heights only the last one counts, and a quarter of it, as in the original. */
void CCamEye3_Step(CCamEye3 *self)
{
    const CRidgeCar *c = self->base.param.car;
    const CCarDyn *b = &c->base.dynamics;
    Euler rot;
    Angle heading;
    Vec4 up = { 0, 1.0f, 0, 1.0f };
    Vec4 t;
    float turn = 0;
    float k, sway, want, step, low, lift, y, least;

    QuatToEulerDup(&rot, &c->base.rot, 4);
    self->swayCut -= 0.008f;
    if (self->swayCut < 0.0f)
        self->swayCut = 0;
    k = Vec3LengthInl(&b->groundVel) - 1.944446f;
    if (k < 0) {
        k = 0;
    } else {
        k /= 11.11112f;
        if (k > 1.0f)
            k = 1.0f;
    }
    k -= self->swayCut;
    if (k < 0)
        k = 0;

    /* The sways ease toward shares of the steering, stronger with speed. */
    sway = c->limits.used * k;
    self->sideSway += (sway * -37.5f - self->sideSway) * 0.12f;
    self->turnSway += (sway * -0.01308997f - self->turnSway) * 0.12f;
    turn += self->turnSway;
    self->turnSwayFast += (sway * -0.017453292f - self->turnSwayFast) * 0.2f;
    turn += self->turnSwayFast;

    /* And toward the slide's angle, 9 degrees a step at most. */
    want = b->slipAngle;
    if (want > 1.5707964f)
        want = 3.1415927f - want;
    else if (want < -1.5707964f)
        want = -3.1415927f - want;
    want *= k;
    step = want - self->slipSway;
    if (step > 0.15707964f)
        step = 0.15707964f;
    else if (step < -0.15707964f)
        step = -0.15707964f;
    self->slipSway = step + self->slipSway;
    turn += self->slipSway * 0.25f;
    heading = WrappedAngle(rot.a[1] + turn);

    /* The followed point: half way to the wheels' height, eased within 50, and up the car. */
    low = c->base.course.prevHeight[3];
    lift = c->dims.height * c->dims.centreHeight;
    low *= 0.25f;
    Vec3TransformBankE100(&t, &b->body.rot, &up);
    up = t;
    self->carPos = c->base.pos;
    step = (self->carPos.y + low) * 0.5f - self->carPos.y;
    if (step > 50.0f)
        step = 50.0f;
    else if (step < -50.0f)
        step = -50.0f;
    self->carPos.y += SinPolyHalfTurn(step / 50.0f * 3.1415927f * 0.5f) * 50.0f;
    Vec3ScaleInl(&t, &up, lift);
    Move(&self->carPos, &t);

    if (b->jumpState >= 2)
        self->pitchState = -1;
    else
        FollowSlope(self, c, heading);

    /* The eye, 300 above the ground at least: if it is lower the pitch gives way. */
    y = PlaceEye(self, heading);
    least = self->motion.posY + 300.0f;
    if (self->eyePos.y < least) {
        step = least - self->eyePos.y;
        step += y;
        step /= self->dist;
        if (!(step < 1.0f))
            step = 1.0f;
        step = FastAsinTable(step) - self->ang;
        self->eyePitch = -step;
        PlaceEye(self, heading);
    }
    self->motion.posX = self->eyePos.x;
    self->motion.posZ = self->eyePos.z;
    StepBodyOnly(&self->motion);
    Move(&self->eyePos, &self->push);
    CollectPlanes(&self->planes, self->motion.section, self->eyePos.x, self->eyePos.z);
    if (SlideAlongWalls(&self->planes, &self->eyePos, &self->lastEye, &t, 5.0f)) {
        Vec3AddSelf(&self->eyePos, &t);
        Vec3AddSelf(&self->push, &t);
    } else {
        Vec3ScaleSelf(&self->push, 0.95f);
    }
    self->lastEye = self->eyePos;

    self->look = rot;
    self->look.a[1] = WrappedAngle(heading.a + self->shake->hitPos * 1.5f * 9.5873e-05f).a;
    step = self->eyePitch + -0.017453292f;
    if (!(step > -0.7853982f))
        step = -0.7853982f;
    step += self->shake->landPos * 0.0002684444f;
    self->look.a[0] = WrappedAngle(step).a;
    self->look.a[2] = 0;
}

/* @from 0x0c56f0 */
void CCamEye3_Start(CCamEye3 *self, int32_t *arg)
{
    RaceView *v = self->base.param.view;
    RaceView *mirror = self->base.param.prev;

    (void)arg;
    v->lens = 1;
    v->firstPerson = 1;
    v->cameraCut = 1;
    v->cameraMode = 1;
    gfx_cut();
    if (mirror)
        mirror->cameraMode = -1;
    v->base.zNear = 300.0f;
}

/* @from 0x0c5728
   The lens is 55 degrees high. The eye that is kept is the car's place. */
void CCamEye3_ApplyToView(CCamEye3 *self)
{
    const CRidgeCar *c = self->base.param.car;
    RaceView *v = self->base.param.view;

    v->angleX = self->look.a[0];
    v->angleY = self->look.a[1];
    v->angleZ = self->look.a[2];
    v->base.pos.x = self->eyePos.x;
    v->base.pos.y = self->eyePos.y;
    v->base.pos.z = self->eyePos.z;
    v->base.halfFov = 0.95993108f * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->lapsDone = c->base.course.lap;
    v->coursePos = c->base.course.courseT;
    v->eyeKept.x = c->base.pos.x;
    v->eyeKept.y = c->base.pos.y;
    v->eyeKept.z = c->base.pos.z;
    v->fov = v->base.halfFov + v->base.halfFov;
    v->followDistance = c->base.course.courseT;
}

/* @from 0x0c5888 */
void CCamEye3_Stop(CCamEye3 *self)
{
    (void)self;
}
