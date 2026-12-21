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
    int m0;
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
    int m32;
    float m36;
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
    int m84;
    float wheelSpeed;       /* 88 */
    int m92;
    float m96;
    int m100[2];
    float slip;             /* 108: how fast the wheel gains on the axle */
    int m112[5];
    int mode;               /* 132 */
    int m136;
    float scale;            /* 140: stretches the torque curve */
    float m144;
    float m148;
    float m152;
    float m156;
    float m160;
};

extern "C" {
float f_0bbc1c(float rpm, Engine *e);
void f_0bc138(Obj *o, float x);
void f_0bb480(Engine *e, int up, int down, int state);
void f_0bb840(Engine *e, int up, int down, int state);
void f_0bc3e0(Engine *e, float speed, float a);
void f_0bbcb0(Engine *e, int locked, float a, float b);
}

/* The engine's speed (rpm) when the wheel turns at this speed in the gear below. */
#define RPM_IN(c, speed, r) \
    ((speed) * ((r) * (c)->finalRatio) * 60.0f / 6.2831855f + (c)->idleRpm)

/* @draft 0x0bb480 us f_0bb480
   WHAT IT DOES: Chooses the gear for a frame. During a shift it closes the clutch once the wheel
   and the engine turn at nearly the same speed (or have passed each other in the direction of
   the shift), and ends the shift when its time runs out. Otherwise the gear goes up or down on
   request with the manual gearbox; with the automatic one it goes up at the gear's shift
   point and down when the lower gear would pull harder. A new gear starts a shift: clutch
   open, twelve frames.
   WAITS: no
   entry: e, up, down requests, state (4: driving); exit: none
   Remaining difference: 976 of 960 bytes, 183 of 244 words; the cause was not looked for. */
extern "C" void f_0bb480(Engine *e, int up, int down, int state)
{
    int old = e->gear;
    EngineSpec *c = e->spec;

    if (e->shift != GEAR_IN) {
        if (e->mode == 2) {
            e->shift = GEAR_IN;
        } else {
            float d = (e->wheelSpeed - e->axleSpeed) / (e->scale * 0.016666668f);
            if ((d < 0.0f ? -d : d) < 20.0f) {
                e->shift = GEAR_SYNC;
                e->clutch = 1.0f;
            }
            if (e->shift == GEAR_UP ? -20.0f < d : d < 20.0f) {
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
        if (e->manual) {
            if (up)
                e->gear = old + 1;
            else if (down)
                e->gear = old - 1;
        } else if (0.0f < e->clutch) {
            if (0.01f < e->m36) {
                if (c->upRpm[old] <= e->rpm) {
                    if (state == 4 && -1500.0f < e->slip && 0.95f < e->grip)
                        e->gear = old + 1;
                } else if (old > 0) {
                    float lower = RPM_IN(c, e->axleSpeed, c->ratio[old - 1]);
                    float torque = f_0bbc1c(e->rpm, e);
                    if (lower < c->upRpm[e->gear] - 500.0f) {
                        if (f_0bbc1c(e->rpm, e) < torque)
                            e->gear--;
                    }
                }
            }
            if (old == e->gear) {
                if (e->rpm <= c->downRpm) {
                    e->gear = old - 1;
                } else if (old > 0) {
                    float lower = RPM_IN(c, e->axleSpeed, c->ratio[old - 1]);
                    float torque = f_0bbc1c(lower, e);
                    if (lower < c->upRpm[e->gear] - 500.0f) {
                        if (f_0bbc1c(e->rpm, e) < torque)
                            e->gear--;
                    }
                }
            }
        }
        if (c->gears - 1 < e->gear)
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

/* @draft 0x0bb840 us f_0bb840
   WHAT IT DOES: Chooses the gear as f_0bb480 does, with other rules for the automatic gearbox: the
   grip is asked for the second look down instead of the way up, and a car below the lowest
   shift point goes down at once.
   WAITS: no
   entry: e, up, down requests, state (4: driving); exit: none
   Remaining difference: 1004 of 988 bytes, 189 of 251 words; the cause was not looked for. */
extern "C" void f_0bb840(Engine *e, int up, int down, int state)
{
    int old = e->gear;
    EngineSpec *c = e->spec;

    if (e->shift != GEAR_IN) {
        if (e->mode == 2) {
            e->shift = GEAR_IN;
        } else {
            float d = (e->wheelSpeed - e->axleSpeed) / (e->scale * 0.016666668f);
            if ((d < 0.0f ? -d : d) < 20.0f) {
                e->shift = GEAR_SYNC;
                e->clutch = 1.0f;
            }
            if (e->shift == GEAR_UP ? -20.0f < d : d < 20.0f) {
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
        if (e->manual) {
            if (up)
                e->gear = old + 1;
            else if (down)
                e->gear = old - 1;
        } else if (0.0f < e->clutch) {
            if (0.01f < e->m36) {
                if (c->upRpm[old] <= e->rpm) {
                    if (state == 4 && -1500.0f < e->slip)
                        e->gear = old + 1;
                } else if (e->rpm <= c->downRpm) {
                    e->gear = old - 1;
                } else if (old > 0) {
                    float lower = RPM_IN(c, e->axleSpeed, c->ratio[old - 1]);
                    float torque = f_0bbc1c(e->rpm, e);
                    if (lower < c->upRpm[e->gear] - 500.0f) {
                        if (f_0bbc1c(e->rpm, e) < torque)
                            e->gear--;
                    }
                }
            }
            if (old == e->gear && 0.95f < e->grip) {
                if (e->rpm <= c->downRpm) {
                    e->gear = old - 1;
                } else if (old > 0) {
                    float lower = RPM_IN(c, e->axleSpeed, c->ratio[old - 1]);
                    float torque = f_0bbc1c(lower, e);
                    if (lower < c->upRpm[e->gear] - 500.0f) {
                        if (f_0bbc1c(e->rpm, e) < torque)
                            e->gear--;
                    }
                }
            }
        }
        if (c->gears - 1 < e->gear)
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

/* @draft 0x0bbc1c us f_0bbc1c
   WHAT IT DOES: Returns the engine's torque at the given speed: finds the first point of the
   torque curve at or above it (the curve is stretched by the engine's scale) and goes back
   from there towards the point before by the engine's own speed.
   Remaining difference: FP register numbering (retail puts the 500.0 constant in $f1 and the
   engine's stretched speed in $f2; here they are swapped). A for loop with the point before
   worked out after it graded worse (140 of 148 bytes). The point before is torque[j] (retail
   loads it from 4(v0)); the earlier draft read one entry too low.
   WAITS: no
   entry: rpm, e; exit: the torque times the scale */
extern "C" float f_0bbc1c(float rpm, Engine *e)
{
    float scale = e->scale;
    float speed = e->rpm;
    float wanted = rpm / scale;
    EngineSpec *c = e->spec;
    float at = speed / scale;
    int i = 0, j;
    float end;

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
    float d = end - at;
    before = before - here;
    before = before * d;
    before = before / 500.0f;
    here = here + before;
    return here * scale;
}

/* Sets the axle's speed from the engine's and works out the slip of the wheel. */
static inline void SetAxle(Engine *e, const EngineSpec *c)
{
    e->axleSpeed = e->omega / (c->ratio[e->gear] * c->finalRatio);
    e->slip = (e->wheelSpeed - e->axleSpeed) / 0.016666668f;
}

/* @draft 0x0bbcb0 us f_0bbcb0
   WHAT IT DOES: Runs the engine for a frame. The torque is the curve's (none at the speed limit)
   times the gas, less the engine's drag when it is off the gas or over the limit. With the
   clutch closed the wheel's speed pulls the engine along (or, when not locked, the engine only
   turns itself); with it open the engine runs free. The engine's speed is then kept between
   idle and the limit, the limiter f_0bc138 is run and the tachometer set.
   WAITS: no
   entry: e, locked, a (slip angle), b (speed); exit: none
   Remaining difference: 1172 of 1160 bytes, 222 of 293 words; the cause was not looked for. */
extern "C" void f_0bbcb0(Engine *e, int locked, float a, float b)
{
    EngineSpec *c = e->spec;
    float last = e->rpm;
    float limit = c->maxRpm * e->scale;

    e->torque = e->curveTorque = f_0bbc1c(last, e);
    float now = e->rpm;
    if (limit <= e->rpm)
        e->torque = 0.0f;
    if (0.0f < e->rpm && (e->gas < 0.01f || limit <= e->rpm)) {
        e->dragTorque = -((e->rpm - c->idleRpm) * 0.003f * c->drag);
        if (b < 20.0f)
            e->dragTorque = e->dragTorque * (b * 0.025f + (1.0f - e->clutch * 0.5f) * 0.5f);
        if (1.0f < b) {
            if (1.5707964f < (a < 0.0f ? -a : a))
                e->dragTorque = -e->dragTorque;
        }
    } else {
        e->dragTorque = 0.0f;
    }

    e->torque = e->torque * e->gas + e->dragTorque;
    e->driveTorque = e->torque * c->ratio[e->gear] * c->finalRatio;
    e->force = e->driveTorque * 9.8f * 3.125f;
    if (0.1f < e->clutch) {
        float target = e->wheelSpeed * (c->ratio[e->gear] * c->finalRatio);
        e->wheelForce = e->force;
        if (locked) {
            float w = e->clutch * e->grip * 0.95f;
            e->alpha = e->torque * (1.0f - w) / c->inertia + (target - e->omega) / 0.016666668f * 0.2f * w;
            e->omega = e->omega + e->alpha * 0.016666668f;
            e->wheelForce = e->force * e->clutch;
            e->rpm = e->omega * 60.0f / 6.2831855f + c->idleRpm;
            SetAxle(e, c);
        } else {
            e->wheelForce = 0.0f;
            e->alpha = e->torque / (c->inertia + 0.03f);
            e->omega = (now - c->idleRpm) / 60.0f * 6.2831855f + e->alpha * 0.016666668f;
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
        e->omega = (now - c->idleRpm) / 60.0f * 6.2831855f + e->alpha * 0.016666668f;
        e->rpm = e->omega * 60.0f / 6.2831855f + c->idleRpm;
        SetAxle(e, c);
    }

    if (limit < e->rpm) {
        e->rpm = limit;
        e->omega = (limit - c->idleRpm) / 60.0f * 6.2831855f;
    }
    if (e->rpm < c->idleRpm)
        e->rpm = c->idleRpm;
    f_0bc138((Obj *)e, last);
    e->tach = e->rpm * c->tachScale;
}

/* @implements 0x0bc138 us f_0bc138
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
extern "C" void f_0bc138(Obj *o, float x) {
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

/* @draft 0x0bc240 us f_0bc240
   WHAT IT DOES: Moves the smoothed pair at +144 and +148 (a value and its speed, like a spring)
   towards a target made from the torque in reserve and from a counter that runs up to seven
   while the count is above zero and no shift is on.
   REMAINING: registers only when last graded: retail has e in s0 and the count in s1, global
   allocation here ranks the count first (4000 against 3964). The count's `if` form gives
   retail's mask, and the blend is written once per arm for retail's constant loads.
   WAITS: no
   entry: e, count; exit: none */
extern "C" void f_0bc240(Engine *e, int count)
{
    if (e->shift != GEAR_IN)
        count = 0;
    if (count > 0) {
        float n = e->m156 + 1.0f;
        if (n < 7.0f)
            n = 7.0f;
        e->m156 = n;
    } else {
        e->m156 = 0.0f;
    }
    float spare = f_0bbc1c(e->rpm, e) - (7 - count) * 15.0f;
    float pull;
    if (0.0f < spare) {
        pull = spare / e->m152;
        if (1.0f < pull)
            pull = 1.0f;
        pull = 1.0f - pull;
        pull = 1.0f - pull * pull;
    } else {
        pull = spare * 0.6f / e->m152;
    }
    float held = (e->m156 / 7.0f - 0.5f) * 2.0f;
    float to;
    if (0.0f < held)
        to = pull * 0.3f + held * 0.7f;
    else
        to = pull * 0.3f + held * 0.49f;
    if (0.0f < to)
        to *= e->m160;
    float v = e->m148 + (to - e->m144) * 0.24f;
    v = v - v * 0.3f;
    e->m148 = v;
    e->m144 = e->m144 + v;
}

/* @draft 0x0bc3e0 us f_0bc3e0
   WHAT IT DOES: Runs the gearbox of a car whose speed is given (a car driven by another console):
   the engine's speed follows from the wheel's in the current gear, the gear goes up at its
   shift point and down as f_0bb480 has it, and the engine's speed and the tachometer are set
   from the new gear.
   WAITS: no
   entry: e, speed, a (both in units of 0.32); exit: none
   Remaining difference: 816 of 820 bytes, 50 of 205 words; the cause was not looked for. */
extern "C" void f_0bc3e0(Engine *e, float speed, float a)
{
    int old = e->gear;
    EngineSpec *c = e->spec;

    e->wheelSpeed = speed / 0.32f;
    e->m96 = a / 0.32f;
    float rpm = RPM_IN(c, e->wheelSpeed, c->ratio[old]);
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
    } else if (0.0f < e->clutch) {
        if (0.01f < e->m36) {
            if (c->upRpm[old] <= rpm) {
                e->gear = old + 1;
            } else if (old > 0) {
                float lower = RPM_IN(c, e->wheelSpeed, c->ratio[old - 1]);
                float torque = f_0bbc1c(rpm, e);
                if (lower < c->upRpm[e->gear] - 500.0f) {
                    if (f_0bbc1c(rpm, e) < torque)
                        e->gear--;
                }
            }
        }
        if (old == e->gear) {
            if (rpm <= c->downRpm) {
                e->gear = old - 1;
            } else if (old > 0) {
                float lower = RPM_IN(c, e->axleSpeed, c->ratio[old - 1]);
                float torque = f_0bbc1c(lower, e);
                if (lower < c->upRpm[e->gear] - 500.0f) {
                    if (f_0bbc1c(rpm, e) < torque)
                        e->gear--;
                }
            }
        }
    }
    if (c->gears - 1 < e->gear)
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
    e->rpm = RPM_IN(c, e->wheelSpeed, c->ratio[e->gear]);
    e->tach = e->rpm * c->tachScale;
}
