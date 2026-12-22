/* Car physics object file (retail 0x0bd400 to 0x0be8b0, the object TU 226 and its gap TU 227):
   the per frame update of the car's four wheels against the road and the push that keeps the
   body from sinking through its suspension. The four empty stubs at 0x0be854 to 0x0be870
   belong here too. */

extern "C" {
float sqrtf(float);
float *WrapAngleSplitTurn(float *p); /* returns p (src/system/FastMath.c) */
float Atan2Poly(float y, float x);
float Pow07(float x);             /* x to the power 0.7 (src/sound/Pow07.c) */
}

/* An angle, zero by default, wrapped by WrapAngleSplitTurn when made from a value. */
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

void RotatePair(Angle a, float &x, float &y);

/* Three angles and a pad word (CarInitBlock's Rot3). */
struct Rot3 {
    Angle a[3];
    long w;
    void Set(Angle x, Angle y, Angle z)
    {
        a[0] = x;
        a[1] = y;
        a[2] = z;
        w = 0;
    }
};

enum { VX, VY, VZ, VW };

struct Vec4 {
    float v[4];
    Vec4() {}
    Vec4(float px, float py, float pz, float pw)
    {
        v[VX] = px;
        v[VY] = py;
        v[VZ] = pz;
        v[VW] = pw;
    }
    void Set(float px, float py, float pz, float pw)
    {
        v[VX] = px;
        v[VY] = py;
        v[VZ] = pz;
        v[VW] = pw;
    }
    void SetDifference(const Vec4 &a, const Vec4 &b)
    {
        v[VX] = a.v[VX] - b.v[VX];
        v[VY] = a.v[VY] - b.v[VY];
        v[VZ] = a.v[VZ] - b.v[VZ];
        v[VW] = 1.0f;
    }
    /* Between the car's axes and the course's: y and z change sign. */
    void Flip()
    {
        v[VY] = -v[VY];
        v[VZ] = -v[VZ];
        v[VW] = 1.0f;
    }
    void Add(const Vec4 &o)
    {
        v[VX] += o.v[VX];
        v[VY] += o.v[VY];
        v[VZ] += o.v[VZ];
    }
};

/* The matrix classes of src/system/Matrix34.cpp and Matrix43p.cpp (the members used here). */
struct Mat34 {
    float m[3][4];
    Mat34 &SetIdentity();
    Mat34 &RotatePlane(Angle a, int i, int j);
};
struct Mat43p {
    Mat34 rot;
    Vec4 pos;
    Mat43p &SetIdentity();
};

extern "C" {
Vec4 Vec3TransformBankE100(const Mat34 &m, const Vec4 &v);
Vec4 Vec3TransformM100(const Mat34 &m, const Vec4 &v);
Vec4 Vec3CrossInl(const Vec4 &a, const Vec4 &b);
Vec4 *Vec3NormalizeSelf(Vec4 *d);
Vec4 Vec3DivInl(const Vec4 &a, float s);
Vec4 Vec3ScaleInl(const Vec4 &a, float s);
float Vec3LengthInl(const Vec4 *a);
}

/* The same products with the result's place as the first argument, for the two drafts that
   still name their results. */
void TransformPointTo(Vec4 *d, const Mat43p *m, const Vec4 *v) __asm__("Vec3SetTransformedPointMat43pWrap");
Vec4 *TransformBankTo(Vec4 *d, const Mat34 *m, const Vec4 *v) __asm__("Vec3TransformBankE100");
Vec4 *TransformTo(Vec4 *d, const Mat34 *m, const Vec4 *v) __asm__("Vec3TransformM100");

/* A wheel's contact with the road. */
struct Contact {
    int touching;
    int surface;           /* the surface kind under the wheel */
    float radius;
    int m12;
};

/* A wheel's suspension. Lengths are metres, up is positive for the travel. */
struct Suspension {
    Vec4 mount;            /* 0: the top of the travel, in the car's axes */
    float maxTravel;       /* 16 */
    float springRate;      /* 20 */
    float bumpRate;        /* 24: damping while the travel grows */
    float reboundRate;     /* 28: damping while it shrinks */
    float invMass;         /* 32 */
    float travel;          /* 36 */
    float prevTravel;      /* 40 */
    float travelRateStep;  /* 44: the change of travelRate since the last frame */
    float travelRate;      /* 48: the travel's change per second */
    float damping;         /* 52: the damper's force */
    float accel;           /* 56 */
    float speed;           /* 60 */
    float clearance;       /* 64: the mount's height over the road, less the wheel's radius */
    float gap;             /* 68: clearance plus the travel lost this frame */
    float mountStep;       /* 72: how far the body moves the mount this frame */
    float force;           /* 76: spring and damper together */
    float spring;          /* 80: the spring's force */
    float sinkStep;        /* 84 */
    float sink;            /* 88: how far the road is above the mount, negative */
    float m92;
};

/* One wheel's 368-byte record. */
struct Wheel {
    Vec4 pos;              /* 0 */
    Vec4 m16;
    Vec4 m32;
    Rot3 m48;
    Rot3 m64;
    Vec4 m80;
    Vec4 m96;
    Vec4 load;             /* 112 */
    Contact hit;           /* 128 */
    Vec4 normal;           /* 144: the road's normal in the car's course axes */
    Rot3 tilt;             /* 160: the road's pitch and roll against the car */
    Vec4 m176[3];
    Mat34 frame;           /* 224: the rotation by tilt */
    Suspension susp;       /* 272 */
};
struct CarWheels {
    Wheel wheel[4];
};

/* The car's physics record (+5792 of the car). */
struct Phys {
    Vec4 pos;              /* 0 */
    Rot3 rot;              /* 16: pitch, heading, roll */
    char p32[160];
    Vec4 worldVel;
    char p208[16];
    Vec4 velocity;         /* 224 */
    char p240[16];
    Vec4 spin;             /* 256: the turning speed about each axis */
    char p272[112];
    Vec4 weight;           /* 384: down times 9.8 */
    Vec4 down;             /* 400: straight down in the car's axes */
    char p416[160];
    Mat34 body;            /* 576 */
    Mat34 upright;         /* 624: the pitch and roll only (built in RidgeCarBase) */
    char p672[96];
    Mat43p world;          /* 768: the car's rotation and position */
    char p832[96];
    Vec4 roadNormal;       /* 928: the normal of the plane under the wheels */
    Rot3 roadTilt;         /* 944 */
    char p960[56];
    int sunkCount;         /* 1016: wheels past the end of their travel */
    int touchCount;        /* 1020: wheels on the road */
    char p1024[864];
};

struct Car {
    char p0[2464];
    float roadHeight[4];   /* 2464: the road under each wheel, in thousandths */
    char p2480[144];
    int roadSurface[4];    /* 2624 */
    Vec4 roadNormal[4];    /* 2640 */
    char p2704[3088];
    Phys phys;             /* 5792 */
    char p7680[384];
    CarWheels wheels;      /* 8064 */
    char p9536[360];
    float groundDrop;
    char p9900[32];
    float timeScaleInv;    /* 9932 */
    char p9936[8];
    float frameTime;       /* 9944 */
};

/* The part of the global body record the wheel update works in (+576). */
struct WheelWork {
    char p0[48];
    Vec4 normal;           /* 48 */
    char p64[64];
    Vec4 point;            /* 128: the wheel's mount in the course's axes */
    char p144[28];
    int surface;           /* 172 */
    Vec4 corner[4];        /* 176: the points where the wheels meet the road */
    Vec4 across03;         /* 240 */
    Vec4 across12;         /* 256 */
};

/* The global body record. */
struct Body {
    char p0[48];
    Vec4 tmp;              /* 48 */
    Vec4 down;             /* 64 */
    char p80[32];
    Vec4 normal;           /* 112: the road's normal in the car's axes */
    char p128[176];
    Mat34 attitude;        /* 304 */
    char p352[144];
    float mountSpeed;      /* 496 */
    float normalYZ;        /* 500 */
    char p504[56];
    float normalLength;    /* 560: length of the normal's y, z part */
    char p564[12];
    WheelWork work;        /* 576 */
};
extern Body *g_bodyRecord;

/* The road row of each wheel (the rows are numbered from the other side). */
extern const int g_wheelRoadRow[4];

static inline float Min(float a, float b)
{
    return a < b ? a : b;
}
static inline float Max(float a, float b)
{
    return b < a ? a : b;
}

extern "C" {
void CarWheelReadRoad(Car *car, int i);
void CarWheelMoveSuspension(Car *car, int i);
void CarLiftSunkWheels(Car *car);
void CarPushWheelOut(Car *car, Vec4 at, Vec4 *turn, Vec4 *spin, float depth);
}

/* The point moved by the matrix, its result by value. */
Vec4 Cpu01TransformPoint(const Mat43p &m, const Vec4 &v) __asm__("Vec3SetTransformedPointMat43pWrap");

/* Sets a direction: the fourth word is one. */
static inline void Cpu01SetDirection(Vec4 &d, float x, float y, float z)
{
    d.v[VX] = x;
    d.v[VY] = y;
    d.v[VZ] = z;
    d.v[VW] = 1.0f;
}

/* @implements 0x0bd400 us CarWheelReadRoad
   WHAT IT DOES: reads the road under one wheel: the mount's height over it, the surface kind
   and the normal, then the wheel's pitch and roll against the road and the rotation by them.
   HOW: the road's height is in thousandths and counts down; its rows run right to left, so
   the height comes through the row table; the normal's y and z change sign.
   WAITS: no
   entry: car, the wheel's index; exit: the wheel's contact, normal, tilt and frame set */
extern "C" void CarWheelReadRoad(Car *car, int i)
{
    CarWheels *wheels = &car->wheels;
    Wheel *w = &wheels->wheel[i];
    Suspension *s = &w->susp;
    Body *g = g_bodyRecord;
    Vec4 v = Cpu01TransformPoint(car->phys.world, s->mount);
    WheelWork *k = &g->work;
    Contact *hit = &w->hit;
    k->point = v;
    g->work.point.v[VY] += hit->radius;
    s->clearance = -car->roadHeight[g_wheelRoadRow[i]] * 0.001f - g->work.point.v[VY];
    k->surface = car->roadSurface[i];
    const float *across = &car->roadNormal[i].v[VX];
    Cpu01SetDirection(v, *across, -car->roadNormal[i].v[VY], -car->roadNormal[i].v[VZ]);
    k->normal = v;
    hit->surface = k->surface;
    Vec4 &normal = w->normal;
    normal = k->normal;
    g->normal = Vec3TransformM100(car->phys.world.rot, k->normal);
    g->normalLength = sqrtf(g->normal.v[VY] * g->normal.v[VY] + g->normal.v[VZ] * g->normal.v[VZ]);
    float nz = g->normal.v[VZ];
    w->tilt.a[0] = Angle(-Atan2Poly(nz, -g->normal.v[VY]));
    w->tilt.a[2] = Angle(Atan2Poly(g->normal.v[VX], g->normalLength));
    g->attitude.SetIdentity();
    g->attitude.RotatePlane(Angle(-w->tilt.a[0].v.f), 1, 2);
    g->attitude.RotatePlane(Angle(-w->tilt.a[2].v.f), 0, 1);
    w->frame = g->attitude;
}

/* @implements 0x0bd6b0 us CarWheelMoveSuspension
   WHAT IT DOES: moves one wheel's suspension a frame: the last frame's force moves the
   travel, which stays between zero and its limit and never lets the wheel pass the road (a
   wheel held by the road touches it); a travel below zero is kept as the wheel's sink. Then
   the travel's rate and the wheel's place in the car follow.
   WAITS: no
   entry: car, the wheel's index; exit: none */
extern "C" void CarWheelMoveSuspension(Car *car, int i)
{
    Phys *phys = &car->phys;
    CarWheels *wheels = &car->wheels;
    Suspension *s = &wheels->wheel[i].susp;
    float clearance;
    float maxTravel;

    s->prevTravel = s->travel;
    s->accel = -(s->spring * s->invMass);
    s->speed += s->accel * car->frameTime;
    s->travel += s->speed * car->frameTime;
    maxTravel = s->maxTravel;
    s->travel = Min(s->travel, maxTravel);
    s->travel = Max(s->travel, 0.0f);
    clearance = s->clearance;
    if (clearance < s->travel) {
        s->travel = clearance;
        wheels->wheel[i].hit.touching = 1;
        phys->touchCount++;
    } else {
        wheels->wheel[i].hit.touching = 0;
    }
    s->sinkStep = 0.0f;
    s->sink = 0.0f;
    s->travel = Min(s->travel, maxTravel);
    if (s->travel < 0.0f) {
        s->sink = s->sinkStep = s->travel;
        s->travel = 0.0f;
        if (wheels->wheel[i].hit.touching != 0)
            phys->sunkCount++;
    }
    s->gap = clearance + (s->prevTravel - s->travel);
    if (0.0f <= s->mountStep)
        s->prevTravel = Max(s->prevTravel, s->travel);
    float rate = (s->travel - s->prevTravel) / 0.016666668f;
    s->travelRateStep = rate - s->travelRate;
    s->travelRate = rate;
    float *pos = &wheels->wheel[i].pos.v[VX];
    pos[0] = s->mount.v[VX];
    pos[1] = s->mount.v[VY] + s->travel;
    pos[2] = s->mount.v[VZ];
}

/* @implements 0x0bd880 us CarUpdateWheels
   WHAT IT DOES: updates the car's four wheels for a frame: the road under each, the
   suspension with the body's own movement at the mount, the push for wheels that sank; then
   the plane through the four road points gives the road's normal in the car's upright axes
   and its pitch and roll.
   HOW: the normal is the cross product of the two diagonals of the wheel rectangle.
   WAITS: no
   entry: car; exit: none */
extern "C" void CarUpdateWheels(Car *car)
{
    CarWheels *wheels = &car->wheels;
    Phys *phys = &car->phys;
    Body *g = g_bodyRecord;
    WheelWork *k = &g->work;
    int i;

    phys->sunkCount = 0;
    phys->touchCount = 0;
    for (i = 0; i < 4; i++)
        CarWheelReadRoad(car, i);
    for (i = 0; i < 4; i++) {
        Suspension *s = &wheels->wheel[i].susp;
        g->mountSpeed = phys->velocity.v[VY] + phys->spin.v[VX] * s->mount.v[VZ] - s->mount.v[VX] * phys->spin.v[VZ];
        s->mountStep = g->mountSpeed * car->frameTime;
        CarWheelMoveSuspension(car, i);
    }
    CarLiftSunkWheels(car);
    for (i = 0; i < 4; i++) {
        k->corner[i] = wheels->wheel[i].susp.mount;
        k->corner[i].v[VY] = -wheels->wheel[i].susp.clearance;
    }
    const Vec4 &c3 = k->corner[3];
    k->across03 = Vec4(c3.v[VX] - k->corner[0].v[VX], c3.v[VY] - k->corner[0].v[VY], c3.v[VZ] - k->corner[0].v[VZ], 1.0f);
    const Vec4 &c2 = k->corner[2];
    k->across12 = Vec4(c2.v[VX] - k->corner[1].v[VX], c2.v[VY] - k->corner[1].v[VY], c2.v[VZ] - k->corner[1].v[VZ], 1.0f);
    k->normal = Vec3CrossInl(k->across12, k->across03);
    Vec3NormalizeSelf(&k->normal);
    g->attitude.SetIdentity();
    g->attitude.RotatePlane(phys->rot.a[2], 0, 1);
    g->attitude.RotatePlane(phys->rot.a[0], 1, 2);
    phys->roadNormal = Vec3TransformBankE100(g->attitude, k->normal);
    Vec3NormalizeSelf(&phys->roadNormal);
    phys->roadTilt.Set(Angle(0.0f), Angle(0.0f), Angle(0.0f));
    phys->roadTilt.a[0] = Angle(-Atan2Poly(phys->roadNormal.v[VZ], -phys->roadNormal.v[VY]));
    g->normalYZ = sqrtf(phys->roadNormal.v[VY] * phys->roadNormal.v[VY] +
                        phys->roadNormal.v[VZ] * phys->roadNormal.v[VZ]);
    phys->roadTilt.a[2] = Angle(Atan2Poly(phys->roadNormal.v[VX], g->normalYZ));
}

/* @draft 0x0bdbdc us CarWheelsSetSpringForce
   WHAT IT DOES: works out each wheel's suspension force from its travel: the spring's pull
   towards the full travel, plus the damper's, which has one rate while the travel grows and
   another while it shrinks. A wheel on the road passes the force to its load.
   The travel's rate over 0.3 also goes to the 0.7 power, whose result is not used.
   Remaining difference: 204 bytes against 212, two words: retail also saves and restores f22,
   which no instruction uses (a pseudo given f22 whose uses were removed after allocation; not
   found). The rest is retail's code. */
extern "C" void CarWheelsSetSpringForce(Car *car)
{
    Wheel *w = car->wheels.wheel;
    int n = 3;
    do {
        float rate = w->susp.travelRate;
        float level = rate / 0.3f;
        w->susp.force = -(w->susp.springRate * (w->susp.maxTravel - w->susp.travel));
        if (0.0f < rate) {
            Pow07(level);
            w->susp.damping = w->susp.bumpRate * w->susp.travelRate;
        } else {
            Pow07(-level);
            w->susp.damping = w->susp.reboundRate * w->susp.travelRate;
        }
        int touching = w->hit.touching;
        n--;
        w->susp.spring = w->susp.force;
        w->susp.force = w->susp.force + w->susp.damping;
        if (touching != 0)
            w->load.v[VY] = w->susp.force;
        w++;
    } while (n >= 0);
}

/* @draft 0x0bdcb0 us CarLiftSunkWheels
   WHAT IT DOES: lifts the car when wheels sank past the end of their travel. The sunk wheels
   are sorted deepest first. The depth all of three or more share, or two on one diagonal, is
   a plain lift; the rest is taken out by turning the car, first about the line through the
   two deepest wheels and then about the deepest one, most of it as a turn and the last fifth
   as a lift. The turns change the body's angles and turning speed; after a second turn, or a
   lift, the body's place moves too and its force upwards is limited. Then the body matrix
   and the straight down vector in the car's axes are rebuilt.
   HOW: the wheel at the other end of a diagonal has the index 3 less this one's.
   WAITS: no
   entry: car; exit: none
   Remaining difference: 10 words, same size: the addresses of the turn and of the place turned
   about have s0 and s7 the other way round. The two tie in the global pass and the lower number
   is served first; they are numbered in the order of gcse's hash table, whose size follows the
   function's length there: 484 insns here, retail needs 472 to 479 or 496 to 519. */
extern "C" void CarLiftSunkWheels(Car *car)
{
    Phys *phys = &car->phys;
    CarWheels *wheels = &car->wheels;
    Body *g = g_bodyRecord;
    float share = 0.8f;
    float depth[4];
    int index[4];
    Vec4 lift, turn, spin, spinSum, at, axis;
    const Vec4 *mount;
    int turns = 0;
    int lifted = 0;
    int count = 0;
    float wheelBase = car->wheels.wheel[0].susp.mount.v[VZ] - car->wheels.wheel[2].susp.mount.v[VZ];
    float most;
    int i, j;

    for (i = 0; i < 4; i++) {
        if (wheels->wheel[i].susp.sink < 0.0f) {
            depth[count] = wheels->wheel[i].susp.sink;
            index[count] = i;
            count++;
        }
    }
    if (count == 0)
        return;
    for (i = count; i >= 2; i--) {
        for (j = 1; j < i; j++) {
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
    lift.Set(0.0f, 0.0f, 0.0f, 0.0f);
    spinSum.Set(0.0f, 0.0f, 0.0f, 0.0f);
    turn.Set(0.0f, 0.0f, 0.0f, 0.0f);
    if (count >= 3) {
        turns = 1;
        lifted = 1;
        lift.v[VY] = depth[2];
        depth[1] -= depth[2];
        depth[0] -= depth[2];
    }
    if (count >= 2) {
        if (index[0] + index[1] == 3) {
            turns = 1;
            lifted = 1;
            lift.v[VY] += depth[1];
            depth[0] -= depth[1];
        } else {
            /* The point of the line through both wheels nearest to the car's middle. */
            mount = &wheels->wheel[index[0]].susp.mount;
            at = *mount;
            at.Flip();
            mount = &wheels->wheel[index[1]].susp.mount;
            axis = *mount;
            axis.Flip();
            axis.SetDifference(axis, at);
            float reach = Vec3LengthInl(&axis);
            axis = Vec3DivInl(axis, reach);
            at.Add(Vec3ScaleInl(axis, -at.v[VX] * axis.v[VX] - at.v[VY] * axis.v[VY] - at.v[VZ] * axis.v[VZ]));
            at.Flip();
            most = depth[1];
            most = Max(most, -wheelBase * 0.25f);
            lift.v[VY] += most * (1.0f - share);
            spin.Set(phys->spin.v[VX], phys->spin.v[VY], phys->spin.v[VZ], 1.0f);
            CarPushWheelOut(car, at, &turn, &spin, most * share);
            spinSum.Add(spin);
            phys->spin.v[VX] += spin.v[VX];
            phys->spin.v[VZ] += spin.v[VZ];
            depth[0] -= depth[1];
        }
    }
    turns++;
    mount = &wheels->wheel[index[0]].susp.mount;
    at = *mount;
    spin.Set(phys->spin.v[VX], phys->spin.v[VY], phys->spin.v[VZ], 1.0f);
    most = depth[0];
    most = Max(most, -wheelBase * 0.25f);
    lift.v[VY] += most * (1.0f - share);
    CarPushWheelOut(car, at, &turn, &spin, most * share);
    spinSum.Add(spin);
    phys->spin.v[VX] += spin.v[VX];
    phys->spin.v[VZ] += spin.v[VZ];
    phys->rot.a[0].v.f += turn.v[VX];
    WrapAngleSplitTurn(&phys->rot.a[0].v.f);
    phys->rot.a[2].v.f += turn.v[VZ];
    WrapAngleSplitTurn(&phys->rot.a[2].v.f);
    if (turns == 2) {
        lift = Vec3TransformBankE100(phys->body, lift);
        phys->pos.Add(lift);
        if (lifted) {
            float limit = car->groundDrop * 0.06f * car->timeScaleInv;
            if (limit < phys->worldVel.v[VY])
                phys->worldVel.v[VY] = limit;
        }
    }
    phys->world.SetIdentity();
    Mat34 m;
    m.SetIdentity();
    m.RotatePlane(Angle(-phys->rot.a[2].v.f), 0, 1);
    m.RotatePlane(Angle(-phys->rot.a[0].v.f), 1, 2);
    m.RotatePlane(Angle(-phys->rot.a[1].v.f), 2, 0);
    phys->world.rot = m;
    Vec4 &place = phys->world.pos;
    place = phys->pos;
    g->tmp.Set(0.0f, 1.0f, 0.0f, 1.0f);
    g->down = Vec3TransformM100(phys->world.rot, g->tmp);
    phys->weight = Vec3ScaleInl(g->down, 9.8f);
    phys->down = g->down;
}

/* @implements 0x0be470 us CarPushWheelOut
   WHAT IT DOES: works out the turn that lifts a point of the car by a depth: the lever is the
   point in the upright axes, the turn is about the level axis square to it, by the angle of
   the depth over the lever's length. The turning speed about that axis is stopped when it
   works against the lift and dropped to nothing when it helps. Both results are turned back
   to the car's axes.
   HOW: the point is passed by value; m is the heading of the lever.
   WAITS: no
   entry: car, the point, the turn so far and the turning speed (both replaced), the depth */
extern "C" void CarPushWheelOut(Car *car, Vec4 at, Vec4 *turn, Vec4 *spin, float depth)
{
    Phys *phys = &car->phys;
    Vec4 arm, lever, old, stop, push;
    Mat34 m;
    const Vec4 &stopped = stop;

    m.SetIdentity();
    push.Set(0.0f, depth, 0.0f, 1.0f);
    arm = Vec3TransformBankE100(phys->upright, at);
    old = Vec3TransformM100(phys->body, *spin);
    lever = arm;
    lever.Set(lever.v[VX], -lever.v[VY], -lever.v[VZ], 1.0f);
    float heading = -Atan2Poly(lever.v[VX], lever.v[VZ]);
    RotatePair(Angle(heading), lever.v[VZ], lever.v[VX]);
    m.RotatePlane(Angle(heading), 2, 0);
    old.Flip();
    stop = Vec3TransformBankE100(m, old);
    if (0.0f < stop.v[VX]) {
        stop.Set(0.0f, 0.0f, 0.0f, 0.0f);
    } else {
        stop.v[VX] = -stop.v[VX];
        stop.v[VY] = 0.0f;
        stop.v[VZ] = 0.0f;
        stop = Vec3TransformM100(m, stopped);
        stop.Flip();
        stop = Vec3TransformBankE100(phys->body, stopped);
    }
    float reach = lever.v[VZ];
    *spin = stop;
    float angle = Atan2Poly(depth, reach);
    Vec4 sum;
    sum = Vec3TransformM100(phys->body, *turn);
    sum.Flip();
    sum = Vec3TransformBankE100(m, sum);
    sum.v[VX] -= angle;
    sum = Vec3TransformM100(m, sum);
    sum.Flip();
    *turn = Vec3TransformBankE100(phys->body, sum);
}

/* The record offsets the listings use. */
#define OFS(t, m) ((unsigned)&((t *)16)->m - 16)
typedef char check_wheel[sizeof(Wheel) == 368 && OFS(Wheel, susp) == 272 && OFS(Wheel, tilt) == 160 ? 1 : -1];
typedef char check_phys[OFS(Phys, worldVel) == 192 && OFS(Phys, spin) == 256 && OFS(Phys, weight) == 384 &&
    OFS(Phys, body) == 576 && OFS(Phys, world) == 768 && OFS(Phys, roadNormal) == 928 &&
    OFS(Phys, sunkCount) == 1016 && sizeof(Phys) == 1888 ? 1 : -1];
typedef char check_car[OFS(Car, roadSurface) == 2624 && OFS(Car, phys) == 5792 && OFS(Car, wheels) == 8064 &&
    OFS(Car, groundDrop) == 9896 && OFS(Car, timeScaleInv) == 9932 && OFS(Car, frameTime) == 9944 ? 1 : -1];
typedef char check_body[OFS(Body, attitude) == 304 && OFS(Body, mountSpeed) == 496 &&
    OFS(Body, normalLength) == 560 && OFS(Body, work.corner) == 752 && OFS(Body, work.across12) == 832 ? 1 : -1];

