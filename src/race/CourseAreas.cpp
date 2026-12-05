/* @cflags: -fno-math-errno */

/* The course collision areas (retail 0x0e1eec to 0x0e40b8): the map manager's view of the
   course's road line and its ground. The road line is a ring of points one distance unit
   apart, each with a position, a heading and a cross section (a "danmen" profile of 64
   heights across the road). Two polygon sets, the road and the run-off area, answer ground
   height and normal queries; a query falls back to the run-off set when the road set misses.
   Setup also publishes the ring length as the angle wrapping periods of src/system/AngleWrap.c. */

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* One point of the road line. */
struct RoadPoint {
    float x;
    float z;
    float y;
    short angle;        /* heading, 0x8000 = pi */
    unsigned short m14;
    unsigned short m16;
    unsigned short section;
    unsigned char m20[2];
    signed char m22;
    signed char m23;
};

/* One cross section: 64 heights across the road. */
struct Danmen {
    short h[64];
};

/* A polygon set (src/system, the ground polygon object file). */
struct PolySet {
    char m[96];
};

extern "C" {
void PolySetLoad(PolySet *p, void *data);
unsigned short PolySetFindTriangleWithHeight(PolySet *p, const Vec4 *v, float *h);
unsigned short PolySetFindHeight(PolySet *p, const Vec4 *v, float *h);
void LookupStepTable(PolySet *p, unsigned short *id);
float atan2f(float y, float x);
float sqrtf(float x);
}

/* An angle passed by address to the wrap helpers. */
union Angle {
    float a;
};

extern "C" {
Angle *WrapAngleSplitTurn(Angle *a);
float SinPolyReduced(float x);
float CosPolyReduced(float x);
float Atan2PolyUnchecked(float y, float x);
float SinPolyHalfTurn(float a);
float CosPolyHalfTurn(float a);
float TanPoly(float a);
int IntWrapPeriod(const int *a);
}
extern "C" Vec4 PolySetGetNormal(PolySet *p, const Vec4 *v, unsigned short *id);

extern float g_fullTurn;
extern float g_halfTurn;
extern int g_intPeriod;
extern int g_intHalfPeriod;
extern int g_intPeriod2;
extern int g_intHalfPeriod2;

class CourseAreas {
public:
    void Setup(RoadPoint *road, unsigned int roadSize, Danmen *danmen, void *runOff,
                  unsigned int runOffSize, void *roadPoly, void *runOffPoly);
    void SetupRoad(RoadPoint *road, unsigned int roadSize, Danmen *danmen);
    void f_0e1ff0();
    void GetCenterPoint(float d, float *px, float *py, float *pz);
    float GetRoadHeading(float d);
    float GetPointHeading(int i);
    float GetRoadSlope(float d);
    float GetRoadHeight(float a, float d);
    int FindNearestPoint(float x, float z);
    int FindNearestPointBetween(int a, int b, float x, float z);
    int FindNearestPointNear(int a, int b, float x, float z);
    int WrapIndex(int i);
    float WrapDistance(float d);
    void GetBounds(float *minX, float *maxX, float *minZ, float *maxZ);
    float GetGroundHeight(float x, float z);
    float GetGroundHeightAndNormal(float x, float z, Vec4 *n);
    float GetHeightBelow(float x, float y, float z);
    int FindHeightBelow(float *h, float x, float y, float z);
    float GetHeightBelowAndNormal(Vec4 *n, float x, float y, float z);
    float f_0e2b2c();
    float f_0e2b38(Vec4 *n, float x, float z, float a, float d);
    void GetRoadPosition(float *outX, float *outY, float *outZ, float side, float d);
    void ProjectOnRoad(int n, float *side, float *pos, float x, float z);
    void f_0e3a74(int i, unsigned short *a, unsigned short *b);
    void FindGroundPolygon(float x, float y, float z);
    float f_0e3b30();
    float GetRingDistance(float a, float b);
    void PlaceAlongWalls(int i, float x, float z, float *px, float *py, float *pz, float *nx, float *ny,
                  float *nz, float *ux, float *uy, float *uz, float *head);

    RoadPoint *road;
    Danmen *danmen;
    int n;
    void *runOff;
    PolySet roadPoly;
    PolySet runOffPoly;
};

/* @draft 0x0e1eec us _ZN11CourseAreas5SetupEP9RoadPointjP6DanmenPvjS4_S4_
   WHAT IT DOES: Takes the road line, its cross sections, the run-off data and both polygon
   sets, and publishes the ring lengths as the angle wrapping periods.
   Remaining difference: 21/55 words, scheduling only: the run-off half period is a plain
   signed shift (sra with no sign fix-up), so it is m >> 1. Retail stores n before runOff and
   computes n / 2 (in t4) before moving this to s0; not yet diagnosed in the dumps.
   Cycle 2026-11-16 (lreg/greg): sched1 runs; ours ends runOff's (t0) life early so local-alloc
   reuses t0 for the n/2 temps; retail's n/2 lands in t4, i.e. t0-t3 (runOff, runOffSize, both polys)
   were all still live then. Tried int h = n / 2; at the top: CSE folds it, output identical. */
void CourseAreas::Setup(RoadPoint *road, unsigned int roadSize, Danmen *danmen, void *runOff,
                           unsigned int runOffSize, void *roadPoly, void *runOffPoly)
{
    int n = roadSize / 24 - 1;
    int m = runOffSize / 40 - 1;

    this->n = n;
    this->runOff = runOff;
    g_halfTurn = (float)n * 0.5f;
    this->road = road;
    this->danmen = danmen;
    g_intHalfPeriod = n / 2;
    g_intHalfPeriod2 = m >> 1;
    g_fullTurn = (float)n;
    g_intPeriod = n;
    g_intPeriod2 = m;
    PolySetLoad(&this->roadPoly, roadPoly);
    PolySetLoad(&this->runOffPoly, runOffPoly);
}

/* @implements 0x0e1fc8 us _ZN11CourseAreas9SetupRoadEP9RoadPointjP6Danmen
   WHAT IT DOES: Takes a road line and its cross sections only. */
void CourseAreas::SetupRoad(RoadPoint *road, unsigned int roadSize, Danmen *danmen)
{
    this->road = road;
    this->danmen = danmen;
    n = roadSize / 24 - 1;
}

/* @implements 0x0e1ff0 us CourseAreas8f_0e1ff0
   WHAT IT DOES: Nothing. */
void CourseAreas::f_0e1ff0()
{
}

/* @draft 0x0e1ff8 us _ZN11CourseAreas14GetCenterPointEfPfS0_S0_
   WHAT IT DOES: Returns the point on the road centre line at a distance, interpolating
   between the two road points around it (the height includes the cross section's centre).
   Remaining difference: 65/84 words. The three results are now built in place and stored
   together at the end, as retail does. Before the second wrap call retail copies i into t0
   (move t0,v0; addiu t0,t0,1) and keeps d in $f21, y in $f20; here i + 1 is formed in v0 and
   d takes $f20, which shifts every FPR after it. Not yet diagnosed in the dumps.
   Cycle 2026-11-16: retail is 336 bytes (one more insn: move t0,v0, so i's pseudo is not tied
   to v0; retail keeps v0 for the section halfword and p in v1 where this puts p in a2). FPR order
   reads as global-alloc priority (y beat d for $f20 in retail). Tried a separate t = d - (float)i
   for the fraction: identical output (the copy is coalesced), reverted. */
void CourseAreas::GetCenterPoint(float d, float *px, float *py, float *pz)
{
    int i = WrapIndex((int)d);
    RoadPoint *p = &road[i];
    float x, y, z;

    d -= (float)i;
    y = p->y + (float)danmen[p->section].h[32];
    z = p->z;
    x = p->x;
    p = &road[WrapIndex(i + 1)];
    x = x * (1.0f - d) + p->x * d;
    y = y * (1.0f - d) + (p->y + (float)danmen[p->section].h[32]) * d;
    z = z * (1.0f - d) + p->z * d;
    *px = x;
    *py = y;
    *pz = z;
}

/* @draft 0x0e2148 us _ZN11CourseAreas14GetRoadHeadingEf
   WHAT IT DOES: Returns the road heading at a distance, interpolated the short way round.
   Remaining difference: 51/70 words; retail is one instruction longer: after the wrap call it
   copies the result (move a1,v0) and builds the element address from the copy, and it loads
   road at the very top. An inline heading helper taking (road, i) (tried once) is worse (63).
   Cycle 2026-11-16 (greg): here the call-result pseudo is tied to v0 and j*3 goes sll v1,v0,1;
   addu v1,v1,v0. Retail's shape (move a1,v0; sll v0,v0,1; addu v0,v0,a1) means two pseudos held j
   (one shifted in v0, a copy in a1). Tried int j = WrapIndex(i + 1); as a named local: identical
   output, reverted. Same move-copy appears in 0x0e1ff8 (move t0,v0). */
float CourseAreas::GetRoadHeading(float d)
{
    int i = (int)d;
    float t = d - (float)i;
    float a = (float)road[i].angle * 3.05175781e-05f * 3.14159274f;
    float b = (float)road[WrapIndex(i + 1)].angle * 3.05175781e-05f * 3.14159274f;

    if (a - b > 3.14159012f)
        b += 6.28318024f;
    if (b - a > 3.14159012f)
        a += 6.28318024f;
    return a * (1.0f - t) + b * t;
}

/* @implements 0x0e2260 us _ZN11CourseAreas15GetPointHeadingEi
   WHAT IT DOES: Returns a road point's heading in radians. */
float CourseAreas::GetPointHeading(int i)
{
    return (float)road[i].angle * 3.05175781e-05f * 3.14159274f;
}

/* @draft 0x0e229c us _ZN11CourseAreas12GetRoadSlopeEf
   WHAT IT DOES: Returns the road's slope angle at a distance (over one distance unit).
   DIFFERS: 2/38 words differ, first at +0x68 (not yet worked). */
float CourseAreas::GetRoadSlope(float d)
{
    float x0, y0, z0, x1, y1, z1;

    GetCenterPoint(d, &x0, &y0, &z0);
    d += 1.0f;
    GetCenterPoint(d, &x1, &y1, &z1);
    return atan2f(y1 - y0, sqrtf((x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0)));
}

/* @implements 0x0e2334 us _ZN11CourseAreas13GetRoadHeightEff
   WHAT IT DOES: Returns the ground height at a sideways offset (-32 to 31) and a distance.
   The point index is taken before the offset is clamped and the point's address formed after
   it, offset first (handbook: addu with the offset register first is integer arithmetic). */
float CourseAreas::GetRoadHeight(float a, float d)
{
    int i = (int)WrapDistance(d);
    int k = (int)a;

    if (k < -32)
        k = -32;
    if (k >= 32)
        k = 31;
    RoadPoint *p = (RoadPoint *)(i * (int)sizeof(RoadPoint) + (int)road);
    return p->y + (float)danmen[p->section].h[k + 32];
}

/* @implements 0x0e23d0 us _ZN11CourseAreas16FindNearestPointEff
   WHAT IT DOES: Returns the road point nearest a position. */
int CourseAreas::FindNearestPoint(float x, float z)
{
    float min = -1.0f;
    int best = 0;
    int i;
    float dx, dz;

    for (i = 0; i < n; i++) {
        dx = road[i].x - x;
        dz = road[i].z - z;
        if (i == 0 || dx * dx + dz * dz < min) {
            min = dx * dx + dz * dz;
            best = i;
        }
    }
    return best;
}

/* @draft 0x0e2448 us _ZN11CourseAreas23FindNearestPointBetweenEiiff
   WHAT IT DOES: Returns the road point nearest a position among those from a to b (going
   round the ring), or -1.
   Remaining difference: 4/68 words, the same load order residue as FindNearestPointNear (z read before
   x gives retail's FPRs; sched2 keeps x's load first where retail issues z's). The cause
   found from the dumps is recorded at FindNearestPointNear and applies here unchanged (2026-11-16). */
int CourseAreas::FindNearestPointBetween(int a, int b, float x, float z)
{
    float min = -1.0f;
    int best = -1;
    int i, j;
    float dx, dz;

    if (b < a)
        b += n;
    for (i = a; i <= b; i++) {
        j = WrapIndex(i);
        dz = road[j].z - z;
        dx = road[j].x - x;
        if (min < 0.0f || dx * dx + dz * dz < min) {
            min = dx * dx + dz * dz;
            best = j;
        }
    }
    return best;
}

/* @draft 0x0e2558 us _ZN11CourseAreas20FindNearestPointNearEiiff
   WHAT IT DOES: Returns the road point nearest a position within 50 points of a, skipping
   those before b; a when none qualifies.
   Remaining difference: 4/78 words, the order of the two point loads and subtractions (sched2).
   The skip tests are separate continues (a single || is or-ed into one branch). z is read
   before x so that the x load is the base register's last use: sched1's register-weight
   tie-break then issues it first and local-alloc gives x $f0, as in retail. Retail's final
   order is z load, x load, z sub, x sub; here sched2 keeps sched1's x-first order.
   Diagnosis (sched1/sched2 -fsched-verbose dumps, 2026-11-16): sched1 emits x load, z load,
   x sub, z sub; sched2 has no rank difference between the loads (same priority, both
   independent of the c.lt.s) and keeps that order. Local-alloc's qty_compare gives both load
   temporaries the same priority (2 refs, life 2), so the first-born (x) takes $f0. Retail's
   result is only reachable from a sched1 order z load, x load, x sub, z sub: x's temporary
   then lives 1 insn against z's 3 and wins $f0 on priority, and sched2 issues z's sub first
   because z's load is ready first. Reading x first in the source makes z the base register's
   last use and sched1 issues z first, but its sub then also comes first (lives tie, z born
   first takes $f0); no source shape found that delays z's sub in sched1. No change made. */
int CourseAreas::FindNearestPointNear(int a, int b, float x, float z)
{
    float min = -1.0f;
    int best = a;
    int i, j;
    float dx, dz;

    for (i = a - 50; i < n && i < a + 50; i++) {
        j = WrapIndex(i);
        if (j < 0)
            continue;
        if (j < b)
            continue;
        dz = road[j].z - z;
        dx = road[j].x - x;
        if (min < 0.0f || dx * dx + dz * dz < min) {
            min = dx * dx + dz * dz;
            best = j;
        }
    }
    return best;
}

/* @implements 0x0e2690 us _ZN11CourseAreas9WrapIndexEi
   WHAT IT DOES: Wraps a road point index into the ring. */
int CourseAreas::WrapIndex(int i)
{
    int r = 0;

    if (n > 0) {
        r = i;
        while (r >= n)
            r -= n;
        while (r < 0)
            r += n;
    }
    return r;
}

/* @implements 0x0e26dc us _ZN11CourseAreas12WrapDistanceEf
   WHAT IT DOES: Wraps a distance into the ring length. */
float CourseAreas::WrapDistance(float d)
{
    float len = (float)n;
    float r = 0.0f;

    if (len > 0.0f) {
        r = d;
        while (r >= len)
            r -= len;
        while (r < 0.0f)
            r += len;
    }
    return r;
}

/* @draft 0x0e274c us _ZN11CourseAreas9GetBoundsEPfS0_S0_S0_
   WHAT IT DOES: Returns the bounding rectangle of the road line.
   Remaining difference: 29/43 words. Retail puts the field in $f0 and the bound in $f1 for
   every test and uses plain beqz (no beqzl) for the i == 0 shortcuts; here the field takes $f1.
   Spelling the tests as `*minX > p->x` compiles identically (tried once).
   Cycle 2026-11-16: ours loads p->x once before the i == 0 branch, so that pseudo spans blocks,
   goes to greg and gets $f1 after the local bound; retail reloads in each block (local $f0). Tried
   if (i == 0) store; else if (cmp) store; for all four: 47/49 words, 196 bytes (no cross-jump), reverted. */
void CourseAreas::GetBounds(float *minX, float *maxX, float *minZ, float *maxZ)
{
    int i;
    RoadPoint *p = road;

    for (i = 0; i < n; i++) {
        if (i == 0 || p->x < *minX)
            *minX = p->x;
        if (i == 0 || *maxX < p->x)
            *maxX = p->x;
        if (i == 0 || p->z < *minZ)
            *minZ = p->z;
        if (i == 0 || *maxZ < p->z)
            *maxZ = p->z;
        p++;
    }
}

/* @implements 0x0e27f8 us _ZN11CourseAreas15GetGroundHeightEff
   WHAT IT DOES: Returns the ground height under a point (road first, then run-off). */
float CourseAreas::GetGroundHeight(float x, float z)
{
    Vec4 v;
    float h;

    v.x = x;
    v.z = z;
    v.w = 1.0f;
    v.y = 0.0f;
    if (PolySetFindTriangleWithHeight(&roadPoly, &v, &h) == 0xffff)
        PolySetFindTriangleWithHeight(&runOffPoly, &v, &h);
    return h;
}

/* @draft 0x0e286c us _ZN11CourseAreas24GetGroundHeightAndNormalEffP4Vec4
   WHAT IT DOES: Returns the ground height under a point and the ground's normal there.
   Remaining difference: 42/62 words. Retail cross-jumps the run-off arm into the road arm's
   PolySetGetNormal call (j with move a1,s3 in the slot), so both arms' copy-outs of the returned
   vector were identical RTL after reload; here the two copies are scheduled differently and
   stay separate. Retail also keeps n in s0 and the road set in s1. Pointer locals for the two
   sets (tried once) change nothing that matters (49 words).
   2026-11-16: one PolySet *p switched in the if and a single PolySetGetNormal(p, ...) after the join
   (the shape 0x0e29b8 also wants): 30/54 words, 204 vs 216 bytes, n in s0 and road in s1 as in
   retail. Remaining difference: retail computes this+112 into s3 in the prologue and its
   run-off arm ends j back to the jal with move a1,s3 in the slot; here s3 = this and the arm
   does addiu s1,s3,112 (p reuses s1), and the copy-out stores are scheduled differently. */
float CourseAreas::GetGroundHeightAndNormal(float x, float z, Vec4 *n)
{
    unsigned short id;
    PolySet *p;
    Vec4 v;
    float h;

    v.x = x;
    v.z = z;
    v.w = 1.0f;
    v.y = 0.0f;
    p = &roadPoly;
    id = PolySetFindTriangleWithHeight(p, &v, &h);
    if (id == 0xffff) {
        p = &runOffPoly;
        id = PolySetFindTriangleWithHeight(p, &v, &h);
    }
    *n = PolySetGetNormal(p, &v, &id);
    return h;
}

/* @implements 0x0e2944 us _ZN11CourseAreas14GetHeightBelowEfff
   WHAT IT DOES: Returns the ground height below a point in space. */
float CourseAreas::GetHeightBelow(float x, float y, float z)
{
    Vec4 v;
    float h;

    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 1.0f;
    if (PolySetFindHeight(&roadPoly, &v, &h) == 0xffff)
        PolySetFindHeight(&runOffPoly, &v, &h);
    return h;
}

/* @draft 0x0e29b8 us _ZN11CourseAreas15FindHeightBelowEPffff
   WHAT IT DOES: Finds the ground height below a point in space; returns 0 when there is no
   ground there.
   Was 28/40 words with the && form (first result went to s1 and cse reused it as the constant
   for the second test; a local holding 0xffff compiled identically). 2026-11-16: one id local
   tested after the join (id = road; if (id == 0xffff) id = runOff; if (id == 0xffff) return 0)
   gives retail's li 0xffff hoisted before the first call: 7/39 words, retail size.
   Remaining difference: out is s1 and 0xffff s2 (retail s2 / s1), and the second test's tail
   is bne to the store block + j to the epilogue where retail has beq + j back with the lwc1
   in the j slot.
   2026-11-16 second cycle: tried the second call and test nested inside the first test (one id
   local): 28/40 words, size 160, the && result again (first result kept in s1, 0xffff loaded
   after the call), and the second test is still bne + j, so nesting is not the layout lever.
   Restored. */
int CourseAreas::FindHeightBelow(float *out, float x, float y, float z)
{
    unsigned short id;
    Vec4 v;
    float h;

    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 1.0f;
    id = PolySetFindHeight(&roadPoly, &v, &h);
    if (id == 0xffff)
        id = PolySetFindHeight(&runOffPoly, &v, &h);
    if (id == 0xffff)
        return 0;
    *out = h;
    return 1;
}

/* @draft 0x0e2a54 us _ZN11CourseAreas23GetHeightBelowAndNormalEP4Vec4fff
   WHAT IT DOES: Returns the ground height below a point in space and the ground's normal.
   Was 42/62 words with a PolySetGetNormal call in each arm (248 bytes). 2026-11-16: one PolySet *p
   switched in the if and one call after the join (as 0x0e286c): 30/54 words, 204 vs 216 bytes.
   Remaining difference (same as 0x0e286c): retail holds this+112 in s3 from the prologue and the
   run-off arm jumps back to the jal with move a1,s3 in the slot; here s3 = this and the arm
   computes addiu s1,s3,112; the copy-out stores are scheduled differently. */
float CourseAreas::GetHeightBelowAndNormal(Vec4 *n, float x, float y, float z)
{
    unsigned short id;
    PolySet *p;
    Vec4 v;
    float h;

    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 1.0f;
    p = &roadPoly;
    id = PolySetFindHeight(p, &v, &h);
    if (id == 0xffff) {
        p = &runOffPoly;
        id = PolySetFindHeight(p, &v, &h);
    }
    *n = PolySetGetNormal(p, &v, &id);
    return h;
}

/* @implements 0x0e2b2c us CourseAreas8f_0e2b2c
   WHAT IT DOES: Returns 0 (an emptied query). */
float CourseAreas::f_0e2b2c()
{
    return 0.0f;
}

extern "C" float f_0e2b2c_3(CourseAreas *c, int *a, float *t, int *flag) __asm__("CourseAreas8f_0e2b2c");

/* @draft 0x0e2b38 us CourseAreas8f_0e2b38
   WHAT IT DOES: Returns the ground height under a point and the ground's normal, plus the
   correction f_0e2b2c gives for the road point at a distance d: the cross section heights at
   that distance are interpolated between the two road points around it, and a signed flag of the
   first point is picked by whether the slope (half the difference of the two interpolated
   fields, each scaled by 1/1024) is above a.
   HOW: the ground query of GetGroundHeightAndNormal with the run-off set as fallback, then the distance is
   split into an index and a fraction, the next index wrapped by IntWrapPeriod.
   WAITS: no
   entry: a1 = normal out, f12/f13 = x/z, f14 = threshold, f15 = distance; exit: height + correction */
float CourseAreas::f_0e2b38(Vec4 *n, float x, float z, float a, float d)
{
    unsigned short id;
    PolySet *p;
    Vec4 v;
    float h;
    int k, flag, u;
    float t;

    v.x = x;
    v.z = z;
    v.w = 1.0f;
    v.y = 0.0f;
    p = &roadPoly;
    id = PolySetFindTriangleWithHeight(p, &v, &h);
    if (id == 0xffff) {
        p = &runOffPoly;
        id = PolySetFindTriangleWithHeight(p, &v, &h);
    }
    *n = PolySetGetNormal(p, &v, &id);

    int i = (int)d;
    t = d - (float)i;
    RoadPoint *p0 = &road[i];
    k = i + 1;
    RoadPoint *p1 = &road[IntWrapPeriod(&k)];
    float k0 = 0.0009765625f;
    float s14 = ((float)p1->m14 - (float)p0->m14) * t + (float)p0->m14;
    float s16 = ((float)p1->m16 - (float)p0->m16) * t + (float)p0->m16;
    float slope = (s14 * k0 - k0 * s16) * 0.5f;
    flag = a < slope ? p0->m23 : p0->m22;
    return h + f_0e2b2c_3(this, &u, &t, &flag);
}

extern "C" {
float AngleWrapTurn(float *d);
void RotatePairPtr(Angle a, float *z, float *x) __asm__("_Z10RotatePair5AngleRfS0_");
}

struct ZX {
    float z, x;
};

/* @draft 0x0e2d10 us _ZN11CourseAreas15GetRoadPositionEPfS0_S0_ff
   WHAT IT DOES: Returns the position on the road at a distance d and a sideways offset (in
   cross section steps): the point between the two road points around d, moved sideways along the
   interpolated heading, and its height from the cross section heights at the offset.
   HOW: the distance is wrapped (AngleWrapTurn) and split into an index and a fraction; the next point
   wraps to the first when it is past the ring; heading and position are interpolated (the
   heading difference wrapped first); the offset is turned by the heading (RotatePairPtr); the cross
   section index is the offset + 32 clamped to 1..62; the heights of both points are read at that
   index, interpolated between neighbours and then along the road.
   WAITS: no
   entry: a1/a2/a3 = x, y, z out; f12 = sideways offset, f13 = distance; exit: results through
   the pointers */
void CourseAreas::GetRoadPosition(float *outX, float *outY, float *outZ, float side, float d)
{
    ZX pos, off;
    Angle ang, dang, ang2;

    float t = AngleWrapTurn(&d);
    int i = (int)t;
    RoadPoint *p0 = &road[i];
    RoadPoint *p1 = road;
    if (i + 1 < g_intPeriod)
        p1 = p0 + 1;
    t -= (float)i;

    pos.x = p0->x;
    ang.a = (float)p0->angle * 3.14159274f * 3.05175781e-05f;
    dang.a = (float)p1->angle * 3.14159274f * 3.05175781e-05f - ang.a;
    pos.x += (p1->x - pos.x) * t;
    pos.z = p0->z;
    WrapAngleSplitTurn(&dang);
    pos.z += (p1->z - pos.z) * t;
    ang.a += WrapAngleSplitTurn(&dang)->a * t;
    WrapAngleSplitTurn(&ang);
    ang2.a = ang.a;
    off.x = side * 1024.0f;
    off.z = 0.0f;
    WrapAngleSplitTurn(&ang2);
    RotatePairPtr(ang2, &off.z, &off.x);

    float v = side + 32.0f;
    pos.z += off.z;
    pos.x += off.x;
    *outX = pos.x;
    *outZ = pos.z;
    if (v < 1.0f)
        v = 1.0f;
    else if (62.0f < v)
        v = 62.0f;
    int k = (int)v;
    short *h0 = danmen[p0->section].h;
    short *h1 = danmen[p1->section].h;
    float u = v - (float)k;
    float y0 = p0->y + ((float)h0[k] + ((float)h0[k + 1] - (float)h0[k]) * u);
    float y1 = p1->y + ((float)h1[k] + ((float)h1[k + 1] - (float)h1[k]) * u);
    *outY = y0 + (y1 - y0) * t;
}

/* The point index i wrapped into the ring. */
static inline int RoadWrap(int i)
{
    return IntWrapPeriod(&i);
}

/* Which side of road point k's heading line the position v lies on (negative: ahead). */
static inline float RoadSide(const float *v, RoadPoint *list, int k)
{
    RoadPoint *e = &list[k];
    Angle a;
    a.a = e->angle * 9.5873802e-05f;
    float t = WrapAngleSplitTurn(&a)->a;
    return (v[1] - e->z) * CosPolyReduced(t) + (v[0] - e->x) * SinPolyReduced(t);
}

/* @draft 0x0e2f9c us _ZN11CourseAreas13ProjectOnRoadEiPfS0_ff
   WHAT IT DOES: Finds the road segment under a position near road point n (a binary search
   over the 16 points around it, testing which side of each point's heading line the position
   lies on), then projects the position onto that segment: stores the distance along the road
   (the segment's first point plus the clamped fraction 0..1, corrected for both end points'
   headings) in *pos and the sideways offset (scaled by 1/1024) in *side.
   Remaining difference: 9/694 words, all sched2 order on the projection's tail. Retail adds
   den's two products before num's after the first heading wrap call, then num += t before
   den += t; here each pair is the other way round (sched2 keeps sched1's order for these
   equal-priority sums, and sched1 issues num's sum first because den's dx*c product has the
   fewest dependents and is chosen last). Retail also stores *pos before *side; with *side
   written first (needed for retail's s7/s8 assignment: global-alloc ranks side ahead only when
   its store is earlier) sched2 here stores *side first. Computing dx*c before the sine call
   (tried) moves FPRs and does not reorder the sums. */
void CourseAreas::ProjectOnRoad(int n, float *side, float *pos, float x, float z)
{
    RoadPoint *list = road;
    float v[2];
    int a, b;

    v[0] = x;
    v[1] = z;
    if (RoadSide(v, list, n) < 0.0f) {
        int kp4 = RoadWrap(n + 4);
        if (RoadSide(v, list, kp4) < 0.0f) {
            int kp6 = RoadWrap(n + 6);
            if (RoadSide(v, list, kp6) < 0.0f) {
                int kp7 = RoadWrap(n + 7);
                if (RoadSide(v, list, kp7) < 0.0f) {
                    a = kp7;
                    b = RoadWrap(n + 8);
                } else {
                    a = RoadWrap(n + 6);
                    b = kp7;
                }
            } else {
                int kp5 = RoadWrap(n + 5);
                if (RoadSide(v, list, kp5) < 0.0f) {
                    a = kp5;
                    b = RoadWrap(n + 6);
                } else {
                    a = RoadWrap(n + 4);
                    b = kp5;
                }
            }
        } else {
            int kp2 = RoadWrap(n + 2);
            if (RoadSide(v, list, kp2) < 0.0f) {
                int kp3 = RoadWrap(n + 3);
                if (RoadSide(v, list, kp3) < 0.0f) {
                    a = kp3;
                    b = RoadWrap(n + 4);
                } else {
                    a = RoadWrap(n + 2);
                    b = kp3;
                }
            } else {
                int kp1 = RoadWrap(n + 1);
                if (RoadSide(v, list, kp1) < 0.0f) {
                    a = kp1;
                    b = RoadWrap(n + 2);
                } else {
                    a = RoadWrap(n);
                    b = kp1;
                }
            }
        }
    } else {
        int km4 = RoadWrap(n - 4);
        if (RoadSide(v, list, km4) < 0.0f) {
            int km2 = RoadWrap(n - 2);
            if (RoadSide(v, list, km2) < 0.0f) {
                int km1 = RoadWrap(n - 1);
                if (RoadSide(v, list, km1) < 0.0f) {
                    a = km1;
                    b = RoadWrap(n);
                } else {
                    a = RoadWrap(n - 2);
                    b = km1;
                }
            } else {
                int km3 = RoadWrap(n - 3);
                if (RoadSide(v, list, km3) < 0.0f) {
                    a = km3;
                    b = RoadWrap(n - 2);
                } else {
                    a = RoadWrap(n - 4);
                    b = km3;
                }
            }
        } else {
            int km6 = RoadWrap(n - 6);
            if (RoadSide(v, list, km6) < 0.0f) {
                int km5 = RoadWrap(n - 5);
                if (RoadSide(v, list, km5) < 0.0f) {
                    a = km5;
                    b = RoadWrap(n - 4);
                } else {
                    a = RoadWrap(n - 6);
                    b = km5;
                }
            } else {
                int km7 = RoadWrap(n - 7);
                if (RoadSide(v, list, km7) < 0.0f) {
                    a = km7;
                    b = RoadWrap(n - 6);
                } else {
                    a = RoadWrap(n - 8);
                    b = km7;
                }
            }
        }
    }

    Angle h;
    Angle ra;
    Angle rb;
    Angle da;
    Angle db;
    RoadPoint *e = &road[a];
    RoadPoint *f = &road[b];
    float ez = e->z;
    float ex = e->x;
    float dz = ez - f->z;
    float dx = ex - f->x;
    h.a = Atan2PolyUnchecked(dx, dz);
    WrapAngleSplitTurn(&h);
    float c = SinPolyHalfTurn(h.a);
    float sn = CosPolyHalfTurn(h.a);
    float den = dx * c + dz * sn;
    float num = (ex - x) * c + (ez - z) * sn;
    float u = (x - ex) * sn - (z - ez) * c;
    ra.a = e->angle * 3.14159274f * 3.05175781e-05f;
    WrapAngleSplitTurn(&ra);
    rb.a = f->angle * 3.14159274f * 3.05175781e-05f;
    WrapAngleSplitTurn(&rb);
    da.a = h.a - ra.a;
    WrapAngleSplitTurn(&da);
    float t = u * TanPoly(da.a);
    num += t;
    den += t;
    db.a = h.a - rb.a;
    WrapAngleSplitTurn(&db);
    den -= u * TanPoly(db.a);
    float r = num / den;
    if (r > 1.0f)
        r = 1.0f;
    else if (r < 0.0f)
        r = 0.0f;
    *side = u * 0.0009765625f;
    *pos = a + r;
}

/* @implements 0x0e3a74 us CourseAreas8f_0e3a74
   WHAT IT DOES: Returns two fields of a road point. */
void CourseAreas::f_0e3a74(int i, unsigned short *a, unsigned short *b)
{
    RoadPoint *p = &road[i];

    *a = p->m16;
    *b = p->m14;
}

/* @draft 0x0e3a9c us _ZN11CourseAreas17FindGroundPolygonEfff
   WHAT IT DOES: Passes the ground polygon below a point in space on to its polygon set.
   Remaining difference: 15/37 words. Retail builds &roadPoly (s0), &v (s1) and &runOffPoly
   (s2) in the prologue and cross-jumps the run-off arm into the shared LookupStepTable call (j with
   move a0,s2 in the slot). Two pointer locals with a call in each arm (tried once) get the
   prologue pointers but neither the cross-jump nor that register order (36 words).
   Tried (2026-11-16): a second pointer local q = &runOffPoly at the top, p = q in the if: this+112
   goes to s2 in the prologue and the cross-jump appears, but via a 'move v0,a0' copy and with
   &v in s0 / &roadPoly in s1 (retail s1 / s0): 31 words, reverted. */
void CourseAreas::FindGroundPolygon(float x, float y, float z)
{
    unsigned short id;
    Vec4 v;
    float h;
    PolySet *p = &roadPoly;

    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 1.0f;
    id = PolySetFindHeight(p, &v, &h);
    if (id == 0xffff) {
        p = &runOffPoly;
        id = PolySetFindHeight(p, &v, &h);
    }
    LookupStepTable(p, &id);
}

/* @implements 0x0e3b30 us CourseAreas8f_0e3b30
   WHAT IT DOES: Returns 0 (an emptied query). */
float CourseAreas::f_0e3b30()
{
    return 0.0f;
}

/* @draft 0x0e3b3c us _ZN11CourseAreas15GetRingDistanceEff
   WHAT IT DOES: Returns the distance from b to a along the ring, wrapped to within half a
   lap.
   DIFFERS: 6/29 words: retail puts half in $f2 and -half in $f0; here half takes $f0. Both are
   allocated by global-alloc, which takes half first on priority (4 refs over 9 insns against
   -half's 3 over 6, refs weighted by block frequency). A separate -half variable declared first
   changes nothing. Open: what in retail gives -half the higher priority.
   Diagnosis (2026-11-16): global.c's priority is floor_log2(refs) * freq / live length, so
   half's 4 refs weigh 2 against -half's 3 refs weighing 1; -half would need a fourth ref (or
   half one fewer) to be allocated first. Both arms already have one test outside and one inside
   their loop; no source shape found that changes the counts without changing the code. No
   change made. */
float CourseAreas::GetRingDistance(float a, float b)
{
    float len = (float)n;
    float half = len * 0.5f;

    a -= b;
    if (a < -half) {
        do
            a += len;
        while (a < -half);
    } else {
        while (half < a)
            a -= len;
    }
    return a;
}

/* The polygon list a segment is walked against (src/race/TrackGeometry.cpp). */
struct HitList {
    char m[272];
};

/* The map manager's block: the sector lookup object sits at +12144. */
struct MapBlock {
    char pad[12144];
    char m12144[16];
    void *Sectors() { return m12144; }
};
extern MapBlock g_mapManager;

extern "C" {
int FindCourseSection(void *d, int v) __asm__("_ZN12CourseEvents11FindSectionEi");
int CollectPlanes(HitList *h, int n, float x, float z) __asm__("_Z13CollectPlanesP9PlaneListiff");
int WalkSegmentAgainstPlanes(HitList *h, const Vec4 *a, const Vec4 *b, Vec4 *out, Vec4 *outn);
void RotatePairPtr(Angle a, float *x, float *y) __asm__("_Z10RotatePair5AngleRfS0_");
}

/* @draft 0x0e3bb0 us _ZN11CourseAreas15PlaceAlongWallsEiffPfS0_S0_S0_S0_S0_S0_S0_S0_S0_
   WHAT IT DOES: Places a point on the course from road point i towards (x, z): walks from the
   road centre to the point in steps of at most 1000 units against the sector's wall list and
   stops at the first wall hit (pushed back by the wall's offset), then takes the ground height
   and normal there (*px, *py, *pz and *nx, *ny, *nz), turns an up vector by the wall and normal
   headings when a wall was hit (*ux, *uy, *uz), and stores the road heading interpolated at the
   point's distance in *head.
   Remaining difference: 304/322 words; first transcription, frame layout as retail. Retail checks
   the sqrtf result for NaN and calls sqrtf (the -fmath-errno expansion), which this file's
   -fno-math-errno cannot produce; that call is also why retail keeps the 0.0 (c.y) and 1.0 in
   saved $f22/$f23. Scored without the flag this draft is 177/322 (size 1280 vs 1288), but
   GetRoadSlope then gains the check (its argument is not provably non-negative as written). */
void CourseAreas::PlaceAlongWalls(int i, float x, float z, float *px, float *py, float *pz, float *nx,
                           float *ny, float *nz, float *ux, float *uy, float *uz, float *head)
{
    HitList h;
    Vec4 c;
    Vec4 p;
    Vec4 d;
    Vec4 q;
    Vec4 r;
    Vec4 s;
    Vec4 e;
    Vec4 v;
    float side;
    float pos;
    Angle t1;
    Angle t2;
    Angle t3;
    Angle w;
    int sect = FindCourseSection(g_mapManager.Sectors(), i);
    int k;
    int hit;

    GetCenterPoint((float)i, &c.x, &c.y, &c.z);
    c.y = 0.0f;
    p.x = x;
    p.y = 0.0f;
    p.z = z;
    p.w = 1.0f;
    d.x = x - c.x;
    d.y = 0.0f;
    d.z = z - c.z;
    d.w = 1.0f;
    float l2 = d.x * d.x + d.y * d.y + d.z * d.z;
    int n = (int)sqrtf(l2) / 1000 + 1;
    q = c;
    r.w = 0.0f;
    r.x = 0.0f;
    r.y = 0.0f;
    r.z = 0.0f;
    d.x /= n;
    d.y /= n;
    d.z /= n;
    hit = 0;
    for (k = 0; k < n; k++) {
        e.x = q.x + d.x;
        e.y = q.y + d.y;
        e.z = q.z + d.z;
        e.w = 1.0f;
        CollectPlanes(&h, sect, e.x, e.z);
        hit = WalkSegmentAgainstPlanes(&h, &e, &q, &r, &s);
        if (hit) {
            *px = e.x + r.x;
            *pz = e.z + r.z;
            break;
        }
        q.x += d.x;
        q.y += d.y;
        q.z += d.z;
    }
    if (!hit) {
        CollectPlanes(&h, sect, p.x, p.z);
        hit = WalkSegmentAgainstPlanes(&h, &p, &q, &r, &s);
        if (hit) {
            *px = p.x + r.x;
            *pz = p.z + r.z;
        } else {
            *px = p.x;
            *pz = p.z;
        }
    }
    p.x = *px;
    p.z = *pz;
    p.y = 0.0f;
    p.w = 1.0f;
    ProjectOnRoad(FindNearestPointBetween(i - 50, i + 50, p.x, p.z), &side, &pos, p.x, p.z);
    p.y = GetRoadHeight(side, pos);
    p.y = GetHeightBelowAndNormal(&e, p.x, p.y, p.z);
    *py = p.y;
    *nx = e.x;
    *ny = e.y;
    *nz = e.z;
    if (hit) {
        float a = Atan2PolyUnchecked(s.x, s.z);
        t1.a = -a;
        WrapAngleSplitTurn(&t1);
        RotatePairPtr(t1, &e.z, &e.x);
        t2.a = Atan2PolyUnchecked(e.z, e.y);
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 1.0f;
        v.w = 1.0f;
        WrapAngleSplitTurn(&t2);
        RotatePairPtr(t2, &v.y, &v.z);
        t3.a = a;
        WrapAngleSplitTurn(&t3);
        RotatePairPtr(t3, &v.z, &v.x);
        *ux = v.x;
        *uy = v.y;
        *uz = v.z;
    }
    k = (int)pos;
    float a = GetPointHeading(k);
    float b = GetPointHeading(WrapIndex(k + 1));
    w.a = b - a;
    WrapAngleSplitTurn(&w);
    w.a = w.a * (a - (int)a);
    WrapAngleSplitTurn(&w);
    *head = a + w.a;
}
