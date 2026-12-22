/* CarCollision.c: cars against cars. Every car has a convex outline inside a circle, seen from above. Two
 * outlines that meet are pushed apart by the deepest corner, and the cars trade the part of their speeds
 * that runs across the side hit. A Vec2 here is x and z. */
#include "race/CarCollision.h"

#define NEARLY_ZERO 1.1920929e-07f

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

static inline Vec2 Vec2Of(float x, float z)
{
    Vec2 r = { x, z };
    return r;
}

static inline Vec2 Difference(Vec2 a, Vec2 b)
{
    return Vec2Of(a.x - b.x, a.y - b.y);
}

/* v turned about the vertical. */
static inline Vec2 Turned(Vec2 v, float by)
{
    RotatePair(Wrapped(by), &v.x, &v.y);
    return v;
}

static inline float Length2(Vec2 a)
{
    return sqrtf(a.x * a.x + a.y * a.y);
}

/* v at another length. */
static inline Vec2 WithLength(Vec2 v, float length)
{
    float k = length / Length2(v);
    return Vec2Of(k * v.x, k * v.y);
}

static inline Vec4 Flat(float x, float z)
{
    Vec4 r = { x, 0.0f, z, 1.0f };
    return r;
}

/* @from 0x0c66f4
   Writes the corners of a car's second outline, turned by the angle and moved to pos. */
void BuildCarOutline(const CarHitData *m, const Vec4 *pos, const Angle *ang, Vec4 *out)
{
    const Outline *h = &m->car;

    for (int i = 0; i < h->count; i++) {
        Vec4 *o = &out[i];
        *o = Flat(h->v[i].x, h->v[i].y);
        RotatePair(Wrapped(ang->a), &o->z, &o->x);
        o->x += pos->x;
        o->y += pos->y;
        o->z += pos->z;
    }
}

/* Sorts two values. */
static inline void Between(float a, float b, float *lo, float *hi)
{
    if (a > b) {
        *lo = b;
        *hi = a;
    } else {
        *lo = a;
        *hi = b;
    }
}

/* Whether the boxes of two sides that lie on one line meet. */
static bool BoxesMeet(Vec2 a0, Vec2 a1, Vec2 b0, Vec2 b1)
{
    float aMin, aMax, bMin, bMax;

    Between(a0.x, a1.x, &aMin, &aMax);
    Between(b0.x, b1.x, &bMin, &bMax);
    if (aMin > bMax || aMax < bMin)
        return false;
    Between(a0.y, a1.y, &aMin, &aMax);
    Between(b0.y, b1.y, &bMin, &bMax);
    if (aMin > bMax || aMax < bMin)
        return false;
    return true;
}

/* Whether a side of one outline crosses a side of the other. */
static bool OutlinesCross(const Vec2 *a, int nA, const Vec2 *b, int nB)
{
    for (int i = 0; i < nA; i++) {
        int i1 = (i + 1) % nA;
        for (int j = 0; j < nB; j++) {
            int j1 = (j + 1) % nB;
            float ex = a[i].x - a[i1].x;
            float ez = a[i].y - a[i1].y;
            float s0 = ex * (b[j].y - a[i].y) + ez * (a[i].x - b[j].x);
            float s1 = ex * (b[j1].y - a[i].y) + ez * (a[i].x - b[j1].x);
            float acrossA = s0 * s1, acrossB;
            float fx, fz;

            if (acrossA > 0.0f)
                continue;
            fx = b[j].x - b[j1].x;
            fz = b[j].y - b[j1].y;
            s0 = fx * (a[i].y - b[j].y) + fz * (b[j].x - a[i].x);
            s1 = fx * (a[i1].y - b[j].y) + fz * (b[j].x - a[i1].x);
            acrossB = s0 * s1;
            if (acrossB > 0.0f)
                continue;
            if (Size(acrossA) < NEARLY_ZERO && Size(acrossB) < NEARLY_ZERO) {
                if (!BoxesMeet(a[i], a[i1], b[j], b[j1]))
                    continue;
            }
            return true;
        }
    }
    return false;
}

/* How far below the side from p to q the point c lies, along z. */
static float DepthAt(Vec2 p, Vec2 q, Vec2 c)
{
    if (Size(p.x - q.x) < NEARLY_ZERO) {
        if (p.y < q.y)
            return p.y - c.y;
        return q.y - c.y;
    }
    return p.y + (c.x - p.x) * TanPoly(Atan2Poly(q.y - p.y, q.x - p.x)) - c.y;
}

/* The cross product of the side from its left end to its right end with the way from its left end to c.
   Returns whether c is between the ends. */
static bool SideOf(Vec2 p, Vec2 q, Vec2 c, float *cross)
{
    Vec2 lo = p, hi = q;

    if (p.x > q.x) {
        lo = q;
        hi = p;
    }
    if (lo.x > c.x || hi.x < c.x)
        return false;
    *cross = (hi.x - lo.x) * (c.y - lo.y) - (hi.y - lo.y) * (c.x - lo.x);
    return true;
}

/* @from 0x0c67e8
   Tests the outlines of two cars against each other, where they stand after the pushes they already have.
   They meet when two sides cross, or when a's centre lies inside b. Then the deepest corner of either is
   found along the line between the cars. The way out, ten units longer, is shared between them by their
   speeds; each takes over the other's speed across the side hit, and gets the angle and the strength of
   its own hit. Returns 1 for a hit. mode is not used. */
int CollideCarPair(CRidgeCar *carA, CRidgeCar *carB, int mode)
{
    CCarBufferPSP *a = &carA->base, *b = &carB->base;
    const Outline *ha, *hb;
    Vec2 pa[16], pb[16];
    Vec2 contactA = { 0.0f, 0.0f }, contactB = { 0.0f, 0.0f }, out = { 0.0f, 0.0f };
    Vec4 posA, posB, d = { 0.0f, 0.0f, 0.0f, 1.0f }, dv = { 0.0f, 0.0f, 0.0f, 1.0f }, across;
    float yawA, yawB, theta, best, la, lb, diff, ratio, held, edge;
    int nA, nB, bestA, bestB;
    bool sideOfB;
    Vec2 e;

    (void)mode;
    /* A car whose place comes from elsewhere is tested by its smaller outline. */
    if (!(a->carType & 1) && !(b->carType & 1)) {
        ha = &a->hit->car;
        hb = &b->hit->car;
    } else {
        ha = &a->hit->wall;
        hb = &b->hit->wall;
    }
    nA = ha->count;
    nB = hb->count;
    yawA = a->course.heading;
    yawB = b->course.heading;
    posA = a->pos;
    posB = b->pos;
    Vec3AddInl(&posA, &a->pos, &a->push);
    Vec3AddInl(&posB, &b->pos, &b->push);
    Vec3SubInl(&d, &posB, &posA);
    if (ha->radius + hb->radius < Vec3LengthInl(&d))
        return 0;
    if (sqrtf(d.x * d.x + d.y * d.y + d.z * d.z) < 1.0f) {
        posA.x += 10.0f;
        posA.z += 10.0f;
        posB.x += -10.0f;
        posB.z += -10.0f;
        d = v4_make(posB.x - posA.x, posB.y - posA.y, posB.z - posA.z, 1.0f);
    }

    /* Both outlines in the world's directions, about a's centre. */
    for (int i = 0; i < nA; i++)
        pa[i] = Turned(ha->v[i], -yawA);
    for (int i = 0; i < nB; i++) {
        pb[i] = Turned(hb->v[i], -yawB);
        pb[i].x = pb[i].x + d.x;
        pb[i].y = pb[i].y + d.z;
    }
    if (OutlinesCross(pa, nA, pb, nB)) {
        a->carHit = 1;
        b->carHit = 1;
    } else {
        if (ha->radius < sqrtf(d.x * d.x + d.y * d.y + d.z * d.z))
            return 0;
        for (int i = 0; i < nB; i++) {
            int j = (i + 1) % nB;
            if (pb[i].x * pb[j].y - pb[j].x * pb[i].y > 0.0f)
                return 0;
        }
    }

    /* Turned so that the line between the cars is the z axis. */
    theta = Atan2Poly(-d.x, -d.z);
    for (int i = 0; i < nA; i++)
        pa[i] = Turned(pa[i], theta);
    for (int i = 0; i < nB; i++)
        pb[i] = Turned(pb[i], theta);

    best = 0.0f;
    bestA = bestB = -1;
    sideOfB = true;
    /* a's corners behind b's sides. */
    for (int i = 0; i < nA; i++) {
        for (int j = 0; j < nB; j++) {
            int j1 = (j + 1) % nB;
            float cross, depth;
            Vec2 u, v, way;

            if (pb[j].y < pa[i].y && pb[j1].y < pa[i].y)
                continue;
            if (!SideOf(pb[j], pb[j1], pa[i], &cross) || cross > 0.0f)
                continue;
            depth = DepthAt(pb[j], pb[j1], pa[i]);
            if (depth < 0.0f)
                continue;
            u = Turned(pa[i], -theta);
            v = Turned(Vec2Of(pa[i].x, pa[i].y - depth), -theta);
            way = Difference(u, v);
            if (best < Size(depth)) {
                best = Size(depth);
                bestA = i;
                bestB = j;
                u.x -= d.x;
                u.y -= d.z;
                contactA = Turned(v, yawA);
                contactB = Turned(u, yawB);
                out = way;
            }
        }
    }
    /* b's corners behind a's sides. */
    for (int i = 0; i < nB; i++) {
        for (int j = 0; j < nA; j++) {
            int j1 = (j + 1) % nA;
            float cross, depth;
            Vec2 u, v, way;

            if (pa[j].y > pb[i].y && pa[j1].y > pb[i].y)
                continue;
            if (!SideOf(pa[j], pa[j1], pb[i], &cross) || cross < 0.0f)
                continue;
            depth = DepthAt(pa[j], pa[j1], pb[i]);
            if (depth > 0.0f)
                continue;
            u = Turned(pb[i], -theta);
            v = Turned(Vec2Of(pb[i].x, pb[i].y - depth), -theta);
            way = Difference(v, u);
            if (best < Size(depth)) {
                best = Size(depth);
                bestA = j;
                bestB = i;
                sideOfB = false;
                v.x -= d.x;
                v.y -= d.z;
                contactB = Turned(v, yawB);
                contactA = Turned(u, yawA);
                out = way;
            }
        }
    }

    /* Ten units further out, but not beyond the two radii. */
    if (Length2(out) < 0.1f) {
        out = Vec2Of(100.0f, 0.0f);
    } else {
        Vec2 one = WithLength(out, 1.0f);
        out.x += one.x * 10.0f;
        out.y += one.y * 10.0f;
    }
    if (ha->radius + hb->radius < Length2(out)) {
        /* Reached only with a corner found: otherwise the way out is 100 long. */
        out = WithLength(bestA >= 0 ? pa[bestA] : out, 1.0f);
        out.x *= ha->radius + hb->radius;
        out.y *= ha->radius + hb->radius;
    }

    /* The slower car takes the larger share. */
    Vec3SubInl(&dv, &b->vel, &a->vel);
    la = Vec3LengthInl(&a->vel);
    lb = Vec3LengthInl(&b->vel);
    diff = lb - la;
    if (diff < 0.0f) {
        if (Size(la) < NEARLY_ZERO)
            ratio = -1.0f;
        else
            ratio = diff / la;
    } else {
        if (Size(lb) < NEARLY_ZERO)
            ratio = 1.0f;
        else
            ratio = diff / lb;
    }
    held = ratio < 1.0f ? ratio : 1.0f;
    held = -1.0f < held ? held : -1.0f;
    ratio = (float)((double)held * 0.5 + 0.5);
    a->push = Flat(out.x, out.y);
    b->push = Flat(-out.x, -out.y);
    Vec3ScaleSelf(&a->push, ratio);
    Vec3ScaleSelf(&b->push, 1.0f - ratio);

    /* What the difference of the speeds has across the side that was hit. */
    if (sideOfB) {
        /* With no corner found the original takes the two numbers before the outline's first corner. */
        Vec2 from = bestB >= 0 ? hb->v[bestB] : Vec2Of(hb->centre.y, hb->radius);
        e = Turned(Difference(hb->v[(bestB + 1) % nB], from), -yawB);
    } else {
        e = Turned(Difference(ha->v[bestA], ha->v[(bestA + 1) % nA]), -yawA);
    }
    edge = Atan2Poly(e.y, e.x);
    across = Flat(dv.x, dv.z);
    RotatePair(Wrapped(edge), &across.z, &across.x);
    across.x = 0.0f;
    RotatePair(Wrapped(-edge), &across.z, &across.x);
    Vec3AddSelf(&a->pushSum, &across);
    Vec3SubSelf(&b->pushSum, &across);
    a->hitTurn.a = -Atan2Poly(contactA.x, -contactA.y);
    b->hitTurn.a = -Atan2Poly(contactB.x, -contactB.y);
    a->hitStrength = Vec3LengthInl(&a->pushSum) * 0.01f;
    b->hitStrength = Vec3LengthInl(&b->pushSum) * 0.01f;
    return 1;
}

/* @from 0x0c7dc4
   Tests every pair of the cars that take part and are not hidden, after clearing all pushes. A car that
   was hit in the last frame too keeps no height in what it takes over. */
void CollideCars(int n, CRidgeCar **cars)
{
    int32_t had[16];
    CRidgeCar *list[16];
    int m = 0;

    for (int i = 0; i < n; i++) {
        CCarBufferPSP *c = &cars[i]->base;
        c->push = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
        had[i] = c->carHit;
        c->carHit = 0;
        c->pushSum = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    }
    for (int i = 0; i < n; i++) {
        if (!cars[i]->base.active)
            continue;
        if (cars[i]->base.hidden == 1)
            continue;
        list[m++] = cars[i];
    }
    for (int i = 0; i < m; i++) {
        for (int j = m - 1; j > i; j--) {
            int r = CollideCarPair(list[i], list[j], 0);
            if (r) {
                list[i]->base.carHit = r;
                list[j]->base.carHit = r;
            }
        }
    }
    for (int i = 0; i < n; i++) {
        if (had[i])
            cars[i]->base.pushSum.y = 0.0f;
    }
}
