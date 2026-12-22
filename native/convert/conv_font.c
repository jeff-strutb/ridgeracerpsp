/* conv_font.c: letters drawn anew in high resolution.
 *
 * The disc's letters are pictures of 7 to 9 pixels in height with strokes one pixel wide: enlarging them shows
 * their pixels or a blur. font_shapes.h has each letter as a drawing of strokes. Here a drawing is fitted to
 * the disc's picture of its letter: its box, its free places, the roundness of its corners and the width of
 * its strokes are moved until the drawing, seen in the disc's pixels, gives the disc's picture as nearly as it
 * can. Then it is drawn at FONT_SCALE times the size, so a letter keeps its place, size, weight and width. */
#include "conv_font.h"
#include "font_shapes.h"
#include "conv_media.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct P2 { float x, y; } P2;

enum { MAX_POINTS = 160, MAX_VARS = 20, MAX_STROKES = 12, MAX_SEGS = 400, CURVE_STEPS = 10 };

/* ---- a drawing, read from its text ---- */

/* A coordinate: k, or k + sign * the place var; on >= 0: on the first line of that stroke. */
typedef struct Coord { float k; int8_t var, on; float sign; } Coord;
typedef struct Point { Coord x, y; uint8_t round, butt; } Point;
typedef struct Stroke { int first, n; int filled; } Stroke;
typedef struct Drawing {
    Point point[MAX_POINTS];
    Stroke stroke[MAX_STROKES];
    int npoint, nstroke, nvar;
    float var[MAX_VARS];                /* the places at first, in percent */
    int clip_x, clip_y;
    float width;                        /* of a stroke, as a part of the face's */
} Drawing;

static float number(const char **s)
{
    char *end;
    float v = (float)strtol(*s, &end, 10);
    *s = end;
    return v;
}

static Coord coordinate(Drawing *d, const char **s, int8_t names[26])
{
    Coord c = { 0, -1, -1, 1 };
    const char *p = *s;

    if (*p == '@' || (*p == '-' && p[1] == '@')) {
        if (*p == '-') {
            c.k = 100;
            c.sign = -1;
            p++;
        }
        p++;
        c.on = (int8_t)(number(&p) - 1);
    } else if ((*p >= 'a' && *p <= 'z') || (*p == '-' && p[1] >= 'a' && p[1] <= 'z')) {
        if (*p == '-') {
            c.k = 100;
            c.sign = -1;
            p++;
        }
        int8_t *v = &names[*p++ - 'a'];
        if (*p >= '0' && *p <= '9') {
            float at = number(&p);
            if (*v < 0) {
                *v = (int8_t)d->nvar++;
                d->var[*v] = at;
            }
        }
        c.var = *v;
    } else {
        c.k = number(&p);
    }
    *s = p;
    return c;
}

static void read_drawing(Drawing *d, const char *s)
{
    int8_t names[26];

    memset(d, 0, sizeof *d);
    memset(names, -1, sizeof names);
    d->width = 1;
    if (*s == '#' || *s == '^' || *s == '<') {
        d->clip_x = *s != '^';
        d->clip_y = *s != '<';
        s++;
    }
    if (*s == '%') {
        s++;
        d->width = number(&s) * 0.01f;
    }
    while (*s && d->nstroke < MAX_STROKES) {
        Stroke *k = &d->stroke[d->nstroke++];
        while (*s == ' ')
            s++;
        if (*s == '=') {
            k->filled = 1;
            s++;
        }
        k->first = d->npoint;
        while (*s && *s != ';' && d->npoint < MAX_POINTS) {
            Point *p = &d->point[d->npoint++];
            p->x = coordinate(d, &s, names);
            if (*s == ',')
                s++;
            p->y = coordinate(d, &s, names);
            for (; *s == '~' || *s == '|'; s++)
                *(*s == '~' ? &p->round : &p->butt) = 1;
            while (*s == ' ')
                s++;
        }
        k->n = d->npoint - k->first;
        if (*s == ';')
            s++;
    }
}

/* ---- a drawing in its place ---- */

/* What the fitting moves. The free places are in percent of the box. */
enum { V_LEFT, V_TOP, V_RIGHT, V_BOTTOM, V_ROUND, V_WIDTH, V_FIXED };
typedef struct Fit { float v[V_FIXED + MAX_VARS]; } Fit;

/* A straight piece of a stroke: a strip about a line, cut at its two ends. The cut of a joint runs through the
   corner, and its two pieces meet there; a free end's is level or upright. */
typedef struct Seg {
    P2 a, n, cut0, cut1;                /* a point, the direction across, the cuts' directions outwards */
    float half, d0, d1;
    uint8_t free0, free1;
    float x0, y0, x1, y1;               /* all of it is within */
} Seg;

typedef struct Outline {
    Seg seg[MAX_SEGS];
    int nseg;
    P2 poly[MAX_POINTS];                /* the filled shape */
    int npoly;
    int clip_x, clip_y;                 /* nothing is drawn beyond these */
    float x0, y0, x1, y1;
} Outline;

static P2 sub(P2 a, P2 b) { return (P2){ a.x - b.x, a.y - b.y }; }
static float dot(P2 a, P2 b) { return a.x * b.x + a.y * b.y; }
static P2 unit(P2 a)
{
    float l = sqrtf(dot(a, a));
    return l > 1e-6f ? (P2){ a.x / l, a.y / l } : (P2){ 1, 0 };
}

static float percent(const Coord *c, const float *var) { return c->k + (c->var >= 0 ? c->sign * var[c->var] : 0); }

static P2 place(const Drawing *d, const Fit *f, int i)
{
    const Point *p = &d->point[i];
    float y = percent(&p->y, &f->v[V_FIXED]), x;

    if (p->x.on >= 0) {
        const Point *q = &d->point[d->stroke[p->x.on].first];
        float ya = percent(&q[0].y, &f->v[V_FIXED]), yb = percent(&q[1].y, &f->v[V_FIXED]);
        float xa = percent(&q[0].x, &f->v[V_FIXED]), xb = percent(&q[1].x, &f->v[V_FIXED]);
        x = fabsf(yb - ya) > 1e-3f ? xa + (xb - xa) * (y - ya) / (yb - ya) : xa;
        x = p->x.k + p->x.sign * x;
    } else {
        x = percent(&p->x, &f->v[V_FIXED]);
    }
    return (P2){ f->v[V_LEFT] + (f->v[V_RIGHT] - f->v[V_LEFT]) * x * 0.01f,
                 f->v[V_TOP] + (f->v[V_BOTTOM] - f->v[V_TOP]) * y * 0.01f };
}

/* The cut at a free end: level when the stroke goes more up and down than across. */
static void free_end(P2 end, P2 out, float more, P2 *cut, float *at)
{
    *cut = fabsf(out.y) >= fabsf(out.x) ? (P2){ 0, out.y < 0 ? -1 : 1 } : (P2){ out.x < 0 ? -1 : 1, 0 };
    *at = dot(end, *cut) + more;
}

/* A row of points as pieces. */
static void lay_strip(Outline *o, const P2 *p, int n, float half, int butt0, int butt1)
{
    P2 q[MAX_POINTS * CURVE_STEPS];
    int m = 0;

    for (int i = 0; i < n; i++) {
        P2 e = m ? sub(p[i], q[m - 1]) : (P2){ 1, 1 };
        if (dot(e, e) > 1e-6f)
            q[m++] = p[i];
    }
    if (m == 1) {                       /* a dot */
        q[1] = q[0];
        q[0].y -= half * 0.5f;
        q[1].y += half * 0.5f;
        butt0 = butt1 = 2;
        m = 2;
    }
    for (int i = 0; i + 1 < m && o->nseg < MAX_SEGS; i++) {
        Seg *s = &o->seg[o->nseg++];
        P2 t = unit(sub(q[i + 1], q[i]));
        s->a = q[i];
        s->n = (P2){ -t.y, t.x };
        s->half = half;
        s->free0 = i == 0;
        s->free1 = i + 2 == m;
        if (s->free0) {
            free_end(q[i], (P2){ -t.x, -t.y }, butt0 == 2 ? half * 0.5f : butt0 ? 0 : half, &s->cut0, &s->d0);
        } else {
            P2 u = unit(sub(q[i], q[i - 1]));
            s->cut0 = unit((P2){ -t.x - u.x, -t.y - u.y });
            s->d0 = dot(q[i], s->cut0);
        }
        if (s->free1) {
            free_end(q[i + 1], t, butt1 == 2 ? half * 0.5f : butt1 ? 0 : half, &s->cut1, &s->d1);
        } else {
            P2 u = unit(sub(q[i + 2], q[i + 1]));
            s->cut1 = unit((P2){ t.x + u.x, t.y + u.y });
            s->d1 = dot(q[i + 1], s->cut1);
        }
        float reach = half * 6 + 0.3f;
        s->x0 = fminf(q[i].x, q[i + 1].x) - reach;
        s->x1 = fmaxf(q[i].x, q[i + 1].x) + reach;
        s->y0 = fminf(q[i].y, q[i + 1].y) - reach;
        s->y1 = fmaxf(q[i].y, q[i + 1].y) + reach;
    }
}

static float leg(const Point *p, const P2 *at, int i, int j, int n, float radius)
{
    P2 e = sub(at[j], at[i]);
    float l = sqrtf(dot(e, e));
    int shared = j > 0 && j < n - 1 && p[j].round;
    return fminf(radius, shared ? l * 0.5f : l);
}

static void lay_out(const Drawing *d, const FontFace *face, const Fit *f, Outline *o)
{
    float half = f->v[V_WIDTH] * 0.5f;

    o->nseg = o->npoly = 0;
    o->clip_x = d->clip_x;
    o->clip_y = d->clip_y;
    o->x0 = f->v[V_LEFT] - half;
    o->x1 = f->v[V_RIGHT] + half;
    o->y0 = f->v[V_TOP] - half;
    o->y1 = f->v[V_BOTTOM] + half;
    for (int k = 0; k < d->nstroke; k++) {
        const Stroke *s = &d->stroke[k];
        const Point *p = &d->point[s->first];
        P2 at[MAX_POINTS], q[MAX_POINTS * CURVE_STEPS];
        int m = 0;
        for (int i = 0; i < s->n; i++)
            at[i] = place(d, f, s->first + i);
        if (s->filled) {
            memcpy(o->poly, at, sizeof *at * (size_t)s->n);
            o->npoly = s->n;
            continue;
        }
        for (int i = 0; i < s->n; i++) {
            if (!p[i].round || i == 0 || i == s->n - 1) {
                q[m++] = at[i];
                continue;
            }
            float r0 = leg(p, at, i, i - 1, s->n, f->v[V_ROUND]), r1 = leg(p, at, i, i + 1, s->n, f->v[V_ROUND]);
            P2 u = unit(sub(at[i - 1], at[i])), w = unit(sub(at[i + 1], at[i]));
            float c = 1 - face->curve;
            for (int j = 0; j <= CURVE_STEPS - 1; j++) {
                float t = (float)j / (CURVE_STEPS - 1), z = 1 - t;
                float a = r0 * (z * z * z + 3 * z * z * t * c), b = r1 * (t * t * t + 3 * t * t * z * c);
                q[m++] = (P2){ at[i].x + u.x * a + w.x * b, at[i].y + u.y * a + w.y * b };
            }
        }
        lay_strip(o, q, m, half, p[0].butt, p[s->n - 1].butt);
    }
}

/* How far a point is outside the drawing: below 0 it is inside. */
static float outside(const Outline *o, P2 p)
{
    float best = 1e9f;

    for (int i = 0; i < o->nseg; i++) {
        const Seg *s = &o->seg[i];
        if (p.x < s->x0 || p.x > s->x1 || p.y < s->y0 || p.y > s->y1)
            continue;
        float v = fabsf(dot(sub(p, s->a), s->n)) - s->half;
        float e0 = dot(p, s->cut0) - s->d0, e1 = dot(p, s->cut1) - s->d1;
        if (s->free0)
            v = fmaxf(v, e0);
        else if (e0 > 1e-3f)
            continue;
        if (s->free1)
            v = fmaxf(v, e1);
        else if (e1 > 1e-3f)
            continue;
        best = fminf(best, v);
    }
    if (o->npoly) {
        float near = 1e9f;
        int in = 0;
        for (int i = 0, j = o->npoly - 1; i < o->npoly; j = i++) {
            P2 a = o->poly[j], b = o->poly[i], e = sub(b, a), w = sub(p, a);
            float t = fminf(1, fmaxf(0, dot(w, e) / fmaxf(1e-9f, dot(e, e))));
            P2 r = { w.x - e.x * t, w.y - e.y * t };
            near = fminf(near, sqrtf(dot(r, r)));
            if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x)
                in = !in;
        }
        best = fminf(best, in ? -near : near);
    }
    if (o->clip_x)
        best = fmaxf(best, fmaxf(o->x0 - p.x, p.x - o->x1));
    if (o->clip_y)
        best = fmaxf(best, fmaxf(o->y0 - p.y, p.y - o->y1));
    return best;
}

/* The part of a square of a size that the drawing covers, from n x n points, each with a soft edge. */
static float covered(const Outline *o, float x, float y, float size, int n)
{
    float sum = 0, step = size / (float)n;

    for (int j = 0; j < n; j++)
        for (int i = 0; i < n; i++) {
            P2 p = { x + ((float)i + 0.5f) * step, y + ((float)j + 0.5f) * step };
            sum += fminf(1, fmaxf(0, 0.5f - outside(o, p) / step));
        }
    return sum / (float)(n * n);
}

/* ---- the fitting ---- */

/* A letter's pixels, and which of them count. */
typedef struct Goal {
    const float *cover;
    int w, h;                           /* of the picture */
    int x0, y0, x1, y1;                 /* the letter's rows and columns */
    int from, to;                       /* the rows that count */
} Goal;

static float pixel(const Goal *g, int x, int y)
{
    return x < g->x0 || y < g->from || x >= g->x1 || y >= g->to || x < 0 || y < 0 || x >= g->w || y >= g->h
               ? 0 : g->cover[y * g->w + x];
}

/* The box of what is there; 0: nothing. */
static int find_box(const Goal *g, float least, int box[4])
{
    box[0] = box[1] = 1 << 20;
    box[2] = box[3] = -1;
    for (int y = g->from; y < g->to; y++)
        for (int x = g->x0; x < g->x1; x++)
            if (pixel(g, x, y) >= least) {
                box[0] = x < box[0] ? x : box[0];
                box[1] = y < box[1] ? y : box[1];
                box[2] = x + 1 > box[2] ? x + 1 : box[2];
                box[3] = y + 1 > box[3] ? y + 1 : box[3];
            }
    return box[2] > 0;
}

/* Whether a side of the box (left, top, right, bottom) ends with a full pixel. */
static int sharp_side(const Goal *g, const int box[4], int side)
{
    int along = side & 1, at = side < 2 ? box[side] : box[side] - 1;

    for (int i = box[along ? 0 : 1]; i < box[along ? 2 : 3]; i++)
        if ((along ? pixel(g, i, at) : pixel(g, at, i)) > 0.9f)
            return 1;
    return 0;
}

enum { MAX_CELL = 48 * 48, MAX_ROWS = MAX_CELL + V_FIXED + MAX_VARS };

typedef struct Problem {
    const Drawing *d;
    const FontFace *face;
    const Goal *g;
    Fit start;
    float hold[V_FIXED + MAX_VARS];     /* how much a unit's move away from the start costs */
    int nv;
    int bx0, by0, bw, bh;               /* the pixels compared */
} Problem;

static int differences(const Problem *p, const Fit *f, float *r)
{
    Outline o;
    int n = 0;

    lay_out(p->d, p->face, f, &o);
    for (int y = 0; y < p->bh; y++)
        for (int x = 0; x < p->bw; x++) {
            int px = p->bx0 + x, py = p->by0 + y;
            /* what the drawing does in the rows that do not count is not held against it */
            r[n++] = py < p->g->from || py >= p->g->to ? 0
                     : covered(&o, (float)px, (float)py, 1, 5) - pixel(p->g, px, py);
        }
    for (int i = 0; i < p->nv; i++)
        r[n++] = (f->v[i] - p->start.v[i]) * p->hold[i];
    return n;
}

static float square_sum(const float *r, int n)
{
    float s = 0;
    for (int i = 0; i < n; i++)
        s += r[i] * r[i];
    return s;
}

/* Solves a x = b for a symmetric positive matrix. */
static int solve(float *a, float *b, int n)
{
    for (int i = 0; i < n; i++) {
        float d = a[i * n + i];
        if (!(d > 1e-12f))
            return 0;
        for (int j = i + 1; j < n; j++) {
            float k = a[j * n + i] / d;
            for (int c = i; c < n; c++)
                a[j * n + c] -= k * a[i * n + c];
            b[j] -= k * b[i];
        }
    }
    for (int i = n - 1; i >= 0; i--) {
        for (int c = i + 1; c < n; c++)
            b[i] -= a[i * n + c] * b[c];
        b[i] /= a[i * n + i];
    }
    return 1;
}

static void keep_sound(Fit *f, int nv)
{
    if (f->v[V_ROUND] < 0.05f)
        f->v[V_ROUND] = 0.05f;
    if (f->v[V_WIDTH] < 0.3f)
        f->v[V_WIDTH] = 0.3f;
    for (int i = V_FIXED; i < nv; i++)
        f->v[i] = fminf(110, fmaxf(-10, f->v[i]));
}

/* Levenberg and Marquardt's least squares. Returns the root mean square difference of the pixels. */
static float fit(Problem *p, Fit *f)
{
    float (*room)[MAX_ROWS] = malloc(sizeof *room * (V_FIXED + MAX_VARS + 2));
    float *r = room[0], *q = room[1], (*jac)[MAX_ROWS] = room + 2;
    float damp = 0.01f;
    int n = differences(p, f, r), nv = p->nv, pixels = p->bw * p->bh;
    float cost = square_sum(r, n);

    for (int turn = 0; turn < 40; turn++) {
        float a[(V_FIXED + MAX_VARS) * (V_FIXED + MAX_VARS)], b[V_FIXED + MAX_VARS];
        int better = 0;
        for (int i = 0; i < nv; i++) {
            float h = i < V_FIXED ? 0.03f : 1.0f;
            Fit t = *f;
            t.v[i] += h;
            differences(p, &t, jac[i]);
            t.v[i] -= 2 * h;
            differences(p, &t, q);
            for (int k = 0; k < n; k++)
                jac[i][k] = (jac[i][k] - q[k]) / (2 * h);
        }
        for (int tries = 0; tries < 6 && !better; tries++) {
            for (int i = 0; i < nv; i++) {
                b[i] = 0;
                for (int k = 0; k < n; k++)
                    b[i] -= jac[i][k] * r[k];
                for (int j = 0; j < nv; j++) {
                    float s = 0;
                    for (int k = 0; k < n; k++)
                        s += jac[i][k] * jac[j][k];
                    a[i * nv + j] = s;
                }
                a[i * nv + i] = a[i * nv + i] * (1 + damp) + 1e-9f;
            }
            if (solve(a, b, nv)) {
                Fit t = *f;
                for (int i = 0; i < nv; i++)
                    t.v[i] += b[i];
                keep_sound(&t, nv);
                differences(p, &t, q);
                float c = square_sum(q, n);
                if (c < cost) {
                    better = c < cost * 0.9995f ? 1 : 2;
                    cost = c;
                    *f = t;
                    memcpy(r, q, sizeof *r * (size_t)n);
                }
            }
            damp = better ? damp * 0.3f : damp * 5;
        }
        if (better != 1)
            break;
    }
    cost = sqrtf(square_sum(r, pixels) / (float)pixels);
    free(room);
    return cost;
}

/* ---- drawing ---- */

/* What a letter covers of the new picture: its own drawing and its mark's, each a rectangle of it. */
typedef struct Drawn {
    struct { int l, t, r, b; uint8_t *px; } part[2];
    int n;
} Drawn;

static void draw_outline(const Outline *o, const Goal *g, Drawn *out)
{
    int w = g->w * FONT_SCALE, h = g->h * FONT_SCALE;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;

    for (int i = 0; i < o->nseg; i++) {
        x0 = fminf(x0, o->seg[i].x0);
        y0 = fminf(y0, o->seg[i].y0);
        x1 = fmaxf(x1, o->seg[i].x1);
        y1 = fmaxf(y1, o->seg[i].y1);
    }
    for (int i = 0; i < o->npoly; i++) {
        x0 = fminf(x0, o->poly[i].x);
        y0 = fminf(y0, o->poly[i].y);
        x1 = fmaxf(x1, o->poly[i].x);
        y1 = fmaxf(y1, o->poly[i].y);
    }
    /* a letter stays within its rectangle, as on the disc: what is outside belongs to another one */
    int l = (int)fmaxf((float)g->x0, x0 - 1) * FONT_SCALE, r = (int)fminf((float)g->x1, x1 + 1) * FONT_SCALE;
    int t = (int)fmaxf((float)g->from, y0 - 1) * FONT_SCALE, b = (int)fminf((float)g->to, y1 + 1) * FONT_SCALE;
    l = l < 0 ? 0 : l;
    t = t < 0 ? 0 : t;
    r = r < w ? r : w;
    b = b < h ? b : h;
    if (l >= r || t >= b)
        return;
    uint8_t *q = malloc((size_t)(r - l) * (size_t)(b - t));
    out->part[out->n].l = l;
    out->part[out->n].t = t;
    out->part[out->n].r = r;
    out->part[out->n].b = b;
    out->part[out->n++].px = q;
    for (int y = t; y < b; y++)
        for (int x = l; x < r; x++) {
            float c = covered(o, (float)x / FONT_SCALE, (float)y / FONT_SCALE, 1.0f / FONT_SCALE, 3);
            *q++ = (uint8_t)(c * 255 + 0.5f);
        }
}

/* Adds a letter to the new picture, W wide. */
static void put_letter(uint8_t *out, int W, Drawn *d)
{
    for (int i = 0; i < d->n; i++) {
        const uint8_t *p = d->part[i].px;
        for (int y = d->part[i].t; y < d->part[i].b; y++)
            for (int x = d->part[i].l; x < d->part[i].r; x++, p++)
                if (*p > out[y * W + x])
                    out[y * W + x] = *p;
        free(d->part[i].px);
    }
    d->n = 0;
}

/* How a letter came out, or is to: the width of its strokes and its upper and lower edge. NAN: free. */
typedef struct Line { float width, top, bottom; } Line;

/* Fits a drawing to the rows of g that count and draws it, unless out is NULL. Its box is first that of the coverages from least on.
   like: the edges that the letters of its line have, which it keeps to (NAN: free), or NULL. */
static float place_drawing(const FontFace *face, const char *text, const Goal *g, float least, Drawn *out,
                           Line *found, const Line *like)
{
    Drawing d;
    Problem p;
    Fit f;
    int box[4];
    float rms;

    if (!find_box(g, least, box) && !find_box(g, 0.1f, box))
        return 0;
    read_drawing(&d, text);
    memset(&p, 0, sizeof p);
    p.d = &d;
    p.face = face;
    p.g = g;
    p.nv = V_FIXED + d.nvar;
    float width = face->weight * d.width, half = width * 0.5f;
    f.v[V_LEFT] = fminf((float)box[0] + half, (float)(box[0] + box[2]) * 0.5f);
    f.v[V_RIGHT] = fmaxf((float)box[2] - half, (float)(box[0] + box[2]) * 0.5f);
    f.v[V_TOP] = fminf((float)box[1] + half, (float)(box[1] + box[3]) * 0.5f);
    f.v[V_BOTTOM] = fmaxf((float)box[3] - half, (float)(box[1] + box[3]) * 0.5f);
    f.v[V_ROUND] = face->round;
    f.v[V_WIDTH] = width;
    for (int i = 0; i < d.nvar; i++)
        f.v[V_FIXED + i] = d.var[i];
    if (like && !isnan(like->top))
        f.v[V_TOP] = like->top + half;
    if (like && !isnan(like->bottom))
        f.v[V_BOTTOM] = like->bottom - half;
    p.start = f;
    /* a side that the disc's letter has sharp stays where it is */
    for (int i = 0; i < 4; i++)
        p.hold[i] = sharp_side(g, box, i) ? 8.0f : 0.25f;
    if (like && !isnan(like->top))
        p.hold[V_TOP] = 20.0f;
    if (like && !isnan(like->bottom))
        p.hold[V_BOTTOM] = 20.0f;
    p.hold[V_ROUND] = 0.4f / face->weight;
    p.hold[V_WIDTH] = (face->loose ? 0.1f : like && !isnan(like->width) ? 20.0f : d.width < 1 ? 0.8f : 3.0f) / face->weight;
    for (int i = V_FIXED; i < p.nv; i++)
        p.hold[i] = 0.01f;
    p.bx0 = box[0] - 2;
    p.by0 = box[1] - 2;
    p.bw = box[2] - box[0] + 4;
    p.bh = box[3] - box[1] + 4;
    if (p.bw * p.bh > MAX_CELL)
        return 1;
    rms = fit(&p, &f);
    if (found)
        *found = (Line){ f.v[V_WIDTH] / d.width, f.v[V_TOP] - f.v[V_WIDTH] * 0.5f,
                         f.v[V_BOTTOM] + f.v[V_WIDTH] * 0.5f };
    if (out) {
        Outline o;
        lay_out(&d, face, &f, &o);
        draw_outline(&o, g, out);
    }
    return rms;
}

static void enlarge(const Goal *g, uint8_t *out)
{
    for (int y = g->y0 * FONT_SCALE; y < g->y1 * FONT_SCALE; y++)
        for (int x = g->x0 * FONT_SCALE; x < g->x1 * FONT_SCALE; x++) {
            float fx = ((float)x + 0.5f) / FONT_SCALE - 0.5f, fy = ((float)y + 0.5f) / FONT_SCALE - 0.5f;
            int ix = (int)floorf(fx), iy = (int)floorf(fy);
            fx -= (float)ix;
            fy -= (float)iy;
            float c = (pixel(g, ix, iy) * (1 - fx) + pixel(g, ix + 1, iy) * fx) * (1 - fy)
                      + (pixel(g, ix, iy + 1) * (1 - fx) + pixel(g, ix + 1, iy + 1) * fx) * fy;
            out[y * g->w * FONT_SCALE + x] = (uint8_t)(c * 255 + 0.5f);
        }
}

static const char *drawing_of(int code, int wide)
{
    for (size_t i = 0; i < sizeof kFontShapes / sizeof *kFontShapes; i++)
        if (kFontShapes[i].code == code)
            return wide && kFontShapes[i].wide ? kFontShapes[i].wide : kFontShapes[i].drawing;
    return NULL;
}

static const FontAccent *accent_of(int code)
{
    for (size_t i = 0; i < sizeof kFontAccents / sizeof *kFontAccents; i++)
        if (kFontAccents[i].code == code)
            return &kFontAccents[i];
    return NULL;
}

/* How high the letter is without its mark. */
static int plain_height(const float *cover, int w, int h, const FontCell *cell, int n, int code)
{
    if (code == 0x131)
        code = 'x';
    for (int i = 0; i < n; i++)
        if (cell[i].code == code) {
            Goal g = { cover, w, h, cell[i].x0, cell[i].y0, cell[i].x1, cell[i].y1, cell[i].y0, cell[i].y1 };
            int box[4];
            if (find_box(&g, 0.4f, box))
                return box[3] - box[1];
        }
    return 0;
}

/* Draws the letter whose pixels g has. high: how high it is without its mark, where it has one. Returns the root
   mean square difference from the disc's pixels, or -1: it has no drawing. */
static float draw_letter(const FontFace *face, int code, Goal g, int high, Drawn *out, Line *found,
                         const Line *like)
{
    const FontAccent *accent = accent_of(code);
    const char *text = drawing_of(accent ? accent->base : code, face->wide);
    int all[4], box[4];

    if (!text)
        return -1;
    if (!find_box(&g, 0.15f, all) && !find_box(&g, 0.02f, all))
        return 0;
    if (accent && high > 0 && find_box(&g, 0.4f, box)
        && high < (accent->mark == MARK_CEDILLA ? all[3] - box[1] : box[3] - all[1])) {
        int below = accent->mark == MARK_CEDILLA, split = below ? box[1] + high : box[3] - high;
        Goal mark = g;
        *(below ? &g.to : &g.from) = split;
        *(below ? &mark.from : &mark.to) = split;
        if (out)
            place_drawing(face, kFontMarks[accent->mark], &mark, 0.2f, out, NULL, NULL);
    }
    return place_drawing(face, text, &g, 0.4f, out, found, like);
}

static int by_size(const void *a, const void *b)
{
    float d = *(const float *)a - *(const float *)b;
    return d < 0 ? -1 : d > 0;
}

/* ---- the lines that letters stand on ---- */

/* As in any font: capitals and figures reach from the baseline to one height, small letters to another, their
   stems to a third, and what goes below the baseline ends on one line too. EDGE_NONE: on none of them. */
enum { EDGE_NONE, EDGE_CAPITAL, EDGE_SMALL, EDGE_STEM, EDGE_BASE, EDGE_BELOW, EDGES };

static void edges_of(int code, int edge[2])
{
    const FontAccent *a = accent_of(code);
    if (a)
        code = a->base;
    edge[0] = edge[1] = EDGE_NONE;
    if ((code >= 'A' && code <= 'Z') || (code >= '0' && code <= '9') || (code < 127 && strchr("?!", code))
        || code == 0xc6 || code == 0x152 || code == 0xd0 || code == 0xde || code == 0xa3 || code == 0xa5) {
        edge[0] = EDGE_CAPITAL;
        edge[1] = code == 'Q' ? EDGE_NONE : EDGE_BASE;
    } else if ((code < 127 && strchr("acemnorsuvwxz", code)) || code == 0xe6 || code == 0x153 || code == 0x131) {
        edge[0] = EDGE_SMALL;
        edge[1] = EDGE_BASE;
    } else if (code < 127 && strchr("gpqy", code)) {
        edge[0] = EDGE_SMALL;
        edge[1] = EDGE_BELOW;
    } else if ((code < 127 && strchr("bdfhkl", code)) || code == 0xdf) {
        edge[0] = EDGE_STEM;
        edge[1] = EDGE_BASE;
    } else if (code < 127 && strchr("it.:", code)) {
        edge[1] = EDGE_BASE;
    } else if (code == 'j') {
        edge[1] = EDGE_BELOW;
    }
}

/* Where each line lies: the middle one of the letters' own. NAN where only one letter would tell. line: tops and
   bottoms from the same row for all letters. */
static void find_lines(const int *code, const Line *line, int n, float at[EDGES])
{
    float *v = malloc(sizeof *v * (size_t)(2 * n + 1));

    for (int k = 0; k < EDGES; k++) {
        int count = 0, edge[2];
        for (int i = 0; i < n; i++) {
            edges_of(code[i], edge);
            if (edge[0] == k && !isnan(line[i].top))
                v[count++] = line[i].top;
            if (edge[1] == k && !isnan(line[i].bottom))
                v[count++] = line[i].bottom;
        }
        qsort(v, (size_t)count, sizeof *v, by_size);
        at[k] = k == EDGE_NONE || count < 2 ? NAN : v[count / 2];
    }
    free(v);
}

/* The lines for one letter: those its own edges are near to. The disc's pixels leave some a whole pixel off. */
static const float kNear = 1.3f;

static Line lines_for(int code, const Line *own, const float at[EDGES], float width)
{
    int edge[2];
    Line like = { width, NAN, NAN };

    edges_of(code, edge);
    if (fabsf(at[edge[0]] - own->top) < kNear)
        like.top = at[edge[0]];
    if (fabsf(at[edge[1]] - own->bottom) < kNear)
        like.bottom = at[edge[1]];
#ifdef FONT_LINES
    FONT_LINES(code, own, at[edge[0]], at[edge[1]]);
#endif
    return like;
}

/* The row below begins within some cells: pixels in a cell's last row alone, under empty ones, are not its own. */
static void leave_strays(Goal *g)
{
    int filled[3] = { 0 };
    Goal above = *g;
    int box[4];

    for (int k = 0; k < 3; k++)
        for (int x = g->x0; x < g->x1; x++)
            filled[k] |= pixel(g, x, g->y1 - 1 - k) > 0.02f;
    above.to = g->y1 - 1;
    if (filled[0] && !filled[1] && !filled[2] && find_box(&above, 0.4f, box))
        g->to = above.to;
}

/* The letters of a picture, each fitted by itself: a piece of the work for any processor. */
typedef struct Letter {
    int code, high, drawn;              /* drawn: 0: there is nothing, or no drawing of it */
    Goal goal;
    float y;                            /* what its lines count from */
    float *own;                         /* its pixels, where the picture's are not only its own */
    Line line, like;
    Drawn out;
    float rms;
} Letter;
typedef struct Letters { const FontFace *face; Letter *letter; int turn; } Letters;

/* Turn 0 only measures: what it would draw is drawn over in turn 1. */
static void fit_letter(void *ctx, int i)
{
    const Letters *all = ctx;
    Letter *k = &all->letter[i];

    if (k->drawn)
        k->rms = draw_letter(all->face, k->code, k->goal, k->high, all->turn ? &k->out : NULL, &k->line,
                             all->turn ? &k->like : NULL);
}

static int draw_font(const FontFace *face, const float *cover, int w, int h, const FontCell *cell, int n,
                     uint8_t *out, float *worst)
{
    int missing = 0;

    *worst = 0;
    /* what no letter names stays, enlarged */
    float *rest = malloc(sizeof *rest * (size_t)(w * h));
    memcpy(rest, cover, sizeof *rest * (size_t)(w * h));
    for (int i = 0; i < n; i++) {
        const FontAccent *accent = accent_of(cell[i].code);
        if (drawing_of(accent ? accent->base : cell[i].code, face->wide))
            for (int y = cell[i].y0; y < cell[i].y1; y++)
                memset(&rest[y * w + cell[i].x0], 0, sizeof *rest * (size_t)(cell[i].x1 - cell[i].x0));
    }
    enlarge(&(Goal){ rest, w, h, 0, 0, w, h, 0, h }, out);
    free(rest);
    int *code = malloc(sizeof *code * (size_t)(n + 1));
    Line *line = malloc(sizeof *line * (size_t)(n + 1));
    Letter *letter = calloc((size_t)n + 1, sizeof *letter);
    float at[EDGES];
    for (int i = 0; i < n; i++) {
        const FontAccent *accent = accent_of(cell[i].code);
        Letter *k = &letter[i];
        int box[4];
        k->code = code[i] = cell[i].code;
        k->goal = (Goal){ cover, w, h, cell[i].x0, cell[i].y0, cell[i].x1, cell[i].y1, cell[i].y0, cell[i].y1 };
        k->line = (Line){ NAN, NAN, NAN };
        k->y = (float)cell[i].y0;
        if (!find_box(&k->goal, 0.02f, box))
            continue;
        if (!drawing_of(accent ? accent->base : cell[i].code, face->wide)) {
            missing++;
            continue;
        }
        leave_strays(&k->goal);
        k->high = accent ? plain_height(cover, w, h, cell, n, accent->base) : 0;
        k->drawn = 1;
    }
    /* twice: first each letter by itself, which tells where the font's lines are, then all of them on the lines */
    for (int turn = 0; turn < 2; turn++) {
        for (int i = 0; i < n && turn; i++) {
            letter[i].like = lines_for(code[i], &line[i], at, NAN);
            letter[i].like.top += letter[i].y;
            letter[i].like.bottom += letter[i].y;
        }
        for (int i = 0; i < n; i++) {   /* what is not found counts as it was */
            letter[i].line.top = line[i].top + letter[i].y;
            letter[i].line.bottom = line[i].bottom + letter[i].y;
            if (!turn)
                letter[i].line = (Line){ NAN, NAN, NAN };
        }
        media_share_out(fit_letter, &(Letters){ face, letter, turn }, n);
        for (int i = 0; i < n; i++) {
            const Goal *g = &letter[i].goal;
            line[i] = letter[i].line;
            line[i].top -= letter[i].y;
            line[i].bottom -= letter[i].y;
            if (!turn || !letter[i].drawn)
                continue;
            for (int row = g->y0 * FONT_SCALE; row < g->y1 * FONT_SCALE; row++)
                memset(&out[row * w * FONT_SCALE + g->x0 * FONT_SCALE], 0, (size_t)(g->x1 - g->x0) * FONT_SCALE);
            put_letter(out, w * FONT_SCALE, &letter[i].out);
            *worst = fmaxf(*worst, letter[i].rms);
        }
        find_lines(code, line, n, at);
    }
#ifdef FONT_LINES
    for (int i = 0; i < n; i++)
        lines_for(code[i], &line[i], at, NAN);
#endif
    free(code);
    free(line);
    free(letter);
    return missing;
}

/* ---- a text in a picture ---- */

enum { MAX_TEXT = 64, MAX_PARTS = 256 };

typedef struct Part { int x0, y0, x1, y1, label; } Part;

/* Gives every pixel of at least a coverage the number of the patch it belongs to, from 1; the patches' boxes go
   into part. Patches over one another, a letter and its dot or mark, are one, and so
   is a patch within another's box. */
static int find_parts(const float *cover, int w, const int rect[4], float least, int *label, Part *part)
{
    int rw = rect[2] - rect[0], rh = rect[3] - rect[1], n = 0;
    int *stack = malloc(sizeof *stack * (size_t)(rw * rh));

    memset(label, 0, sizeof *label * (size_t)(rw * rh));
    for (int x = 0; x < rw; x++)
        for (int y = 0; y < rh; y++) {
            if (label[y * rw + x] || cover[(y + rect[1]) * w + x + rect[0]] < least)
                continue;
            if (n == MAX_PARTS) {
                free(stack);
                return 0;
            }
            Part *p = &part[n++];
            int top = 0;
            *p = (Part){ x, y, x + 1, y + 1, n };
            stack[top++] = y * rw + x;
            label[y * rw + x] = n;
            while (top) {
                int at = stack[--top], ax = at % rw, ay = at / rw;
                p->x0 = ax < p->x0 ? ax : p->x0;
                p->x1 = ax + 1 > p->x1 ? ax + 1 : p->x1;
                p->y0 = ay < p->y0 ? ay : p->y0;
                p->y1 = ay + 1 > p->y1 ? ay + 1 : p->y1;
                for (int k = 0; k < 9; k++) {
                    int bx = ax + k % 3 - 1, by = ay + k / 3 - 1;
                    if (bx < 0 || by < 0 || bx >= rw || by >= rh || label[by * rw + bx]
                        || cover[(by + rect[1]) * w + bx + rect[0]] < least)
                        continue;
                    label[by * rw + bx] = n;
                    stack[top++] = by * rw + bx;
                }
            }
        }
    free(stack);
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            Part *a = &part[i], *b = &part[j];
            int over = (a->x1 < b->x1 ? a->x1 : b->x1) - (a->x0 > b->x0 ? a->x0 : b->x0);
            int less = a->x1 - a->x0 < b->x1 - b->x0 ? a->x1 - a->x0 : b->x1 - b->x0;
            int inside = b->x0 >= a->x0 && b->x1 <= a->x1 && b->y0 >= a->y0 && b->y1 <= a->y1;
            if (i == j || over * 5 < less * 3 || (!inside && a->y1 > b->y0 && b->y1 > a->y0))
                continue;
            for (int k = 0; k < rw * rh; k++)
                if (label[k] == b->label)
                    label[k] = a->label;
            a->x0 = a->x0 < b->x0 ? a->x0 : b->x0;
            a->x1 = a->x1 > b->x1 ? a->x1 : b->x1;
            a->y0 = a->y0 < b->y0 ? a->y0 : b->y0;
            a->y1 = a->y1 > b->y1 ? a->y1 : b->y1;
            *b = part[--n];
            i = 0;
            j = -1;
        }
    for (int i = 1; i < n; i++)         /* from left to right */
        for (int j = i; j > 0 && part[j].x0 + part[j].x1 < part[j - 1].x0 + part[j - 1].x1; j--) {
            Part t = part[j];
            part[j] = part[j - 1];
            part[j - 1] = t;
        }
    return n;
}

/* About how wide a letter is, for a capital's 100: of the wide font, or of a plain one. */
static float usual_width(int code, int wide)
{
    const FontAccent *a = accent_of(code);
    static const char narrow[] = "Iil.,!'|:", half[] = "jfrt()1-/", big[] = "MW";
    if (a)
        code = a->base;
    if (!wide && code < 127 && !strchr(narrow, code))
        return strchr("EFLSBPT", code) ? 62 : strchr("RK0123456789", code) ? 70 : strchr("COGQ", code) ? 108
               : code == 'M' ? 118 : 92;
    if (code < 127 && strchr(narrow, code))
        return 18;
    if (code < 127 && strchr(half, code))
        return 58;
    if (code < 127 && strchr(big, code))
        return 128;
    return code == 'm' || code == 'w' ? 120 : code >= 'a' && code <= 'z' ? 84 : 100;
}

static int highest(const Part *part, int n)
{
    int high = 0;
    for (int i = 0; i < n; i++)
        high = part[i].y1 - part[i].y0 > high ? part[i].y1 - part[i].y0 : high;
    return high;
}

/* How many letters each patch holds, so that the patches' widths fit their letters' best, with none across a space
   (space: of every letter, whether one comes before it). Returns how badly
   they fit then. */
static float share_parts(const int *code, const uint8_t *space, int wide, int n, const Part *part, int nparts,
                         int take[MAX_TEXT])
{
    static float best[MAX_TEXT + 1][MAX_TEXT + 1];
    static int from[MAX_TEXT + 1][MAX_TEXT + 1];
    int high = highest(part, nparts);
    float have = 0, usual = 0;

    for (int i = 0; i < nparts; i++)
        have += (float)(part[i].x1 - part[i].x0);
    for (int i = 0; i < n; i++)
        usual += usual_width(code[i], wide);
    float unit_width = have / usual;
    for (int p = 0; p <= nparts; p++)
        for (int k = 0; k <= n; k++)
            best[p][k] = p || k ? 1e9f : 0;
    for (int p = 1; p <= nparts; p++)
        for (int k = p; k <= n; k++) {
            float width = 0;
            for (int m = 1; m <= k - p + 1; m++) {
                width += usual_width(code[k - m], wide) * unit_width + (m > 1 ? 0.5f : 0);
                float d = (width - (float)(part[p - 1].x1 - part[p - 1].x0)) / (float)high;
                float c = best[p - 1][k - m] + d * d + (m > 1 ? 0.02f : 0);
                if (p > 1) {
                    int gap = part[p - 1].x0 - part[p - 2].x1;
                    if (space[k - m] ? gap * 5 < high : gap * 2 > high)
                        c += 0.5f;
                }
                if (c < best[p][k]) {
                    best[p][k] = c;
                    from[p][k] = m;
                }
                if (space[k - m])
                    break;
            }
        }
    for (int p = nparts, k = n; p > 0; k -= from[p][k], p--)
        take[p - 1] = from[p][k];
    return best[nparts][n];
}

/* Cuts the patches that hold several letters. */
static int cut_parts(const float *cover, int w, const int rect[4], const int *code, const int take[MAX_TEXT],
                     int wide, int *label, Part *part, int nparts)
{
    int rw = rect[2] - rect[0], rh = rect[3] - rect[1], next = MAX_PARTS + 1, count = 0;
    int high = highest(part, nparts);
    Part old[MAX_TEXT];

    memcpy(old, part, sizeof *old * (size_t)nparts);
    for (int p = 0, k = 0; p < nparts; k += take[p], p++) {
        float total = 0, sum = 0;
        int left = old[p].x0;
        for (int m = 0; m < take[p]; m++)
            total += usual_width(code[k + m], wide);
        for (int m = 0; m < take[p]; m++) {
            int right = old[p].x1;
            sum += usual_width(code[k + m], wide);
            if (m + 1 < take[p]) {      /* the emptiest column near where the letter should end */
                float at = (float)old[p].x0 + (float)(old[p].x1 - old[p].x0) * sum / total, least = 1e9f;
                for (int x = (int)at - high / 4 - 1; x <= (int)at + high / 4 + 1; x++) {
                    float ink = fabsf((float)x + 0.5f - at) * 0.08f;
                    if (x <= left || x >= old[p].x1 - 1)
                        continue;
                    for (int y = old[p].y0; y < old[p].y1; y++)
                        if (label[y * rw + x] == old[p].label)
                            ink += cover[(y + rect[1]) * w + x + rect[0]];
                    if (ink < least) {
                        least = ink;
                        right = x;
                    }
                }
            }
            Part *q = &part[count++];
            *q = (Part){ rw, rh, 0, 0, take[p] > 1 ? next++ : old[p].label };
            for (int y = 0; y < rh; y++)
                for (int x = left; x < right; x++)
                    if (label[y * rw + x] == old[p].label) {
                        label[y * rw + x] = q->label;
                        q->x0 = x < q->x0 ? x : q->x0;
                        q->x1 = x + 1 > q->x1 ? x + 1 : q->x1;
                        q->y0 = y < q->y0 ? y : q->y0;
                        q->y1 = y + 1 > q->y1 ? y + 1 : q->y1;
                    }
            left = right;
        }
    }
    return count;
}

/* The pale pixels around the patches go to the patch beside them. */
static void grow_parts(const float *cover, int w, const int rect[4], int *label)
{
    int rw = rect[2] - rect[0], rh = rect[3] - rect[1];
    int *was = malloc(sizeof *was * (size_t)(rw * rh));

    for (int turn = 0; turn < 3; turn++) {
        memcpy(was, label, sizeof *was * (size_t)(rw * rh));
        for (int y = 0; y < rh; y++)
            for (int x = 0; x < rw; x++) {
                float most = 0;
                if (was[y * rw + x] || cover[(y + rect[1]) * w + x + rect[0]] <= 0)
                    continue;
                for (int k = 0; k < 9; k++) {
                    int bx = x + k % 3 - 1, by = y + k / 3 - 1;
                    if (bx < 0 || by < 0 || bx >= rw || by >= rh || !was[by * rw + bx])
                        continue;
                    float c = cover[(by + rect[1]) * w + bx + rect[0]] + (k & 1 ? 0.5f : 0);
                    if (c > most) {
                        most = c;
                        label[y * rw + x] = was[by * rw + bx];
                    }
                }
            }
    }
    free(was);
}

static int utf8(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s;
    int c = *p++;
    if (c >= 0xe0) {
        c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63);
        p += 2;
    } else if (c >= 0xc0) {
        c = (c & 31) << 6 | (*p++ & 63);
    }
    *s = (const char *)p;
    return c;
}

/* The height that most letters of a kind have: capitals and digits, or small letters without anything above or
   below. */
static int kind_height(const int *code, const Part *part, int n, int small)
{
    int seen[256] = { 0 }, best = 0;
    for (int i = 0; i < n; i++) {
        int c = code[i], h = part[i].y1 - part[i].y0;
        int fits = small ? c < 127 && strchr("acemnorsuvwxz", c) != NULL
                         : (c >= 'A' && c <= 'Z' && c != 'Q') || (c >= '0' && c <= '9');
        if (fits && h < 256)
            seen[h]++;
    }
    for (int h = 1; h < 256; h++)
        if (seen[h] > seen[best])
            best = h;
    return best;
}

static int draw_text(const FontFace *face, const float *cover, int w, int h, const int rect[4], const char *text,
                   uint8_t *out, float *worst)
{
    static const float kLeast[] = { 0.3f, 0.2f, 0.4f, 0.5f, 0.6f, 0.7f };
    int rw = rect[2] - rect[0], rh = rect[3] - rect[1], code[MAX_TEXT], take[MAX_TEXT];
    int n = 0, found = 0, chosen = -1, after_space = 0;
    uint8_t space[MAX_TEXT];
    float least = 1e9f;
    int *label = malloc(sizeof *label * (size_t)(rw * rh));
    float middle[MAX_TEXT], at[EDGES];
    Line line[MAX_TEXT];
    Letter *letter = calloc(MAX_TEXT, sizeof *letter);
    Part part[MAX_PARTS];
    FontFace f = *face;

    while (*text && n < MAX_TEXT) {
        int c = utf8(&text);
        if (c == ' ')
            after_space = n > 0;
        else {
            space[n] = (uint8_t)after_space;
            code[n++] = c;
            after_space = 0;
        }
    }
    for (int i = 0; i < (int)(sizeof kLeast / sizeof *kLeast); i++) {
        int k = find_parts(cover, w, rect, kLeast[i], label, part);
        float cost = k > 0 && k <= n ? share_parts(code, space, face->wide, n, part, k, take) : 1e9f;
        if (cost < least) {
            least = cost;
            chosen = i;
        }
    }
    if (chosen >= 0) {
        found = find_parts(cover, w, rect, kLeast[chosen], label, part);
        share_parts(code, space, face->wide, n, part, found, take);
        found = cut_parts(cover, w, rect, code, take, face->wide, label, part, found);
    }
    if (found == n && n > 0) {
        int capital = kind_height(code, part, n, 0), small = kind_height(code, part, n, 1);
        grow_parts(cover, w, rect, label);
        /* twice: the second time every letter's strokes are as wide as the text's usually are, and small letters
           stand as high as the others; at a few pixels one letter alone does not tell either */
        for (int i = 0; i < n; i++) {
            const FontAccent *accent = accent_of(code[i]);
            Letter *k = &letter[i];
            k->own = calloc((size_t)(w * h), sizeof *k->own);
            for (int y = 0; y < rh; y++)
                for (int x = 0; x < rw; x++)
                    if (label[y * rw + x] == part[i].label)
                        k->own[(y + rect[1]) * w + x + rect[0]] = cover[(y + rect[1]) * w + x + rect[0]];
            k->goal = (Goal){ k->own, w, h, rect[0] + part[i].x0 - 3, rect[1], rect[0] + part[i].x1 + 3, rect[3],
                              rect[1], rect[3] };
            k->code = code[i];
            k->high = accent && (accent->base >= 'a') ? small : capital;
            k->drawn = 1;
        }
        for (int turn = 0; turn < 2; turn++) {
            f.loose = turn == 0;
            *worst = 0;
            for (int i = 0; i < n; i++) {
                if (turn)
                    letter[i].like = lines_for(code[i], &line[i], at, f.weight);
                else
                    letter[i].line = (Line){ f.weight, NAN, NAN };
            }
            media_share_out(fit_letter, &(Letters){ &f, letter, turn }, n);
            for (int i = 0; i < n; i++) {
                line[i] = letter[i].line;
                put_letter(out, w * FONT_SCALE, &letter[i].out);
                if (letter[i].rms < 0)
                    found = 0;
                *worst = fmaxf(*worst, letter[i].rms);
            }
            if (!found)
                break;
            for (int i = 0; i < n; i++)
                middle[i] = line[i].width;
            find_lines(code, line, n, at);
            qsort(middle, (size_t)n, sizeof *middle, by_size);
            f.weight = middle[n / 2];
        }
    } else {
        found = 0;
    }
    for (int i = 0; i < MAX_TEXT; i++)
        free(letter[i].own);
    free(letter);
    free(label);
    return found != 0;
}

/* ---- pictures seen before ---- */

/* Many menus bring the same fonts and the same words along, each in its own file: what was drawn once is kept. */
typedef struct Seen {
    struct Seen *next;
    uint8_t *key, *out;
    size_t size;
    int result;
    float worst;
} Seen;
static Seen *s_seen;

static Seen *find_seen(uint8_t *key, size_t size, size_t room, int *is_new)
{
    Seen *s = s_seen;

    while (s && (s->size != size || memcmp(s->key, key, size) != 0))
        s = s->next;
    *is_new = !s;
    if (s) {
        free(key);
        return s;
    }
    s = calloc(1, sizeof *s);
    *s = (Seen){ s_seen, key, calloc(room, 1), size, 0, 0 };
    return s_seen = s;
}

void font_forget(void)
{
    while (s_seen) {
        Seen *s = s_seen;
        s_seen = s->next;
        free(s->key);
        free(s->out);
        free(s);
    }
}

/* All that a drawing depends on, as bytes. */
static uint8_t *key_of(const FontFace *face, const float *cover, int w, int h, const void *more, size_t more_size,
                       int kind, size_t *size)
{
    int head[3] = { kind, w, h };
    size_t pixels = sizeof *cover * (size_t)(w * h);
    uint8_t *key = malloc(sizeof head + sizeof *face + pixels + more_size), *p = key;

    memcpy(p, head, sizeof head);
    memcpy(p += sizeof head, face, sizeof *face);
    memcpy(p += sizeof *face, cover, pixels);
    memcpy(p += pixels, more, more_size);
    *size = (size_t)(p - key) + more_size;
    return key;
}

int font_draw(const FontFace *face, const float *cover, int w, int h, const FontCell *cell, int n,
              uint8_t *out, float *worst)
{
    size_t size, room = (size_t)(w * h) * FONT_SCALE * FONT_SCALE;
    int is_new;
    uint8_t *key = key_of(face, cover, w, h, cell, sizeof *cell * (size_t)n, 0, &size);
    Seen *s = find_seen(key, size, room, &is_new);

    if (is_new)
        s->result = draw_font(face, cover, w, h, cell, n, s->out, &s->worst);
    memcpy(out, s->out, room);
    if (worst)
        *worst = s->worst;
    return s->result;
}

int font_draw_text(const FontFace *face, const float *cover, int w, int h, const int rect[4], const char *text,
                   uint8_t *out, float *worst)
{
    size_t size, room = (size_t)(w * h) * FONT_SCALE * FONT_SCALE, length = strlen(text) + 1;
    int is_new;
    uint8_t *more = malloc(sizeof *rect * 4 + length);
    memcpy(more, rect, sizeof *rect * 4);
    memcpy(more + sizeof *rect * 4, text, length);
    uint8_t *key = key_of(face, cover, w, h, more, sizeof *rect * 4 + length, 1, &size);
    Seen *s = find_seen(key, size, room, &is_new);

    free(more);
    if (is_new)
        s->result = draw_text(face, cover, w, h, rect, text, s->out, &s->worst);
    for (size_t i = 0; i < room && s->result; i++)
        if (s->out[i] > out[i])
            out[i] = s->out[i];
    if (worst)
        *worst = s->worst;
    return s->result;
}
