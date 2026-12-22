/* TrackGeometry.h: geometry seen from above: outlines of cars and walls, the side of an edge a
 * point is on, and how far walls push a car or a camera. A Vec2 here is x and z.
 */
#ifndef RACE_TRACKGEOMETRY_H
#define RACE_TRACKGEOMETRY_H

#include "rr/rr_math.h"
#include "rr/rr_types.h"

/* A closed outline. Its end is known by count; the walls of the course are outlines too, of the
   length their count needs. */
typedef struct Outline {
    int32_t count;
    Vec2 centre;
    float radius;
    Vec2 v[12];
} Outline;
RR_SIZE32(Outline, 0x70);

/* The car's collision file ("hit" of the car's package): the outline tested against walls, and the
   one tested against cars, whose first four corners are the car's corners. */
typedef struct CarHitData {
    Outline wall;
    Outline car;
} CarHitData;
RR_SIZE32(CarHitData, 0xe0);
RR_OFF32(CarHitData, car, 0x70);

/* The walls near a point: the outline that is tested, and the edges it is tested against. */
typedef struct PlaneList {
    uint16_t count;
    uint16_t polyCount;         /* how many of them came from the course; the rest were added */
    const Outline *outline;
    const Vec2 *edge[64];       /* each wall's two ends */
} PlaneList;
RR_SIZE32(PlaneList, 0x108);

Vec2 EdgeUnitNormal(const Vec2 *a, const Vec2 *b, const Vec2 *c);   /* of edge a b, on c's side */
Vec2 ProjectOnNormal(const Vec2 *a, const Vec2 *b, const Vec2 *c, const Vec2 *dir);
Vec2 VectorFromEdge(const Vec2 *a, const Vec2 *b, const Vec2 *c);   /* from the edge to c */
Vec2 VectorFromLine(const Vec2 *a, const Vec2 *b, const Vec2 *c);
int IsOutsideEdgeSpan(const Vec2 *a, const Vec2 *b, const Vec2 *c);
int IsOutsideVectorSpan(const Vec2 *a, const Vec2 *b);
float TriangleCross2D(const Vec2 *a, const Vec2 *b, const Vec2 *c);

/* The list tests model's first outline (first set) or its second. */
void SelectOutline(PlaneList *o, const CarHitData *model, int first);
/* Collects the walls around a point, those of one area of the course and the added ones; returns their
   number. */
int CollectPlanes(PlaneList *o, int area, float x, float z);
/* The vector from the nearest edge to pos. Returns whether there is one. */
int NearestEdgeVector(const PlaneList *o, const Vec4 *pos, Vec4 *out);
int FindNearestEdge(const PlaneList *o, const Vec4 *pos, Vec4 *out, Vec4 *end0, Vec4 *end1);
/* The correction that keeps a move from from to to off the walls by margin. Returns whether it met one. */
int SlideAlongWalls(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec4 *out, float margin);
int FindWallSlide(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec2 *out, float margin);
/* How far a move through the walls has to be put back, and the normal of the wall it crossed. */
int WalkSegmentAgainstPlanes(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec4 *out, Vec4 *normal);
/* Moves the list's outline from one position and heading to another: *push keeps it out of the walls,
   *slide is the contact's way along the wall, *contactAngle the angle of the corner that touched, *speed
   the slide's length in metres, *edgeDir the wall's direction, *end0 and *end1 its ends. Returns 0 for no
   contact, 1 a corner ran through a wall, 2 a wall's end stands in the outline, 3 a wall cuts it. */
int PushOutlineFromWalls(PlaneList *o, const Vec4 *to, float toAngle, const Vec4 *from, float fromAngle,
                         Vec4 *push, Vec4 *slide, float *contactAngle, float *speed, Vec4 *edgeDir,
                         Vec4 *end0, Vec4 *end1);
int PushFromWallsNoEdge(PlaneList *o, const Vec4 *to, const Vec4 *from, Vec4 *push, Vec4 *slide,
                        float *contactAngle, float *speed, Vec4 *edgeDir, float toAngle, float fromAngle);
int PushFromWallsNoDirection(PlaneList *o, const Vec4 *to, const Vec4 *from, Vec4 *push, Vec4 *slide,
                             float *contactAngle, float *speed, float toAngle, float fromAngle);

#endif
