/* What a race car throws off: sparks from under it, the flash of a backfire and the flames of the nitro. */
#include <stdlib.h>

#include "race/CarEffects.h"
#include "race/RidgeCarBase.h"
#include "system/CameraView.h"
#include "system/Model.h"
#include "system/TextureManager.h"

enum { SPARK_BURSTS = 10, SPARK_LIFE = 16 };
enum { BACKFIRE_FRAMES = 9 };           /* CarFx.backfire: 0 to 8 a picture, 9 and up none */
/* CCarBufferPSP.effectFlags: where the exhaust pipes point */
enum { PIPES_TO_THE_SIDES = 4, PIPES_APART = 8 };

#define FADE_DISTANCE   -80000.0f
#define SPARK_BRIGHT    0x00236bff
#define SPARK_DARK      0x002593ff      /* the end it comes from, clear */

uint32_t g_carEffectsRandom;
CInfo *g_sparkTexture;
CInfo *g_backfireTexture;
CInfo *g_nitroFlameTexture;

/* The effects' own random numbers, 0 to 1. */
static float EffectRandom(void)
{
    g_carEffectsRandom = g_carEffectsRandom * 0x19660d + 0x3c6ef35f;
    return (float)(int32_t)(g_carEffectsRandom >> 8) * 5.9604645e-08f;
}

static int RingNext(const SparkRing *r, int i)
{
    int n = i + 1;

    return n >= r->cap ? n - r->cap : n;
}

/* @from 0x032e14
   Sets up the effects of ncars cars. */
int CarEffectsStart(CCarEffects *m, int ncars, int nsparks)
{
    int i;

    m->sparks = NULL;
    m->nsparks = nsparks;
    m->clearedAtStart4 = 0;
    m->clearedAtStart8 = 0;
    m->cars = calloc((size_t)rr_maxi(ncars, 1), sizeof *m->cars);
    if (!m->cars)
        abort();
    for (i = 0; i < ncars; i++) {
        CarFx *e = &m->cars[i];

        e->backfire = BACKFIRE_FRAMES;
        e->ring.buf = calloc(SPARK_BURSTS, sizeof *e->ring.buf);
        if (!e->ring.buf)
            abort();
        e->ring.cap = SPARK_BURSTS;
    }
    m->ncars = ncars;
    m->step = 0;
    g_sparkTexture = FindTextureInfo(0xa000001);
    g_backfireTexture = FindTextureInfo(0xa000002);
    g_nitroFlameTexture = FindTextureInfo(0xa000007);
    return nsparks * 80 + ncars * (int)sizeof(CarFx);
}

/* @from 0x032f9c */
void CarEffectsStop(CCarEffects *m)
{
    int i;

    for (i = 0; m->cars && i < m->ncars; i++) {
        free(m->cars[i].ring.buf);
        m->cars[i].ring.buf = NULL;
    }
    m->sparks = NULL;
    free(m->cars);
    m->cars = NULL;
}

/* @from 0x033028
   The race has stepped: the effects move at the next draw. */
void CarEffectsEnableStep(CCarEffects *m)
{
    m->step = 1;
}

static int Hidden(const CarFx *e)
{
    return e->car->base.model.hiddenBits != 0;
}

/* How far away the car is, for the fading: its depth over the lens's scale. A window taller than the
   original's screen shows more but nothing smaller, so only what the lens itself opens counts. */
static float SeenDepth(const CView *view, const CarFx *e)
{
    float open = view->ownFrame ? 1.0f : view->openY / rr_view()->ky;

    return e->car->base.model.model.view.m[3][2] / (view->scale / open);
}

/* The exhaust pipes and where they point, in the world. */
static void PlacePipes(CarFx *e)
{
    const CCarBufferPSP *car = &e->car->base;
    const CModelHeader *info = car->model.model.data;
    Matrix place = car->world[0];
    int k;

    LoadTransform(&place);
    for (k = 0; k < info->npipes; k++) {
        float side = k == 0 ? -1.0f : 1.0f;
        Vec4 dir = { 0.0f, 0.0f, 1.0f, 0.0f }, at = info->pipe[k];

        Vec3TransformPoint(&e->pipe[k], &at);
        if (car->effectFlags & PIPES_TO_THE_SIDES)
            dir = v4_make(side * 0.5f, 0.0f, 0.5f, 0.0f);
        else if (car->effectFlags & PIPES_APART)
            dir = v4_make(side * 0.2f, 0.0f, 0.85f, 0.0f);
        Vec3TransformDirection(&e->pipeDir[k], &dir);
    }
}

/* @from 0x033034
   Draws the effects of all cars: sparks, backfires and nitro flames, each fainter the further its car is away.
   When the race has stepped they also move on. */
void CarEffectsDraw(CCarEffects *m, CView *view, int pass, GfxList *l)
{
    int i, s, first;

    for (i = 0; i < m->ncars; i++) {
        CarFx *e = &m->cars[i];
        float f;

        if (Hidden(e))
            continue;
        f = SeenDepth(view, e) / FADE_DISTANCE;
        e->faded = 1;
        e->fade = f;
        if (f < 0)
            e->fade = 0;
        else if (f > 1.0f)
            e->fade = 1.0f;
        else
            e->faded = 0;
        e->fade = 1.0f - e->fade;
        e->alpha = (uint8_t)rr_f2i(e->fade * 115.0f);
        if (e->backfire > BACKFIRE_FRAMES && !e->nitroOn)
            continue;
        PlacePipes(e);
    }

    gfx_depth_write(l, 0);
    gfx_disable(l, GFX_TEXTURE);
    gfx_disable(l, GFX_LIGHTING);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_CULL);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_FIX, 0, 0xffffff);
    gfx_enable(l, GFX_BLEND);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_depth_bias(l, 3);
    for (i = 0; i < m->ncars; i++) {
        CarFx *e = &m->cars[i];
        SparkRing *r = &e->ring;
        Mat44 place = mat44_identity();

        if (Hidden(e))
            continue;
        place.m[3][0] = e->car->base.pos.x;
        place.m[3][1] = e->car->base.pos.y;
        place.m[3][2] = e->car->base.pos.z;
        first = 1;
        for (s = r->head; s != r->tail; s = RingNext(r, s)) {
            Spark *p = &r->buf[s];

            if (m->step) {
                if (p->age >= SPARK_LIFE) {
                    if (s == r->head)
                        r->head = RingNext(r, r->head);
                    continue;
                }
                MoveSparks(m, p);
                p->age++;
            }
            if (e->faded)
                continue;
            if (first)
                gfx_matrix(l, GFX_WORLD, place.f);
            first = 0;
            DrawSparks(m, e, p, view, pass, l);
        }
    }

    gfx_enable(l, GFX_TEXTURE);
    first = 1;
    for (i = 0; i < m->ncars; i++) {
        CarFx *e = &m->cars[i];

        if (e->backfire > BACKFIRE_FRAMES)
            continue;
        if (Hidden(e) || e->faded) {
            if (m->step)
                e->backfire++;
            continue;
        }
        if (first && g_backfireTexture)
            WriteTextureSelect(g_backfireTexture, l);
        first = 0;
        if (e->backfire < BACKFIRE_FRAMES) {
            DrawBackfire(m, e, view, pass, l);
            if (m->step)
                e->backfire++;
        }
    }
    first = 1;
    for (i = 0; i < m->ncars; i++) {
        CarFx *e = &m->cars[i];

        if (!e->nitroOn || Hidden(e) || e->faded)
            continue;
        if (first && g_nitroFlameTexture)
            WriteTextureSelect(g_nitroFlameTexture, l);
        first = 0;
        DrawNitroFlames(m, e, view, pass, l);
    }
    gfx_object(l, NULL, 0);
    gfx_depth_write(l, 1);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
    gfx_depth_bias(l, 1);
    m->step = 0;
}

/* @from 0x033834
   A burst's four sparks a tick on: they slow down, fall, and bounce off the ground. */
void MoveSparks(CCarEffects *m, Spark *s)
{
    int k;

    (void)m;
    for (k = 0; k < 4; k++) {
        Vec3Scale(&s->vel[k], &s->vel[k], g_sparkDrag);
        s->vel[k].y -= g_sparkGravity;
        s->prev[k] = s->pos[k];
        Vec3Add(&s->pos[k], &s->pos[k], &s->vel[k]);
        if (s->ground > s->pos[k].y) {
            s->vel[k].y = -s->vel[k].y;
            s->pos[k].y = s->ground;
        }
    }
}

/* @from 0x033918
   Throws a burst of sparks from between the car's two rear wheels, up and along its axis at random speeds.
   Their positions are relative to the car, so they fly with it. The oldest burst makes room. */
void CarEffectsThrowSparks(CCarEffects *m, int i, float t)
{
    CarFx *e = &m->cars[i];
    const CCarBufferPSP *car = &e->car->base;
    const Vec4 *left = &car->wheelWorld[2], *right = &car->wheelWorld[3];
    SparkRing *r = &e->ring;
    Spark *s = &r->buf[r->tail];
    float u = 1.0f - t, x, y, z;
    Vec4 v = { 0, 0, 0, 0 };
    int k;

    r->tail = RingNext(r, r->tail);
    if (r->tail == r->head)
        r->head = RingNext(r, r->head);
    s->age = 0;
    x = (right->x * t + left->x * u) - car->pos.x;
    y = (right->y * t + left->y * u) - car->pos.y;
    z = (right->z * t + left->z * u) - car->pos.z;
    s->ground = y;
    v.x = car->world[0].m[2][0] + 0.0f;
    v.y = car->world[0].m[2][1] + 0.5f;
    v.z = car->world[0].m[2][2] + 0.0f;
    for (k = 0; k < 4; k++) {
        float dx, dy, dz;

        s->pos[k].x = x;
        s->pos[k].y = y;
        s->pos[k].z = z;
        s->prev[k] = s->pos[k];         /* for a draw before their first step */
        dx = (EffectRandom() - 0.5f) * g_sparkSpread;
        dy = (EffectRandom() - 0.5f) * g_sparkSpread;
        dz = (EffectRandom() - 0.5f) * g_sparkSpread;
        Vec3Scale(&s->vel[k], &v, 600.0f);
        s->vel[k].x += dx * 750.0f;
        s->vel[k].y += dy * 750.0f;
        s->vel[k].z += dz * 750.0f;
    }
    gfx_object_cut(s);
}

/* @from 0x033be0
   Draws a burst: a streak from where each spark was to where it is. A line is one game pixel thick, so they are
   drawn five times, a pixel to each side and in place. */
void DrawSparks(CCarEffects *m, CarFx *e, Spark *s, CView *view, int pass, GfxList *l)
{
    static const int8_t shift[5][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 }, { 0, 0 } };
    const GfxColor bright = (GfxColor)e->alpha << 24 | SPARK_BRIGHT;
    GfxVtx *v = gfx_vtx(8);
    int k;

    (void)m;
    for (k = 0; k < 4; k++) {
        v[k * 2] = (GfxVtx){ .x = s->pos[k].x, .y = s->pos[k].y, .z = s->pos[k].z, .color = bright };
        v[k * 2 + 1] = (GfxVtx){ .x = s->prev[k].x, .y = s->prev[k].y, .z = s->prev[k].z, .color = SPARK_DARK };
    }
    gfx_object(l, s, ModelObjectPart(pass, 0));
    for (k = 0; k < 5; k++) {
        PutViewportRect(view->x + shift[k][0], view->y + shift[k][1], view->w, view->h, view->ownFrame, l);
        gfx_draw(l, GFX_LINES, GFX_V_COLOR, v, 8);
    }
}

/* @from 0x033e18
   A backfire's flash, unless the nitro burns. */
void CarEffectsBackfire(CCarEffects *m, int i)
{
    CarFx *e = &m->cars[i];

    if (!e->nitroOn) {
        e->backfire = 0;
        gfx_object_cut(&e->backfire);
    }
}

/* A square that faces the camera at a place in the world, with one of the nine pictures of a sheet. */
static void DrawPicture(const CarFx *e, const Mat44 *facing, const Vec4 *at, int picture, GfxList *l)
{
    const CModelHeader *info = e->car->base.model.model.data;
    float w = info->pipe[0].w, h = info->pipe[1].w;
    float u = (float)(picture % 3) * (1.0f / 3.0f), v = (float)(picture / 3) * (1.0f / 3.0f);
    Mat44 place = *facing;
    GfxVtx *q = gfx_vtx(4);
    int i;

    for (i = 0; i < 4; i++)
        q[i] = (GfxVtx){
            .x = i & 1 ? w : -w,
            .y = i & 2 ? -h : h,
            .u = i & 1 ? u + (1.0f / 3.0f) : u,
            .v = i & 2 ? v + (1.0f / 3.0f) : v,
            .color = 0xffffffff
        };
    place.m[3][0] = at->x;
    place.m[3][1] = at->y;
    place.m[3][2] = at->z;
    gfx_matrix(l, GFX_WORLD, place.f);
    gfx_draw(l, GFX_TRIANGLE_STRIP, GFX_V_UV, q, 4);
}

/* The turn that makes a square face the camera of a view. */
static Mat44 FacingCamera(const CView *view)
{
    Matrix from = view->view, to = mat44_identity();

    WriteRotationTranspose(&from, &to);
    to.m[0][3] = to.m[1][3] = to.m[2][3] = 0.0f;
    to.m[3][3] = 1.0f;
    return to;
}

/* @from 0x033e40
   Draws the flash at each exhaust pipe. */
void DrawBackfire(CCarEffects *m, CarFx *e, CView *view, int pass, GfxList *l)
{
    const Mat44 facing = FacingCamera(view);
    int k;

    (void)m;
    gfx_color(l, ((uint32_t)rr_f2i(e->fade * 255.0f) & 0xff) << 24 | 0xffffff);
    for (k = 0; k < e->car->base.model.model.data->npipes; k++) {
        gfx_object(l, &e->backfire, ModelObjectPart(pass, k));
        DrawPicture(e, &facing, &e->pipe[k], e->backfire, l);
    }
}

/* @from 0x034380
   The nitro's flames at full size; when it was off, all start anew. */
void CarEffectsNitroOn(CCarEffects *m, int i)
{
    CarFx *e = &m->cars[i];
    int j;

    e->nitro = 1.0f;
    if (!e->nitroOn) {
        e->nitroOn = 1;
        e->backfire = BACKFIRE_FRAMES;
        e->nitroEverOn = 1;
        e->flameIdx = 0;
        e->clearedAtNitroOn = 0;
        for (j = 0; j < NITRO_FLAMES; j++)
            e->flame[j] = -1;
    }
}

/* @from 0x034410 */
void CarEffectsSetNitroSize(CCarEffects *m, int i, float s)
{
    m->cars[i].nitro = s;
}

/* @from 0x03442c */
void CarEffectsNitroOff(CCarEffects *m, int i)
{
    m->cars[i].nitroOn = 0;
}

/* @from 0x034448
   Draws the nitro's flames. In a tick of the race a new one leaves each pipe at a random speed and the others go on,
   slower and slower, for eighteen ticks. The two pipes share the ages, which the first one's round counts. */
void DrawNitroFlames(CCarEffects *m, CarFx *e, CView *view, int pass, GfxList *l)
{
    const Mat44 facing = FacingCamera(view);
    int idx = (e->flameIdx + 1) % NITRO_FLAMES;
    int k, j;

    if (m->step) {
        e->flame[idx] = 0;
        e->flameIdx = (uint8_t)idx;
    }
    for (k = 0; k < e->car->base.model.model.data->npipes; k++) {
        if (m->step) {
            float speed = (EffectRandom() + 0.2f) * 160.0f * e->nitro;
            Vec4 *pos = &e->flamePos[k][idx];

            pos->x = 0;
            pos->y = 0;
            pos->z = 0;
            Vec3Scale(&e->flameVel[k][idx], &e->pipeDir[k], speed);
            gfx_object_cut(pos);
        }
        for (j = 0; j < NITRO_FLAMES; j++) {
            int n = (j + idx) % NITRO_FLAMES;
            Vec4 *vel = &e->flameVel[k][n];
            Vec4 *pos = &e->flamePos[k][n];
            Vec4 at = { 0, 0, 0, 0 };

            if (e->flame[n] < 0)
                continue;
            Vec3Add(&at, pos, &e->pipe[k]);
            gfx_color(l, ((uint32_t)rr_f2i(e->nitro * 255.0f * e->fade) & 0xff) << 24 | 0xffffff);
            gfx_object(l, pos, ModelObjectPart(pass, 0));
            DrawPicture(e, &facing, &at, e->flame[n] / 2, l);
            if (m->step) {
                if (k == 0)
                    e->flame[n]++;
                Vec3Scale(vel, vel, 0.9f);
                Vec3Add(pos, pos, vel);
            }
        }
    }
}
