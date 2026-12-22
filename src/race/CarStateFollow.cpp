/* The wireless race's remote car smoothing (retail 0x084cf4 to 0x085320): a remote car's shown
   state follows the last state received from its console by a spring; the first function moves
   the shown position towards the received one, the second works out the spring's rate from the
   distance and the received velocity. */

extern "C" {
float sqrtf(float);
}

struct Vec4 {
    float v[4];

    /* A point: w is 1. */
    void Set(float a, float b, float c)
    {
        v[0] = a;
        v[1] = b;
        v[2] = c;
        v[3] = 1.0f;
    }
} __attribute__((aligned(16)));
struct Rot4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

static inline Vec4 operator*(float t, const Vec4 &v)
{
    Vec4 r;
    r.v[0] = t * v.v[0];
    r.v[1] = t * v.v[1];
    r.v[2] = t * v.v[2];
    r.v[3] = 1.0f;
    return r;
}
static inline Vec4 operator*(const Vec4 &v, float t)
{
    Vec4 r;
    r.v[0] = v.v[0] * t;
    r.v[1] = v.v[1] * t;
    r.v[2] = v.v[2] * t;
    r.v[3] = 1.0f;
    return r;
}
static inline Vec4 operator/(const Vec4 &v, float d)
{
    Vec4 r;
    r.v[0] = v.v[0] / d;
    r.v[1] = v.v[1] / d;
    r.v[2] = v.v[2] / d;
    r.v[3] = 1.0f;
    return r;
}
static inline Vec4 operator+(const Vec4 &p, const Vec4 &v)
{
    Vec4 r;
    r.Set(p.v[0] + v.v[0], p.v[1] + v.v[1], p.v[2] + v.v[2]);
    return r;
}
static inline Vec4 operator-(const Vec4 &p, const Vec4 &v)
{
    Vec4 r;
    r.v[0] = p.v[0] - v.v[0];
    r.v[1] = p.v[1] - v.v[1];
    r.v[2] = p.v[2] - v.v[2];
    r.v[3] = 1.0f;
    return r;
}
static inline float Dot(const Vec4 &a, const Vec4 &b)
{
    return a.v[0] * b.v[0] + a.v[1] * b.v[1] + a.v[2] * b.v[2];
}
static inline float Length(const Vec4 &v)
{
    return sqrtf(v.v[0] * v.v[0] + v.v[1] * v.v[1] + v.v[2] * v.v[2]);
}

/* A car's state as exchanged between consoles. */
struct CarState {
    float speed;
    float rate;
    float maxSpeed;
    float minSpeed;
    char p16[16];
    int frames;
    bool boosting;
    bool rearBottomed;
    bool skidding;
    bool gas;
    bool brake;
    bool shifting;
    bool catchUpFast;
    Vec4 pos;
    Vec4 vel;
    Rot4 rot;

    /* The vector from this car's position to p. */
    Vec4 Offset(const Vec4 &p)
    {
        Vec4 r;
        r.v[0] = p.v[0] - pos.v[0];
        r.v[1] = p.v[1] - pos.v[1];
        r.v[2] = p.v[2] - pos.v[2];
        r.v[3] = 1.0f;
        return r;
    }
    /* The velocity over t time units (it is per 16 units). */
    Vec4 Travel(float t)
    {
        Vec4 r;
        r.v[0] = vel.v[0] * t;
        r.v[1] = vel.v[1] * t;
        r.v[2] = vel.v[2] * t;
        r.v[3] = 1.0f;
        return r;
    }
    /* This car's position t time units on. */
    Vec4 Ahead(float t)
    {
        return pos + Travel(t) / 16.0f;
    }
    void StepTowardsState(CarState *s);
    void UpdateFollowRate(CarState *s);
};

/* @implements 0x084cf4 us _ZN8CarState16StepTowardsStateEPS_
   WHAT IT DOES: Moves the shown state one step towards the state received: the speed grows by
   its rate (kept between its two limits), the step is the smaller of the speed and half the
   distance to the received position (none when the received velocity points away), taken along
   the offset to it; the velocity, six flags and orientation are copied from the received state.
   Slot layout as retail (d at sp+0, the two Dot copies named a and b at 16 and 32, the operator
   results at 48): a, b declared with d, and assigned from d and the velocity.
   HOW: the share of the way is k / l, replaced by lim / l when that is smaller, and is a value of
   its own: the factor taken from it is what a turned away velocity sets to 0. An if and else for
   the share ends the compiler's common path and 1.0 is loaded again at the end.
   The sum goes through Set, which puts the step's x product first; the offset is scaled before the
   velocity is copied.
   The vector is an array of four: with named fields the position's y and z are loaded only after
   the flags are stored. */
void CarState::StepTowardsState(CarState *s)
{
    speed += rate;
    if (speed > maxSpeed)
        speed = maxSpeed;
    if (speed < minSpeed)
        speed = minSpeed;
    float k = speed;
    if (catchUpFast)
        k = 7000.0f;
    if (k < 0.1f)
        k = 0.1f;
    Vec4 &shown = pos;
    Vec4 d, a, b;
    d = Offset(s->pos);
    a = d;
    b = s->vel;
    float dot = Dot(a, b);
    float len = Length(d);
    float l = len;
    if (l < 0.1f)
        l = 0.1f;
    float lim = l * 0.5f;
    float share = k / l;
    if (lim < k)
        share = lim / l;
    float f = share;
    if (dot <= 0.0f)
        f = 0.0f;
    d = f * d;
    vel = s->vel;
    boosting = s->boosting;
    rearBottomed = s->rearBottomed;
    skidding = s->skidding;
    gas = s->gas;
    brake = s->brake;
    shifting = s->shifting;
    pos = shown + d;
    rot = s->rot;
}

/* @implements 0x084ffc us _ZN8CarState16UpdateFollowRateEPS_
   WHAT IT DOES: Works out the spring rate and the lag flag from the state received: the rate is
   twice (distance from the shown position to where the received state will be in 10 time units,
   less the speed times 10) over 100; the flag says the received position is further than 100000
   away; the rate is zeroed when the received velocity points away from the shown position.
   HOW: the five vectors are named locals declared together; Travel reads the velocity's fields
   itself, so no pointer to it is made. */
void CarState::UpdateFollowRate(CarState *s)
{
    Vec4 d, d2, target, a, b;
    float k = speed;
    boosting = s->boosting;
    rearBottomed = s->rearBottomed;
    skidding = s->skidding;
    gas = s->gas;
    brake = s->brake;
    shifting = s->shifting;
    if (k < 0.1f)
        k = 0.1f;
    d = Offset(s->pos);
    float len = Length(d);
    float l = len;
    if (l < 0.1f)
        l = 0.1f;
    float t = 10.0f;
    target = s->Ahead(t);
    d2 = Offset(target);
    float len2 = Length(d2);
    rate = (len2 - k * t) * 2.0f / (t * t);
    if (100000.0f < l)
        catchUpFast = 1;
    else
        catchUpFast = 0;
    a = d;
    b = s->vel;
    float dot = Dot(a, b);
    if (dot <= 0.0f)
        rate = 0.0f;
}
