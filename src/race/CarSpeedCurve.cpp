/* The car's engine and gearbox, first object file (retail 0x0bb480 to 0x0bc714, the gap words
   included). The engine record holds the gear, the clutch and the engine's speed; its
   specification holds the torque curve (twenty values, 500 rpm apart), the gear ratios and the
   shift points. A gear step chooses the gear, the engine step turns the torque and the wheel's
   speed into the engine's new speed. */

union W {
    int i;
    unsigned int u;
    float f;
    void *p;
};

/* The specification and the engine record as word arrays, as the limiter below reads them:
   word k is at byte offset 4k. */
struct Curve {
    W w[64];
};

struct Obj {
    W w[64];
};

/* An engine's specification. */
struct EngineSpec {
    int unread0;
    float torque[20];       /* 4: every 500 rpm */
    float ratio[8];         /* 84: per gear */
    float finalRatio;       /* 116 */
    int gears;              /* 120 */
    float maxRpm;           /* 124 */
    float idleRpm;          /* 128 */
    float tachScale;        /* 132 */
    float inertia;          /* 136 */
    float drag;             /* 140 */
    float upRpm[7];         /* 144: per gear, where the next one is taken */
    float downRpm;          /* 172 */
};

/* What the gearbox is doing. */
enum { GEAR_IN = 0, GEAR_UP = 1, GEAR_DOWN = 2, GEAR_SYNC = 3 };

/* The engine record. */
struct Engine {
    EngineSpec *spec;       /* 0 */
    int manual;             /* 4 */
    int shift;              /* 8: GEAR_IN and so on */
    int shiftTime;          /* 12: frames */
    int gear;               /* 16 */
    float clutch;           /* 20: 0 open, 1 closed */
    float grip;             /* 24 */
    float gas;              /* 28 */
    int unread32;
    float pedal;
    float rpm;              /* 40 */
    float tach;             /* 44 */
    float omega;            /* 48: radians a second */
    float alpha;            /* 52: its change */
    float torque;           /* 56 */
    float curveTorque;      /* 60 */
    float dragTorque;       /* 64 */
    float driveTorque;      /* 68 */
    float force;            /* 72 */
    float wheelForce;       /* 76 */
    float axleSpeed;        /* 80: the engine's speed at the wheel */
    int unread84;
    float wheelSpeed;       /* 88 */
    int unread92;
    float wheelAccel;
    int spinTimers[2];
    float slip;             /* 108: how fast the wheel gains on the axle */
    int brakeWords[5];
    int mode;               /* 132 */
    int driveRadius;
    float scale;            /* 140: stretches the torque curve */
    float boostPressure;
    float boostPressureVel;
    float boostTorqueSpan;
    float throttleHeld;
    float boostPressureMax;
};

extern "C" {
float CarEngineTorqueAt(Engine *e, float rpm);
void CarEngineStepBackfire(Obj *o, float x);
void ComcarEngineStepGear(Engine *e, int up, int down, int state);
void CarEngineStepGear(Engine *e, int up, int down, int state);
void CarSpeedCurveFollow(Engine *e, float speed, float a);
void CarEngineStep(Engine *e, int locked, float a, float b);
}

static inline float FAbs(float x)
{
    return x < 0.0f ? -x : x;
}

/* @implements 0x0bb480 us ComcarEngineStepGear
   WHAT IT DOES: Chooses the gear for a frame. During a shift it closes the clutch once the wheel
   and the engine turn at nearly the same speed (or have passed each other in the direction of
   the shift), and ends the shift when its time runs out. Otherwise the gear goes up or down on
   request with the manual gearbox; with the automatic one it goes up at the gear's shift
   point and down when the lower gear would pull harder. A new gear starts a shift: clutch
   open, twelve frames.
   HOW: the automatic gearbox comes first and the manual one last, as retail lays them out; the
   gear is read from the record again after every change.
   WAITS: no
   entry: e, up, down requests, state (4: driving); exit: none */
extern "C" void ComcarEngineStepGear(Engine *e, int up, int down, int state)
{
    int old = e->gear;
    EngineSpec *c = e->spec;
    float omega, lower;     /* the engine in the gear below, by the wheel's speed */

    if (e->shift != GEAR_IN) {
        if (e->mode == 2) {
            e->shift = GEAR_IN;
        } else {
            float span = e->scale * 0.016666668f;
            float d = (e->wheelSpeed - e->axleSpeed) / span;
            if (FAbs(d) < 20.0f) {
                e->shift = GEAR_SYNC;
                e->clutch = 1.0f;
            }
            if (e->shift == GEAR_UP ? d > -20.0f : d < 20.0f) {
                e->shift = GEAR_SYNC;
                e->clutch = 1.0f;
            }
            e->shiftTime--;
            if (e->shiftTime <= 0) {
                e->shift = GEAR_IN;
                e->clutch = 1.0f;
            } else if (e->shiftTime < 11 && e->shift == GEAR_SYNC) {
                e->shift = GEAR_IN;
            }
        }
    } else {
        if (!e->manual) {
            if (e->clutch > 0.0f) {
                if (e->pedal > 0.01f) {
                    if (e->rpm >= c->upRpm[old]) {
                        if (state == 4 && e->slip > -1500.0f && e->grip > 0.95f)
                            e->gear = old + 1;
                    } else if (old > 0) {
                        omega = e->axleSpeed * (c->ratio[old - 1] * c->finalRatio);
                        lower = omega * 60.0f / 6.2831855f + c->idleRpm;
                        float torque = CarEngineTorqueAt(e, e->rpm);
                        if (lower < c->upRpm[e->gear] - 500.0f) {
                            if (CarEngineTorqueAt(e, e->rpm) < torque)
                                e->gear--;
                        }
                    }
                }
                if (old == e->gear) {
                    if (e->rpm <= c->downRpm) {
                        e->gear = old - 1;
                    } else if (old > 0) {
                        omega = e->axleSpeed * (c->ratio[old - 1] * c->finalRatio);
                        lower = omega * 60.0f / 6.2831855f + c->idleRpm;
                        float torque = CarEngineTorqueAt(e, lower);
                        if (lower < c->upRpm[e->gear] - 500.0f) {
                            if (CarEngineTorqueAt(e, e->rpm) < torque)
                                e->gear--;
                        }
                    }
                }
            }
        } else if (up) {
            e->gear = old + 1;
        } else if (down) {
            e->gear = old - 1;
        }
        if (e->gear > c->gears - 1)
            e->gear = c->gears - 1;
        if (e->gear < 0)
            e->gear = 0;
    }
    if (old != e->gear) {
        e->shift = GEAR_UP;
        if (e->gear < old)
            e->shift = GEAR_DOWN;
        e->shiftTime = 12;
        e->clutch = 0.0f;
    }
}

/* @implements 0x0bb840 us CarEngineStepGear
   WHAT IT DOES: Chooses the gear as ComcarEngineStepGear does, with other rules for the automatic gearbox: the
   grip is asked for the second look down instead of the way up, and a car below the lowest
   shift point goes down at once.
   HOW: laid out as ComcarEngineStepGear.
   WAITS: no
   entry: e, up, down requests, state (4: driving); exit: none */
extern "C" void CarEngineStepGear(Engine *e, int up, int down, int state)
{
    int old = e->gear;
    EngineSpec *c = e->spec;
    float omega, lower;     /* the engine in the gear below, by the wheel's speed */

    if (e->shift != GEAR_IN) {
        if (e->mode == 2) {
            e->shift = GEAR_IN;
        } else {
            float span = e->scale * 0.016666668f;
            float d = (e->wheelSpeed - e->axleSpeed) / span;
            if (FAbs(d) < 20.0f) {
                e->shift = GEAR_SYNC;
                e->clutch = 1.0f;
            }
            if (e->shift == GEAR_UP ? d > -20.0f : d < 20.0f) {
                e->shift = GEAR_SYNC;
                e->clutch = 1.0f;
            }
            e->shiftTime--;
            if (e->shiftTime <= 0) {
                e->shift = GEAR_IN;
                e->clutch = 1.0f;
            } else if (e->shiftTime < 11 && e->shift == GEAR_SYNC) {
                e->shift = GEAR_IN;
            }
        }
    } else {
        if (!e->manual) {
            if (e->clutch > 0.0f) {
                if (e->pedal > 0.01f) {
                    if (e->rpm >= c->upRpm[old]) {
                        if (state == 4 && e->slip > -1500.0f)
                            e->gear = old + 1;
                    } else if (e->rpm <= c->downRpm) {
                        e->gear = old - 1;
                    } else if (old > 0) {
                        omega = e->axleSpeed * (c->ratio[old - 1] * c->finalRatio);
                        lower = omega * 60.0f / 6.2831855f + c->idleRpm;
                        float torque = CarEngineTorqueAt(e, e->rpm);
                        if (lower < c->upRpm[e->gear] - 500.0f) {
                            if (CarEngineTorqueAt(e, e->rpm) < torque)
                                e->gear--;
                        }
                    }
                }
                if (old == e->gear && e->grip > 0.95f) {
                    if (e->rpm <= c->downRpm) {
                        e->gear = old - 1;
                    } else if (old > 0) {
                        omega = e->axleSpeed * (c->ratio[old - 1] * c->finalRatio);
                        lower = omega * 60.0f / 6.2831855f + c->idleRpm;
                        float torque = CarEngineTorqueAt(e, lower);
                        if (lower < c->upRpm[e->gear] - 500.0f) {
                            if (CarEngineTorqueAt(e, e->rpm) < torque)
                                e->gear--;
                        }
                    }
                }
            }
        } else if (up) {
            e->gear = old + 1;
        } else if (down) {
            e->gear = old - 1;
        }
        if (e->gear > c->gears - 1)
            e->gear = c->gears - 1;
        if (e->gear < 0)
            e->gear = 0;
    }
    if (old != e->gear) {
        e->shift = GEAR_UP;
        if (e->gear < old)
            e->shift = GEAR_DOWN;
        e->shiftTime = 12;
        e->clutch = 0.0f;
    }
}

/* @implements 0x0bbc1c us CarEngineTorqueAt
   WHAT IT DOES: Returns the engine's torque at the given speed: finds the first point of the
   torque curve at or above it (the curve is stretched by the engine's scale) and goes back
   from there towards the point before by the engine's own speed.
   HOW: a loop over the twenty points, 500 rpm apart, then one straight line between two of them;
   the first two points have nothing before them.
   WAITS: no
   entry: e, rpm; exit: the torque times the scale */
extern "C" float CarEngineTorqueAt(Engine *e, float rpm)
{
    float scale = e->scale;
    float wanted = rpm / scale;
    float at = e->rpm / scale;
    EngineSpec *c = e->spec;
    float end;
    int i = 0, j;

    for (;;) {
        end = (float)(i + 1) * 500.0f;
        if (wanted <= end) {
            j = i - 1;
            break;
        }
        i++;
        if (i >= 20) {
            j = i - 1;
            break;
        }
    }
    float before = 0.0f;
    if (j > 0)
        before = c->torque[j];
    float here = c->torque[i];
    end -= at;
    return (here + (before - here) * end / 500.0f) * scale;
}

/* Sets the axle's speed from the engine's and works out the slip of the wheel. */
static inline void SetAxle(Engine *e, const EngineSpec *c)
{
    e->axleSpeed = e->omega / (c->ratio[e->gear] * c->finalRatio);
    e->slip = (e->wheelSpeed - e->axleSpeed) / 0.016666668f;
}

/* @implements 0x0bbcb0 us CarEngineStep
   WHAT IT DOES: Runs the engine for a frame. The torque is the curve's (none at the speed limit)
   times the gas, less the engine's drag when it is off the gas or over the limit. With the
   clutch closed the wheel's speed pulls the engine along (or, when not locked, the engine only
   turns itself); with it open the engine runs free. The engine's speed is then kept between
   idle and the limit, the limiter CarEngineStepBackfire is run and the tachometer set.
   HOW: the engine's speed is read from the record each time; it is only written once the new
   turning speed is known.
   WAITS: no
   entry: e, locked, a (slip angle), b (speed); exit: none */
extern "C" void CarEngineStep(Engine *e, int locked, float a, float b)
{
    EngineSpec *c = e->spec;
    float last = e->rpm;
    float limit = c->maxRpm * e->scale;

    e->curveTorque = e->torque = CarEngineTorqueAt(e, last);
    if (e->rpm >= limit)
        e->torque = 0.0f;
    if (e->rpm > 0.0f && (e->gas < 0.01f || e->rpm >= limit)) {
        e->dragTorque = -((e->rpm - c->idleRpm) * 0.003f * c->drag);
        if (b < 20.0f)
            e->dragTorque = e->dragTorque * (b * 0.025f + (1.0f - e->clutch * 0.5f) * 0.5f);
        if (b > 1.0f) {
            if (FAbs(a) > 1.5707964f)
                e->dragTorque = -e->dragTorque;
        }
    } else {
        e->dragTorque = 0.0f;
    }

    e->torque = e->torque * e->gas + e->dragTorque;
    e->driveTorque = e->torque * c->ratio[e->gear] * c->finalRatio;
    e->force = e->driveTorque * 9.8f * 3.125f;
    if (e->clutch > 0.1f) {
        float target = e->wheelSpeed * (c->ratio[e->gear] * c->finalRatio);
        e->wheelForce = e->force;
        if (locked) {
            float w = e->clutch * e->grip * 0.95f;
            e->alpha = e->torque * (1.0f - w) / c->inertia + (target - e->omega) / 0.016666668f * 0.2f * w;
            e->omega = e->omega + e->alpha * 0.016666668f;
            e->rpm = e->omega * 60.0f / 6.2831855f + c->idleRpm;
            e->wheelForce = e->force * e->clutch;
            SetAxle(e, c);
        } else {
            e->wheelForce = 0.0f;
            e->alpha = e->torque / (c->inertia + 0.03f);
            e->omega = (e->rpm - c->idleRpm) / 60.0f * 6.2831855f + e->alpha * 0.016666668f;
            e->rpm = e->omega * 60.0f / 6.2831855f + c->idleRpm;
            SetAxle(e, c);
        }
    } else {
        e->wheelForce = 0.0f;
        if (e->mode == 2) {
            if (e->wheelForce < e->torque)
                e->alpha = e->torque / (c->inertia * 0.2f);
            else
                e->alpha = e->torque / (c->inertia * 0.7f);
        } else {
            e->alpha = e->torque / c->inertia;
        }
        e->omega = (e->rpm - c->idleRpm) / 60.0f * 6.2831855f + e->alpha * 0.016666668f;
        e->rpm = e->omega * 60.0f / 6.2831855f + c->idleRpm;
        SetAxle(e, c);
    }

    if (e->rpm > limit) {
        e->rpm = limit;
        e->omega = (limit - c->idleRpm) / 60.0f * 6.2831855f;
    }
    if (e->rpm < c->idleRpm)
        e->rpm = c->idleRpm;
    CarEngineStepBackfire((Obj *)e, last);
    e->tach = e->rpm * c->tachScale;
}

/* @implements 0x0bc138 us CarEngineStepBackfire
   WHAT IT DOES: the per-frame ramp of the state record: while the mode gate holds, it tracks
   the lateral offset, accumulates a clamped step into word 43, and counts word 42 down to
   zero, raising word 41 every eighth step.
   HOW: the curve scale times the span is read before the gate (retail hoists it into the
   first block); the 10.0 overflow arm clears word 43 with an integer store so the zero
   register is not live across it and the clamp reuses it; the count is decremented into a
   separate local (a pseudo local to its block takes v1 and the loaded count v0) and the
   eighth-step test is written `<= 0` (retail's blez).
   WAITS: no
   entry: o state record, x lateral offset; exit: none, writes words 41 to 44 */
extern "C" void CarEngineStepBackfire(Obj *o, float x) {
    Curve *c = (Curve *)o->w[0].p;
    float k = c->w[31].f * o->w[35].f;
    o->w[41].i = 0;
    if (o->w[7].f < 0.001f) {
        float t = k - 2000.0f;
        if (t < o->w[10].f && o->w[2].i != 1) {
            float e = x - o->w[10].f;
            if (e < 0.0f) {
                o->w[43].f = 0.0f;
                o->w[44].f = 0.0f;
            } else {
                float r = e - o->w[44].f;
                float g = 0.0f;
                if (0.0f < r) g = r;
                float s = o->w[43].f + g;
                o->w[43].f = s;
                if (10.0f < s) {
                    o->w[43].i = 0;
                    o->w[42].i += 7;
                }
                o->w[44].f = e;
            }
        }
    } else {
        o->w[42].i = 0;
        o->w[43].f = 0.0f;
        o->w[44].f = 0.0f;
    }
    int v = o->w[42].i;
    if (v > 0) {
        int n = v - 1;
        o->w[42].i = n;
        if ((n & 7) <= 0) o->w[41].i = 1;
    }
}

/* @implements 0x0bc240 us CarEngineStepTurboPressure
   WHAT IT DOES: Moves the smoothed pair at +144 and +148 (a value and its speed, like a spring)
   towards a target made from the torque in reserve and from a counter that runs up to seven
   while the count is above zero and no shift is on.
   HOW: the counter is held at seven (the earlier draft held it at seven or more); the reserve
   becomes a share between 0 and 1 with a round end, blended with the counter's share.
   WAITS: no
   entry: e, count; exit: none */
extern "C" void CarEngineStepTurboPressure(Engine *e, int count)
{
    if (e->shift != GEAR_IN)
        count = 0;
    if (count > 0) {
        float held = e->throttleHeld + 1.0f;
        e->throttleHeld = held < 7.0f ? held : 7.0f;
    } else {
        e->throttleHeld = 0.0f;
    }

    float share;
    float pull = CarEngineTorqueAt(e, e->rpm) - (float)(7 - count) * 15.0f;
    if (pull > 0.0f) {
        pull = pull / e->boostTorqueSpan;
        share = 1.0f;
        if (pull > share)
            pull = share;
        pull = share - pull;
        pull = share - pull * pull;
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

/* @implements 0x0bc3e0 us CarSpeedCurveFollow
   WHAT IT DOES: Runs the gearbox of a car whose speed is given (a car driven by another console):
   the engine's speed follows from the wheel's in the current gear, the gear goes up at its
   shift point and down as ComcarEngineStepGear has it, and the engine's speed and the tachometer are set
   from the new gear.
   HOW: the gear is first read for the engine's speed and kept from there; the rest as ComcarEngineStepGear.
   WAITS: no
   entry: e, speed, a (both in units of 0.32); exit: none */
extern "C" void CarSpeedCurveFollow(Engine *e, float speed, float a)
{
    EngineSpec *c = e->spec;

    float omega, rpm, lower;

    e->wheelSpeed = speed / 0.32f;
    e->wheelAccel = a / 0.32f;
    omega = e->wheelSpeed * (c->ratio[e->gear] * c->finalRatio);
    rpm = omega * 60.0f / 6.2831855f + c->idleRpm;
    int old = e->gear;
    if (e->shift != GEAR_IN) {
        if (e->mode == 2) {
            e->shift = GEAR_IN;
        } else {
            e->shiftTime--;
            if (e->shiftTime <= 0) {
                e->shift = GEAR_IN;
                e->clutch = 1.0f;
            } else if (e->shiftTime < 11 && e->shift == GEAR_SYNC) {
                e->shift = GEAR_IN;
            }
        }
    } else if (e->clutch > 0.0f) {
        if (e->pedal > 0.01f) {
            if (rpm >= c->upRpm[old]) {
                e->gear = old + 1;
            } else if (old > 0) {
                omega = e->wheelSpeed * (c->ratio[old - 1] * c->finalRatio);
                lower = omega * 60.0f / 6.2831855f + c->idleRpm;
                float torque = CarEngineTorqueAt(e, rpm);
                if (lower < c->upRpm[e->gear] - 500.0f) {
                    if (CarEngineTorqueAt(e, rpm) < torque)
                        e->gear--;
                }
            }
        }
        if (old == e->gear) {
            if (rpm <= c->downRpm) {
                e->gear = old - 1;
            } else if (old > 0) {
                omega = e->axleSpeed * (c->ratio[old - 1] * c->finalRatio);
                lower = omega * 60.0f / 6.2831855f + c->idleRpm;
                float torque = CarEngineTorqueAt(e, lower);
                if (lower < c->upRpm[e->gear] - 500.0f) {
                    if (CarEngineTorqueAt(e, rpm) < torque)
                        e->gear--;
                }
            }
        }
    }
    if (e->gear > c->gears - 1)
        e->gear = c->gears - 1;
    if (e->gear < 0)
        e->gear = 0;
    if (old != e->gear) {
        e->shift = GEAR_UP;
        if (e->gear < old)
            e->shift = GEAR_DOWN;
        e->shiftTime = 12;
        e->clutch = 0.0f;
    }
    omega = e->wheelSpeed * (c->ratio[e->gear] * c->finalRatio);
    e->rpm = omega * 60.0f / 6.2831855f + c->idleRpm;
    e->tach = e->rpm * c->tachScale;
}
