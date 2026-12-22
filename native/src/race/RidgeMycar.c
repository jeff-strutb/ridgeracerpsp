/* The player's car, and the ghost of a time attack: its controls from the input record, the three nitro
 * bottles, the tyres' force, and the frame. */
#include "race/RidgeMycar.h"

#include <stdlib.h>
#include <string.h>

#include "race/CarDriveStep.h"
#include "race/CarEventBlock.h"
#include "race/CarEventDispatch.h"
#include "race/CarMatrix.h"
#include "race/CarPhysUpdate.h"
#include "race/PlayerInputProxy.h"
#include "race/SlotResetChain.h"
#include "race/TrackGeometry.h"

#define FRAME_TIME 0.016666668f
#define PI_F 3.1415927f

#define SLOT(f) ((void (*)(CCarBufferPSP *))(f))
#define SLOT_INT(f) ((int (*)(CCarBufferPSP *))(f))

const CRidgeCarVtbl g_CRidgeMycarVtbl = {
    {
        SLOT(CRidgeMycar_Fini),
        SLOT(CRidgeMycar_Delete),
        SLOT(CRidgeMycar_Start),
        SLOT(CRidgeMycar_Step),
        SLOT(RidgeCarUpdateWheels),
        SLOT(RidgeCarUpdateOrientation),
        SLOT(RidgeCarUpdateCoursePosition),
        SLOT(RidgeCarApplySteering),
        SLOT(RidgeCarUpdateLimits),
        SLOT(RidgeCarUpdateBodyMatrix),
        SLOT(RidgeCarUpdateCourseZones),
        SLOT(RidgeCarUpdateHeading),
        SLOT(RidgeCarPlaceWheelsUnlessType1),
        SLOT(CRidgeMycar_Stop),
        CCarBufferPSP_EmptyCarSlot14,
        SLOT_INT(RidgeCarGetHitFlag),
        SLOT(RidgeCarMove),
        SLOT_INT(CRidgeMycar_BuildDirections),
        SLOT(RidgeCarTrackPeakSpeed),
    },
    RidgeCarPlaceWheels,
    RidgeCarPublishState,
    RidgeCarLocateOnCourse,
};

/* @from 0x0bfae4 0x0bfb30 */
void CRidgeMycar_Init(CRidgeMycar *self)
{
    CRidgeCar_Init(&self->base);
    self->base.base.vt = &g_CRidgeMycarVtbl.base;
    self->base.inputProxy = NULL;
    self->eyeOffset = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
}

/* @from 0x0bfb7c 0x0bfba4 */
void CRidgeMycar_Fini(CRidgeMycar *self)
{
    self->base.base.vt = &g_CRidgeMycarVtbl.base;
    CRidgeCar_Fini(&self->base);
}

/* @from 0x0bfbcc */
void CRidgeMycar_Delete(CRidgeMycar *self)
{
    CRidgeMycar_Fini(self);
    free(self);
}

/* @from 0x0bfc04
   Nothing. */
void CRidgeMycar_Start(CRidgeMycar *self)
{
    (void)self;
}

/* @from 0x0bfc0c
   A tick: the player's steps, then what the game sees of them. */
void CRidgeMycar_Step(CRidgeMycar *self)
{
    CRidgeMycar_PlayerFrameStep(self);
    CRidgeCar_Vt(&self->base)->PublishState(&self->base);
}

/* @from 0x0bfc40
   Nothing. */
void CRidgeMycar_Stop(CRidgeMycar *self)
{
    (void)self;
}

/* @from 0x0bfc48
   Gives the course's record the car's place, in the course's axes and units, and its heading. */
void CRidgeMycar_BuildDirectionVector(CRidgeMycar *self)
{
    const CCarDyn *ph = &self->base.base.dynamics;
    CarPhys *course = &self->base.base.course;
    Vec4 v = v4_make(ph->pos.x, -(ph->pos.y - ph->bodyOffset.y), -ph->pos.z, 1.0f);
    Angle heading = { ph->rot.a[1] };

    Vec3ScaleSelf(&v, 1000.0f);
    WrapAngleSplitTurn(&heading);
    course->posX = v.x;
    course->posZ = v.z;
    course->heading = heading.a;
}

/* @from 0x0bfcd4
   Places the car's corners in the world and tests its move against the walls, then takes the way to the
   nearest wall. Returns the kind of hit. */
int CRidgeMycar_BuildDirections(CRidgeMycar *self)
{
    CCarBufferPSP *b = &self->base.base;
    CCarDyn *ph = &b->dynamics;
    Vec4 t = { 0 };
    int i;

    for (i = 0; i < 4; i++) {
        Vec3SetTransformedPointMat43pWrap(v4_xyz(&t), &ph->body, v4_cxyz(&ph->corner[i]));
        ph->cornerWorld[i] = v4_make(t.x, -t.y, -t.z, 1.0f);
        Vec3ScaleSelf(&ph->cornerWorld[i], 1000.0f);
    }
    CarBuildFrameBlock(&g_carEventList, &self->base);
    NearestEdgeVector(&b->hitState, &b->pos, &t);
    b->wallOffset[0] = t.x;
    b->wallOffset[1] = t.y;
    b->wallOffset[2] = t.z;
    return b->hitKind;
}

/* @from 0x0bfdd0
   Maps an input between lo and hi, or between -hi and -lo, to 0 to 127, or 0 to -127. */
int CRidgeMycar_MapInputTo127(CRidgeMycar *self, int v, int lo, int hi)
{
    (void)self;
    if (v >= 0) {
        if (v < lo)
            v = lo;
        if (v > hi)
            v = hi;
        v -= lo;
        if (v < 0)
            v = lo;
    } else {
        if (v > -lo)
            v = -lo;
        if (v < -hi)
            v = -hi;
        v += lo;
        if (v > 0)
            v = -lo;
    }
    if (lo < hi)
        v = v * 127 / (hi - lo);
    return v;
}

/* @from 0x0bfe38
   Packs the tick's input into the controls. A pedal is either full or off. No nitro while the car is
   held. */
void CRidgeMycar_ReadInput(CRidgeMycar *self)
{
    const InputFrame *in = &self->base.inputProxy->last;
    DriveBits *bits = &self->base.input;
    int steer = CRidgeMycar_MapInputTo127(self, in->handle, 64, 200);
    int gas = CRidgeMycar_MapInputTo127(self, in->gas, 0, 100) >> 4;
    int brake = CRidgeMycar_MapInputTo127(self, in->brake, 0, 100) >> 4;

    bits->steer = (int8_t)steer;
    bits->gas = gas ? 7 : 0;
    bits->brake = brake ? 7 : 0;
    bits->shiftUp = in->shift == 1;
    bits->shiftDown = in->shift == -1;
    if (self->base.replayState != CAR_HELD)
        bits->nitro = in->sideBrake & 1;
    else
        bits->nitro = 0;
}

/* @from 0x0bff90
   Nothing. */
void CRidgeMycar_Nothing(CRidgeMycar *self)
{
    (void)self;
}

/* @from 0x0bff98
   The nitro: off, rising, full, falling. Starting one takes a full bottle. The speed's factor is its level,
   with more below 200 km/h, at most 2. */
void CRidgeMycar_BoostGaugeStep(CRidgeMycar *self)
{
    CRidgeCar *c = &self->base;
    float speed = c->base.dynamics.speed;
    float extra = 0.0f;
    int done = 0;

    switch (c->nitroState) {
    case 0:
        if (c->input.nitro) {
            if (100.0f <= c->boostCharge) {
                c->boostLevel = c->nitro.startLevel;
                c->boostCharge -= 100.0f;
                c->nitroState = 1;
                c->boostHold = 100.0f;
            }
        } else {
            c->boostLevel = 1.0f;
        }
        break;
    case 1:
        c->boostLevel += c->boostRiseStep;
        if (c->nitro.peakLevel < c->boostLevel) {
            c->boostLevel = c->nitro.peakLevel;
            c->nitroState = 2;
        }
        /* fall through */
    case 2:
        c->boostHold -= c->boostHoldStep;
        if (c->boostHold <= 0.0f) {
            done = 1;
            c->boostHold = 0.0f;
        }
        break;
    case 3:
        c->boostLevel += c->boostFallStep;
        if (c->boostLevel < 1.0f) {
            c->boostLevel = 1.0f;
            c->nitroState = 0;
        }
        if (c->input.nitro && 100.0f <= c->boostCharge) {
            c->boostCharge -= 100.0f;
            c->nitroState = 1;
            c->boostHold = 100.0f;
        }
        break;
    }
    if (c->nitroState == 1 || c->nitroState == 2) {
        if (speed <= 55.6f)
            extra = (55.6f - speed) / 55.6f;
    }
    if (c->nitroState == 3) {
        extra = (c->boostLevel - 1.0f) * c->boostFallGain;
        extra *= c->boostFallScale;
    }
    if (done) {
        c->boostFallStep = (1.0f - c->boostLevel) * 0.008333f;
        c->boostSlot = (c->boostSlot + 1) % 3;
        c->nitroState = 3;
        c->boostFallScale = extra;
    }
    c->nitroFactor = c->boostLevel + extra;
    c->nitroFactor = c->nitroFactor < 2.0f ? c->nitroFactor : 2.0f;
}

/* @from 0x0c01e8
   Steps the nitro and sets how fast the car's own time runs by it, at most three times the race's. */
void CRidgeMycar_StepBoostAndTimeScale(CRidgeMycar *self)
{
    CRidgeCar *c = &self->base;
    float s;

    CRidgeMycar_BoostGaugeStep(self);
    s = c->timeScaleBase * c->nitroFactor;
    s = s < 3.0f ? s : 3.0f;
    c->engine.scale = s;
    c->timeScale = s;
    c->timeScaleInv = 1.0f / s;
    c->stepTime = s * FRAME_TIME;
    c->stepRate = 1.0f / c->stepTime;
    c->stepTimeInv = c->timeScaleInv * FRAME_TIME;
}

/* Turns the tyres' force by the angle in the ground's plane. */
static void TurnTyreForce(Vec4 *d, Mat34 *m, float angle, const Vec4 *v)
{
    Angle a = { angle };

    Mat34_SetIdentity(m);
    WrapAngleSplitTurn(&a);
    Mat34_RotatePlane(m, a, 2, 0);
    Vec3TransformBankE100(d, m, v);
}

/* @from 0x0c0270
   The tyres' force from the angle between the nose and the way the car goes. It grows with the angle up to
   the specification's limit, where the car starts to slide, and fades below 10 m/s. Its part along the car
   is cut past what the drive grips. */
void CRidgeMycar_UpdateBodyRecord(CRidgeMycar *self)
{
    CRidgeCar *c = &self->base;
    CCarDyn *ph = &c->base.dynamics;
    BodyRecord *g = g_bodyRecord;
    const CarSpec *spec = ph->drive.my.tuning;
    Vec4 t = { 0 };
    float angle, limit, along;

    g->sideForce = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    ph->tyreForce = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    Vec3TransformM100(&t, &ph->body.rot, &ph->vel);
    ph->localVel = t;
    angle = -Atan2Poly(ph->localVel.x, ph->localVel.z);
    ph->slipAngle = angle;
    g->slipShare = angle;
    if (angle < 0.0f)
        g->slipShare = -angle;
    if (1.5707964f <= g->slipShare)
        g->slipShare = PI_F - g->slipShare;
    g->slipAngleAbs = g->slipShare;
    limit = spec->slipLimit * PI_F / 180.0f;
    if (g->slipShare < limit) {
        g->slipShare = g->slipShare / limit;
        ph->turning = 0;
        g->sideForceSize = ph->mass * 9.8f * g->slipShare * spec->sideGrip;
    } else {
        ph->turning = 1;
        g->sideForceSize = ph->mass * 9.8f * spec->sideGrip;
    }
    g->sideForceSize = g->sideForceSize * c->timeScale;
    if (ph->slipAngle < 0.0f)
        g->sideForceSize = -g->sideForceSize;
    if (ph->speed < 10.0f)
        g->sideForceSize = g->sideForceSize * (ph->speed * 0.1f);
    g->sideForce = v4_make(g->sideForceSize, 0.0f, 0.0f, 0.0f);
    TurnTyreForce(&t, &g->slipMatrix, ph->slipAngle, &g->sideForce);
    ph->tyreForce = t;

    along = ph->tyreForce.z;
    if (along < 0.0f)
        along = -along;
    g->driveForceSize = along;
    g->driveForceSize = g->driveForceSize < ph->mass * 9.8f ? g->driveForceSize : ph->mass * 9.8f;
    if (ph->mass * 9.8f * spec->driveGrip < g->driveForceSize) {
        float share;

        g->slipAngleAbs = g->slipAngleAbs + g->slipAngleAbs;
        share = CosPolyHalfTurn(g->slipAngleAbs);
        g->slipAngleAbs = share * share;
        g->excessForce = (g->driveForceSize - ph->mass * 9.8f * spec->driveGrip) * g->slipAngleAbs;
        g->driveForceSize = g->excessForce + ph->mass * 9.8f * spec->driveGrip;
        if (0.0f < ph->tyreForce.z)
            ph->tyreForce.z = g->driveForceSize * 0.5f;
        else
            ph->tyreForce.z = -g->driveForceSize * 0.5f;
    }
    TurnTyreForce(&t, &g->slipMatrix, -ph->slipAngle, &ph->tyreForce);
    ph->tyreForce = t;
    Vec3TransformM100(&t, &ph->matGround, &ph->tyreForce);
    ph->tyreForce = t;
}

/* @from 0x0c063c
   The physics of the tick: the wheels' loads, the springs, the tyres, then the forces and what they
   move. */
void CRidgeMycar_ClearBodyAndStepSubsystems(CRidgeMycar *self)
{
    CRidgeCar *c = &self->base;
    CCarDyn *ph = &c->base.dynamics;

    memset(g_bodyRecord, 0, sizeof *g_bodyRecord);
    CarWheelsSetLoad(&c->wheels, ph->gravity, ph->mass);
    CarWheelsSetSpringForce(c);
    CRidgeMycar_UpdateBodyRecord(self);
    RidgeCarCalcMotion(c, 0);
    RidgeCarIntegrate(c);
}

/* @from 0x0c06d4
   A tick: the nitro and the time scale, the driver's controls, the physics, the place on the course. */
void CRidgeMycar_PlayerFrameStep(CRidgeMycar *self)
{
    CRidgeMycar_StepBoostAndTimeScale(self);
    if (self->base.replayState >= 0)
        CarDriveStep(&self->base);
    CRidgeMycar_ClearBodyAndStepSubsystems(self);
    CRidgeMycar_BuildDirectionVector(self);
}

/* @from 0x0c071c
   Clears the moving body and gives the car its specification. */
void CRidgeMycar_LoadSpec(CRidgeMycar *self, CarSpec *s)
{
    CRidgeCar *c = &self->base;
    CCarDyn *ph = &c->base.dynamics;

    memset(ph, 0, sizeof *ph);
    RidgeCarApplySpec(c, &s->param);
    ph->drive.my.tuning = s;
    c->spec = s;
    ph->drive.mode = 0;
    c->engine.grip = 1.0f;
}
