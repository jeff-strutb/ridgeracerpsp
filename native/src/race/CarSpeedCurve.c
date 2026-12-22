/* CarSpeedCurve.c: the car's engine and gearbox. */
#include "race/CarSpeedCurve.h"

#include "race/RidgeCarBase.h"

#define FRAME_TIME 0.016666668f
#define TWO_PI 6.2831855f

static inline float Size(float x)
{
    return x < 0.0f ? -x : x;
}

/* The rpm of an engine that turns by omega. */
static inline float RpmAt(const EngineSpec *c, float omega)
{
    return omega * 60.0f / TWO_PI + c->idleRpm;
}

/* The gear's whole ratio. */
static inline float Ratio(const EngineSpec *c, int gear)
{
    return c->ratio[gear] * c->finalRatio;
}

/* A gear's shift point. There are seven; an eighth gear has the down shift's rpm. */
static inline float UpRpm(const EngineSpec *c, int gear)
{
    return gear < 7 ? c->upRpm[gear] : c->downRpm;
}

/* The end of a shift, when nothing has closed the clutch earlier. */
static void CountShift(CarEngine *e)
{
    e->shiftTime--;
    if (e->shiftTime <= 0) {
        e->shift = GEAR_IN;
        e->clutch = 1.0f;
    } else if (e->shiftTime < 11 && e->shift == GEAR_SYNC) {
        e->shift = GEAR_IN;
    }
}

/* A frame of a shift: the clutch closes once the wheel and the engine turn at nearly the same speed, or
   have passed each other in the direction of the shift. */
static void RunShift(CarEngine *e)
{
    float span, d;

    if (e->mode == CAR_HELD) {
        e->shift = GEAR_IN;
        return;
    }
    span = e->scale * FRAME_TIME;
    d = (e->wheelSpeed - e->axleSpeed) / span;
    if (Size(d) < 20.0f) {
        e->shift = GEAR_SYNC;
        e->clutch = 1.0f;
    }
    if (e->shift == GEAR_UP ? d > -20.0f : d < 20.0f) {
        e->shift = GEAR_SYNC;
        e->clutch = 1.0f;
    }
    CountShift(e);
}

/* Goes down a gear when the torque at rpm is more than the engine's now, unless the gear below would run
   within 500 of the shift point; atLower takes the rpm in the gear below, by the wheel's speed. */
static void LookDown(CarEngine *e, int old, float wheel, bool atLower, float rpm)
{
    const EngineSpec *c = e->spec;
    float lower = RpmAt(c, wheel * Ratio(c, old - 1));
    float torque = CarEngineTorqueAt(e, atLower ? lower : rpm);

    if (lower < UpRpm(c, e->gear) - 500.0f) {
        if (CarEngineTorqueAt(e, rpm) < torque)
            e->gear--;
    }
}

static void ClampGear(CarEngine *e)
{
    if (e->gear > e->spec->gears - 1)
        e->gear = e->spec->gears - 1;
    if (e->gear < 0)
        e->gear = 0;
}

/* A new gear starts a shift: the clutch open, twelve frames. */
static void StartShift(CarEngine *e, int old)
{
    if (old != e->gear) {
        e->shift = GEAR_UP;
        if (e->gear < old)
            e->shift = GEAR_DOWN;
        e->shiftTime = 12;
        e->clutch = 0.0f;
    }
}

/* @from 0x0bb480
   Chooses a computer car's gear for a frame. A shift runs to its end first. The manual gearbox then goes
   by the two requests; the automatic one goes up at the gear's shift point (all four wheels down and
   gripping) and down when the gear below would pull harder. While the gas is on, the first look down
   compares the torque with itself, so it never shifts. */
void ComcarEngineStepGear(CarEngine *e, int up, int down, int state)
{
    const EngineSpec *c = e->spec;
    int old = e->gear;

    if (e->shift != GEAR_IN) {
        RunShift(e);
    } else {
        if (!e->manual) {
            if (e->clutch > 0.0f) {
                if (e->pedal > 0.01f) {
                    if (e->rpm >= UpRpm(c, old)) {
                        if (state == 4 && e->slip > -1500.0f && e->grip > 0.95f)
                            e->gear = old + 1;
                    } else if (old > 0) {
                        LookDown(e, old, e->axleSpeed, false, e->rpm);
                    }
                }
                if (old == e->gear) {
                    if (e->rpm <= c->downRpm)
                        e->gear = old - 1;
                    else if (old > 0)
                        LookDown(e, old, e->axleSpeed, true, e->rpm);
                }
            }
        } else if (up) {
            e->gear = old + 1;
        } else if (down) {
            e->gear = old - 1;
        }
        ClampGear(e);
    }
    StartShift(e, old);
}

/* @from 0x0bb840
   The player's gearbox: as the computer car's, but the grip is asked for the second look down in place of
   the way up, and an engine at or under the down shift's rpm goes down at once with the gas on too. */
void CarEngineStepGear(CarEngine *e, int up, int down, int state)
{
    const EngineSpec *c = e->spec;
    int old = e->gear;

    if (e->shift != GEAR_IN) {
        RunShift(e);
    } else {
        if (!e->manual) {
            if (e->clutch > 0.0f) {
                if (e->pedal > 0.01f) {
                    if (e->rpm >= UpRpm(c, old)) {
                        if (state == 4 && e->slip > -1500.0f)
                            e->gear = old + 1;
                    } else if (e->rpm <= c->downRpm) {
                        e->gear = old - 1;
                    } else if (old > 0) {
                        LookDown(e, old, e->axleSpeed, false, e->rpm);
                    }
                }
                if (old == e->gear && e->grip > 0.95f) {
                    if (e->rpm <= c->downRpm)
                        e->gear = old - 1;
                    else if (old > 0)
                        LookDown(e, old, e->axleSpeed, true, e->rpm);
                }
            }
        } else if (up) {
            e->gear = old + 1;
        } else if (down) {
            e->gear = old - 1;
        }
        ClampGear(e);
    }
    StartShift(e, old);
}

/* @from 0x0bbc1c
   The engine's torque at a speed: finds the first point of the torque curve at or above it, the curve
   stretched by the engine's scale, and goes back from there towards the point before, by the engine's own
   speed and not the one asked for. Past the curve's end the first gear's ratio stands for the next point,
   as it follows the curve in the specification. */
float CarEngineTorqueAt(const CarEngine *e, float rpm)
{
    const EngineSpec *c = e->spec;
    float scale = e->scale;
    float wanted = rpm / scale;
    float at = e->rpm / scale;
    float before = 0.0f, here, end;
    int i = 0;

    for (;;) {
        end = (float)(i + 1) * 500.0f;
        if (wanted <= end)
            break;
        i++;
        if (i >= 20)
            break;
    }
    if (i - 1 > 0)
        before = c->torque[i - 1];
    here = i < 20 ? c->torque[i] : c->ratio[0];
    end -= at;
    return (here + (before - here) * end / 500.0f) * scale;
}

/* Sets the axle's speed from the engine's, and how fast the wheel gains on it. */
static void SetAxle(CarEngine *e, const EngineSpec *c)
{
    e->axleSpeed = e->omega / Ratio(c, e->gear);
    e->slip = (e->wheelSpeed - e->axleSpeed) / FRAME_TIME;
}

/* The engine turns by itself, at the acceleration just set. */
static void TurnFree(CarEngine *e, const EngineSpec *c)
{
    e->omega = (e->rpm - c->idleRpm) / 60.0f * TWO_PI + e->alpha * FRAME_TIME;
    e->rpm = RpmAt(c, e->omega);
    SetAxle(e, c);
}

/* @from 0x0bbcb0
   Runs the engine for a frame. Its torque is the curve's (none at the limit) times the gas, less the drag
   when it is off the gas or at the limit; the drag pushes when the car goes backwards. With the clutch
   closed and the driven wheels on the road the wheels pull the engine along; else it turns by itself. Its
   speed is kept between idle and the limit, the backfires are counted and the tachometer is set. */
void CarEngineStep(CarEngine *e, int drive, float slip, float speed)
{
    const EngineSpec *c = e->spec;
    float last = e->rpm;
    float limit = c->maxRpm * e->scale;

    e->curveTorque = e->torque = CarEngineTorqueAt(e, last);
    if (e->rpm >= limit)
        e->torque = 0.0f;
    if (e->rpm > 0.0f && (e->gas < 0.01f || e->rpm >= limit)) {
        e->dragTorque = -((e->rpm - c->idleRpm) * 0.003f * c->drag);
        if (speed < 20.0f)
            e->dragTorque = e->dragTorque * (speed * 0.025f + (1.0f - e->clutch * 0.5f) * 0.5f);
        if (speed > 1.0f) {
            if (Size(slip) > 1.5707964f)
                e->dragTorque = -e->dragTorque;
        }
    } else {
        e->dragTorque = 0.0f;
    }
    e->torque = e->torque * e->gas + e->dragTorque;
    e->driveTorque = e->torque * c->ratio[e->gear] * c->finalRatio;
    e->force = e->driveTorque * 9.8f * 3.125f;

    if (e->clutch > 0.1f) {
        float target = e->wheelSpeed * Ratio(c, e->gear);
        e->wheelForce = e->force;
        if (drive) {
            float w = e->clutch * e->grip * 0.95f;
            e->alpha = e->torque * (1.0f - w) / c->inertia + (target - e->omega) / FRAME_TIME * 0.2f * w;
            e->omega = e->omega + e->alpha * FRAME_TIME;
            e->rpm = RpmAt(c, e->omega);
            e->wheelForce = e->force * e->clutch;
            SetAxle(e, c);
        } else {
            e->wheelForce = 0.0f;
            e->alpha = e->torque / (c->inertia + 0.03f);
            TurnFree(e, c);
        }
    } else {
        e->wheelForce = 0.0f;
        if (e->mode == CAR_HELD) {
            if (e->wheelForce < e->torque)
                e->alpha = e->torque / (c->inertia * 0.2f);
            else
                e->alpha = e->torque / (c->inertia * 0.7f);
        } else {
            e->alpha = e->torque / c->inertia;
        }
        TurnFree(e, c);
    }

    if (e->rpm > limit) {
        e->rpm = limit;
        e->omega = (limit - c->idleRpm) / 60.0f * TWO_PI;
    }
    if (e->rpm < c->idleRpm)
        e->rpm = c->idleRpm;
    CarEngineStepBackfire(e, last);
    e->tach = e->rpm * c->tachScale;
}

/* @from 0x0bc138
   Counts up the backfires of a lifted throttle near the limit: every fall of the engine's speed that is
   faster than the last one adds to a level, and each time it passes 10 seven more frames are owed. While
   any are left, every eighth of them is a backfire. */
void CarEngineStepBackfire(CarEngine *e, float last)
{
    float limit = e->spec->maxRpm * e->scale;

    e->backfire = 0;
    if (e->gas < 0.001f) {
        if (limit - 2000.0f < e->rpm && e->shift != GEAR_UP) {
            float fall = last - e->rpm;
            if (fall < 0.0f) {
                e->backfireLevel = 0.0f;
                e->backfireLast = 0.0f;
            } else {
                float more = fall - e->backfireLast;
                float gain = 0.0f < more ? more : 0.0f;
                e->backfireLevel = e->backfireLevel + gain;
                if (10.0f < e->backfireLevel) {
                    e->backfireLevel = 0.0f;
                    e->backfireCount += 7;
                }
                e->backfireLast = fall;
            }
        }
    } else {
        e->backfireCount = 0;
        e->backfireLevel = 0.0f;
        e->backfireLast = 0.0f;
    }
    if (e->backfireCount > 0) {
        e->backfireCount--;
        if ((e->backfireCount & 7) == 0)
            e->backfire = 1;
    }
}

/* @from 0x0bc240
   Moves the turbo gauge like a spring towards a value made from the torque in reserve and from how long
   the throttle has been held, up to seven frames. A shift lets go of it. */
void CarEngineStepTurboPressure(CarEngine *e, int gas)
{
    float share, pull;

    if (e->shift != GEAR_IN)
        gas = 0;
    if (gas > 0) {
        float held = e->throttleHeld + 1.0f;
        e->throttleHeld = held < 7.0f ? held : 7.0f;
    } else {
        e->throttleHeld = 0.0f;
    }
    pull = CarEngineTorqueAt(e, e->rpm) - (float)(7 - gas) * 15.0f;
    if (pull > 0.0f) {
        pull = pull / e->boostTorqueSpan;
        if (pull > 1.0f)
            pull = 1.0f;
        pull = 1.0f - pull;
        pull = 1.0f - pull * pull;
    } else {
        pull = pull * 0.6f / e->boostTorqueSpan;
    }
    share = (e->throttleHeld / 7.0f - 0.5f) * 2.0f;
    if (share > 0.0f)
        pull = pull * 0.3f + share * 0.7f;
    else
        pull = pull * 0.3f + share * 0.49f;
    if (pull > 0.0f)
        pull *= e->boostPressureMax;
    e->boostPressureVel += (pull - e->boostPressure) * 0.24f;
    e->boostPressureVel -= e->boostPressureVel * 0.3f;
    e->boostPressure += e->boostPressureVel;
}

/* @from 0x0bc3e0
   Runs the gearbox of a car whose speed is given, one driven by another console: the engine's speed follows
   from the wheel's in the current gear, the gear is chosen as the automatic gearbox does, and the engine's
   speed and the tachometer are set from the new gear. */
void CarSpeedCurveFollow(CarEngine *e, float speed, float gas)
{
    const EngineSpec *c = e->spec;
    int old = e->gear;
    float rpm;

    e->wheelSpeed = speed / 0.32f;
    e->wheelAccel = gas / 0.32f;
    rpm = RpmAt(c, e->wheelSpeed * Ratio(c, e->gear));
    if (e->shift != GEAR_IN) {
        if (e->mode == CAR_HELD)
            e->shift = GEAR_IN;
        else
            CountShift(e);
    } else if (e->clutch > 0.0f) {
        if (e->pedal > 0.01f) {
            if (rpm >= UpRpm(c, old))
                e->gear = old + 1;
            else if (old > 0)
                LookDown(e, old, e->wheelSpeed, false, rpm);
        }
        if (old == e->gear) {
            if (rpm <= c->downRpm)
                e->gear = old - 1;
            else if (old > 0)
                LookDown(e, old, e->axleSpeed, true, rpm);
        }
    }
    ClampGear(e);
    StartShift(e, old);
    e->rpm = RpmAt(c, e->wheelSpeed * Ratio(c, e->gear));
    e->tach = e->rpm * c->tachScale;
}
