/* Track and car geometry helpers (retail 0x0b1270 to 0x0b6754, an object file with unwind
   information). Two-dimensional points, projections onto a direction, cross products and the
   signed side tests used by the course code. Operations write their result through a pointer
   argument or return it by value, as the retail code does. */

struct Vec2 {
    float x, y;
};

static inline Vec2 operator-(const Vec2 &a, const Vec2 &b)
{
    Vec2 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}

static inline Vec2 operator-(const Vec2 &v)
{
    Vec2 r;
    r.x = -v.x;
    r.y = -v.y;
    return r;
}

static inline Vec2 operator+(const Vec2 &a, const Vec2 &b)
{
    Vec2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

static inline Vec2 operator*(float s, const Vec2 &v)
{
    Vec2 r;
    r.x = s * v.x;
    r.y = s * v.y;
    return r;
}

static inline Vec2 operator/(const Vec2 &v, float s)
{
    return (1.0f / s) * v;
}

static inline void operator+=(Vec2 &a, const Vec2 &b)
{
    a.x = a.x + b.x;
    a.y = a.y + b.y;
}

static inline void operator*=(Vec2 &v, float s)
{
    v.x = v.x * s;
    v.y = v.y * s;
}

static inline float Dot(const Vec2 &a, const Vec2 &b)
{
    return a.x * b.x + a.y * b.y;
}

static inline float Length(const Vec2 &v)
{
    return __builtin_sqrtf(v.x * v.x + v.y * v.y);
}

/* The point-pointer forms of the operators. Each is one more function that returns a Vec2 by
   value, and so one more 16-byte stack slot in the caller: an assignment `v = Diff(..)` goes
   through three slots, `v = Normalize(..)` through four (read off the copies in 0x0b1270). */
static inline Vec2 Diff(const Vec2 *a, const Vec2 *b)
{
    return *a - *b;
}

static inline Vec2 Sum(const Vec2 *a, const Vec2 *b)
{
    return *a + *b;
}

static inline Vec2 Negate(const Vec2 *v)
{
    return -*v;
}

static inline Vec2 Normalize(const Vec2 *v)
{
    return *v / Length(*v);
}

/* @implements 0x0b1270 us EdgeUnitNormal
   WHAT IT DOES: Returns the unit normal of the edge from the first point to the second, on the
   side the third point lies: the edge turned a quarter and scaled by the cross product of the two
   edges from the first point, then normalised unless its length is zero.
   entry: the edge's two ends and the point; exit: the normal */
Vec2 EdgeUnitNormal(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    Vec2 ab, ac, n;

    ab = Diff(b, a);
    ac = Diff(c, a);
    float side = ab.x * ac.y - ab.y * ac.x;
    n.x = -ab.y * side;
    n.y = ab.x * side;
    if (Length(n) != 0.0f)
        n = Normalize(&n);
    return n;
}

/* @implements 0x0b1400 us ProjectOnNormal
   WHAT IT DOES: Projects the vector from the first point to the third onto a unit direction (the
   edge normal of 0x0b1270) and returns the projection as a vector.
   The other two difference vectors are formed as in 0x0b17ac and never used: their code is dead,
   and only their stack slots are left in retail's 112-byte frame.
   entry: the edge's two ends, the point and the direction; exit: the projection */
Vec2 ProjectOnNormal(const Vec2 *a, const Vec2 *b, const Vec2 *c, const Vec2 *dir)
{
    Vec2 ab, ac, bc, proj;

    ab = Diff(b, a);
    ac = Diff(c, a);
    bc = Diff(c, b);
    proj = Dot(ac, *dir) * *dir;
    return proj;
}

/* @implements 0x0b1470 us VectorFromEdge
   WHAT IT DOES: Returns the shortest vector from an edge to a point: the projection of the point
   on the edge's normal when its foot lies on the edge, otherwise the vector from the end the foot
   lies beyond.
   HOW: the foot is told from the lengths: the edge plus the projection against the vectors from
   either end to the point.
   entry: the edge's two ends and the point; exit: the vector */
extern "C" Vec2 VectorFromEdge(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    Vec2 ab, ac, bc, n, r, foot;

    ab = Diff(b, a);
    ac = Diff(c, a);
    bc = Diff(c, b);
    float side = ab.x * ac.y - ab.y * ac.x;
    n.x = -ab.y * side;
    n.y = ab.x * side;
    if (Length(n) != 0.0f)
        n = Normalize(&n);
    r = Dot(ac, n) * n;
    foot = Sum(&ab, &r);
    if (Length(ac) > Length(foot))
        r = bc;
    else if (Length(bc) > Length(foot))
        r = ac;
    return r;
}

/* @implements 0x0b17ac us VectorFromLine
   WHAT IT DOES: Returns the vector from the line through the first two points to the third,
   perpendicular to the line: the third point's offset projected on the edge's unit normal.
   entry: the line's two points and the point; exit: the vector */
Vec2 VectorFromLine(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    Vec2 ab, ac, bc, n, proj;

    ab = Diff(b, a);
    ac = Diff(c, a);
    bc = Diff(c, b);
    float side = ab.x * ac.y - ab.y * ac.x;
    n.x = -ab.y * side;
    n.y = ab.x * side;
    if (Length(n) != 0.0f)
        n = Normalize(&n);
    proj = Dot(ac, n) * n;
    return proj;
}

/* An angle in radians, passed by value in an integer register. */
union Angle {
    float a;
};

extern "C" {
float Atan2Poly(float x, float z);
Angle *WrapAngleSplitTurn(Angle *a);
void Rotate2D(Angle a, float *x, float *y);
}

/* @draft 0x0b1988 us IsOutsideEdgeSpan
   WHAT IT DOES: Forms the vectors from the first point to the second and to the third, turns
   both by the negated heading of the first (the second point's vector), and returns whether the
   third's x is negative or the second's x is less than the third's.
   entry: the three points; exit: 1 or 0
   Remaining difference: 13 of 60 words, the first block only: retail loads the first point into
   $f3/$f4 after the others and stores each vector as soon as it is formed; here the loads of the
   first point take $f4/$f5 and the stores wait. Same size, frame and code after it. */
int IsOutsideEdgeSpan(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    Vec2 p = Diff(b, a);
    Vec2 q = Diff(c, a);
    float ang = -Atan2Poly(p.y, p.x);
    Angle t1;
    t1.a = ang;
    WrapAngleSplitTurn(&t1);
    Rotate2D(t1, &p.x, &p.y);
    Angle t2;
    t2.a = ang;
    WrapAngleSplitTurn(&t2);
    Rotate2D(t2, &q.x, &q.y);
    if (q.x < 0.0f)
        return 1;
    if (p.x < q.x)
        return 1;
    return 0;
}

/* @implements 0x0b1a78 us IsOutsideVectorSpan
   WHAT IT DOES: Turns both points by the negated heading of the first point (its angle about
   the origin, wrapped and applied as a rotation to each), then returns whether the second point
   lies at a negative x, or the first's x is less than the second's.
   WrapAngleSplitTurn returns its argument; with that prototype v0 stays live across the call as in retail. */
int IsOutsideVectorSpan(const Vec2 *a, const Vec2 *b)
{
    Vec2 p = *a;
    Vec2 q = *b;
    float ang = -Atan2Poly(a->y, a->x);
    Angle t1;
    t1.a = ang;
    WrapAngleSplitTurn(&t1);
    Rotate2D(t1, &p.x, &p.y);
    Angle t2;
    t2.a = ang;
    WrapAngleSplitTurn(&t2);
    Rotate2D(t2, &q.x, &q.y);
    if (q.x < 0.0f)
        return 1;
    if (p.x < q.x)
        return 1;
    return 0;
}

static inline float Cross(Vec2 a, Vec2 b)
{
    return a.x * b.y - a.y * b.x;
}

/* @implements 0x0b1b28 us TriangleCross2D
   WHAT IT DOES: Returns the z component of the cross product of the vectors from the first
   point to the second and to the third point. */
float TriangleCross2D(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    return Cross(Diff(b, a), Diff(c, a));
}

/* A point or a direction on the ground as a Vec4: x and z, y is zero, w is 1. */
struct Vec4 {
    float x, y, z, w;
};

/* A car's outline seen from above: the vertex count, the centre of its bounding circle, the
   circle's radius and the vertices. */
struct Outline {
    int n;
    float cx, cz, r;
    Vec2 v[12];
};

/* A car's hit state (CHit in CarBuffer.cpp): the wall edges near it, how many, how many of them
   are the course's own, and the car's outline. An edge points at the first of its two vertices in
   the wall's vertex run, so the neighbouring edges start one vertex further on and one back. */
struct PlaneList {
    unsigned short count;
    unsigned short polyCount;
    Outline *outline;
    Vec2 *edge[64];
};

/* @implements 0x0b1ba8 us SelectOutline
   WHAT IT DOES: Gives the hit state one of the hit model's two outlines: the first when the flag's
   low bit is set, otherwise the second. */
void SelectOutline(PlaneList *o, Outline *model, int first)
{
    if ((first ^ 1) & 1)
        model++;
    o->outline = model;
}

extern "C" {
extern char g_wallHit;
int FindPolygonsAndAddedWalls(void *wallHit, Vec2 **found, Vec4 *pos, int max, int *nPoly)
    __asm__("_ZN3Map7WallHit12CManagerBase25FindPolygonsAndAddedWallsEPPvP4Vec4iPi");
}

/* @draft 0x0b1bc0 us _Z13CollectPlanesP9PlaneListiff
   WHAT IT DOES: Fills the list with the wall edges near a point: the search of the wall hit
   manager, then every edge whose vertices satisfy x0 == x1 and z0 == z1 (no length) is taken out
   and the later ones moved down.
   entry: the list, the most edges to take, the point's x and z; exit: the number of edges
   The count is read from the list each time, as in retail.
   Remaining difference: 29 of 67 words, one cause: reorg. Retail's test of the second coordinate
   is a plain bc1f with the index step after the branch; here the step goes into its slot (bc1fl). */
int CollectPlanes(PlaneList *o, int max, float x, float z)
{
    Vec4 pos;
    int nPoly;

    pos.x = x;
    pos.y = 0.0f;
    pos.z = z;
    o->count = FindPolygonsAndAddedWalls(&g_wallHit, o->edge, &pos, max, &nPoly);
    o->polyCount = nPoly;
    int i = 0;
    while (i < o->count) {
        const Vec2 *e = o->edge[i];
        if (e[0].x == e[1].x && e[0].y == e[1].y) {
            for (int k = i; k < o->count - 1; k++)
                o->edge[k] = o->edge[k + 1];
            o->count--;
        } else {
            i++;
        }
    }
    return o->count;
}

/* @draft 0x0b1ccc us NearestEdgeVector
   WHAT IT DOES: Finds the vector from a point to the nearest edge of the list, 50000 at most.
   entry: the list and the point; exit: the vector as (x, 0, z, 1), or (50000, 0, 50000, 1) when
   no edge is that near; returns 1 when one is
   Remaining difference: 4 of 116 words: at the call in the loop retail stores the vector's z from
   the delay slot, here the store goes before the call and the load of z one place earlier. */
int NearestEdgeVector(const PlaneList *o, const Vec4 *pos, Vec4 *out)
{
    Vec2 a, b, p, d, nearest;
    int found = 0;
    float best = 50000.0f;

    p.x = pos->x;
    p.y = pos->z;
    nearest.x = 50000.0f;
    nearest.y = 50000.0f;
    for (int i = 0; i < o->count; i++) {
        const Vec2 *e = o->edge[i];
        a.x = e[0].x;
        a.y = e[0].y;
        b.x = e[1].x;
        b.y = e[1].y;
        d = VectorFromEdge(&a, &b, &p);
        if (best <= Length(d))
            continue;
        best = Length(d);
        nearest = Negate(&d);
        found = 1;
    }
    out->x = nearest.x;
    out->y = 0.0f;
    out->z = nearest.y;
    out->w = 1.0f;
    return found;
}

/* @draft 0x0b1e9c us FindNearestEdge
   WHAT IT DOES: The search of 0x0b1ccc that also gives the nearest edge's two ends.
   entry: the list and the point; exit: the vector, and the two ends when an edge was found, all
   as (x, 0, z, 1); returns 1 when one was found
   Remaining difference: 17 of 143 words: the same slot of the call as 0x0b1ccc, and in the copy of
   the edge's ends retail loads both floats through the reloaded edge pointer in $v0 before it
   stores, where here the pointer is in $v1 and the stores come between the loads. */
int FindNearestEdge(const PlaneList *o, const Vec4 *pos, Vec4 *out, Vec4 *end0, Vec4 *end1)
{
    Vec2 a, b, p, d, nearest;
    int found = 0;
    int nearestEdge = 0;
    float best = 50000.0f;

    p.x = pos->x;
    p.y = pos->z;
    nearest.x = 50000.0f;
    nearest.y = 50000.0f;
    for (int i = 0; i < o->count; i++) {
        const Vec2 *e = o->edge[i];
        a.x = e[0].x;
        a.y = e[0].y;
        b.x = e[1].x;
        b.y = e[1].y;
        d = VectorFromEdge(&a, &b, &p);
        if (best <= Length(d))
            continue;
        best = Length(d);
        nearest = Negate(&d);
        found = 1;
        nearestEdge = i;
    }
    out->x = nearest.x;
    out->y = 0.0f;
    out->z = nearest.y;
    out->w = 1.0f;
    if (found == 1) {
        const Vec2 *e = o->edge[nearestEdge];
        end0->x = e[0].x;
        end0->y = 0.0f;
        end0->z = e[0].y;
        end0->w = 1.0f;
        end1->x = e[1].x;
        end1->y = 0.0f;
        end1->z = e[1].y;
        end1->w = 1.0f;
    }
    return found;
}

extern "C" {
int FindWallSlide(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec2 *out, float margin);
}

/* @implements 0x0b20d8 us SlideAlongWalls
   WHAT IT DOES: FindWallSlide with the correction given as (x, 0, z, 1).
   entry: the edges, the move's start and end, the margin; exit: as FindWallSlide */
extern "C" int SlideAlongWalls(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec4 *out, float margin)
{
    Vec2 t;
    int found = FindWallSlide(o, from, to, &t, margin);

    out->x = t.x;
    out->y = 0.0f;
    out->z = t.y;
    out->w = 1.0f;
    return found;
}

extern "C" {
float Atan2PolyUnchecked(float y, float x);
float CosPolyReduced(float a);
}

static inline float Abs(float x)
{
    return x < 0.0f ? -x : x;
}

/* Turns a vector by an angle, wrapped first. */
static inline void Turn(Vec2 *v, float ang)
{
    Angle t;
    t.a = ang;
    WrapAngleSplitTurn(&t);
    Rotate2D(t, &v->x, &v->y);
}

/* @draft 0x0b2120 us FindWallSlide
   WHAT IT DOES: Finds how far a move that runs through the walls has to be put back, and lets it
   slide along the wall. The part of the move beyond the farthest crossed edge, pushed on by a
   margin, comes first; the part of that along the edge is then given back, unless the neighbouring
   edge turns inwards and is crossed by the slide, which is then cut short at it.
   HOW: side[2], side[3] are the edge's two ends against the line of the move and side[0], side[1]
   the move's two ends against the edge; each pair on one side means no crossing.
   entry: the edges, the move's start and end, the margin
   exit: *out the correction; returns 1 when an edge was crossed
   Remaining difference: 2260 against 2272 bytes, 263 of 568 words; cause not worked out. */
extern "C" int FindWallSlide(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec2 *out,
                             float margin)
{
    float side[4], depth[2], same[2];
    Vec2 dir, d, best, p1, p0;
    int found = 0;
    int bestEdge = 0;
    float bestLen = 0.0f;

    p1.x = to->x;
    p1.y = to->z;
    p0.x = from->x;
    p0.y = from->z;
    best.x = 0.0f;
    best.y = 0.0f;
    for (int i = 0; i < o->count; i++) {
        const Vec2 *e = o->edge[i];
        side[2] = (p1.x - p0.x) * (e[0].y - p1.y) + (p1.y - p0.y) * (p1.x - e[0].x);
        side[3] = (p1.x - p0.x) * (e[1].y - p1.y) + (p1.y - p0.y) * (p1.x - e[1].x);
        same[0] = side[2] * side[3];
        if (same[0] > 0.0f)
            continue;
        side[0] = (e[0].x - e[1].x) * (p1.y - e[0].y) + (e[0].y - e[1].y) * (e[0].x - p1.x);
        side[1] = (e[0].x - e[1].x) * (p0.y - e[0].y) + (e[0].y - e[1].y) * (e[0].x - p0.x);
        same[1] = side[0] * side[1];
        if (same[1] > 0.0f)
            continue;
        depth[0] = Abs(side[0]);
        depth[1] = Abs(side[1]);
        if (depth[0] == 0.0f && depth[1] == 0.0f) {
            if (p1.x == p0.x) {
                side[0] = e[0].y - p1.y;
                side[1] = e[1].y - p1.y;
                if (side[0] < side[1]) {
                    d.x = e[0].x - p1.x;
                    d.y = side[0];
                } else {
                    d.x = e[1].x - p1.x;
                    d.y = side[0];
                }
            } else {
                side[0] = e[0].x - p1.x;
                side[1] = e[1].x - p1.x;
                if (side[0] < side[1]) {
                    d.x = side[0];
                    d.y = e[0].y - p1.y;
                } else {
                    d.x = side[0];
                    d.y = e[1].y - p1.y;
                }
            }
        } else {
            float part = depth[1] / (depth[0] + depth[1]);
            d.x = (p1.x - p0.x) * part;
            d.y = (p1.y - p0.y) * part;
        }
        if (bestLen < Length(d)) {
            bestLen = Length(d);
            best = d;
            best = Normalize(&best);
            best *= margin;
            best += d;
            found = 1;
            bestEdge = i;
        }
    }
    *out = best;
    if (found != 0) {
        Vec2 push;
        const Vec2 *e = o->edge[bestEdge];

        dir.x = e[1].x - e[0].x;
        dir.y = e[1].y - e[0].y;
        float edgeAng = Atan2Poly(dir.y, dir.x);
        float back = -edgeAng;
        d = Negate(out);
        float ang = -Atan2Poly(d.y, d.x);
        float len = Length(d);
        Angle turn;
        turn.a = ang - back;
        WrapAngleSplitTurn(&turn);
        if (turn.a < 0.0f)
            turn.a = -turn.a;

        /* The slide along the edge, with the margin off it. */
        best.x = len * CosPolyReduced(turn.a);
        best.y = 0.0f;
        Turn(&best, edgeAng);
        push.x = 0.0f;
        push.y = margin;
        Turn(&push, edgeAng);
        best += push;

        /* The neighbouring edge on the side of the slide, and its angle to this one. */
        float bend;
        if (turn.a < 1.5707963705062866f) {
            e++;
            d.x = e[1].x - e[0].x;
            d.y = e[1].y - e[0].y;
            bend = -Atan2Poly(d.y, d.x) - back;
        } else {
            e--;
            d.x = e[1].x - e[0].x;
            d.y = e[1].y - e[0].y;
            bend = back + Atan2Poly(d.y, d.x);
        }
        const float pi = 3.1415927410125732f;
        Angle corner;
        corner.a = bend;
        WrapAngleSplitTurn(&corner);
        if (corner.a < -1.5717964172363281f)
            corner.a = corner.a + pi;
        if (corner.a > 1.5717964172363281f)
            corner.a = corner.a - pi;
        if (corner.a < 0.0f) {
            p1.x = from->x + out->x;
            p1.y = from->z + out->y;
            p0.x = p1.x + best.x;
            p0.y = p1.y + best.y;
            side[2] = (p1.x - p0.x) * (e[0].y - p1.y) + (p1.y - p0.y) * (p1.x - e[0].x);
            side[3] = (p1.x - p0.x) * (e[1].y - p1.y) + (p1.y - p0.y) * (p1.x - e[1].x);
            same[0] = side[2] * side[3];
            side[0] = (e[0].x - e[1].x) * (p1.y - e[0].y) + (e[0].y - e[1].y) * (e[0].x - p1.x);
            side[1] = (e[0].x - e[1].x) * (p0.y - e[0].y) + (e[0].y - e[1].y) * (e[0].x - p0.x);
            same[1] = side[0] * side[1];
            if (same[0] <= 0.0f && same[1] <= 0.0f) {
                depth[0] = Abs(side[0]);
                depth[1] = Abs(side[1]);
                float part = depth[0] / (depth[0] + depth[1]);
                best *= part;
                push = Negate(&best);
                push = Normalize(&push);
                push *= margin;
                best += push;
            }
        }
        *out += best;
    }
    return found;
}

/* @draft 0x0b2a00 us WalkSegmentAgainstPlanes
   WHAT IT DOES: Finds how far a move that runs through the walls has to be put back: the longest
   part of the move beyond an edge it crosses, pushed on by 5 units.
   HOW: the crossing test of 0x0b2120.
   entry: the edges, the move's start and end
   exit: out the correction as (x, 0, z), normal the crossed edge's normal as (x, 0, z, 1) when
   one was crossed; returns 1 then
   Remaining difference: same size, 289 of 326 words; cause not worked out. */
extern "C" int WalkSegmentAgainstPlanes(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec4 *out,
                                        Vec4 *normal)
{
    float side[4], depth[2], same[2];
    Vec2 dir, d, best, p1, p0;
    int found = 0;
    int bestEdge = 0;
    float bestLen = 0.0f;

    p1.x = to->x;
    p1.y = to->z;
    p0.x = from->x;
    p0.y = from->z;
    best.x = 0.0f;
    best.y = 0.0f;
    for (int i = 0; i < o->count; i++) {
        const Vec2 *e = o->edge[i];
        side[2] = (p1.x - p0.x) * (e[0].y - p1.y) + (p1.y - p0.y) * (p1.x - e[0].x);
        side[3] = (p1.x - p0.x) * (e[1].y - p1.y) + (p1.y - p0.y) * (p1.x - e[1].x);
        same[0] = side[2] * side[3];
        if (same[0] > 0.0f)
            continue;
        side[0] = (e[0].x - e[1].x) * (p1.y - e[0].y) + (e[0].y - e[1].y) * (e[0].x - p1.x);
        side[1] = (e[0].x - e[1].x) * (p0.y - e[0].y) + (e[0].y - e[1].y) * (e[0].x - p0.x);
        same[1] = side[0] * side[1];
        if (same[1] > 0.0f)
            continue;
        depth[0] = Abs(side[0]);
        depth[1] = Abs(side[1]);
        if (depth[0] == 0.0f && depth[1] == 0.0f) {
            if (p1.x == p0.x) {
                side[0] = e[0].y - p1.y;
                side[1] = e[1].y - p1.y;
                if (side[0] < side[1]) {
                    d.x = e[0].x - p1.x;
                    d.y = side[0];
                } else {
                    d.x = e[1].x - p1.x;
                    d.y = side[0];
                }
            } else {
                side[0] = e[0].x - p1.x;
                side[1] = e[1].x - p1.x;
                if (side[0] < side[1]) {
                    d.x = side[0];
                    d.y = e[0].y - p1.y;
                } else {
                    d.x = side[0];
                    d.y = e[1].y - p1.y;
                }
            }
        } else {
            float part = depth[1] / (depth[0] + depth[1]);
            d.x = (p1.x - p0.x) * part;
            d.y = (p1.y - p0.y) * part;
        }
        if (bestLen < Length(d)) {
            bestLen = Length(d);
            best = d;
            best = Normalize(&best);
            best *= 5.0f;
            best += d;
            found = 1;
            bestEdge = i;
        }
    }
    out->x = best.x;
    out->y = 0.0f;
    out->z = best.y;
    if (found == 1) {
        const Vec2 *e = o->edge[bestEdge];
        dir.x = e[1].x - e[0].x;
        dir.y = e[1].y - e[0].y;
        dir = Normalize(&dir);
        float edgeAng = Atan2PolyUnchecked(dir.y, dir.x);
        d.x = 0.0f;
        d.y = 1.0f;
        Turn(&d, edgeAng);
        normal->x = d.x;
        normal->y = 0.0f;
        normal->z = d.y;
        normal->w = 1.0f;
    }
    return found;
}

/* A Vec4 by index. */
struct V4 {
    float a[4];
};

/* The height query of the course areas, reached through the map manager. */
struct CourseAreas2 {
    float CourseAreas8f_0e2944(float x, float y, float z);
};
struct MapMgr2 {
    CourseAreas2 *Areas() { return &m12240; }
    char m0[12240];
    CourseAreas2 m12240;
};
extern MapMgr2 g_mapManager;

/* TriangleCross2D as f_0b2f18 calls it: a declaration the compiler has not analysed, so the call is
   not a pure-function libcall block (whose REG_EQUAL note would give each argument pseudo a
   second use and keep loop.c from substituting it into the argument register). */
float f_0b1b28_call(const Vec2 *a, const Vec2 *b, const Vec2 *c) __asm__("_Z8f_0b1b28PK4Vec2S1_S1_");

/* The rotation helper used all over the body: wrap the angle, then rotate (x, y) by it.
   The angle temporary is reached through a pointer (as an inlined member call's this would
   be): t itself is a register local turned into ADDRESSOF, which never gets a pseudo as a call
   argument, but the pointer is a pseudo, so cse1 hands WrapAngleSplitTurn that pointer and loop.c hoists
   it out of loops (retail's addiu s2,sp,2120 before the outline loop, move a0,s2 inside). */
static inline void Rot(float ang, float *x, float *y)
{
    Angle t;
    Angle *p = &t;
    p->a = ang;
    WrapAngleSplitTurn(p);
    Rotate2D(t, x, y);
}

struct PVec {
    float x, y, z, w;
};

#define SQ3(a, b, c) ((a) * (a) + (b) * (b) + (c) * (c))

/* Sweep the outline vertices (from the A to the B arrays) across the edge ep: for every vertex
   path that crosses the edge, form the overshoot, and keep the longest one, pushed on by ten
   units. */
#define SWEEP_EDGE(ep, JJ, TRACK, LBL)                                                         \
    {                                                                                       \
        float ex = (ep)[0] - (ep)[2];                                                       \
        float ey = (ep)[1] - (ep)[3];                                                       \
        short k;                                                                            \
        for (k = 0; k < o->outline->n; k++) {                                                    \
            float *ep = &pts[JJ].x;                                                         \
            {                                                                               \
                dA = ex * (Ay[k] - (ep)[1]) + ey * ((ep)[0] - Ax[k]);                          \
                dB = ex * (By[k] - (ep)[1]) + ey * ((ep)[0] - Bx[k]);                          \
                pA = dA * dB;                                                      \
                if (pA > 0.0f)                                                           \
                    continue;                                                  \
                sA = (Ax[k] - Bx[k]) * ((ep)[1] - Ay[k]) + (Ay[k] - By[k]) * (Ax[k] - (ep)[0]);            \
                sB = (Ax[k] - Bx[k]) * ((ep)[3] - Ay[k]) + (Ay[k] - By[k]) * (Ax[k] - (ep)[2]);            \
                pB = sA * sB;                                                      \
                if (pB > 0.0f)                                                           \
                    continue;                                                  \
                aA = dA < 0.0f ? -dA : dA;                                      \
                aB = dB < 0.0f ? -dB : dB;                                      \
                if (aA == 0.0f && aB == 0.0f) {                                       \
                    if (Ax[k] == Bx[k]) {                                                         \
                        dA = (ep)[1] - Ay[k];                                               \
                        dB = (ep)[3] - Ay[k];                                               \
                        if (dA < dB) {                                                \
                            V1808.y = dA;                                                \
                            V1808.x = (ep)[0] - Ax[k];                                         \
                        } else {                                                            \
                            V1808.y = dB;                                                \
                            V1808.x = (ep)[2] - Ax[k];                                         \
                        }                                                                   \
                    } else {                                                                \
                        dA = (ep)[0] - Ax[k];                                               \
                        dB = (ep)[2] - Ax[k];                                               \
                        if (dA < dB)                                                  \
                            V1808.y = (ep)[1] - Ay[k];                                         \
                        else                                                                \
                            V1808.y = (ep)[3] - Ay[k];                                         \
                        V1808.x = dA;                                                    \
                    }                                                                       \
                } else {                                                                    \
                    float fr = aB / (aA + aB);                                     \
                    float vx = (Ax[k] - Bx[k]) * fr, vy = (Ay[k] - By[k]) * fr;    \
                    V1808.x = vx;                                                  \
                    V1808.y = vy;                                                  \
                }                                                                           \
                if (best < __builtin_sqrtf(V1808.x * V1808.x + V1808.y * V1808.y)) {        \
                    best = __builtin_sqrtf(V1808.x * V1808.x + V1808.y * V1808.y);          \
                    V1824 = V1808;                                                          \
                    float il = 1.0f / __builtin_sqrtf(V1824.x * V1824.x + V1824.y * V1824.y); \
                    V2048.y = il * V1824.y;                                                 \
                    V2048.x = il * V1824.x;                                                 \
                    V1824 = V2048;                                                          \
                    V1840 = V2048;                                                          \
                    V2016 = V2048;                                                          \
                    float uy = V1824.y * eps;                                             \
                    float ux = V1824.x * eps;                                             \
                    V1824.x = ux + V1808.x;                                                 \
                    V1824.y = uy + V1808.y;                                                 \
                    V2032 = V2048;                                                          \
                    if (TRACK) {                                                            \
                        bestEdge = (unsigned short)i;                                       \
                        bestVert = (unsigned short)k;                                       \
                        w.a[0] = V1808.x;                                                   \
                        w.a[2] = V1808.y;                                                   \
                    }                                                                       \
                }                                                                           \
            }                                                                               \
        }                                                                                   \
    }

struct Flag {
    unsigned short v;
    Flag() {}
};

/* @draft 0x0b2f18 us PushOutlineFromWalls
   WHAT IT DOES: Moves a car outline (the shape at the list's offset 4: a bounding circle and up
   to sixteen vertices) from the position Q to the position P (the orientations are the two
   float arguments) against the wall edges of the list, and reports how it was blocked. Edges
   are first culled in a frame turned along the motion; the vertices of the outline at both
   ends are swept across the surviving edges, the longest overshoot (pushed on by ten units)
   becomes the first correction. The corrected outline is then tested against the remaining
   edges for a vertex bisector contact (result 2) and for edges that cut into the outline
   (result 3). The corrections add up into the first output (x, height, z), the second output
   gets the final slide along the contact edge (height from the course areas), and the
   remaining outputs get the contact vertex angle, a speed, the edge direction and the edge's
   two end points. Returns 0 (no contact) to 3.
   DRAFT: complete transcription of every path; size 14,200 vs 14,328 bytes. Proven so far
   (each matches retail's code at that point): flags is an array of a class with an empty
   constructor (Flag), declared after result = 0 and before Qp, which gives retail's empty
   127-step-32 loop and keeps the frame offsets; every loop indexes the edge points as Vec2
   pts[128] through short jj = i * 2, storing through a float pointer (retail's separate
   &pts + jj*8 base) and reading pts[jj] / pts[jj + 1]; the edge loops of the sweep and of the
   second look, the later sweep (from istart), and the two later edge loops (the count loop and the seg loop, whose seg copy is
   field by field as in retail's lwc1/swc1), are for loops with "if (flags[i].v) continue;",
   whose continue prediction (56%) makes bb-reorder chain the increment first and put the bodies
   out of line as in retail. All 117 calls now come in retail's order. The first correction's bounds are single
   expressions (xlo = -(o->outline->r + sqrtf(..)), xhi = sqrtf(len) + r + sqrtf(..)): the r operand
   stays a MEM through the shape pointer loaded before the sqrt, so retail reloads o->outline only once
   (after len), and so are the later bounds and radius sums; the second cull loop has retail's while guard. Inner loops whose tests skip to
   the next element are for loops with continue (not goto to the increment), which gives
   retail's out-of-line placement of the code after the first test. Open: retail keeps hitAny in memory (spilled) and hoists the angle addresses and the
   constant 1 out of the first cull loop; the block with TriangleCross2D at retail 0x1e78 is still
   placed differently (resolved: it was the seg loop). The seg loop's edge ends ea and eb are
   written at each use (retail recomputes (s2 + 1) % 2 per use). Register choice and scheduling
   still differ throughout.
   One-cycle diagnosis, count-loop body: retail re-forms ep after the inner loop (addu s1,t2,s1)
   with base addressing (addiu t2,sp,496); a per-use ep gives offset addressing (496(a0)), so ep
   is a pointer variable and the re-forming is reload rematerialising it under pressure. Retail
   also spills hitAny (2284) where this keeps it in s6.
   Count-loop inner k loop (retail 0x2434..0x24d0): ep is re-formed as the k loop's first
   statement. cse1 gives the in-loop &pts[jj0] its own pseudo, so gcse does not load-PRE
   ep[0]/ep[1] against the pre-loop ex/ey loads; loop.c hoists the address and it survives as
   retail's move a0,v0, giving retail's bottom-tested loop with ep reloaded at each use. (With
   one ep, gcse PREs those loads into the latch: beqzl exit, latch reloads, j back.) Reading
   ex/ey as pts[jj0] - pts[jj0 + 1] also stops the PRE but gives offset addressing (496(v0))
   where retail has base addressing. The k loop reads o->outline->n in its test and in the modulus
   (no local n): gcse replaces the fully redundant in-loop loads with copies of the reaching
   register, which are retail's move a1,v1 / move t0,v1 and the in-loop move a1,t0. Still
   different here (the block after the k loop re-forms ep, as retail's addu s1,t2,s1):
   after the loop retail computes both V464 differences into $f0/$f1 and copies them to the
   argument registers, where this computes x straight into $f13.
   The second look's xi selection is an == else-if chain (V464.y == 0, then V480.y == 0): the
   FP tests against 0 get no prediction (50/50), so bb-reorder follows the RTL fallthrough and
   keeps xi = V464.x inline with the rest of the chain out of line, as retail does.
   The scratch array tt is retail's three arrays (four side values, two depths, two products)
   packed in one; retail also leaves a hole of two angle slots after the first outline loop.
   The second look's k loop re-forms ep as its first statement (retail's move s4,v0 copy,
   ep reloaded from it); TriangleCross2D is called through a declaration the compiler has not marked
   pure, so &ep[2] is formed in the loop as retail's addiu a2,s4,8 (a pure call's libcall note
   gives the argument a second use, and loop.c then hoists and spills it). Size now matches.
   The cull loops write their flag through a local holding 1 (unsigned short out = 1): the 1 is
   then set before the element address, cse cannot fold it into the sh (no nonzero-constant
   store on MIPS), so its register lives two luids and loop.c finds it worth hoisting (retail's
   li s5,1 / s2 / s4 before each cull loop). Folded straight into the store it lives one luid
   and the movable test (threshold ~64 against 91 insns) rejects it.
   The second look reads o->edge[i] into a local before adding the side offset: the address insns
   then feed the load directly (lifetime 2), so loop.c leaves i*4 and o + i*4 in the k loop as
   retail does; with the side arithmetic between them they were hoisted, strength-reduced in
   the outer loop and spilled (frame 2416). Frame now 2400 as retail.
   Open: global register choice.
   Retail also reads a stale vector in the slide's second box (V1808 is the leftover of the
   last cull iteration); that is kept here as in retail. */
extern "C" int PushOutlineFromWalls(PlaneList *o, const Vec4 *P, const Vec4 *Q, Vec4 *push, Vec4 *slide,
                                    float *outAng, float *outSpd, Vec4 *edgeDir, float fx, float fy,
                                    Vec4 *end0, Vec4 *end1)
{
#define V448 (*(Vec2 *)&v448)
#define V464 (*(Vec2 *)&v464)
#define V480 (*(Vec2 *)&v480)
    float tt[12];
#define dA tt[0]
#define dB tt[1]
#define sA tt[2]
#define sB tt[3]
#define aA tt[4]
#define aB tt[5]
#define pA tt[8]
#define pB tt[9]
    V4 w;
    float Ax[16], Ay[16], Bx[16], By[16], Cx[16], Cy[16];
    PVec v448, v464, v480;
    Vec2 pts[128];
    unsigned int bestEdge;
    int bestVert, result, hitAny, side;
    float best, bestLen2, ang, xlo, xhi, yhi, ylo, rad, zero, ang2, xi;
    short i, k;
    unsigned short cnt;

    float eps = 10.0f;
    w.a[0] = 0.0f;
    w.a[1] = 0.0f;
    w.a[2] = 0.0f;
    w.a[3] = 0.0f;
    bestEdge = 0xffff;
    bestVert = 0xffff;
    result = 0;
    Flag flags[128];
    PVec v_Qp;
#define Qp (*(Vec2 *)&v_Qp)
    PVec v_Pp;
#define Pp (*(Vec2 *)&v_Pp)
    PVec v_V1808;
#define V1808 (*(Vec2 *)&v_V1808)
    PVec v1824;
#define V1824 (*(Vec2 *)&v1824)
    PVec v_V1840;
#define V1840 (*(Vec2 *)&v_V1840)
    PVec v_V1856;
#define V1856 (*(Vec2 *)&v_V1856)
    PVec v_V1872;
#define V1872 (*(Vec2 *)&v_V1872)
    PVec v_V1888;
#define V1888 (*(Vec2 *)&v_V1888)
    PVec v_V1904;
#define V1904 (*(Vec2 *)&v_V1904)
    Vec4 seg;
    PVec v_V1936;
#define V1936 (*(Vec2 *)&v_V1936)
    V4 D, acc;
    PVec v_V1984;
#define V1984 (*(Vec2 *)&v_V1984)
    PVec v_V2000;
#define V2000 (*(Vec2 *)&v_V2000)
    PVec v_V2016;
#define V2016 (*(Vec2 *)&v_V2016)
    PVec v_V2032;
#define V2032 (*(Vec2 *)&v_V2032)
    PVec v_V2048;
#define V2048 (*(Vec2 *)&v_V2048)
    V4 v2064, v2080, v2096;
    push->x = 0.0f;
    push->y = 0.0f;
    push->z = 0.0f;
    push->w = 0.0f;
    slide->x = 0.0f;
    slide->y = 0.0f;
    slide->z = 0.0f;
    slide->w = 0.0f;
    hitAny = 0;
    *outAng = 0.0f;
    *outSpd = 0.0f;
    if (o->count == 0)
        return 0;

    /* Frame along the motion, and the outline's reach. */
    Qp.x = Q->x;
    Qp.y = Q->z;
    Pp.x = P->x;
    Pp.y = P->z;
    V1872.x = Pp.x - Qp.x;
    V1872.y = Pp.y - Qp.y;
    V1808 = V1872;
    V1840 = V1872;
    V1856 = V1872;
    ang = -Atan2Poly(V1808.y, V1808.x);
    rad = o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz);
    xlo = -rad;
    xhi = __builtin_sqrtf(V1808.x * V1808.x + V1808.y * V1808.y) - xlo;
    yhi = rad;
    ylo = xlo;

    /* Cull the edges: flag 1 = outside the box around the motion. */
    i = 0;
    while (i < o->count) {
        Vec4 *e = (Vec4 *)o->edge[i];
        short jj = i * 2;
        float *ep = &pts[jj].x;
        float ex0 = e->x, ey0 = e->y;
        ep[0] = ex0;
        ep[1] = ey0;
        V1808 = pts[jj];
        V1808.x = V1808.x - Qp.x;
        V1808.y = V1808.y - Qp.y;
        Rot(ang, &V1808.x, &V1808.y);
        float ew0 = e->w, ez0 = e->z;
        ep[3] = ew0;
        ep[2] = ez0;
        V1824 = pts[jj + 1];
        V1824.x = V1824.x - Qp.x;
        V1824.y = V1824.y - Qp.y;
        Rot(ang, &V1824.x, &V1824.y);
        short j = i;
        i = i + 1;
        unsigned short out = 1;
        flags[j].v = out;
        if (V1808.x < xlo && V1824.x < xlo)
            continue;
        if (xhi < V1808.x && xhi < V1824.x)
            continue;
        if (yhi < V1808.y && yhi < V1824.y)
            continue;
        if (V1808.y < ylo && V1824.y < ylo)
            continue;
        hitAny = 1;
        flags[j].v = 0;
    }
    if (!hitAny)
        return 0;

    /* The outline at the start (A, turned by fy) and at the end (B, turned by fx). */
    best = 0.0f;
    V1824.x = 0.0f;
    V1824.y = 0.0f;
    i = 0;
    if (o->outline->n > 0) {
        do {
            V448 = o->outline->v[i];
            Rot(-fy, &V448.x, &V448.y);
            V448.x = V448.x + Q->x;
            V448.y = V448.y + Q->z;
            Ax[i] = V448.x;
            Ay[i] = V448.y;
            V448 = o->outline->v[i];
            Rot(-fx, &V448.x, &V448.y);
            V448.x = V448.x + P->x;
            V448.y = V448.y + P->z;
            Bx[i] = V448.x;
            By[i] = V448.y;
            i = i + 1;
        } while (i < o->outline->n);
    }

    /* Sweep the outline across every surviving edge. */
    for (i = 0; i < o->count; i++) {
        if (flags[i].v != 0)
            continue;
        short jj = i * 2;
        float *ep = &pts[jj].x;
        SWEEP_EDGE(ep, jj, 1, sw1)
    }

    /* First correction. */
    V1888 = Pp;
    push->x = V1824.x;
    push->z = V1824.y;
    if (bestEdge != 0xffff) {
        V1888.x = V1888.x + V1824.x;
        V1888.y = V1888.y + V1824.y;
        result = 1;
        i = 0;
        if (o->outline->n > 0) {
            do {
                Bx[i] = Bx[i] + V1824.x;
                By[i] = By[i] + V1824.y;
                i = i + 1;
            } while (i < o->outline->n);
        }
        V1840.x = V1888.x - Qp.x;
        V1840.y = V1888.y - Qp.y;
        V1808 = V1840;
        V1872 = V1840;
        V1856 = V1840;
        ang = -Atan2Poly(V1808.y, V1808.x);
        xlo = -(o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz));
        xhi = __builtin_sqrtf(V1808.x * V1808.x + V1808.y * V1808.y) + o->outline->r
              + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz);
        yhi = o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz);
        ylo = -(o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz));
        i = 0;
        while (i < o->count) {
            short jj = i * 2;
            V1808 = pts[jj];
            V1808.x = V1808.x - Qp.x;
            V1808.y = V1808.y - Qp.y;
            Rot(ang, &V1808.x, &V1808.y);
            V1824 = pts[jj + 1];
            V1824.x = V1824.x - Qp.x;
            V1824.y = V1824.y - Qp.y;
            Rot(ang, &V1824.x, &V1824.y);
            short j = i;
            i = i + 1;
            unsigned short out = 1;
            flags[j].v = out;
            if (V1808.x < xlo && V1824.x < xlo)
                continue;
            if (xhi < V1808.x && xhi < V1824.x)
                continue;
            if (yhi < V1808.y && yhi < V1824.y)
                continue;
            if (V1808.y < ylo && V1824.y < ylo)
                continue;
            flags[j].v = 0;
        }
    }

    /* Second look: the outline after the first correction against the vertex contacts. */
    i = 0;
    if (o->outline->n > 0) {
        do {
            Cx[i] = Bx[i];
            Cy[i] = By[i];
            i = i + 1;
        } while (i < o->outline->n);
    }
    zero = 0.0f;
    V1872.x = zero;
    V1872.y = zero;
    bestLen2 = zero;
    ang2 = zero;
    for (i = 0; i < o->count; i++) {
        if (flags[i].v != 0)
            continue;
            {
                short jj = i * 2;
                float *ep = &pts[jj].x;
                float ex = ep[0] - ep[2];
                float ey = ep[1] - ep[3];
                for (k = 0; k < o->outline->n; k++) {
                    float *ep = &pts[jj].x;
                    {
                        short k1 = (k + 1) % o->outline->n;
                        float c0x = Cx[k], c0y = Cy[k], c1x = Cx[k1], c1y = Cy[k1];
                        dA = ex * (c0y - ep[1]) + ey * (ep[0] - c0x);
                        dB = ex * (c1y - ep[1]) + ey * (ep[0] - c1x);
                        pA = dA * dB;
                        if (pA > 0.0f)
                            continue;
                        sA = (c0x - c1x) * (ep[1] - c0y) + (c0y - c1y) * (c0x - ep[0]);
                        sB = (c0x - c1x) * (ep[3] - c0y) + (c0y - c1y) * (c0x - ep[2]);
                        pB = sA * sB;
                        if (pB > 0.0f)
                            continue;
                        V464.x = c0x;
                        V464.y = c0y;
                        side = 1;
                        V480.x = Cx[k1];
                        V480.y = Cy[k1];
                        if (!(f_0b1b28_call(&V464, &V480, (const Vec2 *)&ep[2]) > 0.0f))
                            side = 0;
                        {
                            Vec4 *eg = (Vec4 *)o->edge[i];
                            Vec2 *vv = (Vec2 *)((char *)eg + 8 * (side ^ 1));
                            side = side ^ 1;
                            float ax = vv[1].x - vv[0].x, ay = vv[1].y - vv[0].y;
                            V448.x = ax;
                            V448.y = ay;
                            float bx = vv[-1].x - vv[0].x, by = vv[-1].y - vv[0].y;
                            V1808.x = bx;
                            V1808.y = by;
                            Vec2 *rv = &((Vec2 *)pts)[2 * i + side];
                            float cy = Cy[k] - rv->y, cx = Cx[k] - rv->x;
                            V464.y = cy;
                            V464.x = cx;
                            float dy = Cy[k1] - rv->y, dx = Cx[k1] - rv->x;
                            V1904.x = V448.x + V1808.x;
                            V1904.y = V448.y + V1808.y;
                            V480.y = dy;
                            V480.x = dx;
                            V1840 = V1904;
                            V1824 = V1904;
                            V1856 = V1904;
                            ang = -Atan2Poly(V1824.y, V1824.x);
                            Rot(ang, &V464.x, &V464.y);
                            Rot(ang, &V480.x, &V480.y);
                            if (V464.y * V480.y > 0.0f)
                                continue;
                            if (V464.y == 0.0f)
                                xi = V464.x;
                            else if (V480.y == 0.0f)
                                xi = V480.x;
                            else
                                xi = V464.x - V464.y * ((V480.x - V464.x) / (V480.y - V464.y));
                            V1840.x = Pp.x - Qp.x;
                            V1840.y = Pp.y - Qp.y;
                            V1856 = V1840;
                            V1904 = V1840;
                            float l1 = __builtin_sqrtf(V1904.x * V1904.x + V1904.y * V1904.y);
                            float t2x = Cx[k] - Ax[k], t2y = Cy[k] - Ay[k];
                            V1904.x = t2x;
                            V1904.y = t2y;
                            float l2 = __builtin_sqrtf(V1904.x * V1904.x + V1904.y * V1904.y);
                            short k2 = (k + 1) % o->outline->n;
                            float t3x = Cx[k2] - Ax[k2], t3y = Cy[k2] - Ay[k2];
                            V1904.x = t3x;
                            V1904.y = t3y;
                            float l3 = __builtin_sqrtf(V1904.x * V1904.x + V1904.y * V1904.y);
                            (void)l1;
                            (void)l2;
                            (void)l3;
                            if (2314.81494140625f < xi)
                                continue;
                            if (xi <= bestLen2)
                                continue;
                            bestEdge = (unsigned short)i;
                            bestLen2 = xi;
                            if (side != 0) {
                                int a;
                                for (a = 0; a < o->count; a++) {
                                    Vec4 *q = (Vec4 *)o->edge[a];
                                    if (vv->x == q->x) {
                                        if (vv->y == q->y)
                                            bestEdge = (unsigned short)a;
                                    }
                                }
                            }
                            ang2 = ang;
                            V1872.x = -(xi + eps);
                            V1872.y = 0.0f;
                            bestVert = (unsigned short)k;
                            Rot(-ang, &V1872.x, &V1872.y);
                        }
                    }
                }
            }
    }
    if (bestLen2 != 0.0f) {
        result = 2;
        V1824.y = 0.0f;
        V1824.x = eps;
        Rot(-ang2, &V1824.x, &V1824.y);
        push->x = push->x + V1872.x;
        push->z = push->z + V1872.y;
        w.a[0] = w.a[0] + (V1872.x + V1824.x);
        w.a[2] = w.a[2] + (V1872.y + V1824.y);
    }

    /* Third look: the outline after the second correction, against the edge boxes. */
    if (result != 0) {
        V1888.x = V1888.x + V1872.x;
        V1888.y = V1888.y + V1872.y;
        i = 0;
        if (o->outline->n > 0) {
            do {
                Bx[i] = Bx[i] + V1872.x;
                By[i] = By[i] + V1872.y;
                i = i + 1;
            } while (i < o->outline->n);
        }
        xlo = V1888.x - (o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz));
        xhi = V1888.x + o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz);
        yhi = V1888.y + o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz);
        ylo = V1888.y - (o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz));
        cnt = o->count;
        if (cnt != 0) {
            i = 0;
            do {
                Vec4 *e = (Vec4 *)o->edge[i];
                short jj = i * 2;
                float *ep = &pts[jj].x;
                float ex0 = e->x, ey0 = e->y;
                ep[0] = ex0;
                ep[1] = ey0;
                float ew0 = e->w, ez0 = e->z;
                ep[3] = ew0;
                ep[2] = ez0;
                short j = i;
                i = i + 1;
                unsigned short out = 1;
                flags[j].v = out;
                if (e->x < xlo && e->z < xlo)
                    continue;
                if (xhi < e->x && xhi < e->z)
                    continue;
                if (yhi < e->y && yhi < e->w)
                    continue;
                if (e->y < ylo && e->w < ylo)
                    continue;
                flags[j].v = 0;
            } while (i < cnt);
            for (i = 0; i < o->count; i++) {
                if (flags[i].v != 0)
                    continue;
                    {
                        short jj0 = i * 2;
                        float *ep = &pts[jj0].x;
                        float ex = ep[0] - ep[2];
                        float ey = ep[1] - ep[3];
                        for (k = 0; k < o->outline->n; k++) {
                            float *ep = &pts[jj0].x;
                            short k1 = (k + 1) % o->outline->n;
                            dA = ex * (By[k] - ep[1]) + ey * (ep[0] - Bx[k]);
                            dB = ey * (ep[0] - Bx[k1]) + ex * (By[k1] - ep[1]);
                            pA = dA * dB;
                            if (pA > 0.0f)
                                continue;
                            sA = (Bx[k] - Bx[k1]) * (ep[1] - By[k]) + (By[k] - By[k1]) * (Bx[k] - ep[0]);
                            sB = (Bx[k] - Bx[k1]) * (ep[3] - By[k]) + (By[k] - By[k1]) * (Bx[k] - ep[2]);
                            pB = sA * sB;
                            if (pB > 0.0f)
                                continue;
                            break;
                        }
                        if (k < o->outline->n) {
                            float *ep = &pts[jj0].x;
                            V1904.x = 0.0f;
                            bestLen2 = V1904.x;
                            V1904.y = 0.0f;
                            float dx = ep[2] - ep[0], dy = ep[3] - ep[1];
                            V464.x = dx;
                            V464.y = dy;
                            ang = -Atan2Poly(V464.y, V464.x);
                            V1856.x = __builtin_sqrtf(V464.x * V464.x + V464.y * V464.y);
                            V1856.y = 0.0f;
                            k = 0;
                            if (o->outline->n > 0) {
                                do {
                                    float qx = Bx[k] - ep[0], qy = By[k] - ep[1];
                                    V1808.x = qx;
                                    V1808.y = qy;
                                    Rot(ang, &V1808.x, &V1808.y);
                                    Cx[k] = V1808.x;
                                    Cy[k] = -V1808.y;
                                    k = k + 1;
                                } while (k < o->outline->n);
                            }
                            for (k = 0; k < o->outline->n; k++) {
                                if (Cy[k] < 0.0f)
                                    continue;
                                if (Cx[k] < 0.0f)
                                    continue;
                                if (V1856.x < Cx[k])
                                    continue;
                                if (Cy[k] <= bestLen2)
                                    continue;
                                bestEdge = (unsigned short)i;
                                bestVert = (unsigned short)k;
                                bestLen2 = Cy[k];
                            }
                            for (k = 0; k < o->outline->n; k++) {
                                {
                                    short k1 = (k + 1) % o->outline->n;
                                    short lo, hi;
                                    float y;
                                    if (Cx[k] < Cx[k1]) {
                                        lo = k;
                                        hi = k1;
                                    } else {
                                        lo = k1;
                                        hi = k;
                                    }
                                    if (Cx[lo] <= 0.0f && 0.0f <= Cx[hi]) {
                                        if (Cx[hi] - Cx[lo] < 9.999999747378752e-05f) {
                                            y = Cy[k] < Cy[k1] ? Cy[k] : Cy[k1];
                                        } else {
                                            y = Cy[lo] - Cx[lo] * ((Cy[k1] - Cy[k]) / (Cx[k1] - Cx[k]));
                                        }
                                        if (y <= bestLen2)
                                            continue;
                                        bestEdge = (unsigned short)i;
                                        bestVert = (unsigned short)k;
                                        bestLen2 = y;
                                    }
                                    if (Cx[lo] <= V1856.x && V1856.x <= Cx[hi]) {
                                        if (Cx[hi] - Cx[lo] < 9.999999747378752e-05f) {
                                            y = Cy[k] < Cy[k1] ? Cy[k] : Cy[k1];
                                        } else {
                                            y = Cy[lo] + (V1856.x - Cx[lo]) * ((Cy[k1] - Cy[k]) / (Cx[k1] - Cx[k]));
                                        }
                                        if (y <= bestLen2)
                                            continue;
                                        bestEdge = (unsigned short)i;
                                        bestVert = (unsigned short)k;
                                        bestLen2 = y;
                                    }
                                }
                            }
                            if (bestLen2 != 0.0f) {
                                result = 3;
                                V1904.x = 0.0f;
                                V1904.y = -(bestLen2 + eps);
                                Rot(-ang, &V1904.x, &V1904.y);
                                V1808.x = 0.0f;
                                V1808.y = eps;
                                Rot(-ang, &V1808.x, &V1808.y);
                                w.a[0] = w.a[0] - (V1904.x + V1808.x);
                                w.a[2] = w.a[2] - (V1904.y + V1808.y);
                                push->x = push->x - V1904.x;
                                push->z = push->z - V1904.y;
                                V1888.x = V1888.x - V1904.x;
                                V1888.y = V1888.y - V1904.y;
                                k = 0;
                                if (o->outline->n > 0) {
                                    do {
                                        Bx[k] = Bx[k] - V1904.x;
                                        By[k] = By[k] - V1904.y;
                                        k = k + 1;
                                    } while (k < o->outline->n);
                                }
                                xlo = -(V1888.x + o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz));
                                xhi = V1888.x + o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz);
                                yhi = V1888.y + o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz);
                                ylo = -(V1888.y + o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz));
                                {
                                    short j = i + 1;
                                    cnt = o->count;
                                    while (j < (int)cnt) {
                                        Vec4 *e = (Vec4 *)o->edge[j];
                                        short jj = j;
                                        j = j + 1;
                                        flags[jj].v = 0;
                                        if (e->x < xlo && e->z < xlo)
                                            continue;
                                        if (xhi < e->x && xhi < e->z)
                                            continue;
                                        if (yhi < e->y && yhi < e->w)
                                            continue;
                                        if (e->y < ylo && e->w < ylo)
                                            continue;
                                        flags[jj].v = 0;
                                    }
                                }
                            }
                        }
                    }
            }
        }
    }

    /* Slide along the contact edge (or the contact vertex's edge). */
    Angle a2172;
    a2172.a = 0.0f;
    zero = a2172.a;
    acc.a[0] = zero;
    acc.a[1] = zero;
    acc.a[2] = zero;
    acc.a[3] = zero;
    if (bestEdge != 0xffff) {
        float f22, f20, f24, f21;
        if (result & 1) {
            Vec4 *e = (Vec4 *)o->edge[bestEdge];
            float dx = e->z - e->x, dy = e->w - e->y;
            V448.x = dx;
            V448.y = dy;
            f22 = Atan2Poly(V448.y, V448.x);
            f21 = -f22;
            V1808.y = -push->z;
            V1808.x = -push->x;
            f20 = -Atan2Poly(V1808.y, V1808.x);
            float lenv = __builtin_sqrtf(V1808.x * V1808.x + V1808.y * V1808.y);
            a2172.a = f20 - f21;
            WrapAngleSplitTurn(&a2172);
            if (a2172.a < zero)
                a2172.a = -a2172.a;
            float along = lenv * CosPolyReduced(a2172.a);
            V1824.y = zero;
            V1824.x = along;
            Rot(f22, &V1824.x, &V1824.y);
            ang = -Atan2Poly(V1824.y, V1824.x);
            V1904.x = zero;
            V1904.y = eps;
            Rot(f22, &V1904.x, &V1904.y);
            acc.a[0] = V1824.x + V1904.x;
            acc.a[1] = zero;
            acc.a[2] = V1824.y + V1904.y;
            acc.a[3] = 1.0f;
            V1824.x = acc.a[0];
            V1824.y = acc.a[2];
        } else {
            Outline *s = o->outline;
            int vn = bestVert + 1;
            short nx = (short)(vn % s->n);
            float ux = s->v[bestVert].x + s->cx, uy = s->v[bestVert].y + s->cz;
            V2000.x = ux;
            V2000.y = uy;
            V1840 = V2000;
            V1984 = V2000;
            V448 = V2000;
            float wy = s->v[nx].y + s->cz, wx = s->v[nx].x + s->cx;
            V1840.y = wy;
            V1840.x = wx;
            V1808 = V1840;
            V1984 = V1840;
            V2000 = V1840;
            Rot(-fx, &V448.x, &V448.y);
            Rot(-fx, &V1808.x, &V1808.y);
            float bx0 = P->x + push->x;
            float bz0 = P->z + push->z;
            V448.x = V448.x + bx0;
            V1808.x = V1808.x + bx0;
            V1808.y = V1808.y + bz0;
            V448.y = V448.y + bz0;
            V1840.x = V1808.x - V448.x;
            V1840.y = V1808.y - V448.y;
            V1824 = V1840;
            V1984 = V1840;
            V2000 = V1840;
            f22 = Atan2Poly(V1824.y, V1824.x);
            f24 = -f22;
            f20 = __builtin_sqrtf(push->x * push->x + push->y * push->y + push->z * push->z);
            a2172.a = f24 + Atan2Poly(-push->z, -push->x);
            float along = f20 * CosPolyReduced(a2172.a);
            V1856.y = zero;
            V1856.x = along;
            Rot(f22, &V1856.x, &V1856.y);
            ang = -Atan2Poly(V1856.y, V1856.x);
            V1904.y = -eps;
            V1904.x = zero;
            Rot(f22, &V1904.x, &V1904.y);
            acc.a[0] = V1856.x + V1904.x;
            acc.a[1] = zero;
            acc.a[2] = V1856.y + V1904.y;
            acc.a[3] = 1.0f;
            V1856.x = acc.a[0];
            V1856.y = acc.a[2];
        }

        /* Cull the edges around the slid outline and find how far it must be pushed back. */
        V448.x = P->x + push->x;
        V448.y = P->z + push->z;
        rad = o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz);
        {
            float la = __builtin_sqrtf(acc.a[0] * acc.a[0] + acc.a[1] * acc.a[1] + acc.a[2] * acc.a[2]);
            xlo = -rad;
            xhi = la - xlo;
            yhi = rad;
        }
        hitAny = 0;
        i = 0;
        while (i < o->count) {
            {
                Vec4 *e = (Vec4 *)o->edge[i];
                short jj = i * 2;
                float d0x = e->x - V448.x, d0y = e->y - V448.y;
                V1808.x = d0x;
                V1808.y = d0y;
                Rot(ang, &V1808.x, &V1808.y);
                pts[jj] = V1808;
                float d1y = e->w - V448.y, d1x = e->z - V448.x;
                V1824.y = d1y;
                V1824.x = d1x;
                Rot(ang, &V1824.x, &V1824.y);
                pts[jj + 1] = V1824;
                short j = i;
                i = i + 1;
                unsigned short out = 1;
                flags[j].v = out;
                if (V1808.x < zero && V1824.x < zero)
                    continue;
                if (xhi < V1808.x && xhi < V1824.x)
                    continue;
                if (yhi < V1808.y && yhi < V1824.y)
                    continue;
                if (V1808.y < xlo && V1824.y < xlo)
                    continue;
                hitAny = 1;
                flags[j].v = 0;
            }
        }
        if (hitAny) {
            i = 0;
            best = 0.0f;
            if (o->outline->n > 0) {
                do {
                    V448 = o->outline->v[i];
                    Rot(-fx, &V448.x, &V448.y);
                    V448.x = V448.x + acc.a[0];
                    V448.y = V448.y + acc.a[2];
                    Rot(ang, &V448.x, &V448.y);
                    Bx[i] = V448.x;
                    By[i] = V448.y;
                    i = i + 1;
                } while (i < o->outline->n);
            }
            for (i = 0; i < o->count; i++) {
                if (flags[i].v != 0)
                    continue;
                    {
                        short jj1 = i * 2;
                        float *ep = &pts[jj1].x;
                        float sy = ep[1], sx = ep[0];
                        seg.y = sy;
                        seg.x = sx;
                        float sw = ep[3], sz = ep[2];
                        seg.z = sz;
                        seg.w = sw;
                        V1840.x = seg.z - seg.x;
                        V1840.y = seg.w - seg.y;
                        V1936 = V1840;
                        V1984 = V1840;
                        V2000 = V1840;
                        int s2 = 1;
                        if (!(seg.y < seg.w))
                            s2 = 0;
                        s2 = s2 ^ 1;
                        for (k = 0; k < o->outline->n; k++) {
                            {
                                short k1 = (k + 1) % o->outline->n;
                                V1904.y = By[k];
                                V1904.x = Bx[k];
                                V448.x = Bx[k1];
                                V448.y = By[k1];
                                if (V1904.y < V448.y) {
                                    V1984 = V448;
                                    V2000 = V1904;
                                } else {
                                    V1984 = V1904;
                                    V2000 = V448;
                                }
                                if (f_0b1b28_call((const Vec2 *)&seg.x, (const Vec2 *)&seg.z, &V448) > 0.0f)
                                    continue;
                                {
#define ea (&((Vec2 *)&seg)[s2])
#define eb (&((Vec2 *)&seg)[(s2 + 1) % 2])
                                    float gap8, gap0, g;
                                    if (eb->y < V2000.y)
                                        continue;
                                    if (V1984.y < ea->y)
                                        continue;
                                    if (V2000.y < ea->y)
                                        gap8 = (V2000.x + (ea->y - V2000.y) * ((V1984.x - V2000.x) / (V1984.y - V2000.y))) - ea->x;
                                    else
                                        gap8 = -((ea->x + (V2000.y - ea->y) * ((eb->x - ea->x) / (eb->y - ea->y))) - V2000.x);
                                    if (eb->y < V1984.y)
                                        gap0 = (V2000.x + (eb->y - V2000.y) * ((V1984.x - V2000.x) / (V1984.y - V2000.y))) - eb->x;
                                    else
                                        gap0 = -((ea->x + (V1984.y - ea->y) * ((eb->x - ea->x) / (eb->y - ea->y))) - V1984.x);
                                    g = gap0 < gap8 ? gap0 : gap8;
                                    if (best < g) {
                                        if (g <= __builtin_sqrtf(acc.a[0] * acc.a[0] + acc.a[1] * acc.a[1] + acc.a[2] * acc.a[2])) {
                                            bestEdge = (unsigned short)i;
                                            best = g;
#undef ea
#undef eb
                                        }
                                    }
                                }
                            }
                        }
                    }
            }
            if (0.0f < best) {
                V1824.y = 0.0f;
                V1824.x = -(best + eps);
                Rot(-ang, &V1824.x, &V1824.y);
                acc.a[0] = acc.a[0] + V1824.x;
                acc.a[2] = acc.a[2] + V1824.y;
            }
        }

        /* The other group of edges, against the outline in world coordinates. */
        cnt = o->count;
        if (o->polyCount < cnt) {
            int istart = (bestEdge < o->polyCount) ? o->polyCount : 0;
            V2000.x = P->x + push->x;
            V2000.y = P->z + push->z;
            V1984.x = V2000.x + acc.a[0];
            V1984.y = V2000.y + acc.a[2];
            ang = -Atan2Poly(acc.a[2], acc.a[0]);
            rad = o->outline->r + __builtin_sqrtf(o->outline->cx * o->outline->cx + o->outline->cz * o->outline->cz);
            {
                float lv = __builtin_sqrtf(V1808.x * V1808.x + V1808.y * V1808.y);
                xlo = -rad;
                xhi = lv - xlo;
                yhi = rad;
            }
            i = istart;
            hitAny = 0;
            if (i < (int)cnt) {
                do {
                    Vec4 *e = (Vec4 *)o->edge[i];
                    short jj = i * 2;
                    float *ep = &pts[jj].x;
                    float ex0 = e->x, ey0 = e->y;
                    ep[0] = ex0;
                    ep[1] = ey0;
                    V1808 = pts[jj];
                    V1808.x = V1808.x - V2000.x;
                    V1808.y = V1808.y - V2000.y;
                    Rot(ang, &V1808.x, &V1808.y);
                    float ew0 = e->w, ez0 = e->z;
                    ep[3] = ew0;
                    ep[2] = ez0;
                    V1824 = pts[jj + 1];
                    V1824.x = V1824.x - V2000.x;
                    V1824.y = V1824.y - V2000.y;
                    Rot(ang, &V1824.x, &V1824.y);
                    short j = i;
                    i = i + 1;
                    unsigned short out = 1;
                    flags[j].v = out;
                    if (V1808.x < xlo && V1824.x < xlo)
                        continue;
                    if (xhi < V1808.x && xhi < V1824.x)
                        continue;
                    if (yhi < V1808.y && yhi < V1824.y)
                        continue;
                    if (V1808.y < xlo && V1824.y < xlo)
                        continue;
                    hitAny = 1;
                    flags[j].v = 0;
                } while (i < (int)cnt);
                if (hitAny) {
                    best = 0.0f;
                    V1824.x = 0.0f;
                    V1824.y = 0.0f;
                    k = 0;
                    if (o->outline->n > 0) {
                        do {
                            V2032.y = o->outline->v[k].y + o->outline->cz;
                            V2032.x = o->outline->v[k].x + o->outline->cx;
                            V448 = V2032;
                            V2016 = V2032;
                            V1840 = V2032;
                            Rot(-fx, &V448.x, &V448.y);
                            V448.x = V448.x + V2000.x;
                            V448.y = V448.y + V2000.y;
                            Ax[k] = V448.x;
                            Ay[k] = V448.y;
                            Bx[k] = V448.x + acc.a[0];
                            By[k] = V448.y + acc.a[2];
                            k = k + 1;
                        } while (k < o->outline->n);
                    }
                    for (i = istart; i < (int)cnt; i++) {
                        if (flags[i].v != 0)
                            continue;
                        short jj2 = i * 2;
                        float *ep = &pts[jj2].x;
        SWEEP_EDGE(ep, jj2, 0, sw2)
                    }
                    acc.a[0] = acc.a[0] + V1824.x;
                    acc.a[2] = acc.a[2] + V1824.y;
                }
            }
        }
        float o0 = push->x + acc.a[0], w0 = w.a[0] + acc.a[0];
        float w2 = w.a[2] + acc.a[2], o2 = push->z + acc.a[2];
        push->x = o0;
        w.a[0] = w0;
        w.a[2] = w2;
        push->z = o2;
    }

    /* The final slide and the contact data. */
    D.a[3] = D.a[2] = D.a[1] = D.a[0] = pA = pB = 0.0f;
    if (result == 0)
        return 0;
    {
        float h1 = g_mapManager.Areas()->CourseAreas8f_0e2944(P->x + push->x, P->y + push->y, P->z + push->z);
        float h0 = g_mapManager.Areas()->CourseAreas8f_0e2944(P->x, P->y, P->z);
        push->y = h1 - h0;
        v2080.a[0] = P->x + w.a[0];
        v2080.a[1] = P->y + push->y;
        v2080.a[2] = P->z + w.a[2];
        v2080.a[3] = 1.0f;
        pA = h0;
        w.a[1] = h1 - h0;
        Vec4 *e = (Vec4 *)o->edge[bestEdge];
        float dx = e->z - e->x, dy = e->w - e->y;
        V448.x = dx;
        V448.y = dy;
        float eang = Atan2Poly(V448.y, V448.x);
        v2096.a[0] = v2080.a[0] - P->x;
        v2096.a[1] = v2080.a[1] - P->y;
        v2096.a[2] = v2080.a[2] - P->z;
        v2096.a[3] = 1.0f;
        v2064 = v2096;
        Rot(eang, &v2064.a[2], &v2064.a[0]);
        if (v2064.a[0] * v2064.a[0] + v2064.a[2] * v2064.a[2] < 9.999999747378752e-05f) {
            v2064.a[1] = 0.0f;
        } else {
            float q = v2064.a[2] / __builtin_sqrtf(v2064.a[0] * v2064.a[0] + v2064.a[2] * v2064.a[2]);
            if (q < 0.0f)
                q = -q;
            v2064.a[1] = v2064.a[1] * q;
        }
        v2096.a[0] = P->x - Q->x;
        v2096.a[1] = P->y - Q->y;
        v2096.a[2] = P->z - Q->z;
        v2096.a[3] = 1.0f;
        D = v2096;
        float vlen = __builtin_sqrtf(SQ3(v2064.a[0], v2064.a[1], v2064.a[2]));
        if (__builtin_sqrtf(SQ3(D.a[0], D.a[1], D.a[2])) < vlen) {
            float dl = __builtin_sqrtf(SQ3(D.a[0], D.a[1], D.a[2]));
            float vl = __builtin_sqrtf(SQ3(v2064.a[0], v2064.a[1], v2064.a[2]));
            float sc = dl / vl;
            pB = sc;
            v2064.a[0] = v2064.a[0] * sc;
            v2064.a[1] = v2064.a[1] * sc;
            v2064.a[2] = v2064.a[2] * sc;
        }
        v2064.a[1] = v2064.a[1] < 163.3333740234375f ? v2064.a[1] : 163.3333740234375f;
        v2064.a[0] = 0.0f;
        Rot(-eang, &v2064.a[2], &v2064.a[0]);
        *(V4 *)slide = v2064;
        {
            int vn = bestVert + 1;
            Outline *s = o->outline;
            int modv = vn % s->n;
            (void)modv;
            V2016.y = s->v[bestVert].y + s->cz;
            V2016.x = s->v[bestVert].x + s->cx;
            V448 = V2016;
            V2032 = V2016;
            V2048 = V2016;
            *outAng = -Atan2Poly(V448.x, -V448.y);
        }
        *outSpd = __builtin_sqrtf(SQ3(slide->x, slide->y, slide->z)) * 0.009999999776482582f;
        Vec4 *ee = (Vec4 *)o->edge[bestEdge];
        V448.y = P->z - Q->z;
        V448.x = P->x - Q->x;
        if (ee->z == ee->x && ee->w == ee->y)
            ee = (Vec4 *)o->edge[bestEdge + 1];
        float zz = 0.0f;
        float ox = ee->z - ee->x, oz = ee->w - ee->y;
        edgeDir->x = ox;
        edgeDir->y = zz;
        edgeDir->z = oz;
        edgeDir->w = 1.0f;
        float inv = 1.0f / __builtin_sqrtf(edgeDir->x * edgeDir->x + zz + edgeDir->z * edgeDir->z);
        edgeDir->x = edgeDir->x * inv;
        edgeDir->z = edgeDir->z * inv;
        edgeDir->y = edgeDir->y * inv;
        float ax = ee->x, ay = ee->y;
        end0->w = 1.0f;
        end0->x = ax;
        end0->z = ay;
        end0->y = zz;
        float bw = ee->w, bz = ee->z;
        end1->w = 1.0f;
        end1->x = bz;
        end1->y = zz;
        end1->z = bw;
    }
    return result;
}
#undef dA
#undef dB
#undef sA
#undef sB
#undef aA
#undef aB
#undef pA
#undef pB
#undef V448
#undef V464
#undef V480

/* @implements 0x0b6710 us PushFromWallsNoEdge
   WHAT IT DOES: PushOutlineFromWalls for a caller that does not want the edge's two ends. */
extern "C" int PushFromWallsNoEdge(PlaneList *o, const Vec4 *to, const Vec4 *from, Vec4 *push, Vec4 *slide,
                                   float *contactAngle, float *speed, Vec4 *edgeDir, float toAngle,
                                   float fromAngle)
{
    Vec4 end0, end1;

    return PushOutlineFromWalls(o, to, from, push, slide, contactAngle, speed, edgeDir, toAngle, fromAngle,
                                &end0, &end1);
}

/* @implements 0x0b6738 us PushFromWallsNoDirection
   WHAT IT DOES: PushFromWallsNoEdge for a caller that does not want the edge's direction. */
extern "C" int PushFromWallsNoDirection(PlaneList *o, const Vec4 *to, const Vec4 *from, Vec4 *push,
                                        Vec4 *slide, float *contactAngle, float *speed, float toAngle,
                                        float fromAngle)
{
    Vec4 edgeDir;

    return PushFromWallsNoEdge(o, to, from, push, slide, contactAngle, speed, &edgeDir, toAngle, fromAngle);
}
