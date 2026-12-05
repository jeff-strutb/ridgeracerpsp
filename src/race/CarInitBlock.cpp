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
float *WrapAngleSplitTurn(float *p); /* returns p (src/system/FastMath.c) */
float f_0bd210(float x, Unit *u);
float AngleDifference(float a, float b);
float Atan2Poly(float y, float x);
float sqrtf(float);
}

/* A 4-word vector (x, y, z and a fourth word the vector unit loads with them). */
struct Vec4 {
    float x, y, z, w;
};

/* The vector unit's 3x4 matrix operand (three rows of four words). */
struct Mat3 {
    float m[3][4];
};

extern "C" {
Vec4 *Vec3TransformBankE100(Vec4 *d, const Mat3 *m, const Vec4 *v);
Vec4 *Vec3TransformM100(Vec4 *d, const Mat3 *m, const Vec4 *v);
Vec4 *Vec3ScaleInl(Vec4 *d, const Vec4 *a, float s);
}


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

/* The 3x4 matrix class of src/system/Matrix34.cpp (only the two members used here). */
struct Mat34 {
    float m[3][4];
    Mat34 &SetIdentity();
    Mat34 &RotatePlane(Angle a, int i, int j);
};

/* The global body record (g_bodyRecord, 1632 bytes); the fields the wheel set-up writes. */
struct Body {
    char p0[16];
    Vec4 down;             /* 16: the weight direction the car is set up with */
    char p32[16];
    Vec4 tmp;              /* 48: scratch vector of the wheel set-up */
    char p64[240];
    Mat34 attitude;        /* 304: built from the body pitch and roll */
    char p352[144];
    float frontSpan;       /* 496: |z of wheel 0 + z of wheel 1| */
    float rearSpan;        /* 500: |z of wheel 2 + z of wheel 3| */
    float span02;          /* 504: |x of wheel 0 + x of wheel 2| */
    float span13;          /* 508: |x of wheel 1 + x of wheel 3| */
    float frontWeight;     /* 512: rearSpan over the sum, the front axle's share */
    float rearWeight;      /* 516 */
    float weight0;         /* 520: span13 over the sum */
    float weight1;         /* 524 */
    float wheelWeight[4];  /* 528: each wheel's share, zero for a wheel off the ground */
    char p544[16];
    float downYZ;          /* 560: length of down's y, z part */
};
extern Body *g_bodyRecord;

/* One wheel's 368-byte record as its constructor sees it: three angle triples among words
   whose use is not yet known. rot's first angle is the wheel's spin (the steering step adds
   the frame's increment to it) and its second the steering angle. */
struct Wheel {
    W w0[4];
    Vec4 mount;            /* 16: the wheel's position in the car, before the body angles */
    Vec4 pos;              /* 32: mount turned by the body angles (CarWheelsSetLoad) */
    Rot3 rot;              /* 48 */
    Rot3 rotB;             /* 64 */
    Vec4 load;             /* 80: the wheel's share of the weight vector, sign flipped */
    Vec4 loadLocal;        /* 96: load through the wheel matrix and back with x and z cleared */
    Vec4 loadContact;      /* 112: loadLocal while the wheel touches, else zero */
    int contact;           /* 128: nonzero while the wheel touches the ground */
    W w33;
    float radius;          /* 136: the per-frame distance over it is the spin increment */
    W w35[5];
    Rot3 rotC;             /* 160 */
    W w44[12];
    Mat3 frame;            /* 224: the wheel's matrix */
    W w68[24];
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

/* @implements 0x0bd234 us f_0bd234
   WHAT IT DOES: clamps the input to the limit record's first value, sets the unit's first and
   second outputs from it, blends the unit's angle with the second argument, and derives the
   unit's remaining outputs from the limit record's third value.
   HOW: the w1 block tests the input against a fresh read of the limit (retail reloads it
   after the w0 store). The w6 store of r follows the second division in source: with r still
   live there, the second divisor load cannot take f0, which gives retail's f1/f2/f3 for the
   divisors, r/60 and -r (local-alloc's call-widened lives).
   WAITS: no
   entry: s, x, y; exit: none */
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
    b = b / l->w[3].f;
    s->w[6].f = r;
    s->w[9].f = b;
}

/* A float's size (the branch form retail uses, not fabsf). */
static inline float Abs(float x)
{
    return x < 0.0f ? -x : x;
}

/* @draft 0x0bc954 us CarBlockApplySteering
   WHAT IT DOES: one frame of wheel spin and steering. The forward velocity and the speed,
   per frame (over 60), give each axle's rolling distance: the driven axle (front in mode 1,
   both in mode 3, rear otherwise) rolls the speed, signed by the direction of travel, when
   the gate is positive; the other rolls the forward velocity. Each distance over the axle's
   wheel radius, dead-zoned at 0.005, is added to the two wheels' spin angles. The steering
   target is the slip angle (zero below a speed of 0.15), at least 15 times the lateral
   value, at most 35 degrees, signed by the lateral value; the steering angle moves toward
   it (twice the difference per second, five times when the target is under 2 degrees) and
   is copied, wrapped, into the front wheels.
   STATUS 2026-12-05: 23/191 words, 764 vs 760 bytes. Two named differences, not settled:
   1. Switch arms: retail's out-of-line blocks are, in order, a shared "rear = forward"
      tail (Lbe0), case 1 (falls into Lbe0 with front in f20), case 3 (sets f21 before the
      dir test, uses bc1f, not bc1fl) and a shared "front = rear" tail (Lc44). Ours puts
      case 1's tail in the delay slot (bc1fl) and is one word larger. Moving
      "rear = forward" after the if in case 1 made it 187/191 (register swap f20/f21 for
      the whole function), so the arm order in source decides which pseudo is born first;
      retail's shape for case 1 and 3 is still unknown.
   2. least = |lateral| * 15 lands in f3 in retail, f0 here (local-alloc, not examined). */
extern "C" void CarBlockApplySteering(CarWheels *w, float forward, float speed, float gate,
                                      float slip, float speed2, float lateral, float dir)
{
    int small = 0;
    forward = forward * 0.016666668f;
    speed = speed * 0.016666668f;
    float front, rear;
    switch (w->mode) {
    case 1:
        rear = forward;
        if (0.0f < gate) {
            if (dir < 0.0f)
                front = -speed;
            else
                front = speed;
        } else
            front = forward;
        break;
    case 2:
    default:
        front = forward;
        if (0.0f < gate) {
            if (dir < 0.0f)
                rear = -speed;
            else
                rear = speed;
        } else
            rear = forward;
        break;
    case 3:
        if (0.0f < gate) {
            if (dir < 0.0f)
                rear = -speed;
            else
                rear = speed;
        } else
            rear = forward;
        front = rear;
        break;
    }
    float zero = 0.0f;
    front = front / w->wheel[0].radius;
    rear = rear / w->wheel[2].radius;
    if (Abs(front) < 0.005f)
        front = zero;
    if (Abs(rear) < 0.005f)
        rear = zero;
    w->wheel[0].rot.a[0].v.f += front;
    WrapAngleSplitTurn(&w->wheel[0].rot.a[0].v.f);
    w->wheel[1].rot.a[0].v.f += front;
    WrapAngleSplitTurn(&w->wheel[1].rot.a[0].v.f);
    w->wheel[2].rot.a[0].v.f += rear;
    WrapAngleSplitTurn(&w->wheel[2].rot.a[0].v.f);
    w->wheel[3].rot.a[0].v.f += rear;
    WrapAngleSplitTurn(&w->wheel[3].rot.a[0].v.f);
    float target = Abs(slip);
    if (speed2 < 0.15f)
        target = zero;
    float least = Abs(lateral) * 15.0f;
    if (target < least)
        target = least;
    if (0.6108653f < target)
        target = 0.6108653f;
    if (target < 0.034906585f)
        small = 1;
    if (lateral < zero)
        target = -target;
    float diff = AngleDifference(target, w->steer.f);
    if (small == 0)
        w->steer.f += (diff + diff) * 0.016666668f;
    else
        w->steer.f += diff * 5.0f * 0.016666668f;
    w->wheel[0].rot.a[1] = Angle(w->steer.f);
    w->wheel[1].rot.a[1] = Angle(w->steer.f);
}

/* @implements 0x0bcc4c us CarWheelsSetLoad
   WHAT IT DOES: sets the wheel block up from the car's weight vector and its scale: keeps the
   vector in the body record, takes the body roll (from its y, z part) and pitch (from x
   against the y, z length) into the block's angle triple, builds the attitude matrix from
   them and turns each wheel's mount point into its position; splits the weight between the
   axles and the sides by the spans of those positions (all to one axle when the other is
   off the ground) and gives each touching wheel its share; then each wheel's load is the
   vector times its share and the negated scale, passed through the wheel matrix and back
   with x and z cleared.
   HOW: the vector is passed by value (a copy in the callee's frame); the angles are wrapped
   Angle temporaries; the vectors move by struct assignment.
   WAITS: no
   entry: w, the weight vector, the scale; exit: none */
extern "C" void CarWheelsSetLoad(CarWheels *w, Vec4 v, float scale)
{
    Body *g = g_bodyRecord;
    Vec4 l;
    g->down = v;
    w->rot.a[0] = Angle(-Atan2Poly(g->down.z, g->down.y));
    g->downYZ = sqrtf(g->down.y * g->down.y + g->down.z * g->down.z);
    w->rot.a[2] = Angle(-Atan2Poly(g->down.x, g->downYZ));
    g->attitude.SetIdentity();
    g->attitude.RotatePlane(w->rot.a[0], 1, 2);
    g->attitude.RotatePlane(w->rot.a[2], 0, 1);
    for (int i = 0; i < 4; i++) {
        Vec3TransformBankE100(&l, (Mat3 *)&g->attitude, &w->wheel[i].mount);
        w->wheel[i].pos = l;
    }
    float a = w->wheel[0].pos.z + w->wheel[1].pos.z;
    if (a < 0.0f)
        a = -a;
    g->frontSpan = a;
    float b = w->wheel[2].pos.z + w->wheel[3].pos.z;
    if (b < 0.0f)
        b = -b;
    g->rearSpan = b;
    float front = b / (a + b);
    g->frontWeight = front;
    g->rearWeight = 1.0f - front;
    a = w->wheel[0].pos.x + w->wheel[2].pos.x;
    if (a < 0.0f)
        a = -a;
    g->span02 = a;
    b = w->wheel[1].pos.x + w->wheel[3].pos.x;
    if (b < 0.0f)
        b = -b;
    g->span13 = b;
    float side = b / (a + b);
    g->weight0 = side;
    g->weight1 = 1.0f - side;
    if (w->wheel[0].contact == 0 && w->wheel[1].contact == 0) {
        g->frontWeight = 0.0f;
        g->rearWeight = 1.0f;
    } else if (w->wheel[2].contact == 0 && w->wheel[3].contact == 0) {
        g->rearWeight = 0.0f;
        g->frontWeight = 1.0f;
    }
    if (w->wheel[0].contact == 0) {
        g->wheelWeight[0] = 0.0f;
        g->wheelWeight[1] = g->frontWeight;
    } else if (w->wheel[1].contact == 0) {
        g->wheelWeight[0] = g->frontWeight;
        g->wheelWeight[1] = 0.0f;
    } else {
        g->wheelWeight[0] = g->frontWeight * g->weight0;
        g->wheelWeight[1] = g->frontWeight * g->weight1;
    }
    if (w->wheel[2].contact == 0) {
        g->wheelWeight[2] = 0.0f;
        g->wheelWeight[3] = g->rearWeight;
    } else if (w->wheel[3].contact == 0) {
        g->wheelWeight[2] = g->rearWeight;
        g->wheelWeight[3] = 0.0f;
    } else {
        g->wheelWeight[2] = g->rearWeight * g->weight0;
        g->wheelWeight[3] = g->rearWeight * g->weight1;
    }
    scale = -scale;
    {
        float *k = g->wheelWeight;
        Wheel *wh = w->wheel;
        for (int n = 3; n >= 0; n--) {
            Vec3ScaleInl(&l, &v, scale * *k);
            k++;
            wh->load = l;
            wh++;
        }
    }
    {
        Wheel *wh = w->wheel;
        for (int n = 3; n >= 0; n--) {
            wh->loadContact.x = 0.0f;
            wh->loadContact.y = 0.0f;
            wh->loadContact.z = 0.0f;
            wh->loadContact.w = 0.0f;
            Vec3TransformBankE100(&l, &wh->frame, &wh->load);
            g->tmp = l;
            g->tmp.z = 0.0f;
            g->tmp.x = 0.0f;
            Vec3TransformM100(&l, &wh->frame, &g->tmp);
            wh->loadLocal = l;
            if (wh->contact != 0)
                wh->loadContact = l;
            wh++;
        }
    }
}
