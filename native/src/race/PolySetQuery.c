/* The queries of a ground polygon set, one per surface of the course: the road and the run-off area
 * (CourseAreas.c). The grid begins with one cell for the whole set, its last record; each cell is cut
 * in 4 by 4 down to the leaves, which list the triangles and quads that touch them. */
#include "race/PolySetQuery.h"

/* The polygon nearest in height counts within this. */
#define NEAR_HEIGHT 2000.0f

static inline Vec4 Vertex(const PolySet *p, int i)
{
    return v4_from3(p->verts[i], 1.0f);
}

/* @from 0x0af678
   Takes a polygon set file: its box, its lists and its grid. */
void PolySetLoad(PolySet *p, const PolySetFile *file)
{
    p->listA = file->listA;
    p->nLists = file->nLists;
    p->listB = file->listB;
    p->verts = file->verts;
    p->vertCount = file->vertCount;
    p->tris = file->tris;
    p->triCount = file->triCount;
    p->lo = v4_make(file->lo[0], file->lo[1], file->lo[2], 0.0f);
    p->size = v4_make(file->size[0], file->size[1], file->size[2], 0.0f);
    p->hi = v4_add(p->lo, p->size);
    p->blockCount = file->blockCount;
    p->blocks = file->blocks;
    p->cellCount = file->cellCount;
    p->cells = file->cells;
}

/* Entry i of a cell's list: the first is the base itself, the others are steps from it. */
static inline uint16_t ListId(const PolySet *p, const PolySetCell *c, int i)
{
    return (uint16_t)(i ? p->blocks[c->block].id[i - 1] + c->base : c->base);
}

/* Goes down the grid to the leaf that holds a point's x and z, 100 levels at most. */
enum { OUTSIDE, NO_CELL, FOUND };
static int FindLeaf(const PolySet *p, const Vec4 *v, const PolySetCell **leaf)
{
    int node = p->cellCount;
    float ox, oz, sx, sz;

    if (node <= 0 || v->x > p->hi.x || v->x < p->lo.x || v->z > p->hi.z || v->z < p->lo.z)
        return OUTSIDE;
    ox = p->lo.x;
    oz = p->lo.z;
    sx = p->size.x;
    sz = p->size.z;
    node--;
    for (int depth = 0; depth < 100; depth++) {
        const PolySetCell *c = &p->cells[node];
        int ix, iz;

        *leaf = c;
        if (c->nsub == 0)
            break;
        sx = sx * 0.25f;
        sz = sz * 0.25f;
        ix = rr_f2i((v->x - ox) / sx);
        iz = rr_f2i((v->z - oz) / sz);
        ox = ox + sx * (float)ix;
        oz = oz + sz * (float)iz;
        node = (int16_t)ListId(p, c, iz * 4 + ix);
        if (node < 0)
            return NO_CELL;
    }
    return FOUND;
}

/* The first polygon of a leaf that holds the point, with its height there when that is asked for. */
static uint16_t FirstIn(const PolySet *p, const Vec4 *v, const PolySetCell *c, float *height)
{
    for (int i = 0; i < c->ntris; i++) {
        uint16_t id = ListId(p, c, i);
        if (TriangleHoldsPoint(p, v, &id)) {
            if (height)
                *height = TriangleHeightAt(p, v, &p->tris[id]);
            return id;
        }
    }
    return POLYSET_NONE;
}

/* The polygon of a leaf that holds the point and is nearest to it in height. */
static uint16_t NearestIn(const PolySet *p, const Vec4 *v, const PolySetCell *c, float *height)
{
    uint16_t best = POLYSET_NONE;
    float bestd = NEAR_HEIGHT;

    for (int i = 0; i < c->ntris; i++) {
        uint16_t id = ListId(p, c, i);
        if (TriangleHoldsPoint(p, v, &id)) {
            float y = TriangleHeightAt(p, v, &p->tris[id]);
            float d = y - v->y;
            if (d < 0.0f)
                d = -d;
            if (d < bestd) {
                bestd = d;
                best = id;
                if (height)
                    *height = y;
            }
        }
    }
    return best;
}

/* @from 0x0af788
   The first polygon that holds a point's x and z. */
uint16_t PolySetTriangleAt(const PolySet *p, const Vec4 *v)
{
    const PolySetCell *c;

    return FindLeaf(p, v, &c) == FOUND ? FirstIn(p, v, c, NULL) : POLYSET_NONE;
}

/* @from 0x0af9c4
   PolySetTriangleAt that also gives the polygon's height at the point. */
uint16_t PolySetFindTriangleWithHeight(const PolySet *p, const Vec4 *v, float *height)
{
    const PolySetCell *c;

    return FindLeaf(p, v, &c) == FOUND ? FirstIn(p, v, c, height) : POLYSET_NONE;
}

/* @from 0x0afc38
   PolySetFindTriangleWithHeight that also gives the leaf, NULL when the grid has none there; outside the
   whole set *cell is left alone. The next query can start from it (FindTriangleInRecord). */
uint16_t PolySetRecordAt(const PolySet *p, const Vec4 *v, float *height, const PolySetCell **cell)
{
    const PolySetCell *c;
    int r = FindLeaf(p, v, &c);

    if (r == OUTSIDE)
        return POLYSET_NONE;
    *cell = r == FOUND ? c : NULL;
    return r == FOUND ? FirstIn(p, v, c, height) : POLYSET_NONE;
}

/* @from 0x0afebc
   The first polygon of one leaf that holds the point. */
uint16_t FindTriangleInRecord(const PolySet *p, const Vec4 *v, const PolySetCell **cell)
{
    return FirstIn(p, v, *cell, NULL);
}

/* @from 0x0aff7c
   The polygon that holds a point's x and z and is nearest to it in height, within 2000. */
uint16_t PolySetNearestAt(const PolySet *p, const Vec4 *v)
{
    const PolySetCell *c;

    return FindLeaf(p, v, &c) == FOUND ? NearestIn(p, v, c, NULL) : POLYSET_NONE;
}

/* @from 0x0b0234
   PolySetNearestAt that also gives the polygon's height at the point. */
uint16_t PolySetFindHeight(const PolySet *p, const Vec4 *v, float *height)
{
    const PolySetCell *c;

    return FindLeaf(p, v, &c) == FOUND ? NearestIn(p, v, c, height) : POLYSET_NONE;
}

/* @from 0x0b0500
   PolySetFindHeight that also gives the leaf, as PolySetRecordAt does. */
uint16_t PolySetNearestRecord(const PolySet *p, const Vec4 *v, float *height, const PolySetCell **cell)
{
    const PolySetCell *c;
    int r = FindLeaf(p, v, &c);

    if (r == OUTSIDE)
        return POLYSET_NONE;
    *cell = r == FOUND ? c : NULL;
    return r == FOUND ? NearestIn(p, v, c, height) : POLYSET_NONE;
}

/* @from 0x0b07d4
   The polygon of one leaf that holds the point and is nearest to it in height. */
uint16_t FindNearestTriangleInRecord(const PolySet *p, const Vec4 *v, const PolySetCell **cell)
{
    return NearestIn(p, v, *cell, NULL);
}

/* @from 0x0b0910
   Whether a point's x and z lie in a triangle or quad: in its box, and at most one unit outside each of
   its edges. */
int32_t TriangleHoldsPoint(const PolySet *p, const Vec4 *v, const uint16_t *id)
{
    const PolySetTri *t = &p->tris[*id];
    const uint16_t corner[4] = { t->i0, t->i1, t->i2, t->i3 };
    Vec3 vert[4];
    int n, i;

    if (v->x > t->maxx || v->x < t->minx || v->z > t->maxz || v->z < t->minz)
        return 0;
    n = t->i3 == 0xffff ? 3 : 4;
    for (i = 0; i < n; i++)
        vert[i] = p->verts[corner[i]];
    for (i = 0; i < n; i++) {
        Vec3 edge = v3_sub(vert[(i + 1) % n], vert[i]);
        float len, wx, wz;

        edge.y = 0.0f;
        len = v3_len(edge);
        wx = v->x - vert[i].x;
        wz = v->z - vert[i].z;
        if (1.0f < (edge.z * wx - edge.x * wz) / len)
            return 0;
    }
    return 1;
}

/* The unit normal of a triangle. */
static Vec3 TriangleNormal(const PolySet *p, const PolySetTri *t)
{
    Vec3 v0 = p->verts[t->i0], v1 = p->verts[t->i1], v2 = p->verts[t->i2];

    return v3_norm(v3_cross(v3_sub(v2, v1), v3_sub(v1, v0)));
}

/* @from 0x0b0ae0
   The height of a polygon at a point's x and z: on a triangle's plane, or for a quad between the two cuts
   of the line through the point across it (by x or by z, the one the cuts lie further apart in). */
float TriangleHeightAt(const PolySet *p, const Vec4 *v, const PolySetTri *t)
{
    if (t->i3 == 0xffff) {
        Vec3 n = TriangleNormal(p, t);
        float d = v3_dot(n, v3_sub(v3_from4(*v), p->verts[t->i0]));

        return v->y - d / n.y;
    } else {
        Vec4 q[4];
        Vec4 cut[2] = { { 0 } };
        float dx, dz, s;

        q[0] = Vertex(p, t->i1);
        q[1] = Vertex(p, t->i2);
        q[2] = Vertex(p, t->i3);
        q[3] = Vertex(p, t->i0);
        CrossQuadAtPoint(p, v, q, cut);
        dx = cut[0].x - cut[1].x;
        if (dx < 0.0f)
            dx = -dx;
        dz = cut[0].z - cut[1].z;
        if (dz < 0.0f)
            dz = -dz;
        if (dz < dx)
            s = (v->x - cut[0].x) / (cut[1].x - cut[0].x);
        else
            s = (v->z - cut[0].z) / (cut[1].z - cut[0].z);
        return cut[0].y + s * (cut[1].y - cut[0].y);
    }
}

/* @from 0x0b0d98
   The unit normal of a triangle, or of a quad at a point: a quad need not be flat, so its normal is taken
   from the two lines through the point across it. For no polygon it is straight up (the original looks
   past the end of the list there). */
Vec4 PolySetGetNormal(const PolySet *p, const Vec4 *v, const uint16_t *id)
{
    const PolySetTri *t = &p->tris[*id];

    if (*id >= p->triCount)
        return v4_make(0.0f, 1.0f, 0.0f, 0.0f);
    if (t->i3 == 0xffff)
        return v4_from3(TriangleNormal(p, t), 0.0f);
    else {
        Vec4 q[5];                      /* the first corner once more at the end */
        Vec4 along[2] = { { 0 } }, across[2] = { { 0 } };

        q[0] = Vertex(p, t->i0);
        q[1] = Vertex(p, t->i1);
        q[2] = Vertex(p, t->i2);
        q[3] = Vertex(p, t->i3);
        q[4] = Vertex(p, t->i0);
        CrossQuadAtPoint(p, v, q, along);
        CrossQuadAtPoint(p, v, q + 1, across);
        return v4_from3(v3_norm(v3_cross(v3_sub(v3_from4(across[1]), v3_from4(across[0])),
                                         v3_sub(v3_from4(along[1]), v3_from4(along[0])))), 0.0f);
    }
}

/* @from 0x0b1084
   Draws a line through a point across a quad, running with the sides q[0] q[1] and q[2] q[3], and gives
   where it cuts the other two sides: out[0] on q[2] q[1], out[1] on q[3] q[0]. The line goes through the
   point where the two sides, made longer, meet; when they are near parallel it runs along the first
   side. A cut that does not exist is left as it was, and so are those after it. */
void CrossQuadAtPoint(const PolySet *p, const Vec4 *v, const Vec4 *q, Vec4 *out)
{
    float ex, ez, wx, wz, num, t, a, b;
    float px, pz, dx, dz;

    (void)p;
    ex = q[3].x - q[2].x;
    ez = q[3].z - q[2].z;
    a = q[0].z - q[1].z;
    b = q[1].x - q[0].x;
    t = a * ex + b * ez;
    if ((t < 0.0f ? -t : t) < 100.0f) {
        px = v->x;
        pz = v->z;
        dx = q[0].x - q[1].x;
        dz = q[0].z - q[1].z;
    } else {
        wx = q[1].x - q[2].x;
        wz = q[1].z - q[2].z;
        num = a * wx + b * wz;
        t = num / t;
        px = q[2].x + t * ex;
        pz = q[2].z + t * ez;
        dx = v->x - px;
        dz = v->z - pz;
    }

    ex = q[1].x - q[2].x;
    ez = q[1].z - q[2].z;
    b = -dx;
    t = dz * ex + b * ez;
    if (t == 0.0f)
        return;
    wx = px - q[2].x;
    wz = pz - q[2].z;
    num = dz * wx + b * wz;
    t = num / t;
    out[0].x = q[2].x + t * ex;
    out[0].y = q[2].y + t * (q[1].y - q[2].y);
    out[0].z = q[2].z + t * ez;

    ex = q[0].x - q[3].x;
    ez = q[0].z - q[3].z;
    t = dz * ex + b * ez;
    if (t == 0.0f)
        return;
    wx = px - q[3].x;
    wz = pz - q[3].z;
    num = dz * wx + b * wz;
    t = num / t;
    out[1].x = q[3].x + t * ex;
    out[1].y = q[3].y + t * (q[0].y - q[3].y);
    out[1].z = q[3].z + t * ez;
}
