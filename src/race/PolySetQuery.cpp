/* The ground polygon set queries (retail 0x0af678 to 0x0b1270): one PolySet per collision
   surface (the road and the run-off area, see CourseAreas.cpp). A set holds a bounding box in
   x and z (+0..+24), an origin and a cell size (+32..+40), a grid of cells (+64) and per cell
   lists of triangles (+80 and +88). The set init (0x0af678) loads the header; the lookups
   (0x0af788 to 0x0b0500) walk the cells that a point's ray crosses, test the triangles of each
   cell (0x0b0910) and return the id of the triangle under the point, optionally with its height.
   0x0b07d4 and 0x0afebc work on one cell record; 0x0b0ae0 gives the height of a triangle at the
   point; 0x0b0d98 gives the normal of a triangle or quad cell; 0x0b1084 is the line across a quad
   used by 0x0b0d98 and 0x0b0ae0. */

typedef struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16))) Vec4;

struct Rec;
struct Cell;

struct Vec3 {
    float x, y, z;
};

/* 16 halfwords: the ids of a grid record's 4 by 4 sub-records or of its triangles, each less the
   record's base; the first of the sixteen (always 0) is not stored. */
struct Block {
    unsigned short id[16];
};

/* A polygon set in memory: its box, the size of its grid cell, and pointers into the data. The
   counts and lists come in the data's order (PolySetLoad). */
struct PolySet {
    Vec4 lo;
    Vec4 hi;
    Vec4 cell;
    int nA;
    const int *pA;
    const int *pB;
    int cellCount;
    Cell *cells;
    int vertCount;
    Vec3 *verts;
    int recCount;
    Rec *recs;
    int blockCount;
    Block *blocks;
    char pad92[4];
};

#define PF(T, p, off) (*(T *)((char *)(p) + (off)))

/* One triangle record of a set: 24 bytes. Vertex indices i0, i1, i2 and next (0xffff for a
   triangle, else the fourth vertex of a quad), then the box of the triangle in x and z. */
struct Cell {
    unsigned short i0, i1, i2, next;
    float minx, minz, maxx, maxz;
};

/* One record of the grid table (+80): two counts, the offset of a block of 16 halfwords in the
   block table (+88, 32 bytes per block) and the base id of the block's triangles. */
struct Rec {
    signed char n0;
    signed char n1;
    unsigned short idx;
    unsigned short base;
};

extern "C" {
Vec4 Vec3AddInl(const Vec4 &a, const Vec4 &b);
Vec4 Vec3SubInl(const Vec4 &a, const Vec4 &b);
Vec4 Vec3CrossInl(const Vec4 &a, const Vec4 &b);
/* The same two as C declares them: the result goes through the first pointer. */
Vec4 *Vec3AddTo(Vec4 *d, const Vec4 *a, const Vec4 *b) __asm__("Vec3AddInl");
Vec4 *Vec3SubTo(Vec4 *d, const Vec4 *a, const Vec4 *b) __asm__("Vec3SubInl");
float Vec3DotInl(const Vec4 &a, const Vec4 &b);
Vec4 Vec3NormalizeInl(const Vec4 &a);
float Vec3LengthInl(const Vec4 *a);
int TriangleHoldsPoint(PolySet *p, const Vec4 *v, const unsigned short *id);
float TriangleHeightAt(PolySet *p, const Vec4 *v, const Cell *c);
void CrossQuadAtPoint(const PolySet *p, const Vec4 *v, const Vec4 *q, Vec4 *out);
}

static inline float Abs(float x)
{
    return x < 0.0f ? -x : x;
}

static inline void SetPoint(Vec4 *p, float x, float y, float z)
{
    p->x = x;
    p->y = y;
    p->z = z;
    p->w = 1.0f;
}

/* The difference of two points, written out in line (Vec3SubInl is the called one). */
static inline Vec4 Diff(const Vec4 &a, const Vec4 &b)
{
    Vec4 r;
    SetPoint(&r, a.x - b.x, a.y - b.y, a.z - b.z);
    return r;
}

/* @draft 0x0af678 us PolySetLoad
   WHAT IT DOES: Loads a polygon set from its data block: the count, the cell list and the
   triangle table of the set, and the origin and cell size of its first record.
   Remaining difference: 45/68 words differ (was 49) with PolySet now a typed struct (lo, hi, cell vectors and the list pointers) written through its fields. sched1 gives the n load (insn 12, priority 68) and data+4 (insn 4, priority 69) in retail's order here but the final listing has the pointer in a1 (data dies in the add) where retail adds first and keeps the pointer in a3 with `addiu a2,a0,32` second; moving the n read before the add in the source changes nothing. */
void PolySetLoad(PolySet *p, void *data)
{
    char *a3 = (char *)data + 4;
    unsigned int n = *(unsigned int *)data;
    unsigned int m, k, g;
    char *v0;
    char *s0;
    Vec4 sum;

    p->pA = (const int *)a3;
    p->nA = n;
    a3 += n * 4;
    p->pB = (const int *)a3;
    a3 += n * 4;
    m = *(unsigned int *)a3;
    a3 += 4;
    p->verts = (Vec3 *)a3;
    p->vertCount = m;
    v0 = a3 + m * 12;
    k = *(unsigned int *)v0;
    a3 = v0 + 4;
    p->cells = (Cell *)a3;
    p->cellCount = k;
    s0 = a3 + k * 24;
    p->lo.x = *(float *)(s0 + 0);
    p->lo.y = *(float *)(s0 + 4);
    p->lo.z = *(float *)(s0 + 8);
    p->cell.x = *(float *)(s0 + 12);
    p->cell.y = *(float *)(s0 + 16);
    p->cell.z = *(float *)(s0 + 20);
    Vec3AddTo(&sum, &p->lo, &p->cell);
    p->hi = sum;
    g = *(unsigned int *)(s0 + 24);
    p->blockCount = g;
    p->blocks = (Block *)(s0 + 28);
    p->recCount = *(unsigned int *)(s0 + 28 + 32 * g);
    p->recs = (Rec *)(s0 + 28 + 32 * g + 4);
}

/* The point queries below all go down the grid in the same way: from the last record, each level
   cuts the cell in 4 by 4, finds the part the point is in and goes on to the record its id names,
   100 levels at most, until a record without sub-records (n0 is 0). The triangles are that
   record's list. */

/* @draft 0x0af788 us PolySetTriangleAt
   WHAT IT DOES: Returns the id of the first triangle of the set that holds a point's x and z, or
   0xffff when none does.
   Remaining difference: 568 against 572 bytes. Retail loads the 0xffff anew at each early
   exit (branch slots) and has a second copy of the epilogue after the box tests; here one register
   holds the constant from the entry on, every test branches to the one epilogue, and p, x and z
   sit in other registers. */
unsigned short PolySetTriangleAt(PolySet *p, const Vec4 *v)
{
    int node = p->recCount;
    float x, z;

    if (node <= 0)
        return 0xffff;
    x = v->x;
    if (x > p->hi.x)
        return 0xffff;
    if (x < p->lo.x)
        return 0xffff;
    z = v->z;
    if (z > p->hi.z)
        return 0xffff;
    if (z < p->lo.z)
        return 0xffff;

    /* Down the grid from its last record: each level is 4 by 4 of the next. */
    Vec4 org = p->lo;
    Vec4 size = p->cell;
    const Rec *r;
    const unsigned short *ids;
    int depth = 0;
    node--;
    do {
        r = p->recs + node;
        ids = p->blocks[r->idx].id;
        depth++;
        if (r->n0 == 0)
            break;
        size.x = size.x * 0.25f;
        size.z = size.z * 0.25f;
        int ix = (int)((x - org.x) / size.x);
        int iz = (int)((z - org.z) / size.z);
        org.x = org.x + size.x * (float)ix;
        org.z = org.z + size.z * (float)iz;
        int sub = ix + iz * 4;
        unsigned short base = r->base;
        int id;
        if (sub != 0)
            id = (ids[sub - 1] + base) & 0xffff;
        else
            id = base;
        node = (short)id;
        if (node < 0)
            return 0xffff;
    } while (depth < 100);
    for (int i = 0; i < r->n1; i++) {
        unsigned short base = r->base;
        int id;
        unsigned short sid;
        if (i != 0)
            id = (ids[i - 1] + base) & 0xffff;
        else
            id = base;
        sid = id;
        if (TriangleHoldsPoint(p, v, &sid))
            return sid;
    }
    return 0xffff;
}

/* @draft 0x0af9c4 us PolySetFindTriangleWithHeight
   WHAT IT DOES: PolySetTriangleAt that also gives the triangle's height at the point.
   Remaining difference: 624 against 628 bytes. Retail loads the 0xffff anew at each early
   exit (branch slots) and has a second copy of the epilogue after the box tests; here one register
   holds the constant from the entry on, every test branches to the one epilogue, and p, x and z
   sit in other registers. */
unsigned short PolySetFindTriangleWithHeight(PolySet *p, const Vec4 *v, float *height)
{
    int node = p->recCount;
    float x, z;

    if (node <= 0)
        return 0xffff;
    x = v->x;
    if (x > p->hi.x)
        return 0xffff;
    if (x < p->lo.x)
        return 0xffff;
    z = v->z;
    if (z > p->hi.z)
        return 0xffff;
    if (z < p->lo.z)
        return 0xffff;

    /* Down the grid from its last record: each level is 4 by 4 of the next. */
    Vec4 org = p->lo;
    Vec4 size = p->cell;
    const Rec *r;
    const unsigned short *ids;
    int depth = 0;
    node--;
    do {
        r = p->recs + node;
        ids = p->blocks[r->idx].id;
        depth++;
        if (r->n0 == 0)
            break;
        size.x = size.x * 0.25f;
        size.z = size.z * 0.25f;
        int ix = (int)((x - org.x) / size.x);
        int iz = (int)((z - org.z) / size.z);
        org.x = org.x + size.x * (float)ix;
        org.z = org.z + size.z * (float)iz;
        int sub = ix + iz * 4;
        unsigned short base = r->base;
        int id;
        if (sub != 0)
            id = (ids[sub - 1] + base) & 0xffff;
        else
            id = base;
        node = (short)id;
        if (node < 0)
            return 0xffff;
    } while (depth < 100);
    for (int i = 0; i < r->n1; i++) {
        unsigned short base = r->base;
        int id;
        unsigned short sid;
        if (i != 0)
            id = (ids[i - 1] + base) & 0xffff;
        else
            id = base;
        sid = id;
        if (TriangleHoldsPoint(p, v, &sid)) {
            *height = TriangleHeightAt(p, v, &p->cells[sid]);
            return sid;
        }
    }
    return 0xffff;
}

/* @draft 0x0afc38 us PolySetRecordAt
   WHAT IT DOES: PolySetFindTriangleWithHeight that also gives the grid record the triangle was found
   in, 0 when the grid has none there; the next query can start from it (FindTriangleInRecord).
   Remaining difference: 640 against 644 bytes. Retail loads the 0xffff anew at each early
   exit (branch slots) and has a second copy of the epilogue after the box tests; here one register
   holds the constant from the entry on, every test branches to the one epilogue, and p, x and z
   sit in other registers. */
unsigned short PolySetRecordAt(PolySet *p, const Vec4 *v, float *height, const Rec **rec)
{
    int node = p->recCount;
    float x, z;

    if (node <= 0)
        return 0xffff;
    x = v->x;
    if (x > p->hi.x)
        return 0xffff;
    if (x < p->lo.x)
        return 0xffff;
    z = v->z;
    if (z > p->hi.z)
        return 0xffff;
    if (z < p->lo.z)
        return 0xffff;

    /* Down the grid from its last record: each level is 4 by 4 of the next. */
    Vec4 org = p->lo;
    Vec4 size = p->cell;
    const Rec *r;
    const unsigned short *ids;
    int depth = 0;
    node--;
    do {
        r = p->recs + node;
        ids = p->blocks[r->idx].id;
        depth++;
        if (r->n0 == 0)
            break;
        size.x = size.x * 0.25f;
        size.z = size.z * 0.25f;
        int ix = (int)((x - org.x) / size.x);
        int iz = (int)((z - org.z) / size.z);
        org.x = org.x + size.x * (float)ix;
        org.z = org.z + size.z * (float)iz;
        int sub = ix + iz * 4;
        unsigned short base = r->base;
        int id;
        if (sub != 0)
            id = (ids[sub - 1] + base) & 0xffff;
        else
            id = base;
        node = (short)id;
        if (node < 0) {
            *rec = 0;
            return 0xffff;
        }
    } while (depth < 100);
    *rec = r;
    for (int i = 0; i < (*rec)->n1; i++) {
        unsigned short base = (*rec)->base;
        int id;
        unsigned short sid;
        if (i != 0)
            id = (ids[i - 1] + base) & 0xffff;
        else
            id = base;
        sid = id;
        if (TriangleHoldsPoint(p, v, &sid)) {
            *height = TriangleHeightAt(p, v, &p->cells[sid]);
            return sid;
        }
    }
    return 0xffff;
}

/* @implements 0x0afebc us _Z20FindTriangleInRecordP7PolySetPK4Vec4PPK3Rec
   WHAT IT DOES: Walks the triangles of one cell record and returns the first id whose triangle
   holds the point, or 0xffff for none.
   How it was matched (w81): the id is set in an if/else, so cse keeps rec->base and the id in
   separate registers (with `x = base` first, x outlives base and cse makes it the canonical
   register, losing retail's `move v0,v1`); there is no early return before the loop, so the
   loop-entry test exits to the one `return 0xffff` and the blez slot takes the block address;
   the id is an int masked with 0xffff, since an unsigned short assigned from a sum is narrowed
   to a HImode add whose subreg operand goes second (retail adds the element first). */
unsigned short FindTriangleInRecord(PolySet *p, const Vec4 *v, const Rec **recp)
{
    const Rec *rec = *recp;
    char *blk = PF(char *, p, 88) + 32 * rec->idx;
    int i = 0;
    unsigned short sid;

    for (; i < rec->n1; i++) {
        unsigned short base = rec->base;
        int x;
        if (i != 0)
            x = (((unsigned short *)blk)[i - 1] + base) & 0xffff;
        else
            x = base;
        sid = x;
        if (TriangleHoldsPoint(p, v, &sid))
            return sid;
        rec = *recp;
    }
    return 0xffff;
}

/* @draft 0x0aff7c us PolySetNearestAt
   WHAT IT DOES: Returns the id of the triangle that holds a point's x and z and is nearest to it in
   height, within 2000, or 0xffff when none is.
   Remaining difference: 692 against 696 bytes. Retail loads the 0xffff anew at each early
   exit (branch slots) and has a second copy of the epilogue after the box tests; here one register
   holds the constant from the entry on, every test branches to the one epilogue, and p, x and z
   sit in other registers. */
unsigned short PolySetNearestAt(PolySet *p, const Vec4 *v)
{
    int node = p->recCount;
    float x, z;

    if (node <= 0)
        return 0xffff;
    x = v->x;
    if (x > p->hi.x)
        return 0xffff;
    if (x < p->lo.x)
        return 0xffff;
    z = v->z;
    if (z > p->hi.z)
        return 0xffff;
    if (z < p->lo.z)
        return 0xffff;

    /* Down the grid from its last record: each level is 4 by 4 of the next. */
    Vec4 org = p->lo;
    Vec4 size = p->cell;
    const Rec *r;
    const unsigned short *ids;
    int depth = 0;
    node--;
    do {
        r = p->recs + node;
        ids = p->blocks[r->idx].id;
        depth++;
        if (r->n0 == 0)
            break;
        size.x = size.x * 0.25f;
        size.z = size.z * 0.25f;
        int ix = (int)((x - org.x) / size.x);
        int iz = (int)((z - org.z) / size.z);
        org.x = org.x + size.x * (float)ix;
        org.z = org.z + size.z * (float)iz;
        int sub = ix + iz * 4;
        unsigned short base = r->base;
        int id;
        if (sub != 0)
            id = (ids[sub - 1] + base) & 0xffff;
        else
            id = base;
        node = (short)id;
        if (node < 0)
            return 0xffff;
    } while (depth < 100);
    unsigned short best = 0xffff;
    float bestd = 2000.0f;
    for (int i = 0; i < r->n1; i++) {
        unsigned short base = r->base;
        int id;
        unsigned short sid;
        if (i != 0)
            id = (ids[i - 1] + base) & 0xffff;
        else
            id = base;
        sid = id;
        if (TriangleHoldsPoint(p, v, &sid)) {
            float d = TriangleHeightAt(p, v, &p->cells[sid]) - v->y;
            if (d < 0.0f)
                d = -d;
            if (d < bestd) {
                bestd = d;
                best = sid;
            }
        }
    }
    return best;
}

/* @draft 0x0b0234 us PolySetFindHeight
   WHAT IT DOES: PolySetNearestAt that also gives the triangle's height at the point.
   Remaining difference: 712 against 716 bytes. Retail loads the 0xffff anew at each early
   exit (branch slots) and has a second copy of the epilogue after the box tests; here one register
   holds the constant from the entry on, every test branches to the one epilogue, and p, x and z
   sit in other registers. */
unsigned short PolySetFindHeight(PolySet *p, const Vec4 *v, float *height)
{
    int node = p->recCount;
    float x, z;

    if (node <= 0)
        return 0xffff;
    x = v->x;
    if (x > p->hi.x)
        return 0xffff;
    if (x < p->lo.x)
        return 0xffff;
    z = v->z;
    if (z > p->hi.z)
        return 0xffff;
    if (z < p->lo.z)
        return 0xffff;

    /* Down the grid from its last record: each level is 4 by 4 of the next. */
    Vec4 org = p->lo;
    Vec4 size = p->cell;
    const Rec *r;
    const unsigned short *ids;
    int depth = 0;
    node--;
    do {
        r = p->recs + node;
        ids = p->blocks[r->idx].id;
        depth++;
        if (r->n0 == 0)
            break;
        size.x = size.x * 0.25f;
        size.z = size.z * 0.25f;
        int ix = (int)((x - org.x) / size.x);
        int iz = (int)((z - org.z) / size.z);
        org.x = org.x + size.x * (float)ix;
        org.z = org.z + size.z * (float)iz;
        int sub = ix + iz * 4;
        unsigned short base = r->base;
        int id;
        if (sub != 0)
            id = (ids[sub - 1] + base) & 0xffff;
        else
            id = base;
        node = (short)id;
        if (node < 0)
            return 0xffff;
    } while (depth < 100);
    unsigned short best = 0xffff;
    float bestd = 2000.0f;
    for (int i = 0; i < r->n1; i++) {
        unsigned short base = r->base;
        int id;
        unsigned short sid;
        if (i != 0)
            id = (ids[i - 1] + base) & 0xffff;
        else
            id = base;
        sid = id;
        if (TriangleHoldsPoint(p, v, &sid)) {
            float y = TriangleHeightAt(p, v, &p->cells[sid]);
            float d = y - v->y;
            if (d < 0.0f)
                d = -d;
            if (d < bestd) {
                bestd = d;
                best = sid;
                *height = y;
            }
        }
    }
    return best;
}

/* @draft 0x0b0500 us PolySetNearestRecord
   WHAT IT DOES: PolySetFindHeight that also gives the grid record the triangle was found in,
   0 when the grid has none there; the next query can start from it (FindNearestTriangleInRecord).
   Remaining difference: 720 against 724 bytes. Retail loads the 0xffff anew at each early
   exit (branch slots) and has a second copy of the epilogue after the box tests; here one register
   holds the constant from the entry on, every test branches to the one epilogue, and p, x and z
   sit in other registers. */
unsigned short PolySetNearestRecord(PolySet *p, const Vec4 *v, float *height, const Rec **rec)
{
    int node = p->recCount;
    float x, z;

    if (node <= 0)
        return 0xffff;
    x = v->x;
    if (x > p->hi.x)
        return 0xffff;
    if (x < p->lo.x)
        return 0xffff;
    z = v->z;
    if (z > p->hi.z)
        return 0xffff;
    if (z < p->lo.z)
        return 0xffff;

    /* Down the grid from its last record: each level is 4 by 4 of the next. */
    Vec4 org = p->lo;
    Vec4 size = p->cell;
    const Rec *r;
    const unsigned short *ids;
    int depth = 0;
    node--;
    do {
        r = p->recs + node;
        ids = p->blocks[r->idx].id;
        depth++;
        if (r->n0 == 0)
            break;
        size.x = size.x * 0.25f;
        size.z = size.z * 0.25f;
        int ix = (int)((x - org.x) / size.x);
        int iz = (int)((z - org.z) / size.z);
        org.x = org.x + size.x * (float)ix;
        org.z = org.z + size.z * (float)iz;
        int sub = ix + iz * 4;
        unsigned short base = r->base;
        int id;
        if (sub != 0)
            id = (ids[sub - 1] + base) & 0xffff;
        else
            id = base;
        node = (short)id;
        if (node < 0) {
            *rec = 0;
            return 0xffff;
        }
    } while (depth < 100);
    *rec = r;
    unsigned short best = 0xffff;
    float bestd = 2000.0f;
    for (int i = 0; i < r->n1; i++) {
        unsigned short base = r->base;
        int id;
        unsigned short sid;
        if (i != 0)
            id = (ids[i - 1] + base) & 0xffff;
        else
            id = base;
        sid = id;
        if (TriangleHoldsPoint(p, v, &sid)) {
            float y = TriangleHeightAt(p, v, &p->cells[sid]);
            float d = y - v->y;
            if (d < 0.0f)
                d = -d;
            if (d < bestd) {
                bestd = d;
                best = sid;
                *height = y;
            }
        }
    }
    return best;
}

/* @implements 0x0b07d4 us _Z27FindNearestTriangleInRecordP7PolySetPK4Vec4PPK3Rec
   WHAT IT DOES: Walks the triangles of one cell record (the ids are the record's base plus
   running deltas from the cell's table); each triangle that holds the point is tested by
   the height of its plane, and the one nearest the point's y (within 2000 units) is returned,
   or 0xffff for none.
   Matched (w81) by the same three points as FindTriangleInRecord: the id set in an if/else, an int id
   masked with 0xffff, and no early return before the loop. */
unsigned short FindNearestTriangleInRecord(PolySet *p, const Vec4 *v, const Rec **recp)
{
    const Rec *rec = *recp;
    char *blk = PF(char *, p, 88) + 32 * rec->idx;
    unsigned short best = 0xffff;
    float bestd = 2000.0f;
    int i = 0;

    for (; i < rec->n1; i++) {
        unsigned short base = rec->base;
        int x;
        unsigned short sid;
        if (i != 0)
            x = (((unsigned short *)blk)[i - 1] + base) & 0xffff;
        else
            x = base;
        sid = x;
        if (TriangleHoldsPoint(p, v, &sid)) {
            float d = TriangleHeightAt(p, v, (const Cell *)(PF(const char *, p, 64) + 24 * (unsigned int)sid)) - v->y;
            if (d < 0.0f)
                d = -d;
            if (d < bestd) {
                bestd = d;
                best = sid;
            }
        }
        rec = *recp;
    }
    return best;
}

/* @draft 0x0b0910 us TriangleHoldsPoint
   WHAT IT DOES: Tests whether a point lies inside one triangle (or quad) of the set and returns
   1 when it does: the point must be inside the cell's box and on the inner side of every edge
   within one unit of the edge's length.
   The point-minus-vertex difference lives in a third Vec4 (retail's frame is 144, its x and z
   stored at sp+80/88), the vertex table pointer is read inside the copy loop (hoisted to the
   preheader) and the box tests put the point's coordinate first.
   Remaining difference: 13 words in the edge loop: retail loads vert[i].z after the store of
   w.x (and v->z before it); here sched1 hoists vert[i].z above the store. Reaching vert[i]
   through const Vec4 *a = &vert[i] changes nothing. */
int TriangleHoldsPoint(PolySet *p, const Vec4 *v, const unsigned short *id)
{
    const Cell *c = (const Cell *)(PF(const char *, p, 64) + 24 * (unsigned int)*id);
    Vec4 vert[4];
    Vec4 edge;
    Vec4 w;
    int n, i, k;

    if (v->x > c->maxx)
        return 0;
    if (v->x < c->minx)
        return 0;
    if (v->z > c->maxz)
        return 0;
    if (v->z < c->minz)
        return 0;

    n = (c->next == 0xffff) ? 3 : 4;
    for (k = 0; k < n; k++) {
        unsigned short idx = ((const unsigned short *)c)[k];
        const float *vt = PF(const float *, p, 72);
        ((float *)&vert[k])[0] = vt[3 * idx + 0];
        ((float *)&vert[k])[1] = vt[3 * idx + 1];
        ((float *)&vert[k])[2] = vt[3 * idx + 2];
    }
    for (i = 0; i < n; i++) {
        int j = (i + 1) % n;
        float len, d;
        Vec3SubTo(&edge, &vert[j], &vert[i]);
        edge.y = 0.0f;
        len = Vec3LengthInl(&edge);
        w.x = v->x - vert[i].x;
        w.z = v->z - vert[i].z;
        d = (edge.z * w.x - edge.x * w.z) / len;
        if (1.0f < d)
            return 0;
    }
    return 1;
}

/* @implements 0x0b0ae0 us TriangleHeightAt
   WHAT IT DOES: Returns the height of a triangle of the set at a point's x and z: on its plane, or
   for a quad between the two cuts of the line through the point across it (by x or by z, the one
   the cuts lie further apart in).
   entry: the set, the point, the triangle's record; exit: the height */
float TriangleHeightAt(PolySet *p, const Vec4 *v, const Cell *c)
{
    if (c->next == 0xffff) {
        Vec4 v0, v1, v2;

        v0.x = p->verts[c->i0].x;
        v0.y = p->verts[c->i0].y;
        v0.z = p->verts[c->i0].z;
        v1.x = p->verts[c->i1].x;
        v1.y = p->verts[c->i1].y;
        v1.z = p->verts[c->i1].z;
        v2.x = p->verts[c->i2].x;
        v2.y = p->verts[c->i2].y;
        v2.z = p->verts[c->i2].z;
        Vec4 n = Vec3NormalizeInl(Vec3CrossInl(Vec3SubInl(v2, v1), Diff(v1, v0)));
        float d = Vec3DotInl(n, Vec3SubInl(*v, v0));
        return v->y - d / n.y;
    } else {
        Vec4 q[4];
        Vec4 cut[2];

        q[0].x = p->verts[c->i1].x;
        q[0].y = p->verts[c->i1].y;
        q[0].z = p->verts[c->i1].z;
        q[1].x = p->verts[c->i2].x;
        q[1].y = p->verts[c->i2].y;
        q[1].z = p->verts[c->i2].z;
        q[2].x = p->verts[c->next].x;
        q[2].y = p->verts[c->next].y;
        q[2].z = p->verts[c->next].z;
        q[3].x = p->verts[c->i0].x;
        q[3].y = p->verts[c->i0].y;
        q[3].z = p->verts[c->i0].z;
        CrossQuadAtPoint(p, v, q, cut);
        float dx = cut[0].x - cut[1].x;
        if (dx < 0.0f)
            dx = -dx;
        float dz = cut[0].z - cut[1].z;
        if (dz < 0.0f)
            dz = -dz;
        float t;
        if (dz < dx)
            t = (v->x - cut[0].x) / (cut[1].x - cut[0].x);
        else
            t = (v->z - cut[0].z) / (cut[1].z - cut[0].z);
        return cut[0].y + t * (cut[1].y - cut[0].y);
    }
}

/* @draft 0x0b0d98 us PolySetGetNormal
   WHAT IT DOES: Returns the unit normal of a triangle of the set, or of a quad at a point: a quad
   need not be flat, so its normal is taken from the two lines through the point across it.
   entry: the set, the point, the triangle's id; exit: the normal
   Remaining difference: 2 of 187 words: the load and store of q[1].z use $f0 in retail, $f1 here. */
Vec4 PolySetGetNormal(PolySet *p, const Vec4 *v, unsigned short *id)
{
    const Cell *c = &p->cells[*id];

    if (c->next == 0xffff) {
        Vec4 v0, v1, v2;

        SetPoint(&v0, p->verts[c->i0].x, p->verts[c->i0].y, p->verts[c->i0].z);
        SetPoint(&v1, p->verts[c->i1].x, p->verts[c->i1].y, p->verts[c->i1].z);
        SetPoint(&v2, p->verts[c->i2].x, p->verts[c->i2].y, p->verts[c->i2].z);
        return Vec3NormalizeInl(Vec3CrossInl(Vec3SubInl(v2, v1), Diff(v1, v0)));
    } else {
        Vec4 q[5];
        Vec4 along[2], across[2];

        q[0].x = p->verts[c->i0].x;
        q[0].y = p->verts[c->i0].y;
        q[0].z = p->verts[c->i0].z;
        q[1].x = p->verts[c->i1].x;
        q[1].y = p->verts[c->i1].y;
        q[1].z = p->verts[c->i1].z;
        q[2].x = p->verts[c->i2].x;
        q[2].y = p->verts[c->i2].y;
        q[2].z = p->verts[c->i2].z;
        q[3].x = p->verts[c->next].x;
        q[3].y = p->verts[c->next].y;
        q[3].z = p->verts[c->next].z;
        q[4].x = p->verts[c->i0].x;
        q[4].y = p->verts[c->i0].y;
        q[4].z = p->verts[c->i0].z;
        CrossQuadAtPoint(p, v, &q[0], along);
        CrossQuadAtPoint(p, v, &q[1], across);
        return Vec3NormalizeInl(Vec3CrossInl(Vec3SubInl(across[1], across[0]), Diff(along[1], along[0])));
    }
}

/* @draft 0x0b1084 us CrossQuadAtPoint
   WHAT IT DOES: Draws a line through a point across a quad, running with the sides q[0] q[1] and
   q[2] q[3], and gives where it cuts the other two sides.
   HOW: the line goes through the point where the two sides, made longer, meet; when they are near
   parallel it goes through the point along the first side. x and z decide, y is interpolated.
   entry: the point and the quad's corners; exit: out[0] on q[2] q[1], out[1] on q[3] q[0]; a cut
   that does not exist (parallel lines) is left as it was, and so are those after it
   Remaining difference: 81 of 123 words, same size, from the first eight loads on: their order and
   the float registers. */
void CrossQuadAtPoint(const PolySet *, const Vec4 *v, const Vec4 *q, Vec4 *out)
{
    const float &x2 = q[2].x, &y2 = q[2].y, &z2 = q[2].z;
    const float &x3 = q[3].x, &y3 = q[3].y, &z3 = q[3].z;
    const float &x1 = q[1].x, &y1 = q[1].y, &z1 = q[1].z;
    const float &x0 = q[0].x, &y0 = q[0].y, &z0 = q[0].z;
    float a = z0 - z1;
    float b = x1 - x0;
    float den = a * (x3 - x2) + b * (z3 - z2);
    float px, pz, dx, dz;

    if (Abs(den) < 100.0f) {
        px = v->x;
        pz = v->z;
        dx = x0 - x1;
        dz = z0 - z1;
    } else {
        float t = (a * (x1 - x2) + b * (z1 - z2)) / den;
        px = x2 + t * (x3 - x2);
        pz = z2 + t * (z3 - z2);
        dx = v->x - px;
        dz = v->z - pz;
    }
    a = dz;
    b = -dx;
    {
        float ex = x1 - x2;
        float ez = z1 - z2;
        float side = a * ex + b * ez;
        if (side == 0.0f)
            return;
        float t = (a * (px - x2) + b * (pz - z2)) / side;
        out[0].x = x2 + t * ex;
        out[0].y = y2 + t * (y1 - y2);
        out[0].z = z2 + t * ez;
    }
    {
        float ex = x0 - x3;
        float ez = z0 - z3;
        float side = a * ex + b * ez;
        if (side == 0.0f)
            return;
        float t = (a * (px - x3) + b * (pz - z3)) / side;
        out[1].x = x3 + t * ex;
        out[1].y = y3 + t * (y0 - y3);
        out[1].z = z3 + t * ez;
    }
}
