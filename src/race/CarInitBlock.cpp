/* Car state block, second object file (retail 0x0bc714 to 0x0bd328). The car block is 1500
   bytes: four 368-byte units (a tyre or axle record each) followed by seven words that hold
   the block's angle values. The block set-up clears every unit and the tail; the unit set-up
   clears its words and stores normalised angles; the last functions in the file are small
   helpers on a unit (an empty routine, a copy of zero, a blend, and a per-frame limit update). */

union W {
    int i;
    unsigned int u;
    float f;
    void *p;
};

/* One 368-byte unit (92 words). */
struct Unit {
    W w[92];
};

/* The car block: four units, then seven words. */
struct CarBlock {
    Unit u[4];
    W tail[7];
};

/* The limit record a unit points at (word 13 of the unit). */
struct Lim {
    W w[8];
};

/* Clears three consecutive words (a counted loop in retail). */
static inline void zero3(W *p) {
    int n = 2;
    do {
        n--;
        p->i = 0;
        p++;
    } while (n != -1);
}

extern "C" {
void *memset(void *d, int c, unsigned int n);
void WrapAngleSplitTurn(float *p);
float f_0bd210(float x, Unit *u);
float AngleDifference(float a, float b);
float f_09a9dc(float a, float b);
void f_09ff44(void *m);
void f_0a082c(void *m, int a, int b, int c);
void Vec3TransformBankE100(float *out, void *m, void *u);
void Vec3TransformM100(float *out, void *m, void *u);
void Vec3ScaleInl(float *out, float *in, float k);
float sqrtf(float);
}

/* The work record the wheel set-up fills (word k at byte offset 4k). */
struct Work {
    W w[160];
};
extern Work *D_2456d0;

/* An angle, zero by default, wrapped by WrapAngleSplitTurn when made from a value (the same
   class as RidgeCarBase's). */
union FloatBits {
    float f;
    int i;
};
struct Angle {
    FloatBits v;
    Angle() { v.f = 0.0f; }
    Angle(float x)
    {
        v.f = x;
        WrapAngleSplitTurn(&v.f);
    }
};

/* Three angles and a pad word, built from three values (RidgeCarBase's Rot3). The pad word
   is not an int: its zero store must not share an alias set with the angles' union, or
   sched2 keeps it behind the last angle's load and issues lw ra first (retail stores it
   first). Nothing reads it, so its real type is not known; long is one that fits. */
struct Rot3 {
    Angle a[3];
    long w;
    Rot3(float x, float y, float z)
    {
        a[0] = Angle(x);
        a[1] = Angle(y);
        a[2] = Angle(z);
        w = 0;
    }
    void Set(Angle x, Angle y, Angle z)
    {
        a[0] = x;
        a[1] = y;
        a[2] = z;
        w = 0;
    }
};

/* One wheel's 368-byte record as its constructor sees it: three angle triples among words
   whose use is not yet known. rot's first angle is the wheel's spin (the steering step adds
   the frame's increment to it) and its second the steering angle. */
struct Wheel {
    W w0[12];
    Rot3 rot;              /* 48 */
    Rot3 rotB;             /* 64 */
    W w20[20];
    Rot3 rotC;             /* 160 */
    W w44[48];
    Wheel();
};

/* The car's wheel block (+8064 in the race car): four wheels, the steering mode, a word, the
   steering angle (RidgeNetcar copies it, as +9544 of the car, to +9768, which RidgeCarBase
   uses for the wheels' yaw), and the body angle triple. */
struct CarWheels {
    Wheel wheel[4];
    int mode;              /* 1472 */
    W m1476;
    W steer;               /* 1480 */
    Rot3 rot;              /* 1484 */
    CarWheels();
    void Reset();
};

/* @implements 0x0bc714 us _ZN9CarWheelsC2Ev
   WHAT IT DOES: constructs the car's wheel block (base-object constructor): each of the four
   wheels, then the body angle triple as three wrapped zero angles and a zero pad word.
   HOW: the wheels are an array member (GCC's counted construction loop); Rot3's angles are
   default-constructed to zero, then each is assigned a wrapped temporary (copied through an
   integer register).
   WAITS: no
   entry: this; exit: the wheels and rot set up */
/* @implements 0x0bc7cc us _ZN9CarWheelsC1Ev
   WHAT IT DOES: the complete-object constructor, the same code as the base-object one. */
CarWheels::CarWheels() : rot(0.0f, 0.0f, 0.0f)
{
}

/* @implements 0x0bc884 us f_0bc884
   WHAT IT DOES: an empty routine (returns at once). */
extern "C" void f_0bc884(void) {}

/* @implements 0x0bc88c us f_0bc88c
   WHAT IT DOES: an empty routine (returns at once). */
extern "C" void f_0bc88c(void) {}

/* @implements 0x0bc894 us _ZN9CarWheels5ResetEv
   WHAT IT DOES: resets the wheel block: clears each wheel record, zeroes the steering angle,
   the mode and the next word, and sets the body angle triple to the wrapped steering angle
   (zero) three times.
   HOW: the steering word is zeroed as an int and read back as a float (no forwarding across
   the mode change, so it is reloaded); the triple is set through Rot3::Set with three Angle
   temporaries (RidgeCarBase's Euler::Set).
   WAITS: no
   entry: this; exit: wheels cleared, mode, m1476, steer zero, rot reset */
void CarWheels::Reset()
{
    memset(&wheel[0], 0, sizeof(Wheel));
    memset(&wheel[1], 0, sizeof(Wheel));
    memset(&wheel[2], 0, sizeof(Wheel));
    memset(&wheel[3], 0, sizeof(Wheel));
    steer.i = 0;
    float z = steer.f;
    mode = 0;
    m1476.i = 0;
    rot.Set(Angle(z), Angle(z), Angle(z));
}

/* @implements 0x0bd064 us f_0bd064
   WHAT IT DOES: an empty routine (returns at once). */
extern "C" void f_0bd064(void) {}

/* @implements 0x0bd06c us _ZN5WheelC1Ev
   WHAT IT DOES: constructs one wheel record: its three angle triples, each three wrapped zero
   angles and a zero pad word.
   WAITS: no
   entry: this; exit: rot, rotB, rotC set up */
Wheel::Wheel() : rot(0.0f, 0.0f, 0.0f), rotB(0.0f, 0.0f, 0.0f), rotC(0.0f, 0.0f, 0.0f)
{
}

/* @implements 0x0bd1bc us f_0bd1bc
   WHAT IT DOES: an empty routine (returns at once). */
extern "C" void f_0bd1bc(void) {}

/* @implements 0x0bd1c4 us f_0bd1c4
   WHAT IT DOES: an empty routine (returns at once). */
extern "C" void f_0bd1c4(void) {}

/* @implements 0x0bd1cc us f_0bd1cc
   WHAT IT DOES: an empty routine (returns at once). */
extern "C" void f_0bd1cc(void) {}

/* @implements 0x0bd1d4 us f_0bd1d4
   WHAT IT DOES: an empty routine (returns at once). */
extern "C" void f_0bd1d4(void) {}

/* @implements 0x0bd1dc us f_0bd1dc
   WHAT IT DOES: zeroes the unit's first word and copies that zero float into the other
   words of the unit that hold its output values. */
extern "C" void f_0bd1dc(Unit *u) {
    u->w[0].i = 0;
    float z = u->w[0].f;
    u->w[12].f = z;
    u->w[3].f = z;
    u->w[2].f = z;
    u->w[6].f = z;
    u->w[7].f = z;
    u->w[9].f = z;
    u->w[8].f = z;
    u->w[10].f = z;
    u->w[11].f = z;
    u->w[1].f = z;
}

/* @implements 0x0bd210 us f_0bd210
   WHAT IT DOES: blends the argument toward the unit's second word: t = m4 * (1 - x) + x,
   and returns t times the unit's first word. */
extern "C" float f_0bd210(float x, Unit *u) {
    float t = u->w[1].f * (1.0f - x) + x;
    return t * u->w[0].f;
}

/* @draft 0x0bd234 us f_0bd234
   WHAT IT DOES: clamps the input to the limit record's first value, sets the unit's first and
   second outputs from it, blends the unit's angle with the second argument, and derives the
   unit's remaining outputs from the limit record's third value.
   Remaining difference (14 words, tail only): the w1 block as `if (x < l->w[1].f)` with the
   limit re-read (retail reloads it after the w0 store) and the zero store in the else fixed
   the layout. Left: retail keeps -r in f3 and r/60 in f2 (ours f2/f1), divisors reload into
   f1, and the w6 store comes after the w8 store and the second divisor load. */
extern "C" void f_0bd234(Unit *s, float x, float y) {
    Lim *l = (Lim *)s->w[13].p;
    float lim = l->w[1].f;
    float xc = x < lim ? x : lim;
    s->w[0].f = xc * 0.2f * 0.01666666753590107f;
    if (x < l->w[1].f) {
        float q = x / l->w[1].f;
        float d = 1.0f - q;
        s->w[1].f = d * d;
    } else {
        s->w[1].i = 0;
    }
    float v;
    if (0.0f < y) {
        v = l->w[2].f + l->w[6].f * y;
    } else {
        v = l->w[2].f;
    }
    float r = f_0bd210(v, s);
    s->w[2].f = r;
    float nr = -r;
    float a = r * 0.01666666753590107f;
    s->w[3].f = nr;
    float b = nr * 0.01666666753590107f;
    a = a / l->w[3].f;
    s->w[8].f = a;
    s->w[6].f = r;
    b = b / l->w[3].f;
    s->w[9].f = b;
}

/* @draft 0x0bc954 us f_0bc954
   WHAT IT DOES: applies one frame of steering input to the car block. The two inputs are scaled
   by 1/60; depending on the block's mode (word 368 of the tail) they are routed to the front
   pair (units 0 and 1) and the rear pair (units 2 and 3) as angle increments, dead-zoned at
   0.005 and normalised. Three further inputs are clamped to a steering angle, which is
   stepped through the angle helper AngleDifference and stored, normalised, in the tail and in the
   word 13 of units 0 and 1.
   Remaining difference: 179/190 words differ, first at +0x8; size 732 vs 760 (first transcription, not yet iterated). */
extern "C" void f_0bc954(CarBlock *b, float a, float bb, float c, float d, float e, float g, float h) {
    a = a * 0.016666668f;
    bb = bb * 0.016666668f;
    float zero = 0.0f;
    float f20, f21;
    int mode = b->tail[0].i;
    if (mode == 1) {
        if (zero < c) {
            f20 = a;
            if (h < zero) f20 = -bb;
            else f20 = bb;
        } else {
            f20 = a;
        }
        f21 = a;
    } else if (mode == 3) {
        if (zero < c) {
            f21 = bb;
            if (h < zero) f21 = -bb;
            f20 = f21;
        } else {
            f21 = a;
            f20 = f21;
        }
    } else {
        f20 = a;
        if (zero < c) {
            f21 = bb;
            if (h < zero) f21 = -bb;
        } else {
            f21 = a;
        }
    }
    f20 = f20 / b->u[0].w[34].f;
    f21 = f21 / b->u[2].w[34].f;
    {
        float m = f20 < zero ? -f20 : f20;
        if (m < 0.005f) f20 = zero;
        m = f21 < zero ? -f21 : f21;
        if (m < 0.005f) f21 = zero;
    }
    b->u[0].w[12].f = b->u[0].w[12].f + f20;
    WrapAngleSplitTurn(&b->u[0].w[12].f);
    b->u[1].w[12].f = b->u[1].w[12].f + f20;
    WrapAngleSplitTurn(&b->u[1].w[12].f);
    b->u[2].w[12].f = b->u[2].w[12].f + f21;
    WrapAngleSplitTurn(&b->u[2].w[12].f);
    b->u[3].w[12].f = b->u[3].w[12].f + f21;
    WrapAngleSplitTurn(&b->u[3].w[12].f);
    float ang = d < zero ? -d : d;
    if (e < 0.15f) ang = zero;
    float lim = (g < zero ? -g : g) * 15.0f;
    if (ang < lim) ang = lim;
    if (0.6108653f < ang) ang = 0.6108653f;
    int small = 0;
    if (ang < 0.0349066f) small = 1;
    if (g < zero) ang = -ang;
    float st = AngleDifference(ang, b->tail[2].f);
    float step;
    if (small != 0) step = st * 5.0f;
    else step = st + st;
    b->tail[2].f = b->tail[2].f + step * 0.016666668f;
    float t0 = b->tail[2].f;
    WrapAngleSplitTurn(&t0);
    b->u[0].w[13].f = t0;
    float t1 = b->tail[2].f;
    WrapAngleSplitTurn(&t1);
    b->u[1].w[13].f = t1;
}

/* @draft 0x0bcc4c us f_0bcc4c
   WHAT IT DOES: derives the car block's wheel orientation from a 4-word direction vector and a
   scale. It stores the vector in the work record, computes the two direction angles (with
   the length of its y/z part), builds the wheel matrix and writes a rotated quad into each of
   the four units, derives the front and rear weight splits from the unit flags, and then
   scales and writes the per-unit contact vectors and clears the force words.
   Remaining difference: 258/262 words differ, first at +0x4; size 1028 vs 1048; bad refs: +0x7c: refers to 0x99b98, retail 0x9a9dc; +0x124: refers to 0xa6bf4, retail 0xa082c (first transcription, not yet iterated). */
extern "C" void f_0bcc4c(CarBlock *b, float x, float *v) {
    Work *wk = D_2456d0;
    float sv[4];
    float l[4];
    float tmp;
    sv[0] = v[0];
    sv[1] = v[1];
    sv[2] = v[2];
    sv[3] = v[3];
    wk->w[4].f = sv[0];
    wk->w[5].f = sv[1];
    wk->w[6].f = sv[2];
    wk->w[7].f = sv[3];
    tmp = -f_09a9dc(wk->w[6].f, wk->w[5].f);
    WrapAngleSplitTurn(&tmp);
    b->tail[3].f = tmp;
    float len = sqrtf(wk->w[5].f * wk->w[5].f + wk->w[6].f * wk->w[6].f);
    wk->w[140].f = len;
    tmp = -f_09a9dc(wk->w[4].f, len);
    WrapAngleSplitTurn(&tmp);
    b->tail[5].f = tmp;
    f_09ff44(&wk->w[76]);
    f_0a082c(&wk->w[76], b->tail[3].i, 1, 2);
    f_0a082c(&wk->w[76], b->tail[5].i, 0, 1);
    {
        Unit *u = b->u;
        for (int n = 3; n >= 0; n--) {
            Vec3TransformBankE100(l, &wk->w[76], &u->w[4]);
            u->w[8].f = l[0];
            u->w[9].f = l[1];
            u->w[10].f = l[2];
            u->w[11].f = l[3];
            u++;
        }
    }
    float s = b->u[0].w[10].f + b->u[1].w[10].f;
    if (s < 0.0f) s = -s;
    wk->w[124].f = s;
    float r = b->u[2].w[10].f + b->u[3].w[10].f;
    if (r < 0.0f) r = -r;
    wk->w[125].f = r;
    float fr = r / (s + r);
    wk->w[128].f = fr;
    wk->w[129].f = 1.0f - fr;
    s = b->u[0].w[8].f + b->u[2].w[8].f;
    if (s < 0.0f) s = -s;
    wk->w[126].f = s;
    r = b->u[1].w[8].f + b->u[3].w[8].f;
    if (r < 0.0f) r = -r;
    wk->w[127].f = r;
    fr = r / (s + r);
    wk->w[130].f = fr;
    wk->w[131].f = 1.0f - fr;
    if (b->u[0].w[32].i == 0 && b->u[1].w[32].i == 0) {
        wk->w[128].f = 0.0f;
        wk->w[129].f = 1.0f;
    } else if (b->u[2].w[32].i == 0 && b->u[3].w[32].i == 0) {
        wk->w[129].f = 0.0f;
        wk->w[128].f = 1.0f;
    }
    if (b->u[0].w[32].i != 0) {
        if (b->u[1].w[32].i != 0) {
            wk->w[132].f = wk->w[128].f * wk->w[130].f;
            wk->w[133].f = wk->w[128].f * wk->w[131].f;
        } else {
            wk->w[132].f = wk->w[128].f;
            wk->w[133].i = 0;
        }
    } else {
        wk->w[132].i = 0;
        wk->w[133].f = wk->w[128].f;
    }
    if (b->u[2].w[32].i != 0) {
        if (b->u[3].w[32].i != 0) {
            wk->w[134].f = wk->w[129].f * wk->w[130].f;
            wk->w[135].f = wk->w[129].f * wk->w[131].f;
        } else {
            wk->w[134].f = wk->w[129].f;
            wk->w[135].i = 0;
        }
    } else {
        wk->w[134].i = 0;
        wk->w[135].f = wk->w[129].f;
    }
    x = -x;
    {
        Unit *u = b->u;
        float *k = &wk->w[132].f;
        for (int n = 3; n >= 0; n--) {
            Vec3ScaleInl(l, sv, x * *k);
            k++;
            u->w[20].f = l[0];
            u->w[21].f = l[1];
            u->w[22].f = l[2];
            u->w[23].f = l[3];
            u++;
        }
    }
    {
        Unit *u = b->u;
        for (int n = 3; n >= 0; n--) {
            u->w[28].i = 0;
            u->w[29].i = 0;
            u->w[30].i = 0;
            u->w[31].i = 0;
            Vec3TransformBankE100(l, &u->w[56], &u->w[20]);
            wk->w[12].f = l[0];
            wk->w[13].f = l[1];
            wk->w[14].f = l[2];
            wk->w[14].i = 0;
            wk->w[15].f = l[3];
            wk->w[12].i = 0;
            Vec3TransformM100(l, &u->w[56], &wk->w[12]);
            u->w[24].f = l[0];
            u->w[25].f = l[1];
            u->w[26].f = l[2];
            u->w[27].f = l[3];
            if (u->w[32].i != 0) {
                u->w[28].f = l[0];
                u->w[29].f = l[1];
                u->w[30].f = l[2];
                u->w[31].f = l[3];
            }
            u++;
        }
    }
}
