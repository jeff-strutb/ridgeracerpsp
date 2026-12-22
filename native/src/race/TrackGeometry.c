/* TrackGeometry.c: geometry seen from above, and what keeps cars and cameras out of the walls. A Vec2 is x
 * and z. A wall is a side of a longer run of corners: its two ends are followed and preceded by those of its
 * neighbours. */
#include "race/TrackGeometry.h"

#include "race/MapManager.h"
#include "race/WallHit.h"

#define NO_EDGE 0xffff

/* ---- small vectors ---- */
static inline Vec2 V2(float x, float y)
{
    Vec2 r = { x, y };
    return r;
}

static inline Vec2 Diff(Vec2 a, Vec2 b)
{
    return V2(a.x - b.x, a.y - b.y);
}

static inline Vec2 Sum(Vec2 a, Vec2 b)
{
    return V2(a.x + b.x, a.y + b.y);
}

static inline Vec2 Scaled(float s, Vec2 v)
{
    return V2(s * v.x, s * v.y);
}

static inline float Dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

static inline float Length(Vec2 v)
{
    return sqrtf(v.x * v.x + v.y * v.y);
}

static inline Vec2 Normalized(Vec2 v)
{
    return Scaled(1.0f / Length(v), v);
}

/* v made longer by more. */
static inline Vec2 Lengthened(Vec2 v, float more)
{
    return Sum(Scaled(more, Normalized(v)), v);
}

static inline float Size(float x)
{
    return x < 0.0f ? -x : x;
}

static inline Angle Wrapped(float x)
{
    Angle a = { x };
    WrapAngleSplitTurn(&a);
    return a;
}

static inline Vec2 Turned(Vec2 v, float by)
{
    RotatePair(Wrapped(by), &v.x, &v.y);
    return v;
}

static inline float Length3(Vec4 v)
{
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* A point or a direction on the ground. */
static inline Vec4 Ground(Vec2 v)
{
    Vec4 r = { v.x, 0.0f, v.y, 1.0f };
    return r;
}

static inline Vec2 Above(const Vec4 *v)
{
    return V2(v->x, v->z);
}

/* ---- edges ---- */
/* The unit normal of the edge a b, on c's side; zero for an edge without length or a c in line with it. */
static Vec2 SideNormal(Vec2 ab, Vec2 ac)
{
    float side = ab.x * ac.y - ab.y * ac.x;
    Vec2 n = V2(-ab.y * side, ab.x * side);

    if (Length(n) != 0.0f)
        n = Normalized(n);
    return n;
}

/* @from 0x0b1270
   The unit normal of the edge a b, on c's side. */
Vec2 EdgeUnitNormal(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    return SideNormal(Diff(*b, *a), Diff(*c, *a));
}

/* @from 0x0b1400
   The part of the way from a to c along a unit direction. */
Vec2 ProjectOnNormal(const Vec2 *a, const Vec2 *b, const Vec2 *c, const Vec2 *dir)
{
    (void)b;
    return Scaled(Dot(Diff(*c, *a), *dir), *dir);
}

/* @from 0x0b1470
   The shortest vector from an edge to c: square to it, or from the end that c lies beyond. */
Vec2 VectorFromEdge(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    Vec2 ab = Diff(*b, *a);
    Vec2 ac = Diff(*c, *a);
    Vec2 bc = Diff(*c, *b);
    Vec2 n = SideNormal(ab, ac);
    Vec2 r = Scaled(Dot(ac, n), n);
    Vec2 foot = Sum(ab, r);

    if (Length(ac) > Length(foot))
        r = bc;
    else if (Length(bc) > Length(foot))
        r = ac;
    return r;
}

/* @from 0x0b17ac
   The vector from the line through a and b to c, square to the line. */
Vec2 VectorFromLine(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    Vec2 ac = Diff(*c, *a);
    Vec2 n = SideNormal(Diff(*b, *a), ac);
    return Scaled(Dot(ac, n), n);
}

/* Whether q's foot on p falls outside p. */
static int OutsideSpan(Vec2 p, Vec2 q)
{
    float ang = -Atan2Poly(p.y, p.x);

    p = Turned(p, ang);
    q = Turned(q, ang);
    if (q.x < 0.0f)
        return 1;
    if (p.x < q.x)
        return 1;
    return 0;
}

/* @from 0x0b1988
   Whether c lies beyond either end of the edge a b. */
int IsOutsideEdgeSpan(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    return OutsideSpan(Diff(*b, *a), Diff(*c, *a));
}

/* @from 0x0b1a78
   The same for a vector a and a point b, from the origin. */
int IsOutsideVectorSpan(const Vec2 *a, const Vec2 *b)
{
    return OutsideSpan(*a, *b);
}

/* @from 0x0b1b28
   The cross product of the ways from a to b and to c. */
float TriangleCross2D(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    Vec2 ab = Diff(*b, *a), ac = Diff(*c, *a);
    return ab.x * ac.y - ab.y * ac.x;
}

/* ---- the list of walls ---- */
/* @from 0x0b1ba8
   Chooses which of the model's outlines the list tests. */
void SelectOutline(PlaneList *o, const CarHitData *model, int first)
{
    o->outline = (first & 1) ? &model->wall : &model->car;
}

/* @from 0x0b1bc0
   Collects the walls near a point and drops the ones without length. */
int CollectPlanes(PlaneList *o, int area, float x, float z)
{
    Vec4 pos = { x, 0.0f, z, 1.0f };
    int32_t nPoly;

    o->count = WallHitManager_FindPolygonsAndAddedWalls(&g_wallHit, o->edge, &pos, area, &nPoly);
    o->polyCount = nPoly;
    for (int i = 0; i < o->count;) {
        const Vec2 *e = o->edge[i];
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

/* The wall nearest to a point and the vector to it; -1, and 50000 both ways, when all are further away. */
static int NearestEdge(const PlaneList *o, const Vec4 *pos, Vec2 *out)
{
    Vec2 p = Above(pos);
    float best = 50000.0f;
    int edge = -1;

    *out = V2(50000.0f, 50000.0f);
    for (int i = 0; i < o->count; i++) {
        const Vec2 *e = o->edge[i];
        Vec2 d = VectorFromEdge(&e[0], &e[1], &p);
        if (best <= Length(d))
            continue;
        best = Length(d);
        *out = V2(-d.x, -d.y);
        edge = i;
    }
    return edge;
}

/* @from 0x0b1ccc
   The vector from a point to the nearest wall. */
int NearestEdgeVector(const PlaneList *o, const Vec4 *pos, Vec4 *out)
{
    Vec2 v;
    int edge = NearestEdge(o, pos, &v);

    *out = Ground(v);
    return edge >= 0;
}

/* @from 0x0b1e9c
   The same, with the wall's two ends when there is one. */
int FindNearestEdge(const PlaneList *o, const Vec4 *pos, Vec4 *out, Vec4 *end0, Vec4 *end1)
{
    Vec2 v;
    int edge = NearestEdge(o, pos, &v);

    *out = Ground(v);
    if (edge < 0)
        return 0;
    *end0 = Ground(o->edge[edge][0]);
    *end1 = Ground(o->edge[edge][1]);
    return 1;
}

/* ---- a move against a wall ---- */
/* Which side of the line through base along d a point is on. */
static inline float Side(Vec2 d, Vec2 base, Vec2 p)
{
    return d.x * (p.y - base.y) + d.y * (base.x - p.x);
}

/* A segment against a wall: neither product is positive when they cross. */
typedef struct Crossing {
    float ends;         /* the wall's ends are on both sides of the segment */
    float edge;         /* the segment's ends are on both sides of the wall */
    float depth0;       /* how far p and q are from the wall */
    float depth1;
} Crossing;

static Crossing Cross(const Vec2 *e, Vec2 p, Vec2 q)
{
    Vec2 along = Diff(e[0], e[1]);
    Vec2 way = Diff(p, q);
    float s0 = Side(along, e[0], p);
    float s1 = Side(along, e[0], q);
    Crossing c;

    c.edge = s0 * s1;
    c.ends = Side(way, p, e[0]) * Side(way, p, e[1]);
    c.depth0 = Size(s0);
    c.depth1 = Size(s1);
    return c;
}

/* The part of a move from q to p that lies beyond a wall it crosses. When the move runs along the wall:
   the way to the wall's nearer end. asCamera: the two searches below take the first end's height with the
   second end there. */
static Vec2 PartBeyond(const Vec2 *e, Vec2 p, Vec2 q, Crossing c, bool asCamera)
{
    float part;

    if (c.depth0 == 0.0f && c.depth1 == 0.0f) {
        if (p.x == q.x) {
            float s0 = e[0].y - p.y;
            float s1 = e[1].y - p.y;
            if (s0 < s1)
                return V2(e[0].x - p.x, s0);
            return V2(e[1].x - p.x, asCamera ? s0 : s1);
        } else {
            float s0 = e[0].x - p.x;
            float s1 = e[1].x - p.x;
            if (s0 < s1)
                return V2(s0, e[0].y - p.y);
            return V2(s0, e[1].y - p.y);
        }
    }
    part = c.depth1 / (c.depth0 + c.depth1);
    return V2((p.x - q.x) * part, (p.y - q.y) * part);
}

/* The longest part of a move that lies beyond a wall it crosses, and margin more. Returns the wall, -1
   when the move crosses none. */
static int LongestPartBeyond(const PlaneList *o, Vec2 from, Vec2 to, float margin, Vec2 *out)
{
    float bestLen = 0.0f;
    int edge = -1;

    *out = V2(0.0f, 0.0f);
    for (int i = 0; i < o->count; i++) {
        const Vec2 *e = o->edge[i];
        Crossing c = Cross(e, to, from);
        Vec2 d;

        if (c.ends > 0.0f || c.edge > 0.0f)
            continue;
        d = PartBeyond(e, to, from, c, true);
        if (bestLen < Length(d)) {
            bestLen = Length(d);
            *out = Lengthened(d, margin);
            edge = i;
        }
    }
    return edge;
}

/* @from 0x0b20d8
   FindWallSlide with the correction as a point on the ground. */
int SlideAlongWalls(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec4 *out, float margin)
{
    Vec2 t;
    int found = FindWallSlide(o, from, to, &t, margin);

    *out = Ground(t);
    return found;
}

/* @from 0x0b2120
   Finds how far a move through the walls has to be put back, and lets it slide along the wall. The part
   beyond the farthest wall comes first; what of it runs along the wall is then given back, but no further
   than the next wall when that one turns inwards and is crossed by the slide. */
int FindWallSlide(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec2 *out, float margin)
{
    const float pi = 3.1415927410125732f;
    const Vec2 *e;
    Vec2 slide, d;
    float edgeAng, back, bend, len;
    Angle turn, corner;
    int edge = LongestPartBeyond(o, Above(from), Above(to), margin, out);

    if (edge < 0)
        return 0;
    e = o->edge[edge];
    d = Diff(e[1], e[0]);
    edgeAng = Atan2Poly(d.y, d.x);
    back = -edgeAng;
    d = V2(-out->x, -out->y);
    turn.a = -Atan2Poly(d.y, d.x);
    len = Length(d);
    turn = Wrapped(turn.a - back);
    if (turn.a < 0.0f)
        turn.a = -turn.a;

    /* The slide along the wall, with the margin off it. */
    slide = Turned(V2(len * CosPolyReduced(turn.a), 0.0f), edgeAng);
    slide = Sum(slide, Turned(V2(0.0f, margin), edgeAng));

    /* The neighbouring wall on the side of the slide, and its angle to this one. */
    if (turn.a < 1.5707963705062866f) {
        e++;
        d = Diff(e[1], e[0]);
        bend = -Atan2Poly(d.y, d.x) - back;
    } else {
        e--;
        d = Diff(e[1], e[0]);
        bend = back + Atan2Poly(d.y, d.x);
    }
    corner = Wrapped(bend);
    if (corner.a < -1.5717964172363281f)
        corner.a = corner.a + pi;
    if (corner.a > 1.5717964172363281f)
        corner.a = corner.a - pi;
    if (corner.a < 0.0f) {
        Vec2 p = V2(from->x + out->x, from->z + out->y);
        Crossing c = Cross(e, p, Sum(p, slide));
        if (c.ends <= 0.0f && c.edge <= 0.0f) {
            float part = c.depth0 / (c.depth0 + c.depth1);
            slide = Scaled(part, slide);
            slide = Sum(slide, Scaled(margin, Normalized(V2(-slide.x, -slide.y))));
        }
    }
    *out = Sum(*out, slide);
    return 1;
}

/* @from 0x0b2a00
   Finds how far a move through the walls has to be put back, five units more than the part beyond the
   farthest one, and that wall's normal. */
int WalkSegmentAgainstPlanes(const PlaneList *o, const Vec4 *from, const Vec4 *to, Vec4 *out, Vec4 *normal)
{
    Vec2 best, dir;
    int edge = LongestPartBeyond(o, Above(from), Above(to), 5.0f, &best);

    out->x = best.x;
    out->y = 0.0f;
    out->z = best.y;
    if (edge < 0)
        return 0;
    dir = Normalized(Diff(o->edge[edge][1], o->edge[edge][0]));
    *normal = Ground(Turned(V2(0.0f, 1.0f), Atan2PolyUnchecked(dir.y, dir.x)));
    return 1;
}

/* ---- an outline against the walls ---- */
/* The walls in the frame a part of the work is done in, and which of them can be left out. */
typedef struct WallSet {
    Vec2 pts[128];              /* two a wall */
    bool outside[64];
} WallSet;

typedef struct Box {
    float xMin, xMax, yMin, yMax;
} Box;

/* Whether both ends lie beyond the same side of the box. */
static bool MissesBox(Vec2 a, Vec2 b, const Box *box)
{
    if (a.x < box->xMin && b.x < box->xMin)
        return true;
    if (box->xMax < a.x && box->xMax < b.x)
        return true;
    if (box->yMax < a.y && box->yMax < b.y)
        return true;
    if (a.y < box->yMin && b.y < box->yMin)
        return true;
    return false;
}

/* Marks the walls first and up that miss a box in the frame at origin turned by ang. Returns whether any
   is left. The points stay as they are. */
static bool MarkWalls(WallSet *w, int first, int count, Vec2 origin, float ang, const Box *box)
{
    bool any = false;

    for (int i = first; i < count; i++) {
        Vec2 a = Turned(Diff(w->pts[i * 2], origin), ang);
        Vec2 b = Turned(Diff(w->pts[i * 2 + 1], origin), ang);
        w->outside[i] = MissesBox(a, b, box);
        if (!w->outside[i])
            any = true;
    }
    return any;
}

static void CopyWalls(WallSet *w, const PlaneList *o, int first)
{
    for (int i = first; i < o->count; i++) {
        w->pts[i * 2] = o->edge[i][0];
        w->pts[i * 2 + 1] = o->edge[i][1];
    }
}

/* A corner of the outline from the car's own centre. */
static inline Vec2 Corner(const Outline *l, int i)
{
    return V2(l->v[i].x + l->centre.x, l->v[i].y + l->centre.y);
}

/* The depth of the outline's side a b behind the wall's start (x = 0) and at its end (x); lo and hi are the
   same two corners from left to right. */
static float DepthAtStart(Vec2 a, Vec2 b, Vec2 lo, Vec2 hi)
{
    if (hi.x - lo.x < 9.999999747378752e-05f)
        return a.y < b.y ? a.y : b.y;
    return lo.y - lo.x * ((b.y - a.y) / (b.x - a.x));
}

static float DepthAtEnd(Vec2 a, Vec2 b, Vec2 lo, Vec2 hi, float x)
{
    if (hi.x - lo.x < 9.999999747378752e-05f)
        return a.y < b.y ? a.y : b.y;
    return lo.y + (x - lo.x) * ((b.y - a.y) / (b.x - a.x));
}

/* @from 0x0b2f18
   Moves an outline from one position and heading to another and finds the push that keeps it out of the
   walls. In turn: each corner's way against each wall; the outline's sides against the walls' ends, which
   are moved out along the bisector there; the outline against each wall that still cuts it. The push is
   then made to slide along what was touched, no further than the next wall, and the contact is worked out
   from it. */
int PushOutlineFromWalls(PlaneList *o, const Vec4 *to, float toAngle, const Vec4 *from, float fromAngle,
                         Vec4 *push, Vec4 *slide, float *contactAngle, float *speed, Vec4 *edgeDir,
                         Vec4 *end0, Vec4 *end1)
{
    const float margin = 10.0f;
    const Outline *l = o->outline;
    const int n = l->count;
    const Vec2 start = Above(from), stop = Above(to);
    const float radius = l->radius + sqrtf(l->centre.x * l->centre.x + l->centre.y * l->centre.y);
    const float centreLen = sqrtf(l->centre.x * l->centre.x + l->centre.y * l->centre.y);
    WallSet w;
    Box box;
    Vec2 was[16], is[16], work[16];     /* the outline before the move, after it, and in some other frame */
    Vec2 at = stop, best, back = { 0.0f, 0.0f }, d, a, lastWall;
    Vec4 contact = { 0.0f, 0.0f, 0.0f, 0.0f };
    Vec4 slip = { 0.0f, 0.0f, 0.0f, 0.0f };
    Vec4 rel, travel;
    const Vec2 *wall;
    int bestEdge = NO_EDGE, bestVert = NO_EDGE;
    int result = 0, first;
    float ang, bestLen, reach, backAng = 0.0f;
    float edgeAng, edgeBack, height, heightTo;

    *push = contact;
    *slide = contact;
    *contactAngle = 0.0f;
    *speed = 0.0f;
    if (o->count == 0)
        return 0;

    /* The walls around the way from start to stop. */
    CopyWalls(&w, o, 0);
    d = Diff(stop, start);
    ang = -Atan2Poly(d.y, d.x);
    box.yMax = radius;
    box.xMin = box.yMin = -radius;
    box.xMax = Length(d) - box.xMin;
    if (!MarkWalls(&w, 0, o->count, start, ang, &box))
        return 0;

    for (int i = 0; i < n; i++) {
        was[i] = Sum(Turned(l->v[i], -fromAngle), start);
        is[i] = Sum(Turned(l->v[i], -toAngle), stop);
    }

    /* Each corner's way against each wall left. */
    best = V2(0.0f, 0.0f);
    bestLen = 0.0f;
    for (int i = 0; i < o->count; i++) {
        const Vec2 *e = &w.pts[i * 2];
        if (w.outside[i])
            continue;
        for (int k = 0; k < n; k++) {
            Crossing c = Cross(e, was[k], is[k]);
            if (c.edge > 0.0f || c.ends > 0.0f)
                continue;
            d = PartBeyond(e, was[k], is[k], c, false);
            if (bestLen < Length(d)) {
                bestLen = Length(d);
                bestEdge = i;
                bestVert = k;
                best = Lengthened(d, margin);
                contact.x = d.x;
                contact.z = d.y;
            }
        }
    }
    push->x = best.x;
    push->z = best.y;
    if (bestEdge != NO_EDGE) {
        /* The walls around the pushed move. */
        result = 1;
        at = Sum(at, best);
        for (int i = 0; i < n; i++)
            is[i] = Sum(is[i], best);
        d = Diff(at, start);
        ang = -Atan2Poly(d.y, d.x);
        box.xMin = box.yMin = -radius;
        box.xMax = Length(d) + l->radius + centreLen;
        box.yMax = radius;
        MarkWalls(&w, 0, o->count, start, ang, &box);
    }

    /* The outline's sides against the ends of the walls. */
    reach = 0.0f;
    for (int i = 0; i < o->count; i++) {
        const Vec2 *e = &w.pts[i * 2];
        if (w.outside[i])
            continue;
        for (int k = 0; k < n; k++) {
            int next = (k + 1) % n, end;
            Crossing c = Cross(e, is[k], is[next]);
            Vec2 b, g;
            float cut;

            if (c.edge > 0.0f || c.ends > 0.0f)
                continue;
            /* The end that stands inside, and the bisector of the two walls that meet there. */
            end = !(TriangleCross2D(&is[k], &is[next], &e[1]) > 0.0f);
            wall = o->edge[i] + end;
            b = Diff(is[k], e[end]);
            g = Diff(is[next], e[end]);
            a = Sum(Diff(wall[1], wall[0]), Diff(wall[-1], wall[0]));
            ang = -Atan2Poly(a.y, a.x);
            b = Turned(b, ang);
            g = Turned(g, ang);
            if (b.y * g.y > 0.0f)
                continue;
            if (b.y == 0.0f)
                cut = b.x;
            else if (g.y == 0.0f)
                cut = g.x;
            else
                cut = b.x - b.y * ((g.x - b.x) / (g.y - b.y));
            if (2314.81494140625f < cut)
                continue;
            if (cut <= reach)
                continue;
            reach = cut;
            bestEdge = i;
            if (end != 0) {
                for (int j = 0; j < o->count; j++) {
                    const Vec2 *q = o->edge[j];
                    if (wall->x == q->x && wall->y == q->y)
                        bestEdge = j;
                }
            }
            backAng = ang;
            bestVert = k;
            back = Turned(V2(-(cut + margin), 0.0f), -ang);
        }
    }
    if (reach != 0.0f) {
        result = 2;
        best = Turned(V2(margin, 0.0f), -backAng);
        push->x = push->x + back.x;
        push->z = push->z + back.y;
        contact.x = contact.x + (back.x + best.x);
        contact.z = contact.z + (back.y + best.y);
    }

    /* The outline after both pushes against each wall that still cuts it. */
    if (result != 0) {
        at = Sum(at, back);
        for (int i = 0; i < n; i++)
            is[i] = Sum(is[i], back);
        box.xMin = at.x - radius;
        box.xMax = at.x + l->radius + centreLen;
        box.yMax = at.y + l->radius + centreLen;
        box.yMin = at.y - radius;
        for (int i = 0; i < o->count; i++)
            w.outside[i] = MissesBox(o->edge[i][0], o->edge[i][1], &box);
        for (int i = 0; i < o->count; i++) {
            const Vec2 *e = &w.pts[i * 2];
            bool cuts = false;
            float endX;

            if (w.outside[i])
                continue;
            for (int k = 0; k < n && !cuts; k++) {
                Crossing c = Cross(e, is[k], is[(k + 1) % n]);
                cuts = !(c.edge > 0.0f) && !(c.ends > 0.0f);
            }
            if (!cuts)
                continue;

            /* The outline in the frame of the wall: x along it, y the depth behind it. */
            reach = 0.0f;
            d = Diff(e[1], e[0]);
            ang = -Atan2Poly(d.y, d.x);
            endX = Length(d);
            for (int k = 0; k < n; k++) {
                d = Turned(Diff(is[k], e[0]), ang);
                work[k] = V2(d.x, -d.y);
            }
            /* The deepest corner, */
            for (int k = 0; k < n; k++) {
                if (work[k].y < 0.0f || work[k].x < 0.0f || endX < work[k].x)
                    continue;
                if (work[k].y <= reach)
                    continue;
                bestEdge = i;
                bestVert = k;
                reach = work[k].y;
            }
            /* and the depth of the sides at the wall's two ends. A side that is not the deepest at the
               first end is not looked at for the second. */
            for (int k = 0; k < n; k++) {
                Vec2 p = work[k], q = work[(k + 1) % n];
                Vec2 lo = p.x < q.x ? p : q, hi = p.x < q.x ? q : p;
                float gap;

                if (lo.x <= 0.0f && 0.0f <= hi.x) {
                    gap = DepthAtStart(p, q, lo, hi);
                    if (gap <= reach)
                        continue;
                    bestEdge = i;
                    bestVert = k;
                    reach = gap;
                }
                if (lo.x <= endX && endX <= hi.x) {
                    gap = DepthAtEnd(p, q, lo, hi, endX);
                    if (gap <= reach)
                        continue;
                    bestEdge = i;
                    bestVert = k;
                    reach = gap;
                }
            }
            if (reach != 0.0f) {
                Vec2 out = Turned(V2(0.0f, -(reach + margin)), -ang);
                result = 3;
                d = Turned(V2(0.0f, margin), -ang);
                push->x = push->x - out.x;
                push->z = push->z - out.y;
                contact.x = contact.x - (out.x + d.x);
                contact.z = contact.z - (out.y + d.y);
                at = Diff(at, out);
                for (int k = 0; k < n; k++)
                    is[k] = Diff(is[k], out);
                /* From here on every wall is tested, wherever it is. */
                for (int k = i + 1; k < o->count; k++)
                    w.outside[k] = false;
            }
        }
    }

    if (bestEdge != NO_EDGE) {
        bool any = false;
        Angle turn;

        if (result & 1) {
            /* The slide along the wall touched, */
            Vec2 off;
            wall = o->edge[bestEdge];
            a = Diff(wall[1], wall[0]);
            edgeAng = Atan2Poly(a.y, a.x);
            edgeBack = -edgeAng;
            d = V2(-push->x, -push->z);
            turn = Wrapped(-Atan2Poly(d.y, d.x) - edgeBack);
            if (turn.a < 0.0f)
                turn.a = -turn.a;
            best = Turned(V2(Length(d) * CosPolyReduced(turn.a), 0.0f), edgeAng);
            ang = -Atan2Poly(best.y, best.x);
            off = Turned(V2(0.0f, margin), edgeAng);
            slip = Ground(Sum(best, off));
        } else {
            /* or along the outline's own side. */
            Vec2 off;
            float sideAng, sideBack;
            a = Turned(Corner(l, bestVert), -toAngle);
            d = Turned(Corner(l, (bestVert + 1) % n), -toAngle);
            a = V2(a.x + (to->x + push->x), a.y + (to->z + push->z));
            d = V2(d.x + (to->x + push->x), d.y + (to->z + push->z));
            best = Diff(d, a);
            sideAng = Atan2Poly(best.y, best.x);
            sideBack = -sideAng;
            turn.a = sideBack + Atan2Poly(-push->z, -push->x);
            best = Turned(V2(Length3(*push) * CosPolyReduced(turn.a), 0.0f), sideAng);
            ang = -Atan2Poly(best.y, best.x);
            off = Turned(V2(0.0f, -margin), sideAng);
            slip = Ground(Sum(best, off));
        }

        /* The walls around the slide, in its frame. */
        a = V2(to->x + push->x, to->z + push->z);
        box.yMax = radius;
        box.yMin = -radius;
        box.xMin = 0.0f;
        box.xMax = Length3(slip) - box.yMin;
        for (int i = 0; i < o->count; i++) {
            w.pts[i * 2] = Turned(Diff(o->edge[i][0], a), ang);
            w.pts[i * 2 + 1] = Turned(Diff(o->edge[i][1], a), ang);
            w.outside[i] = MissesBox(w.pts[i * 2], w.pts[i * 2 + 1], &box);
            if (!w.outside[i])
                any = true;
        }
        lastWall = w.pts[(o->count - 1) * 2];
        if (any) {
            /* How far each side of the outline, at the slide's end, is past a wall. */
            bestLen = 0.0f;
            for (int i = 0; i < n; i++)
                work[i] = Turned(Sum(Turned(l->v[i], -toAngle), Above(&slip)), ang);
            for (int i = 0; i < o->count; i++) {
                const Vec2 *e = &w.pts[i * 2];
                Vec2 lo, hi;

                if (w.outside[i])
                    continue;
                lo = e[0].y < e[1].y ? e[0] : e[1];
                hi = e[0].y < e[1].y ? e[1] : e[0];
                for (int k = 0; k < n; k++) {
                    Vec2 p = work[k], q = work[(k + 1) % n], bottom, top;
                    float gapLow, gapHigh, gap;

                    if (p.y < q.y) {
                        top = q;
                        bottom = p;
                    } else {
                        top = p;
                        bottom = q;
                    }
                    if (TriangleCross2D(&e[0], &e[1], &q) > 0.0f)
                        continue;
                    if (bottom.y > hi.y)
                        continue;
                    if (top.y < lo.y)
                        continue;
                    if (bottom.y < lo.y)
                        gapLow = (bottom.x + (lo.y - bottom.y) * ((top.x - bottom.x) / (top.y - bottom.y))) - lo.x;
                    else
                        gapLow = -((lo.x + (bottom.y - lo.y) * ((hi.x - lo.x) / (hi.y - lo.y))) - bottom.x);
                    if (hi.y < top.y)
                        gapHigh = (bottom.x + (hi.y - bottom.y) * ((top.x - bottom.x) / (top.y - bottom.y))) - hi.x;
                    else
                        gapHigh = -((lo.x + (top.y - lo.y) * ((hi.x - lo.x) / (hi.y - lo.y))) - top.x);
                    gap = gapHigh < gapLow ? gapLow : gapHigh;
                    if (bestLen < gap && gap <= Length3(slip)) {
                        bestEdge = i;
                        bestLen = gap;
                    }
                }
            }
            if (0.0f < bestLen) {
                best = Turned(V2(-(bestLen + margin), 0.0f), -ang);
                slip.x = slip.x + best.x;
                slip.z = slip.z + best.y;
            }
        }

        /* Walls added at run time, against the corners' ways along the slide. The box is as long as the
           last wall of the list is far away in the frame above. */
        if (o->polyCount < o->count) {
            Vec2 base = V2(to->x + push->x, to->z + push->z);

            first = bestEdge < o->polyCount ? o->polyCount : 0;
            ang = -Atan2Poly(slip.z, slip.x);
            box.yMax = radius;
            box.xMin = box.yMin = -radius;
            box.xMax = Length(lastWall) - box.xMin;
            CopyWalls(&w, o, first);
            if (MarkWalls(&w, first, o->count, base, ang, &box)) {
                bestLen = 0.0f;
                best = V2(0.0f, 0.0f);
                for (int i = 0; i < n; i++) {
                    was[i] = Sum(Turned(Corner(l, i), -toAngle), base);
                    is[i] = Sum(was[i], Above(&slip));
                }
                for (int i = first; i < o->count; i++) {
                    const Vec2 *e = &w.pts[i * 2];
                    if (w.outside[i])
                        continue;
                    for (int k = 0; k < n; k++) {
                        Crossing c = Cross(e, was[k], is[k]);
                        if (c.edge > 0.0f || c.ends > 0.0f)
                            continue;
                        d = PartBeyond(e, was[k], is[k], c, false);
                        if (bestLen < Length(d)) {
                            bestLen = Length(d);
                            best = Lengthened(d, margin);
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
    if (result == 0)
        return 0;

    /* The contact: its way along the wall, no longer than the move. */
    height = CourseAreas_GetHeightBelow(&g_mapManager.areas, to->x + push->x, to->y + push->y, to->z + push->z);
    heightTo = CourseAreas_GetHeightBelow(&g_mapManager.areas, to->x, to->y, to->z);
    push->y = height - heightTo;
    contact.y = height - heightTo;
    wall = o->edge[bestEdge];
    a = Diff(wall[1], wall[0]);
    edgeAng = Atan2Poly(a.y, a.x);
    edgeBack = -edgeAng;
    /* Through the world's place and back, for the rounding of it. */
    rel.x = (to->x + contact.x) - to->x;
    rel.y = (to->y + contact.y) - to->y;
    rel.z = (to->z + contact.z) - to->z;
    rel.w = 1.0f;
    RotatePair(Wrapped(edgeAng), &rel.z, &rel.x);
    if (rel.x * rel.x + rel.z * rel.z < 9.999999747378752e-05f) {
        rel.y = 0.0f;
    } else {
        float slope = rel.z / sqrtf(rel.x * rel.x + rel.z * rel.z);
        if (slope < 0.0f)
            slope = -slope;
        rel.y = rel.y * slope;
    }
    travel.x = to->x - from->x;
    travel.y = to->y - from->y;
    travel.z = to->z - from->z;
    travel.w = 1.0f;
    if (Length3(rel) > Length3(travel)) {
        float k = Length3(travel) / Length3(rel);
        rel.x = rel.x * k;
        rel.y = rel.y * k;
        rel.z = rel.z * k;
    }
    rel.y = rel.y < 163.3333740234375f ? rel.y : 163.3333740234375f;
    rel.x = 0.0f;
    RotatePair(Wrapped(edgeBack), &rel.z, &rel.x);
    *slide = rel;
    a = Corner(l, bestVert);
    *contactAngle = -Atan2Poly(a.x, -a.y);
    *speed = Length3(*slide) * 0.009999999776482582f;

    /* The wall touched, or the next one when it has no length. */
    if (wall[1].x == wall[0].x && wall[1].y == wall[0].y)
        wall = o->edge[bestEdge + 1];
    *edgeDir = Ground(Diff(wall[1], wall[0]));
    height = 1.0f / Length3(*edgeDir);
    edgeDir->x = edgeDir->x * height;
    edgeDir->y = edgeDir->y * height;
    edgeDir->z = edgeDir->z * height;
    *end0 = Ground(wall[0]);
    *end1 = Ground(wall[1]);
    return result;
}

/* @from 0x0b6710
   The same for a caller that does not want the wall's ends. */
int PushFromWallsNoEdge(PlaneList *o, const Vec4 *to, const Vec4 *from, Vec4 *push, Vec4 *slide,
                        float *contactAngle, float *speed, Vec4 *edgeDir, float toAngle, float fromAngle)
{
    Vec4 end0, end1;

    return PushOutlineFromWalls(o, to, toAngle, from, fromAngle, push, slide, contactAngle, speed, edgeDir,
                                &end0, &end1);
}

/* @from 0x0b6738
   Nor its direction. */
int PushFromWallsNoDirection(PlaneList *o, const Vec4 *to, const Vec4 *from, Vec4 *push, Vec4 *slide,
                             float *contactAngle, float *speed, float toAngle, float fromAngle)
{
    Vec4 edgeDir;

    return PushFromWallsNoEdge(o, to, from, push, slide, contactAngle, speed, &edgeDir, toAngle, fromAngle);
}
