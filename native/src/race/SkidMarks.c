/* The marks tyres leave on the road: strips out of a shared pool that follow each sliding tyre, and the loose
 * piece between a strip's end and its tyre. */
#include <stdlib.h>

#include "race/CourseAreas.h"
#include "race/MapManager.h"
#include "race/SkidMarks.h"
#include "system/CameraView.h"
#include "system/Model.h"
#include "system/TextureManager.h"

/* SkidRec.state */
enum { SKID_FREE = 0, SKID_OPEN = 1, SKID_CLOSED = 2, SKID_DROPPED = 3 };

#define SKID_TEXTURE        0xa000004
#define SKID_FADE_DISTANCE  700.0f
#define SKID_DEPTH_BIAS     101         /* above the road */

/* @from 0x034c0c
   The size of a pool: nrec strips of nvert points, two vertices each. */
uint32_t SkidPoolBytes(SkidPool *p, int nvert, int nrec)
{
    (void)p;
    return (uint32_t)((size_t)nrec * sizeof(SkidRec) + (size_t)nvert * (size_t)nrec * 2 * sizeof(GfxVtx));
}

/* @from 0x034c2c
   Lays the pool out in buf, the strips first and then their vertices. */
void SkidPoolInit(SkidPool *p, void *buf, int nvert, int nrec)
{
    GfxVtx *v;
    int i;

    p->stride = (uint32_t)nvert * 2;
    p->recs = buf;
    p->count = nrec;
    p->next = 0;
    p->used = 0;
    v = (GfxVtx *)(p->recs + nrec);
    for (i = 0; i < p->count; i++) {
        p->recs[i] = (SkidRec){ .state = SKID_FREE, .verts = v };
        v += p->stride;
    }
}

/* @from 0x034cfc
   A free strip, searched for from where the last search was. */
SkidRec *SkidPoolTake(SkidPool *p)
{
    uint32_t idx = p->next, k, n = (uint32_t)p->count;

    if (p->used >= p->count)
        return NULL;
    for (k = 0; k < n; k++) {
        SkidRec *r = &p->recs[idx];

        if (r->state == SKID_FREE) {
            r->state = SKID_OPEN;
            r->count = 0;
            r->start = 0;
            r->end = 0;
            p->used++;
            p->next = (p->next + 1) % n;
            return r;
        }
        idx = (idx + 1) % n;
    }
    return NULL;
}

/* @from 0x034df4 */
void SkidPoolFree(SkidPool *p, SkidRec *r)
{
    r->state = SKID_FREE;
    r->count = 0;
    if (--p->used < 0)
        p->used = 0;
}

/* One of the two vertices of a point: side 1 left of the path, -1 right of it. */
static GfxVtx SkidVertex(const SkidPoint *s, float side, int alpha, float u, float v)
{
    return (GfxVtx){
        .x = s->p.x + s->d.x * side,
        .y = s->p.y + s->d.y * side,
        .z = s->p.z + s->d.z * side,
        .u = u,
        .v = v,
        .color = (GfxColor)alpha << 24 | 0xffffff
    };
}

/* @from 0x034e24
   Adds a point to a strip, the texture going on down the strip. */
void SkidStripAddPoint(SkidPool *p, SkidRec *r, const SkidPoint *s, int alpha)
{
    uint32_t n = r->count & 3, k = (n + 1) & 3;
    GfxVtx *v = &r->verts[r->count];

    (void)p;
    v[0] = SkidVertex(s, 1.0f, alpha, (float)g_skidTexU[n] / 128.0f, (float)g_skidTexV[n] / 128.0f);
    v[1] = SkidVertex(s, -1.0f, alpha, (float)g_skidTexU[k] / 128.0f, (float)g_skidTexV[k] / 128.0f);
    r->count += 2;
}

/* @from 0x034f5c
   Starts a strip at a point, quite clear. */
void SkidStripStart(SkidPool *p, SkidRec *r, const SkidPoint *s)
{
    SkidStripAddPoint(p, r, s, 0);
    r->start = s->mark;
    r->end = s->mark;
}

/* @from 0x034fd0
   Takes a strip on to a point. A strip without room for more ends there: 0. */
int SkidStripExtend(SkidPool *p, SkidRec *r, const SkidPoint *s)
{
    if (!(r->count < p->stride - 4)) {
        SkidStripClose(p, r, s);
        return 0;
    }
    SkidStripAddPoint(p, r, s, s->alpha);
    r->end = s->mark;
    return 1;
}

/* @from 0x03505c
   Ends a strip with a clear point. */
void SkidStripClose(SkidPool *p, SkidRec *r, const SkidPoint *s)
{
    SkidStripAddPoint(p, r, s, 0);
    r->end = s->mark;
    r->state = SKID_CLOSED;
}

/* @from 0x0350bc */
void SkidTrackClear(SkidTrack *t)
{
    t->rec = NULL;
    t->count = 0;
    t->cur = 0;
}

static uint8_t SkidAlpha(float alpha)
{
    return (uint8_t)rr_f2i(alpha * 255.0f);
}

static void SetPoint(SkidPoint *s, const Vec4 *p, const Vec4 *d, float mark, uint8_t alpha)
{
    s->p = *p;
    s->d = *d;
    s->mark = mark;
    s->alpha = alpha;
}

/* @from 0x0350cc
   Feeds a tyre's position to its track, 200 units off the road along ofs. A track without a strip takes one from
   the pool and starts there. */
int SkidTrackFeed(SkidTrack *t, SkidPool *pool, const Vec4 *pos, const Vec4 *ofs, float mark, float alpha)
{
    Vec4 q = v4_make(pos->x + ofs->x * 200.0f, pos->y + ofs->y * 200.0f, pos->z + ofs->z * 200.0f, 0.0f);

    if (t->rec)
        return SkidTrackMove(t, pool, &q, ofs, mark, alpha);
    t->rec = SkidPoolTake(pool);
    if (!t->rec)
        return 0;
    SkidTrackStart(t, &q, ofs, mark, alpha);
    return 1;
}

/* @from 0x0351a8
   Starts a track: both points at the tyre, without width, the older one clear. */
void SkidTrackStart(SkidTrack *t, const Vec4 *pos, const Vec4 *dir, float mark, float alpha)
{
    const Vec4 zero = { 0, 0, 0, 0 };

    (void)dir;
    SetPoint(&t->pt[0], pos, &zero, mark, 0);
    SetPoint(&t->pt[1], pos, &zero, mark, SkidAlpha(alpha));
    t->cur = 1;
    t->count = 1;
    gfx_object_cut(t);
}

/* @from 0x03529c
   Moves a track's tyre. The mark lies across the step and in the road's plane. Once the tyre has gone far enough
   from the last kept point, this one is kept too and the strip goes on to it; when the strip is full
   the track ends (0). Also 0 when the tyre stands still. */
int SkidTrackMove(SkidTrack *t, SkidPool *pool, const Vec4 *pos, const Vec4 *up, float mark, float alpha)
{
    const Vec4 *from = &t->pt[(t->cur + 1) & 1].p;
    Vec4 v = v4_make(pos->x - from->x, pos->y - from->y, pos->z - from->z, 0.0f);
    float len = Vec3Dot(&v, &v);

    if (len == 0.0f)
        return 0;
    Vec3Normalize(&v, &v);
    Vec3Cross(&v, &v, up);
    Vec3Scale(&v, &v, g_skidHalfWidth);
    SetPoint(&t->pt[t->cur], pos, &v, mark, SkidAlpha(alpha));
    if (g_skidMinStepSquared < len) {
        if (t->count == 1) {
            t->pt[0].d = t->pt[1].d;
            SkidStripStart(pool, t->rec, &t->pt[0]);
            SkidStripExtend(pool, t->rec, &t->pt[1]);
        } else if (t->count != 0) {
            if (!SkidStripExtend(pool, t->rec, &t->pt[t->cur])) {
                t->count++;
                t->cur = (t->cur + 1) & 1;
                SetPoint(&t->pt[t->cur], pos, &v, mark, SkidAlpha(alpha));
                SkidStripClose(pool, t->rec, &t->pt[t->cur]);
                SkidTrackClear(t);
                return 0;
            }
        }
        t->count++;
        t->cur = (t->cur + 1) & 1;
        SetPoint(&t->pt[t->cur], pos, &v, mark, SkidAlpha(alpha));
    }
    return 1;
}

/* @from 0x035660
   The tyre has stopped sliding: its strip ends at the last point. */
void SkidTrackEnd(SkidTrack *t, SkidPool *pool)
{
    if (t->rec) {
        SkidStripClose(pool, t->rec, &t->pt[t->cur]);
        SkidTrackClear(t);
    }
}

/* @from 0x0356b0
   Sets up the tracks of ncars cars and a pool of nrec strips. */
uint32_t SkidMarksInit(CSkidMarks *m, int ncars, int nrec, int nvert, int keep)
{
    uint32_t size;
    int i, j;

    m->keep = keep;
    m->setAtInit4 = 400;
    m->nrec = nrec;
    m->nvert = nvert;
    m->ncars = ncars;
    m->cars = calloc((size_t)rr_maxi(ncars, 1), sizeof *m->cars);
    if (!m->cars)
        abort();
    for (i = 0; i < m->ncars; i++)
        for (j = 0; j < 4; j++)
            SkidTrackClear(&m->cars[i].t[j]);
    size = SkidPoolBytes(&m->pool, nvert, nrec);
    m->buf = malloc(size);
    if (!m->buf)
        abort();
    SkidPoolInit(&m->pool, m->buf, nvert, nrec);
    m->tex = FindTextureInfo(SKID_TEXTURE);
    return size;
}

/* @from 0x0357cc */
void SkidMarksFree(CSkidMarks *m)
{
    free(m->cars);
    m->cars = NULL;
    free(m->buf);
    m->buf = NULL;
}

/* @from 0x035818
   Draws the marks onto the road, a little nearer than it: the strips, then every track's last piece. */
void SkidMarksDraw(CSkidMarks *m, CView *view, int pass, GfxList *l, float lo, float hi, float mark)
{
    const Mat44 identity = mat44_identity();
    Matrix place = view->view;
    int i, j;

    PushTransform();
    LoadTransform(&place);
    if (m->tex)
        WriteTextureSelect(m->tex, l);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
    gfx_enable(l, GFX_BLEND);
    gfx_enable(l, GFX_TEXTURE);
    gfx_enable(l, GFX_ALPHA_TEST);
    gfx_disable(l, GFX_LIGHTING);
    gfx_enable(l, GFX_FOG);
    gfx_alpha_func(l, GFX_GREATER, 1, 0xff);
    gfx_depth_write(l, 0);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_enable(l, GFX_CULL);
    gfx_matrix(l, GFX_WORLD, identity.f);
    gfx_depth_bias(l, SKID_DEPTH_BIAS);
    SkidPoolDraw(m, l, lo, hi, mark);
    for (i = 0; i < m->ncars; i++)
        for (j = 0; j < 4; j++)
            if (m->cars[i].t[j].count > 1)
                SkidTrackDraw(m, &m->cars[i].t[j], pass, l);
    PopTransform();
    gfx_object(l, NULL, 0);
    gfx_alpha_func(l, GFX_GREATER, 0, 0xff);
    gfx_depth_write(l, 1);
    gfx_depth_bias(l, 1);
}

/* @from 0x035aa0
   Draws the strips, which lie still in the world. One whose two ends are both too far from the view is left out,
   and dropped when it is closed and the pool runs low; it is free again a tick later. */
void SkidPoolDraw(CSkidMarks *m, GfxList *l, float lo, float hi, float mark)
{
    int i;

    (void)lo;
    (void)hi;
    gfx_object(l, NULL, 0);
    for (i = 0; i < m->pool.count; i++) {
        SkidRec *r = &m->pool.recs[i];
        float start, end;

        if (r->state == SKID_DROPPED) {
            SkidPoolFree(&m->pool, r);
            continue;
        }
        if (r->count < 3)
            continue;
        start = 1.0f - CourseAreas_GetRingDistance(&g_courseAreas, mark, r->start) / SKID_FADE_DISTANCE;
        end = 1.0f - CourseAreas_GetRingDistance(&g_courseAreas, mark, r->end) / SKID_FADE_DISTANCE;
        if (start < 0 && end < 0) {
            if (r->state == SKID_CLOSED && m->keep < m->pool.used)
                r->state = SKID_DROPPED;
            continue;
        }
        gfx_draw(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR | GFX_V_UV, r->verts, r->count);
    }
}

/* @from 0x035d1c
   Draws the piece of a track from its last kept point to the tyre. */
void SkidTrackDraw(CSkidMarks *m, const SkidTrack *t, int pass, GfxList *l)
{
    const SkidPoint *a = &t->pt[(t->cur + 1) & 1], *b = &t->pt[t->cur];
    GfxVtx *v = gfx_vtx(4);

    (void)m;
    v[0] = SkidVertex(a, 1.0f, a->alpha, 0.0f, 0.0f);
    v[1] = SkidVertex(a, -1.0f, a->alpha, 1.0f, 0.0f);
    v[2] = SkidVertex(b, 1.0f, b->alpha, 0.0f, 1.0f);
    v[3] = SkidVertex(b, -1.0f, b->alpha, 1.0f, 1.0f);
    gfx_object(l, t, ModelObjectPart(pass, 0));
    gfx_draw(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR | GFX_V_UV, v, 4);
}
