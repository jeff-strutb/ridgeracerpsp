/* A car the computer drives: its setup, its nitro and time scale, the steps of its frame one by one, and
 * the cheap way it moves along its line when it is far from the player. */
#include "race/RidgeComcar.h"

#include <stdlib.h>
#include <string.h>

#include "race/CarMatrix.h"
#include "race/CarPhysUpdate.h"
#include "race/ComcarPace.h"
#include "race/MapManager.h"
#include "race/RaceRandom.h"
#include "race/SlotResetChain.h"

#define FRAME_TIME 0.016666668f
#define PI_F 3.1415927f
#define TWO_PI_F 6.2831855f
#define HALF_PI_F 1.5707964f
#define SHORT_TO_RADIANS 9.58738e-05f

int32_t g_comcarCatchUp;
CRidgeCar *g_playerCar;

#define SLOT(f) ((void (*)(CCarBufferPSP *))(f))
#define SLOT_INT(f) ((int (*)(CCarBufferPSP *))(f))

const CRidgeComcarVtbl g_CRidgeComcarVtbl = {
    {
        {
            SLOT(CRidgeComcar_Fini),
            SLOT(CRidgeComcar_Delete),
            SLOT(CRidgeComcar_Start),
            SLOT(CRidgeComcar_Step),
            SLOT(RidgeCarUpdateWheels),
            SLOT(RidgeCarUpdateOrientation),
            SLOT(RidgeCarUpdateCoursePosition),
            SLOT(RidgeCarApplySteering),
            SLOT(RidgeCarUpdateLimits),
            SLOT(RidgeCarUpdateBodyMatrix),
            SLOT(RidgeCarUpdateCourseZones),
            SLOT(RidgeCarUpdateHeading),
            SLOT(RidgeCarPlaceWheelsUnlessType1),
            SLOT(CRidgeComcar_Stop),
            CCarBufferPSP_EmptyCarSlot14,
            SLOT_INT(RidgeCarGetHitFlag),
            SLOT(RidgeCarMove),
            SLOT_INT(RidgeCarBuildDirections),
            SLOT(RidgeCarTrackPeakSpeed),
        },
        RidgeCarPlaceWheels,
        RidgeCarPublishState,
        RidgeCarLocateOnCourse,
    },
    CRidgeComcar_UpdateDirection,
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
    CRidgeComcar_FrameSteps,
    CRidgeComcar_TimeScaleStep,
    CRidgeComcar_RoadStateStep,
    CRidgeComcar_SweepStep,
    CRidgeComcar_RoadBendStep,
    CRidgeComcar_PedalStep,
    CRidgeComcar_FollowerStep,
    CRidgeComcar_SteeringStep,
    CRidgeComcar_WheelLoadStep,
    CRidgeComcar_WheelSlipStep,
    CRidgeComcar_BodyRecordStep,
    CRidgeComcar_MotionStep,
    CRidgeComcar_IntegrateStep,
    CRidgeComcar_DirectionStep,
    CRidgeComcar_MoveAlongCourse,
    CRidgeComcar_TrackCourse,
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
    CRidgeComcar_BoostGaugeStep,
    CRidgeComcar_StepBoostAndTimeScale,
    CRidgeComcar_Frame,
};

/* @from 0x0c078c 0x0c07e0
   A new car forgets the player's car and who may use nitro: the cars of a race are made before either is
   set. */
void CRidgeComcar_Init(CRidgeComcar *self)
{
    CRidgeCar_Init(&self->base);
    g_comcarCatchUp = 0;
    self->base.base.vt = &g_CRidgeComcarVtbl.base.base;
    g_playerCar = NULL;
    self->base.clearedAtStart2788 = 0;
    self->lastStateTime = -1;
    self->waitingFirstState = 1;
}

/* @from 0x0c0834 0x0c085c */
void CRidgeComcar_Fini(CRidgeComcar *self)
{
    self->base.base.vt = &g_CRidgeComcarVtbl.base.base;
    CRidgeCar_Fini(&self->base);
}

/* @from 0x0c0884 */
void CRidgeComcar_Delete(CRidgeComcar *self)
{
    CRidgeComcar_Fini(self);
    free(self);
}

/* @from 0x0c08bc
   Nothing. */
void CRidgeComcar_Start(CRidgeComcar *self)
{
    (void)self;
}

/* @from 0x0c08c4
   A tick, then what the game sees of it. */
void CRidgeComcar_Step(CRidgeComcar *self)
{
    CRidgeComcar_Vt(self)->Frame(self);
    CRidgeComcar_Vt(self)->base.PublishState(&self->base);
}

/* @from 0x0c0900
   Nothing. */
void CRidgeComcar_Stop(CRidgeComcar *self)
{
    (void)self;
}

/* @from 0x0c0908
   Gives the course's record the car's place, in the course's axes and units, and its heading. */
void CRidgeComcar_UpdateDirection(CRidgeComcar *self)
{
    const CCarDyn *ph = &self->base.base.dynamics;
    CarPhys *course = &self->base.base.course;
    Vec4 v = v4_make(ph->pos.x, -(ph->pos.y - ph->bodyOffset.y), -ph->pos.z, 1.0f);

    Vec3ScaleSelf(&v, 1000.0f);
    course->posX = v.x;
    course->posZ = v.z;
    course->heading = ph->rot.a[1];
}

/* ---- the setup ---- */

/* Sets the car's heading, and the steering's a quarter turn on. */
static void SetStartHeading(CRidgeComcar *self, float heading)
{
    CCarDyn *ph = &self->base.base.dynamics;
    Angle a = { heading };
    Angle across;

    WrapAngleSplitTurn(&a);
    ph->rot.a[1] = a.a;
    across.a = ph->rot.a[1] + HALF_PI_F;
    WrapAngleSplitTurn(&across);
    if (PI_F < across.a)
        ph->drive.com.heading = across.a - TWO_PI_F;
    else if (across.a < -PI_F)
        ph->drive.com.heading = across.a + TWO_PI_F;
    else
        ph->drive.com.heading = across.a;
}

/* The rest of either setup: the line, when it first looks for another one, the engine's speed at the start,
   and no nitro built up. */
static void StartDriving(CRidgeComcar *self)
{
    CRidgeCar *c = &self->base;
    CCarDyn *ph = &c->base.dynamics;
    CarDrive *d = &ph->drive;

    d->sliding = CARDRIVE_SLIDE;
    d->mode = LATERAL_ROOM_SHARE;
    d->com.roomShareTarget = d->com.roomShare = ph->roomShare;
    d->com.idleTime = RandomStepFloat(&ph->random) * 3.0f + 5.0f;
    d->com.startRpm = c->engine.spec->idleRpm + RandomStepFloat(&ph->random) * 3000.0f;
    g_comcarCatchUp = 0;
    c->engine.grip = 1.0f;
    c->pace = 0.0f;
    self->catchUpTime = 0.0f;
    self->catchUp = 0;
}

/* @from 0x0c0984
   Sets the car up from row i of a table, heading the way it stands on the course. */
void CRidgeComcar_SetupFromTable(CRidgeComcar *self, int i, CarRow *tab)
{
    CCarDyn *ph = &self->base.base.dynamics;
    CarRow *row = &tab[i];

    memset(ph, 0, sizeof *ph);
    RidgeCarApplySpec(&self->base, &row->param);
    ph->drive.com.paramInUse = (const ComcarParam *)&row->param;
    ph->drive.com.gripTime = row->gripTime;
    ph->drive.com.setAtSetup50 = 2.0f;
    SetStartHeading(self, self->base.base.course.heading);
    StartDriving(self);
}

/* @from 0x0c0b3c
   Sets the car up from its parameter file, heading along the course at its place on the grid. */
void CRidgeComcar_SetupFromSpec(CRidgeComcar *self, CarSpec *s)
{
    CCarDyn *ph = &self->base.base.dynamics;

    memset(ph, 0, sizeof *ph);
    RidgeCarApplySpec(&self->base, &s->param);
    CRidgeComcar_LoadSpec(self, s);
    ph->drive.com.gripTime = 0.0f;
    ph->drive.com.setAtSetup50 = 2.0f;
    self->base.spec = s;
    SetStartHeading(self, CourseAreas_GetPointHeading(&g_courseAreas, rr_f2i(self->base.startDist)));
    StartDriving(self);
    self->lastStateTime = -1;
    self->waitingFirstState = 1;
}

/* @from 0x0c0d00
   Takes a copy of the parameters. */
void CRidgeComcar_LoadSpec(CRidgeComcar *self, const CarSpec *s)
{
    CarDrive *d = &self->base.base.dynamics.drive;

    memset(&d->com.paramCopy, 0, sizeof d->com.paramCopy);
    d->com.paramCopy.param = s->param;
    d->com.paramInUse = &d->com.paramCopy;
}

/* ---- the frame ---- */

/* @from 0x0c0d98
   The driver and the physics of a tick. A held car only runs its engine. */
void CRidgeComcar_FrameSteps(CRidgeComcar *self)
{
    const CRidgeComcarVtbl *vt = CRidgeComcar_Vt(self);
    CRidgeCar *c = &self->base;
    CCarDyn *ph = &c->base.dynamics;

    memset(g_bodyRecord, 0, sizeof *g_bodyRecord);
    if (c->replayState != CAR_HELD) {
        vt->UpdateLateralTarget(self);
        vt->StepLateralMove(self);
        vt->MeasureRoadBend(self);
        vt->UpdateBendLevel(self);
        vt->ComcarDriveStep(self);
        vt->UpdateSteering(self);
        vt->StepWobble(self);
    } else {
        vt->SetBelowLevel(self);
        vt->ComcarDriveStep(self);
    }
    CarWheelsSetLoad(&c->wheels, ph->gravity, ph->mass);
    CarWheelsSetSpringForce(c);
    vt->UpdateBodyTurn(self);
    RidgeCarCalcMotion(c, 0);
    RidgeCarIntegrate(c);
}

/* @from 0x0c0edc
   The nitro: off, rising, full, falling. Unlike the player's it needs no bottle. */
void CRidgeComcar_BoostGaugeStep(CRidgeComcar *self)
{
    CRidgeCar *c = &self->base;
    float speed = c->base.dynamics.speed;
    float extra = 0.0f;
    int done = 0;

    switch (c->nitroState) {
    case 0:
        if (c->input.word & DRIVE_NITRO) {
            c->boostLevel = c->nitro.startLevel;
            c->nitroState = 1;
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
        if (c->input.word & DRIVE_NITRO) {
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

/* @from 0x0c10e8
   Steps the nitro and sets how fast the car's own time runs: the race's scale, the car's pace and the
   nitro, at most three times. The engine is never slowed by it. */
void CRidgeComcar_StepBoostAndTimeScale(CRidgeComcar *self)
{
    CRidgeCar *c = &self->base;
    float s;

    CRidgeComcar_Vt(self)->BoostGaugeStep(self);
    s = c->timeScaleBase * c->speedFactor * c->nitroFactor;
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

/* @from 0x0c1190 */
void CRidgeComcar_Frame(CRidgeComcar *self)
{
    const CRidgeComcarVtbl *vt = CRidgeComcar_Vt(self);

    vt->StepBoostAndTimeScale(self);
    vt->FrameSteps(self);
    vt->UpdateDirection(self);
}

/* ---- the frame's steps one by one ---- */

/* @from 0x0c11dc */
void CRidgeComcar_TimeScaleStep(CRidgeComcar *self)
{
    CRidgeComcar_Vt(self)->StepBoostAndTimeScale(self);
    memset(g_bodyRecord, 0, sizeof *g_bodyRecord);
}

/* @from 0x0c121c */
void CRidgeComcar_RoadStateStep(CRidgeComcar *self)
{
    if (self->base.replayState != CAR_HELD)
        CRidgeComcar_Vt(self)->UpdateLateralTarget(self);
}

/* @from 0x0c1250 */
void CRidgeComcar_SweepStep(CRidgeComcar *self)
{
    if (self->base.replayState != CAR_HELD)
        CRidgeComcar_Vt(self)->StepLateralMove(self);
}

/* @from 0x0c1284 */
void CRidgeComcar_RoadBendStep(CRidgeComcar *self)
{
    if (self->base.replayState != CAR_HELD)
        CRidgeComcar_Vt(self)->MeasureRoadBend(self);
}

/* @from 0x0c12b8 */
void CRidgeComcar_PedalStep(CRidgeComcar *self)
{
    if (self->base.replayState == CAR_HELD)
        CRidgeComcar_Vt(self)->SetBelowLevel(self);
    else
        CRidgeComcar_Vt(self)->UpdateBendLevel(self);
}

/* @from 0x0c12f0 */
void CRidgeComcar_FollowerStep(CRidgeComcar *self)
{
    CRidgeComcar_Vt(self)->ComcarDriveStep(self);
}

/* @from 0x0c1314 */
void CRidgeComcar_SteeringStep(CRidgeComcar *self)
{
    if (self->base.replayState != CAR_HELD)
        CRidgeComcar_Vt(self)->UpdateSteering(self);
}

/* @from 0x0c1348 */
void CRidgeComcar_WheelLoadStep(CRidgeComcar *self)
{
    CCarDyn *ph = &self->base.base.dynamics;

    if (self->base.replayState != CAR_HELD)
        CRidgeComcar_Vt(self)->StepWobble(self);
    CarWheelsSetLoad(&self->base.wheels, ph->gravity, ph->mass);
}

/* @from 0x0c13c0 */
void CRidgeComcar_WheelSlipStep(CRidgeComcar *self)
{
    CarWheelsSetSpringForce(&self->base);
}

/* @from 0x0c13dc */
void CRidgeComcar_BodyRecordStep(CRidgeComcar *self)
{
    CRidgeComcar_Vt(self)->UpdateBodyTurn(self);
}

/* @from 0x0c1400 */
void CRidgeComcar_MotionStep(CRidgeComcar *self)
{
    RidgeCarCalcMotion(&self->base, 0);
}

/* @from 0x0c141c */
void CRidgeComcar_IntegrateStep(CRidgeComcar *self)
{
    RidgeCarIntegrate(&self->base);
}

/* @from 0x0c1438 */
void CRidgeComcar_DirectionStep(CRidgeComcar *self)
{
    CRidgeComcar_Vt(self)->UpdateDirection(self);
}

/* ---- far from the player ---- */

/* @from 0x0c145c
   Moves the car on along its line, base * (its time scale * ratio + offset) course points, without any
   physics, and sets its speeds from the move. */
void CRidgeComcar_MoveAlongCourse(CRidgeComcar *self, float base, float ratio, float offset)
{
    CRidgeCar *c = &self->base;
    CCarDyn *ph = &c->base.dynamics;
    CarPhys *course = &c->base.course;
    CarDrive *d = &ph->drive;
    Vec4 v = { 0 };
    float step, dist, lateral, heading;
    int32_t segment;
    Angle a;
    Mat34 rot;

    if (c->replayState == CAR_HELD)
        return;
    course->prevCourse = course->courseT;
    course->prevY = course->posY;
    ph->prevPos = ph->pos;
    ph->prevRot = ph->rot;
    ph->prevLocalVel = ph->localVel;
    ph->prevVel = ph->vel;

    step = base * (c->timeScale * ratio + offset);
    dist = CourseAreas_WrapDistance(&g_courseAreas, course->courseT + step);
    segment = rr_f2i(dist);
    lateral = c->courseLine[segment].lateral;
    heading = (float)-c->courseLine[segment].heading * SHORT_TO_RADIANS;
    ph->prevSegment = ph->segment;
    ph->segment = segment;
    course->heading = heading;
    CourseAreas_GetRoadPosition(&g_courseAreas, &v.x, &v.y, &v.z, lateral, dist);
    course->posY = v.y;
    course->lateral = lateral;
    course->courseT = dist;
    v = v4_make(v.x, -v.y, -v.z, 1.0f);
    Vec3ScaleSelf(&v, 0.001f);
    ph->pos = v;
    a.a = heading;
    WrapAngleSplitTurn(&a);
    ph->rot.a[1] = a.a;
    ph->localVel = v4_make(0.0f, 0.0f, step, 1.0f);
    Vec3ScaleSelf(&ph->localVel, 59.999996f);

    a.a = ph->rot.a[1] + HALF_PI_F;
    WrapAngleSplitTurn(&a);
    d->com.heading = a.a;
    if (PI_F < a.a)
        d->com.heading = a.a - TWO_PI_F;
    else if (a.a < -PI_F)
        d->com.heading = a.a + TWO_PI_F;
    d->com.heading = d->com.heading + d->com.wobble;
    d->com.wobble = 0.0f;
    d->com.wobbling = 0;

    Mat43p_SetIdentity(&ph->body);
    Mat34_SetIdentity(&rot);
    a.a = -ph->rot.a[2];
    WrapAngleSplitTurn(&a);
    Mat34_RotatePlane(&rot, a, 0, 1);
    a.a = -ph->rot.a[0];
    WrapAngleSplitTurn(&a);
    Mat34_RotatePlane(&rot, a, 1, 2);
    a.a = -ph->rot.a[1];
    WrapAngleSplitTurn(&a);
    Mat34_RotatePlane(&rot, a, 2, 0);
    ph->body.rot = rot;
    ph->body.t = ph->pos;

    v = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    Vec3SubInl(&v, &ph->pos, &ph->prevPos);
    ph->vel = v;
    Vec3ScaleSelf(&ph->vel, 60.0f);
    ph->speed = Vec3LengthInl(&ph->vel);
}

/* @from 0x0c1860
   Counts the distance and the odometer when the course point changed, and splits the course position into
   its share and metres. */
void CRidgeComcar_TrackCourse(CRidgeComcar *self)
{
    CCarDyn *ph = &self->base.base.dynamics;
    const CarPhys *course = &self->base.base.course;
    float share, metres;

    ph->segmentMoved = 0;
    if (ph->prevSegment != ph->segment) {
        int32_t n = g_courseLength;
        int32_t d = ph->segment - ph->prevSegment;
        int32_t distance, moved;

        if (n >> 1 < d)
            d -= n;
        if (d < -(n >> 1))
            d += n;
        distance = ph->distance + d * 102;
        moved = distance - ph->odometerDistance;
        if (moved < 0)
            moved = -moved;
        ph->segmentMoved = 1;
        ph->distance = distance;
        if (moved / 100 > 0) {
            ph->odometer += moved;
            if (ph->odometer > 1999999999)
                ph->odometer = 2000000000;
            ph->odometerDistance = ph->distance;
        }
    }
    ph->cleared1c4 = 0.0f;
    ph->roomShare = 0.0f;
    share = course->courseT - (float)rr_f2i(course->courseT);
    ph->prevDistanceHundredths = ph->distanceHundredths;
    ph->segmentShare = share;
    metres = share * 1.024f;
    ph->sideMetres = course->lateral * 1.024f;
    ph->roadMetres = metres;
    ph->roadMetresCopy = metres;
    ph->distanceHundredths = ph->distance + rr_f2i(metres * 100.0f);
    ph->courseHundredths = rr_f2i(course->courseT * 100.0f);
    ph->courseRate = (course->courseT - course->prevCourse) / FRAME_TIME;
    CRidgeComcar_Vt(self)->UpdateDirection(self);
}
