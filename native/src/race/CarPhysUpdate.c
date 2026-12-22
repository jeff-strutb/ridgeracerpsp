/* CarPhysUpdate.c: the four wheels of a car against the road, once a frame, and the push that keeps the
 * body out of the ground. */
#include "race/CarPhysUpdate.h"

#include "race/CarMatrix.h"
#include "race/SlotResetChain.h"

#define FRAME_TIME 0.016666668f

static inline Angle Wrapped(float x)
{
    Angle a = { x };
    WrapAngleSplitTurn(&a);
    return a;
}

static inline float Min(float a, float b)
{
    return a < b ? a : b;
}

static inline float Max(float a, float b)
{
    return b < a ? a : b;
}

static inline Vec4 Vec4Of(float x, float y, float z, float w)
{
    Vec4 r = { x, y, z, w };
    return r;
}

/* v * m: from the car to the world. */
static Vec4 ToWorld(const Mat34 *m, Vec4 v)
{
    Vec4 r = v;
    Vec3TransformBankE100(&r, m, &v);
    return r;
}

/* Each row of m dot v: from the world to the car. */
static Vec4 ToCar(const Mat34 *m, Vec4 v)
{
    Vec4 r = v;
    Vec3TransformM100(&r, m, &v);
    return r;
}

/* Between the car's axes and the course's: y and z change sign. */
static inline Vec4 Flipped(Vec4 v)
{
    return Vec4Of(v.x, -v.y, -v.z, 1.0f);
}

static inline Vec4 From(const Vec4 *a, const Vec4 *b)
{
    return Vec4Of(b->x - a->x, b->y - a->y, b->z - a->z, 1.0f);
}

static inline void AddTo(Vec4 *d, Vec4 v)
{
    d->x += v.x;
    d->y += v.y;
    d->z += v.z;
}

/* @from 0x0bd400
   Reads the road under one wheel: the height of its mount over the road, the kind of ground and the
   normal, then the road's pitch and roll against the car and the rotation by them. */
void CarWheelReadRoad(CRidgeCar *car, int i)
{
    CCarDyn *dyn = &car->base.dynamics;
    const CarPhys *course = &car->base.course;
    CarWheel *w = &car->wheels.wheel[i];
    Suspension *s = &w->susp;
    BodyRecord *g = g_bodyRecord;
    WheelWork *k = &g->work;
    const Vec4 *road = &course->wheelNormal[i];
    Vec4 v = { 0.0f, 0.0f, 0.0f, 1.0f };

    Vec3SetTransformedPointMat43pWrap(v4_xyz(&v), &dyn->body, v4_cxyz(&s->mount));
    k->point = v;
    k->point.y += w->radius;
    s->clearance = -course->height[g_wheelRoadRow[i]] * 0.001f - k->point.y;
    k->surface = course->wheelSurface[i];
    k->normal = Vec4Of(road->x, -road->y, -road->z, 1.0f);
    w->surface = k->surface;
    w->normal = k->normal;
    g->normal = ToCar(&dyn->body.rot, k->normal);
    g->yzLength = sqrtf(g->normal.y * g->normal.y + g->normal.z * g->normal.z);
    w->tilt.a[0] = Wrapped(-Atan2Poly(g->normal.z, -g->normal.y)).a;
    w->tilt.a[2] = Wrapped(Atan2Poly(g->normal.x, g->yzLength)).a;
    Mat34_SetIdentity(&g->attitude);
    Mat34_RotatePlane(&g->attitude, Wrapped(-w->tilt.a[0]), 1, 2);
    Mat34_RotatePlane(&g->attitude, Wrapped(-w->tilt.a[2]), 0, 1);
    w->frame = g->attitude;
}

/* @from 0x0bd6b0
   Moves one wheel's suspension a frame: the last frame's force moves the travel, which stays between zero
   and its limit and never lets the wheel through the road; a wheel held by the road is on it. A travel
   below zero is kept as the wheel's sink. The travel's rate and the wheel's place in the car follow. */
void CarWheelMoveSuspension(CRidgeCar *car, int i)
{
    CCarDyn *dyn = &car->base.dynamics;
    CarWheel *w = &car->wheels.wheel[i];
    Suspension *s = &w->susp;
    float clearance, rate;

    s->prevTravel = s->travel;
    s->accel = -(s->spring * s->invMass);
    s->speed += s->accel * car->stepTimeInv;
    s->travel += s->speed * car->stepTimeInv;
    s->travel = Min(s->travel, s->maxTravel);
    s->travel = Max(s->travel, 0.0f);
    clearance = s->clearance;
    if (clearance < s->travel) {
        s->travel = clearance;
        w->contact = 1;
        dyn->wheelsDown++;
    } else {
        w->contact = 0;
    }
    s->sinkStep = 0.0f;
    s->sink = 0.0f;
    s->travel = Min(s->travel, s->maxTravel);
    if (s->travel < 0.0f) {
        s->sink = s->sinkStep = s->travel;
        s->travel = 0.0f;
        if (w->contact != 0)
            dyn->sunkCount++;
    }
    s->gap = clearance + (s->prevTravel - s->travel);
    if (0.0f <= s->mountStep)
        s->prevTravel = Max(s->prevTravel, s->travel);
    rate = (s->travel - s->prevTravel) / FRAME_TIME;
    s->travelRateStep = rate - s->travelRate;
    s->travelRate = rate;
    w->pos.x = s->mount.x;
    w->pos.y = s->mount.y + s->travel;
    w->pos.z = s->mount.z;
}

/* @from 0x0bd880
   A frame of the four wheels: the road under each, the suspension with the body's own movement at the
   mount, and the push for the wheels that sank. The plane through the four points on the road then gives
   the road's normal, turned by the car's pitch and roll, and its two angles. */
void CarUpdateWheels(CRidgeCar *car)
{
    CCarDyn *dyn = &car->base.dynamics;
    CarWheels *wheels = &car->wheels;
    BodyRecord *g = g_bodyRecord;
    WheelWork *k = &g->work;
    Vec4 n = { 0.0f, 0.0f, 0.0f, 1.0f };

    dyn->sunkCount = 0;
    dyn->wheelsDown = 0;
    for (int i = 0; i < 4; i++)
        CarWheelReadRoad(car, i);
    for (int i = 0; i < 4; i++) {
        Suspension *s = &wheels->wheel[i].susp;
        g->mountSpeed = dyn->localVel.y + dyn->angVel.x * s->mount.z - s->mount.x * dyn->angVel.z;
        s->mountStep = g->mountSpeed * car->stepTimeInv;
        CarWheelMoveSuspension(car, i);
    }
    CarLiftSunkWheels(car);

    for (int i = 0; i < 4; i++) {
        k->corner[i] = wheels->wheel[i].susp.mount;
        k->corner[i].y = -wheels->wheel[i].susp.clearance;
    }
    k->across03 = From(&k->corner[0], &k->corner[3]);
    k->across12 = From(&k->corner[1], &k->corner[2]);
    Vec3CrossInl(&n, &k->across12, &k->across03);
    k->normal = n;
    Vec3NormalizeSelf(&k->normal);
    Mat34_SetIdentity(&g->attitude);
    Mat34_RotatePlane(&g->attitude, (Angle){ dyn->rot.a[2] }, 0, 1);
    Mat34_RotatePlane(&g->attitude, (Angle){ dyn->rot.a[0] }, 1, 2);
    dyn->roadNormal = ToWorld(&g->attitude, k->normal);
    Vec3NormalizeSelf(&dyn->roadNormal);
    dyn->roadTilt.a[1] = Wrapped(0.0f).a;
    dyn->roadTilt.order = 0;
    dyn->roadTilt.a[0] = Wrapped(-Atan2Poly(dyn->roadNormal.z, -dyn->roadNormal.y)).a;
    g->normalYZ = sqrtf(dyn->roadNormal.y * dyn->roadNormal.y + dyn->roadNormal.z * dyn->roadNormal.z);
    dyn->roadTilt.a[2] = Wrapped(Atan2Poly(dyn->roadNormal.x, g->normalYZ)).a;
}

/* @from 0x0bdbdc
   Works out each wheel's suspension force from its travel: the spring's pull towards the full travel, and
   the damper's, which has one rate while the travel grows and another while it shrinks. A wheel on the
   road passes the force to its load. (The original also raised the travel's rate to the power 0.7, and
   used the result nowhere.) */
void CarWheelsSetSpringForce(CRidgeCar *car)
{
    for (int i = 0; i < 4; i++) {
        CarWheel *w = &car->wheels.wheel[i];
        Suspension *s = &w->susp;

        s->spring = -(s->springRate * (s->maxTravel - s->travel));
        if (0.0f < s->travelRate)
            s->damping = s->bumpRate * s->travelRate;
        else
            s->damping = s->reboundRate * s->travelRate;
        s->force = s->spring + s->damping;
        if (w->contact != 0)
            w->loadContact.y = s->force;
    }
}

/* A frame's turn about a point: adds what it does to the turning speed. */
static void PushAt(CRidgeCar *car, Vec4 at, Vec4 *turn, float depth)
{
    Vec4 *angVel = &car->base.dynamics.angVel;
    Vec4 spin = Vec4Of(angVel->x, angVel->y, angVel->z, 1.0f);

    CarPushWheelOut(car, at, turn, &spin, depth);
    angVel->x += spin.x;
    angVel->z += spin.z;
}

/* @from 0x0bdcb0
   Lifts the car when wheels sank past the end of their travel. The sunk wheels are sorted, the deepest
   first. The depth that three of them share, or two on one diagonal, is a plain lift; the rest is taken
   out by turning the car, first about the line through the two deepest and then about the deepest one,
   four fifths of it as a turn and one fifth as a lift. The turns change the body's angles and turning
   speed. After two turns, or a turn and a lift, the body's place moves too, and after a lift its upward
   speed is limited. Then the body's matrix and the straight down vector in its axes are made again. */
void CarLiftSunkWheels(CRidgeCar *car)
{
    const float share = 0.8f;
    CCarDyn *dyn = &car->base.dynamics;
    CarWheels *wheels = &car->wheels;
    BodyRecord *g = g_bodyRecord;
    float wheelBase = wheels->wheel[0].susp.mount.z - wheels->wheel[2].susp.mount.z;
    float depth[4];
    int index[4];
    Vec4 lift = { 0.0f, 0.0f, 0.0f, 0.0f };
    Vec4 turn = { 0.0f, 0.0f, 0.0f, 0.0f };
    int turns = 0, count = 0;
    bool lifted = false;
    float most;
    Mat34 m;

    for (int i = 0; i < 4; i++) {
        if (wheels->wheel[i].susp.sink < 0.0f) {
            depth[count] = wheels->wheel[i].susp.sink;
            index[count] = i;
            count++;
        }
    }
    if (count == 0)
        return;
    for (int i = count; i >= 2; i--) {
        for (int j = 1; j < i; j++) {
            if (depth[j - 1] > depth[j]) {
                float d = depth[j];
                int x = index[j];
                depth[j] = depth[j - 1];
                depth[j - 1] = d;
                index[j] = index[j - 1];
                index[j - 1] = x;
            }
        }
    }

    if (count >= 3) {
        turns = 1;
        lifted = true;
        lift.y = depth[2];
        depth[1] -= depth[2];
        depth[0] -= depth[2];
    }
    if (count >= 2) {
        if (index[0] + index[1] == 3) {
            turns = 1;
            lifted = true;
            lift.y += depth[1];
            depth[0] -= depth[1];
        } else {
            /* The point of the line through both wheels nearest to the car's middle. */
            Vec4 at = Flipped(wheels->wheel[index[0]].susp.mount);
            Vec4 other = Flipped(wheels->wheel[index[1]].susp.mount);
            Vec4 along = From(&at, &other);
            Vec4 axis = along, step = along;

            Vec3DivInl(&axis, &along, Vec3LengthInl(&along));
            Vec3ScaleInl(&step, &axis, -at.x * axis.x - at.y * axis.y - at.z * axis.z);
            AddTo(&at, step);
            at = Flipped(at);
            most = Max(depth[1], -wheelBase * 0.25f);
            lift.y += most * (1.0f - share);
            PushAt(car, at, &turn, most * share);
            depth[0] -= depth[1];
        }
    }

    turns++;
    most = Max(depth[0], -wheelBase * 0.25f);
    lift.y += most * (1.0f - share);
    PushAt(car, wheels->wheel[index[0]].susp.mount, &turn, most * share);
    dyn->rot.a[0] = Wrapped(dyn->rot.a[0] + turn.x).a;
    dyn->rot.a[2] = Wrapped(dyn->rot.a[2] + turn.z).a;
    if (turns == 2) {
        lift = ToWorld(&dyn->matBody, lift);
        AddTo(&dyn->pos, lift);
        if (lifted) {
            float limit = car->groundDrop * 0.06f * car->timeScaleInv;
            if (limit < dyn->vel.y)
                dyn->vel.y = limit;
        }
    }

    Mat43p_SetIdentity(&dyn->body);
    Mat34_SetIdentity(&m);
    Mat34_RotatePlane(&m, Wrapped(-dyn->rot.a[2]), 0, 1);
    Mat34_RotatePlane(&m, Wrapped(-dyn->rot.a[0]), 1, 2);
    Mat34_RotatePlane(&m, Wrapped(-dyn->rot.a[1]), 2, 0);
    dyn->body.rot = m;
    dyn->body.t = dyn->pos;
    g->tmp = Vec4Of(0.0f, 1.0f, 0.0f, 1.0f);
    g->move = ToCar(&dyn->body.rot, g->tmp);
    Vec3ScaleInl(&dyn->gravity, &g->move, 9.8f);
    dyn->down = g->move;
}

/* @from 0x0be470
   Works out the turn that lifts a point of the car by a depth: the lever is the point in the level axes,
   the turn goes about the level axis square to it, by the angle of the depth over the lever's length. A
   turning speed about that axis that works against the lift is stopped, one that helps is left. The turn
   and the change of speed are given back in the car's axes. */
void CarPushWheelOut(CRidgeCar *car, Vec4 at, Vec4 *turn, Vec4 *spin, float depth)
{
    CCarDyn *dyn = &car->base.dynamics;
    Vec4 lever, old, stop, sum;
    Mat34 m;
    float heading, angle;

    Mat34_SetIdentity(&m);
    lever = Flipped(ToWorld(&dyn->matGround, at));
    old = ToCar(&dyn->matBody, *spin);
    heading = -Atan2Poly(lever.x, lever.z);
    RotatePair(Wrapped(heading), &lever.z, &lever.x);
    Mat34_RotatePlane(&m, Wrapped(heading), 2, 0);
    stop = ToWorld(&m, Flipped(old));
    if (0.0f < stop.x) {
        stop = Vec4Of(0.0f, 0.0f, 0.0f, 0.0f);
    } else {
        stop = ToCar(&m, Vec4Of(-stop.x, 0.0f, 0.0f, stop.w));
        stop = ToWorld(&dyn->matBody, Flipped(stop));
    }
    *spin = stop;

    angle = Atan2Poly(depth, lever.z);
    sum = Flipped(ToCar(&dyn->matBody, *turn));
    sum = ToWorld(&m, sum);
    sum.x -= angle;
    sum = Flipped(ToCar(&m, sum));
    *turn = ToWorld(&dyn->matBody, sum);
}
