/* gfx_tick.c: the last two ticks' pictures and every moment between them.
 *
 * gfx_exec.c turns a tick's lists into items once (gfx_submit). While that happens each draw looks for
 * its other self in the tick before: named things by gfx_object's owner and part and their order within
 * it, cameras and lights by being the nearest one. What it finds is kept beside the item as where the
 * thing came from. gfx_present then only mixes the two and draws: matrices as rotation, scale and
 * translation, vertices and colours linearly. At alpha 1 nothing is mixed, the tick is drawn as it is.
 *
 * What a tick draws into targets either follows the picture (a mirror, a reflection: it starts from
 * nothing and is drawn again each time) or belongs to the tick and is done once, as the tick has it: fixed
 * targets, and targets that build on what they held before.
 */
#include "gfx.h"
#include "gfx_tick.h"
#include "host/host.h"

#include <math.h>
#include <stdlib.h>

#define ARRAY(T) struct { T *p; uint32_t n, cap; }

/* A camera with its lens, as a target's draws use it. */
typedef struct TickView {
    int target;
    float frame[2];
    float view[4][4], proj[4][4];
    double eye[4][4], from_eye[4][4];                   /* the camera's place: view the other way round */
    float from_proj[4][4];
    uint8_t solid, moves, eye_moves;
    float reach;                                        /* a step this long may still be a movement */
    float step, turn;                                   /* what it moved and turned since the last tick */
    uint32_t shown;                                     /* now_ is for this showing */
    float now_view[4][4], now_proj[4][4];
} TickView;

/* The lights, ambient light and fog of a draw. */
typedef struct Air {
    RdrLight light[4];
    float ambient[4], fog_color[4], fog[4];
} Air;

typedef struct TickAir {
    Air air;
    int32_t from;                                       /* into the last tick's, or -1 */
} TickAir;

typedef struct TexMatrix {
    float m[4][4];
    int32_t from;
} TexMatrix;

typedef struct Motion {
    int32_t view;                                       /* its camera, or -1 */
    int32_t from;                                       /* its block as it was, or -1: only the camera moves */
} Motion;

/* A draw that has a name. */
typedef struct Entry {
    const void *owner;
    const GfxTarget *target;
    uintptr_t like;
    int32_t part;
    uint32_t order, seq;                                /* which of its kind, which of all, in that target */
    int32_t u, bones;
    uint32_t v, nv;
    uint8_t is2d, lighting;
    float step, vstep;                                  /* movement since the last tick; below 0: unknown */
    int32_t next;
} Entry;

typedef struct TickTarget {
    const GfxTarget *t;
    float w, h;
    uint8_t once;                                       /* belongs to the tick, not to the picture */
    uint8_t color_set, depth_set, stencil_set;
    int32_t last_write;
} TickTarget;

/* What a target of the tick held at some point, for pictures drawn after it went on. */
typedef struct TickCopy {
    int32_t target, after;                              /* after: the item that wrote it last */
    int32_t pool;                                       /* -1: not taken yet */
} TickCopy;

enum { ENTRY_BUCKETS = 4096, COPY_KEEP_TICKS = 600, PICTURE_KEEP_TICKS = 120 };

typedef struct Tick {
    uint32_t no;                                        /* 0: none */
    float view_w, view_h;
    uint8_t worked;                                     /* its own work has been done */
    uint8_t turned;                                     /* the last frame's picture was put in place for it */
    uint8_t draws_targets, targets_need_screen, uses_last;
    ARRAY(TickItem) item;
    ARRAY(TickTarget) target;
    ARRAY(TickView) view;
    ARRAY(TickAir) air;
    ARRAY(TexMatrix) tex;
    ARRAY(TickCopy) copy;
    ARRAY(Entry) entry;
    ARRAY(RdrUniforms) u;
    ARRAY(Motion) motion;                               /* one for each u */
    ARRAY(RdrUniforms) from;
    ARRAY(GfxVtx) v;
    ARRAY(GfxVtx) from_v;                               /* where each of v was */
    ARRAY(uint32_t) idx;
    float (*bones)[RDR_MAX_BONES][16];
    uint32_t nbones, bones_cap;
    int32_t bucket[ENTRY_BUCKETS];                      /* entry + 1 */
} Tick;

static Tick s_tick[2];
static Tick *s_new = &s_tick[0];
static const Tick *s_old = &s_tick[1];                  /* always there, but maybe empty */
static int s_joined;                                    /* the new tick goes on from the old one */
static int s_plain = -1, s_air = -1, s_texm = -1;       /* of the last fresh draw */

static uint32_t s_show;                                 /* counts pictures drawn */
static RdrUniforms *s_now;                              /* the blocks of this moment, */
static uint32_t *s_nowFor, s_nowCap;                    /* made for this showing */
static GfxVtx *s_mix, *s_placed;
static uint32_t *s_placedIdx, s_mixCap, s_placedCap;
static float s_nowBones[RDR_MAX_BONES][16];

static uint32_t s_losses;
static int s_keepPicture;                               /* ticks for which pictures are still copied aside */
static int s_haveShown;                                 /* s_shown holds the last one */
static GfxTarget s_shown = { .w = 480, .h = 272, .screen = 1 };

static void *Room(void *p, uint32_t *cap, uint32_t need, size_t size)
{
    if (need <= *cap)
        return p;
    *cap = need + need / 2 + 16;
    return gfx_grow(p, *cap * size);
}
#define ROOM(a, more) ((a).p = Room((a).p, &(a).cap, (a).n + (more), sizeof *(a).p))

/* ---- matrices ---- */

static float Mix(float a, float b, float t)
{
    return a + (b - a) * t;
}

static void MixN(float *out, const float *a, const float *b, int n, float t)
{
    int i;

    for (i = 0; i < n; i++)
        out[i] = Mix(a[i], b[i], t);
}

static void Widen(double out[4][4], const float m[4][4])
{
    int i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            out[i][j] = m[i][j];
}

static void Narrow(float out[4][4], const double m[4][4])
{
    int i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            out[i][j] = (float)m[i][j];
}

/* The first three rows as k * r: r a rotation, k what scales, shears and mirrors before it. 0: the
   matrix is flat and has no rotation of its own. */
static int Split(const double m[4][4], double r[3][3], double k[3][3])
{
    double d = sqrt(m[0][0] * m[0][0] + m[0][1] * m[0][1] + m[0][2] * m[0][2]), size;
    int i, j;

    if (!(d > 0.0))
        return 0;
    for (j = 0; j < 3; j++)
        r[0][j] = m[0][j] / d;
    size = sqrt(m[1][0] * m[1][0] + m[1][1] * m[1][1] + m[1][2] * m[1][2]);
    d = m[1][0] * r[0][0] + m[1][1] * r[0][1] + m[1][2] * r[0][2];
    for (j = 0; j < 3; j++)
        r[1][j] = m[1][j] - d * r[0][j];
    d = sqrt(r[1][0] * r[1][0] + r[1][1] * r[1][1] + r[1][2] * r[1][2]);
    if (!(d > size * 1e-6))
        return 0;
    for (j = 0; j < 3; j++)
        r[1][j] /= d;
    r[2][0] = r[0][1] * r[1][2] - r[0][2] * r[1][1];
    r[2][1] = r[0][2] * r[1][0] - r[0][0] * r[1][2];
    r[2][2] = r[0][0] * r[1][1] - r[0][1] * r[1][0];
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            k[i][j] = m[i][0] * r[j][0] + m[i][1] * r[j][1] + m[i][2] * r[j][2];
    return 1;
}

static void ToQuaternion(double q[4], const double r[3][3])
{
    double t = r[0][0] + r[1][1] + r[2][2], s;

    if (t > 0.0) {
        s = sqrt(t + 1.0) * 2.0;
        q[3] = 0.25 * s;
        q[0] = (r[2][1] - r[1][2]) / s;
        q[1] = (r[0][2] - r[2][0]) / s;
        q[2] = (r[1][0] - r[0][1]) / s;
    } else {
        int i = r[1][1] > r[0][0] ? 1 : 0, j, k;

        if (r[2][2] > r[i][i])
            i = 2;
        j = (i + 1) % 3;
        k = (i + 2) % 3;
        s = sqrt(r[i][i] - r[j][j] - r[k][k] + 1.0) * 2.0;
        q[i] = 0.25 * s;
        q[3] = (r[k][j] - r[j][k]) / s;
        q[j] = (r[j][i] + r[i][j]) / s;
        q[k] = (r[k][i] + r[i][k]) / s;
    }
}

static void FromQuaternion(double r[3][3], const double q[4])
{
    double x = q[0], y = q[1], z = q[2], w = q[3];

    r[0][0] = 1.0 - 2.0 * (y * y + z * z);
    r[0][1] = 2.0 * (x * y - z * w);
    r[0][2] = 2.0 * (x * z + y * w);
    r[1][0] = 2.0 * (x * y + z * w);
    r[1][1] = 1.0 - 2.0 * (x * x + z * z);
    r[1][2] = 2.0 * (y * z - x * w);
    r[2][0] = 2.0 * (x * z - y * w);
    r[2][1] = 2.0 * (y * z + x * w);
    r[2][2] = 1.0 - 2.0 * (x * x + y * y);
}

/* From a to b the shortest way round. */
static void Slerp(double out[4], const double a[4], const double b[4], double t)
{
    double dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3], sign = dot < 0.0 ? -1.0 : 1.0;
    double ka = 1.0 - t, kb = t, len;
    int i;

    dot *= sign;
    if (dot < 0.9995) {
        double angle = acos(dot), s = sin(angle);

        ka = sin((1.0 - t) * angle) / s;
        kb = sin(t * angle) / s;
    }
    for (i = 0; i < 4; i++)
        out[i] = a[i] * ka + b[i] * sign * kb;
    len = sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2] + out[3] * out[3]);
    for (i = 0; i < 4; i++)
        out[i] /= len;
}

/* The place between two places: turned and scaled, not flattened as the elements' average would be. */
static void MixPlace(double out[4][4], const double a[4][4], const double b[4][4], double t)
{
    double ra[3][3], rb[3][3], ka[3][3], kb[3][3], qa[4], qb[4], q[4], r[3][3];
    int i, j;

    if (Split(a, ra, ka) && Split(b, rb, kb)) {
        ToQuaternion(qa, ra);
        ToQuaternion(qb, rb);
        Slerp(q, qa, qb, t);
        FromQuaternion(r, q);
        for (i = 0; i < 3; i++) {
            double k[3];

            for (j = 0; j < 3; j++)
                k[j] = ka[i][j] + (kb[i][j] - ka[i][j]) * t;
            for (j = 0; j < 3; j++)
                out[i][j] = k[0] * r[0][j] + k[1] * r[1][j] + k[2] * r[2][j];
        }
    } else {
        for (i = 0; i < 3; i++)
            for (j = 0; j < 3; j++)
                out[i][j] = a[i][j] + (b[i][j] - a[i][j]) * t;
    }
    for (j = 0; j < 3; j++)
        out[3][j] = a[3][j] + (b[3][j] - a[3][j]) * t;
    out[0][3] = out[1][3] = out[2][3] = 0.0;
    out[3][3] = 1.0;
}

static void MixMatrix(float out[4][4], const float a[4][4], const float b[4][4], float t)
{
    double da[4][4], db[4][4], d[4][4];

    if (!memcmp(a, b, 16 * sizeof(float))) {
        memcpy(out, b, 16 * sizeof(float));
        return;
    }
    Widen(da, a);
    Widen(db, b);
    MixPlace(d, (const double (*)[4])da, (const double (*)[4])db, t);
    Narrow(out, (const double (*)[4])d);
}

static int Invert3(double inv[3][3], const double m[4][4])
{
    double c[3][3], det;
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++) {
            int a = (i + 1) % 3, b = (i + 2) % 3, e = (j + 1) % 3, f = (j + 2) % 3;

            c[i][j] = m[a][e] * m[b][f] - m[a][f] * m[b][e];
        }
    det = m[0][0] * c[0][0] + m[0][1] * c[0][1] + m[0][2] * c[0][2];
    if (det == 0.0 || !isfinite(det))
        return 0;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            inv[i][j] = c[j][i] / det;
    return 1;
}

static int InvertPlace(double out[4][4], const double m[4][4])
{
    double inv[3][3];
    int i, j;

    if (!Invert3(inv, m))
        return 0;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++)
            out[i][j] = inv[i][j];
        out[i][3] = 0.0;
    }
    for (j = 0; j < 3; j++)
        out[3][j] = -(m[3][0] * inv[0][j] + m[3][1] * inv[1][j] + m[3][2] * inv[2][j]);
    out[3][3] = 1.0;
    return 1;
}

static void Multiply(float out[4][4], const float a[4][4], const float b[4][4])
{
    int i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            out[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + a[i][3] * b[3][j];
}

static void Transform(float out[4], const float p[3], const float m[4][4])
{
    int j;

    for (j = 0; j < 4; j++)
        out[j] = p[0] * m[0][j] + p[1] * m[1][j] + p[2] * m[2][j] + m[3][j];
}

static float Distance(const float a[3], const float b[3])
{
    float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];

    return sqrtf(x * x + y * y + z * z);
}

/* A step far beyond the recent ones is a jump nobody announced. reach: what may be a first step. */
static int Jumped(float step, float reach, float recent)
{
    return !(step <= reach) && !(recent >= 0.0f && step <= recent * 4.0f);
}

/* ---- the renderer's targets, by GfxTarget.gpu; 0 is the screen ---- */

typedef struct TargetInfo {
    RdrTarget h;
    RdrTex tex;
    uint8_t used, made;
    uint8_t drawn;                                      /* since tex was last taken */
    uint8_t aside;                                      /* tex was taken while it was the target drawn to */
} TargetInfo;
static TargetInfo *s_info;
static uint32_t s_ninfo;

typedef struct DeadTarget {
    GfxTarget *t;
    int age;                                            /* ticks submitted since the game freed it */
} DeadTarget;
static ARRAY(DeadTarget) s_dead;

/* Targets that hold copies (TickCopy). */
typedef struct PoolTarget {
    GfxTarget t;
    uint32_t tick;                                      /* the last one that used it */
} PoolTarget;
static ARRAY(PoolTarget) s_pool;

static uint32_t NewInfo(void)
{
    uint32_t i;

    if (!s_ninfo) {
        s_info = gfx_grow(NULL, sizeof *s_info);
        memset(s_info, 0, sizeof *s_info);
        s_info[0].used = s_info[0].made = 1;            /* the screen */
        s_ninfo = 1;
    }
    for (i = 1; i < s_ninfo; i++)
        if (!s_info[i].used)
            break;
    if (i == s_ninfo)
        s_info = gfx_grow(s_info, ++s_ninfo * sizeof *s_info);
    memset(&s_info[i], 0, sizeof s_info[i]);
    s_info[i].used = 1;
    return i;
}

/* Good until the next call for a target that has none yet. */
static TargetInfo *Info(const GfxTarget *t)
{
    TargetInfo *ti;

    if (!t) {
        if (!s_ninfo) {
            uint32_t i = NewInfo();                     /* makes the screen's too */

            s_info[i].used = 0;
        }
        return &s_info[0];
    }
    if (!t->gpu)
        ((GfxTarget *)t)->gpu = NewInfo();
    ti = &s_info[t->gpu];
    if (!ti->made) {
        ti->h = t->screen ? rdr_target_new(0, 0, 0, t->depth) : rdr_target_new(t->w, t->h, t->fixed, t->depth);
        ti->made = 1;
        ti->drawn = 1;
    }
    return ti;
}

GfxTarget *gfx_target_new(int w, int h, int fixed, int depth)
{
    GfxTarget *t = gfx_grow(NULL, sizeof *t);

    memset(t, 0, sizeof *t);
    t->w = (uint16_t)w;
    t->h = (uint16_t)h;
    t->fixed = fixed != 0;
    t->depth = depth != 0;
    return t;
}

GfxTarget *gfx_target_new_screen(int depth)
{
    GfxTarget *t = gfx_target_new(480, 272, 0, depth);

    t->screen = 1;
    return t;
}

static void ReleaseTarget(GfxTarget *t)
{
    if (t->gpu) {
        if (s_info[t->gpu].made)
            rdr_target_free(s_info[t->gpu].h);
        memset(&s_info[t->gpu], 0, sizeof *s_info);
        t->gpu = 0;
    }
}

/* It goes once neither of the two ticks can still draw with it. */
void gfx_target_free(GfxTarget *t)
{
    if (!t)
        return;
    ROOM(s_dead, 1);
    s_dead.p[s_dead.n++] = (DeadTarget){ t, 0 };
}

static void FreeDeadTargets(int age)
{
    uint32_t i, n = 0;

    for (i = 0; i < s_dead.n; i++) {
        if (s_dead.p[i].age >= age) {
            ReleaseTarget(s_dead.p[i].t);
            free(s_dead.p[i].t);
        } else {
            s_dead.p[n++] = s_dead.p[i];
        }
    }
    s_dead.n = n;
}

uint32_t gfx_target_losses(void)
{
    return rdr_target_losses();
}

/* ---- a tick as it is made ---- */

GfxVtx *tick_vertices(uint32_t nv)
{
    ROOM(s_new->v, nv);
    return s_new->v.p + s_new->v.n;
}

uint32_t *tick_indices(uint32_t ni)
{
    ROOM(s_new->idx, ni);
    return s_new->idx.p + s_new->idx.n;
}

int tick_target(const GfxTarget *t)
{
    Tick *k = s_new;
    TickTarget *o;
    uint32_t i;

    for (i = 0; i < k->target.n; i++)
        if (k->target.p[i].t == t)
            return (int)i;
    ROOM(k->target, 1);
    o = &k->target.p[k->target.n++];
    memset(o, 0, sizeof *o);
    o->t = t;
    o->w = !t || t->screen ? k->view_w : t->w;
    o->h = !t || t->screen ? k->view_h : t->h;
    o->last_write = -1;
    return (int)i;
}

/* How far a first step may go for a camera with this lens: ten times the distance of the near plane, which
   the game sets by the size of what it shows; without perspective a quarter of the picture. */
static float Reach(const float p[4][4])
{
    float r = p[2][3] != 0.0f ? 10.0f * fabsf(p[3][2] / (p[2][2] + p[2][3])) : 0.5f / fabsf(p[0][0]);

    return isfinite(r) && r > 0.0f ? r : 1000.0f;
}

/* How much two lenses differ, 0 for the same. */
static float LensDifference(const float a[4][4], const float b[4][4])
{
    float d = 0.0f;
    int i, j;

    if ((a[2][3] != 0.0f) != (b[2][3] != 0.0f))
        return INFINITY;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            d += fabsf(a[i][j] - b[i][j]) / (1.0f + fabsf(a[i][j]));
    return d;
}

/* The angle between two cameras' directions. */
static float TurnBetween(const double a[4][4], const double b[4][4])
{
    double ra[3][3], rb[3][3], k[3][3], c = 0.0;
    int i, j;

    if (!Split(a, ra, k) || !Split(b, rb, k))
        return INFINITY;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            c += ra[i][j] * rb[i][j];
    c = (c - 1.0) * 0.5;
    return (float)acos(c < -1.0 ? -1.0 : c > 1.0 ? 1.0 : c);
}

int tick_view(int target, const float frame[2], const float view[4][4], const float proj[4][4])
{
    Tick *k = s_new;
    TickView *v;
    const TickView *best = NULL;
    float best_cost = INFINITY, step = 0.0f, turn = 0.0f;
    uint32_t i;

    for (i = k->view.n; i-- > 0;) {
        v = &k->view.p[i];
        if (v->target == target && !memcmp(v->frame, frame, sizeof v->frame) &&
            !memcmp(v->view, view, sizeof v->view) && !memcmp(v->proj, proj, sizeof v->proj))
            return (int)i;
    }
    ROOM(k->view, 1);
    v = &k->view.p[k->view.n++];
    memset(v, 0, sizeof *v);
    v->target = target;
    memcpy(v->frame, frame, sizeof v->frame);
    memcpy(v->view, view, sizeof v->view);
    memcpy(v->proj, proj, sizeof v->proj);
    v->reach = Reach(proj);
    v->step = v->turn = -1.0f;
    {
        double wide[4][4];

        Widen(wide, view);
        v->solid = (uint8_t)InvertPlace(v->eye, (const double (*)[4])wide);
    }
    if (!s_joined || !v->solid)
        return (int)k->view.n - 1;

    /* the nearest camera that looked into the same frame a tick ago */
    for (i = 0; i < s_old->view.n; i++) {
        const TickView *o = &s_old->view.p[i];
        float a, d, cost;

        if (!o->solid || s_old->target.p[o->target].t != k->target.p[target].t ||
            memcmp(o->frame, frame, sizeof o->frame))
            continue;
        a = TurnBetween(o->eye, v->eye);
        d = (float)sqrt((o->eye[3][0] - v->eye[3][0]) * (o->eye[3][0] - v->eye[3][0]) +
                        (o->eye[3][1] - v->eye[3][1]) * (o->eye[3][1] - v->eye[3][1]) +
                        (o->eye[3][2] - v->eye[3][2]) * (o->eye[3][2] - v->eye[3][2]));
        cost = d / v->reach + a * 3.0f + LensDifference(o->proj, proj);
        if (cost < best_cost) {
            best_cost = cost;
            best = o;
            step = d;
            turn = a;
        }
    }
    if (!best)
        return (int)k->view.n - 1;
    v->step = step;
    v->turn = turn;
    if (Jumped(step, v->reach, best->step) || Jumped(turn, 0.35f, best->turn))
        return (int)k->view.n - 1;
    memcpy(v->from_eye, best->eye, sizeof v->from_eye);
    /* another window shape is another lens, not a zoom */
    memcpy(v->from_proj, s_old->view_w == k->view_w && s_old->view_h == k->view_h ? best->proj : proj,
           sizeof v->from_proj);
    v->eye_moves = memcmp(best->view, view, sizeof best->view) != 0;
    v->moves = v->eye_moves || memcmp(v->from_proj, proj, sizeof v->from_proj) != 0;
    return (int)k->view.n - 1;
}

/* How much one draw's light and fog differ from another's; INFINITY when they are different lamps. */
static float AirDifference(const Air *a, const Air *b, float reach)
{
    float d = 0.0f;
    int i, j;

    if ((a->fog[1] != 0.0f) != (b->fog[1] != 0.0f))
        return INFINITY;
    for (j = 0; j < 3; j++)
        d += fabsf(a->ambient[j] - b->ambient[j]) + fabsf(a->fog_color[j] - b->fog_color[j]);
    d += fabsf(a->fog[0] - b->fog[0]) / (1.0f + fabsf(a->fog[0]));
    for (i = 0; i < 4; i++) {
        const RdrLight *p = &a->light[i], *q = &b->light[i];

        if (p->pos[3] != q->pos[3] || p->diffuse[3] != q->diffuse[3])
            return INFINITY;
        if (p->pos[3] == GFX_LIGHT_DIRECTIONAL) {
            float x = Distance(p->pos, q->pos);         /* of unit vectors */

            if (x > 0.35f)
                return INFINITY;
            d += x;
        } else {
            d += Distance(p->pos, q->pos) / reach + Distance(p->dir, q->dir);
        }
        for (j = 0; j < 3; j++)
            d += (fabsf(p->ambient[j] - q->ambient[j]) + fabsf(p->diffuse[j] - q->diffuse[j]) +
                  fabsf(p->specular[j] - q->specular[j])) * 0.5f;
    }
    return d;
}

static int FindAir(const RdrUniforms *u, float reach)
{
    Tick *k = s_new;
    TickAir *n;
    Air a;
    float best = 1.0f;
    uint32_t i;

    memcpy(a.light, u->light, sizeof a.light);
    memcpy(a.ambient, u->scene_ambient, sizeof a.ambient);
    memcpy(a.fog_color, u->fog_color, sizeof a.fog_color);
    memcpy(a.fog, u->fog, sizeof a.fog);
    for (i = k->air.n; i-- > 0;)
        if (!memcmp(&k->air.p[i].air, &a, sizeof a))
            return (int)i;
    ROOM(k->air, 1);
    n = &k->air.p[k->air.n++];
    n->air = a;
    n->from = -1;
    if (s_joined) {
        for (i = 0; i < s_old->air.n; i++)
            if (!memcmp(&s_old->air.p[i].air, &a, sizeof a))
                return (int)k->air.n - 1;               /* it has not changed */
        for (i = 0; i < s_old->air.n; i++) {
            float d = AirDifference(&s_old->air.p[i].air, &a, reach);

            if (d < best) {
                best = d;
                n->from = (int32_t)i;
            }
        }
    }
    return (int)k->air.n - 1;
}

/* A texture matrix that has no name: a projection that follows the camera, a surface that flows. */
static int FindTexMatrix(const float m[4][4])
{
    Tick *k = s_new;
    TexMatrix *n;
    float best = 0.1f;
    uint32_t i;
    int j;

    for (i = k->tex.n; i-- > 0;)
        if (!memcmp(k->tex.p[i].m, m, sizeof n->m))
            return (int)i;
    ROOM(k->tex, 1);
    n = &k->tex.p[k->tex.n++];
    memcpy(n->m, m, sizeof n->m);
    n->from = -1;
    for (i = 0; s_joined && i < s_old->tex.n; i++) {
        const float *a = s_old->tex.p[i].m[0], *b = m[0];
        float d = 0.0f, all = 0.0f;

        for (j = 0; j < 16; j++) {
            d += fabsf(a[j] - b[j]);
            all += fabsf(b[j]);
        }
        if (d < best * all) {
            best = d / all;
            n->from = d > 0.0f ? (int32_t)i : -1;
        }
    }
    return (int)k->tex.n - 1;
}

static uint32_t Bucket(const void *owner, int32_t part)
{
    uint64_t h = ((uint64_t)(uintptr_t)owner ^ (uint64_t)(uint32_t)part << 40) * 0x9e3779b97f4a7c15u;

    return (uint32_t)(h >> 52) & (ENTRY_BUCKETS - 1);
}

static Entry *NewEntry(const TickDraw *d)
{
    Tick *k = s_new;
    uint32_t b = Bucket(d->owner, d->part);
    const GfxTarget *target = k->target.p[d->it.target].t;
    int order = -1, seq = -1;
    int32_t i;
    Entry *e;

    for (i = k->bucket[b] - 1; i >= 0 && order < 0; i = k->entry.p[i].next) {
        e = &k->entry.p[i];
        if (e->owner != d->owner || e->part != d->part || e->target != target)
            continue;
        if (seq < 0)
            seq = (int)e->seq;                          /* the newest comes first */
        if (e->like == d->like)
            order = (int)e->order;
    }
    ROOM(k->entry, 1);
    e = &k->entry.p[k->entry.n++];
    memset(e, 0, sizeof *e);
    e->owner = d->owner;
    e->part = d->part;
    e->target = target;
    e->like = d->like;
    e->order = (uint32_t)(order + 1);
    e->seq = (uint32_t)(seq + 1);
    e->is2d = d->it.d.key.is2d;
    e->lighting = d->it.d.key.lighting;
    e->bones = -1;
    e->step = e->vstep = -1.0f;
    e->next = k->bucket[b] - 1;
    k->bucket[b] = (int32_t)k->entry.n;
    return e;
}

/* The same thing a tick ago. *exact: the same draw, too; else only its place counts, as when a car changes
   to a model of another detail or comes into a mirror's view. */
static const Entry *FindPair(const Entry *e, int *exact)
{
    const Entry *place = NULL;
    int32_t i;

    *exact = 1;
    for (i = s_old->bucket[Bucket(e->owner, e->part)] - 1; i >= 0; i = s_old->entry.p[i].next) {
        const Entry *o = &s_old->entry.p[i];

        if (o->owner != e->owner || o->part != e->part || o->is2d != e->is2d)
            continue;
        if (o->like == e->like && o->order == e->order) {
            if (o->target == e->target)
                return o;
            place = o;
        } else if (!place && o->target == e->target && o->seq == e->seq) {
            place = o;
        }
    }
    *exact = 0;
    return place;
}

/* a, where b's vertices were, made fit to be mixed with them. A vertex keeps this tick's texture
   coordinates when they went further than a quarter of the picture's own size: it shows another
   picture then, not the same one scrolled. */
static void FitVertices(GfxVtx *a, const GfxVtx *b, uint32_t n, int quads, int is2d)
{
    uint32_t i, k, step = quads ? 4 : n;

    for (i = 0; i + step <= n && step; i += step) {
        float u0 = b[i].u, u1 = u0, v0 = b[i].v, v1 = v0, du = 0.0f, dv = 0.0f;
        int same;

        for (k = i; k < i + step; k++) {
            u0 = fminf(u0, b[k].u);
            u1 = fmaxf(u1, b[k].u);
            v0 = fminf(v0, b[k].v);
            v1 = fmaxf(v1, b[k].v);
            du = fmaxf(du, fabsf(a[k].u - b[k].u));
            dv = fmaxf(dv, fabsf(a[k].v - b[k].v));
        }
        same = du <= (u1 - u0) * 0.25f && dv <= (v1 - v0) * 0.25f;
        if (is2d) {                                     /* the normals are texel limits: PIPELINE.md */
            int limits = quads && a[i].nz >= 0.0f && b[i].nz >= 0.0f;

            if (limits) {
                float wa = floorf(a[i].nz / 4096.0f), wb = floorf(b[i].nz / 4096.0f);

                same &= fabsf(wa - wb) <= 4.0f &&
                        fabsf((a[i].nz - wa * 4096.0f) - (b[i].nz - wb * 4096.0f)) <= 4.0f;
            } else if (quads && (a[i].nz >= 0.0f) != (b[i].nz >= 0.0f)) {
                same = 0;
            }
            for (k = i; k < i + step; k++) {
                a[k].nz = b[k].nz;
                if (!limits || !same) {
                    a[k].nx = b[k].nx;
                    a[k].ny = b[k].ny;
                }
            }
        }
        if (!same)
            for (k = i; k < i + step; k++) {
                a[k].u = b[k].u;
                a[k].v = b[k].v;
            }
    }
}

static void Centre(float c[3], const GfxVtx *v, uint32_t n)
{
    double x = 0, y = 0, z = 0;
    uint32_t i;

    for (i = 0; i < n; i++) {
        x += v[i].x;
        y += v[i].y;
        z += v[i].z;
    }
    c[0] = (float)(x / n);
    c[1] = (float)(y / n);
    c[2] = (float)(z / n);
}

/* f becomes d's block as it was a tick ago. 0: nothing in it but the camera moves. */
static int BuildFrom(RdrUniforms *f, const TickDraw *d, const Entry *pair, int exact)
{
    const RdrUniforms *u = &d->u, *o = pair ? &s_old->u.p[pair->u] : NULL;
    const RdrKey *k = &d->it.d.key;
    int i;

    *f = *u;
    if (o && !k->is2d)
        memcpy(f->world, o->world, sizeof f->world);
    if (o && exact) {
        if (pair->lighting == k->lighting) {
            memcpy(f->mat_ambient, o->mat_ambient, sizeof f->mat_ambient);
            memcpy(f->mat_emissive, o->mat_emissive, sizeof f->mat_emissive);
            memcpy(f->mat_diffuse, o->mat_diffuse, sizeof f->mat_diffuse);
            memcpy(f->mat_specular, o->mat_specular, 3 * sizeof(float));
        }
        if (k->textured && o->tex_size[0] == u->tex_size[0] && o->tex_size[1] == u->tex_size[1]) {
            memcpy(f->tex_env, o->tex_env, sizeof f->tex_env);
            if (k->tex_gen == GFX_TG_MATRIX && o->tex[3][3] != 0.0f)
                memcpy(f->tex, o->tex, sizeof f->tex);
            if (k->tex_gen == GFX_TG_UV && o->uv_xform[0] == u->uv_xform[0] && o->uv_xform[1] == u->uv_xform[1])
                for (i = 0; i < 2; i++) {
                    float step = u->uv_xform[2 + i] - o->uv_xform[2 + i];

                    if (!(i ? d->it.d.samp.clamp_v : d->it.d.samp.clamp_u))
                        step -= roundf(step);           /* a repeating picture that came round */
                    if (fabsf(step) <= 0.25f)
                        f->uv_xform[2 + i] = u->uv_xform[2 + i] - step;
                }
        }
    }
    if (s_texm >= 0 && !(o && exact) && s_new->tex.p[s_texm].from >= 0)
        memcpy(f->tex, s_old->tex.p[s_new->tex.p[s_texm].from].m, sizeof f->tex);
    if (s_air >= 0 && s_new->air.p[s_air].from >= 0) {
        const Air *a = &s_old->air.p[s_new->air.p[s_air].from].air;

        memcpy(f->light, a->light, sizeof f->light);
        memcpy(f->scene_ambient, a->ambient, sizeof f->scene_ambient);
        memcpy(f->fog_color, a->fog_color, sizeof f->fog_color);
        memcpy(f->fog, a->fog, sizeof f->fog);
    }
    return memcmp(f, u, sizeof *f) != 0;
}

/* The number of d's uniform block, joined with the one before when it is the same. */
static int32_t FindBlock(TickDraw *d, const Entry *pair, int exact)
{
    static RdrUniforms from;
    Tick *k = s_new;
    const RdrKey *key = &d->it.d.key;
    int moves;
    int32_t n;

    if (d->fresh) {
        s_plain = s_air = s_texm = -1;
        if (key->lighting || key->fog || key->tex_gen == GFX_TG_ENV)
            s_air = FindAir(&d->u, d->view >= 0 ? k->view.p[d->view].reach : 1000.0f);
        if (key->tex_gen == GFX_TG_MATRIX)
            s_texm = FindTexMatrix((const float (*)[4])d->u.tex);
        d->fresh = 0;
    }
    if (!pair && s_plain >= 0)
        return s_plain;
    moves = s_joined && BuildFrom(&from, d, pair, exact);
    n = (int32_t)k->u.n - 1;
    if (n < 0 || k->motion.p[n].view != d->view || (k->motion.p[n].from >= 0) != moves ||
        memcmp(&k->u.p[n], &d->u, sizeof d->u) ||
        (moves && memcmp(&k->from.p[k->motion.p[n].from], &from, sizeof from))) {
        ROOM(k->u, 1);
        ROOM(k->motion, 1);
        n = (int32_t)k->u.n++;
        k->motion.n++;
        k->u.p[n] = d->u;
        k->motion.p[n].view = d->view;
        k->motion.p[n].from = -1;
        if (moves) {
            ROOM(k->from, 1);
            k->motion.p[n].from = (int32_t)k->from.n;
            k->from.p[k->from.n++] = from;
        }
    }
    if (!pair)
        s_plain = n;
    return n;
}

static int SameLook(const TickItem *a, const TickItem *b)
{
    const RdrDraw *p = &a->d, *q = &b->d;

    return a->kind == b->kind && a->prim == b->prim && a->target == b->target && a->u == b->u &&
           a->tex_target == b->tex_target && a->tex_target != a->target && !memcmp(&p->key, &q->key, sizeof p->key) &&
           p->tex == q->tex && !memcmp(&p->samp, &q->samp, sizeof p->samp) &&
           !memcmp(p->blend_const, q->blend_const, sizeof p->blend_const) && p->stencil_ref == q->stencil_ref &&
           !memcmp(p->scissor, q->scissor, sizeof p->scissor);
}

static TickItem *NewItem(void)
{
    ROOM(s_new->item, 1);
    return &s_new->item.p[s_new->item.n++];
}

void tick_add(TickDraw *d, uint32_t nv, uint32_t ni)
{
    Tick *k = s_new;
    TickItem it = d->it, *last = k->item.n ? &k->item.p[k->item.n - 1] : NULL;
    const Entry *pair = NULL;
    Entry *e = NULL;
    int exact = 0;
    int is2d = it.d.key.is2d;
    float reach = is2d ? 96.0f : k->view.p[d->view].reach;
    uint32_t i;

    it.copy = it.bones = it.bones_from = -1;
    it.moves = 0;
    it.v = k->v.n;
    it.nv = nv;
    it.idx = k->idx.n;
    it.nidx = ni;
    if (d->owner) {
        e = NewEntry(d);
        if (s_joined && !gfx_frame_owner_is_cut(d->owner))
            pair = FindPair(e, &exact);
        if (pair && !is2d) {
            e->step = Distance(s_old->u.p[pair->u].world[3], d->u.world[3]);
            if (Jumped(e->step, reach, pair->step))
                pair = NULL;
        }
    }

    if (nv) {
        GfxVtx *a, *b = k->v.p + k->v.n;

        ROOM(k->from_v, nv);
        a = k->from_v.p + k->from_v.n;
        memcpy(a, b, nv * sizeof *a);
        if (pair && exact && pair->nv == nv) {
            const GfxVtx *was = s_old->v.p + pair->v;
            float ca[3], cb[3];

            Centre(ca, was, nv);
            Centre(cb, b, nv);
            if (is2d)
                ca[2] = cb[2] = 0.0f;                   /* depth is not a distance there */
            e->vstep = Distance(ca, cb);
            if (!Jumped(e->vstep, reach, pair->vstep)) {
                memcpy(a, was, nv * sizeof *a);
                FitVertices(a, b, nv, d->quads, is2d);
                it.moves = memcmp(a, b, nv * sizeof *a) != 0;
            }
        }
        k->v.n += nv;
        k->from_v.n += nv;
        k->idx.n += ni;
    }

    it.u = FindBlock(d, pair, exact);
    if (d->bones) {
        if (d->bones_fresh || !k->nbones) {
            k->bones = Room(k->bones, &k->bones_cap, k->nbones + 1, sizeof *k->bones);
            memcpy(k->bones[k->nbones++], d->bones, sizeof *k->bones);
            d->bones_fresh = 0;
        }
        it.bones = (int32_t)k->nbones - 1;
        it.bones_from = pair ? pair->bones : -1;
    }
    if (e) {
        e->u = it.u;
        e->v = it.v;
        e->nv = nv;
        e->bones = it.bones;
    }

    if (last && it.kind != TICK_MESH && SameLook(last, &it) && last->v + last->nv == it.v) {
        for (i = 0; i < ni; i++)                        /* one draw with the one before */
            k->idx.p[it.idx + i] += it.v - last->v;
        last->nv += nv;
        last->nidx += ni;
        last->moves |= it.moves;
        return;
    }
    *NewItem() = it;
}

void tick_clear(int target, const int scissor[4], int flags, const float rgb[4], int stencil, float depth)
{
    TickItem *it = NewItem();

    memset(it, 0, sizeof *it);
    it->kind = TICK_CLEAR;
    it->target = target;
    it->tex_target = it->copy = it->u = it->bones = it->bones_from = -1;
    memcpy(it->d.scissor, scissor, sizeof it->d.scissor);
    it->u2.clear.flags = flags;
    it->u2.clear.stencil = stencil;
    it->u2.clear.depth = depth;
    memcpy(it->u2.clear.rgb, rgb, sizeof it->u2.clear.rgb);
}

void tick_visibility(int target, float x, float y, float size, float depth, float *result)
{
    TickItem *it = NewItem();
    uint32_t i;

    memset(it, 0, sizeof *it);
    it->kind = TICK_VISIBILITY;
    it->target = target;
    it->tex_target = it->copy = it->u = it->bones = it->bones_from = -1;
    it->u2.vis.x = it->u2.vis.from_x = x;
    it->u2.vis.y = it->u2.vis.from_y = y;
    it->u2.vis.size = size;
    it->u2.vis.depth = depth;
    it->u2.vis.result = result;
    for (i = 0; s_joined && i < s_old->item.n; i++) {   /* who asks is its name */
        const TickItem *o = &s_old->item.p[i];

        if (o->kind == TICK_VISIBILITY && o->u2.vis.result == result) {
            if (hypotf(o->u2.vis.x - x, o->u2.vis.y - y) <= 96.0f) {
                it->u2.vis.from_x = o->u2.vis.x;
                it->u2.vis.from_y = o->u2.vis.y;
            }
            break;
        }
    }
}

/* ---- what belongs to the tick and what to the picture ---- */

static int WholeScissor(const TickTarget *t, const int sc[4])
{
    return sc[0] <= 0 && sc[1] <= 0 && (float)(sc[0] + sc[2]) > t->w - 1.0f && (float)(sc[1] + sc[3]) > t->h - 1.0f;
}

/* Whether a draw leaves nothing of what the target held: opaque rectangles over all of it. */
static int Covers(const Tick *k, const TickItem *it, const TickTarget *t)
{
    const RdrKey *key = &it->d.key;
    const float *p = k->u.p[it->u].viewport;
    double area = 0;
    uint32_t i, j;

    if (it->kind != TICK_DRAW || !key->is2d || key->blend || key->alpha_test || key->color_test ||
        key->stencil_test || (key->depth_test && key->depth_func != GFX_ALWAYS) || key->write_rgb != 7 ||
        it->nv % 4 || it->nidx != it->nv / 4 * 6 || !WholeScissor(t, it->d.scissor))
        return 0;
    for (i = 0; i < it->nv; i += 4) {
        float x0 = 1, x1 = -1, y0 = 1, y1 = -1;

        for (j = 0; j < 4; j++) {
            const GfxVtx *v = &k->v.p[it->v + i + j];
            float x = v->x * p[0] + p[2], y = v->y * p[1] + p[3];

            x0 = fminf(x0, x);
            x1 = fmaxf(x1, x);
            y0 = fminf(y0, y);
            y1 = fmaxf(y1, y);
        }
        x0 = fmaxf(x0, -1);
        x1 = fminf(x1, 1);
        y0 = fmaxf(y0, -1);
        y1 = fminf(y1, 1);
        if (x1 > x0 && y1 > y0)
            area += (double)(x1 - x0) * (double)(y1 - y0);
    }
    return area > 3.999;                                /* of 2 x 2 */
}

static void SortTargets(Tick *k)
{
    uint32_t i, c;

    for (i = 0; i < k->item.n; i++) {
        const TickItem *it = &k->item.p[i];
        const RdrKey *key = &it->d.key;
        TickTarget *t = &k->target.p[it->target];

        if (it->kind == TICK_VISIBILITY)
            continue;
        if (it->target)
            k->draws_targets = 1;
        if (it->tex_target >= 0) {
            TickTarget *r = &k->target.p[it->tex_target];

            if (r->t == &g_gfxLastFrame)
                k->uses_last = 1;
            if (it->target && !it->tex_target)
                k->targets_need_screen = 1;
            if (it->tex_target && !r->color_set)
                r->once = 1;                            /* what it held in the last tick is wanted */
        }
        if (it->kind == TICK_CLEAR) {
            if (WholeScissor(t, it->d.scissor)) {
                t->color_set |= (it->u2.clear.flags & GFX_CLEAR_COLOR) != 0;
                t->depth_set |= (it->u2.clear.flags & GFX_CLEAR_DEPTH) != 0;
                t->stencil_set |= (it->u2.clear.flags & GFX_CLEAR_STENCIL) != 0;
            } else {
                t->once |= !t->color_set;
            }
        } else {
            if (!t->color_set && !(t->color_set = (uint8_t)Covers(k, it, t)))
                t->once = 1;
            if ((key->depth_test && !t->depth_set && key->depth_func != GFX_ALWAYS) ||
                (key->stencil_test && !t->stencil_set))
                t->once = 1;
        }
    }
    for (i = 0; i < k->target.n; i++)
        k->target.p[i].once = i && (k->target.p[i].once || k->target.p[i].t->fixed);
    k->target.p[0].once = 0;

    /* a picture that shows a target before the tick has finished it needs a copy of it as it was */
    for (i = 0; i < k->item.n; i++) {
        const TickItem *it = &k->item.p[i];

        if (it->kind != TICK_VISIBILITY)
            k->target.p[it->target].last_write = (int32_t)i;
    }
    {
        int32_t *so_far = gfx_grow(NULL, k->target.n * sizeof *so_far);

        for (i = 0; i < k->target.n; i++)
            so_far[i] = -1;
        for (i = 0; i < k->item.n; i++) {
            TickItem *it = &k->item.p[i];
            const TickTarget *r = it->tex_target >= 0 ? &k->target.p[it->tex_target] : NULL;

            if (r && r->once && !k->target.p[it->target].once && r->last_write > (int32_t)i) {
                for (c = 0; c < k->copy.n; c++)
                    if (k->copy.p[c].target == it->tex_target && k->copy.p[c].after == so_far[it->tex_target])
                        break;
                if (c == k->copy.n) {
                    ROOM(k->copy, 1);
                    k->copy.p[k->copy.n++] = (TickCopy){ it->tex_target, so_far[it->tex_target], -1 };
                }
                it->copy = (int32_t)c;
            }
            if (it->kind != TICK_VISIBILITY)
                so_far[it->target] = (int32_t)i;
        }
        free(so_far);
    }
}

/* ---- lines, points and rectangles in space ---- */

/* They have a size on the screen, not in the model. Their corners are placed by moving the vertices
   in model space by what makes the wanted step on the screen at the same depth, so that the GPU
   still lights, fogs and textures them. */
typedef struct Placer {
    float mv[4][4];                                     /* model to view */
    const float (*p)[4];                                /* view to clip */
    float inv[3][3];                                    /* view directions to model directions */
    float w, h;
} Placer;

typedef struct Placed {
    float clip[4];
    float x, y;                                         /* on the screen */
} Placed;

static int Placer_Init(Placer *q, const RdrUniforms *u, float w, float h)
{
    double wide[4][4], inv[3][3];
    int i, j;

    Multiply(q->mv, u->world, u->view);
    q->p = u->proj;
    q->w = w;
    q->h = h;
    Widen(wide, (const float (*)[4])q->mv);
    if (q->p[0][0] == 0.0f || q->p[1][1] == 0.0f || !Invert3(inv, (const double (*)[4])wide))
        return 0;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            q->inv[i][j] = (float)inv[i][j];
    return 1;
}

static void Placer_Clip(const Placer *q, const GfxVtx *v, float clip[4])
{
    float view[4];

    Transform(view, &v->x, (const float (*)[4])q->mv);
    Transform(clip, view, q->p);
}

/* Where v is on the screen; 0 when it is not in front of the near plane. */
static int Placer_Place(const Placer *q, const GfxVtx *v, Placed *o)
{
    Placer_Clip(q, v, o->clip);
    if (o->clip[2] + o->clip[3] < 0.0f || o->clip[3] <= 0.0f)
        return 0;
    o->x = (o->clip[0] / o->clip[3] * 0.5f + 0.5f) * q->w;
    o->y = (0.5f - o->clip[1] / o->clip[3] * 0.5f) * q->h;
    return 1;
}

/* Moves v, which has clip depth w, by (dx, dy) pixels of the screen. */
static void Placer_Move(const Placer *q, GfxVtx *v, float w, float dx, float dy)
{
    float vx = dx * 2.0f / q->w * w / q->p[0][0], vy = dy * -2.0f / q->h * w / q->p[1][1];

    v->x += vx * q->inv[0][0] + vy * q->inv[1][0];
    v->y += vx * q->inv[0][1] + vy * q->inv[1][1];
    v->z += vx * q->inv[0][2] + vy * q->inv[1][2];
}

static GfxColor MixColor(GfxColor a, GfxColor b, float t)
{
    GfxColor c = 0;
    int i;

    if (a == b)
        return b;
    for (i = 0; i < 32; i += 8) {
        float x = (float)(a >> i & 255), y = (float)(b >> i & 255);

        c |= (GfxColor)(x + (y - x) * t + 0.5f) << i;
    }
    return c;
}

/* Cuts the line from a to b at the near plane; 0 when all of it is behind. */
static int CutLine(const Placer *q, GfxVtx *a, GfxVtx *b)
{
    float ca[4], cb[4], da, db;

    Placer_Clip(q, a, ca);
    Placer_Clip(q, b, cb);
    da = ca[2] + ca[3];
    db = cb[2] + cb[3];
    if (da < 0.0f && db < 0.0f)
        return 0;
    if (da < 0.0f || db < 0.0f) {
        GfxVtx *out = da < 0.0f ? a : b;
        const GfxVtx *in = da < 0.0f ? b : a;
        float t = (da < 0.0f ? db : da) / fabsf(da - db) * 0.9999f;

        MixN(&out->x, &in->x, &out->x, 8, t);           /* position, normal, texture coordinates */
        out->color = MixColor(in->color, out->color, t);
    }
    return 1;
}

/* The two corners a and b of a rectangle as four vertices: a, right of a, below a, b. Its depth and
   colour are b's. When it runs down to the left or up to the right the hardware turns the picture. */
static void PlaceSprite(const Placer *pl, GfxVtx q[4], const GfxVtx *a, const GfxVtx *b, const Placed *pa,
                        const Placed *pb)
{
    int turned = (pa->x < pb->x && pa->y > pb->y) || (pa->x > pb->x && pa->y < pb->y), k;

    q[0] = q[1] = q[2] = q[3] = *b;                     /* every corner at b's depth */
    q[0].u = a->u;
    q[0].v = a->v;
    q[turned ? 2 : 1].v = a->v;
    q[turned ? 1 : 2].u = a->u;
    for (k = 0; k < 4; k++)
        Placer_Move(pl, &q[k], pb->clip[3], k & 1 ? 0.0f : pa->x - pb->x, k & 2 ? 0.0f : pa->y - pb->y);
}

/* n vertices of the given kind as rectangles in s_placed; how many rectangles. */
static uint32_t Place(const TickItem *it, const RdrUniforms *u, const GfxVtx *v)
{
    static const uint8_t order[6] = { 0, 1, 2, 2, 1, 3 };
    uint32_t i, nq = 0, step = it->prim == GFX_POINTS ? 1 : 2;
    int k;
    Placer pl;

    if (!Placer_Init(&pl, u, it->d.viewport[2], it->d.viewport[3]))
        return 0;
    if (it->nv > s_placedCap) {
        s_placedCap = it->nv * 2;
        s_placed = gfx_grow(s_placed, (size_t)s_placedCap * 4 * sizeof *s_placed);
        s_placedIdx = gfx_grow(s_placedIdx, (size_t)s_placedCap * 6 * sizeof *s_placedIdx);
        for (i = 0; i < s_placedCap; i++)
            for (k = 0; k < 6; k++)
                s_placedIdx[i * 6 + (uint32_t)k] = i * 4 + order[k];
    }
    for (i = 0; i + step <= it->nv; i += step) {
        GfxVtx a = v[i], b = v[i + step - 1], *q = s_placed + nq * 4;
        Placed sa, sb;

        if (it->prim == GFX_POINTS) {
            if (!Placer_Place(&pl, &a, &sa))
                continue;
            for (k = 0; k < 4; k++) {
                q[k] = a;
                Placer_Move(&pl, &q[k], sa.clip[3], k & 1 ? 0.5f : -0.5f, k & 2 ? 0.5f : -0.5f);
            }
        } else if (it->prim == GFX_LINES) {
            float ox, oy;

            if (!CutLine(&pl, &a, &b) || !Placer_Place(&pl, &a, &sa) || !Placer_Place(&pl, &b, &sb))
                continue;
            ox = fabsf(sb.x - sa.x) >= fabsf(sb.y - sa.y) ? 0.0f : 0.5f;
            oy = 0.5f - ox;
            q[0] = q[1] = a;
            q[2] = q[3] = b;
            Placer_Move(&pl, &q[0], sa.clip[3], -ox, -oy);
            Placer_Move(&pl, &q[1], sa.clip[3], ox, oy);
            Placer_Move(&pl, &q[2], sb.clip[3], -ox, -oy);
            Placer_Move(&pl, &q[3], sb.clip[3], ox, oy);
        } else {
            if (!Placer_Place(&pl, &a, &sa) || !Placer_Place(&pl, &b, &sb))
                continue;
            PlaceSprite(&pl, q, &a, &b, &sa, &sb);
        }
        nq++;
    }
    return nq;
}

/* ---- the picture of a moment ---- */

static void Unit(float v[3])
{
    float d = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);

    if (d > 0.0f) {
        v[0] /= d;
        v[1] /= d;
        v[2] /= d;
    }
}

static const TickView *ViewNow(Tick *k, int i, float t)
{
    TickView *v = &k->view.p[i];

    if (v->shown == s_show)
        return v;
    v->shown = s_show;
    memcpy(v->now_view, v->view, sizeof v->now_view);
    if (v->eye_moves) {
        double eye[4][4], back[4][4];

        MixPlace(eye, (const double (*)[4])v->from_eye, (const double (*)[4])v->eye, t);
        if (InvertPlace(back, (const double (*)[4])eye))
            Narrow(v->now_view, (const double (*)[4])back);
    }
    MixN(v->now_proj[0], v->from_proj[0], v->proj[0], 16, t);
    return v;
}

/* Block i at the moment t. At 1 it is the tick's own. */
static const RdrUniforms *BlockNow(Tick *k, int32_t i, float t)
{
    const RdrUniforms *u = &k->u.p[i], *f;
    const Motion *m = &k->motion.p[i];
    int camera = m->view >= 0 && k->view.p[m->view].moves, j;
    RdrUniforms *o;

    if (t >= 1.0f || (m->from < 0 && !camera))
        return u;
    o = &s_now[i];
    if (s_nowFor[i] == s_show)
        return o;
    s_nowFor[i] = s_show;
    *o = *u;
    if (camera) {
        const TickView *v = ViewNow(k, m->view, t);

        memcpy(o->view, v->now_view, sizeof o->view);
        memcpy(o->proj, v->now_proj, sizeof o->proj);
    }
    if (m->from < 0)
        return o;
    f = &k->from.p[m->from];
    MixMatrix(o->world, f->world, u->world, t);
    MixN(o->tex[0], f->tex[0], u->tex[0], 16, t);
    for (j = 0; j < 4; j++) {
        RdrLight *l = &o->light[j];
        const RdrLight *a = &f->light[j], *b = &u->light[j];

        MixN(l->pos, a->pos, b->pos, 3, t);
        if (b->pos[3] == GFX_LIGHT_DIRECTIONAL)
            Unit(l->pos);
        MixN(l->dir, a->dir, b->dir, 3, t);
        Unit(l->dir);
        MixN(l->ambient, a->ambient, b->ambient, 3, t);
        MixN(l->diffuse, a->diffuse, b->diffuse, 3, t);
        MixN(l->specular, a->specular, b->specular, 3, t);
    }
    MixN(o->scene_ambient, f->scene_ambient, u->scene_ambient, 4, t);
    MixN(o->mat_emissive, f->mat_emissive, u->mat_emissive, 4, t);
    MixN(o->mat_ambient, f->mat_ambient, u->mat_ambient, 4, t);
    MixN(o->mat_diffuse, f->mat_diffuse, u->mat_diffuse, 4, t);
    MixN(o->mat_specular, f->mat_specular, u->mat_specular, 4, t);
    MixN(o->fog_color, f->fog_color, u->fog_color, 4, t);
    MixN(o->fog, f->fog, u->fog, 4, t);
    MixN(o->tex_env, f->tex_env, u->tex_env, 4, t);
    MixN(o->uv_xform, f->uv_xform, u->uv_xform, 4, t);
    return o;
}

static const GfxVtx *VerticesNow(const Tick *k, const TickItem *it, float t)
{
    const GfxVtx *a = k->from_v.p + it->v, *b = k->v.p + it->v;
    uint32_t i;

    if (!it->moves || t >= 1.0f)
        return b;
    if (it->nv > s_mixCap) {
        s_mixCap = it->nv * 2;
        s_mix = gfx_grow(s_mix, s_mixCap * sizeof *s_mix);
    }
    for (i = 0; i < it->nv; i++) {
        MixN(&s_mix[i].x, &a[i].x, &b[i].x, 8, t);
        s_mix[i].color = MixColor(a[i].color, b[i].color, t);
    }
    return s_mix;
}

static void BonesNow(const Tick *k, const TickItem *it, float t)
{
    int i;

    if (it->bones_from < 0 || t >= 1.0f || k != s_new) {
        memcpy(s_nowBones, k->bones[it->bones], sizeof s_nowBones);
        return;
    }
    for (i = 0; i < RDR_MAX_BONES; i++) {
        float a[4][4], b[4][4], m[4][4];

        memcpy(a, s_old->bones[it->bones_from][i], sizeof a);
        memcpy(b, k->bones[it->bones][i], sizeof b);
        MixMatrix(m, (const float (*)[4])a, (const float (*)[4])b, t);
        memcpy(s_nowBones[i], m, sizeof m);
    }
}

/* ---- drawing it ---- */

static const GfxTarget *s_on;                           /* the renderer's present target */

static void GoTo(const GfxTarget *t)
{
    if (t == s_on)
        return;
    s_on = t;
    rdr_set_target(Info(t)->h);
}

/* What t holds after the draws given so far. */
static RdrTex TextureOf(const GfxTarget *t)
{
    TargetInfo *ti = Info(t);

    if (ti->drawn || !ti->tex || (t == s_on && !ti->aside)) {
        ti->tex = rdr_target_tex(ti->h);
        ti->drawn = 0;
        ti->aside = t == s_on;
    }
    return ti->tex;
}

/* The picture tex over all of the target to, which is w x h game pixels. */
static void CopyPicture(const GfxTarget *to, RdrTex tex, float w, float h)
{
    static const uint32_t order[6] = { 0, 1, 2, 2, 1, 3 };
    static RdrUniforms block[2];                        /* one after another: a new block has a new address */
    static int turn;
    RdrUniforms *u = &block[turn ^= 1];
    GfxVtx v[4];
    RdrDraw d;
    int i;

    memset(&d, 0, sizeof d);
    memset(u, 0, sizeof *u);
    memset(v, 0, sizeof v);
    GoTo(to);
    d.tex = tex;
    d.key.prim = 2;
    d.key.is2d = 1;
    d.key.vflags = GFX_V_UV;
    d.key.smooth = 1;
    d.key.textured = 1;
    d.key.tex_func = GFX_TF_REPLACE;
    d.key.write_rgb = 7;
    d.key.target_fixed = to ? to->fixed : 0;
    d.samp.clamp_u = d.samp.clamp_v = 1;
    u->tex_size[0] = w;
    u->tex_size[1] = h;
    u->tex_size[2] = 1.0f / w;
    u->tex_size[3] = 1.0f / h;
    u->viewport[0] = 2.0f / w;
    u->viewport[1] = -2.0f / h;
    u->viewport[2] = -1.0f;
    u->viewport[3] = 1.0f;
    u->depth[2] = 1.0f / 65535.0f;
    u->misc[1] = u->misc[2] = u->misc[3] = 1.0f;
    for (i = 0; i < 4; i++) {
        v[i].x = v[i].u = i & 1 ? w : 0.0f;
        v[i].y = v[i].v = i & 2 ? h : 0.0f;
        v[i].nz = -1.0f;
        v[i].color = 0xffffffffu;
    }
    d.u = u;
    d.scissor[2] = (int)ceilf(w);
    d.scissor[3] = (int)ceilf(h);
    d.viewport[2] = w;
    d.viewport[3] = h;
    d.v = v;
    d.nv = 4;
    d.idx = order;
    d.nidx = 6;
    rdr_draw(&d);
    Info(to)->drawn = 1;
}

/* Takes copy c of the tick when it has not been; the texture that holds it. */
static RdrTex CopyTexture(Tick *k, TickCopy *c)
{
    const TickTarget *from = &k->target.p[c->target];

    if (c->pool < 0) {
        const GfxTarget *on = s_on;
        PoolTarget *p;
        uint32_t i;

        for (i = 0; i < s_pool.n; i++) {
            p = &s_pool.p[i];
            if (p->tick + 1 < k->no && p->t.w == from->t->w && p->t.h == from->t->h &&
                p->t.fixed == from->t->fixed && p->t.screen == from->t->screen)
                break;
        }
        if (i == s_pool.n) {
            ROOM(s_pool, 1);
            p = &s_pool.p[s_pool.n++];
            memset(p, 0, sizeof *p);
            p->t.w = from->t->w;
            p->t.h = from->t->h;
            p->t.fixed = from->t->fixed;
            p->t.screen = from->t->screen;
        }
        c->pool = (int32_t)i;
        s_pool.p[i].tick = k->no;
        CopyPicture(&s_pool.p[i].t, TextureOf(from->t), from->w, from->h);
        GoTo(on);
    }
    return TextureOf(&s_pool.p[c->pool].t);
}

static void DropOldCopies(uint32_t no)
{
    uint32_t i;

    for (i = 0; i < s_pool.n; i++)
        if (s_pool.p[i].t.gpu && s_pool.p[i].tick + COPY_KEEP_TICKS < no)
            ReleaseTarget(&s_pool.p[i].t);
}

static void ShowItem(Tick *k, const TickItem *it, float t)
{
    const TickTarget *target = &k->target.p[it->target];
    RdrDraw d;
    RdrTex tex = 0;

    if (it->copy >= 0)
        tex = CopyTexture(k, &k->copy.p[it->copy]);
    GoTo(target->t);
    if (it->kind == TICK_CLEAR) {
        rdr_clear(it->u2.clear.flags, it->u2.clear.rgb, it->u2.clear.stencil, it->u2.clear.depth, it->d.scissor);
        Info(target->t)->drawn = 1;
        return;
    }
    if (it->kind == TICK_VISIBILITY) {
        rdr_visibility(Mix(it->u2.vis.from_x, it->u2.vis.x, t), Mix(it->u2.vis.from_y, it->u2.vis.y, t),
                       it->u2.vis.size, it->u2.vis.depth, it->u2.vis.result);
        return;
    }
    d = it->d;
    if (it->copy >= 0)
        d.tex = tex;
    else if (it->tex_target >= 0)
        d.tex = TextureOf(k->target.p[it->tex_target].t);
    d.u = BlockNow(k, it->u, t);
    if (it->bones >= 0) {
        BonesNow(k, it, t);
        d.bones = (const float (*)[16])s_nowBones;
    }
    if (it->kind != TICK_MESH) {
        d.v = VerticesNow(k, it, t);
        d.nv = it->nv;
        d.idx = k->idx.p + it->idx;
        d.nidx = it->nidx;
        if (it->kind == TICK_PLACED) {
            uint32_t nq = Place(it, d.u, d.v);

            if (!nq)
                return;
            d.v = s_placed;
            d.nv = nq * 4;
            d.idx = s_placedIdx;
            d.nidx = nq * 6;
        }
    }
    rdr_draw(&d);
    Info(target->t)->drawn = 1;
}

/* The device was lost and the targets with it: what the tick before drew into those that the new one
   leaves alone is drawn again. */
static void DrawLostTargets(Tick *old, const Tick *k)
{
    uint32_t i, j;

    if (!old->no)
        return;
    for (i = 0; i < old->copy.n; i++)
        old->copy.p[i].pool = -1;
    for (i = 0; i < old->item.n; i++) {
        const TickItem *it = &old->item.p[i];
        const GfxTarget *t = old->target.p[it->target].t;

        if (!t || it->kind == TICK_VISIBILITY)
            continue;
        for (j = 0; j < k->target.n; j++)
            if (k->target.p[j].t == t && k->target.p[j].last_write >= 0)
                break;
        if (j == k->target.n)
            ShowItem(old, it, 1.0f);
    }
}

/* One frame of the renderer with tick k at the moment t. screen: the picture too, not only what is drawn
   into targets. win_w x win_h is 0 x 0 when it is not to be seen. 0: the device cannot draw now. */
static int Show(Tick *k, float t, int win_w, int win_h, int screen)
{
    int first = !k->worked;
    uint32_t i;

    if (!rdr_frame_begin(win_w, win_h, k->view_w, k->view_h))
        return 0;
    s_show++;
    if (k->u.n > s_nowCap) {
        s_nowCap = k->u.n * 2;
        s_now = gfx_grow(s_now, s_nowCap * sizeof *s_now);
        s_nowFor = gfx_grow(s_nowFor, s_nowCap * sizeof *s_nowFor);
        memset(s_nowFor, 0, s_nowCap * sizeof *s_nowFor);
    }
    s_on = NULL;
    Info(NULL)->drawn = 1;
    if (rdr_target_losses() != s_losses) {
        s_losses = rdr_target_losses();
        s_haveShown = 0;
        for (i = 0; i < k->copy.n; i++)
            k->copy.p[i].pool = -1;
        if (k == s_new)
            DrawLostTargets(&s_tick[s_new == &s_tick[0]], k);
        first = 1;
    }
    if (screen && !k->turned) {                         /* the picture shown last becomes the last frame's */
        k->turned = 1;
        if (s_haveShown) {
            uint32_t gpu = s_shown.gpu;

            s_shown.gpu = g_gfxLastFrame.gpu;
            g_gfxLastFrame.gpu = gpu;
            s_haveShown = 0;
        }
    }
    for (i = 0; i < k->item.n; i++) {
        const TickItem *it = &k->item.p[i];
        const TickTarget *target = &k->target.p[it->target];

        if (it->kind == TICK_VISIBILITY ? !first || !screen : target->once ? !first : !it->target && !screen)
            continue;
        ShowItem(k, it, target->once ? 1.0f : t);
    }
    if (screen && s_keepPicture) {
        CopyPicture(&s_shown, TextureOf(NULL), k->view_w, k->view_h);
        s_haveShown = 1;
    }
    GoTo(NULL);
    rdr_frame_end();
    k->worked = 1;
    return 1;
}

/* ---- from tick to tick ---- */

void tick_open(void)
{
    s_losses = rdr_target_losses();
}

void tick_begin(void)
{
    const RrView *view = rr_view();
    Tick *k = s_new;
    uint32_t no = k->no + 1;

    /* No picture of the newest tick was shown, but what it draws into targets the game may count on,
       and so may the fade on the picture itself. */
    if (k->no && !k->worked && (k->draws_targets || k->uses_last))
        Show(k, 1.0f, 0, 0, k->targets_need_screen || k->uses_last);

    s_old = k;
    s_new = k = &s_tick[k == &s_tick[0]];
    FreeDeadTargets(2);
    DropOldCopies(no);
    k->no = no;
    k->view_w = view->w;
    k->view_h = view->h;
    k->worked = k->turned = k->draws_targets = k->targets_need_screen = k->uses_last = 0;
    k->item.n = k->target.n = k->view.n = k->air.n = k->tex.n = k->copy.n = k->entry.n = 0;
    k->u.n = k->motion.n = k->from.n = k->v.n = k->from_v.n = k->idx.n = k->nbones = 0;
    memset(k->bucket, 0, sizeof k->bucket);
    s_joined = s_old->no && !gfx_frame_is_cut();
    s_plain = s_air = s_texm = -1;
    tick_target(NULL);
}

void tick_end(void)
{
    uint32_t i;

    SortTargets(s_new);
    for (i = 0; i < s_dead.n; i++)
        s_dead.p[i].age++;
    if (s_new->uses_last) {
        Tick *old = &s_tick[s_new == &s_tick[0]];

        /* pictures are only copied aside while someone wants them: the first is drawn once more */
        if (!s_haveShown && old->no && !s_keepPicture) {
            s_keepPicture = PICTURE_KEEP_TICKS;
            Show(old, 1.0f, 0, 0, 1);
        }
        s_keepPicture = PICTURE_KEEP_TICKS;
    } else if (s_keepPicture) {
        s_keepPicture--;
    }
}

void gfx_present(float alpha)
{
    int w = 0, h = 0;

    if (!s_new->no || !gfx_open())
        return;
    /* A window nobody can see is given as 0 x 0: the frame is drawn, since the game draws some targets
       only once, and gfx_present is back at once. */
    if (host_window_visible())
        host_window_pixels(&w, &h);
    Show(s_new, alpha >= 0.0f && alpha < 1.0f ? alpha : alpha < 0.0f ? 0.0f : 1.0f, w, h, 1);
}

static void FreeTick(Tick *k)
{
    free(k->item.p);
    free(k->target.p);
    free(k->view.p);
    free(k->air.p);
    free(k->tex.p);
    free(k->copy.p);
    free(k->entry.p);
    free(k->u.p);
    free(k->motion.p);
    free(k->from.p);
    free(k->v.p);
    free(k->from_v.p);
    free(k->idx.p);
    free(k->bones);
    memset(k, 0, sizeof *k);
}

/* Before the renderer ends. */
void tick_close(void)
{
    uint32_t i;

    FreeDeadTargets(0);
    ReleaseTarget(&g_gfxLastFrame);
    ReleaseTarget(&s_shown);
    for (i = 0; i < s_pool.n; i++)
        ReleaseTarget(&s_pool.p[i].t);
    free(s_pool.p);
    memset(&s_pool, 0, sizeof s_pool);
    free(s_dead.p);
    memset(&s_dead, 0, sizeof s_dead);
    FreeTick(&s_tick[0]);
    FreeTick(&s_tick[1]);
    s_haveShown = s_keepPicture = s_joined = 0;
    free(s_now);
    free(s_nowFor);
    free(s_mix);
    free(s_placed);
    free(s_placedIdx);
    s_now = NULL;
    s_nowFor = NULL;
    s_mix = s_placed = NULL;
    s_placedIdx = NULL;
    s_nowCap = s_mixCap = s_placedCap = 0;
}
