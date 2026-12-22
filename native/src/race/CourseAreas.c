/* The course as the cars know it: the road's centre line, a ring of points one unit of distance apart,
 * each with a place, a heading and a cross section of 64 heights; and two polygon sets, the road and the
 * run-off area, which give the ground's height and normal. A query goes to the run-off set when the
 * road's has no answer. Setup also gives the ring's length to the angle functions as their period. */
#include "race/CourseAreas.h"
#include "race/MapManager.h"
#include "race/TrackGeometry.h"

/* The heading of a road point is 65536 to a turn. */
#define HEADING_SHARE 3.05175781e-05f

/* @from 0x0e1eec
   Takes the course's files; both lines repeat their first point at the end. */
void CourseAreas_Setup(CourseAreas *self, const RoadPoint *road, uint32_t roadSize,
                       const Danmen *danmen, const RunOffPoint *runOff, uint32_t runOffSize,
                       const PolySetFile *roadPoly, const PolySetFile *runOffPoly)
{
    int32_t n = (int32_t)(roadSize / sizeof(RoadPoint)) - 1;
    int32_t m = (int32_t)(runOffSize / sizeof(RunOffPoint)) - 1;

    self->road = road;
    self->danmen = danmen;
    self->n = n;
    self->runOff = runOff;
    g_fullTurn = (float)n;
    g_halfTurn = (float)n * 0.5f;
    g_intPeriod = n;
    g_intHalfPeriod = n / 2;
    g_intPeriod2 = m;
    g_intHalfPeriod2 = m >> 1;
    PolySetLoad(&self->roadPoly, roadPoly);
    PolySetLoad(&self->runOffPoly, runOffPoly);
}

/* @from 0x0e1fc8
   Takes a road line and its cross sections only. */
void CourseAreas_SetupRoad(CourseAreas *self, const RoadPoint *road, uint32_t roadSize,
                           const Danmen *danmen)
{
    self->road = road;
    self->danmen = danmen;
    self->n = (int32_t)(roadSize / sizeof(RoadPoint)) - 1;
}

/* @from 0x0e1ff0 */
void CourseAreas_CourseAreas8f_0e1ff0(CourseAreas *self)
{
    (void)self;
}

/* The height of the road's middle at a point. */
static float CentreHeight(const CourseAreas *self, const RoadPoint *p)
{
    return p->y + (float)self->danmen[p->section].h[32];
}

/* @from 0x0e1ff8
   The point on the road's centre line at a distance, between the two road points around it. */
void CourseAreas_GetCenterPoint(CourseAreas *self, float d, float *px, float *py, float *pz)
{
    int32_t i = CourseAreas_WrapIndex(self, rr_f2i(d));
    const RoadPoint *p = &self->road[i];
    const RoadPoint *q = &self->road[CourseAreas_WrapIndex(self, i + 1)];

    d -= (float)i;
    *px = p->x * (1.0f - d) + q->x * d;
    *py = CentreHeight(self, p) * (1.0f - d) + CentreHeight(self, q) * d;
    *pz = p->z * (1.0f - d) + q->z * d;
}

/* @from 0x0e2148
   The road's heading at a distance, between two points the short way round. */
float CourseAreas_GetRoadHeading(CourseAreas *self, float d)
{
    int32_t i = rr_f2i(d);
    float t = d - (float)i;
    float a = CourseAreas_GetPointHeading(self, i);
    float b = CourseAreas_GetPointHeading(self, CourseAreas_WrapIndex(self, i + 1));

    if (a - b > 3.14159012f)
        b += 6.28318024f;
    if (b - a > 3.14159012f)
        a += 6.28318024f;
    return a * (1.0f - t) + b * t;
}

/* @from 0x0e2260
   A road point's heading in radians. */
float CourseAreas_GetPointHeading(CourseAreas *self, int32_t i)
{
    return (float)self->road[i].angle * HEADING_SHARE * RR_PI;
}

/* @from 0x0e229c
   The road's slope at a distance, over one unit of it. */
float CourseAreas_GetRoadSlope(CourseAreas *self, float d)
{
    float x0, y0, z0, x1, y1, z1;
    float dx, dy, dz;

    CourseAreas_GetCenterPoint(self, d, &x0, &y0, &z0);
    d += 1.0f;
    CourseAreas_GetCenterPoint(self, d, &x1, &y1, &z1);
    dx = x1 - x0;
    dz = z1 - z0;
    dy = y1 - y0;
    return rr_atan2f(dy, sqrtf(dx * dx + dz * dz));
}

/* @from 0x0e2334
   The road's height at a step across it and a distance. */
float CourseAreas_GetRoadHeight(CourseAreas *self, float side, float d)
{
    const RoadPoint *p = &self->road[rr_f2i(CourseAreas_WrapDistance(self, d))];

    return p->y + (float)self->danmen[p->section].h[rr_clampi(rr_f2i(side), -32, 31) + 32];
}

static float DistanceSq(const RoadPoint *p, float x, float z)
{
    float dx = p->x - x;
    float dz = p->z - z;

    return dx * dx + dz * dz;
}

/* @from 0x0e23d0
   The road point nearest to a place. */
int32_t CourseAreas_FindNearestPoint(CourseAreas *self, float x, float z)
{
    float min = -1.0f;
    int32_t best = 0;

    for (int32_t i = 0; i < self->n; i++) {
        float d = DistanceSq(&self->road[i], x, z);
        if (i == 0 || d < min) {
            min = d;
            best = i;
        }
    }
    return best;
}

/* @from 0x0e2448
   The nearest of the road points from a to b, round the ring; -1 when there is none. */
int32_t CourseAreas_FindNearestPointBetween(CourseAreas *self, int32_t a, int32_t b, float x, float z)
{
    float min = -1.0f;
    int32_t best = -1;

    if (b < a)
        b += self->n;
    for (int32_t i = a; i <= b; i++) {
        int32_t j = CourseAreas_WrapIndex(self, i);
        float d = DistanceSq(&self->road[j], x, z);
        if (min < 0.0f || d < min) {
            min = d;
            best = j;
        }
    }
    return best;
}

/* @from 0x0e2558
   The nearest of the road points within 50 of a and not before b; a when none is. */
int32_t CourseAreas_FindNearestPointNear(CourseAreas *self, int32_t a, int32_t b, float x, float z)
{
    float min = -1.0f;
    int32_t best = a;

    for (int32_t i = a - 50; i < self->n && i < a + 50; i++) {
        int32_t j = CourseAreas_WrapIndex(self, i);
        float d;

        if (j < 0 || j < b)
            continue;
        d = DistanceSq(&self->road[j], x, z);
        if (min < 0.0f || d < min) {
            min = d;
            best = j;
        }
    }
    return best;
}

/* @from 0x0e2690
   A road point's index wrapped into the ring. */
int32_t CourseAreas_WrapIndex(CourseAreas *self, int32_t i)
{
    int32_t n = self->n;

    if (n <= 0)
        return 0;
    i %= n;
    return i < 0 ? i + n : i;
}

/* @from 0x0e26dc
   A distance wrapped into the ring's length. */
float CourseAreas_WrapDistance(CourseAreas *self, float d)
{
    float len = (float)self->n;

    if (!(len > 0.0f))
        return 0.0f;
    while (d >= len)
        d -= len;
    while (d < 0.0f)
        d += len;
    return d;
}

/* @from 0x0e274c
   The rectangle round the road's line; nothing without a road. */
void CourseAreas_GetBounds(CourseAreas *self, float *minX, float *maxX, float *minZ, float *maxZ)
{
    for (int32_t i = 0; i < self->n; i++) {
        const RoadPoint *p = &self->road[i];
        if (i == 0 || *minX > p->x)
            *minX = p->x;
        if (i == 0 || *maxX < p->x)
            *maxX = p->x;
        if (i == 0 || *minZ > p->z)
            *minZ = p->z;
        if (i == 0 || *maxZ < p->z)
            *maxZ = p->z;
    }
}

/* A lookup in both sets. */
typedef uint16_t (*FindFn)(const PolySet *p, const Vec4 *v, float *height);
static uint16_t FindGround(const CourseAreas *self, FindFn find, const Vec4 *v, float *h,
                           const PolySet **set)
{
    uint16_t id = find(&self->roadPoly, v, h);

    *set = &self->roadPoly;
    if (id == POLYSET_NONE) {
        *set = &self->runOffPoly;
        id = find(&self->runOffPoly, v, h);
    }
    return id;
}

/* Where there is no ground at all, the queries below give the height the caller has (0 without one): the
   original returns whatever was on its stack. */

/* @from 0x0e27f8
   The ground's height under a point: the road's, then the run-off's. */
float CourseAreas_GetGroundHeight(CourseAreas *self, float x, float z)
{
    Vec4 v = { x, 0.0f, z, 1.0f };
    const PolySet *set;
    float h = 0.0f;

    FindGround(self, PolySetFindTriangleWithHeight, &v, &h, &set);
    return h;
}

/* @from 0x0e286c
   The same with the ground's normal there. */
float CourseAreas_GetGroundHeightAndNormal(CourseAreas *self, float x, float z, Vec4 *n)
{
    Vec4 v = { x, 0.0f, z, 1.0f };
    const PolySet *set;
    float h = 0.0f;
    uint16_t id = FindGround(self, PolySetFindTriangleWithHeight, &v, &h, &set);

    *n = PolySetGetNormal(set, &v, &id);
    return h;
}

/* @from 0x0e2944
   The height of the ground nearest to a point in space, straight above or below it. */
float CourseAreas_GetHeightBelow(CourseAreas *self, float x, float y, float z)
{
    Vec4 v = { x, y, z, 1.0f };
    const PolySet *set;
    float h = y;

    FindGround(self, PolySetFindHeight, &v, &h, &set);
    return h;
}

/* @from 0x0e29b8
   The same; returns 0 when there is no ground there. */
int32_t CourseAreas_FindHeightBelow(CourseAreas *self, float *out, float x, float y, float z)
{
    Vec4 v = { x, y, z, 1.0f };
    const PolySet *set;
    float h;

    if (FindGround(self, PolySetFindHeight, &v, &h, &set) == POLYSET_NONE)
        return 0;
    *out = h;
    return 1;
}

/* @from 0x0e2a54
   The same with the ground's normal. */
float CourseAreas_GetHeightBelowAndNormal(CourseAreas *self, Vec4 *n, float x, float y, float z)
{
    Vec4 v = { x, y, z, 1.0f };
    const PolySet *set;
    float h = y;
    uint16_t id = FindGround(self, PolySetFindHeight, &v, &h, &set);

    *n = PolySetGetNormal(set, &v, &id);
    return h;
}

/* @from 0x0e2b2c
   An emptied query. */
float CourseAreas_CourseAreas8f_0e2b2c(CourseAreas *self)
{
    (void)self;
    return 0.0f;
}

/* @from 0x0e2b38
   The ground's height and normal under a point, plus the correction of the query above. That one took the
   kind of ground beyond the edge that a, a place across the road, is nearer to at distance d; since it is
   empty, only its 0 is left. */
float CourseAreas_CourseAreas8f_0e2b38(CourseAreas *self, Vec4 *n, float x, float z, float a, float d)
{
    (void)a;
    (void)d;
    return CourseAreas_GetGroundHeightAndNormal(self, x, z, n) + CourseAreas_CourseAreas8f_0e2b2c(self);
}

/* A cross section's height between two of its 64 steps. */
static float SectionHeight(const CourseAreas *self, const RoadPoint *p, int k, float u)
{
    const int16_t *h = &self->danmen[p->section].h[k];

    return p->y + ((float)h[0] + ((float)h[1] - (float)h[0]) * u);
}

/* @from 0x0e2d10
   The place on the road at a distance and a number of steps across it: the point between the two road
   points, moved sideways along the heading there, with its height from the cross sections. */
void CourseAreas_GetRoadPosition(CourseAreas *self, float *outX, float *outY, float *outZ, float side,
                                 float d)
{
    float t = AngleWrapTurn(&d);
    int32_t i = rr_f2i(t);
    const RoadPoint *p0 = &self->road[i];
    const RoadPoint *p1 = i + 1 < g_intPeriod ? p0 + 1 : self->road;
    Angle ang, dang;
    float x, z, offX, offZ, a0, a1, across, u, h0, h1;
    int k;

    t -= (float)i;
    x = p0->x;
    x += (p1->x - x) * t;
    z = p0->z;
    z += (p1->z - z) * t;
    a0 = (float)p0->angle * RR_PI * HEADING_SHARE;
    a1 = (float)p1->angle * RR_PI * HEADING_SHARE;
    dang.a = a1 - a0;
    ang.a = a0;
    ang.a += WrapAngleSplitTurn(&dang)->a * t;
    WrapAngleSplitTurn(&ang);

    offZ = 0.0f;
    offX = side * 1024.0f;
    WrapAngleSplitTurn(&ang);
    RotatePair(ang, &offZ, &offX);
    *outX = x + offX;
    *outZ = z + offZ;

    across = side + 32.0f;
    if (across < 1.0f)
        across = 1.0f;
    else if (across > 62.0f)
        across = 62.0f;
    k = rr_f2i(across);
    u = across - (float)k;
    h0 = SectionHeight(self, p0, k, u);
    h1 = SectionHeight(self, p1, k, u);
    *outY = (h1 - h0) * t + h0;
}

static inline int32_t RoadWrap(int32_t i)
{
    return IntWrapPeriod(&i);
}

/* Which side of the line across the road at point k a place lies on: negative beyond it. */
static float RoadSide(const CourseAreas *self, float x, float z, int32_t k)
{
    const RoadPoint *e = &self->road[k];
    Angle a = { (float)e->angle * 9.5873802e-05f };
    float t = WrapAngleSplitTurn(&a)->a;

    return (z - e->z) * CosPolyReduced(t) + (x - e->x) * SinPolyReduced(t);
}

/* The heading of a road point, wrapped into half a turn. */
static float WrappedHeading(const RoadPoint *e)
{
    Angle a = { (float)e->angle * RR_PI * HEADING_SHARE };

    return WrapAngleSplitTurn(&a)->a;
}

/* @from 0x0e2f9c
   Finds the stretch of road a place lies on, by halving the 16 points around n, and projects the place
   on it: *pos the distance along the road, with both end points' headings allowed for, and *side the
   steps across it. */
void CourseAreas_ProjectOnRoad(CourseAreas *self, int32_t n, float *side, float *pos, float x, float z)
{
    int32_t lo, hi, a, b;
    const RoadPoint *e, *f;
    Angle h, da, db;
    float dx, dz, c, sn, den, num, u, t, r;

    if (RoadSide(self, x, z, n) < 0.0f) {
        lo = 0;
        hi = 8;
    } else {
        lo = -8;
        hi = 0;
    }
    while (hi - lo > 1) {
        int32_t mid = (lo + hi) / 2;
        if (RoadSide(self, x, z, RoadWrap(n + mid)) < 0.0f)
            lo = mid;
        else
            hi = mid;
    }
    a = RoadWrap(n + lo);
    b = RoadWrap(n + hi);
    e = &self->road[a];
    f = &self->road[b];
    dz = e->z - f->z;
    dx = e->x - f->x;
    h.a = Atan2PolyUnchecked(dx, dz);
    WrapAngleSplitTurn(&h);
    c = SinPolyHalfTurn(h.a);
    sn = CosPolyHalfTurn(h.a);
    den = dx * c + dz * sn;
    num = (e->x - x) * c + (e->z - z) * sn;
    u = (x - e->x) * sn - (z - e->z) * c;
    da.a = h.a - WrappedHeading(e);
    WrapAngleSplitTurn(&da);
    t = u * TanPoly(da.a);
    den += t;
    num += t;
    db.a = h.a - WrappedHeading(f);
    WrapAngleSplitTurn(&db);
    den -= u * TanPoly(db.a);
    r = num / den;
    if (r > 1.0f)
        r = 1.0f;
    else if (r < 0.0f)
        r = 0.0f;
    *pos = (float)a + r;
    *side = u * 0.0009765625f;
}

/* @from 0x0e3a74
   The road's two widths at a point, in thousandths: on the negative and the positive side. */
void CourseAreas_GetRoadWidths(CourseAreas *self, int32_t i, int16_t *neg, int16_t *pos)
{
    const RoadPoint *p = &self->road[i];

    *neg = p->widthNeg;
    *pos = p->widthPos;
}

/* @from 0x0e3a9c
   The part of the ground under a point in space, from the list of its set; -1 for no ground. */
int32_t CourseAreas_FindGroundPolygon(CourseAreas *self, float x, float y, float z)
{
    Vec4 v = { x, y, z, 1.0f };
    const PolySet *set;
    float h;
    uint16_t id = FindGround(self, PolySetFindHeight, &v, &h, &set);

    return LookupStepTable(set, &id);
}

/* @from 0x0e3b30
   An emptied query. */
float CourseAreas_CourseAreas8f_0e3b30(CourseAreas *self)
{
    (void)self;
    return 0.0f;
}

/* @from 0x0e3b3c
   The way from b to a along the ring, at most half a lap either way. */
float CourseAreas_GetRingDistance(CourseAreas *self, float a, float b)
{
    float len = (float)self->n;
    float half = len * 0.5f;

    a -= b;
    if (!(half > 0.0f))
        return a;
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

/* @from 0x0e3bb0
   Places a point on the course from road point i towards (x, z): walks from the middle of the road in
   steps of at most 2000 and stops at the first wall, put back by as much as the wall asks for. Then takes
   the ground's height and normal there; after a wall, an up vector that leans along it; and the road's
   heading at that distance. */
void CourseAreas_PlaceAlongWalls(CourseAreas *self, int32_t i, float x, float z, float *px, float *py,
                                 float *pz, float *nx, float *ny, float *nz, float *ux, float *uy,
                                 float *uz, float *head)
{
    PlaneList list;
    Vec4 c, p, d, q, r, s, e, v;
    float side, pos, l2, a, b;
    Angle turn;
    int32_t sect = CourseEvents_FindSection(&g_mapManager.events, i);
    int32_t at;
    int n, hit = 0;

    CourseAreas_GetCenterPoint(self, (float)i, &c.x, &c.y, &c.z);
    c.y = 0.0f;
    c.w = 1.0f;
    p = v4_make(x, 0.0f, z, 1.0f);
    d = v4_make(p.x - c.x, p.y - c.y, p.z - c.z, 1.0f);
    l2 = d.x * d.x + d.y * d.y + d.z * d.z;
    n = rr_f2i(sqrtf(l2)) / 2000 + 1;
    q = c;
    d.x /= (float)n;
    d.y /= (float)n;
    d.z /= (float)n;
    r = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    s = r;
    for (int k = 0; k < n; k++) {
        e = v4_make(q.x + d.x, q.y + d.y, q.z + d.z, 1.0f);
        CollectPlanes(&list, sect, e.x, e.z);
        hit = WalkSegmentAgainstPlanes(&list, &e, &q, &r, &s);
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
        CollectPlanes(&list, sect, p.x, p.z);
        hit = WalkSegmentAgainstPlanes(&list, &p, &q, &r, &s);
        if (hit) {
            *px = p.x + r.x;
            *pz = p.z + r.z;
        } else {
            *px = p.x;
            *pz = p.z;
        }
    }
    p = v4_make(*px, 0.0f, *pz, 1.0f);
    CourseAreas_ProjectOnRoad(self, CourseAreas_FindNearestPointBetween(self, i - 50, i + 50, p.x, p.z),
                              &side, &pos, p.x, p.z);
    p.y = CourseAreas_GetRoadHeight(self, side, pos);
    p.y = CourseAreas_GetHeightBelowAndNormal(self, &e, p.x, p.y, p.z);
    *py = p.y;
    *nx = e.x;
    *ny = e.y;
    *nz = e.z;
    if (hit) {
        Angle t;

        a = Atan2PolyUnchecked(s.x, s.z);
        t.a = -a;
        WrapAngleSplitTurn(&t);
        RotatePair(t, &e.z, &e.x);
        t.a = Atan2PolyUnchecked(e.z, e.y);
        v = v4_make(0.0f, 0.0f, 1.0f, 1.0f);
        WrapAngleSplitTurn(&t);
        RotatePair(t, &v.y, &v.z);
        t.a = a;
        WrapAngleSplitTurn(&t);
        RotatePair(t, &v.z, &v.x);
        *ux = v.x;
        *uy = v.y;
        *uz = v.z;
    }
    /* The original takes the fraction of the heading here, not of the distance. */
    at = rr_f2i(pos);
    a = CourseAreas_GetPointHeading(self, at);
    b = CourseAreas_GetPointHeading(self, CourseAreas_WrapIndex(self, at + 1));
    turn.a = b - a;
    WrapAngleSplitTurn(&turn);
    turn.a = turn.a * (a - (float)rr_f2i(a));
    WrapAngleSplitTurn(&turn);
    *head = a + turn.a;
}
