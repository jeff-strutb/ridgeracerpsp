/* The course road line queries (retail 0x0fa900 to 0x0fd3fc, the object file after the
   sound voice manager): wrappers that the map manager's course areas (g_mapManager + 12240,
   CourseAreas) answer for the cars. They read the road distance of a car, sample the road
   line in front of it and return the gap between two boxes along one axis. */

#define FLD(p, off) (*(float *)((char *)(p) + (off)))
#define INT(p, off) (*(int *)((char *)(p) + (off)))

union Angle { float a; };

/* Vector helpers (src/system/VectorInline.c). Vec4 is aligned for the vector helpers; V4 is
   the unaligned form the matrix helpers take in the body record code. */
struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct V4 {
    float x, y, z, w;
};

struct Out {
    float f;
    int flag;
};

/* A road record of the owner's table: two floats (the sweep and the first float). */
struct Record8 {
    float f0;
    float f4;
};

/* A road record: the road distance and two shorts (the heading source). */
struct RoadRec {
    float d;
    short s4;
    short s6;
};

/* A box with the two float bounds this object file reads (offsets 72 and 104). */
struct Box {
    char p0[72];
    float low;
    char p76[28];
    float high;
};

struct FlagHolder {
    char p0[7692];
    int flags;
};

struct EightBlock {
    char p0[8];
    float stepMax;              /* upper steering bound */
    float stepMin;             /* lower steering bound */
};

struct GripParams;

/* The per-car block at +7092 of the map manager, as the road queries read it. The union at +20
   is the char view the sweep reads and the float view the road point queries read. */
struct CarBlock {
    int mode;
    char p4[4];
    float lineShareTarget;
    float lineShare;
    float roomShareTarget;
    float roomShare;
    float moveTime;
    float idleTime;               /* until the next random target */
    float moveLength;
    float moveRate;
    int moving;
    int holding;
    char p48[8];
    float closingTime;
    float nearLateral0;
    float nearLateral1;
    int nearCount;
    float roomLeft;
    float roomRight;
    char p80[8];
    float lookAhead;
    float bendNeg;
    float bendPos;
    float bendTotal;
    float bendPeak;
    char p108[4];
    float steerTarget;
    float bendRate;
    float headingStep;            /* heading step */
    float heading;            /* heading */
    int wobbling;
    int wobbleIndex;
    float wobbleTime;
    float wobblePeriod;
    float wobbleSize;
    float wobble;
    float gripTime;
    GripParams *grip;
    char p160[396];
    int sideMode;
    int positiveSide;
};

/* The map manager object: the virtual table, the floats of the owner, the car block at +7092,
   the flag word at +7692 and the road record table at +10116. */
/* The car's physics record (+5792 of the car, 1888 bytes); the road line block is part of it. */
struct DriveBits {
    unsigned int flagLow : 8;
    unsigned int gas : 3;
    unsigned int brake : 3;
    unsigned int b14 : 1;
    unsigned int b15 : 1;
    unsigned int flagHigh : 16;
};

/* The course follower (+7816 of the car). */
struct Follow {
    char p0[36];
    float pedal;
    char p40[36];
    float wheelForce;
    char p80[44];
    float brake;
};

/* What the road line block's +156 points to. */
struct GripParams {
    char p0[388];
    float gripTime;
    float gripForce;
};

struct Phys {
    Vec4 pos;              /* 0 */
    char p16[4];
    float yaw;
    char p24[8];
    Vec4 prevPos;
    char p48[176];
    float velX;
    char p228[4];
    float velZ;
    char p236[180];
    int notPlayerCar;
    char p420[8];
    int section;
    char p432[12];
    float lateral;
    char p448[8];
    float roomShare;       /* the lateral as a share of the room at its side */
    char p460[68];
    char ownerMatrix[48];         /* the matrix into the owner's frame */
    char p576[96];
    char matrix[48];         /* a 3x4 matrix */
    char p720[136];
    float driveForce;            /* the car's +6648 */
    char p860[52];
    float yawCorrection;
    float turnCorrection;
    char p920[44];
    float turnAngle;
    char p968[4];
    int drivenDown;
    char p976[16];
    float velHeading;
    char p996[24];
    int driveState;
    char p1024[36];
    float accelG;
    char p1064[24];
    float sideShare;
    char p1092[4];
    float speed;           /* 1096 */
    char p1100[8];
    float travelAngle;
    char p1112[8];
    V4 bodyPush;
    float pushAngle;
    int turning;
    Phys *firstCars[2];        /* two cars of the first list */
    char p1152[20];
    int firstBands[2];          /* their band widths (hundredths) */
    char p1180[20];
    Phys *secondCars[2];        /* two cars of the second list */
    char p1208[20];
    int secondBands[2];
    char p1236[36];
    char random[28];       /* 1272: a random number source */
    CarBlock car;          /* 1300 (the car's +7092) */
    char p1864[24];
};

struct MapOwner {
    void *vt;
    char p4[2124];
    float posX;
    float posZ;
    char p2136[4];
    float height;
    float distance;
    char p2148[3644];
    Phys phys;
    char p7680[12];
    /* The drive bits: the gas (0x700) and the brake (0x3800), three bits each. A bitfield store is expanded on the outermost object (the car), so it carries the
       car's alias set and float fields read through sub-object pointers reload after it
       (0x0fced0). */
    DriveBits bits;
    char p7696[120];
    Follow follow;         /* 7816 */
    char p7944[52];
    EightBlock e;          /* 7996 */
    char p8012[1656];
    float steerScale;
    char p9672[52];
    float pushScale;
    char p9728[184];
    int replayState;       /* 9912: 2 while replayed */
    char p9916[12];
    float timeScale;       /* 9928 */
    char p9932[160];
    float slip;            /* 10092: 0 to 1 */
    char p10096[20];
    char *recs;
};

/* The map manager object (g_mapManager); the course areas sit at +12240. */
extern char g_mapManager[];
extern MapOwner *g_playerCar; /* the player's car */
/* The global body record (g_bodyRecord), as in RidgeMycar.cpp. */
struct Body {
    char p0[64];
    V4 push;
    char p80[224];
    char turnMatrix[200];        /* a 3x4 matrix */
    float turnSize;
    float pushSize;
};
extern Body *g_bodyRecord;

extern "C" {
/* CourseAreas members (src/race/CourseAreas.cpp) reached through the areas pointer. */
int _ZN11CourseAreas9WrapIndexEi(void *areas, int i);
void _ZN11CourseAreas13GetRoadWidthsEiPsS0_(void *areas, int i, short *a, short *b);
float _ZN11CourseAreas15GetPointHeadingEi(void *areas, int i);
void _ZN11CourseAreas14GetCenterPointEfPfS0_S0_(void *areas, float d, float *px, float *py, float *pz);
float RandomStepFloat(void *self);
float AngleDifference(float a, float b);
float AngleDiffWrap(float *a, float *b);
void CarWheelSpinStep(void *o);
void CarEngineStep(Follow *q, float a, float b, int c);
void ComcarEngineStepGear(Follow *q, int a, int b, int c);
void CarGasStep(void *o, DriveBits *bits);
void CarBrakeStep(void *o, DriveBits *bits);
/* Callees of the body record code, as their other files declare them. */
float Atan2Poly(float x, float z);
extern "C" void _ZN5Mat3411SetIdentityEv(void *m);
void WrapAngleSplitTurn(void *a);
extern "C" void _ZN5Mat3411RotatePlaneE5Angleii(void *self, union Angle a, int i, int j);
void Vec3TransformBankE100(void *out, void *m, void *v);
float SinPolyReduced(float x);
float CosPolyReduced(float x);
/* Vector helpers: the pointer-result form, and the by-value form of the same symbol. */
Vec4 *Vec3SubInl(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 f_0a5e88_v(const Vec4 *a, const Vec4 *b) __asm__("Vec3SubInl");
Vec4 *Vec3AddSelf(Vec4 *d, const Vec4 *b);
Vec4 *Vec3ScaleSelf(Vec4 *d, float s);
float sqrtf(float);
}

/* @implements 0x0fa900 us WrapRoadIndexSum
   WHAT IT DOES: Returns the road line's index for the sum of two distances (the course areas
   map the sum to a road point). */
extern "C" int WrapRoadIndexSum(int unused, int a, int b)
{
    char *base = g_mapManager;
    return _ZN11CourseAreas9WrapIndexEi(base + 12240, a + b);
}

/* @implements 0x0fa928 us PlaceOnRoadLine
   WHAT IT DOES: Places the car on the road line: the road distance from the virtual query
   (slot 54) and its successor give two road points and headings, interpolated by the
   fractional distance; a lateral offset from the car block picks the sideways value, and the
   point is moved by the lateral offset along the heading, then taken into the owner's frame
   through the owner's matrix and passed to the angle helper.
   HOW: the map manager's address is formed first and the areas' offset added to it (base); one
   variable holds the lateral through every step ($f22); the last call's x is read before its z
   (retail loads $f13 first). */
extern "C" void PlaceOnRoadLine(MapOwner *o)
{
    Phys *phys = &o->phys;
    CarBlock *car = &o->phys.car;
    char *base = g_mapManager;
    char *areas = base + 12240;
    float x = o->distance;
    float frac = x - (float)(int)x;
    int k = ((int (**)(void *, int, int))o->vt)[54](o, phys->section, 10);
    int j = _ZN11CourseAreas9WrapIndexEi(areas, k + 1);
    short other, edge, nextEdge;
    Vec4 pk, pj, pos, rel, d, t;
    float dh, h;
    float line, lateral;

    if (o->phys.car.mode == 0) {
        Record8 *recs = (Record8 *)o->recs;
        float from = recs[k].f0;
        line = from + (recs[j].f0 - from) * frac;
        line *= 1.024f;
        if (car->lineShare < 0.0f) {
            _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, k, &edge, &other);
            _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, j, &nextEdge, &other);
            lateral = (float)(nextEdge - edge) * frac + (float)edge;
            lateral = lateral * 0.001f - 1.0f + line;
        } else {
            _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, k, &other, &edge);
            _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, j, &other, &nextEdge);
            lateral = (float)(nextEdge - edge) * frac + (float)edge;
            lateral = lateral * 0.001f - 1.0f - line;
        }
        lateral -= 2.0f;
        if (lateral < 0.0f)
            lateral = 0.0f;
        lateral *= car->lineShare;
        lateral += line;
    } else {
        if (car->roomShare < 0.0f) {
            _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, k, &edge, &other);
            _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, j, &nextEdge, &other);
        } else {
            _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, k, &other, &edge);
            _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, j, &other, &nextEdge);
        }
        lateral = (float)(nextEdge - edge) * frac + (float)edge;
        lateral *= 0.001f;
        lateral -= 2.0f;
        lateral *= car->roomShare;
    }

    _ZN11CourseAreas14GetCenterPointEfPfS0_S0_(areas, (float)k, &pk.x, &pk.y, &pk.z);
    _ZN11CourseAreas14GetCenterPointEfPfS0_S0_(areas, (float)j, &pj.x, &pj.y, &pj.z);
    Vec3SubInl(&d, &pj, &pk);
    pos = d;
    Vec3ScaleSelf(&pos, frac);
    Vec3AddSelf(&pos, &pk);
    pos.y = -pos.y;
    pos.z = -pos.z;
    pos.w = 1.0f;
    Vec3ScaleSelf(&pos, 0.001f);

    h = _ZN11CourseAreas15GetPointHeadingEi(areas, k);
    dh = _ZN11CourseAreas15GetPointHeadingEi(areas, j) - h;
    WrapAngleSplitTurn(&dh);
    h += dh * frac;
    WrapAngleSplitTurn(&h);
    pos.x += CosPolyReduced(h) * lateral;
    pos.z += SinPolyReduced(h) * lateral;

    d.x = o->posX;
    d.y = -o->height;
    d.z = -o->posZ;
    d.w = 1.0f;
    Vec3ScaleSelf(&d, 0.001f);
    Vec3SubInl(&t, &pos, &d);
    rel = t;
    Vec3TransformBankE100(&t, phys->ownerMatrix, &rel);
    rel = t;
    float rx = rel.x;
    float rz = rel.z;
    Atan2Poly(rz, rx);
}

/* @implements 0x0fadd4 us UpdateBodyTurn
   WHAT IT DOES: Per-frame update of the global body record from the car. The record's +504 is
   the size of the road line block's heading step folded into 0..pi/2; under one degree it is
   rescaled to degrees, the physics flag +1140 is cleared and +508 is set to physics +1060
   times 9.8 times that times 0.2; otherwise the flag is set and +508 is +1060 times 9.8 times
   0.2. Under 10 speed, +508 is scaled by a tenth of the speed. The record's vector (+64) is
   zeroed with its z set to -(+508) times the car's +9724, physics +1136 is set to the
   negated Atan2 of physics +224/+232, the record's matrix (+304) is set to a turn by that angle,
   and physics +1120 becomes the vector transformed by the record's matrix and then by the
   physics matrix at +672.
   HOW: the record's +504 is re-read for every test and use. After the pi/2 fold's join the
   read is partially redundant (loaded on one path, stored on the other): GCSE's PRE inserts a
   load after the store and cse2 turns it into the copy `mov.s f2,f0`. The vector and matrix
   pointers are set where they are first used.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void UpdateBodyTurn(MapOwner *o)
{
    Phys *ph = &o->phys;
    Body *g = g_bodyRecord;
    V4 *v;
    void *m;
    float a;
    V4 t;
    union Angle turn;

    a = o->phys.car.headingStep;
    if (a < 0.0f)
        a = -a;
    g->turnSize = a;
    if (g->turnSize < 0.0f)
        g->turnSize = -g->turnSize;
    if (1.5707964f <= g->turnSize)
        g->turnSize = 3.1415927f - g->turnSize;
    if (g->turnSize < 0.017453292f) {
        g->turnSize = g->turnSize / 0.017453292f;
        ph->turning = 0;
        g->pushSize = ph->accelG * 9.8f * g->turnSize * 0.2f;
    } else {
        ph->turning = 1;
        g->pushSize = ph->accelG * 9.8f * 0.2f;
    }
    if (ph->speed < 10.0f)
        g->pushSize = g->pushSize * (ph->speed * 0.1f);
    v = &g->push;
    g->push.x = 0.0f;
    m = g->turnMatrix;
    v->y = 0.0f;
    v->z = 0.0f;
    v->w = 0.0f;
    ph->pushAngle = -Atan2Poly(ph->velX, ph->velZ);
    g->push.z = -g->pushSize * o->pushScale;
    _ZN5Mat3411SetIdentityEv(m);
    turn.a = ph->pushAngle;
    WrapAngleSplitTurn(&turn);
    _ZN5Mat3411RotatePlaneE5Angleii(m, turn, 2, 0);
    Vec3TransformBankE100(&t, m, v);
    ph->bodyPush = t;
    Vec3TransformBankE100(&t, ph->matrix, &ph->bodyPush);
    ph->bodyPush = t;
}

/* @implements 0x0fafe8 us BoxGap
   WHAT IT DOES: The signed gap between two boxes along one axis, plus a margin of 0.5. The
   flag picks which box's upper bound is taken first.
   HOW: the second arm reads b's bound into a local first, so its load is issued before a's
   (expand evaluates the minuend first when written inline, which would share the sub with
   the first arm).
   WAITS: no  entry: a, b, flag; exit: the gap. */
extern "C" float BoxGap(void *unused, const Box *a, const Box *b, int flag)
{
    float r;
    if (!flag)
        r = b->low - a->high;
    else {
        float hi = b->high;
        r = a->low - hi;
    }
    r += 0.5f;
    return r;
}

/* @implements 0x0fb01c us LateralShareFromLine
   WHAT IT DOES: Finds a value between -1 and 0 for road record k and the lateral value x: it
   takes the road line's two short values at the record's position and returns the ratio of x
   to the record's span, clamped to -1..0 on the left side of the road and 0..1 on the right.
   The 0.0 that r starts with is what CSE substitutes for every later 0.0 (retail keeps it in
   f20 across the call). den holds the sum before the 2.0 is taken off (r = t / (den - 2.0)):
   set in both arms it is a global pseudo, so local-alloc cannot tie it to the dying partial
   sum and global-alloc gives it f1 (f0 holds the 2.0), which is retail's left-arm add.s f1. */
extern "C" float LateralShareFromLine(MapOwner *o, int k, float x)
{
    char *base = g_mapManager;
    short a, b;
    float t, den, r = 0.0f;

    t = x - *(float *)(o->recs + k * 8) * 1.024f;
    _ZN11CourseAreas13GetRoadWidthsEiPsS0_(base + 12240, k, &a, &b);
    if (t < 0.0f) {
        den = ((float)a * 0.001f - 1.0f) + *(float *)(o->recs + k * 8) * 1.024f;
        r = t / (den - 2.0f);
        if (r < -1.0f)
            r = -1.0f;
        else if (0.0f < r)
            r = 0.0f;
    } else {
        den = ((float)b * 0.001f - 1.0f) - *(float *)(o->recs + k * 8) * 1.024f;
        r = t / (den - 2.0f);
        if (1.0f < r)
            r = 1.0f;
        else if (r < 0.0f)
            r = 0.0f;
    }
    return r;
}

/* @implements 0x0fb194 us LateralShareOfRoom
   WHAT IT DOES: Looks up the road line's two short values for a point (one picked by the sign
   of x), and returns x over their scaled value, or the sign of x when that value is not
   positive. */
extern "C" float LateralShareOfRoom(void *self, int i, float x)
{
    short a, b;
    char *base = g_mapManager;
    short v;
    float d;

    _ZN11CourseAreas13GetRoadWidthsEiPsS0_(base + 12240, i, &a, &b);
    v = x >= 0.0f ? b : a;
    d = (float)v;
    d *= 0.001f;
    d -= 2.0f;
    if (d > 0.0f)
        return x / d;
    return x >= 0.0f ? 1.0f : -1.0f;
}

/* @implements 0x0fb240 us LateralFromLineShare
   WHAT IT DOES: Takes the road line's short value at the lower or upper side (chosen by the sign
   of x) for record k, scales it with the record's first float, clamps the sum at zero and
   returns the record's scaled value plus that clamped value times x. The share comes first:
   EABI gives the same registers either way, and 0x0fb3f0's call through slot 27 issues the
   float argument before the int (its tie in sched1 goes by argument order). */
extern "C" float LateralFromLineShare(MapOwner *o, float x, int k)
{
    short a, b;
    float d;

    char *base = g_mapManager;
    _ZN11CourseAreas13GetRoadWidthsEiPsS0_(base + 12240, k, &a, &b);
    if (x < 0.0f)
        d = ((float)a * 0.001f - 1.0f) + *(float *)(o->recs + k * 8) * 1.024f;
    else
        d = ((float)b * 0.001f - 1.0f) - *(float *)(o->recs + k * 8) * 1.024f;
    d -= 2.0f;
    if (d < 0.0f)
        d = 0.0f;
    d = *(float *)(o->recs + k * 8) * 1.024f + d * x;
    return d;
}

/* @implements 0x0fb364 us LateralFromRoomShare
   WHAT IT DOES: Looks up the same road line pair as LateralShareOfRoom and returns x times a scaled
   value of it, or zero when that value is negative. Takes (x, i), as 0x0fb3f0's call through
   slot 29 shows (see LateralFromLineShare). */
extern "C" float LateralFromRoomShare(void *self, float x, int i)
{
    short a, b;
    char *base = g_mapManager;
    short v;
    float d;

    _ZN11CourseAreas13GetRoadWidthsEiPsS0_(base + 12240, i, &a, &b);
    v = x >= 0.0f ? b : a;
    d = (float)v;
    d *= 0.001f;
    d -= 2.0f;
    float r;
    if (d < 0.0f)
        r = 0.0f;
    else
        r = x * d;
    return r;
}

/* @implements 0x0fb3f0 us SetLateralMode
   WHAT IT DOES: Switches the car's road line block between its two modes (when the car has its
   road record table). Mode 0, from mode 1: converts the block's value (+20) back through the
   car's virtual steps 29 and 26 into +12, zeroes +8, sets the difference +36 to +8 - +12 and
   both rates (+24, +32) to 1. Mode 1: on entry from another mode converts +12 through steps 27
   and 28 into +20; then sets +36 to the difference +16 - +20, the rate +24 to 1 + |difference|
   and +36 to the difference over the rate per 60th. Every handled call but the no-change mode 0
   ends by setting the busy flag +40.
   HOW: a switch, so the case tests come first and the case bodies after (GCC 3.3 emits the
   dispatch after the bodies). Steps 27 and 29 take (float, int): their argument loads tie in
   sched1 and retail issues the float first. `moveLength = 1; moveTime = 1;` puts the moveTime store first (the
   source-last user of the 1.0 register is issued first). +8 is reloaded after its zero store
   because cse cannot use the float constant in sub.s.
   WAITS: no
   entry: o, the car; mode 0 or 1; exit: none */
extern "C" void SetLateralMode(MapOwner *o, int mode)
{
    Phys *ph = &o->phys;
    CarBlock *c = &o->phys.car;

    if (!o->recs)
        return;
    switch (mode) {
    case 0:
        if (c->mode == 0)
            return;
        c->mode = 0;
        {
            float r = ((float (**)(void *, float, int))o->vt)[29](o, c->roomShare, ph->section);
            c->lineShare = ((float (**)(void *, int, float))o->vt)[26](o, ph->section, r);
        }
        c->lineShareTarget = 0.0f;
        c->moveRate = c->lineShareTarget - c->lineShare;
        c->moveLength = 1.0f;
        c->moveTime = 1.0f;
        break;
    case 1: {
        if (c->mode != mode) {
            c->mode = mode;
            float r = ((float (**)(void *, float, int))o->vt)[27](o, c->lineShare, ph->section);
            c->roomShare = ((float (**)(void *, int, float))o->vt)[28](o, ph->section, r);
        }
        float d = c->roomShareTarget - c->roomShare;
        c->moveRate = d;
        float a = d < 0.0f ? -d : d;
        c->moveTime = a + 1.0f;
        c->moveRate = d / c->moveTime * (1.0f / 60.0f);
        break;
    }
    }
    c->moving = 1;
}

/* @implements 0x0fb534 us FindPassingShare
   WHAT IT DOES: Finds the share of the room at which this car can pass another car. When the
   road line at the other car's section runs more than 2 beside that car the line is clear and
   the output is zeroed. Otherwise the target is the middle of the room between the car and the
   road's far edge (less 2), on the right of a car left of the centre and the other way round;
   virtual step 28 (LateralShareOfRoom) turns it into a share, stored with a flag of 1.
   HOW: the map manager's address is formed first, as in the sibling queries, so its two
   instructions count in the first block (the saved registers' order rests on those lengths);
   the other car's lateral is read again after the call.
   WAITS: no
   entry: o, the car; s, the other car's physics record; out, the share and its flag; exit: none */
extern "C" void FindPassingShare(MapOwner *o, Phys *s, Out *out)
{
    char *base = g_mapManager;
    short left, right;
    float lateral = s->lateral;
    float gap = ((Record8 *)o->recs)[s->section].f0 * 1.024f - lateral;
    float target;

    if (2.0f < gap || gap < -2.0f) {
        out->f = 0.0f;
        out->flag = 0;
        return;
    }
    _ZN11CourseAreas13GetRoadWidthsEiPsS0_(base + 12240, s->section, &left, &right);
    lateral = s->lateral;
    if (lateral < 0.0f) {
        target = (((float)right * 0.001f - lateral) - 2.0f) * 0.5f;
        target += lateral;
    } else {
        target = (((float)left * 0.001f + lateral) - 2.0f) * 0.5f;
        target -= lateral;
    }
    out->f = ((float (**)(void *, int, float))o->vt)[28](o, s->section, target);
    out->flag = 1;
}

/* @implements 0x0fb680 us FindNearCars
   WHAT IT DOES: Looks at the cars of the first list (physics +1144) and notes the near ones.
   Returns 0 when the list is empty, else 1. For each car: the room left after virtual step 24
   (gap) and the closing rate (the change of the planar distance, at +32 against +0, per 1/60
   s); while closing, gap over the rate is the time to reach it. The block's closing time is
   that time for a car whose +416 is clear (or the negated rate when there is no time and the
   gap is under 0.8 of the speed). The laterals of the two cars reached soonest, within 2
   seconds, go to +60 and +64 and their count to +68 (up to 2), sorted from left to right.
   HOW: the count is the block's own field all through: PRE loads it once before the loop and
   turns the read after the store into a copy, and because the loaded value is set again in the
   sort's loop, the inner loop's entry test is not taken for the outer one. The sort compares
   lateral j - 1 with lateral j off the block pointer. The two best times start from one
   variable, the rate's, which lives in several blocks. The second loop and the sort share i.
   WAITS: no
   entry: o, the car; exit: v0, 1 when there is a car in the list */
extern "C" int FindNearCars(MapOwner *o)
{
    Phys *ph = &o->phys;
    CarBlock *c = &o->phys.car;
    float gap[8];
    float time[8];
    Vec4 d;
    float best[3];
    float ret, near, far, rate, t;
    int i, j;

    for (i = 0; i < 2; i++) {
        gap[i] = 0.0f;
        time[i] = 0.0f;
    }
    c->closingTime = -3.4028234663852886e+38f;
    if (ph->firstCars[0] == 0)
        return 0;

    for (i = 0; i < 2; i++) {
        if (ph->firstCars[i] == 0)
            break;
        ret = ((float (**)(void *, Phys *, Phys *, int))o->vt)[24](o, ph, ph->firstCars[i], 0);
        gap[i] = (float)ph->firstBands[i] * 0.01f - ret;
        d = f_0a5e88_v(&ph->prevPos, &ph->firstCars[i]->prevPos);
        near = sqrtf(d.x * d.x + d.z * d.z);
        d = f_0a5e88_v(&ph->pos, &ph->firstCars[i]->pos);
        far = sqrtf(d.x * d.x + d.z * d.z);
        rate = (far - near) / 0.016666668f;
        if (rate < 0.0f)
            time[i] = gap[i] / -rate;
        if (ph->firstCars[i]->notPlayerCar == 0) {
            if (time[i] != 0.0f)
                c->closingTime = time[i];
            else if (gap[i] < ph->speed * 0.8f)
                c->closingTime = -rate;
        }
    }

    rate = 3.4028234663852886e+38f;
    best[1] = rate;
    best[0] = rate;
    for (i = 0; i < 2; i++) {
        if (time[i] < 2.0f && 0.0f < time[i]) {
            if (time[i] < best[1]) {
                best[1] = time[i];
                c->nearLateral1 = ph->firstCars[i]->lateral;
                if (c->nearCount < 2)
                    c->nearCount++;
            }
            if (best[1] < best[0]) {
                best[2] = best[1];
                best[1] = best[0];
                best[0] = best[2];
                t = c->nearLateral1;
                c->nearLateral1 = c->nearLateral0;
                c->nearLateral0 = t;
            }
        }
    }

    for (i = 0; i < c->nearCount - 1; i++) {
        for (j = c->nearCount - 1; j > i; j--) {
            if ((&c->nearLateral0)[j - 1] > (&c->nearLateral0)[j]) {
                t = (&c->nearLateral0)[j];
                (&c->nearLateral0)[j] = (&c->nearLateral0)[j - 1];
                (&c->nearLateral0)[j - 1] = t;
            }
        }
    }
    return 1;
}

/* @implements 0x0fba10 us FindGapBetweenCars
   WHAT IT DOES: Finds the share of the room in the middle of the widest gap between the near
   cars. With no near car (+68) there is nothing to do; a single one matters only when its
   lateral (+60) is within 2.5 of the road line at this car's section. The near laterals are
   put between the two bounds of the free room (+72, +76), the widest gap between neighbours is
   found, and when its middle is 2 or more off the road line, virtual step 28
   (LateralShareOfRoom) turns it into a share, stored with a flag of 1.
   HOW: the count is read as the block's field in every test, not kept in a local: PRE then
   shares the load, and the scan loop's bound (the count plus one) is left to loop invariant
   motion, which gives retail's copy in front of the loop. The distance from the line is one
   variable in both places, its size and the gap a second, the gap's middle a third; the call
   reads the section again.
   WAITS: no
   entry: o, the car; out, the share and its flag; exit: v0, 1 when a share was found */
extern "C" int FindGapBetweenCars(MapOwner *o, struct Out *out)
{
    CarBlock *c = &o->phys.car;
    Phys *ph = &o->phys;
    float tmp[4];
    float best, mid, x, d;
    int i, bi, k;
    Record8 *recs;

    if (c->nearCount == 0)
        return 0;
    if (c->nearCount == 1) {
        k = ph->section;
        recs = (Record8 *)o->recs;
        x = c->nearLateral0 - recs[k].f0 * 1.024f;
        d = x < 0.0f ? -x : x;
        if (2.5f < d)
            return 0;
    }
    k = ph->section;
    recs = (Record8 *)o->recs;
    tmp[0] = c->roomLeft;
    for (i = 0; i < c->nearCount; i++)
        tmp[i + 1] = (&c->nearLateral0)[i];
    tmp[i + 1] = c->roomRight;
    bi = 0;
    best = 0.0f;
    for (i = 0; i < c->nearCount + 1; i++) {
        d = tmp[i] - tmp[i + 1];
        if (d < 0.0f)
            d = -d;
        if (best < d) {
            best = d;
            bi = i;
        }
    }
    mid = best * 0.5f + tmp[bi];
    x = mid - recs[k].f0 * 1.024f;
    if (x < 2.0f && -2.0f < x)
        return 0;
    out->f = ((float (**)(void *, int, float))o->vt)[28](o, ph->section, mid);
    out->flag = 1;
    return 1;
}

/* @implements 0x0fbbe8 us FindCarTowardsLine
   WHAT IT DOES: Picks a car to react to. The target is the road record (from the car's virtual
   step 54 with physics +428 and 10) first float times 1.024; the gap is the target less the
   car's +444. Each of the two cars of the first list (+1144, stopping at a null entry) is
   passed to virtual step 24 (mode 0); when the result exceeds its band (+1172, hundredths)
   and that car's +444 lies on the gap's side of this car and within 1.5 of the target, that
   car is returned. Then the same for the second list (+1200, band +1228 negated, mode 1).
   Returns null when none qualifies.
   HOW: the vtable, the car's +444 and the list entry are re-read after each call (the calls
   may change them), and the band literals are reloaded for each loop. The second list's null
   entry breaks to the final return: a `return 0` there of its own lets sched1 move the result's
   zero set into the loop body (speculative interblock motion), which keeps the result live
   across the loop in v1.
   WAITS: no
   entry: o, the car; exit: v0, the car to react to or null */
extern "C" Phys *FindCarTowardsLine(MapOwner *o)
{
    Phys *ph = &o->phys;
    float target, gap, ret, d, e;
    int n;

    target = ((Record8 *)o->recs)[((int (**)(void *, int, int))o->vt)[54](o, ph->section, 10)].f0 * 1.024f;
    gap = target - ph->lateral;
    for (n = 0; n < 2; n++) {
        if (ph->firstCars[n] == 0)
            break;
        ret = ((float (**)(void *, Phys *, Phys *, int))o->vt)[24](o, ph, ph->firstCars[n], 0);
        if ((float)ph->firstBands[n] * 0.01f < ret) {
            d = ph->firstCars[n]->lateral - ph->lateral;
            e = ph->firstCars[n]->lateral - target;
            if (gap < 0.0f) {
                if (d < 0.0f && -1.5f < e)
                    return ph->firstCars[n];
            } else {
                if (0.0f < d && e < 1.5f)
                    return ph->firstCars[n];
            }
        }
    }
    for (n = 0; n < 2; n++) {
        if (ph->secondCars[n] == 0)
            break;
        ret = ((float (**)(void *, Phys *, Phys *, int))o->vt)[24](o, ph, ph->secondCars[n], 1);
        if ((float)ph->secondBands[n] * -0.01f < ret) {
            d = ph->secondCars[n]->lateral - ph->lateral;
            e = ph->secondCars[n]->lateral - target;
            if (gap < 0.0f) {
                if (d < 0.0f && -1.5f < e)
                    return ph->secondCars[n];
            } else {
                if (0.0f < d && e < 1.5f)
                    return ph->secondCars[n];
            }
        }
    }
    return 0;
}

/* @implements 0x0fbe28 us KeepInFreeRoom
   WHAT IT DOES: Works out the free room across the road beside the cars of the two lists and
   moves this car back into it. The room starts as the road's two edges less 2 (+72 left, +76
   right); each car of the lists (+1144 and +1200) that virtual step 24 puts past its band
   takes away the room from its lateral on, plus or minus 3, on its side of this car. When the
   road line lies outside the room, the target share is the car's own lateral (virtual step 28)
   and step 30 switches to room shares; when only the car does, step 30 goes to line shares.
   HOW: the bound in the two car loops is a variable of its own (f1); the value of the two room
   tests is one variable, in f12 because the car's lateral is step 28's third argument. The
   clear-bit arm comes first and holds the call the other arm jumps into. List entries and the
   car's lateral are read again after each call.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void KeepInFreeRoom(MapOwner *o)
{
    char *base = g_mapManager;
    char *areas = base + 12240;
    Phys *ph = &o->phys;
    CarBlock *c = &o->phys.car;
    short lo, hi;
    float h, ret;
    int n, flags;

    _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, ph->section, &lo, &hi);
    c->roomLeft = -((float)lo * 0.001f - 2.0f);
    c->roomRight = (float)hi * 0.001f - 2.0f;
    for (n = 0; n < 2; n++) {
        if (ph->firstCars[n] == 0)
            break;
        ret = ((float (**)(void *, Phys *, Phys *, int))o->vt)[24](o, ph, ph->firstCars[n], 0);
        if ((float)ph->firstBands[n] * 0.01f < ret) {
            float bound;
            if (ph->firstCars[n]->lateral - ph->lateral < 0.0f) {
                bound = ph->firstCars[n]->lateral + 3.0f;
                if (c->roomLeft < bound)
                    c->roomLeft = bound;
            } else {
                bound = ph->firstCars[n]->lateral - 3.0f;
                if (bound < c->roomRight)
                    c->roomRight = bound;
            }
        }
    }
    for (n = 0; n < 2; n++) {
        if (ph->secondCars[n] == 0)
            break;
        ret = ((float (**)(void *, Phys *, Phys *, int))o->vt)[24](o, ph, ph->secondCars[n], 1);
        if ((float)ph->secondBands[n] * -0.01f < ret) {
            float bound;
            if (ph->secondCars[n]->lateral - ph->lateral < 0.0f) {
                bound = ph->secondCars[n]->lateral + 3.0f;
                if (c->roomLeft < bound)
                    c->roomLeft = bound;
            } else {
                bound = ph->secondCars[n]->lateral - 3.0f;
                if (bound < c->roomRight)
                    c->roomRight = bound;
            }
        }
    }
    flags = 0;
    h = ((Record8 *)o->recs)[ph->section].f0 * 1.024f;
    if (h < c->roomLeft)
        flags = 1;
    else if (c->roomRight < h)
        flags = 1;
    h = ph->lateral;
    if (h < c->roomLeft)
        flags |= 2;
    else if (c->roomRight < h)
        flags |= 2;
    if (flags == 0)
        return;
    if ((flags & 1) == 0) {
        ((void (**)(void *, int))o->vt)[30](o, 0);
    } else {
        c->roomShareTarget = ((float (**)(void *, int, float))o->vt)[28](o, ph->section, h);
        ((void (**)(void *, int))o->vt)[30](o, 1);
    }
}

/* @implements 0x0fc138 us FollowPlayerLateral
   WHAT IT DOES: When the car block is idle (both counters zero) and its level is above 0.2,
   it aims for the player's car's share of the room (its lateral over the free width at its
   side) and calls the owner's virtual step with 1, but only when the closing time lies in the
   band the constants set. */
extern "C" void FollowPlayerLateral(MapOwner *o)
{
    CarBlock *c = &o->phys.car;
    float L;

    if (c->moving || c->holding)
        return;
    if (!(0.2f < c->bendTotal))
        return;
    L = c->closingTime;
    if (0.0f < L) {
        if (!(1.5f < L))
            return;
        if (!(L < 4.0f))
            return;
    } else {
        if (!(-10.0f < L))
            return;
    }
    c->roomShareTarget = g_playerCar->phys.roomShare;
    ((void (**)(void *, int))o->vt)[30](o, 1);
}

/* @implements 0x0fc1fc us HoldRoadSide
   WHAT IT DOES: When the car block is in state 1 and idle, sets its value to plus or minus 0.9
   from the sign of its two bounds' sum and a latch, then calls the owner's virtual step with 1.
   HOW: the latch is c->positiveSide itself, read back after the stores (cse forwards the stored 1 or 0).
   Each arm stores its constant and makes the call; cross-jumping after sched1 shares the tail
   from the store on, so each arm keeps its own vtable load. The zero arm comes first in the
   source (its -0.9 is first in the pool) and is predicted unlikely (`== 0`), so it is laid out of line.
   WAITS: no
   entry: o, the map owner; exit: none */
extern "C" void HoldRoadSide(MapOwner *o)
{
    CarBlock *c = &o->phys.car;
    float s;
    int latch;

    if (c->sideMode != 1)
        return;
    if (c->moving || c->holding)
        return;
    s = c->bendNeg + c->bendPos;
    if (s < 0.0f) {
        if (c->positiveSide == 0 && s < -0.2f)
            c->positiveSide = 1;
    } else {
        if (c->positiveSide == 1 && 0.2f < s)
            c->positiveSide = 0;
    }
    if (c->positiveSide == 0) {
        c->roomShareTarget = -0.9f;
        ((void (**)(void *, int))o->vt)[30](o, 1);
    } else {
        c->roomShareTarget = 0.9f;
        ((void (**)(void *, int))o->vt)[30](o, 1);
    }
}

/* @implements 0x0fc2e0 us ComcarSlot61Nothing
   WHAT IT DOES: An empty function. */
extern "C" void ComcarSlot61Nothing(void)
{
}

/* @implements 0x0fc2e8 us UpdateLateralTarget
   WHAT IT DOES: The car's per-frame choice of where to drive across the road. Clears the count
   of near cars, sets their two times to the float maximum and drops the hold; then, when the
   car has its road record table, runs the virtual steps 58 and 31, takes the lateral share
   step 57 finds between the near cars (hold it and move to it, step 30 with 1), and runs steps
   59 and 65. When nothing holds the car, no idle time is left and no move is running, it goes
   back to line shares (step 30 with 0) if it drives by room shares, or picks a random line
   share within 0.1 of the line, to be reached in a second, and an idle time of 1 to 2 seconds.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void UpdateLateralTarget(MapOwner *o)
{
    Phys *p = &o->phys;
    CarBlock *c = &o->phys.car;
    float share, r1, r2, t;
    int i;

    c->nearCount = 0;
    for (i = 0; i < 2; i++)
        (&c->nearLateral0)[i] = 3.4028234663852886e+38f;
    c->moving = 0;
    if (o->recs != 0) {
        ((void (**)(void *))o->vt)[58](o);
        ((void (**)(void *))o->vt)[31](o);
        if (((int (**)(void *, float *))o->vt)[57](o, &share)) {
            c->roomShareTarget = share;
            c->holding = 1;
            ((void (**)(void *, int))o->vt)[30](o, 1);
        }
        ((void (**)(void *))o->vt)[59](o);
        ((void (**)(void *))o->vt)[65](o);
    }
    if (c->moving != 0)
        return;
    if (!(c->idleTime <= 0.0f))
        return;
    if (!(c->moveTime <= 0.0f))
        return;
    c->holding = 0;
    if (c->mode != 0) {
        ((void (**)(void *, int))o->vt)[30](o, 0);
        return;
    }
    if (!(c->idleTime <= 0.0f))
        return;
    r1 = RandomStepFloat(p->random);
    t = (r1 - 0.5f) * 0.2f;
    c->moveLength = 1.0f;
    c->lineShareTarget = t;
    c->moveRate = t - c->lineShare;
    c->moveTime = 1.0f;
    r2 = RandomStepFloat(p->random);
    c->idleTime = r2 + 1.0f;
}

/* @implements 0x0fc4a8 us StepLateralMove
   WHAT IT DOES: Steps the car's sideways move. By room shares (mode 1) the line share is
   cleared and, while the move's time runs, the room share goes by the rate towards its target.
   By line shares (mode 0) the line share goes towards its target at a rate that rises to twice
   the mean at half the move's length and falls again. The share and the time step only while
   the drive state is 4; a share that reaches its target ends the move, and a move whose time is
   up is put on the target. With no move running the idle time counts down.
   HOW: a zero set at the top is what the time is tested against in both modes, and cse uses its
   register for every 0.0 up to the first join of each case (f3); the other zeros are literals. The
   move's length is a local of mode 0 and past half of the move becomes the part gone. step is one
   variable for both modes (f2). In each direction test the target is read first.
   The switch, mode 0 first, gives the second empty return of retail.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void StepLateralMove(MapOwner *o)
{
    Phys *ph = &o->phys;
    CarBlock *c = &o->phys.car;
    float zero = 0.0f;
    float step;

    switch (c->mode) {
    case 0:
        if (zero < c->moveTime) {
            float length, mean, half, part;

            length = c->moveLength;
            mean = c->moveRate / length * (1.0f / 60.0f);
            half = length * 0.5f;
            step = mean + mean;
            if (half < c->moveTime) {
                length -= c->moveTime;
                part = length / half;
            } else {
                part = c->moveTime / half;
            }
            step *= part;
            if (ph->driveState == 4) {
                c->lineShare += step;
                c->moveTime -= 1.0f / 60.0f;
            }
            if (0.0f < step) {
                if (c->lineShareTarget <= c->lineShare) {
                    c->lineShare = c->lineShareTarget;
                    c->moveTime = 0.0f;
                }
            } else if (step < 0.0f) {
                if (c->lineShareTarget >= c->lineShare) {
                    c->lineShare = c->lineShareTarget;
                    c->moveTime = 0.0f;
                }
            }
            if (c->moveTime <= 0.0f) {
                c->moveTime = 0.0f;
                c->lineShare = c->lineShareTarget;
            }
        } else {
            c->idleTime -= 1.0f / 60.0f;
            if (c->idleTime < 0.0f)
                c->idleTime = 0.0f;
        }
        break;
    case 1:
        c->lineShare = 0.0f;
        c->lineShareTarget = 0.0f;
        if (zero < c->moveTime) {
            step = c->moveRate;
            if (ph->driveState == 4) {
                c->roomShare += step;
                c->moveTime -= 1.0f / 60.0f;
            }
            if (0.0f < step) {
                if (c->roomShareTarget <= c->roomShare) {
                    c->roomShare = c->roomShareTarget;
                    c->moveTime = 0.0f;
                }
            } else if (step < 0.0f) {
                if (c->roomShareTarget >= c->roomShare) {
                    c->roomShare = c->roomShareTarget;
                    c->moveTime = 0.0f;
                }
            }
            if (c->moveTime <= 0.0f) {
                c->moveTime = 0.0f;
                c->roomShare = c->roomShareTarget;
            }
        } else {
            c->idleTime -= 1.0f / 60.0f;
            if (c->idleTime < 0.0f)
                c->moveTime = 0.0f;
        }
        break;
    }
}

/* @draft 0x0fc6e8 us MeasureRoadBend
   WHAT IT DOES: Measures the road's bend ahead of the car. The look-ahead distance is the
   speed clamped to 10..100. Starting from the heading difference between the steering target
   and physics +992, it walks the road from the point a distance / 2.5 ahead, one record per
   1.024: the heading of each road point (the record's short +4 as a turn when the car drives by
   line shares, else the course areas' heading) less the previous one, wrapped into -pi..pi, is
   summed into a negative or a positive sum, its size into a total, and the change of largest
   size is kept. Stores the change, the total, the two sums and the total over 60.
   HOW: the look-ahead is the block's field throughout; the clamp's store makes PRE put a load
   behind it, which becomes retail's copy into f22, the register the entry test reads. The walk
   runs over a copy of it (`while (0.0f < rest)`). The heading is formed in its own register and
   the quarter turn added in a second step (f13); it is formed again for the next step at the
   end of each round. The sums are a two-float array; the positive one is stored first.
   Open (12 of 328 words): peak has f27 and the loops' zero f28, retail the other way round. The
   zero ranks below peak (138 and 164 against 166); a use in the loop that is gone before the first
   scheduling pass would put it between peak and the turn's half, as retail; a lasting one, too high.
   The sizes, or the record's heading, through an inline function leave every rank as it is; the wrap
   into -pi..pi through one is further off.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void MeasureRoadBend(MapOwner *o)
{
    Phys *ph = &o->phys;
    CarBlock *c = &o->phys.car;
    char *base = g_mapManager;
    char *areas = base + 12240;
    float acc[2];
    float sum, peak, rest, ang, t, w, d, ab;
    int i;

    c->lookAhead = ph->speed;
    if (100.0f < c->lookAhead)
        c->lookAhead = 100.0f;
    if (c->lookAhead < 10.0f)
        c->lookAhead = 10.0f;
    sum = 0.0f;
    acc[1] = sum;
    peak = sum;
    rest = c->lookAhead;
    acc[0] = sum;

    ang = AngleDifference(c->steerTarget, ph->velHeading);
    t = ang + ph->velHeading;
    if (3.1415927f < t)
        t -= 6.2831855f;
    else if (t < -3.1415927f)
        t += 6.2831855f;
    i = ph->section;
    i += (int)(c->lookAhead / 2.5f);
    i = _ZN11CourseAreas9WrapIndexEi(areas, i);
    if (ang < 0.0f)
        acc[0] += ang;
    else
        acc[1] += ang;
    ab = ang;
    if (ang < 0.0f)
        ab = -ang;
    sum += ab;

    if (c->mode == 0) {
        while (0.0f < rest) {
            w = (float)-((RoadRec *)(o->recs + i * 8))->s4 * 3.1415927f * (1.0f / 32768.0f);
            w += 1.5707964f;
            if (3.1415927f < w)
                w -= 6.2831855f;
            else if (w < -3.1415927f)
                w += 6.2831855f;
            d = AngleDifference(t, w);
            ang = d;
            if (3.1415927f < d)
                ang = d - 6.2831855f;
            else if (d < -3.1415927f)
                ang = d + 6.2831855f;
            if (ang < 0.0f)
                acc[0] += ang;
            else
                acc[1] += ang;
            ab = ang;
            if (ang < 0.0f)
                ab = -ang;
            sum += ab;
            ab = ang;
            if (ang < 0.0f)
                ab = -ang;
            if (peak < ab)
                peak = ang;
            w = (float)-((RoadRec *)(o->recs + i * 8))->s4 * 3.1415927f * (1.0f / 32768.0f);
            w += 1.5707964f;
            if (3.1415927f < w)
                w -= 6.2831855f;
            else if (w < -3.1415927f)
                w += 6.2831855f;
            rest -= 1.024f;
            t = w;
            i = _ZN11CourseAreas9WrapIndexEi(areas, i + 1);
        }
    } else {
        while (0.0f < rest) {
            w = _ZN11CourseAreas15GetPointHeadingEi(areas, i) + 1.5707964f;
            if (3.1415927f < w)
                w -= 6.2831855f;
            else if (w < -3.1415927f)
                w += 6.2831855f;
            ang = t - w;
            if (3.1415927f < ang)
                ang -= 6.2831855f;
            else if (ang < -3.1415927f)
                ang += 6.2831855f;
            if (ang < 0.0f)
                acc[0] += ang;
            else
                acc[1] += ang;
            ab = ang;
            if (ang < 0.0f)
                ab = -ang;
            sum += ab;
            ab = ang;
            if (ang < 0.0f)
                ab = -ang;
            if (peak < ab)
                peak = ang;
            w = _ZN11CourseAreas15GetPointHeadingEi(areas, i) + 1.5707964f;
            if (3.1415927f < w)
                w -= 6.2831855f;
            else if (w < -3.1415927f)
                w += 6.2831855f;
            rest -= 1.024f;
            t = w;
            i = _ZN11CourseAreas9WrapIndexEi(areas, i + 1);
        }
    }
    c->bendPeak = peak;
    c->bendTotal = sum;
    c->bendRate = sum * (1.0f / 60.0f);
    c->bendPos = acc[1];
    c->bendNeg = acc[0];
}

/* @implements 0x0fcc08 us StartWobble
   WHAT IT DOES: Car road sampling: when the road line block's counter (+128) is clear and the
   physics state (+1020) is 4, it samples the road line three times along the car's distance
   (steps of the speed), sums half the angle differences into +144, keeps the last index at
   +132, scales the sum by a random factor of 0.8 to 1.2, sets +140 to a random 2.5 to 3.5,
   sets the counter and clears +136.
   HOW: the distance is cut to a whole number in the index's own variable before it is wrapped,
   which ranks the index ahead of the areas pointer (s2, s3).
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void StartWobble(MapOwner *o)
{
    char *base = g_mapManager;
    char *areas = base + 12240;
    CarBlock *c = &o->phys.car;
    Phys *p = &o->phys;
    int n, idx;
    float d, prev, cur, sum;

    if (c->wobbling != 0)
        return;
    if (p->driveState != 4)
        return;
    d = (float)p->section;
    cur = _ZN11CourseAreas15GetPointHeadingEi(areas, p->section);
    sum = 0.0f;
    for (n = 0; n < 3; n++) {
        prev = cur;
        d = d + p->speed;
        idx = (int)d;
        idx = _ZN11CourseAreas9WrapIndexEi(areas, idx);
        cur = _ZN11CourseAreas15GetPointHeadingEi(areas, idx);
        sum = sum + AngleDifference(cur, prev) * 0.5f;
    }
    c->wobbleSize = sum;
    c->wobbleIndex = idx;
    c->wobbleSize = c->wobbleSize * ((RandomStepFloat(p->random) * 0.4f - 0.2f) + 1.0f);
    c->wobblePeriod = (RandomStepFloat(p->random) + 3.0f) - 0.5f;
    c->wobbling = 1;
    c->wobbleTime = 0.0f;
}

/* @implements 0x0fcd88 us StepWobble
   WHAT IT DOES: Per-frame step of the car's wobble: while one runs, its value rises to the size
   in half the period and falls back in the other half; the car's slip is its absolute value, at
   most 1. When the period is over, or the car is past the road point the wobble was measured
   to, the value is added to the heading and the wobble ends.
   HOW: the two floats handed to AngleDiffWrap are separate locals (fa0 at sp+0, fa1 at sp+4),
   not array elements: &fa[1] is computed into a pseudo first (a two-insn chain, so sched1
   issues it before a0 = sp); the address of a scalar local is emitted straight into the
   argument register. The slip is cleared as an integer.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void StepWobble(MapOwner *o)
{
    Phys *p = &o->phys;
    CarBlock *c = &o->phys.car;
    int over;
    float half, value, ab, v, r, time;
    float fa0, fa1;

    int running;

    over = 0;
    running = c->wobbling;
    *(int *)&o->slip = 0;
    if (running == 0)
        return;
    value = c->wobbleTime;
    half = c->wobblePeriod * 0.5f;
    if (value < half) {
        r = value / half;
        value = c->wobbleSize * r;
    } else {
        float size = c->wobbleSize;
        float q = (value - half) / half;
        value = size - size * q;
    }
    ab = value;
    if (value < 0.0f)
        ab = -value;
    o->slip = ab;
    v = (ab < 1.0f) ? ab : 1.0f;
    o->slip = v;
    c->wobble = value;
    time = c->wobbleTime + 0.016666668f;
    c->wobbleTime = time;
    if (c->wobblePeriod <= time)
        over = 1;
    fa1 = (float)c->wobbleIndex;
    fa0 = (float)p->section;
    if ((int)AngleDiffWrap(&fa0, &fa1) >= 0)
        over = 1;
    if (over == 0)
        return;
    c->heading = c->heading + c->wobble;
    c->wobbling = 0;
    c->wobble = 0.0f;
}

/* @implements 0x0fcec0 us SetBelowLevel
   WHAT IT DOES: Sets the gas bits (0x700) full in the flag word at +7692 of the object. */
extern "C" void SetBelowLevel(FlagHolder *p)
{
    p->flags |= 0x700;
}

/* @implements 0x0fced0 us UpdateBendLevel
   WHAT IT DOES: Works the pedals from the bend rate (+116 of its road line block) and a level, the
   time scale times the value at +8 of the block at +7996: below the level it sets the gas
   full; otherwise it clears it, sets the brake full at twice the level or more and calls the
   car's virtual step 62 at the level or more. Then, while the physics speed is under 5.5 and
   the gas is clear, it sets the gas full and clears the brake.
   HOW: a bitfield store is expanded on the outermost object, so the pedal stores take the car's
   alias set and the floats read through the sub-object pointers e and c reload after each (the
   time scale, read off the car pointer at a known offset, is not). c is declared before e
   (lower pseudo, so it wins the global-alloc tie and gets v1) but set after it.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void UpdateBendLevel(MapOwner *o)
{
    Phys *ph = &o->phys;
    CarBlock *c;
    EightBlock *e;

    o->bits.gas = 0;
    o->bits.brake = 0;
    e = &o->e;
    c = &o->phys.car;
    if (c->bendRate < e->stepMax * o->timeScale) {
        o->bits.gas = 7;
    } else {
        o->bits.gas = 0;
        if (e->stepMax * o->timeScale + e->stepMax * o->timeScale <= c->bendRate)
            o->bits.brake = 7;
        if (e->stepMax * o->timeScale <= c->bendRate)
            ((void (**)(void *))o->vt)[62](o);
    }
    if (!(ph->speed < 5.5f))
        return;
    if (o->bits.gas == 0) {
        o->bits.gas = 7;
        o->bits.brake = 0;
    }
}

/* @implements 0x0fcfd8 us ComcarDriveStep
   WHAT IT DOES: Per-frame road update: runs the car's sub-step, feeds the follower the physics
   values and the drive bits 14 and 15, runs the two drive-bit helpers; when the physics flag
   +972 is set it adds the follower's +76 to the car's +6648 accumulator and, while the block's
   +152 timer is positive, adds a grip term (the timer over the grip record's +388, squared above
   60, times its +392, times 9.8 / 0.32) and counts the timer down by 1/60 to zero. Then it sets
   the physics +1088 to 0.225 and, when the follower's +124 and +36 are clear and the car is not
   being replayed, sets +124 to 1.
   HOW: the zero the timer is tested against and the squared ratio are one variable (f3 in
   retail): set twice, it is not a constant that local-alloc moves into the next block, so its
   first set stays in front of the +972 branch.
   The ratio is squared in place. The whole term is written in both arms: each product is then a
   block-local chain in f0 with its constants in f1, and the equal tails are joined late.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void ComcarDriveStep(MapOwner *o)
{
    Phys *ph = &o->phys;
    Follow *q = &o->follow;
    CarBlock *c = &o->phys.car;
    DriveBits *bits = &o->bits;

    CarWheelSpinStep(o);
    CarEngineStep(q, ph->pushAngle, ph->speed, ph->drivenDown);
    ComcarEngineStepGear(q, bits->b14, bits->b15, ph->driveState);
    CarGasStep(o, bits);
    CarBrakeStep(o, bits);
    float ratio = 0.0f;
    if (ph->drivenDown != 0) {
        float acc = o->phys.driveForce + q->wheelForce;
        o->phys.driveForce = acc;
        if (ratio < c->gripTime) {
            GripParams *g = c->grip;
            if (g->gripTime <= 60.0f) {
                o->phys.driveForce = acc + c->gripTime / g->gripTime * g->gripForce * 9.8f / 0.32f;
            } else {
                ratio = c->gripTime / g->gripTime;
                ratio *= ratio;
                o->phys.driveForce = acc + ratio * g->gripForce * 9.8f / 0.32f;
            }
            float n = c->gripTime - 1.0f / 60.0f;
            c->gripTime = n;
            if (n < 0.0f)
                c->gripTime = 0.0f;
        }
    }
    ph->sideShare = 0.225f;
    if (q->brake == 0.0f && o->replayState != 2 && q->pedal == 0.0f)
        q->brake = 1.0f;
}

/* @implements 0x0fd184 us UpdateSteering
   WHAT IT DOES: Per-frame steering update. It stores the car's virtual step 55 value (the
   steering target) at +112 of the road line block, clamps its difference from the heading
   (+124) between the two bounds of the block at +7996 (each times the time scale and +9668),
   and moves the heading step (+120) half way to it (30/60 per frame). It stores the negated
   Atan2 of the physics +224/+232 at +1108; when physics +1020 is 3 or more it adds the step to
   the heading and wraps it into -pi..pi. It then sets physics +912 to the heading's
   difference from the wrapped angle +20 plus a quarter turn, plus +148, each scaled by 1/60
   and divided by 0.05, wrapped into -pi..pi; and +916 to the heading's difference from +964
   scaled by 1/60 (divided by 0.05 when +1020 is 3 or more).
   HOW: the angle differences are assigned to the variables that live across blocks (x, f0):
   the call result's copy is then not a block-local pseudo, so local-alloc does not tie d to
   it (a dying local input ties the output to its quantity and to the return register f0).
   Untied, the +148 load takes f0 first, d takes f1 and the three constants f2..f4. d and the
   sum f1 are separate variables: the sum is used in later blocks (global), d is not.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void UpdateSteering(MapOwner *o)
{
    EightBlock *e = &o->e;
    Phys *ph = &o->phys;
    CarBlock *c = &o->phys.car;
    float target, x, hi, lo, a, f0, f1, s, d;
    union Angle sp;

    target = ((float (**)(void *))o->vt)[55](o);
    c->steerTarget = target;
    x = AngleDifference(target, c->heading);
    hi = e->stepMax * o->timeScale * o->steerScale;
    if (hi < x) {
        x = hi;
    } else {
        lo = e->stepMin * o->timeScale * o->steerScale;
        if (x < lo)
            x = lo;
    }
    x = AngleDifference(x, c->headingStep);
    c->headingStep = c->headingStep + x * 30.0f * (1.0f / 60.0f);
    f0 = Atan2Poly(ph->velX, ph->velZ);
    f0 = -f0;
    ph->travelAngle = f0;
    if (ph->driveState >= 3) {
        s = c->heading + c->headingStep;
        c->heading = s;
        if (3.1415927f < s)
            c->heading = s - 6.2831855f;
        else if (s < -3.1415927f)
            c->heading = s + 6.2831855f;
    }
    sp.a = ph->yaw + 1.5707964f;
    WrapAngleSplitTurn(&sp);
    a = sp.a;
    if (3.1415927f < a)
        a = a - 6.2831855f;
    else if (a < -3.1415927f)
        a = a + 6.2831855f;
    f0 = AngleDifference(c->heading, a);
    d = f0 * (1.0f / 60.0f);
    d = d / 0.05f;
    ph->yawCorrection = d;
    f0 = c->wobble * (1.0f / 60.0f);
    f0 = f0 / 0.05f;
    f1 = d + f0;
    ph->yawCorrection = f1;
    if (3.1415927f < f1)
        ph->yawCorrection = f1 - 6.2831855f;
    else if (f1 < -3.1415927f)
        ph->yawCorrection = f1 + 6.2831855f;
    x = AngleDifference(c->heading, ph->turnAngle);
    if (ph->driveState >= 3) {
        f0 = x * (1.0f / 60.0f);
        f0 = f0 / 0.05f;
        ph->turnCorrection = f0;
    } else {
        ph->turnCorrection = x * (1.0f / 60.0f);
    }
}
