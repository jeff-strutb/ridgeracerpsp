/* PolySetQuery.h: PolySet, the ground as triangles and quads in a grid of nested 4 by 4 cells: the road
 * and the run-off areas. Its queries find the polygon and the height under a point. */
#ifndef RACE_POLYSETQUERY_H
#define RACE_POLYSETQUERY_H

#include "rr/rr_math.h"
#include "rr/rr_types.h"

enum { POLYSET_NONE = 0xffff };

typedef struct PolySetTri {
    uint16_t i0, i1, i2;
    uint16_t i3;                /* 0xffff for a triangle, else the fourth corner of a quad */
    float minx, minz, maxx, maxz;
} PolySetTri;
RR_SIZE32(PolySetTri, 0x18);

/* A cell of the grid. The last one is the whole set. */
typedef struct PolySetCell {
    int8_t nsub;                /* sub-cells: 0 for a leaf */
    int8_t ntris;               /* a leaf's triangles */
    uint16_t block;             /* its block of ids: cells, or triangles as steps from one another */
    uint16_t base;              /* added to the ids */
} PolySetCell;
RR_SIZE32(PolySetCell, 0x6);

typedef struct PolySetBlock {
    uint16_t id[16];
} PolySetBlock;
RR_SIZE32(PolySetBlock, 0x20);

typedef struct PolySet {
    Vec4 lo, hi;                /* the box of the whole grid, */
    Vec4 size;                  /* and its size */
    int32_t nLists;
    const int32_t *listA;       /* per part of the ground (nLists of them) */
    const int32_t *listB;
    int32_t triCount;
    const PolySetTri *tris;
    int32_t vertCount;
    const Vec3 *verts;
    int32_t cellCount;
    const PolySetCell *cells;
    int32_t blockCount;
    const PolySetBlock *blocks;
    uint8_t unk_5c[4];
} PolySet;
RR_SIZE32(PolySet, 0x60);
RR_OFF32(PolySet, tris, 0x40);
RR_OFF32(PolySet, blocks, 0x58);

/* The file (RoadPoly, RunOffPoly), as converted. */
typedef struct PolySetFile {
    float lo[3], size[3];
    int32_t nLists;
    const int32_t *listA, *listB;
    int32_t triCount, vertCount, cellCount, blockCount;
    const PolySetTri *tris;
    const Vec3 *verts;
    const PolySetCell *cells;
    const PolySetBlock *blocks;
} PolySetFile;

void PolySetLoad(PolySet *p, const PolySetFile *file);

/* The first polygon that holds a point's x and z (POLYSET_NONE: none); the longer ones also give the
   height there and the cell it was found in, where the next query can start. */
uint16_t PolySetTriangleAt(const PolySet *p, const Vec4 *v);
uint16_t PolySetFindTriangleWithHeight(const PolySet *p, const Vec4 *v, float *height);
uint16_t PolySetRecordAt(const PolySet *p, const Vec4 *v, float *height, const PolySetCell **cell);
uint16_t FindTriangleInRecord(const PolySet *p, const Vec4 *v, const PolySetCell **cell);
/* The same for the polygon nearest in height, within 2000. */
uint16_t PolySetNearestAt(const PolySet *p, const Vec4 *v);
uint16_t PolySetFindHeight(const PolySet *p, const Vec4 *v, float *height);
uint16_t PolySetNearestRecord(const PolySet *p, const Vec4 *v, float *height, const PolySetCell **cell);
uint16_t FindNearestTriangleInRecord(const PolySet *p, const Vec4 *v, const PolySetCell **cell);

int32_t TriangleHoldsPoint(const PolySet *p, const Vec4 *v, const uint16_t *id);
float TriangleHeightAt(const PolySet *p, const Vec4 *v, const PolySetTri *t);
Vec4 PolySetGetNormal(const PolySet *p, const Vec4 *v, const uint16_t *id);
/* Where a line through v along the sides q[0] q[1] and q[2] q[3] cuts the other two (out[0], out[1]). */
void CrossQuadAtPoint(const PolySet *p, const Vec4 *v, const Vec4 *q, Vec4 *out);

#endif
