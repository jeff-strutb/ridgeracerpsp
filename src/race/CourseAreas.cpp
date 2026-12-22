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
    short widthPos;    /* road width on each lateral side, in thousandths */
    short widthNeg;
    unsigned short section;
    unsigned char pad20[2];
    signed char hiKind;
    signed char loKind;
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
int LookupStepTable(PolySet *p, unsigned short *id);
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
    void CourseAreas8f_0e1ff0();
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
    float CourseAreas8f_0e2b2c();
    float CourseAreas8f_0e2b38(Vec4 *n, float x, float z, float a, float d);
    void GetRoadPosition(float *outX, float *outY, float *outZ, float side, float d);
    void ProjectOnRoad(int n, float *side, float *pos, float x, float z);
    void GetRoadWidths(int i, short *neg, short *pos);
    int FindGroundPolygon(float x, float y, float z);
    float CourseAreas8f_0e3b30();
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

/* The point a segment test works on, set in one go (w is 1). */
static inline void cra01SetPoint(Vec4 *p, float x, float y, float z)
{
    p->x = x;
    p->y = y;
    p->z = z;
    p->w = 1.0f;
}

/* @implements 0x0e1eec us _ZN11CourseAreas5SetupEP9RoadPointjP6DanmenPvjS4_S4_
   WHAT IT DOES: Takes the road line, its cross sections, the run-off data and both polygon
   sets, and publishes the ring lengths as the angle wrapping periods.
   HOW: the fields come first, in the order SetupRoad sets them; then the road's periods, then
   the run-off's, whose half is a plain shift.
   WAITS: no
   entry: the course's data blocks and the sizes of the two lines; exit: the object set up */
void CourseAreas::Setup(RoadPoint *road, unsigned int roadSize, Danmen *danmen, void *runOff,
                           unsigned int runOffSize, void *roadPoly, void *runOffPoly)
{
    int n = roadSize / 24 - 1;
    int m = runOffSize / 40 - 1;

    this->road = road;
    this->danmen = danmen;
    this->n = n;
    this->runOff = runOff;
    g_fullTurn = (float)n;
    g_halfTurn = (float)n * 0.5f;
    g_intPeriod = n;
    g_intHalfPeriod = n / 2;
    g_intPeriod2 = m;
    g_intHalfPeriod2 = m >> 1;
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
void CourseAreas::CourseAreas8f_0e1ff0()
{
}

/* @implements 0x0e1ff8 us _ZN11CourseAreas14GetCenterPointEfPfS0_S0_
   WHAT IT DOES: Returns the point on the road centre line at a distance, interpolating
   between the two road points around it (the height includes the cross section's centre).
   HOW: one index variable is wrapped into itself both times, and the points are read through
   road[i] in place. Every coordinate is scaled and raised in its own variable: the height
   then has eight references and ranks ahead of d, and d ahead of x and z ($f20 to $f23), and
   the scaled products stay in the variables' registers.
   WAITS: no
   entry: the distance; exit: the point through the pointers */
void CourseAreas::GetCenterPoint(float d, float *px, float *py, float *pz)
{
    int i = (int)d;
    float x, y, z;

    i = WrapIndex(i);
    d -= (float)i;
    y = road[i].y;
    y += (float)danmen[road[i].section].h[32];
    x = road[i].x;
    z = road[i].z;
    i++;
    i = WrapIndex(i);
    x *= 1.0f - d;
    x += road[i].x * d;
    y *= 1.0f - d;
    y += (road[i].y + (float)danmen[road[i].section].h[32]) * d;
    z *= 1.0f - d;
    z += road[i].z * d;
    *px = x;
    *py = y;
    *pz = z;
}

/* @implements 0x0e2148 us _ZN11CourseAreas14GetRoadHeadingEf
   WHAT IT DOES: Returns the road heading at a distance, interpolated the short way round.
   HOW: the next index is written back into i, which gives retail's copy of the call result
   (move a1,v0). */
float CourseAreas::GetRoadHeading(float d)
{
    int i = (int)d;
    float t = d - (float)i;
    float a = (float)road[i].angle * 3.05175781e-05f * 3.14159274f;
    i = WrapIndex(i + 1);
    float b = (float)road[i].angle * 3.05175781e-05f * 3.14159274f;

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

/* The square root as the machine's own instruction: no NaN test, and to the scheduler no
   longer than any other step. */
static inline float RootOf(float x)
{
    float r;

    __asm__("sqrt.s %0, %1" : "=f"(r) : "f"(x));
    return r;
}

/* @implements 0x0e229c us _ZN11CourseAreas12GetRoadSlopeEf
   WHAT IT DOES: Returns the road's slope angle at a distance (over one distance unit).
   HOW: the three differences of the two centre points are taken first, then the length on the
   ground. The root is an inline asm: as the compiler's builtin its long latency would put the
   square of the x side ahead of the first height's load.
   WAITS: no
   entry: the distance; exit: the angle */
float CourseAreas::GetRoadSlope(float d)
{
    float x0, y0, z0, x1, y1, z1;

    GetCenterPoint(d, &x0, &y0, &z0);
    d += 1.0f;
    GetCenterPoint(d, &x1, &y1, &z1);
    float dx = x1 - x0;
    float dz = z1 - z0;
    float dy = y1 - y0;
    return atan2f(dy, RootOf(dx * dx + dz * dz));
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

/* @implements 0x0e2448 us _ZN11CourseAreas23FindNearestPointBetweenEiiff
   WHAT IT DOES: Returns the road point nearest a position among those from a to b (going
   round the ring), or -1.
   HOW: the point is read into the difference's own two variables and the position taken off
   them, so both live across the blocks from the load on: dx, the shorter lived, takes $f0 and dz
   $f1, with z loaded first as the base's last use.
   WAITS: no
   entry: the two ends, the position; exit: the point's index */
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
        dx = road[j].x;
        dz = road[j].z;
        dx -= x;
        dz -= z;
        if (min < 0.0f || dx * dx + dz * dz < min) {
            min = dx * dx + dz * dz;
            best = j;
        }
    }
    return best;
}

/* @implements 0x0e2558 us _ZN11CourseAreas20FindNearestPointNearEiiff
   WHAT IT DOES: Returns the road point nearest a position within 50 points of a, skipping
   those before b; a when none qualifies.
   HOW: the skip tests are separate continues (a single || is or-ed into one branch); the point
   is read into the difference's variables as in FindNearestPointBetween.
   WAITS: no
   entry: the middle point, the first one allowed, the position; exit: the point's index */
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
        dx = road[j].x;
        dz = road[j].z;
        dx -= x;
        dz -= z;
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

/* @implements 0x0e274c us _ZN11CourseAreas9GetBoundsEPfS0_S0_S0_
   WHAT IT DOES: Returns the bounding rectangle of the road line.
   HOW: every test reads the bound first and the point second. The list is read once the ring
   is known not to be empty, and every test and store indexes it anew: each then forms
   its own address, so the loads are not shared between the tests and the stores, as in retail,
   and the loop steps one pointer for all of them.
   WAITS: no
   entry: the four results' addresses; exit: the bounds through them */
void CourseAreas::GetBounds(float *minX, float *maxX, float *minZ, float *maxZ)
{
    int i = 0;

    if (i < n) {
        RoadPoint *list = road;

        do {
            if (i == 0 || *minX > list[i].x)
                *minX = list[i].x;
            if (i == 0 || *maxX < list[i].x)
                *maxX = list[i].x;
            if (i == 0 || *minZ > list[i].z)
                *minZ = list[i].z;
            if (i == 0 || *maxZ < list[i].z)
                *maxZ = list[i].z;
            i++;
        } while (i < n);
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

/* @implements 0x0e286c us _ZN11CourseAreas24GetGroundHeightAndNormalEffP4Vec4
   WHAT IT DOES: Returns the ground height under a point and the ground's normal there.
   HOW: looks the point up in the road polygons, then the run-off polygons.
   WAITS: no
   entry: this, the point (and out vector n); exit: the height; n gets the ground normal.
   Both arms call PolySetGetNormal themselves, the found-in-road arm first in the source: sched1's
   interblock motion hoists the argument moves of the arm that comes LATER in the stream above the
   branch (retail hoists the run-off arm's), and cross-jumping then merges the two identical
   tails into the one jal. Written with one shared call after the join it cannot be exact. */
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
    id = PolySetFindTriangleWithHeight(&roadPoly, &v, &h);
    if (id != 0xffff) {
        *n = PolySetGetNormal(&roadPoly, &v, &id);
    } else {
        id = PolySetFindTriangleWithHeight(&runOffPoly, &v, &h);
        *n = PolySetGetNormal(&runOffPoly, &v, &id);
    }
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
   HOW: the road set is asked first, then the run-off set; one id is tested after both. The
   found arm comes first and the return of 0 last, so the run-off query falls into the store and
   retail's branch to the epilogue with the 0 in its slot follows.
   Open (7 of 39 words): the 0xffff and the result's address have each other's register, and the
   second test branches the other way. The constant's priority is 716, the address's 850: gcc guesses
   both tests not equal (15 and 29 in 100), so the second search counts little. In retail it counts
   more, and the 0 is set ahead of the second test. A result cleared before one shared test gives
   the registers, but the first test then no longer jumps over the second.
   WAITS: no
   entry: the height's address, the point; exit: 1 and the height, or 0 */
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
    if (id != 0xffff) {
        *out = h;
        return 1;
    }
    return 0;
}

/* @implements 0x0e2a54 us _ZN11CourseAreas23GetHeightBelowAndNormalEP4Vec4fff
   WHAT IT DOES: Returns the ground height below a point in space and the ground's normal.
   HOW: same two-set lookup with the height search.
   WAITS: no
   entry: this, the point (and out vector n); exit: the height; n gets the ground normal.
   Both arms call PolySetGetNormal themselves, the found-in-road arm first in the source: sched1's
   interblock motion hoists the argument moves of the arm that comes LATER in the stream above the
   branch (retail hoists the run-off arm's), and cross-jumping then merges the two identical
   tails into the one jal. Written with one shared call after the join it cannot be exact. */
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
    id = PolySetFindHeight(&roadPoly, &v, &h);
    if (id != 0xffff) {
        *n = PolySetGetNormal(&roadPoly, &v, &id);
    } else {
        id = PolySetFindHeight(&runOffPoly, &v, &h);
        *n = PolySetGetNormal(&runOffPoly, &v, &id);
    }
    return h;
}

/* @implements 0x0e2b2c us CourseAreas8f_0e2b2c
   WHAT IT DOES: Returns 0 (an emptied query). */
float CourseAreas::CourseAreas8f_0e2b2c()
{
    return 0.0f;
}

extern "C" float f_0e2b2c_3(CourseAreas *c, int *a, float *t, int *flag) __asm__("CourseAreas8f_0e2b2c");

/* @implements 0x0e2b38 us CourseAreas8f_0e2b38
   WHAT IT DOES: Returns the ground height under a point and the ground's normal, plus the
   correction CourseAreas8f_0e2b2c gives for the road point at a distance d: the road's widths on both sides
   at that distance are interpolated between the two road points around it, and one of the first
   point's two signed flags is picked by whether half the difference of the widths is above a.
   HOW: the ground query with the run-off set as fallback, each arm with its own normal call as in
   GetGroundHeightAndNormal (the region is then too large for sched1 to move the arguments up);
   the first point's width is one variable for both sides, so the second side waits for the first;
   then the distance is split into an index and a fraction, the next index wrapped by
   IntWrapPeriod. The locals passed by address stand in the order k, u, t, flag (52, 56, 60, 64).
   unit is a plain local: retail loads it before the first query and keeps it over the calls.
   WAITS: no
   entry: a1 = normal out, f12/f13 = x/z, f14 = threshold, f15 = distance; exit: height + correction */
float CourseAreas::CourseAreas8f_0e2b38(Vec4 *n, float x, float z, float a, float d)
{
    float unit = 0.0009765625f;
    unsigned short id;
    Vec4 v;
    float h;
    int k;
    int u;
    float t;
    int flag;

    v.x = x;
    v.z = z;
    v.w = 1.0f;
    v.y = 0.0f;
    id = PolySetFindTriangleWithHeight(&roadPoly, &v, &h);
    if (id != 0xffff) {
        *n = PolySetGetNormal(&roadPoly, &v, &id);
    } else {
        id = PolySetFindTriangleWithHeight(&runOffPoly, &v, &h);
        *n = PolySetGetNormal(&runOffPoly, &v, &id);
    }

    int i = (int)d;
    t = d - (float)i;
    RoadPoint *p0 = &road[i];
    k = i + 1;
    RoadPoint *p1 = &road[IntWrapPeriod(&k)];
    float from = p0->widthPos;
    float pos = ((float)p1->widthPos - from) * t + from;
    from = p0->widthNeg;
    float neg = ((float)p1->widthNeg - from) * t + from;
    float slope = (pos * unit - unit * neg) * 0.5f;
    flag = a < slope ? p0->loKind : p0->hiKind;
    float extra = f_0e2b2c_3(this, &u, &t, &flag);
    return h + extra;
}

extern "C" {
float AngleWrapTurn(float *d);
void RotatePairPtr(Angle a, float *z, float *x) __asm__("_Z10RotatePair5AngleRfS0_");
}

struct ZX {
    float z, x;
};

/* Sets an angle in place. */
static inline void SetAngle(Angle *a, float v)
{
    a->a = v;
}

/* @implements 0x0e2d10 us _ZN11CourseAreas15GetRoadPositionEPfS0_S0_ff
   WHAT IT DOES: Returns the position on the road at a distance d and a sideways offset (in
   cross section steps): the point between the two road points around d, moved sideways along the
   interpolated heading, and its height from the cross section heights at the offset.
   HOW: the distance is wrapped (AngleWrapTurn) and split into an index and a fraction before the
   next point is chosen, which is the first one when the index is past the ring; heading and
   position are interpolated (the heading difference wrapped first); the offset is turned by the
   heading (RotatePairPtr); the cross section index is the offset + 32 clamped to 1..62; the
   heights of both points are read at that index, interpolated between neighbours and then along
   the road. The ring's first point is read into p1 before p0 is formed from it. Both headings are
   worked out before either angle is set (a union store holds every later load back). The
   difference is set first but in place, so that ang, set by address, has the lower slot.
   WAITS: no
   entry: a1/a2/a3 = x, y, z out; f12 = sideways offset, f13 = distance; exit: results through
   the pointers */
void CourseAreas::GetRoadPosition(float *outX, float *outY, float *outZ, float side, float d)
{
    ZX pos, off;
    Angle ang, dang, turn;

    float t = AngleWrapTurn(&d);
    int i = (int)t;
    t -= (float)i;
    RoadPoint *p1 = road;
    RoadPoint *p0 = &p1[i];
    if (i + 1 < g_intPeriod)
        p1 = p0 + 1;

    pos.x = p0->x;
    pos.x += (p1->x - pos.x) * t;
    pos.z = p0->z;
    pos.z += (p1->z - pos.z) * t;
    float a0 = (float)p0->angle * 3.14159274f * 3.05175781e-05f;
    float a1 = (float)p1->angle * 3.14159274f * 3.05175781e-05f;
    dang.a = a1 - a0;
    SetAngle(&ang, a0);
    ang.a += WrapAngleSplitTurn(&dang)->a * t;
    WrapAngleSplitTurn(&ang);

    off.z = 0.0f;
    off.x = side * 1024.0f;
    SetAngle(&turn, ang.a);
    WrapAngleSplitTurn(&turn);
    RotatePairPtr(turn, &off.z, &off.x);

    float across = side + 32.0f;
    pos.z += off.z;
    pos.x += off.x;
    *outX = pos.x;
    *outZ = pos.z;

    float y0 = p0->y;
    float y1 = p1->y;
    if (across < 1.0f)
        across = 1.0f;
    else if (across > 62.0f)
        across = 62.0f;
    int k = (int)across;
    float u = across - (float)k;
    const short *h = danmen->h;
    int k0 = p0->section * 64 + k;
    int k1 = p1->section * 64 + k;
    float h0 = y0 + ((float)h[k0] + ((float)h[k0 + 1] - (float)h[k0]) * u);
    float h1 = y1 + ((float)h[k1] + ((float)h[k1 + 1] - (float)h[k1]) * u);
    *outY = (h1 - h0) * t + h0;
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
   Open (8 of 694 words): side and pos have s7 and s8 the other way round (6): both have two uses,
   side lives 703 insns and pos 701, and retail's order needs them equal or side the shorter (with
   side stored first the registers are right and the two stores swap). And after the first heading
   wrap retail adds den's two products before num's (2), as in ProjectProbeOnRoad: here dx * c is
   scheduled last of the products. */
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
    den += t;
    num += t;
    db.a = h.a - rb.a;
    WrapAngleSplitTurn(&db);
    den -= u * TanPoly(db.a);
    float r = num / den;
    if (r > 1.0f)
        r = 1.0f;
    else if (r < 0.0f)
        r = 0.0f;
    *pos = a + r;
    *side = u * 0.0009765625f;
}

/* @implements 0x0e3a74 us _ZN11CourseAreas13GetRoadWidthsEiPsS0_
   WHAT IT DOES: Returns the road's two widths at a point, in thousandths: on the negative and on
   the positive lateral side of the centre (PlaceOnRoadLine takes the one of the car's side). */
void CourseAreas::GetRoadWidths(int i, short *neg, short *pos)
{
    RoadPoint *p = &road[i];

    *neg = p->widthNeg;
    *pos = p->widthPos;
}

/* @implements 0x0e3a9c us _ZN11CourseAreas17FindGroundPolygonEfff
   WHAT IT DOES: Finds the ground polygon below a point in space and returns the step its set's
   table gives for it.
   HOW: the road set is asked first, then the run-off set; each arm looks the step up in its own
   set, the road's arm first. The lookup returns a value and nothing follows it here, so that
   value is this function's too.
   WAITS: no
   entry: the areas, the point; exit: the step, -1 for no polygon */
int CourseAreas::FindGroundPolygon(float x, float y, float z)
{
    unsigned short id;
    Vec4 v;
    float h;

    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 1.0f;
    id = PolySetFindHeight(&roadPoly, &v, &h);
    if (id != 0xffff) {
        return LookupStepTable(&roadPoly, &id);
    } else {
        id = PolySetFindHeight(&runOffPoly, &v, &h);
        return LookupStepTable(&runOffPoly, &id);
    }
}

/* @implements 0x0e3b30 us CourseAreas8f_0e3b30
   WHAT IT DOES: Returns 0 (an emptied query). */
float CourseAreas::CourseAreas8f_0e3b30()
{
    return 0.0f;
}

/* @implements 0x0e3b3c us _ZN11CourseAreas15GetRingDistanceEff
   WHAT IT DOES: Returns the distance from b to a along the ring, wrapped to within half a
   lap.
   HOW: a = a - b; if a < -half add the lap length until it is not; otherwise, when a > half,
   subtract it until it is not. The second arm is a guarded do-while.
   WAITS: no
   entry: a, b (floats), the lap count at +8; exit: the wrapped distance in $f0
   Allocation (docs/handover/w75.md): global-alloc ranks half and -half by floor_log2(refs) *
   freq / length; half has 4 refs (weight 2), -half 3 (weight 1) and the two are 2644 and 2400
   with a plain `while (half < a)`, so half takes $f0. The guarded `if (half < a) do ... while`
   makes the entry test a plain float compare (50 percent, the while's loop entry gets 64), so the
   loop block weighs 5000 not 6400 and half's frequency falls from 1190 to 1050 (2333),
   -half ranks first and takes $f0, half $f2, as retail. */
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
        if (half < a)
            do
                a -= len;
            while (half < a);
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
    char sectors[16];
    void *Sectors() { return sectors; }
};
extern MapBlock g_mapManager;

extern "C" {
int FindCourseSection(void *d, int v) __asm__("_ZN12CourseEvents11FindSectionEi");
int CollectPlanes(HitList *h, int n, float x, float z) __asm__("_Z13CollectPlanesP9PlaneListiff");
int WalkSegmentAgainstPlanes(HitList *h, const Vec4 *a, const Vec4 *b, Vec4 *out, Vec4 *outn);
void RotatePairPtr(Angle a, float *x, float *y) __asm__("_Z10RotatePair5AngleRfS0_");
}

/* @implements 0x0e3bb0 us _ZN11CourseAreas15PlaceAlongWallsEiffPfS0_S0_S0_S0_S0_S0_S0_S0_S0_
   WHAT IT DOES: Places a point on the course from road point i towards (x, z): walks from the
   road centre to the point in steps of at most 2000 units against the sector's wall list and
   stops at the first wall hit (pushed back by the wall's offset), then takes the ground height
   and normal there (*px, *py, *pz and *nx, *ny, *nz), turns an up vector by the wall and normal
   headings when a wall was hit (*ux, *uy, *uz), and stores the road heading interpolated at the
   point's distance in *head.
   HOW: the points are set by one helper that works out x, y and z before it stores them, w = 1
   last. r is cleared x, y, z, w; the point index at the end is a variable of its own.
   p is set in place: through the helper its 0.0 costs a register more. r is cleared after d is
   divided into steps, so the 0.0 outlives d.y / n and has a register of its own.
   WAITS: no
   entry: the road point, the position wanted, the ten results' addresses; exit: the results */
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

    GetCenterPoint((float)i, &c.x, &c.y, &c.z);
    c.y = 0.0f;
    p.x = x;
    p.y = 0.0f;
    p.z = z;
    p.w = 1.0f;
    cra01SetPoint(&d, p.x - c.x, p.y - c.y, p.z - c.z);
    float l2 = d.x * d.x + d.y * d.y + d.z * d.z;
    int n = (int)sqrtf(l2) / 2000 + 1;
    int k = 0;
    int hit = 0;
    q = c;
    d.x /= n;
    d.y /= n;
    d.z /= n;
    r.x = 0.0f;
    r.y = 0.0f;
    r.z = 0.0f;
    r.w = 0.0f;
    for (; k < n; k++) {
        cra01SetPoint(&e, q.x + d.x, q.y + d.y, q.z + d.z);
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
    cra01SetPoint(&p, *px, 0.0f, *pz);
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
        cra01SetPoint(&v, 0.0f, 0.0f, 1.0f);
        WrapAngleSplitTurn(&t2);
        RotatePairPtr(t2, &v.y, &v.z);
        t3.a = a;
        WrapAngleSplitTurn(&t3);
        RotatePairPtr(t3, &v.z, &v.x);
        *ux = v.x;
        *uy = v.y;
        *uz = v.z;
    }
    Angle *turn = &w;
    int at = (int)pos;
    float a = GetPointHeading(at);
    float b = GetPointHeading(WrapIndex(at + 1));
    float part = a - (float)(int)a;
    w.a = b - a;
    WrapAngleSplitTurn(turn);
    w.a = w.a * part;
    WrapAngleSplitTurn(turn);
    *head = a + w.a;
}
