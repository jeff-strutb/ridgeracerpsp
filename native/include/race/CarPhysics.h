/* CarPhysics.h: CarPhys, where a body with four wheels is on the course and what ground is under
 * it. Every car has one, the chase camera too, and one more is a scratch copy for the blend at the
 * edge of the road.
 *
 * Course positions count course points; lateral positions are in units of 1024. The arrays hold one
 * value a wheel. "Row" functions work on all four wheels.
 */
#ifndef RACE_CARPHYSICS_H
#define RACE_CARPHYSICS_H

#include "race/PolySetQuery.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CarPhys {
    float posX, posZ;
    float heading;
    float posY;
    float courseT;              /* the course position of the body */
    float lateral;              /* the distance from the course line */
    float courseStep;           /* the last course position, then the step from it */
    float lateralStep;
    float roadHeading;          /* the road's heading at courseT */
    float edgeHi, edgeLo;       /* the lateral position of the road's two edges */
    float outerHi, outerLo;     /* the same with the edge strip's width added */
    int32_t unused34[3];
    Vec4 normal;                /* the ground normal under the body */
    float bank;
    int32_t lap;
    int32_t lapStep;            /* -1, 0 or 1: the lap line was crossed this frame */
    uint16_t polyId;            /* the ground polygon under the body, 0xffff for none */
    uint8_t unk_5e[2];
    int32_t edgeKind;           /* the kind of the edge strip on the car's side */
    int16_t segment;            /* the course segment, -1 for none */
    uint8_t unk_66[2];
    int32_t surface;
    int32_t mode;               /* 0 on the road, 1 over its edge, 2 off the road */
    int32_t section;            /* the course event section */
    bool checkHeight;           /* the polygon queries take the polygon nearest in height */
    bool smoothNormal;          /* the wheel normals come from four samples */
    uint8_t unk_76[2];
    float roadCourse;           /* the last course position on the road */
    int32_t unused7c;
    float prevCourse;
    float prevY;
    float probeCourse;          /* the probe: the point the helpers work on */
    float probeLateral;
    float probeY, probeX, probeZ;
    int32_t probePoint0;        /* the course points either side of the probe */
    int32_t probePoint1;
    int16_t probeSegment;
    uint8_t unk_a6[2];
    float probeFrac;            /* where the probe lies between the two points */
    float frontDist, rearDist;  /* the distance of each axle from the body's position */
    int32_t probeStart;         /* the course point the search starts at */
    uint16_t probePoly;
    uint8_t unk_ba[2];
    const PolySetCell *probeRec;     /* the grid cell the polygon was found in, as polyRec */
    float px[4], pz[4];         /* the wheel positions */
    float ox[4], oz[4];         /* the wheel offsets from the body */
    int32_t node0[4], node1[4]; /* probePoint0 and probePoint1 of each wheel */
    float course[4];
    float lat[4];
    float frac[4];
    float height[4];
    float prevHeight[4];
    uint16_t poly[4];
    const PolySetCell *polyRec[4];      /* NULL: the run-off set's first cell; CarPhysics.c marks "none" */
    uint16_t seg[4];
    int32_t state[4];           /* 0 on the road, 1 outside it, 2 on the run-off */
    float limLo[4], limHi[4];   /* the road's edges at the wheel */
    float wheelOuterLo[4], wheelOuterHi[4];     /* the same with the edge strip added */
    int32_t wheelEdgeKind[4];
    int32_t wheelSurface[4];
    Vec4 wheelNormal[4];
    Vec4 probe;                 /* the query point of the polygon lookups */
    float savedX;               /* the body as the step found it */
    float savedZ;
    float savedY;
    float savedPrevY;
    float savedHeading;
    float savedPrevCourse;
    bool savedCheckHeight;
    uint8_t unk_269[7];
} CarPhys;
RR_SIZE32(CarPhys, 0x270);
RR_OFF32(CarPhys, normal, 0x40);
RR_OFF32(CarPhys, checkHeight, 0x74);
RR_OFF32(CarPhys, probeRec, 0xbc);
RR_OFF32(CarPhys, height, 0x150);
RR_OFF32(CarPhys, polyRec, 0x178);
RR_OFF32(CarPhys, wheelNormal, 0x200);
RR_OFF32(CarPhys, savedCheckHeight, 0x268);

/* By edge kind, less 44: whether a strip counts as road, as its edge or as run-off. */
extern const int32_t g_edgeKindClass[21] RR_DATA(0x1ac174);
extern CarPhys g_scratchCarPhys;
extern int32_t g_probeWheel;    /* the wheel whose road height is being worked out */

void CarPhysConstruct(CarPhys *p);      /* 0x0a6f6c, 0x0a6f88 */
void CarPhysDestruct(CarPhys *p);       /* 0x0a6fa4, 0x0a6fac: nothing */
void CarPhysClear(CarPhys *p);
/* What polyRec and probeRec hold as a number that means the same on another machine, and back. */
int32_t CarPhysCellNumber(const PolySetCell *cell);
const PolySetCell *CarPhysCell(int32_t number);

/* ---- placing ---- */
/* Puts the body and its wheels down. v: the position; xs, zs: the wheels' offsets; lap: the lap it is
   on (-1 before the first line); course: the course position. */
void CarPhysPlaceWheels(CarPhys *p, Vec4 v, const float *xs, const float *zs, int lap, float heading, float course);
/* The same on lap -1, from loose numbers; the second one at height 0. */
void CarPhysPlaceFromPoint(CarPhys *p, const float *xs, const float *zs, float x, float y, float z,
                           float heading, float course);
void CarPhysPlaceFromGround(CarPhys *p, const float *xs, const float *zs, float x, float z,
                            float heading, float course);
void CarPhysSetPoint(CarPhys *p, float x, float y, float z, float course);      /* the body only */
void CarPhysPlaceNearCourse(CarPhys *p);
void PlaceOnCourseLine(CarPhys *p);

/* ---- the frame step ---- */
void CarPhysicsStep(CarPhys *p);
void CarPhysicsPlacedStep(CarPhys *p);  /* the first step after the body was placed */

/* The same step cut into parts, which the car group runs one after another over all its cars. */
void GroupStepFollowSegments(CarPhys *p);
void GroupStepFindPolygon(CarPhys *p);
void GroupStepChooseMode(CarPhys *p);
void GroupStepLocateWheels(CarPhys *p);
void GroupStepProjectWheels(CarPhys *p);
void GroupStepWheelHeights(CarPhys *p);
void GroupStepWheelGround(CarPhys *p);
void GroupStepBody(CarPhys *p);
void GroupStepBlendOffRoad(CarPhys *p);
void GroupStepFinish(CarPhys *p);
void GroupStepNothing1(void);
void GroupStepNothing2(void);

/* The parts of a step that differ by mode. */
void StartStepBySurface(CarPhys *p);
void ProjectWheelsBySurface(CarPhys *p);
void HeightWheelsBySurface(CarPhys *p);
void FitWheelsBySurface(CarPhys *p);
void FitBodyBySurface(CarPhys *p);
void FinishStepBySurface(CarPhys *p);
void StepOnFlatGround(CarPhys *p);
void StepBodyOnly(CarPhys *p);

/* ---- the body and the course ---- */
void FindBodyPolygon(CarPhys *p);
void FindBodyPolygonNearHeight(CarPhys *p);
void SaveCourseAndHeight(CarPhys *p);
void MeasureCourseStep(CarPhys *p);
void CountLapCrossing(CarPhys *p);
int LapCrossingAt(CarPhys *p, float course);        /* -1, 0 or 1 */
/* When in the step the course position *b was crossed, in tenths of the step: -1 not at all, -2
   backwards. */
int CourseCrossingTenths(CarPhys *p, const float *b);
/* The general form: c steps to a frame, counted back from e around a ring of n; -n not at all, -n - 1
   backwards. */
int CrossingStep(CarPhys *p, const float *b, int c, int n, int e);
/* The vector along the course line from the body's course position to *d ahead of it, in out[4], which is
   returned. */
float *GetCarCourseDirection(float *out, CarPhys *p, const float *d);
int EdgeKindClass(int unused, int i);               /* i: the edge kind */

/* ---- finding the road ---- */
void LocateWheelPoints(CarPhys *p);
void SearchWheelPoints(CarPhys *p);
void FindProbeStart(CarPhys *p);
void FindRoadPoints(CarPhys *p);
int FindRoadPointBetween(const float *pos, int lo, int hi);     /* pos: x, z */
void ProjectWheelsOnRoad(CarPhys *p);
void ProjectProbeOnRoad(CarPhys *p);
void FollowWheelSegments(CarPhys *p);
void FollowOneWheelSegment(CarPhys *p, int i);
void FollowProbeSegment(CarPhys *p);

/* ---- heights ---- */
void SetWheelRoadHeights(CarPhys *p);
void SetWheelPolyHeights(CarPhys *p);
void SetOneWheelPolyHeight(CarPhys *p, int i);
void ProbeRoadHeight(CarPhys *p);
void ProbePolyHeight(CarPhys *p);
void ProbeBodyPolyHeight(CarPhys *p);
/* The profile of the strip beside the road, by its kind (0: none; the sign is the side): its height at a
   lateral position *x past the edge and a course position *y, and its width at a course position *v. A
   point past the strip sets *s to 0. */
float EdgeProfileHeight(CarPhys *p, const float *x, const float *y, int32_t *s);
float EdgeProfileWidth(CarPhys *p, const float *v, int32_t *k);
uint16_t FindWheelPolygon(CarPhys *p, int i);

/* ---- fitting the wheels and the body to the ground ---- */
void FitWheelsToRoad(CarPhys *p);
void FitWheelsToPolygons(CarPhys *p);
void FitOneWheelToPolygons(CarPhys *p, int i);
void FitBodyToRoad(CarPhys *p);
void FitBodyToPolygons(CarPhys *p);
void FitBodyAtPoint(CarPhys *p);
void FitBodyByProbes(CarPhys *p);

/* ---- the blend of two states at the road's edge: p takes from q ---- */
void BlendBodyOverEdge(CarPhys *p, CarPhys *q);     /* 0x0aeacc */
void BlendBodyNearEdge(CarPhys *p, CarPhys *q);
void BlendWheelRows(CarPhys *p, CarPhys *q, float t);
void BlendOneWheel(CarPhys *p, CarPhys *q, int i);

#endif
