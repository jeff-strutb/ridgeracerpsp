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
    char m0[72];
    float low;
    char m76[28];
    float high;
};

struct FlagHolder {
    char m0[7692];
    int flags;
};

struct EightBlock {
    char m0[8];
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
    char m48[8];
    float closingTime;
    float m60;
    float m64;
    int m68;
    float m72;
    float m76;
    char m80[8];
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
    unsigned int belowLevel : 3;
    unsigned int aboveLevel : 3;
    unsigned int b14 : 1;
    unsigned int b15 : 1;
    unsigned int flagHigh : 16;
};

/* The course follower (+7816 of the car). */
struct Follow {
    char p0[36];
    float m36;
    char p40[36];
    float m76;
    char p80[44];
    float m124;
};

/* What the road line block's +156 points to. */
struct GripParams {
    char p0[388];
    float m388;
    float m392;
};

struct Phys {
    Vec4 pos;              /* 0 */
    char p16[4];
    float yaw;
    char p24[8];
    Vec4 m32;
    char p48[176];
    float velX;
    char p228[4];
    float velZ;
    char p236[180];
    int m416;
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
    float m856;            /* the car's +6648 */
    char p860[52];
    float yawCorrection;
    float turnCorrection;
    char p920[44];
    float turnAngle;
    char p968[4];
    int m972;
    char p976[16];
    float m992;
    char p996[24];
    int driveState;
    char p1024[36];
    float accelG;
    char p1064[24];
    float m1088;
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
    char m4[2124];
    float posX;
    float posZ;
    char p2136[4];
    float height;
    float distance;
    char p2148[3644];
    Phys phys;
    char p7680[12];
    /* The drive bits: two three-bit height bands (0x700: below the level, 0x3800: well above
       it). A bitfield store is expanded on the outermost object (the car), so it carries the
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
void f_0fe674(void *o);
void f_0bbcb0(Follow *q, float a, float b, int c);
void f_0bb480(Follow *q, int a, int b, int c);
void f_0fe1b8(void *o, DriveBits *bits);
void f_0fe2a8(void *o, DriveBits *bits);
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

/* @draft 0x0fb534 us f_0fb534
   WHAT IT DOES: Looks up the road record of the segment's index and the owner's road line
   values for it, and when the lateral value lies inside -2 to 2 it calls the owner's virtual
   step 28 with the sum or difference of the two bounds and writes the result and a flag to the
   out pair; otherwise it zeroes the out pair.
   Remaining difference: register choice only; retail gives s to s1 and out to s0, here the
   other way round (global allocation order of the two parameters).
   Cycle 2026-11-16 (lreg stats): o = pseudo 181 (4 refs, 59 insns), s = 182 (5 refs, 59 insns),
   out = 183 (5 refs, 55 insns). global.c takes them by floor_log2(refs) * REG_FREQ / live
   length, so s, whose refs are in the entry and post-call blocks, outranks out, whose refs are
   split between the zeroing and the result blocks; s gets s0, out s1, o s2. Retail needs
   out's frequency-weighted priority above s's; with equal ref counts and out already the
   shorter range, only block frequencies (branch prediction of the range test) can move it.
   No source change made; next lever to analyse is the shape of the range test. */
extern "C" void f_0fb534(char *o, char *s, char *out)
{
    char *recs = *(char **)(o + 10116);
    float m = FLD(s, 444);
    float t = FLD(recs + INT(s, 428) * 8, 0) * 1.024f - m;
    short a, b;
    float t2, res;

    if (2.0f < t || t < -2.0f) {
        FLD(out, 0) = 0.0f;
        INT(out, 4) = 0;
        return;
    }
    char *base = g_mapManager;

    _ZN11CourseAreas13GetRoadWidthsEiPsS0_(base + 12240, INT(s, 428), &a, &b);
    m = FLD(s, 444);
    if (m < 0.0f) {
        t2 = (((float)b * 0.001f - m) - 2.0f) * 0.5f;
        t2 += m;
    } else {
        t2 = (((float)a * 0.001f + m) - 2.0f) * 0.5f;
        t2 -= m;
    }
    res = ((float (*)(void *, int, float))((*(void ***)o)[28]))(o, INT(s, 428), t2);
    FLD(out, 0) = res;
    INT(out, 4) = 1;
}

/* @draft 0x0fb680 us f_0fb680
   WHAT IT DOES: Returns 0 when the first car of the first list (physics +1144) is null, else 1.
   For each car of that list: the band left over after virtual step 24 (gap), and the closing
   rate (the change of the planar distance, at +32 against +0, per 1/60 s); while closing,
   gap over the rate is the time to reach it. The block's +56 is that time for a car whose
   +416 is clear (or the negated rate when there is no time and the gap is under 0.8 of the
   speed). Then the two shortest times under 2 go in order to +56..+64 with the cars' +444
   at +60/+64, counting at +68 (up to 2), and +56..+64 are sorted.
   Remaining difference (26 of 228 words, same size):
   (1) The best-time init: the loop's read of best[1] is partially redundant, so GCSE's PRE
   copies each store's value into a reaching register; local copy-prop then rewrites the init
   store to use the constant's own register, which so stays live past the copy and cannot
   share the reaching register's FPR (retail: one f2 for the constant and best[1], stores in
   the order +80, +84; here f0 and +84 first).
   (2) The sort: cse1 already gives the inner loop's start `n - 1` the outer test's register,
   so CPROP and PRE turn the inner entry test into a reaching register (`li 1` at entry, a
   copy in the latch). Retail has a separate start register (set at entry and, in the latch,
   from the hoisted bound) and computes the entry test with slt each time. `j > i` for
   `i < j` compiles the same (one canonical compare). The source form is not found.
   Settled from the bytes: loop 2 and the sort reuse i (the sort's later use keeps loop 2 from
   being reversed, check_dbra_loop); the sort indexes off the block (c + 4j, displacement 56),
   which ranks c above o in global allocation; `c->m68 = n + 1; n++;` gives the separate sum
   that sched1 hoists above the `n < 2` test (`++n` adds into n). */
extern "C" int f_0fb680(MapOwner *o)
{
    Phys *ph = &o->phys;
    CarBlock *c = &o->phys.car;
    float gap[8];
    float time[8];
    Vec4 d;
    float best[3];
    float ret, near, far, rate, t;
    int i, j, n;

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
        d = f_0a5e88_v(&ph->m32, &ph->firstCars[i]->m32);
        near = sqrtf(d.x * d.x + d.z * d.z);
        d = f_0a5e88_v(&ph->pos, &ph->firstCars[i]->pos);
        far = sqrtf(d.x * d.x + d.z * d.z);
        rate = (far - near) / 0.016666668f;
        if (rate < 0.0f)
            time[i] = gap[i] / -rate;
        if (ph->firstCars[i]->m416 == 0) {
            if (time[i] != 0.0f)
                c->closingTime = time[i];
            else if (gap[i] < ph->speed * 0.8f)
                c->closingTime = -rate;
        }
    }

    best[0] = 3.4028234663852886e+38f;
    best[1] = 3.4028234663852886e+38f;
    n = c->m68;
    for (i = 0; i < 2; i++) {
        if (time[i] < 2.0f && 0.0f < time[i]) {
            if (time[i] < best[1]) {
                best[1] = time[i];
                c->m64 = ph->firstCars[i]->lateral;
                if (n < 2) {
                    c->m68 = n + 1;
                    n++;
                }
            }
            if (best[1] < best[0]) {
                best[2] = best[1];
                best[1] = best[0];
                best[0] = best[2];
                t = c->m64;
                c->m64 = c->m60;
                c->m60 = t;
            }
        }
    }

    for (i = 0; i < n - 1; i++) {
        for (j = n - 1; i < j; j--) {
            if ((&c->closingTime)[j + 1] < (&c->closingTime)[j]) {
                t = (&c->closingTime)[j + 1];
                (&c->closingTime)[j + 1] = (&c->closingTime)[j];
                (&c->closingTime)[j] = t;
            }
        }
    }
    return 1;
}

/* @draft 0x0fba10 us f_0fba10
   WHAT IT DOES: Virtual-step query on the car's road line block. The sample count (+68) is 0:
   none; 1: the first sample (+60) must lie within 2.5 of the road record's first float times
   1.024. The samples are copied between +72 and +76 into a small array, the largest gap
   between neighbours is found, and when half that gap plus the sample before it, less the
   record's float times 1.024, lies outside (-2, 2) the car's virtual step 28 is called with
   physics +428 and its float result and a flag of 1 are stored to the output.
   Remaining difference (468 against 472 bytes, otherwise one word of shift): retail computes
   the scan loop's bound `mode + 1` in mode's register for the rotated entry test and copies it
   (`move a3,a2`) in the preheader. Here GCSE's PRE finds the bottom test's `mode + 1`
   redundant with the entry test's (reaching reg) and CPROP pass 2 propagates the copy away;
   retail's copy is what loop invariant motion and cse2 leave when PRE does not remove it.
   The source form that keeps PRE from firing is not found. Settled from the bytes: the call
   re-reads physics +428 (b stays live in t1); tmp[i + 1] takes +76 with the fill loop's
   counter; the record address is formed in place (shift first); the mode 1 absolute value is
   a second variable (bc1f with mov.s in the slot); the middle of the widest gap (f12) is the
   third argument of step 28. */
extern "C" int f_0fba10(MapOwner *o, struct Out *out)
{
    CarBlock *c = &o->phys.car;
    Phys *ph = &o->phys;
    float tmp[4];
    float best, x, d;
    int mode, i, bi, k;
    char *recs;

    mode = c->m68;
    if (mode == 0)
        return 0;
    if (mode == 1) {
        k = ph->section;
        recs = o->recs;
        x = c->m60 - ((Record8 *)recs)[k].f0 * 1.024f;
        d = x < 0.0f ? -x : x;
        if (2.5f < d)
            return 0;
    }
    k = ph->section;
    recs = o->recs;
    tmp[0] = c->m72;
    for (i = 0; i < mode; i++)
        tmp[i + 1] = (&c->m60)[i];
    tmp[i + 1] = c->m76;
    best = 0.0f;
    bi = 0;
    for (i = 0; i < mode + 1; i++) {
        d = tmp[i] - tmp[i + 1];
        if (d < 0.0f)
            d = -d;
        if (best < d) {
            best = d;
            bi = i;
        }
    }
    x = best * 0.5f + tmp[bi];
    d = x - ((Record8 *)recs)[k].f0 * 1.024f;
    if (d < 2.0f && -2.0f < d)
        return 0;
    out->f = ((float (**)(void *, int, float))o->vt)[28](o, ph->section, x);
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

/* @draft 0x0fbe28 us f_0fbe28
   WHAT IT DOES: Sets the car's height box (+72 lower, +76 upper, from the road point's two
   shorts at physics +428), then narrows it by the cars of the two lists (+1144 and +1200, as
   in 0x0fbbe8): a car passing virtual step 24 against its band raises the lower bound to its
   +444 plus 3 when it is below this car, or lowers the upper bound to its +444 less 3 when
   above. When the road record's height (first float times 1.024) or the car's +444 lies
   outside the box: if the record does, the block's +16 is set from virtual step 28 and step 30
   is called with 1; otherwise step 30 is called with 0.
   HOW: step 28 (the lateral as a share of the room) takes the car's lateral as its third
   argument, so the box tests keep it in f12; the clear-bit arm comes first in the source and
   holds the `lw; jalr` tail the other arm jumps into. Remaining difference: 12/196
   words: the bound in the two car loops is in f1 in retail and in f12 here, so it is a variable
   of its own there and not the h of the box tests. Settled
   from the bytes: the call result is taken before the band is computed; list entries and the
   car's +444 are re-read after each call through the physics pointer; step 28 re-reads +428. */
extern "C" void f_0fbe28(MapOwner *o)
{
    char *base = g_mapManager;
    char *areas = base + 12240;
    Phys *ph = &o->phys;
    CarBlock *c = &o->phys.car;
    short lo, hi;
    float h, ret;
    int n, flags;

    _ZN11CourseAreas13GetRoadWidthsEiPsS0_(areas, ph->section, &lo, &hi);
    c->m72 = -((float)lo * 0.001f - 2.0f);
    c->m76 = (float)hi * 0.001f - 2.0f;
    for (n = 0; n < 2; n++) {
        if (ph->firstCars[n] == 0)
            break;
        ret = ((float (**)(void *, Phys *, Phys *, int))o->vt)[24](o, ph, ph->firstCars[n], 0);
        if ((float)ph->firstBands[n] * 0.01f < ret) {
            if (ph->firstCars[n]->lateral - ph->lateral < 0.0f) {
                h = ph->firstCars[n]->lateral + 3.0f;
                if (c->m72 < h)
                    c->m72 = h;
            } else {
                h = ph->firstCars[n]->lateral - 3.0f;
                if (h < c->m76)
                    c->m76 = h;
            }
        }
    }
    for (n = 0; n < 2; n++) {
        if (ph->secondCars[n] == 0)
            break;
        ret = ((float (**)(void *, Phys *, Phys *, int))o->vt)[24](o, ph, ph->secondCars[n], 1);
        if ((float)ph->secondBands[n] * -0.01f < ret) {
            if (ph->secondCars[n]->lateral - ph->lateral < 0.0f) {
                h = ph->secondCars[n]->lateral + 3.0f;
                if (c->m72 < h)
                    c->m72 = h;
            } else {
                h = ph->secondCars[n]->lateral - 3.0f;
                if (h < c->m76)
                    c->m76 = h;
            }
        }
    }
    flags = 0;
    h = ((Record8 *)o->recs)[ph->section].f0 * 1.024f;
    if (h < c->m72)
        flags = 1;
    else if (c->m76 < h)
        flags = 1;
    h = ph->lateral;
    if (h < c->m72)
        flags |= 2;
    else if (c->m76 < h)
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

/* @implements 0x0fc2e0 us f_0fc2e0
   WHAT IT DOES: An empty function. */
extern "C" void f_0fc2e0(void)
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

    c->m68 = 0;
    for (i = 0; i < 2; i++)
        (&c->m60)[i] = 3.4028234663852886e+38f;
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

/* @draft 0x0fc4a8 us f_0fc4a8
   WHAT IT DOES: Updates the car block's two sweep floats from its state word (+0): state 1
   zeroes +8 and +12 and, while the timer at +24 runs, moves the sweep at +20 by the rate at +36
   towards its limit at +16; state 0 moves the sweep at +12 towards the limit at +8 by a rate
   shaped as a triangle over the length at +32 (peak 2 * rate at the half way point). Each
   steps the timer down by 1/60 when the stage word at +1020 of the block before is 4, stops
   at the limit and zeroes the timer when it is reached. With no timer left the idle timer at
   +28 runs down and clamps at zero.
   Remaining difference (112 of 144 words, 568 against 576 bytes): the layout, the order of the
   arms (case 1 first, as retail's chain tests 0 then 1) and the clamp match; the float registers
   differ (zero is f2 and the rate f3 here; retail has zero f3, rate f2, and in state 0 the timer
   f4 and the length f3 where here they are f5 and f4). Written with literal 0.0f instead of
   `zero`, the stores of the zero are reloaded from the stored words (lwc1 from +12). Cause of
   retail's global-alloc order not found.
   The 8 bytes: retail's timer checks of both states (sweep not yet at its limit) branch to a
   second `jr ra; nop` stub (+0xa4), the default and idle exits to the first (+0x20); here all
   go to the one stub. thread_prologue_and_epilogue_insns (function.c) makes a stub only of the
   empty block before the exit or of a block holding nothing but a simple jump to it, so in
   retail a jump-only block on those exits was still there at flow2 (here the last cleanup has
   forwarded every exit to the final label; postreload shows none). A block emptied after the
   last cleanup, such as one whose only insn was a register copy that reload deleted once both
   sides shared a hard register, would give it; the source behind it is not found. */
#define SWEEP_TO_LIMIT(c, sweep, limit, k)                                                     \
    do {                                                                                       \
        if (0.0f < (k)) {                                                                      \
            float lim = FLD(c, limit);                                                         \
            float cur = FLD(c, sweep);                                                         \
            if (lim <= cur) {                                                                  \
                FLD(c, sweep) = lim;                                                           \
                FLD(c, 24) = 0.0f;                                                             \
            }                                                                                  \
        } else if ((k) < 0.0f) {                                                               \
            float lim = FLD(c, limit);                                                         \
            float cur = FLD(c, sweep);                                                         \
            if (cur <= lim) {                                                                  \
                FLD(c, sweep) = lim;                                                           \
                FLD(c, 24) = 0.0f;                                                             \
            }                                                                                  \
        }                                                                                      \
        if (FLD(c, 24) <= 0.0f) {                                                              \
            FLD(c, 24) = 0.0f;                                                                 \
            FLD(c, sweep) = FLD(c, limit);                                                     \
        }                                                                                      \
    } while (0)

extern "C" void f_0fc4a8(char *o)
{
    char *b = o + 5792;
    char *c = o + 7092;
    int st = INT(o, 7092);
    float zero = 0.0f;

    switch (st) {
    case 1: {
        FLD(c, 12) = zero;
        float t = FLD(c, 24);
        FLD(c, 8) = zero;
        if (zero < t) {
            float k = FLD(c, 36);
            if (INT(b, 1020) == 4) {
                FLD(c, 20) = FLD(c, 20) + k;
                FLD(c, 24) = t - 0.01666666753590107f;
            }
            SWEEP_TO_LIMIT(c, 20, 16, k);
        } else {
            float v = FLD(c, 28) - 0.01666666753590107f;
            FLD(c, 28) = v;
            if (v < zero)
                FLD(c, 24) = zero;
        }
        break;
    }
    case 0: {
        float t = FLD(c, 24);
        if (zero < t) {
            float len = FLD(c, 32);
            float rate = FLD(c, 36) / len;
            float half = len * 0.5f;
            rate = rate * 0.01666666753590107f;
            float k = rate + rate;
            float w;
            if (half < t)
                w = (len - t) / half;
            else
                w = t / half;
            k = k * w;
            if (INT(b, 1020) == 4) {
                FLD(c, 12) = FLD(c, 12) + k;
                FLD(c, 24) = t - 0.01666666753590107f;
            }
            SWEEP_TO_LIMIT(c, 12, 8, k);
        } else {
            float v = FLD(c, 28) - 0.01666666753590107f;
            FLD(c, 28) = v;
            if (v < zero)
                FLD(c, 28) = zero;
        }
        break;
    }
    }
}

/* @draft 0x0fc6e8 us f_0fc6e8
   WHAT IT DOES: Measures the road's bend ahead of the car. The look-ahead distance is the
   speed clamped to 10..100 (stored at +88 of the road line block). Starting from the heading
   difference between the steering target (+112) and physics +992, it walks the road from the
   index a distance / 2.5 ahead, one record per 1.024: the heading of each road point (the
   record's short +4 as a turn when the block's +0 is zero, else the course areas' heading
   query) less the previous one, wrapped into -pi..pi, is summed into a negative or a positive
   sum, its size into a total, and the change of largest size kept. Stores the change (+104),
   the total (+100), the two sums (+92, +96) and the total over 60 (+116).
   Remaining difference: 12/328 words, one cause: global-alloc takes `peak` before the two
   loop-hoisted zeros, so it gets f27 and they f28; retail has them the other way round.
   Settled from the listing: the heading is formed in its own register and the quarter turn
   added to it in a second step (f13); the positive sum is read before the negative one, which
   is stored last in the source and so first in the code (rule 59). Settled from the bytes: the
   loops are `while (0.0f < rest)` over a copy of the distance (the rotated entry test is
   predicted to enter, so reorg fills its slot from the fall-through, and CSE reads the
   distance there); the heading is recomputed for t at the end of each iteration; the sums are
   a two-float stack array; the loop's wrapped difference is the same variable as the first
   difference (a saved FPR); t = w precedes the index call; i is loaded from +428 first. */
extern "C" void f_0fc6e8(MapOwner *o)
{
    Phys *ph = &o->phys;
    CarBlock *c = &o->phys.car;
    char *base = g_mapManager;
    char *areas = base + 12240;
    float acc[2];
    float sum, peak, dist, rest, ang, t, w, d, ab;
    int i;

    c->lookAhead = ph->speed;
    if (100.0f < c->lookAhead)
        c->lookAhead = 100.0f;
    dist = c->lookAhead;
    if (dist < 10.0f) {
        c->lookAhead = 10.0f;
        dist = 10.0f;
    }
    sum = 0.0f;
    acc[1] = sum;
    peak = sum;
    rest = dist;
    acc[0] = sum;

    ang = AngleDifference(c->steerTarget, ph->m992);
    t = ang + ph->m992;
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

/* @draft 0x0fcc08 us f_0fcc08
   WHAT IT DOES: Car road sampling: when the road line block's counter (+128) is clear and the
   physics state (+1020) is 4, it samples the road line three times along the car's distance
   (steps of the speed), sums half the angle differences into +144, keeps the last index at
   +132, scales the sum by a random factor of 0.8 to 1.2, sets +140 to a random 2.5 to 3.5,
   sets the counter and clears +136.
   Remaining difference (11 words, w82 2026-12-05): register choice only. Retail has the areas
   pointer in s3, the loop counter in s4 and the index in s2; global-alloc here ranks areas (4
   refs, freq 1520, 72 insns: 422) over the counter (337) over the index (3 refs, freq 520, 16
   insns: 325). Retail's order needs the index above areas, i.e. a live length under 12 insns;
   with the loop at 3x the frequency of its preheader no frequency change alone gives retail's
   order (index > areas needs 2L + b > 800, areas > counter needs 56b + 256L < 88000). The
   `k < 3` loop compiles identically to the do-while (loop.c makes the same counter). Already
   matched: the 0.5 literal used twice (its HI kept in s5), the index stored after the loop,
   g_mapManager + 12240 through a local base.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void f_0fcc08(MapOwner *o)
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
        idx = _ZN11CourseAreas9WrapIndexEi(areas, (int)d);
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
   WHAT IT DOES: Sets the bits 0x700 in the flag word at +7692 of the object. */
extern "C" void SetBelowLevel(FlagHolder *p)
{
    p->flags |= 0x700;
}

/* @implements 0x0fced0 us UpdateBendLevel
   WHAT IT DOES: Sorts the car's height (+116 of its road line block) against a level, the
   time scale times the value at +8 of the block at +7996: below the level it sets the below
   band; otherwise it clears it, sets the above band at twice the level or more and calls the
   car's virtual step 62 at the level or more. Then, while the physics speed is under 5.5 and
   the below band is clear, it sets the below band and clears the above band.
   HOW: a bitfield store is expanded on the outermost object, so the band stores take the car's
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

    o->bits.belowLevel = 0;
    o->bits.aboveLevel = 0;
    e = &o->e;
    c = &o->phys.car;
    if (c->bendRate < e->stepMax * o->timeScale) {
        o->bits.belowLevel = 7;
    } else {
        o->bits.belowLevel = 0;
        if (e->stepMax * o->timeScale + e->stepMax * o->timeScale <= c->bendRate)
            o->bits.aboveLevel = 7;
        if (e->stepMax * o->timeScale <= c->bendRate)
            ((void (**)(void *))o->vt)[62](o);
    }
    if (!(ph->speed < 5.5f))
        return;
    if (o->bits.belowLevel == 0) {
        o->bits.belowLevel = 7;
        o->bits.aboveLevel = 0;
    }
}

/* @draft 0x0fcfd8 us f_0fcfd8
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
   Remaining difference: 424 against 428 bytes: the last product of the else arm is cross-jumped
   with the other arm's here (both end in the same registers), not in retail, where the grip
   record's +392 is in f1 in the first arm and f0 in the second.
   WAITS: no
   entry: o, the car; exit: none */
extern "C" void f_0fcfd8(MapOwner *o)
{
    Phys *ph = &o->phys;
    Follow *q = &o->follow;
    CarBlock *c = &o->phys.car;
    DriveBits *bits = &o->bits;

    f_0fe674(o);
    f_0bbcb0(q, ph->pushAngle, ph->speed, ph->m972);
    f_0bb480(q, bits->b14, bits->b15, ph->driveState);
    f_0fe1b8(o, bits);
    f_0fe2a8(o, bits);
    float ratio = 0.0f;
    if (ph->m972 != 0) {
        float acc = o->phys.m856 + q->m76;
        o->phys.m856 = acc;
        if (ratio < c->gripTime) {
            GripParams *g = c->grip;
            float t;
            if (g->m388 <= 60.0f) {
                t = c->gripTime / g->m388 * g->m392;
            } else {
                ratio = c->gripTime / g->m388;
                t = ratio * ratio * g->m392;
            }
            o->phys.m856 = acc + t * 9.8f / 0.32f;
            float n = c->gripTime - 1.0f / 60.0f;
            c->gripTime = n;
            if (n < 0.0f)
                c->gripTime = 0.0f;
        }
    }
    ph->m1088 = 0.225f;
    if (q->m124 == 0.0f && o->replayState != 2 && q->m36 == 0.0f)
        q->m124 = 1.0f;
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
