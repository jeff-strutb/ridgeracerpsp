/* CarInitBlock.c: the car's wheels, how they roll and steer and share the car's weight, and the steering's
 * limits. */
#include "race/CarInitBlock.h"
#include "race/CarMatrix.h"
#include "race/RaceRandom.h"
#include "race/SlotResetChain.h"

#define FRAME_TIME 0.016666668f

static inline Angle Wrapped(float x)
{
    Angle a = { x };
    WrapAngleSplitTurn(&a);
    return a;
}

static inline void SetEuler(Euler *e, float x, float y, float z)
{
    e->a[0] = Wrapped(x).a;
    e->a[1] = Wrapped(y).a;
    e->a[2] = Wrapped(z).a;
    e->order = 0;
}

static inline float Size(float x)
{
    return x < 0.0f ? -x : x;
}

/* @from 0x0bd06c
   Sets a wheel's three sets of angles to zero. */
void CarWheel_Init(CarWheel *self)
{
    SetEuler(&self->rot, 0.0f, 0.0f, 0.0f);
    SetEuler(&self->rotB, 0.0f, 0.0f, 0.0f);
    SetEuler(&self->tilt, 0.0f, 0.0f, 0.0f);
}

/* @from 0x0bc714 0x0bc7cc
   Constructs the four wheels and sets the body's lean to zero. */
void CarWheels_Init(CarWheels *self)
{
    for (int i = 0; i < 4; i++)
        CarWheel_Init(&self->wheel[i]);
    SetEuler(&self->rot, 0.0f, 0.0f, 0.0f);
}

/* @from 0x0bc884 0x0bc88c
   Nothing to undo. */
void CarWheelsDestruct(CarWheels *self)
{
    (void)self;
}

/* @from 0x0bc894
   Clears the wheels, the driven axles, the steering angle and the body's lean. */
void CarWheels_Reset(CarWheels *self)
{
    memset(self->wheel, 0, sizeof self->wheel);
    self->steer = 0.0f;
    self->drive = 0;
    self->driveState = 0;
    SetEuler(&self->rot, self->steer, self->steer, self->steer);
}

/* @from 0x0bd064
   Nothing. */
void CarWheelsNothing(void)
{
}

/* @from 0x0bd1bc 0x0bd1c4
   Nothing. */
void CarLimitsConstruct(CarLimits *self)
{
    (void)self;
}

/* @from 0x0bd1cc 0x0bd1d4
   Nothing. */
void CarLimitsDestruct(CarLimits *self)
{
    (void)self;
}

/* @from 0x0bd1dc
   Clears the limits. The two at the stick's present size and the tuning stay. */
void CarBlockClearUnit(CarLimits *self)
{
    self->speedStep = 0.0f;
    self->unread30 = 0.0f;
    self->rightGain = 0.0f;
    self->leftGain = 0.0f;
    self->straightAngle = 0.0f;
    self->unread1c = 0.0f;
    self->rightStep = 0.0f;
    self->leftStep = 0.0f;
    self->unread28 = 0.0f;
    self->used = 0.0f;
    self->slowShare = 0.0f;
}

/* @from 0x0bd210
   Blends a limit towards 1 by how slow the car is, and scales it by the speed's step. */
float BlendLimit(float x, const CarLimits *self)
{
    float t = self->slowShare * (1.0f - x) + x;
    return t * self->speedStep;
}

/* @from 0x0bd234
   Works out the steering's limits for the car's speed (at most the tuning's) and its share of the side
   force: how far the travel angle may go to either side, and how far in a frame. */
void CarLimitsUpdate(CarLimits *self, float speed, float sideShare)
{
    const CarSteerTuning *t = self->tuning;
    float capped = speed < t->speedLimit ? speed : t->speedLimit;
    float v, limit, step;

    self->speedStep = capped * 0.2f * FRAME_TIME;
    if (speed < t->speedLimit) {
        float slow = 1.0f - speed / t->speedLimit;
        self->slowShare = slow * slow;
    } else {
        self->slowShare = 0.0f;
    }
    if (0.0f < sideShare)
        v = t->limit + t->sideGain * sideShare;
    else
        v = t->limit;
    limit = BlendLimit(v, self);
    self->leftGain = limit;
    self->rightGain = -limit;
    step = limit * FRAME_TIME;
    self->leftStep = step / t->divisor;
    step = -limit * FRAME_TIME;
    self->straightAngle = limit;
    self->rightStep = step / t->divisor;
}

/* @from 0x0bc954
   A frame of rolling and steering. An axle rolls the forward speed; the driven ones roll the car's whole
   speed instead, signed by dir, while gate is positive. Under 0.005 radians a wheel stands still. The
   steering angle shown aims at the slip angle (none under a speed of 0.15), at least at 15 times the
   travel angle and at most at 35 degrees, to the travel angle's side: it goes twice the way there in a
   second, five times when the aim is under 2 degrees. */
void CarBlockApplySteering(CarWheels *w, float forward, float speed, float gate, float slip, float speed2,
                           float lateral, float dir)
{
    float front, rear, target, d, driven;
    int small = 0;

    forward = forward * FRAME_TIME;
    speed = speed * FRAME_TIME;
    driven = forward;
    if (0.0f < gate) {
        driven = speed;
        if (dir < 0.0f)
            driven = -speed;
    }
    switch (w->drive) {
    case 1:
        front = driven;
        rear = forward;
        break;
    case 2:
    default:
        front = forward;
        rear = driven;
        break;
    case 3:
        front = rear = driven;
        break;
    }
    front = front / w->wheel[0].radius;
    rear = rear / w->wheel[2].radius;
    if (Size(front) < 0.005f)
        front = 0.0f;
    if (Size(rear) < 0.005f)
        rear = 0.0f;
    w->wheel[0].rot.a[0] = Wrapped(w->wheel[0].rot.a[0] + front).a;
    w->wheel[1].rot.a[0] = Wrapped(w->wheel[1].rot.a[0] + front).a;
    w->wheel[2].rot.a[0] = Wrapped(w->wheel[2].rot.a[0] + rear).a;
    w->wheel[3].rot.a[0] = Wrapped(w->wheel[3].rot.a[0] + rear).a;

    target = Size(slip);
    if (speed2 < 0.15f)
        target = 0.0f;
    d = Size(lateral) * 15.0f;
    if (target < d)
        target = d;
    if (0.6108653f < target)
        target = 0.6108653f;
    if (target < 0.034906585f)
        small = 1;
    if (lateral < 0.0f)
        target = -target;
    d = AngleDifference(target, w->steer);
    if (small == 0)
        w->steer += (d + d) * FRAME_TIME;
    else
        w->steer += d * 5.0f * FRAME_TIME;
    w->wheel[0].rot.a[1] = Wrapped(w->steer).a;
    w->wheel[1].rot.a[1] = Wrapped(w->steer).a;
}

/* The two weights of an axle's wheels: a wheel off the ground leaves its share to the other. */
static void ShareAxle(const CarWheel *w, float axle, const BodyRecord *g, float *weight)
{
    if (w[0].contact == 0) {
        weight[0] = 0.0f;
        weight[1] = axle;
    } else if (w[1].contact == 0) {
        weight[0] = axle;
        weight[1] = 0.0f;
    } else {
        weight[0] = axle * g->weight0;
        weight[1] = axle * g->weight1;
    }
}

/* @from 0x0bcc4c
   Leans the body by the weight vector and shares the weight out. The pitch is the vector's angle in y and
   z, the roll that of its x against them; the wheels' mounts turned by both give the spans that divide the
   weight between the axles and the sides (an axle off the ground leaves all of it to the other). Each
   wheel's load is the vector times its share and the negated scale, and what of it presses straight on
   the road under the wheel, which only a wheel on the road keeps. */
void CarWheelsSetLoad(CarWheels *w, Vec4 weight, float scale)
{
    BodyRecord *g = g_bodyRecord;
    Vec4 l = { 0.0f, 0.0f, 0.0f, 0.0f };
    float a, b;

    g->down = weight;
    w->rot.a[0] = Wrapped(-Atan2Poly(g->down.z, g->down.y)).a;
    g->yzLength = sqrtf(g->down.y * g->down.y + g->down.z * g->down.z);
    w->rot.a[2] = Wrapped(-Atan2Poly(g->down.x, g->yzLength)).a;
    Mat34_SetIdentity(&g->attitude);
    Mat34_RotatePlane(&g->attitude, (Angle){ w->rot.a[0] }, 1, 2);
    Mat34_RotatePlane(&g->attitude, (Angle){ w->rot.a[2] }, 0, 1);
    for (int i = 0; i < 4; i++) {
        Vec3TransformBankE100(&l, &g->attitude, &w->wheel[i].mount);
        w->wheel[i].turned = l;
    }

    a = Size(w->wheel[0].turned.z + w->wheel[1].turned.z);
    b = Size(w->wheel[2].turned.z + w->wheel[3].turned.z);
    g->frontSpan = a;
    g->rearSpan = b;
    g->frontWeight = b / (a + b);
    g->rearWeight = 1.0f - g->frontWeight;
    a = Size(w->wheel[0].turned.x + w->wheel[2].turned.x);
    b = Size(w->wheel[1].turned.x + w->wheel[3].turned.x);
    g->span02 = a;
    g->span13 = b;
    g->weight0 = b / (a + b);
    g->weight1 = 1.0f - g->weight0;
    if (w->wheel[0].contact == 0 && w->wheel[1].contact == 0) {
        g->frontWeight = 0.0f;
        g->rearWeight = 1.0f;
    } else if (w->wheel[2].contact == 0 && w->wheel[3].contact == 0) {
        g->rearWeight = 0.0f;
        g->frontWeight = 1.0f;
    }
    ShareAxle(&w->wheel[0], g->frontWeight, g, &g->wheelWeight[0]);
    ShareAxle(&w->wheel[2], g->rearWeight, g, &g->wheelWeight[2]);

    scale = -scale;
    for (int i = 0; i < 4; i++) {
        Vec3ScaleInl(&l, &weight, scale * g->wheelWeight[i]);
        w->wheel[i].load = l;
    }
    for (int i = 0; i < 4; i++) {
        CarWheel *wh = &w->wheel[i];
        wh->loadContact = (Vec4){ 0.0f, 0.0f, 0.0f, 0.0f };
        Vec3TransformBankE100(&l, &wh->frame, &wh->load);
        g->tmp = l;
        g->tmp.z = 0.0f;
        g->tmp.x = 0.0f;
        Vec3TransformM100(&l, &wh->frame, &g->tmp);
        wh->loadLocal = l;
        if (wh->contact != 0)
            wh->loadContact = l;
    }
}
