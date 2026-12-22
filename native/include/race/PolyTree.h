/* PolyTree.h: a tree over a rectangle of the course in x and z that gives the polygons under a point:
 * the light and shadow polygons (race/MapLight.h) and the walls (race/WallHit.h). */
#ifndef RACE_POLYTREE_H
#define RACE_POLYTREE_H

#include "rr/rr_types.h"

/* What a node does with its block of sixteen cells. */
enum {
    POLYTREE_GRID = -3,         /* 4 by 4 parts of the rectangle, each its own child (negative: none) */
    POLYTREE_ROOTS = -2,        /* a child per root */
    POLYTREE_ALL = -1,          /* sixteen polygons, and the next node adds more */
    /* 0 and up: a leaf with that many polygons */
};

/* A node record: its level (top six bits, signed) and its block (low ten bits). */
typedef struct PolyTreeNode {
    uint16_t v;
    uint16_t child;             /* added to the cell values */
} PolyTreeNode;
RR_SIZE32(PolyTreeNode, 0x4);
static inline int PolyTreeNode_Level(const PolyTreeNode *n) { return (int16_t)n->v >> 10; }
static inline int PolyTreeNode_Block(const PolyTreeNode *n) { return n->v & 0x3ff; }

typedef struct PolyTreeRect {
    float x, z, w, h;
} PolyTreeRect;
RR_SIZE32(PolyTreeRect, 0x10);

/* A tree file (ShadePoly, LightPoint, WallHit). A course without one has a NULL root. */
typedef struct PolyTreeFile {
    PolyTreeRect rect;
    int16_t nodes, blocks;
    int8_t idScale;             /* bytes in a polygon record */
    int8_t roots;               /* root nodes, 0 for one */
    const PolyTreeNode *node;
    const int16_t (*block)[16];
    const uint8_t *polys;       /* the polygon records, one after another */
    int32_t npolys;
} PolyTreeFile;

typedef struct PolyTree {
    int32_t type;               /* 0 none, 2 loaded */
    const PolyTreeFile *file;
} PolyTree;

void PolyTreeLoad(PolyTree *t, const PolyTreeFile *file);       /* NULL empties the tree */
void PolyTreeFree(PolyTree *t);
/* Puts the polygon records of the leaves under a point into out and returns how many; root picks one of
   the trees that share the file. */
int32_t PolyTreeGather(PolyTree *t, const void **out, int32_t root, float x, float z);
int32_t PolyTreeGatherNode(PolyTree *t, const void **out, float x, float z, int32_t root,
                           const PolyTreeRect *r, const PolyTreeNode *n, int32_t depth);
/* How deep the leaf under a point lies, -1 outside the tree. */
int32_t PolyTreeLeafDepth(PolyTree *t, int32_t root, float x, float z);
int32_t PolyTreeLeafDepthNode(PolyTree *t, const PolyTreeRect *r, const PolyTreeNode *n, int32_t depth,
                              float x, float z);

#endif
