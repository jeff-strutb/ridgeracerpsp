/* Car to car collision (retail 0x0c66f4 to 0x0c801c): every car carries a hit model, a
   convex outline of up to sixteen points (x and z, in the car's own frame) inside a bounding
   circle. The outline of a car is turned into the world frame, the two outlines of a pair
   are tested against each other, and a hit leaves the cars a push (an accumulated vector
   along the hit edge, a turn angle taken from the contact point, and a strength) and the
   hit flag at +1952. */

extern "C" {
void WrapAngleSplitTurn(void *a);
void RotatePair(int angle, float *x, float *y) __asm__("_Z10RotatePair5AngleRfS0_");
float Atan2Poly(float z, float x);
float TanPoly(float a);
float Vec3LengthInl(const void *v);
void *Vec3AddInl(void *d, const void *a, const void *b);
void *Vec3SubInl(void *d, const void *a, const void *b);
void *Vec3AddSelf(void *d, const void *b);
void *Vec3SubSelf(void *d, const void *b);
void *Vec3ScaleSelf(void *d, float s);
float sqrtf(float);
int CollideCarPair(struct Car *a, struct Car *b, int mode);
}

static inline float FAbs(float x)
{
    return x < 0.0f ? -x : x;
}

/* An angle in radians, wrapped into range by WrapAngleSplitTurn when made. */
union Angle {
    float a;
    Angle(float r) : a(r) { WrapAngleSplitTurn(this); }
};

struct Vec4 {
    float x, y, z, w;
    Vec4() {}
    Vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
    /* A vector on the ground. */
    void SetFlat(float a, float b)
    {
        x = a;
        z = b;
        w = 1.0f;
        y = 0.0f;
    }
};

/* A point or vector in the ground plane (x and z). */
struct V2 {
    float x, z;
};

static inline V2 operator-(const V2 &a, const V2 &b)
{
    V2 r;
    r.x = a.x - b.x;
    r.z = a.z - b.z;
    return r;
}

static inline V2 operator*(const V2 &a, float s)
{
    V2 r;
    r.x = a.x * s;
    r.z = a.z * s;
    return r;
}

static inline V2 operator*(float s, const V2 &a)
{
    V2 r;
    r.x = s * a.x;
    r.z = s * a.z;
    return r;
}

static inline void operator+=(V2 &a, const V2 &b)
{
    a.x += b.x;
    a.z += b.z;
}

static inline void operator*=(V2 &a, float s)
{
    a.x *= s;
    a.z *= s;
}

static inline float Length(const V2 &v)
{
    return sqrtf(v.x * v.x + v.z * v.z);
}

static inline float Length(const Vec4 &v)
{
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* The vector turned to the given length. */
static inline V2 WithLength(const V2 &v, float len)
{
    return (len / Length(v)) * v;
}

/* The box round an edge. */
struct Range {
    V2 min, max;
};

/* The hit model inside a car's model record (at +112): the point count, the radius of the
   bounding circle and the outline points. */
struct HitModel {
    int count;
    char pad4[8];
    float radius;
    V2 pt[16];
};

struct CarModel {
    char pad0[112];
    HitModel hit;
};

struct Car {
    char pad0[76];
    int active;
    unsigned char m80 : 1;
    char pad81[47];
    int hidden;
    char pad132[12];
    Vec4 pos;
    Vec4 velocity;
    char pad176[1920 - 176];
    Vec4 pushSum;
    Vec4 push;
    int carHit;
    int pad1956;
    float carHitAngle;
    float carHitDamage;
    char pad1968[2136 - 1968];
    float heading;
    char pad2140[2752 - 2140];
    CarModel *model;

    bool HitFull() const { return !m80; }
};

/* @implements 0x0c66f4 us BuildCarOutline
   WHAT IT DOES: Writes the outline points of a car's hit model (at +112 of the model record)
   into out as world vectors: each point (x, 0, z, 1) is turned about the vertical axis by
   the angle at *ang and then moved by the vector at pos. The position is added through float
   pointers, as retail does. */
extern "C" void BuildCarOutline(CarModel *m, Vec4 *pos, float *ang, Vec4 *out)
{
    HitModel *h = &m->hit;
    int i;
    for (i = 0; i < h->count; i++) {
        Vec4 *o = &out[i];
        float px = h->pt[i].x, pz = h->pt[i].z;
        o->x = px;
        o->y = 0.0f;
        o->z = pz;
        o->w = 1.0f;
        Angle a(*ang);
        RotatePair(*(int *)&a, &o->z, &o->x);
        float *of = &o->x;
        float *pf = &pos->x;
        of[0] += pf[0];
        of[1] += pf[1];
        of[2] += pf[2];
    }
}

/* @draft 0x0c67e8 us CollideCarPair
   WHAT IT DOES: Tests the outlines of two cars against each other. The cars' positions (with
   their pending push at +1936) give the distance between them: beyond the sum of the two
   bounding radii there is no hit, and below 1 the cars are moved apart by 10 each so the
   direction is defined. The hit model is the record at +0 of the car's model when either car
   has bit 0 of the byte at +80 set, otherwise the one at +112. Each outline is turned by its
   car's heading, B moved to its offset from A. The outlines hit when an edge of one crosses
   an edge of the other (collinear edges count when their boxes overlap), or when A's centre
   lies inside B. On a hit the frame is turned so the line between the cars is an axis, and
   every vertex of one outline is tested against every edge of the other to find the deepest
   penetration (the vertex, the edge, the depth, the contact points in each car's frame and
   the penetration vector). The vector is lengthened by 10 (or set to 100 along x when tiny)
   and cut to the sum of the radii when longer. Each car's push (+1936) is set to the vector
   scaled by a share taken from the lengths of the two cars' vectors at +160; the part of the
   centre offset across the hit edge is added to one car's accumulated push (+1920) and taken
   from the other; each gets a turn angle (+1960) from its contact point and a strength
   (+1964) of its push times 0.01. Returns 1 on a hit (and sets the hit flag at +1952 of both
   when an edge crossed), 0 otherwise.
   HOW: comparisons read their operands in retail's order (this corner, then the next one); the
   edge boxes, cross products and sides are plane vectors on the stack, kept in registers over
   the two edge loops.
   WAITS: no
   entry: a, b, mode (not used); exit: 1 on a hit, 0 otherwise */
extern "C" int CollideCarPair(Car *a, Car *b, int mode)
{
    Range boxA, boxB;
    V2 side, prod;
    float ax[16], az[16], bx[16], bz[16];
    V2 u, v, e;
    Vec4 pa, pb, d;
    HitModel *ha, *hb;
    short i, j;

    if (a->HitFull() && b->HitFull()) {
        ha = &a->model->hit;
        hb = &b->model->hit;
    } else {
        ha = (HitModel *)a->model;
        hb = (HitModel *)b->model;
    }
    short nA = ha->count;
    short nB = hb->count;
    float yawA = a->heading;
    float yawB = b->heading;
    Vec3AddInl(&pa, &a->pos, &a->push);
    Vec3AddInl(&pb, &b->pos, &b->push);
    Vec3SubInl(&d, &pb, &pa);
    if (ha->radius + hb->radius < Vec3LengthInl(&d))
        return 0;
    if (Length(d) < 1.0f) {
        pa.x += 10.0f;
        pb.x += -10.0f;
        pa.z += 10.0f;
        pb.z += -10.0f;
        d = Vec4(pb.x - pa.x, pb.y - pa.y, pb.z - pa.z, 1.0f);
    }
    /* Both outlines in the world's directions, about A's centre. */
    for (i = 0; i < nA; i++) {
        u = ha->pt[i];
        Angle ang(-yawA);
        RotatePair(*(int *)&ang, &u.x, &u.z);
        ax[i] = u.x;
        az[i] = u.z;
    }
    for (j = 0; j < nB; j++) {
        u = hb->pt[j];
        Angle ang(-yawB);
        RotatePair(*(int *)&ang, &u.x, &u.z);
        bx[j] = u.x + d.x;
        bz[j] = u.z + d.z;
    }
    /* Does an edge of A cross an edge of B? */
    int hit = 0;
    for (i = 0; i < nA; i++) {
        short i1 = (i + 1) % nA;
        for (j = 0; j < nB; j++) {
            short j1 = (j + 1) % nB;
            float ex = ax[i] - ax[i1];
            float ez = az[i] - az[i1];
            side.x = ex * (bz[j] - az[i]) + ez * (ax[i] - bx[j]);
            side.z = ex * (bz[j1] - az[i]) + ez * (ax[i] - bx[j1]);
            prod.x = side.x * side.z;
            if (prod.x > 0.0f)
                continue;
            float fx = bx[j] - bx[j1];
            float fz = bz[j] - bz[j1];
            side.x = fx * (az[i] - bz[j]) + fz * (bx[j] - ax[i]);
            side.z = fx * (az[i1] - bz[j]) + fz * (bx[j] - ax[i1]);
            prod.z = side.x * side.z;
            if (prod.z > 0.0f)
                continue;
            if (FAbs(prod.x) < 1.1920929e-07f && FAbs(prod.z) < 1.1920929e-07f) {
                /* The edges lie on one line: they meet only where their boxes do. */
                if (ax[i] > ax[i1]) {
                    boxA.min.x = ax[i1];
                    boxA.max.x = ax[i];
                } else {
                    boxA.min.x = ax[i];
                    boxA.max.x = ax[i1];
                }
                if (bx[j] > bx[j1]) {
                    boxB.min.x = bx[j1];
                    boxB.max.x = bx[j];
                } else {
                    boxB.min.x = bx[j];
                    boxB.max.x = bx[j1];
                }
                if (boxA.min.x > boxB.max.x || boxA.max.x < boxB.min.x)
                    continue;
                if (az[i] > az[i1]) {
                    boxA.min.z = az[i1];
                    boxA.max.z = az[i];
                } else {
                    boxA.min.z = az[i];
                    boxA.max.z = az[i1];
                }
                if (bz[j] > bz[j1]) {
                    boxB.min.z = bz[j1];
                    boxB.max.z = bz[j];
                } else {
                    boxB.min.z = bz[j];
                    boxB.max.z = bz[j1];
                }
                if (boxA.min.z > boxB.max.z || boxA.max.z < boxB.min.z)
                    continue;
            }
            hit = 1;
            a->carHit = 1;
            b->carHit = 1;
            i = nA;
            j = nB;
        }
    }
    if (!hit) {
        /* No crossing: a hit only when A's centre lies inside B. */
        prod.z = Length(d);
        if (ha->radius < prod.z)
            return 0;
        for (i = 0; i < nB; i++) {
            j = (i + 1) % nB;
            prod.x = bx[i] * bz[j] - bx[j] * bz[i];
            if (prod.x > 0.0f)
                return 0;
        }
    }
    /* Turn both outlines so that the line between the cars is the z axis. */
    float theta = Atan2Poly(-d.x, -d.z);
    for (i = 0; i < nA; i++) {
        u.x = ax[i];
        u.z = az[i];
        Angle ang(theta);
        RotatePair(*(int *)&ang, &u.x, &u.z);
        ax[i] = u.x;
        az[i] = u.z;
    }
    for (i = 0; i < nB; i++) {
        u.x = bx[i];
        u.z = bz[i];
        Angle ang(theta);
        RotatePair(*(int *)&ang, &u.x, &u.z);
        bx[i] = u.x;
        bz[i] = u.z;
    }
    /* The deepest penetration: the contact point in each car's frame, and the way out. */
    V2 contactA, contactB, out;
    float best;
    int bestA, bestB, edgeOfB;
    best = out.z = out.x = contactB.z = contactB.x = contactA.z = contactA.x = 0.0f;
    bestA = bestB = -1;
    edgeOfB = 1;
    /* A's corners against B's edges. */
    for (i = 0; i < nA; i++) {
        for (j = 0; j < nB; j++) {
            short j1 = (j + 1) % nB;
            if (bz[j] < az[i] && bz[j1] < az[i])
                continue;
            short lo = j, hi = j1;
            if (bx[j] > bx[j1]) {
                lo = j1;
                hi = j;
            }
            if (bx[lo] > ax[i] || bx[hi] < ax[i])
                continue;
            prod.x = (bx[hi] - bx[lo]) * (az[i] - bz[lo]) - (bz[hi] - bz[lo]) * (ax[i] - bx[lo]);
            if (prod.x > 0.0f)
                continue;
            float depth;
            if (FAbs(bx[j] - bx[j1]) < 1.1920929e-07f) {
                if (bz[j] < bz[j1])
                    depth = bz[j] - az[i];
                else
                    depth = bz[j1] - az[i];
            } else {
                float slope = Atan2Poly(bz[j1] - bz[j], bx[j1] - bx[j]);
                depth = bz[j] + (ax[i] - bx[j]) * TanPoly(slope) - az[i];
            }
            if (depth < 0.0f)
                continue;
            u.x = ax[i];
            u.z = az[i];
            Angle backU(-theta);
            RotatePair(*(int *)&backU, &u.x, &u.z);
            v.x = ax[i];
            v.z = az[i] - depth;
            Angle backV(-theta);
            RotatePair(*(int *)&backV, &v.x, &v.z);
            e = u - v;
            u.x -= d.x;
            u.z -= d.z;
            Angle toB(yawB);
            RotatePair(*(int *)&toB, &u.x, &u.z);
            Angle toA(yawA);
            RotatePair(*(int *)&toA, &v.x, &v.z);
            float size = FAbs(depth);
            if (best < size) {
                best = size;
                bestA = i;
                bestB = j;
                contactA = v;
                contactB = u;
                out = e;
            }
        }
    }
    /* B's corners against A's edges. */
    for (i = 0; i < nB; i++) {
        for (j = 0; j < nA; j++) {
            short j1 = (j + 1) % nA;
            if (az[j] > bz[i] && az[j1] > bz[i])
                continue;
            short lo = j, hi = j1;
            if (ax[j] > ax[j1]) {
                lo = j1;
                hi = j;
            }
            if (ax[lo] > bx[i] || ax[hi] < bx[i])
                continue;
            prod.x = (ax[hi] - ax[lo]) * (bz[i] - az[lo]) - (az[hi] - az[lo]) * (bx[i] - ax[lo]);
            if (prod.x < 0.0f)
                continue;
            float depth;
            if (FAbs(ax[j] - ax[j1]) < 1.1920929e-07f) {
                if (az[j] < az[j1])
                    depth = az[j] - bz[i];
                else
                    depth = az[j1] - bz[i];
            } else {
                float slope = Atan2Poly(az[j1] - az[j], ax[j1] - ax[j]);
                depth = az[j] + (bx[i] - ax[j]) * TanPoly(slope) - bz[i];
            }
            if (depth > 0.0f)
                continue;
            u.x = bx[i];
            u.z = bz[i];
            Angle backU(-theta);
            RotatePair(*(int *)&backU, &u.x, &u.z);
            v.x = bx[i];
            v.z = bz[i] - depth;
            Angle backV(-theta);
            RotatePair(*(int *)&backV, &v.x, &v.z);
            e = v - u;
            v.x -= d.x;
            v.z -= d.z;
            Angle toA(yawA);
            RotatePair(*(int *)&toA, &u.x, &u.z);
            Angle toB(yawB);
            RotatePair(*(int *)&toB, &v.x, &v.z);
            float size = FAbs(depth);
            if (best < size) {
                best = size;
                bestA = j;
                bestB = i;
                edgeOfB = 0;
                contactA = u;
                contactB = v;
                out = e;
            }
        }
    }
    /* Ten units further out, but never beyond the two radii. */
    if (Length(out) < 0.1f) {
        out.x = 100.0f;
        out.z = 0.0f;
    } else {
        out += WithLength(out, 1.0f) * 10.0f;
    }
    if (ha->radius + hb->radius < Length(out)) {
        out.x = ax[bestA];
        out.z = az[bestA];
        out = WithLength(out, 1.0f);
        out *= ha->radius + hb->radius;
    }
    /* The faster car takes the larger share. */
    Vec4 ca = a->velocity;
    Vec4 cb = b->velocity;
    Vec4 dc;
    Vec3SubInl(&dc, &cb, &ca);
    float la = Vec3LengthInl(&ca);
    float lb = Vec3LengthInl(&cb);
    float diff = lb - la;
    float ratio;
    if (diff < 0.0f) {
        if (FAbs(la) < 1.1920929e-07f)
            ratio = -1.0f;
        else
            ratio = diff / la;
    } else {
        if (FAbs(lb) < 1.1920929e-07f)
            ratio = 1.0f;
        else
            ratio = diff / lb;
    }
    ratio = ratio < 1.0f ? ratio : 1.0f;
    ratio = -1.0f < ratio ? ratio : -1.0f;
    float share = ratio * 0.5 + 0.5;
    a->push.SetFlat(out.x, out.z);
    b->push.SetFlat(-out.x, -out.z);
    Vec3ScaleSelf(&a->push, share);
    Vec3ScaleSelf(&b->push, 1.0f - share);
    /* The part of the difference that runs across the hit edge. */
    if (edgeOfB) {
        i = (bestB + 1) % nB;
        u = hb->pt[bestB];
        v = hb->pt[i];
        e = v - u;
        Angle turn(-yawB);
        RotatePair(*(int *)&turn, &e.x, &e.z);
    } else {
        i = (bestA + 1) % nA;
        u = ha->pt[bestA];
        v = ha->pt[i];
        e = u - v;
        Angle turn(-yawA);
        RotatePair(*(int *)&turn, &e.x, &e.z);
    }
    float edge = Atan2Poly(e.z, e.x);
    Vec4 across;
    across.SetFlat(dc.x, dc.z);
    Angle along(edge);
    RotatePair(*(int *)&along, &across.z, &across.x);
    across.x = 0.0f;
    Angle back(-edge);
    RotatePair(*(int *)&back, &across.z, &across.x);
    Vec3AddSelf(&a->pushSum, &across);
    Vec3SubSelf(&b->pushSum, &across);
    a->carHitAngle = -Atan2Poly(contactA.x, -contactA.z);
    b->carHitAngle = -Atan2Poly(contactB.x, -contactB.z);
    a->carHitDamage = Vec3LengthInl(&a->pushSum) * 0.01f;
    b->carHitDamage = Vec3LengthInl(&b->pushSum) * 0.01f;
    return 1;
}

/* @implements 0x0c7dc4 us CollideCars
   WHAT IT DOES: Tests every pair of the cars that are in play (the model pointer set and the
   state not 1). First it clears each car's push vectors and hit flag, remembering which cars
   had the flag. Then each pair is run through the outline test, and a hit stores its result
   in both cars. Last, cars that had the flag keep their accumulated push without its height. */
extern "C" void CollideCars(int n, Car **cars)
{
    int had[12];
    Vec4 v;
    Car *list[16];
    int i, j, m;

    for (i = 0; i < n; i++) {
        Car *c = cars[i];
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        v.w = 0.0f;
        c->push = v;
        had[i] = c->carHit;
        c->carHit = 0;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        v.w = 0.0f;
        c->pushSum = v;
    }
    m = 0;
    for (i = 0; i < n; i++) {
        if (!cars[i]->active)
            continue;
        if (cars[i]->hidden == 1)
            continue;
        list[m++] = cars[i];
    }
    for (i = 0; i < m; i++) {
        for (j = m - 1; j > i; j--) {
            if (i == j)
                continue;
            int r = CollideCarPair(list[i], list[j], 0);
            if (r) {
                list[i]->carHit = r;
                list[j]->carHit = r;
            }
        }
    }
    v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        v.w = 0.0f;
    for (i = 0; i < n; i++) {
        if (had[i]) {
            Car *c = cars[i];
            Vec4 *p = &c->pushSum;
            v = *p;
            v.y = 0.0f;
            c->pushSum = v;
        }
    }
}
