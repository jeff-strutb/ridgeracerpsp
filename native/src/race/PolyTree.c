/* A course polygon tree: a quadtree over a rectangle of the course in x and z (the light and shadow
 * polygons of MapLight.c, the walls of WallHit.c). A node packs a level with the number of a block of
 * sixteen values, which are the children of its 4 by 4 cells or the polygons of a leaf. */
#include "race/PolyTree.h"

/* @from 0x0c6078
   Takes a tree file, or empties the tree for none. */
void PolyTreeLoad(PolyTree *t, const PolyTreeFile *file)
{
    t->type = file ? 2 : 0;
    t->file = file;
}

/* @from 0x0c61b4
   Lets go of a tree. Its nodes lie in the file, so there is nothing to free. */
void PolyTreeFree(PolyTree *t)
{
    (void)t;
}

/* The cell of the 4 by 4 of a rectangle that holds a point: its number, and its own rectangle. */
static int CellOf(const PolyTreeRect *r, float x, float z, PolyTreeRect *c)
{
    int i, j;

    c->w = r->w * 0.25f;
    i = rr_f2i((x - r->x) * (1.0f / c->w));
    i = i < 0 ? 0 : i > 3 ? 3 : i;
    c->h = r->h * 0.25f;
    j = rr_f2i((z - r->z) * (1.0f / c->h));
    j = j < 0 ? 0 : j > 3 ? 3 : j;
    c->x = r->x + (float)i * c->w;
    c->z = r->z + (float)j * c->h;
    return j * 4 + i;
}

/* @from 0x0c61fc
   Gathers the polygons under a point into out, from the node n, and returns how many were written. */
int32_t PolyTreeGatherNode(PolyTree *t, const void **out, float x, float z, int32_t root,
                           const PolyTreeRect *r, const PolyTreeNode *n, int32_t depth)
{
    const PolyTreeFile *f = t->file;
    const int16_t *cell = f->block[PolyTreeNode_Block(n)];
    int level = PolyTreeNode_Level(n);
    int i, k;

    switch (level) {
    case POLYTREE_GRID: {
        PolyTreeRect c;
        k = cell[CellOf(r, x, z, &c)];
        if (k < 0)
            return 0;
        return PolyTreeGatherNode(t, out, x, z, root, &c, &f->node[k + n->child], depth + 1);
    }
    case POLYTREE_ALL:
        for (i = 0; i < 16; i++)
            *out++ = f->polys + (cell[i] + n->child) * f->idScale;
        return PolyTreeGatherNode(t, out, x, z, root, r, n + 1, depth + 1) + 16;
    case POLYTREE_ROOTS:
        k = cell[root];
        if (k < 0)
            return 0;
        return PolyTreeGatherNode(t, out, x, z, root, r, &f->node[k + n->child], depth);
    default:
        for (i = 0; i < level; i++)
            *out++ = f->polys + (cell[i] + n->child) * f->idScale;
        return i;
    }
}

/* @from 0x0c644c
   Follows the cells that hold a point down to a leaf and returns its depth, 0 when a cell has none. */
int32_t PolyTreeLeafDepthNode(PolyTree *t, const PolyTreeRect *r, const PolyTreeNode *n, int32_t depth,
                              float x, float z)
{
    PolyTreeRect c;
    int k;

    if (PolyTreeNode_Level(n) != 0)
        return depth;
    k = t->file->block[PolyTreeNode_Block(n)][CellOf(r, x, z, &c)];
    if (k < 0)
        return 0;
    return PolyTreeLeafDepthNode(t, &c, &t->file->node[k + n->child], depth + 1, x, z);
}

/* Whether a point lies in the tree's rectangle and the root exists. */
static int Holds(const PolyTreeFile *f, int32_t root, float x, float z)
{
    const PolyTreeRect *r;

    if (!f)
        return 0;
    r = &f->rect;
    if (x < r->x || r->x + r->w <= x || z < r->z || r->z + r->h <= z)
        return 0;
    return f->roots == 0 || root < f->roots;
}

/* @from 0x0c6580
   Gathers the polygons under a point from one root: none outside the tree or without that root. */
int32_t PolyTreeGather(PolyTree *t, const void **out, int32_t root, float x, float z)
{
    if (!Holds(t->file, root, x, z))
        return 0;
    return PolyTreeGatherNode(t, out, x, z, root, &t->file->rect, t->file->node, 0);
}

/* @from 0x0c6630
   The depth of the leaf under a point from one root, -1 outside the tree or without that root. */
int32_t PolyTreeLeafDepth(PolyTree *t, int32_t root, float x, float z)
{
    const PolyTreeFile *f = t->file;

    if (!Holds(f, root, x, z))
        return -1;
    return PolyTreeLeafDepthNode(t, &f->rect, f->roots ? f->node + root : f->node, 0, x, z);
}
