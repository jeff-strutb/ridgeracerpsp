/* The blown leaves: a ring of them, each thrown up with a velocity, falling while a gust that changes now
 * and then pushes it about, spinning about two axes, and gone when it reaches the ground or after 600
 * frames. Each is drawn as one textured quad. */
#include "race/Leaves.h"

#include <stdlib.h>

#include "system/TextureManager.h"

CInfo *g_leafTexture;
uint32_t g_leafRandom;
GfxVtx g_leafQuad[4];

static inline int32_t Next(const CLeaves *self, int32_t i)
{
    i++;
    return i >= self->size ? i - self->size : i;
}

/* 0 to 1. */
static inline float Rand(void)
{
    g_leafRandom = g_leafRandom * 0x19660du + 0x3c6ef35fu;
    return (float)(int32_t)(g_leafRandom >> 8) * 5.96046448e-08f;
}

/* Three random numbers from -0.5 to 0.5, which the original takes from the vector unit's own generator and
   not from the leaves'. */
static Vec4 RandomTriple(void)
{
    static uint32_t state = 0x3f800001u;
    float r[3];

    for (int i = 0; i < 3; i++) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        r[i] = (float)(state >> 9) / 8388608.0f - 0.5f;
    }
    return v4_make(r[0], r[1], r[2], 0.0f);
}

/* Whether a leaf has landed. */
static inline int Landed(const Leaf *e)
{
    return e->pos.y <= e->ground + 1.0f;
}

/* @from 0x035ef0
   Makes room for n leaves; the leaf is a flat square on the ground plane, its far edge in front. */
int32_t CLeaves_Start(CLeaves *self, int32_t n)
{
    self->buf = calloc((size_t)n, sizeof *self->buf);
    self->step = 1;
    self->size = n;
    self->head = self->tail = 0;
    for (int i = 0; i < 4; i++) {
        g_leafQuad[i] = (GfxVtx){
            .x = (i & 1 ? 63.0f : -63.0f) / 128.0f,
            .z = (i & 2 ? -127.0f : 0.0f) / 128.0f,
            .u = i & 1 ? 1.0f : 0.0f,
            .v = i & 2 ? 1.0f : 0.0f,
            .color = 0xffffffff
        };
    }
    g_leafTexture = FindTextureInfo(0xa000003);
    return 0;
}

/* @from 0x035fcc */
void CLeaves_Free(CLeaves *self)
{
    free(self->buf);
    self->buf = NULL;
}

/* @from 0x035ff8
   Moves every leaf by a frame. One that has landed or is too old counts itself out of its thrower's
   leaves (and does so every frame until it is the oldest and leaves the ring). The others are pushed by
   their gust (a new one starts when the old one has passed), fall, slow down by a slightly random drag,
   move and spin. */
void CLeaves_Step(CLeaves *self)
{
    float drag = g_leafDrag * 0.25f;

    for (int32_t i = self->head; i != self->tail; i = Next(self, i)) {
        Leaf *e = &self->buf[i];
        e->age++;
        if (Landed(e) || e->age > 600) {
            if (i == self->head)
                self->head = Next(self, i);
            if (e->count)
                (*e->count)--;
            continue;
        }
        Vec4 r = RandomTriple();
        if (1.0f <= e->t) {
            Vec3Scale(&e->gust, &r, g_leafGustStrength);
            e->t = 0.0f;
            e->dt = Rand() * 0.1f;
            e->gust.y *= 0.7f;
        } else {
            e->vel.x = e->gust.x * e->t + e->vel.x;
            e->vel.y = e->gust.y * e->t + e->vel.y;
            e->vel.z = e->gust.z * e->t + e->vel.z;
            e->t += e->dt;
        }
        e->vel.y -= g_leafGravity;
        Vec3Scale(&e->vel, &e->vel, g_leafDrag + r.x * drag);
        Vec3Add(&e->pos, &e->pos, &e->vel);
        e->rx.a += 0.147259027f;
        WrapAngle(&e->rx);
        e->rz.a += 0.392699082f;
        WrapAngle(&e->rz);
    }
    self->step = 0;
}

/* @from 0x0362a8
   Every leaf in the air: spun, stretched to 190 by 532 and in its own colour. */
void CLeaves_Draw(CLeaves *self, GfxList *l)
{
    if (g_leafTexture)
        WriteTextureSelect(g_leafTexture, l);
    PushTransform();
    gfx_disable(l, GFX_CULL);
    gfx_enable(l, GFX_BLEND);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
    gfx_enable(l, GFX_FOG);
    gfx_enable(l, GFX_TEXTURE);
    gfx_disable(l, GFX_LIGHTING);
    for (int32_t i = self->head; i != self->tail; i = Next(self, i)) {
        const Leaf *e = &self->buf[i];
        Matrix m;

        if (Landed(e))
            continue;
        SetIdentityTransform();
        RotateX(e->rx.a);
        RotateZ(e->rz.a);
        Scale(190.0f, 1.0f, 532.0f);
        SetTranslation(e->pos.x, e->pos.y, e->pos.z);
        StoreTransform(&m);
        gfx_object(l, e, 0);
        gfx_matrix(l, GFX_WORLD, m.f);
        gfx_color(l, (e->color & 0xffffff) | 0xff000000u);
        gfx_draw(l, GFX_TRIANGLE_STRIP, GFX_V_UV, g_leafQuad, 4);
    }
    gfx_object(l, NULL, 0);
    self->step = 0;
    gfx_enable(l, GFX_CULL);
    PopTransform();
}

/* @from 0x036600
   Throws up one leaf (the oldest goes when all are in use), a gust due at once and its spin at random. */
Leaf *CLeaves_Throw(CLeaves *self, const Vec4 *pos, const Vec4 *vel, uint8_t *count, float ground)
{
    Leaf *e = &self->buf[self->tail];

    self->tail = Next(self, self->tail);
    if (self->tail == self->head)
        self->head = Next(self, self->head);
    gfx_object_cut(e);
    e->t = 2.0f;
    e->vel = *vel;
    e->pos = *pos;
    e->rx.a = Rand() * 6.28318531f;
    WrapAngle(&e->rx);
    e->rz.a = Rand() * 6.28318531f;
    WrapAngle(&e->rz);
    e->age = 0;
    e->ground = ground;
    e->count = count;
    if (count)
        (*count)++;
    return e;
}
