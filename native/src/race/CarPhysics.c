/* CarPhysics.c: where a car is on the course and what ground is under its wheels.
 *
 * A step finds the course position of the body and of each wheel, the height of the road (or of the ground
 * beside it) under each wheel, and puts the body on the four. The road is known by its centre line and
 * cross sections, the ground beside it by its polygons alone; between them, over the road's edge, a step of
 * either kind is worked out and the two are blended.
 */
#include "race/CarPhysics.h"

#include "race/CourseEvents.h"
#include "race/MapManager.h"

#define ANGLE_UNIT 9.58738019107841e-05f        /* a RoadPoint's angle to radians */
#define LATERAL_UNIT 0.0009765625f              /* the course's units to a lateral position: 1 / 1024 */

/* A car that never drove since it was made or cleared: upright, everything else zero. */
CarPhys g_scratchCarPhys = {
    .normal = { 0.0f, 0.0f, 0.0f, 1.0f },
    .wheelNormal = { [0 ... 3] = { 0.0f, 1.0f, 0.0f, 1.0f } },
    .probe = { 0.0f, 0.0f, 0.0f, 1.0f },
};
int32_t g_probeWheel;

/* What polyRec holds when the last query found no cell. (A cleared one, NULL, means the first cell.) */
static const PolySetCell s_noCell;

static inline const PolySet *Road(void)
{
    return &g_mapManager.areas.roadPoly;
}

static inline const PolySet *RunOff(void)
{
    return &g_mapManager.areas.runOffPoly;
}

static inline const RoadPoint *Points(void)
{
    return g_mapManager.areas.road;
}

/* A cell of the ground as a number, which means the same on every machine that has the course loaded; and back. */
enum { CELL_FIRST = -1, CELL_NONE = -2, CELL_ROAD = 1 << 20 };

int32_t CarPhysCellNumber(const PolySetCell *cell)
{
    const PolySet *road = Road(), *off = RunOff();

    if (cell == &s_noCell)
        return CELL_NONE;
    if (off->cells && cell >= off->cells && cell < off->cells + off->cellCount)
        return (int32_t)(cell - off->cells);
    if (road->cells && cell >= road->cells && cell < road->cells + road->cellCount)
        return CELL_ROAD + (int32_t)(cell - road->cells);
    return CELL_FIRST;
}

const PolySetCell *CarPhysCell(int32_t number)
{
    const PolySet *set = number >= CELL_ROAD ? Road() : RunOff();
    int32_t i = number >= CELL_ROAD ? number - CELL_ROAD : number;

    if (number == CELL_NONE)
        return &s_noCell;
    return i >= 0 && i < set->cellCount ? &set->cells[i] : NULL;
}

/* ---- small vectors on the ground, x and z ---- */
static inline Vec2 V2(float x, float y)
{
    Vec2 r = { x, y };
    return r;
}

static inline Vec2 Diff(Vec2 a, Vec2 b)
{
    return V2(a.x - b.x, a.y - b.y);
}

/* a + k * b */
static inline Vec2 AddScaled(Vec2 a, float k, Vec2 b)
{
    return V2(a.x + k * b.x, a.y + k * b.y);
}

static inline float Dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

static inline float Length(Vec2 a)
{
    return sqrtf(a.x * a.x + a.y * a.y);
}

/* ---- angles and rings ---- */
static inline Angle Wrapped(float x)
{
    Angle a = { x };
    WrapAngleSplitTurn(&a);
    return a;
}

/* Brings the car's heading into half a turn. */
static inline void WrapHeading(CarPhys *p)
{
    p->heading = Wrapped(p->heading).a;
}

static inline float PointHeading(const RoadPoint *e)
{
    return (float)e->angle * ANGLE_UNIT;
}

/* A course point's, and a course segment's, index brought into the ring. */
static inline int CourseWrap(int i)
{
    int32_t n = i;
    return IntWrapPeriod(&n);
}

static inline int SegWrap(int i)
{
    int32_t n = i;
    return IntWrapPeriod2(&n);
}

/* The way from course point b to a, the shorter way round. */
static inline int CourseDiff(int a, int b)
{
    int32_t x = a, y = b;
    return IntAngleDiffWrap(&x, &y);
}

/* The course position from moved towards to by t, the shorter way round. */
static inline float CourseBlend(float to, float from, float t)
{
    float b = AngleDiffWrap(&to, &from) * t + from;
    return AngleWrapTurn(&b);
}

/* The angle *d moved towards s by t. */
static inline void AngleBlend(float *d, float s, float t)
{
    *d = Wrapped(Wrapped(s - *d).a * t + *d).a;
}

/* Which side of course point k's line across the road v is on; negative: ahead. */
static float CourseSide(Vec2 v, int k)
{
    const RoadPoint *e = &Points()[k];
    float t = Wrapped(PointHeading(e)).a;
    return (v.y - e->z) * CosPolyReduced(t) + (v.x - e->x) * SinPolyReduced(t);
}

/* How far past the start of a segment v lies along the segment's direction. */
static inline float SegmentSide(Vec2 v, const RunOffPoint *s)
{
    return Dot(V2(s->dirX, s->dirZ), Diff(v, V2(s->x, s->z)));
}

/* ---- polygons, by what the car asks for: the one nearest in height, or the first ---- */
static uint16_t PolygonAt(const CarPhys *p, const PolySet *s, const Vec4 *v)
{
    return p->checkHeight ? PolySetNearestAt(s, v) : PolySetTriangleAt(s, v);
}

static uint16_t PolygonHeightAt(const CarPhys *p, const PolySet *s, const Vec4 *v, float *height)
{
    return p->checkHeight ? PolySetFindHeight(s, v, height) : PolySetFindTriangleWithHeight(s, v, height);
}

static inline Vec4 BodyPoint(const CarPhys *p)
{
    return v4_make(p->posX, p->posY, p->posZ, 1.0f);
}

/* The unit vector square to a and b. */
static Vec4 UnitCross(Vec4 a, Vec4 b)
{
    Vec4 c = a, n;

    Vec3CrossInl(&c, &a, &b);
    n = c;
    Vec3NormalizeInl(&n, &c);
    return n;
}

/* ---- the record ---- */
/* @from 0x0a6f6c 0x0a6f88
   A new record is a cleared one. */
void CarPhysConstruct(CarPhys *p)
{
    CarPhysClear(p);
}

/* @from 0x0a6fa4 0x0a6fac
   Nothing to undo. */
void CarPhysDestruct(CarPhys *p)
{
    (void)p;
}

/* @from 0x0a6fb4
   Empties the record; the wheels' normals point up. */
void CarPhysClear(CarPhys *p)
{
    memset(p, 0, sizeof *p);
    p->normal.w = 1.0f;
    for (int i = 0; i < 4; i++) {
        p->wheelNormal[i].y = 1.0f;
        p->wheelNormal[i].w = 1.0f;
    }
    p->probe.w = 1.0f;
}

/* @from 0x0a7e9c
   Nothing. */
void GroupStepNothing1(void)
{
}

/* @from 0x0a7ea4
   Nothing. */
void GroupStepNothing2(void)
{
}

/* ---- the road's edges ---- */
/* The cross section of the road at a course position. */
typedef struct RoadCut {
    const RoadPoint *a, *b;     /* the points either side */
    int n;                      /* a's index */
    float f;                    /* the way from a to b */
    float hi, lo;               /* the lateral position of the two edges */
} RoadCut;

static RoadCut CutRoad(float s)
{
    RoadCut c;
    float near;

    c.n = rr_f2i(s);
    c.f = s - (float)c.n;
    c.a = &Points()[c.n];
    c.b = &Points()[CourseWrap(c.n + 1)];
    near = c.a->widthPos;
    c.hi = (((float)c.b->widthPos - near) * c.f + near) * LATERAL_UNIT;
    near = c.a->widthNeg;
    c.lo = (((float)c.b->widthNeg - near) * c.f + near) * -LATERAL_UNIT;
    return c;
}

/* The edges at a lateral position: the kind of the strip on that side, the edges with its width added, and
   the height it adds there. A place past the strip, or not on one, sets the kind to 0. */
static float EdgeStrip(CarPhys *p, const RoadCut *c, float lateral, int32_t *kind, float *outerHi, float *outerLo,
                       bool wantHeight)
{
    bool below = lateral < (c->hi + c->lo) * 0.5f;
    float x;

    *kind = below ? c->a->loKind : c->a->hiKind;
    *outerLo = c->lo;
    *outerHi = c->hi;
    if (below)
        *outerLo = c->lo - EdgeProfileWidth(p, &c->f, kind);
    else
        *outerHi = c->hi + EdgeProfileWidth(p, &c->f, kind);
    if (!wantHeight)
        return 0.0f;
    x = below ? c->lo - lateral : lateral - c->hi;
    return EdgeProfileHeight(p, &x, &c->f, kind);
}

/* The road at wheel i. Returns the height of the edge strip. */
static float WheelEdges(CarPhys *p, int i, bool wantHeight)
{
    RoadCut c = CutRoad(p->course[i]);

    p->limHi[i] = c.hi;
    p->limLo[i] = c.lo;
    return EdgeStrip(p, &c, p->lat[i], &p->wheelEdgeKind[i], &p->wheelOuterHi[i], &p->wheelOuterLo[i], wantHeight);
}

/* The road at the body: its edges, its events and its heading. Returns the height of the edge strip. */
static float BodyEdges(CarPhys *p)
{
    RoadCut c = CutRoad(p->courseT);
    float h0, turn;

    p->edgeHi = c.hi;
    p->edgeLo = c.lo;
    p->section = CourseEvents_FindSection(&g_mapManager.events, c.n);
    h0 = Wrapped(PointHeading(c.a)).a;
    turn = Wrapped(Wrapped(PointHeading(c.b)).a - h0).a;
    p->roadHeading = Wrapped(Wrapped(turn * c.f).a + h0).a;
    return EdgeStrip(p, &c, p->lateral, &p->edgeKind, &p->outerHi, &p->outerLo, true);
}

/* ---- placing ---- */
/* @from 0x0a7118
   Puts a car down: the position, the wheels round it, the lap, the heading and the course position. */
void CarPhysPlaceWheels(CarPhys *p, Vec4 v, const float *xs, const float *zs, int lap, float heading, float course)
{
    float front, rear;
    RoadCut c;

    CarPhysClear(p);
    p->posX = v.x;
    p->posY = v.y;
    p->posZ = v.z;
    p->heading = heading;
    p->normal = v4_make(0.0f, 1.0f, 0.0f, 1.0f);
    for (int i = 0; i < 4; i++) {
        p->ox[i] = xs[i];
        p->oz[i] = zs[i];
        p->px[i] = v.x + xs[i];
        p->pz[i] = v.z + zs[i];
        p->height[i] = v.y;
        p->wheelNormal[i] = v4_make(0.0f, 1.0f, 0.0f, 1.0f);
        p->course[i] = course;
    }
    front = (zs[0] + zs[1]) * 0.5f;
    rear = (zs[2] + zs[3]) * 0.5f;
    p->frontDist = front < 0.0f ? -front : front;
    p->rearDist = rear < 0.0f ? -rear : rear;
    p->prevCourse = course;
    p->roadCourse = course;
    p->courseT = course;
    c = CutRoad(course);
    p->edgeHi = c.hi;
    p->edgeLo = c.lo;
    p->lap = lap;
    p->checkHeight = true;
    p->smoothNormal = false;
}

/* @from 0x0a737c
   Puts a body without wheels down. */
void CarPhysSetPoint(CarPhys *p, float x, float y, float z, float course)
{
    CarPhysClear(p);
    p->lap = -1;
    p->posX = x;
    p->posY = y;
    p->posZ = z;
    p->normal = v4_make(0.0f, 1.0f, 0.0f, 1.0f);
    p->checkHeight = true;
    p->courseT = p->roadCourse = p->prevCourse = course;
}

/* @from 0x0a742c
   CarPhysPlaceWheels before the first line, from loose numbers. */
void CarPhysPlaceFromPoint(CarPhys *p, const float *xs, const float *zs, float x, float y, float z,
                           float heading, float course)
{
    CarPhysPlaceWheels(p, v4_make(x, y, z, 1.0f), xs, zs, -1, heading, course);
}

/* @from 0x0a747c
   The same at height 0. */
void CarPhysPlaceFromGround(CarPhys *p, const float *xs, const float *zs, float x, float z,
                            float heading, float course)
{
    CarPhysPlaceWheels(p, v4_make(x, 0.0f, z, 1.0f), xs, zs, -1, heading, course);
}

/* @from 0x0a8258
   Puts a car that knows its last place on the road back on the ground: projects it onto the course from
   there, finds the ground under the body and under each wheel, and fits both to it. */
void CarPhysPlaceNearCourse(CarPhys *p)
{
    const PolySet *set = Road();
    Vec4 pt;
    float y = 0.0f;

    SaveCourseAndHeight(p);
    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    p->probeStart = rr_f2i(p->roadCourse);
    p->probeX = p->posX;
    p->probeZ = p->posZ;
    FindRoadPoints(p);
    ProjectProbeOnRoad(p);
    p->lateral = p->probeLateral;
    p->courseT = p->probeCourse;
    LocateWheelPoints(p);
    ProjectWheelsOnRoad(p);
    pt = BodyPoint(p);
    p->polyId = PolygonHeightAt(p, set, &pt, &y);
    if (p->polyId != POLYSET_NONE) {
        p->mode = 0;
        p->posY = y;
    } else {
        /* The probe is still at the last wheel. */
        p->mode = 2;
        ProbePolyHeight(p);
        p->posY = p->probeY;
        set = RunOff();
        p->polyId = p->probePoly;
    }
    for (int i = 0; i < 4; i++) {
        const PolySet *under = set;
        Vec4 v = v4_make(p->px[i], p->height[i], p->pz[i], 1.0f);

        p->probePoly = PolygonHeightAt(p, under, &v, &p->height[i]);
        if (p->probePoly == POLYSET_NONE) {
            under = RunOff();
            p->probePoly = PolygonHeightAt(p, under, &v, &p->height[i]);
        }
        v.y = p->height[i];
        p->wheelNormal[i] = PolySetGetNormal(under, &v, &p->probePoly);
        p->poly[i] = p->probePoly;
    }
    if (p->mode == 0)
        FitWheelsToRoad(p);
    else
        FitWheelsToPolygons(p);
    p->surface = LookupStepTable(set, &p->polyId);
    FitBodyAtPoint(p);
    p->roadCourse = p->courseT;
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* @from 0x0a8a60
   Puts the body where its course and lateral positions say, and takes the road's heading there. */
void PlaceOnCourseLine(CarPhys *p)
{
    const RoadPoint *b = Points();
    float s = p->courseT;
    int n = rr_f2i(s);
    const RoadPoint *a = &b[n];
    float x, z, offX, offZ;

    s -= (float)n;
    if (n + 1 < g_intPeriod)
        b = a + 1;
    x = a->x;
    x += (b->x - x) * s;
    z = a->z;
    z += (b->z - z) * s;
    p->roadHeading = PointHeading(a);
    p->roadHeading += Wrapped(PointHeading(b) - p->roadHeading).a * s;
    p->roadHeading = Wrapped(p->roadHeading).a;
    offX = p->lateral * 1024.0f;
    offZ = 0.0f;
    RotatePair(Wrapped(p->roadHeading), &offZ, &offX);
    p->posZ = z + offZ;
    p->posX = x + offX;
    p->posY = a->y;
    p->posY += (b->y - p->posY) * s;
}

/* ---- the frame step ---- */
/* Keeps the last course position and height, and starts the steps' measure from the old position. */
static void StartStep(CarPhys *p)
{
    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    SaveCourseAndHeight(p);
    WrapHeading(p);
}

/* The polygon under the body and its kind of ground. */
static void FindBodyIn(CarPhys *p, const PolySet *s, const Vec4 *v)
{
    p->polyId = PolygonAt(p, s, v);
    p->surface = LookupStepTable(s, &p->polyId);
}

/* A second record for the step beside the road: where the car is now and where it was. */
static void StartRunOffCopy(CarPhys *w, float x, float z, float y, float heading, float course, bool checkHeight)
{
    CarPhysConstruct(w);
    w->posX = x;
    w->posZ = z;
    w->heading = heading;
    w->posY = y;
    w->courseT = course;
    w->checkHeight = checkHeight;
    SaveCourseAndHeight(w);
}

static void CopyWheelPlaces(CarPhys *w, const CarPhys *p)
{
    w->segment = p->segment;
    for (int k = 0; k < 4; k++) {
        w->ox[k] = p->ox[k];
        w->oz[k] = p->oz[k];
        w->seg[k] = p->seg[k];
    }
    w->frontDist = p->frontDist;
    w->rearDist = p->rearDist;
}

/* For a car fitted to the road: when the body is over the road's edge by margin, works out the whole step
   on the polygons beside the road and blends it in; else does so for each wheel that is. pt: where to look
   for the body's polygon beside the road when it has none on it (NULL: it is not looked for). */
static void BlendRunOff(CarPhys *p, CarPhys *w, float margin, const Vec4 *pt)
{
    if (p->lateral < p->edgeLo + -margin || p->edgeHi + margin < p->lateral) {
        p->mode = 1;
        CopyWheelPlaces(w, p);
        FollowWheelSegments(w);
        SetWheelPolyHeights(w);
        FitWheelsToPolygons(w);
        FitBodyToPolygons(w);
        BlendBodyOverEdge(p, w);
        return;
    }
    if (pt && p->polyId == POLYSET_NONE)
        FindBodyIn(p, RunOff(), pt);
    p->segment = -1;
    for (int i = 0; i < 4; i++) {
        if (p->lat[i] < p->limLo[i] + -margin || p->limHi[i] + margin < p->lat[i]) {
            CopyWheelPlaces(w, p);
            p->state[i] = 1;
            FollowOneWheelSegment(w, i);
            SetOneWheelPolyHeight(w, i);
            FitOneWheelToPolygons(w, i);
            BlendOneWheel(p, w, i);
        } else {
            p->seg[i] = 0xffff;
        }
    }
}

/* @from 0x0a74cc
   A car's step: follows the course's segments, and goes by the road while the body is no more than 4 over
   its edge, by the polygons beside it otherwise. */
void CarPhysicsStep(CarPhys *p)
{
    CarPhys w;
    Vec4 pt;

    StartStep(p);
    pt = BodyPoint(p);
    FindBodyIn(p, Road(), &pt);
    FollowWheelSegments(p);
    if (p->edgeLo + -4.0f <= p->lateral && p->lateral <= p->edgeHi + 4.0f) {
        p->mode = 0;
        StartRunOffCopy(&w, p->posX, p->posZ, p->prevY, p->heading, p->prevCourse, p->checkHeight);
        LocateWheelPoints(p);
        ProjectWheelsOnRoad(p);
        SetWheelRoadHeights(p);
        FitWheelsToRoad(p);
        FitBodyToRoad(p);
    } else {
        p->mode = 2;
        SetWheelPolyHeights(p);
        FitWheelsToPolygons(p);
        FitBodyToPolygons(p);
    }
    p->roadCourse = p->courseT;
    if (p->mode == 0)
        BlendRunOff(p, &w, 0.0f, &pt);
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* @from 0x0a7eac
   The step of a car that may have been put down anywhere: it is on the road when a polygon of the road lies
   under it, and its course points are searched for afresh when it was off the road before. */
void CarPhysicsPlacedStep(CarPhys *p)
{
    int oldMode = p->mode;
    CarPhys w;
    Vec4 pt;

    StartStep(p);
    pt = BodyPoint(p);
    FindBodyIn(p, Road(), &pt);
    if (p->surface >= 0) {
        p->mode = 0;
        StartRunOffCopy(&w, p->posX, p->posZ, p->prevY, p->heading, p->prevCourse, p->checkHeight);
        if (oldMode < 2)
            LocateWheelPoints(p);
        else
            SearchWheelPoints(p);
        ProjectWheelsOnRoad(p);
        SetWheelRoadHeights(p);
        FitWheelsToRoad(p);
        FitBodyToRoad(p);
        p->roadCourse = p->courseT;
        BlendRunOff(p, &w, 3.0f, NULL);
    } else {
        p->mode = 2;
        FollowWheelSegments(p);
        SetWheelPolyHeights(p);
        FitWheelsToPolygons(p);
        FitBodyToPolygons(p);
    }
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* ---- CarPhysicsStep in ten parts, for a group of cars ---- */
/* @from 0x0a78f0
   The start: the road's polygon under the body. */
void GroupStepFindPolygon(CarPhys *p)
{
    Vec4 v;

    StartStep(p);
    v = BodyPoint(p);
    FindBodyIn(p, Road(), &v);
}

/* @from 0x0a79a0
   Follows the course's segments. */
void GroupStepFollowSegments(CarPhys *p)
{
    FollowWheelSegments(p);
}

/* @from 0x0a79bc
   Chooses between the road and the polygons beside it, and keeps the body as it is now for the blend. */
void GroupStepChooseMode(CarPhys *p)
{
    if (p->edgeLo + -4.0f <= p->lateral && p->lateral <= p->edgeHi + 4.0f) {
        p->mode = 0;
        p->savedX = p->posX;
        p->savedZ = p->posZ;
        p->savedY = p->posY;
        p->savedHeading = p->heading;
        p->savedPrevY = p->prevY;
        p->savedPrevCourse = p->prevCourse;
        p->savedCheckHeight = p->checkHeight;
    } else {
        p->mode = 2;
    }
}

/* @from 0x0a7a48
   On the road: the road points round each wheel. */
void GroupStepLocateWheels(CarPhys *p)
{
    if (p->mode == 0)
        LocateWheelPoints(p);
}

/* @from 0x0a7a78
   On the road: each wheel's place between them. */
void GroupStepProjectWheels(CarPhys *p)
{
    if (p->mode == 0)
        ProjectWheelsOnRoad(p);
}

/* @from 0x0a7aa8
   The height under each wheel. */
void GroupStepWheelHeights(CarPhys *p)
{
    if (p->mode == 0)
        SetWheelRoadHeights(p);
    else
        SetWheelPolyHeights(p);
}

/* @from 0x0a7ae0
   The ground under each wheel. */
void GroupStepWheelGround(CarPhys *p)
{
    if (p->mode == 0)
        FitWheelsToRoad(p);
    else
        FitWheelsToPolygons(p);
}

/* @from 0x0a7b18
   The body on its wheels. */
void GroupStepBody(CarPhys *p)
{
    if (p->mode == 0)
        FitBodyToRoad(p);
    else
        FitBodyToPolygons(p);
    p->roadCourse = p->courseT;
}

/* @from 0x0a7b60
   On the road: the blend over its edge. */
void GroupStepBlendOffRoad(CarPhys *p)
{
    CarPhys w;
    Vec4 pt;

    if (p->mode != 0)
        return;
    StartRunOffCopy(&w, p->savedX, p->savedZ, p->savedY, p->savedHeading, p->savedPrevCourse,
                    p->savedCheckHeight);
    pt = v4_make(p->savedX, p->savedY, p->savedZ, 1.0f);
    BlendRunOff(p, &w, 0.0f, &pt);
}

/* @from 0x0a7e70
   The lap and the way covered. */
void GroupStepFinish(CarPhys *p)
{
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* ---- the parts of a step that differ by the ground under the body ---- */
/* @from 0x0a853c
   The road's polygon under the body, the nearest in height. */
void FindBodyPolygonNearHeight(CarPhys *p)
{
    Vec4 v = BodyPoint(p);

    p->polyId = PolySetNearestAt(Road(), &v);
    p->surface = LookupStepTable(Road(), &p->polyId);
}

/* @from 0x0a85b4
   The first of the road's polygons under the body. */
void FindBodyPolygon(CarPhys *p)
{
    Vec4 v = BodyPoint(p);

    p->polyId = PolySetTriangleAt(Road(), &v);
    p->surface = LookupStepTable(Road(), &p->polyId);
}

/* @from 0x0a862c
   The start of a step whose polygon is known: on the road the wheels' road points. */
void StartStepBySurface(CarPhys *p)
{
    int oldMode = p->mode;

    StartStep(p);
    if (p->surface < 0) {
        p->mode = 2;
        return;
    }
    p->mode = 0;
    if (oldMode < 2)
        LocateWheelPoints(p);
    else
        SearchWheelPoints(p);
}

/* @from 0x0a86b0
   The wheels' course positions. */
void ProjectWheelsBySurface(CarPhys *p)
{
    if (p->surface < 0)
        FollowWheelSegments(p);
    else
        ProjectWheelsOnRoad(p);
}

/* @from 0x0a86e8
   The heights under the wheels. */
void HeightWheelsBySurface(CarPhys *p)
{
    if (p->surface < 0)
        SetWheelPolyHeights(p);
    else
        SetWheelRoadHeights(p);
}

/* @from 0x0a8720
   The ground under the wheels. */
void FitWheelsBySurface(CarPhys *p)
{
    if (p->surface < 0)
        FitWheelsToPolygons(p);
    else
        FitWheelsToRoad(p);
}

/* @from 0x0a8758
   The body on its wheels. */
void FitBodyBySurface(CarPhys *p)
{
    if (p->surface < 0) {
        FitBodyToPolygons(p);
    } else {
        FitBodyToRoad(p);
        p->roadCourse = p->courseT;
    }
}

/* @from 0x0a87a0
   The end: a car on the road or not far off it follows no segment. */
void FinishStepBySurface(CarPhys *p)
{
    if (p->mode == 0) {
        if (!(p->lateral < p->edgeLo + -3.0f) && !(p->edgeHi + 3.0f < p->lateral))
            p->segment = -1;
    }
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* @from 0x0a881c
   The step of a car that is moved along its line: the ground is flat at the body's height. */
void StepOnFlatGround(CarPhys *p)
{
    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    WrapHeading(p);
    p->mode = 0;
    p->roadCourse = p->courseT;
    p->segment = -1;
    for (int i = 0; i < 4; i++) {
        p->state[i] = 0;
        p->seg[i] = 0xffff;
        p->height[i] = p->posY;
        p->polyRec[i] = NULL;
    }
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* @from 0x0a88ac
   The step of a car whose place comes from another console: the course position, and the height of the
   ground under the body. Where there is none the old height stays. */
void StepBodyOnly(CarPhys *p)
{
    float oldY = p->posY;
    int oldSurface = p->surface;
    Vec4 v;

    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    SaveCourseAndHeight(p);
    p->probeX = p->posX;
    p->probeZ = p->posZ;
    p->probeSegment = p->segment < 0 ? -1 : p->segment;
    FollowProbeSegment(p);
    p->lateral = p->probeLateral;
    p->segment = p->probeSegment;
    p->courseT = p->probeCourse;
    p->section = CourseEvents_FindSection(&g_mapManager.events, rr_f2i(p->probeCourse));
    v = BodyPoint(p);
    p->polyId = PolygonHeightAt(p, Road(), &v, &p->posY);
    p->surface = LookupStepTable(Road(), &p->polyId);
    if (p->polyId == POLYSET_NONE) {
        ProbeBodyPolyHeight(p);
        p->posY = p->probeY;
        p->polyId = p->probePoly;
        p->surface = LookupStepTable(RunOff(), &p->polyId);
    }
    if (p->polyId == POLYSET_NONE) {
        p->posY = oldY;
        p->surface = oldSurface;
    }
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* ---- the body and the course ---- */
/* @from 0x0a8bf4
   When in the last step the car crossed the course position *b. */
int CourseCrossingTenths(CarPhys *p, const float *b)
{
    float d0 = AngleDiffWrap(&p->prevCourse, b), d1, diff;

    if (rr_absf(d0) > 6.0f)
        return -1;
    d1 = AngleDiffWrap(&p->courseT, b);
    if (rr_absf(d1) > 6.0f)
        return -1;
    if (d0 == d1)
        return -1;
    if (d0 < 0.0f && d1 < 0.0f)
        return -1;
    if (0.0f < d0 && 0.0f < d1)
        return -1;
    diff = d1 - d0;
    if (diff < 0.0f)
        return -2;
    if (diff < 0.001f)
        return 0;
    return rr_f2i(-d0 / diff * 10.0f);
}

/* @from 0x0a8d5c
   The same in c parts of the step, taken back by the ring of n that the time e runs round. */
int CrossingStep(CarPhys *p, const float *b, int c, int n, int e)
{
    float d0 = AngleDiffWrap(&p->prevCourse, b), d1, diff;
    int k;

    if (rr_absf(d0) > 7.0f)
        return -n;
    d1 = AngleDiffWrap(&p->courseT, b);
    if (rr_absf(d1) > 7.0f)
        return -n;
    if (d0 == d1)
        return -n;
    if (d0 < 0.0f && d1 < 0.0f)
        return -n;
    if (0.0f < d0 && 0.0f < d1)
        return -n;
    diff = d1 - d0;
    if (diff < 0.0f)
        return -n - 1;
    if (diff < 0.001f)
        k = c / 2;
    else
        k = rr_f2i(-d0 / diff * (float)c);
    return k - (k + e) % n;
}

/* @from 0x0a8f0c
   Whether the step crossed a course position: 1 forwards, -1 backwards. */
int LapCrossingAt(CarPhys *p, float course)
{
    float a, b, d;

    if (p->courseT < course)
        a = (p->courseT + g_fullTurn) - course;
    else
        a = p->courseT - course;
    if (p->prevCourse < course)
        b = (p->prevCourse + g_fullTurn) - course;
    else
        b = p->prevCourse - course;
    d = a - b;
    if (500.0f < d)
        return -1;
    if (d < -500.0f)
        return 1;
    return 0;
}

/* The place on the course's centre line at a course position. */
static Vec3 CentreAt(float s)
{
    int n = rr_f2i(s);
    const RoadPoint *a = &Points()[n];
    const RoadPoint *b = n + 1 >= g_intPeriod ? Points() : a + 1;
    float f = s - (float)n;

    return v3_make((b->x - a->x) * f + a->x, (b->y - a->y) * f + a->y, (b->z - a->z) * f + a->z);
}

/* @from 0x0a8fa8
   The way along the centre line from the car's course position to *d ahead of it. */
float *GetCarCourseDirection(float *out, CarPhys *p, const float *d)
{
    Vec3 here = CentreAt(p->courseT);
    float ahead = p->courseT + *d;
    Vec3 there = CentreAt(AngleWrapTurn(&ahead));

    out[0] = there.x - here.x;
    out[1] = there.y - here.y;
    out[2] = there.z - here.z;
    out[3] = 1.0f;
    return out;
}

/* @from 0x0a9134
   The class of an edge strip's kind, 0 for no strip. */
int EdgeKindClass(int unused, int i)
{
    (void)unused;
    return i ? g_edgeKindClass[i - 44] : 0;
}

/* @from 0x0ae9f8
   Keeps the course position and the height for the next step. */
void SaveCourseAndHeight(CarPhys *p)
{
    p->prevCourse = p->courseT;
    p->prevY = p->posY;
}

/* @from 0x0aea0c
   Counts the lap when the course position jumps round the ring's end. Lap -1 is before the first line,
   which counts as no lap either way. */
void CountLapCrossing(CarPhys *p)
{
    float d = p->courseT - p->prevCourse;

    if (500.0f < d) {
        if (p->lap)
            p->lapStep = -1;
        p->lap--;
    } else if (d < -500.0f) {
        if (p->lap != -1)
            p->lapStep = 1;
        p->lap++;
    } else {
        p->lapStep = 0;
    }
}

/* @from 0x0aea84
   The course and lateral steps, from the positions kept in them. */
void MeasureCourseStep(CarPhys *p)
{
    p->lateralStep = p->lateral - p->lateralStep;
    p->courseStep = AngleDiffWrap(&p->courseT, &p->courseStep);
}

/* ---- finding the road ---- */
/* Turns wheel i's offset by the car's heading and puts the wheel, and the probe, there. */
static void PlaceWheel(CarPhys *p, int i)
{
    float x = p->ox[i], z = p->oz[i];

    RotatePair(Wrapped(p->heading), &z, &x);
    p->probeX = p->px[i] = p->posX + x;
    p->probeZ = p->pz[i] = p->posZ + z;
}

static void FindWheelPoints(CarPhys *p)
{
    for (int i = 0; i < 4; i++) {
        PlaceWheel(p, i);
        FindRoadPoints(p);
        p->node0[i] = p->probePoint0;
        p->node1[i] = p->probePoint1;
    }
}

/* @from 0x0a9158
   Finds the road points round each wheel, near the car's last course position. */
void LocateWheelPoints(CarPhys *p)
{
    p->probeStart = rr_f2i(p->prevCourse);
    FindWheelPoints(p);
}

/* @from 0x0a9248
   The same for a car that may have moved far. */
void SearchWheelPoints(CarPhys *p)
{
    FindProbeStart(p);
    FindWheelPoints(p);
}

/* The segment that holds v, looked for from segment idx to at most limit away. idx when there is none. */
static int SegmentOf(const RunOffPoint *segs, Vec2 v, int idx, int limit)
{
    if (SegmentSide(v, &segs[idx]) >= 0.0f) {
        for (int k = 1; k < limit; k++) {
            if (SegmentSide(v, &segs[SegWrap(idx + k)]) < 0.0f)
                return SegWrap(idx + k - 1);
        }
    } else {
        for (int k = 1; k < limit; k++) {
            int j = SegWrap(idx - k);
            if (SegmentSide(v, &segs[j]) >= 0.0f)
                return j;
        }
    }
    return idx;
}

/* The course point in the middle of a segment. */
static int MiddlePoint(const RunOffPoint *segs, int seg)
{
    int lo = rr_f2i(segs[seg].pos);
    int end = rr_f2i(segs[SegWrap(seg + 1)].pos);
    return CourseWrap((CourseDiff(end, lo) >> 1) + lo);
}

/* @from 0x0a9330
   Finds the course point to look for the wheels from, when the car may have moved far: from the segment
   that holds it, walks on to the side the car is on until a segment's middle is past it, and halves the
   way between the last two. */
void FindProbeStart(CarPhys *p)
{
    const RunOffPoint *segs = g_mapManager.areas.runOff;
    Vec2 v = V2(p->posX, p->posZ);
    float pos[2] = { p->posX, p->posZ };
    int cur = SegmentOf(segs, v, p->segment, 21);
    int m = MiddlePoint(segs, cur);
    int dir = CourseSide(v, m) < 0.0f ? 1 : -1;

    p->probeStart = m;
    for (int k = 0; k < g_intPeriod2; k++) {
        int at;
        cur = SegWrap(cur + dir);
        at = MiddlePoint(segs, cur);
        if (dir == 1 && CourseSide(v, at) >= 0.0f) {
            p->probeStart = FindRoadPointBetween(pos, m, at);
            break;
        }
        if (dir == -1 && CourseSide(v, at) < 0.0f) {
            p->probeStart = FindRoadPointBetween(pos, at, m);
            break;
        }
    }
}

/* @from 0x0a98d8
   Finds the two road points round the probe, among the sixteen steps round probeStart. */
void FindRoadPoints(CarPhys *p)
{
    Vec2 v = V2(p->probeX, p->probeZ);
    int lo = p->probeStart - 8;
    int hi = p->probeStart + 8;

    while (hi - lo > 1) {
        int mid = lo + (hi - lo) / 2;
        if (CourseSide(v, CourseWrap(mid)) < 0.0f)
            lo = mid;
        else
            hi = mid;
    }
    p->probePoint0 = CourseWrap(lo);
    p->probePoint1 = CourseWrap(hi);
}

/* @from 0x0aa204
   The road point before pos, between lo and hi. */
int FindRoadPointBetween(const float *pos, int lo, int hi)
{
    /* Half the way back from hi. */
    int m = CourseWrap((CourseDiff(lo, hi) >> 1) + hi);

    if (CourseSide(V2(pos[0], pos[1]), m) < 0.0f) {
        if (CourseDiff(hi, m) < 2)
            return m;
        return FindRoadPointBetween(pos, m, hi);
    }
    if (CourseDiff(m, lo) < 2)
        return lo;
    return FindRoadPointBetween(pos, lo, m);
}

/* @from 0x0aa374
   Each wheel's course and lateral position, between its road points. */
void ProjectWheelsOnRoad(CarPhys *p)
{
    for (int i = 0; i < 4; i++) {
        p->probeX = p->px[i];
        p->probeZ = p->pz[i];
        p->probePoint0 = p->node0[i];
        p->probePoint1 = p->node1[i];
        ProjectProbeOnRoad(p);
        p->lat[i] = p->probeLateral;
        p->course[i] = p->probeCourse;
        p->frac[i] = p->probeFrac;
    }
}

/* @from 0x0aa3f8
   The probe's place between its two road points: how far it is from the line between them, and the share
   of the way, corrected for the lines across the road at the two points, which are not parallel. */
void ProjectProbeOnRoad(CarPhys *p)
{
    const RoadPoint *e = &Points()[p->probePoint0];
    const RoadPoint *f = &Points()[p->probePoint1];
    float dy = e->z - f->z;
    float dx = e->x - f->x;
    float a = Wrapped(Atan2PolyUnchecked(dx, dy)).a;
    float s = SinPolyHalfTurn(a);
    float c = CosPolyHalfTurn(a);
    float den = dx * s + dy * c;
    float num = (e->x - p->probeX) * s + (e->z - p->probeZ) * c;
    float u = (p->probeX - e->x) * c - (p->probeZ - e->z) * s;
    float headingE = Wrapped(PointHeading(e)).a;
    float headingF = Wrapped(PointHeading(f)).a;
    float t = u * TanPoly(Wrapped(a - headingE).a);
    float frac, w;

    den += t;
    num += t;
    den -= u * TanPoly(Wrapped(a - headingF).a);
    frac = num / den;
    if (frac > 1.0f)
        frac = 1.0f;
    else if (frac < 0.0f)
        frac = 0.0f;
    w = (float)p->probePoint0 + frac;
    p->probeFrac = frac;
    p->probeCourse = AngleWrapTurn(&w);
    p->probeLateral = u * LATERAL_UNIT;
}

/* Follows the course's segments with wheel i. */
static void FollowWheel(CarPhys *p, int i)
{
    PlaceWheel(p, i);
    p->probeSegment = p->segment < 0 ? -1 : (int16_t)p->seg[i];
    FollowProbeSegment(p);
    p->lat[i] = p->probeLateral;
    p->course[i] = p->probeCourse;
    p->frac[i] = p->probeFrac;
    p->seg[i] = (uint16_t)p->probeSegment;
}

/* @from 0x0aa608
   Places the wheels and finds their course positions by the segments; the last wheel's becomes the car's. */
void FollowWheelSegments(CarPhys *p)
{
    p->probeStart = rr_f2i(p->courseT);
    for (int i = 0; i < 4; i++)
        FollowWheel(p, i);
    p->segment = (int16_t)p->seg[3];
}

/* @from 0x0aaf68
   The same for one wheel. */
void FollowOneWheelSegment(CarPhys *p, int i)
{
    p->probeStart = rr_f2i(p->courseT);
    FollowWheel(p, i);
}

/* @from 0x0aa748
   Finds the segment that holds the probe, from its last one (or by the last course position, when it has
   none), and projects the probe onto it: from the centre of a curve, or square to a straight. */
void FollowProbeSegment(CarPhys *p)
{
    const RunOffPoint *segs = g_mapManager.areas.runOff;
    const RunOffPoint *s, *n;
    Vec2 v = V2(p->probeX, p->probeZ);
    Vec2 start, across, q;
    float ratio, mean, pos, dist;

    if (p->probeSegment < 0) {
        if (p->prevCourse < segs[0].pos) {
            p->probeSegment = (int16_t)(g_intPeriod2 - 1);
        } else {
            int k = g_intPeriod2 >> 1;
            k = p->prevCourse < segs[k].pos ? 1 : k + 1;
            while (k < g_intPeriod2 && !(p->prevCourse < segs[k].pos))
                k++;
            p->probeSegment = (int16_t)SegWrap(k - 1);
        }
    }
    p->probeSegment = (int16_t)SegmentOf(segs, v, p->probeSegment, g_intPeriod2);

    s = &segs[p->probeSegment];
    start = V2(s->x, s->z);
    across = V2(s->ex, s->ez);
    if (s->curved) {
        Vec2 centre = V2(s->cx, s->cz);
        Vec2 r = Diff(v, centre);
        float den = Dot(across, r);
        q = AddScaled(centre, Dot(across, Diff(start, centre)) / den, r);
    } else {
        Vec2 dir = V2(s->cx, s->cz);
        float den = Dot(across, dir);
        q = AddScaled(v, Dot(across, Diff(start, v)) / den, dir);
    }
    n = &segs[SegWrap(p->probeSegment + 1)];
    ratio = Length(Diff(q, start)) / Length(Diff(V2(n->x, n->z), start));
    mean = AngleDiffWrap(&n->pos, &s->pos) * ratio + s->pos;
    pos = AngleWrapTurn(&mean);
    p->probeCourse = pos;
    p->probeFrac = pos - (float)rr_f2i(pos);
    dist = Length(Diff(q, v)) * LATERAL_UNIT;
    p->probeLateral = Dot(across, Diff(v, start)) < 0.0f ? dist : -dist;
}

/* ---- heights ---- */
/* @from 0x0ab074
   The road's height under each wheel. */
void SetWheelRoadHeights(CarPhys *p)
{
    for (int i = 0; i < 4; i++) {
        g_probeWheel = i;
        p->probePoint0 = p->node0[i];
        p->probeLateral = p->lat[i];
        p->probePoint1 = p->node1[i];
        p->probeFrac = p->frac[i];
        ProbeRoadHeight(p);
        p->height[i] = p->probeY;
    }
}

/* @from 0x0ab0fc
   The road's height at the probe, from the cross sections of its two road points. */
void ProbeRoadHeight(CarPhys *p)
{
    const CourseAreas *areas = &g_mapManager.areas;
    const RoadPoint *e0 = &areas->road[p->probePoint0];
    const RoadPoint *e1 = &areas->road[p->probePoint1];
    const int16_t *s0 = areas->danmen[e0->section].h;
    const int16_t *s1 = areas->danmen[e1->section].h;
    float x = p->probeLateral + 32.0f;
    float f, a, b, h0, h1;
    int n;

    if (x < 1.0f)
        x = 1.0f;
    else if (62.0f < x)
        x = 62.0f;
    n = rr_f2i(x);
    f = x - (float)n;
    a = (float)s0[n] + ((float)s0[n + 1] - (float)s0[n]) * f;
    b = (float)s1[n] + ((float)s1[n + 1] - (float)s1[n]) * f;
    h1 = e1->y + b;
    h0 = e0->y + a;
    p->probeY = (h1 - h0) * p->probeFrac + h0;
}

/* @from 0x0ab220
   The height of the ground beside the road under each wheel. */
void SetWheelPolyHeights(CarPhys *p)
{
    for (int i = 0; i < 4; i++)
        SetOneWheelPolyHeight(p, i);
}

/* @from 0x0ab43c
   The same under one wheel. */
void SetOneWheelPolyHeight(CarPhys *p, int i)
{
    p->probeX = p->px[i];
    p->probeZ = p->pz[i];
    ProbePolyHeight(p);
    p->height[i] = p->probeY;
    p->poly[i] = p->probePoly;
    p->polyRec[i] = p->probeRec;
}

/* @from 0x0ab2a4
   The polygon beside the road under the probe and its height, the body's own height when there is none.
   The grid cell that was looked in is kept either way. */
void ProbePolyHeight(CarPhys *p)
{
    Vec4 v = v4_make(p->probeX, p->posY, p->probeZ, 1.0f);
    const PolySetCell *cell = NULL;

    if (p->checkHeight)
        p->probePoly = PolySetNearestRecord(RunOff(), &v, &p->probeY, &cell);
    else
        p->probePoly = PolySetRecordAt(RunOff(), &v, &p->probeY, &cell);
    if (p->probePoly == POLYSET_NONE)
        p->probeY = p->posY;
    p->probeRec = cell ? cell : &s_noCell;
}

/* @from 0x0ab370
   The same, for the step of the body alone. */
void ProbeBodyPolyHeight(CarPhys *p)
{
    ProbePolyHeight(p);
}

/* @from 0x0ab4ac
   The height of the strip beside the road, by its kind: past the edge (*x above 0) the strip itself, before
   it (0 and less) the ramp that leads up to it. *y runs from 0 to 1 between two road points: strips begin
   and end along it. */
float EdgeProfileHeight(CarPhys *p, const float *px, const float *py, int32_t *s)
{
    const float x = *px, y = *py;
    bool neg = *s < 0;
    int n = neg ? -*s : *s;
    float r = 0.0f;

    if (0.0f < x) {
        switch (n) {
        case 1:
            r = x < 1.0f ? 80.0f : 0.0f;
            break;
        case 2:
            if (x < 1.0f) {
                if (y < 0.25f)
                    r = x * ((0.25f - y) * 120.0f + 10.0f) + 15.0f;
                else
                    r = x * 40.0f * y + 15.0f;
            } else if (neg) {
                if (x < 1.55f) {
                    if (y < 0.25f)
                        r = (1.55f - x) / 0.55f * ((0.25f - y) * 120.0f + 25.0f);
                    else
                        r = (1.55f - x) / 0.55f * (y * 40.0f + 15.0f);
                }
            } else if (x < 1.1f) {
                if (y < 0.25f)
                    r = (1.1f - x) * ((0.25f - y) * 1200.0f + 250.0f);
                else
                    r = (1.1f - x) * (y * 400.0f + 150.0f);
            }
            break;
        case 9:
            if (x < 0.6f) {
                r = x * 50.0f + 10.0f;
            } else if (neg) {
                if (x < 1.2f)
                    r = (1.2f - x) * 100.0f;
            } else if (x < 0.8f) {
                r = (0.8f - x) * 250.0f + 10.0f;
            } else if (x < 0.9f) {
                r = (0.9f - x) * 100.0f;
            }
            break;
        case 21:
            if (x < 1.0f) {
                if (y < 0.75f)
                    r = x * 40.0f * (1.0f - y) + 15.0f;
                else
                    r = x * ((y - 0.75f) * 120.0f + 10.0f) + 15.0f;
            } else if (neg) {
                if (x < 1.55f) {
                    if (y < 0.75f)
                        r = (1.55f - x) / 0.55f * ((1.0f - y) * 40.0f + 15.0f);
                    else
                        r = (1.55f - x) / 0.55f * ((y - 0.75f) * 120.0f + 25.0f);
                }
            } else if (x < 1.1f) {
                if (y < 0.75f)
                    r = (1.1f - x) * 550.0f * (1.0f - y);
                else
                    r = (1.1f - x) * ((y - 0.75f) * 1200.0f + 250.0f);
            }
            break;
        case 3 ... 8:
        case 10 ... 20:
        case 22 ... 24: {
            float lim = EdgeProfileWidth(p, py, s);
            if (x < lim)
                r = 10.0f;
            else if (x < lim + 0.1f)
                r = (lim + 0.1f - x) * 100.0f;
            break;
        }
        case 25:
            if (x < 0.3f)
                r = x * 166.66666f + 10.0f;
            else if (x < 0.75f)
                r = 60.0f;
            else if (x < 1.05f)
                r = (1.05f - x) * 166.66666f + 10.0f;
            else if (x < 1.15f)
                r = (1.15f - x) * 100.0f;
            break;
        case 26:
            /* The original has a slope for the other side's outer end too, from 0.44 to 0.54, but asks for x
               below 0.44 once more in front of it: that strip ends sharply. */
            if (x < 0.44f) {
                r = x * 136.36363f + 10.0f;
            } else if (neg) {
                if (x < 1.14f)
                    r = (1.14f - x) * 100.0f;
            }
            break;
        case 44:
            if (x < 0.390625f)
                r = x * 60.0f / 0.390625f + 10.0f;
            else if (x < 0.9765625f)
                r = (0.9765625f - x) * 60.0f / 0.5859375f + 10.0f;
            else if (x < 1.0765625f)
                r = (1.0765625f - x) * 100.0f;
            break;
        case 45 ... 48:
            if (x < 0.9765625f)
                r = 10.0f;
            else if (x < 1.0765625f)
                r = (1.0765625f - x) * 100.0f;
            break;
        case 49:
            if (x < 0.9765625f) {
                if (y < 0.25f)
                    r = x / 0.9765625f * (60.0f - y * 45.0f * 4.0f) + 10.0f;
                else
                    r = x / 0.9765625f * 60.0f * y + 10.0f;
            } else if (x < 1.0765625f) {
                if (y < 0.25f)
                    r = (1.0765625f - x) / 0.1f * (60.0f - y * 45.0f * 4.0f) + 10.0f;
                else
                    r = (1.0765625f - x) / 0.1f * (y * 60.0f) + 10.0f;
            }
            break;
        case 50:
            r = y * 100.0f;
            break;
        case 51:
            r = 100.0f;
            break;
        case 52:
            r = (1.0f - y) * 100.0f;
            break;
        case 53:
            if (x < 0.9765625f)
                r = x * 50.0f;
            else if (x < 1.0765625f)
                r = (1.0765625f - x) / 0.1f * 50.0f;
            break;
        case 54:
            if (x < 0.9765625f) {
                if (y < 0.95f) {
                    if (y * 0.9765625f / 0.95f < x)
                        r = y / 0.95f * 50.0f;
                    else
                        r = x / 0.9765625f * 50.0f;
                } else {
                    float k = (y - 0.95f) / 0.05f;
                    if (0.9765625f - k < x)
                        r = k * 50.0f;
                    else
                        r = x / 0.9765625f * 50.0f;
                }
            } else if (x < 1.0765625f) {
                if (y < 0.95f) {
                    float k = y / 0.95f;
                    if (x < 1.0765625f - k * 0.1f)
                        r = k * 50.0f;
                    else
                        r = (1.0765625f - x) / 0.1f * 50.0f;
                } else {
                    float k = (y - 0.95f) / 0.05f;
                    if (x < k * 0.1f + 0.9765625f)
                        r = k * 50.0f;
                    else
                        r = (1.0765625f - x) / 0.1f * 50.0f;
                }
            }
            break;
        case 55:
        case 62:
            r = y * 160.0f;
            break;
        case 56:
        case 63:
            r = 160.0f;
            break;
        case 57:
        case 64:
            r = (1.0f - y) * 160.0f;
            break;
        case 58:
            r = y * 150.0f;
            break;
        case 59:
            r = 150.0f;
            break;
        case 60:
            r = (1.0f - y) * 150.0f;
            break;
        case 61:
            if (x < 0.78125f)
                r = x * 40.0f + 10.0f;
            else if (x < 0.9765625f)
                r = (0.9765625f - x) * 40.0f / 0.1953125f + 10.0f;
            else if (x < 1.0765625f)
                r = (1.0765625f - x) * 10.0f / 0.1f;
            break;
        }
    } else {
        switch (n) {
        case 1:
            r = -0.1f < x ? x * 800.0f + 80.0f : 0.0f;
            break;
        case 2:
        case 21:
            if (-0.1f < x)
                r = x * 150.0f + 15.0f;
            break;
        case 3 ... 20:
        case 25:
        case 26:
        case 61:
            if (-0.1f < x)
                r = x * 100.0f + 10.0f;
            break;
        case 50:
            if (-0.9765625f < x)
                r = y * 100.0f * (x + 0.9765625f);
            break;
        case 51:
            if (-0.9765625f < x)
                r = (x + 0.9765625f) * 100.0f;
            break;
        case 52:
            if (-0.9765625f < x)
                r = (1.0f - y) * 100.0f * (x + 0.9765625f);
            break;
        case 55:
        case 62:
            if (-0.29296875f < x)
                r = y * 160.0f * (x + 0.29296875f) / 0.29296875f;
            break;
        case 56:
        case 63:
            if (-0.29296875f < x)
                r = (x + 0.29296875f) * 160.0f / 0.29296875f;
            break;
        case 57:
        case 64:
            if (-0.29296875f < x)
                r = (1.0f - y) * 160.0f * (x + 0.29296875f) / 0.29296875f;
            break;
        case 58:
            if (-0.78125f < x)
                r = y * 150.0f * (x + 0.78125f) / 0.78125f;
            break;
        case 59:
            if (-0.78125f < x)
                r = (x + 0.78125f) * 150.0f / 0.78125f;
            break;
        case 60:
            if (-0.78125f < x)
                r = (1.0f - y) * 150.0f * (x + 0.78125f) / 0.78125f;
            break;
        }
    }
    if (r <= 0.0f)
        *s = 0;
    return r;
}

/* @from 0x0ac400
   The width of the strip beside the road, by its kind; none for the kinds with a sign. */
float EdgeProfileWidth(CarPhys *p, const float *v, int32_t *k)
{
    const float y = *v;

    (void)p;
    switch (*k) {
    case 1:
        return 0.2f;
    case 2:
    case 21:
        return 1.0f;
    case 3:
        return 2.6f;
    case 4:
        return 3.0f;
    case 5:
        return 0.55f;
    case 6:
        return 1.2f;
    case 7:
        return y;
    case 8:
        return 1.0f - y;
    case 9:
    case 13:
        return 0.8f;
    case 10:
        return y * 0.26666668f + 0.8f;
    case 11:
        return y * 0.26666668f + 1.0666667f;
    case 12:
        return y * 0.26666668f + 1.3333334f;
    case 14:
        return 1.6f;
    case 15:
        return 0.26666668f * y;
    case 16:
        return (y + 1.0f) * 0.26666668f;
    case 17:
        return (y + 2.0f) * 0.26666668f;
    case 18:
        return 0.26666668f * (3.0f - y);
    case 19:
        return 0.26666668f * (2.0f - y);
    case 20:
        return 0.26666668f * (1.0f - y);
    case 22:
        return 0.4f;
    case 23:
        return 0.3f;
    case 24:
        return 0.6f;
    case 25:
        return 1.05f;
    case 26:
        return 0.44f;
    case 44:
    case 49:
    case 61:
        return 0.9765625f;
    case 45:
        return y * 0.9765625f * 0.5f;
    case 46:
        return (y + 1.0f) * 0.9765625f * 0.5f;
    case 47:
        return (2.0f - y) * 0.9765625f * 0.5f;
    case 48:
        return (1.0f - y) * 0.9765625f * 0.5f;
    case 53:
    case 54:
        return 1.0765625f;
    default:
        return 0.0f;
    }
}

/* @from 0x0ad360
   Finds the polygon beside the road under wheel i: first among the polygons the four wheels have, then in
   the grid cells they were found in, the wheel's own first, and only then in the whole set. */
uint16_t FindWheelPolygon(CarPhys *p, int i)
{
    static const uint8_t order[4][4] = { { 0, 1, 2, 3 }, { 1, 0, 3, 2 }, { 2, 3, 0, 1 }, { 3, 2, 1, 0 } };
    const PolySet *set = RunOff();
    const PolySetCell *cell[4];
    uint16_t id[4], found;

    p->probe = v4_make(p->px[i], p->posY, p->pz[i], 1.0f);
    if (i < 0 || i > 3)
        return POLYSET_NONE;
    for (int k = 0; k < 4; k++) {
        const PolySetCell *c = p->polyRec[order[i][k]];
        id[k] = p->poly[order[i][k]];
        cell[k] = c == NULL ? set->cells : c == &s_noCell ? NULL : c;
    }
    for (int k = 0; k < 4; k++) {
        if (id[k] != POLYSET_NONE && (k == 0 || id[k] != id[k - 1]) && TriangleHoldsPoint(set, &p->probe, &id[k]))
            return id[k];
    }
    for (int k = 0; k < 4; k++) {
        if (!cell[k] || (k > 0 && cell[k] == cell[k - 1]))
            continue;
        found = p->checkHeight ? FindNearestTriangleInRecord(set, &p->probe, &cell[k])
                               : FindTriangleInRecord(set, &p->probe, &cell[k]);
        if (found != POLYSET_NONE)
            return found;
    }
    return PolygonAt(p, set, &p->probe);
}

/* ---- fitting the wheels ---- */
/* What a wheel had before the step, for where no polygon is found. */
typedef struct WheelGround {
    Vec4 normal;
    uint16_t poly;
    int32_t state, surface;
} WheelGround;

static WheelGround KeepWheel(const CarPhys *p, int i)
{
    WheelGround g = { p->wheelNormal[i], p->poly[i], p->state[i], p->wheelSurface[i] };
    return g;
}

static void RestoreWheel(CarPhys *p, int i, const WheelGround *g)
{
    p->wheelSurface[i] = g->surface;
    p->wheelNormal[i] = g->normal;
    p->state[i] = g->state;
    p->poly[i] = g->poly;
}

/* The height of the ground at a point near wheel i: the road's, blended into that of the polygons beside it
   over the first unit from 3 past the edge. The point has the body's height where nothing is found. */
static float SampleGround(CarPhys *p, int i, const Vec4 *v)
{
    float y = v->y;

    if (PolygonAt(p, Road(), v) != POLYSET_NONE) {
        float lat;

        p->probeX = v->x;
        p->probeStart = rr_f2i(p->courseT);
        p->probeZ = v->z;
        FindRoadPoints(p);
        ProjectProbeOnRoad(p);
        lat = p->probeLateral;
        ProbeRoadHeight(p);
        y = p->probeY;
        if (lat < p->limLo[i] + -3.0f || p->limHi[i] + 3.0f < lat) {
            float h = y, t;

            PolygonHeightAt(p, RunOff(), v, &h);
            if (lat < (p->limLo[i] + p->limHi[i]) * 0.5f)
                t = p->limLo[i] + -3.0f - lat;
            else
                t = -3.0f - p->limHi[i] + lat;
            if (t < 0.0f)
                t = 0.0f;
            else if (1.0f < t)
                t = 1.0f;
            y = (h - y) * t + y;
        }
    } else {
        PolygonHeightAt(p, RunOff(), v, &y);
    }
    return y;
}

/* @from 0x0ac630
   Puts the wheels on the road: the edge strip's height is added, and the kind of ground and the normal are
   those of the road's polygon under the wheel, or of the one beside the road. With smooth normals the
   height and the normal come from four points 200 away. */
void FitWheelsToRoad(CarPhys *p)
{
    for (int i = 0; i < 4; i++) {
        WheelGround old = KeepWheel(p, i);

        p->prevHeight[i] = p->height[i];
        p->height[i] += WheelEdges(p, i, true);
        p->probe = v4_make(p->px[i], p->posY, p->pz[i], 1.0f);
        p->probePoly = PolygonAt(p, Road(), &p->probe);
        if (p->probePoly != POLYSET_NONE) {
            p->poly[i] = p->probePoly;
            p->state[i] = 0;
            p->wheelSurface[i] = LookupStepTable(Road(), &p->probePoly);
            p->wheelNormal[i] = PolySetGetNormal(Road(), &p->probe, &p->probePoly);
        } else {
            p->state[i] = 2;
            p->probePoly = PolygonAt(p, RunOff(), &p->probe);
            p->poly[i] = p->probePoly;
            p->wheelSurface[i] = LookupStepTable(RunOff(), &p->probePoly);
            if (p->wheelSurface[i] != -1)
                p->wheelNormal[i] = PolySetGetNormal(RunOff(), &p->probe, &p->probePoly);
            else
                RestoreWheel(p, i, &old);
        }
        if (p->smoothNormal) {
            Vec4 pts[4];
            float sum = 0.0f;

            for (int k = 0; k < 4; k++) {
                pts[k] = p->probe;
                pts[k].x += (k & 1) ? 200.0f : -200.0f;
                pts[k].z += (k & 2) ? 200.0f : -200.0f;
                pts[k].y = SampleGround(p, i, &pts[k]);
                sum += pts[k].y;
            }
            p->wheelNormal[i] = UnitCross(
                v4_make(pts[1].x - pts[2].x, pts[1].y - pts[2].y, pts[1].z - pts[2].z, 1.0f),
                v4_make(pts[0].x - pts[3].x, pts[0].y - pts[3].y, pts[0].z - pts[3].z, 1.0f));
            p->height[i] = sum * 0.25f;
        }
        if (p->wheelEdgeKind[i] != 0)
            p->wheelSurface[i] = 0;
    }
}

/* The ground of wheel i from the polygons beside the road. stripEnds: a strip is given up where the wheel
   is past it. */
static void FitWheelToPolygon(CarPhys *p, int i, bool stripEnds)
{
    WheelGround old = KeepWheel(p, i);

    p->prevHeight[i] = p->height[i];
    WheelEdges(p, i, stripEnds);
    p->probePoly = FindWheelPolygon(p, i);
    if (p->probePoly == POLYSET_NONE) {
        RestoreWheel(p, i, &old);
    } else {
        p->wheelSurface[i] = LookupStepTable(RunOff(), &p->probePoly);
        p->wheelNormal[i] = PolySetGetNormal(RunOff(), &p->probe, &p->probePoly);
    }
    if (p->wheelEdgeKind[i] != 0)
        p->wheelSurface[i] = 0;
}

/* @from 0x0acd80
   Puts the wheels on the polygons beside the road; the heights are known. */
void FitWheelsToPolygons(CarPhys *p)
{
    for (int i = 0; i < 4; i++)
        FitWheelToPolygon(p, i, true);
}

/* @from 0x0ad084
   The same for one wheel. Here a strip counts wherever its side of the road has one. */
void FitOneWheelToPolygons(CarPhys *p, int i)
{
    FitWheelToPolygon(p, i, false);
}

/* ---- fitting the body ---- */
/* The body's course and lateral position from the wheels', by the distances of the two axles. Returns the
   front axle's share. */
static float PlaceBodyOnWheels(CarPhys *p)
{
    float t = p->rearDist / (p->frontDist + p->rearDist);
    float front = CourseBlend(p->course[0], p->course[1], 0.5f);
    float rear = CourseBlend(p->course[2], p->course[3], 0.5f);
    float mean = AngleDiffWrapReverse(&front, &rear) * t + rear;
    float latFront = (p->lat[0] + p->lat[1]) * 0.5f;
    float latRear = (p->lat[2] + p->lat[3]) * 0.5f;

    p->courseT = AngleWrapTurn(&mean);
    p->lateral = (latFront - latRear) * t + latRear;
    return t;
}

/* The way from wheel b to wheel a. */
static Vec4 WheelToWheel(const CarPhys *p, int a, int b)
{
    return v4_make(p->px[a] - p->px[b], p->height[a] - p->height[b], p->pz[a] - p->pz[b], 1.0f);
}

/* The vector square to the ways from wheel c to wheels 0 and 1. */
static Vec3 WheelCross(const CarPhys *p, int c)
{
    Vec3 a = v3_from4(WheelToWheel(p, 0, c));
    Vec3 b = v3_from4(WheelToWheel(p, 1, c));
    Vec3 r;

    Vec3_SetCross(&r, &a, &b);
    return r;
}

/* @from 0x0ad82c
   Puts the body on its four wheels on the road: the position and the height between the axles, the normal
   as the mean of two triangles of wheels, and the bank from it, across the road's heading. */
void FitBodyToRoad(CarPhys *p)
{
    float t = PlaceBodyOnWheels(p);
    float yFront = (p->height[0] + p->height[1]) * 0.5f;
    float yRear = (p->height[2] + p->height[3]) * 0.5f;
    Vec3 n1, n2;
    Vec4 n;

    p->posY = (yFront - yRear) * t + yRear;
    BodyEdges(p);
    n1 = WheelCross(p, 3);
    n2 = WheelCross(p, 2);
    n = v4_make((n1.x + n2.x) * 0.5f, (n1.y + n2.y) * 0.5f, (n1.z + n2.z) * 0.5f, 1.0f);
    p->normal = n;
    Vec3NormalizeInl(&p->normal, &n);
    RotatePair(Wrapped(p->roadHeading), &n.z, &n.x);
    p->bank = Atan2Poly(n.y, n.x);
    if (p->edgeKind != 0)
        p->surface = 0;
}

/* @from 0x0addbc
   Puts the body on the polygons beside the road: the height and the kind of ground are those under the body
   itself, the normal is that of the wheels' diagonals. */
void FitBodyToPolygons(CarPhys *p)
{
    int oldSurface = p->surface;
    float y = 0.0f;
    Vec4 pt;

    PlaceBodyOnWheels(p);
    pt = BodyPoint(p);
    p->polyId = PolygonHeightAt(p, RunOff(), &pt, &y);
    p->surface = LookupStepTable(RunOff(), &p->polyId);
    if (p->surface < 0)
        p->surface = oldSurface;
    /* With no polygon under the body the original takes a height it never set: what an earlier function left
       on the stack there, an address, which is next to 0 as a float. */
    if (p->surface >= 0)
        p->posY = y;
    BodyEdges(p);
    p->bank = 0.0f;
    if (p->edgeKind != 0)
        p->surface = 0;
    p->normal = UnitCross(WheelToWheel(p, 0, 3), WheelToWheel(p, 1, 2));
}

/* @from 0x0ae24c
   Puts the body on the ground at its own place, without its wheels: the polygon it has gives the normal,
   and is then looked up again at the new height. */
void FitBodyAtPoint(CarPhys *p)
{
    const PolySet *set = p->mode == 0 ? Road() : RunOff();
    Vec4 pt;
    float x = 0.0f, z = 0.0f;
    int surface;

    p->posY += BodyEdges(p);
    pt = BodyPoint(p);
    if (p->polyId != POLYSET_NONE)
        p->normal = PolySetGetNormal(set, &pt, &p->polyId);
    else
        p->normal = v4_make(0.0f, 1.0f, 0.0f, 1.0f);
    /* The point that is looked under is an offset of nothing, turned by the heading. */
    RotatePair(Wrapped(p->heading), &z, &x);
    pt.x = x + p->posX;
    pt.z = z + p->posZ;
    p->polyId = PolygonAt(p, set, &pt);
    surface = LookupStepTable(set, &p->polyId);
    if (surface >= 0)
        p->surface = surface;
}

/* @from 0x0ae674
   Puts the body on the road at its own place; the normal comes from the road's height at two points 400 to
   either side and 400 back. */
void FitBodyByProbes(CarPhys *p)
{
    Vec4 d1, d2;

    p->posY += BodyEdges(p);
    p->probeX = p->posX + 400.0f;
    p->probeZ = p->posZ - 400.0f;
    FindRoadPoints(p);
    ProjectProbeOnRoad(p);
    ProbeRoadHeight(p);
    d1 = v4_make(p->probeX - p->posX, p->probeY - p->posY, p->probeZ - p->posZ, 1.0f);
    p->probeX = p->posX - 400.0f;
    FindRoadPoints(p);
    ProjectProbeOnRoad(p);
    ProbeRoadHeight(p);
    d2 = v4_make(p->probeX - p->posX, p->probeY - p->posY, p->probeZ - p->posZ, 1.0f);
    p->normal = UnitCross(d1, d2);
}

/* ---- the blend over the road's edge ---- */
/* How far a lateral position is past the nearer edge and margin. */
static inline float PastEdge(float lo, float hi, float lateral, float margin)
{
    if (lateral < (lo + hi) * 0.5f)
        return lo + -margin - lateral;
    return -margin - hi + lateral;
}

static inline float Share(float t)
{
    if (t < 0.0f)
        return 0.0f;
    if (1.0f < t)
        return 1.0f;
    return t;
}

static inline void Blend(float *d, float s, float t)
{
    *d = (s - *d) * t + *d;
}

/* Moves the body of p towards q's by t. */
static void BlendBody(CarPhys *p, const CarPhys *q, float t)
{
    Vec4 diff = p->normal, sum = p->normal, step;

    Blend(&p->posY, q->posY, t);
    p->courseT = CourseBlend(q->courseT, p->courseT, t);
    Blend(&p->lateral, q->lateral, t);
    AngleBlend(&p->roadHeading, q->roadHeading, t);
    Blend(&p->edgeHi, q->edgeHi, t);
    Blend(&p->edgeLo, q->edgeLo, t);
    Blend(&p->outerHi, q->outerHi, t);
    Blend(&p->outerLo, q->outerLo, t);
    if (q->polyId != POLYSET_NONE)
        p->polyId = q->polyId;
    Vec3SubInl(&diff, &q->normal, &p->normal);
    step = v4_make(t * diff.x, t * diff.y, t * diff.z, 1.0f);
    Vec3AddInl(&sum, &step, &p->normal);
    Vec3NormalizeInl(&p->normal, &sum);
    AngleBlend(&p->bank, q->bank, t);
    if (p->surface < 0)
        p->surface = q->surface;
    if (q->segment >= 0)
        p->segment = q->segment;
}

/* @from 0x0aeacc
   Blends the step beside the road into the one on it, body and wheels: all of it at 4 past the edge. */
void BlendBodyOverEdge(CarPhys *p, CarPhys *q)
{
    BlendBody(p, q, Share(PastEdge(p->edgeLo, p->edgeHi, p->lateral, 0.0f) * 0.25f));
    for (int i = 0; i < 4; i++)
        BlendOneWheel(p, q, i);
}

/* @from 0x0aedb0
   The same for the body alone, between 3 and 4 past the edge. */
void BlendBodyNearEdge(CarPhys *p, CarPhys *q)
{
    BlendBody(p, q, Share(PastEdge(p->edgeLo, p->edgeHi, p->lateral, 3.0f)));
}

/* @from 0x0af064
   Moves the wheels of p towards q's by t: the course position and the last height. */
void BlendWheelRows(CarPhys *p, CarPhys *q, float t)
{
    for (int i = 0; i < 4; i++) {
        if (p->wheelSurface[i] < 0)
            p->wheelSurface[i] = q->wheelSurface[i];
        p->poly[i] = q->poly[i];
        p->course[i] = CourseBlend(q->course[i], p->course[i], t);
        Blend(&p->prevHeight[i], q->prevHeight[i], t);
    }
}

/* @from 0x0af140
   Blends wheel i of the two steps by how far it is past the road's edge, and gives the result to both. */
void BlendOneWheel(CarPhys *p, CarPhys *q, int i)
{
    float t = Share(PastEdge(p->limLo[i], p->limHi[i], p->lat[i], 0.0f) * 0.25f);

    if (p->wheelSurface[i] < 0)
        p->wheelSurface[i] = q->wheelSurface[i];
    else
        q->wheelSurface[i] = p->wheelSurface[i];
    p->course[i] = CourseBlend(q->course[i], p->course[i], t);
    Blend(&p->prevHeight[i], q->prevHeight[i], t);
    Blend(&p->height[i], q->height[i], t);
    q->course[i] = p->course[i];
    q->prevHeight[i] = p->prevHeight[i];
    q->height[i] = p->height[i];
    p->poly[i] = q->poly[i];
}
