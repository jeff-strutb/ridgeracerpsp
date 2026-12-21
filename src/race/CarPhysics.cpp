/* The car physics object file (retail 0x0a6f6c to 0x0af340): the per car state of the
   physics, its constructor and reset, the per frame step that finds the car on the course and
   on the ground, and the helpers it calls: the projection of a point onto the course points
   and segments, the height of the road and of the ground polygons under the body and the four
   wheels, the run-off beside the road, and the blend between the two. */

#include <math.h>

struct Vec4 {
    float x, y, z, w;
    void Set(float a, float b, float c, float d)
    {
        float *v = &x;
        v[0] = a;
        v[1] = b;
        v[2] = c;
        v[3] = d;
    }
};

/* A vector made from its four values. */
struct NewVec4 : Vec4 {
    NewVec4(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
};

/* The class whose SetCross method (0x09b474) the body fit calls; four words like Vec4. */
struct Vec3 : Vec4 {
    void SetCross(const Vec3 &a, const Vec3 &b);
};

/* The physics state of one car. Offsets are the retail byte offsets. Course positions count
   course points; lateral positions are in units of 1024. The arrays hold one value a wheel. */
struct CarPhys {
    float posX;                 /* 0 */
    float posZ;
    float heading;
    float posY;
    float courseT;              /* 16: the course position of the body */
    float lateral;              /* 20: the distance from the course line */
    float courseStep;           /* 24: the last course position, then the step from it */
    float lateralStep;
    float roadHeading;          /* 32: the road's heading at courseT */
    float edgeHi;               /* 36: the lateral position of the road's two edges */
    float edgeLo;
    float outerHi;              /* 44: the same with the edge strip's width added */
    float outerLo;
    int unused52[3];
    Vec4 normal;                /* 64: the ground normal under the body */
    float bank;                 /* 80 */
    int lap;
    int lapStep;                /* 88: -1, 0 or 1: the lap line was crossed this frame */
    short polyId;               /* 92: the ground polygon under the body, 0xffff for none */
    char pad94[2];
    int edgeKind;               /* 96: the kind of the edge strip on the car's side */
    short segment;              /* 100: the course segment, -1 for none */
    char pad102[2];
    int surface;                /* 104 */
    int mode;                   /* 108: 0 on the road, 1 over its edge, 2 off the road */
    int section;                /* 112: the course event section */
    unsigned char checkHeight;  /* 116: the polygon queries take the polygon nearest in height */
    unsigned char smoothNormal; /* 117: the wheel normals come from four samples */
    char pad118[2];
    float roadCourse;           /* 120: the last course position on the road */
    int unused124;
    float prevCourse;           /* 128 */
    float prevY;
    float probeCourse;          /* 136: the probe: the point the helpers below work on */
    float probeLateral;
    float probeY;
    float probeX;
    float probeZ;
    int probePoint0;            /* 156: the course points either side of the probe */
    int probePoint1;
    short probeSegment;         /* 164 */
    char pad166[2];
    float probeFrac;            /* 168: where the probe lies between the two points */
    float frontDist;            /* 172: the distance of each axle from the body's position */
    float rearDist;
    int probeStart;             /* 180: the course point the search starts at */
    short probePoly;            /* 184 */
    char pad186[2];
    int probeRec;               /* 188: the grid record the polygon was found in */
    float px[4];                /* 192: the wheel positions */
    float pz[4];
    float ox[4];                /* 224: the wheel offsets from the body */
    float oz[4];
    int node0[4];               /* 256: probePoint0 and probePoint1 of each wheel */
    int node1[4];
    float course[4];            /* 288 */
    float lat[4];
    float frac[4];
    float height[4];            /* 336 */
    float prevHeight[4];
    unsigned short poly[4];     /* 368 */
    int polyRec[4];             /* 376 */
    unsigned short seg[4];      /* 392 */
    int state[4];               /* 400: 0 on the road, 1 outside it, 2 on the run-off */
    float limLo[4];             /* 416: the road's edges at the wheel */
    float limHi[4];
    float wheelOuterLo[4];      /* 448: the same with the edge strip added */
    float wheelOuterHi[4];
    int wheelEdgeKind[4];       /* 480 */
    int wheelSurface[4];        /* 496 */
    Vec4 wheelNormal[4];        /* 512 */
    Vec4 probe;                 /* 576: the query point of the polygon lookups */
    float savedX;               /* 592: the body as the step found it */
    float savedZ;
    float savedY;
    float savedPrevY;
    float savedHeading;
    float savedPrevCourse;
    unsigned char savedCheckHeight;
    char pad617[7];
};

/* Byte offsets of the per wheel arrays, for the functions that step through them by address. */
#define ROW_PX 192
#define ROW_PZ 208
#define ROW_OX 224
#define ROW_OZ 240
#define ROW_NODE0 256
#define ROW_NODE1 272
#define ROW_COURSE 288
#define ROW_LAT 304
#define ROW_FRAC 320
#define ROW_HEIGHT 336
#define ROW_PREV_HEIGHT 352
#define ROW_POLY 368
#define ROW_POLY_REC 376
#define ROW_SEG 392
#define ROW_STATE 400
#define ROW_LIM_LO 416
#define ROW_LIM_HI 432
#define ROW_OUTER_LO 448
#define ROW_OUTER_HI 464
#define ROW_EDGE 480
#define ROW_SURFACE 496
#define ROW_NORMAL_X 512
#define ROW_NORMAL_Y 516
#define ROW_NORMAL_Z 520
#define ROW_NORMAL_W 524

/* A wheel array of a car by its byte offset. */
#define PF(q, o) ((float *)((char *)(q) + (o)))
#define PI(q, o) ((int *)((char *)(q) + (o)))
#define PH(q, o) ((short *)((char *)(q) + (o)))

/* One course point: its position, its heading (65536 steps a turn), the road's two edges, its
   row in the height table and the kinds of the edge strips on the two sides. */
struct RoadPoint {
    float x, z, y;
    short angle;
    short hi, lo;
    unsigned short row;
    char pad20[2];
    signed char hiKind, loKind;
};

/* One course segment (40 bytes), g_intPeriod2 of them in a ring: its course position, start
   point and forward direction, whether it is a curve, the curve's centre or the straight's
   direction, and the normal of the line a point is projected along. */
struct RoadSegment {
    float pos;
    float x, z;
    float dirX, dirZ;
    int curved;
    float cx, cz;
    float ex, ez;
};

/* One record of a polygon set's grid (see PolySetQuery.cpp). */
struct Rec {
    signed char n0, n1;
    unsigned short idx, base;
};

/* A ground polygon set (see PolySetQuery.cpp); this file reads its grid records only. */
struct PolySet {
    char head[80];
    const Rec *recs;
    char tail[12];
};

/* The course areas: the point ring, a table of 64 heights per row, the segment ring and the
   polygon sets of the road and of the run-off beside it. */
struct CourseAreas {
    RoadPoint *points;
    short *profiles;
    int count;
    RoadSegment *segments;
    PolySet road;
    PolySet runOff;
};

struct CourseEvents {
    char body[96];
    int FindSection(int dist);
};

/* The map manager: this file reads its event list and its course areas. */
struct MapManager {
    char head[12144];
    CourseEvents events;
    CourseAreas areas;
    CourseEvents *Events() { return &events; }
    CourseAreas *Areas() { return &areas; }
    PolySet *Road() { return &areas.road; }
    PolySet *RunOff() { return &areas.runOff; }
};
extern MapManager g_mapManager;
extern CourseAreas g_courseAreas;   /* g_mapManager.areas by its own name */

/* The same members as byte offsets in the map manager. */
#define COURSE_EVENTS 12144
#define COURSE_AREAS 12240
#define ROAD_SET 12256
#define RUNOFF_SET 12352

extern float g_fullTurn;
extern int g_intPeriod;     /* course points in the ring */
extern int g_intPeriod2;    /* course segments in the ring */
extern int g_probeWheel;    /* the wheel whose road height is being worked out */
extern int g_edgeKindClass[];

/* An angle passed by value in an integer register. */
union Angle {
    float a;
};

void RotatePair(Angle a, float &x, float &y);

extern "C" {
void CarPhysPlaceWheelsRef(void *a, void *b, int c, int d, int e, float f, float g) __asm__("CarPhysPlaceWheels");
void CarPhysClear(CarPhys *p);
void CarPhysConstruct(CarPhys *p);
void CarPhysDestruct(CarPhys *p);
void LocateWheelPoints(CarPhys *p);
void SearchWheelPoints(CarPhys *p);
void FindProbeStart(CarPhys *p);
void FindRoadPoints(CarPhys *p);
int FindRoadPointBetween(const float *pos, int lo, int hi);
void ProjectWheelsOnRoad(CarPhys *p);
void ProjectProbeOnRoad(CarPhys *p);
void FollowWheelSegments(CarPhys *p);
void FollowProbeSegment(CarPhys *p);
void SetWheelRoadHeights(CarPhys *p);
void ProbeRoadHeight(CarPhys *p);
void SetWheelPolyHeights(CarPhys *p);
void ProbePolyHeight(CarPhys *p);
void ProbeBodyPolyHeight(CarPhys *p);
float EdgeProfileHeight(CarPhys *p, const float *x, const float *y, int *s);
float EdgeProfileWidth(CarPhys *p, const float *y, int *s);
void FitWheelsToRoad(CarPhys *p);
void FitWheelsToPolygons(CarPhys *p);
void FitOneWheelToPolygons(CarPhys *p, int i);
unsigned short FindWheelPolygon(CarPhys *p, int i);
void FitBodyToRoad(CarPhys *p);
void FitBodyToPolygons(CarPhys *p);
void FitBodyAtPoint(CarPhys *p);
void SaveCourseAndHeight(CarPhys *p);
void CountLapCrossing(CarPhys *p);
void MeasureCourseStep(CarPhys *p);
void BlendBodyOverEdge(CarPhys *p, CarPhys *q);
void BlendOneWheel(CarPhys *p, CarPhys *q, int i);

void *WrapAngleSplitTurn(void *p);
float *WrapAngleSplitF(float *p) __asm__("WrapAngleSplitTurn");
Angle *WrapAngle(Angle *a) __asm__("WrapAngleSplitTurn");
float AngleDiffWrap(const float *a, const float *b);
float AngleDiffWrapReverse(const float *a, const float *b);
float AngleWrapTurn(const float *a);
int IntWrapPeriod(const int *a);
int IntWrapPeriod2(const int *a);
int IntAngleDiffWrap(const int *a, const int *b);
float SinPolyReduced(float x);
float CosPolyReduced(float x);
float SinPolyHalfTurn(float a);
float CosPolyHalfTurn(float a);
float TanPoly(float a);
float Atan2PolyUnchecked(float x, float z);
float Atan2Poly(float y, float x);

int LookupStepTable(void *t, const short *key);
unsigned short PolySetFindTriangle(PolySet *s, const Vec4 *v);
unsigned short PolySetFindNearestTriangle(PolySet *s, const Vec4 *v);
unsigned short PolySetFindTriangleWithHeight(PolySet *s, const Vec4 *v, float *h);
unsigned short PolySetFindHeight(PolySet *s, const Vec4 *v, float *h);
unsigned short PolySetFindTriangleRecord(PolySet *s, const Vec4 *v, float *h, const Rec **rec);
unsigned short PolySetFindHeightRecord(PolySet *s, const Vec4 *v, float *h, const Rec **rec);
Vec4 PolySetGetNormal(PolySet *s, const Vec4 *v, const short *id);
int TriangleHoldsPoint(PolySet *s, const Vec4 *v, const unsigned short *id);

Vec4 *Vec3SubInl(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3AddInl(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3CrossInl(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3NormalizeInl(Vec4 *d, const Vec4 *a);
}

/* The same two as the class library declares them, with the result by value. */
Vec4 Vec3CrossOf(const Vec4 &a, const Vec4 &b) __asm__("Vec3CrossInl");
Vec4 Vec3NormalizeOf(const Vec4 &a) __asm__("Vec3NormalizeInl");

unsigned short FindTriangleInRecord(PolySet *s, const Vec4 *v, const Rec **rec);
unsigned short FindNearestTriangleInRecord(PolySet *s, const Vec4 *v, const Rec **rec);

/* A 2D vector of the course plane (x and z). */
struct Vec2 {
    float x, y;
    Vec2() {}
    Vec2(float a, float b) : x(a), y(b) {}
    float Len() const { return sqrtf(x * x + y * y); }
};

static inline Vec2 operator-(const Vec2 &a, const Vec2 &b)
{
    Vec2 r;
    r = Vec2(a.x - b.x, a.y - b.y);
    return r;
}

static inline Vec2 operator+(const Vec2 &a, const Vec2 &b)
{
    Vec2 r;
    r = Vec2(a.x + b.x, a.y + b.y);
    return r;
}

static inline Vec2 operator*(float k, const Vec2 &a)
{
    Vec2 r;
    r = Vec2(k * a.x, k * a.y);
    return r;
}

static inline float Dot(const Vec2 &a, const Vec2 &b)
{
    return a.x * b.x + a.y * b.y;
}

/* An index of the course point or segment ring, as the wrap helpers take it. The converting
   constructor gives the copy its stack slot before the argument is worked out, as retail. */
struct RingIndex {
    int i;
    RingIndex(const int &n) : i(n) {}
};

/* The point index i wrapped into the ring. */
static inline int CourseWrap(RingIndex i)
{
    return IntWrapPeriod(&i.i);
}

/* The segment index i wrapped into the ring. */
static inline int SegWrap(RingIndex i)
{
    return IntWrapPeriod2(&i.i);
}

/* The ring distance from point b to point a (within half the ring). */
static inline int CourseDiff(RingIndex a, const int &b)
{
    return IntAngleDiffWrap(&a.i, &b);
}

/* Which side of course point k's heading line the position v lies on (negative: ahead). */
static inline float CourseSide(const Vec2 &v, RoadPoint *list, int k)
{
    RoadPoint *e = &list[k];
    Angle a;
    a.a = e->angle * 9.5873802e-05f;
    float t = WrapAngle(&a)->a;
    return (v.y - e->z) * CosPolyReduced(t) + (v.x - e->x) * SinPolyReduced(t);
}

/* The mean of two course positions, taken the shorter way round the ring. */
static inline float CourseMean(const float *to, const float *from)
{
    float a = *to;
    float b = AngleDiffWrap(&a, from) * 0.5f + *from;
    return AngleWrapTurn(&b);
}

/* The cross product of a and b into r. */
static inline void CrossProduct(const Vec3 &a, const Vec3 &b, Vec3 *r)
{
    r->SetCross(a, b);
}

static inline NewVec4 Sum(const Vec4 &a, const Vec4 &b)
{
    return NewVec4(a.x + b.x, a.y + b.y, a.z + b.z, 1.0f);
}

static inline NewVec4 Scaled(const Vec4 &a, float k)
{
    return NewVec4(a.x * k, a.y * k, a.z * k, 1.0f);
}

/* @implements 0x0a6f6c us CarPhysConstructBase
   WHAT IT DOES: Sets up the car physics state (the first of two entry points). */
extern "C" void CarPhysConstructBase(CarPhys *p)
{
    CarPhysClear(p);
}

/* @implements 0x0a6f88 us CarPhysConstruct
   WHAT IT DOES: Sets up the car physics state (the second entry point). */
extern "C" void CarPhysConstruct(CarPhys *p)
{
    CarPhysClear(p);
}

/* @implements 0x0a6fa4 us CarPhysDestructBase
   WHAT IT DOES: An empty function. */
extern "C" void CarPhysDestructBase(void)
{
}

/* @implements 0x0a6fac us CarPhysDestruct
   WHAT IT DOES: An empty function. */
extern "C" void CarPhysDestruct(CarPhys *p)
{
}

/* @draft 0x0a6fb4 us CarPhysClear
   WHAT IT DOES: Clears the car physics state: zeroes the position, motion and mode fields, sets the two rotations to the identity, and for each of the four wheels zeroes its per wheel values and sets its scale pair to one.
   Remaining difference: 8 of 89 words, store order only: retail stores the lap (84) before the
   normal's w and issues 88 before 80, and in the wheel loop the edge kind (576) before the
   normal's w; here the 1.0 store goes first. Not an alias effect: retail keeps the same store
   in front of floats and ints. */
extern "C" void CarPhysClear(CarPhys *p)
{
    int i;
    p->posX = 0.0f;
    p->posZ = 0.0f;
    p->heading = 0.0f;
    p->posY = 0.0f;
    p->courseT = 0.0f;
    p->lateral = 0.0f;
    p->courseStep = 0.0f;
    p->lateralStep = 0.0f;
    p->roadHeading = 0.0f;
    p->edgeHi = 0.0f;
    p->edgeLo = 0.0f;
    p->outerHi = 0.0f;
    p->outerLo = 0.0f;
    p->normal.Set(0.0f, 0.0f, 0.0f, 1.0f);
    p->bank = 0.0f;
    p->lap = 0;
    p->lapStep = 0;
    p->polyId = 0;
    p->edgeKind = 0;
    p->segment = 0;
    p->surface = 0;
    p->mode = 0;
    p->section = 0;
    p->checkHeight = 0;
    p->smoothNormal = 0;
    p->roadCourse = 0.0f;
    p->prevCourse = 0.0f;
    p->prevY = 0.0f;
    p->probeCourse = 0.0f;
    p->probeLateral = 0.0f;
    p->probeY = 0.0f;
    p->probeX = 0.0f;
    p->probeZ = 0.0f;
    p->probePoint0 = 0;
    p->probePoint1 = 0;
    p->probeSegment = 0;
    p->probeFrac = 0.0f;
    p->frontDist = 0.0f;
    p->rearDist = 0.0f;
    p->probeStart = 0;
    p->probePoly = 0;
    p->probeRec = 0;
    for (i = 0; i < 4; i++) {
        p->px[i] = 0.0f;
        p->pz[i] = 0.0f;
        p->ox[i] = 0.0f;
        p->oz[i] = 0.0f;
        p->course[i] = 0.0f;
        p->lat[i] = 0.0f;
        p->frac[i] = 0.0f;
        p->height[i] = 0.0f;
        p->prevHeight[i] = 0.0f;
        p->limHi[i] = 0.0f;
        p->limLo[i] = 0.0f;
        p->wheelOuterHi[i] = 0.0f;
        p->wheelOuterLo[i] = 0.0f;
        p->node0[i] = 0;
        p->node1[i] = 0;
        p->poly[i] = 0;
        p->polyRec[i] = 0;
        p->seg[i] = 0;
        p->state[i] = 0;
        p->wheelEdgeKind[i] = 0;
        p->wheelSurface[i] = 0;
        p->wheelNormal[i].x = 0.0f;
        p->wheelNormal[i].y = 1.0f;
        p->wheelNormal[i].z = 0.0f;
        p->wheelNormal[i].w = 1.0f;
    }
    p->probe.Set(0.0f, 0.0f, 0.0f, 1.0f);
}

/* @implements 0x0a7e9c us f_0a7e9c
   WHAT IT DOES: An empty function. */
extern "C" void f_0a7e9c(void)
{
}

/* @implements 0x0a7ea4 us f_0a7ea4
   WHAT IT DOES: An empty function. */
extern "C" void f_0a7ea4(void)
{
}

/* @implements 0x0a79a0 us GroupStepFollowSegments
   WHAT IT DOES: Runs the step that FollowWheelSegments does for the car. */
extern "C" void GroupStepFollowSegments(CarPhys *p)
{
    FollowWheelSegments(p);
}

/* @implements 0x0a7a48 us GroupStepLocateWheels
   WHAT IT DOES: Runs the first set-up step when the car's mode flag is clear. */
extern "C" void GroupStepLocateWheels(CarPhys *p)
{
    if (p->mode == 0)
        LocateWheelPoints(p);
}

/* @implements 0x0a7a78 us GroupStepProjectWheels
   WHAT IT DOES: Runs the second set-up step when the car's mode flag is clear. */
extern "C" void GroupStepProjectWheels(CarPhys *p)
{
    if (p->mode == 0)
        ProjectWheelsOnRoad(p);
}

/* @implements 0x0a7aa8 us GroupStepWheelHeights
   WHAT IT DOES: Runs one of two update steps by the car's mode flag. */
extern "C" void GroupStepWheelHeights(CarPhys *p)
{
    if (p->mode == 0)
        SetWheelRoadHeights(p);
    else
        SetWheelPolyHeights(p);
}

/* @implements 0x0a7ae0 us GroupStepWheelGround
   WHAT IT DOES: Runs one of two update steps by the car's mode flag. */
extern "C" void GroupStepWheelGround(CarPhys *p)
{
    if (p->mode == 0)
        FitWheelsToRoad(p);
    else
        FitWheelsToPolygons(p);
}

/* @implements 0x0a7b18 us GroupStepBody
   WHAT IT DOES: Runs one of two steps by the car's mode flag, then copies the height to the stored height. */
extern "C" void GroupStepBody(CarPhys *p)
{
    if (p->mode == 0)
        FitBodyToRoad(p);
    else
        FitBodyToPolygons(p);
    p->roadCourse = p->courseT;
}

/* @implements 0x0a7e70 us GroupStepFinish
   WHAT IT DOES: Runs two steps for the car in order. */
extern "C" void GroupStepFinish(CarPhys *p)
{
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* @implements 0x0a86b0 us ProjectWheelsBySurface
   WHAT IT DOES: Runs one of two steps by the sign of the car's index field. */
extern "C" void ProjectWheelsBySurface(CarPhys *p)
{
    if (p->surface < 0)
        FollowWheelSegments(p);
    else
        ProjectWheelsOnRoad(p);
}

/* @implements 0x0a86e8 us HeightWheelsBySurface
   WHAT IT DOES: Runs one of two steps by the sign of the car's index field. */
extern "C" void HeightWheelsBySurface(CarPhys *p)
{
    if (p->surface < 0)
        SetWheelPolyHeights(p);
    else
        SetWheelRoadHeights(p);
}

/* @implements 0x0a8720 us FitWheelsBySurface
   WHAT IT DOES: Runs one of two steps by the sign of the car's index field. */
extern "C" void FitWheelsBySurface(CarPhys *p)
{
    if (p->surface < 0)
        FitWheelsToPolygons(p);
    else
        FitWheelsToRoad(p);
}

/* @implements 0x0a8758 us FitBodyBySurface
   WHAT IT DOES: Runs one of two steps by the sign of the car's index field; the non-negative case also copies the height. */
extern "C" void FitBodyBySurface(CarPhys *p)
{
    if (p->surface < 0) {
        FitBodyToPolygons(p);
    } else {
        FitBodyToRoad(p);
        p->roadCourse = p->courseT;
    }
}

/* @implements 0x0ae9f8 us SaveCourseAndHeight
   WHAT IT DOES: Copies the car's two height values to their stored copies. */
extern "C" void SaveCourseAndHeight(CarPhys *p)
{
    p->prevCourse = p->courseT;
    p->prevY = p->posY;
}

/* @implements 0x0a9134 us EdgeKindClass
   WHAT IT DOES: Looks up a word of the table for index i, zero for index 0. */
extern "C" int EdgeKindClass(int unused, int i)
{
    return i ? g_edgeKindClass[i - 44] : 0;
}

/* @implements 0x0a79bc us GroupStepChooseMode
   WHAT IT DOES: Copies the car's current position and height into its stored copies when the car is within the window of its last frame, and sets its mode to 2 otherwise. */
extern "C" void GroupStepChooseMode(CarPhys *p)
{
    float d = p->edgeLo + -4.0f;
    if (d <= p->lateral && p->lateral <= p->edgeHi + 4.0f) {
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

/* @implements 0x0a853c us FindBodyPolygonNearHeight
   WHAT IT DOES: Looks up the car's position on the track: stores the lookup's short result and the table entry for the car's key.*/
extern "C" void FindBodyPolygonNearHeight(CarPhys *p)
{
    float v[4];
    v[0] = p->posX;
    v[1] = p->posY;
    v[2] = p->posZ;
    v[3] = 1.0f;
    char *b = (char *)&g_mapManager;
    PolySet *s = (PolySet *)(b + ROAD_SET);
    p->polyId = PolySetFindNearestTriangle(s, (const Vec4 *)v);
    p->surface = LookupStepTable(s, &p->polyId);
}

/* @implements 0x0a85b4 us FindBodyPolygon
   WHAT IT DOES: The second track lookup: the same as FindBodyPolygonNearHeight with the second lookup routine.*/
extern "C" void FindBodyPolygon(CarPhys *p)
{
    float v[4];
    v[0] = p->posX;
    v[1] = p->posY;
    v[2] = p->posZ;
    v[3] = 1.0f;
    char *b = (char *)&g_mapManager;
    PolySet *s = (PolySet *)(b + ROAD_SET);
    p->polyId = PolySetFindTriangle(s, (const Vec4 *)v);
    p->surface = LookupStepTable(s, &p->polyId);
}

/* @implements 0x0a862c us StartStepBySurface
   WHAT IT DOES: Copies the car's position and height to their stored copies, updates the car's mode flag from its index and runs the matching step.
   WrapAngleSplitTurn returns its argument; with that prototype v0 stays live across the call as in retail. */
extern "C" void StartStepBySurface(CarPhys *p)
{
    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    int m = p->mode;
    SaveCourseAndHeight(p);
    WrapAngleSplitTurn(&p->heading);
    if (p->surface < 0) {
        p->mode = 2;
        return;
    }
    p->mode = 0;
    if (m < 2)
        LocateWheelPoints(p);
    else
        SearchWheelPoints(p);
}

/* @implements 0x0a87a0 us FinishStepBySurface
   WHAT IT DOES: Checks the car against the wall window while its mode flag is clear, clearing its index field when it is in range, then runs the two drive steps. */
extern "C" void FinishStepBySurface(CarPhys *p)
{
    if (p->mode == 0) {
        if (!(p->lateral < p->edgeLo + -3.0f) && !(p->edgeHi + 3.0f < p->lateral))
            p->segment = -1;
    }
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* @implements 0x0aea0c us CountLapCrossing
   WHAT IT DOES: Counts the car's offset from its last reading up or down while it moves past +-500, and clears the direction flag otherwise. */
extern "C" void CountLapCrossing(CarPhys *p)
{
    float d = p->courseT - p->prevCourse;
    if (500.0f < d) {
        int c = p->lap;
        int n = c - 1;
        if (c)
            p->lapStep = -1;
        p->lap = n;
    } else if (d < -500.0f) {
        int c = p->lap;
        int n = c + 1;
        if (c != -1)
            p->lapStep = 1;
        p->lap = n;
    } else {
        p->lapStep = 0;
    }
}

/* @implements 0x0aea84 us MeasureCourseStep
   WHAT IT DOES: Updates the car's difference value from its height and its last value, through the angle wrap routine. */
extern "C" void MeasureCourseStep(CarPhys *p)
{
    float t = p->courseT;
    p->lateralStep = p->lateral - p->lateralStep;
    p->courseStep = AngleDiffWrap(&t, &p->courseStep);
}

/* @implements 0x0a742c us CarPhysPlaceFromPoint
   WHAT IT DOES: Builds a four-float vector from three float arguments (its last word a plain 1.0) and calls the shared lookup CarPhysPlaceWheels with it and the two remaining floats. */
extern "C" void CarPhysPlaceFromPoint(void *a0, int a1, int a2, float x, float y, float z, float w, float u)
{
    float v[4];
    v[0] = x;
    v[1] = y;
    v[2] = z;
    v[3] = 1.0f;
    CarPhysPlaceWheelsRef(a0, v, a1, a2, -1, w, u);
}

/* @implements 0x0a747c us CarPhysPlaceFromGround
   WHAT IT DOES: Builds a four-float vector from two floats, with a zero second word and a plain 1.0 last word, and calls the shared lookup CarPhysPlaceWheels with it. */
extern "C" void CarPhysPlaceFromGround(void *a0, int a1, int a2, float x, float y, float z, float w)
{
    float v[4];
    v[0] = x;
    v[2] = y;
    v[3] = 1.0f;
    v[1] = 0.0f;
    CarPhysPlaceWheelsRef(a0, v, a1, a2, -1, z, w);
}

/* @implements 0x0aa374 us ProjectWheelsOnRoad
   WHAT IT DOES: Runs four passes over the car's per-wheel records: each pass copies a few values from the record into the car, runs the step ProjectProbeOnRoad and stores its results back into the record. */
extern "C" void ProjectWheelsOnRoad(CarPhys *p)
{
    for (int i = 0; i < 4; i++) {
        float a = ((float *)((char *)p + ROW_PX))[i];
        float b = ((float *)((char *)p + ROW_PZ))[i];
        int c = ((int *)((char *)p + ROW_NODE0))[i];
        int d = ((int *)((char *)p + ROW_NODE1))[i];
        p->probeX = a;
        p->probeZ = b;
        p->probePoint0 = c;
        p->probePoint1 = d;
        ProjectProbeOnRoad(p);
        float e = p->probeLateral;
        float f = p->probeCourse;
        float g = p->probeFrac;
        ((float *)((char *)p + ROW_LAT))[i] = e;
        ((float *)((char *)p + ROW_COURSE))[i] = f;
        ((float *)((char *)p + ROW_FRAC))[i] = g;
    }
}

/* @implements 0x0ab074 us SetWheelRoadHeights
   WHAT IT DOES: Runs four passes over the car's per-wheel records: each pass numbers the record in a global, copies its values into the car, runs ProbeRoadHeight and stores the result back. */
extern "C" void SetWheelRoadHeights(CarPhys *p)
{
    for (int i = 0; i < 4; i++) {
        int a = ((int *)((char *)p + ROW_NODE0))[i];
        int b = ((int *)((char *)p + ROW_NODE1))[i];
        float c = ((float *)((char *)p + ROW_LAT))[i];
        float d = ((float *)((char *)p + ROW_FRAC))[i];
        g_probeWheel = i;
        p->probePoint0 = a;
        p->probeLateral = c;
        p->probePoint1 = b;
        p->probeFrac = d;
        ProbeRoadHeight(p);
        ((float *)((char *)p + ROW_HEIGHT))[i] = p->probeY;
    }
}

/* @implements 0x0ab220 us SetWheelPolyHeights
   WHAT IT DOES: Runs four passes over the car's per-wheel records: each pass copies two values into the car, runs ProbePolyHeight and stores its results back, the short result going into a packed list. */
extern "C" void SetWheelPolyHeights(CarPhys *p)
{
    for (int i = 0; i < 4; i++) {
        float a = ((float *)((char *)p + ROW_PX))[i];
        float b = ((float *)((char *)p + ROW_PZ))[i];
        p->probeX = a;
        p->probeZ = b;
        ProbePolyHeight(p);
        ((float *)((char *)p + ROW_HEIGHT))[i] = p->probeY;
        ((unsigned short *)((char *)p + ROW_POLY))[i] = p->probePoly;
        ((int *)((char *)p + ROW_POLY_REC))[i] = p->probeRec;
    }
}

/* @implements 0x0ab43c us SetOneWheelPolyHeight
   WHAT IT DOES: Copies the record with index i into the car, runs ProbePolyHeight and stores the car's results back into that record. */
extern "C" void SetOneWheelPolyHeight(CarPhys *p, int i)
{
    float a = ((float *)((char *)p + ROW_PX))[i];
    float b = ((float *)((char *)p + ROW_PZ))[i];
    p->probeX = a;
    p->probeZ = b;
    ProbePolyHeight(p);
    ((float *)((char *)p + ROW_HEIGHT))[i] = p->probeY;
    ((unsigned short *)((char *)p + ROW_POLY))[i] = p->probePoly;
    ((int *)((char *)p + ROW_POLY_REC))[i] = p->probeRec;
}


struct Sub64 {
    float x, y, z, w;
    void Set(float a, float b, float c)
    {
        y = a;
        z = b;
        w = c;
    }
};

/* @draft 0x0a737c us CarPhysSetPoint
   WHAT IT DOES: Sets up the car physics state from four float arguments: the position and height, with the mode and index fields reset and the stored copies cleared.
   The y, z, w stores of the +64 sub-object go through an inline method (Sub64::Set), which gives retail's v1 = s0 + 64 base and its w, y, z order (size 176 now, was 172). Remaining difference (21 of 44 words): retail issues `li -1; addiu v1,s0,64; sw 84; li 1` and then the float stores, so the -1 and the 1 share v0; here sw 84 has no dependants (an int store through s0 does not conflict with the float stores through either base), so sched1 (priority 3, dependants 0) issues it after the three float stores (dependants 3 each), the two constants are live together (v1 and v0) and the sub-object pointer lands in a0. Retail's sw 84 must outrank them in sched1 (it would need three dependants, i.e. an alias conflict with the later float stores); not found what gives it that. */
extern "C" void CarPhysSetPoint(CarPhys *p, float x, float y, float z, float w)
{
    CarPhysClear(p);
    p->lap = -1;
    p->posX = x;
    p->posY = y;
    p->posZ = z;
    p->normal.x = p->heading = 0.0f;
    p->checkHeight = 1;
    ((Sub64 *)&p->normal.x)->Set(1.0f, 0.0f, 1.0f);
    p->smoothNormal = 0;
    p->courseT = p->roadCourse = p->prevCourse = w;
    p->courseStep = p->lateralStep = p->lateral = 0.0f;
}

/* @implements 0x0a78f0 us GroupStepFindPolygon
   WHAT IT DOES: Copies the height and the second height into their stored copies, runs the height copy, then looks up the car's track position with the lookup chosen by the car's flag, and stores the short result and the table entry for the car's key. */
extern "C" void GroupStepFindPolygon(CarPhys *p)
{
    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    SaveCourseAndHeight(p);
    WrapAngleSplitTurn(&p->heading);
    float v[4];
    v[0] = p->posX;
    v[1] = p->posY;
    v[2] = p->posZ;
    v[3] = 1.0f;
    char *b = (char *)&g_mapManager;
    PolySet *s = (PolySet *)(b + ROAD_SET);
    if (p->checkHeight != 0)
        p->polyId = PolySetFindNearestTriangle(s, (const Vec4 *)v);
    else
        p->polyId = PolySetFindTriangle(s, (const Vec4 *)v);
    p->surface = LookupStepTable(s, &p->polyId);
}

/* @implements 0x0a881c us StepOnFlatGround
   WHAT IT DOES: Copies the height and the first height into their stored copies, resets the car's mode and index fields and the four per-wheel arrays, then runs the two steps CountLapCrossing and MeasureCourseStep. */
extern "C" void StepOnFlatGround(CarPhys *p)
{
    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    WrapAngleSplitTurn(&p->heading);
    p->mode = 0;
    p->roadCourse = p->courseT;
    p->segment = -1;
    float h = p->posY;
    for (int i = 0; i < 4; i++) {
        ((int *)((char *)p + ROW_STATE))[i] = 0;
        ((short *)((char *)p + ROW_SEG))[i] = -1;
        ((float *)((char *)p + ROW_HEIGHT))[i] = h;
        ((int *)((char *)p + ROW_POLY_REC))[i] = 0;
    }
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* @implements 0x0a8f0c us LapCrossingAt
   WHAT IT DOES: Compares the car's height and its stored height with a given value, each wrapped by the track length, and returns -1 when the difference is above 500, 1 when it is below -500, and 0 otherwise.*/
extern "C" int LapCrossingAt(CarPhys *p, float x)
{
    float a;
    float b;
    if (p->courseT < x)
        a = (p->courseT + g_fullTurn) - x;
    else
        a = p->courseT - x;
    if (p->prevCourse < x)
        b = (p->prevCourse + g_fullTurn) - x;
    else
        b = p->prevCourse - x;
    float d = a - b;
    if (500.0f < d)
        return -1;
    if (d < -500.0f)
        return 1;
    return 0;
}

/* @implements 0x0a88ac us StepBodyOnly
   WHAT IT DOES: Updates the car's stored position and height, runs the track step FollowProbeSegment, reads the track lookups for the car's position and copies the result into the car, then runs the wheel step when the lookup result is the sentinel and the two drive steps.
   The polygon set pointer is one variable, reassigned to the areas' set (+112) for the retry, so it keeps s2 and 0xffff takes s3. */
extern "C" void StepBodyOnly(CarPhys *p)
{
    float oldY = p->posY;
    int oldSurface = p->surface;
    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    SaveCourseAndHeight(p);
    p->probeX = p->posX;
    p->probeZ = p->posZ;
    if ((short)p->segment < 0)
        p->probeSegment = -1;
    else
        p->probeSegment = p->segment;
    FollowProbeSegment(p);
    p->lateral = p->probeLateral;
    p->segment = p->probeSegment;
    p->courseT = p->probeCourse;
    char *d = (char *)&g_mapManager;
    p->section = ((CourseEvents *)(d + COURSE_EVENTS))->FindSection((int)p->probeCourse);
    char *areas = d + COURSE_AREAS;
    PolySet *set = (PolySet *)(d + ROAD_SET);
    float v[4];
    v[0] = p->posX;
    v[1] = p->posY;
    v[2] = p->posZ;
    v[3] = 1.0f;
    if (p->checkHeight)
        p->polyId = PolySetFindHeight(set, (const Vec4 *)v, &p->posY);
    else
        p->polyId = PolySetFindTriangleWithHeight(set, (const Vec4 *)v, &p->posY);
    p->surface = LookupStepTable(set, &p->polyId);
    if ((unsigned short)p->polyId == 0xffff) {
        ProbeBodyPolyHeight(p);
        p->posY = p->probeY;
        p->polyId = p->probePoly;
        set = (PolySet *)(areas + (RUNOFF_SET - COURSE_AREAS));
        p->surface = LookupStepTable(set, &p->polyId);
    }
    if ((unsigned short)p->polyId == 0xffff) {
        p->posY = oldY;
        p->surface = oldSurface;
    }
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* The query point of the two probe lookups, aligned to its size. */
typedef Vec4 GroundPt __attribute__((aligned(16)));

/* @implements 0x0ab2a4 us ProbePolyHeight
   WHAT IT DOES: Looks up the ground polygon under the wheel probe point with the lookup chosen by the car's flag and stores the polygon id; when nothing is found it zeroes the record number and puts the ground height back to the car's height. The record number (the result record's index in the set's table) is then stored unconditionally, so the zero never survives: retail behaviour, kept as is. */
extern "C" void ProbePolyHeight(CarPhys *p)
{
    PolySet *s = g_mapManager.RunOff();
    GroundPt v;
    const Rec *r;
    v.x = p->probeX;
    v.y = p->posY;
    v.z = p->probeZ;
    v.w = 1.0f;
    if (p->checkHeight)
        p->probePoly = PolySetFindHeightRecord(s, &v, &p->probeY, &r);
    else
        p->probePoly = PolySetFindTriangleRecord(s, &v, &p->probeY, &r);
    if ((unsigned short)p->probePoly == 0xffff) {
        p->probeRec = 0;
        p->probeY = p->posY;
    }
    p->probeRec = r - s->recs;
}

/* @implements 0x0ab370 us ProbeBodyPolyHeight
   WHAT IT DOES: The same ground lookup as ProbePolyHeight (its own copy, with its own 1.0 literal). */
extern "C" void ProbeBodyPolyHeight(CarPhys *p)
{
    PolySet *s = g_mapManager.RunOff();
    GroundPt v;
    const Rec *r;
    v.x = p->probeX;
    v.y = p->posY;
    v.z = p->probeZ;
    v.w = 1.0f;
    if (p->checkHeight)
        p->probePoly = PolySetFindHeightRecord(s, &v, &p->probeY, &r);
    else
        p->probePoly = PolySetFindTriangleRecord(s, &v, &p->probeY, &r);
    if ((unsigned short)p->probePoly == 0xffff) {
        p->probeRec = 0;
        p->probeY = p->posY;
    }
    p->probeRec = r - s->recs;
}

/* @draft 0x0a7118 us CarPhysPlaceWheels
   WHAT IT DOES: Sets the car physics state from a position, the four wheel offsets (two arrays of four) and a course position: clears the state, stores the position, the identity rotations and, for each wheel, its offset and its world position; then derives the two side values from the offsets, the course position and its two neighbouring course points (the next one wrapped) interpolated into the two course fields, and flags the state as placed. 
   Remaining difference: 65 of 153 words, size as retail: the heading, normal and position
   stores before the loop are scheduled differently, the last stores (the lateral copies) come
   in another order, and of the course points' edge values retail loads the first point's hi
   first where its lo comes first here. */
extern "C" void CarPhysPlaceWheels(CarPhys *p, Vec4 v, const float *xs, const float *zs, int idx, float y, float c)
{
    CarPhysClear(p);
    p->posX = v.x;
    p->posZ = v.z;
    p->posY = v.y;
    p->heading = y;
    p->normal.Set(0.0f, 1.0f, 0.0f, 1.0f);
    for (int i = 0; i < 4; i++) {
        p->ox[i] = xs[i];
        p->oz[i] = zs[i];
        p->px[i] = v.x + xs[i];
        p->pz[i] = v.z + zs[i];
        p->height[i] = v.y;
        p->wheelNormal[i].Set(0.0f, 1.0f, 0.0f, 1.0f);
        p->course[i] = c;
    }
    float a = (zs[0] + zs[1]) * 0.5f;
    float b = (zs[2] + zs[3]) * 0.5f;
    if (a < 0.0f)
        a = -a;
    p->frontDist = a;
    if (b < 0.0f)
        b = -b;
    p->rearDist = b;
    int n = (int)c;
    p->prevCourse = c;
    p->roadCourse = c;
    p->courseT = c;
    p->lateral = 0.0f;
    p->lateralStep = 0.0f;
    p->courseStep = 0.0f;
    float fr = c - n;
    RoadPoint *list = g_mapManager.areas.points;
    RoadPoint *e = &list[n];
    RoadPoint *f = &list[CourseWrap(n + 1)];
    p->checkHeight = 1;
    float near = e->hi;
    p->edgeHi = ((f->hi - near) * fr + near) * 0.0009765625f;
    p->lap = idx;
    p->smoothNormal = 0;
    near = e->lo;
    p->edgeLo = ((f->lo - near) * fr + near) * -0.0009765625f;
}

/* @implements 0x0a9158 us LocateWheelPoints
   WHAT IT DOES: Stores the truncated speed, then for each of the four wheels turns the wheel's offset by the car's heading, adds the car's position, stores the result as the wheel's position and as the probe point, runs the ground probe FindRoadPoints and keeps its two results for the wheel.
   HOW: a loop over the four wheels: the wheel offset (ox, oz) is turned by the heading (WrapAngleSplitTurn, RotatePair), the car position is added, and the sums go to px/pz and to the probe point; written through the named wheel arrays so that the stores do not order the loads of the local vector (sched1 then issues the vector loads after the first sum, as retail).
   WAITS: no
   entry: p (car); exit: p wheel positions and probe results written */
extern "C" void LocateWheelPoints(CarPhys *p)
{
    p->probeStart = (int)p->prevCourse;
    Vec4 v;
    Angle a;
    Angle *pa = &a;
    for (int i = 0; i < 4; i++) {
        v.x = p->ox[i];
        v.y = 0.0f;
        v.z = p->oz[i];
        v.w = 1.0f;
        a.a = p->heading;
        WrapAngleSplitTurn(pa);
        RotatePair(a, v.z, v.x);
        float x = p->posX + v.x;
        float z = p->posZ + v.z;
        p->px[i] = x;
        p->pz[i] = z;
        p->probeX = x;
        p->probeZ = z;
        FindRoadPoints(p);
        int c = p->probePoint0;
        int d = p->probePoint1;
        ((int *)((char *)p + ROW_NODE0))[i] = c;
        ((int *)((char *)p + ROW_NODE1))[i] = d;
    }
}

/* @implements 0x0a9248 us SearchWheelPoints
   WHAT IT DOES: Runs the wheel update FindProbeStart, then for each of the four wheels turns the wheel's offset by the car's heading, adds the car's position, stores the result as the wheel's position and as the probe point, runs the ground probe FindRoadPoints and keeps its two results for the wheel.
   HOW: a loop over the four wheels: the wheel offset (ox, oz) is turned by the heading (WrapAngleSplitTurn, RotatePair), the car position is added, and the sums go to px/pz and to the probe point; written through the named wheel arrays so that the stores do not order the loads of the local vector (sched1 then issues the vector loads after the first sum, as retail).
   WAITS: no
   entry: p (car); exit: p wheel positions and probe results written */
extern "C" void SearchWheelPoints(CarPhys *p)
{
    FindProbeStart(p);
    Vec4 v;
    Angle a;
    Angle *pa = &a;
    for (int i = 0; i < 4; i++) {
        v.x = p->ox[i];
        v.y = 0.0f;
        v.z = p->oz[i];
        v.w = 1.0f;
        a.a = p->heading;
        WrapAngleSplitTurn(pa);
        RotatePair(a, v.z, v.x);
        float x = p->posX + v.x;
        float z = p->posZ + v.z;
        p->px[i] = x;
        p->pz[i] = z;
        p->probeX = x;
        p->probeZ = z;
        FindRoadPoints(p);
        int c = p->probePoint0;
        int d = p->probePoint1;
        ((int *)((char *)p + ROW_NODE0))[i] = c;
        ((int *)((char *)p + ROW_NODE1))[i] = d;
    }
}

/* @implements 0x0aeacc us BlendBodyOverEdge
   WHAT IT DOES: the same blend of the car p toward q as BlendBodyNearEdge (which follows it in the
   object), with a quarter of the ring distance as the factor and no ring offset (-0.0), and
   then the four wheels blended by BlendOneWheel.
   HOW: the plain blends are typed field accesses, which GCC's field disambiguation lets
   pass each other between p and q; the two angle blends (AngleBlend) and the course read
   (CourseBlend) go through pointers and stay ordered against the stores. That mix is what
   fixes retail's load and store order.
   WAITS: no
   entry: p, q; exit: nothing */
/* Moves the angle *d toward *s by t along the shorter turn, wrapped. */
static inline void AngleBlend(float *d, const float *s, float t)
{
    float c = *s - *d;
    float e = *WrapAngleSplitF(&c) * t + *d;
    *d = *WrapAngleSplitF(&e);
}

/* The course angle *from moved toward *to by t along the shorter way round the ring,
   wrapped into one turn. */
static inline float CourseBlend(const float *to, const float *from, float t)
{
    float a = *to;
    float b = AngleDiffWrap(&a, from) * t + *from;
    return AngleWrapTurn(&b);
}

extern "C" void BlendBodyOverEdge(CarPhys *p, CarPhys *q)
{
    Vec4 rot;
    Vec4 sum;
    Vec4 step;
    Vec4 diff;
    float t;
    if (p->lateral < (p->edgeLo + p->edgeHi) * 0.5f)
        t = p->edgeLo + -0.0f - p->lateral;
    else
        t = -0.0f - p->edgeHi + p->lateral;
    t *= 0.25f;
    if (t < 0.0f)
        t = 0.0f;
    else if (1.0f < t)
        t = 1.0f;
    p->posY = (q->posY - p->posY) * t + p->posY;
    p->courseT = CourseBlend(&q->courseT, &p->courseT, t);
    p->lateral = (q->lateral - p->lateral) * t + p->lateral;
    AngleBlend(&p->roadHeading, &q->roadHeading, t);
    p->edgeHi = (q->edgeHi - p->edgeHi) * t + p->edgeHi;
    p->edgeLo = (q->edgeLo - p->edgeLo) * t + p->edgeLo;
    p->outerHi = (q->outerHi - p->outerHi) * t + p->outerHi;
    p->outerLo = (q->outerLo - p->outerLo) * t + p->outerLo;
    if (*(unsigned short *)&q->polyId != 0xffff)
        p->polyId = q->polyId;
    Vec3SubInl(&diff, (Vec4 *)&q->normal.x, (Vec4 *)&p->normal.x);
    step.x = t * diff.x;
    step.y = t * diff.y;
    step.z = t * diff.z;
    step.w = 1.0f;
    Vec3AddInl(&sum, &step, (Vec4 *)&p->normal.x);
    Vec3NormalizeInl(&rot, &sum);
    *(Vec4 *)&p->normal.x = rot;
    AngleBlend(&p->bank, &q->bank, t);
    if (p->surface < 0)
        p->surface = q->surface;
    if (q->segment >= 0)
        p->segment = q->segment;
    for (int i = 0; i < 4; i++)
        BlendOneWheel(p, q, i);
}

/* @implements 0x0aedb0 us BlendBodyNearEdge
   WHAT IT DOES: Blends the car p toward the car q along the course: the blend factor is how far the
   course position lateral has come between the two bounds edgeHi and edgeLo (measured round the ring from the
   nearer one, clamped to 0..1); the heights, the course angle (shortest turn, wrapped), the lateral
   values, the four floats at 36 to 48 and the second angle are interpolated linearly, the rotation at
   +64 is moved along the line and renormalised, and the flags at 92, 100 and 104 are taken from q when
   p has none.
   HOW: as BlendBodyOverEdge: typed fields for the plain blends, pointer helpers for the angles and the
   course read; `x + -3.0f` (a subtraction of 3.0f gives the wrong constant).
   WAITS: no
   entry: p, q; exit: nothing */
extern "C" void BlendBodyNearEdge(CarPhys *p, CarPhys *q)
{
    Vec4 rot;
    Vec4 sum;
    Vec4 step;
    Vec4 diff;
    float t;
    if (p->lateral < (p->edgeLo + p->edgeHi) * 0.5f)
        t = p->edgeLo + -3.0f - p->lateral;
    else
        t = -3.0f - p->edgeHi + p->lateral;
    if (t < 0.0f)
        t = 0.0f;
    else if (1.0f < t)
        t = 1.0f;
    p->posY = (q->posY - p->posY) * t + p->posY;
    p->courseT = CourseBlend(&q->courseT, &p->courseT, t);
    p->lateral = (q->lateral - p->lateral) * t + p->lateral;
    AngleBlend(&p->roadHeading, &q->roadHeading, t);
    p->edgeHi = (q->edgeHi - p->edgeHi) * t + p->edgeHi;
    p->edgeLo = (q->edgeLo - p->edgeLo) * t + p->edgeLo;
    p->outerHi = (q->outerHi - p->outerHi) * t + p->outerHi;
    p->outerLo = (q->outerLo - p->outerLo) * t + p->outerLo;
    if (*(unsigned short *)&q->polyId != 0xffff)
        p->polyId = q->polyId;
    Vec3SubInl(&diff, (Vec4 *)&q->normal.x, (Vec4 *)&p->normal.x);
    step.x = t * diff.x;
    step.y = t * diff.y;
    step.z = t * diff.z;
    step.w = 1.0f;
    Vec3AddInl(&sum, &step, (Vec4 *)&p->normal.x);
    Vec3NormalizeInl(&rot, &sum);
    *(Vec4 *)&p->normal.x = rot;
    AngleBlend(&p->bank, &q->bank, t);
    if (p->surface < 0)
        p->surface = q->surface;
    if (q->segment >= 0)
        p->segment = q->segment;
}

/* @implements 0x0af064 us BlendWheelRows
   WHAT IT DOES: Blends the four wheel records of the car p toward those of q by the factor t: a negative surface index is taken from q, the wheel angle moves along the shortest turn (AngleDiffWrap) and is wrapped (AngleWrapTurn), the surface id is copied and the wheel height is interpolated linearly.
   HOW: a loop over the four wheels; the records are named fields of one struct so that sched2 sees no dependence of q's height load on the store to p's angle and issues p's height load first (more dependants), as retail.
   WAITS: no
   entry: p, q (cars), t (blend factor); exit: none, p's wheel records changed */
extern "C" void BlendWheelRows(CarPhys *p, CarPhys *q, float t)
{
    for (int i = 0; i < 4; i++) {
        if (p->wheelSurface[i] < 0)
            p->wheelSurface[i] = q->wheelSurface[i];
        float a = q->course[i];
        float b = AngleDiffWrap(&a, &p->course[i]) * t + p->course[i];
        float r = AngleWrapTurn(&b);
        float c = p->prevHeight[i];
        float e = (q->prevHeight[i] - c) * t + c;
        p->poly[i] = q->poly[i];
        p->course[i] = r;
        p->prevHeight[i] = e;
    }
}

/* @draft 0x0ab0fc us ProbeRoadHeight
   WHAT IT DOES: Sets the car's ground height from the course areas: the position along the area (offset by 32, clamped to 1..62) picks two neighbouring entries of each of the two areas' height rows, each pair is interpolated, added to its area's base height, and the two results are blended by the car's blend factor.
   Remaining difference (29 of 73 words): register choice only: retail keeps the first area's base height in $f11 and the second's in $f10 (here the reverse), and forms the row addresses in v0/v1 the other way round; the instruction sequence is otherwise retail's. 2026-11-16: y0/y1 are multi-block, so global-alloc's priority (refs/live length) decides f10: retail's y0 lives longer (h1 = y1+b issued before h0), here sched puts the a-chain and h0 first, so y0 dies first and wins f10; the order to fix is sched1's, not the allocator's. */
extern "C" void ProbeRoadHeight(CarPhys *p)
{
    float x = p->probeLateral + 32.0f;
    CourseAreas *ar = g_mapManager.Areas();
    RoadPoint *e0 = &ar->points[p->probePoint0];
    RoadPoint *e1 = &ar->points[p->probePoint1];
    float y0 = e0->y;
    float y1 = e1->y;
    if (x < 1.0f)
        x = 1.0f;
    else if (62.0f < x)
        x = 62.0f;
    int n = (int)x;
    short *t0 = &ar->profiles[e0->row * 64 + n];
    short *t1 = &ar->profiles[e1->row * 64 + n];
    float a0 = t0[0], a1 = t0[1];
    float b0 = t1[0], b1 = t1[1];
    float da = a1 - a0;
    float db = b1 - b0;
    float f = x - n;
    float b = b0 + db * f;
    float a = a0 + da * f;
    float h1 = y1 + b;
    float h0 = y0 + a;
    p->probeY = (h1 - h0) * p->probeFrac + h0;
}

/* @implements 0x0aa608 us FollowWheelSegments
   WHAT IT DOES: Stores the truncated height, then for each of the four wheels turns the wheel's offset by the car's heading, adds the car's position and stores it as the wheel's position and the probe point, takes the wheel's surface id (or -1 when the car has no index), runs the surface step FollowProbeSegment and keeps its results for the wheel; the last wheel's surface id becomes the car's index.
   HOW: a loop over the four wheels as LocateWheelPoints; the wheel records are named fields (course, lat, frac, seg), and the probeX/probeZ probe stores come before the px/pz stores in the source so that px/pz are the last users of x and z and sched1 issues them first (retail order).
   WAITS: no
   entry: p (car); exit: p wheel records written, p->segment = last wheel segment */
extern "C" void FollowWheelSegments(CarPhys *p)
{
    p->probeStart = (int)p->courseT;
    Vec4 v;
    Angle a;
    Angle *pa = &a;
    float *pz = &v.z;
    unsigned short s;
    for (int i = 0; i < 4; i++) {
        v.x = p->ox[i];
        v.y = 0.0f;
        v.z = p->oz[i];
        v.w = 1.0f;
        a.a = p->heading;
        WrapAngleSplitTurn(pa);
        RotatePair(a, *pz, v.x);
        float x = p->posX + v.x;
        float z = p->posZ + v.z;
        p->probeX = x;
        p->probeZ = z;
        p->px[i] = x;
        p->pz[i] = z;
        if (p->segment < 0)
            p->probeSegment = -1;
        else
            p->probeSegment = p->seg[i];
        FollowProbeSegment(p);
        float e = p->probeLateral;
        float f = p->probeCourse;
        float g = p->probeFrac;
        s = p->probeSegment;
        p->lat[i] = e;
        p->course[i] = f;
        p->frac[i] = g;
        p->seg[i] = s;
    }
    p->segment = s;
}

/* @draft 0x0aaf68 us FollowOneWheelSegment
   WHAT IT DOES: The one-wheel form of FollowWheelSegments for wheel i: stores the truncated height, places the wheel and its probe point, takes its surface id (or -1), runs FollowProbeSegment and keeps the results for that wheel.
   Remaining difference: 17/67 words differ, typed wheel fields now (was 18). Post-call tail: local-alloc gives the FP temps f2/f0/f1 for the heights e, f, g where retail has f1/f2/f0 (retail priority order g, e, f; here f, g, e): local-alloc priority is refs/(death-birth) over the sched1 order, and sched1 here issues the stores seg, course, frac, lat (the store whose load issued first goes first); retail's sched1 order must be frac, seg, lat, course. The setup block also differs (retail loads courseT first, heading through s1, stores the angle late). */
extern "C" void FollowOneWheelSegment(CarPhys *p, int i)
{
    Vec4 v;
    Angle a;
    a.a = p->heading;
    v.z = p->oz[i];
    v.y = 0.0f;
    v.x = p->ox[i];
    v.w = 1.0f;
    p->probeStart = (int)p->courseT;
    WrapAngleSplitTurn(&a);
    RotatePair(a, v.z, v.x);
    float x = p->posX + v.x;
    float z = p->posZ + v.z;
    p->probeX = x;
    p->probeZ = z;
    p->px[i] = x;
    p->pz[i] = z;
    if (p->segment < 0)
        p->probeSegment = -1;
    else
        p->probeSegment = p->seg[i];
    FollowProbeSegment(p);
    unsigned short h = p->probeSegment;
    float e = p->probeLateral;
    float f = p->probeCourse;
    float g = p->probeFrac;
    p->frac[i] = g;
    p->seg[i] = h;
    p->lat[i] = e;
    p->course[i] = f;
}

static inline float Abs(float x) { return x < 0.0f ? -x : x; }

/* @implements 0x0a8bf4 us CourseCrossingTenths
   WHAT IT DOES: Tests whether the car crossed the angle b between its previous and current heading: -1 when either heading is more than 6 away, when they are equal or when both lie on the same side; -2 when the crossing runs backwards; otherwise the crossing point as tenths of the step (0 for a step under 0.001). */
extern "C" int CourseCrossingTenths(CarPhys *p, const float *b)
{
    float t0 = p->prevCourse;
    float d0 = AngleDiffWrap(&t0, b);
    if (Abs(d0) > 6.0f)
        return -1;
    float t1 = p->courseT;
    float *pt = &t1;
    float d1 = AngleDiffWrap(pt, b);
    if (Abs(d1) > 6.0f)
        return -1;
    if (d0 == d1)
        return -1;
    if (d0 < 0.0f && d1 < 0.0f)
        return -1;
    if (0.0f < d0 && 0.0f < d1)
        return -1;
    float diff = d1 - d0;
    if (diff < 0.0f)
        return -2;
    if (diff < 0.001f)
        return 0;
    return (int)(-d0 / diff * 10.0f);
}

/* @implements 0x0a8d5c us CrossingStep
   WHAT IT DOES: The general form of CourseCrossingTenths for a ring of n steps: -n when the car did not cross the angle b (a heading more than 7 away, equal headings or both on one side), -n-1 when it crossed backwards, otherwise the crossing step k (c/2 for a tiny step, else the crossing point scaled by c) taken back by (k + e) mod n. */
extern "C" int CrossingStep(CarPhys *p, const float *b, int c, int n, int e)
{
    float t0 = p->prevCourse;
    float d0 = AngleDiffWrap(&t0, b);
    if (Abs(d0) > 7.0f)
        return -n;
    float t1 = p->courseT;
    float *pt = &t1;
    float d1 = AngleDiffWrap(pt, b);
    if (Abs(d1) > 7.0f)
        return -n;
    if (d0 == d1)
        return -n;
    if (d0 < 0.0f && d1 < 0.0f)
        return -n;
    if (0.0f < d0 && 0.0f < d1)
        return -n;
    float diff = d1 - d0;
    if (diff < 0.0f)
        return -n - 1;
    int k;
    if (diff < 0.001f)
        k = c / 2;
    else
        k = (int)(-d0 / diff * c);
    return k - (k + e) % n;
}

/* A position on the course line: x, height, z. */
struct CoursePos {
    float a, b, c;
};
/* The course position at s: the points either side of s (wrapping to the first), interpolated. */
static inline CoursePos CourseAt(RoadPoint *list, float s)
{
    int n = (int)s;
    float f = s - n;
    RoadPoint *a = &list[n];
    RoadPoint *b = a + 1;
    if (n + 1 >= g_intPeriod)
        b = list;
    CoursePos r;
    r.a = (b->x - a->x) * f + a->x;
    r.b = (b->y - a->y) * f + a->y;
    r.c = (b->z - a->z) * f + a->z;
    return r;
}

/* @draft 0x0a8fa8 us GetCarCourseDirection
   WHAT IT DOES: Writes into out the course direction at the car's course position: the course point d ahead (wrapped by AngleWrapTurn) minus the point at the position, with a last word of 1.0; returns out.
   Remaining difference: retail copies the wrapped position to a new register and converts the second point index back through an integer register (mtc1); register choices follow from that. Both CourseAt expansions are identical in cse (fix:SI into the SI index pseudo, float:SF of it); the direct cvt here is reload reusing the fix's FP output, so retail's mtc1 means that FP value was not available at the second cvt: retail holds u in f3 (mov.s f3,f0) and puts (float)n in f0, here u stays in f0. Look at why u's pseudo is not tied to the call's f0 in retail (a second use of u, or u reaching CourseAt through a different expression). */
extern "C" float *GetCarCourseDirection(float *out, CarPhys *c, const float *d)
{
    RoadPoint *list = g_mapManager.areas.points;
    float s = c->courseT;
    CoursePos v = CourseAt(list, s);
    float s2 = s + *d;
    float u = AngleWrapTurn(&s2);
    CoursePos w = CourseAt(list, u);
    out[1] = w.b - v.b;
    out[0] = w.a - v.a;
    out[3] = 1.0f;
    out[2] = w.c - v.c;
    return out;
}

/* @draft 0x0af140 us BlendOneWheel
   WHAT IT DOES: Blends wheel i of the cars p and q toward each other: the weight comes from where p's wheel height lies between its two limits (a quarter of the distance to the nearer one, clamped to 0..1); the surface index is shared (a negative one taken from the other car), and the angle (shortest turn, wrapped), the height and the second height are blended and written to both cars; q's surface id is copied to p.
   Remaining difference: 13/99 words differ, typed wheel fields now (was 24). Retail keeps i*4 in s0 from the prologue (p's element as i4+p) and q's as q+i4 in s1; here the sum operands are ordered the other way (global-alloc set_preference ties a sum's dest to its first operand). Needs q's element first taken as a pointer and p's first in an address context.
   2026-12-05: the course read now goes through CourseBlend (as in BlendBodyOverEdge/BlendBodyNearEdge), which
   gives q's element as q+i4 like retail. The expand dump shows why: an element address inside a
   MEM expands index first, (plus i4 base), while an address-of expands base first, (plus base
   i4), and CSE does not match the two orders. Retail's p course element is i4+p, so p's
   address must come from a MEM-context form that is not found yet; i4 then ties to it (s0). */
extern "C" void BlendOneWheel(CarPhys *p, CarPhys *q, int i)
{
    float a = p->limLo[i];
    float b = p->limHi[i];
    float h = p->lat[i];
    float t;
    if (h < (a + b) * 0.5f)
        t = a + -0.0f - h;
    else
        t = -0.0f - b + h;
    t *= 0.25f;
    if (t < 0.0f)
        t = 0.0f;
    else if (1.0f < t)
        t = 1.0f;
    if (p->wheelSurface[i] < 0)
        p->wheelSurface[i] = q->wheelSurface[i];
    else
        q->wheelSurface[i] = p->wheelSurface[i];
    float r = CourseBlend(&q->course[i], &p->course[i], t);
    float c = p->prevHeight[i];
    float d = p->height[i];
    float e = (q->prevHeight[i] - c) * t + c;
    float g = (q->height[i] - d) * t + d;
    p->course[i] = r;
    q->course[i] = r;
    p->prevHeight[i] = e;
    p->height[i] = g;
    q->prevHeight[i] = e;
    q->height[i] = g;
    p->poly[i] = q->poly[i];
}

/* @implements 0x0ab4ac us EdgeProfileHeight
   WHAT IT DOES: The force curve of one wheel state. The state *s (its sign gives the direction, its size one of 65 curves) and the slip *x pick a piecewise curve, most shaped by the load *y; a positive slip and a non-positive one use separate tables. A result of zero or less resets the state. */
extern "C" float EdgeProfileHeight(CarPhys *p, const float *x, const float *y, int *s)
{
    int neg;
    int n;
    if (*s < 0) {
        neg = 1;
        n = -*s;
    } else {
        neg = 0;
        n = *s;
    }
    float r = 0.0f;
    if (r < *x) {
        switch (n) {
        case 1:
            if (*x < 1.0f)
                r = 80.0f;
            else
                r = 0.0f;
            break;
        case 2:
            if (*x < 1.0f) {
                if (*y < 0.25f)
                    r = *x * ((0.25f - *y) * 120.0f + 10.0f) + 15.0f;
                else
                    r = *x * 40.0f * *y + 15.0f;
            } else if (neg) {
                if (*x < 1.55f) {
                    if (*y < 0.25f)
                        r = (1.55f - *x) / 0.55f * ((0.25f - *y) * 120.0f + 25.0f);
                    else
                        r = (1.55f - *x) / 0.55f * (*y * 40.0f + 15.0f);
                }
            } else if (*x < 1.1f) {
                if (*y < 0.25f)
                    r = (1.1f - *x) * ((0.25f - *y) * 1200.0f + 250.0f);
                else
                    r = (1.1f - *x) * (*y * 400.0f + 150.0f);
            }
            break;
        case 9:
            if (*x < 0.6f)
                r = *x * 50.0f + 10.0f;
            else if (neg) {
                if (*x < 1.2f)
                    r = (1.2f - *x) * 100.0f;
            } else if (*x < 0.8f)
                r = (0.8f - *x) * 250.0f + 10.0f;
            else if (*x < 0.9f)
                r = (0.9f - *x) * 100.0f;
            break;
        case 21:
            if (*x < 1.0f) {
                if (*y < 0.75f)
                    r = *x * 40.0f * (1.0f - *y) + 15.0f;
                else
                    r = *x * ((*y - 0.75f) * 120.0f + 10.0f) + 15.0f;
            } else if (neg) {
                if (*x < 1.55f) {
                    if (*y < 0.75f)
                        r = (1.55f - *x) / 0.55f * ((1.0f - *y) * 40.0f + 15.0f);
                    else
                        r = (1.55f - *x) / 0.55f * ((*y - 0.75f) * 120.0f + 25.0f);
                }
            } else if (*x < 1.1f) {
                if (*y < 0.75f)
                    r = (1.1f - *x) * 550.0f * (1.0f - *y);
                else
                    r = (1.1f - *x) * ((*y - 0.75f) * 1200.0f + 250.0f);
            }
            break;
        case 3: case 4: case 5: case 6: case 7: case 8: case 10: case 11: case 12: case 13:
        case 14: case 15: case 16: case 17: case 18: case 19: case 20: case 22: case 23: case 24: {
            float lim = EdgeProfileWidth(p, y, s);
            if (*x < lim)
                r = 10.0f;
            else if (*x < lim + 0.1f)
                r = (lim + 0.1f - *x) * 100.0f;
            break;
        }
        case 25:
            if (*x < 0.3f)
                r = *x * 166.66666f + 10.0f;
            else if (*x < 0.75f)
                r = 60.0f;
            else if (*x < 1.05f)
                r = (1.05f - *x) * 166.66666f + 10.0f;
            else if (*x < 1.15f)
                r = (1.15f - *x) * 100.0f;
            break;
        case 26:
            if (*x < 0.44f)
                r = *x * 136.36363f + 10.0f;
            else if (neg) {
                if (*x < 1.14f)
                    r = (1.14f - *x) * 100.0f;
            } else if (*x < 0.44f)
                r = (0.54f - *x) * 700.0f;
            break;
        case 44:
            if (*x < 0.390625f)
                r = *x * 60.0f / 0.390625f + 10.0f;
            else if (*x < 0.9765625f)
                r = (0.9765625f - *x) * 60.0f / 0.5859375f + 10.0f;
            else if (*x < 1.0765625f)
                r = (1.0765625f - *x) * 100.0f;
            break;
        case 45: case 46: case 47: case 48:
            if (*x < 0.9765625f)
                r = 10.0f;
            else if (*x < 1.0765625f)
                r = (1.0765625f - *x) * 100.0f;
            break;
        case 49:
            if (*x < 0.9765625f) {
                if (*y < 0.25f)
                    r = *x / 0.9765625f * (60.0f - *y * 45.0f * 4.0f) + 10.0f;
                else
                    r = *x / 0.9765625f * 60.0f * *y + 10.0f;
            } else if (*x < 1.0765625f) {
                if (*y < 0.25f)
                    r = (1.0765625f - *x) / 0.1f * (60.0f - *y * 45.0f * 4.0f) + 10.0f;
                else
                    r = (1.0765625f - *x) / 0.1f * (*y * 60.0f) + 10.0f;
            }
            break;
        case 50:
            r = *y * 100.0f;
            break;
        case 51:
            r = 100.0f;
            break;
        case 52:
            r = (1.0f - *y) * 100.0f;
            break;
        case 53:
            if (*x < 0.9765625f)
                r = *x * 50.0f;
            else if (*x < 1.0765625f)
                r = (1.0765625f - *x) / 0.1f * 50.0f;
            break;
        case 54:
            if (*x < 0.9765625f) {
                if (*y < 0.95f) {
                    if (*y * 0.9765625f / 0.95f < *x)
                        r = *y / 0.95f * 50.0f;
                    else
                        r = *x / 0.9765625f * 50.0f;
                } else {
                    float k = (*y - 0.95f) / 0.05f;
                    if (0.9765625f - k < *x)
                        r = k * 50.0f;
                    else
                        r = *x / 0.9765625f * 50.0f;
                }
            } else if (*x < 1.0765625f) {
                if (*y < 0.95f) {
                    float k = *y / 0.95f;
                    if (*x < 1.0765625f - k * 0.1f)
                        r = k * 50.0f;
                    else
                        r = (1.0765625f - *x) / 0.1f * 50.0f;
                } else {
                    float k = (*y - 0.95f) / 0.05f;
                    if (*x < k * 0.1f + 0.9765625f)
                        r = k * 50.0f;
                    else
                        r = (1.0765625f - *x) / 0.1f * 50.0f;
                }
            }
            break;
        case 55:
            r = *y * 160.0f;
            break;
        case 56:
            r = 160.0f;
            break;
        case 57:
            r = (1.0f - *y) * 160.0f;
            break;
        case 58:
            r = *y * 150.0f;
            break;
        case 59:
            r = 150.0f;
            break;
        case 60:
            r = (1.0f - *y) * 150.0f;
            break;
        case 61:
            if (*x < 0.78125f)
                r = *x * 40.0f + 10.0f;
            else if (*x < 0.9765625f)
                r = (0.9765625f - *x) * 40.0f / 0.1953125f + 10.0f;
            else if (*x < 1.0765625f)
                r = (1.0765625f - *x) * 10.0f / 0.1f;
            break;
        case 62:
            r = *y * 160.0f;
            break;
        case 63:
            r = 160.0f;
            break;
        case 64:
            r = (1.0f - *y) * 160.0f;
            break;
        }
    } else {
        switch (n) {
        case 1:
            if (-0.1f < *x)
                r = *x * 800.0f + 80.0f;
            else
                r = 0.0f;
            break;
        case 2: case 21:
            if (-0.1f < *x)
                r = *x * 150.0f + 15.0f;
            break;
        case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
        case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20: case 25: case 26:
            if (-0.1f < *x)
                r = *x * 100.0f + 10.0f;
            break;
        case 50:
            if (-0.9765625f < *x)
                r = *y * 100.0f * (*x + 0.9765625f);
            break;
        case 51:
            if (-0.9765625f < *x)
                r = (*x + 0.9765625f) * 100.0f;
            break;
        case 52:
            if (-0.9765625f < *x)
                r = (1.0f - *y) * 100.0f * (*x + 0.9765625f);
            break;
        case 55:
            if (-0.29296875f < *x)
                r = *y * 160.0f * (*x + 0.29296875f) / 0.29296875f;
            break;
        case 56:
            if (-0.29296875f < *x)
                r = (*x + 0.29296875f) * 160.0f / 0.29296875f;
            break;
        case 57:
            if (-0.29296875f < *x)
                r = (1.0f - *y) * 160.0f * (*x + 0.29296875f) / 0.29296875f;
            break;
        case 58:
            if (-0.78125f < *x)
                r = *y * 150.0f * (*x + 0.78125f) / 0.78125f;
            break;
        case 59:
            if (-0.78125f < *x)
                r = (*x + 0.78125f) * 150.0f / 0.78125f;
            break;
        case 60:
            if (-0.78125f < *x)
                r = (1.0f - *y) * 150.0f * (*x + 0.78125f) / 0.78125f;
            break;
        case 61:
            if (-0.1f < *x)
                r = *x * 100.0f + 10.0f;
            break;
        case 62:
            if (-0.29296875f < *x)
                r = *y * 160.0f * (*x + 0.29296875f) / 0.29296875f;
            break;
        case 63:
            if (-0.29296875f < *x)
                r = (*x + 0.29296875f) * 160.0f / 0.29296875f;
            break;
        case 64:
            if (-0.29296875f < *x)
                r = (1.0f - *y) * 160.0f * (*x + 0.29296875f) / 0.29296875f;
            break;
        }
    }
    if (r <= 0.0f)
        *s = 0;
    return r;
}

/* @draft 0x0a8a60 us PlaceOnCourseLine
   WHAT IT DOES: Places the car on the course line at its course position: interpolates the two course points either side of it (the next one wrapping to the first) for the ground position and height, sets the heading to the interpolated point heading (shortest turn, wrapped), and moves the position sideways by the car's lateral offset turned by that heading.
   Remaining difference: two words: sched1 moves the fraction (s -= n) up from the join block ahead of the point address add, so dbr fills the branch slot with the add; retail has the add first and the subtraction in the slot. A separate fraction variable or the subtraction before the if is worse (s -= n between a and the if: 23 words). Verbose sched1: the cvt and sub are interblock (useful) motions from the join block with priority 101/97, so the sub is picked at t=15 ahead of the sll/addu (priority 1/0) and sched2 then breaks the tie by luid; retail needs the address add ahead of the sub in sched1's output. */
extern "C" void PlaceOnCourseLine(CarPhys *p)
{
    float pos[4];
    float off[4];
    Angle d;
    Angle e;
    float *h = &p->roadHeading;
    RoadPoint *b = g_mapManager.areas.points;
    float s = p->courseT;
    int n = (int)s;
    RoadPoint *a = &b[n];
    if (n + 1 < g_intPeriod)
        b = a + 1;
    s -= n;
    pos[1] = a->x;
    pos[1] += (b->x - pos[1]) * s;
    pos[0] = a->z;
    pos[0] += (b->z - pos[0]) * s;
    p->roadHeading = a->angle * 9.58738019107841e-05f;
    d.a = b->angle * 9.58738019107841e-05f - p->roadHeading;
    p->roadHeading += WrapAngle(&d)->a * s;
    WrapAngleSplitTurn(h);
    e.a = p->roadHeading;
    off[1] = p->lateral * 1024.0f;
    off[0] = 0.0f;
    WrapAngleSplitTurn(&e);
    RotatePair(e, off[0], off[1]);
    pos[0] += off[0];
    pos[1] += off[1];
    p->posZ = pos[0];
    p->posX = pos[1];
    p->posY = a->y;
    p->posY += (b->y - p->posY) * s;
}

/* @draft 0x0aa3f8 us ProjectProbeOnRoad
   WHAT IT DOES: Projects the probe point (probeX, probeZ) onto the course segment between the points probePoint0 and probePoint1: takes the segment's direction, measures the probe's sideways distance from it (scaled by 1/1024 into probeLateral), corrects the along-segment distance for the two end points' headings, and stores the clamped fraction 0..1 in probeFrac and the wrapped course position (point probePoint0 plus the fraction) in probeCourse.
   Remaining difference: 39 of 132 words, size and saved registers as retail: ex and ez have
   each other's registers (f20 and f22), so the four differences and products after the first
   heading are scheduled in pairs the other way round. */
extern "C" void ProjectProbeOnRoad(CarPhys *p)
{
    Angle a;
    Angle ra;
    Angle rb;
    Angle da;
    Angle db;
    float w;
    RoadPoint *list = g_mapManager.areas.points;
    RoadPoint *e = &list[p->probePoint0];
    RoadPoint *f = &list[p->probePoint1];
    float ey = e->z;
    float ex = e->x;
    float dy = ey - f->z;
    float dx = ex - f->x;
    a.a = Atan2PolyUnchecked(dx, dy);
    WrapAngleSplitTurn(&a);
    float c = SinPolyHalfTurn(a.a);
    float sn = CosPolyHalfTurn(a.a);
    float pz = p->probeZ;
    float px = p->probeX;
    float u = (px - ex) * sn - (pz - ey) * c;
    float denX = dx * c;
    float denZ = dy * sn;
    float numZ = (ey - pz) * sn;
    float numX = (ex - px) * c;
    ra.a = e->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&ra);
    float den = denX + denZ;
    float num = numX + numZ;
    rb.a = f->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&rb);
    da.a = a.a - ra.a;
    WrapAngleSplitTurn(&da);
    float t = u * TanPoly(da.a);
    num += t;
    den += t;
    db.a = a.a - rb.a;
    WrapAngleSplitTurn(&db);
    den -= u * TanPoly(db.a);
    num /= den;
    if (num > 1.0f)
        num = 1.0f;
    else if (num < 0.0f)
        num = 0.0f;
    w = p->probePoint0 + num;
    float course = AngleWrapTurn(&w);
    p->probeFrac = num;
    p->probeCourse = course;
    p->probeLateral = u * 0.0009765625f;
}

/* @implements 0x0ac400 us EdgeProfileWidth
   WHAT IT DOES: The surface factor table: for the surface kind *k returns a fixed factor or a linear function of the value *v (cases 7 to 20 and 45 to 48); unknown kinds give 0. */
extern "C" float EdgeProfileWidth(CarPhys *p, const float *v, int *k)
{
    float r = 0.0f;
    switch (*k) {
    case 1: r = 0.2f; break;
    case 3: r = 2.6f; break;
    case 4: r = 3.0f; break;
    case 5: r = 0.55f; break;
    case 6: r = 1.2f; break;
    case 7: r = *v; break;
    case 8: r = 1.0f - *v; break;
    case 10: r = *v * 0.26666668f + 0.8f; break;
    case 11: r = *v * 0.26666668f + 1.0666667f; break;
    case 12: r = *v * 0.26666668f + 1.3333334f; break;
    case 9:
    case 13: r = 0.8f; break;
    case 14: r = 1.6f; break;
    case 15: r = 0.26666668f * *v; break;
    case 16: r = (*v + 1.0f) * 0.26666668f; break;
    case 17: r = (*v + 2.0f) * 0.26666668f; break;
    case 18: r = 0.26666668f * (3.0f - *v); break;
    case 19: r = 0.26666668f * (2.0f - *v); break;
    case 20: r = 0.26666668f * (1.0f - *v); break;
    case 2:
    case 21: r = 1.0f; break;
    case 22: r = 0.4f; break;
    case 23: r = 0.3f; break;
    case 24: r = 0.6f; break;
    case 25: r = 1.05f; break;
    case 26: r = 0.44f; break;
    case 45: r = *v * 0.9765625f * 0.5f; break;
    case 46: r = (*v + 1.0f) * 0.9765625f * 0.5f; break;
    case 47: r = (2.0f - *v) * 0.9765625f * 0.5f; break;
    case 48: r = (1.0f - *v) * 0.9765625f * 0.5f; break;
    case 44:
    case 49: r = 0.9765625f; break;
    case 53:
    case 54: r = 1.0765625f; break;
    default: break;
    case 61: r = 0.9765625f; break;
    }
    return r;
}

/* @implements 0x0a98d8 us FindRoadPoints
   WHAT IT DOES: Finds the course segment under the probe point (probeX, probeZ): a binary search over the 16 course points around the car's last point probeStart, each step testing which side of a point's heading line the probe lies on; the segment's two point indices go into probePoint0 and probePoint1. */
extern "C" void FindRoadPoints(CarPhys *p)
{
    RoadPoint *list = g_mapManager.areas.points;
    int n = p->probeStart;
    Vec2 v(p->probeX, p->probeZ);
    if (CourseSide(v, list, n) < 0.0f) {
        int kp4 = CourseWrap(n + 4);
        if (CourseSide(v, list, kp4) < 0.0f) {
            int kp6 = CourseWrap(n + 6);
            if (CourseSide(v, list, kp6) < 0.0f) {
                int kp7 = CourseWrap(n + 7);
                if (CourseSide(v, list, kp7) < 0.0f) {
                    p->probePoint0 = kp7;
                    p->probePoint1 = CourseWrap(n + 8);
                } else {
                    p->probePoint0 = CourseWrap(n + 6);
                    p->probePoint1 = kp7;
                }
            } else {
                int kp5 = CourseWrap(n + 5);
                if (CourseSide(v, list, kp5) < 0.0f) {
                    p->probePoint0 = kp5;
                    p->probePoint1 = CourseWrap(n + 6);
                } else {
                    p->probePoint0 = CourseWrap(n + 4);
                    p->probePoint1 = kp5;
                }
            }
        } else {
            int kp2 = CourseWrap(n + 2);
            if (CourseSide(v, list, kp2) < 0.0f) {
                int kp3 = CourseWrap(n + 3);
                if (CourseSide(v, list, kp3) < 0.0f) {
                    p->probePoint0 = kp3;
                    p->probePoint1 = CourseWrap(n + 4);
                } else {
                    p->probePoint0 = CourseWrap(n + 2);
                    p->probePoint1 = kp3;
                }
            } else {
                int kp1 = CourseWrap(n + 1);
                if (CourseSide(v, list, kp1) < 0.0f) {
                    p->probePoint0 = kp1;
                    p->probePoint1 = CourseWrap(n + 2);
                } else {
                    p->probePoint0 = CourseWrap(n);
                    p->probePoint1 = kp1;
                }
            }
        }
    } else {
        int km4 = CourseWrap(n - 4);
        if (CourseSide(v, list, km4) < 0.0f) {
            int km2 = CourseWrap(n - 2);
            if (CourseSide(v, list, km2) < 0.0f) {
                int km1 = CourseWrap(n - 1);
                if (CourseSide(v, list, km1) < 0.0f) {
                    p->probePoint0 = km1;
                    p->probePoint1 = CourseWrap(n);
                } else {
                    p->probePoint0 = CourseWrap(n - 2);
                    p->probePoint1 = km1;
                }
            } else {
                int km3 = CourseWrap(n - 3);
                if (CourseSide(v, list, km3) < 0.0f) {
                    p->probePoint0 = km3;
                    p->probePoint1 = CourseWrap(n - 2);
                } else {
                    p->probePoint0 = CourseWrap(n - 4);
                    p->probePoint1 = km3;
                }
            }
        } else {
            int km6 = CourseWrap(n - 6);
            if (CourseSide(v, list, km6) < 0.0f) {
                int km5 = CourseWrap(n - 5);
                if (CourseSide(v, list, km5) < 0.0f) {
                    p->probePoint0 = km5;
                    p->probePoint1 = CourseWrap(n - 4);
                } else {
                    p->probePoint0 = CourseWrap(n - 6);
                    p->probePoint1 = km5;
                }
            } else {
                int km7 = CourseWrap(n - 7);
                if (CourseSide(v, list, km7) < 0.0f) {
                    p->probePoint0 = km7;
                    p->probePoint1 = CourseWrap(n - 6);
                } else {
                    p->probePoint0 = CourseWrap(n - 8);
                    p->probePoint1 = km7;
                }
            }
        }
    }
}

/* @draft 0x0ad360 us FindWheelPolygon
   WHAT IT DOES: Finds the run-off polygon under wheel i. It tries first the polygons the four wheels already have, then the grid records those were found in, nearest wheel first, and only then searches the whole set; returns 0xffff for none.
   HOW: the query point goes into the car's probe; the switch orders the wheels by their distance from wheel i; a candidate equal to the one before it is not tried twice.
   WAITS: no
   entry: p (car), i (wheel 0..3); exit: the polygon id, p->probe = the wheel's position
   Remaining difference: 45 of 307 words: the scheduling of the entry (retail adds the wheel's
   index in v0 and loads z before x, here v1 and x first), and in the query calls retail sets a1
   before a2, here a2 is set first. */
extern "C" unsigned short FindWheelPolygon(CarPhys *p, int i)
{
    unsigned short id[4];
    Vec4 v;
    const Rec *rec[4];
    PolySet *set = g_mapManager.RunOff();
    v.Set(p->px[i], p->posY, p->pz[i], 1.0f);
    p->probe = v;
    rec[0] = rec[1] = rec[2] = rec[3] = set->recs;
    switch (i) {
    case 0:
        id[0] = p->poly[0];
        id[1] = p->poly[1];
        id[2] = p->poly[2];
        id[3] = p->poly[3];
        rec[0] += p->polyRec[0];
        rec[1] += p->polyRec[1];
        rec[2] += p->polyRec[2];
        rec[3] += p->polyRec[3];
        break;
    case 1:
        id[0] = p->poly[1];
        id[1] = p->poly[0];
        id[2] = p->poly[3];
        id[3] = p->poly[2];
        rec[0] += p->polyRec[1];
        rec[1] += p->polyRec[0];
        rec[2] += p->polyRec[3];
        rec[3] += p->polyRec[2];
        break;
    case 2:
        id[0] = p->poly[2];
        id[1] = p->poly[3];
        id[2] = p->poly[0];
        id[3] = p->poly[1];
        rec[0] += p->polyRec[2];
        rec[1] += p->polyRec[3];
        rec[2] += p->polyRec[0];
        rec[3] += p->polyRec[1];
        break;
    case 3:
        id[0] = p->poly[3];
        id[1] = p->poly[2];
        id[2] = p->poly[1];
        id[3] = p->poly[0];
        rec[0] += p->polyRec[3];
        rec[1] += p->polyRec[2];
        rec[2] += p->polyRec[1];
        rec[3] += p->polyRec[0];
        break;
    default:
        return 0xffff;
    }
    if (id[0] != 0xffff && TriangleHoldsPoint(set, &p->probe, &id[0]))
        return id[0];
    if (id[1] != 0xffff && id[1] != id[0] && TriangleHoldsPoint(set, &p->probe, &id[1]))
        return id[1];
    if (id[2] != 0xffff && id[2] != id[1] && TriangleHoldsPoint(set, &p->probe, &id[2]))
        return id[2];
    if (id[3] != 0xffff && id[3] != id[2] && TriangleHoldsPoint(set, &p->probe, &id[3]))
        return id[3];
    unsigned short found;
    if (p->checkHeight) {
        if (rec[0]) {
            found = FindNearestTriangleInRecord(set, &p->probe, &rec[0]);
            if (found != 0xffff)
                return found;
        }
        if (rec[1] && rec[1] != rec[0]) {
            found = FindNearestTriangleInRecord(set, &p->probe, &rec[1]);
            if (found != 0xffff)
                return found;
        }
        if (rec[2] && rec[2] != rec[1]) {
            found = FindNearestTriangleInRecord(set, &p->probe, &rec[2]);
            if (found != 0xffff)
                return found;
        }
        if (rec[3] && rec[3] != rec[2]) {
            found = FindNearestTriangleInRecord(set, &p->probe, &rec[3]);
            if (found != 0xffff)
                return found;
        }
    } else {
        if (rec[0]) {
            found = FindTriangleInRecord(set, &p->probe, &rec[0]);
            if (found != 0xffff)
                return found;
        }
        if (rec[1] && rec[1] != rec[0]) {
            found = FindTriangleInRecord(set, &p->probe, &rec[1]);
            if (found != 0xffff)
                return found;
        }
        if (rec[2] && rec[2] != rec[1]) {
            found = FindTriangleInRecord(set, &p->probe, &rec[2]);
            if (found != 0xffff)
                return found;
        }
        if (rec[3] && rec[3] != rec[2]) {
            found = FindTriangleInRecord(set, &p->probe, &rec[3]);
            if (found != 0xffff)
                return found;
        }
    }
    if (p->checkHeight)
        return PolySetFindNearestTriangle(set, &p->probe);
    return PolySetFindTriangle(set, &p->probe);
}

/* @draft 0x0ac630 us FitWheelsToRoad
   WHAT IT DOES: Puts the four wheels on the road surface: works out the road's edges at each wheel and the kind of the edge strip on its side, adds the strip's height, looks up the road polygon under the wheel (or the run-off polygon when there is none) for its surface and normal, and, when the car asks for smooth normals, replaces the normal and the height by those of four points 200 units around the wheel.
   HOW: a loop over the wheels; the edges are the two course points' values interpolated by the wheel's fraction; a smooth sample outside the road is blended over 1 unit from the road's height to the run-off polygon's; the normal is the cross product of the two diagonals.
   WAITS: no
   entry: p (car, wheels located and projected); exit: the wheel rows from prevHeight to wheelNormal written
   Remaining difference: 1856 bytes against 1872 and a frame of 256 against 272: retail has one
   more 16-byte local, which moves the saved registers; which value it holds is not found. */
extern "C" void FitWheelsToRoad(CarPhys *p)
{
    RoadPoint *list = g_mapManager.Areas()->points;
    for (int i = 0; i < 4; i++) {
        Vec4 oldNormal = p->wheelNormal[i];
        unsigned short oldPoly = p->poly[i];
        int oldState = p->state[i];
        int oldSurface = p->wheelSurface[i];
        p->prevHeight[i] = p->height[i];
        float s = p->course[i];
        int n = (int)s;
        float f = s - n;
        RoadPoint *a = &list[n];
        RoadPoint *b = &list[CourseWrap(n + 1)];
        float near = a->hi;
        p->limHi[i] = ((b->hi - near) * f + near) * 0.0009765625f;
        near = a->lo;
        p->limLo[i] = ((b->lo - near) * f + near) * -0.0009765625f;
        int below;
        int kind;
        if (p->lat[i] < (p->limHi[i] + p->limLo[i]) * 0.5f) {
            below = 1;
            kind = a->loKind;
        } else {
            below = 0;
            kind = a->hiKind;
        }
        p->wheelEdgeKind[i] = kind;
        p->wheelOuterLo[i] = p->limLo[i];
        p->wheelOuterHi[i] = p->limHi[i];
        if (below)
            p->wheelOuterLo[i] = p->limLo[i] - EdgeProfileWidth(p, &f, &p->wheelEdgeKind[i]);
        else
            p->wheelOuterHi[i] = p->limHi[i] + EdgeProfileWidth(p, &f, &p->wheelEdgeKind[i]);
        float x = below ? p->limLo[i] - p->lat[i] : p->lat[i] - p->limHi[i];
        p->height[i] += EdgeProfileHeight(p, &x, &f, &p->wheelEdgeKind[i]);
        p->probe.Set(p->px[i], p->posY, p->pz[i], 1.0f);
        if (p->checkHeight)
            p->probePoly = PolySetFindNearestTriangle(&g_mapManager.areas.road, &p->probe);
        else
            p->probePoly = PolySetFindTriangle(&g_mapManager.areas.road, &p->probe);
        if ((unsigned short)p->probePoly != 0xffff) {
            p->poly[i] = p->probePoly;
            p->state[i] = 0;
            p->wheelSurface[i] = LookupStepTable(&g_mapManager.areas.road, &p->probePoly);
            p->wheelNormal[i] = PolySetGetNormal(&g_mapManager.areas.road, &p->probe, &p->probePoly);
        } else {
            p->state[i] = 2;
            if (p->checkHeight)
                p->probePoly = PolySetFindNearestTriangle(&g_mapManager.areas.runOff, &p->probe);
            else
                p->probePoly = PolySetFindTriangle(&g_mapManager.areas.runOff, &p->probe);
            p->poly[i] = p->probePoly;
            p->wheelSurface[i] = LookupStepTable(&g_mapManager.areas.runOff, &p->probePoly);
            if (p->wheelSurface[i] != -1) {
                p->wheelNormal[i] = PolySetGetNormal(&g_mapManager.areas.runOff, &p->probe, &p->probePoly);
            } else {
                p->wheelNormal[i] = oldNormal;
                p->poly[i] = oldPoly;
                p->state[i] = oldState;
                p->wheelSurface[i] = oldSurface;
            }
        }
        if (p->smoothNormal) {
            Vec4 pts[4];
            Vec4 v;
            float sum = 0.0f;
            for (int k = 0; k < 4; k++) {
                unsigned short id;
                v = p->probe;
                if (k & 1)
                    v.x += 200.0f;
                else
                    v.x += -200.0f;
                if (k & 2)
                    v.z += 200.0f;
                else
                    v.z += -200.0f;
                pts[k] = v;
                if (p->checkHeight)
                    id = PolySetFindNearestTriangle(&g_mapManager.areas.road, &v);
                else
                    id = PolySetFindTriangle(&g_mapManager.areas.road, &v);
                if (id != 0xffff) {
                    p->probeX = v.x;
                    p->probeZ = v.z;
                    p->probeStart = (int)p->courseT;
                    FindRoadPoints(p);
                    ProjectProbeOnRoad(p);
                    float lat = p->probeLateral;
                    ProbeRoadHeight(p);
                    pts[k].y = p->probeY;
                    if (lat < p->limLo[i] + -3.0f || p->limHi[i] + 3.0f < lat) {
                        float h;
                        float t;
                        if (p->checkHeight)
                            PolySetFindHeight(&g_mapManager.areas.runOff, &v, &h);
                        else
                            PolySetFindTriangleWithHeight(&g_mapManager.areas.runOff, &v, &h);
                        if (lat < (p->limLo[i] + p->limHi[i]) * 0.5f)
                            t = p->limLo[i] + -3.0f - lat;
                        else
                            t = -3.0f - p->limHi[i] + lat;
                        if (t < 0.0f)
                            t = 0.0f;
                        else if (1.0f < t)
                            t = 1.0f;
                        pts[k].y = (h - pts[k].y) * t + pts[k].y;
                    }
                } else {
                    if (p->checkHeight)
                        PolySetFindHeight(&g_mapManager.areas.runOff, &v, &pts[k].y);
                    else
                        PolySetFindTriangleWithHeight(&g_mapManager.areas.runOff, &v, &pts[k].y);
                }
                sum += pts[k].y;
            }
            Vec4 d1;
            Vec4 d2;
            Vec4 unit;
            Vec4 cross;
            d1.x = pts[1].x - pts[2].x;
            d1.y = pts[1].y - pts[2].y;
            d1.z = pts[1].z - pts[2].z;
            d1.w = 1.0f;
            d2.x = pts[0].x - pts[3].x;
            d2.y = pts[0].y - pts[3].y;
            d2.z = pts[0].z - pts[3].z;
            d2.w = 1.0f;
            Vec3CrossInl(&cross, &d1, &d2);
            Vec3NormalizeInl(&unit, &cross);
            p->wheelNormal[i] = unit;
            p->height[i] = sum * 0.25f;
        }
        if (p->wheelEdgeKind[i] != 0)
            p->wheelSurface[i] = 0;
    }
}

/* @draft 0x0acd80 us FitWheelsToPolygons
   WHAT IT DOES: The run-off form of FitWheelsToRoad: works out the road's edges and the edge strip's kind for each wheel, then takes the surface and the normal of the run-off polygon under it, keeping the old ones when there is none.
   HOW: a loop over the four wheels, each as FitOneWheelToPolygons; the edge strip's height is asked for only because that call clears the kind of a strip the wheel is not on.
   WAITS: no
   entry: p (car, wheels located and projected); exit: the wheel rows from prevHeight to wheelNormal written but height
   Remaining difference: 60 of 193 words: s7 holds the wheel's surface in retail and the first
   halfword at s5 here, and retail loads the points' hi edge values before the lo ones, here lo
   comes first. */
extern "C" void FitWheelsToPolygons(CarPhys *p)
{
    RoadPoint *list = g_mapManager.Areas()->points;
    for (int i = 0; i < 4; i++) {
        Vec4 oldNormal = p->wheelNormal[i];
        unsigned short oldPoly = p->poly[i];
        int oldState = p->state[i];
        int oldSurface = p->wheelSurface[i];
        p->prevHeight[i] = p->height[i];
        float s = p->course[i];
        int n = (int)s;
        float f = s - n;
        RoadPoint *a = &list[n];
        RoadPoint *b = &list[CourseWrap(n + 1)];
        float near = a->hi;
        p->limHi[i] = ((b->hi - near) * f + near) * 0.0009765625f;
        near = a->lo;
        p->limLo[i] = ((b->lo - near) * f + near) * -0.0009765625f;
        int below;
        int kind;
        if (p->lat[i] < (p->limHi[i] + p->limLo[i]) * 0.5f) {
            below = 1;
            kind = a->loKind;
        } else {
            below = 0;
            kind = a->hiKind;
        }
        p->wheelEdgeKind[i] = kind;
        p->wheelOuterLo[i] = p->limLo[i];
        p->wheelOuterHi[i] = p->limHi[i];
        if (below)
            p->wheelOuterLo[i] = p->limLo[i] - EdgeProfileWidth(p, &f, &p->wheelEdgeKind[i]);
        else
            p->wheelOuterHi[i] = p->limHi[i] + EdgeProfileWidth(p, &f, &p->wheelEdgeKind[i]);
        float x = below ? p->limLo[i] - p->lat[i] : p->lat[i] - p->limHi[i];
        EdgeProfileHeight(p, &x, &f, &p->wheelEdgeKind[i]);
        unsigned short id = FindWheelPolygon(p, i);
        p->probePoly = id;
        if (id != 0xffff) {
            p->wheelSurface[i] = LookupStepTable(&g_mapManager.areas.runOff, &p->probePoly);
            p->wheelNormal[i] = PolySetGetNormal(&g_mapManager.areas.runOff, &p->probe, &p->probePoly);
        } else {
            p->wheelNormal[i] = oldNormal;
            p->poly[i] = oldPoly;
            p->state[i] = oldState;
            p->wheelSurface[i] = oldSurface;
        }
        if (p->wheelEdgeKind[i] != 0)
            p->wheelSurface[i] = 0;
    }
}

/* @draft 0x0ad084 us FitOneWheelToPolygons
   WHAT IT DOES: The one-wheel form of FitWheelsToPolygons for wheel i: the road's edges at the wheel, the edge strip's kind and width, then the surface and the normal of the run-off polygon under the wheel, or the old ones when there is none.
   HOW: straight line code; the strip's height is not asked for here.
   WAITS: no
   entry: p (car), i (wheel 0..3); exit: wheel i's rows from prevHeight to wheelNormal written but height
   Remaining difference: 724 bytes against 732: retail forms the course point's row address in
   a1 at the entry and keeps the wheel's element in s1, where it is made again here and kept in
   s0. */
extern "C" void FitOneWheelToPolygons(CarPhys *p, int i)
{
    Vec4 oldNormal = p->wheelNormal[i];
    unsigned short oldPoly = p->poly[i];
    int oldState = p->state[i];
    int oldSurface = p->wheelSurface[i];
    PolySet *set = g_mapManager.RunOff();
    RoadPoint *list = g_mapManager.Areas()->points;
    p->prevHeight[i] = p->height[i];
    float s = p->course[i];
    int n = (int)s;
    float f = s - n;
    RoadPoint *a = &list[n];
    RoadPoint *b = &list[CourseWrap(n + 1)];
    float near = a->hi;
    p->limHi[i] = ((b->hi - near) * f + near) * 0.0009765625f;
    near = a->lo;
    p->limLo[i] = ((b->lo - near) * f + near) * -0.0009765625f;
    int below;
    int kind;
    if (p->lat[i] < (p->limHi[i] + p->limLo[i]) * 0.5f) {
        below = 1;
        kind = a->loKind;
    } else {
        below = 0;
        kind = a->hiKind;
    }
    p->wheelEdgeKind[i] = kind;
    p->wheelOuterLo[i] = p->limLo[i];
    p->wheelOuterHi[i] = p->limHi[i];
    if (below)
        p->wheelOuterLo[i] = p->limLo[i] - EdgeProfileWidth(p, &f, &p->wheelEdgeKind[i]);
    else
        p->wheelOuterHi[i] = p->limHi[i] + EdgeProfileWidth(p, &f, &p->wheelEdgeKind[i]);
    unsigned short id = FindWheelPolygon(p, i);
    p->probePoly = id;
    if (id != 0xffff) {
        p->wheelSurface[i] = LookupStepTable(set, &p->probePoly);
        p->wheelNormal[i] = PolySetGetNormal(set, &p->probe, &p->probePoly);
    } else {
        p->wheelNormal[i] = oldNormal;
        p->poly[i] = oldPoly;
        p->state[i] = oldState;
        p->wheelSurface[i] = oldSurface;
    }
    if (p->wheelEdgeKind[i] != 0)
        p->wheelSurface[i] = 0;
}

/* @draft 0x0ad82c us FitBodyToRoad
   WHAT IT DOES: Puts the body on the plane of its four wheels on the road: the course position, the lateral position and the height are the axle averages blended by the axle distances; the road's edges, the edge strip and the course event section are taken at that position; the road's heading there is interpolated; the ground normal is the mean of the normals of two wheel triangles, and the bank is its slope across the road's heading.
   HOW: the averages go through CourseBlend so that they pass the lap line; the normal is turned by the road's heading before its slope is taken.
   WAITS: no
   entry: p (car, wheels fitted); exit: p body fields from courseT to surface written
   Remaining difference: 56 of 356 words: f20 and f21 (the axle weight and 1.0) are handed out
   as in retail but the interpolations of the edges are paired differently: retail finishes the
   hi edge before it subtracts for the lo edge, here both run together. */
extern "C" void FitBodyToRoad(CarPhys *p)
{
    Vec3 d1;
    Vec3 d2;
    Vec4 n1;
    Vec4 n2;
    float t = p->rearDist / (p->frontDist + p->rearDist);
    float front = CourseMean(&p->course[0], &p->course[1]);
    float rear = CourseMean(&p->course[2], &p->course[3]);
    float mean = AngleDiffWrapReverse(&front, &rear) * t + rear;
    float s = AngleWrapTurn(&mean);
    int n = (int)s;
    p->courseT = s;
    float latFront = (p->lat[0] + p->lat[1]) * 0.5f;
    float latRear = (p->lat[2] + p->lat[3]) * 0.5f;
    p->lateral = (latFront - latRear) * t + latRear;
    float yFront = (p->height[0] + p->height[1]) * 0.5f;
    float yRear = (p->height[2] + p->height[3]) * 0.5f;
    p->posY = (yFront - yRear) * t + yRear;
    float f = s - n;
    RoadPoint *list = g_mapManager.Areas()->points;
    RoadPoint *a = &list[n];
    RoadPoint *b = &list[CourseWrap(n + 1)];
    float near = a->hi;
    p->edgeHi = ((b->hi - near) * f + near) * 0.0009765625f;
    near = a->lo;
    p->edgeLo = ((b->lo - near) * f + near) * -0.0009765625f;
    int below;
    int kind;
    if (p->lateral < (p->edgeHi + p->edgeLo) * 0.5f) {
        below = 1;
        kind = a->loKind;
    } else {
        below = 0;
        kind = a->hiKind;
    }
    p->edgeKind = kind;
    p->section = g_mapManager.Events()->FindSection(n);
    Angle h0;
    Angle h1;
    Angle turn;
    Angle part;
    Angle road;
    h0.a = a->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&h0);
    h1.a = b->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&h1);
    turn.a = h1.a - h0.a;
    WrapAngleSplitTurn(&turn);
    part.a = turn.a * f;
    WrapAngleSplitTurn(&part);
    road.a = part.a + h0.a;
    WrapAngleSplitTurn(&road);
    p->roadHeading = road.a;
    d1.x = p->px[0] - p->px[3];
    d1.y = p->height[0] - p->height[3];
    d1.z = p->pz[0] - p->pz[3];
    d1.w = 1.0f;
    d2.x = p->px[1] - p->px[3];
    d2.y = p->height[1] - p->height[3];
    d2.z = p->pz[1] - p->pz[3];
    d2.w = 1.0f;
    {
        Vec3 cross;
        CrossProduct(d1, d2, &cross);
        n1 = cross;
    }
    d1.x = p->px[0] - p->px[2];
    d1.y = p->height[0] - p->height[2];
    d1.z = p->pz[0] - p->pz[2];
    d1.w = 1.0f;
    d2.x = p->px[1] - p->px[2];
    d2.y = p->height[1] - p->height[2];
    d2.z = p->pz[1] - p->pz[2];
    d2.w = 1.0f;
    {
        Vec3 cross;
        CrossProduct(d1, d2, &cross);
        n2 = cross;
    }
    p->normal = Scaled(Sum(n1, n2), 0.5f);
    n1 = p->normal;
    p->normal = Vec3NormalizeOf(n1);
    Angle h;
    h.a = p->roadHeading;
    WrapAngleSplitTurn(&h);
    RotatePair(h, n1.z, n1.x);
    p->bank = Atan2Poly(n1.y, n1.x);
    float lo = p->edgeLo;
    float hi = p->edgeHi;
    p->outerLo = lo;
    p->outerHi = hi;
    if (below)
        p->outerLo = lo - EdgeProfileWidth(p, &f, &p->edgeKind);
    else
        p->outerHi = hi + EdgeProfileWidth(p, &f, &p->edgeKind);
    float x = below ? lo - p->lateral : p->lateral - hi;
    EdgeProfileHeight(p, &x, &f, &p->edgeKind);
    if (p->edgeKind != 0)
        p->surface = 0;
}

/* @draft 0x0addbc us FitBodyToPolygons
   WHAT IT DOES: The run-off form of FitBodyToRoad: the course and lateral positions are the axle averages of the wheels', the height and the surface come from the run-off polygon under the body, the road's edges, edge strip, section and heading are taken at the course position, the bank is zero and the ground normal is that of the wheels' two diagonals.
   HOW: a surface of -1 (no polygon) keeps the old surface; the height is taken when the car has a surface at all.
   WAITS: no
   entry: p (car, wheels fitted); exit: p body fields from courseT to surface written
   Remaining difference: 48 of 292 words: f20 and f21 (the axle weight and 0.5) are swapped, and
   the edge interpolations are paired as in FitBodyToRoad. */
extern "C" void FitBodyToPolygons(CarPhys *p)
{
    Vec4 pt;
    PolySet *set = g_mapManager.RunOff();
    CourseAreas *areas = g_mapManager.Areas();
    float t = p->rearDist / (p->frontDist + p->rearDist);
    float front = CourseMean(&p->course[0], &p->course[1]);
    float rear = CourseMean(&p->course[2], &p->course[3]);
    float mean = AngleDiffWrapReverse(&front, &rear) * t + rear;
    p->courseT = AngleWrapTurn(&mean);
    float latFront = (p->lat[0] + p->lat[1]) * 0.5f;
    float latRear = (p->lat[2] + p->lat[3]) * 0.5f;
    p->lateral = (latFront - latRear) * t + latRear;
    pt.x = p->posX;
    pt.y = p->posY;
    pt.z = p->posZ;
    pt.w = 1.0f;
    float y;
    if (p->checkHeight)
        p->polyId = PolySetFindHeight(set, &pt, &y);
    else
        p->polyId = PolySetFindTriangleWithHeight(set, &pt, &y);
    int oldSurface = p->surface;
    p->surface = LookupStepTable(set, &p->polyId);
    if (p->surface < 0)
        p->surface = oldSurface;
    if (p->surface >= 0)
        p->posY = y;
    float s = p->courseT;
    int n = (int)s;
    float f = s - n;
    RoadPoint *list = areas->points;
    RoadPoint *a = &list[n];
    RoadPoint *b = &list[CourseWrap(n + 1)];
    float near = a->hi;
    p->edgeHi = ((b->hi - near) * f + near) * 0.0009765625f;
    near = a->lo;
    p->edgeLo = ((b->lo - near) * f + near) * -0.0009765625f;
    int below;
    int kind;
    if (p->lateral < (p->edgeHi + p->edgeLo) * 0.5f) {
        below = 1;
        kind = a->loKind;
    } else {
        below = 0;
        kind = a->hiKind;
    }
    p->edgeKind = kind;
    p->section = g_mapManager.Events()->FindSection(n);
    Angle h0;
    Angle h1;
    Angle turn;
    Angle part;
    Angle road;
    h0.a = a->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&h0);
    h1.a = b->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&h1);
    turn.a = h1.a - h0.a;
    WrapAngleSplitTurn(&turn);
    part.a = turn.a * f;
    WrapAngleSplitTurn(&part);
    road.a = part.a + h0.a;
    WrapAngleSplitTurn(&road);
    p->roadHeading = road.a;
    p->bank = 0.0f;
    float lo = p->edgeLo;
    float hi = p->edgeHi;
    p->outerLo = lo;
    p->outerHi = hi;
    if (below)
        p->outerLo = lo - EdgeProfileWidth(p, &f, &p->edgeKind);
    else
        p->outerHi = hi + EdgeProfileWidth(p, &f, &p->edgeKind);
    float x = below ? lo - p->lateral : p->lateral - hi;
    EdgeProfileHeight(p, &x, &f, &p->edgeKind);
    if (p->edgeKind != 0)
        p->surface = 0;
    Vec4 d1;
    Vec4 d2;
    d1.x = p->px[0] - p->px[3];
    d1.y = p->height[0] - p->height[3];
    d1.z = p->pz[0] - p->pz[3];
    d1.w = 1.0f;
    d2.x = p->px[1] - p->px[2];
    d2.y = p->height[1] - p->height[2];
    d2.z = p->pz[1] - p->pz[2];
    d2.w = 1.0f;
    p->normal = Vec3NormalizeOf(Vec3CrossOf(d1, d2));
}

/* @draft 0x0ae24c us FitBodyAtPoint
   WHAT IT DOES: Puts the body on the ground at its own position, without the wheels: takes the road's edges, the edge strip, the section and the road's heading at the course position, adds the strip's height, takes the normal of the polygon the body already has (straight up when it has none), then looks up the polygon and the surface under the body again.
   HOW: the second query point is the body's height turned by its heading and moved to its position; the road's set or the run-off's by the car's mode.
   WAITS: no
   entry: p (car, courseT and polyId set); exit: p body fields from edgeHi to surface written
   Remaining difference: the edge interpolations are paired as in FitBodyToRoad, which moves
   most words of the first half; the entry forms the map manager's address in a1 where retail
   uses v0. Size as retail. */
extern "C" void FitBodyAtPoint(CarPhys *p)
{
    Vec4 pt;
    RoadPoint *list = g_mapManager.Areas()->points;
    CourseAreas *areas = g_mapManager.Areas();
    float s = p->courseT;
    int n = (int)s;
    float f = s - n;
    RoadPoint *a = &list[n];
    RoadPoint *b = &list[CourseWrap(n + 1)];
    float near = a->hi;
    p->edgeHi = ((b->hi - near) * f + near) * 0.0009765625f;
    near = a->lo;
    p->edgeLo = ((b->lo - near) * f + near) * -0.0009765625f;
    int below;
    int kind;
    if (p->lateral < (p->edgeHi + p->edgeLo) * 0.5f) {
        below = 1;
        kind = a->loKind;
    } else {
        below = 0;
        kind = a->hiKind;
    }
    p->edgeKind = kind;
    p->section = g_mapManager.Events()->FindSection(n);
    Angle h0;
    Angle h1;
    Angle turn;
    Angle part;
    Angle road;
    h0.a = a->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&h0);
    h1.a = b->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&h1);
    turn.a = h1.a - h0.a;
    WrapAngleSplitTurn(&turn);
    part.a = turn.a * f;
    WrapAngleSplitTurn(&part);
    road.a = part.a + h0.a;
    WrapAngleSplitTurn(&road);
    p->roadHeading = road.a;
    float lo = p->edgeLo;
    float hi = p->edgeHi;
    p->outerLo = lo;
    p->outerHi = hi;
    if (below)
        p->outerLo = lo - EdgeProfileWidth(p, &f, &p->edgeKind);
    else
        p->outerHi = hi + EdgeProfileWidth(p, &f, &p->edgeKind);
    float x = below ? lo - p->lateral : p->lateral - hi;
    p->posY += EdgeProfileHeight(p, &x, &f, &p->edgeKind);
    PolySet *roadSet = &areas->road;
    PolySet *runOffSet = &areas->runOff;
    pt.x = p->posX;
    pt.y = p->posY;
    pt.z = p->posZ;
    pt.w = 1.0f;
    if ((unsigned short)p->polyId != 0xffff) {
        if (p->mode == 0)
            p->normal = PolySetGetNormal(roadSet, &pt, &p->polyId);
        else
            p->normal = PolySetGetNormal(runOffSet, &pt, &p->polyId);
    } else {
        p->normal.Set(0.0f, 1.0f, 0.0f, 1.0f);
    }
    Vec4 v;
    Vec4 local;
    local.x = 0.0f;
    local.y = p->posY;
    local.z = 0.0f;
    local.w = 1.0f;
    v = local;
    Angle h;
    h.a = p->heading;
    WrapAngleSplitTurn(&h);
    RotatePair(h, v.z, v.x);
    v.x += p->posX;
    v.z += p->posZ;
    int oldSurface = p->surface;
    int surface;
    if (p->mode == 0) {
        if (p->checkHeight)
            p->polyId = PolySetFindNearestTriangle(roadSet, &v);
        else
            p->polyId = PolySetFindTriangle(roadSet, &v);
        surface = LookupStepTable(roadSet, &p->polyId);
    } else {
        if (p->checkHeight)
            p->polyId = PolySetFindNearestTriangle(runOffSet, &v);
        else
            p->polyId = PolySetFindTriangle(runOffSet, &v);
        surface = LookupStepTable(runOffSet, &p->polyId);
    }
    p->surface = surface;
    if (surface < 0)
        p->surface = oldSurface;
}

/* @draft 0x0ae674 us FitBodyByProbes
   WHAT IT DOES: Puts the body on the road at its own position: takes the road's edges, the edge strip, the section and the road's heading at the course position, adds the strip's height, and gets the ground normal from the road's height at two points 400 units away.
   HOW: the two probes lie at (+400, -400) and (-400, -400) in x and z; the normal is the cross product of the two vectors from the body to them.
   WAITS: no
   entry: p (car, courseT set); exit: p body fields from edgeHi to normal written, the probe moved
   Remaining difference: the edge interpolations are paired as in FitBodyToRoad, which moves
   most words after them. Size as retail. */
extern "C" void FitBodyByProbes(CarPhys *p)
{
    RoadPoint *list = g_mapManager.Areas()->points;
    float s = p->courseT;
    int n = (int)s;
    float f = s - n;
    RoadPoint *a = &list[n];
    RoadPoint *b = &list[CourseWrap(n + 1)];
    float near = a->hi;
    p->edgeHi = ((b->hi - near) * f + near) * 0.0009765625f;
    near = a->lo;
    p->edgeLo = ((b->lo - near) * f + near) * -0.0009765625f;
    int below;
    int kind;
    if (p->lateral < (p->edgeHi + p->edgeLo) * 0.5f) {
        below = 1;
        kind = a->loKind;
    } else {
        below = 0;
        kind = a->hiKind;
    }
    p->edgeKind = kind;
    p->section = g_mapManager.Events()->FindSection(n);
    Angle h0;
    Angle h1;
    Angle turn;
    Angle part;
    Angle road;
    h0.a = a->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&h0);
    h1.a = b->angle * 9.58738019107841e-05f;
    WrapAngleSplitTurn(&h1);
    turn.a = h1.a - h0.a;
    WrapAngleSplitTurn(&turn);
    part.a = turn.a * f;
    WrapAngleSplitTurn(&part);
    road.a = part.a + h0.a;
    WrapAngleSplitTurn(&road);
    p->roadHeading = road.a;
    float lo = p->edgeLo;
    float hi = p->edgeHi;
    p->outerLo = lo;
    p->outerHi = hi;
    if (below)
        p->outerLo = lo - EdgeProfileWidth(p, &f, &p->edgeKind);
    else
        p->outerHi = hi + EdgeProfileWidth(p, &f, &p->edgeKind);
    float x = below ? lo - p->lateral : p->lateral - hi;
    p->posY += EdgeProfileHeight(p, &x, &f, &p->edgeKind);
    Vec4 d1;
    Vec4 d2;
    Vec4 unit;
    Vec4 cross;
    p->probeX = p->posX + 400.0f;
    p->probeZ = p->posZ - 400.0f;
    FindRoadPoints(p);
    ProjectProbeOnRoad(p);
    ProbeRoadHeight(p);
    d1.x = p->probeX - p->posX;
    d1.y = p->probeY - p->posY;
    d1.z = p->probeZ - p->posZ;
    d1.w = 1.0f;
    p->probeX = p->posX - 400.0f;
    FindRoadPoints(p);
    ProjectProbeOnRoad(p);
    ProbeRoadHeight(p);
    d2.x = p->probeX - p->posX;
    d2.y = p->probeY - p->posY;
    d2.z = p->probeZ - p->posZ;
    d2.w = 1.0f;
    Vec3CrossInl(&cross, &d1, &d2);
    Vec3NormalizeInl(&unit, &cross);
    p->normal = unit;
}

/* @draft 0x0a8258 us CarPhysPlaceNearCourse
   WHAT IT DOES: Puts a car that knows its last road position back on the ground: projects its position onto the course from there, locates and projects the four wheels, finds the polygon and the height under the body and under each wheel (on the road's set, else on the run-off's), fits the wheels and the body to them, and measures the step from the last frame.
   HOW: the set found for the body is the one the wheels try first; a wheel outside it takes the run-off's.
   WAITS: no
   entry: p (car, position, heading and roadCourse set); exit: p body and wheel fields written
   Remaining difference: 115 of 185 words, size as retail: s7 and s8 are swapped, the wheel
   loop's counter and the address of the query point are in s6 and s7 where retail has s5 and
   s6, and the copies of the old course values at the entry are loaded in another order. */
extern "C" void CarPhysPlaceNearCourse(CarPhys *p)
{
    Vec4 pt;
    PolySet *set = g_mapManager.Road();
    CourseAreas *areas = g_mapManager.Areas();
    float y;
    SaveCourseAndHeight(p);
    p->probeStart = (int)p->roadCourse;
    p->courseStep = p->courseT;
    p->probeX = p->posX;
    p->lateralStep = p->lateral;
    p->probeZ = p->posZ;
    FindRoadPoints(p);
    ProjectProbeOnRoad(p);
    p->lateral = p->probeLateral;
    p->courseT = p->probeCourse;
    LocateWheelPoints(p);
    ProjectWheelsOnRoad(p);
    pt.x = p->posX;
    pt.y = p->posY;
    pt.z = p->posZ;
    pt.w = 1.0f;
    if (p->checkHeight)
        p->polyId = PolySetFindHeight(set, &pt, &y);
    else
        p->polyId = PolySetFindTriangleWithHeight(set, &pt, &y);
    if ((unsigned short)p->polyId != 0xffff) {
        p->mode = 0;
        p->posY = y;
    } else {
        p->mode = 2;
        ProbePolyHeight(p);
        p->posY = p->probeY;
        set = &areas->runOff;
        p->polyId = p->probePoly;
    }
    for (int i = 0; i < 4; i++) {
        Vec4 v;
        v.x = p->px[i];
        v.y = p->height[i];
        v.z = p->pz[i];
        v.w = 1.0f;
        if (p->checkHeight)
            p->probePoly = PolySetFindHeight(set, &v, &p->height[i]);
        else
            p->probePoly = PolySetFindTriangleWithHeight(set, &v, &p->height[i]);
        if ((unsigned short)p->probePoly != 0xffff) {
            v.y = p->height[i];
            p->wheelNormal[i] = PolySetGetNormal(set, &v, &p->probePoly);
        } else {
            if (p->checkHeight)
                p->probePoly = PolySetFindHeight(&areas->runOff, &v, &p->height[i]);
            else
                p->probePoly = PolySetFindTriangleWithHeight(&areas->runOff, &v, &p->height[i]);
            v.y = p->height[i];
            p->wheelNormal[i] = PolySetGetNormal(&areas->runOff, &v, &p->probePoly);
        }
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

/* A scratch copy of the physics state, built and torn down by the object's own routines. */
struct CarPhysWork : CarPhys {
    CarPhysWork() { CarPhysConstruct(this); }
    ~CarPhysWork() { CarPhysDestruct(this); }
};

/* The file's global scratch physics record, built at startup and torn down at exit. */
CarPhysWork g_scratchCarPhys;

/* @implements 0x0af2cc us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, builds the global physics record g_scratchCarPhys (CarPhysConstruct); at shutdown, tears it down (CarPhysDestruct). */
/* @implements 0x0af340 us _GLOBAL__I
   WHAT IT DOES: Runs the start up half of the above (previously drafted by hand in AngleWrap.c). */
/* @implements 0x0af360 us _GLOBAL__D
   WHAT IT DOES: Runs the exit half of the above. */


/* @draft 0x0a74cc us CarPhysicsStep
   WHAT IT DOES: The per frame physics step of one car: stores the previous height, looks the car up on the track, probes the four wheels, then either keeps the stored state (car inside its window) or reruns the wheel steps on a scratch copy and blends it back, for the whole car or wheel by wheel.
   Remaining difference: loop.c hoists the -1 of the wheel loop's else arm into a sixth saved register (retail loads it in the branch slot), and retail holds the probe point's address in s2 from the prologue; the rest follows from those. */
extern "C" void CarPhysicsStep(CarPhys *p)
{
    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    SaveCourseAndHeight(p);
    WrapAngleSplitTurn(&p->heading);
    CarPhysWork w;
    char *b = (char *)&g_mapManager;
    PolySet *s = (PolySet *)(b + ROAD_SET);
    char *ar = b + COURSE_AREAS;
    GroundPt pt;
    pt.x = p->posX;
    pt.y = p->posY;
    pt.z = p->posZ;
    pt.w = 1.0f;
    if (p->checkHeight)
        p->polyId = PolySetFindNearestTriangle(s, &pt);
    else
        p->polyId = PolySetFindTriangle(s, &pt);
    p->surface = LookupStepTable(s, &p->polyId);
    FollowWheelSegments(p);
    float d = p->edgeLo + -4.0f;
    if (d <= p->lateral && p->lateral <= p->edgeHi + 4.0f) {
        p->mode = 0;
        w.posX = p->posX;
        w.posZ = p->posZ;
        w.heading = p->heading;
        w.posY = p->prevY;
        w.courseT = p->prevCourse;
        w.checkHeight = p->checkHeight;
        SaveCourseAndHeight(&w);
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
    if (p->mode == 0) {
        if (p->lateral < p->edgeLo + -0.0f || p->edgeHi + 0.0f < p->lateral) {
            p->mode = 1;
            {
                int i;
                unsigned short *d, *q;
                i = 0;
                d = (unsigned short *)PH(&w, ROW_SEG);
                w.segment = p->segment;
                q = (unsigned short *)PH(p, ROW_SEG);
                for (; i < 4; i++) {
                    unsigned short h = *q++;
                    float u = PF(p, ROW_OX)[i];
                    float t = PF(p, ROW_OZ)[i];
                    PF(&w, ROW_OX)[i] = u;
                    *d++ = h;
                    PF(&w, ROW_OZ)[i] = t;
                }
            }
            w.frontDist = p->frontDist;
            w.rearDist = p->rearDist;
            FollowWheelSegments(&w);
            SetWheelPolyHeights(&w);
            FitWheelsToPolygons(&w);
            FitBodyToPolygons(&w);
            BlendBodyOverEdge(p, &w);
        } else {
            if ((unsigned short)p->polyId == 0xffff) {
                PolySet *ps = (PolySet *)(ar + (RUNOFF_SET - COURSE_AREAS));
                if (p->checkHeight)
                    p->polyId = PolySetFindNearestTriangle(ps, &pt);
                else
                    p->polyId = PolySetFindTriangle(ps, &pt);
                p->surface = LookupStepTable(ps, &p->polyId);
            }
            p->segment = -1;
            for (int i = 0; i < 4; i++) {
                if (PF(p, ROW_LAT)[i] < PF(p, ROW_LIM_LO)[i] + -0.0f || PF(p, ROW_LIM_HI)[i] + 0.0f < PF(p, ROW_LAT)[i]) {
                    {
                        int j;
                        unsigned short *d, *q;
                        j = 0;
                        d = (unsigned short *)PH(&w, ROW_SEG);
                        w.segment = p->segment;
                        q = (unsigned short *)PH(p, ROW_SEG);
                        for (; j < 4; j++) {
                            unsigned short h = *q++;
                            float u = PF(p, ROW_OX)[j];
                            float t = PF(p, ROW_OZ)[j];
                            PF(&w, ROW_OX)[j] = u;
                            *d++ = h;
                            PF(&w, ROW_OZ)[j] = t;
                        }
                    }
                    PI(p, ROW_STATE)[i] = 1;
                    w.frontDist = p->frontDist;
                    w.rearDist = p->rearDist;
                    FollowOneWheelSegment(&w, i);
                    SetOneWheelPolyHeight(&w, i);
                    FitOneWheelToPolygons(&w, i);
                    BlendOneWheel(p, &w, i);
                } else {
                    PH(p, ROW_SEG)[i] = -1;
                }
            }
        }
    }
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* @draft 0x0a7eac us CarPhysicsPlacedStep
   WHAT IT DOES: The physics step used when the car is placed on the track: stores the previous height, looks the car up on the track (mode 2 when that fails), probes the wheels with the probe matching the old mode, then either keeps the state (car within 3 of its window) or reruns the wheel steps on a scratch copy and blends it back, for the whole car or wheel by wheel.
   Remaining difference: as in CarPhysicsStep, the second loop pass hoists the wheel loop's -1 into a sixth saved register (retail: -fno-rerun-loop-opt-like behaviour for this loop, but that flag breaks three exact functions of the file); retail also keeps the two window margins in $f2/$f3 and copies them into $f20/$f21 at the loop. */
extern "C" void CarPhysicsPlacedStep(CarPhys *p)
{
    int mode = p->mode;
    p->courseStep = p->courseT;
    p->lateralStep = p->lateral;
    SaveCourseAndHeight(p);
    WrapAngleSplitTurn(&p->heading);
    CarPhysWork w;
    char *b = (char *)&g_mapManager;
    PolySet *s = (PolySet *)(b + ROAD_SET);
    GroundPt pt;
    pt.x = p->posX;
    pt.y = p->posY;
    pt.z = p->posZ;
    pt.w = 1.0f;
    if (p->checkHeight)
        p->polyId = PolySetFindNearestTriangle(s, &pt);
    else
        p->polyId = PolySetFindTriangle(s, &pt);
    p->surface = LookupStepTable(s, &p->polyId);
    if (p->surface < 0) {
        p->mode = 2;
        FollowWheelSegments(p);
        SetWheelPolyHeights(p);
        FitWheelsToPolygons(p);
        FitBodyToPolygons(p);
    } else {
        p->mode = 0;
        w.posX = p->posX;
        w.posZ = p->posZ;
        w.heading = p->heading;
        w.posY = p->prevY;
        w.courseT = p->prevCourse;
        w.checkHeight = p->checkHeight;
        SaveCourseAndHeight(&w);
        if (mode < 2)
            LocateWheelPoints(p);
        else
            SearchWheelPoints(p);
        ProjectWheelsOnRoad(p);
        SetWheelRoadHeights(p);
        FitWheelsToRoad(p);
        FitBodyToRoad(p);
        p->roadCourse = p->courseT;
    }
    if (p->mode == 0) {
        float lo = -3.0f;
        float hi = 3.0f;
        if (p->lateral < p->edgeLo + lo || p->edgeHi + hi < p->lateral) {
            p->mode = 1;
            {
                int i;
                unsigned short *d, *q;
                i = 0;
                d = (unsigned short *)PH(&w, ROW_SEG);
                w.segment = p->segment;
                q = (unsigned short *)PH(p, ROW_SEG);
                for (; i < 4; i++) {
                    unsigned short h = *q++;
                    float u = PF(p, ROW_OX)[i];
                    float t = PF(p, ROW_OZ)[i];
                    PF(&w, ROW_OX)[i] = u;
                    *d++ = h;
                    PF(&w, ROW_OZ)[i] = t;
                }
            }
            w.frontDist = p->frontDist;
            w.rearDist = p->rearDist;
            FollowWheelSegments(&w);
            SetWheelPolyHeights(&w);
            FitWheelsToPolygons(&w);
            FitBodyToPolygons(&w);
            BlendBodyOverEdge(p, &w);
        } else {
            p->segment = -1;
            for (int i = 0; i < 4; i++) {
                if (PF(p, ROW_LAT)[i] < PF(p, ROW_LIM_LO)[i] + lo || PF(p, ROW_LIM_HI)[i] + hi < PF(p, ROW_LAT)[i]) {
                    {
                        int j;
                        unsigned short *d, *q;
                        j = 0;
                        d = (unsigned short *)PH(&w, ROW_SEG);
                        w.segment = p->segment;
                        q = (unsigned short *)PH(p, ROW_SEG);
                        for (; j < 4; j++) {
                            unsigned short h = *q++;
                            float u = PF(p, ROW_OX)[j];
                            float t = PF(p, ROW_OZ)[j];
                            PF(&w, ROW_OX)[j] = u;
                            *d++ = h;
                            PF(&w, ROW_OZ)[j] = t;
                        }
                    }
                    PI(p, ROW_STATE)[i] = 1;
                    w.frontDist = p->frontDist;
                    w.rearDist = p->rearDist;
                    FollowOneWheelSegment(&w, i);
                    SetOneWheelPolyHeight(&w, i);
                    FitOneWheelToPolygons(&w, i);
                    BlendOneWheel(p, &w, i);
                } else {
                    PH(p, ROW_SEG)[i] = -1;
                }
            }
        }
    }
    CountLapCrossing(p);
    MeasureCourseStep(p);
}

/* @draft 0x0a7b60 us GroupStepBlendOffRoad
   WHAT IT DOES: When the car is in mode 0, rebuilds a scratch copy from the stored previous state and either reruns the whole-car wheel steps on it (car outside its window) or, after looking the stored position up on the track if the car has no track piece, reruns and blends the wheels outside their own windows one by one.
   Remaining difference: as in CarPhysicsStep: the rerun loop pass moves the wheel loop's -1 out of the loop (its first pass finds the move "not desirable", and retail's loop evidently stayed that way), costing a sixth saved register. */
extern "C" void GroupStepBlendOffRoad(CarPhys *p)
{
    if (p->mode != 0)
        return;
    CarPhysWork w;
    w.posX = p->savedX;
    w.posZ = p->savedZ;
    w.posY = p->savedY;
    w.heading = p->savedHeading;
    w.courseT = p->savedPrevCourse;
    w.checkHeight = p->savedCheckHeight;
    SaveCourseAndHeight(&w);
    if (p->lateral < p->edgeLo + -0.0f || p->edgeHi + 0.0f < p->lateral) {
        p->mode = 1;
        {
            int i;
            unsigned short *d, *q;
            i = 0;
            d = (unsigned short *)PH(&w, ROW_SEG);
            w.segment = p->segment;
            q = (unsigned short *)PH(p, ROW_SEG);
            for (; i < 4; i++) {
                unsigned short h = *q++;
                float u = PF(p, ROW_OX)[i];
                float t = PF(p, ROW_OZ)[i];
                PF(&w, ROW_OX)[i] = u;
                *d++ = h;
                PF(&w, ROW_OZ)[i] = t;
            }
        }
        w.frontDist = p->frontDist;
        w.rearDist = p->rearDist;
        FollowWheelSegments(&w);
        SetWheelPolyHeights(&w);
        FitWheelsToPolygons(&w);
        FitBodyToPolygons(&w);
        BlendBodyOverEdge(p, &w);
    } else {
        if ((unsigned short)p->polyId == 0xffff) {
            PolySet *ps = (PolySet *)((char *)&g_mapManager + RUNOFF_SET);
            GroundPt pt;
            pt.x = p->savedX;
            pt.y = p->savedY;
            pt.z = p->savedZ;
            pt.w = 1.0f;
            if (p->checkHeight)
                p->polyId = PolySetFindNearestTriangle(ps, &pt);
            else
                p->polyId = PolySetFindTriangle(ps, &pt);
            p->surface = LookupStepTable(ps, &p->polyId);
        }
        p->segment = -1;
        for (int i = 0; i < 4; i++) {
            if (PF(p, ROW_LAT)[i] < PF(p, ROW_LIM_LO)[i] + -0.0f || PF(p, ROW_LIM_HI)[i] + 0.0f < PF(p, ROW_LAT)[i]) {
                {
                    int j;
                    unsigned short *d, *q;
                    j = 0;
                    d = (unsigned short *)PH(&w, ROW_SEG);
                    w.segment = p->segment;
                    q = (unsigned short *)PH(p, ROW_SEG);
                    for (; j < 4; j++) {
                        unsigned short h = *q++;
                        float u = PF(p, ROW_OX)[j];
                        float t = PF(p, ROW_OZ)[j];
                        PF(&w, ROW_OX)[j] = u;
                        *d++ = h;
                        PF(&w, ROW_OZ)[j] = t;
                    }
                }
                PI(p, ROW_STATE)[i] = 1;
                w.frontDist = p->frontDist;
                w.rearDist = p->rearDist;
                FollowOneWheelSegment(&w, i);
                SetOneWheelPolyHeight(&w, i);
                FitOneWheelToPolygons(&w, i);
                BlendOneWheel(p, &w, i);
            } else {
                PH(p, ROW_SEG)[i] = -1;
            }
        }
    }
}

/* @draft 0x0aa204 us FindRoadPointBetween
   WHAT IT DOES: Finds the course segment under the point pos between the course points lo and hi by bisection: tests the side of the middle point's heading line and recurses into the half that holds pos until the two points are neighbours, returning the lower point of the segment.
   Remaining difference: one instruction: retail sets a1 to the copy of lo (sp+24) and at once
   again to sp+40, the argument of the second course difference; here only the second is there,
   so all that follows is one word early and a nop is added later. The stack slots are retail's. */
extern "C" int FindRoadPointBetween(const float *pos, int lo, int hi)
{
    int m = CourseWrap((CourseDiff(lo, hi) >> 1) + hi);
    Vec2 v(pos[0], pos[1]);
    if (CourseSide(v, g_mapManager.areas.points, m) < 0.0f) {
        if (CourseDiff(hi, m) >= 2)
            return FindRoadPointBetween(pos, m, hi);
        return m;
    } else {
        if (CourseDiff(m, lo) >= 2)
            return FindRoadPointBetween(pos, lo, m);
        return lo;
    }
}

/* @draft 0x0aa748 us FollowProbeSegment
   WHAT IT DOES: Tracks the probe point (probeX, probeZ) along the course segments: finds the segment from the stored one (searching the whole ring the first time, by course position), steps forward or back to the segment that holds the point, projects the point onto it (a straight or a curve), and stores the course position, its fraction and the signed distance from the course line.
   HOW: a point is past a segment's start when the vector from the start to it points along the segment's direction; on a curve the point is moved along the line through the centre onto the segment's line, on a straight along the segment's cross direction. The 2D vectors go through by-value helpers, whose copies fix retail's stack slots.
   WAITS: no
   entry: p (car, probeX, probeZ, probeSegment); exit: probeSegment, probeCourse, probeFrac and probeLateral
   Remaining difference: 2008 bytes against 2080 and a frame of 256 against 272: one 2D vector
   local or two are still missing; the slots below them follow retail's order. */
extern "C" void FollowProbeSegment(CarPhys *p)
{
    RoadSegment *segs = g_mapManager.areas.segments;
    if (p->probeSegment < 0) {
        if (p->prevCourse < segs[0].pos) {
            p->probeSegment = g_intPeriod2 - 1;
        } else {
            int k = g_intPeriod2 >> 1;
            if (p->prevCourse < segs[k].pos)
                k = 1;
            else
                k = k + 1;
            for (; k < g_intPeriod2; k++)
                if (p->prevCourse < segs[k].pos)
                    break;
            p->probeSegment = SegWrap(k - 1);
        }
    }
    Vec2 pt(p->probeX, p->probeZ);
    int idx = p->probeSegment;
    {
        RoadSegment *s = &segs[idx];
        Vec2 d = pt - Vec2(s->x, s->z);
        if (Dot(Vec2(s->dirX, s->dirZ), d) >= 0.0f) {
            for (int k = 1; k < g_intPeriod2; k++) {
                RoadSegment *t = &segs[SegWrap(idx + k)];
                Vec2 e = pt - Vec2(t->x, t->z);
                if (Dot(Vec2(t->dirX, t->dirZ), e) < 0.0f) {
                    p->probeSegment = SegWrap(idx + (k - 1));
                    break;
                }
            }
        } else {
            for (int k = 1; k < g_intPeriod2; k++) {
                int j = SegWrap(idx - k);
                RoadSegment *t = &segs[j];
                Vec2 e = pt - Vec2(t->x, t->z);
                if (Dot(Vec2(t->dirX, t->dirZ), e) >= 0.0f) {
                    p->probeSegment = j;
                    break;
                }
            }
        }
    }
    RoadSegment *s = &segs[p->probeSegment];
    Vec2 v;
    Vec2 q;
    Vec2 start;
    if (s->curved) {
        Vec2 centre(s->cx, s->cz);
        v = Vec2(p->probeX, p->probeZ);
        Vec2 r = v - centre;
        Vec2 across(s->ex, s->ez);
        float den = Dot(across, r);
        start = Vec2(s->x, s->z);
        Vec2 d = start - centre;
        float t = Dot(across, d) / den;
        q = centre + t * r;
    } else {
        Vec2 dir(s->cx, s->cz);
        Vec2 across(s->ex, s->ez);
        float den = Dot(across, dir);
        start = Vec2(s->x, s->z);
        v = Vec2(p->probeX, p->probeZ);
        Vec2 d = start - v;
        float t = Dot(across, d) / den;
        q = v + t * dir;
    }
    RoadSegment *n = &segs[SegWrap(p->probeSegment + 1)];
    Vec2 next(n->x, n->z);
    float len = (next - start).Len();
    Vec2 along = q - start;
    float ratio = along.Len() / len;
    float end = n->pos;
    float mean = AngleDiffWrap(&end, &s->pos) * ratio + s->pos;
    float pos = AngleWrapTurn(&mean);
    p->probeCourse = pos;
    p->probeFrac = pos - (int)pos;
    float dist = (q - v).Len() * 0.0009765625f;
    Vec2 across(s->ex, s->ez);
    Vec2 side = v - start;
    if (Dot(across, side) < 0.0f)
        p->probeLateral = dist;
    else
        p->probeLateral = -dist;
}

/* @draft 0x0a9330 us FindProbeStart
   WHAT IT DOES: Finds the course point to start the wheel searches from when the car may have moved far: steps from the car's segment to the one that holds its position, takes the course point in the middle of that segment, walks segment by segment to the side the car is on until the middle point is past it, and bisects between the last two.
   HOW: at most 20 segments either way for the first step, then the whole ring; the side test is CourseSide; probeStart is the middle point itself when no segment is past the car.
   WAITS: no
   entry: p (car, position and segment); exit: p->probeStart
   Remaining difference: 1420 bytes against 1448 and a frame of 224 against 208: one 16-byte
   local too many here, which shifts the saved registers. */
extern "C" void FindProbeStart(CarPhys *p)
{
    CourseAreas *areas = g_mapManager.Areas();
    RoadSegment *segs = areas->segments;
    Vec2 v(p->posX, p->posZ);
    short idx = p->segment;
    {
        RoadSegment *s = &segs[idx];
        Vec2 d = v - Vec2(s->x, s->z);
        if (Dot(Vec2(s->dirX, s->dirZ), d) >= 0.0f) {
            for (int k = 1; k < 21; k++) {
                RoadSegment *t = &segs[SegWrap(idx + k)];
                Vec2 e = v - Vec2(t->x, t->z);
                if (Dot(Vec2(t->dirX, t->dirZ), e) < 0.0f) {
                    idx = SegWrap(idx + (k - 1));
                    break;
                }
            }
        } else {
            for (int k = 1; k < 21; k++) {
                int j = SegWrap(idx - k);
                RoadSegment *t = &segs[j];
                Vec2 e = v - Vec2(t->x, t->z);
                if (Dot(Vec2(t->dirX, t->dirZ), e) >= 0.0f) {
                    idx = j;
                    break;
                }
            }
        }
    }
    int cur = idx;
    int lo = (int)segs[cur].pos;
    int mid = (CourseDiff((int)segs[SegWrap(cur + 1)].pos, lo) >> 1) + lo;
    int m = CourseWrap(mid);
    RoadPoint *points = areas->points;
    int dir = CourseSide(v, points, m) < 0.0f ? 1 : -1;
    int found = -1;
    for (int k = 0; k < g_intPeriod2; k++) {
        cur = SegWrap(cur + dir);
        lo = (int)segs[cur].pos;
        mid = (CourseDiff((int)segs[SegWrap(cur + 1)].pos, lo) >> 1) + lo;
        int at = CourseWrap(mid);
        if (dir == 1 && CourseSide(v, points, at) >= 0.0f) {
            found = at;
            break;
        }
        if (dir == -1 && CourseSide(v, points, at) < 0.0f) {
            found = at;
            break;
        }
    }
    if (found == -1) {
        p->probeStart = m;
    } else {
        int from = m;
        int to = found;
        if (dir != 1) {
            from = found;
            to = m;
        }
        p->probeStart = FindRoadPointBetween(&p->posX, from, to);
    }
}
