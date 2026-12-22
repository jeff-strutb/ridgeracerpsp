/* The base of every driven car: its place on the course, the physics step that the forces and the
 * suspension end in, the course's zones, putting it on the grid, and what the rest of the game reads of it. */
#include "race/RidgeCarBase.h"

#include <stdlib.h>

#include "race/CarEventBlock.h"
#include "race/CarEventDispatch.h"
#include "race/CarMatrix.h"
#include "race/CarPhysUpdate.h"
#include "race/CarRotationSetup.h"
#include "race/ComcarPace.h"
#include "race/MapManager.h"
#include "race/RaceRandom.h"
#include "race/SlotResetChain.h"
#include "rr/rr_gfx.h"

#define FRAME_TIME 0.016666668f

/* The rolling drag a wheel adds by the kind of surface under it (1 to 7; 0 is the road). */
static const float s_surfaceDrag[7] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 0.2f };

/* An angle, wrapped into a turn. */
static inline Angle Wrapped(float x)
{
    Angle a = { x };

    WrapAngleSplitTurn(&a);
    return a;
}

static inline Euler MakeEuler(Angle x, Angle y, Angle z, int order)
{
    Euler e = { { x.a, y.a, z.a }, order };

    return e;
}

/* Between the course's axes and the car's: y and z change sign. */
static inline void FlipYZ(Vec4 *v)
{
    v->y = -v->y;
    v->z = -v->z;
    v->w = 1.0f;
}

/* A step cut to whole thousandths. */
static inline void CutToThousandths(Vec4 *v)
{
    int32_t x, y, z;

    Vec3ScaleSelf(v, 1000.0f);
    x = rr_f2i(v->x);
    y = rr_f2i(v->y);
    z = rr_f2i(v->z);
    *v = v4_make((float)x, (float)y, (float)z, 1.0f);
    Vec3ScaleSelf(v, 0.001f);
}

/* ---- the class ---- */

#define SLOT(f) ((void (*)(CCarBufferPSP *))(f))
#define SLOT_INT(f) ((int (*)(CCarBufferPSP *))(f))

const CRidgeCarVtbl g_CRidgeCarVtbl = {
    {
        SLOT(CRidgeCar_Fini),
        SLOT(CRidgeCar_Delete),
        SLOT(RidgeCarStart),
        SLOT(RidgeCarStep),
        SLOT(RidgeCarUpdateWheels),
        SLOT(RidgeCarUpdateOrientation),
        SLOT(RidgeCarUpdateCoursePosition),
        SLOT(RidgeCarApplySteering),
        SLOT(RidgeCarUpdateLimits),
        SLOT(RidgeCarUpdateBodyMatrix),
        SLOT(RidgeCarUpdateCourseZones),
        SLOT(RidgeCarUpdateHeading),
        SLOT(RidgeCarPlaceWheelsUnlessType1),
        SLOT(RidgeCarStop),
        CCarBufferPSP_EmptyCarSlot14,
        SLOT_INT(RidgeCarGetHitFlag),
        SLOT(RidgeCarMove),
        SLOT_INT(RidgeCarBuildDirections),
        SLOT(RidgeCarTrackPeakSpeed),
    },
    RidgeCarPlaceWheels,
    RidgeCarPublishState,
    RidgeCarLocateOnCourse,
};

/* @from 0x0b6754 0x0b682c
   Builds the base, the two words before the engine, the limits and the wheels, then lets go of the
   controls. */
void CRidgeCar_Init(CRidgeCar *self)
{
    CCarBufferPSP_Init(&self->base);
    self->base.vt = &g_CRidgeCarVtbl.base;
    CarDriveBlockConstruct();
    CarLimitsConstruct(&self->limits);
    CarWheels_Init(&self->wheels);
    self->input.steer = 0;
    self->input.gas = 0;
    self->input.brake = 0;
    self->input.shiftUp = 0;
    self->input.shiftDown = 0;
    self->input.nitro = 0;
}

/* @from 0x0b6904 0x0b6990
   Takes the parts down in the opposite order. */
void CRidgeCar_Fini(CRidgeCar *self)
{
    self->base.vt = &g_CRidgeCarVtbl.base;
    CarWheelsDestruct(&self->wheels);
    CarLimitsDestruct(&self->limits);
    CarDriveBlockDestruct();
    CCarBufferPSP_Fini(&self->base);
}

/* @from 0x0b6a1c */
void CRidgeCar_Delete(CRidgeCar *self)
{
    CRidgeCar_Fini(self);
    free(self);
}

/* @from 0x0b6ab0
   Nothing. */
void RidgeCarStart(CRidgeCar *c)
{
    (void)c;
}

/* @from 0x0b6ab8
   Nothing. */
void RidgeCarStop(CRidgeCar *c)
{
    (void)c;
}

/* ---- the slots of a frame ---- */

/* @from 0x0b6ac0
   Finds the car on the course from its position and heading. */
void RidgeCarStep(CRidgeCar *c)
{
    CarPhys *course = &c->base.course;
    Euler e;

    course->posX = c->base.pos.x;
    course->posZ = c->base.pos.z;
    QuatToEulerDup(&e, &c->base.rot, 4);
    course->heading = e.a[1];
    CarPhysicsStep(course);
}

/* @from 0x0b6b10 */
void RidgeCarUpdateWheels(CRidgeCar *c)
{
    CarUpdateWheels(c);
}

/* @from 0x0b6b2c */
void RidgeCarUpdateOrientation(CRidgeCar *c)
{
    RidgeCarCalcOrientation(c);
}

/* The speed over the ground and in all, and the engine's wheel speeds from it. */
static void UpdateSpeeds(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    Vec4 v = c->frameVel;
    float ground, speed;

    ground = sqrtf(v.x * v.x + v.z * v.z);
    g_bodyRecord->drag = ground;
    speed = sqrtf(ground * ground + v.y * v.y);
    ph->speed = speed;
    ph->speedKmh = speed * 3.6f;
    c->engine.wheelAccel = ph->localVel.z * 3.125f;
    c->engine.wheelSpeed = ph->speed * 3.125f;
}

/* The step from one course point to another, the short way round. */
static inline int32_t SegmentStep(int32_t from, int32_t to)
{
    int32_t n = g_courseLength;
    int32_t half = n >> 1;
    int32_t d = to - from;

    if (half < d)
        d -= n;
    if (d < -half)
        d += n;
    return d;
}

/* @from 0x0b6b48
   Takes the course point under the car, counts the distance and the odometer when it changed, and works
   out the speeds. */
void RidgeCarUpdateCoursePosition(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    int32_t old = ph->segment;
    int32_t now = rr_f2i(c->base.course.courseT);

    ph->prevSegment = old;
    ph->segment = now;
    ph->segmentMoved = 0;
    if (old != now) {
        int32_t distance = ph->distance + SegmentStep(old, now) * 102;
        int32_t moved = distance - ph->odometerDistance;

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
    UpdateSpeeds(c);
}

/* @from 0x0b6d1c
   Rolls and turns the wheels by the car's speed and steering. */
void RidgeCarApplySteering(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;

    CarBlockApplySteering(&c->wheels, ph->localVel.z, ph->speed, c->engine.clutch, ph->slipAngle, ph->speed,
                          ph->travelAngle, ph->localVel.z);
}

/* @from 0x0b6d58 */
void RidgeCarUpdateLimits(CRidgeCar *c)
{
    CarLimitsUpdate(&c->limits, c->base.dynamics.speed, c->base.dynamics.sideShare);
}

/* @from 0x0b6d80 */
void RidgeCarUpdateBodyMatrix(CRidgeCar *c)
{
    RidgeCarCalcBodyMatrix(c);
}

/* @from 0x0b6d9c */
void RidgeCarUpdateCourseZones(CRidgeCar *c)
{
    RidgeCarCalcCourseZones(c);
}

/* @from 0x0b6db8 */
void RidgeCarUpdateHeading(CRidgeCar *c)
{
    RidgeCarCalcHeading(c);
}

/* @from 0x0b6dd4
   Places the wheels, by the car's own slot, unless the car is hidden. */
void RidgeCarPlaceWheelsUnlessType1(CRidgeCar *c)
{
    if (c->base.hidden != 1)
        CRidgeCar_Vt(c)->PlaceWheels(c);
}

/* @from 0x0b6e08 */
void RidgeCarUpdateAll(CRidgeCar *c)
{
    RidgeCarBookkeeping(c);
    RidgeCarCalcBodyMatrix(c);
    RidgeCarCalcCourseZones(c);
    RidgeCarCalcHeading(c);
}

/* ---- the ground and the course ---- */

/* @from 0x0b6e44
   Builds the turn by the ground's pitch and roll from its normal, notes which axles stand on the road and
   whether a driven one does, and splits the course position into its point, share and metres. */
void RidgeCarCalcBodyMatrix(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    const CarWheel *wheel = c->wheels.wheel;
    const CarPhys *course = &c->base.course;
    Angle pitch, roll;
    float len, share, metres;

    pitch = Wrapped(-Atan2Poly(ph->groundNormal.z, -ph->groundNormal.y));
    len = sqrtf(ph->groundNormal.y * ph->groundNormal.y + ph->groundNormal.z * ph->groundNormal.z);
    roll = Wrapped(Atan2Poly(ph->groundNormal.x, len));
    Mat34_SetIdentity(&ph->matBody);
    Mat34_RotatePlane(&ph->matBody, roll, 0, 1);
    Mat34_RotatePlane(&ph->matBody, pitch, 1, 2);

    ph->drivenDown = 0;
    ph->frontDown = (int16_t)(wheel[0].contact & wheel[1].contact);
    ph->rearDown = (int16_t)(wheel[2].contact & wheel[3].contact);
    if ((ph->spec->drive & CAR_DRIVE_REAR) && ph->rearDown != 0)
        ph->drivenDown = 1;
    if ((ph->spec->drive & CAR_DRIVE_FRONT) && ph->frontDown != 0)
        ph->drivenDown = 1;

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
}

/* @from 0x0b708c
   Finds the course point the car stands at and counts its distance from the start line, less a lap when it
   stands behind the line. The odometer starts again. */
void RidgeCarLocateOnCourse(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    int32_t distance = 0;
    int32_t segment = 0;
    Vec4 v = ph->pos;
    float side, along;
    int32_t at;

    FlipYZ(&v);
    Vec3ScaleSelf(&v, 1000.0f);
    CourseAreas_ProjectOnRoad(&g_courseAreas, ph->segment, &side, &along, v.x, v.z);
    at = CourseAreas_WrapIndex(&g_courseAreas, rr_f2i(along));
    ph->prevSegment = ph->segment = at;
    for (;;) {
        distance += 102;
        if (ph->segment == segment)
            break;
        segment++;
        segment = CourseAreas_WrapIndex(&g_courseAreas, segment);
    }
    if (c->base.course.lap < 0)
        distance -= g_courseLength * 102;
    ph->odometerDistance = ph->distance = distance;
    ph->odometer = 0;
    RidgeCarCalcBodyMatrix(c);
}

/* @from 0x0b71c0
   Takes the ground's normal, its pitch and roll against the car, the turn that undoes them, and the car's
   speeds in the ground's plane. */
void RidgeCarCalcOrientation(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    BodyRecord *g = g_bodyRecord;
    Vec4 t = { 0 };
    float len;

    ph->groundNormal = c->base.course.normal;
    FlipYZ(&ph->groundNormal);
    Vec3TransformM100(&t, &ph->body.rot, &ph->groundNormal);
    g->up = t;
    ph->groundTilt.a[0] = Wrapped(-Atan2Poly(g->up.z, -g->up.y)).a;
    len = sqrtf(g->up.y * g->up.y + g->up.z * g->up.z);
    g->yzLength = len;
    ph->groundTilt.a[2] = Wrapped(Atan2Poly(g->up.x, len)).a;
    Mat34_SetIdentity(&ph->matGround);
    Mat34_RotatePlane(&ph->matGround, Wrapped(-ph->groundTilt.a[0]), 1, 2);
    Mat34_RotatePlane(&ph->matGround, Wrapped(-ph->groundTilt.a[2]), 0, 1);
    Vec3TransformBankE100(&t, &ph->matGround, &ph->localVel);
    ph->groundVel = t;
    Vec3TransformBankE100(&t, &ph->matGround, &ph->angVel);
    ph->groundAngVel = t;
}

/* ---- the physics step ---- */

/* The jump: noticed at a jump point, it counts once all wheels have left the road, and is scored by the
   time in the air over 0.2 seconds when the car lands. */
static void StepJump(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;

    c->base.jumpEvent = 0;
    c->jumpScore = 0.0f;
    if (ph->wheelsDown != 4) {
        switch (ph->jumpState) {
        case 0:
            break;
        case 1:
            ph->jumpState = 2;
            ph->jumpTimer = 30;
            /* fall through */
        case 2:
            if (ph->wheelsDown == 0) {
                ph->jumpState = 3;
                c->base.jumpEvent = 1;
                c->base.jumpIndex = c->jumpPoint;
            }
            if (ph->jumpTimer > 0) {
                ph->jumpTimer--;
            } else {
                ph->jumpState = 0;
                ph->jumpTimer = 0;
            }
            break;
        case 3:
            c->airTime += FRAME_TIME;
            c->base.jumpEvent = 2;
            break;
        }
    } else if (ph->jumpState >= 2) {
        float air;

        ph->jumpState = 0;
        c->base.jumpEvent = 3;
        air = c->airTime - 0.2f;
        if (0.0f < air) {
            float score = air * 3.57f;

            if (1.0f < score)
                score = 1.0f;
            c->jumpScore = score;
        }
        c->airTime = 0.0f;
    }
}

/* @from 0x0b73b4
   The forces of the step. The velocity is turned by the slide in the ground's plane; then the tyres' force,
   the wheels' loads, the weight, the push from outside, the air's drag and the rolling drag are added up in
   the car's axes and move the velocity. The wheels' loads and the weight shifted by the car's acceleration
   make the torque, and that moves the turning speed.
   The two limits of the weight shift along the car are both taken from its sideways part, as in the
   original. */
void RidgeCarCalcMotion(CRidgeCar *c, int unused)
{
    CCarDyn *ph = &c->base.dynamics;
    CarWheels *w = &c->wheels;
    BodyRecord *g = g_bodyRecord;
    Vec4 t = { 0 };
    Vec4 r = { 0 };
    Vec4 sum;
    float speed, drop, push, side, share, limit;
    int32_t x, y, z;
    int i;

    (void)unused;
    Vec3TransformM100(&t, &ph->body.rot, &ph->vel);
    g->local = t;
    Vec3TransformBankE100(&t, &ph->matGround, &g->local);
    ph->groundVel = t;
    if (ph->slide != 0.0f) {
        Mat34_SetIdentity(&g->slideMat);
        Mat34_RotatePlane(&g->slideMat, Wrapped(-ph->slide), 2, 0);
        Vec3TransformBankE100(&t, &g->slideMat, &ph->groundVel);
        g->local = t;
        Vec3TransformM100(&t, &ph->matGround, &g->local);
        g->local = t;
        Vec3TransformBankE100(&t, &ph->body.rot, &g->local);
        ph->vel = t;
    }

    /* The force per unit of mass. */
    ph->force = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    g->step = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    Vec3ScaleInl(&t, &ph->tyreForce, c->invMass * 0.25f);
    g->step = t;
    Vec3ScaleInl(&t, &g->step, (float)ph->wheelsDown);
    ph->force = t;
    g->sum = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 4; i++)
        Vec3AddSelf(&g->sum, &w->wheel[i].loadContact);
    Vec3ScaleInl(&t, &g->sum, c->invMass);
    g->step = t;
    Vec3AddSelf(&ph->force, &g->step);
    g->step = ph->gravity;
    if (c->timeScale < 1.0f)
        Vec3ScaleSelf(&g->step, c->timeScaleInv);
    if (ph->wheelsDown == 4)
        g->step.x = 0.0f;
    Vec3AddSelf(&ph->force, &g->step);
    if (ph->wheelsDown != 0) {
        Vec3TransformM100(&t, &ph->matGround, &ph->extForce);
        g->step = t;
        Vec3ScaleSelf(&g->step, c->invMass);
        Vec3AddSelf(&ph->force, &g->step);
    }

    /* The air's drag, against the way the car goes. */
    ph->lift = 0.0f;
    speed = ph->speed * c->timeScaleInv;
    g->local = ph->localVel;
    if (0.0f < Vec3LengthInl(&g->local)) {
        Vec3NormalizeSelf(&g->local);
        g->drag = (1.225f - ph->lift) * 0.15f * speed * speed * 1.7f;
        Vec3ScaleInl(&t, &g->local, -(g->drag * c->invMass));
        g->step = t;
        Vec3AddSelf(&ph->force, &g->step);
    }

    /* The rolling drag. */
    if (ph->wheelsDown != 0) {
        float v = ph->speed;
        float forward;

        if (v < 0.0f)
            v = -v;
        g->dragSpeed = v * c->timeScaleInv;
        g->dragSpeed = g->dragSpeed < 1.0f ? g->dragSpeed : 1.0f;
        g->drag = g->dragSpeed * 0.196f;
        if (10.0f < ph->speed) {
            for (i = 0; i < 4; i++) {
                int32_t kind = w->wheel[i].surface;

                if (kind > 0 && w->wheel[i].contact != 0)
                    g->drag += s_surfaceDrag[kind - 1] * 9.8f * g->dragSpeed;
            }
        }
        forward = ph->localVel.z * c->timeScaleInv;
        if (0.0f < forward)
            g->drag = -g->drag;
        else if (forward < -5.0f)
            g->drag = g->drag * 50.0f;
        else
            g->drag = g->drag * ((2.0f - forward) * 10.0f);
        ph->force.z += g->drag;
    }
    Vec3TransformBankE100(&t, &ph->body.rot, &ph->force);
    ph->accel = t;

    StepJump(c);

    /* The velocity. A drop of the ground that grows pulls the car down with it. */
    ph->prevVel = ph->vel;
    ph->prevLocalVel = ph->localVel;
    Vec3ScaleInl(&t, &ph->accel, c->stepTime);
    g->step = t;
    Vec3AddSelf(&ph->vel, &g->step);
    Vec3ScaleInl(&t, &ph->accel, c->timeScale);
    c->frameAccel = t;
    drop = c->base.course.prevY - c->base.course.posY;
    push = drop - c->groundDrop;
    if (0.0f < push) {
        push *= c->stepRate * 0.001f;
        ph->vel.y += push * c->gripFactor;
    }
    c->groundDrop = drop;
    Vec3TransformM100(&t, &ph->body.rot, &ph->vel);
    ph->localVel = t;

    /* The torque of the wheels' loads. */
    ph->torque = v4_make(0.0f, 0.0f, 0.0f, 1.0f);
    t = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    sum = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        Vec3CrossInl(&r, &w->wheel[i].loadContact, &w->wheel[i].mount);
        t = r;
        Vec3AddSelf(&sum, &t);
    }
    ph->torque.x = sum.x;
    ph->torque.z = sum.z;

    /* The weight that the car's acceleration shifts. */
    Vec3SubInl(&r, &ph->pos, &ph->prevPos);
    g->local = r;
    Vec3ScaleSelf(&g->local, c->stepRate);
    Vec3SubInl(&r, &g->local, &ph->prevMoveRate);
    g->step = r;
    Vec3TransformM100(&r, &ph->body.rot, &g->step);
    ph->loadAccel = r;
    ph->prevMoveRate = g->local;
    Vec3ScaleInl(&r, &ph->loadAccel, ph->mass * c->stepRate);
    g->local = r;
    if (ph->wheelsDown != 4)
        g->local.x = 0.0f;
    side = g->local.x;
    g->sum = v4_make(side, 0.0f, g->local.z * 4.0f, 0.0f);
    if (0.0f <= side) {
        limit = ph->sideLimit * 4.0f;
        share = side < limit ? side : limit;
    } else {
        limit = -ph->sideLimit * 4.0f;
        share = limit < side ? side : limit;
    }
    g->sum.x = share * 0.25f;
    g->sum.z = g->sum.x < ph->gripLimit ? g->sum.x : ph->gripLimit;
    g->sum.z = -ph->gripLimit < g->sum.x ? g->sum.x : -ph->gripLimit;
    ph->torque.x -= g->sum.z * w->wheel[0].mount.y;
    ph->torque.z += g->sum.x * w->wheel[0].mount.y;
    Vec3ScaleSelf(&ph->torque, 1000.0f);
    x = rr_f2i(ph->torque.x);
    y = rr_f2i(ph->torque.y);
    z = rr_f2i(ph->torque.z);
    ph->torque = v4_make((float)x, (float)y, (float)z, 1.0f);
    Vec3ScaleSelf(&ph->torque, 0.001f);

    /* The turning speed. */
    if (ph->collided != 0)
        ph->angVel = v4_make(0.0f, 0.0f, 0.0f, 1.0f);
    ph->angAccel.x = ph->torque.x / ph->inertiaX + ph->ratioX * ph->angVel.y * ph->angVel.z;
    ph->angAccel.y = 0.0f;
    ph->angAccel.z = ph->torque.z / ph->inertiaZ + ph->ratioZ * ph->angVel.x * ph->angVel.y;
    Vec3ScaleInl(&r, &ph->angAccel, c->stepTime);
    g->up = r;
    Vec3ScaleInl(&r, &ph->angAccel, c->timeScale);
    c->frameAngAccel = r;
    Vec3AddSelf(&ph->angVel, &g->up);
    ph->extForce = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
}

/* @from 0x0b7ff4
   What the forces move: the car's angles by its turning speed and the driver's turn, and its position by
   its velocity, both in whole thousandths. In the air the nose stays within 45 degrees and the roll within
   27, and the turning dies away. A car that is held only moves up and down. Then the car's axes are built
   again, and the weight in them. */
void RidgeCarIntegrate(CRidgeCar *c)
{
    const float maxPitch = 0.7853981852531433f;
    const float maxRoll = 0.4712389409542084f;
    CCarDyn *ph = &c->base.dynamics;
    BodyRecord *g = g_bodyRecord;
    Vec4 v = { 0 };
    Vec4 q;
    Angle yaw, x, y, z;
    Mat34 m;

    g->up = v4_make(0.0f, 1.0f, 0.0f, 1.0f);
    ph->prevRot = ph->rot;
    Vec3ScaleInl(&v, &ph->angVel, c->stepTimeInv);
    g->turn = v;
    Vec3ScaleInl(&v, &ph->angVel, c->timeScaleInv);
    c->frameAngVel = v;
    yaw = Wrapped(ph->yawRate);
    yaw = Wrapped(yaw.a * c->timeScale);
    g->turn.y += yaw.a;
    x = Wrapped(g->turn.x);
    y = Wrapped(g->turn.y);
    z = Wrapped(g->turn.z);
    g->turn = v4_make(x.a, y.a, z.a, 1.0f);
    CutToThousandths(&g->turn);
    v = v4_make(ph->rot.a[0], ph->rot.a[1], ph->rot.a[2], 1.0f);
    q = g->turn;
    CarRotationTurn(v, &v, q);
    ph->rot = MakeEuler(Wrapped(v.x), Wrapped(v.y), Wrapped(v.z), 0);
    if (ph->wheelsDown == 0) {
        if (maxPitch < ph->rot.a[0])
            ph->rot.a[0] = Wrapped(maxPitch).a;
        if (ph->rot.a[0] < -maxPitch)
            ph->rot.a[0] = Wrapped(-maxPitch).a;
        if (maxRoll < ph->rot.a[2])
            ph->rot.a[2] = Wrapped(maxRoll).a;
        if (ph->rot.a[2] < -maxRoll)
            ph->rot.a[2] = Wrapped(-maxRoll).a;
        ph->angVel.x *= 0.98f;
        ph->angVel.z *= 0.95f;
        ph->yawRate *= 0.98f;
    }

    ph->prevPos = ph->pos;
    Vec3ScaleInl(&q, &ph->vel, c->stepTime);
    g->move = q;
    Vec3ScaleInl(&q, &ph->vel, c->timeScale);
    c->frameVel = q;
    CutToThousandths(&g->move);
    if (c->replayState == CAR_HELD) {
        ph->pos.y += g->move.y;
        ph->vel.x = 0.0f;
        ph->vel.z = 0.0f;
    } else {
        Vec3AddSelf(&ph->pos, &g->move);
    }
    ph->prevVelHeading = ph->velHeading;
    ph->velHeading = Atan2Poly(ph->vel.z, ph->vel.x);

    Mat43p_SetIdentity(&ph->body);
    Mat34_SetIdentity(&m);
    Mat34_RotatePlane(&m, Wrapped(-ph->rot.a[2]), 0, 1);
    Mat34_RotatePlane(&m, Wrapped(-ph->rot.a[0]), 1, 2);
    Mat34_RotatePlane(&m, Wrapped(-ph->rot.a[1]), 2, 0);
    ph->body.rot = m;
    ph->body.t = ph->pos;
    g->up = v4_make(0.0f, 1.0f, 0.0f, 1.0f);
    Vec3TransformM100(&q, &ph->body.rot, &g->up);
    g->move = q;
    ph->gravity = v4_make(g->move.x * 9.8f, g->move.y * 9.8f, g->move.z * 9.8f, 1.0f);
    ph->down = g->move;
}

/* @from 0x0b86ac
   The frame's work after the step, all in one: the wheels, the ground, the course point, the speeds, the
   steering and its limits. */
void RidgeCarBookkeeping(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    CarEngine *e = &c->engine;
    int32_t old, now;

    CarUpdateWheels(c);
    RidgeCarCalcOrientation(c);
    old = ph->segment;
    now = rr_f2i(c->base.course.courseT);
    ph->prevSegment = old;
    ph->segment = now;
    if (old != now)
        ph->distance += SegmentStep(old, now) * 102;
    ph->segmentMoved = ph->prevSegment != ph->segment;
    UpdateSpeeds(c);
    CarBlockApplySteering(&c->wheels, e->wheelAccel, e->axleSpeed, e->clutch, ph->slipAngle, ph->speed,
                          ph->travelAngle, ph->localVel.z);
    CarLimitsUpdate(&c->limits, ph->speed, ph->sideShare);
}

/* @from 0x0b8884
   Works out where the car heads: its body, and its way against the road's. Tells whether its way or its
   nose points against the course, and how far the ground is from it. */
void RidgeCarCalcHeading(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    Vec4 t = { 0 };
    float road, d;

    ph->bodyHeading = Atan2Poly(ph->groundVel.x, ph->groundVel.z);
    Vec3TransformBankE100(&t, &ph->matGround, &ph->vel);
    ph->turnAngle = Atan2Poly(t.z, t.x);
    road = CourseAreas_GetPointHeading(&g_courseAreas, rr_f2i(c->base.course.courseT));
    d = AngleDifference(Atan2Poly(-t.x, t.z), road);
    if (d < 0.0f)
        d = -d;
    ph->reversed = 1.5707963705f < d;
    d = AngleDifference(ph->rot.a[1], road);
    if (d < 0.0f)
        d = -d;
    ph->wrongWay = 1.5707963705f < d;
    ph->heightError = -c->base.course.posY * 0.001f - ph->pos.y;
}

/* @from 0x0b89e8
   The course's zones: a jump point sets how hard the ground pulls until the car is ten course points past
   it, a steer point scales the steering, and the head lights go on and off with a small random delay. */
void RidgeCarCalcCourseZones(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    const CarPhys *course = &c->base.course;
    int32_t now, before, delay;
    int hit = 0;
    int flip = 0;
    int i;

    if (ph->jumpState == 0) {
        c->gripFactor = 1.0f;
        if (ph->speed >= 27.78f && ph->reversed == 0) {
            now = rr_f2i(course->courseT);
            before = rr_f2i(course->prevCourse);
            for (i = 0; i < c->jumpPointCount; i++) {
                if (now < c->zoneStart[i])
                    break;
                if (before < c->zoneEnd[i]) {
                    c->jumpPoint = i;
                    ph->jumpState = 1;
                    ph->jumpSegment = ph->segment;
                    c->gripFactor = c->zoneValue[i];
                }
            }
        }
    }
    if (ph->jumpState == 1) {
        int32_t at = CourseAreas_WrapIndex(&g_courseAreas, ph->jumpSegment);
        float d = CourseAreas_GetRingDistance(&g_courseAreas, course->courseT, (float)at);

        if (d < 0.0f)
            d = -d;
        if (10.0f < d)
            ph->jumpState = 0;
    }

    c->steerScale = 1.5f;
    now = rr_f2i(course->courseT);
    before = rr_f2i(course->prevCourse);
    for (i = 0; i < c->steerPointCount; i++) {
        if (now < c->steerStart[i])
            break;
        if (before < c->steerEnd[i])
            c->steerScale = c->steerRatio[i];
    }

    if (c->headLightPointCount == 255) {
        c->base.lamp = 1;
        return;
    }
    for (i = 0; i < c->headLightPointCount; i++) {
        if (now < c->headLightStart[i])
            break;
        if (before < c->headLightEnd[i])
            hit = 1;
    }
    /* The delay counts down to switching off, up from below zero to switching on. */
    delay = c->lampDelay;
    if (delay == 0) {
        if (hit == 0) {
            if (c->base.lamp == 1) {
                delay = (int32_t)(Random1() % 10) + 1;
                c->lampDelay = delay;
            }
        } else if (c->base.lamp == 0) {
            delay = ~(int32_t)(Random1() % 10);
            c->lampDelay = delay;
        }
    }
    if (delay > 0) {
        if (hit == 1) {
            c->lampDelay = 0;
        } else {
            c->lampDelay = delay - 1;
            if (delay - 1 <= 0) {
                flip = 1;
                c->lampDelay = 0;
            }
        }
    } else if (delay < 0) {
        if (hit == 0) {
            c->lampDelay = 0;
        } else {
            c->lampDelay = delay + 1;
            if (delay + 1 >= 0) {
                c->lampDelay = 0;
                flip = 1;
            }
        }
    }
    if (flip == 1)
        c->base.lamp = 1 - c->base.lamp;
}

/* @from 0x0b8d1c
   Nothing. */
void RidgeCarNothing(CRidgeCar *c)
{
    (void)c;
}

/* ---- setting a car up ---- */

/* @from 0x0b8d24
   Empties the car for a race: which car it is, its place on the grid, and time running at the race's
   pace. */
void RidgeCarSetupRace(CRidgeCar *c, int type, int ownCar, DbRow name, int random, float dist, float side,
                       int last)
{
    const Quat upright = { 0.0f, 0.0f, 0.0f, 1.0f };
    const Vec4 origin = { 0.0f, 0.0f, 0.0f, 0.0f };
    int i;

    CCarBufferPSP_Reset(&c->base);
    CCarBufferPSP_Setup(&c->base, type, ownCar, name, random, upright, origin);
    c->base.carType = type;
    c->base.name = name;
    memset(&c->base.dynamics, 0, sizeof c->base.dynamics);
    c->base.dynamics.notPlayerCar = !(type & 1);
    RidgeCarClearState(&c->engine);
    CarBlockClearUnit(&c->limits);
    CarWheels_Reset(&c->wheels);
    memset(&c->dims, 0, sizeof c->dims);
    memset(&c->nitro, 0, sizeof c->nitro);
    c->startDist = CourseAreas_WrapDistance(&g_courseAreas, dist);
    c->startSide = side;
    c->startIndex = last;

    c->jumpPointCount = 0;
    c->jumpPoint = 0;
    for (i = 0; i < 4; i++) {
        c->zoneStart[i] = 0;
        c->zoneEnd[i] = 0;
        c->zoneValue[i] = 0.0f;
    }
    c->steerPointCount = 0;
    for (i = 0; i < 2; i++) {
        c->steerStart[i] = 0;
        c->steerEnd[i] = 0;
        c->steerRatio[i] = 0.0f;
    }
    c->steerScale = 1.0f;
    c->headLightPointCount = 0;
    for (i = 0; i < 2; i++) {
        c->headLightStart[i] = 0;
        c->headLightEnd[i] = 0;
    }
    c->lampDelay = 0;

    c->driftType = 0;
    c->grade = 0;
    c->nitroFreq = 0;
    c->nitroTrigger = 0;
    c->boostTime = 0.0f;
    c->boostFactor = 0.0f;
    c->paceOn = 0;
    c->corneringLossRatio = 0.0f;
    RidgeCarLoadDriftValues(c);

    c->bodyOffset = origin;
    c->keptGear = 0;
    c->frontHeight = 0.0f;
    c->rearHeight = 0.0f;
    for (i = 0; i < 4; i++)
        c->wheelHeight[i] = 0.0f;
    c->wheelSpin = 0.0f;
    c->keptRpm = 0.0f;
    Mat34_SetIdentity(&c->setAtRaceSetup2640);
    Mat34_SetIdentity(&c->setAtRaceSetup2670);
    c->invMass = 0.0f;
    c->steerRate = 0.0f;
    c->groundDrop = 0.0f;
    c->gripFactor = 0.0f;
    RidgeCarSetWord9904(c, 0);
    c->wrongWayFrames = 0;
    c->replayState = CAR_DRIVEN;
    c->lastReplayState = CAR_DRIVEN;

    c->timeScaleBase = 1.0f;
    c->speedFactor = 1.0f;
    c->timeScale = 1.0f;
    c->timeScaleInv = 1.0f;
    c->stepTime = FRAME_TIME;
    c->stepRate = 59.999996f;
    c->stepTimeInv = FRAME_TIME;
    c->rubberBandEase = 0.0f;
    c->frameVel = origin;
    c->frameAccel = origin;
    c->frameAngVel = origin;
    c->frameAngAccel = origin;
    c->wheelbase = 1.0f;
    c->frontRadius = 1.0f;
    c->rearRadius = 1.0f;
    c->frontTrack = 1.0f;
    c->rearTrack = 1.0f;

    c->boostLevel = 1.0f;
    c->nitroFactor = 1.0f;
    c->nitroState = 0;
    c->boostCharge = 0.0f;
    c->boostSlot = 0;
    c->boostHold = 0.0f;
    c->boostHoldStep = 0.0f;
    c->boostFallStep = 0.0f;
    c->boostFallScale = 0.0f;
    c->clearedAtRaceSetup2758 = 0;
    c->boostRiseStep = 0.0f;
    c->gripSpeedGain = 0.0f;
    c->boostFallGain = 0.0f;
    c->nitroSupply = NITRO_LIMITED;
    c->slipRatio = 0.0f;
    c->brakeHeat = 0.0f;
    c->clearedAtRaceSetup2774 = 0.0f;
    c->jumpScore = 0.0f;
    c->airTime = 0.0f;
    c->peakHitSpeed = 0.0f;
}

/* @from 0x0b9098
   Copies a matrix's three first columns and gives it the last one of a place in space. */
void Matrix44CopyRotation(Mat44 *dst, const Mat44 *src)
{
    int i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 3; j++)
            dst->m[i][j] = src->m[i][j];
    dst->m[1][3] = 0.0f;
    dst->m[2][3] = 0.0f;
    dst->m[3][3] = 1.0f;
    dst->m[0][3] = 0.0f;
}

/* Cell i of a list in the course table. */
static inline const char *CourseCell(const char *field, const char *course, int i)
{
    return CDataBase_Get(&g_courseDataBase, field, course, i, 0);
}

/* @from 0x0b90ec
   Reads the course's three lists of points: jumps, steering and head lights. */
void RidgeCarLoadPointLists(CRidgeCar *c, const char *course)
{
    DbRow r = DbFindRow(&g_courseDataBase, course, 0);
    int i;

    c->jumpPointCount = *(const uint8_t *)CourseCell("JumpPointNum", r.name, 0);
    for (i = 0; i < c->jumpPointCount; i++) {
        c->zoneStart[i] = DbShort(CourseCell("JumpStartRzp0", r.name, i * 3));
        c->zoneEnd[i] = DbShort(CourseCell("JumpEndRzp0", r.name, i * 3));
        c->zoneValue[i] = DbFloat(CourseCell("JumpRatio0", r.name, i * 3));
    }
    c->steerPointCount = *(const uint8_t *)CourseCell("SteerPointNum", r.name, 0);
    for (i = 0; i < c->steerPointCount; i++) {
        c->steerStart[i] = DbShort(CourseCell("SteerStartRzp0", r.name, i * 3));
        c->steerEnd[i] = DbShort(CourseCell("SteerEndRzp0", r.name, i * 3));
        c->steerRatio[i] = DbFloat(CourseCell("SteerRatio0", r.name, i * 3));
    }
    c->lampDelay = 0;
    c->headLightPointCount = *(const uint8_t *)CourseCell("HeadLightPointNum", r.name, 0);
    if (c->headLightPointCount == 255) {
        c->base.lamp = 1;
    } else {
        for (i = 0; i < c->headLightPointCount; i++) {
            c->headLightStart[i] = DbShort(CourseCell("HeadLightStartRzp0", r.name, i * 2));
            c->headLightEnd[i] = DbShort(CourseCell("HeadLightEndRzp0", r.name, i * 2));
        }
    }
}

/* @from 0x0b94b0
   Reads how the car drifts and uses its nitro from the car table. */
void RidgeCarLoadDriftValues(CRidgeCar *c)
{
    DbRow r = DbFindRow(&g_carDataBase, c->base.name.name, 0);

    c->driftType = *(const uint8_t *)CDataBase_Get(&g_carDataBase, "DriftType", r.name, 0, 0);
    c->grade = *(const uint8_t *)CDataBase_Get(&g_carDataBase, "Grade", r.name, 0, 0);
    c->nitroFreq = *(const uint8_t *)CDataBase_Get(&g_carDataBase, "NitroFreq", r.name, 0, 0);
    c->nitroTrigger = *(const uint8_t *)CDataBase_Get(&g_carDataBase, "NitroTrigger", r.name, 0, 0);
    c->corneringLossRatio = DbFloat(CDataBase_Get(&g_carDataBase, "CorneringLossRatio", r.name, 0, 0));
}

/* A point of the drawn car moved by the body's offset. */
static inline Vec4 AddBodyOffset(const CRidgeCar *c, const Vec4 *p)
{
    return v4_make(p->x + c->bodyOffset.x, p->y + c->bodyOffset.y, p->z + c->bodyOffset.z, 1.0f);
}

/* @from 0x0b9644
   Places the drawn car: the wheels' heights and angles, the car's matrix, and the wheels in the world,
   keeping where they were. */
void RidgeCarPlaceWheels(CRidgeCar *c)
{
    CCarBufferPSP *b = &c->base;
    const CarWheel *wheel = c->wheels.wheel;
    Mat43p mat;
    Mat34 rot;
    Vec4 v;
    Angle steer;
    int i;

    b->wheelPos[0].y = c->frontHeight + c->wheelHeight[0];
    b->wheelPos[1].y = c->frontHeight + c->wheelHeight[1];
    b->wheelPos[2].y = c->rearHeight + c->wheelHeight[2];
    b->wheelPos[3].y = c->rearHeight + c->wheelHeight[3];
    for (i = 0; i < 4; i++)
        b->wheelBasePos[i].y = b->wheelPos[i].y;
    steer = Wrapped(-wheel[0].rot.a[0]);
    b->wheelRot[0] = MakeEuler(steer, Wrapped(c->wheelSpin), Wrapped(0.0f), 0);
    steer = Wrapped(-wheel[1].rot.a[0]);
    b->wheelRot[1] = MakeEuler(steer, Wrapped(c->wheelSpin), Wrapped(0.0f), 0);
    b->wheelRot[2].a[0] = Wrapped(-wheel[2].rot.a[0]).a;
    b->wheelRot[3].a[0] = Wrapped(-wheel[3].rot.a[0]).a;
    b->wheelBaseRot[0].a[1] = Wrapped(c->wheelSpin).a;
    b->wheelBaseRot[1].a[1] = Wrapped(c->wheelSpin).a;

    Mat43p_FromScale(&mat, 1.0f);
    mat.t = AddBodyOffset(c, &b->pos);
    QuatToMat34(&rot, &b->rot);
    mat.rot = rot;
    b->bodyMat[0] = mat;
    Matrix44CopyRotation(&b->world[0], &mat);
    for (i = 0; i < 4; i++) {
        b->prevWheelPos[i] = b->wheelWorld[i];
        v = AddBodyOffset(c, &b->wheelPos[i]);
        v.y = v.y - (i < 2 ? c->frontHeight : c->rearHeight);
        b->wheelWorld[i] = v;
        Vec3SetTransformedPointMat43pWrap(v4_xyz(&v), &mat, v4_cxyz(&b->wheelWorld[i]));
        b->wheelWorld[i] = v;
    }
}

/* ---- hits ---- */

/* @from 0x0b99c8
   Whether the car hit another one. */
int RidgeCarGetHitFlag(CRidgeCar *c)
{
    return c->base.carHit;
}

/* Keeps a hit's speed when it is the hardest so far; the sign tells the side. */
static void KeepPeakHitSpeed(CRidgeCar *c, float speed)
{
    float kept = c->peakHitSpeed;
    float size = speed;

    if (kept < 0.0f)
        kept = -kept;
    if (speed < 0.0f)
        size = -speed;
    if (kept < size)
        c->peakHitSpeed = speed;
}

/* @from 0x0b99d0
   Moves the car by the push of the cars it hit, and gives it speed from it, though not to the player's car
   while its nitro burns. */
void RidgeCarMove(CRidgeCar *c)
{
    CCarBufferPSP *b = &c->base;
    CCarDyn *ph = &b->dynamics;
    Vec4 v = { 0 };
    float speed;

    Vec3AddSelf(&b->pos, &b->push);
    Vec3ScaleInl(&v, &b->push, 0.001f);
    FlipYZ(&v);
    Vec3AddSelf(&ph->pos, &v);
    if (b->carType != CAR_PLAYER || b->boostState == 0 || b->boostState == 3) {
        Vec3ScaleInl(&v, &b->pushSum, 0.06f);
        FlipYZ(&v);
        Vec3AddSelf(&ph->vel, &v);
    }
    Vec3ScaleInl(&v, &b->pushSum, 0.06f);
    speed = Vec3LengthInl(&v);
    if (b->hitTurn.a < 0.0f)
        speed = -speed;
    KeepPeakHitSpeed(c, speed);
}

/* @from 0x0b9b8c
   Places the car's corners in the world and tests its move against the walls. Returns the kind of hit; a
   hidden car is not tested. */
int RidgeCarBuildDirections(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    int i;

    if (c->base.hidden == 1)
        return 0;
    for (i = 0; i < 4; i++) {
        Vec3 o;

        Vec3SetTransformedPointMat43pWrap(&o, &ph->body, v4_cxyz(&ph->corner[i]));
        ph->cornerWorld[i] = v4_make(o.x, -o.y, -o.z, 1.0f);
        Vec3ScaleSelf(&ph->cornerWorld[i], 1000.0f);
    }
    CarBuildFrameBlock(&g_carEventList, c);
    return c->base.hitKind;
}

/* @from 0x0b9c78
   Keeps how hard the car hit a wall. */
void RidgeCarTrackPeakSpeed(CRidgeCar *c)
{
    Vec4 v = { 0 };
    float speed;

    Vec3ScaleInl(&v, &c->base.wallPush, 0.06f);
    speed = Vec3LengthInl(&v);
    if (c->base.wallHitAngle.a < 0.0f)
        speed = -speed;
    KeepPeakHitSpeed(c, speed);
}

/* ---- held and driven ---- */

/* @from 0x0b9d28
   Changes the car's state, or takes a command. Letting a held car go closes its clutch. */
void RidgeCarSetReplayState(CRidgeCar *c, int state, int request)
{
    if (!request) {
        if (c->replayState == CAR_HELD && state == CAR_DRIVEN)
            RidgeCarOpenDriveGate(c);
        c->lastReplayState = c->replayState;
        c->replayState = state;
        c->engine.mode = state;
        return;
    }
    c->lastReplayState = c->replayState;
    switch (state) {
    case 0:
        c->replayState = c->lastReplayState = CAR_HELD;
        break;
    case 2:
        if (c->replayState == CAR_HELD) {
            RidgeCarOpenDriveGate(c);
            c->replayState = CAR_DRIVEN;
        }
        break;
    case 4:
        c->replayState = CAR_STATE_1;
        break;
    }
    c->engine.mode = c->replayState;
}

/* @from 0x0b9e04 */
void RidgeCarSetWord9904(CRidgeCar *c, int v)
{
    c->setByCall26b0 = v;
}

/* @from 0x0b9e0c
   Closes the clutch: the engine drives the wheels. */
void RidgeCarOpenDriveGate(CRidgeCar *c)
{
    c->engine.clutch = 1.0f;
}

/* ---- what the game sees ---- */

static inline float AtMost100(float x)
{
    return x < 100.0f ? x : 100.0f;
}

/* A wheel's height in the drawn car's axes. */
static inline float WheelHeight(const CarWheel *w)
{
    return -(w->susp.mount.y + w->susp.travel) * 1000.0f;
}

/* @from 0x0b9e1c
   Takes the step's results to the fields the rest of the game reads: the wheels, gear, engine speed,
   pedals, the nitro and its three bottles, the sign for driving the wrong way (after five seconds), and the
   place and the motion in the course's axes. */
void RidgeCarPublishState(CRidgeCar *c)
{
    CCarBufferPSP *b = &c->base;
    CCarDyn *ph = &b->dynamics;
    const CarWheels *w = &c->wheels;
    const CarEngine *e = &c->engine;
    Vec4 t = { 0 };
    float hold, charge, rest;
    Euler r;
    int slot, i;

    c->wheelSpin = w->steer;
    b->gear = b->meterGear = c->keptGear = e->gear + 1;
    b->rpm = b->meterRpm = c->keptRpm = e->tach;
    b->boostPressure = e->boostPressure;
    b->gas = (float)c->input.gas / 7.0f;
    b->brake = (float)c->input.brake / 7.0f;
    b->boostShare = (c->boostLevel - 1.0f) * c->boostFallGain;
    b->boostShare = b->boostShare < 1.0f ? b->boostShare : 1.0f;
    b->shiftState = e->backfire;
    b->wheelTurn = ph->localVel.z * c->stepTime / c->rearRadius;
    for (i = 0; i < 4; i++) {
        b->wheelSlip[i] = c->slipRatio;
        b->slip[i] = c->slipRatio;
    }
    for (i = 0; i < 4; i++) {
        if (w->wheel[i].contact == 0)
            b->wheelTravel[i] = 0.0f;
        else
            b->wheelTravel[i] = 1.0f - w->wheel[i].susp.travel / w->wheel[i].susp.maxTravel;
    }

    /* The bottle in use, or being filled, then the two after it. */
    hold = c->boostHold;
    charge = c->boostCharge;
    slot = c->boostSlot;
    if (hold != 0.0f) {
        b->boostGauge[slot] = AtMost100(hold);
    } else {
        b->boostGauge[slot] = AtMost100(charge);
        charge = 0.0f < charge - 100.0f ? charge - 100.0f : 0.0f;
    }
    slot = (slot + 1) % 3;
    b->boostGauge[slot] = AtMost100(charge);
    slot = (slot + 1) % 3;
    rest = 0.0f < charge - 100.0f ? charge - 100.0f : 0.0f;
    b->boostGauge[slot] = AtMost100(rest);

    if (c->replayState != CAR_HELD) {
        b->rearBottomed = 0.0f;
        if (w->wheel[2].susp.travel <= 0.0f && w->wheel[2].contact != 0)
            b->rearBottomed = 0.5f;
        if (w->wheel[3].susp.travel <= 0.0f && w->wheel[3].contact != 0)
            b->rearBottomed += 0.5f;
        b->boostState = c->nitroState;
        if (ph->wrongWay == 1) {
            c->wrongWayFrames++;
            if (ph->drive.sliding == CARDRIVE_GRIP && c->wrongWayFrames > 300)
                b->wrongWay = 1;
        } else {
            b->wrongWay = 0;
            c->wrongWayFrames = 0;
        }
    }

    Vec3SubInl(&t, &ph->pos, &ph->bodyOffset);
    b->pos = t;
    FlipYZ(&b->pos);
    Vec3ScaleSelf(&b->pos, 1000.0f);
    r = MakeEuler(Wrapped(-ph->rot.a[0]), (Angle){ ph->rot.a[1] }, (Angle){ ph->rot.a[2] }, 4);
    EulerToQuatDup(&b->rot, &r);
    b->vel = c->frameVel;
    FlipYZ(&b->vel);
    Vec3ScaleSelf(&b->vel, 16.666669845581055f);
    b->accel = c->frameAccel;
    FlipYZ(&b->accel);
    Vec3ScaleSelf(&b->accel, 0.2777833640575409f);
    b->angAccel = c->frameAngAccel;
    FlipYZ(&b->angAccel);
    b->angVel = c->frameAngVel;
    FlipYZ(&b->angVel);
    b->speed = ph->speed * 16.666669845581055f;
    c->wheelHeight[1] = WheelHeight(&w->wheel[0]);
    c->wheelHeight[0] = WheelHeight(&w->wheel[1]);
    c->wheelHeight[3] = WheelHeight(&w->wheel[2]);
    c->wheelHeight[2] = WheelHeight(&w->wheel[3]);
    b->groundClearance = b->pos.y - b->course.posY;
    b->groundClearance = 0.0f < b->groundClearance ? b->groundClearance : 0.0f;
}

/* The mount of the suspension of a wheel, from the drawn wheel's place: metres, in the car's axes. */
static Vec4 SuspensionMount(const Vec4 *wheel, float lift)
{
    Vec4 v = v4_make(wheel->x, -(wheel->y + lift * 1000.0f + 100.0f), -wheel->z, 1.0f);

    Vec3ScaleSelf(&v, 0.001f);
    return v;
}

/* @from 0x0ba4a4
   Builds the car from its model and its parameters and puts it on the grid: the wheels, the place and
   heading of its grid slot, the suspension whose springs carry it at rest, the inertia of a box of its size,
   its angles on the ground, and the nitro's rates. */
void RidgeCarPlaceAtStart(CRidgeCar *c)
{
    CCarBufferPSP *b = &c->base;
    CCarDyn *ph = &b->dynamics;
    CarWheels *w = &c->wheels;
    const CModelHeader *d;
    const CarDims *s;
    CarWheel *wheel;
    float xs[4], ys[4], zs[4];
    float front, rear, zf, zr, dist, heading;
    float frontArm, rearArm, share, length, width, height, len;
    float x, y, z;
    Vec4 v = { 0 };
    Angle tiltX, tiltZ;
    Euler r;
    int i;

    CCarBufferPSP_SetupHitState(b);
    d = b->mdl;
    c->wheelbase = d->wheelbase;
    c->frontTrack = d->frontTrack;
    c->rearTrack = d->rearTrack;
    c->frontRadius = d->frontRadius * 0.001f;
    c->rearRadius = d->rearRadius * 0.001f;
    s = &c->spec->param.dims;
    c->dims.frontRide = s->frontRide;
    c->dims.rearRide = s->rearRide;
    c->dims.frontTrackExtra = s->frontTrackExtra;
    c->dims.rearTrackExtra = s->rearTrackExtra;
    c->dims.frontShare = s->frontShare;
    c->dims.length = s->length;
    c->dims.width = s->width;
    c->dims.height = s->height;
    c->dims.centreHeight = s->centreHeight;
    c->dims.frontValueA = s->frontValueA;
    c->dims.frontValueB = s->frontValueB;
    c->dims.chaseEyeRaise = s->chaseEyeRaise;
    c->dims.chaseEyeBack = s->chaseEyeBack;
    c->dims.frontRadiusExtra = s->frontRadiusExtra * 0.001f;
    c->dims.rearRadiusExtra = s->rearRadiusExtra * 0.001f;
    c->dims.frontLift = s->frontLift * 0.001f;
    c->dims.frontTravel = -s->frontTravel * 0.001f;
    c->dims.rearLift = s->rearLift * 0.001f;
    c->dims.rearTravel = -s->rearTravel * 0.001f;
    if (ph->spec->drive & CAR_DRIVE_REAR)
        c->engine.driveRadius = c->rearRadius;
    else
        c->engine.driveRadius = c->frontRadius;

    /* The wheels in the drawn car's axes. */
    c->frontHeight = c->frontRadius * 1000.0f + c->dims.frontRide;
    c->rearHeight = c->rearRadius * 1000.0f + c->dims.rearRide;
    front = c->frontTrack + c->dims.frontTrackExtra;
    rear = c->rearTrack + c->dims.rearTrackExtra;
    xs[0] = front * 0.5f;
    xs[1] = -front * 0.5f;
    xs[2] = rear * 0.5f;
    xs[3] = -rear * 0.5f;
    ys[0] = c->frontHeight;
    ys[1] = c->frontHeight;
    ys[2] = c->rearHeight;
    ys[3] = c->rearHeight;
    zf = -c->wheelbase * c->dims.frontShare * 0.01f;
    zs[0] = zf;
    zs[1] = zf;
    zr = c->wheelbase + zf;
    zs[2] = zr;
    zs[3] = zr;
    for (i = 0; i < 4; i++) {
        Angle zero = Wrapped(0.0f);

        b->wheelBasePos[i] = v4_make(xs[i], ys[i], zs[i], 1.0f);
        b->wheelPos[i] = v4_make(xs[i], ys[i], zs[i], 1.0f);
        b->wheelRot[i] = MakeEuler(zero, zero, zero, 0);
        b->wheelBaseRot[i] = MakeEuler(zero, zero, zero, 0);
    }

    /* The place on the course. */
    dist = CourseAreas_WrapDistance(&g_courseAreas, c->startDist);
    heading = CourseAreas_GetPointHeading(&g_courseAreas, rr_f2i(dist));
    CourseAreas_GetRoadPosition(&g_courseAreas, &x, &y, &z, c->startSide, dist);
    b->pos = v4_make(x, y, z, 1.0f);
    CarPhysPlaceWheels(&b->course, b->pos, xs, zs, c->startIndex, heading, dist);
    CarPhysicsStep(&b->course);
    c->bodyOffset = v4_make(0.0f, 0.0f, -(zs[2] - c->wheelbase * 0.5f), 1.0f);
    ph->bodyOffset = v4_make(0.0f, -(c->dims.height * c->dims.centreHeight * 0.001f), -0.0f, 1.0f);

    /* The wheels on their suspension, in metres; the pairs are the other way round here. */
    w->wheel[0].susp.mount = SuspensionMount(&b->wheelPos[1], c->dims.frontLift);
    w->wheel[1].susp.mount = SuspensionMount(&b->wheelPos[0], c->dims.frontLift);
    w->wheel[2].susp.mount = SuspensionMount(&b->wheelPos[3], c->dims.rearLift);
    w->wheel[3].susp.mount = SuspensionMount(&b->wheelPos[2], c->dims.rearLift);
    for (i = 0; i < 4; i++) {
        const Vec2 *corner = &b->hit->car.v[i];
        Suspension *susp;

        wheel = &w->wheel[i];
        susp = &wheel->susp;
        susp->mount.y -= ph->bodyOffset.y;
        if (i < 2) {
            susp->travel = susp->maxTravel = c->dims.frontTravel;
            susp->maxTravel += c->dims.frontLift;
            wheel->radius = c->frontRadius + c->dims.frontRadiusExtra;
        } else {
            susp->travel = susp->maxTravel = c->dims.rearTravel;
            susp->maxTravel += c->dims.rearLift;
            wheel->radius = c->rearRadius + c->dims.rearRadiusExtra;
        }
        wheel->mount = v4_make(susp->mount.x, -ph->bodyOffset.y, susp->mount.z, 1.0f);
        if (rr_absf(wheel->mount.x) < 0.1f) {
            if (wheel->mount.x < 0.0f)
                wheel->mount.x = -1.0f;
            else
                wheel->mount.x = 1.0f;
        }
        ph->corner[i] = v4_make(corner->x * 0.001f, susp->mount.y, corner->y * 0.001f, 1.0f);
        Vec3SubSelf(&ph->corner[i], &ph->bodyOffset);
        wheel->pos = v4_make(susp->mount.x, susp->mount.y + susp->travel, susp->mount.z, 1.0f);
    }

    /* The springs that carry the car at rest, and the inertia. */
    frontArm = -w->wheel[0].susp.mount.z;
    rearArm = w->wheel[2].susp.mount.z;
    w->wheel[0].susp.springRate = ph->mass * rearArm / (frontArm + rearArm) * 9.8f * 0.5f;
    w->wheel[2].susp.springRate = ph->mass * frontArm / (frontArm + rearArm) * 9.8f * 0.5f;
    w->wheel[0].susp.springRate /= c->dims.frontTravel;
    w->wheel[2].susp.springRate /= c->dims.rearTravel;
    w->wheel[1].susp.springRate = w->wheel[0].susp.springRate;
    w->wheel[3].susp.springRate = w->wheel[2].susp.springRate;
    for (i = 0; i < 4; i++)
        w->wheel[i].susp.speed = 0.0f;
    share = ph->mass / 12.0f;
    length = c->dims.length * 0.001f;
    width = c->dims.width * 0.001f;
    height = c->dims.height * 0.001f;
    length *= length;
    width *= width;
    height *= height;
    ph->inertiaX = (length + height) * share;
    ph->inertiaY = (length + width) * share;
    ph->inertiaZ = (width + height) * share;
    ph->ratioX = (ph->inertiaY - ph->inertiaZ) / ph->inertiaX;
    ph->ratioY = (ph->inertiaZ - ph->inertiaX) / ph->inertiaY;
    ph->ratioZ = (ph->inertiaX - ph->inertiaY) / ph->inertiaZ;

    /* The car's angles on the ground, and the drawn car's place. */
    ph->rot = MakeEuler(Wrapped(0.0f), Wrapped(0.0f), Wrapped(0.0f), 4);
    RidgeCarSyncPhysicsRecord(c);
    ph->groundNormal = b->course.normal;
    FlipYZ(&ph->groundNormal);
    tiltX = Wrapped(-Atan2Poly(ph->groundNormal.z, -ph->groundNormal.y));
    len = sqrtf(ph->groundNormal.y * ph->groundNormal.y + ph->groundNormal.z * ph->groundNormal.z);
    tiltZ = Wrapped(Atan2Poly(ph->groundNormal.x, len));
    ph->rot.a[0] = Wrapped(-tiltX.a).a;
    ph->rot.a[2] = Wrapped(-tiltZ.a).a;
    Vec3SubInl(&v, &ph->pos, &ph->bodyOffset);
    b->pos = v;
    FlipYZ(&b->pos);
    Vec3ScaleSelf(&b->pos, 1000.0f);
    r = MakeEuler(Wrapped(-ph->rot.a[0]), (Angle){ ph->rot.a[1] }, (Angle){ ph->rot.a[2] }, 4);
    EulerToQuatDup(&b->rot, &r);
    CRidgeCar_Vt(c)->PlaceWheels(c);
    CRidgeCar_Vt(c)->LocateOnCourse(c);
    gfx_object_cut(&b->model);

    /* The nitro. */
    c->groundDrop = 0.0f;
    w->drive = ph->spec->drive;
    w->driveState = 0;
    c->nitro.riseFrames = 50;
    c->nitro.holdFrames = 300;
    ph->yawRate = 0.0f;
    ph->slideLimit = 16.0f;
    c->nitro.startLevel = 1.0499999523162842f;
    c->nitro.peakLevel = 1.2f;
    c->nitro.chargeRate = 0.1f;
    c->nitro.highSpeed = 55.555599212646484f;
    c->nitro.lowSpeed = 33.33335876464844f;
    c->nitro.gripFloor = 0.2f;
    c->nitro.startCharge = 0.0f;
    if (c->spec->kind == 2) {
        const NitroTune *tune = &c->spec->param.nitro;

        c->nitro.startLevel = tune->startLevel;
        c->nitro.riseFrames = tune->riseFrames;
        c->nitro.peakLevel = tune->peakLevel;
        c->nitro.holdFrames = tune->holdFrames;
        c->nitro.startCharge = tune->startCharge;
        c->nitro.chargeRate = tune->chargeRate;
        c->nitro.highSpeed = tune->highSpeed * 0.2777779996395111f;
        c->nitro.lowSpeed = tune->lowSpeed * 0.2777779996395111f;
        c->nitro.gripFloor = tune->gripFloor;
    }
    c->boostCharge = c->nitro.startCharge;
    c->boostRiseStep = (c->nitro.peakLevel - c->nitro.startLevel) / (float)c->nitro.riseFrames;
    c->boostHoldStep = 100.0f / (float)c->nitro.holdFrames;
    c->gripSpeedGain = 1.0f / (c->nitro.highSpeed - c->nitro.lowSpeed);
    c->boostFallGain = 1.0f / (c->nitro.peakLevel - 1.0f);
    Mat34_SetIdentity(&ph->matA);
    Mat34_SetIdentity(&ph->matBody);
    Mat34_SetIdentity(&ph->matGround);
    Mat34_SetIdentity(&ph->matB);
    Mat34_SetIdentity(&ph->matC);
    Mat43p_SetIdentity(&ph->body);
}

/* @from 0x0bb154
   Gives the moving body the drawn car's place, raised to its centre, and the course's heading. */
void RidgeCarSyncPhysicsRecord(CRidgeCar *c)
{
    CCarDyn *ph = &c->base.dynamics;
    Vec4 v = c->base.pos;

    FlipYZ(&v);
    Vec3ScaleSelf(&v, 0.001f);
    ph->pos = v;
    ph->pos.y = ph->pos.y + ph->bodyOffset.y;
    ph->segment = rr_f2i(c->base.course.courseT);
    ph->rot.a[1] = Wrapped(c->base.course.heading).a;
}

/* @from 0x0bb220
   Takes a car's parameters: its mass and what follows from it, the dampers, the engine and the steering,
   whose speed is turned from km/h into m/s the first time. */
void RidgeCarApplySpec(CRidgeCar *c, CarParam *param)
{
    CCarDyn *ph = &c->base.dynamics;
    CarSteerTuning *steer = &param->steer;
    float weight;
    int i;

    ph->mass = param->mass;
    ph->spec = param;
    c->invMass = 1.0f / param->mass;
    for (i = 0; i < 4; i++) {
        Suspension *s = &c->wheels.wheel[i].susp;
        float travel = s->maxTravel;

        s->travel = travel;
        s->prevTravel = travel;
        s->maxTravel = travel + param->extraTravel;
        s->bumpRate = param->bump * 9.8f / 0.3f;
        s->reboundRate = param->rebound * 9.8f / 0.3f;
        s->invMass = 10.0f;
    }
    weight = ph->mass * 9.8f;
    ph->sideLimit = weight;
    ph->gripLimit = weight;
    CarSpeedCurveSetTable(&c->engine, &param->engine);
    c->limits.tuning = steer;
    if (steer->unitsConverted == 0) {
        steer->unitsConverted = 1;
        steer->speedLimit = steer->speedLimit * 0.2777779996f;
    }
    ph->random = 0;
    c->steerRate = 1.0f / c->limits.tuning->responseTime;
}

/* @from 0x0bb350
   Empties an engine, all but its specification. */
void RidgeCarClearState(CarEngine *e)
{
    EngineSpec *spec = e->spec;

    memset(e, 0, sizeof *e);
    e->spec = spec;
    e->scale = 1.0f;
}

/* @from 0x0bb40c
   Gives the engine its specification: the turbo's span is the torque curve's highest value, and its top
   pressure the same, at most 2. */
float CarSpeedCurveSetTable(CarEngine *e, EngineSpec *spec)
{
    float most;
    int i;

    e->boostTorqueSpan = 0.0f;
    e->spec = spec;
    for (i = 0; i < 20; i++) {
        float x = spec->torque[i];
        float m = e->boostTorqueSpan;

        e->boostTorqueSpan = x < m ? m : x;
    }
    most = e->boostTorqueSpan;
    e->boostPressureMax = most < 2.0f ? most : 2.0f;
    return e->boostPressureMax;
}
