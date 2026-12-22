/* The exhaust and the smoke: two rings of particles, the exhaust, dust and sparks (40 frames) and the
 * smoke puffs (60 frames). Every tick each is moved (its velocity decays), sorted into one of 256 lists by
 * its distance, and the lists are drawn back to front as small textured sprites whose size, opacity and
 * place in the texture follow the particle's age along a curve tabulated at the start. */
#include "race/ExhaustParticles.h"

#include <stdlib.h>
#include <string.h>

#include "system/CameraView.h"
#include "system/TextureManager.h"

enum { EXHAUST_FRAMES = 40, SMOKE_FRAMES = 60 };

CInfo *g_exhaustTexture;
CInfo *g_smokeTexture;
ParticleCell g_exhaustCells[EXHAUST_FRAMES];
ParticleCell g_smokeCells[SMOKE_FRAMES];
ParticleCell *const g_particleCellTables[2] = { g_exhaustCells, g_smokeCells };
const float g_particleDecay = 0.898f;
const float g_particleFarDepth = -200000.0f;
const ParticleCurve g_particleCurves[3] = {
    { { 95, 231, 201, 0 }, { 20, 60, 80, 128 }, -1 },
    { { 255, 215, 117, 0 }, { 40, 70, 105, 127 }, -1 },
    { { 255, 255, 255, 0 }, { 50, 255, 255, 255 }, -1 },
};

/* ---- the rings ---- */

static void RingInit(ParticleRing *r, int32_t n)
{
    r->buf = calloc((size_t)n, sizeof *r->buf);
    r->tail = r->head = 0;
    r->size = n;
}

static void RingFree(ParticleRing *r)
{
    free(r->buf);
    r->buf = NULL;
}

static inline int32_t RingNext(const ParticleRing *r, int32_t i)
{
    int32_t n = i + 1;
    return n >= r->size ? n - r->size : n;
}

static inline int32_t RingCount(const ParticleRing *r)
{
    int32_t n = r->tail - r->head;
    return r->tail < r->head ? n + r->size : n;
}

/* The next slot, for a new particle: whatever was drawn in it before is another one. */
static Particle *RingPush(ParticleRing *r)
{
    Particle *e = &r->buf[r->tail];

    r->tail = RingNext(r, r->tail);
    if (r->tail == r->head)
        r->head = RingNext(r, r->head);
    gfx_object_cut(e);
    return e;
}

/* @from 0x032070
   Makes room for n exhaust particles and 64 smoke puffs, finds the textures and tabulates the looks. */
int32_t CParticles_Start(CParticles *self, int32_t n)
{
    RingInit(&self->fire, n);
    self->depthCount = 256;
    self->depth = calloc((size_t)self->depthCount, sizeof *self->depth);
    RingInit(&self->smoke, 64);
    self->step = 0;
    g_exhaustTexture = FindTextureInfo(0xa000000);
    g_smokeTexture = FindTextureInfo(0xa000006);
    BuildLooks();
    return 4096;
}

/* @from 0x032138
   A new exhaust particle; its opacity is the caller's to set. */
Particle *CParticles_EmitExhaust(CParticles *self, int32_t type, const Vec4 *pos, const Vec4 *vel)
{
    Particle *e = RingPush(&self->fire);

    e->type = (uint8_t)type;
    e->pos = *pos;
    e->color = 0xffffff;
    e->age = 0;
    e->vel = *vel;
    return e;
}

/* @from 0x0321ec
   A new smoke puff, which stays where it is. */
void CParticles_EmitSmoke(CParticles *self, const Vec4 *pos, GfxColor color)
{
    Particle *e = RingPush(&self->smoke);

    e->type = 1;
    e->pos = *pos;
    e->color = color;
    e->age = 0;
    e->vel.x = 0.0f;
    e->vel.y = 0.0f;
    e->vel.z = 0.0f;
    e->scale = 0xff;
}

/* @from 0x03228c */
void CParticles_EnableStep(CParticles *self)
{
    self->step = 1;
}

/* Moves and ages the particles of a ring that have fewer than `last` frames behind them; the older ones
   leave the ring when they are its oldest. */
static void MoveRing(CParticles *self, ParticleRing *r, CView *view, int last)
{
    for (int32_t i = r->head; i != r->tail; i = RingNext(r, i)) {
        Particle *e = &r->buf[i];
        if (e->age < last) {
            CParticles_MoveParticle(self, view, e);
            if (self->step)
                e->age++;
        } else if (i == r->head) {
            r->head = RingNext(r, r->head);
        }
    }
}

/* The view's turn undone, for the sprites of the view being drawn. */
static Matrix s_facing;

/* @from 0x032298
   Moves the particles of both rings, sorts them by distance and draws them back to front (the nearest list
   is left out). */
void CParticles_DrawView(CParticles *self, CView *view, GfxList *l)
{
    if (RingCount(&self->smoke) == 0 && RingCount(&self->fire) == 0)
        return;
    gfx_enable(l, GFX_BLEND);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
    gfx_enable(l, GFX_TEXTURE);
    gfx_enable(l, GFX_ALPHA_TEST);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_CULL);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_alpha_func(l, GFX_GREATER, 1, 0xff);
    gfx_tex_filter(l, GFX_LINEAR, GFX_LINEAR);
    gfx_enable(l, GFX_FOG);
    gfx_matrix(l, GFX_VIEW, view->view.f);
    if (g_exhaustTexture)
        WriteTextureSelect(g_exhaustTexture, l);
    WriteRotationTranspose(&view->view, &s_facing);
    PushTransform();
    LoadTransform(&view->view);
    memset(self->depth, 0, (size_t)self->depthCount * sizeof *self->depth);
    if (RingCount(&self->smoke) > 0)
        MoveRing(self, &self->smoke, view, SMOKE_FRAMES - 1);
    if (RingCount(&self->fire) > 0) {
        gfx_depth_write(l, 0);
        MoveRing(self, &self->fire, view, EXHAUST_FRAMES - 1);
    }
    for (int32_t i = self->depthCount - 1; i > 0; i--) {
        for (Particle *e = self->depth[i]; e; e = e->next)
            CParticles_DrawParticle(self, e, l);
    }
    gfx_object(l, NULL, 0);
    WriteViewMatrix(l);
    PopTransform();
    gfx_alpha_func(l, GFX_GREATER, 0, 0xff);
    gfx_depth_write(l, 1);
    gfx_tex_filter(l, GFX_LINEAR, GFX_LINEAR);
    self->step = 0;
}

/* @from 0x032780
   Moves a particle when the race has stepped, then, if it is in view and not too far, puts it into the
   list of its distance. */
void CParticles_MoveParticle(CParticles *self, CView *view, Particle *e)
{
    if (self->step) {
        Vec3Scale(&e->vel, &e->vel, g_particleDecay);
        Vec3Add(&e->pos, &e->pos, &e->vel);
    }
    if (!CView_InSphere(view, &e->pos, 1000.0f))
        return;
    Vec3TransformPoint(&e->screen, &e->pos);
    float z = e->screen.z;
    float near = view->zNear;
    if (z < g_particleFarDepth || near <= z)
        return;
    int32_t k = rr_f2i((z - near) / (g_particleFarDepth - near) * 500.0f);
    k = k >= self->depthCount ? self->depthCount - 1 : k < 0 ? 0 : k;
    e->next = self->depth[k];
    self->depth[k] = e;
}

/* @from 0x0328b0 */
void CParticles_Stop(CParticles *self)
{
    RingFree(&self->fire);
    free(self->depth);
    self->depth = NULL;
    RingFree(&self->smoke);
    g_exhaustTexture = NULL;
}

/* @from 0x032918
   The looks over a life: an exhaust particle goes through 20 cells of a grid of 32 x 16 texels, a smoke
   puff keeps one. */
void BuildLooks(void)
{
    int32_t alpha, size;

    for (int i = 0; i < EXHAUST_FRAMES; i++) {
        ParticleCell *c = &g_exhaustCells[i];
        float t = (float)i / 39.0f;
        EvalLookCurve(0, &alpha, &size, t * 255.0f);
        int32_t k = rr_f2i(t * 19.0f);
        int32_t u = (k % 4) * 32;
        int32_t v = (k / 4) * 16;
        c->u0 = (uint8_t)u;
        c->v0 = (uint8_t)v;
        c->u1 = (uint8_t)(u + 31);
        c->v1 = (uint8_t)(v + 15);
        c->alpha = (uint8_t)alpha;
        c->size = (uint8_t)size;
    }
    for (int i = 0; i < SMOKE_FRAMES; i++) {
        ParticleCell *c = &g_smokeCells[i];
        EvalLookCurve(1, &alpha, &size, (float)i / 59.0f * 255.0f);
        c->u0 = 32;
        c->v0 = 80;
        c->u1 = 63;
        c->v1 = 103;
        c->alpha = (uint8_t)alpha;
        c->size = (uint8_t)size;
    }
}

/* @from 0x032ad0
   A curve at t as a cubic Bezier in fixed point: the opacity (at most 255) and half the side (at most
   127). */
void EvalLookCurve(int32_t curve, int32_t *alpha, int32_t *size, float t)
{
    const ParticleCurve *c = &g_particleCurves[curve];

    if (t > 255.0f)
        t = 255.0f;
    int32_t i = rr_f2i(t);
    int32_t u = 255 - i;
    int32_t uu = (u * u) >> 8;
    int32_t ii = (i * i) >> 8;
    int32_t b1 = (uu * i * 3) >> 8;
    int32_t b2 = (u * ii * 3) >> 8;
    int32_t b3 = (ii * i) >> 8;
    int32_t b0 = (uu * u) >> 8;
    *alpha = (b0 * c->alpha[0] + b1 * c->alpha[1] + b2 * c->alpha[2] + b3 * c->alpha[3]) >> 8;
    *size = (b0 * c->size[0] + b1 * c->size[1] + b2 * c->size[2] + b3 * c->size[3]) >> 8;
    if (*alpha > 255)
        *alpha = 255;
    if (*size > 127)
        *size = 127;
}

/* @from 0x032c20
   One sprite standing on its place, 4000 by 3500 units at full size and facing the view, with the look of
   the particle's age. */
void CParticles_DrawParticle(CParticles *self, Particle *e, GfxList *l)
{
    (void)self;
    const ParticleCell *c = &g_particleCellTables[e->type][e->age];
    int32_t alpha = (c->alpha * e->scale) >> 8;
    float s = (float)c->size / 128.0f;
    GfxVtx *v = gfx_vtx(4);
    Matrix m = s_facing;

    for (int i = 0; i < 3; i++) {
        m.m[0][i] *= 4000.0f;
        m.m[1][i] *= 3500.0f;
    }
    m.tx = e->pos.x;
    m.ty = e->pos.y;
    m.tz = e->pos.z;
    for (int i = 0; i < 4; i++) {
        v[i] = (GfxVtx){
            .x = i & 1 ? -s : s,
            .y = i & 2 ? 0.0f : s,
            .u = (float)(i & 1 ? c->u1 : c->u0) / 128.0f,
            .v = (float)(i & 2 ? c->v1 : c->v0) / 128.0f,
            .color = 0xffffffff
        };
    }
    gfx_object(l, e, 0);
    gfx_matrix(l, GFX_WORLD, m.f);
    gfx_color(l, (e->color & 0xffffff) | (uint32_t)alpha << 24);
    gfx_draw(l, GFX_TRIANGLE_STRIP, GFX_V_UV, v, 4);
}
