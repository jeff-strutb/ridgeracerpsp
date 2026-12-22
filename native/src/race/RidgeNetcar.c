/* A car driven on another console: it takes the place and the pedals of the states received, and works out
 * from them what is shown of it. Most of the physics' slots are empty. */
#include "race/RidgeNetcar.h"

#include <stdlib.h>

#include "race/CarMatrix.h"
#include "race/CarSpeedCurve.h"
#include "race/ComcarPace.h"
#include "race/NetcarLean.h"

#define FRAME_TIME 0.016666668f

#define SLOT(f) ((void (*)(CCarBufferPSP *))(f))
#define SLOT_INT(f) ((int (*)(CCarBufferPSP *))(f))
#define CARSLOT(f) ((void (*)(CRidgeCar *))(f))
#define COMSLOT(f) ((void (*)(CRidgeComcar *))(f))

const CRidgeComcarVtbl g_CRidgeNetcarVtbl = {
    {
        {
            SLOT(CRidgeNetcar_Fini),
            SLOT(CRidgeNetcar_Delete),
            SLOT(CRidgeNetcar_Start),
            SLOT(CRidgeNetcar_Step),
            SLOT(CRidgeNetcar_UpdateWheels),
            SLOT(CRidgeNetcar_UpdateOrientation),
            SLOT(CRidgeNetcar_UpdateCoursePosition),
            SLOT(CRidgeNetcar_ApplySteering),
            SLOT(CRidgeNetcar_UpdateLimits),
            SLOT(CRidgeNetcar_UpdateBodyMatrix),
            SLOT(CRidgeNetcar_UpdateCourseZones),
            SLOT(CRidgeNetcar_UpdateHeading),
            SLOT(RidgeCarPlaceWheelsUnlessType1),
            SLOT(CRidgeNetcar_Stop),
            CCarBufferPSP_EmptyCarSlot14,
            SLOT_INT(RidgeCarGetHitFlag),
            SLOT(RidgeCarMove),
            SLOT_INT(RidgeCarBuildDirections),
            SLOT(RidgeCarTrackPeakSpeed),
        },
        CARSLOT(CRidgeNetcar_PlaceWheels),
        CARSLOT(CRidgeNetcar_PublishState),
        RidgeCarLocateOnCourse,
    },
    COMSLOT(CRidgeNetcar_UpdateDirection),
    UpdateBodyTurn,
    BoxGap,
    FindCarTowardsLine,
    LateralShareFromLine,
    LateralFromLineShare,
    LateralShareOfRoom,
    LateralFromRoomShare,
    SetLateralMode,
    FindNearCars,
    UpdateLateralTarget,
    StepLateralMove,
    MeasureRoadBend,
    UpdateBendLevel,
    ComcarDriveStep,
    UpdateSteering,
    COMSLOT(CRidgeNetcar_FrameSteps),
    COMSLOT(CRidgeNetcar_TimeScaleStep),
    COMSLOT(CRidgeNetcar_ApplyReceivedState),
    COMSLOT(CRidgeNetcar_SweepStep),
    COMSLOT(CRidgeNetcar_RoadBendStep),
    COMSLOT(CRidgeNetcar_PedalStep),
    COMSLOT(CRidgeNetcar_FollowerStep),
    COMSLOT(CRidgeNetcar_SteeringStep),
    COMSLOT(CRidgeNetcar_WheelLoadStep),
    COMSLOT(CRidgeNetcar_WheelSlipStep),
    COMSLOT(CRidgeNetcar_BodyRecordStep),
    COMSLOT(CRidgeNetcar_MotionStep),
    COMSLOT(CRidgeNetcar_IntegrateStep),
    COMSLOT(CRidgeNetcar_DirectionStep),
    (void (*)(CRidgeComcar *, float, float, float))CRidgeNetcar_MoveAlongCourse,
    COMSLOT(CRidgeNetcar_TrackCourse),
    WrapRoadIndexSum,
    PlaceOnRoadLine,
    FindPassingShare,
    FindGapBetweenCars,
    KeepInFreeRoom,
    FollowPlayerLateral,
    HoldRoadSide,
    ComcarSlot61Nothing,
    StartWobble,
    StepWobble,
    SetBelowLevel,
    StepComcarPace,
    COMSLOT(CRidgeNetcar_BoostGaugeStep),
    COMSLOT(CRidgeNetcar_StepBoostAndTimeScale),
    COMSLOT(CRidgeNetcar_Frame),
};

static inline Angle Wrapped(float x)
{
    Angle a = { x };

    WrapAngleSplitTurn(&a);
    return a;
}

/* @from 0x0c19e4 0x0c1a14 */
void CRidgeNetcar_Init(CRidgeNetcar *self)
{
    CRidgeComcar_Init(&self->base);
    self->base.base.base.vt = &g_CRidgeNetcarVtbl.base.base;
}

/* @from 0x0c1a44 0x0c1a6c */
void CRidgeNetcar_Fini(CRidgeNetcar *self)
{
    self->base.base.base.vt = &g_CRidgeNetcarVtbl.base.base;
    CRidgeComcar_Fini(&self->base);
}

/* @from 0x0c1a94 */
void CRidgeNetcar_Delete(CRidgeNetcar *self)
{
    CRidgeNetcar_Fini(self);
    free(self);
}

/* ---- the slots that are empty for it ---- */

/* @from 0x0c1acc */
void CRidgeNetcar_Start(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c1ad4 */
void CRidgeNetcar_Step(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c1adc */
void CRidgeNetcar_UpdateWheels(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c1ae4 */
void CRidgeNetcar_UpdateOrientation(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c1aec */
void CRidgeNetcar_UpdateCoursePosition(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c1af4 */
void CRidgeNetcar_ApplySteering(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c1afc */
void CRidgeNetcar_UpdateLimits(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c1b04 */
void CRidgeNetcar_UpdateBodyMatrix(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c1b28 */
void CRidgeNetcar_UpdateHeading(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c1b30 */
void CRidgeNetcar_Stop(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c21b0 */
void CRidgeNetcar_FrameSteps(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c2824 */
void CRidgeNetcar_SweepStep(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c282c */
void CRidgeNetcar_RoadBendStep(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c2834 */
void CRidgeNetcar_PedalStep(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c283c */
void CRidgeNetcar_FollowerStep(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c2844 */
void CRidgeNetcar_SteeringStep(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c284c */
void CRidgeNetcar_WheelLoadStep(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c2854 */
void CRidgeNetcar_WheelSlipStep(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c285c */
void CRidgeNetcar_BodyRecordStep(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c2864 */
void CRidgeNetcar_MotionStep(CRidgeNetcar *self) { (void)self; }

/* @from 0x0c286c */
void CRidgeNetcar_IntegrateStep(CRidgeNetcar *self) { (void)self; }

/* ---- what is shown of it ---- */

/* @from 0x0c1b0c */
void CRidgeNetcar_UpdateCourseZones(CRidgeNetcar *self)
{
    RidgeCarCalcCourseZones(&self->base.base);
}

/* @from 0x0c1b38
   Gives the course's record the car's place and heading. */
void CRidgeNetcar_UpdateDirection(CRidgeNetcar *self)
{
    CCarBufferPSP *b = &self->base.base.base;
    Euler r;

    QuatToEulerDup(&r, &b->rot, 0);
    b->course.posX = b->pos.x;
    b->course.posZ = b->pos.z;
    b->course.heading = r.a[1];
}

/* @from 0x0c1b80
   Shows the gear, the engine's speed, the nitro and the wheels, the glow of the brake discs, which build up
   when it brakes above 150 km/h, and the brake lights. */
void CRidgeNetcar_PublishState(CRidgeNetcar *self)
{
    CRidgeCar *c = &self->base.base;
    CCarBufferPSP *b = &c->base;
    const CCarDyn *ph = &b->dynamics;
    const CarEngine *e = &c->engine;
    float share, speed, heat;
    int i;

    c->wheelSpin = c->wheels.steer;
    c->keptRpm = e->tach;
    b->rpm = e->tach;
    c->keptGear = e->gear + 1;
    b->gear = e->gear + 1;
    share = (c->boostLevel - 1.0f) * c->boostFallGain;
    b->boostShare = share < 1.0f ? share : 1.0f;
    b->wheelTurn = ph->localVel.z * c->stepTime / c->rearRadius;
    b->speed = ph->speed * 16.66667f;
    c->slipRatio = b->skidState == 1 ? 1.0f : 0.0f;
    for (i = 0; i < 4; i++)
        b->slip[i] = c->slipRatio;
    if (c->replayState != CAR_HELD)
        b->boostState = c->nitroState;
    speed = sqrtf(ph->localVel.x * ph->localVel.x + ph->localVel.y * ph->localVel.y
                  + ph->localVel.z * ph->localVel.z);
    if (c->input.brake == 0 || speed < 41.6667f) {
        heat = c->brakeHeat - 0.1f;
        c->brakeHeat = 0.0f < heat ? heat : 0.0f;
    } else {
        heat = c->brakeHeat + 0.1f;
        c->brakeHeat = heat < 1.0f ? heat : 1.0f;
    }
    b->brakeDiscGlow = c->brakeHeat * 0.9f;
    b->brakeDiscGlowLow = c->brakeHeat * 0.35f;
    if (c->input.brake == 0) {
        b->braking = 0.0f;
        b->brakeGlow -= b->brakeGlow * 0.13f + 0.06f;
        b->brakeGlow = 0.0f < b->brakeGlow ? b->brakeGlow : 0.0f;
    } else {
        b->braking = 1.0f;
        b->brakeGlow += 0.21f;
        b->brakeGlow = b->brakeGlow < 1.0f ? b->brakeGlow : 1.0f;
    }
}

/* @from 0x0c1e00
   Copies a matrix's three first columns and gives it the last one of a place in space. */
void Matrix43To44(Mat44 *d, const Mat43p *s)
{
    int i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 3; j++)
            d->m[i][j] = s->m[i][j];
    d->m[2][3] = d->m[1][3] = d->m[0][3] = 0.0f;
    d->m[3][3] = 1.0f;
}

/* A point of the drawn car moved by the body's offset. */
static inline Vec4 AddBodyOffset(const CRidgeCar *c, const Vec4 *p)
{
    return v4_make(p->x + c->bodyOffset.x, p->y + c->bodyOffset.y, p->z + c->bodyOffset.z, 1.0f);
}

static inline Euler WheelAngles(float steer, float spin)
{
    Euler e = { { Wrapped(steer).a, Wrapped(spin).a, Wrapped(0.0f).a }, 0 };

    return e;
}

/* @from 0x0c1e54
   Places the drawn car from the state received: the wheels' angles, the car's matrix, and the wheels in the
   world, keeping where they were. */
void CRidgeNetcar_PlaceWheels(CRidgeNetcar *self)
{
    CRidgeCar *c = &self->base.base;
    CCarBufferPSP *b = &c->base;
    const CarWheel *wheel = c->wheels.wheel;
    Mat43p mat;
    Mat34 rot;
    Vec4 v;
    int i;

    for (i = 0; i < 4; i++)
        b->wheelBasePos[i].y = b->wheelPos[i].y;
    b->wheelRot[0] = WheelAngles(-wheel[0].rot.a[0], c->wheelSpin);
    b->wheelRot[1] = WheelAngles(-wheel[1].rot.a[0], c->wheelSpin);
    b->wheelRot[2].a[0] = Wrapped(-wheel[2].rot.a[0]).a;
    b->wheelRot[3].a[0] = Wrapped(-wheel[3].rot.a[0]).a;
    b->wheelBaseRot[0].a[1] = Wrapped(c->wheelSpin).a;
    b->wheelBaseRot[1].a[1] = Wrapped(c->wheelSpin).a;

    Mat43p_FromScale(&mat, 1.0f);
    mat.t = AddBodyOffset(c, &b->pos);
    QuatToMat34(&rot, &b->rot);
    mat.rot = rot;
    b->bodyMat[0] = mat;
    Matrix43To44(&b->world[0], &mat);
    for (i = 0; i < 4; i++) {
        b->prevWheelPos[i] = b->wheelWorld[i];
        v = AddBodyOffset(c, &b->wheelPos[i]);
        v.y = v.y - (i < 2 ? c->frontHeight : c->rearHeight);
        b->wheelWorld[i] = v;
        Vec3SetTransformedPointMat43pWrap(v4_xyz(&v), &mat, v4_cxyz(&b->wheelWorld[i]));
        b->wheelWorld[i] = v;
    }
}

/* ---- the frame ---- */

/* @from 0x0c21b8
   The nitro: off, rising, full, falling. The state received starts it, once. */
void CRidgeNetcar_BoostGaugeStep(CRidgeNetcar *self)
{
    CRidgeCar *c = &self->base.base;
    float *received = &c->base.boostGauge[0];
    float speed = c->base.dynamics.speed;
    float extra = 0.0f;
    int done = 0;

    switch (c->nitroState) {
    case 0:
        if (0.01f < *received) {
            c->boostLevel = c->nitro.startLevel;
            c->nitroState = 1;
            *received = 0.0f;
            c->boostHold = 100.0f;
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
        if (0.01f < *received) {
            c->nitroState = 1;
            *received = 0.0f;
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

/* @from 0x0c23d8
   Steps the nitro and scales the car's own time by it, at most three times the race's. The engine is never
   slowed by it. */
void CRidgeNetcar_StepBoostAndTimeScale(CRidgeNetcar *self)
{
    CRidgeCar *c = &self->base.base;
    float s;

    CRidgeComcar_Vt(&self->base)->BoostGaugeStep(&self->base);
    s = c->timeScale * c->nitroFactor;
    s = s < 3.0f ? s : 3.0f;
    c->timeScale = s;
    c->timeScaleInv = 1.0f / s;
    c->stepTime = s * FRAME_TIME;
    c->stepRate = 1.0f / c->stepTime;
    c->stepTimeInv = c->timeScaleInv * FRAME_TIME;
    if (1.0f < s)
        c->engine.scale = s;
    else
        c->engine.scale = 1.0f;
}

/* @from 0x0c2478 */
void CRidgeNetcar_Frame(CRidgeNetcar *self)
{
    const CRidgeComcarVtbl *vt = CRidgeComcar_Vt(&self->base);

    vt->StepBoostAndTimeScale(&self->base);
    vt->FrameSteps(&self->base);
    vt->UpdateDirection(&self->base);
}

/* @from 0x0c24c4 */
void CRidgeNetcar_TimeScaleStep(CRidgeNetcar *self)
{
    CRidgeComcar_Vt(&self->base)->StepBoostAndTimeScale(&self->base);
}

/* @from 0x0c24e8
   Takes the state received: the pedals, full or off, the place and the angles, and from them the speeds, the
   ground's direction, the engine's speed, and the steering by the way the nose turned since the last
   frame. */
void CRidgeNetcar_ApplyReceivedState(CRidgeNetcar *self)
{
    CRidgeCar *c = &self->base.base;
    CCarBufferPSP *b = &c->base;
    CCarDyn *ph = &b->dynamics;
    Vec4 t = { 0 };
    Euler r;
    Angle turn;

    c->input.gas = b->gas == 0.0f ? 0 : 7;
    c->input.brake = b->brake == 0.0f ? 0 : 7;
    ph->pos = b->pos;
    Vec3ScaleSelf(&ph->pos, 0.001f);
    ph->pos.y = -ph->pos.y;
    ph->pos.z = -ph->pos.z;
    ph->pos.w = 1.0f;
    Vec3AddSelf(&ph->pos, &ph->bodyOffset);
    Vec3SubInl(&t, &ph->pos, &ph->prevPos);
    ph->vel = t;
    Vec3ScaleSelf(&ph->vel, 60.0f);
    ph->prevPos = ph->pos;
    QuatToEulerDup(&r, &b->rot, 4);
    ph->rot = r;
    ph->rot.a[0] = Wrapped(-ph->rot.a[0]).a;

    t = v4_make(0.0f, 1.0f, 0.0f, 1.0f);
    RotatePair((Angle){ r.a[2] }, &t.x, &t.y);
    RotatePair((Angle){ r.a[0] }, &t.y, &t.z);
    RotatePair((Angle){ r.a[1] }, &t.z, &t.x);
    b->course.normal = t;
    ph->speed = Vec3LengthInl(&ph->vel);
    ph->localVel = ph->vel;
    RotatePair((Angle){ r.a[1] }, &ph->localVel.z, &ph->localVel.x);
    ph->slipAngle = -Atan2Poly(ph->localVel.x, ph->localVel.z);
    CarSpeedCurveFollow(&c->engine, ph->speed, ph->localVel.z);

    turn = Wrapped(ph->rot.a[1] - ph->prevRot.a[1]);
    c->input.steer = 0;
    if (turn.a < -0.005f)
        c->input.steer = 127;
    else if (0.005f < turn.a)
        c->input.steer = -127;
    ph->prevRot = ph->rot;
    NetcarLeanStep(self, &c->input);
    CarBlockApplySteering(&c->wheels, ph->localVel.z, ph->speed, c->engine.clutch, ph->slipAngle, ph->speed,
                          ph->travelAngle, ph->localVel.z);
}

/* @from 0x0c2874 */
void CRidgeNetcar_DirectionStep(CRidgeNetcar *self)
{
    CRidgeComcar_Vt(&self->base)->UpdateDirection(&self->base);
}

/* @from 0x0c2898
   A tick far from the player is the same as any other: the time scale and the state received. */
void CRidgeNetcar_MoveAlongCourse(CRidgeNetcar *self, float base, float ratio, float offset)
{
    const CRidgeComcarVtbl *vt = CRidgeComcar_Vt(&self->base);

    (void)base;
    (void)ratio;
    (void)offset;
    vt->TimeScaleStep(&self->base);
    vt->RoadStateStep(&self->base);
    vt->SweepStep(&self->base);
}

/* @from 0x0c28e4 */
void CRidgeNetcar_TrackCourse(CRidgeNetcar *self)
{
    CRidgeComcar_Vt(&self->base)->UpdateDirection(&self->base);
}
