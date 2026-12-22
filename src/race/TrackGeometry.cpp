/* Track and car geometry helpers (retail 0x0b1270 to 0x0b6754, an object file with unwind
   information). Two-dimensional points, projections onto a direction, cross products and the
   signed side tests used by the course code. Operations write their result through a pointer
   argument or return it by value, as the retail code does. */

struct Vec2 {
    float x, y;

    void Set(float vx, float vy) { x = vx; y = vy; }
    float X() const { return x; }
    float Y() const { return y; }
    float Dot(float ox, float oy) const { return ox * x + oy * y; }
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

/* A vector brought to a length. The length is an argument, so its constant is read before the root
   is taken: in a loop it is then not moved out in front. */
static inline Vec2 WithLength(const Vec2 &v, float length)
{
    return (length / Length(v)) * v;
}

static inline Vec2 Normalize(const Vec2 *v)
{
    return WithLength(*v, 1.0f);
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

    void Wrap();
};

extern "C" {
float Atan2Poly(float x, float z);
Angle *WrapAngleSplitTurn(Angle *a);
void Rotate2D(Angle a, float *x, float *y);
}

inline void Angle::Wrap()
{
    WrapAngleSplitTurn(this);
}

static inline Angle AngleOf(float r)
{
    Angle h;
    h.a = r;
    return h;
}

/* A point of the course's walls. It is not the Vec2 of the operators: retail takes a load of either
   coordinate as touching what was stored to a Vec2 just before, and the callers copy the ends of an
   edge to Vec2 locals. */
struct GroundPoint {
    float x, y;
};

static inline Vec2 operator-(const GroundPoint &a, const GroundPoint &b)
{
    Vec2 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}

static inline Vec2 Diff(const GroundPoint *a, const GroundPoint *b)
{
    return *a - *b;
}

/* The angle of a vector from the y axis, from its two coordinates by value. */
static inline float Heading(float y, float x)
{
    return Atan2Poly(y, x);
}

/* @implements 0x0b1988 us IsOutsideEdgeSpan
   WHAT IT DOES: Forms the vectors from the first point to the second and to the third, turns
   both by the negated heading of the first (the second point's vector), and returns whether the
   third's x is negative or the second's x is less than the third's.
   HOW: as 0x0b1a78, on the two difference vectors.
   WAITS: no
   entry: the three points; exit: 1 or 0 */
int IsOutsideEdgeSpan(const GroundPoint *a, const GroundPoint *b, const GroundPoint *c)
{
    Vec2 p = Diff(b, a);
    Vec2 q = Diff(c, a);
    float ang = -Heading(p.y, p.x);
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

    void Set(float vx, float vy, float vz, float vw) { x = vx; y = vy; z = vz; w = vw; }
    float X() const { return x; }
    float Z() const { return z; }
};

/* Sets a Vec4 to a point or a direction on the ground. Both coordinates are read before either is
   stored. */
static inline void SetGround(Vec4 *p, float x, float z)
{
    p->x = x;
    p->y = 0.0f;
    p->z = z;
    p->w = 1.0f;
}

/* A car's outline seen from above: the vertex count, the centre of its bounding circle, the
   circle's radius and the vertices. */
struct Outline {
    int n;
    Vec2 c;
    float r;
    Vec2 v[12];

    float CentreLength() const { return __builtin_sqrtf(c.Dot(c.x, c.y)); }
};

/* A point from its two coordinates, by value. */
static inline Vec2 Point(float x, float y)
{
    Vec2 r;
    r.x = x;
    r.y = y;
    return r;
}

/* A vertex of the outline, seen from the car's own centre. */
static inline Vec2 OutlineVertex(const Outline *l, int i)
{
    const Vec2 *v = &l->v[i];
    return Point(v->x + l->c.x, v->y + l->c.y);
}

/* A car's hit state (CHit in CarBuffer.cpp): the wall edges near it, how many, how many of them
   are the course's own, and the car's outline. An edge points at the first of its two vertices in
   the wall's vertex run, so the neighbouring edges start one vertex further on and one back. */
struct PlaneList {
    unsigned short count;
    unsigned short polyCount;
    Outline *outline;
    GroundPoint *edge[64];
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
int FindPolygonsAndAddedWalls(void *wallHit, GroundPoint **found, Vec4 *pos, int max, int *nPoly)
    __asm__("_ZN3Map7WallHit12CManagerBase25FindPolygonsAndAddedWallsEPPvP4Vec4iPi");
}

/* @implements 0x0b1bc0 us _Z13CollectPlanesP9PlaneListiff
   WHAT IT DOES: Fills the list with the wall edges near a point: the search of the wall hit
   manager, then every edge whose vertices satisfy x0 == x1 and z0 == z1 (no length) is taken out
   and the later ones moved down.
   entry: the list, the most edges to take, the point's x and z; exit: the number of edges
   HOW: the count is read from the list each time. An edge taken out goes round again at the same index.
   WAITS: no */
int CollectPlanes(PlaneList *o, int max, float x, float z)
{
    Vec4 pos;
    int nPoly;

    pos.x = x;
    pos.y = 0.0f;
    pos.z = z;
    o->count = FindPolygonsAndAddedWalls(&g_wallHit, o->edge, &pos, max, &nPoly);
    o->polyCount = nPoly;
    for (int i = 0; i < o->count; ) {
        const GroundPoint *e = o->edge[i];
        if (e[0].x == e[1].x && e[0].y == e[1].y) {
            for (int k = i; k < o->count - 1; k++)
                o->edge[k] = o->edge[k + 1];
            o->count--;
            continue;
        }
        i++;
    }
    return o->count;
}

/* @implements 0x0b1ccc us NearestEdgeVector
   WHAT IT DOES: Finds the vector from a point to the nearest edge of the list, 50000 at most.
   entry: the list and the point; exit: the vector as (x, 0, z, 1), or (50000, 0, 50000, 1) when
   no edge is that near; returns 1 when one is
   HOW: the ends of each edge are copied to locals and given to 0x0b1470; the vector it returns points
   from the edge to the point, so the nearest one is kept negated.
   WAITS: no */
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
        const GroundPoint *e = o->edge[i];
        a.Set(e[0].x, e[0].y);
        b.Set(e[1].x, e[1].y);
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

/* @implements 0x0b1e9c us FindNearestEdge
   WHAT IT DOES: The search of 0x0b1ccc that also gives the nearest edge's two ends.
   entry: the list and the point; exit: the vector, and the two ends when an edge was found, all
   as (x, 0, z, 1); returns 1 when one was found
   HOW: the ends of each edge are copied to locals and given to 0x0b1470; the vector it returns points
   from the edge to the point, so the nearest one is kept negated.
   WAITS: no */
int FindNearestEdge(const PlaneList *o, const Vec4 *pos, Vec4 *out, Vec4 *end0, Vec4 *end1)
{
    Vec2 a, b, p, d, nearest;
    const GroundPoint *e;
    int found = 0;
    int nearestEdge = 0;
    float best = 50000.0f;

    p.x = pos->x;
    p.y = pos->z;
    nearest.x = 50000.0f;
    nearest.y = 50000.0f;
    for (int i = 0; i < o->count; i++) {
        e = o->edge[i];
        a.Set(e[0].x, e[0].y);
        b.Set(e[1].x, e[1].y);
        d = VectorFromEdge(&a, &b, &p);
        if (best <= Length(d))
            continue;
        best = Length(d);
        nearest = Negate(&d);
        found = 1;
        nearestEdge = i;
    }
    SetGround(out, nearest.x, nearest.y);
    if (found == 1) {
        e = o->edge[nearestEdge];
        SetGround(end0, e[0].x, e[0].y);
        SetGround(end1, e[1].x, e[1].y);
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

/* Takes the sign off a value in place. The value is reached as a float, not through the angle, so a
   later read of the angle is a read from memory. */
static inline void MakePositive(float *x)
{
    if (*x < 0.0f)
        *x = -*x;
}

/* Sets an angle and wraps it. The angle is reached through the pointer, so its address is a value
   of its own that a loop can keep in a register. */
static inline void SetWrapped(Angle *a, float ang)
{
    a->a = ang;
    WrapAngleSplitTurn(a);
}

/* Turns a vector by an angle, wrapped first. */
static inline void Turn(Vec2 *v, float ang)
{
    Angle t;
    SetWrapped(&t, ang);
    Rotate2D(t, &v->x, &v->y);
}

/* The same with the angle handed on by value and brought into range where it is used. */
static inline void TurnBy(Vec2 *v, Angle by)
{
    by.Wrap();
    Rotate2D(by, &v->x, &v->y);
}

/* The same with an angle of its own, set and then wrapped. */
static inline void TurnTo(Vec2 *v, float ang)
{
    Angle t;
    t.a = ang;
    t.Wrap();
    Rotate2D(t, &v->x, &v->y);
}

/* Turns a point or a direction on the ground by an angle, wrapped first. */
static inline void TurnGround(Vec4 *v, float ang)
{
    Angle t;
    SetWrapped(&t, ang);
    Rotate2D(t, &v->z, &v->x);
}

/* The larger and the smaller of two values. */
static inline float Larger(float a, float b)
{
    return a < b ? b : a;
}

static inline float Smaller(float a, float b)
{
    return a < b ? a : b;
}

/* Stores a value, or a pair, through the addresses of the coordinates. */
static inline void SetCoord(float *p, float v)
{
    *p = v;
}

static inline void SetPair(float *px, float *py, float x, float y)
{
    *px = x;
    *py = y;
}

/* @implements 0x0b2120 us FindWallSlide
   WHAT IT DOES: Finds how far a move that runs through the walls has to be put back, and lets it
   slide along the wall. The part of the move beyond the farthest crossed edge, pushed on by a
   margin, comes first; the part of that along the edge is then given back, unless the neighbouring
   edge turns inwards and is crossed by the slide, which is then cut short at it.
   HOW: side[2], side[3] are the edge's two ends against the line of the move and side[0], side[1]
   the move's two ends against the edge; each pair on one side means no crossing.
   entry: the edges, the move's start and end, the margin
   exit: *out the correction; returns 1 when an edge was crossed
   WAITS: no */
extern "C" int FindWallSlide(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec2 *out,
                             float margin)
{
    float side[4], depth[2], same[2];
    Vec2 dir, d, best, p1, p0;
    const GroundPoint *e;
    int found = 0;
    int bestEdge = 0;

    p1.x = to->x;
    p1.y = to->z;
    p0.x = from->x;
    p0.y = from->z;
    best.x = 0.0f;
    best.y = 0.0f;
    float bestLen = 0.0f;
    for (int i = 0; i < o->count; i++) {
        e = o->edge[i];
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
                    d.Set(side[0], e[0].y - p1.y);
                } else {
                    d.Set(side[0], e[1].y - p1.y);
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

        e = o->edge[bestEdge];
        dir.Set(e[1].x - e[0].x, e[1].y - e[0].y);
        float edgeAng = Atan2Poly(dir.y, dir.x);
        float back = -edgeAng;
        d = Negate(out);
        float ang = -Atan2Poly(d.y, d.x);
        float len = Length(d);
        Angle turn;
        turn.a = ang - back;
        WrapAngleSplitTurn(&turn);
        MakePositive(&turn.a);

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
            d.Set(e[1].x - e[0].x, e[1].y - e[0].y);
            bend = -Atan2Poly(d.y, d.x) - back;
        } else {
            e--;
            d.Set(e[1].x - e[0].x, e[1].y - e[0].y);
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

/* @implements 0x0b2a00 us WalkSegmentAgainstPlanes
   WHAT IT DOES: Finds how far a move that runs through the walls has to be put back: the longest
   part of the move beyond an edge it crosses, pushed on by 5 units.
   HOW: the crossing test of 0x0b2120.
   entry: the edges, the move's start and end
   exit: out the correction as (x, 0, z), normal the crossed edge's normal as (x, 0, z, 1) when
   one was crossed; returns 1 then
   WAITS: no */
extern "C" int WalkSegmentAgainstPlanes(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec4 *out,
                                        Vec4 *normal)
{
    float side[4], depth[2], same[2];
    Vec2 dir, d, best, p1, p0;
    const GroundPoint *e;
    int found = 0;
    int bestEdge = 0;

    p1.x = to->x;
    p1.y = to->z;
    p0.x = from->x;
    p0.y = from->z;
    best.x = 0.0f;
    best.y = 0.0f;
    float bestLen = 0.0f;
    for (int i = 0; i < o->count; i++) {
        e = o->edge[i];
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
                    d.Set(side[0], e[0].y - p1.y);
                } else {
                    d.Set(side[0], e[1].y - p1.y);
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
        e = o->edge[bestEdge];
        dir.Set(e[1].x - e[0].x, e[1].y - e[0].y);
        dir = Normalize(&dir);
        d.x = 0.0f;
        d.y = 1.0f;
        float edgeAng = Atan2PolyUnchecked(dir.y, dir.x);
        Turn(&d, edgeAng);
        SetGround(normal, d.x, d.y);
    }
    return found;
}

/* A point moved by a vector on the ground. */
static inline void operator+=(Vec2 &v, const Vec4 &p)
{
    v.x = v.x + p.x;
    v.y = v.y + p.z;
}

static inline void operator-=(Vec2 &a, const Vec2 &b)
{
    a.x = a.x - b.x;
    a.y = a.y - b.y;
}

static inline Vec4 operator+(const Vec4 &a, const Vec4 &b)
{
    Vec4 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = 1.0f;
    return r;
}

static inline Vec4 operator-(const Vec4 &a, const Vec4 &b)
{
    Vec4 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = 1.0f;
    return r;
}

static inline void operator*=(Vec4 &v, float s)
{
    v.x = v.x * s;
    v.y = v.y * s;
    v.z = v.z * s;
}

static inline float Length(const Vec4 &v)
{
    return __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* The course areas and the map manager that holds them (CourseAreas.cpp). */
struct CourseAreas {
    float GetHeightBelow(float x, float y, float z);
};

struct MapManager {
    char world[12240];
    CourseAreas areas;

    CourseAreas *Areas() { return &areas; }
};

extern MapManager g_mapManager;

/* An outside flag for each edge of the list. The empty constructor leaves retail's empty loop
   over the 128 of them. */
struct EdgeFlag {
    unsigned short v;
    EdgeFlag() {}
};

/* An edge in the frame of the slide: its two ends and the vector between them. */
struct Segment {
    Vec2 p[2];
    Vec2 dir;
};

static inline const Vec2 *SegmentEnd(const Segment *s, int i)
{
    return &s->p[i];
}

/* Takes the two ends of an edge into a frame: the way from its origin, turned by its angle. */
static inline void TurnEdge(Vec2 *end, const Vec2 &from, float ang)
{
    end[0] -= from;
    Turn(&end[0], ang);
    end[1] -= from;
    Turn(&end[1], ang);
}

/* @implements 0x0b2f18 us PushOutlineFromWalls
   WHAT IT DOES: Moves a car's outline from one position and heading to another against the wall
   edges of the list and gives the push that keeps it out of the walls, the slide along the wall
   and the contact.
   HOW: 1. The edges outside the box around the move are flagged. Each vertex's path is run
   against the others with the crossing test of 0x0b2120; the longest overshoot, pushed on by 10
   units, is the first push (result 1).
   2. The pushed outline's sides are run against the wall corners: where a corner stands inside
   the outline, the depth along the corner's bisector is the second push (result 2).
   3. The outline is tested against each edge that still cuts it: the deepest vertex behind the
   edge, or the depth at the edge's ends, is the third push (result 3).
   4. The outline slides along the edge touched (results 1 and 3) or along its own side (result
   2). The slid outline is run once more against the edges in the frame of the slide and, for the
   added walls that follow the course's own polygons, with the vertex paths again.
   entry: the edges with the outline, the position and heading moved to and moved from
   exit: *push the push (y the change of the ground's height), *slide the contact's way along the
   wall, *contactAngle the angle of the vertex touched, *speed the slide's length in metres,
   *edgeDir the edge's direction, *end0, *end1 its ends; returns 0 (no contact) to 3
   Read from the listing: every Vec2 value goes through the operators above, and each slot from
   sp+1776 to sp+2111 follows from the slot rule (a new variable or temporary takes the highest
   free slot of its size). A pair of coordinates is always computed before it is stored (Set), and
   the outline arrays' stores make the fields reload (X, Y).
   Variables shared by the stages, read from the registers: a value that lies in a saved register in
   a loop without calls, or in the same register in every stage, belongs to a variable that lives
   elsewhere too. The wall edge (s3), the index of an edge's first point (s8), the vertex after the
   current one (s2, and the slide's lower end), the edge's vector (f22, f20), the vector of the way
   or side tested against it (f4, f6) and the gap (f20) are such; the loops that flag the edges
   index the points with the vertex counter (s0), as does the flag loop inside stage 3. turn.a heads
   the chain that clears yMin and slip: retail reads it back for the four stores.
   Four loops here never run: those over `corners`, a count that is always 0, one after each box of
   four limits. Retail holds no instruction of them, but they left traces. The bound of a loop keeps
   the flag loop's first load below the last limit at each of the four boxes; two angle slots stay
   unused (sp+2128, sp+2132) between the first outline loop and the flag loop after the first push,
   so two turns by an angle were dropped there; and the loop in stage 3 read the number of walls. What
   they went over is our reading (points added at the walls' corners, placed after the walls) and
   cannot be proven from the binary: other bodies with the same turns and reads give the same words.
   The order of the parameters (both angles after both positions) is read from the caller at
   0x0be874, whose registers need it; the entry is the same with each angle after its position. The
   list is const as `this` is in a method, which shows in one branch that skips the reload of it. */
extern "C" int PushOutlineFromWalls(PlaneList *const o, const Vec4 *to, const Vec4 *from, float toAngle,
                                    float fromAngle, Vec4 *push, Vec4 *slide, float *contactAngle,
                                    float *speed, Vec4 *edgeDir, Vec4 *end0, Vec4 *end1)
{
    float side[4], depth[2], same[2];
    Vec4 contact;
    float fromX[16], fromY[16], toX[16], toY[16], workX[16], workY[16];
    Vec2 a, b, c;
    Vec2 pts[128];
    float margin = 10.0f;
    unsigned short bestEdge, bestVert;
    int result, hitAny, end;
    float bestLen, ang, xMin, xMax, yMin, yMax, reach;
    float ex, ey, sx, sy, gap;
    const GroundPoint *wall;
    short i, k, next, pair;

    contact.x = 0.0f;
    contact.y = 0.0f;
    contact.z = 0.0f;
    contact.w = 0.0f;
    bestEdge = 0xffff;
    bestVert = 0xffff;
    result = 0;
    EdgeFlag flags[128];
    Vec2 start, stop, d, best;

    push->x = 0.0f;
    push->y = 0.0f;
    push->z = 0.0f;
    push->w = 0.0f;
    slide->x = 0.0f;
    slide->y = 0.0f;
    slide->z = 0.0f;
    slide->w = 0.0f;
    hitAny = 0;
    *contactAngle = 0.0f;
    *speed = 0.0f;
    if (o->count == 0)
        return 0;

    /* The frame along the move, and the box around the outline's way in it. */
    start.x = from->x;
    start.y = from->z;
    stop.x = to->x;
    stop.y = to->z;
    d = Diff(&stop, &start);
    ang = -Heading(d.y, d.x);
    yMax = o->outline->r + o->outline->CentreLength();
    xMin = -yMax;
    xMax = Length(d) - xMin;
    yMin = xMin;
    /* No points are added at the walls' corners; they would follow the walls in the list. */
    int corners = 0;
    for (k = 0; k < corners; k++) {
        pair = (o->count + k) * 2;
        TurnEdge(&pts[pair], start, ang);
        flags[o->count + k].v = 0;
    }
    for (i = 0; i < o->count; i++) {
        wall = o->edge[i];
        k = i * 2;

        SetPair(&pts[k].x, &pts[k].y, wall[0].x, wall[0].y);
        d = pts[k];
        d -= start;
        Turn(&d, ang);
        pts[k + 1].Set(wall[1].x, wall[1].y);
        best = pts[k + 1];
        best -= start;
        Turn(&best, ang);
        unsigned short outside = 1;
        flags[i].v = outside;
        if (d.x < xMin && best.x < xMin)
            continue;
        if (xMax < d.x && xMax < best.x)
            continue;
        if (yMax < d.y && yMax < best.y)
            continue;
        if (d.y < yMin && best.y < yMin)
            continue;
        hitAny = 1;
        flags[i].v = 0;
    }
    if (!hitAny)
        return 0;

    /* The outline at both ends of the move. */
    best.x = 0.0f;
    best.y = 0.0f;
    bestLen = 0.0f;
    for (i = 0; i < o->outline->n; i++) {
        a = o->outline->v[i];
        TurnBy(&a, AngleOf(-fromAngle));
        a += *from;
        fromX[i] = a.X();
        fromY[i] = a.Y();
        a = o->outline->v[i];
        TurnBy(&a, AngleOf(-toAngle));
        a += *to;
        toX[i] = a.X();
        toY[i] = a.Y();
    }

    /* Each vertex's path against each edge left. */
    for (i = 0; i < o->count; i++) {
        pair = i * 2;
        if (flags[i].v)
            continue;
        const Vec2 *edge = &pts[pair];
        ex = edge[0].x - edge[1].x;
        ey = edge[0].y - edge[1].y;
        for (k = 0; k < o->outline->n; k++) {
            const Vec2 *e = &pts[pair];

            side[0] = ex * (fromY[k] - e[0].y) + ey * (e[0].x - fromX[k]);
            side[1] = ex * (toY[k] - e[0].y) + ey * (e[0].x - toX[k]);
            same[0] = side[0] * side[1];
            if (same[0] > 0.0f)
                continue;
            sx = fromX[k] - toX[k];
            sy = fromY[k] - toY[k];
            side[2] = sx * (e[0].y - fromY[k]) + sy * (fromX[k] - e[0].x);
            side[3] = sx * (e[1].y - fromY[k]) + sy * (fromX[k] - e[1].x);
            same[1] = side[2] * side[3];
            if (same[1] > 0.0f)
                continue;
            depth[0] = Abs(side[0]);
            depth[1] = Abs(side[1]);
            if (depth[0] == 0.0f && depth[1] == 0.0f) {
                if (fromX[k] == toX[k]) {
                    side[0] = e[0].y - fromY[k];
                    side[1] = e[1].y - fromY[k];
                    if (side[0] < side[1])
                        d.Set(e[0].x - fromX[k], side[0]);
                    else
                        d.Set(e[1].x - fromX[k], side[1]);
                } else {
                    side[0] = e[0].x - fromX[k];
                    side[1] = e[1].x - fromX[k];
                    if (side[0] < side[1])
                        d.Set(side[0], e[0].y - fromY[k]);
                    else
                        d.Set(side[0], e[1].y - fromY[k]);
                }
            } else {
                float part = depth[1] / (depth[0] + depth[1]);
                d.Set((fromX[k] - toX[k]) * part, (fromY[k] - toY[k]) * part);
            }
            if (bestLen < Length(d)) {
                bestLen = Length(d);
                bestEdge = i;
                bestVert = k;
                best = d;
                best = Normalize(&best);
                best *= margin;
                best += d;
                contact.x = d.x;
                contact.z = d.y;
            }
        }
    }

    /* The first push, and the edges left around the pushed move. */
    Vec2 at = stop;
    push->x = best.x;
    push->z = best.y;
    if (bestEdge != 0xffff) {
        at += best;
        result = 1;
        for (i = 0; i < o->outline->n; i++) {
            toX[i] = toX[i] + best.X();
            toY[i] = toY[i] + best.Y();
        }
        d = Diff(&at, &start);
        ang = -Heading(d.y, d.x);
        xMin = -(o->outline->r + o->outline->CentreLength());
        xMax = Length(d) + o->outline->r + o->outline->CentreLength();
        yMax = o->outline->r + o->outline->CentreLength();
        yMin = -(o->outline->r + o->outline->CentreLength());
        for (k = 0; k < corners; k++) {
            pair = (o->count + k) * 2;
            TurnEdge(&pts[pair], start, ang);
            flags[o->count + k].v = 0;
        }
        for (i = 0; i < o->count; i++) {
            k = i * 2;

            d = pts[k];
            d -= start;
            Turn(&d, ang);
            best = pts[k + 1];
            best -= start;
            Turn(&best, ang);
            unsigned short outside = 1;
            flags[i].v = outside;
            if (d.x < xMin && best.x < xMin)
                continue;
            if (xMax < d.x && xMax < best.x)
                continue;
            if (yMax < d.y && yMax < best.y)
                continue;
            if (d.y < yMin && best.y < yMin)
                continue;
            flags[i].v = 0;
        }
    }

    /* The pushed outline's sides against the wall corners. */
    for (i = 0; i < o->outline->n; i++) {
        workX[i] = toX[i];
        workY[i] = toY[i];
    }
    Vec2 back;
    float backAng = 0.0f;
    back.x = 0.0f;
    back.y = 0.0f;
    reach = 0.0f;
    for (i = 0; i < o->count; i++) {
        pair = i * 2;
        if (flags[i].v)
            continue;
        const Vec2 *edge = &pts[pair];
        ex = edge[0].x - edge[1].x;
        ey = edge[0].y - edge[1].y;
        for (k = 0; k < o->outline->n; k++) {
            const Vec2 *e = &pts[pair];
            next = (k + 1) % o->outline->n;

            side[0] = ex * (workY[k] - e[0].y) + ey * (e[0].x - workX[k]);
            side[1] = ex * (workY[next] - e[0].y) + ey * (e[0].x - workX[next]);
            same[0] = side[0] * side[1];
            if (same[0] > 0.0f)
                continue;
            const Vec2 *f = &e[1];

            sx = workX[k] - workX[next];
            sy = workY[k] - workY[next];
            side[2] = sx * (e->y - workY[k]) + sy * (workX[k] - e->x);
            side[3] = sx * (e[1].y - workY[k]) + sy * (workX[k] - e[1].x);
            same[1] = side[2] * side[3];
            if (same[1] > 0.0f)
                continue;

            /* The end of the edge that stands inside, and the bisector of the walls there. */
            b.Set(workX[k], workY[k]);
            c.Set(workX[next], workY[next]);
            end = TriangleCross2D(&b, &c, f) > 0.0f;
            wall = o->edge[i];
            end ^= 1;
            wall += end;
            a.Set(wall[1].x - wall[0].x, wall[1].y - wall[0].y);
            d.Set(wall[-1].x - wall[0].x, wall[-1].y - wall[0].y);
            const Vec2 *p = &pts[pair + end];
            SetPair(&b.x, &b.y, workX[k] - p->x, workY[k] - p->y);
            c.Set(workX[next] - p->x, workY[next] - p->y);
            best = Sum(&a, &d);
            ang = -Atan2Poly(best.y, best.x);
            Turn(&b, ang);
            Turn(&c, ang);
            if (b.y * c.y > 0.0f)
                continue;
            float cut;
            if (b.y == 0.0f)
                cut = b.x;
            else if (c.y == 0.0f)
                cut = c.x;
            else
                cut = b.x - b.y * ((c.x - b.x) / (c.y - b.y));

            /* The lengths of the move and of the two vertices' ways are formed and not used. */
            Vec2 way = Diff(&stop, &start);
            float moveLen = Length(way);
            way.Set(workX[k] - fromX[k], workY[k] - fromY[k]);
            float wayLen = Length(way);
            next = (k + 1) % o->outline->n;
            way.Set(workX[next] - fromX[next], workY[next] - fromY[next]);
            float otherLen = Length(way);
            (void)moveLen;
            (void)wayLen;
            (void)otherLen;
            if (2314.81494140625f < cut)
                continue;
            if (cut <= reach)
                continue;
            reach = cut;
            bestEdge = i;
            if (end != 0) {
                for (int j = 0; j < o->count; j++) {
                    const GroundPoint *q = o->edge[j];
                    if (wall->x == q->x && wall->y == q->y)
                        bestEdge = j;
                }
            }
            backAng = ang;
            bestVert = k;
            back.x = -(cut + margin);
            back.y = 0.0f;
            Turn(&back, -ang);
        }
    }
    if (reach != 0.0f) {
        result = 2;
        best.x = margin;
        best.y = 0.0f;
        TurnBy(&best, AngleOf(-backAng));
        push->x = push->x + back.X();
        push->z = push->z + back.Y();
        contact.x = contact.x + (back.X() + best.X());
        contact.z = contact.z + (back.Y() + best.Y());
    }

    /* The outline after the second push against each edge that still cuts it. */
    if (result != 0) {
        at += back;
        for (i = 0; i < o->outline->n; i++) {
            toX[i] = toX[i] + back.X();
            toY[i] = toY[i] + back.Y();
        }
        xMin = at.x - (o->outline->r + o->outline->CentreLength());
        xMax = at.x + o->outline->r + o->outline->CentreLength();
        yMax = at.y + o->outline->r + o->outline->CentreLength();
        yMin = at.y - (o->outline->r + o->outline->CentreLength());
        for (k = 0; k < corners; k++) {
            pair = o->count + k;
            flags[pair].v = 0;
        }
        for (i = 0; i < o->count; i++) {
            wall = o->edge[i];
            k = i * 2;

            pts[k].Set(wall[0].x, wall[0].y);
            pts[k + 1].Set(wall[1].x, wall[1].y);
            unsigned short outside = 1;
            flags[i].v = outside;
            if (wall[0].x < xMin && wall[1].x < xMin)
                continue;
            if (xMax < wall[0].x && xMax < wall[1].x)
                continue;
            if (yMax < wall[0].y && yMax < wall[1].y)
                continue;
            if (wall[0].y < yMin && wall[1].y < yMin)
                continue;
            flags[i].v = 0;
        }
        for (i = 0; i < o->count; i++) {
            if (flags[i].v)
                continue;
            pair = i * 2;
            const Vec2 *edge = &pts[pair];
            ex = edge[0].x - edge[1].x;
            ey = edge[0].y - edge[1].y;
            for (k = 0; k < o->outline->n; k++) {
                const Vec2 *e = &pts[pair];
                next = (k + 1) % o->outline->n;

                side[0] = ex * (toY[k] - e[0].y) + ey * (e[0].x - toX[k]);
                side[1] = ex * (toY[next] - e[0].y) + ey * (e[0].x - toX[next]);
                same[0] = side[0] * side[1];
                if (same[0] > 0.0f)
                    continue;
                sx = toX[k] - toX[next];
                sy = toY[k] - toY[next];
                side[2] = sx * (e[0].y - toY[k]) + sy * (toX[k] - e[0].x);
                side[3] = sx * (e[1].y - toY[k]) + sy * (toX[k] - e[1].x);
                same[1] = side[2] * side[3];
                if (same[1] > 0.0f)
                    continue;
                break;
            }
            if (k < o->outline->n) {
                const Vec2 *e = &pts[pair];
                Vec2 out, end;

                /* The outline in the frame of the edge: x along it, y the depth behind it. */
                reach = 0.0f;
                out.x = 0.0f;
                out.y = 0.0f;
                b.Set(e[1].x - e[0].x, e[1].y - e[0].y);
                ang = -Atan2Poly(b.y, b.x);
                end.x = Length(b);
                end.y = 0.0f;
                for (k = 0; k < o->outline->n; k++) {
                    d.Set(toX[k] - e[0].x, toY[k] - e[0].y);
                    Turn(&d, ang);
                    workX[k] = d.X();
                    workY[k] = -d.Y();
                }

                /* The deepest vertex behind the edge. */
                for (k = 0; k < o->outline->n; k++) {
                    if (workY[k] < 0.0f)
                        continue;
                    if (workX[k] < 0.0f)
                        continue;
                    if (end.x < workX[k])
                        continue;
                    if (workY[k] <= reach)
                        continue;
                    bestEdge = i;
                    bestVert = k;
                    reach = workY[k];
                }

                /* The depth of the outline's sides at the edge's two ends. */
                for (k = 0; k < o->outline->n; k++) {
                    next = (k + 1) % o->outline->n;
                    short lo, hi;
                    float slope;

                    if (workX[k] < workX[next]) {
                        lo = k;
                        hi = next;
                    } else {
                        lo = next;
                        hi = k;
                    }
                    if (workX[lo] <= 0.0f && 0.0f <= workX[hi]) {
                        if (workX[hi] - workX[lo] < 9.999999747378752e-05f) {
                            gap = workY[k] < workY[next] ? workY[k] : workY[next];
                        } else {
                            slope = (workY[next] - workY[k]) / (workX[next] - workX[k]);
                            gap = workY[lo] - workX[lo] * slope;
                        }
                        if (gap <= reach)
                            continue;
                        bestEdge = i;
                        bestVert = k;
                        reach = gap;
                    }
                    if (workX[lo] <= end.x && end.x <= workX[hi]) {
                        if (workX[hi] - workX[lo] < 9.999999747378752e-05f) {
                            gap = workY[k] < workY[next] ? workY[k] : workY[next];
                        } else {
                            slope = (workY[next] - workY[k]) / (workX[next] - workX[k]);
                            gap = workY[lo] + (end.x - workX[lo]) * slope;
                        }
                        if (gap <= reach)
                            continue;
                        bestEdge = i;
                        bestVert = k;
                        reach = gap;
                    }
                }
                if (reach != 0.0f) {
                    result = 3;
                    out.x = 0.0f;
                    out.y = -(reach + margin);
                    Turn(&out, -ang);
                    d.x = 0.0f;
                    d.y = margin;
                    Turn(&d, -ang);
                    push->x = push->x - out.x;
                    push->z = push->z - out.y;
                    contact.x = contact.x - (out.x + d.x);
                    contact.z = contact.z - (out.y + d.y);
                    at -= out;
                    for (k = 0; k < o->outline->n; k++) {
                        toX[k] = toX[k] - out.X();
                        toY[k] = toY[k] - out.Y();
                    }
                    xMin = -(at.x + o->outline->r + o->outline->CentreLength());
                    xMax = at.x + o->outline->r + o->outline->CentreLength();
                    yMax = at.y + o->outline->r + o->outline->CentreLength();
                    yMin = -(at.y + o->outline->r + o->outline->CentreLength());
                    for (next = 0; next < corners; next++)
                        flags[i + 1 + next].v = 0;

                    /* Retail clears the flag in both places, so every later edge is tested. */
                    for (k = i + 1; k < o->count; k++) {
                        wall = o->edge[k];
                        pair = k * 2;

                        flags[k].v = 0;
                        if (wall[0].x < xMin && wall[1].x < xMin)
                            continue;
                        if (xMax < wall[0].x && xMax < wall[1].x)
                            continue;
                        if (yMax < wall[0].y && yMax < wall[1].y)
                            continue;
                        if (wall[0].y < yMin && wall[1].y < yMin)
                            continue;
                        flags[k].v = 0;
                    }
                }
            }
        }
    }

    /* The slide along the edge touched, or along the outline's own side. */
    Vec2 rest, along;
    Segment seg;
    Vec4 travel, slip;
    Angle turn;

    slip.w = slip.z = slip.y = slip.x = yMin = ang = turn.a = 0.0f;
    if (bestEdge != 0xffff) {
        if (result & 1) {
            wall = o->edge[bestEdge];

            a.Set(wall[1].x - wall[0].x, wall[1].y - wall[0].y);
            float edgeAng = Atan2Poly(a.y, a.x);
            float edgeBack = -edgeAng;
            d.Set(-push->x, -push->z);
            float pushAng = -Atan2Poly(d.y, d.x);
            gap = Length(d);
            SetWrapped(&turn, pushAng - edgeBack);
            MakePositive(&turn.a);
            best.x = gap * CosPolyReduced(turn.a);
            best.y = 0.0f;
            Turn(&best, edgeAng);
            ang = -Atan2Poly(best.y, best.x);
            rest.x = 0.0f;
            rest.y = margin;
            Turn(&rest, edgeAng);
            best += rest;
            slip.Set(best.x, 0.0f, best.y, 1.0f);
        } else {
            i = (bestVert + 1) % o->outline->n;
            a = OutlineVertex(o->outline, bestVert);
            d = OutlineVertex(o->outline, i);
            Turn(&a, -toAngle);
            Turn(&d, -toAngle);
            a.x = a.x + (to->x + push->x);
            a.y = a.y + (to->z + push->z);
            d.x = d.x + (to->x + push->x);
            d.y = d.y + (to->z + push->z);
            best = Diff(&d, &a);
            float sideAng = Atan2Poly(best.y, best.x);
            float sideBack = -sideAng;
            float len = Length(*push);
            turn.a = sideBack + Atan2Poly(-push->z, -push->x);
            along.x = len * CosPolyReduced(turn.a);
            along.y = 0.0f;
            Turn(&along, sideAng);
            ang = -Atan2Poly(along.y, along.x);
            rest.x = 0.0f;
            rest.y = -margin;
            Turn(&rest, sideAng);
            along += rest;
            slip.Set(along.x, 0.0f, along.y, 1.0f);
        }

        /* The edges around the slide, in its frame. */
        a.Set(to->x + push->x, to->z + push->z);
        yMax = o->outline->r + o->outline->CentreLength();
        xMin = -yMax;
        float slideEnd = Length(slip) - xMin;
        hitAny = 0;
        for (i = 0; i < o->count; i++) {
            wall = o->edge[i];
            k = i * 2;

            d.Set(wall[0].x, wall[0].y);
            d -= a;
            Turn(&d, ang);
            pts[k] = d;
            best.Set(wall[1].x, wall[1].y);
            best -= a;
            Turn(&best, ang);
            pts[k + 1] = best;
            unsigned short outside = 1;
            flags[i].v = outside;
            if (d.x < 0.0f && best.x < 0.0f)
                continue;
            if (slideEnd < d.x && slideEnd < best.x)
                continue;
            if (yMax < d.y && yMax < best.y)
                continue;
            if (d.y < xMin && best.y < xMin)
                continue;
            hitAny = 1;
            flags[i].v = 0;
        }
        if (hitAny) {
            bestLen = 0.0f;
            for (i = 0; i < o->outline->n; i++) {
                a = o->outline->v[i];
                TurnTo(&a, -toAngle);
                a += slip;
                TurnTo(&a, ang);
                toX[i] = a.X();
                toY[i] = a.Y();
            }
            for (i = 0; i < o->count; i++) {
                if (flags[i].v)
                    continue;
                pair = i * 2;
                const Vec2 *e = &pts[pair];

                seg.p[0].Set(e[0].x, e[0].y);
                seg.p[1].Set(e[1].x, e[1].y);
                seg.dir = Diff(&seg.p[1], &seg.p[0]);
                next = seg.p[0].y < seg.p[1].y;
                next ^= 1;
                for (k = 0; k < o->outline->n; k++) {
                    int after = (k + 1) % o->outline->n;
                    Vec2 bottom, top;

                    rest.Set(toX[k], toY[k]);
                    a.Set(toX[after], toY[after]);
                    if (rest.y < a.y) {
                        top = a;
                        bottom = rest;
                    } else {
                        top = rest;
                        bottom = a;
                    }
                    gap = TriangleCross2D(&seg.p[0], &seg.p[1], &a);
                    if (gap > 0.0f)
                        continue;
                    if (bottom.y > SegmentEnd(&seg, (next + 1) % 2)->y)
                        continue;
                    if (top.y < SegmentEnd(&seg, next)->y)
                        continue;

                    /* The gap along the slide at the lower and at the upper end of the overlap. */
                    float gapLow, gapHigh, slope;
                    if (bottom.y < SegmentEnd(&seg, next)->y) {
                        slope = (top.x - bottom.x) / (top.y - bottom.y);
                        gapLow = (bottom.x + (SegmentEnd(&seg, next)->y - bottom.y) * slope)
                                 - SegmentEnd(&seg, next)->x;
                    } else {
                        slope = (SegmentEnd(&seg, (next + 1) % 2)->x - SegmentEnd(&seg, next)->x)
                                / (SegmentEnd(&seg, (next + 1) % 2)->y - SegmentEnd(&seg, next)->y);
                        gapLow = -((SegmentEnd(&seg, next)->x + (bottom.y - SegmentEnd(&seg, next)->y) * slope)
                                   - bottom.x);
                    }
                    if (SegmentEnd(&seg, (next + 1) % 2)->y < top.y) {
                        slope = (top.x - bottom.x) / (top.y - bottom.y);
                        gapHigh = (bottom.x + (SegmentEnd(&seg, (next + 1) % 2)->y - bottom.y) * slope)
                                  - SegmentEnd(&seg, (next + 1) % 2)->x;
                    } else {
                        slope = (SegmentEnd(&seg, (next + 1) % 2)->x - SegmentEnd(&seg, next)->x)
                                / (SegmentEnd(&seg, (next + 1) % 2)->y - SegmentEnd(&seg, next)->y);
                        gapHigh = -((SegmentEnd(&seg, next)->x + (top.y - SegmentEnd(&seg, next)->y) * slope)
                                    - top.x);
                    }
                    gap = Larger(gapHigh, gapLow);
                    if (bestLen < gap) {
                        if (gap <= Length(slip)) {
                            bestEdge = i;
                            bestLen = gap;
                        }
                    }
                }
            }
            if (0.0f < bestLen) {
                best.x = -(bestLen + margin);
                best.y = 0.0f;
                Turn(&best, -ang);
                slip.x = slip.x + best.x;
                slip.z = slip.z + best.y;
            }
        }

        /* The added walls, against the vertices' ways along the slide. */
        unsigned short count = o->count;
        if (o->polyCount < count) {
            int first = bestEdge < o->polyCount ? o->polyCount : 0;
            Vec2 base, slid;

            base.Set(to->x + push->x, to->z + push->z);
            slid.Set(base.x + slip.x, base.y + slip.z);
            ang = -Atan2Poly(slip.z, slip.x);
            yMax = o->outline->r + o->outline->CentreLength();
            xMin = -yMax;
            xMax = Length(d) - xMin;
            hitAny = 0;
            for (i = first; i < count; i++) {
                wall = o->edge[i];
                k = i * 2;

                SetPair(&pts[k].x, &pts[k].y, wall[0].x, wall[0].y);
                d = pts[k];
                d -= base;
                Turn(&d, ang);
                pts[k + 1].Set(wall[1].x, wall[1].y);
                best = pts[k + 1];
                best -= base;
                Turn(&best, ang);
                unsigned short outside = 1;
                flags[i].v = outside;
                if (d.x < xMin && best.x < xMin)
                    continue;
                if (xMax < d.x && xMax < best.x)
                    continue;
                if (yMax < d.y && yMax < best.y)
                    continue;
                if (d.y < xMin && best.y < xMin)
                    continue;
                hitAny = 1;
                flags[i].v = 0;
            }
            if (hitAny) {
                bestLen = 0.0f;
                best.x = 0.0f;
                best.y = 0.0f;
                for (i = 0; i < o->outline->n; i++) {
                    a = OutlineVertex(o->outline, i);
                    Turn(&a, -toAngle);
                    a += base;
                    fromX[i] = a.X();
                    fromY[i] = a.Y();
                    toX[i] = a.X() + slip.X();
                    toY[i] = a.Y() + slip.Z();
                }
                for (i = first; i < count; i++) {
                    pair = i * 2;
                    if (flags[i].v)
                        continue;
                    const Vec2 *edge = &pts[pair];
                    ex = edge[0].x - edge[1].x;
                    ey = edge[0].y - edge[1].y;
                    for (k = 0; k < o->outline->n; k++) {
                        const Vec2 *e = &pts[pair];

                        side[0] = ex * (fromY[k] - e[0].y) + ey * (e[0].x - fromX[k]);
                        side[1] = ex * (toY[k] - e[0].y) + ey * (e[0].x - toX[k]);
                        same[0] = side[0] * side[1];
                        if (same[0] > 0.0f)
                            continue;
                        sx = fromX[k] - toX[k];
                        sy = fromY[k] - toY[k];
                        side[2] = sx * (e[0].y - fromY[k]) + sy * (fromX[k] - e[0].x);
                        side[3] = sx * (e[1].y - fromY[k]) + sy * (fromX[k] - e[1].x);
                        same[1] = side[2] * side[3];
                        if (same[1] > 0.0f)
                            continue;
                        depth[0] = Abs(side[0]);
                        depth[1] = Abs(side[1]);
                        if (depth[0] == 0.0f && depth[1] == 0.0f) {
                            if (fromX[k] == toX[k]) {
                                side[0] = e[0].y - fromY[k];
                                side[1] = e[1].y - fromY[k];
                                if (side[0] < side[1])
                                    d.Set(e[0].x - fromX[k], side[0]);
                                else
                                    d.Set(e[1].x - fromX[k], side[1]);
                            } else {
                                side[0] = e[0].x - fromX[k];
                                side[1] = e[1].x - fromX[k];
                                if (side[0] < side[1])
                                    d.Set(side[0], e[0].y - fromY[k]);
                                else
                                    d.Set(side[0], e[1].y - fromY[k]);
                            }
                        } else {
                            float part = depth[1] / (depth[0] + depth[1]);
                            d.Set((fromX[k] - toX[k]) * part, (fromY[k] - toY[k]) * part);
                        }
                        if (bestLen < Length(d)) {
                            bestLen = Length(d);
                            best = d;
                            best = Normalize(&best);
                            best *= margin;
                            best += d;
                        }
                    }
                }
                slip.x = slip.x + best.x;
                slip.z = slip.z + best.y;
            }
        }
        push->x = push->x + slip.x;
        push->z = push->z + slip.z;
        contact.x = contact.x + slip.x;
        contact.z = contact.z + slip.z;
    }

    /* The contact: the way to the point touched, along the edge, no longer than the move. */
    travel.w = travel.z = travel.y = travel.x = same[0] = same[1] = 0.0f;
    if (result != 0) {
        Vec4 rel;

        float px = to->x + push->x;
        float pz = to->z + push->z;
        float height = g_mapManager.Areas()->GetHeightBelow(px, to->y + push->y, pz);
        same[0] = g_mapManager.Areas()->GetHeightBelow(to->x, to->y, to->z);
        SetCoord(&push->y, height - same[0]);
        SetCoord(&contact.y, height - same[0]);
        Vec4 point = *to + contact;
        wall = o->edge[bestEdge];
        a.Set(wall[1].x - wall[0].x, wall[1].y - wall[0].y);
        float edgeAng = Atan2Poly(a.y, a.x);
        float edgeBack = -edgeAng;
        rel = point - *to;
        TurnGround(&rel, edgeAng);
        if (rel.x * rel.x + rel.z * rel.z < 9.999999747378752e-05f) {
            rel.y = 0.0f;
        } else {
            float slope = rel.z / __builtin_sqrtf(rel.x * rel.x + rel.z * rel.z);
            if (slope < 0.0f)
                slope = -slope;
            rel.y = rel.y * slope;
        }
        travel = *to - *from;
        if (Length(rel) > Length(travel)) {
            same[1] = Length(travel) / Length(rel);
            rel *= same[1];
        }
        SetCoord(&rel.y, Smaller(rel.y, 163.3333740234375f));
        rel.x = 0.0f;
        TurnGround(&rel, edgeBack);
        *slide = rel;
        i = (bestVert + 1) % o->outline->n;
        a = OutlineVertex(o->outline, bestVert);
        *contactAngle = -Atan2Poly(a.x, -a.y);
        *speed = Length(*slide) * 0.009999999776482582f;

        /* The edge touched, or the next one when it has no length. */
        a.Set(to->x - from->x, to->z - from->z);
        wall = o->edge[bestEdge];
        if (wall[1].x == wall[0].x && wall[1].y == wall[0].y)
            wall = o->edge[bestEdge + 1];
        edgeDir->Set(wall[1].x - wall[0].x, 0.0f, wall[1].y - wall[0].y, 1.0f);
        *edgeDir *= 1.0f / Length(*edgeDir);
        end0->Set(wall[0].x, 0.0f, wall[0].y, 1.0f);
        end1->Set(wall[1].x, 0.0f, wall[1].y, 1.0f);
    }
    return result;
}

/* @implements 0x0b6710 us PushFromWallsNoEdge
   WHAT IT DOES: PushOutlineFromWalls for a caller that does not want the edge's two ends. */
extern "C" int PushFromWallsNoEdge(PlaneList *o, const Vec4 *to, const Vec4 *from, Vec4 *push, Vec4 *slide,
                                   float *contactAngle, float *speed, Vec4 *edgeDir, float toAngle,
                                   float fromAngle)
{
    Vec4 end0, end1;

    return PushOutlineFromWalls(o, to, from, toAngle, fromAngle, push, slide, contactAngle, speed, edgeDir,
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
