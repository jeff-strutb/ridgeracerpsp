/* CourseAreas.h: CourseAreas, the course as the cars know it: the road's centre line with its cross
 * sections, and the ground's polygons. A distance along the course counts road points, with a
 * fraction, and goes round the ring; a place across it counts steps of the cross section. */
#ifndef RACE_COURSEAREAS_H
#define RACE_COURSEAREAS_H

#include "race/PolySetQuery.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct RoadPoint {
    float x, z;
    float y;
    int16_t angle;              /* the heading, 65536 to a turn */
    int16_t widthPos;           /* the half widths of the road, thousandths of a unit */
    int16_t widthNeg;
    uint16_t section;           /* its cross section */
    uint8_t unk_14[2];
    int8_t hiKind, loKind;      /* the kind of ground beyond either edge */
} RoadPoint;
RR_SIZE32(RoadPoint, 0x18);

typedef struct Danmen {         /* "danmen": a cross section, 64 heights across the road */
    int16_t h[64];
} Danmen;
RR_SIZE32(Danmen, 0x80);

/* A segment of the course line, a straight or a curve: how a car off the road is followed along the course
   (race/CarPhysics.c). They go round the ring as the road points do. */
typedef struct RunOffPoint {
    float pos;                  /* the course position where it starts */
    float x, z;                 /* the place where it starts */
    float dirX, dirZ;           /* the way forward there */
    int32_t curved;
    float cx, cz;               /* the curve's centre, or the straight's direction */
    float ex, ez;               /* the normal of the line a point is projected along */
} RunOffPoint;
RR_SIZE32(RunOffPoint, 0x28);

typedef struct CourseAreas {
    const RoadPoint *road;
    const Danmen *danmen;
    int32_t n;                  /* road points round the course */
    const RunOffPoint *runOff;
    PolySet roadPoly;
    PolySet runOffPoly;
} CourseAreas;
RR_SIZE32(CourseAreas, 0xd0);
RR_OFF32(CourseAreas, runOffPoly, 0x70);

/* The sizes are the files' sizes in bytes. */
void CourseAreas_Setup(CourseAreas *self, const RoadPoint *road, uint32_t roadSize,
                       const Danmen *danmen, const RunOffPoint *runOff, uint32_t runOffSize,
                       const PolySetFile *roadPoly, const PolySetFile *runOffPoly);
void CourseAreas_SetupRoad(CourseAreas *self, const RoadPoint *road, uint32_t roadSize,
                           const Danmen *danmen);
void CourseAreas_CourseAreas8f_0e1ff0(CourseAreas *self);       /* nothing */
void CourseAreas_GetCenterPoint(CourseAreas *self, float d, float *px, float *py, float *pz);
float CourseAreas_GetRoadHeading(CourseAreas *self, float d);
float CourseAreas_GetPointHeading(CourseAreas *self, int32_t i);
float CourseAreas_GetRoadSlope(CourseAreas *self, float d);
float CourseAreas_GetRoadHeight(CourseAreas *self, float side, float d);        /* side -32..31 */
int32_t CourseAreas_FindNearestPoint(CourseAreas *self, float x, float z);
int32_t CourseAreas_FindNearestPointBetween(CourseAreas *self, int32_t a, int32_t b, float x, float z);
int32_t CourseAreas_FindNearestPointNear(CourseAreas *self, int32_t a, int32_t b, float x, float z);
int32_t CourseAreas_WrapIndex(CourseAreas *self, int32_t i);
float CourseAreas_WrapDistance(CourseAreas *self, float d);
void CourseAreas_GetBounds(CourseAreas *self, float *minX, float *maxX, float *minZ, float *maxZ);
float CourseAreas_GetGroundHeight(CourseAreas *self, float x, float z);     /* the road, then run-off */
float CourseAreas_GetGroundHeightAndNormal(CourseAreas *self, float x, float z, Vec4 *n);
float CourseAreas_GetHeightBelow(CourseAreas *self, float x, float y, float z);
int32_t CourseAreas_FindHeightBelow(CourseAreas *self, float *out, float x, float y, float z);
float CourseAreas_GetHeightBelowAndNormal(CourseAreas *self, Vec4 *n, float x, float y, float z);
float CourseAreas_CourseAreas8f_0e2b2c(CourseAreas *self);      /* 0: an emptied query */
/* The ground's height and normal, plus the correction of the query above (0). */
float CourseAreas_CourseAreas8f_0e2b38(CourseAreas *self, Vec4 *n, float x, float z, float a, float d);
void CourseAreas_GetRoadPosition(CourseAreas *self, float *outX, float *outY, float *outZ, float side,
                                 float d);
/* The place across the road and the distance along it of a point near road point n. */
void CourseAreas_ProjectOnRoad(CourseAreas *self, int32_t n, float *side, float *pos, float x, float z);
void CourseAreas_GetRoadWidths(CourseAreas *self, int32_t i, int16_t *neg, int16_t *pos);
int32_t CourseAreas_FindGroundPolygon(CourseAreas *self, float x, float y, float z);
float CourseAreas_CourseAreas8f_0e3b30(CourseAreas *self);      /* 0: an emptied query */
float CourseAreas_GetRingDistance(CourseAreas *self, float a, float b);     /* from b to a, the short way */
/* Walks from road point i towards (x, z) in small steps, stopping at the walls: the place reached, its
   axes and its heading. */
void CourseAreas_PlaceAlongWalls(CourseAreas *self, int32_t i, float x, float z, float *px, float *py,
                                 float *pz, float *nx, float *ny, float *nz, float *ux, float *uy,
                                 float *uz, float *head);

#endif
