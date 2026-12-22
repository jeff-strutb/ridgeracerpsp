/* CarStateFollow.c: another console's car in a wireless race: the state shown follows the last state
 * received by a spring. */
#include "race/CarStateFollow.h"

/* From a to b. */
static inline Vec4 Offset(const Vec4 *a, const Vec4 *b)
{
    Vec4 r = { b->x - a->x, b->y - a->y, b->z - a->z, 1.0f };
    return r;
}

static inline float Dot(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

static inline float Length(const Vec4 *v)
{
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}

static void CopyFlags(CarState *self, const CarState *received)
{
    self->boosting = received->boosting;
    self->rearBottomed = received->rearBottomed;
    self->skidding = received->skidding;
    self->gas = received->gas;
    self->brake = received->brake;
    self->shifting = received->shifting;
}

/* @from 0x084cf4
   Moves the shown state one step towards the state received: the speed grows by its rate, between its two
   limits, and the step is the smaller of the speed (7000 while the car catches up fast) and half the
   distance to the received place; there is none when the received velocity points away. The velocity, the
   flags and the orientation are the received state's. */
void CarState_StepTowardsState(CarState *self, const CarState *received)
{
    Vec4 d;
    float k, l, lim, share;

    self->speed += self->rate;
    if (self->speed > self->maxSpeed)
        self->speed = self->maxSpeed;
    if (self->speed < self->minSpeed)
        self->speed = self->minSpeed;
    k = self->speed;
    if (self->catchUpFast)
        k = 7000.0f;
    if (k < 0.1f)
        k = 0.1f;

    d = Offset(&self->pos, &received->pos);
    l = Length(&d);
    if (l < 0.1f)
        l = 0.1f;
    lim = l * 0.5f;
    share = k / l;
    if (lim < k)
        share = lim / l;
    if (Dot(&d, &received->vel) <= 0.0f)
        share = 0.0f;

    self->vel = received->vel;
    CopyFlags(self, received);
    self->pos.x = self->pos.x + share * d.x;
    self->pos.y = self->pos.y + share * d.y;
    self->pos.z = self->pos.z + share * d.z;
    self->pos.w = 1.0f;
    self->rot = received->rot;
}

/* @from 0x084ffc
   Works out the rate at which the speed changes: twice what the distance to where the received state will
   be in 10 frames is more than the present speed covers in them, over 100. It is 0 when the received
   velocity points away from the shown place. Further than 100000 away the car is to catch up fast. */
void CarState_UpdateFollowRate(CarState *self, const CarState *received)
{
    const float t = 10.0f;
    Vec4 d, ahead, toAhead;
    float k = self->speed;
    float l;

    CopyFlags(self, received);
    if (k < 0.1f)
        k = 0.1f;
    d = Offset(&self->pos, &received->pos);
    l = Length(&d);
    if (l < 0.1f)
        l = 0.1f;
    ahead.x = received->pos.x + received->vel.x * t / 16.0f;
    ahead.y = received->pos.y + received->vel.y * t / 16.0f;
    ahead.z = received->pos.z + received->vel.z * t / 16.0f;
    ahead.w = 1.0f;
    toAhead = Offset(&self->pos, &ahead);
    self->rate = (Length(&toAhead) - k * t) * 2.0f / (t * t);
    self->catchUpFast = 100000.0f < l;
    if (Dot(&d, &received->vel) <= 0.0f)
        self->rate = 0.0f;
}
